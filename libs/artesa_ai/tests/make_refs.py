#!/usr/bin/env python3
"""Reference data for Artesa's AI feature tests (C++ vs the original Python)."""
import importlib.util
import json
import math
import sys
from pathlib import Path

import numpy as np
import torch

OUT = Path(sys.argv[1])
MODELS = Path(sys.argv[2])
OUT.mkdir(parents=True, exist_ok=True)


def save(name, a):
    np.asarray(a, dtype="<f8").ravel().tofile(str(OUT / f"{name}.f64"))


rng = np.random.default_rng(7)

# ---------------------------------------------------------------- tokenizer
from transformers import PreTrainedTokenizerFast
from tokenizers import Tokenizer
# the exporter's test tokenizer, rebuilt from its vocab/merges as RoBERTa
from tokenizers import models, pre_tokenizers, processors, decoders
vocab = json.load(open(MODELS / "clap-music-vocab.json", encoding="utf-8"))
merges = [tuple(l.rstrip("\n").split(" ", 1)) for l in open(MODELS / "clap-music-merges.txt", encoding="utf-8")
          if l.strip() and not l.startswith("#version")]
t = Tokenizer(models.BPE(vocab=vocab, merges=merges, unk_token="<unk>"))
t.pre_tokenizer = pre_tokenizers.ByteLevel(add_prefix_space=False)
t.decoder = decoders.ByteLevel()
t.post_processor = processors.RobertaProcessing(("</s>", 2), ("<s>", 0), add_prefix_space=False, trim_offsets=True)
texts = ["a warm analog synth pad", "punchy kick drum, dry, 808", "it's a dog's bark, isn't it?",
         "  double  spaces and\ttabs\n", "Crispy HI-HAT loop @ 120bpm!!", "café, señor: ñandú 9000",
         "weird—dash and “quotes”", "x", "", "kick'll go 'round", "  leading space", "trailing space  "]
with open(OUT / "tokens.txt", "w", encoding="utf-8") as f:
    for s in texts:
        ids = t.encode(s).ids
        f.write(json.dumps(s) + "\t" + " ".join(str(i) for i in ids) + "\n")

# --------------------------------------------------------------------- FCPE
import torchfcpe
infer = torchfcpe.spawn_bundled_infer_model(device="cpu")
sr = 16000
tt = np.arange(int(2.5 * sr)) / sr
# a sung-like line: glide, vibrato, a gap, then a note
f = np.where(tt < 1.0, 196 * 2 ** (tt / 12 * 3), 261.63 * (1 + 0.01 * np.sin(2 * np.pi * 5.5 * tt)))
ph = 2 * np.pi * np.cumsum(f) / sr
x = 0.3 * (np.sin(ph) + 0.4 * np.sin(2 * ph) + 0.2 * np.sin(3 * ph))
x[(tt > 1.2) & (tt < 1.4)] = 0
x += 0.003 * rng.standard_normal(len(x))
x = x.astype(np.float32)
save("fcpe_in", x)
with torch.no_grad():
    f0 = infer.infer(torch.from_numpy(x)[None, :, None], sr=sr, decoder_mode="local_argmax", threshold=0.006)
save("fcpe_f0", f0.numpy().ravel())

# --------------------------------------------------------------------- CLAP
from transformers import ClapConfig, ClapFeatureExtractor, ClapModel
torch.manual_seed(0)
model = ClapModel(ClapConfig()).eval()          # the exporter's --random model
fe = ClapFeatureExtractor()
fe.truncation = "rand_trunc"
sr48 = 48000
clip = (0.3 * np.sin(2 * np.pi * 440 * np.arange(int(1.7 * sr48)) / sr48) * np.exp(-np.arange(int(1.7 * sr48)) / sr48)).astype(np.float32)
save("clap_clip", clip)
feats = fe(clip, sampling_rate=sr48, return_tensors="pt")
with torch.no_grad():
    e = model.audio_projection(model.audio_model(input_features=feats["input_features"],
                                                 is_longer=torch.zeros((1, 1), dtype=torch.bool)).pooler_output)
    e = torch.nn.functional.normalize(e, dim=-1)
save("clap_clip_emb", e.numpy())
enc = t.encode("a warm analog synth pad")
with torch.no_grad():
    te = model.text_projection(model.text_model(input_ids=torch.tensor([enc.ids]),
                                                attention_mask=torch.tensor([enc.attention_mask])).pooler_output)
    te = torch.nn.functional.normalize(te, dim=-1)
save("clap_text_emb", te.numpy())

# --------------------------------------------------------------- ITO-Master
import pyloudnorm
import scipy.signal
_firwin2 = scipy.signal.firwin2
def firwin2_compat(*a, nyq=None, **k):     # scipy >= 1.14 dropped `nyq` (None meant fs = 2)
    return _firwin2(*a, **k)
scipy.signal.firwin2 = firwin2_compat
ITO = Path("/home/claude/ref/ITO-Master/ito_master")
import types
for missing in ("soxbindings", "aubio", "sox"):
    try:
        __import__(missing)
    except ImportError:
        sys.modules[missing] = types.ModuleType(missing)   # used only by effects the normaliser does not run
