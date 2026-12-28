/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Artesa remote tools, layer 2: the session around the tracks.
 *  - export/*  export the mix or stems with an export preset; loudness analysis
 *  - video/*   Session > Open Video / Remove Video, offset, monitor, export to video
 *  - groups/*  route groups
 *  - vca/*     VCA masters and their assignments
 *  - ports/*   audio/MIDI connections (tracks, buses, hardware)
 */

#include <algorithm>
#include <ctime>
#include <map>
#include <set>

#include <unistd.h>

#include <glib/gstdio.h>
#include <glibmm/fileutils.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>

#include "pbd/compose.h"
#include "pbd/file_utils.h"

#include "ardour/artesa_console.h"
#include "ardour/audio_port.h"
#include "ardour/audioengine.h"
#include "ardour/dB.h"
#include "ardour/export_analysis.h"
#include "ardour/export_channel.h"
#include "ardour/export_channel_configuration.h"
#include "ardour/export_filename.h"
#include "ardour/export_format_specification.h"
#include "ardour/export_handler.h"
#include "ardour/export_preset.h"
#include "ardour/export_profile_manager.h"
#include "ardour/export_status.h"
#include "ardour/export_timespan.h"
#include "ardour/io.h"
#include "ardour/location.h"
#include "ardour/midi_port.h"
#include "ardour/port.h"
#include "ardour/route.h"
#include "ardour/route_group.h"
#include "ardour/session.h"
#include "ardour/session_directory.h"
#include "ardour/simple_export.h"
#include "ardour/track.h"
#include "ardour/vca.h"
#include "ardour/vca_manager.h"

#include "ardour_ui.h"
#include "artesa_loudness.h"
#include "artesa_remote.h"
#include "export_video_dialog.h"
#include "public_editor.h"
#include "selection.h"
#include "video_timeline.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::string;

namespace ArtesaRemoteGUI {

namespace {

/* ------------------------------------------------------------------- export */

/** SimpleExport (master bus, one preset) extended with stems, normalisation
 * and analysis results. */
class RemoteExport : public ARDOUR::SimpleExport
{
public:
	std::vector<std::pair<string, string> > presets ()
	{
		std::vector<std::pair<string, string> > r;
		for (auto const& p : _manager->get_presets ()) {
			r.push_back (std::make_pair (p->name (), p->id ().to_s ()));
		}
		return r;
	}

	bool choose_preset (string const& want, string& err)
	{
		string const w = lower (want.empty () ? string ("wav") : want);
		ExportPresetPtr hit;
		/* exact name or id, else the only preset whose name contains it */
		for (auto const& p : _manager->get_presets ()) {
			if (lower (p->name ()) == w || p->id ().to_s () == w) {
				hit = p;
				break;
			}
		}
		if (!hit) {
			int n = 0;
			for (auto const& p : _manager->get_presets ()) {
				if (lower (p->name ()).find (w) != string::npos) {
					hit = p;
					++n;
				}
			}
			if (n > 1) {
				err = "More than one export preset matches '" + want + "' (see export/presets)";
				return false;
			}
		}
		if (!hit) {
			err = "No export preset '" + want + "' (see export/presets)";
			return false;
		}
		if (!set_preset (hit->id ().to_s ())) {
			err = "Could not load the export preset";
			return false;
		}
		return true;
	}

	/** numbered: name the files by position and not by track */
	void stems (std::vector<std::shared_ptr<Route> > const& routes, bool numbered = false)
	{
		_manager->clear_channel_configs ();
		int count = 0;
		for (auto const& route : routes) {
			string const file_name = numbered ? string_compose ("no%1no", count++) : route->name ();
			ExportProfileManager::ChannelConfigStatePtr state;
			for (uint32_t i = 0; i < route->n_outputs ().n_audio (); ++i) {
				std::shared_ptr<AudioPort> port = route->output ()->audio (i);
				if (!port) {
					continue;
				}
				ExportChannelPtr   ch (new PortExportChannel ());
				PortExportChannel* pec = static_cast<PortExportChannel*> (ch.get ());
				pec->add_port (port);
				if (!state) {
					state = _manager->add_channel_config ();
				}
				state->config->register_channel (ch);
			}
			if (state) {
				state->config->set_name (file_name);
			}
		}
		_stems = true;
		_n_stems = routes.size ();
		_stem_name = routes.empty () ? string () : routes.front ()->name ();
	}

	void as_float ()
	{
		for (auto const& fm : _manager->get_formats ()) {
			fm->format->set_sample_format (ExportFormatBase::SF_Float);
			fm->format->set_dither_type (ExportFormatBase::D_None);
		}
	}

	void normalize (std::optional<double> lufs, std::optional<double> dbtp, std::optional<double> dbfs)
	{
		for (auto const& fm : _manager->get_formats ()) {
			std::shared_ptr<ExportFormatSpecification> f = fm->format;
			if (lufs) {
				f->set_normalize (true);
				f->set_normalize_loudness (true);
				f->set_normalize_lufs (*lufs);
				f->set_normalize_dbtp (dbtp.value_or (-1.0));
				f->set_use_tp_limiter (true);
			} else if (dbfs) {
				f->set_normalize (true);
				f->set_normalize_loudness (false);
				f->set_normalize_dbfs (*dbfs);
			}
		}
	}

