#include "Engine.h"
#include "../Microtonal/Tuning.h"
#include "../Morph/Morph.h"
namespace qp {
static constexpr double kEps = 1e-6;
static constexpr double kFire = 1e-4;            // samples: absorbs rounding at block boundaries
static constexpr double kTie = 1e-5;             // samples: closer than this is simultaneous
static constexpr double kMinNote = 0.002;        // seconds

Engine::Engine() : fallback(std::make_unique<Project>()) {
    pr = fallback.get();
    for (int s = 0; s < kSeqs; ++s) { seqs[size_t(s)].voices.setIdBase(uint32_t(s + 1)); seqs[size_t(s)].lastOut.fill(-1); base[size_t(s)] = eff[size_t(s)] = pr->seq[size_t(s)].params; }
}
void Engine::prepare(double r) noexcept { sr = r > 0 ? r : 48000; for (auto& q : seqs) { q.q.clear(); q.running = false; q.nextStep = 0; } running = false; clockOn = false; }
void Engine::setOffline(const std::array<double, kSeqs>& st, int mask, uint32_t ev) noexcept { offline = true; offlineStart = st; audible = mask; evolve.store(ev); for (int s = 0; s < kSeqs; ++s) seqs[size_t(s)].voices.muted = !((mask >> s) & 1); }
void Engine::feedArp(int s, int key, int vel) noexcept { auto p = eff[size_t(s)]; p[P::ArpLatch] = 0; seqs[size_t(s)].arp.noteOn(p, key, vel, Arpeggiator::External, 0); }

// ------------------------------------------------------------------ parameters
ParamArray Engine::paramsFor(int s, int pattern) const noexcept {
    const auto& q = pr->seq[size_t(s)];
    ParamArray p = live && int32_t(liveEpoch - epoch) >= 0 ? (*live)[size_t(s)] : q.params;
    const auto& pat = q.patterns[size_t(clampv(pattern, 0, kPatterns - 1))];
    if (pat.locked) for (size_t i = 0; i < P::Count; ++i) if (kParams[i].flags & L) p[i] = pat.params[i];
    return p;
}
void Engine::refreshBase(int s) noexcept {
    auto& b = base[size_t(s)]; auto& e = eff[size_t(s)];
    const ParamArray nb = paramsFor(s, seqs[size_t(s)].pattern);
    for (size_t i = 0; i < P::Count; ++i) if (nb[i] != b[i]) { if (e[i] == b[i]) e[i] = nb[i]; b[i] = nb[i]; }   // modulated values are renewed at the next control tick
    for (size_t i = 0; i < P::Count; ++i) if (!(kParams[i].flags & M)) e[i] = b[i];
}
uint64_t Engine::seedOf(int s) const noexcept {
    const auto& p = eff[size_t(s)];
    const uint64_t e = p[P::Evolve] > 0.5f ? evolve.load(std::memory_order_relaxed) : 0;
    return rng::mix(uint64_t(p[P::Seed]) * 4 + uint64_t(s) + (e << 20));
}
// ------------------------------------------------------------------ pattern structure
int Engine::patternLength(int s, int pat, const ParamArray& p) const noexcept {
    if (int(p[P::LenOverride]) > 0) return clampv(int(p[P::LenOverride]), kMinSteps, kSteps);
    const auto& ps = pr->seq[size_t(s)].patterns;
    auto l = [&](int i) { return clampv<int>(ps[size_t(clampv(i, 0, kPatterns - 1))].length, kMinSteps, kSteps); };
    if (p[P::MorphOn] > 0.5f) { const float a = morphAmount(s, seqs[size_t(s)].nextStep); return iround(l(int(p[P::MorphSrc]) - 1) * double(1 - a) + l(int(p[P::MorphTgt]) - 1) * double(a)); }
    return l(pat);
}
float Engine::morphAmount(int s, double t) const noexcept {
    const auto& p = eff[size_t(s)];
    const double bar = barLen(s), sweep = double(p[P::MorphSpeed]);
    double a = double(p[P::MorphAmt]);
    auto tri = [](double x) { x = std::fmod(std::max(0.0, x), 2.0); return x < 1 ? x : 2 - x; };
    switch (MorphMode(int(p[P::MorphMode]))) {
        case MorphMode::Manual: break;
        case MorphMode::Continuous: a = tri(t / (bar * sweep)); break;
        case MorphMode::Quantized: a = tri(std::floor(t / bar + kEps) / sweep); break;
        case MorphMode::Random: a = double(rng::uni(seedOf(s), int64_t(std::floor(t / (bar * sweep) + kEps)), rng::MorphAmt)); break;
    }
    return morph::curve(float(clampv(a, 0.0, 1.0)), p[P::MorphCurve]);
}
Step Engine::resolve(int s, int i, double t) const noexcept {
    const auto& p = eff[size_t(s)]; const auto& q = seqs[size_t(s)];
    auto one = [&](const Project& pj, int pat) -> Step {
        const auto& ps = pj.seq[size_t(s)].patterns;
        auto wrap = [&](const Pattern& a) -> const Step& { return a.steps[size_t(i % clampv<int>(a.length, kMinSteps, kSteps))]; };
        if (int(p[P::LenOverride]) > 0) { if (p[P::MorphOn] <= 0.5f) return ps[size_t(pat)].steps[size_t(clampv(i, 0, kSteps - 1))]; }
        if (p[P::MorphOn] > 0.5f) {
            const float flip = MorphMode(int(p[P::MorphMode])) == MorphMode::Random ? 0.05f + 0.9f * rng::uni(seedOf(s), i, rng::MorphRnd) : 0.5f;
            return morph::blend(wrap(ps[size_t(int(p[P::MorphSrc]) - 1)]), wrap(ps[size_t(int(p[P::MorphTgt]) - 1)]), morphAmount(s, t), flip);
        }
        return wrap(ps[size_t(pat)]);
    };
    const Step a = one(*pr, q.pattern);
    if (scene && scene->mode == SceneSwitch::Morph && sceneMorph > 0) return morph::blend(a, one(scene->project, clampv(int(scene->project.seq[size_t(s)].params[P::Pattern]) - 1, 0, kPatterns - 1)), sceneMorph);
    return a;
}
void Engine::build(int s) noexcept {
    auto& q = seqs[size_t(s)]; const auto& p = eff[size_t(s)];
    q.builtLen = patternLength(s, q.pattern, p);
    const DirConfig dc{Direction(int(p[P::Dir])), PingEnds(int(p[P::PingEnd])), int(p[P::RotAmt]), seedOf(s)};
    const bool blendOn = p[P::MorphOn] > 0.5f || (scene && scene->mode == SceneSwitch::Morph && sceneMorph > 0);
    buildOrder(q.order, q.builtLen, dc, q.cycle, [&](int i) {
        if (!blendOn) { const auto& st = patternAt(s).steps[size_t(i)]; return std::pair{st.skip != 0, int(st.repeat)}; }
        const Step st = resolve(s, i, q.nextStep); return std::pair{st.skip != 0, int(st.repeat)}; });
    if (p[P::MkOn] > 0.5f) q.gen.learn(patternAt(s), q.builtLen);
    q.orderDirty = 0;
}
bool Engine::passes(Condition c, int64_t cycle, int inPhrase, int phrase, bool fill, float prob, uint64_t seed) const noexcept {
    switch (c) {
        case Condition::Every2: return cycle % 2 == 1; case Condition::Every3: return cycle % 3 == 2; case Condition::Every4: return cycle % 4 == 3;
        case Condition::First: return inPhrase == 0; case Condition::Last: return inPhrase == phrase - 1;
        case Condition::Fill: return fill; case Condition::NotFill: return !fill;
        case Condition::LatchedProb: return rng::uni(seed, cycle, rng::LatchedProb) < prob;   // one roll per cycle, shared by all steps using it
        default: return true;
    }
}
// Moves the chain on by one finished cycle. Returns true when the entry changed.
bool Engine::chainStep(int s, ChainState& c, bool manual) const noexcept {
    const auto& sq = pr->seq[size_t(s)]; const auto& p = eff[size_t(s)];
    const int len = clampv<int>(sq.chainLen, 1, kChain); const auto mode = ChainMode(int(p[P::Chain]));
    if (mode == ChainMode::Manual) { if (!manual) return false; c.pos = (c.pos + 1) % len; c.rep = 0; return true; }
    if (++c.rep < std::max<int>(1, sq.chain[size_t(c.pos)].repeats)) return false;
    const uint64_t seed = seedOf(s); ++c.visits;
    switch (mode) {
        case ChainMode::Sequential: if (c.pos + 1 >= len) return false; ++c.pos; break;     // stay on the last entry
        case ChainMode::OneShot: if (c.pos + 1 >= len) { c.done = true; return false; } ++c.pos; break;
        case ChainMode::Loop: if (++c.pos >= len) { c.pos = 0; ++c.pass; } break;
        case ChainMode::Random: c.pos = rng::range(seed, c.visits, rng::Chain, len); break;
        case ChainMode::Weighted: { int tot = 0; for (int i = 0; i < len; ++i) tot += sq.chain[size_t(i)].weight; int r = rng::range(seed, c.visits, rng::Chain, std::max(1, tot)), i = 0; while (i < len - 1 && r >= sq.chain[size_t(i)].weight) r -= sq.chain[size_t(i++)].weight; c.pos = i; break; }
        case ChainMode::Conditional: for (int k = 0; k < len; ++k) { if (++c.pos >= len) { c.pos = 0; ++c.pass; } if (passes(sq.chain[size_t(c.pos)].cond, c.pass, int(c.pass % 4), 4, p[P::Fill] > 0.5f, 0.5f, seed)) break; } break;
        default: break;
    }
    c.rep = 0; return true;
}
void Engine::advanceCycle(int s) noexcept {
    auto& q = seqs[size_t(s)]; auto& p = eff[size_t(s)];
    ++q.cycle; q.posInCycle = 0;
    if (chainOn(s)) {
        const uint32_t req = chainNext[size_t(s)].load(std::memory_order_relaxed); const bool man = req != chainSeen[size_t(s)]; if (man) ++chainSeen[size_t(s)];
        chainStep(s, q.chain, man);
        const int np = pr->seq[size_t(s)].chain[size_t(q.chain.pos)].pattern % kPatterns;
        if (np != q.pattern) { q.pattern = np; refreshBase(s); q.arp.patternChanged(p); }
    }
    build(s);
    if (scene && sceneOnCycle && s == 0) { sceneAt = std::max(1e-9, master + (q.nextStep - q.pos) / std::max(1e-12, q.rate) * masterRate); sceneOnCycle = false; }
}
// ------------------------------------------------------------------ position
void Engine::flushSeq(int s, int off) noexcept {
    auto& q = seqs[size_t(s)];
    q.voices.flush(out, off, block);
    // Player input already received in this block must still reach the chord memory.
    while (!q.q.empty()) { const Ev e = q.q.pop(); if (e.src != Arpeggiator::External) continue; if (e.type == EvType::ArpOn) q.arp.noteOn(eff[size_t(s)], e.key, e.vel, Arpeggiator::External, e.t); if (e.type == EvType::ArpOff) q.arp.noteOff(eff[size_t(s)], e.key, Arpeggiator::External); }
    q.arp.dropInternal();
    if (q.lastOut[3] > 0 && !q.voices.muted) out.push(off, Prio::Control, uint8_t(0xB0 | std::max(0, q.lastOutCh)), 64, 0);
    q.lastOut.fill(-1);
}
// Works out pattern, cycle, chain entry and step for any position, exactly as if playback had
// run there from the start (or from the last Reset point).
void Engine::locate(int s, double pos, int off) noexcept {
    auto& q = seqs[size_t(s)];
    flushSeq(s, off);
    q.pos = pos; q.n = 0; q.cycle = 0; q.posInCycle = 0; q.prevStep = -1; q.chain = {}; q.gen.reset(); q.nextStep = pos;
    chainSeen[size_t(s)] = chainNext[size_t(s)].load();
    auto& p = eff[size_t(s)];
    q.pattern = chainOn(s) ? pr->seq[size_t(s)].chain[0].pattern % kPatterns : clampv(int(p[P::Pattern]) - 1, 0, kPatterns - 1);
    refreshBase(s);
    double start = 0;
    q.resetLen = double(int(p[P::ResetBars])) * barLen(s);
    if (q.resetLen > 0) { start = std::floor((pos + kEps) / q.resetLen) * q.resetLen; q.nextReset = start + q.resetLen; }
    const double rel = std::max(0.0, pos - start);
    double T0 = 0;
    build(s);
    if (chainOn(s)) {
        struct Info { int len = 0; double step = 0; }; std::array<Info, kPatterns> info{};
        for (int guard = 0; guard < 8192; ++guard) {
            auto& in = info[size_t(q.pattern)];
            if (!in.len) { build(s); in = {q.order.len, stepLen(s)}; }
            const double d = in.len * in.step;
            if (T0 + d > rel + kEps || q.chain.done) break;
            T0 += d; q.n += in.len; ++q.cycle; chainStep(s, q.chain, false);
            const int np = pr->seq[size_t(s)].chain[size_t(q.chain.pos)].pattern % kPatterns;
            if (np != q.pattern) { q.pattern = np; refreshBase(s); }
        }
    } else { const double d = q.order.len * stepLen(s); q.cycle = int64_t(std::floor((rel + kEps) / d)); T0 = double(q.cycle) * d; q.n = q.cycle * q.order.len; }
    build(s);
    const double sl = stepLen(s);
    int k = std::max(0, int(std::ceil((rel - T0) / sl - kEps)));
    q.nextStep = start + T0 + k * sl; q.n += k;
    if (k >= q.order.len) advanceCycle(s); else q.posInCycle = k;
    q.lastStepLen = sl;
    const double al = clock::divisionPpq(int(p[P::ArpRate]), int(p[P::ArpTup]));
    q.arpN = int64_t(std::ceil(pos / al - kEps)); q.nextArp = double(q.arpN) * al; q.lastArpLen = al; q.arp.setIndex(std::max<int64_t>(0, q.arpN));
}
// ------------------------------------------------------------------ scenes
void Engine::armScene() noexcept {
    sceneOnCycle = false; sceneMorph = 0; sceneStart = master;
    const double bar = clock::barPpq(tsN, 0) / std::max(1, tsD);
    const int bars = std::max(1, scene->bars);
    auto next = [&](double g) { return (std::floor((master + kEps) / g) + 1) * g; };
    switch (scene->mode) {
        case SceneSwitch::Immediate: sceneAt = master; break;
        case SceneSwitch::NextBar: sceneAt = next(bar); break;
        case SceneSwitch::Quantized: sceneAt = next(bar * bars); break;
        case SceneSwitch::Morph: sceneAt = master + bar * bars; break;
        case SceneSwitch::NextCycle: sceneAt = -1; sceneOnCycle = true; break;
    }
    if (!running || (sceneOnCycle && !seqs[0].running)) { sceneAt = master; sceneOnCycle = false; }
}
void Engine::applyScene(int off) noexcept {
    SnapshotPool::release(cur); cur = scene; scene = nullptr; sceneAt = -1; sceneMorph = 0;
    pr = &cur->project; epoch = cur->epoch;
    status.scene.store(cur->scene, std::memory_order_relaxed); status.epoch.store(epoch, std::memory_order_release);
    for (int s = 0; s < kSeqs; ++s) {
        auto& q = seqs[size_t(s)];
        base[size_t(s)] = eff[size_t(s)] = paramsFor(s, q.pattern);
        q.arp.sceneChanged(eff[size_t(s)]);
        if (q.running) locate(s, q.pos, off); else { flushSeq(s, off); q.pattern = clampv(int(eff[size_t(s)][P::Pattern]) - 1, 0, kPatterns - 1); }
    }
    mod.reset();
}
// ------------------------------------------------------------------ block
void Engine::panicSeqs() noexcept { for (int s = 0; s < kSeqs; ++s) { flushSeq(s, 0); seqs[size_t(s)].arp.clear(); } }
void Engine::refreshRates(const BlockInfo& b) noexcept {
    masterRate = std::max(1.0, b.bpm) / 60.0 / sr;
    for (size_t s = 0; s < kSeqs; ++s) {
        auto& q = seqs[s]; const auto& p = eff[s];
        const double ratio = double(p[P::RatioNum]) / std::max(1.0, double(p[P::RatioDen]));
        switch (SyncMode(int(p[P::Sync]))) { case SyncMode::Daw: q.rate = masterRate; break; case SyncMode::Independent: q.rate = double(p[P::Bpm]) / 60.0 / sr; break; case SyncMode::Ratio: q.rate = masterRate * ratio; break; }
    }
}
void Engine::run(const BlockInfo& b, const MidiIn* in, int numIn) noexcept {
    ++block;
    tsN = std::max(1, b.tsNum); tsD = std::max(1, b.tsDen);
    if (fixed) pr = fixed;
    if (pool) {
        if (auto* n = pool->take(SnapshotPool::Live)) {
            if (n->epoch == epoch) { SnapshotPool::release(cur); cur = n; pr = &n->project; for (auto& q : seqs) q.orderDirty = 1; }
            else if (int32_t(n->epoch - epoch) > 0) {      // a whole new state was loaded
                SnapshotPool::release(scene); scene = n; applyScene(0); }
            else SnapshotPool::release(n);     // an edit of the scene we have already left
        }
        if (auto* n = pool->take(SnapshotPool::Scene)) { SnapshotPool::release(scene); scene = n; if (b.playing && b.hostPosition) master = b.ppq; armScene(); }
    }
    status.scenePending.store(scene != nullptr, std::memory_order_relaxed);
    for (int s = 0; s < kSeqs; ++s) refreshBase(s);
    refreshRates(b);
    if (!b.playing) {
        if (running) { for (int s = 0; s < kSeqs; ++s) { flushSeq(s, 0); seqs[size_t(s)].running = false; status.seq[size_t(s)].step = -1; status.seq[size_t(s)].running = false; } running = false; if (clockOn) { out.push(0, Prio::RealTime, 0xFC, 0, 0, 1); clockOn = false; } }
        if (scene) applyScene(0);
        for (int i = 0; i < numIn; ++i) {
            const auto& m = in[i]; const int st = m.b0 & 0xF0;
            for (size_t s = 0; s < kSeqs; ++s) if (int ic = int(eff[s][P::InCh]); ic == 0 || ic == (m.b0 & 15) + 1) {
                if (st == 0x90 && m.b2 && eff[s][P::ArpExt] > 0.5f && int(eff[s][P::ArpMode]) != 0) seqs[s].arp.noteOn(eff[s], m.b1, m.b2, Arpeggiator::External, 0);
                else if (st == 0x80 || (st == 0x90 && !m.b2)) seqs[s].arp.noteOff(eff[s], m.b1, Arpeggiator::External); }
        }
        for (size_t s = 0; s < kSeqs; ++s) { auto& q = seqs[s]; auto& t = status.seq[s]; uint64_t lo, hi; q.arp.heldMask(lo, hi); t.heldLo = lo; t.heldHi = hi; t.held = q.arp.heldCount(); t.voices = 0; q.pattern = clampv(int(eff[s][P::Pattern]) - 1, 0, kPatterns - 1); t.pattern = q.pattern; }
        return;
    }
    const double expected = master;
    const bool host = b.hostPosition && !offline;
    if (host) master = b.ppq; else if (!running) master = offline ? offlineStart[0] : 0;
    const bool fresh = !running;
    const bool jump = !fresh && host && std::abs(master - expected) > 0.5 * lastBlock * masterRate + 0.005;
    if (fresh || jump) {
        if (!offline) evolve.fetch_add(1, std::memory_order_relaxed);
        if (scene) armScene();
        nextClock = std::ceil(master * 24 - kEps) / 24;
        if (b.clockOut) { if (jump) out.push(0, Prio::RealTime, 0xFC, 0, 0, 1); if (master > kEps) { const int spp = clampv(int(std::ceil(master * 4 - kEps)), 0, 16383); out.push(0, Prio::RealTime, 0xF2, uint8_t(spp & 127), uint8_t(spp >> 7)); out.push(0, Prio::RealTime, 0xFB, 0, 0, 1); } else out.push(0, Prio::RealTime, 0xFA, 0, 0, 1); }
        clockOn = b.clockOut;
    }
    if (fresh) { mod.reset(); nextCtl = 0; src = {}; for (auto& q : seqs) q.running = false; }
    running = true;
    for (int s = 0; s < kSeqs; ++s) {
        auto& q = seqs[size_t(s)]; const auto& p = eff[size_t(s)];
        const bool want = p[P::Enabled] > 0.5f && p[P::Run] > 0.5f; const auto sm = SyncMode(int(p[P::Sync]));
        const double ratio = sm == SyncMode::Ratio ? double(p[P::RatioNum]) / double(p[P::RatioDen]) : sm == SyncMode::Daw ? 1.0 : 0.0;
        if (!want) { if (q.running) flushSeq(s, 0); q.running = false; status.seq[size_t(s)].step = -1; continue; }
        if (!q.running || (jump && ratio > 0)) {
            const double ps = offline ? offlineStart[size_t(s)] : ratio > 0 ? master * ratio : 0;
            q.anchorMaster = master; q.anchorPos = ps; q.ratio = ratio; q.running = true; locate(s, ps, 0);
        } else if (ratio > 0 && !offline) {
            if (ratio != q.ratio) { if (sm == SyncMode::Daw) { q.anchorMaster = master; q.anchorPos = master; if (std::abs(master - q.pos) > 0.01) locate(s, master, 0); } else { q.anchorMaster = master; q.anchorPos = q.pos; } q.ratio = ratio; }
            q.pos = q.anchorPos + (master - q.anchorMaster) * ratio;
        }
    }
    // Split at the loop end when the host reports a loop that ends inside this block.
    int first = b.numSamples;
    if (host && b.looping && b.loopEnd > b.loopStart && master < b.loopEnd) { const double k = std::ceil((b.loopEnd - master) / masterRate - kFire); if (k < b.numSamples) first = std::max(0, int(k)); }
    segment(b, in, numIn, 0, first);
    if (first < b.numSamples) {
        evolve.fetch_add(1, std::memory_order_relaxed);
        master = b.loopStart; nextClock = std::ceil(master * 24 - kEps) / 24;
        for (int s = 0; s < kSeqs; ++s) { auto& q = seqs[size_t(s)]; if (q.running && q.ratio > 0) { q.anchorMaster = master; q.anchorPos = master * q.ratio; locate(s, q.anchorPos, first); } }
        segment(b, in, numIn, first, b.numSamples - first);
    }
    lastBlock = b.numSamples;
    uint32_t dr = 0;
    for (size_t s = 0; s < kSeqs; ++s) { auto& q = seqs[s]; auto& t = status.seq[s]; t.running = q.running; t.pattern = q.pattern; t.chainPos = q.chain.pos; t.voices = q.voices.activeCount(); t.held = q.arp.heldCount(); uint64_t lo, hi; q.arp.heldMask(lo, hi); t.heldLo = lo; t.heldHi = hi; t.pos.store(q.pos, std::memory_order_relaxed); dr += q.q.dropped; }
    status.dropped = dr;
}
void Engine::segment(const BlockInfo& b, const MidiIn* in, int numIn, int off0, int n) noexcept {
    for (int i = 0; i < numIn; ++i) {
        const auto& m = in[i]; if (m.offset < off0 || m.offset >= off0 + n) continue;
        const int st = m.b0 & 0xF0; const bool on = st == 0x90 && m.b2, offm = st == 0x80 || (st == 0x90 && !m.b2);
        if (on || offm) for (size_t s = 0; s < kSeqs; ++s) {
            auto& q = seqs[s]; const auto& p = eff[s]; const int ic = int(p[P::InCh]); if (ic && ic != (m.b0 & 15) + 1) continue;
            if (on && (p[P::ArpExt] <= 0.5f || int(p[P::ArpMode]) == 0)) continue;
            if (!q.running) { if (on) q.arp.noteOn(p, m.b1, m.b2, Arpeggiator::External, 0); else q.arp.noteOff(p, m.b1, Arpeggiator::External); continue; }
            Ev e{}; e.type = on ? EvType::ArpOn : EvType::ArpOff; e.t = q.pos + (m.offset - off0) * q.rate; e.key = m.b1; e.vel = m.b2; e.src = Arpeggiator::External; q.q.push(e);
        }
    }
    const double tick = std::max(1.0, std::round(sr * 0.0007));       // about 0.7 ms
    for (;;) {
        // Earliest event over all sources; ties resolve in a fixed order.
        double best = nextCtl; int what = -1, who = 0;
        if (scene && sceneAt >= 0) { const double k = std::max(0.0, (sceneAt - master) / masterRate); if (k <= best) { best = k; what = 4; } }
        if (b.clockOut) { const double k = std::max(0.0, (nextClock - master) / masterRate); if (k < best - kTie) { best = k; what = 3; } }
        for (int s = 0; s < kSeqs; ++s) {
            const auto& q = seqs[size_t(s)]; if (!q.running) continue;
            if (!q.q.empty()) { const double k = x(q, q.q.top().t); if (k < best - kTie) { best = k; what = 0; who = s; } }
            const double k1 = x(q, q.nextStep - 0.5 * stepLen(s)); if (k1 < best - kTie) { best = k1; what = 1; who = s; }
            const double k2 = x(q, q.nextArp); if (k2 < best - kTie) { best = k2; what = 2; who = s; }
        }
        if (best + kFire >= n) break;
        const int off = off0 + int(best + kFire);
        switch (what) {
            case -1: controlTick(off, tick / sr); { // rates may have been modulated: re-anchor clocks at this instant
                std::array<double, kSeqs> old{}; for (size_t s = 0; s < kSeqs; ++s) old[s] = seqs[s].rate;
                refreshRates(b);
                for (size_t s = 0; s < kSeqs; ++s) if (auto& q = seqs[s]; q.rate != old[s]) { q.pos += best * (old[s] - q.rate); if (q.ratio > 0) { q.anchorMaster = master; q.anchorPos = q.pos; q.ratio = q.rate / masterRate; } } }
                nextCtl = best + tick; break;
            case 0: queueEvent(who, off); break;
            case 1: stepEvent(who); break;
            case 2: arpEvent(who); break;
            case 3: out.push(off, Prio::RealTime, 0xF8, 0, 0, 1); nextClock += 1.0 / 24; break;
            case 4: { for (auto& q : seqs) q.pos += best * q.rate;
                applyScene(off); refreshRates(b);
                for (int s = 0; s < kSeqs; ++s) if (auto& q = seqs[size_t(s)]; !offline && q.running && SyncMode(int(eff[size_t(s)][P::Sync])) != SyncMode::Independent) {
                    const double want = (master + best * masterRate) * q.rate / masterRate; if (std::abs(want - q.pos) > 1e-6) locate(s, want, off); }
                for (size_t s = 0; s < kSeqs; ++s) { auto& q = seqs[s]; q.pos -= best * q.rate; q.ratio = SyncMode(int(eff[s][P::Sync])) == SyncMode::Independent ? 0 : q.rate / masterRate; q.anchorMaster = master; q.anchorPos = q.pos; } break; }
        }
    }
    nextCtl -= n; master += n * masterRate;
    for (auto& q : seqs) if (q.running) q.pos += n * q.rate;
}
// ------------------------------------------------------------------ control rate
void Engine::controlTick(int off, double dt) noexcept {
    for (size_t s = 0; s < kSeqs; ++s) {
        const auto& q = seqs[s]; auto& a = src[s]; const double p = q.pos + nextCtl * q.rate;
        const double beat = clock::beatPpq(int(eff[s][P::TsDen])), bar = barLen(int(s));
        a[size_t(ModSrc::BeatPhase)] = float(p / beat - std::floor(p / beat)); a[size_t(ModSrc::BarPhase)] = float(p / bar - std::floor(p / bar));
        a[size_t(ModSrc::GateOpen)] = q.voices.activeCount() > 0; a[size_t(ModSrc::PatternIndex)] = float(q.pattern) / 15.0f;
    }
    srcTick = src;
    for (auto& a : src) a[size_t(ModSrc::StepTrigger)] = a[size_t(ModSrc::ArpTrigger)] = 0;
    mod.tick(*pr, base, eff, srcTick, dt);
    if (scene && scene->mode == SceneSwitch::Morph && sceneAt > sceneStart) sceneMorph = float(clampv((master + nextCtl * masterRate - sceneStart) / (sceneAt - sceneStart), 0.0, 1.0));
    for (size_t s = 0; s < kSeqs; ++s) {       // continuous controllers, sent only on change
        auto& q = seqs[s]; const auto& p = eff[s]; if (!q.running || q.voices.muted) continue;
        const int ch = int(p[P::ChMode]) ? std::max(0, int(p[P::MpeFirst]) - 2) : int(p[P::Channel]) - 1;
        if (ch != q.lastOutCh) { if (q.lastOut[3] > 0) out.push(off, Prio::Control, uint8_t(0xB0 | q.lastOutCh), 64, 0); q.lastOut.fill(-1); q.lastOutCh = ch; }
        auto send = [&](size_t i, int v, uint8_t st, int num) { if (v == q.lastOut[i] || (v < 0)) return; const uint8_t b0 = uint8_t(st | ch); if (num >= 0 ? out.push(off, Prio::Control, b0, uint8_t(num), uint8_t(v)) : out.push(off, Prio::Control, b0, uint8_t(v), 0, 2)) q.lastOut[i] = v; };
        send(0, int(p[P::Program]), 0xC0, -1); send(1, int(p[P::ModWheel]), 0xB0, 1); send(2, int(p[P::Expression]), 0xB0, 11);
        if (const int sus = p[P::Sustain] > 0.5f ? 127 : (q.lastOut[3] > 0 ? 0 : -1); sus >= 0) send(3, sus, 0xB0, 64);
        send(4, int(p[P::CcVal]), 0xB0, int(p[P::CcNum])); send(5, int(p[P::Pressure]), 0xD0, -1);
    }
}
// ------------------------------------------------------------------ events
void Engine::queueEvent(int s, int off) noexcept {
    auto& q = seqs[size_t(s)]; const auto& p = eff[size_t(s)]; const Ev e = q.q.pop(); auto& m = src[size_t(s)];
    const VoiceEngine::Ctx c{p, *pr, q.q, out, off, block, e.t};
    switch (e.type) {
        case EvType::On: q.voices.noteOn(c, e); m[size_t(e.src ? ModSrc::ArpTrigger : ModSrc::StepTrigger)] = 1; m[size_t(e.src ? ModSrc::ArpPitch : ModSrc::StepPitch)] = clampv(float(e.key) / 127.0f, 0.0f, 1.0f); m[size_t(e.src ? ModSrc::ArpVelocity : ModSrc::StepVelocity)] = float(e.vel) / 127.0f; status.seq[size_t(s)].hits.fetch_add(1, std::memory_order_relaxed); break;
        case EvType::Off: q.voices.noteOff(c, e.id); break;
        case EvType::ArpOn: q.arp.noteOn(p, e.key, e.vel, Arpeggiator::Source(e.src), e.t); if (e.src == Arpeggiator::Internal) { m[size_t(ModSrc::StepTrigger)] = 1; m[size_t(ModSrc::StepPitch)] = clampv(float(e.key) / 127.0f, 0.0f, 1.0f); m[size_t(ModSrc::StepVelocity)] = float(e.vel) / 127.0f; } break;
        case EvType::ArpOff: q.arp.noteOff(p, e.key, Arpeggiator::Source(e.src)); break;
        case EvType::Ctrl: q.voices.control(c, e); break;
        case EvType::Ui: status.seq[size_t(s)].step.store(e.key, std::memory_order_relaxed); m[size_t(ModSrc::StepPosition)] = e.len; m[size_t(ModSrc::StepRandom)] = rng::uni(seedOf(s), q.n, rng::ModRnd); break;
    }
}
void Engine::emitNote(int s, double t, double len, int key, int vel, float cents, float bend, int cc, int press) noexcept {
    auto& q = seqs[size_t(s)];
    if (q.capture.clip && !q.capture.preArp) { auto& c = *q.capture.clip; const double r = t - q.capture.start; if (r >= -kEps && r < c.length - kEps && c.count < Clip::kMax) c.notes[size_t(c.count++)] = {float(std::max(0.0, r)), float(len), int16_t(key), uint8_t(vel), cents, bend, int8_t(cc), int8_t(press)}; }
    Ev e{}; e.type = EvType::On; e.t = t; e.key = int16_t(key); e.vel = uint8_t(vel); e.len = float(std::max(len, kMinNote * sr * q.rate)); e.cents = cents; e.bend = bend; e.cc = int8_t(cc); e.press = int8_t(press); e.src = int(eff[size_t(s)][P::ArpMode]) != 0;
    q.q.push(e);
}
void Engine::route(int s, double t, double len, const GenNote& n, int vel, float cents) noexcept {
    auto& q = seqs[size_t(s)];
    if (q.capture.clip && q.capture.preArp) { auto& c = *q.capture.clip; const double r = t - q.capture.start; if (r >= -kEps && r < c.length - kEps && c.count < Clip::kMax) c.notes[size_t(c.count++)] = {float(std::max(0.0, r)), float(len), int16_t(n.key), uint8_t(vel), cents, n.bend, int8_t(n.cc), int8_t(n.press)}; }
    switch (ArpRoute(int(eff[size_t(s)][P::ArpMode]))) {
        case ArpRoute::SequencerOnly: emitNote(s, t, len, n.key, vel, cents, n.bend, n.cc, n.press); break;
        case ArpRoute::ArpOnly: break;
        case ArpRoute::Hybrid: { Ev on{}; on.type = EvType::ArpOn; on.t = t; on.key = int16_t(n.key); on.vel = uint8_t(vel); on.src = Arpeggiator::Internal; if (!q.q.push(on)) return; Ev of = on; of.type = EvType::ArpOff; of.t = t + std::max(len, kMinNote * sr * q.rate); q.q.push(of); break; }
    }
}
bool Engine::playClip(int s, double t, double len) noexcept {
    const auto& c = pr->seq[size_t(s)].clip; auto& q = seqs[size_t(s)];
    if (c.stage == FreezeStage::None || c.length <= 0 || q.capture.clip) return false;
    if (c.stage == FreezeStage::Pattern && c.pattern != q.pattern) return false;
    const double w = t - std::floor((t + kEps) / c.length) * c.length;
    for (int i = 0; i < c.count; ++i) {
        const auto& n = c.notes[size_t(i)]; double d = double(n.t) - w; if (d < -kEps) d += c.length; if (d >= len - kEps) continue;
        d = std::max(0.0, d);
        if (c.stage == FreezeStage::Arp || c.stage == FreezeStage::Sequencer) emitNote(s, t + d, n.len, n.pitch, n.vel, n.cents, n.bend, n.cc, n.press);
        else { GenNote g; g.key = n.pitch; g.bend = n.bend; g.cc = n.cc; g.press = n.press; route(s, t + d, n.len, g, n.vel, n.cents); }
    }
    return true;
}
void Engine::stepEvent(int s) noexcept {
    auto& q = seqs[size_t(s)]; const auto& p = eff[size_t(s)];
    double t = q.nextStep, sl = stepLen(s);
    if (std::abs(sl - q.lastStepLen) > 1e-9 && q.posInCycle > 0) { const double nt = std::ceil(t / sl - kEps) * sl; q.lastStepLen = sl; if (nt > t + kEps) { q.nextStep = nt; return; } }   // division changed: rejoin the new grid
    q.lastStepLen = sl;
    // Periodic reset keeps polymetric sequencers aligned.
    const double rl = double(int(p[P::ResetBars])) * barLen(s);
    if (rl != q.resetLen) { q.resetLen = rl; q.nextReset = rl > 0 ? (std::floor((t - kEps) / rl) + 1) * rl : 0; }
    if (rl > 0 && t >= q.nextReset - kEps) {
        t = q.nextStep = q.nextReset; q.nextReset += rl; q.chain = {}; q.n = 0; q.cycle = 0; q.posInCycle = 0;
        if (chainOn(s)) { q.pattern = pr->seq[size_t(s)].chain[0].pattern % kPatterns; refreshBase(s); }
        build(s);
    }
    // Quantised pattern selection.
    if (!chainOn(s)) {
        const int want = clampv(int(p[P::Pattern]) - 1, 0, kPatterns - 1);
        if (want != q.pattern) {
            bool go = false, restart = true;
            auto crossed = [&](double g) { return std::floor((t + kEps) / g) != std::floor((q.prevStep + kEps) / g); };
            switch (SwitchQuant(int(p[P::SwitchQ]))) { case SwitchQuant::Immediate: go = true; restart = false; break; case SwitchQuant::Beat: go = crossed(clock::beatPpq(int(p[P::TsDen]))); break; case SwitchQuant::Bar: go = crossed(barLen(s)); break; case SwitchQuant::Cycle: go = q.posInCycle == 0; break; }
            if (go) { q.pattern = want; refreshBase(s); q.arp.patternChanged(p); if (restart) q.posInCycle = 0; build(s); q.posInCycle %= q.order.len; sl = stepLen(s); q.lastStepLen = sl; }
        }
    }
    if (q.orderDirty || q.builtLen != patternLength(s, q.pattern, p)) { build(s); q.posInCycle %= q.order.len; }

    const uint64_t seed = seedOf(s);
    const int phrase = chainOn(s) ? std::max<int>(1, pr->seq[size_t(s)].chain[size_t(q.chain.pos)].repeats) : std::max(1, int(p[P::Phrase]));
    const int inPhrase = chainOn(s) ? q.chain.rep : int(q.cycle % phrase);
    int idx = q.order.idx[size_t(q.posInCycle)];
    const bool empty = idx == 0xFF; if (empty) idx = 0;
    const int loop = int(p[P::GenLoop]); const int64_t g = loop > 0 ? q.n % loop : q.n;
    GenCtx gc{p, rng::mix(seed + uint64_t(g / kGenEpoch)), g, int(g % kGenEpoch), q.cycle, idx, q.builtLen, scale::mask(int(p[P::Scale]), pr->userScale), int(p[P::Root])};
    const bool gen = p[P::GenOn] > 0.5f;
    if (gen && !empty) { idx = clampv(GenerativeEngine::remapStep(gc, idx), 0, kSteps - 1); gc.stepIdx = idx; }
    { Ev u{}; u.type = EvType::Ui; u.t = t; u.key = int16_t(idx); u.len = float(q.posInCycle) / float(q.order.len); q.q.push(u); }

    if (!(chainOn(s) && q.chain.done) && !empty && !playClip(s, t, sl)) {
        const Step st = resolve(s, idx, t);
        StepOut o; o.trig = st.active && !st.tie;
        if (o.trig && !passes(st.cond, q.cycle, inPhrase, phrase, p[P::Fill] > 0.5f, st.prob, seed)) o.trig = false;
        if (o.trig && rng::uni(seed, q.n, rng::Prob) >= (st.cond == Condition::LatchedProb ? 1.0f : st.prob) * p[P::Prob]) o.trig = false;
        const int shift = st.noteShift + 12 * st.octShift + int(p[P::Transpose]) + 12 * int(p[P::Octave]);
        for (const auto& v : st.v) if (v.on) { auto& gn = o.v[size_t(o.n++)]; gn = GenNote{v.pitch, float(v.vel), v.dur, v.gate, v.bend + st.bend, 0, v.cc, v.press}; }
        if (gen) q.gen.apply(gc, o, st);
        for (int i = 0; i < o.n; ++i) o.v[size_t(i)].key += shift;
        // Scales are defined on 12 semitones, so other tunings only use the range limits.
        q.gen.constrain(gc, o, int(p[P::Tuning]) == 0);
        if (st.ccNum >= 0 || st.press >= 0) if (st.active) { Ev c{}; c.type = EvType::Ctrl; c.t = t; c.ccNum = st.ccNum; c.vel = st.ccVal; c.press = st.press; q.q.push(c); }
        if (o.trig && o.n) {
            const auto gv = clock::groove(int(p[P::Groove]), q.n);
            float off = o.timing + st.timing + ((q.n & 1) ? p[P::Swing] * 0.5f : 0.0f) + gv.time * p[P::GrooveAmt] + rng::bi(seed, q.n, rng::HumTime) * p[P::HTime] * 0.2f;
            const float dx = float(q.n % 16) / 16.0f, da = rng::bi(seed, q.n / 16, rng::Drift), db = rng::bi(seed, q.n / 16 + 1, rng::Drift);
            off += (da + (db - da) * dx) * p[P::HDrift] * 0.25f;      // slow wander, 16 steps between targets
            const double at = std::max(t + double(clampv(off, -0.5f, 0.95f)) * sl, 0.0);
            // Ties: following tied steps lengthen this note.
            int ties = 0; while (q.posInCycle + ties + 1 < q.order.len) { const Step nx = resolve(s, q.order.idx[size_t(q.posInCycle + ties + 1)], t); if (!nx.active || !nx.tie) break; ++ties; }
            const int rat = clampv(int(st.ratchet) + int(p[P::Ratchet]), 1, kMaxRatchet);
            const float velMul = p[P::VelScale] * (1 + (gv.vel - 1) * p[P::GrooveAmt]) * (st.accent ? 1 + p[P::Accent] : 1.0f);
            const int notes = VoiceMode(int(p[P::VMode])) == VoiceMode::Mono && int(p[P::ArpMode]) == 0 ? 1 : o.n;   // mono plays the lowest voice slot
            for (int r = 0; r < rat; ++r) for (int i = 0; i < notes; ++i) {
                const auto& gn = o.v[size_t(i)]; const int64_t k = q.n * 256 + r * 16 + i;
                const float vel = gn.vel * velMul * (1 + rng::bi(seed, k, rng::HumVel) * p[P::HVel] * 0.5f) * std::pow(1 - p[P::VelDecay] * 0.6f, float(r));
                const float gate = clampv(gn.gate * p[P::GateScale], 0.01f, 2.0f) * std::pow(1 - p[P::GateDecay] * 0.6f, float(r));
                const double dur = clampv(double(gn.dur * p[P::DurScale]) * (1 + double(rng::bi(seed, k, rng::HumDur) * p[P::HDur]) * 0.5), 0.02, 64.0);
                const double cell = sl / rat;
                const double len = rat > 1 ? cell * std::min(1.0f, gate) : ties ? sl * (ties + double(std::min(1.0f, gate))) : sl * dur * double(gate);
                route(s, at + r * cell, len, gn, clampv(iround(double(vel)), 1, 127), rng::bi(seed, k, rng::HumPitch) * p[P::HPitch]);
            }
        }
    }
    q.prevStep = t; ++q.n; q.nextStep = t + sl;
    if (rl > 0 && q.nextStep > q.nextReset - kEps) q.nextStep = q.nextReset;
    if (++q.posInCycle >= q.order.len) advanceCycle(s);
}
void Engine::arpEvent(int s) noexcept {
    auto& q = seqs[size_t(s)]; const auto& p = eff[size_t(s)];
    const double al = clock::divisionPpq(int(p[P::ArpRate]), int(p[P::ArpTup])), t = q.nextArp;
    if (std::abs(al - q.lastArpLen) > 1e-9) { q.lastArpLen = al; q.arpN = int64_t(std::ceil(t / al - kEps)); q.nextArp = double(q.arpN) * al; if (q.nextArp > t + kEps) return; }
    const int64_t n = q.arpN++; q.nextArp = double(q.arpN) * al;
    if (ArpRoute(int(p[P::ArpMode])) == ArpRoute::SequencerOnly) return;
    if (const auto st = pr->seq[size_t(s)].clip.stage; !q.capture.clip && (st == FreezeStage::Arp || st == FreezeStage::Sequencer)) return;
    if (chainOn(s) && q.chain.done && q.arp.heldCount() == 0) return;
    const uint64_t seed = seedOf(s) ^ 0xA5A5;
    static constexpr int tet[] = {12, 19, 24, 31, 53}; const int tu = int(p[P::Tuning]);
    std::array<Arpeggiator::Note, Arpeggiator::kMaxHeld> notes{};
    const int c = q.arp.next({p, pr->seq[size_t(s)], seed, tu < 5 ? tet[tu] : clampv<int>(pr->userTuningLen, 1, 64)}, notes);
    if (!c || rng::uni(seed, n, rng::ArpProb) >= p[P::ArpProb]) return;
    const float h = p[P::ArpHuman];
    const double at = t + al * (double((n & 1) ? p[P::ArpSwing] * 0.5f : 0.0f) + double(h * rng::uni(seed, n, rng::ArpHum)) * 0.12);
    const int rat = clampv(int(p[P::ArpRatchet]), 1, kMaxRatchet), fix = int(p[P::ArpVel]);
    for (int r = 0; r < rat; ++r) for (int i = 0; i < c; ++i) {
        const float vel = float(fix > 0 ? fix : notes[size_t(i)].vel) * (1 + rng::bi(seed, n * 256 + r * 16 + i, rng::HumVel) * h * 0.4f) * std::pow(1 - p[P::VelDecay] * 0.6f, float(r));
        const float gate = p[P::ArpGate] * std::pow(1 - p[P::GateDecay] * 0.6f, float(r));
        emitNote(s, at + r * al / rat, al / rat * double(rat > 1 ? std::min(1.0f, gate) : gate), notes[size_t(i)].key, clampv(iround(double(vel)), 1, 127), 0, 0, -1, -1);
    }
}
}
