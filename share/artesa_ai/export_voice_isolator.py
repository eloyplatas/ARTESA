#!/usr/bin/env python3
"""Artesa: export Inworld Voice Isolator v1 (offline, 48 kHz) to ONNX.

Voice Isolator (https://github.com/inworld-ai/voice-isolator, code and
weights Apache-2.0, Copyright Inworld AI) keeps the foreground voice and
removes noise, music and background talkers.

The exported graph runs one chunk, waveform in and waveform out:

    input   audio   [1, N]   mono, 48 kHz, N = the checkpoint's chunk (8 s)
    output  voice   [1, N]

Its STFT and iSTFT are written as convolutions with fixed DFT kernels and
its complex arithmetic as pairs of real tensors. Each Mamba layer's selective
scan (a recurrence over frames, which plain ONNX could only unroll into
hundreds of thousands of tiny nodes) is one node of a custom operator,
ai.onnx.contrib:ArtesaSelectiveScan, that Artesa computes in C++ (and
--verify in NumPy through onnxruntime-extensions); --verify compares the
graph with the package's own forward. Artesa cuts
longer audio into chunks overlapping by the checkpoint's crossfade, as the
package's enhance() does, and a JSON file says how.

    python3 export_voice_isolator.py --out-dir ~/.local/share/artesa/models
"""
import argparse
import hashlib
import json
import math
import os
import sys
import types
import urllib.request
from pathlib import Path

REPO = "https://huggingface.co/inworld/voice-isolator/resolve/9b0285b3fe8403aa8e2f1dbb2165a80a4294c970/"
FILE = "denoiser.safetensors"
SHA = "647335a6aeb4dc706b895532c209d51e0e84a4849d17b339f00d4392a050ae53"
ID = "voice-isolator"


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


def fetch(url, path):
    if not path.exists():
        def hook(blocks, size, total):
            if total > 0 and blocks % 256 == 0:
                progress(0.05 + 0.35 * min(1.0, blocks * size / total), f"downloading {path.name}")
        urllib.request.urlretrieve(url, str(path) + ".part", hook)
        os.replace(str(path) + ".part", path)
    return path


def import_package():
    """The isolator's modules without its audio I/O (torchaudio is not needed to export)."""
    if "torchaudio" not in sys.modules:
        try:
            import torchaudio  # noqa: F401
        except Exception:  # missing, or built for another torch
            sys.modules["torchaudio"] = types.ModuleType("torchaudio")
    from inworld.voice_isolation import isolator, model  # noqa: E402
    return isolator, model


SCAN_OP = "ai.onnx.contrib::ArtesaSelectiveScan"


def patch_scan(scan_module):
    """Replace the package's selective scan by one exportable node (same result in torch)."""
    import torch

    original = scan_module.selective_scan

    class Scan(torch.autograd.Function):
        @staticmethod
        def forward(ctx, u, delta, a, b, c, d, z):
            return original(u, delta, a, b, c, d, z)[0]

        @staticmethod
        def symbolic(g, u, delta, a, b, c, d, z):
            out = g.op(SCAN_OP, u, delta, a, b, c, d, z)
            out.setType(u.type())
            return out

    def selective_scan(u, delta, a, b, c, d, z=None, state=None):
        if state is not None or z is None:
            return original(u, delta, a, b, c, d, z, state)
        f = lambda t: t.float().contiguous()
        return Scan.apply(f(u), f(delta), f(a), f(b), f(c), f(d), f(z)), None

    scan_module.selective_scan = selective_scan


def scan_numpy(u, delta, a, b, c, d, z):
    """The op in NumPy, for verifying with onnxruntime-extensions: y_t = c_t . h_t + d u_t, gated by silu(z)."""
    import numpy as np

    B, T, C = u.shape
    h = np.zeros((B, C, a.shape[-1]), np.float32)
    y = np.empty((B, T, C), np.float32)
    for t in range(T):
        h = np.exp(delta[:, t, :, None] * a[None]) * h + (delta[:, t] * u[:, t])[..., None] * b[:, t, None, :]
        y[:, t] = (h * c[:, t, None, :]).sum(-1)
    y = y + u * d
    return (y * (z / (1 + np.exp(-z)))).astype(np.float32)