	/** export [start, end) into folder; analysis per file in `analysis` (JSON) */
	bool run (samplepos_t start, samplepos_t end, string const& name, string const& folder, string& analysis, string& err)
	{
		if (!_session) {
			err = "No session loaded";
			return false;
		}
		if (start >= end) {
			err = "Empty export range";
			return false;
		}
		if (_manager->get_channel_configs ().empty () || _manager->get_channel_configs ().front ()->config->get_n_chans () == 0) {
			err = "Nothing to export (no master bus or no outputs)";
			return false;
		}
		g_mkdir_with_parents (folder.c_str (), 0755);

		auto ts = _manager->get_timespans ();
		if (ts.front ()->timespans->size () < 1) {
			ts.front ()->timespans->push_back (_handler->add_timespan ());
		}
		/* Ardour names stem files after their track only when there are several */
		ts.front ()->timespans->front ()->set_name (_stems && _n_stems == 1 ? name + "_" + _stem_name : name);
		ts.front ()->timespans->front ()->set_realtime (false);
		ts.front ()->timespans->front ()->set_range (start, end);

		for (auto const& fm : _manager->get_formats ()) {
			fm->format->set_analyse (true);
			for (auto const& fn : _manager->get_filenames ()) {
				fn->filename->set_folder (folder);
				fn->filename->set_timespan (ts.front ()->timespans->front ());
				fn->filename->include_timespan       = true;
				fn->filename->include_channel_config = _stems;
				fn->filename->include_session        = false;
				fn->filename->include_label          = false;
			}
		}

		_manager->prepare_for_export ();
		try {
			if (0 != _handler->do_export ()) {
				err = "Export failed to start";
				return false;
			}
		} catch (std::exception& e) {
			err = string ("Export failed: ") + e.what ();
			return false;
		}
		while (_status->running ()) {
			GUIIdle ();
			Glib::usleep (10000);
			if (progress && _status->total_samples > 0 && !progress (_status->processed_samples / (double)_status->total_samples)) {
				_status->abort ();
			}
		}

		written.clear ();
		std::ostringstream a;
		a << "[";
		bool first = true;
		for (auto const& r : _status->result_map) {
			ExportAnalysisPtr const& p = r.second;
			written.push_back (r.first);
			a << (first ? "" : ",") << "{\"file\":" << q (r.first)
			  << ",\"peakDbfs\":" << num (accurate_coefficient_to_dB (p->peak));
			if (p->have_dbtp) {
				a << ",\"truePeakDbtp\":" << num (accurate_coefficient_to_dB (p->truepeak));
			}
			if (p->have_loudness && p->integrated_loudness <= -199) {
				a << ",\"silent\":true";
			} else if (p->have_loudness) {
				a << ",\"integratedLufs\":" << num (p->integrated_loudness)
				  << ",\"loudnessRangeLu\":" << num (p->loudness_range)
				  << ",\"maxShortTermLufs\":" << num (p->max_loudness_short)
				  << ",\"maxMomentaryLufs\":" << num (p->max_loudness_momentary);
			}
			if (p->normalized) {
				a << ",\"normalizationGainDb\":" << num (accurate_coefficient_to_dB (p->norm_gain_factor));
			}
			a << "}";
			first = false;
		}
		a << "]";
		analysis = a.str ();

		_status->finish (TRS_UI);
		if (_status->aborted ()) {
			err = "Export aborted";
			return false;
		}
		return true;
	}

	std::vector<string>          written;  ///< by run()
	std::function<bool (double)> progress; ///< false: abort

private:
	static string lower (string s)
	{
		std::transform (s.begin (), s.end (), s.begin (), [] (unsigned char c) { return (char)tolower (c); });
		return s;
	}

	bool   _stems   = false;
	size_t _n_stems = 0;
	string _stem_name;
};

/** export range from args: start/end, or range = session | loop | selection */
bool
export_range (pt::ptree const& a, samplepos_t& start, samplepos_t& end, string& err)
{
	Session* s = session ();
	std::optional<int64_t> st = get_time (a, "start");
	std::optional<int64_t> en = get_time (a, "end");
	if (st || en) {
		if (!st || !en) {
			err = "Give both start and end";
			return false;
		}
		start = *st;
		end   = *en;
		return true;
	}
	string const r = get_str (a, "range").value_or ("session");
	Location*    l = 0;
	if (r == "session") {
		l = s->locations ()->session_range_location ();
	} else if (r == "loop") {
		l = s->locations ()->auto_loop_location ();
	} else if (r == "selection") {
		TimeSelection const& ts = PublicEditor::instance ().get_selection ().time;
		if (ts.empty ()) {
			err = "No time selection in the editor";
			return false;
		}
		start = ts.start_sample ();
		end   = ts.end_sample ();
		return true;
	} else {
		err = "range must be session, loop or selection (or give start/end)";
		return false;
	}
	if (!l) {
		err = "The session has no " + r + " range";
		return false;
	}
	start = l->start_sample ();
	end   = l->end_sample ();
	return true;
}

std::vector<std::shared_ptr<Route> >
routes_arg (pt::ptree const& a, string const& key, bool default_tracks, string& err)
{
	std::vector<std::shared_ptr<Route> > r;
	std::vector<string>                  ids = get_str_array (a, key);
	if (ids.empty () && default_tracks) {
		std::shared_ptr<RouteList const> rl = session ()->get_routes ();
		for (auto const& x : *rl) {
			if (std::dynamic_pointer_cast<Track> (x) && !x->is_hidden ()) {
				r.push_back (x);
			}
		}
		return r;
	}
	for (auto const& id : ids) {
		std::shared_ptr<Route> x = route_by_id (id);
		if (!x) {
			err = "No track or bus with id " + id;
			r.clear ();
			return r;
		}
		r.push_back (x);
	}
	return r;
}

bool
do_export (pt::ptree const& a, std::ostringstream& out, string& err, bool stems, bool analyze_only)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	samplepos_t start, end;
	if (!export_range (a, start, end, err)) {
		return false;
	}
	std::vector<std::shared_ptr<Route> > routes;
	if (stems) {
		routes = routes_arg (a, "routeIds", true, err);
		if (routes.empty ()) {
			if (err.empty ()) {
				err = "No tracks to export";
			}
			return false;
		}
	}

