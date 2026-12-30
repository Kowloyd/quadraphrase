#include "PatternOps.h"
#include "../Microtonal/Scale.h"
#include "../Utilities/Rng.h"
namespace qp::ops {
void clear(Pattern& p) { for (auto& s : p.steps) s = Step{}; }
static int len(const Pattern& p) { return clampv<int>(p.length, kMinSteps, kSteps); }
void randomize(Pattern& p, uint64_t seed, float density, const Project& pr, const ParamArray& a) {
    const auto m = scale::mask(int(a[P::Scale]), pr.userScale); const int root = int(a[P::Root]);
    const int lo = std::max(36, int(a[P::NoteLo])), hi = std::min(84, int(a[P::NoteHi]));
    for (int i = 0; i < len(p); ++i) {
        Step s; s.active = rng::uni(seed, i, 101) < density;
        auto& v = s.v[0];
        v.pitch = uint8_t(scale::fit(48 + rng::range(seed, i, 102, 25), lo <= hi ? lo : int(a[P::NoteLo]), lo <= hi ? hi : int(a[P::NoteHi]), m, root));
        v.vel = uint8_t(70 + rng::range(seed, i, 103, 50));
        v.gate = 0.3f + 0.6f * rng::uni(seed, i, 104);
        s.accent = rng::uni(seed, i, 105) < 0.15f;
        if (rng::uni(seed, i, 106) < 0.1f) s.ratchet = uint8_t(2 + rng::range(seed, i, 107, 3));
        p.steps[size_t(i)] = s;
    }
}
void mutate(Pattern& p, uint64_t seed, float amount, const Project& pr, const ParamArray& a) {
    const auto m = scale::mask(int(a[P::Scale]), pr.userScale); const int root = int(a[P::Root]);
    for (int i = 0; i < len(p); ++i) {
        if (rng::uni(seed, i, 111) >= amount) continue;
        auto& s = p.steps[size_t(i)];
        switch (rng::range(seed, i, 112, 5)) {
            case 0: s.active = !s.active; break;
            case 1: for (auto& v : s.v) if (v.on) v.pitch = uint8_t(scale::fit(scale::move(v.pitch, rng::range(seed, i, 113, 7) - 3, m, root), int(a[P::NoteLo]), int(a[P::NoteHi]), m, root)); break;
            case 2: for (auto& v : s.v) if (v.on) v.vel = uint8_t(clampv(v.vel + rng::range(seed, i, 114, 61) - 30, 1, 127)); break;
            case 3: s.ratchet = uint8_t(1 + rng::range(seed, i, 115, 4)); break;
            case 4: std::swap(s, p.steps[size_t(rng::range(seed, i, 116, len(p)))]); break;
        }
    }
}
void rotate(Pattern& p, int n) {
    const int l = len(p); n = ((n % l) + l) % l;
    std::rotate(p.steps.begin(), p.steps.begin() + (l - n), p.steps.begin() + l);
}
}
