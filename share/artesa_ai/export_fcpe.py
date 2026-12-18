#!/usr/bin/env python3
"""Artesa: export FCPE (Fast Context-based Pitch Estimation) to ONNX.

FCPE (torchfcpe 0.0.4, MIT, Copyright 2023 CN_ChiTu) comes with its weights
inside the pip package. The mel front end and the network become one graph:

    input   audio     [1, N]          mono, 16 kHz
    output  salience  [1, T, 360]     pitch salience per 10 ms frame, 32.70..1975.5 Hz

Artesa decodes the salience (local argmax, voicing threshold) in C++. The
front end is torchfcpe's MelModule written with a DFT convolution, so the
graph has no STFT operator; it is checked against torchfcpe here.

    python3 export_fcpe.py --out-dir ~/.local/share/artesa/models
"""
import argparse
import json
import math
import sys
from pathlib import Path

import numpy as np
import torch


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


class Graph(torch.nn.Module):
    """16 kHz audio -> torchfcpe's mel -> CFNaiveMelPE latent."""

    def __init__(self, infer):
        super().__init__()
        mel = infer.wav2mel.mel_extractor
        self.n_fft = mel.n_fft
        self.win = mel.win_size
        self.hop = mel.hop_length
        self.clip = mel.clip_val
        assert self.n_fft == self.win, "FCPE's n_fft and window differ"
        window = torch.hann_window(self.win, dtype=torch.float64)
        k = torch.arange(self.n_fft // 2 + 1, dtype=torch.float64)[:, None]
        n = torch.arange(self.n_fft, dtype=torch.float64)[None, :]
        ang = 2 * math.pi * k * n / self.n_fft
        self.register_buffer("cos", (torch.cos(ang) * window).float()[:, None, :])
        self.register_buffer("sin", (-torch.sin(ang) * window).float()[:, None, :])
        self.register_buffer("mel_basis", mel.mel_basis.detach().clone().float())
        self.model = infer.model

    def forward(self, audio):
        pad_left = (self.win - self.hop) // 2
        pad_right = (self.win - self.hop + 1) // 2
        y = torch.nn.functional.pad(audio.unsqueeze(1), (pad_left, pad_right), mode="reflect")
        re = torch.nn.functional.conv1d(y, self.cos, stride=self.hop)
        im = torch.nn.functional.conv1d(y, self.sin, stride=self.hop)
        spec = torch.sqrt(re * re + im * im + 1e-9)        # [1, F, T]
        mel = torch.matmul(self.mel_basis, spec)            # [1, M, T]
        mel = torch.log(torch.clamp(mel, min=self.clip))
        # torchfcpe makes N // hop + 1 frames: the front end gives one fewer,
        # so it repeats the last one (the attention is global: it matters)
        mel = torch.cat((mel, mel[:, :, -1:]), dim=2)
        return self.model(mel.transpose(1, 2))              # [1, N // hop + 1, 360]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--model", default="pitch-fcpe")
    args, _ = ap.parse_known_args()
    out_dir = Path(args.out_dir).expanduser()
    out_dir.mkdir(parents=True, exist_ok=True)

    progress(0.05, "loading FCPE")
    import torchfcpe
    infer = torchfcpe.spawn_bundled_infer_model(device="cpu")
    infer.eval()
    cfg = infer.args_dict
    sr = int(cfg["mel"]["sr"])
    hop = int(cfg["mel"]["hop_size"])
    graph = Graph(infer).eval()

    progress(0.2, "checking the front end against torchfcpe")
    g = torch.Generator().manual_seed(1)
    t = torch.arange(3 * sr) / sr
    test = (0.4 * torch.sin(2 * math.pi * 220 * t * (1 + 0.1 * t)) + 0.01 * torch.randn(len(t), generator=g)).float()[None]
    with torch.no_grad():
        ref = infer.model(infer.wav2mel(test[..., None], sr))      # torchfcpe (fixes the frame count)
        got = graph(test)
    n = min(ref.shape[1], got.shape[1])
    diff = (ref[:, :n] - got[:, :n]).abs().max().item()
    print(f"front end vs torchfcpe: max abs diff {diff:.2e} over {n} frames")
    if diff > 1e-3:
        raise SystemExit("the exported front end does not match torchfcpe")

    progress(0.4, "exporting to ONNX")
    onnx_path = out_dir / f"{args.model}.onnx"
    torch.onnx.export(graph, (test,), str(onnx_path), input_names=["audio"], output_names=["salience"],
                      dynamic_axes={"audio": {1: "samples"}, "salience": {1: "frames"}}, opset_version=17,
                      dynamo=False)

    progress(0.8, "checking the ONNX graph")
    try:
        import onnxruntime as ort
        s = ort.InferenceSession(str(onnx_path), providers=["CPUExecutionProvider"])
        o = s.run(["salience"], {"audio": test.numpy()})[0]
        d = float(np.abs(o - got.numpy()).max())
        print(f"ONNX Runtime vs PyTorch: max abs diff {d:.2e}")
        if d > 1e-3:
            raise SystemExit("the ONNX graph does not match PyTorch")
    except ImportError:
        print("(onnxruntime not installed here: the graph is checked by Artesa)")

    m = cfg["model"]
    meta = {
        "id": args.model, "kind": "fcpe",
        "title": "FCPE pitch estimation (torchfcpe 0.0.4)",
        "license": "MIT (CN_ChiTu)",
        "file": onnx_path.name, "input": "audio", "output": "salience",
        "sample_rate": sr, "hop": hop, "win": int(cfg["mel"]["win_size"]),
        "f0_min": float(m["f0_min"]), "f0_max": float(m["f0_max"]),
        "bins": int(m["out_dims"]), "threshold": 0.006,
    }
    (out_dir / f"{args.model}.json").write_text(json.dumps(meta, indent=1))
    progress(1.0, "ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
