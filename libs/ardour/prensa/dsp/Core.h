// Prensa - signal path: oversampler, the modes, mix, gain match, delta, metering. No JUCE. GPL-3.0-or-later.
#pragma once
#include "Oversampler.h"
#include "Params.h"
#include <atomic>
#include <memory>
#include <string>

namespace prensa {

struct Frame { float in = 0, out = 0, gr = 0, side = 0; };   // one history column: peaks (linear) and reduction in dB

// One of each compressor but the limiter
struct Engines {
    std::unique_ptr<FcEngine> clean, fet, diode, mu;
    Distressor dist;
    BusComp bus;
    OptoT4 opto;
    Glue glue;

    Engines();
    void prepare(double sr, int maxBlock, bool external = false);
    void set(int mode, const Bank&, bool link);
    void reset(int mode);
    double process(int mode, float* l, float* r, const float* kl, const float* kr, int n);   // the deepest reduction, dB
    FcEngine* fc(int mode) const;                            // null for our own engines
};

// A complete signal path. The core has two, so that a change of mode or channels crosses from one to the other.
struct Path {
    int mode = -1, ch = chLR, det = 0;
    double gm = 1;                                           // the gain Match gives it
    Oversampler os, keyOs;
    Engines e[2];                                            // L/R or Mid, and Side
    FcEngine brick { FcEngine::Brickwall };
    Smooth ceiling;

    void prepare(double fs, int log2, int chunk, const Params&);
    bool is(const Params&) const;                            // already does what these ask for
    void take(const Params&);
    void set(const Params&);
    void reset();
    int latency() const { return mode == mBrick ? brick.latency() : os.latency(); }
};

// Match: hears three seconds of sound and says what gain leaves the output as loud as the input. The result is the ratio
// of two powers, weighted roughly as the ear does. It never moves afterwards, so every playback and render is the same.
class Matcher {
public:
    static constexpr double kMax = 251.2, kSettle = .15, kSeconds = 3;   // 48 dB; what it skips of a new sound; what it hears
    void prepare(double fs);
    void restart() { dryPow = wetPow = 0; heard = -kSettle * fs; }
    void measure(D2 dry, D2 wet);                            // gaps under -60 dBFS do not count
    bool done() const { return heard >= kSeconds * fs; }
    double left() const { return std::clamp(kSeconds - heard / fs, 0.0, kSeconds); }
    double gain(double now, bool limiter) const;             // so far; `now` while it knows nothing
    double glide(double gain, double to, bool quick) const { return gain + (quick ? aFast : to < gain ? aSoft : aRise) * (to - gain); }

private:
    BiquadT<D4> low, high;                                   // lanes: dry L, dry R, wet L, wet R
    double fs = 48000, dryPow = 0, wetPow = 0, heard = 0, level = 0;
    double aShort = 0, aFast = 0, aSoft = 0, aRise = 0;
};

// LISTEN: what the detector gets, through the filters that the mode uses, before any gain reduction
class Ears {
public:
    void prepare(double fs);
    void tune(const Params&, const Bank& first, const Bank& second);
    D2 operator()(D2 x, int mode);
    void reset();

private:
    struct Side { bool band = false, hp = false, slow = false; } on[2];
    double fs = 48000;
    BiquadT<D2> hp, lp, band;
    OnePoleT<D2> one;
    Shelf r37[2];
    ShelfT<D2> t1, t2;
};

// The curve of the current settings, for the window
class StaticCurve {
public:
    StaticCurve();
    void reduction(const Params&, const Bank&, const float* inDb, float* grDb, int n);

private:
    Engines e;
    FcEngine brick { FcEngine::Brickwall };
};

class Core {
public:
    static constexpr int kChunk = 64, kHist = 4096;
    static constexpr double kMatchMax = Matcher::kMax, kWarm = .15;
    static constexpr float kSane = 1e6f;                     // louder than this is a fault upstream, not sound
    static inline bool guard = true;                         // tests switch the final guard off

    Core() { for (auto& g : gainOf) g.store(kUnknown); }

    // fadeIn: after a change of oversampling in the middle of a song
    void prepare(double sampleRate, const Params&, bool fadeIn = false);
    // Forgets what sounded, without allocating: for a host that jumps to another place in the song
    void silence();
    // A change of mode or channels starts at the next chunk
    void set(const Params&);
    // kl, kr: the external side chain; null when nothing is connected, and then EXT hears silence
    void process(float* l, float* r, int n, const float* kl = nullptr, const float* kr = nullptr);

    int latency(int mode) const { return mode == mBrick ? path[0].brick.latency() : path[0].os.latency(); }
    int latency() const { return path[cp].latency(); }
    int osFactor() const { return 1 << osl; }
    double internalRate() const { return ofs; }

    // Match. Each mode keeps its own gain, so that going from one to another compares them equally loud. A mode without
    // one is measured as soon as it sounds with Match on. Any thread may call these.
    void measureAgain() { again.store(true); }
    double measuring() const { return matchLeft.load(); }    // seconds of sound still to hear, 0 when it is not measuring
    unsigned measured() const { return matchCount.load(); }  // how many measurements have ended
    bool matchStale(const Params&) const;                    // the gain of this mode was measured with other settings
    std::string matchState() const;                          // to save with the project
    void setMatchState(const std::string&);

    // Meters. In pairs marked Mid/Side, [0] is L/R or Mid and [1] is Side
    std::atomic<float> inPk[2] {}, outPk[2] {}, msPk[2] {}, grNow { 0 }, grSide { 0 }, matchDb { 0 }, thdPct[2] {}, keyPk { 0 };
    Frame hist[kHist];
    std::atomic<unsigned> histW { 0 };

private:
    struct Out { D2 dry, wet, made; };                       // L/R: the input, what the compressor gives, and that with MAKEUP
    struct Block { float y[2][kChunk]; double gr[2] = {}; }; // what a path gives, as L/R or as Mid/Side, and its reduction

    void chunk(float* l, float* r, const float* kl, const float* kr, int n);
    void store(float* const io[2], const float* const key[2], int n);
    void startPath();
    void run(Path&, float* const io[2], const float* const key[2], Block&, int n);
    Out gather(const Path&, const Block&, int i, const double mk[2]) const;
    D2 listen(const Path&, D2 dry, size_t at);
    void tuneEars();
    void meters(const Path&, const Block&, D2 out, int n);
    double known(int mode) const { return gainOf[mode].load(std::memory_order_acquire); }   // dB, or kUnknown

    Params pr;
    Path path[2];
    int cp = 0;                                              // the current path; the other one is on its way out
    double fade = 1;                                         // 0 to 1 while they cross; below 0 the new one warms up unheard
    Matcher match;
    static constexpr float kUnknown = -1000;
    std::atomic<float> gainOf[kModes];
    std::atomic<uint32_t> keyOf[kModes] {};                  // the settings that gain was measured with
    std::atomic<bool> again { false };
    std::atomic<float> matchLeft { 0 };
    std::atomic<unsigned> matchCount { 0 };
    uint32_t matchKey = 0;
    Ears ears;
    int earWarm = 0;
    Smooth makeS[2], mixS, bypassS, deltaS, listenS, matchS, liftS, muteS;
    std::vector<float> twin, dry[2], keyDry[2];
    double fs = 48000, ofs = 192000, muteN = 0;
    int osl = 2, reqOs = 2, dw = 0;
    Frame frame;
    int frameLen = 240, frameN = 0;
    D2 inPeak {}, msPeak {};
    float keyPeak = 0;
};

} // namespace prensa
