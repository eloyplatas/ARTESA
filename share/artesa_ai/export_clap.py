#!/usr/bin/env python3
"""Artesa: export LAION's CLAP (audio and text in one embedding space) to ONNX,
for searching samples by text or by sound.

Two graphs and the tokenizer files:

    <id>-audio.onnx   audio [1, 480000] (10 s, mono, 48 kHz)  ->  embedding [1, D] (unit length)
    <id>-text.onnx    input_ids, attention_mask [1, L] (int64) ->  embedding [1, D] (unit length)
    <id>-vocab.json, <id>-merges.txt   RoBERTa's byte-level BPE (read by Artesa's C++ tokenizer)

The audio graph includes CLAP's feature extraction (Hugging Face's
ClapFeatureExtractor for a 10 s window: reflect-padded STFT, mel filters, dB),
written as a DFT convolution and checked against the extractor here. Artesa
cuts files into 10 s windows and pads short ones as the extractor does
("repeatpad").

    python3 export_clap.py --model clap-music --out-dir ~/.local/share/artesa/models

Weights: laion/larger_clap_music_and_speech (Apache-2.0), downloaded from
Hugging Face by transformers and deleted again after the export. --random
exports a randomly initialised model of the default CLAP architecture (tests).
"""
import argparse
import json
import math
import shutil
import sys
import tempfile
from pathlib import Path

import numpy as np
import torch

MODELS = {
    "clap-music": ("laion/larger_clap_music_and_speech", "CLAP for music and speech (LAION, larger)", "Apache-2.0 (LAION)"),
}


def progress(f, text):
    print(f"PROGRESS {f:.3f} {text}", flush=True)


