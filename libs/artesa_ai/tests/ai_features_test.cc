/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Artesa's AI features (pitch, sample search, mastering by reference)
 * against their original Python implementations.
 *
 *   ai_features_test <refs dir> <models dir> [libonnxruntime]
 *
 * <refs dir> comes from tests/make_refs.py (torchfcpe, transformers' CLAP,
 * pyloudnorm, scipy, ITO-Master's normaliser and effects chain); <models
 * dir> holds the exports of share/artesa_ai/export_{fcpe,clap,ito_master}.py
 * (CLAP and ITO-Master with --random). */

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "ai/bpe_tokenizer.h"
#include "ai/clap.h"
#include "ai/mastering.h"
#include "ai/models.h"
#include "ai/pitch.h"
#include "ai/runtime.h"

using namespace ArtesaAI;

static int failures = 0;

static std::vector<double>
load (std::string const& dir, std::string const& name)
{
	std::ifstream       f (dir + "/" + name + ".f64", std::ios::binary);
	std::vector<double> v;
	double              x;
	while (f.read ((char*)&x, 8)) {
		v.push_back (x);
	}
	if (v.empty ()) {
		fprintf (stderr, "missing reference %s\n", name.c_str ());
		exit (2);
	}
	return v;
}

static void
check (char const* what, double err, double tol)
{
	bool const ok = err <= tol;
	printf ("%-48s %s  (max error %.3g, tolerance %.3g)\n", what, ok ? "ok  " : "FAIL", err, tol);
	if (!ok) {
		++failures;
	}
}

static Planar
planar (std::vector<double> const& v, size_t channels)
{
	size_t const n = v.size () / channels;
	Planar       p (channels, std::vector<float> (n));
	for (size_t c = 0; c < channels; ++c) {
		for (size_t i = 0; i < n; ++i) {
			p[c][i] = (float)v[c * n + i];
		}
	}
	return p;
}

static double
max_diff (Planar const& a, std::vector<double> const& b, size_t skip = 0)
{
	size_t const n = a[0].size ();
	double       m = 0;
	for (size_t c = 0; c < a.size (); ++c) {
		for (size_t i = skip; i + skip < n; ++i) {
			m = std::max (m, std::fabs ((double)a[c][i] - b[c * n + i]));
		}
	}
	return m;
}

int
main (int argc, char** argv)
{
	if (argc < 3) {
		fprintf (stderr, "usage: %s <refs dir> <models dir> [libonnxruntime]\n", argv[0]);
		return 2;
	}
	std::string const refs = argv[1];
	Models::set_dir (argv[2]);
	if (!Runtime::instance ().load (argc > 3 ? argv[3] : "")) {
		fprintf (stderr, "ONNX Runtime: %s\n", Runtime::instance ().info ().error.c_str ());
		return 2;
	}
	printf ("ONNX Runtime %s\n\n", Runtime::instance ().info ().version.c_str ());
	std::string err, dev;

	/* ---- tokenizer ---- */
	{
		ClapModelInfo cm;
		if (!Clap::installed (&cm, &err)) {
			fprintf (stderr, "CLAP: %s\n", err.c_str ());
			return 2;
		}
		BPETokenizer tok;
		if (!tok.load (cm.vocab_path, cm.merges_path, err)) {
			fprintf (stderr, "tokenizer: %s\n", err.c_str ());
			return 2;
		}
		std::ifstream f (refs + "/tokens.txt");
		std::string   line;
		int           n = 0, bad = 0;
		while (std::getline (f, line)) {
			size_t const tab = line.find ('\t');
			/* the text is a JSON string */
			std::string js = line.substr (0, tab), text;
			for (size_t i = 1; i + 1 < js.size (); ++i) {
				if (js[i] == '\\') {
					char const e = js[++i];
					if (e == 'n') {
						text += '\n';
					} else if (e == 't') {
						text += '\t';
					} else if (e == 'u') {
						unsigned cp = (unsigned)strtoul (js.substr (i + 1, 4).c_str (), 0, 16);
						i += 4;
						char buf[8];
						int  k = 0;
						if (cp < 0x80) {
							buf[k++] = (char)cp;
						} else if (cp < 0x800) {
							buf[k++] = (char)(0xC0 | (cp >> 6));
							buf[k++] = (char)(0x80 | (cp & 0x3F));
						} else {
							buf[k++] = (char)(0xE0 | (cp >> 12));
							buf[k++] = (char)(0x80 | ((cp >> 6) & 0x3F));
							buf[k++] = (char)(0x80 | (cp & 0x3F));
						}
						text.append (buf, k);
					} else {
						text += e;
					}
				} else {
					text += js[i];
				}
			}
			std::vector<int64_t> want;
			std::istringstream   ss (line.substr (tab + 1));
			int64_t              id;
			while (ss >> id) {
				want.push_back (id);
			}
			std::vector<int64_t> got = tok.encode (text, 1000);
			++n;
			if (got != want) {
				++bad;
				printf ("  tokens differ for %s\n", js.c_str ());
			}
		}
		check ("BPE tokenizer vs tokenizers (strings that differ)", bad, 0);
		(void)n;
	}

	/* ---- FCPE ---- */
	{
		PitchModelInfo pm;
		if (!PitchEstimator::installed (&pm, &err)) {
			fprintf (stderr, "pitch: %s\n", err.c_str ());
			return 2;
		}
		std::vector<double> const in   = load (refs, "fcpe_in");
		std::vector<double> const want = load (refs, "fcpe_f0");
		PitchTrack                tr;
		if (!PitchEstimator::track (Device::CPU, planar (in, 1), 16000, 0, tr, dev, err)) {
			fprintf (stderr, "pitch: %s\n", err.c_str ());
			return 2;
		}
		double worst = 0;
		int    voicing = 0;
		size_t n = std::min (want.size (), tr.f0.size ());
		for (size_t i = 0; i < n; ++i) {
			bool const a = want[i] >= pm.f0_min, b = tr.f0[i] > 0;
			if (a != b) {
				++voicing;
			} else if (a) {
				worst = std::max (worst, std::fabs (1200.0 * std::log2 (tr.f0[i] / want[i])));
			}
		}
		check ("FCPE frames (count equal)", std::fabs ((double)tr.f0.size () - (double)want.size ()), 0);
		check ("FCPE f0 vs torchfcpe (cents)", worst, 0.5);
		check ("FCPE voicing vs torchfcpe (frames that differ)", voicing, 1);

		PitchOptions o;
		o.bends                       = true;
		std::vector<PitchNote> const nt = PitchEstimator::notes (tr, o);
		printf ("  notes:");
		for (auto const& x : nt) {
			printf (" [%.2f-%.2f %d v%d]", x.start, x.end, x.note, x.velocity);
		}
		printf ("\n");
		/* the test line: a glide from G3 up a minor third, a gap, then C4 with vibrato */
		bool has_c4 = false;
		for (auto const& x : nt) {
			if (x.note == 60 && x.start > 1.3 && x.end > 2.3) {
				has_c4 = true;
			}
		}
		check ("notes: the held C4 after the gap", has_c4 ? 0 : 1, 0);
	}

	/* ---- CLAP ---- */
	{
		std::vector<double> const clip = load (refs, "clap_clip");
		std::vector<double> const want = load (refs, "clap_clip_emb");
		std::vector<float>        emb;
		if (!Clap::embed_audio (Device::CPU, planar (clip, 1), 48000, emb, dev, err)) {
			fprintf (stderr, "clap audio: %s\n", err.c_str ());
			return 2;
		}
		double d = 0;
		for (size_t i = 0; i < want.size () && i < emb.size (); ++i) {
			d = std::max (d, std::fabs (emb[i] - want[i]));
		}
		check ("CLAP audio embedding vs transformers", d, 1e-4);

		std::vector<double> const tw = load (refs, "clap_text_emb");
		if (!Clap::embed_text (Device::CPU, "a warm analog synth pad", emb, err)) {
			fprintf (stderr, "clap text: %s\n", err.c_str ());
			return 2;
		}
		d = 0;
		for (size_t i = 0; i < tw.size () && i < emb.size (); ++i) {
			d = std::max (d, std::fabs (emb[i] - tw[i]));
		}
		check ("CLAP text embedding vs transformers", d, 1e-4);
	}

	/* ---- ITO-Master ---- */
	{
		MasteringModelInfo mm;
		if (!Mastering::installed (&mm, &err)) {
			fprintf (stderr, "mastering: %s\n", err.c_str ());
			return 2;
		}
		std::vector<double> const mixv = load (refs, "ito_mix");
		Planar const              mix  = planar (mixv, 2);
		std::vector<double> const L    = load (refs, "ito_loudness");
		check ("loudness vs pyloudnorm, stereo (LU)", std::fabs (Mastering::integrated_loudness (mix, 44100) - L[0]), 1e-6);
		check ("loudness vs pyloudnorm, mono (LU)", std::fabs (Mastering::integrated_loudness (Planar (1, mix[0]), 44100) - L[1]), 1e-6);

		std::vector<double> freq (513), gain (513);
		for (int i = 0; i < 513; ++i) {
			freq[i] = i / 512.0;
			double const s = std::sin (7.0 * i / 512.0);
			gain[i]        = 1 + 0.5 * s * s;
		}
		std::vector<double> const b    = Mastering::firwin2 (101, freq, gain);
		std::vector<double> const bref = load (refs, "ito_firwin2");
		double                    d    = 0;
		for (size_t i = 0; i < b.size (); ++i) {
			d = std::max (d, std::fabs (b[i] - bref[i]));
		}
		check ("firwin2 vs scipy", d, 1e-12);
		std::vector<double> x (mix[0].begin (), mix[0].end ());
		Mastering::filtfilt_fir (bref, x);
		std::vector<double> const yref = load (refs, "ito_filtfilt");
		d                              = 0;
		for (size_t i = 0; i < x.size (); ++i) {
			d = std::max (d, std::fabs (x[i] - yref[i]));
		}
		check ("filtfilt vs scipy", d, 1e-9);

		Planar n = mix;
		Mastering::normalize_input (mm, n);
		check ("input normalisation vs Audio_Effects_Normalizer", max_diff (n, load (refs, "ito_normalized")), 2e-4);

		/* a nearly mono mix: the Haas path of the stereo-image stage */
		Planar mono = planar (load (refs, "ito_mono_in"), 2);
		Mastering::normalize_input (mm, mono, std::vector<std::string> (1, "imager"));
		check ("stereo image stage, nearly mono (Haas)", max_diff (mono, load (refs, "ito_mono_imager")), 1e-5);

		std::vector<double> const pv = load (refs, "ito_chain_params");
		Planar                    c  = n;
		/* the chain on the reference's own normalised input */
		c = planar (load (refs, "ito_normalized"), 2);
		Mastering::apply_chain (mm, pv, c);
		check ("effects chain vs dasp-pytorch / torchcomp", max_diff (c, load (refs, "ito_chain_out")), 2e-4);

		/* end to end: normalise, embed the reference, predict, chain, -14 LUFS */
		Planar const      ref = planar (load (refs, "ito_ref"), 2);
		MasteringOptions  o;
		MasteringResult   r;
		if (!Mastering::run (Device::CPU, mix, 44100, ref, 44100, o, 0, r, err)) {
			fprintf (stderr, "mastering: %s\n", err.c_str ());
			return 2;
		}
		std::vector<double> const pw = load (refs, "ito_e2e_params");
		double                    pd = 0;
		for (size_t i = 0; i < pw.size () && i < r.settings.size (); ++i) {
			pd = std::max (pd, std::fabs (r.settings[i].norm - pw[i]));
		}
		check ("end to end: predicted settings (normalised)", pd, 1e-5);
		check ("end to end: mastered audio", max_diff (r.audio, load (refs, "ito_e2e_out")), 2e-4);
		/* -14 LUFS, or lower when that would peak above 0 dBFS (ITO-Master scales it down) */
		check ("end to end: output not louder than -14 LUFS", std::max (0.0, r.output_lufs + 14.0), 0.05);
		printf ("  %.1f s on %s; input %.1f LUFS, reference %.1f LUFS, output %.1f LUFS\n", r.seconds, r.device.c_str (),
		        r.input_lufs, r.reference_lufs, r.output_lufs);
	}

	printf ("\n%s\n", failures ? "SOME TESTS FAILED" : "all tests passed");
	return failures ? 1 : 0;
}
