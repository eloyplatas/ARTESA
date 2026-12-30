// Prensa - the five modes taken from FCompressor (Clean, FET, Diode, Vari-Mu, Brickwall), behind a small interface that
// hides its headers from the rest of the plugin. GPL-3.0-or-later.
#pragma once
#include "Util.h"
#include <memory>

namespace prensa {

class FcEngine {
public:
    enum Kind { Clean, Fet, Diode, Brickwall, Mu };
    struct Set {
        int ratioIdx = 0;                                    // Clean uses ratio, the others the button
        double ratio = 4, knee = 6, attackMs = 10, releaseMs = 200;
        int relIdx = 1;
        bool autoRel = false;
        int det = 0;
        double lookMs = 2, holdMs = 0;
    };
    explicit FcEngine(Kind);
    ~FcEngine();
    static bool cpuOk();
    void prepare(double sr, int maxBlock, bool external = false);   // external: it starts with an external key
    void reset();
    void set(const Common&, const Set&);
    int latency() const;                                     // samples at the rate given to prepare
    // Compresses a block and returns its deepest gain reduction (dB, positive). kl, kr: external detector signal
    double process(float* l, float* r, const float* kl, const float* kr, int n);
    void staticGr(const float* xDb, float* gr, int n) const;

private:
    struct Impl;
    std::unique_ptr<Impl> p;
};

} // namespace prensa
