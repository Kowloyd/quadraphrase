#pragma once
#include "GenTypes.h"
namespace qp::gen {
// All of these return an offset in scale degrees.
class Brownian { // continuous position, reflected at +-1
public: int offset(const GenCtx& c) noexcept {
        const float rate = c.p[P::BrRate];
        replay.to(c.seed, c.local, [&] { x = 0; }, [&](int k) { x += (rng::bi(c.seed, k, rng::Brown) + rng::bi(c.seed, k + 4096, rng::Brown)) * rate * 0.5f; if (x > 1) x = 2 - x; if (x < -1) x = -2 - x; });
        return iround(x * c.p[P::BrAmt]); }
private: float x = 0; Replay replay; };
class RandomWalk { // integer steps inside a fixed range
public: int offset(const GenCtx& c) noexcept {
        const int st = int(c.p[P::RwStep]), r = int(c.p[P::RwRange]);
        replay.to(c.seed, c.local, [&] { x = 0; }, [&](int k) { int d = 1 + rng::range(c.seed, k, rng::Walk, st); if (rng::uni(c.seed, k + 4096, rng::Walk) < 0.5f) d = -d; if (std::abs(x + d) > r) d = -d; x = clampv(x + d, -r, r); });
        return clampv(x, -r, r); }
private: int x = 0; Replay replay; };
struct Fractal { // sum of noises that change every 1, 2, 4 ... steps: self-similar contour (Voss)
    static int offset(const GenCtx& c) noexcept { const int n = int(c.p[P::FrOct]); float s = 0; for (int d = 0; d < n; ++d) s += rng::bi(c.seed + uint64_t(d) * 7919, c.g >> d, rng::Fractal); return iround(s / std::sqrt(float(n)) * c.p[P::FrAmt]); } };
}
