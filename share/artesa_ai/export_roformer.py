#!/usr/bin/env python3
"""Artesa: export a Mel-Band / Band-Split RoFormer restoration model to ONNX.

The network between its STFT and its iSTFT becomes one ONNX graph (the STFT,
the segmenting and the overlap-add run in Artesa, in C++):

    input   mix_spec    [1, 2C, F, T]   STFT, complex as channels (L re, L im, R re, R im)
    output  stems_spec  [1, 2C, F, T]   the target stem's STFT, same layout

and a JSON file describes how to run it (rate, channels, segment, overlap,
n_fft, hop). Run by Artesa's "Prepare" button (share/artesa_ai/prepare.py);
by hand:

    python3 export_roformer.py --model denoise --out-dir ~/.local/share/artesa/models

The Core class (the graph) is taken from @audio/neural-separate's
scripts/export-roformer.py, MIT License, Copyright 2026 Dmitry Iv. and audiojs
contributors (https://github.com/audiojs), which runs ZFTurbo's
Music-Source-Separation-Training models/bs_roformer code (MIT, Copyright 2024
Roman Solovyev). Changes for Artesa: more models, the target stem by name,
the segment and overlap from each model's own config, a JSON description,
and --random for testing the export without the weights.
"""
import argparse
import gc
import json
import math
import os
import sys
import urllib.request
from pathlib import Path

REPO = "https://raw.githubusercontent.com/ZFTurbo/Music-Source-Separation-Training/bb773113b6c897491f163dc798f12287b333639f/"
ZF = "https://github.com/ZFTurbo/Music-Source-Separation-Training/releases/download/v.1.0.7/"
HF = "https://huggingface.co/"
MIRLAB = "https://github.com/openmirlab/mdxnet-infer/releases/download/weights-drumsep-v1/"

# id: (checkpoint URL, SHA-256 or None, config (path in REPO or URL), class, title, license)
MODELS = {
    # stem separation (Region > Separate Stems)
    "stems-bs-roformer-sw": (HF + "enerjazzer/BS-ROFO-SW-Fixed/resolve/a443a2985534b3bc815ef54a5d446c6a0390f974/BS-Rofo-SW-Fixed.ckpt", None,
                             HF + "enerjazzer/BS-ROFO-SW-Fixed/resolve/a443a2985534b3bc815ef54a5d446c6a0390f974/BS-Rofo-SW-Fixed.yaml",
                             "BSRoformer", "6 stems (BS-RoFormer SW, jarredou)", "CC BY-NC-SA 4.0 (non-commercial)"),
    "stems-deux": (HF + "becruily/mel-band-roformer-deux/resolve/402dd9a19baaed8c6f1b54458ce6ae2ae19f354e/becruily_deux.ckpt", None,
                   HF + "becruily/mel-band-roformer-deux/resolve/402dd9a19baaed8c6f1b54458ce6ae2ae19f354e/config_deux_becruily.yaml",
                   "MelBandRoformer", "Vocals / instrumental (Mel-Band RoFormer deux, becruily)", "CC BY-NC 4.0 (non-commercial)"),
    "stems-guitar": (HF + "becruily/mel-band-roformer-guitar/resolve/e9624f565871f933ac48b7b2af3fbadf763bf438/becruily_guitar.ckpt", None,
                     HF + "becruily/mel-band-roformer-guitar/resolve/e9624f565871f933ac48b7b2af3fbadf763bf438/config_guitar_becruily.yaml",
                     "MelBandRoformer", "Guitar (Mel-Band RoFormer, becruily)", "no license stated (personal use)"),
    "stems-drumsep": (MIRLAB + "aufr33-jarredou_DrumSep_model_mdx23c_ep_141_sdr_10.8059.ckpt",
                      "d2a4aa53eb584d21eead358a4e66d1882ad182911be018f052b5da73be9096d0",
                      MIRLAB + "aufr33-jarredou_DrumSep_model_mdx23c_ep_141_sdr_10.8059.yaml",
                      "MDX23C", "Drum parts (DrumSep MDX23C, aufr33 and jarredou)", "no license stated (personal use)"),
    # restoration (Audio > Restore)
    "denoise": (ZF + "denoise_mel_band_roformer_aufr33_sdr_27.9959.ckpt", None,
                ZF + "model_mel_band_roformer_denoise.yaml", "MelBandRoformer",
                "Music denoise (Mel-Band RoFormer, aufr33)", "MIT"),
    "denoise-aggr": (ZF + "denoise_mel_band_roformer_aufr33_aggr_sdr_27.9768.ckpt", None,
                     ZF + "model_mel_band_roformer_denoise.yaml", "MelBandRoformer",
                     "Music denoise, aggressive (Mel-Band RoFormer, aufr33)", "MIT"),
    "dereverb": ("https://huggingface.co/anvuew/dereverb_mel_band_roformer/resolve/main/dereverb_mel_band_roformer_anvuew_sdr_19.1729.ckpt", None,
                 "https://huggingface.co/anvuew/dereverb_mel_band_roformer/resolve/main/dereverb_mel_band_roformer_anvuew.yaml",
                 "MelBandRoformer", "De-reverb (Mel-Band RoFormer, anvuew)", "GPL-3.0"),
    "dereverb-room": ("https://huggingface.co/anvuew/dereverb_room/resolve/0b85f5b80b7f779b2dfe80f33a1b35b38af9376d/dereverb_room_anvuew_sdr_13.7432.ckpt",
                      "2edec521f09e26341c1923dc82c8c52dbc86478b42b9999f679535743c970cb3",
                      "https://huggingface.co/anvuew/dereverb_room/resolve/0b85f5b80b7f779b2dfe80f33a1b35b38af9376d/dereverb_room_anvuew.yaml",
                      "BSRoformer", "Voice de-reverb, rooms (BS-RoFormer, anvuew)", "GPL-3.0"),
}
SEGMENT = 352800  # set from the config by main()
STEMS = [0]       # the mask estimators (stems) exported, in order; set by main()


