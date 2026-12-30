// Prensa - two or four doubles at a time, and the exponentials the engines need. GPL-3.0-or-later.
//
// The left and right channels go through the same filters and curves, so they travel as the two lanes of a D2.
// exp, log and tanh are polynomials good to about 1e-14: far below the last bit of the 32-bit audio that comes out.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace prensa {

typedef double D2 __attribute__((vector_size(16)));
typedef double D4 __attribute__((vector_size(32)));
typedef int64_t I2 __attribute__((vector_size(16)));

inline D2 both(double v) { return D2 { v, v }; }
inline D2 vabs(D2 v) { return (D2) ((I2) v & INT64_MAX); }
inline double vmax(D2 v) { return v[0] > v[1] ? v[0] : v[1]; }
inline D2 vsqrt(D2 v) { return D2 { std::sqrt(v[0]), std::sqrt(v[1]) }; }

inline D2 vexp(D2 x) {
    constexpr double top = 700;
    x = x > top ? both(top) : x < -top ? both(-top) : x;
    // x = k ln 2 + r, with k found by adding 1.5 * 2^52: the integer lands in the low bits
    const D2 shifted = x * 1.4426950408889634 + 6755399441055744.0;
    const D2 k = shifted - 6755399441055744.0;
    const D2 r = (x - k * 0.693147180369123816490) - k * 1.90821492927058770002e-10;
    D2 p = both(1.0 / 39916800);
    p = p * r + 1.0 / 3628800;
    p = p * r + 1.0 / 362880;
    p = p * r + 1.0 / 40320;
    p = p * r + 1.0 / 5040;
    p = p * r + 1.0 / 720;
    p = p * r + 1.0 / 120;
    p = p * r + 1.0 / 24;
    p = p * r + 1.0 / 6;
    p = p * r + .5;
    p = p * r + 1.0;
    p = p * r + 1.0;
    return (D2) ((I2) p + ((I2) shifted << 52));
}

// For positive, normal numbers
inline D2 vlog(D2 x) {
    constexpr int64_t half = 0x3fe6a09e667f3bcd;             // sqrt(1/2): the mantissa ends up between it and sqrt(2)
    const I2 e = ((I2) x - half) >> 52;
    const D2 m = (D2) ((I2) x - (e << 52));
    const D2 s = (m - 1.0) / (m + 1.0), z = s * s;
    D2 p = both(2.0 / 17);
    p = p * z + 2.0 / 15;
    p = p * z + 2.0 / 13;
    p = p * z + 2.0 / 11;
    p = p * z + 2.0 / 9;
    p = p * z + 2.0 / 7;
    p = p * z + 2.0 / 5;
    p = p * z + 2.0 / 3;
    p = p * z + 2.0;
    return p * s + D2 { (double) e[0], (double) e[1] } * 0.693147180559945309417;
}

inline D2 vtanh(D2 x) { return 1.0 - 2.0 / (vexp(x + x) + 1.0); }

inline double fexp(double x) { return vexp(both(x))[0]; }
inline double flog(double x) { return vlog(both(x))[0]; }

} // namespace prensa
