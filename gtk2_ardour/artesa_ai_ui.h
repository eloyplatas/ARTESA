/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <memory>
#include <string>
#include <vector>

#include <ytkmm/comboboxtext.h>

#include "ai/runtime.h"
#include "ai/stem_separator.h"

#include "artesa_job.h"

namespace ARDOUR {
	class AudioRegion;
	class Session;
}

/** Artesa: pieces shared by the AI dialogs (audio to MIDI, sample search,
 * master to reference). */
namespace ArtesaAIUI {

/** "Auto (GPU if available)" + the devices the loaded ONNX Runtime has;
 * the preferred one (Preferences) selected. Loads the runtime first. */
void fill_devices (Gtk::ComboBoxText&);

/** The device chosen in a combo filled by fill_devices (remembered in the preferences). */
ArtesaAI::Device selected_device (Gtk::ComboBoxText&);

/** Select a device by name ("auto", "CPU", "CUDA", ...); false if the runtime has no such device. */
bool select_device (Gtk::ComboBoxText&, std::string const& name, std::string& error);

/** One line about ONNX Runtime for a dialog (markup). */
std::string runtime_markup ();

/** Start preparing a model (share/artesa_ai/prepare.py) on `job`'s worker.
 * False (with a message in `error`) if python3 or prepare.py is missing. */
bool prepare (std::string const& id, ArtesaJob& job, ArtesaJob::Done done, Gtk::ProgressBar* bar, std::string& error);

/** The audio of a region as it is stored (no gain, no fades), at most 2
 * channels, and the rate of its source. */
bool read_region (std::shared_ptr<ARDOUR::AudioRegion> const&, ArtesaAI::Planar& out, double& rate);

/** Write planar float audio as a 32-bit float WAV. */
bool write_wav (std::string const& path, ArtesaAI::Planar const& audio, double rate, std::string& error);

} // namespace ArtesaAIUI
