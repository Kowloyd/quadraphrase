#pragma once
#include "GenTypes.h"
namespace qp::gen {
class CellularAutomata { // elementary automaton on a ring; each generation is `width` steps long
public:
    bool pulse(const GenCtx& c) noexcept {
        const int w = clampv(int(c.p[P::CaWidth]), 4, 64), rule = int(c.p[P::CaRule]); const float d = c.p[P::CaSeed];
        const uint64_t key = rng::mix(c.seed + uint64_t(w * 256 + rule)) ^ uint64_t(d * 1000);
        replay.to(key, c.local / w, [&] { row = 0; if (d <= 0) row = 1ull << (w / 2); else for (int i = 0; i < w; ++i) if (rng::uni(c.seed, i, rng::CA) < d) row |= 1ull << i; },
            [&](int) { uint64_t nx = 0; for (int i = 0; i < w; ++i) { const int l = int(row >> ((i + w - 1) % w)) & 1, m = int(row >> i) & 1, r = int(row >> ((i + 1) % w)) & 1; if ((rule >> (l * 4 + m * 2 + r)) & 1) nx |= 1ull << i; } row = nx; });
        return (row >> (c.local % w)) & 1;
    }
private: uint64_t row = 0; Replay replay;
};
}