class Exportable:
    """The network's forward with its STFT, iSTFT and complex products in real arithmetic."""

    @staticmethod
    def build(net, length):
        import torch
        import torch.nn as nn
        import torch.nn.functional as F

        cfg = net.config
        n_fft, hop = cfg.n_fft, cfg.hop_length
        bins = n_fft // 2 + 1
        frames = 1 + length // hop
        win = torch.hann_window(n_fft, dtype=torch.float64)
        n = torch.arange(n_fft, dtype=torch.float64)
        k = torch.arange(bins, dtype=torch.float64)
        ang = 2 * math.pi * k[:, None] * n[None, :] / n_fft            # (bins, n_fft)
        # analysis: re = sum x w cos, im = -sum x w sin
        a_re = (torch.cos(ang) * win[None]).float()[:, None]
        a_im = (-torch.sin(ang) * win[None]).float()[:, None]
        # synthesis (irfft, imaginary parts of DC and Nyquist ignored), windowed
        c = torch.full((bins,), 2.0, dtype=torch.float64)
        c[0] = 1.0
        c[-1] = 1.0
        s_re = (c[:, None] * torch.cos(ang) / n_fft * win[None]).float()[:, None]
        s_im = (-c[:, None] * torch.sin(ang) / n_fft * win[None]).float()[:, None]
        s_im[0] = 0
        s_im[-1] = 0
        # window-square envelope of the overlap-add, as torch.istft divides by it
        total = n_fft + hop * (frames - 1)
        env = torch.zeros(total, dtype=torch.float64)
        for t in range(frames):
            env[t * hop:t * hop + n_fft] += win * win
        pad = n_fft // 2
        inv_env = (1.0 / env[pad:pad + length].clamp(min=1e-11)).float()

        class Mod(nn.Module):
            def __init__(s):
                super().__init__()
                s.net = net
                s.register_buffer("a_re", a_re)
                s.register_buffer("a_im", a_im)
                s.register_buffer("s_re", s_re)
                s.register_buffer("s_im", s_im)
                s.register_buffer("inv_env", inv_env)

            def forward(s, audio):
                m = s.net
                x = F.pad(audio[:, None], (pad, pad), mode="reflect")    # (B, 1, L + n_fft)
                re = F.conv1d(x, s.a_re, stride=hop)                     # (B, bins, T)
                im = F.conv1d(x, s.a_im, stride=hop)
                # encode: components (B, T, bins, 2)
                comp = torch.stack([re, im], -1).permute(0, 2, 1, 3)
                feats = torch.stack([enc(comp[:, :, a:b].flatten(2)) for (a, b), enc in zip(m.edges, m.encoders)], 1)
                feats = feats + m.band_embedding[None, :, None]
                if m.config.lookahead_frames_choices:
                    feats = feats + m.lookahead_embedding(m.lookahead_index)[None, None, None]
                film = m.film()
                for i, block in enumerate(m.blocks):
                    feats = block(feats, False)
                    if film is not None:
                        feats = feats * (1 + film[i, 0]) + film[i, 1]
                raw = m.denoise_decoder(feats)                           # (B, bins, T, 4)
                mr = 2 * torch.tanh(raw[..., 0])
                mi = 2 * torch.tanh(raw[..., 1])
                comps = torch.tanh(raw[..., 2:])
                norm = torch.sqrt((comps * comps).sum(-1, keepdim=True)).clamp(min=1)
                mag = torch.sqrt(re * re + im * im)
                rc = comps / norm * (m.config.correction_bound * mag)[..., None]
                cr = re * mr - im * mi + rc[..., 0]
                ci = re * mi + im * mr + rc[..., 1]
                y = F.conv_transpose1d(cr, s.s_re, stride=hop) + F.conv_transpose1d(ci, s.s_im, stride=hop)
                y = y[:, 0, pad:pad + audio.shape[-1]] * s.inv_env
                return audio + y

        return Mod().eval()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out-dir", default=str(Path.home() / ".local" / "share" / "artesa" / "models"))
    ap.add_argument("--opset", type=int, default=17)
    ap.add_argument("--verify", action="store_true")
    ap.add_argument("--keep-checkpoint", action="store_true")
    ap.add_argument("--random", action="store_true", help="(tests) random weights with the default architecture")
    ap.add_argument("--chunk", type=float, default=None, help="(tests) chunk seconds")
    args = ap.parse_args()

    import torch

    out_dir = Path(args.out_dir).expanduser()
    out_dir.mkdir(parents=True, exist_ok=True)
    src = out_dir / f".src-{ID}"
    src.mkdir(exist_ok=True)
    progress(0.0, "loading the model code")
    isolator, modeling = import_package()
    from inworld.voice_isolation import scan as scan_module
    patch_scan(scan_module)
    if args.random:
        torch.manual_seed(0)
        net = modeling.VoiceIsolatorNetwork(modeling.VoiceIsolatorConfig()).eval()
        for p in net.parameters():  # the release initialises the last layers at zero: make them do something
            if p.dim() >= 1:
                p.data.add_(0.02 * torch.randn_like(p))
    else:
        ckpt = fetch(REPO + FILE, src / FILE)
        h = hashlib.sha256()
        with open(ckpt, "rb") as f:
            for b in iter(lambda: f.read(1 << 24), b""):
                h.update(b)
        if h.hexdigest() != SHA:
            raise SystemExit(f"{ckpt}: SHA-256 {h.hexdigest()}, expected {SHA}")
        net = isolator.load_model(str(ckpt), "cpu").float().eval()
    if not net.offline:
        raise SystemExit("this exporter handles the offline checkpoint only")
    chunk_s, overlap_s = net.default_window()
    if args.chunk:
        chunk_s = args.chunk
        overlap_s = min(overlap_s, chunk_s / 4)
    rate = net.config.sample_rate
    length = int(chunk_s * rate)
    overlap = int(overlap_s * rate)

    progress(0.45, "building the graph")
    mod = Exportable.build(net, length)
    audio = 0.1 * torch.randn(1, length)
    path = out_dir / f"{ID}.onnx"
    tmp = out_dir / f"{ID}.onnx.part"
    progress(0.5, "exporting to ONNX (this takes a few minutes)")
    with torch.no_grad():
        torch.onnx.export(mod, (audio,), str(tmp), input_names=["audio"], output_names=["voice"],
                          opset_version=args.opset, dynamo=False)
    if args.verify:
        import numpy as np
        import onnxruntime as ort

        progress(0.85, "verifying")
        from onnxruntime_extensions import PyCustomOpDef, get_library_path, onnx_op

        onnx_op(op_type="ArtesaSelectiveScan", inputs=[PyCustomOpDef.dt_float] * 7,
                outputs=[PyCustomOpDef.dt_float])(scan_numpy)
        o = ort.SessionOptions()
        o.register_custom_ops_library(get_library_path())
        o.enable_cpu_mem_arena = False
        sess = ort.InferenceSession(str(tmp), o, providers=["CPUExecutionProvider"])
        t = torch.arange(length) / rate
        tone = 0.2 * torch.sin(2 * math.pi * 220 * t) * (0.5 + 0.5 * torch.sin(2 * math.pi * 3 * t))
        for name, x in (("noise", 0.1 * torch.randn(1, length)), ("tone+noise", (tone + 0.02 * torch.randn(length))[None])):
            with torch.no_grad():
                want = net(x).numpy()
                mine = mod(x).numpy()
            got = sess.run(None, {"audio": x.numpy()})[0]
            r1 = np.abs(mine - want).max() / max(np.abs(want).max(), 1e-12)
            r2 = np.abs(got - want).max() / max(np.abs(want).max(), 1e-12)
            print(f"  verify {name}: graph in torch {r1:.2e}, onnxruntime {r2:.2e}", flush=True)
            if r1 > 1e-4 or r2 > 1e-3:
                raise SystemExit("verification failed")
        del sess
    os.replace(tmp, path)
    meta = {
        "id": ID, "kind": "wave", "title": "Voice isolation (Inworld Voice Isolator v1)", "license": "Apache-2.0",
        "file": path.name, "sample_rate": rate, "channels": 1, "segment": length, "overlap": overlap,
        "input": "audio", "output": "voice", "custom_ops": ["ArtesaSelectiveScan"],
        "random_weights": bool(args.random),
    }
    (out_dir / f"{ID}.json").write_text(json.dumps(meta, indent=1))
    if not args.keep_checkpoint and not args.random:
        (src / FILE).unlink(missing_ok=True)
    progress(1.0, f"done: {path} ({path.stat().st_size / 1e6:.0f} MB)")


if __name__ == "__main__":
    sys.exit(main())