class Attr(dict):
    """A config as nested attributes (what the MDX23C code reads: config.model.num_channels ...)"""
    __getattr__ = dict.__getitem__

    @staticmethod
    def of(v):
        if isinstance(v, dict):
            return Attr({k: Attr.of(x) for k, x in v.items()})
        return v


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


def fetch(url, path):
    if not path.exists():
        progress(0.05, f"downloading {url}")
        def hook(blocks, size, total):
            if total > 0 and blocks % 256 == 0:
                progress(0.05 + 0.45 * min(1.0, blocks * size / total), f"downloading {path.name}")
        urllib.request.urlretrieve(url, str(path) + ".part", hook)
        os.replace(str(path) + ".part", path)
    return path


def load(src, name, local_config=None, random=False):
    """The model with its weights (or random ones with --random): model code, config and checkpoint fetched once."""
    import hashlib
    import torch
    import yaml

    pkg = src / "roformer_code" / "models" / "bs_roformer"
    pkg.mkdir(parents=True, exist_ok=True)
    (pkg.parent / "__init__.py").touch()
    (pkg / "__init__.py").touch()
    code_dir = os.environ.get("ARTESA_ROFORMER_CODE")  # a local checkout, for offline tests
    url, sha, config, cls, _, _ = MODELS[name]
    files = ["models/bs_roformer/" + f for f in ("mel_band_roformer.py", "bs_roformer.py", "attend.py")]
    if cls == "MDX23C":
        files.append("models/mdx23c_tfc_tdf_v3.py")
    for f in files:
        dst = src / "roformer_code" / f
        if code_dir:
            dst.write_text((Path(code_dir) / f).read_text())
        else:
            fetch(REPO + f, dst)
    if cls == "MDX23C":
        # the one import from the training code: the stems the network outputs
        p = src / "roformer_code" / "models" / "mdx23c_tfc_tdf_v3.py"
        p.write_text(p.read_text().replace(
            "from utils.model_utils import prefer_target_instrument",
            "def prefer_target_instrument(config):\n"
            "    t = config.training.get('target_instrument')\n"
            "    return [t] if t else list(config.training.instruments)"))
    sys.path.insert(0, str(src / "roformer_code"))
    sys.dont_write_bytecode = True

    class Loader(yaml.SafeLoader): pass  # the configs' resolutions are a !!python/tuple
    Loader.add_constructor("tag:yaml.org,2002:python/tuple", lambda l, n: tuple(l.construct_sequence(n)))
    if local_config:
        cfg_text = Path(local_config).read_text()
    else:
        cfg_text = fetch(config if "://" in config else REPO + config, src / Path(config).name).read_text()
    cfg = yaml.load(cfg_text, Loader=Loader)
    if cls == "MDX23C":
        from models.mdx23c_tfc_tdf_v3 import TFC_TDF_net
        model = TFC_TDF_net(Attr.of(cfg))
        a = cfg["audio"]
        # what the helpers below read from a RoFormer: MDX23C's STFT is torch.stft with a periodic Hann window
        model.stft_kwargs = dict(n_fft=a["n_fft"], hop_length=a["hop_length"], win_length=a["n_fft"], normalized=False)
        model.stft_window_fn = lambda n=a["n_fft"]: torch.hann_window(n)
        model.audio_channels = a["num_channels"]
    else:
        from models.bs_roformer.mel_band_roformer import MelBandRoformer
        from models.bs_roformer.bs_roformer import BSRoformer
        model = {"MelBandRoformer": MelBandRoformer, "BSRoformer": BSRoformer}[cls](**cfg["model"])
    if not random:
        ckpt = fetch(url, src / Path(url).name)
        if sha:
            h = hashlib.sha256()
            with open(ckpt, "rb") as f:
                for b in iter(lambda: f.read(1 << 24), b""):
                    h.update(b)
            if h.hexdigest() != sha:
                raise SystemExit(f"{ckpt}: SHA-256 {h.hexdigest()}, expected {sha}")
        state = torch.load(ckpt, map_location="cpu", weights_only=True)
        model.load_state_dict(state.get("state_dict", state) if isinstance(state, dict) else state)
    return model.eval(), cfg


