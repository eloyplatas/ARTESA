#!/usr/bin/env python3
"""Artesa: export ITO-Master's white-box mastering model to ONNX.

ITO-Master (Sony Research, ISMIR 2025; code and weights CC BY-NC 4.0, for
non-commercial use) predicts the settings of a mastering chain (EQ,
saturation, three-band compressor, gain, stereo width, limiter) that make a
mix sound like a reference track. Only its two networks are exported; Artesa
runs the input normalisation and the effects chain itself, in C++:

    <id>-encoder.onnx    reference [1, 2, N] (44.1 kHz stereo)        ->  embedding [1, 2048]
    <id>-predictor.onnx  audio [1, 2, N] (normalised input), embedding ->  params [1, 46] in 0..1
    <id>-eq.f64          the average spectrum the input is EQ-matched to (float64, 32769 bins)
    <id>.json            the parameter order and ranges, the normalisation targets

Needs the ito_master package (pip), the weights from the authors' Hugging Face
Space (jhtonyKoo/ITO-Master) and fxnorm_feat.npy from their GitHub repository;
the downloads are deleted again after the export.

    python3 export_ito_master.py --out-dir ~/.local/share/artesa/models
"""
import argparse
import importlib.util
import json
import shutil
import sys
import tempfile
import urllib.request
from pathlib import Path

import numpy as np
import torch

MODEL_ID = "master-ito"
SPACE = "jhtonyKoo/ITO-Master"
GITHUB_COMMIT = "f8e7b819eca252a17825dc6ea9a15ff21f49b70f"
FXNORM_URL = f"https://raw.githubusercontent.com/SonyResearch/ITO-Master/{GITHUB_COMMIT}/fxnorm_feat.npy"
CHAIN = ["eq", "distortion", "multiband_comp", "gain", "imager", "limiter"]
SR = 44100

# ito_master/networks/configs.yaml (not in the pip package): the encoder and
# the "param_mapping" TCN used by inference.py
CFG_ENC = {"channels": [16, 32, 64, 128, 256, 256, 512, 512, 1024, 1024, 2048, 2048],
           "kernels": [25, 25, 15, 15, 10, 10, 10, 10, 5, 5, 5, 5],
           "strides": [4, 4, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1],
           "dilation": [1] * 12, "bias": True, "norm": "batch", "conv_block": "res", "activation": "relu"}
CFG_TCN = {"condition_dimension": 2048, "nblocks": 14, "dilation_growth": 2, "kernel_size": 15, "stride": 2,
           "channel_width": 128, "stack_size": 15, "causal": False}


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


def load_architectures():
    """ito_master's networks, without importing the package (its __init__ pulls
    in the training losses and their heavy dependencies)."""
    spec = importlib.util.find_spec("ito_master")
    if spec is None or not spec.submodule_search_locations:
        raise SystemExit("the ito_master package is not installed")
    path = Path(list(spec.submodule_search_locations)[0]) / "networks" / "architectures.py"
    s = importlib.util.spec_from_file_location("ito_master_architectures", str(path))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


def reload_weights(model, path):
    ckpt = torch.load(path, map_location="cpu", weights_only=False)
    state = {k.replace("module.", "", 1) if k.startswith("module.") else k: v for k, v in ckpt["model"].items()}
    missing, unexpected = model.load_state_dict(state, strict=False)
    print(f"loaded {path}: {len(missing)} missing, {len(unexpected)} unexpected keys")