	RemoteExport ex;
	ex.set_session (s);
	if (!ex.choose_preset (analyze_only ? string ("wav") : get_str (a, "preset").value_or ("wav"), err)) {
		return false;
	}
	if (stems) {
		ex.stems (routes);
	}
	if (!analyze_only) {
		ex.normalize (get_num (a, "normalizeLufs"), get_num (a, "truePeakDbtp"), get_num (a, "normalizeDbfs"));
	}

	string folder = analyze_only ? Glib::build_filename (g_get_tmp_dir (), string_compose ("artesa-analysis-%1", (long)getpid ()))
	                             : get_str (a, "folder").value_or (s->session_directory ().export_path ());
	string const name = get_str (a, "name").value_or (analyze_only ? string ("analysis") : s->snap_name ());

	/* what is in the folder before, to tell which files this export wrote */
	auto snapshot = [&folder] () {
		std::map<string, std::pair<int64_t, int64_t> > m;
		std::vector<string>                            all;
		PBD::find_files_matching_pattern (all, folder, "*");
		for (auto const& f : all) {
			GStatBuf sb;
			if (g_stat (f.c_str (), &sb) == 0) {
				m[f] = std::make_pair ((int64_t)sb.st_mtime, (int64_t)sb.st_size);
			}
		}
		return m;
	};
	std::map<string, std::pair<int64_t, int64_t> > const before = snapshot ();

	string analysis;
	if (!ex.run (start, end, name, folder, analysis, err)) {
		return false;
	}

	/* the files written: new ones, and those the export overwrote (named in the analysis) */
	std::vector<string> files;
	if (!analyze_only) {
		for (auto const& f : snapshot ()) {
			auto i = before.find (f.first);
			if (i == before.end () || i->second != f.second || analysis.find (q (f.first)) != string::npos) {
				files.push_back (f.first);
			}
		}
	} else {
		std::vector<string> all;
		PBD::find_files_matching_pattern (all, folder, "*");
		for (auto const& f : all) {
			g_unlink (f.c_str ());
		}
		g_rmdir (folder.c_str ());
	}

	double const sr = s->nominal_sample_rate ();
	out << "{\"startSample\":" << start << ",\"endSample\":" << end << ",\"seconds\":" << num ((end - start) / sr);
	if (!analyze_only) {
		out << ",\"folder\":" << q (folder) << ",\"files\":[";
		for (size_t i = 0; i < files.size (); ++i) {
			out << (i ? "," : "") << q (files[i]);
		}
		out << "]";
	}
	out << ",\"analysis\":" << analysis << "}";
	return true;
}

} // namespace

bool
measure_outputs (std::vector<std::shared_ptr<Route> > const& routes, samplepos_t start, samplepos_t end,
                 std::function<bool (double)> const& progress, std::vector<std::pair<double, double> >& levels, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	RemoteExport ex;
	ex.set_session (s);
	if (!ex.choose_preset ("wav", err)) {
		return false;
	}
	ex.stems (routes, true);
	ex.as_float (); /* over 0 dBFS, too */
	ex.progress = [&progress] (double f) { return !progress || progress (.7 * f); };
	string const folder = Glib::build_filename (g_get_tmp_dir (), string_compose ("artesa-levels-%1", (long)getpid ()));
	string       json;
	bool const   ok = ex.run (start, end, "levels", folder, json, err);

	levels.assign (routes.size (), std::make_pair (-200., -200.));
	bool stopped = false;
	for (size_t x = 0; ok && !stopped && x < ex.written.size (); ++x) {
		/* the export's own analysis is coarser */
		ArtesaLoudness::Item i;
		i.path = ex.written[x];
		off_gui_thread ([&i] () { ArtesaLoudness::measure (i, std::function<bool (double)> ()); });
		stopped = progress && !progress (.7 + .3 * (x + 1) / ex.written.size ());
		for (size_t n = 0; n < routes.size (); ++n) {
			if (routes.size () == 1 || Glib::path_get_basename (i.path).find (string_compose ("no%1no", n)) != string::npos) {
				levels[n] = std::make_pair (i.lufs, i.dbtp);
			}
		}
	}
	std::vector<string> all;
	PBD::find_files_matching_pattern (all, folder, "*");
	for (auto const& f : all) {
		g_unlink (f.c_str ());
	}
	g_rmdir (folder.c_str ());
	return ok;
}

