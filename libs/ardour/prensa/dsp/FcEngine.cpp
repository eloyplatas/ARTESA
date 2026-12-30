#include "FcEngine.h"
#include "fcdsp/analysis/Analysis.h"
#include "fcdsp/engine/EngineHost.h"
#include "fcdsp/modes/Registry.h"
#include "fcdsp/params/HostParams.h"
#include "fcdsp/params/Resolve.h"
#include <cstring>

namespace prensa {

using namespace fcdsp;

namespace {

constexpr int kSlots[] = { 0, 2, 5, 7, 4 };                  // FCompressor's number for each Kind
constexpr double kFetRatio[] = { .75, .875, .91667, .95, 1 };                          // 1 - 1 / ratio
constexpr double kDiodeRatio[] = { 1 - 1 / 1.5, .5, 1 - 1 / 3., .75, 1 - 1 / 6. };
constexpr double kDiodeRelease[] = { 100, 400, 800, 1500, 2000, 5000 };
constexpr double kMuTime[] = { 300, 800, 2000, 5000, 10000, 25000 };

void put(RawParams& r, Pid p, double v) { r.v[idx(p)] = (float) v; }

// Output transformer of the FET: the core's flux saturates, so bass bends first
class Transformer {
public:
    double k = 0;                                            // how much flux the level makes
    void prepare(double sr) {
        a = 1 - std::exp(-2 * kPi * 12 / sr);
        mean = coef(sr, .1);
        kS.time(sr, .02);
        reset();
    }
    void reset() { kS.snap(k); flux = last = power = lost = D2 {}; }
    void process(float* l, float* r, int n) {
        const double back = 1 / a;
        for (int i = 0; i < n; ++i) {
            const D2 x { l[i], r[i] };
            const double kn = kS(k);                         // it must glide: the way back from flux to voltage multiplies any jump by about 2500
            flux = flux + a * (x - flux);
            const D2 p = flux * flux * 36, f = kn * p * 40, sat = f / (1 + f);   // share of the flux lost to saturation
            // Its slow average would only turn the bass down; taking it out leaves the harmonics and the level
            power = power + mean * (p - power);
            lost = lost + mean * (p * sat - lost);
            const D2 d = flux * (sat - (power > 1e-12 ? lost / power : both(0)));
            const D2 y = x - (d - (1 - a) * last) * back;
            last = d;
            l[i] = (float) y[0];
            r[i] = (float) y[1];
        }
    }

private:
    double a = 0, mean = 0;
    Smooth kS;
    D2 flux {}, last {}, power {}, lost {};
};

// The limiter pushes the signal down to its threshold; this lifts it back to 0 dB. Raising the input instead would look
// like a transient to the automatic release, which would speed up and flatten the crests until it settled again.
class Lift {
public:
    double db = 0, lookMs = 2;
    void prepare(double rate, int latency) {
        sr = rate;
        first.time(sr, .02);
        second = coef(sr, .02);
        late.assign((size_t) std::max(1, latency + 1), 0);
        reset();
    }
    void reset() {
        first.snap(db);
        y = db;
        std::fill(late.begin(), late.end(), (float) db);
    }
    double threshold() const { return -first.y; }            // the engine smooths it once more, as `second` does here
    void process(float* l, float* r, int n) {
        const size_t m = late.size(), wait = std::min(m - 1, (size_t) (lookMs * sr * .001));
        if (first.at(db) && std::abs(y - db) < 1e-9 && still >= (int) m) {
            const float g = (float) dbToLin(db);
            for (int i = 0; i < n; ++i) { l[i] *= g; r[i] *= g; }
            return;
        }
        for (int i = 0; i < n; ++i) {
            y += second * (first(db) - y);
            late[at] = (float) y;
            const float g = (float) dbToLin(late[(at + m - wait) % m]);
            at = at + 1 == m ? 0 : at + 1;
            l[i] *= g;
            r[i] *= g;
        }
        still = first.at(db) && std::abs(y - db) < 1e-9 ? still + n : 0;   // until the delay line holds nothing else
    }

private:
    double sr = 48000, second = 1, y = 0;
    Smooth first;
    std::vector<float> late;
    size_t at = 0;
    int still = 0;
};

} // namespace

struct FcEngine::Impl {
    Kind kind;
    double sr = 192000, sclpf = 0;
    ModeSlot ms;
    BlockParams bp;
    HostConfig hc;
    EngineHost host;
    RawParams raw;
    Transformer iron;
    Lift lift;
    OnePoleT<D2> dc;
};

bool FcEngine::cpuOk() {
    static const bool ok = __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma");
    return ok;
}
FcEngine::FcEngine(Kind k) : p(std::make_unique<Impl>()) {
    p->kind = k;
    p->ms = resolveSlot((uint8_t) kSlots[k]);
    for (size_t i = 0; i < kNumModeParams; ++i) p->raw.v[i] = kHostParams[i].def;
    p->raw.modeSlot = p->ms.slot;
    if (k == Brickwall) p->raw.budget = LookaheadBudget::ms5;   // without it the resolver locks LOOKAHEAD at 0
    modeDefaults(*p->ms.entry->desc, p->raw);
    set({}, {});
}
FcEngine::~FcEngine() = default;

void FcEngine::prepare(double sr, int maxBlock, bool external) {
    auto& q = *p;
    q.sr = sr;
    q.hc = {};
    q.hc.fs = sr;
    q.hc.maxBlock = maxBlock;
    q.hc.quality = Quality::eco;                             // the oversampling is ours
    q.hc.keyChans = q.kind == Brickwall ? 0 : 2;
    q.hc.budget = q.kind == Brickwall ? LookaheadBudget::ms5 : LookaheadBudget::off;
    q.bp.extKey = external;                                  // otherwise the first moments would follow the signal itself
    q.host.configure(q.hc, q.bp);
    q.iron.prepare(sr);
    q.lift.prepare(sr, q.host.latencySamples());
    q.dc.hz(2, sr);
    reset();
}
// Starts from silence with the controls where they are now, not where the engine last saw them
void FcEngine::reset() {
    p->lift.reset();
    if (p->kind == Brickwall) p->bp.eng.thrDb = (float) p->lift.threshold();
    p->host.reset();
    p->host.requestSnap();
    p->iron.reset();
    p->dc.reset();
}
int FcEngine::latency() const { return p->host.latencySamples(); }

void FcEngine::set(const Common& c, const Set& s) {
    auto& q = *p;
    auto& r = q.raw;
    put(r, Pid::link, c.link ? 1 : 0);
    if (q.kind != Brickwall) {
        put(r, Pid::schpf, c.schpf < 20 ? 0 : c.schpf);
        q.sclpf = c.sclpf;
    }
    switch (q.kind) {
        case Clean:
            put(r, Pid::ratio, 1 - 1 / std::max(1.0, s.ratio));
            put(r, Pid::knee, s.knee);
            put(r, Pid::atk, s.attackMs);
            put(r, Pid::rel, s.releaseMs);
            put(r, Pid::tmode, s.autoRel);
            put(r, Pid::det, s.det);
            put(r, Pid::hold, s.holdMs);
            break;
        case Fet:
            put(r, Pid::ratio, kFetRatio[s.ratioIdx]);
            put(r, Pid::atk, s.attackMs);
            put(r, Pid::rel, s.releaseMs);
            break;
        case Diode:
            put(r, Pid::ratio, kDiodeRatio[s.ratioIdx]);
            put(r, Pid::atk, s.attackMs < 4.5 ? 3 : 6);
            put(r, Pid::rel, kDiodeRelease[s.relIdx]);
            break;
        case Mu:
            put(r, Pid::knee, s.knee);
            put(r, Pid::rel, kMuTime[s.relIdx]);
            break;
        case Brickwall:
            put(r, Pid::thr, 0);
            put(r, Pid::makeup, 0);
            put(r, Pid::look, s.lookMs);
            put(r, Pid::rel, s.releaseMs);
            put(r, Pid::tmode, s.autoRel);
            put(r, Pid::det, s.det);
            break;
    }
    Resolution res;
    resolve(*q.ms.entry, r, res);
    q.bp = {};
    q.bp.slot = q.ms.slot;
    q.bp.eng = res.eng;
    auto& e = q.bp.eng;
    e.makeupDb = 0;
    if (q.kind == Fet) {
        // The circuit's threshold is fixed; INPUT moves the signal to it. DRIVE moves both, so only the colour changes.
        constexpr float fixed = -18;
        const float d = (float) c.drive;
        e.preGainDb = fixed - (float) c.thr + d;
        e.thrDb += d;
        e.makeupDb = -e.preGainDb;
        if (s.autoRel) e.flags = (uint8_t) (e.flags | kEngAutoRelease);
        q.iron.k = .0025 * std::pow(10.0, e.preGainDb / 10.0);
    } else if (q.kind == Brickwall) {
        q.lift.db = -c.thr;
        q.lift.lookMs = s.lookMs;
        e.thrDb = (float) q.lift.threshold();
    } else {
        e.thrDb = (float) c.thr;
        if (q.kind == Diode) {                               // its colour stage has no drive of its own: feed it hotter and bring it back
            const float d = (float) c.drive;
            e.preGainDb = d;
            e.thrDb += d;
            e.makeupDb = -d;
        }
        if (q.kind == Mu) e.driveDb = (float) c.drive + 6;   // so that 0 already gives some of the tube
    }
}

double FcEngine::process(float* l, float* r, const float* kl, const float* kr, int n) {
    auto& q = *p;
    const float *in[2] = { l, r }, *key[2] = { kl, kr };
    float* out[2] = { l, r };
    ProcessIo io;
    io.in = in;
    io.numIn = 2;
    io.out = out;
    io.numOut = 2;
    io.n = n;
    if (kl) {
        io.key = key;
        io.numKey = 2;
    }
    q.bp.extKey = kl != nullptr;
    if (q.kind == Brickwall) q.bp.eng.thrDb = (float) q.lift.threshold();
    q.host.setScLowpass((float) q.sclpf);
    q.host.process(io, q.bp);

    if (q.kind == Brickwall) q.lift.process(l, r, n);
    if (q.kind == Fet) q.iron.process(l, r, n);
    if (q.kind == Fet || q.kind == Diode || q.kind == Mu)    // their even harmonics leave a small offset that moves with the level
        for (int i = 0; i < n; ++i) {
            const D2 y = q.dc.hp(D2 { l[i], r[i] });
            l[i] = (float) y[0];
            r[i] = (float) y[1];
        }
    return q.host.takeGrPeak();
}

void FcEngine::staticGr(const float* x, float* gr, int n) const {
    auto eng = p->bp.eng;
    if (p->kind == Brickwall) eng.thrDb = (float) -p->lift.db;
    std::vector<float> in(x, x + n);
    for (auto& v : in) v += eng.preGainDb;
    analysis::staticGr(*p->ms.entry, eng, in, std::span<float>(gr, (size_t) n));
}

} // namespace prensa