class Predictor(torch.nn.Module):
    """The white-box converter's parameter predictor: TCN over the input,
    conditioned on the reference embedding, mean over time, sigmoid."""

    def __init__(self, converter):
        super().__init__()
        self.network = converter.network

    def forward(self, audio, embedding):
        p = self.network(audio, embedding).mean(dim=-1)
        return torch.sigmoid(p)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--model", default=MODEL_ID)
    ap.add_argument("--random", action="store_true", help="(tests) random weights, no download")
    ap.add_argument("--fxnorm", help="(tests) a local fxnorm_feat.npy")
    args, _ = ap.parse_known_args()
    out_dir = Path(args.out_dir).expanduser()
    out_dir.mkdir(parents=True, exist_ok=True)

    progress(0.05, "loading ITO-Master's code")
    arch = load_architectures()
    import scipy.signal

    work = Path(tempfile.mkdtemp(prefix="artesa-ito-"))
    try:
        encoder = arch.Effects_Encoder(dict(CFG_ENC, channels=list(CFG_ENC["channels"])))
        converter = arch.Dasp_Mastering_Style_Transfer(num_features=2048, sample_rate=SR, tgt_fx_names=CHAIN,
                                                       model_type="tcn", config=CFG_TCN, batch_size=1)
        if args.random:
            torch.manual_seed(0)
            for mod in (encoder, converter.network):
                for name, b in mod.named_buffers():
                    if name.endswith("running_var"):
                        b.uniform_(0.5, 1.5)
                    elif name.endswith("running_mean"):
                        b.normal_(0, 0.1)
        else:
            from huggingface_hub import hf_hub_download
            progress(0.1, "downloading the weights (about 300 MB)")
            enc_path = hf_hub_download(repo_id=SPACE, repo_type="space", filename="models/mastering_effects_encoder.pt",
                                       cache_dir=str(work))
            conv_path = hf_hub_download(repo_id=SPACE, repo_type="space", filename="models/white_box_converter.pt",
                                        cache_dir=str(work))
            reload_weights(encoder, enc_path)
            reload_weights(converter, conv_path)
        encoder.eval()
        converter.eval()

        if args.fxnorm:
            fx_path = Path(args.fxnorm)
        else:
            progress(0.3, "downloading the normalisation statistics")
            fx_path = work / "fxnorm_feat.npy"
            urllib.request.urlretrieve(FXNORM_URL, str(fx_path))
        feats = np.load(str(fx_path), allow_pickle=True)[()]
        # Audio_Effects_Normalizer.smooth_feature, for the 'mixture' stem
        eq = scipy.signal.savgol_filter(np.asarray(feats["eq"]["mixture"], dtype=np.float64), 401, 1, mode="mirror")
        imager = float(np.asarray(feats["imager"]["mixture"]).ravel()[0])
        loudness = float(np.asarray(feats["loudness"]["mixture"]).ravel()[0])

        predictor = Predictor(converter).eval()

        progress(0.4, "exporting the reference encoder")
        g = torch.Generator().manual_seed(2)
        ref = (0.2 * torch.randn(1, 2, SR * 6, generator=g)).float()
        x = (0.2 * torch.randn(1, 2, SR * 5, generator=g)).float()
        e_path = out_dir / f"{args.model}-encoder.onnx"
        torch.onnx.export(encoder, (ref,), str(e_path), input_names=["reference"], output_names=["embedding"],
                          dynamic_axes={"reference": {2: "samples"}}, opset_version=17, dynamo=False)

        progress(0.6, "exporting the parameter predictor")
        with torch.no_grad():
            emb = encoder(ref)
            want = predictor(x, emb)
            # the same numbers as the original converter's forward
            converter(x, emb)
            orig = converter.last_predicted_params
        d = (want - orig).abs().max().item()
        print(f"predictor vs Dasp_Mastering_Style_Transfer: max abs diff {d:.2e}")
        if d > 1e-5:
            raise SystemExit("the predictor does not match the original model")
        p_path = out_dir / f"{args.model}-predictor.onnx"
        torch.onnx.export(predictor, (x, emb), str(p_path), input_names=["audio", "embedding"], output_names=["params"],
                          dynamic_axes={"audio": {2: "samples"}}, opset_version=17, dynamo=False)

        progress(0.8, "checking the ONNX graphs")
        try:
            import onnxruntime as ort
            s = ort.InferenceSession(str(e_path), providers=["CPUExecutionProvider"])
            ref2 = (0.1 * torch.randn(1, 2, SR * 7 + 123, generator=g)).float()
            o = s.run(["embedding"], {"reference": ref2.numpy()})[0]
            with torch.no_grad():
                r = encoder(ref2).numpy()
            print(f"encoder: ONNX Runtime vs PyTorch: max abs diff {np.abs(o - r).max():.2e}")
            s = ort.InferenceSession(str(p_path), providers=["CPUExecutionProvider"])
            x2 = (0.1 * torch.randn(1, 2, SR * 3 + 77, generator=g)).float()
            o = s.run(["params"], {"audio": x2.numpy(), "embedding": r})[0]
            with torch.no_grad():
                r2 = predictor(x2, torch.from_numpy(r)).numpy()
            print(f"predictor: ONNX Runtime vs PyTorch: max abs diff {np.abs(o - r2).max():.2e}")
        except ImportError:
            print("(onnxruntime not installed here: the graphs are checked by Artesa)")

        params = []
        for fx in CHAIN:
            if fx == "imager":
                params.append("imager:width:0:1")
                continue
            for name, (lo, hi) in converter.fx_processors[fx].param_ranges.items():
                params.append(f"{fx}:{name}:{float(lo)!r}:{float(hi)!r}")
        assert len(params) == want.shape[-1], (len(params), want.shape)

        eq_path = out_dir / f"{args.model}-eq.f64"
        eq.astype("<f8").tofile(str(eq_path))
        meta = {
            "id": args.model, "kind": "ito-master",
            "title": "ITO-Master white-box mastering (Sony Research)",
            "license": "CC BY-NC 4.0 (Sony Research; non-commercial)",
            "encoder": e_path.name, "predictor": p_path.name, "eq_target": eq_path.name,
            "sample_rate": SR, "chain": CHAIN, "params": params,
            "norm_fft": 65536, "norm_hop": 16384, "norm_taps": 1001, "norm_eq_lufs": -30.0, "norm_min_db": -40.0,
            "norm_mono_threshold": 0.975, "norm_imager": imager, "norm_loudness": loudness,
            "output_lufs": -14.0, "random_weights": bool(args.random),
        }
        (out_dir / f"{args.model}.json").write_text(json.dumps(meta, indent=1))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    progress(1.0, "ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
