// Prensa - VCA compressor in the manner of the Empirical Labs EL8 Distressor. GPL-3.0-or-later.
//
// Curves, time ranges, release shapes and filters come from Noob CompressorLab (MIT/Apache-2.0, see NOTICE).
// What is different here:
//  * it runs whole (detector, loop and gain) at the oversampled rate, not only its waveshaper;
//  * the feedback loop is solved without the one sample delay, as FCompressor does in its FET;
//  * the three audio modes are bounded saturators with unity gain at low level. The original cubic for Dist 3
//    lowered quiet signals by 8 dB and grew without limit;
//  * THRESHOLD moves only the detector. On the unit INPUT also pushes the distortion stage; here that is DRIVE's job,
//    so a low threshold with a low ratio does not crush the signal unseen;
//  * the release knob also acts in 10:1 Opto; the British lag slows the first instant of the attack instead of
//    delaying the detector inside the loop, which overshot by tens of dB.
#pragma once
#include "Util.h"
#include <utility>

namespace prensa {

class Distressor {
public:
    enum Ratio { R1, R2, R3, R4, R6, R10, R20, Nuke, Brit, kNumRatios };
    enum Rel { Std, Opto, Log };
    struct Curve { double thr, knee, ratio, ka, kr; Rel rel; };
    static const Curve& curve(int r) {
        static const Curve c[kNumRatios] = {
            { 1000, 0, 1, 1, 1, Std },
            { -6, 30, 2.3, 1.4, 1.2, Std },
            { -8, 24, 3.3, 1.25, 1.1, Std },
            { -12, 12, 4.5, 1.1, 1, Std },
            { -14, 10, 6.5, 1, 1, Std },
            { -16, 8, 10, 1.6, 1, Opto },
            { -18, 3, 20, .8, .6, Std },
            { -19, 1.5, 40, .7, 1, Log },
            { -8, 6, 14, .9, .6, Std },
        };
        return c[std::clamp(r, 0, kNumRatios - 1)];
    }
    struct Set {
        int ratio = R6;
        double attack = 5, release = 5;
        bool detHp = false, detBand = false, audioHp = false;
        int dist = 0;
    };
    static double attackSec(double k)  { return 50e-6 * std::pow(600.0, std::clamp(k / 10.0, 0.0, 1.05)); }
    static double releaseSec(double k) { return 0.05 * std::pow(70.0, std::clamp(k / 10.0, 0.0, 1.05)); }
    // What the dials say, with the ratio's own factor. In 10:1 Opto the release depends on the programme
    static double attackSec(double k, int ratio) { return attackSec(k) * curve(ratio).ka; }
    static double releaseSec(double k, int ratio) { return curve(ratio).rel == Opto ? 0 : releaseSec(k) * curve(ratio).kr; }
    static constexpr double kRefThr = -12;                   // the 4:1 threshold: what the THRESHOLD dial reads

    void prepare(double sampleRate) {
        sr = sampleRate;
        dt = 1 / sr;
        reset();
    }
    void reset() {                                           // state and coefficients
        gainOf = Gain {};
        ch[0] = ch[1] = Ch {};
        sc.reset(); lp.reset(); band.reset(); det.reset(); dc.reset(); hp1.reset(); hp2.reset();
        drivePeak = 0;
        set(Common(cm), Set(st));
        ginS.snap(gin); u0S.snap(u0); hpS.snap(st.audioHp);
        old = now;
        blend = 1;
    }
    void set(const Common& c, const Set& s) {
        // A filter that is off does not run. It starts from rest, where a high-pass still lets everything through
        if (s.detBand && !st.detBand) band.reset();
        if (s.detHp && !st.detHp) det.reset();
        if (s.audioHp && !st.audioHp && hpS.at(0)) { hp1.reset(); hp2.reset(); }
        cm = c;
        st = s;
        cv = curve(s.ratio);
        gin = dbToLin(kRefThr - c.thr);
        slope = cv.ratio - 1;
        onset = cv.thr - cv.knee / 2;
        knee = 2 * cv.knee / (cv.ratio + 1);
        tauA = attackSec(s.attack) * cv.ka;
        tauR = releaseSec(s.release) * cv.kr;
        optoKnob = std::sqrt(tauR / .4183);                  // 1 at the middle of the knob
        // Slow attacks and fast releases leave more level after the VCA, and so distort a little more
        u0 = (1 + .35 * s.attack / 10) * (1 + .25 * (1 - s.release / 10)) * (s.ratio == Brit ? 1.6 : 1) * dbToLin(c.drive);
        const Shape w = s.dist == 1 ? Shape(.35, .1714) : s.dist == 2 ? Shape(1.26, .0159) : Shape(.0866, 0);   // Dist 2, Dist 3, clean VCA
        if (w.b != now.b) {                                  // the curves cross over in 10 ms
            old = now;
            now = w;
            blend = 0;
        }
        for (auto* q : { &ginS, &u0S, &hpS }) q->time(sr, .005);
        aUp = coef(sr, 3); aDown = coef(sr, 12);
        aLag = coef(sr, .0015); aLagR = coef(sr, .03);
        aPk = coef(sr, .03);
        sc.highpass(sr, c.schpf, .7071);
        lp.lowpass(sr, c.sclpf, .7071);
        band.peaking(sr, 6000, 1, 8);
        det.hz(100, sr);
        dc.hz(3, sr);
        hp1.hz(65 * .755, sr);
        hp2.highpass(sr, 65 * .690, .691);
    }
    // Compresses a block and returns its deepest gain reduction (dB, positive). l and r may be the same channel.
    // kl, kr: external detector signal. It goes through the same gain as the audio, so each ratio keeps its curve.
    double process(float* l, float* r, const float* kl, const float* kr, int n) {
        double deepest = 0;
        for (int i = 0; i < n; ++i) {
            const D2 x { l[i], r[i] }, y = tick(x, kl ? D2 { kl[i], kr[i] } : x);
            l[i] = (float) y[0];
            r[i] = (float) y[1];
            deepest = std::min(deepest, std::min(ch[0].g, ch[1].g));
        }
        return -deepest;
    }
    // Static gain reduction (dB, positive) for an input peak level
    double staticGr(double xDb) const {
        const double x = xDb + kRefThr - cm.thr;
        if (slope <= 0 || target(x).t >= 0) return 0;
        double lo = -120, hi = 0;
        for (int i = 0; i < 40; ++i) {
            const double m = (lo + hi) / 2;
            (target(x + m).t > m ? lo : hi) = m;
        }
        return -(lo + hi) / 2;
    }
    // Estimated THD (%) at the loudest instant since the last call: drives the 1 % and Redline lamps
    double takeThd() {
        const double q = now.b * std::exchange(drivePeak, 0.0);
        const double h2 = q * now.to / 2, h3 = q * q / 12 / (1 + q * q * .35);
        return 100 * std::sqrt(h2 * h2 + h3 * h3);
    }

private:
    struct Shape {                                           // bounded, unity slope at rest
        double b, o, to, n;
        Shape(double bb, double t) : b(bb), o(std::atanh(t)), to(t), n(1 / (bb * (1 - t * t))) {}
        D2 operator()(D2 u) const { return (vtanh(b * u + o) - to) * n; }
    };
    struct Ch { double g = 0, peak = 0, mem = 0, lag = 1; };
    struct Gain { D2 lin { 1, 1 }; };
    struct Aim { double t, s; };                             // reduction wanted, and how it grows with the level