class AudioGraph(torch.nn.Module):
    def __init__(self, model, fe):
        super().__init__()
        self.model = model
        self.n_fft = fe.fft_window_size
        self.hop = fe.hop_length
        # the extractor's mode picks the mel filters; the model's config, the
        # number of mel copies it takes (4 for the "fusion" models)
        filters = fe.mel_filters if fe.truncation == "fusion" else fe.mel_filters_slaney   # [F, M]
        self.fusion = bool(getattr(model.config.audio_config, "enable_fusion", False))
        self.register_buffer("mel", torch.tensor(np.asarray(filters).T, dtype=torch.float32))   # [M, F]
        n = torch.arange(self.n_fft, dtype=torch.float64)
        window = 0.5 - 0.5 * torch.cos(2 * math.pi * n / self.n_fft)                      # periodic Hann
        k = torch.arange(self.n_fft // 2 + 1, dtype=torch.float64)[:, None]
        ang = 2 * math.pi * k * n[None, :] / self.n_fft
        self.register_buffer("cos", (torch.cos(ang) * window).float()[:, None, :])
        self.register_buffer("sin", (-torch.sin(ang) * window).float()[:, None, :])

    def features(self, audio):
        p = self.n_fft // 2
        y = torch.nn.functional.pad(audio.unsqueeze(1), (p, p), mode="reflect")
        re = torch.nn.functional.conv1d(y, self.cos, stride=self.hop)
        im = torch.nn.functional.conv1d(y, self.sin, stride=self.hop)
        power = re * re + im * im                                   # [1, F, T]
        mel = torch.matmul(self.mel, power)                         # [1, M, T]
        mel = 10.0 * torch.log10(torch.clamp(mel, min=1e-10))
        mel = mel.transpose(1, 2).unsqueeze(1)                      # [1, 1, T, M]
        if self.fusion:
            mel = mel.repeat(1, 4, 1, 1)
        return mel

    def forward(self, audio):
        feats = self.features(audio)
        longer = torch.zeros((1, 1), dtype=torch.bool)
        out = self.model.audio_model(input_features=feats, is_longer=longer)
        emb = self.model.audio_projection(out.pooler_output)
        return torch.nn.functional.normalize(emb, dim=-1)


class TextGraph(torch.nn.Module):
    def __init__(self, model):
        super().__init__()
        self.model = model

    def forward(self, input_ids, attention_mask):
        out = self.model.text_model(input_ids=input_ids, attention_mask=attention_mask)
        emb = self.model.text_projection(out.pooler_output)
        return torch.nn.functional.normalize(emb, dim=-1)


def write_tokenizer(tok, out_dir, prefix):
    """vocab.json and merges.txt from the fast tokenizer's own model."""
    spec = json.loads(tok.backend_tokenizer.to_str())["model"]
    vocab = spec["vocab"]
    merges = spec["merges"]
    (out_dir / f"{prefix}-vocab.json").write_text(json.dumps(vocab, ensure_ascii=False), encoding="utf-8")
    with open(out_dir / f"{prefix}-merges.txt", "w", encoding="utf-8") as f:
        f.write("#version: 0.2\n")
        for m in merges:
            f.write((m if isinstance(m, str) else " ".join(m)) + "\n")


def random_tokenizer(work):
    """A small byte-level BPE with RoBERTa's specials and post-processing (tests)."""
    from tokenizers import Tokenizer, models, pre_tokenizers, processors, trainers, decoders
    from transformers import PreTrainedTokenizerFast
    t = Tokenizer(models.BPE())
    t.pre_tokenizer = pre_tokenizers.ByteLevel(add_prefix_space=False)
    t.decoder = decoders.ByteLevel()
    trainer = trainers.BpeTrainer(vocab_size=2000, special_tokens=["<s>", "<pad>", "</s>", "<unk>"],
                                  initial_alphabet=pre_tokenizers.ByteLevel.alphabet())
    text = ["a warm analog synth pad with slow attack", "punchy kick drum, dry, 808", "the sound of rain on a window",
            "distorted electric guitar riff", "female vocal chop with reverb", "crispy hi-hat loop at 120 bpm",
            "deep sub bass", "field recording: birds and wind", "noisy vinyl crackle", "it's a dog's bark, isn't it?"] * 20
    t.train_from_iterator(text, trainer)
    t.post_processor = processors.RobertaProcessing(("</s>", 2), ("<s>", 0), add_prefix_space=False, trim_offsets=True)
    t.save(str(work / "tokenizer.json"))
    return PreTrainedTokenizerFast(tokenizer_file=str(work / "tokenizer.json"), bos_token="<s>", eos_token="</s>",
                                   pad_token="<pad>", unk_token="<unk>")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--model", default="clap-music", choices=list(MODELS))
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--random", action="store_true", help="(tests) random weights, no download")
    ap.add_argument("--truncation", choices=["fusion", "rand_trunc"], help="(tests) override the extractor's mode")
    args, _ = ap.parse_known_args()
    out_dir = Path(args.out_dir).expanduser()
    out_dir.mkdir(parents=True, exist_ok=True)
    repo, title, license_ = MODELS[args.model]

    from transformers import ClapConfig, ClapFeatureExtractor, ClapModel

    work = Path(tempfile.mkdtemp(prefix="artesa-clap-"))
    try:
        progress(0.05, "loading CLAP" + (" (random weights)" if args.random else f" ({repo})"))
        if args.random:
            torch.manual_seed(0)
            model = ClapModel(ClapConfig())
            fe = ClapFeatureExtractor()
            if not model.config.audio_config.enable_fusion:
                fe.truncation = "rand_trunc"
            tok = random_tokenizer(work)
        else:
            from transformers import AutoTokenizer
            model = ClapModel.from_pretrained(repo, cache_dir=str(work))
            fe = ClapFeatureExtractor.from_pretrained(repo, cache_dir=str(work))
            tok = AutoTokenizer.from_pretrained(repo, cache_dir=str(work))
        if args.truncation:
            fe.truncation = args.truncation
        model.eval()
        sr = fe.sampling_rate
        max_len = int(fe.max_length_s * sr)

        audio = AudioGraph(model, fe).eval()
        text = TextGraph(model).eval()

        progress(0.25, "checking the feature extraction against transformers")
        g = np.random.default_rng(3)
        t = np.arange(int(3.3 * sr)) / sr
        short = (0.3 * np.sin(2 * np.pi * 330 * t) + 0.05 * g.standard_normal(len(t))).astype(np.float32)
        feats = fe(short, sampling_rate=sr, return_tensors="pt")
        # the same window as Artesa makes it: repeated, then zero-padded to 10 s
        rep = np.tile(short, int(max_len / len(short)))
        rep = np.pad(rep, (0, max_len - len(rep))).astype(np.float32)
        with torch.no_grad():
            mine = audio.features(torch.from_numpy(rep)[None])
            want = feats["input_features"][:, : mine.shape[1]]
            d = (mine - want).abs().max().item()
            print(f"features vs ClapFeatureExtractor: max abs diff {d:.2e} dB")
            if d > 1e-2:
                raise SystemExit("the exported feature extraction does not match transformers")
            ref = model.audio_projection(model.audio_model(input_features=want,
                                                           is_longer=feats.get("is_longer", torch.zeros((1, 1), dtype=torch.bool))).pooler_output)
            ref = torch.nn.functional.normalize(ref, dim=-1)
            got = audio(torch.from_numpy(rep)[None])
            d = (ref - got).abs().max().item()
            print(f"audio embedding vs transformers: max abs diff {d:.2e}")
            if d > 1e-3:
                raise SystemExit("the exported audio graph does not match transformers")

        progress(0.4, "exporting the audio encoder")
        x = torch.from_numpy(rep)[None]
        a_path = out_dir / f"{args.model}-audio.onnx"
        torch.onnx.export(audio, (x,), str(a_path), input_names=["audio"], output_names=["embedding"],
                          opset_version=17, dynamo=False)

        progress(0.6, "exporting the text encoder")
        enc = tok(["a warm analog pad"], return_tensors="pt")
        ids, mask = enc["input_ids"], enc["attention_mask"]
        t_path = out_dir / f"{args.model}-text.onnx"
        torch.onnx.export(text, (ids, mask), str(t_path), input_names=["input_ids", "attention_mask"],
                          output_names=["embedding"],
                          dynamic_axes={"input_ids": {1: "tokens"}, "attention_mask": {1: "tokens"}},
                          opset_version=17, dynamo=False)
        write_tokenizer(tok, out_dir, args.model)

        progress(0.8, "checking the ONNX graphs")
        try:
            import onnxruntime as ort
            s = ort.InferenceSession(str(a_path), providers=["CPUExecutionProvider"])
            o = s.run(["embedding"], {"audio": x.numpy()})[0]
            print(f"audio: ONNX Runtime vs PyTorch: max abs diff {np.abs(o - got.numpy()).max():.2e}")
            s = ort.InferenceSession(str(t_path), providers=["CPUExecutionProvider"])
            enc2 = tok(["crispy hi-hat loop at 120 bpm, it's dry"], return_tensors="pt")
            o = s.run(["embedding"], {"input_ids": enc2["input_ids"].numpy(), "attention_mask": enc2["attention_mask"].numpy()})[0]
            with torch.no_grad():
                r = text(enc2["input_ids"], enc2["attention_mask"]).numpy()
            print(f"text: ONNX Runtime vs PyTorch: max abs diff {np.abs(o - r).max():.2e}")
        except ImportError:
            print("(onnxruntime not installed here: the graphs are checked by Artesa)")

        meta = {
            "id": args.model, "kind": "clap", "title": title, "license": license_,
            "audio_file": a_path.name, "text_file": t_path.name,
            "vocab": f"{args.model}-vocab.json", "merges": f"{args.model}-merges.txt",
            "sample_rate": sr, "window": max_len, "dim": int(got.shape[-1]),
            "padding": "repeatpad", "max_tokens": 77,
            "random_weights": bool(args.random),
        }
        (out_dir / f"{args.model}.json").write_text(json.dumps(meta, indent=1))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    progress(1.0, "ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
