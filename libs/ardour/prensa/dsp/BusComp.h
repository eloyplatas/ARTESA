// Prensa - console bus compressor: feedback through the sidechain VCA, diode and RC timing. GPL-3.0-or-later.
// Circuit values and method: Noob CompressorLab's 4000 G (MIT/Apache-2.0, see NOTICE), rewritten in C++.
#pragma once
#include "Util.h"

namespace prensa {

class BusComp {
public:
    struct Set { int ratio = 1, attack = 2, release = 4; };
    double rush = 1;                                         // while nobody hears it yet, the slow capacitor of AUTO fills this much faster

    void prepare(double s) {
        sr = s;
        dt = 1 / s;
        reset();
    }
    void reset() {                                           // state and coefficients
        for (auto& c : ch) c = Ch {};
        lin = both(1);
        sc.reset(); lp.reset(); dc.reset();
        set(Common(cm), Set(st));
        drS.snap(dr);
    }
    void set(const Common& c, const Set& s) {
        static const double R[] = { 2, 4, 10 }, G[] = { 50, 16.9, 10.6 };
        static const double A[] = { 820, 2.7e3, 8.2e3, 27e3, 82e3, 270e3 }, L[] = { 180e3, 270e3, 560e3, 1.2e6 };
        cm = c;
        st = s;
        autoRel = s.release >= 4;
        const double kNew = kDbToNep * .6 / (R[s.ratio] - 1);
        for (auto& q : ch) {                                 // same reduction before and after
            q.v1 *= kNew / k;
            q.v2 *= kNew / k;
            if (!autoRel) { q.v1 += q.v2; q.v2 = 0; }
        }
        k = kNew;
        det = G[s.ratio] * .14134 * dbToLin(-(c.thr + 12));  // at 4:1 the diode opens at the dial's reading
        ra = A[s.attack];
        rr = autoRel ? 0 : L[s.release];
        ga = 1 / ra;
        gr = autoRel ? 0 : 1 / rr;
        ik = 1 / k;
        dr = dbToLin(c.drive);
        drS.time(sr, .005);
        sc.highpass(sr, c.schpf, .7071);
        lp.lowpass(sr, c.sclpf, .7071);
        dc.hz(2, sr);
    }
    // Compresses a block and returns its deepest gain reduction (dB, positive). l and r may be the same channel.
    double process(float* l, float* r, const float* kl, const float* kr, int n) {
        double deepest = 0;
        for (int i = 0; i < n; ++i) {
            const D2 x { l[i], r[i] }, v = vabs(lp(sc((kl ? D2 { kl[i], kr[i] } : x) * lin)));
            if (cm.link) {
                step(ch[0], det * vmax(v));
                ch[1] = ch[0];
                lin = both(dbToLin(-ch[0].g));
            } else {
                for (int c = 0; c < 2; ++c) step(ch[c], det * v[c]);
                lin = vexp(D2 { ch[0].g, ch[1].g } * -kDbToNep);
            }
            deepest = std::max(deepest, std::max(ch[0].g, ch[1].g));
            const D2 even = kEven * drS(dr) * x * x;         // even residue of the Blackmer cell
            const D2 y = (x + dc.hp(even)) * lin;
            l[i] = (float) y[0];
            r[i] = (float) y[1];
        }
        return deepest;
    }
    double staticGr(double xDb) const {
        const double a = det * dbToLin(xDb), rs = autoRel ? 841e3 : rr;
        auto h = [&](double g) { return diode(a * dbToLin(-g) - k * g - .6).i / ra - k * g / rs; };
        if (h(kRange) > 0) return kRange;
        double lo = 0, hi = kRange;
        for (int i = 0; i < 40; ++i) {
            const double m = (lo + hi) / 2;
            (h(m) > 0 ? lo : hi) = m;
        }
        return (lo + hi) / 2;
    }

private:
    static constexpr double kRange = 60, kEven = 2 * .00005 / (1.41421356 / 13.794) * 2;   // .05 % second harmonic at -6 dBFS
    struct Ch { double v1 = 0, v2 = 0, g = 0; };
    struct Diode { double i, s; };                           // current through 1 ohm, and its slope
    static Diode diode(double u) {
        const double t = u * (1 / .045);
        if (t > 20) return { u, 1 };
        if (t < -20) return { 0, 0 };
        const double e = fexp(t);
        return { .045 * flog(1 + e), e / (1 + e) };
    }
    // r: conductance to ground; c: the step over the capacity. The exact way towards the balance of this instant
    void charge(double& v, const Diode& d, double r, double c) const {
        const double in = d.s * ga, g = in + r, eq = (d.i * ga + in * v) / g;
        v = eq + (v - eq) / (1 + coefP(c * g));
    }
    void step(Ch& c, double d) {
        const Diode q = diode(d - c.v1 - c.v2 - .6);
        if (autoRel) {
            charge(c.v1, q, 1 / 91e3, dt * (1 / .47e-6));
            charge(c.v2, q, 1 / 750e3, dt * (1 / 6.8e-6) * rush);
        } else charge(c.v1, q, gr, dt * (1 / .47e-6));
        const double most = kRange * k, sum = c.v1 + c.v2;
        if (sum > most) {                                    // the capacitors do not charge past the limit
            c.v1 *= most / sum;
            c.v2 *= most / sum;
        }
        c.g = std::max(0.0, (c.v1 + c.v2) * ik);
    }

    double sr = 192000, dt = 0, k = 1, det = 1, ra = 1, rr = 1, dr = 1, ga = 1, gr = 1, ik = 1;
    bool autoRel = true;
    Common cm;
    Set st;
    Ch ch[2];
    D2 lin { 1, 1 };
    BiquadT<D2> sc, lp;
    OnePoleT<D2> dc;
    Smooth drS;
};

} // namespace prensa