    D2 tick(D2 x, D2 key) {
        const double gi = ginS(gin), ud = u0S(u0), hp = hpS(st.audioHp);
        const D2 lin = gainOf.lin, in = key * gi * lin;
        D2 v = st.detBand ? band(in) : in;
        if (st.detHp) v = det.hp(v);
        v = vabs(lp(sc(v)));
        if (cm.link) {
            step(ch[0], linToDb(vmax(v)));
            ch[1] = ch[0];
            gainOf.lin = both(dbToLin(ch[0].g));
        } else {
            for (int c = 0; c < 2; ++c) step(ch[c], linToDb(v[c]));
            gainOf.lin = vexp(D2 { ch[0].g, ch[1].g } * kDbToNep);
        }
        const D2 u = x * lin * ud;
        drivePeak = std::max(drivePeak, vmax(vabs(u)));
        D2 y = now(u);
        if (blend < 1) {
            blend = std::min(1.0, blend + 100 / sr);
            const D2 before = old(u);
            y = before + blend * (y - before);
        }
        y = dc.hp(y / ud);
        return hp > 0 ? y + hp * (hp2(hp1.hp(y)) - y) : y;
    }
    Aim target(double x) const {
        const double d = x - onset;
        if (d <= 0 || slope <= 0) return { 0, 0 };
        if (d < knee) return { -slope * d * d / (2 * knee), slope * d / knee };
        return { -slope * (d - knee / 2), slope };
    }
    void step(Ch& k, double level) {
        const auto [t, s] = target(level);
        // British: the first instant of an attack is held back, so the front gets through before it clamps down
        k.lag += t < k.g - 1 ? -aLag * k.lag : aLagR * (1 - k.lag);
        const double tau = t < k.g ? attack(k, t) : release(k);
        const double p = coefP(dt / tau);                    // implicit in the loop: p / (1 + p) of the way, less what the way itself gives back
        k.g += p * (t - k.g) / (1 + p + s * (1 + 2 * p));
        if (k.g < k.peak) k.peak = k.g;
        else if (k.g > -.01) k.peak = std::min(k.g, 0.0);
        const double want = std::clamp(-k.g / 12, 0.0, 1.0);
        k.mem += (want > k.mem ? aUp : aDown) * (want - k.mem);
    }
    double attack(Ch& k, double t) const {
        // A new attack starts a new release: without this, one loud hit made every later release count from its depth
        if (k.g > k.peak) k.peak += aPk * (k.g - k.peak);
        const double tau = tauA * std::clamp((1 + 10.0 / 12) / (1 + (k.g - t) / 12), .35, 2.0);
        return st.ratio == Brit ? tau * (1 + 12 * k.lag) : tau;
    }
    double release(const Ch& k) const {
        if (cv.rel == Std) return tauR;
        const double p = k.peak < -.05 ? std::clamp(1 - k.g / k.peak, 0.0, 1.0) : 1.0;   // share already recovered
        if (cv.rel == Log) return tauR * (.25 + 2.75 * p);
        const double slow = std::min(20.0, (.5 + 19.5 * k.mem) * optoKnob), fast = .06 * optoKnob;
        return fast + (slow - fast) * std::clamp((p - .3) / .4, 0.0, 1.0);   // half back quickly, the rest slowly
    }

    double sr = 192000, dt = 1 / 192000.;
    Common cm;
    Set st;
    Curve cv = curve(R6);
    Ch ch[2];
    Gain gainOf;
    BiquadT<D2> sc, lp, band, hp2;
    OnePoleT<D2> det, dc, hp1;
    Shape now { .0866, 0 }, old { .0866, 0 };
    Smooth ginS, u0S, hpS;
    double gin = 1, slope = 0, onset = 0, knee = 0, tauA = 0, tauR = 0, optoKnob = 1, u0 = 1, blend = 1;
    double aPk = 0, aUp = 0, aDown = 0, aLag = 0, aLagR = 0, drivePeak = 0;
};

} // namespace prensa