namespace {

bool
export_presets (pt::ptree const&, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	RemoteExport ex;
	ex.set_session (s);
	out << "{\"presets\":[";
	bool first = true;
	for (auto const& p : ex.presets ()) {
		out << (first ? "" : ",") << "{\"name\":" << q (p.first) << ",\"id\":" << q (p.second) << "}";
		first = false;
	}
	out << "]}";
	return true;
}

bool
export_mix (pt::ptree const& a, std::ostringstream& out, string& err)
{
	return do_export (a, out, err, false, false);
}

bool
export_stems (pt::ptree const& a, std::ostringstream& out, string& err)
{
	return do_export (a, out, err, true, false);
}

bool
analyze_loudness (pt::ptree const& a, std::ostringstream& out, string& err)
{
	bool const tracks = !get_str_array (a, "routeIds").empty () || get_bool (a, "perTrack").value_or (false);
	return do_export (a, out, err, tracks, true);
}

/* -------------------------------------------------------------------- video */

XMLNode*
video_state ()
{
	Session* s = session ();
	return s ? s->extra_xml (X_("Videotimeline")) : 0;
}

bool
video_info (pt::ptree const&, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	VideoTimeLine* vt   = ARDOUR_UI::instance ()->video_timeline;
	XMLNode*       node = video_state ();
	string         file, orig;
	if (node) {
		node->get_property (X_("Filename"), file);
		node->get_property (X_("OriginalVideoFile"), orig);
	}
	double const sr = s->nominal_sample_rate ();
	out << "{\"open\":" << b (node && !file.empty () && vt->get_duration () > 0);
	if (node && !file.empty ()) {
		out << ",\"file\":" << q (file);
		if (!orig.empty ()) {
			out << ",\"originalFile\":" << q (orig);
		}
		out << ",\"fps\":" << num (vt->get_video_file_fps ()) << ",\"durationSamples\":" << vt->get_duration ()
		    << ",\"durationSeconds\":" << num (vt->get_duration () / sr) << ",\"offsetSamples\":" << vt->get_offset ()
		    << ",\"offsetSeconds\":" << num (vt->get_offset () / sr) << ",\"offsetLocked\":" << b (vt->is_offset_locked ());
	}
	out << ",\"monitorAvailable\":" << b (vt->found_xjadeo ()) << "}";
	return true;
}

bool
video_open (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::optional<string> path = get_str (a, "path");
	if (!path || path->empty ()) {
		err = "Missing 'path' (a video file on this machine)";
		return false;
	}
	if (!ARDOUR_UI::instance ()->remote_open_video (*path, get_bool (a, "extractAudio").value_or (false),
	                                               get_bool (a, "autoFps").value_or (true), get_bool (a, "monitor").value_or (false), err)) {
		return false;
	}
	return video_info (a, out, err);
}

bool
video_close (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	ARDOUR_UI::instance ()->remove_video ();
	return video_info (a, out, err);
}

bool
video_set_offset (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!video_state ()) {
		err = "No video is open";
		return false;
	}
	VideoTimeLine*         vt = ARDOUR_UI::instance ()->video_timeline;
	std::optional<int64_t> t  = get_time (a, "");
	if (t) {
		if (vt->is_offset_locked () && !get_bool (a, "lock").has_value ()) {
			err = "The video offset is locked (pass lock=false to change it)";
			return false;
		}
		vt->set_offset_locked (false);
		vt->set_offset (*t);
		vt->save_undo ();
	}
	if (std::optional<bool> l = get_bool (a, "lock")) {
		vt->set_offset_locked (*l);
	}
	return video_info (a, out, err);
}

bool
video_monitor (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!video_state ()) {
		err = "No video is open";
		return false;
	}
	bool const open = get_bool (a, "open").value_or (true);
	PublicEditor::instance ().set_xjadeo_sensitive (true);
	PublicEditor::instance ().toggle_xjadeo_proc (open ? 1 : 0);
	out << "{\"monitor\":" << b (open) << "}";
	return true;
}

bool
video_export (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	string const range_s = get_str (a, "range").value_or ("session");
	int const    range   = range_s == "session" ? 0 : range_s == "video" ? 1 : range_s == "selection" ? 2 : -1;
	if (range < 0) {
		err = "range must be session, video or selection";
		return false;
	}
	string const outfile = get_str (a, "path").value_or (Glib::build_filename (s->session_directory ().export_path (), "export.mp4"));

	ExportVideoDialog* d = new ExportVideoDialog ();
	d->set_session (s);
	d->apply_state (PublicEditor::instance ().get_selection ().time, range == 2);

	/* blocking: wait here (GUI events keep running) until it is done */
	bool   finished = false, ok = false;
	string msg;
	if (!d->remote_export (outfile, range, get_bool (a, "normalize").value_or (false), get_bool (a, "overwrite").value_or (false),
	                       [&] (bool k, string const& m) { finished = true; ok = k; msg = m; }, err)) {
		delete d;
		return false;
	}
	while (!finished) {
		Gtk::Main::iteration (false);
		Glib::usleep (5000);
	}
	Glib::signal_idle ().connect_once ([d] () { delete d; });
	if (!ok) {
		err = msg;
		return false;
	}
	out << "{\"file\":" << q (msg) << "}";
	return true;
}