sys.path.insert(0, str(ITO / "modules"))
spec = importlib.util.spec_from_file_location("ito_dn", str(ITO / "modules" / "data_normalization.py"))
dn = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dn)
spec = importlib.util.spec_from_file_location("ito_arch", str(ITO / "networks" / "architectures.py"))
arch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(arch)

SR = 44100
n = int(SR * 6.3)
t44 = np.arange(n) / SR
mix_l = 0.2 * np.sin(2 * np.pi * 110 * t44) + 0.05 * rng.standard_normal(n) * (0.5 + 0.5 * np.sin(2 * np.pi * 2 * t44))
mix_r = 0.15 * np.sin(2 * np.pi * 165 * t44 + 0.3) + 0.04 * rng.standard_normal(n)
mix = np.stack([mix_l, mix_r], 1).astype(np.float32)          # (samples, 2)
save("ito_mix", mix.T)

# loudness
meter = pyloudnorm.Meter(SR)
save("ito_loudness", [meter.integrated_loudness(mix.astype(np.float64)), meter.integrated_loudness(mix[:, 0].astype(np.float64))])

# firwin2 / filtfilt
freq = np.linspace(0, 1, 513)
gain = 1 + 0.5 * np.sin(np.linspace(0, 7, 513)) ** 2
b = scipy.signal.firwin2(101, freq, gain, window="hamming")
save("ito_firwin2", b)
y = scipy.signal.filtfilt(b, 1, mix[:, 0].astype(np.float64), padtype="odd")
save("ito_filtfilt", y)

# input normalisation (eq, imager, loudness) with the shipped statistics
norm = dn.Audio_Effects_Normalizer(precomputed_feature_path=str(ITO.parent / "fxnorm_feat.npy"), STEMS=["mixture"],
                                   EFFECTS=["eq", "imager", "loudness"])
normed = norm.normalize_audio(mix, "mixture")
save("ito_normalized", np.asarray(normed).T)

# near-mono input: the Haas path (Artesa: fixed 20 ms / 0.5 / left)
mono = np.stack([mix_l, mix_l * 0.98], 1).astype(np.float32)
save("ito_mono_in", mono.T)
haas = dn.Audio_Effects_Normalizer(precomputed_feature_path=str(ITO.parent / "fxnorm_feat.npy"), STEMS=["mixture"],
                                   EFFECTS=["imager"])
import common_audioeffects as cae
orig_rand = cae.Haas.randomize if hasattr(cae.Haas, "randomize") else None
def fixed(self):
    self.parameters.delay.value = int(0.020 * SR)
    self.parameters.feedback.value = 0.5
    self.parameters.wet_channel.value = "left"
    self.update(None)
cae.Haas.randomize = fixed
np.random.seed(0)
mono_out = haas.normalize_audio(mono, "mixture")
save("ito_mono_imager", np.asarray(mono_out).T)

# the effects chain with given parameters
conv = arch.Dasp_Mastering_Style_Transfer(num_features=2048, sample_rate=SR,
                                          tgt_fx_names=["eq", "distortion", "multiband_comp", "gain", "imager", "limiter"],
                                          model_type="ito", batch_size=1)
p = torch.from_numpy(rng.uniform(0.15, 0.85, size=(1, 46))).float()
# a realistic setting for the dynamics: thresholds that bite
with torch.no_grad():
    conv.params.copy_(p)
    out = conv(torch.from_numpy(np.asarray(normed).T.copy()).float()[None], None)
save("ito_chain_params", p.numpy())
save("ito_chain_out", out[0].numpy())
print("references written to", OUT)

# ------------------------------------------------- ITO-Master, end to end
import onnxruntime as ort
n2 = int(SR * 8.1)
t2 = np.arange(n2) / SR
ref = np.stack([0.3 * np.sin(2 * np.pi * 220 * t2) * (0.6 + 0.4 * np.sin(2 * np.pi * 1.5 * t2)) + 0.08 * rng.standard_normal(n2),
                0.25 * np.sin(2 * np.pi * 330 * t2) + 0.08 * rng.standard_normal(n2)], 0).astype(np.float32)
save("ito_ref", ref)
enc = ort.InferenceSession(str(MODELS / "master-ito-encoder.onnx"), providers=["CPUExecutionProvider"])
pred = ort.InferenceSession(str(MODELS / "master-ito-predictor.onnx"), providers=["CPUExecutionProvider"])
emb = enc.run(["embedding"], {"reference": ref[None]})[0]
xin = np.asarray(normed).T.astype(np.float32)[None]
params = pred.run(["params"], {"audio": xin, "embedding": emb})[0]
save("ito_e2e_params", params)
with torch.no_grad():
    conv.params.copy_(torch.from_numpy(params))
    out = conv(torch.from_numpy(xin), None)[0].numpy()
final = dn.lufs_normalize(out.T.astype(np.float64), SR, -14.0)
save("ito_e2e_out", final.T)
print("end-to-end reference written")
