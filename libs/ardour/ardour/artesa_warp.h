/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "ardour/audiosource.h"

namespace ARDOUR {

class AudioRegion;
class Region;

/** Artesa: one warp marker. The sound at `s` in the original is heard at `w`.
 * Between markers it is stretched; before the first and after the last it is
 * the original, moved. */
struct LIBARDOUR_API ArtesaWarpPoint {
	samplepos_t s;
	samplepos_t w;
	bool operator== (ArtesaWarpPoint const& o) const { return s == o.s && w == o.w; }
};

typedef std::vector<ArtesaWarpPoint> ArtesaWarpMap; ///< both rising

/** Artesa: an audio source with warp markers.
 *
 * It has no file. It reads the original, and what has to be stretched from
 * a cache in the session folder: one file per stretch between two markers,
 * named after all that it depends on. So moving a marker only renders what is
 * next to it, undoing it nothing, and what is missing can be made again.
 *
 * Never changes: moving a marker makes a new one. */
class LIBARDOUR_API ArtesaWarpSource : public AudioSource
{
public:
	/** All that is stretched together, in phase: the channels of a region,
	 * or of the many microphones of a drum kit. */
	struct Spec {
		struct Input {
			PBD::ID     source;
			samplecnt_t offset; ///< where in it sample 0 of the map is
		};
		std::vector<Input> inputs;
		ArtesaWarpMap      map;
	};
	typedef std::function<bool (double)> Progress; ///< false: stop

	virtual ~ArtesaWarpSource ();

	Spec const&                  spec () const { return *_spec; }
	uint32_t                     self () const { return _self; }
	std::shared_ptr<AudioSource> original () const;
	/** of all inputs, those that are there */
	std::vector<std::shared_ptr<AudioSource> > originals () const;
	/** look for originals that were not there when this was made */
	void resolve () const;
	/** markers in our own time: `s` in the original, `w` in this source */
	ArtesaWarpMap map () const;

	/** make what is not in the cache, with all CPUs. Any thread but realtime ones. */
	static bool render (Session&, Spec const&, Progress const&, std::string& error);
	bool        complete () const; ///< nothing is missing
	void        now_complete ();   ///< after render(), for one that was not

	/** remove what no source of the session needs; @return bytes */
	static int64_t cleanup (Session&, std::set<std::shared_ptr<Source> > const& used);

	/** worth saving: in use, or needed for the last undo steps */
	bool keep (std::set<std::shared_ptr<Source> > const& used) const;

	/* AudioSource */
	bool        empty () const { return false; }
	bool        clamped_at_unity () const { return false; }
	bool        can_truncate_peaks () const { return false; }
	bool        can_be_analysed () const { return true; }
	float       sample_rate () const;
	int         setup_peakfile ();
	XMLNode&    get_state () const;
	int         set_state (const XMLNode&, int version);
	std::string construct_peak_filepath (const std::string&, const bool, const bool) const;

protected:
	friend class SourceFactory;
	ArtesaWarpSource (Session&, std::string const& name, std::shared_ptr<Spec const>, uint32_t self, uint64_t generation);
	ArtesaWarpSource (Session&, XMLNode const&);

	samplecnt_t read_unlocked (Sample*, samplepos_t, samplecnt_t) const;
	samplecnt_t write_unlocked (Sample const*, samplecnt_t) { return 0; }

private:
	void init ();
	void read_original (Sample*, samplepos_t s, samplecnt_t) const;

	struct Piece {
		std::string       path; ///< empty: as it is in the original
		std::atomic<bool> ready { false };
	};

	std::shared_ptr<Spec const>                  _spec;
	uint32_t                                     _self;
	uint64_t                                     _generation;
	std::vector<std::unique_ptr<Piece> >         _pieces; ///< from marker i to i + 1
	mutable PBD::Mutex                           _original_lock;
	mutable std::vector<std::shared_ptr<AudioSource> > _originals; ///< one for each input, or 0. In use because of this
};

/** Artesa: warp markers of regions. Regions that are given together must have
 * the same position and length; they get the same markers. */
namespace ArtesaWarp {

LIBARDOUR_API std::shared_ptr<ArtesaWarpSource> source (std::shared_ptr<Region const>);

/** markers of a region, in samples from the start of its (warped) source, as region->start() */
LIBARDOUR_API ArtesaWarpMap markers (std::shared_ptr<Region const>);

/** position in the other time */
LIBARDOUR_API double to_warped (ArtesaWarpMap const&, double s);
LIBARDOUR_API double to_original (ArtesaWarpMap const&, double w);

/** sorted, none too close to another, none stretched beyond reason */
LIBARDOUR_API ArtesaWarpMap sane (ArtesaWarpMap, float sample_rate);

/** what to make of regions with the markers of the first one, which are given
 * in its time (see markers()) */
LIBARDOUR_API ArtesaWarpSource::Spec spec (std::vector<std::shared_ptr<AudioRegion> > const&, ArtesaWarpMap const&);

/** new regions to take the place of these; render the spec before. An empty
 * map brings the originals back. */
LIBARDOUR_API std::vector<std::shared_ptr<Region> > make (std::vector<std::shared_ptr<AudioRegion> > const&, ArtesaWarpSource::Spec const&);

/** attacks in audio, in samples; threshold in dB, sensitivity 0..100 */
LIBARDOUR_API std::vector<samplepos_t> find_attacks (std::vector<std::vector<float> > const&, float sample_rate, float threshold, float sensitivity);

} // namespace ArtesaWarp

} // namespace ARDOUR
