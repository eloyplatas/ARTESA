#!/usr/bin/env python3
"""Artesa: run a prepared transformers separation model (export_hf_separator.py) over a whole signal.

Called by Artesa, in Artesa's Python environment, from the model's folder:

    python run.py --model-dir DIR --input IN --output OUT --channels C --frames N --segment L --step S

IN holds C x N float32 samples (planar, the model's rate); OUT gets stems x C x N. Segments of L samples
every S·L, the signal reflected L - S·L out on each side, fades of L/10: the demix() of ZFTurbo's
Music-Source-Separation-Training (utils/model_utils.py), as Artesa does for its ONNX models.
Prints "PROGRESS <0..1>" lines.
"""
import argparse
import os
import sys

import numpy as np


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--model-dir", required=True)
    ap.add_argument("--input", required=True)
    ap.add_argument("--output", required=True)
    ap.add_argument("--channels", type=int, required=True)
    ap.add_argument("--frames", type=int, required=True)
    ap.add_argument("--segment", type=int, required=True)
    ap.add_argument("--step", type=float, default=0.5)
    args = ap.parse_args()

    import torch
    from transformers import AutoModel

    torch.set_num_threads(max(1, os.cpu_count() or 1))
    model = AutoModel.from_pretrained(args.model_dir, trust_remote_code=True, torch_dtype=torch.float32).eval()

    C, N, L = args.channels, args.frames, args.segment
    x = np.fromfile(args.input, dtype=np.float32, count=C * N).reshape(C, N)
    hop = max(1, int(L * args.step))
    border = L - hop
    wide = N > 2 * border and border > 0
    if wide:
        x = np.pad(x, ((0, 0), (border, border)), mode="reflect")
    M = x.shape[1]
    fade = L // 10
    fin, fout = np.linspace(0, 1, fade), np.linspace(1, 0, fade)
    nseg = max(1, (M - L + hop - 1) // hop + 1)
    acc = None
    wsum = np.zeros(M, dtype=np.float64)
    print("PROGRESS 0.0", flush=True)
    with torch.no_grad():
        for k in range(nseg):
            s = k * hop
            seg = x[:, s:s + L]
            n = seg.shape[1]
            if n < L:
                seg = np.pad(seg, ((0, 0), (0, L - n)), mode="reflect" if n > L // 2 else "constant")
            y = model(raw_audio=torch.from_numpy(np.ascontiguousarray(seg))[None])
            y = (y if torch.is_tensor(y) else y[0])[0].float().numpy()  # (stems, C, L)
            if acc is None:
                acc = np.zeros((y.shape[0], C, M), dtype=np.float32)
            wt = np.ones(L)
            if k > 0:
                wt[:fade] = fin
            if k < nseg - 1:
                wt[L - fade:] = fout
            acc[:, :, s:s + n] += (y[:, :, :n] * wt[:n]).astype(np.float32)
            wsum[s:s + n] += wt[:n]
            print(f"PROGRESS {(k + 1) / nseg:.4f}", flush=True)
    off = border if wide else 0
    w = wsum[off:off + N]
    out = acc[:, :, off:off + N] / np.where(w > 0, w, 1.0).astype(np.float32)
    out.astype(np.float32).tofile(args.output)
    return 0


if __name__ == "__main__":
    sys.exit(main())
