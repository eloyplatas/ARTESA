// Prensa - electro-optical compressor: T4 cell with trap memory in a feedback loop. GPL-3.0-or-later.
// Cell physics: Noob CompressorLab / noob-electrical-components (MIT/Apache-2.0, see NOTICE).
// Retuned here: slower rise (attack near the published 10 ms) and a gentler cell curve (THD nearer the unit's sheet).
#pragma once
#include "Util.h"

namespace prensa {

class OptoT4 {
public:
    struct Set { bool limit = false; double emphasis = 0; int cell = 1; };

    void prepare(double s) {
        sr = s;
        reset();
    }
    void reset() {                                           // state and coefficients
        for (auto& c : ch) c = Ch {};
        gain = both(1);
        hp.reset(); dc.reset(); sc.reset(); lp.reset(); r37.reset(); t1.reset(); t2.reset();
        set(Common(cm), Set(st));
        drS.snap(dr);
    }
    void set(const Common& c, const Set& s) {
        static const double speed[] = { .7, 1, 1.6 };
        cm = c;
        st = s;
        const double q = speed[s.cell];
        tf = kTauF * q; tr = .06 * q; tt = .5 * q; cap = 1 / .3 / q;
        iTf = 1 / tf; iTr = 1 / tr; dt = 1 / sr;
        au = coef(sr, kTauU);
        beta = s.limit ? .09 : 0;
        dr = dbToLin(c.drive);
        drS.time(sr, .005);
        hp.hz(12, sr);
        dc.hz(3, sr);
        sc.highpass(sr, c.schpf, .7071);
        lp.lowpass(sr, c.sclpf, .7071);
        r37.set(1000, -10 * s.emphasis, true, sr);
        t1.set(300, -4, true, sr);
        t2.set(3000, 3, false, sr);
        shape1k = t1.gainAt(1000, sr) * t2.gainAt(1000, sr);
        // Gain that lights the panel for 1 dB of reduction with a sine at the threshold
        static const double n = rest(1);                     // darkness of the cell there
        static const double uOn = std::pow(5 / -std::log(std::pow(n / kGen, 1 / .7)), 2);
        pr = uOn / (2 / kPi * dbToLin(c.thr) * att(n) * shape1k);
        sat = 10 * uOn * kPi / 2;
    }
    // Compresses a block and returns its deepest gain reduction (dB, positive). l and r may be the same channel.
    double process(float* l, float* r, const float* kl, const float* kr, int n) {
        const double t = std::tanh(.05), unity = .3 * (1 - t * t);
        double least = 1;
        for (int i = 0; i < n; ++i) {
            const double dv = drS(dr);
            const D2 x = hp.hp(D2 { l[i], r[i] });
            D2 w = x * gain;
            const D2 q = w * (dv / kV0), q2 = q * q;
            w = w * (1 - .6 * (1 - gain) * q2 / (1 + q2));
            const D2 tap = kl ? ((1 - beta) * gain + beta) * D2 { kl[i], kr[i] } : (1 - beta) * w + beta * x;
            const D2 v = vabs(t2(t1(r37(sat * vtanh(lp(sc(tap)) * (pr / sat))))));
            const D2 y = dc.hp((vtanh(.3 * dv * w + .05) - t) / (unity * dv));
            l[i] = (float) y[0];
            r[i] = (float) y[1];
            if (cm.link) {
                cell(ch[0], .5 * (v[0] + v[1]));             // the unit's stereo link sums both sidechains
                ch[1] = ch[0];
            } else for (int c = 0; c < 2; ++c) cell(ch[c], v[c]);
            gain = D2 { ch[0].a, ch[1].a };
            least = std::min(least, std::min(ch[0].a, ch[1].a));
        }
        return -linToDb(least);
    }
    double staticGr(double xDb) const {
        const double amp = dbToLin(xDb), e = r37.gainAt(1000, sr);
        double n = 0;
        for (int i = 0; i < 80; ++i) {
            const double tap = ((1 - beta) * att(n) + beta) * amp, s = sat * std::tanh(tap * pr / sat);
            n = .5 * n + .5 * light(2 / kPi * s * shape1k * e).made;
        }
        return grOf(n);
    }

private:
    static constexpr double kGen = 7, kLa = .05, kTauF = .065, kTauU = .001, kV0 = .85;
    struct Ch { double u = 0, nf = 0, nt = 0, a = 1; };
    struct Light { double l, made; };                        // the panel's light, and the carriers it makes

    // The cell, of 2 Mohm in the dark and 500 ohm lit, with 100k across it and 70.7k before it; 1 in the dark
    static constexpr double under(double siemens) { return 1e5 + 70.7e3 * (1 + 1e5 * siemens); }
    static double att(double n) { return under(1 / 2e6) / under(std::clamp(1 / 2e6 + (1 / 500.0 - 1 / 2e6) * n, 1 / 2e6, 1 / 500.0)); }
    static double grOf(double n) { return -linToDb(att(n)); }
    static double rest(double db) {
        double lo = 0, hi = 1;
        for (int i = 0; i < 50; ++i) {
            const double m = (lo + hi) / 2;
            (grOf(m) < db ? lo : hi) = m;
        }
        return (lo + hi) / 2;
    }
    static Light light(double u) {
        if (u <= 1e-6) return { 0, 0 };
        const double q = -5 / std::sqrt(u);
        const D2 e = vexp(D2 { q, .7 * q });                 // l = exp(q), made = 7 l^0.7
        return { e[0], kGen * e[1] };
    }
    void cell(Ch& k, double v) {
        k.u += au * (v - k.u);
        const Light p = light(k.u);
        const double rate = p.made > k.nf ? (1 + p.l * (1 / kLa)) * iTf : iTr;
        const double caught = cap * k.nf * (1 - k.nt), freed = k.nt / (tt * (1 + 12 * k.nt));
        k.nf = std::clamp(k.nf + dt * ((p.made - k.nf) * rate - caught + freed), 0.0, 1.0);
        k.nt = std::clamp(k.nt + dt * (caught - freed), 0.0, 1.0);
        k.a = att(k.nf);
    }

    double sr = 192000, tf = 0, tr = 0, tt = 0, cap = 0, au = 0, beta = 0, dr = 1, pr = 1, sat = 1, shape1k = 1, iTf = 1, iTr = 1, dt = 0;
    Common cm;
    Set st;
    Ch ch[2];
    D2 gain { 1, 1 };
    OnePoleT<D2> hp, dc;
    BiquadT<D2> sc, lp;
    ShelfT<D2> r37, t1, t2;
    Smooth drS;
};

} // namespace prensa
