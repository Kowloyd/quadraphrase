#include "GenerativeEngine.h"
namespace qp {
static float eff(const ParamArray& p, int id) noexcept { return p[size_t(id)] + p[P::Chaos] * (1 - p[size_t(id)]) * 0.5f; }   // Chaos raises every random amount
static int64_t mutGen(const GenCtx& c) noexcept { return c.cycle / std::max(1, int(c.p[P::MuRate])); }
int GenerativeEngine::remapStep(const GenCtx& c, int idx) noexcept {
    if (c.p[P::RDir] + c.p[P::Chaos] > 0 && rng::uni(c.seed, c.g, rng::GenDir) < c.p[P::RDir] + c.p[P::Chaos] * 0.2f) idx = rng::range(c.seed, c.g + 77777, rng::GenDir, c.len);
    if (c.p[P::MuOn] > 0.5f && mutGen(c) > 0) { const int64_t k = mutGen(c) * 64 + idx; if (rng::uni(c.seed, k, rng::Mutate) < c.p[P::MuAmt] && rng::range(c.seed, k, rng::MutateKind, 4) == 0) idx = rng::range(c.seed, k + 5555, rng::MutateKind, c.len); }
    return idx;
}
void GenerativeEngine::apply(const GenCtx& c, StepOut& o, const Step& src) noexcept {
    const auto& p = c.p;
    auto on = [&](int id) { return p[size_t(id)] > 0.5f; };
    // --- triggers
    const bool any = on(P::EucOn) || on(P::CaOn) || on(P::StoOn);
    if (any) {
        bool t = false;
        if (on(P::EucOn)) t |= gen::Euclidean::pulse(c.g, int(p[P::EucPulses]), int(p[P::EucLen]), int(p[P::EucRot]));
        if (on(P::CaOn)) t |= ca.pulse(c);
        if (on(P::StoOn)) t |= gen::Stochastic::pulse(c);
        switch (int(p[P::Combine])) { case 0: o.trig = o.trig && t; break; case 1: o.trig = o.trig || t; break; case 2: o.trig = t; break; case 3: o.trig = o.trig != t; break; }
    }
    if (on(P::PsOn)) o.trig = o.trig && gen::ProbabilitySeq::pass(c);
    if (rng::uni(c.seed, c.g, rng::GenInsert) < p[P::RInsert]) o.trig = true;
    if (rng::uni(c.seed, c.g, rng::GenDelete) < p[P::RDelete]) o.trig = false;
    if (rng::uni(c.seed, c.g, rng::GenDensity) >= p[P::RDensity]) o.trig = false;
    static constexpr int grid[] = {1, 2, 3, 4, 8};
    if (c.g % grid[clampv(int(p[P::RhythmGrid]), 0, 4)] != 0) o.trig = false;
    // --- mutation of values
    int shift = 0;
    if (on(P::MuOn) && mutGen(c) > 0) { const int64_t k = mutGen(c) * 64 + c.stepIdx; if (rng::uni(c.seed, k, rng::Mutate) < p[P::MuAmt]) switch (rng::range(c.seed, k, rng::MutateKind, 4)) {
        case 1: shift += rng::range(c.seed, k + 1111, rng::MutateKind, 7) - 3; break;
        case 2: o.trig = !o.trig; break;
        case 3: for (int i = 0; i < o.n; ++i) o.v[size_t(i)].vel *= 0.6f + 0.8f * rng::uni(c.seed, k + 2222, rng::MutateKind); break; } }
    // Stateful generators always advance, so silence does not change what follows.
    if (on(P::BrOn)) shift += brown.offset(c);
    if (on(P::FrOn)) shift += gen::Fractal::offset(c);
    if (on(P::RwOn)) shift += walk.offset(c);
    const int pc = on(P::MkOn) ? markov.next(c) : -1;
    if (!o.trig) return;
    if (!o.n) { o.n = 1; o.v[0] = GenNote{src.v[0].pitch, float(src.v[0].vel), src.v[0].dur, src.v[0].gate}; }
    // --- pitch
    if (pc >= 0 && rng::uni(c.seed, c.g + 9999, rng::Markov) < p[P::MkAmt]) {
        const int k = o.v[0].key; int d = ((pc - k) % 12 + 12) % 12; if (d > 6) d -= 12;
        for (int i = 0; i < o.n; ++i) o.v[size_t(i)].key += d;
    }
    const float rp = eff(p, P::RPitch), rv = eff(p, P::RVel), rd = eff(p, P::RDur), rx = eff(p, P::RVoice);
    if (rp > 0) shift += iround(rng::bi(c.seed, c.g, rng::GenPitch) * rp * 12);
    if (shift) for (int i = 0; i < o.n; ++i) o.v[size_t(i)].key = scale::move(o.v[size_t(i)].key, shift, c.mask, c.root);
    if (rng::uni(c.seed, c.g, rng::GenReplace) < p[P::RReplace]) { const int lo = std::max(24, int(p[P::NoteLo])), hi = std::max(lo + 1, std::min(108, int(p[P::NoteHi]))); const int d = lo + rng::range(c.seed, c.g + 333, rng::GenReplace, hi - lo + 1) - o.v[0].key; for (int i = 0; i < o.n; ++i) o.v[size_t(i)].key += d; }
    // --- velocity, duration, timing, voices
    for (int i = 0; i < o.n; ++i) { auto& v = o.v[size_t(i)]; const int64_t k = c.g * 16 + i;
        v.vel *= 1 + rng::bi(c.seed, k, rng::GenVel) * rv * 0.8f; v.dur *= std::exp2(rng::bi(c.seed, k, rng::GenDur) * rd * 2); }
    o.timing += rng::bi(c.seed, c.g, rng::GenTime) * eff(p, P::RTime) * 0.4f;
    if (rx > 0 && o.n > 1) { int m = 0; for (int i = 0; i < o.n; ++i) if (rng::uni(c.seed, c.g * 16 + i, rng::GenVoice) >= rx * 0.8f) o.v[size_t(m++)] = o.v[size_t(i)]; o.n = std::max(1, m); }
}
void GenerativeEngine::constrain(const GenCtx& c, StepOut& o, bool scaleOk) noexcept {
    if (!o.trig || !o.n) return;
    const auto& p = c.p;
    const uint16_t m = scaleOk ? c.mask : uint16_t(0xFFF);
    int lo = int(p[P::NoteLo]), hi = int(p[P::NoteHi]); if (lo > hi) std::swap(lo, hi);
    o.n = std::min(o.n, int(p[P::GenPoly]));
    const int mi = int(p[P::MaxInt]);
    if (mi > 0 && lastKey >= 0) { int k = scale::quantize(o.v[0].key, m, c.root); while (k - lastKey > mi) k -= 12; while (lastKey - k > mi) k += 12; if (std::abs(k - lastKey) > mi) { k = lastKey + clampv(k - lastKey, -mi, mi); int q = k; while (!scale::has(q, m, c.root) && q != lastKey) q += q > lastKey ? -1 : 1; k = q; }
        const int d = k - o.v[0].key; for (int i = 0; i < o.n; ++i) o.v[size_t(i)].key += d; }
    static constexpr float dg[] = {0, 0.25f, 0.5f, 1, 2};
    const float g = dg[clampv(int(p[P::DurGrid]), 0, 4)];
    const float vl = std::min(p[P::VelLo], p[P::VelHi]), vh = std::max(p[P::VelLo], p[P::VelHi]), dl = std::min(p[P::DurLo], p[P::DurHi]), dh = std::max(p[P::DurLo], p[P::DurHi]);
    for (int i = 0; i < o.n; ++i) { auto& v = o.v[size_t(i)];
        v.key = scale::fit(scale::quantize(v.key, m, c.root), lo, hi, m, c.root);
        v.vel = clampv(v.vel, vl, vh);
        if (g > 0) v.dur = std::max(1.0f, std::round(v.dur / g)) * g;
        v.dur = clampv(v.dur, dl, dh); }
    lastKey = o.v[0].key;
}
}
