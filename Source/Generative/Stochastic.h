#pragma once
#include "GenTypes.h"
namespace qp::gen {
// Metric strength of a position in a 16-step frame: 1 on the downbeat, 0 on the weakest steps.
inline float strength(int64_t i) noexcept { const int k = int(((i % 16) + 16) % 16); return k == 0 ? 1.0f : k == 8 ? 0.75f : (k % 4 == 0) ? 0.5f : (k % 2 == 0) ? 0.25f : 0.0f; }
struct Stochastic { static bool pulse(const GenCtx& c) noexcept {
    const float d = c.p[P::StoDensity], t = c.p[P::StoTilt]; return rng::uni(c.seed, c.g, rng::Sto) < clampv(d * (1 - t) + d * t * (0.4f + 1.6f * strength(c.g)), 0.0f, 1.0f); } };
struct ProbabilitySeq { static bool pass(const GenCtx& c) noexcept {
    const float s = strength(c.g); return rng::uni(c.seed, c.g, rng::MetricProb) < c.p[P::PsLow] + (c.p[P::PsHigh] - c.p[P::PsLow]) * s; } };
}
