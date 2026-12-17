/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

/* Artesa remote tools, layer 2: Artesa's own features.
 *  - restore/*  Region > Restore Audio (DSP modules and AI models)
 *  - stems/*    Region > Separate Stems
 *  - jobs/*     the long ones run as jobs: status, cancel
 *  - presets/*  plugin presets (every plugin type, JSFX included)
 */

#include <ctime>
#include <map>

#include <glibmm/main.h>

#include "pbd/compose.h"

#include "ardour/audioregion.h"
#include "ardour/playlist.h"
#include "ardour/plugin.h"
#include "ardour/plugin_insert.h"
#include "ardour/rc_configuration.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/track.h"

#include "ai/models.h"
#include "ai/restorer.h"
#include "ai/runtime.h"
#include "restore/restore.h"

#include "artesa_remote.h"
#include "public_editor.h"
#include "region_view.h"
#include "restore_audio_dialog.h"
#include "selection.h"
#include "stem_separation_dialog.h"

using namespace ARDOUR;
using std::string;

namespace ArtesaRemoteGUI {

namespace {

/* --------------------------------------------------------------------- jobs */

struct RemoteJob {
	int                     id;
	string                  kind;
	string                  target;
	string                  state; ///< running, done, error, cancelled
	string                  message;
	time_t                  started;
	time_t                  ended;
	std::function<double ()> progress;
	std::function<void ()>   cancel;
};

std::map<int, std::shared_ptr<RemoteJob> > jobs;
int                                         next_job = 1;

std::shared_ptr<RemoteJob>
new_job (string const& kind, string const& target)
{
	std::shared_ptr<RemoteJob> j (new RemoteJob);
	j->id      = next_job++;
	j->kind    = kind;
	j->target  = target;
	j->state   = "running";
	j->started = time (0);
	j->ended   = 0;
	jobs[j->id] = j;
	return j;
}

/** The callback a dialog calls when its job ends: record the result and
 * delete the (never shown) dialog once it has returned. */
template <typename D>
std::function<void (bool, string const&)>
finisher (std::shared_ptr<RemoteJob> j, D* d)
{
	return [j, d] (bool ok, string const& msg) {
		j->state    = ok ? "done" : (msg == "cancelled" ? "cancelled" : "error");
		j->message  = msg;
		j->ended    = time (0);
		j->progress = [] () { return 1.0; };
		j->cancel   = [] () {};
		Glib::signal_idle ().connect_once ([d] () { delete d; });
	};
}

void
job_json (std::ostringstream& out, RemoteJob const& j)
{
	out << "{\"jobId\":" << j.id << ",\"kind\":" << q (j.kind) << ",\"target\":" << q (j.target) << ",\"state\":" << q (j.state)
	    << ",\"progress\":" << num (j.state == "running" && j.progress ? j.progress () : (j.state == "done" ? 1.0 : 0.0))
	    << ",\"seconds\":" << (long)((j.ended ? j.ended : time (0)) - j.started);
	if (!j.message.empty ()) {
		out << ",\"message\":" << q (j.message);
	}
	out << "}";
}

bool
jobs_list (pt::ptree const&, std::ostringstream& out, string&)
{
	out << "{\"jobs\":[";
	bool first = true;
	for (auto const& j : jobs) {
		out << (first ? "" : ",");
		job_json (out, *j.second);
		first = false;
	}
	out << "]}";
	return true;
}

std::shared_ptr<RemoteJob>
job_arg (pt::ptree const& a, string& err)
{
	std::optional<double> id = get_num (a, "jobId");
	if (!id || jobs.find ((int)*id) == jobs.end ()) {
		err = "No job with that jobId (see jobs/list)";
		return std::shared_ptr<RemoteJob> ();
	}
	return jobs[(int)*id];
}

bool
jobs_status (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<RemoteJob> j = job_arg (a, err);
	if (!j) {
		return false;
	}
	job_json (out, *j);
	return true;
}

bool
jobs_cancel (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<RemoteJob> j = job_arg (a, err);
	if (!j) {
		return false;
	}
	if (j->state == "running" && j->cancel) {
		j->cancel ();
	}
	job_json (out, *j);
	return true;
}

/* ------------------------------------------------------------------ regions */

std::vector<std::shared_ptr<AudioRegion> >
audio_regions (pt::ptree const& a, string& err)
{
	std::vector<std::shared_ptr<AudioRegion> > r;
	std::vector<string>                        ids = get_str_array (a, "regionIds");
	if (std::optional<string> one = get_str (a, "regionId")) {
		ids.push_back (*one);
	}
	if (ids.empty ()) {
		/* the editor's selected regions */
		for (auto const& rv : PublicEditor::instance ().get_selection ().regions) {
			if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (rv->region ())) {
				r.push_back (ar);
			}
		}
		if (r.empty ()) {
			err = "Give regionIds (see track/get_regions) or select audio regions in the editor";
		}
		return r;
	}
	for (auto const& id : ids) {
		std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (region_by_id (id));
		if (!ar || !ar->playlist ()) {
			err = "No audio region on a track with id " + id;
			r.clear ();
			return r;
		}
		r.push_back (ar);
	}
	return r;
}

/** any audio region on a track (dialogs that only download need one) */
std::shared_ptr<AudioRegion>
any_audio_region (Session* s)
{
	std::shared_ptr<RouteList const> rl = s->get_routes ();
	for (auto const& r : *rl) {
		std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
		if (!t || !t->playlist ()) {
			continue;
		}
		std::shared_ptr<RegionList> regs = t->playlist ()->region_list ();
		for (auto const& reg : *regs) {
			if (std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (reg)) {
				return ar;
			}
		}
	}
	return std::shared_ptr<AudioRegion> ();
}

/* -------------------------------------------------------------- restoration */

using namespace ArtesaRestore;

/** a module: absent/false = off; true = on with defaults; {...} = on with these */
bool
module (pt::ptree const& a, string const& key, pt::ptree& params)
{
	boost::optional<pt::ptree const&> n = a.get_child_optional (key);
	if (!n) {
		return false;
	}
	if (n->empty ()) {
		string const v = n->data ();
		return v == "true" || v == "1" || v == "on";
	}
	params = *n;
	if (std::optional<bool> e = get_bool (params, "enabled")) {
		return *e;
	}
	return true;
}

template <typename T>
void
opt (pt::ptree const& p, string const& key, T& v)
{
	if (std::optional<double> x = get_num (p, key)) {
		v = (T)*x;
	}
}

void
optb (pt::ptree const& p, string const& key, bool& v)
{
	if (std::optional<bool> x = get_bool (p, key)) {
		v = *x;
	}
}

bool
restore_settings (pt::ptree const& a, ChainSettings& cs, std::vector<std::pair<string, double> >& ai, string& err)
{
	pt::ptree p;
	cs = ChainSettings ();

	cs.dc = false;
	if ((p = pt::ptree (), module (a, "dc", p))) {
		cs.dc = true;
	}
	if ((p = pt::ptree (), module (a, "declip", p))) {
		cs.declip = true;
		opt (p, "thresholdDb", cs.clip.threshold_db);
		opt (p, "quality", cs.clip.quality);
	}
	if ((p = pt::ptree (), module (a, "declick", p))) {
		cs.declick = true;
		opt (p, "sensitivity", cs.click.sensitivity);
		opt (p, "maxLengthMs", cs.click.max_len_ms);
		optb (p, "linkChannels", cs.click.link_channels);
		optb (p, "protectTransients", cs.click.protect_transients);
	}
	if ((p = pt::ptree (), module (a, "decrackle", p))) {
		cs.decrackle = true;
		opt (p, "sensitivity", cs.crackle.sensitivity);
		optb (p, "protectTransients", cs.crackle.protect_transients);
	}
	if ((p = pt::ptree (), module (a, "dehum", p))) {
		cs.dehum = true;
		string const base = get_str (p, "base").value_or ("auto");
		if (base == "auto") {
			cs.hum.base = HumParams::Auto;
		} else if (base == "50") {
			cs.hum.base = HumParams::Hz50;
		} else if (base == "60") {
			cs.hum.base = HumParams::Hz60;
		} else if (base == "custom") {
			cs.hum.base = HumParams::Custom;
		} else {
			err = "dehum.base must be auto, 50, 60 or custom";
			return false;
		}
		opt (p, "customHz", cs.hum.custom_hz);
		opt (p, "harmonics", cs.hum.harmonics);
		optb (p, "oddOnly", cs.hum.odd_only);
		if (std::optional<string> m = get_str (p, "mode")) {
			cs.hum.subtract = *m != "notch";
		}
		opt (p, "depthDb", cs.hum.depth_db);
		opt (p, "widthHz", cs.hum.width_hz);
		optb (p, "adaptive", cs.hum.adaptive);
	}
	if ((p = pt::ptree (), module (a, "deplosive", p))) {
		cs.deplosive = true;
		opt (p, "sensitivity", cs.plosive.sensitivity);
		opt (p, "crossoverHz", cs.plosive.crossover);
		opt (p, "maxReductionDb", cs.plosive.max_reduction);
	}
	if ((p = pt::ptree (), module (a, "dewind", p))) {
		cs.dewind = true;
		opt (p, "sensitivity", cs.wind.sensitivity);
		opt (p, "maxCutoffHz", cs.wind.max_cutoff);
	}
	if ((p = pt::ptree (), module (a, "dehiss", p))) {
		cs.dehiss = true;
		string const n = get_str (p, "noise").value_or ("auto");
		if (n == "auto") {
			cs.hiss.noise = HissParams::AutoProfile;
		} else if (n == "adaptive") {
			cs.hiss.noise = HissParams::Adaptive;
		} else {
			err = "dehiss.noise must be auto or adaptive";
			return false;
		}
		opt (p, "reductionDb", cs.hiss.reduction_db);
		opt (p, "sensitivityDb", cs.hiss.sensitivity_db);
		opt (p, "smoothing", cs.hiss.smoothing);
	}
	if ((p = pt::ptree (), module (a, "dewow", p))) {
		cs.dewow = true;
		opt (p, "amount", cs.wow.amount);
		optb (p, "flutter", cs.wow.flutter);
	}
	if (boost::optional<pt::ptree const&> list = a.get_child_optional ("ai")) {
		for (auto const& m : *list) {
			string const id  = get_str (m.second, "model").value_or (m.second.data ());
			double const mix = get_num (m.second, "mix").value_or (1.0);
			if (id.empty ()) {
				err = "each ai entry needs 'model'";
				return false;
			}
			ai.push_back (std::make_pair (id, std::min (1.0, std::max (0.0, mix))));
		}
	}
	if (cs.enabled_count () == 0 && ai.empty ()) {
		err = "Enable at least one module (dc, declip, declick, decrackle, dehum, deplosive, dewind, dehiss, dewow) or an ai model";
		return false;
	}
	return true;
}

bool
restore_describe (pt::ptree const&, std::ostringstream& out, string&)
{
	ChainSettings const d;
	out << "{\"order\":[\"dc\",\"declip\",\"declick\",\"decrackle\",\"dehum\",\"ai\",\"deplosive\",\"dewind\",\"dehiss\",\"dewow\"],"
	    << "\"modules\":{"
	    << "\"dc\":{},"
	    << "\"declip\":{\"thresholdDb\":" << num (d.clip.threshold_db) << ",\"quality\":" << d.clip.quality << ",\"notes\":\"thresholdDb 0 = auto; quality 0 fast, 1 normal, 2 high\"},"
	    << "\"declick\":{\"sensitivity\":" << num (d.click.sensitivity) << ",\"maxLengthMs\":" << num (d.click.max_len_ms)
	    << ",\"linkChannels\":" << b (d.click.link_channels) << ",\"protectTransients\":" << b (d.click.protect_transients) << ",\"notes\":\"sensitivity 1..10\"},"
	    << "\"decrackle\":{\"sensitivity\":" << num (d.crackle.sensitivity) << ",\"protectTransients\":" << b (d.crackle.protect_transients) << "},"
	    << "\"dehum\":{\"base\":\"auto\",\"customHz\":" << num (d.hum.custom_hz) << ",\"harmonics\":" << d.hum.harmonics
	    << ",\"oddOnly\":" << b (d.hum.odd_only) << ",\"mode\":\"subtract\",\"depthDb\":" << num (d.hum.depth_db)
	    << ",\"widthHz\":" << num (d.hum.width_hz) << ",\"adaptive\":" << b (d.hum.adaptive)
	    << ",\"notes\":\"base auto|50|60|custom; mode subtract (keeps music at the hum frequencies) or notch\"},"
	    << "\"deplosive\":{\"sensitivity\":" << num (d.plosive.sensitivity) << ",\"crossoverHz\":" << num (d.plosive.crossover)
	    << ",\"maxReductionDb\":" << num (d.plosive.max_reduction) << "},"
	    << "\"dewind\":{\"sensitivity\":" << num (d.wind.sensitivity) << ",\"maxCutoffHz\":" << num (d.wind.max_cutoff) << "},"
	    << "\"dehiss\":{\"noise\":\"auto\",\"reductionDb\":" << num (d.hiss.reduction_db) << ",\"sensitivityDb\":" << num (d.hiss.sensitivity_db)
	    << ",\"smoothing\":" << num (d.hiss.smoothing) << ",\"notes\":\"noise auto|adaptive\"},"
	    << "\"dewow\":{\"amount\":" << num (d.wow.amount) << ",\"flutter\":" << b (d.wow.flutter) << ",\"notes\":\"amount 0..1\"}"
	    << "},\"aiModels\":[";
	bool first = true;
	for (auto const& e : ArtesaAI::RestoreModels::catalog ()) {
		ArtesaAI::RestoreModelInfo info;
		bool const                 ok = ArtesaAI::RestoreModels::installed (e.id, &info);
		out << (first ? "" : ",") << "{\"model\":" << q (e.id) << ",\"title\":" << q (e.title) << ",\"description\":" << q (e.description)
		    << ",\"license\":" << q (e.license) << ",\"prepared\":" << b (ok);
		if (ok && info.random_weights) {
			out << ",\"testExportOnly\":true";
		}
		if (!ok) {
			out << ",\"download\":" << q (e.download);
		}
		out << "}";
		first = false;
	}
	out << "]}";
	return true;
}

bool
restore_apply (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::vector<std::shared_ptr<AudioRegion> > regions = audio_regions (a, err);
	if (regions.empty ()) {
		return false;
	}
	ChainSettings                             cs;
	std::vector<std::pair<string, double> > ai;
	if (!restore_settings (a, cs, ai, err)) {
		return false;
	}
	string target;
	for (auto const& r : regions) {
		target += (target.empty () ? "" : ", ") + r->name ();
	}
	RestoreAudioDialog*        d = new RestoreAudioDialog (regions, s, false);
	std::shared_ptr<RemoteJob> j = new_job ("restore", target);
	if (!d->remote_apply (cs, ai, finisher (j, d), err)) {
		jobs.erase (j->id);
		delete d;
		return false;
	}
	j->progress = [d] () { return d->remote_progress (); };
	j->cancel   = [d] () { d->remote_cancel (); };
	job_json (out, *j);
	return true;
}

bool
restore_prepare_model (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	string const id = get_str (a, "model").value_or ("");
	if (ArtesaAI::RestoreModels::installed (id)) {
		err = "The model is already prepared";
		return false;
	}
	std::shared_ptr<AudioRegion> any = any_audio_region (s);
	if (!any) {
		err = "The session needs at least one audio region for this";
		return false;
	}
	RestoreAudioDialog*        d = new RestoreAudioDialog (std::vector<std::shared_ptr<AudioRegion> > (1, any), s, false);
	std::shared_ptr<RemoteJob> j = new_job ("prepare-restore-model", id);
	if (!d->remote_prepare (id, finisher (j, d), err)) {
		jobs.erase (j->id);
		delete d;
		return false;
	}
	j->progress = [d] () { return d->remote_progress (); };
	j->cancel   = [d] () { d->remote_cancel (); };
	job_json (out, *j);
	return true;
}

/* ------------------------------------------------------------------- stems */

bool
stems_models (pt::ptree const&, std::ostringstream& out, string&)
{
	StemSeparationDialog::ensure_runtime ();
	ArtesaAI::RuntimeInfo const ri = ArtesaAI::Runtime::instance ().info ();
	out << "{\"runtime\":{\"loaded\":" << b (ri.loaded);
	if (ri.loaded) {
		out << ",\"version\":" << q (ri.version) << ",\"devices\":[\"auto\"";
		for (auto d : ri.devices) {
			out << "," << q (ArtesaAI::device_name (d));
		}
		out << "]";
	} else {
		out << ",\"error\":" << q (ri.error);
	}
	out << "},\"current\":" << q (Config->get_stems_model ()) << ",\"models\":[";
	bool first = true;
	for (auto const& m : ArtesaAI::Models::catalog ()) {
		out << (first ? "" : ",") << "{\"model\":" << q (m.id) << ",\"title\":" << q (m.title) << ",\"description\":" << q (m.description)
		    << ",\"license\":" << q (m.license) << ",\"installed\":" << b (ArtesaAI::Models::installed (m))
		    << ",\"needsPreparing\":" << b (m.kind == ArtesaAI::ModelInfo::StemsPrepared) << ",\"stems\":[";
		for (size_t i = 0; i < m.sources.size (); ++i) {
			out << (i ? "," : "") << q (m.sources[i]);
		}
		out << "]}";
		first = false;
	}
	out << "]}";
	return true;
}

bool
stems_separate (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	std::vector<std::shared_ptr<AudioRegion> > regions = audio_regions (a, err);
	if (regions.empty ()) {
		return false;
	}
	if (regions.size () > 1) {
		err = "Separate one region at a time";
		return false;
	}
	std::optional<bool>        mute = get_bool (a, "muteOriginal");
	StemSeparationDialog*      d    = new StemSeparationDialog (regions.front (), s, false);
	std::shared_ptr<RemoteJob> j    = new_job ("stems", regions.front ()->name ());
	if (!d->remote_separate (get_str (a, "model").value_or (""), get_str_array (a, "stems"), get_str (a, "device").value_or (""),
	                         mute ? (*mute ? 1 : 0) : -1, finisher (j, d), err)) {
		jobs.erase (j->id);
		delete d;
		return false;
	}
	j->progress = [d] () { return d->remote_progress (); };
	j->cancel   = [d] () { d->remote_cancel (); };
	job_json (out, *j);
	return true;
}

bool
stems_get_model (pt::ptree const& a, std::ostringstream& out, string& err)
{
	Session* s = session ();
	if (!s) {
		err = "No session loaded";
		return false;
	}
	/* the dialog wants a region; any will do (it is not touched) */
	std::shared_ptr<AudioRegion> any = any_audio_region (s);
	if (!any) {
		err = "The session needs at least one audio region for this";
		return false;
	}
	string const               id = get_str (a, "model").value_or ("");
	StemSeparationDialog*      d  = new StemSeparationDialog (any, s, false);
	std::shared_ptr<RemoteJob> j  = new_job ("get-stems-model", id);
	if (!d->remote_get_model (id, finisher (j, d), err)) {
		jobs.erase (j->id);
		delete d;
		return false;
	}
	j->progress = [d] () { return d->remote_progress (); };
	j->cancel   = [d] () { d->remote_cancel (); };
	job_json (out, *j);
	return true;
}

/* ------------------------------------------------------------------ presets */

std::shared_ptr<PluginInsert>
plugin_arg (pt::ptree const& a, string& err)
{
	std::shared_ptr<Route> r = route_by_id (get_str (a, "routeId").value_or (""));
	if (!r) {
		err = "No track or bus with that routeId";
		return std::shared_ptr<PluginInsert> ();
	}
	std::optional<double> i = get_num (a, "pluginIndex");
	std::shared_ptr<PluginInsert> pi = std::dynamic_pointer_cast<PluginInsert> (r->nth_plugin (i ? (uint32_t)*i : 0));
	if (!pi) {
		err = "No plugin at that pluginIndex";
	}
	return pi;
}

bool
presets_list (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<PluginInsert> pi = plugin_arg (a, err);
	if (!pi) {
		return false;
	}
	std::shared_ptr<Plugin> p    = pi->plugin ();
	Plugin::PresetRecord    last = p->last_preset ();
	out << "{\"plugin\":" << q (p->name ()) << ",\"current\":" << (last.valid ? q (last.label) : string ("null"))
	    << ",\"modifiedSinceLoad\":" << b (p->parameter_changed_since_last_preset ()) << ",\"presets\":[";
	bool first = true;
	for (auto const& pr : p->get_presets ()) {
		out << (first ? "" : ",") << "{\"label\":" << q (pr.label) << ",\"uri\":" << q (pr.uri) << ",\"user\":" << b (pr.user);
		if (!pr.description.empty ()) {
			out << ",\"description\":" << q (pr.description);
		}
		out << "}";
		first = false;
	}
	out << "]}";
	return true;
}

bool
presets_load (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<PluginInsert> pi = plugin_arg (a, err);
	if (!pi) {
		return false;
	}
	string const want = get_str (a, "preset").value_or ("");
	for (auto const& pr : pi->plugin ()->get_presets ()) {
		if (pr.label == want || pr.uri == want) {
			if (!pi->load_preset (pr)) {
				err = "The plugin did not load the preset";
				return false;
			}
			out << "{\"loaded\":" << q (pr.label) << "}";
			return true;
		}
	}
	err = "No preset '" + want + "' (see presets/list)";
	return false;
}

bool
presets_save (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<PluginInsert> pi = plugin_arg (a, err);
	if (!pi) {
		return false;
	}
	string const name = get_str (a, "name").value_or ("");
	if (name.empty ()) {
		err = "Missing 'name'";
		return false;
	}
	Plugin::PresetRecord const pr = pi->plugin ()->save_preset (name);
	if (!pr.valid) {
		err = "The plugin could not save a preset";
		return false;
	}
	out << "{\"saved\":" << q (pr.label) << ",\"uri\":" << q (pr.uri) << "}";
	return true;
}

bool
presets_delete (pt::ptree const& a, std::ostringstream& out, string& err)
{
	std::shared_ptr<PluginInsert> pi = plugin_arg (a, err);
	if (!pi) {
		return false;
	}
	string const want = get_str (a, "preset").value_or ("");
	for (auto const& pr : pi->plugin ()->get_presets ()) {
		if ((pr.label == want || pr.uri == want) && pr.user) {
			pi->plugin ()->remove_preset (pr.label);
			out << "{\"deleted\":" << q (pr.label) << "}";
			return true;
		}
	}
	err = "No user preset '" + want + "' (only user presets can be deleted)";
	return false;
}

string const region_args =
    "\"regionIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"},\"description\":\"audio region ids (track/get_regions); "
    "the editor's selected regions when omitted\"}";

} // namespace

