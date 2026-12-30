// Prensa - everything the controls say. GPL-3.0-or-later.
#pragma once
#include "BusComp.h"
#include "Distressor.h"
#include "FcEngine.h"
#include "Glue.h"
#include "OptoT4.h"
#include <cstdint>

namespace prensa {

// Saved projects keep these numbers: new modes go at the end, whatever their place in the window
enum Mode { mClean, mFet, mDiode, mOpto, mBus, mDist, mBrick, mMu, mGlue, kModes };
enum Channels { chLR, chMS, chMid, chSide };                 // both as they come; Mid and Side apart; only one of the two

// Everything that Mid and Side can have apart
struct Bank {
    Common c;                                                // threshold, drive, side chain filters, link
    double makeup = 0;
    FcEngine::Set clean, fet, diode, mu;
    OptoT4::Set opto;
    BusComp::Set bus;
    Distressor::Set dist;
    Glue::Set glue;
};
struct Params : Bank {                                       // the Bank it inherits is L/R or Mid
    Bank side;
    int mode = mDist, os = 2, channels = chLR;               // os: log2 of the factor
    double mix = 1;
    bool match = false, delta = false, bypass = false, listen = false, ext = false;
    FcEngine::Set brick;                                     // the limiter is always L/R and hears only itself: its ceiling depends on it
    double ceiling = -0.3, brickThr = 0;                     // its own threshold: it adds level, the others' does not
};

// A number that changes when anything that the reduction or the colour depends on does. Values are rounded to about one
// part in a thousand, so that a project that is saved and loaded again gives the same number.
uint32_t settingsKey(const Params&);

} // namespace prensa
