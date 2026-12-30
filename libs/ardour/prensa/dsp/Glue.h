// Prensa - slow and gentle compressor for buses. GPL-3.0-or-later.
//
// The idea comes from Airwindows' ButterComp2 (Chris Johnson, MIT, see NOTICE): the positive and negative halves of the
// wave are compressed apart and blended by the wave itself. An even wave gets a plain gain; a lopsided one (a bass, a
// kick, a voice) is pulled towards even. The code and the law are other: there is a threshold and a ratio, the times
// do not depend on the sample rate, and nothing is left to alternate samples.
#pragma once
#include "Util.h"

namespace prensa {

class Glue {
public:
    struct Set { double ratio = 2, speedMs = 150; };
    double rush = 1;                                         // while nobody hears it yet, it settles this much faster

    void prepare(double s) {
        sr = s;
        reset();
    }
    void reset() {                                           // state and coefficients
        for (auto* v : { &rise, &fall }) *v = Half {};
        sc.reset(); lp.reset();
        set(Common(cm), Set(st));
        slopeS.snap(slope); scaleS.snap(scale);
    }
    void set(const Common& c, const Set& s) {
        cm = c;
        st = s;
        slope = .5 * (1 - 1 / s.ratio);
        scale = dbToLin(-2 * c.thr);                         // on power
        slopeS.time(sr, .01); scaleS.time(sr, .01);
        aLevel = coef(sr, s.speedMs * .2e-3);
        aDown = coef(sr, s.speedMs * .5e-3);
        aUp = coef(sr, s.speedMs * 2e-3);
        sc.highpass(sr, c.schpf, .7071);
        lp.lowpass(sr, c.sclpf, .7071);
    }
    // Compresses a block and returns its deepest gain reduction (dB, positive). l and r may be the same channel.
    double process(float* l, float* r, const float* kl, const float* kr, int n) {
        double deepest = 0;
        quick = std::min(rush, .2 / aLevel);
        for (int i = 0; i < n; ++i) {
            const D2 x { l[i], r[i] }, v = lp(sc(kl ? D2 { kl[i], kr[i] } : x)), p = v * v * 4;
            const double k = scaleS(scale), e = slopeS(slope);
            const D2 gRise = half(rise, v > 0 ? p : both(0), k, e), gFall = half(fall, v > 0 ? both(0) : p, k, e);
            // Which half rules is told by the wave against its own size, so it turns over without a corner
            const D2 xx = x * x, share = .5 + .5 * x / vsqrt(xx + .5 * (rise.p + fall.p) + 1e-12);
            const D2 g = gFall + share * (gRise - gFall), y = x * g;
            l[i] = (float) y[0];
            r[i] = (float) y[1];
            const D2 mean = .5 * (rise.nep + fall.nep);
            deepest = std::max(deepest, vmax(mean));
        }
        return deepest / kDbToNep;
    }
    double staticGr(double xDb) const { return slope * std::log1p(dbToLin(2 * xDb) * scale) / kDbToNep; }

private:
    struct Half { D2 p {}, nep {}; };                        // its power, and its reduction in nepers
    D2 half(Half& h, D2 power, double k, double e) const {
        h.p = h.p + quick * aLevel * (power - h.p);
        D2 level = h.p;
        if (cm.link) level = both(vmax(level));
        const D2 want = e * vlog(1.0 + k * level), d = want - h.nep;
        // Between the two speeds there is a slope, not a switch, so a steady note is not chopped
        const D2 way = d * 8.0, turn = way > .5 ? both(1) : way < -.5 ? both(0) : way + .5;
        h.nep = h.nep + quick * (aUp + turn * (aDown - aUp)) * d;
        return vexp(-h.nep);
    }

    double sr = 192000, slope = .25, scale = 1, aLevel = 1, aDown = 0, aUp = 0, quick = 1;
    Common cm;
    Set st;
    Half rise, fall;
    BiquadT<D2> sc, lp;
    Smooth slopeS, scaleS;
};

} // namespace prensa