def stft(model, x):
    """The model's STFT: (B, C, L) -> (B, 2C, F, T), complex as channels."""
    import torch

    B, C, L = x.shape
    z = torch.view_as_real(torch.stft(x.reshape(-1, L), **model.stft_kwargs, window=model.stft_window_fn(), return_complex=True))
    return z.permute(0, 3, 1, 2).reshape(B, 2 * C, z.shape[1], z.shape[2])


def istft(model, y, length):
    """(B, 2·S·C, F, T) -> (B, S, C, L)"""
    import torch

    B, _, Fr, T = y.shape
    y = torch.view_as_complex(y.reshape(-1, 2, Fr, T).permute(0, 2, 3, 1).contiguous())
    x = torch.istft(y, **model.stft_kwargs, window=model.stft_window_fn(), length=length)
    return x.reshape(B, -1, model.audio_channels, length)


def bands(model):
    """(frequencies, (f·S + s) of each band's pairs, bands in order, frequencies per band): Mel-Band RoFormer's
    overlapping mel bands, BS-RoFormer's contiguous ones"""
    S = model.audio_channels
    if hasattr(model, "freq_indices"):
        return model.num_bands_per_freq.numel(), model.freq_indices.tolist(), model.num_freqs_per_band.tolist()
    nf = [d // (2 * S) for d in model.band_split.dim_inputs]
    return sum(nf), list(range(sum(nf) * S)), nf


def groups(widths, slack=1.3):
    """Contiguous runs of bands whose widest is at most `slack` times their narrowest: [(first, last + 1, widest)]"""
    out, b0 = [], 0
    for b in range(1, len(widths) + 1):
        if b == len(widths) or max(widths[b0:b + 1]) > slack * min(widths[b0:b + 1]):
            out.append((b0, b, max(widths[b0:b])))
            b0 = b
    return out


class Core:
    """The model's forward between its STFT and its iSTFT, for the GPU (the module docstring says how)."""

    @staticmethod
    def build(model, T):
        import torch
        import torch.nn as nn
        import torch.nn.functional as F

        f64 = torch.float64
        S = model.audio_channels
        Fq, fi, nf = bands(model)
        widths = [2 * n * S for n in nf]                            # a band's input: its (f, s) pairs, re and im
        G = groups(widths)
        lin = torch.matmul
        # every tensor under WebGPU's default storage binding (128 MiB, maxStorageBufferBindingSize): onnxruntime
        # 1.30's WebGPU Softmax over a larger one came out wrong one run in two (36 dB from the CPU's at 307 MB, right
        # at 123 MB), so a transformer runs on as many sequences at a time as keep its largest, the attention's
        # scores (heads × n × n) or its feed-forward's hidden layer (n × 4·dim), under 100 MB
        BUDGET = 100e6

        def sliced(f, x):
            per = max(f.biggest(x.shape[1]), 1)
            size = max(1, int(BUDGET // per))
            return torch.cat([f(x[i:i + size]) for i in range(0, x.shape[0], size)]) if size < x.shape[0] else f(x)

        rot = lambda n, emb: emb(emb.get_seq_pos(n, device="cpu", dtype=torch.float32))  # (n, dh) interleaved

        def rms(m):
            return (m.gamma.detach().double() * m.scale)

        class Mod(nn.Module):
            def __init__(s):
                super().__init__()
                # the STFT as columns: E[t, (f·S + s)·2 + c], and a zero column past them (index Fq·S·2)
                pos = []                                            # each band's input columns, in its order
                o = 0
                for n in nf:
                    pos.append([fi[k] * 2 + c for k in range(o, o + n * S) for c in range(2)])
                    o += n * S
                zero = Fq * S * 2
                bs = model.band_split.to_features
                s.split_idx, s.split_w, s.split_b = [], nn.ParameterList(), nn.ParameterList()
                for b0, b1, W in G:
                    idx = torch.full((b1 - b0, W), zero, dtype=torch.long)
                    w = torch.zeros(b1 - b0, W, bs[0][1].out_features, dtype=f64)
                    bias = torch.zeros(b1 - b0, 1, w.shape[2], dtype=f64)
                    for j, b in enumerate(range(b0, b1)):
                        norm, lin = bs[b][0], bs[b][1]
                        idx[j, :widths[b]] = torch.tensor(pos[b])
                        w[j, :widths[b]] = (lin.weight.detach().double() * rms(norm)[None]).T
                        bias[j, 0] = lin.bias.detach().double()
                    s.register_buffer(f"si{len(s.split_idx)}", idx)
                    s.split_idx.append(f"si{len(s.split_idx)}")
                    s.split_w.append(nn.Parameter(w.float(), requires_grad=False))
                    s.split_b.append(nn.Parameter(bias.float(), requires_grad=False))
                # transformers: time then frequency, per depth
                s.blocks = nn.ModuleList()
                for time, freq in model.layers:
                    s.blocks.append(nn.ModuleList([Block(time, T), Block(freq, len(nf))]))
                # BS-RoFormer's one norm after the transformers (Mel-Band RoFormer's end each transformer)
                fn = getattr(model, "final_norm", None)
                s.final = nn.Parameter(rms(fn).float(), requires_grad=False) if fn is not None else None
                # mask estimators (one per exported stem): each MLP's linear layers before the last batched over
                # bands (their shapes alike), the last by group, then GLU
                s.masks = nn.ModuleList([Mask(model.mask_estimators[k].to_freqs) for k in STEMS])
                col, cols = 0, {}
                for b0, b1, W in G:
                    for j, b in enumerate(range(b0, b1)):
                        for e in range(widths[b]):
                            cols.setdefault(pos[b][e], []).append(col + j * W + e)
                    col += (b1 - b0) * W
                # each output column's sources among the masks (at most two bands overlap), the zero column for none,
                # and its weight: 1 over the bands that cover it, 0 at DC
                i1 = torch.full((zero,), col, dtype=torch.long)
                i2 = torch.full((zero,), col, dtype=torch.long)
                wt = torch.zeros(zero)
                for o, src in cols.items():
                    assert len(src) <= 2, "three bands over one frequency"
                    i1[o] = src[0]
                    i2[o] = src[-1] if len(src) == 2 else col
                    wt[o] = 0 if o // (S * 2) == 0 and model.zero_dc else 1 / len(src)
                s.register_buffer("i1", i1)
                s.register_buffer("i2", i2)
                s.register_buffer("wt", wt)
                s.Fq, s.S = Fq, S

            def forward(s, mix_spec):
                Fq, S = s.Fq, s.S
                T_ = mix_spec.shape[3]
                # (1, 2S, F, T) -> E (T, F·S·2): [t, (f·S + s)·2 + c]
                E = mix_spec.reshape(S, 2, Fq, T_).permute(3, 2, 0, 1).reshape(T_, Fq * S * 2)
                Ez = torch.cat([E, torch.zeros(T_, 1, dtype=E.dtype)], 1)
                xs = []
                for k, name in enumerate(s.split_idx):
                    idx = getattr(s, name)                          # (nb, W)
                    x = Ez[:, idx].permute(1, 0, 2)                 # (nb, T, W)
                    x = x / x.norm(dim=-1, keepdim=True).clamp(min=1e-12)
                    xs.append(lin(x, s.split_w[k]) + s.split_b[k])
                x = torch.cat(xs, 0)                                # (B, T, D)
                for time, freq in s.blocks:
                    x = sliced(time, x)                             # sequences over time, one per band
                    x = sliced(freq, x.transpose(0, 1)).transpose(0, 1)  # over bands, one per frame
                if s.final is not None:
                    x = x / x.norm(dim=-1, keepdim=True).clamp(min=1e-12) * s.final
                e = E.reshape(T_, Fq, S, 2)
                er, ei = e[..., 0], e[..., 1]
                outs = []
                for mk in s.masks:
                    M = torch.cat([mk(x, T_), torch.zeros(T_, 1)], 1)   # (T, columns + 1)
                    m = ((M[:, s.i1] + M[:, s.i2]) * s.wt).reshape(T_, Fq, S, 2)  # (T, F, S, 2)
                    mr, mi = m[..., 0], m[..., 1]
                    out = torch.stack([er * mr - ei * mi, er * mi + ei * mr], -1)  # (T, F, S, 2)
                    outs.append(out.permute(2, 3, 1, 0).reshape(2 * S, Fq, T_))
                return torch.cat(outs, 0)[None]                         # (1, stems·2S, F, T)

        class Mask(nn.Module):
            """One stem's mask estimator: x (bands, T, D) -> its columns (T, columns)"""

            def __init__(s, me):
                super().__init__()
                ls = [[m for m in me[b][0] if isinstance(m, nn.Linear)] for b in range(len(nf))]
                s.mw = nn.ParameterList([nn.Parameter(torch.stack([l[i].weight.detach().T for l in ls]), requires_grad=False) for i in range(len(ls[0]) - 1)])
                s.mb = nn.ParameterList([nn.Parameter(torch.stack([l[i].bias.detach() for l in ls])[:, None], requires_grad=False) for i in range(len(ls[0]) - 1)])
                s.m2_w, s.m2_b = nn.ParameterList(), nn.ParameterList()
                for b0, b1, W in G:
                    H = ls[0][-1].in_features
                    w = torch.zeros(b1 - b0, H, 2 * W)
                    bias = torch.zeros(b1 - b0, 1, 2 * W)
                    for j, b in enumerate(range(b0, b1)):
                        l2 = ls[b][-1]
                        n = widths[b]
                        w[j, :, :n], w[j, :, W:W + n] = l2.weight.detach()[:n].T, l2.weight.detach()[n:].T
                        bias[j, 0, :n], bias[j, 0, W:W + n] = l2.bias.detach()[:n], l2.bias.detach()[n:]
                    s.m2_w.append(nn.Parameter(w, requires_grad=False))
                    s.m2_b.append(nn.Parameter(bias, requires_grad=False))

            def forward(s, x, T_):
                ms = []
                for k, (lo, hi, W) in enumerate(G):
                    h = x[lo:hi]
                    for w, b in zip(s.mw, s.mb):
                        h = torch.tanh(lin(h, w[lo:hi]) + b[lo:hi])  # (nb, T, H)
                    y = lin(h, s.m2_w[k]) + s.m2_b[k]               # (nb, T, 2W)
                    m = y[..., :W] * torch.sigmoid(y[..., W:])      # GLU
                    ms.append(m.permute(1, 0, 2).reshape(T_, (hi - lo) * W))
                return torch.cat(ms, 1)

        class Block(nn.Module):
            """One Transformer of the model (its layers and output norm) over sequences of n: x (batch, n, D)."""

            def __init__(s, tr, n):
                super().__init__()
                s.layers = nn.ModuleList()
                for attn, ff in tr.layers:
                    s.layers.append(nn.ModuleList([Attn(attn, n), FF(ff)]))
                s.out = None if isinstance(tr.norm, nn.Identity) else nn.Parameter(rms(tr.norm).float(), requires_grad=False)

            def biggest(s, n):
                """bytes of the largest tensor one sequence of n makes"""
                a, ff = s.layers[0]
                return 4 * max(a.h * n * n, n * ff.w1.shape[1], n * a.qkvg.shape[1])

            def forward(s, x):
                for attn, ff in s.layers:
                    x = attn(x) + x
                    x = ff(x) + x
                return x if s.out is None else x / x.norm(dim=-1, keepdim=True).clamp(min=1e-12) * s.out

        class Attn(nn.Module):
            def __init__(s, a, n):
                super().__init__()
                h, dh = a.heads, a.to_qkv.out_features // (3 * a.heads)
                g = rms(a.norm)[None]
                wq, wk, wv = (a.to_qkv.weight.detach().double() * g).reshape(3, h, dh, -1)
                # interleaved pairs -> halves, the same permutation of q's and k's features
                perm = torch.cat([torch.arange(0, dh, 2), torch.arange(1, dh, 2)])
                wq, wk = wq[:, perm] * a.scale, wk[:, perm]
                wg = a.to_gates.weight.detach().double() * g
                s.qkvg = nn.Parameter(torch.cat([wq.reshape(h * dh, -1), wk.reshape(h * dh, -1), wv.reshape(h * dh, -1), wg]).T.float(), requires_grad=False)
                s.gb = nn.Parameter(a.to_gates.bias.detach().float(), requires_grad=False)
                s.wo = nn.Parameter(a.to_out[0].weight.detach().T.float(), requires_grad=False)
                freqs = rot(n, a.rotary_embed).double()[:, perm]  # (n, dh)
                s.register_buffer("cos", freqs.cos().float())
                s.register_buffer("sin", freqs.sin().float())
                R = torch.zeros(dh, dh)                             # x @ R: (-x[half:], x[:half])
                R[torch.arange(dh // 2) + dh // 2, torch.arange(dh // 2)] = -1
                R[torch.arange(dh // 2), torch.arange(dh // 2) + dh // 2] = 1
                s.register_buffer("R", R)
                s.h, s.dh = h, dh

            def forward(s, x):
                Bt, n, _ = x.shape
                h, dh = s.h, s.dh
                x = x / x.norm(dim=-1, keepdim=True).clamp(min=1e-12)
                y = lin(x, s.qkvg)
                q, k, v = (y[..., i * h * dh:(i + 1) * h * dh].reshape(Bt, n, h, dh).transpose(1, 2) for i in range(3))
                gates = torch.sigmoid(y[..., 3 * h * dh:] + s.gb)  # (Bt, n, h)
                q = q * s.cos + torch.matmul(q, s.R) * s.sin
                k = k * s.cos + torch.matmul(k, s.R) * s.sin
                o = torch.matmul(torch.softmax(torch.matmul(q, k.transpose(-1, -2)), -1), v)  # (Bt, h, n, dh)
                o = o * gates.transpose(1, 2)[..., None]
                return lin(o.transpose(1, 2).reshape(Bt, n, h * dh), s.wo)

        class FF(nn.Module):
            def __init__(s, ff):
                super().__init__()
                norm, l1, _, _, l2, _ = ff.net
                s.w1 = nn.Parameter((l1.weight.detach().double() * rms(norm)[None]).T.float(), requires_grad=False)
                s.b1 = nn.Parameter(l1.bias.detach().float(), requires_grad=False)
                s.w2 = nn.Parameter(l2.weight.detach().T.float(), requires_grad=False)
                s.b2 = nn.Parameter(l2.bias.detach().float(), requires_grad=False)

            def forward(s, x):
                x = x / x.norm(dim=-1, keepdim=True).clamp(min=1e-12)
                return lin(F.gelu(lin(x, s.w1) + s.b1), s.w2) + s.b2

        return Mod().eval()


class MDXCore:
    """MDX23C (TFC-TDF v3, kuielab / ZFTurbo) between its STFT and its iSTFT: its forward without the two, the
    bins above dim_f cut on the way in and zero on the way out (as its own STFT class does)."""

    @staticmethod
    def build(model):
        import torch
        import torch.nn as nn

        class Mod(nn.Module):
            def __init__(s):
                super().__init__()
                s.m = model
                s.dim_f = model.config.audio.dim_f

            def forward(s, mix_spec):
                m = s.m
                _, C2, Fq, T_ = mix_spec.shape
                mix = x = m.cac2cws(mix_spec[:, :, :s.dim_f])
                first = x = m.first_conv(x)
                x = x.transpose(-1, -2)
                skips = []
                for block in m.encoder_blocks:
                    x = block.tfc_tdf(x)
                    skips.append(x)
                    x = block.downscale(x)
                x = m.bottleneck_block(x)
                for block in m.decoder_blocks:
                    x = block.upscale(x)
                    x = torch.cat([x, skips.pop()], 1)
                    x = block.tfc_tdf(x)
                x = x.transpose(-1, -2) * first
                x = m.cws2cac(m.final_conv(torch.cat([mix, x], 1)))       # (1, stems·2C, dim_f, T)
                x = x.reshape(m.num_target_instruments, C2, s.dim_f, T_)[STEMS]
                x = torch.cat([x, torch.zeros(len(STEMS), C2, Fq - s.dim_f, T_)], 2)
                return x.reshape(1, len(STEMS) * C2, Fq, T_)

        return Mod().eval()


def build_core(model, T):
    return MDXCore.build(model) if hasattr(model, "cac2cws") else Core.build(model, T)


def num_stems(model):
    return model.num_target_instruments if hasattr(model, "cac2cws") else len(model.mask_estimators)


def frames(model):
    import torch

    return stft(model, torch.zeros(1, model.audio_channels, SEGMENT)).shape[3]


def session(path):
    import onnxruntime as ort

    o = ort.SessionOptions()
    o.enable_cpu_mem_arena = False
    o.enable_mem_pattern = False
    return ort.InferenceSession(str(path), o, providers=["CPUExecutionProvider"])


def verify(model, run, label, tol, rate):
    """The stem rebuilt from run(spec) against the model's forward, on noise and on tones."""
    import numpy as np
    import torch

    C = model.audio_channels
    t = torch.arange(SEGMENT) / rate
    tone = sum(torch.sin(2 * math.pi * f * t) / k for k, f in enumerate((110, 220, 440, 880, 1760), 1))
    for name, mix in (("noise", 0.1 * torch.randn(1, C, SEGMENT)), ("tones", 0.2 * torch.stack([tone, 0.8 * tone][:C])[None])):
        with torch.no_grad():
            want = model(mix)
            want = (want[:, STEMS] if want.ndim == 4 else want[:, None]).numpy()   # (1, stems, C, L)
            got = istft(model, torch.as_tensor(run(stft(model, mix))), SEGMENT).numpy()
        want = want[..., :got.shape[-1]]
        rel = np.abs(got - want).max() / max(np.abs(want).max(), 1e-12)
        print(f"  verify {label} {name}: max|diff|/max|y| = {rel:.2e} " + ("OK" if rel < tol else "FAIL"), flush=True)
        if rel >= tol:
            raise SystemExit(f"{label}: verification failed ({rel:.2e} >= {tol})")


def main():
    global SEGMENT, STEMS
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--model", required=True, choices=list(MODELS))
    ap.add_argument("--out-dir", default=str(Path.home() / ".local" / "share" / "artesa" / "models"))
    ap.add_argument("--opset", type=int, default=17)
    ap.add_argument("--verify", action="store_true", help="compare the graph with the model's forward")
    ap.add_argument("--keep-checkpoint", action="store_true", help="keep the downloaded checkpoint")
    ap.add_argument("--local-config", default=None, help="(tests) a config file instead of the model's")
    ap.add_argument("--random", action="store_true", help="(tests) random weights, no checkpoint download")
    args = ap.parse_args()

    out_dir = Path(args.out_dir).expanduser()
    out_dir.mkdir(parents=True, exist_ok=True)
    src = out_dir / f".src-{args.model}"
    src.mkdir(exist_ok=True)
    progress(0.0, "loading the model code")
    try:
        model, cfg = load(src, args.model, args.local_config, args.random)
    except ImportError as e:
        raise SystemExit(f"missing Python package: {e}")
    audio = cfg.get("audio", {})
    SEGMENT = int(audio.get("chunk_size", SEGMENT))
    rate = int(audio.get("sample_rate", 44100))
    overlap = int(cfg.get("inference", {}).get("num_overlap", 2))
    training = cfg.get("training", {})
    instruments = list(training.get("instruments", []))
    target = training.get("target_instrument")
    S = num_stems(model)
    if target or S == 1:
        # one stem: the target (restoration models, single-instrument models); the rest of the mix is its residual
        target = target or (instruments[0] if instruments else "target")
        STEMS = [instruments.index(target) if (S > 1 and target in instruments) else 0]
        stems = [target]
        rest = [i for i in instruments if i != target]
        residual = rest[0] if len(rest) == 1 else "other"
    else:
        # every stem the network has, in its order
        STEMS = list(range(S))
        stems = instruments[:S] if len(instruments) >= S else [f"stem{i}" for i in range(S)]
        target, residual = stems[0], ""
    stems = [s.lower() for s in stems]
    residual = residual.lower()

    import torch

    progress(0.55, "building the graph")
    T = frames(model)
    core = build_core(model, T)
    spec = stft(model, torch.randn(1, model.audio_channels, SEGMENT))
    path = out_dir / f"{args.model}.onnx"
    tmp = out_dir / f"{args.model}.onnx.part"
    progress(0.65, "exporting to ONNX")
    with torch.no_grad():
        torch.onnx.export(core, (spec,), str(tmp), input_names=["mix_spec"], output_names=["stems_spec"],
                          opset_version=args.opset, dynamo=False)
    if args.verify:
        progress(0.8, "verifying")
        with torch.no_grad():
            verify(model, lambda s: core(s), "graph in torch", 1e-4, rate)
        s = session(tmp)
        verify(model, lambda x: s.run(None, {"mix_spec": x.numpy()})[0], "onnxruntime", 1e-3, rate)
        del s
        gc.collect()
    os.replace(tmp, path)
    kw = model.stft_kwargs
    meta = {
        "id": args.model, "kind": "roformer", "title": MODELS[args.model][4], "license": MODELS[args.model][5],
        "file": path.name, "sample_rate": rate, "channels": model.audio_channels, "segment": SEGMENT,
        "step": 1.0 / max(1, overlap), "n_fft": kw["n_fft"], "hop": kw["hop_length"],
        "win": kw.get("win_length") or kw["n_fft"], "frames": T, "freqs": spec.shape[2],
        "target": target.lower(), "stems": stems, "residual": residual, "random_weights": bool(args.random),
    }
    (out_dir / f"{args.model}.json").write_text(json.dumps(meta, indent=1))
    if not args.keep_checkpoint and not args.random:
        for f in src.glob("*.ckpt"):
            f.unlink()
    progress(1.0, f"done: {path} ({path.stat().st_size / 1e6:.0f} MB)")


if __name__ == "__main__":
    sys.exit(main())
