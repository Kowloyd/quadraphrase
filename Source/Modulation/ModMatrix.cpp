#include "ModMatrix.h"
namespace qp {
float ModMatrix::shape(float x, int pol, int curve) noexcept {
    x = clampv(x, 0.0f, 1.0f);
    switch (curve) { case 1: x = x * x; break; case 2: x = std::sqrt(x); break; case 3: x = x * x * (3 - 2 * x); break; case 4: x = std::floor(x * 4) / 4; break; }
    return pol == 1 ? 1 - x : pol == 2 ? 2 * x - 1 : x;       // unipolar, inverted, bipolar
}
void ModMatrix::tick(const Project& pr, const std::array<ParamArray, kSeqs>& base, std::array<ParamArray, kSeqs>& eff, const ModSources& src, double dt) noexcept {
    std::array<float, kMods> val{};
    for (size_t i = 0; i < kMods; ++i) {
        const auto& c = pr.mods[i];
        if (!c.on || c.srcSeq >= kSeqs || c.dstSeq >= kSeqs || c.srcKind >= int(ModSrc::Count) || c.srcParam < 0 || c.srcParam >= P::Count) { state[i] = 0; continue; }
        float x = src[c.srcSeq][c.srcKind];
        if (ModSrc(c.srcKind) == ModSrc::Parameter) { const auto& d = kParams[size_t(c.srcParam)]; x = (eff[c.srcSeq][size_t(c.srcParam)] - d.lo) / (d.hi - d.lo); }
        x = shape(x, c.polarity, c.curve);
        if (c.slew > 0 && primed) state[i] += (x - state[i]) * float(1 - std::exp(-dt / double(c.slew))); else state[i] = x;
        val[i] = state[i];
    }
    primed = true;
    eff = base;
    std::array<float, kMods> sum{};
    for (size_t i = 0; i < kMods; ++i) {
        const auto& c = pr.mods[i];
        if (!c.on || c.dstSeq >= kSeqs || c.dstParam < 0 || c.dstParam >= P::Count || !(kParams[size_t(c.dstParam)].flags & M)) continue;
        // Accumulate in floating point first so several small amounts on a stepped parameter add up.
        size_t first = i; for (size_t j = 0; j < i; ++j) if (pr.mods[j].on && pr.mods[j].dstSeq == c.dstSeq && pr.mods[j].dstParam == c.dstParam) { first = j; break; }
        const auto& d = kParams[size_t(c.dstParam)];
        sum[first] += val[i] * c.amount * (d.hi - d.lo);
        eff[c.dstSeq][size_t(c.dstParam)] = sanitize(c.dstParam, base[c.dstSeq][size_t(c.dstParam)] + sum[first]);
    }
}
}
