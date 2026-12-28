/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cmath>

#include <ytkmm/box.h>
#include <ytkmm/checkbutton.h>
#include <ytkmm/label.h>
#include <ytkmm/radiobutton.h>
#include <ytkmm/spinbutton.h>
#include <ytkmm/stock.h>

#include "pbd/compose.h"
#include "pbd/controllable.h"
#include "pbd/pthread_utils.h"

#include "temporal/tempo.h"

#include "ardour/audio_track.h"
#include "ardour/audioengine.h"
#include "ardour/interthread_info.h"
#include "ardour/io.h"
#include "ardour/midi_playlist.h"
#include "ardour/midi_track.h"
#include "ardour/playlist.h"
#include "ardour/port.h"
#include "ardour/profile.h"
#include "ardour/rc_configuration.h"
#include "ardour/region.h"
#include "ardour/region_factory.h"
#include "ardour/session.h"
#include "ardour/session_event.h"
#include "ardour/track.h"

#include "ardour_dialog.h"
#include "ardour_message.h"
#include "ardour_ui.h"
#include "artesa_bounce_track.h"
#include "artesa_remote.h"
#include "editor.h"
#include "interthread_progress_window.h"
#include "public_editor.h"
#include "route_time_axis.h"
#include "selection.h"

#include "pbd/i18n.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;
using std::vector;

