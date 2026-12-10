#!/usr/bin/env python3
"""Artesa: prepare a Hugging Face "transformers" separation model that Artesa runs with PyTorch.

Some models are published as transformers code with their weights (trust_remote_code) and do their STFT,
complex mask and iSTFT inside the network, which ONNX cannot hold. Artesa runs those in its own Python
environment instead: this script downloads the model's files at a fixed revision into
<models dir>/<id>/, copies the runner (run_hf_separator.py) beside them, checks that the model loads and
separates a test chunk, and writes <models dir>/<id>.json (kind "python") for Artesa.

    python3 export_hf_separator.py --model stems-mini --out-dir ~/.local/share/artesa/models

Run by Artesa's "Prepare" button (share/artesa_ai/prepare.py).
"""
import argparse
import json
import os
import shutil
import sys
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent

# id: (repository, revision, files, stems in the network's output order, title, license)
MODELS = {
    "stems-mini": ("HiDolen/Mini-BS-RoFormer-V2-46.8M", "9f63f9da55c2fa77249198ad9e9509789a3b3350",
                   ["config.json", "configuration_bs_roformer.py", "modeling_bs_roformer.py", "model.safetensors"],
                   ["bass", "drums", "other", "vocals"],
                   "4 stems, light (Mini-BS-RoFormer V2, HiDolen)", "CC BY-NC 4.0 (non-commercial)"),
}


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


def fetch(url, path, lo, hi):
    if path.exists():
        return
    progress(lo, f"downloading {path.name}")

    def hook(blocks, size, total):
        if total > 0 and blocks % 256 == 0:
            progress(lo + (hi - lo) * min(1.0, blocks * size / total), f"downloading {path.name}")

    urllib.request.urlretrieve(url, str(path) + ".part", hook)
    os.replace(str(path) + ".part", path)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--model", required=True, choices=list(MODELS))
    ap.add_argument("--out-dir", default=str(Path.home() / ".local" / "share" / "artesa" / "models"))
    ap.add_argument("--local-dir", default=None, help="(tests) copy the model's files from here instead of downloading")
    args = ap.parse_args()

    repo, rev, files, stems, title, license_ = MODELS[args.model]
    out_dir = Path(args.out_dir).expanduser()
    dst = out_dir / args.model
    dst.mkdir(parents=True, exist_ok=True)
    for i, f in enumerate(files):
        if args.local_dir:
            shutil.copy(Path(args.local_dir) / f, dst / f)
        else:
            fetch(f"https://huggingface.co/{repo}/resolve/{rev}/{f}", dst / f,
                  0.05 + 0.6 * i / len(files), 0.05 + 0.6 * (i + 1) / len(files))
    shutil.copy(HERE / "run_hf_separator.py", dst / "run.py")

    progress(0.7, "loading the model")
    try:
        import torch
        from transformers import AutoModel
    except ImportError as e:
        raise SystemExit(f"missing Python package: {e}")
    model = AutoModel.from_pretrained(str(dst), trust_remote_code=True, torch_dtype=torch.float32).eval()
    cfg = model.config
    rate = int(getattr(cfg, "sample_rate", 44100))
    channels = int(getattr(cfg, "num_channels", getattr(cfg, "audio_channels", 2)))
    segment = int(getattr(cfg, "wave_chunk_size", 0) or getattr(cfg, "chunk_size", 0) or 352800)

    progress(0.8, "testing the model")
    with torch.no_grad():
        y = model(raw_audio=0.01 * torch.randn(1, channels, segment))
    y = y if torch.is_tensor(y) else y[0]
    if tuple(y.shape) != (1, len(stems), channels, segment):
        raise SystemExit(f"unexpected output {tuple(y.shape)}, expected {(1, len(stems), channels, segment)}")

    meta = {
        "id": args.model, "kind": "python", "title": title, "license": license_, "file": args.model,
        "python": sys.executable, "runner": "run.py", "sample_rate": rate, "channels": channels,
        "segment": segment, "step": 0.5, "target": stems[0], "stems": stems, "residual": "",
        "random_weights": bool(args.local_dir),
    }
    (out_dir / f"{args.model}.json").write_text(json.dumps(meta, indent=1))
    progress(1.0, f"done: {dst}")


if __name__ == "__main__":
    sys.exit(main())
