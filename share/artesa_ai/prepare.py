#!/usr/bin/env python3
"""Artesa: prepare an AI restoration model on this machine.

The models are published as PyTorch checkpoints. Artesa runs them with ONNX
Runtime, so each one is converted here, once:

  1. a Python environment of Artesa's own (~/.local/share/artesa/pyenv, made
     once, about 1 GB) with PyTorch for the CPU and the model's code;
  2. the model's exporter (export_*.py beside this file), which downloads the
     original weights from their authors' pages, writes <id>.onnx and <id>.json
     into Artesa's models folder, and deletes the checkpoint again.

    python3 prepare.py --model voice-isolator
    python3 prepare.py --list

Prints "PROGRESS <0..1> <text>" lines for Artesa's progress bar; exit code 0
on success. Nothing is installed outside ~/.local/share/artesa.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local" / "share") / "artesa"
ENV = DATA / "pyenv"
TORCH_INDEX = "https://download.pytorch.org/whl/cpu"
BASE = ["numpy", "onnx", "pyyaml", "einops", "beartype", "rotary-embedding-torch", "librosa", "safetensors"]

# id: (exporter, exporter arguments, extra packages installed without their dependencies,
#      extra packages installed with them[, packages from PyTorch's CPU index (they must match torch)])
MODELS = {
    "voice-isolator": ("export_voice_isolator.py", [], ["inworld-voice-isolation==1.0.0"], []),
    "denoise": ("export_roformer.py", ["--model", "denoise"], [], []),
    "denoise-aggr": ("export_roformer.py", ["--model", "denoise-aggr"], [], []),
    "dereverb": ("export_roformer.py", ["--model", "dereverb"], [], []),
    "dereverb-room": ("export_roformer.py", ["--model", "dereverb-room"], [], []),
    # stem separation
    "stems-bs-roformer-sw": ("export_roformer.py", ["--model", "stems-bs-roformer-sw"], [], []),
    "stems-deux": ("export_roformer.py", ["--model", "stems-deux"], [], []),
    "stems-guitar": ("export_roformer.py", ["--model", "stems-guitar"], [], []),
    "stems-drumsep": ("export_roformer.py", ["--model", "stems-drumsep"], [], []),
    "stems-mini": ("export_hf_separator.py", ["--model", "stems-mini"], [], ["transformers==4.55.4"]),
    # Audio to MIDI (FCPE pitch), sample search (CLAP), mastering by reference (ITO-Master)
    "pitch-fcpe": ("export_fcpe.py", [], ["torchfcpe==0.0.4"], ["local-attention"], ["torchaudio"]),
    "clap-music": ("export_clap.py", ["--model", "clap-music"], [], ["transformers==4.55.4"]),
    "master-ito": ("export_ito_master.py", [], ["ito_master==0.1.1"],
                   ["dasp-pytorch", "torchcomp", "pytorch-lightning", "huggingface_hub"], ["torchaudio"]),
}


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


def run(cmd, what):
    """Run a command, its output passed on (pip's own lines are useful in the log)."""
    print("$ " + " ".join(str(c) for c in cmd), flush=True)
    p = subprocess.run([str(c) for c in cmd], stdout=sys.stdout, stderr=subprocess.STDOUT)
    if p.returncode:
        raise SystemExit(f"{what} failed (exit code {p.returncode})")


def python():
    return ENV / "bin" / "python"


def has(module):
    return subprocess.run([str(python()), "-c", f"import {module}"], stdout=subprocess.DEVNULL,
                          stderr=subprocess.DEVNULL).returncode == 0


def environment(extra, extra_deps, torch_extra=()):
    if not python().exists():
        progress(0.02, f"creating the Python environment in {ENV}")
        try:
            subprocess.run([sys.executable, "-m", "venv", str(ENV)], check=True)
        except subprocess.CalledProcessError:
            raise SystemExit("could not create a Python environment: on Debian, install it with\n"
                             "    sudo apt install python3-venv\nand try again")
        run([python(), "-m", "pip", "install", "--upgrade", "pip"], "updating pip")
    if not has("torch"):
        progress(0.05, "installing PyTorch for the CPU (about 200 MB)")
        run([python(), "-m", "pip", "install", "torch", "--index-url", TORCH_INDEX], "installing PyTorch")
    for pkg in torch_extra:
        mod = pkg.replace("-", "_")
        if not has(mod):
            progress(0.2, f"installing {pkg} for the CPU")
            run([python(), "-m", "pip", "install", pkg, "--index-url", TORCH_INDEX], f"installing {pkg}")
    progress(0.25, "installing the model's packages")
    run([python(), "-m", "pip", "install", "--upgrade-strategy", "only-if-needed"] + BASE, "installing packages")
    if extra:
        run([python(), "-m", "pip", "install", "--no-deps"] + extra, "installing the model's code")
    if extra_deps:
        run([python(), "-m", "pip", "install", "--upgrade-strategy", "only-if-needed"] + extra_deps,
            "installing the model's packages")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--model", choices=list(MODELS))
    ap.add_argument("--out-dir", default=str(DATA / "models"))
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args()
    if args.list or not args.model:
        for k in MODELS:
            print(k)
        return 0
    script, xargs, extra, extra_deps = MODELS[args.model][:4]
    torch_extra = MODELS[args.model][4] if len(MODELS[args.model]) > 4 else []
    environment(extra, extra_deps, torch_extra)
    progress(0.3, "converting the model")
    cmd = [str(python()), "-u", str(HERE / script), "--out-dir", args.out_dir] + xargs
    cmd += os.environ.get("ARTESA_EXPORT_ARGS", "").split()  # tests: --random, --local-config ...
    print("$ " + " ".join(cmd), flush=True)
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
    for line in p.stdout:
        if line.startswith("PROGRESS "):
            parts = line.split(" ", 2)
            try:
                f = float(parts[1])
            except ValueError:
                f = 0.0
            progress(0.3 + 0.7 * f, parts[2].strip() if len(parts) > 2 else "")
        else:
            print(line, end="", flush=True)
    if p.wait():
        raise SystemExit(f"the exporter failed (exit code {p.returncode})")
    progress(1.0, "ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