/* ------------------------------------------------------------------- groups */

std::shared_ptr<RouteGroup>
group_arg (pt::ptree const& a, string& err)
{
	string const n = get_str (a, "name").value_or ("");
	std::shared_ptr<RouteGroup> g = session ()->route_group_by_name (n);
	if (!g) {
		err = "No route group named '" + n + "' (see groups/list)";
	}
	return g;
}

void
group_json (std::ostringstream& out, std::shared_ptr<RouteGroup> const& g)
{
	out << "{\"name\":" << q (g->name ()) << ",\"active\":" << b (g->is_active ()) << ",\"shares\":{"
	    << "\"gain\":" << b (g->is_gain ()) << ",\"relative\":" << b (g->is_relative ()) << ",\"mute\":" << b (g->is_mute ())
	    << ",\"solo\":" << b (g->is_solo ()) << ",\"recenable\":" << b (g->is_recenable ()) << ",\"select\":" << b (g->is_select ())
	    << ",\"routeActive\":" << b (g->is_route_active ()) << ",\"color\":" << b (g->is_color ()) << ",\"monitoring\":" << b (g->is_monitoring ())
	    << "},\"routes\":[";
	bool first = true;
	for (auto const& r : *g->route_list ()) {
		out << (first ? "" : ",") << "{\"id\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << "}";
		first = false;
	}
	out << "]}";
}

void
group_apply (pt::ptree const& a, std::shared_ptr<RouteGroup> const& g)
{
	if (std::optional<bool> v = get_bool (a, "active")) { g->set_active (*v, 0); }
	if (std::optional<bool> v = get_bool (a, "gain")) { g->set_gain (*v); }
	if (std::optional<bool> v = get_bool (a, "relative")) { g->set_relative (*v, 0); }
	if (std::optional<bool> v = get_bool (a, "mute")) { g->set_mute (*v); }
	if (std::optional<bool> v = get_bool (a, "solo")) { g->set_solo (*v); }
	if (std::optional<bool> v = get_bool (a, "recenable")) { g->set_recenable (*v); }
	if (std::optional<bool> v = get_bool (a, "select")) { g->set_select (*v); }
	if (std::optional<bool> v = get_bool (a, "routeActive")) { g->set_route_active (*v); }
	if (std::optional<bool> v = get_bool (a, "color")) { g->set_color (*v); }
	if (std::optional<bool> v = get_bool (a, "monitoring")) { g->set_monitoring (*v); }
}

bool
groups_list (pt::ptree const&, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	out << "{\"groups\":[";
	bool first = true;
	for (auto const& g : session ()->route_groups ()) {
		out << (first ? "" : ",");
		group_json (out, g);
		first = false;
	}
	out << "]}";
	return true;
}

bool
groups_create (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	string const n = get_str (a, "name").value_or ("");
	if (n.empty ()) {
		err = "Missing 'name'";
		return false;
	}
	if (s->route_group_by_name (n)) {
		err = "A group with that name exists";
		return false;
	}
	std::vector<std::shared_ptr<Route> > routes = routes_arg (a, "routeIds", false, err);
	if (!err.empty ()) {
		return false;
	}
	std::shared_ptr<RouteGroup> g = s->new_route_group (n);
	if (!g) {
		err = "Could not create the group";
		return false;
	}
	if (!s->route_group_by_name (n)) {
		s->add_route_group (g);
	}
	group_apply (a, g);
	for (auto const& r : routes) {
		g->add (r);
	}
	group_json (out, g);
	return true;
}

bool
groups_modify (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<RouteGroup> g = group_arg (a, err);
	if (!g) {
		return false;
	}
	std::vector<std::shared_ptr<Route> > add = routes_arg (a, "addRouteIds", false, err);
	std::vector<std::shared_ptr<Route> > rem = routes_arg (a, "removeRouteIds", false, err);
	if (!err.empty ()) {
		return false;
	}
	group_apply (a, g);
	for (auto const& r : add) {
		g->add (r);
	}
	for (auto const& r : rem) {
		g->remove (r);
	}
	if (std::optional<string> nn = get_str (a, "newName")) {
		g->set_name (*nn);
	}
	group_json (out, g);
	return true;
}

bool
groups_delete (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<RouteGroup> g = group_arg (a, err);
	if (!g) {
		return false;
	}
	string const n = g->name ();
	session ()->remove_route_group (g);
	out << "{\"deleted\":" << q (n) << "}";
	return true;
}

/* --------------------------------------------------------------------- VCAs */

void
vca_json (std::ostringstream& out, std::shared_ptr<VCA> const& v)
{
	Session* s = session ();
	out << "{\"id\":" << q (v->id ().to_s ()) << ",\"name\":" << q (v->name ()) << ",\"number\":" << v->number ()
	    << ",\"gainControlId\":" << q (v->gain_control ()->id ().to_s ()) << ",\"assigned\":[";
	bool                             first = true;
	std::shared_ptr<RouteList const> rl    = s->get_routes ();
	for (auto const& r : *rl) {
		std::vector<std::shared_ptr<VCA> > const m = r->masters (&s->vca_manager ());
		if (std::find (m.begin (), m.end (), v) != m.end ()) {
			out << (first ? "" : ",") << "{\"id\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << "}";
			first = false;
		}
	}
	out << "]}";
}

