#include "OfflineRenderer.h"
namespace qp::offline {
static std::unique_ptr<Engine> make(const Request& r, double sr) {
    auto e = std::make_unique<Engine>(); e->prepare(sr); e->setProject(r.project); e->setOffline(r.start, r.mask, r.evolve);
    BlockInfo b; b.numSamples = 0; b.playing = false; e->process(b, nullptr, 0, [](auto&&...) {});     // load parameters
    for (int s = 0; s < kSeqs; ++s) for (int k = 0; k < 128; ++k) if ((r.held[size_t(s)][size_t(k >> 6)] >> (k & 63)) & 1) e->feedArp(s, k, 100);
    return e;
}
std::vector<Event> render(const Request& r, int tpb) {
    // One sample equals one tick, so event times convert exactly.
    auto e = make(r, tpb * r.bpm / 60.0);
    std::vector<Event> v; const int64_t total = int64_t(std::llround(r.beats * tpb)); int64_t at = 0;
    while (at < total) {
        BlockInfo b; b.playing = true; b.bpm = r.bpm; b.tsNum = r.tsNum; b.tsDen = r.tsDen; b.numSamples = int(std::min<int64_t>(480, total - at));
        e->process(b, nullptr, 0, [&](int off, uint8_t b0, uint8_t b1, uint8_t b2, int len) { v.push_back({double(at + off) / tpb, b0, b1, b2, uint8_t(len)}); });
        at += b.numSamples;
    }
    e->silence([&](int, uint8_t b0, uint8_t b1, uint8_t b2, int len) { v.push_back({double(total) / tpb, b0, b1, b2, uint8_t(len)}); });
    return v;
}
bool freeze(const FreezeRequest& f, Clip& out) {
    const auto& q = f.r.project->seq[size_t(f.seq)]; const auto& p = q.params;
    const double L = std::max(1, f.bars) * clock::barPpq(int(p[P::TsNum]), int(p[P::TsDen]));
    auto pj = std::make_unique<Project>(*f.r.project);
    for (auto& s : pj->seq) s.clip.stage = FreezeStage::None;
    auto& mine = pj->seq[size_t(f.seq)].params; mine[P::Enabled] = mine[P::Run] = 1;
    if (f.stage == FreezeStage::Pattern) mine[P::Chain] = 0;
    // Start at the loop boundary at or before the playhead: the frozen loop is what is playing now.
    auto rate = [&](int s) { const auto& a = pj->seq[size_t(s)].params; switch (SyncMode(int(a[P::Sync]))) { case SyncMode::Independent: return double(a[P::Bpm]); case SyncMode::Ratio: return f.r.bpm * double(a[P::RatioNum]) / double(a[P::RatioDen]); default: return f.r.bpm; } };
    const double pos = std::max(0.0, f.pos), st = std::floor((pos + 1e-6) / L) * L, back = (pos - st) / rate(f.seq);
    Request r = f.r; r.project = pj.get(); r.mask = 1 << f.seq;
    for (int s = 0; s < kSeqs; ++s) r.start[size_t(s)] = std::max(0.0, r.start[size_t(s)] - back * rate(s));
    r.start[size_t(f.seq)] = st;
    const double sr = 48000; auto e = make(r, sr);
    auto clip = std::make_unique<Clip>(); clip->stage = f.stage; clip->length = L;
    clip->pattern = uint8_t(clampv(int(p[P::Pattern]) - 1, 0, kPatterns - 1));
    e->setCapture(f.seq, {clip.get(), f.stage == FreezeStage::Generated || f.stage == FreezeStage::Pattern, st});
    const double secs = L / rate(f.seq) * 60 + 1; int64_t left = int64_t(secs * sr);
    while (left > 0) { BlockInfo b; b.playing = true; b.bpm = f.r.bpm; b.tsNum = r.tsNum; b.tsDen = r.tsDen; b.numSamples = 512; e->process(b, nullptr, 0, [](auto&&...) {}); left -= 512; }
    out = *clip; return true;
}
}
