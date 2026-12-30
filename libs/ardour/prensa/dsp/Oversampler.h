// Prensa - linear phase half-band oversampler, 1x to 8x, whole-sample latency. GPL-3.0-or-later.
#pragma once
#include "Util.h"

namespace prensa {

typedef float F8 __attribute__((vector_size(32)));

// One 2x stage for one channel. Every other tap of a half-band filter is zero except the centre one, so half of the
// output is a plain delay and the other half a symmetric filter, worked out for eight samples at a time.
class HalfBand {
public:
    void design(int taps /* 4k+3 */, double beta, int most /* samples per call at the low rate */) {
        const int c = taps / 2;
        double sum = 0;
        h.clear();
        for (int i = 0; i < taps; i += 2) {
            const double m = i - c, w = bessel(beta * std::sqrt(1 - m * m / double(c * c))) / bessel(beta);
            h.push_back((float) (std::sin(kPi * m / 2) / (kPi * m) * w));
            sum += h.back();
        }
        for (auto& v : h) v = (float) (v * .5 / sum);
        n = (int) h.size();
        mid = c / 2;
        const size_t room = (size_t) (most + n + 8);
        for (auto* v : { &up_, &even, &odd }) v->assign(room, 0);
        fir.assign((size_t) most + 8, 0);
    }
    void reset() { for (auto* v : { &up_, &even, &odd }) std::fill(v->begin(), v->end(), 0.f); }

    void up(const float* x, float* y, int len) {
        std::copy(x, x + len, up_.data() + n - 1);
        filter(up_.data(), len);
        const float* late = up_.data() + n - 1 - mid;
        for (int i = 0; i < len; ++i) {
            y[2 * i] = 2 * fir[(size_t) i];
            y[2 * i + 1] = late[i];
        }
        keep(up_, len);
    }
    void down(const float* x, float* y, int len) {           // len output samples
        float *e = even.data() + n - 1, *o = odd.data() + n - 1;
        for (int i = 0; i < len; ++i) {
            e[i] = x[2 * i];
            o[i] = x[2 * i + 1];
        }
        filter(even.data(), len);
        const float* late = o - mid - 1;
        for (int i = 0; i < len; ++i) y[i] = fir[(size_t) i] + .5f * late[i];
        keep(even, len);
        keep(odd, len);
    }
    int centre() const { return n - 1; }                     // (taps - 1) / 2

private:
    static double bessel(double x) {
        double s = 1, t = 1;
        for (int i = 1; i < 40; ++i) {
            t *= x * x / (4.0 * i * i);
            s += t;
        }
        return s;
    }
    // fir[i] = sum of h[k] * s[i + k]. The last group may run past len: the buffers have room for it.
    void filter(const float* s, int len) {
        const int half = n / 2;
        for (int i = 0; i < len; i += 8) {
            F8 a {};
            for (int k = 0; k < half; ++k) a = a + h[(size_t) k] * (load(s + i + k) + load(s + i + n - 1 - k));
            std::memcpy(&fir[(size_t) i], &a, sizeof a);
        }
    }
    static F8 load(const float* p) { F8 v; std::memcpy(&v, p, sizeof v); return v; }
    void keep(std::vector<float>& v, int len) { std::memmove(v.data(), v.data() + len, (size_t) (n - 1) * sizeof(float)); }

    std::vector<float> h, up_, even, odd, fir;               // the last n - 1 samples come first in each history
    int n = 0, mid = 0;
};

class Oversampler {
public:
    void prepare(int log2, int maxBlock) {
        L = log2;
        for (int c = 0; c < 2; ++c) {
            s[c][0].design(143, 9.6, maxBlock);
            s[c][1].design(31, 9.0, maxBlock * 2);
            s[c][2].design(19, 9.0, maxBlock * 4);
            for (auto& t : tmp[c]) t.assign((size_t) maxBlock * 8, 0);
        }
        // Up and down cost (taps - 1) / 2 of each stage twice, seen at that stage's rate; pad to whole samples
        int os = 0;
        for (int i = 0; i < L; ++i) os += (2 * s[0][i].centre()) << (L - 1 - i);
        const int f = 1 << L;
        pad = (f - os % f) % f;
        lat = (os + pad) / f;
        for (auto& p : padBuf) p.assign((size_t) (maxBlock * 8 + pad), 0);
    }
    void reset() {                                           // no allocation
        for (auto& c : s) for (auto& stage : c) stage.reset();
        for (auto& p : padBuf) std::fill(p.begin(), p.end(), 0.f);
    }
    int latency() const { return lat; }
    int factor() const { return 1 << L; }

    float* up(int c, const float* x, int n) {
        if (L == 0) {
            std::copy(x, x + n, tmp[c][0].data());
            return tmp[c][0].data();
        }
        const float* in = x;
        for (int i = 0; i < L; ++i) {
            float* out = tmp[c][(size_t) i].data();
            s[c][i].up(in, out, n << i);
            in = out;
        }
        return tmp[c][(size_t) L - 1].data();
    }
    void down(int c, float* x, float* y, int n) {
        const float* in = x;
        if (pad) {
            auto* p = padBuf[c].data();
            const int N = n << L;
            std::copy(x, x + N, p + pad);
            s[c][L - 1].down(p, x, N / 2);
            std::copy(p + N, p + N + pad, p);
        } else if (L) s[c][L - 1].down(in, x, n << (L - 1));
        for (int i = L - 2; i >= 0; --i) s[c][i].down(x, x, n << i);
        std::copy(x, x + n, y);
    }

private:
    HalfBand s[2][3];
    std::vector<float> tmp[2][3], padBuf[2];
    int L = 0, pad = 0, lat = 0;
};

} // namespace prensa
