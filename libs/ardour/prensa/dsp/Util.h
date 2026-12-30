// Prensa - shared DSP helpers. GPL-3.0-or-later.
#pragma once
#include "Simd.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace prensa {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDbToNep = 0.11512925464970228;            // ln(10) / 20

inline double dbToLin(double d) { return fexp(d * kDbToNep); }
inline double linToDb(double v) { return flog(std::max(v, 1e-9)) / kDbToNep; }

// 1 - exp(-x), within 1e-4 for the range the ballistics use, exact enough beyond
// as p / (1 + p), so that whoever divides anyway can do it once
inline double coefP(double x) { return x * (1.0 + x * (0.5 + x * (1.0 / 6 + x * (1.0 / 24)))); }
inline double coef(double sr, double tau) { return tau <= 0 ? 1.0 : 1.0 - std::exp(-1.0 / (tau * sr)); }

// Denormals are off while the plugin runs (ScopedNoDenormals), so the filters need not look for them.

// Two one-poles in a row: a control that jumps starts and lands without a corner in the sound. Lands exactly.
struct Smooth {
    double a = 1, x = 0, y = 0;
    void time(double sr, double tau) { a = coef(sr, tau); }
    void snap(double v) { x = y = v; }
    bool at(double t) const { return y == t && x == t; }
    double operator()(double t) {
        if (at(t)) return y;
        x += a * (t - x);
        y += a * (x - y);
        if (std::abs(t - x) + std::abs(t - y) < 1e-7 * std::max(1e-3, std::abs(t))) x = y = t;
        return y;
    }
};

// The filters work on a double, or on a D2 or D4: one filter per lane, all with the same settings.
template <class V> struct OnePoleT {                         // low-pass, with its complement
    double a = 1;
    V z {};
    void hz(double f, double sr) { a = 1.0 - std::exp(-2.0 * kPi * f / sr); }
    V lp(V x) { z = z + a * (x - z); return z; }
    V hp(V x) { return x - lp(x); }
    void reset() { z = V {}; }
};

template <class V> struct BiquadT {                          // double precision: safe at 10 Hz and 384 kHz
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    V z1 {}, z2 {};
    bool on = false;

    void reset() { z1 = z2 = V {}; }
    void highpass(double sr, double f, double q) {
        on = f >= 1.0;
        if (!on) return;
        const Corner k(sr, f, q);
        b0 = b2 = (1 + k.c) / 2 / k.a0;
        b1 = -(1 + k.c) / k.a0;
        poles(k);
    }
    void lowpass(double sr, double f, double q) {            // off from 20 kHz up
        on = f > 0 && f < 19999 && f < sr * .49;
        if (!on) { reset(); return; }
        const Corner k(sr, f, q);
        b0 = b2 = (1 - k.c) / 2 / k.a0;
        b1 = (1 - k.c) / k.a0;
        poles(k);
    }
    void peaking(double sr, double f, double q, double db) {
        on = true;
        const double A = std::pow(10.0, db / 40);
        const Corner k(sr, f, q, A);
        b0 = (1 + k.al * A) / k.a0;
        b1 = a1 = -2 * k.c / k.a0;
        b2 = (1 - k.al * A) / k.a0;
        a2 = (1 - k.al / A) / k.a0;
    }
    V operator()(V x) {
        if (!on) return x;
        const V y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

private:
    struct Corner {
        double c, al, a0;
        Corner(double sr, double f, double q, double A = 1) {
            const double w = 2 * kPi * std::min(f / sr, .49);
            c = std::cos(w);
            al = std::sin(w) / (2 * q);
            a0 = 1 + al / A;
        }
    };
    void poles(const Corner& k) { a1 = -2 * k.c / k.a0; a2 = (1 - k.al) / k.a0; }
};

template <class V> struct ShelfT {                           // first-order shelf
    OnePoleT<V> p;
    double g = 1;
    bool low = true;
    void set(double f, double db, bool isLow, double sr) { p.hz(f, sr); g = dbToLin(db); low = isLow; }
    V operator()(V x) {
        const V l = p.lp(x), h = x - l;
        return low ? g * l + h : l + g * h;
    }
    double gainAt(double f, double sr) const {
        const double w = 2 * kPi * f / sr, re = 1 - (1 - p.a) * std::cos(w), im = (1 - p.a) * std::sin(w);
        const double l = p.a / std::sqrt(re * re + im * im), h = std::sqrt(std::max(0.0, 1 - l * l));
        return low ? std::hypot(g * l, h) : std::hypot(l, g * h);
    }
    void reset() { p.reset(); }
};

using OnePole = OnePoleT<double>;
using Biquad = BiquadT<double>;
using Shelf = ShelfT<double>;

// What every engine of our own is told
struct Common {
    double thr = -18, drive = 0, schpf = 0;                  // a filter at 0 is off
    bool link = true;
    double sclpf = 0;
};

} // namespace prensa
