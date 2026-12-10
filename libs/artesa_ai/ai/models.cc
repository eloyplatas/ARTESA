/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>

#include <curl/curl.h>

#include "pbd/ccurl.h"

#include "ai/models.h"
#include "ai/restorer.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

/* Demucs v4 (MIT, Meta / Alexandre Défossez) exported to ONNX by the
 * demucs-onnx project (MIT), parity-verified against PyTorch. The
 * "fp16weights" files store weights in fp16 and compute in fp32: half the
 * download, same results (max abs diff ~6e-5). */
static std::string const hf = "https://huggingface.co/StemSplitio/";

static std::vector<ModelInfo>
make_catalog ()
{
	std::vector<ModelInfo> c;

	ModelInfo m;
	m.license     = "MIT (Demucs by Meta; ONNX export by demucs-onnx)";
	m.sample_rate = 44100;
	m.segment     = 343980; /* 7.8 s */
	m.input       = "mix";
	m.output      = "stems";

	m.id          = "htdemucs";
	m.title       = "4 stems - fast (HT-Demucs)";
	m.description = "Drums, bass, other, vocals. One network: the fastest choice.";
	m.kind        = ModelInfo::StemsSingle;
	m.sources     = { "drums", "bass", "other", "vocals" };
	m.files       = { { "htdemucs_fp16weights.onnx", hf + "htdemucs-onnx/resolve/main/htdemucs_fp16weights.onnx", 165612636, "" } };
	c.push_back (m);

	m.id          = "htdemucs_6s";
	m.title       = "6 stems - guitar and piano (HT-Demucs 6s)";
	m.description = "Drums, bass, other, vocals, guitar, piano. Piano separation is the weakest.";
	m.kind        = ModelInfo::StemsSingle;
	m.sources     = { "drums", "bass", "other", "vocals", "guitar", "piano" };
	m.files       = { { "htdemucs_6s_fp16weights.onnx", hf + "htdemucs-6s-onnx/resolve/main/htdemucs_6s_fp16weights.onnx", 170000000, "" } };
	c.push_back (m);

	m.id          = "htdemucs_ft";
	m.title       = "4 stems - best quality (HT-Demucs FT, 4x slower)";
	m.description = "Drums, bass, other, vocals. One fine-tuned network per stem.";
	m.kind        = ModelInfo::StemsSpecialist;
	m.sources     = { "drums", "bass", "other", "vocals" };
	m.files.clear ();
	for (std::string const& s : m.sources) {
		m.files.push_back ({ "htdemucs_ft_" + s + "_fp16weights.onnx",
		                     hf + "htdemucs-ft-" + s + "-onnx/resolve/main/htdemucs_ft_" + s + "_fp16weights.onnx",
		                     165000000, s });
	}
	c.push_back (m);

	/* converted on this machine by share/artesa_ai/prepare.py (PyTorch
	 * checkpoints): the sources are the stems the exporters write, lower case */
	m.files.clear ();
	m.kind        = ModelInfo::StemsPrepared;
	m.input       = "";
	m.output      = "";
	m.segment     = 0;

	m.id          = "stems-bs-roformer-sw";
	m.title       = "6 stems - best quality (BS-RoFormer SW)";
	m.description = "Bass, drums, other, vocals, guitar, piano. About 3 dB cleaner than HT-Demucs on vocals, bass and drums; slow on the CPU.";
	m.license     = "CC BY-NC-SA 4.0 (jarredou; non-commercial)";
	m.sources     = { "bass", "drums", "other", "vocals", "guitar", "piano" };
	m.download    = "~700 MB";
	c.push_back (m);

	m.id          = "stems-mini";
	m.title       = "4 stems - light (Mini-BS-RoFormer V2)";
	m.description = "Bass, drums, other, vocals. A small BS-RoFormer (46.8 M parameters), run by PyTorch on the CPU.";
	m.license     = "CC BY-NC 4.0 (HiDolen; non-commercial)";
	m.sources     = { "bass", "drums", "other", "vocals" };
	m.download    = "~190 MB";
	c.push_back (m);

	m.id          = "stems-deux";
	m.title       = "Vocals / instrumental (Mel-Band RoFormer deux)";
	m.description = "Two stems, both from the network: cleaner vocals than any multi-stem model.";
	m.license     = "CC BY-NC 4.0 (becruily; non-commercial)";
	m.sources     = { "vocals", "instrumental" };
	m.download    = "~900 MB";
	c.push_back (m);

	m.id          = "stems-guitar";
	m.title       = "Guitar / rest (Mel-Band RoFormer guitar)";
	m.description = "The guitars, and everything else (the mix minus the guitars).";
	m.license     = "no license stated (becruily; personal use)";
	m.sources     = { "guitar", "other" };
	m.download    = "~100 MB";
	c.push_back (m);

	m.id          = "stems-drumsep";
	m.title       = "Drum parts (DrumSep MDX23C)";
	m.description = "Kick, snare, toms, hi-hat, ride, crash. For a drum track or a drums stem, not a full mix.";
	m.license     = "no license stated (aufr33 and jarredou; personal use)";
	m.sources     = { "kick", "snare", "toms", "hh", "ride", "crash" };
	m.download    = "~440 MB";
	c.push_back (m);

	return c;
}

uint64_t
ModelInfo::total_size () const
{
	uint64_t t = 0;
	for (auto const& f : files) {
		t += f.size;
	}
	return t;
}

static std::mutex  dir_lock;
static std::string custom_dir;