std::shared_ptr<VCA>
vca_arg (pt::ptree const& a, string& err)
{
	std::shared_ptr<VCA> v = std::dynamic_pointer_cast<VCA> (stripable_by_id (get_str (a, "vcaId").value_or ("")));
	if (!v) {
		err = "No VCA with that vcaId (see vca/list)";
	}
	return v;
}

bool
vca_list (pt::ptree const&, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	out << "{\"vcas\":[";
	bool first = true;
	for (auto const& v : session ()->vca_manager ().vcas ()) {
		out << (first ? "" : ",");
		vca_json (out, v);
		first = false;
	}
	out << "]}";
	return true;
}

bool
vca_create (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::vector<std::shared_ptr<Route> > routes = routes_arg (a, "routeIds", false, err);
	if (!err.empty ()) {
		return false;
	}
	VCAList l = s->vca_manager ().create_vca (1, get_str (a, "name").value_or (""));
	if (l.empty ()) {
		err = "Could not create the VCA";
		return false;
	}
	for (auto const& r : routes) {
		r->assign (l.front ());
	}
	vca_json (out, l.front ());
	return true;
}

bool
vca_assign (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<VCA> v = vca_arg (a, err);
	if (!v) {
		return false;
	}
	std::vector<std::shared_ptr<Route> > add = routes_arg (a, "routeIds", false, err);
	std::vector<std::shared_ptr<Route> > rem = routes_arg (a, "unassignRouteIds", false, err);
	if (!err.empty ()) {
		return false;
	}
	for (auto const& r : add) {
		r->assign (v);
	}
	for (auto const& r : rem) {
		r->unassign (v);
	}
	vca_json (out, v);
	return true;
}

bool
vca_delete (pt::ptree const& a, std::ostringstream& out, string& err)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	std::shared_ptr<VCA> v = vca_arg (a, err);
	if (!v) {
		return false;
	}
	string const n = v->name ();
	session ()->vca_manager ().remove_vca (v);
	out << "{\"deleted\":" << q (n) << "}";
	return true;
}

/* -------------------------------------------------------------------- ports */

void
port_json (std::ostringstream& out, std::shared_ptr<Port> const& p)
{
	std::vector<string> c;
	p->get_connections (c);
	out << "{\"name\":" << q (p->name ()) << ",\"type\":" << q (p->type ().to_string ())
	    << ",\"direction\":" << q (p->receives_input () ? "input" : "output") << ",\"connections\":[";
	for (size_t i = 0; i < c.size (); ++i) {
		out << (i ? "," : "") << q (c[i]);
	}
	out << "]}";
}

bool
ports_list (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	string const type = get_str (a, "type").value_or ("audio");
	DataType const dt = type == "midi" ? DataType::MIDI : DataType::AUDIO;

	out << "{\"routes\":[";
	bool                             first = true;
	std::shared_ptr<RouteList const> rl    = s->get_routes ();
	for (auto const& r : *rl) {
		if (r->is_auditioner ()) {
			continue;
		}
		out << (first ? "" : ",") << "{\"id\":" << q (r->id ().to_s ()) << ",\"name\":" << q (r->name ()) << ",\"inputs\":[";
		bool f2 = true;
		for (auto const& p : *r->input ()->ports ()) {
			if (p->type () != dt) {
				continue;
			}
			out << (f2 ? "" : ",");
			port_json (out, p);
			f2 = false;
		}
		out << "],\"outputs\":[";
		f2 = true;
		for (auto const& p : *r->output ()->ports ()) {
			if (p->type () != dt) {
				continue;
			}
			out << (f2 ? "" : ",");
			port_json (out, p);
			f2 = false;
		}
		out << "]}";
		first = false;
	}
	std::vector<string> phys_in, phys_out;
	AudioEngine::instance ()->get_physical_inputs (dt, phys_in);
	AudioEngine::instance ()->get_physical_outputs (dt, phys_out);
	out << "],\"hardwareCapture\":[";
	for (size_t i = 0; i < phys_out.size (); ++i) {
		out << (i ? "," : "") << q (phys_out[i]);
	}
	out << "],\"hardwarePlayback\":[";
	for (size_t i = 0; i < phys_in.size (); ++i) {
		out << (i ? "," : "") << q (phys_in[i]);
	}
	out << "]}";
	return true;
}

bool
ports_connect (pt::ptree const& a, std::ostringstream& out, string& err, bool connect)
{
	if (!session ()) {
		err = "No session loaded";
		return false;
	}
	string const src = get_str (a, "source").value_or ("");
	string const dst = get_str (a, "destination").value_or ("");
	if (!connect && dst.empty () && !src.empty ()) {
		/* disconnect everything from one port */
		if (AudioEngine::instance ()->disconnect (src)) {
			err = "Could not disconnect " + src;
			return false;
		}
		out << "{\"disconnectedAll\":" << q (src) << "}";
		return true;
	}
	if (src.empty () || dst.empty ()) {
		err = "Give 'source' and 'destination' port names (see ports/list)";
		return false;
	}
	int const rv = connect ? AudioEngine::instance ()->connect (src, dst) : AudioEngine::instance ()->disconnect (src, dst);
	if (rv != 0) {
		err = string_compose ("Could not %1 %2 -> %3", connect ? "connect" : "disconnect", src, dst);
		return false;
	}
	out << "{\"" << (connect ? "connected" : "disconnected") << "\":[" << q (src) << "," << q (dst) << "]}";
	return true;
}

