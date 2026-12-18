/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <cstring>

#include <sndfile.h>

#include <glibmm/markup.h>

#include "pbd/compose.h"

#include "ardour/audioregion.h"
#include "ardour/audiosource.h"
#include "ardour/rc_configuration.h"

#include "ai/models.h"

#include "artesa_ai_ui.h"
#include "artesa_prepare.h"
#include "stem_separation_dialog.h"

#include "pbd/i18n.h"

using namespace ArtesaAI;
using std::string;

void
ArtesaAIUI::fill_devices (Gtk::ComboBoxText& c)
{
	StemSeparationDialog::ensure_runtime ();
	c.clear_items ();
	c.append_text (_("Auto (GPU if available)"));
	RuntimeInfo const ri = Runtime::instance ().info ();
	for (Device d : ri.devices) {
		c.append_text (device_name (d));
	}
	c.set_active (0);
	Device const pref = device_from_name (ARDOUR::Config->get_ai_device ());
	for (size_t i = 0; i < ri.devices.size (); ++i) {
		if (pref != Device::Auto && ri.devices[i] == pref) {
			c.set_active ((int)i + 1);
		}
	}
}

Device
ArtesaAIUI::selected_device (Gtk::ComboBoxText& c)
{
	Device            dev = Device::Auto;
	int const         i   = c.get_active_row_number ();
	RuntimeInfo const ri  = Runtime::instance ().info ();
	if (i > 0 && i - 1 < (int)ri.devices.size ()) {
		dev = ri.devices[i - 1];
	}
	ARDOUR::Config->set_ai_device (device_name (dev));
	return dev;
}

bool
ArtesaAIUI::select_device (Gtk::ComboBoxText& c, string const& name, string& error)
{
	if (name.empty () || name == "auto" || name == "Auto") {
		c.set_active (0);
		return true;
	}
	RuntimeInfo const ri = Runtime::instance ().info ();
	for (size_t i = 0; i < ri.devices.size (); ++i) {
		if (device_name (ri.devices[i]) == name) {
			c.set_active ((int)i + 1);
			return true;
		}
	}
	error = string_compose ("the loaded ONNX Runtime cannot use device '%1'", name);
	return false;
}

string
ArtesaAIUI::runtime_markup ()
{
	StemSeparationDialog::ensure_runtime ();
	RuntimeInfo const ri = Runtime::instance ().info ();
	if (ri.loaded) {
		string devs;
		for (Device d : ri.devices) {
			devs += (devs.empty () ? "" : ", ") + device_name (d);
		}
		return string_compose (_("ONNX Runtime %1 (%2)"), Glib::Markup::escape_text (ri.version), Glib::Markup::escape_text (devs));
	}
	return Glib::Markup::escape_text (
	        _("ONNX Runtime was not found: install it (sudo apt install libonnxruntime1.21) or download it from Region > Separate Stems."));
}

bool
ArtesaAIUI::prepare (string const& id, ArtesaJob& job, ArtesaJob::Done done, Gtk::ProgressBar* bar, string& error)
{
	string python, script;
	if (!ArtesaPrepare::find (python, script, error)) {
		return false;
	}
	string const out_dir = Models::dir ();
	ArtesaJob*   j       = &job;
	return job.start ([j, python, script, id, out_dir] (ArtesaJob::Progress const& p, string& err) {
		return ArtesaPrepare::run (python, script, id, out_dir, *j, p, err);
	}, done, bar);
}

bool
ArtesaAIUI::read_region (std::shared_ptr<ARDOUR::AudioRegion> const& r, Planar& out, double& rate)
{
	ARDOUR::samplecnt_t const len = r->length_samples ();
	uint32_t const            nch = std::min<uint32_t> (2, r->n_channels ());
	out.assign (nch, std::vector<float> ((size_t)std::max<ARDOUR::samplecnt_t> (0, len), 0.f));
	for (uint32_t c = 0; c < nch; ++c) {
		if (r->read (out[c].data (), 0, len, (int)c) != len) {
			return false;
		}
	}
	rate = r->audio_source () ? (double)r->audio_source ()->sample_rate () : 48000.0;
	return len > 0;
}

bool
ArtesaAIUI::write_wav (string const& path, Planar const& a, double rate, string& error)
{
	if (a.empty ()) {
		error = "no audio";
		return false;
	}
	SF_INFO info;
	memset (&info, 0, sizeof (info));
	info.samplerate = (int)rate;
	info.channels   = (int)a.size ();
	info.format     = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
	SNDFILE* f      = sf_open (path.c_str (), SFM_WRITE, &info);
	if (!f) {
		error = string_compose ("cannot write %1: %2", path, sf_strerror (0));
		return false;
	}
	size_t const       n = a[0].size ();
	std::vector<float> inter (n * a.size ());
	for (size_t i = 0; i < n; ++i) {
		for (size_t c = 0; c < a.size (); ++c) {
			inter[i * a.size () + c] = a[c][i];
		}
	}
	bool const ok = sf_writef_float (f, inter.data (), (sf_count_t)n) == (sf_count_t)n;
	sf_close (f);
	if (!ok) {
		error = "write failed: " + path;
	}
	return ok;
}