std::vector<ModelInfo> const&
Models::catalog ()
{
	static std::vector<ModelInfo> c = make_catalog ();
	return c;
}

ModelInfo const*
Models::find (std::string const& id)
{
	for (auto const& m : catalog ()) {
		if (m.id == id) {
			return &m;
		}
	}
	return 0;
}

std::string
Models::dir ()
{
	std::lock_guard<std::mutex> lm (dir_lock);
	if (!custom_dir.empty ()) {
		return custom_dir;
	}
	char const* xdg = getenv ("XDG_DATA_HOME");
	if (xdg && *xdg) {
		return (fs::path (xdg) / "artesa" / "models").string ();
	}
	char const* h = getenv ("HOME");
	return (fs::path (h ? h : "/tmp") / ".local" / "share" / "artesa" / "models").string ();
}

void
Models::set_dir (std::string const& d)
{
	std::lock_guard<std::mutex> lm (dir_lock);
	custom_dir = d;
	if (custom_dir.size () > 1 && custom_dir[0] == '~' && custom_dir[1] == '/') {
		char const* h = getenv ("HOME");
		custom_dir = std::string (h ? h : "") + custom_dir.substr (1);
	}
}

std::string
Models::path (ModelFile const& f)
{
	return (fs::path (dir ()) / f.name).string ();
}

bool
Models::installed (ModelInfo const& m)
{
	if (m.kind == ModelInfo::StemsPrepared) {
		return RestoreModels::installed (m.id);
	}
	std::error_code ec;
	for (auto const& f : m.files) {
		if (!fs::is_regular_file (path (f), ec)) {
			return false;
		}
	}
	return true;
}

bool
Models::remove (ModelInfo const& m)
{
	std::error_code ec;
	bool            ok = true;
	if (m.kind == ModelInfo::StemsPrepared) {
		RestoreModelInfo info;
		if (RestoreModels::installed (m.id, &info)) {
			fs::remove_all (info.onnx_path, ec);
		}
		fs::remove (fs::path (dir ()) / (m.id + ".json"), ec);
		return !ec;
	}
	for (auto const& f : m.files) {
		if (fs::exists (path (f), ec) && !fs::remove (path (f), ec)) {
			ok = false;
		}
	}
	return ok;
}

namespace {

struct Transfer {
	FILE*                        out;
	std::function<bool (double)> progress;
	uint64_t                     done_before; ///< bytes of previous files
	uint64_t                     total;       ///< all files (estimate)
	bool                         cancelled;
};

size_t
write_cb (char* ptr, size_t size, size_t nmemb, void* user)
{
	Transfer* t = (Transfer*)user;
	return fwrite (ptr, size, nmemb, t->out);
}

int
progress_cb (void* user, curl_off_t dltotal, curl_off_t dlnow, curl_off_t, curl_off_t)
{
	Transfer* t = (Transfer*)user;
	if (!t->progress) {
		return 0;
	}
	double const frac = t->total ? (double)(t->done_before + (uint64_t)dlnow) / (double)t->total : 0.0;
	if (!t->progress (frac > 1.0 ? 1.0 : frac)) {
		t->cancelled = true;
		return 1; /* abort */
	}
	(void)dltotal;
	return 0;
}

} // namespace

bool
Models::download (ModelInfo const& m, std::function<bool (double)> progress, std::string& error)
{
	if (m.kind == ModelInfo::StemsPrepared) {
		error = "this model is prepared (converted) on this machine: use Prepare";
		return false;
	}
	std::error_code ec;
	fs::create_directories (dir (), ec);
	if (ec) {
		error = "cannot create " + dir () + ": " + ec.message ();
		return false;
	}

	uint64_t done = 0;
	uint64_t const total = m.total_size ();

	for (auto const& f : m.files) {
		std::string const dest = path (f);
		if (fs::is_regular_file (dest, ec)) {
			done += f.size;
			continue;
		}

		std::string const part = dest + ".part";
		FILE* out = fopen (part.c_str (), "wb");
		if (!out) {
			error = "cannot write " + part;
			return false;
		}

		Transfer t = { out, progress, done, total, false };

		PBD::CCurl cc;
		CURL*      c = cc.curl ();
		curl_easy_setopt (c, CURLOPT_URL, f.url.c_str ());
		curl_easy_setopt (c, CURLOPT_FOLLOWLOCATION, 1L);
		curl_easy_setopt (c, CURLOPT_FAILONERROR, 1L);
		curl_easy_setopt (c, CURLOPT_WRITEFUNCTION, write_cb);
		curl_easy_setopt (c, CURLOPT_WRITEDATA, &t);
		curl_easy_setopt (c, CURLOPT_NOPROGRESS, 0L);
		curl_easy_setopt (c, CURLOPT_XFERINFOFUNCTION, progress_cb);
		curl_easy_setopt (c, CURLOPT_XFERINFODATA, &t);
		curl_easy_setopt (c, CURLOPT_USERAGENT, "Artesa");
		curl_easy_setopt (c, CURLOPT_CONNECTTIMEOUT, 30L);

		CURLcode const rc = curl_easy_perform (c);
		fclose (out);

		if (rc != CURLE_OK) {
			fs::remove (part, ec);
			error = t.cancelled ? std::string ("cancelled") : (f.url + ": " + curl_easy_strerror (rc));
			return false;
		}
		fs::rename (part, dest, ec);
		if (ec) {
			error = "cannot rename " + part + ": " + ec.message ();
			return false;
		}
		done += f.size;
	}
	if (progress) {
		progress (1.0);
	}
	return true;
}