string const range_props =
    "\"range\":{\"type\":\"string\",\"enum\":[\"session\",\"loop\",\"selection\"]},"
    "\"startSample\":{\"type\":\"integer\"},\"startSeconds\":{\"type\":\"number\"},"
    "\"endSample\":{\"type\":\"integer\"},\"endSeconds\":{\"type\":\"number\"}";

string const group_props =
    "\"active\":{\"type\":\"boolean\"},\"gain\":{\"type\":\"boolean\"},\"relative\":{\"type\":\"boolean\"},"
    "\"mute\":{\"type\":\"boolean\"},\"solo\":{\"type\":\"boolean\"},\"recenable\":{\"type\":\"boolean\"},"
    "\"select\":{\"type\":\"boolean\"},\"routeActive\":{\"type\":\"boolean\"},\"color\":{\"type\":\"boolean\"},"
    "\"monitoring\":{\"type\":\"boolean\"}";

string const ids = "{\"type\":\"array\",\"items\":{\"type\":\"string\"}}";

} // namespace

void
register_session_tools ()
{
	add ("console/model", "Console summing",
	     "The analog console emulation (after Airwindows) that sums all tracks, buses and the master of the session: off, console-mc (tightens "
	     "the lows, coloured), console-r (saturates every channel) or console-x3 (single channels stay clean, only the sum changes). Without "
	     "model: just reports.",
	     "{\"type\":\"object\",\"properties\":{\"model\":{\"type\":\"string\",\"enum\":[\"off\",\"console-mc\",\"console-r\",\"console-x3\"]}},"
	     "\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& err) {
		     Session* s = session ();
		     if (!s) {
			     err = "No session loaded";
			     return false;
		     }
		     if (std::optional<string> m = get_str (a, "model")) {
			     if (*m != ArtesaConsole::id (ArtesaConsole::from_id (*m))) {
				     err = "model must be off, console-mc, console-r or console-x3";
				     return false;
			     }
			     s->config.set_console_model (*m);
		     }
		     out << "{\"model\":" << q (s->config.get_console_model ()) << "}";
		     return true;
	     });

	add ("export/presets", "Export presets", "List the export presets (formats: wav, FLAC, mp3, Ogg, CD, streaming...).",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &export_presets);

	add ("export/mix", "Export mix",
	     "Export the master bus to audio file(s) with an export preset (default 'wav'), over the session range, the loop "
	     "range, the editor selection or start/end. Optional normalisation: normalizeLufs (+ truePeakDbtp, default -1) or "
	     "normalizeDbfs. Returns the files and their analysis (peak, true peak, integrated loudness, loudness range).",
	     "{\"type\":\"object\",\"properties\":{\"preset\":{\"type\":\"string\"},\"name\":{\"type\":\"string\"},"
	     "\"folder\":{\"type\":\"string\",\"description\":\"default: the session's export folder\"}," + range_props + ","
	     "\"normalizeLufs\":{\"type\":\"number\"},\"truePeakDbtp\":{\"type\":\"number\"},\"normalizeDbfs\":{\"type\":\"number\"}},"
	     "\"additionalProperties\":false}",
	     &export_mix, 3600);

	add ("export/stems", "Export stems",
	     "Export each track's output (post-fader, with its plugins) to its own file. All visible tracks unless routeIds is "
	     "given. Same options as export/mix.",
	     "{\"type\":\"object\",\"properties\":{\"routeIds\":" + ids + ",\"preset\":{\"type\":\"string\"},\"name\":{\"type\":\"string\"},"
	     "\"folder\":{\"type\":\"string\"}," + range_props + ","
	     "\"normalizeLufs\":{\"type\":\"number\"},\"truePeakDbtp\":{\"type\":\"number\"},\"normalizeDbfs\":{\"type\":\"number\"}},"
	     "\"additionalProperties\":false}",
	     &export_stems, 3600);

	add ("analysis/loudness", "Measure loudness",
	     "Measure the mix (or each track, with perTrack or routeIds) over a range without keeping files: sample peak, true "
	     "peak, integrated loudness (LUFS), loudness range, max short-term and momentary loudness. Faster than real time.",
	     "{\"type\":\"object\",\"properties\":{\"perTrack\":{\"type\":\"boolean\"},\"routeIds\":" + ids + "," + range_props + "},"
	     "\"additionalProperties\":false}",
	     &analyze_loudness, 3600);

	add ("video/info", "Video info", "The session's video: file, frame rate, duration, offset, whether it is locked.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &video_info);
	add ("video/open", "Open video",
	     "Open a video file in the session (Session > Open Video): the video timeline with frames, optionally extracting its "
	     "audio to a new track (extractAudio) and opening the video monitor (monitor). Needs harvid (and xjadeo, ffmpeg).",
	     "{\"type\":\"object\",\"properties\":{\"path\":{\"type\":\"string\"},\"extractAudio\":{\"type\":\"boolean\"},"
	     "\"autoFps\":{\"type\":\"boolean\"},\"monitor\":{\"type\":\"boolean\"}},\"required\":[\"path\"],\"additionalProperties\":false}",
	     &video_open, 300);
	add ("video/close", "Remove video", "Remove the video from the session (Session > Remove Video).",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &video_close);
	add ("video/set_offset", "Video offset", "Move the video against the timeline (sample or seconds) and/or lock its position.",
	     "{\"type\":\"object\",\"properties\":{\"sample\":{\"type\":\"integer\"},\"seconds\":{\"type\":\"number\"},\"lock\":{\"type\":\"boolean\"}},"
	     "\"additionalProperties\":false}",
	     &video_set_offset);
	add ("video/monitor", "Video monitor", "Open or close the video monitor window (xjadeo).",
	     "{\"type\":\"object\",\"properties\":{\"open\":{\"type\":\"boolean\"}},\"additionalProperties\":false}", &video_monitor);
	add ("video/export", "Export to video",
	     "Export the mix with the session's video to a video file (Session > Export > Export to Video File): range session, "
	     "video or selection. Blocks until done.",
	     "{\"type\":\"object\",\"properties\":{\"path\":{\"type\":\"string\",\"description\":\"default: export/export.mp4 in the session\"},"
	     "\"range\":{\"type\":\"string\",\"enum\":[\"session\",\"video\",\"selection\"]},\"normalize\":{\"type\":\"boolean\"},"
	     "\"overwrite\":{\"type\":\"boolean\"}},\"additionalProperties\":false}",
	     &video_export, 3600);

	add ("groups/list", "Route groups", "List route groups: what they share (gain, mute, solo...) and their tracks.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &groups_list);
	add ("groups/create", "Create route group", "Create a route group with tracks/buses and what it shares.",
	     "{\"type\":\"object\",\"properties\":{\"name\":{\"type\":\"string\"},\"routeIds\":" + ids + "," + group_props + "},"
	     "\"required\":[\"name\"],\"additionalProperties\":false}",
	     &groups_create);
	add ("groups/modify", "Modify route group", "Add or remove tracks, rename, or change what a group shares.",
	     "{\"type\":\"object\",\"properties\":{\"name\":{\"type\":\"string\"},\"newName\":{\"type\":\"string\"},"
	     "\"addRouteIds\":" + ids + ",\"removeRouteIds\":" + ids + "," + group_props + "},"
	     "\"required\":[\"name\"],\"additionalProperties\":false}",
	     &groups_modify);
	add ("groups/delete", "Delete route group", "Delete a route group (its tracks stay).",
	     "{\"type\":\"object\",\"properties\":{\"name\":{\"type\":\"string\"}},\"required\":[\"name\"],\"additionalProperties\":false}",
	     &groups_delete);

	add ("vca/list", "VCAs", "List VCA masters, their gain control id (for controls/set) and the tracks assigned to them.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &vca_list);
	add ("vca/create", "Create VCA", "Create a VCA master, optionally assigning tracks/buses to it.",
	     "{\"type\":\"object\",\"properties\":{\"name\":{\"type\":\"string\"},\"routeIds\":" + ids + "},\"additionalProperties\":false}",
	     &vca_create);
	add ("vca/assign", "Assign to VCA", "Assign tracks/buses to a VCA (routeIds) or remove them from it (unassignRouteIds).",
	     "{\"type\":\"object\",\"properties\":{\"vcaId\":{\"type\":\"string\"},\"routeIds\":" + ids + ",\"unassignRouteIds\":" + ids + "},"
	     "\"required\":[\"vcaId\"],\"additionalProperties\":false}",
	     &vca_assign);
	add ("vca/delete", "Delete VCA", "Delete a VCA master.",
	     "{\"type\":\"object\",\"properties\":{\"vcaId\":{\"type\":\"string\"}},\"required\":[\"vcaId\"],\"additionalProperties\":false}",
	     &vca_delete);

	add ("ports/list", "Ports and connections",
	     "List each track's and bus's input and output ports with their connections, and the hardware capture and playback "
	     "ports (audio or midi).",
	     "{\"type\":\"object\",\"properties\":{\"type\":{\"type\":\"string\",\"enum\":[\"audio\",\"midi\"]}},\"additionalProperties\":false}",
	     &ports_list);
	add ("ports/connect", "Connect ports", "Connect two ports by name (an output to an input; see ports/list).",
	     "{\"type\":\"object\",\"properties\":{\"source\":{\"type\":\"string\"},\"destination\":{\"type\":\"string\"}},"
	     "\"required\":[\"source\",\"destination\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& o, string& e) { return ports_connect (a, o, e, true); });
	add ("ports/disconnect", "Disconnect ports", "Disconnect two ports, or every connection of 'source' when no destination is given.",
	     "{\"type\":\"object\",\"properties\":{\"source\":{\"type\":\"string\"},\"destination\":{\"type\":\"string\"}},"
	     "\"required\":[\"source\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& o, string& e) { return ports_connect (a, o, e, false); });
}

} // namespace ArtesaRemoteGUI
