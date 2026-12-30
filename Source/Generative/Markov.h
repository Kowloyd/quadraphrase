#pragma once
#include "GenTypes.h"
namespace qp::gen {
class Markov { // first-order chain over pitch classes, learned from the pattern's own note order
public:
    void learn(const Pattern& pat, int len) noexcept {
        std::array<std::array<uint16_t, 12>, 12> m{}; int first = -1, prev = -1;
        for (int i = 0; i < len; ++i) { const auto& s = pat.steps[size_t(i)]; if (!s.active || !s.v[0].on) continue; const int pc = s.v[0].pitch % 12; if (prev >= 0) ++m[size_t(prev)][size_t(pc)]; else first = pc; prev = pc; }
        if (first >= 0) ++m[size_t(prev)][size_t(first)];
        if (m != w || first != start) { w = m; start = first; replay.invalidate(); }
    }
    int next(const GenCtx& c) noexcept {
        const float T = c.p[P::MkTemp];
        replay.to(c.seed ^ uint64_t(c.mask) ^ (uint64_t(T * 100) << 20), c.local, [&] { state = start >= 0 ? start : c.root; }, [&](int k) {
            std::array<float, 12> q{}; float tot = 0, learned = 0; for (auto x : w[size_t(state)]) learned += x;
            const float t = learned > 0 ? T : 1.0f;
            for (int j = 0; j < 12; ++j) { const int d = std::abs(j - state), dist = std::min(d, 12 - d);
                q[size_t(j)] = (learned > 0 ? (1 - t) * w[size_t(state)][size_t(j)] / learned : 0) + (scale::has(j, c.mask, c.root) ? t * (dist ? 1.0f / float(dist) : 0.15f) * 0.2f : 0); tot += q[size_t(j)]; }
            if (tot <= 0) return;
            float r = rng::uni(c.seed, k, rng::Markov) * tot; int j = 0; while (j < 11 && r >= q[size_t(j)]) r -= q[size_t(j++)];
            state = j; });
        return state;
    }
    float weight(int a, int b) const noexcept { return w[size_t(a)][size_t(b)]; }
private: std::array<std::array<uint16_t, 12>, 12> w{}; int start = -1, state = 0; Replay replay;
};
}