namespace ArtesaBounce {

static Session*
the_session ()
{
	return ARDOUR_UI::instance () ? ARDOUR_UI::instance ()->the_session () : 0;
}

namespace {

struct Job {
	shared_ptr<Track>  track;
	samplepos_t        start;
	samplepos_t        end;
	bool               with_processing;
	InterThreadInfo    itt;
	shared_ptr<Region> region;
};

void
render (Job& j)
{
	shared_ptr<Processor> endpoint;
	if (j.with_processing) {
		endpoint = j.track->main_outs ();
	}
	/* Track::bounce_range prefixes the track name to the file name */
	j.region = j.track->bounce_range (j.start, j.end, j.itt, endpoint, false, "Bounce", true);
}

void*
render_thread (void* arg)
{
	Job* j = static_cast<Job*> (arg);
	/* as Editor::freeze_thread: the tempo map is per thread */
	Temporal::TempoMap::SharedPtr tmap (Temporal::TempoMap::fetch ());
	/* as Editor::freeze_thread: we may need to talk to the session */
	SessionEvent::create_per_thread_pool ("bounce track events", 64);
	render (*j);
	j->itt.done = true;
	return 0;
}

bool
stop_transport (Session* s)
{
	if (s->transport_stopped ()) {
		return true;
	}
	s->request_stop ();
	int timeout = 50;
	do {
		Glib::usleep (s->engine ().usecs_per_cycle ());
	} while (!s->transport_stopped () && --timeout > 0);
	return s->transport_stopped ();
}

void
copy_value (shared_ptr<AutomationControl> from, shared_ptr<AutomationControl> to)
{
	if (from && to) {
		to->set_value (from->get_value (), PBD::Controllable::NoGroup);
	}
}

void
copy_output_connections (shared_ptr<Route> from, shared_ptr<Route> to)
{
	shared_ptr<PortSet> fps = from->output ()->ports ();
	shared_ptr<PortSet> tps = to->output ()->ports ();
	PortSet& fp (*fps);
	PortSet& tp (*tps);
	uint32_t const n = std::min (fp.num_ports (DataType::AUDIO), tp.num_ports (DataType::AUDIO));
	if (n == 0) {
		return;
	}
	if (fp.num_ports (DataType::AUDIO) != tp.num_ports (DataType::AUDIO)) {
		/* different width (e.g. mono source, stereo bounce): keep auto-connect */
		return;
	}
	vector<vector<string> > conns (n);
	bool any = false;
	for (uint32_t i = 0; i < n; ++i) {
		fp.port (DataType::AUDIO, i)->get_connections (conns[i]);
		any |= !conns[i].empty ();
	}
	if (!any) {
		return;
	}
	to->output ()->disconnect ();
	for (uint32_t i = 0; i < n; ++i) {
		for (auto const& c : conns[i]) {
			to->output ()->connect (tp.port (DataType::AUDIO, i), c);
		}
	}
}

/** create the new track for a rendered region, below `src` */
shared_ptr<Route>
make_track (Session* s, shared_ptr<Track> src, shared_ptr<Region> r, samplepos_t start, bool with_processing, string& error)
{
	uint32_t const nch = r->sources ().size ();
	uint32_t output_chan = nch;
	if (Config->get_output_auto_connect () & AutoConnectMaster) {
		output_chan = s->master_out () ? s->master_out ()->n_inputs ().n_audio () : nch;
	}

	string const name = string_compose ("%1 (bounce)", src->name ());
	PresentationInfo::order_t order = src->presentation_info ().order () + 1;

	std::list<shared_ptr<AudioTrack> > tl;
	try {
		tl = s->new_audio_track (nch, output_chan, shared_ptr<RouteGroup> (), 1, name, order, Normal, false);
	} catch (...) {
		tl.clear ();
	}
	if (tl.empty ()) {
		error = string_compose (_("could not create a track for \"%1\""), src->name ());
		return shared_ptr<Route> ();
	}
	shared_ptr<AudioTrack> t = tl.front ();

	/* the region, as a copy of the whole-file one, where the material was */
	PBD::PropertyList plist;
	plist.add (Properties::whole_file, false);
	shared_ptr<Region> copy (RegionFactory::create (r, plist));
	copy->set_name (t->name ());
	shared_ptr<Playlist> pl = t->playlist ();
	pl->clear_changes ();
	pl->add_region (copy, timepos_t (start));

	if (src->presentation_info ().color_set ()) {
		t->presentation_info ().set_color (src->presentation_info ().color ());
	}

	/* the panner is never rendered: keep its position. Without processing
	 * the fader is not rendered either, so keep it too. */
	copy_value (src->pan_azimuth_control (), t->pan_azimuth_control ());
	copy_value (src->pan_width_control (), t->pan_width_control ());
	if (!with_processing) {
		copy_value (src->gain_control (), t->gain_control ());
		copy_value (src->trim_control (), t->trim_control ());
	} else {
		/* the fader is part of the audio: not the level of a new track */
		t->gain_control ()->set_value (GAIN_COEFF_UNITY, PBD::Controllable::NoGroup);
	}

	copy_output_connections (src, t);
	return t;
}

void
treat_original (shared_ptr<Track> t, Original o)
{
	switch (o) {
		case KeepOriginal:
			break;
		case MuteOriginal:
			t->mute_control ()->set_value (1.0, PBD::Controllable::NoGroup);
			break;
		case DeactivateOriginal:
			t->set_active (false, 0);
			break;
	}
}

} // anon namespace

vector<Result>
bounce_tracks (vector<shared_ptr<Track> > const& tracks, Options const& opts, bool progress)
{
	vector<Result> results;
	Session*       s = the_session ();
	if (!s) {
		return results;
	}

	if (!stop_transport (s)) {
		Result r;
		r.error = _("the transport could not be stopped (external sync?)");
		results.push_back (r);
		return results;
	}

	samplecnt_t const tail = (samplecnt_t) llrint (std::max (0.0, opts.tail_seconds) * s->sample_rate ());

	for (size_t n = 0; n < tracks.size (); ++n) {
		shared_ptr<Track> t = tracks[n];
		Result res;
		res.source = t;

		shared_ptr<Playlist> pl = t->playlist ();
		if (!pl || pl->n_regions () == 0) {
			res.error = string_compose (_("\"%1\" has no regions"), t->name ());
			results.push_back (res);
			continue;
		}

		shared_ptr<MidiTrack> const mt = std::dynamic_pointer_cast<MidiTrack> (t);
		bool const midi = mt != 0;
		if (mt) {
			/* the bounce reads the playlist's rendered events, which the butler
			 * refreshes some time after an edit: render them now */
			shared_ptr<MidiPlaylist> mpl = std::dynamic_pointer_cast<MidiPlaylist> (pl);
			if (mpl) {
				mpl->render (&mt->playback_filter ());
			}
		}
		Job j;
		j.track           = t;
		j.with_processing = opts.with_processing || midi; /* MIDI only makes audio through its instrument */
		std::pair<timepos_t, timepos_t> ext = pl->get_extent ();
		j.start = ext.first.samples ();
		j.end   = ext.second.samples () + (j.with_processing ? tail : 0);

		if (progress) {
			string const title = tracks.size () > 1
				? string_compose (_("Bounce Track %1/%2: %3"), n + 1, tracks.size (), t->name ())
				: string_compose (_("Bounce Track: %1"), t->name ());
			InterthreadProgressWindow ipw (&j.itt, title, _("Cancel"));
			pthread_create_and_store (X_("bounce-track"), &j.itt.thread, render_thread, &j, 0);
			while (!j.itt.done && !j.itt.cancel) {
				gtk_main_iteration ();
			}
			pthread_join (j.itt.thread, 0);
		} else {
			render (j);
		}

		if (j.itt.cancel) {
			res.cancelled = true;
			results.push_back (res);
			break; /* cancel stops the whole batch */
		}

		if (!j.region) {
			res.error = string_compose (_("rendering \"%1\" failed"), t->name ());
			results.push_back (res);
			continue;
		}

		if (j.region->data_type () != DataType::AUDIO) {
			res.error = string_compose (_("\"%1\" produced no audio (a MIDI track needs an instrument plugin)"), t->name ());
			results.push_back (res);
			continue;
		}

		res.bounced = make_track (s, t, j.region, j.start, j.with_processing, res.error);
		if (res.bounced) {
			treat_original (t, opts.original);
		}
		results.push_back (res);
	}

	return results;
}

/* ---- dialog ---- */

namespace {

bool
run_dialog (vector<shared_ptr<Track> > const& tracks, Options& o)
{
	static Options last; /* remembered for the session of the program */

	string const what = tracks.size () == 1
		? string_compose (_("Bounce \"%1\" to a new track"), tracks.front ()->name ())
		: string_compose (_("Bounce %1 tracks to new tracks"), tracks.size ());

	ArdourDialog d (_("Bounce Track"), true);
	Gtk::VBox* v = d.get_vbox ();
	v->set_spacing (6);
	v->set_border_width (8);

	Gtk::Label* head = Gtk::manage (new Gtk::Label (what));
	head->set_alignment (0, 0.5);
	v->pack_start (*head, false, false);

	Gtk::CheckButton* proc = Gtk::manage (new Gtk::CheckButton (_("With processing (plugins, trim and fader with automation)")));
	proc->set_active (last.with_processing);
	v->pack_start (*proc, false, false);

	Gtk::HBox*       th   = Gtk::manage (new Gtk::HBox (false, 6));
	Gtk::Label*      tl   = Gtk::manage (new Gtk::Label (_("Tail after the last region (s):")));
	Gtk::SpinButton* tail = Gtk::manage (new Gtk::SpinButton ());
	tail->set_range (0, 60);
	tail->set_increments (0.5, 2);
	tail->set_digits (1);
	tail->set_value (last.tail_seconds);
	th->pack_start (*tl, false, false);
	th->pack_start (*tail, false, false);
	v->pack_start (*th, false, false);
	proc->signal_toggled ().connect ([proc, th] () { th->set_sensitive (proc->get_active ()); });
	th->set_sensitive (proc->get_active ());

	Gtk::Label* ol = Gtk::manage (new Gtk::Label (_("Original track:")));
	ol->set_alignment (0, 0.5);
	v->pack_start (*ol, false, false);
	Gtk::RadioButtonGroup g;
	Gtk::RadioButton* mute = Gtk::manage (new Gtk::RadioButton (g, _("Mute it")));
	Gtk::RadioButton* deac = Gtk::manage (new Gtk::RadioButton (g, _("Deactivate it (frees its CPU)")));
	Gtk::RadioButton* keep = Gtk::manage (new Gtk::RadioButton (g, _("Leave it as it is")));
	(last.original == MuteOriginal ? mute : last.original == DeactivateOriginal ? deac : keep)->set_active (true);
	v->pack_start (*mute, false, false);
	v->pack_start (*deac, false, false);
	v->pack_start (*keep, false, false);

	bool midi = false;
	for (auto const& t : tracks) {
		midi |= std::dynamic_pointer_cast<MidiTrack> (t) != 0;
	}
	Gtk::Label* note = Gtk::manage (new Gtk::Label ());
	note->set_markup (string ("<small>")
	                  + _("The panner and sends are not rendered: the new track keeps the pan position and the outputs.")
	                  + (midi ? string (" ") + _("MIDI tracks are always rendered through their instrument.") : string ())
	                  + "</small>");
	note->set_line_wrap (true);
	note->set_alignment (0, 0.5);
	note->set_size_request (380, -1);
	v->pack_start (*note, false, false);

	d.add_button (Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
	d.add_button (_("Bounce"), Gtk::RESPONSE_OK);
	d.set_default_response (Gtk::RESPONSE_OK);
	d.show_all ();

	if (d.run () != Gtk::RESPONSE_OK) {
		return false;
	}

	o.with_processing = proc->get_active ();
	o.tail_seconds    = tail->get_value ();
	o.original        = mute->get_active () ? MuteOriginal : deac->get_active () ? DeactivateOriginal : KeepOriginal;
	last              = o;
	return true;
}

void
run_gui (vector<shared_ptr<Track> > const& tracks)
{
	if (tracks.empty ()) {
		ArdourMessageDialog m (_("Select one or more tracks to bounce."));
		m.run ();
		return;
	}

	Options o;
	if (!run_dialog (tracks, o)) {
		return;
	}

	vector<Result> res = bounce_tracks (tracks, o, true);

	string errors;
	for (auto const& r : res) {
		if (!r.error.empty ()) {
			errors += r.error + "\n";
		}
	}
	if (!errors.empty ()) {
		ArdourMessageDialog m (string_compose (_("Some tracks were not bounced:\n\n%1"), errors), false, Gtk::MESSAGE_WARNING);
		m.set_title (_("Bounce Track"));
		m.run ();
	}
}

vector<shared_ptr<Track> >
selected_tracks ()
{
	vector<shared_ptr<Track> > v;
	TrackViewList const& tv (PublicEditor::instance ().get_selection ().tracks);
	for (auto const& i : tv) {
		RouteTimeAxisView* rtv = dynamic_cast<RouteTimeAxisView*> (i);
		if (rtv && rtv->track ()) {
			v.push_back (rtv->track ());
		}
	}
	return v;
}

} // anon namespace

void
bounce_selected_tracks ()
{
	run_gui (selected_tracks ());
}

void
bounce_from_track_menu (std::weak_ptr<Route> clicked)
{
	shared_ptr<Track> c = std::dynamic_pointer_cast<Track> (clicked.lock ());
	vector<shared_ptr<Track> > v = selected_tracks ();
	if (c && std::find (v.begin (), v.end (), c) == v.end ()) {
		v.clear ();
		v.push_back (c);
	}
	run_gui (v);
}

/* ---- MCP ---- */

void
register_remote_tool ()
{
	using namespace ArtesaRemoteGUI;
	add ("tracks/bounce", "Bounce tracks",
	     "Render whole tracks to new audio tracks placed below the originals (like 'Bounce Track...' in the Track menu). "
	     "The range is the extent of each track's regions plus 'tailSeconds'. With 'processing' (default true) plugins, "
	     "trim and fader (with automation) are rendered; the panner and sends are not (the pan position and output "
	     "connections are copied). MIDI tracks are rendered through their instrument. 'original': mute (default), "
	     "deactivate (frees its CPU) or keep. Returns the id of each new track.",
	     "{\"type\":\"object\",\"properties\":{"
	     "\"routeIds\":{\"type\":\"array\",\"items\":{\"type\":\"string\"}},"
	     "\"processing\":{\"type\":\"boolean\"},"
	     "\"tailSeconds\":{\"type\":\"number\",\"minimum\":0,\"maximum\":60},"
	     "\"original\":{\"type\":\"string\",\"enum\":[\"mute\",\"deactivate\",\"keep\"]}},"
	     "\"required\":[\"routeIds\"],\"additionalProperties\":false}",
	     [] (pt::ptree const& a, std::ostringstream& out, string& error) {
		     if (!session ()) {
			     error = "no session loaded";
			     return false;
		     }
		     vector<shared_ptr<Track> > tracks;
		     for (auto const& id : get_str_array (a, "routeIds")) {
			     shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (route_by_id (id));
			     if (!t) {
				     error = "not a track: " + id;
				     return false;
			     }
			     tracks.push_back (t);
		     }
		     if (tracks.empty ()) {
			     error = "routeIds is empty";
			     return false;
		     }
		     Options o;
		     if (auto p = get_bool (a, "processing")) {
			     o.with_processing = *p;
		     }
		     if (auto ts = get_num (a, "tailSeconds")) {
			     o.tail_seconds = std::min (60.0, std::max (0.0, *ts));
		     }
		     if (auto org = get_str (a, "original")) {
			     if (*org == "mute") {
				     o.original = MuteOriginal;
			     } else if (*org == "deactivate") {
				     o.original = DeactivateOriginal;
			     } else if (*org == "keep") {
				     o.original = KeepOriginal;
			     } else {
				     error = "original must be mute, deactivate or keep";
				     return false;
			     }
		     }

		     vector<Result> res = bounce_tracks (tracks, o, false);
		     out << "{\"results\":[";
		     bool first = true;
		     for (auto const& r : res) {
			     out << (first ? "" : ",") << "{\"routeId\":" << q (r.source ? r.source->id ().to_s () : "")
			         << ",\"name\":" << q (r.source ? r.source->name () : "");
			     if (r.bounced) {
				     out << ",\"bouncedRouteId\":" << q (r.bounced->id ().to_s ())
				         << ",\"bouncedName\":" << q (r.bounced->name ());
			     }
			     if (!r.error.empty ()) {
				     out << ",\"error\":" << q (r.error);
			     }
			     out << "}";
			     first = false;
		     }
		     out << "]}";
		     return true;
	     },
	     600);
}

} // namespace ArtesaBounce
