#include "Core.h"

namespace prensa {

namespace {

constexpr int kRing = 8192;                                  // the dry signal waits here for the compressor's latency
constexpr double kFade = .03;                                // seconds that two paths take to cross

size_t ring(int i) { return (size_t) (i & (kRing - 1)); }
D2 toMs(D2 x) { return .5 * D2 { x[0] + x[1], x[0] - x[1] }; }
D2 toLr(D2 x) { return D2 { x[0] + x[1], x[0] - x[1] }; }
void peak(std::atomic<float>& a, double v) {
    if ((float) v > a.load(std::memory_order_relaxed)) a.store((float) v, std::memory_order_relaxed);
}
int channelsOf(const Params& p) { return p.mode == mBrick ? chLR : p.channels; }
int detectorOf(const Params& p) { return p.mode == mBrick ? p.brick.det : 0; }

} // namespace

uint32_t settingsKey(const Params& p) {
    uint32_t h = 2166136261u;
    const auto add = [&h](std::initializer_list<double> values) {
        for (double v : values) h = (h ^ (uint32_t) std::lround(std::asinh(v * 100) * 400)) * 16777619u;
    };
    const auto bank = [&](const Bank& b) {
        add({ b.c.thr, b.c.drive });
        switch (p.mode) {
            case mClean: add({ b.clean.ratio, b.clean.knee, b.clean.attackMs, b.clean.releaseMs, b.clean.holdMs, (double) b.clean.det, (double) b.clean.autoRel }); break;
            case mFet: add({ (double) b.fet.ratioIdx, b.fet.attackMs, b.fet.releaseMs, (double) b.fet.autoRel }); break;
            case mDiode: add({ (double) b.diode.ratioIdx, b.diode.attackMs, (double) b.diode.relIdx }); break;
            case mMu: add({ b.mu.knee, (double) b.mu.relIdx }); break;
            case mOpto: add({ (double) b.opto.limit, (double) b.opto.cell, b.opto.emphasis }); break;
            case mBus: add({ (double) b.bus.ratio, (double) b.bus.attack, (double) b.bus.release }); break;
            case mDist: add({ (double) b.dist.ratio, b.dist.attack, b.dist.release, (double) b.dist.detHp, (double) b.dist.detBand, (double) b.dist.dist, (double) b.dist.audioHp }); break;
            case mGlue: add({ b.glue.ratio, b.glue.speedMs }); break;
            default: break;
        }
    };
    add({ (double) p.mode, (double) p.c.link });
    if (p.mode == mBrick) {
        add({ p.brickThr, p.ceiling, p.brick.lookMs, p.brick.releaseMs, (double) p.brick.autoRel, (double) p.brick.det });
        return h;
    }
    add({ (double) p.channels, (double) p.ext, p.c.schpf, p.c.sclpf });
    if (p.channels != chSide) bank(p);
    if (p.channels == chMS || p.channels == chSide) bank(p.side);
    return h;
}

// ---- Engines --------------------------------------------------------------------------------------------------------

Engines::Engines()
    : clean(std::make_unique<FcEngine>(FcEngine::Clean)), fet(std::make_unique<FcEngine>(FcEngine::Fet)),
      diode(std::make_unique<FcEngine>(FcEngine::Diode)), mu(std::make_unique<FcEngine>(FcEngine::Mu)) {}

FcEngine* Engines::fc(int mode) const {
    switch (mode) {
        case mClean: return clean.get();
        case mFet: return fet.get();
        case mDiode: return diode.get();
        case mMu: return mu.get();
        default: return nullptr;
    }
}
void Engines::prepare(double sr, int maxBlock, bool external) {
    for (auto* f : { &clean, &fet, &diode, &mu }) (*f)->prepare(sr, maxBlock, external);
    dist.prepare(sr);
    bus.prepare(sr);
    opto.prepare(sr);
    glue.prepare(sr);
}
void Engines::set(int mode, const Bank& b, bool link) {
    Common c = b.c;
    c.link = link;
    switch (mode) {
        case mClean: clean->set(c, b.clean); break;
        case mFet: fet->set(c, b.fet); break;
        case mDiode: diode->set(c, b.diode); break;
        case mMu: mu->set(c, b.mu); break;
        case mOpto: opto.set(c, b.opto); break;
        case mBus: bus.set(c, b.bus); break;
        case mDist: dist.set(c, b.dist); break;
        case mGlue: glue.set(c, b.glue); break;
        default: break;
    }
}
void Engines::reset(int mode) {
    switch (mode) {
        case mOpto: opto.reset(); break;
        case mBus: bus.reset(); break;
        case mDist: dist.reset(); break;
        case mGlue: glue.reset(); break;
        default: if (auto* f = fc(mode)) f->reset();
    }
}
double Engines::process(int mode, float* l, float* r, const float* kl, const float* kr, int n) {
    switch (mode) {
        case mOpto: return opto.process(l, r, kl, kr, n);
        case mBus: return bus.process(l, r, kl, kr, n);
        case mDist: return dist.process(l, r, kl, kr, n);
        case mGlue: return glue.process(l, r, kl, kr, n);
        default: return fc(mode)->process(l, r, kl, kr, n);
    }
}

// ---- Path -----------------------------------------------------------------------------------------------------------

void Path::prepare(double fs, int log2, int chunk, const Params& p) {
    os.prepare(log2, chunk);
    keyOs.prepare(log2, chunk);
    for (auto& x : e) x.prepare(fs * (1 << log2), chunk << log2, p.ext);
    brick.prepare(fs, chunk);
    ceiling.time(fs, .006);
    ceiling.snap(dbToLin(p.ceiling));
    gm = 1;
}
bool Path::is(const Params& p) const { return mode == p.mode && ch == channelsOf(p) && det == detectorOf(p); }
void Path::take(const Params& p) {
    mode = p.mode;
    ch = channelsOf(p);
    det = detectorOf(p);
}
void Path::set(const Params& p) {
    if (mode == mBrick) {
        Common c;
        c.thr = p.brickThr;
        c.link = p.c.link;
        auto s = p.brick;
        s.det = det;                                         // a new detector comes with a new path
        brick.set(c, s);
        return;
    }
    if (ch != chSide) e[0].set(mode, p, ch == chLR ? p.c.link : true);
    if (ch == chMS || ch == chSide) e[1].set(mode, p.side, true);
}
void Path::reset() {
    os.reset();
    keyOs.reset();
    if (mode == mBrick) brick.reset();
    else for (auto& x : e) x.reset(mode);
}

// ---- Matcher --------------------------------------------------------------------------------------------------------

void Matcher::prepare(double sampleRate) {
    fs = sampleRate;
    low.highpass(fs, 60, .5);
    high.peaking(fs, 3500, .6, 3);
    low.reset();
    high.reset();
    level = 0;
    aShort = coef(fs, .1);
    aFast = coef(fs, .03);
    aSoft = coef(fs, .1);
    aRise = coef(fs, .3);
    restart();
}
void Matcher::measure(D2 dry, D2 wet) {
    const D4 v = high(low(D4 { dry[0], dry[1], wet[0], wet[1] })), p = v * v;
    const double d = p[0] + p[1];
    level += aShort * (d - level);
    if (level < 1e-6 || done()) return;
    if (++heard > 0) {
        dryPow += d;
        wetPow += p[2] + p[3];
    }
}
double Matcher::gain(double now, bool limiter) const {
    return heard < .05 * fs || wetPow <= 0 ? now : std::clamp(std::sqrt(dryPow / wetPow), 1 / kMax, limiter ? 1.0 : kMax);
}

// ---- Ears -----------------------------------------------------------------------------------------------------------

void Ears::prepare(double sampleRate) {
    fs = sampleRate;
    band.peaking(fs, 6000, 1, 8);
    one.hz(100, fs);
    t1.set(300, -4, true, fs);
    t2.set(3000, 3, false, fs);
    reset();
}
void Ears::reset() {
    hp.reset(); lp.reset(); band.reset(); one.reset(); t1.reset(); t2.reset();
    for (auto& s : r37) s.reset();
}
void Ears::tune(const Params& p, const Bank& first, const Bank& second) {
    hp.highpass(fs, p.c.schpf, .7071);
    lp.lowpass(fs, p.c.sclpf, .7071);
    const Bank* b[2] = { &first, &second };
    for (int c = 0; c < 2; ++c) {
        on[c] = { b[c]->dist.detBand, b[c]->dist.detHp, b[c]->diode.attackMs > 4.5 };
        r37[c].set(1000, -10 * b[c]->opto.emphasis, true, fs);
    }
}
D2 Ears::operator()(D2 x, int mode) {
    const D2 boosted = band(x);
    D2 v = x;
    if (mode == mDist) for (int c = 0; c < 2; ++c) if (on[c].band) v[c] = boosted[c];
    const D2 thin = one.hp(v);
    for (int c = 0; c < 2; ++c) if ((mode == mDist && on[c].hp) || (mode == mDiode && on[c].slow)) v[c] = thin[c];
    v = lp(hp(v));
    return mode == mOpto ? t2(t1(D2 { r37[0](v[0]), r37[1](v[1]) })) : v;
}

// ---- StaticCurve ----------------------------------------------------------------------------------------------------

StaticCurve::StaticCurve() {
    e.prepare(192000, 64);
    brick.prepare(48000, 64);
}
void StaticCurve::reduction(const Params& p, const Bank& b, const float* x, float* g, int n) {
    if (p.mode == mBrick) {
        Common c;
        c.thr = p.brickThr;
        brick.set(c, p.brick);
        brick.staticGr(x, g, n);
        return;
    }
    e.set(p.mode, b, true);
    if (auto* f = e.fc(p.mode)) f->staticGr(x, g, n);
    else for (int i = 0; i < n; ++i)
        g[i] = (float) (p.mode == mOpto ? e.opto.staticGr(x[i]) : p.mode == mBus ? e.bus.staticGr(x[i]) : p.mode == mGlue ? e.glue.staticGr(x[i]) : e.dist.staticGr(x[i]));
}

// ---- Core -----------------------------------------------------------------------------------------------------------

void Core::prepare(double sampleRate, const Params& p, bool fadeIn) {
    fs = sampleRate;
    pr = p;
    reqOs = osl = p.os;
    while (osl > 0 && fs * (1 << osl) > 400000) --osl;
    ofs = fs * (1 << osl);

    cp = 0;
    fade = 1;
    path[0].take(p);
    path[1].mode = -1;
    path[0].set(p);
    for (auto& q : path) q.prepare(fs, osl, kChunk, p);
    twin.assign((size_t) (kChunk << osl), 0);
    for (auto* d : { &dry[0], &dry[1], &keyDry[0], &keyDry[1] }) d->assign(kRing, 0);
    dw = 0;

    for (auto* s : { &makeS[0], &makeS[1], &mixS, &bypassS, &deltaS, &listenS, &matchS, &liftS, &muteS }) s->time(fs, .006);
    makeS[0].snap(dbToLin(p.makeup));
    makeS[1].snap(dbToLin(p.side.makeup));
    mixS.snap(p.mix);
    bypassS.snap(p.bypass);
    deltaS.snap(p.delta);
    listenS.snap(p.listen && p.mode != mBrick);
    matchS.snap(p.match);
    liftS.snap(dbToLin(p.ceiling - p.brickThr));
    muteS.snap(fadeIn ? 0 : 1);
    muteN = 0;
    match.prepare(fs);
    if (p.match && known(p.mode) != kUnknown) path[0].gm = dbToLin(known(p.mode));   // no glide when the music starts
    matchLeft.store(0);
    ears.prepare(fs);
    earWarm = 1 << 30;                                       // LISTEN may already be on
    tuneEars();
    frameLen = (int) (fs * .005);
    frameN = 0;
    frame = {};
}

void Core::silence() {
    fade = 1;
    path[cp].take(pr);
    path[cp].set(pr);
    path[cp].reset();
    if (pr.match && known(pr.mode) != kUnknown) path[cp].gm = dbToLin(known(pr.mode));
    for (auto* d : { &dry[0], &dry[1], &keyDry[0], &keyDry[1] }) std::fill(d->begin(), d->end(), 0.f);
    ears.reset();
    tuneEars();
    match.restart();
}

void Core::set(const Params& p) {
    if (p.ext && !pr.ext) {
        for (auto& q : path) q.keyOs.reset();
        for (auto& k : keyDry) std::fill(k.begin(), k.end(), 0.f);
    }
    pr = p;
    path[cp].set(p);
    if (fade < 1) path[cp ^ 1].set(p);
    tuneEars();
}

bool Core::matchStale(const Params& p) const { return known(p.mode) != kUnknown && keyOf[p.mode].load() != settingsKey(p); }
std::string Core::matchState() const {
    std::string s;
    for (int m = 0; m < kModes; ++m) {
        if (known(m) == kUnknown) continue;
        const long hundredths = std::lround(known(m) * 100);
        s += std::to_string(m) + ' ' + std::to_string(hundredths) + ' ' + std::to_string(keyOf[m].load()) + ' ';
    }
    return s;
}
void Core::setMatchState(const std::string& s) {
    float g[kModes];
    std::fill(g, g + kModes, kUnknown);
    const char* at = s.c_str();
    for (;;) {
        char* end;
        const long m = std::strtol(at, &end, 10);
        if (end == at) break;
        const long hundredths = std::strtol(end, &end, 10);
        const auto key = (uint32_t) std::strtoul(end, &end, 10);
        at = end;
        if (m < 0 || m >= kModes || std::abs(hundredths) > 4800) continue;
        keyOf[m].store(key);
        g[m] = (float) hundredths * .01f;
    }
    again.store(false);
    for (int m = 0; m < kModes; ++m) gainOf[m].store(g[m], std::memory_order_release);
}

void Core::process(float* l, float* r, int n, const float* kl, const float* kr) {
    for (int i = 0; i < n; i += kChunk) chunk(l + i, r + i, kl ? kl + i : nullptr, kr ? kr + i : nullptr, std::min(kChunk, n - i));
}

// Runs one path over n samples at the project's rate. The limiter is not oversampled: the filter that brings the signal
// back down would move its peaks past the ceiling. It finds true peaks with its own detector instead.
void Core::run(Path& p, float* const io[2], const float* const key[2], Block& b, int n) {
    auto& y = b.y;
    if (p.mode == mBrick) {
        for (int c = 0; c < 2; ++c) std::copy(io[c], io[c] + n, y[c]);
        b.gr[0] = p.brick.process(y[0], y[1], nullptr, nullptr, n);
        const double to = dbToLin(pr.ceiling);
        for (int i = 0; i < n; ++i) {
            const float c = (float) p.ceiling(to);
            for (int k = 0; k < 2; ++k) y[k][i] = guard ? std::clamp(y[k][i] * c, -c, c) : y[k][i] * c;
        }
        return;
    }
    const int N = n << osl;
    const float *kl = nullptr, *kr = nullptr;
    if (pr.ext) {
        kl = p.keyOs.up(0, key[0], n);
        kr = p.keyOs.up(1, key[1], n);
    }
    if (p.ch == chLR) {
        float *l = p.os.up(0, io[0], n), *r = p.os.up(1, io[1], n);
        b.gr[0] = p.e[0].process(p.mode, l, r, kl, kr, N);
        p.os.down(0, l, y[0], n);
        p.os.down(1, r, y[1], n);
        return;
    }
    for (int i = 0; i < n; ++i) {
        y[0][i] = .5f * (io[0][i] + io[1][i]);
        y[1][i] = .5f * (io[0][i] - io[1][i]);
    }
    for (int c = 0; c < 2; ++c) {
        float* x = p.os.up(c, y[c], n);
        if (p.ch == chMS || p.ch == (c ? chSide : chMid)) {
            // Each engine gets its channel on both inputs, linked: with an external key it follows both sides of it
            float* other = x;
            if (p.e[c].fc(p.mode)) {
                other = twin.data();
                std::copy(x, x + N, other);
            }
            b.gr[c] = p.e[c].process(p.mode, x, other, kl, kr, N);
        }
        p.os.down(c, x, y[c], n);
    }
}

Core::Out Core::gather(const Path& p, const Block& b, int i, const double mk[2]) const {
    const size_t at = ring(dw + i - p.latency());
    const D2 y { b.y[0][i], b.y[1][i] };
    Out o;
    o.dry = D2 { dry[0][at], dry[1][at] };
    if (p.mode == mBrick) o.wet = o.made = y;
    else if (p.ch == chLR) {
        o.wet = y;
        o.made = y * mk[0];
    } else {
        o.wet = toLr(y);
        o.made = toLr(y * D2 { p.ch == chSide ? 1 : mk[0], p.ch == chMid ? 1 : mk[1] });
    }
    return o;
}

// Keeps the input for later and reads its peaks
void Core::store(float* const io[2], const float* const key[2], int n) {
    const auto sane = [](float v) { return std::abs(v) < kSane ? v : 0.f; };
    inPeak = msPeak = both(0);
    keyPeak = 0;
    for (int i = 0; i < n; ++i) {
        const size_t w = ring(dw + i);
        for (int c = 0; c < 2; ++c) dry[c][w] = io[c][i] = sane(io[c][i]);
        const D2 x { io[0][i], io[1][i] }, a = vabs(x), m = vabs(toMs(x));
        inPeak = a > inPeak ? a : inPeak;
        msPeak = m > msPeak ? m : msPeak;
        if (pr.ext) for (int c = 0; c < 2; ++c) {
            keyDry[c][w] = key[c][i];
            keyPeak = std::max(keyPeak, std::abs(key[c][i]));
        }
    }
}

// A new mode, channels or limiter detector: the other path takes it, warms up unheard until its reduction is in place,
// and then they cross. Without the wait it would come in too loud.
void Core::startPath() {
    const auto& was = path[cp];
    const bool other = was.mode != pr.mode, sameLimiter = !other && was.mode == mBrick;
    const double gain = was.gm;
    cp ^= 1;
    auto& q = path[cp];
    q.take(pr);
    q.set(pr);
    q.reset();
    q.ceiling.snap(dbToLin(pr.ceiling));
    q.gm = pr.match && known(pr.mode) != kUnknown ? dbToLin(known(pr.mode)) : !other ? gain : pr.match && pr.mode == mBrick ? std::min(1.0, dbToLin(pr.brickThr - pr.ceiling)) : 1;   // the limiter arrives louder by this much
    tuneEars();
    match.restart();
    fade = -(latency() + 64 + (sameLimiter ? .4 : kWarm) * fs) / (kFade * fs);
}

void Core::chunk(float* l, float* r, const float* kl, const float* kr, int n) {
    float* const io[2] = { l, r };
    float quiet[2][kChunk];
    const float* key[2] = { kl, kr };
    if (pr.ext) for (int c = 0; c < 2; ++c) {
        for (int i = 0; i < n; ++i) quiet[c][i] = key[c] && std::abs(key[c][i]) < kSane ? key[c][i] : 0;
        key[c] = quiet[c];
    }
    store(io, key, n);
    if (fade >= 1 && !path[cp].is(pr)) startPath();

    Path &A = path[cp], &B = path[cp ^ 1];
    const bool two = fade < 1, brick = A.mode == mBrick, brickB = two && B.mode == mBrick;
    // Match: a gain already measured stays put; without one it listens, and starts over when a control moves
    if (again.exchange(false)) gainOf[A.mode].store(kUnknown);
    const double fixed = known(A.mode);
    const bool listening = pr.match && fixed == kUnknown;
    if (listening) {
        const auto k = settingsKey(pr);
        if (k != matchKey || matchLeft.load() == 0) match.restart();
        matchKey = k;
    }
    const double fixedGain = pr.match && !listening ? dbToLin(fixed) : 1;

    Block a, b;
    for (auto& e : A.e) {
        e.bus.rush = fade < 0 ? 8 : 1;
        e.glue.rush = fade < 0 ? 6 : 1;
    }
    run(A, io, key, a, n);
    if (two) run(B, io, key, b, n);

    const double mkT[2] = { dbToLin(pr.makeup), dbToLin(pr.side.makeup) }, liftT = dbToLin(pr.ceiling - pr.brickThr), step = 1 / (kFade * fs);
    const bool hear = pr.listen && !brick;
    if (!hear) earWarm = 0;
    else if (earWarm == 0) ears.reset();
    // While the message thread gets ready to rebuild the oversampler, go quiet. Never for longer than half a second.
    const bool mute = pr.os != reqOs && muteN < fs / 2;
    muteN = pr.os != reqOs ? muteN + n : 0;

    D2 outPeak {};
    for (int i = 0; i < n; ++i) {
        const double f = fade >= 1 ? 1 : fade <= 0 ? 0 : .5 - .5 * std::cos(kPi * fade);
        const bool heard = fade >= 0, settled = fade * kFade > -.5 * kWarm;   // a new path counts for Match once it has had time to settle
        if (two) fade = std::min(1.0, fade + step);
        const double mk[2] = { makeS[0](mkT[0]), makeS[1](mkT[1]) }, mix = mixS(pr.mix), delta = deltaS(pr.delta), bypass = bypassS(pr.bypass);
        const double lift = 1 + (liftS(liftT) - 1) * (1 - matchS(pr.match)), on = listenS(hear && earWarm > .01 * fs), loud = muteS(mute ? 0 : 1);

        // Each path brings its own rules: the limiter is never blended nor made up past its ceiling.
        // Delta: input minus output at the level Match gives it, so with Match on only the compression is left.
        // Without Match the limiter is compared with its own raised input, not with the volume it adds.
        const auto mixed = [&](const Out& q, bool limiter, double gm) { return limiter ? q.wet * gm : q.dry + (q.made * gm - q.dry) * mix; };
        const auto change = [&](const Out& q, bool limiter, double gm) { return q.dry * (limiter ? lift : 1.0) - q.wet * gm; };
        const Out x = gather(A, a, i, mk);
        D2 d = x.dry, o = mixed(x, brick, A.gm), diff = delta > 0 ? change(x, brick, A.gm) : o;
        if (two) {
            const Out z = gather(B, b, i, mk);
            d = z.dry + (d - z.dry) * f;
            const D2 oz = mixed(z, brickB, B.gm);
            diff = delta > 0 ? diff * f + change(z, brickB, B.gm) * (1 - f) : o * f + oz * (1 - f);
            o = o * f + oz * (1 - f);
        }
        if (listening && settled) match.measure(d, x.wet);
        A.gm = match.glide(A.gm, listening ? match.gain(A.gm, brick) : fixedGain, !listening || !heard);

        o = o + (diff - o) * delta;
        if (hear || on > 0) {
            ++earWarm;
            const D2 e = listen(A, d, ring(dw + i - A.latency()));
            o = o + (e - o) * on;
        }
        o = (o + (d - o) * bypass) * loud;
        l[i] = (float) o[0];
        r[i] = (float) o[1];
        o = vabs(o);
        outPeak = o > outPeak ? o : outPeak;
    }
    if (listening && match.done()) {
        keyOf[A.mode].store(matchKey);
        gainOf[A.mode].store((float) std::round(linToDb(match.gain(1, brick)) * 100) * .01f, std::memory_order_release);
        matchCount.fetch_add(1);
    }
    matchLeft.store(listening && !match.done() ? (float) std::max(match.left(), 1e-3) : 0);
    dw = (dw + n) & (kRing - 1);
    meters(A, a, outPeak, n);
}

// In Mid/Side it comes back as L/R, and a channel that is not compressed is left out. With EXT it is the external signal.
D2 Core::listen(const Path& p, D2 d, size_t at) {
    if (pr.ext) return ears(D2 { keyDry[0][at], keyDry[1][at] }, p.mode);
    if (p.ch == chLR) return ears(d, p.mode);
    D2 v = ears(toMs(d), p.mode);
    if (p.ch == chSide) v[0] = 0;
    if (p.ch == chMid) v[1] = 0;
    return toLr(v);
}
void Core::tuneEars() {
    const int ch = path[cp].ch;
    const Bank &mid = pr, &side = pr.side, &first = ch == chSide ? side : mid;
    ears.tune(pr, first, ch != chLR && !pr.ext ? side : first);
}

void Core::meters(const Path& p, const Block& b, D2 out, int n) {
    for (int c = 0; c < 2; ++c) {
        peak(inPk[c], inPeak[c]);
        peak(outPk[c], out[c]);
        peak(msPk[c], msPeak[c]);
        if (p.mode == mDist) thdPct[c].store(std::max(thdPct[c].load() * .9f, (float) path[cp].e[c].dist.takeThd()));
    }
    peak(grNow, b.gr[0]);
    peak(grSide, b.gr[1]);
    peak(keyPk, keyPeak);
    matchDb.store((float) linToDb(p.gm));

    frame.in = std::max(frame.in, (float) vmax(inPeak));
    frame.out = std::max(frame.out, (float) vmax(out));
    frame.gr = std::max(frame.gr, (float) b.gr[0]);
    frame.side = std::max(frame.side, (float) b.gr[1]);
    frameN += n;
    if (frameN >= frameLen) {
        const unsigned k = histW.load(std::memory_order_relaxed);
        hist[k % kHist] = frame;
        histW.store(k + 1, std::memory_order_release);
        frame = {};
        frameN = 0;
    }
}

} // namespace prensa