void
register_feature_tools ()
{
	add ("jobs/list", "List jobs", "List the long jobs started remotely (restoration, stems, model downloads) and their state.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &jobs_list);
	add ("jobs/status", "Job status", "State of one job: running (with progress 0..1), done, error or cancelled, and its report.",
	     "{\"type\":\"object\",\"properties\":{\"jobId\":{\"type\":\"integer\"}},\"required\":[\"jobId\"],\"additionalProperties\":false}",
	     &jobs_status);
	add ("jobs/cancel", "Cancel job", "Cancel a running job.",
	     "{\"type\":\"object\",\"properties\":{\"jobId\":{\"type\":\"integer\"}},\"required\":[\"jobId\"],\"additionalProperties\":false}",
	     &jobs_cancel);

	add ("restore/describe", "Restoration modules",
	     "Describe Artesa's audio restoration (Region > Restore Audio): the DSP modules in processing order with their "
	     "parameters and defaults, and the AI models with whether they are prepared on this machine.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &restore_describe);

	add ("restore/apply", "Restore audio",
	     "Restore audio regions with Artesa's restoration chain, like Region > Restore Audio > Restore (undoable; the "
	     "originals stay on disk). Each module is off unless given: true for its defaults, or an object with "
	     "parameters (see restore/describe). 'ai' adds AI models [{model, mix 0..1}]. Starts a job: poll jobs/status.",
	     "{\"type\":\"object\",\"properties\":{" + region_args + ","
	     "\"dc\":{},\"declip\":{},\"declick\":{},\"decrackle\":{},\"dehum\":{},\"deplosive\":{},\"dewind\":{},\"dehiss\":{},\"dewow\":{},"
	     "\"ai\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{\"model\":{\"type\":\"string\"},\"mix\":{\"type\":\"number\"}}}}},"
	     "\"additionalProperties\":false}",
	     &restore_apply);

	add ("restore/prepare_model", "Prepare AI restoration model",
	     "Download and convert an AI restoration model on this machine (once; needs python3 and python3-venv, about 1 GB "
	     "the first time). Starts a job.",
	     "{\"type\":\"object\",\"properties\":{\"model\":{\"type\":\"string\"}},\"required\":[\"model\"],\"additionalProperties\":false}",
	     &restore_prepare_model);

	add ("stems/models", "Stem separation models",
	     "The stem-separation models (Demucs, RoFormer, MDX23C...), whether each is installed, the stems each gives, "
	     "and the ONNX Runtime status and devices.",
	     "{\"type\":\"object\",\"properties\":{},\"additionalProperties\":false}", &stems_models);

	add ("stems/separate", "Separate stems",
	     "Separate one audio region into stems, like Region > Separate Stems: the stems are imported as new tracks aligned "
	     "with the region, in a route group. Starts a job (minutes on the CPU): poll jobs/status.",
	     "{\"type\":\"object\",\"properties\":{\"regionId\":{\"type\":\"string\"},"
	     "\"model\":{\"type\":\"string\",\"description\":\"see stems/models; the last one used when omitted\"},"
	     "\"stems\":{\"type\":\"array\",\"items\":{\"type\":\"string\"},\"description\":\"all when omitted\"},"
	     "\"device\":{\"type\":\"string\",\"description\":\"auto, CPU, CUDA...\"},"
	     "\"muteOriginal\":{\"type\":\"boolean\"}},\"additionalProperties\":false}",
	     &stems_separate);

	add ("stems/get_model", "Install stem model",
	     "Download (or prepare, for models converted on this machine) a stem-separation model. Starts a job.",
	     "{\"type\":\"object\",\"properties\":{\"model\":{\"type\":\"string\"}},\"required\":[\"model\"],\"additionalProperties\":false}",
	     &stems_get_model);

	string const plug = "\"routeId\":{\"type\":\"string\"},\"pluginIndex\":{\"type\":\"integer\",\"minimum\":0}";
	add ("presets/list", "Plugin presets",
	     "List a plugin's presets (factory and user; every plugin type, JSFX included) and the one loaded.",
	     "{\"type\":\"object\",\"properties\":{" + plug + "},\"required\":[\"routeId\",\"pluginIndex\"],\"additionalProperties\":false}",
	     &presets_list);
	add ("presets/load", "Load plugin preset", "Load a plugin preset by label or uri.",
	     "{\"type\":\"object\",\"properties\":{" + plug + ",\"preset\":{\"type\":\"string\"}},\"required\":[\"routeId\",\"pluginIndex\",\"preset\"],\"additionalProperties\":false}",
	     &presets_load);
	add ("presets/save", "Save plugin preset", "Save the plugin's current settings as a user preset.",
	     "{\"type\":\"object\",\"properties\":{" + plug + ",\"name\":{\"type\":\"string\"}},\"required\":[\"routeId\",\"pluginIndex\",\"name\"],\"additionalProperties\":false}",
	     &presets_save);
	add ("presets/delete", "Delete plugin preset", "Delete a user preset.",
	     "{\"type\":\"object\",\"properties\":{" + plug + ",\"preset\":{\"type\":\"string\"}},\"required\":[\"routeId\",\"pluginIndex\",\"preset\"],\"additionalProperties\":false}",
	     &presets_delete);
}

} // namespace ArtesaRemoteGUI
