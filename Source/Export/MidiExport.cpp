#include "MidiExport.h"
namespace qp::midiexport {
static constexpr int kTpb = 960;
double cycleBeats(const Project& p, int seq, int pat) {
    const auto& q = p.seq[size_t(seq)]; const auto& pt = q.patterns[size_t(pat)]; const auto& a = pt.locked ? pt.params : q.params;
    PlayOrder o; const int len = a[P::LenOverride] > 0 ? std::max(2, int(a[P::LenOverride])) : int(pt.length);
    buildOrder(o, len, {Direction(int(a[P::Dir])), PingEnds(int(a[P::PingEnd])), 0, 1}, 0, [&](int i) { return std::pair{pt.steps[size_t(i)].skip != 0, int(pt.steps[size_t(i)].repeat)}; });
    return o.len * clock::divisionPpq(int(a[P::Div]), int(a[P::Tup]));
}
juce::MidiFile build(const Job& j) {
    auto pj = std::make_unique<Project>(*j.base.project);
    auto& a = pj->seq[size_t(j.seq)].params;
    auto r = j.base; r.project = pj.get();
    const bool all = j.kind == Kind::AllSequencers || j.kind == Kind::Scene;
    if (!all) {   // a single sequencer is written in its own tempo and meter
        if (SyncMode(int(a[P::Sync])) == SyncMode::Independent) r.bpm = a[P::Bpm];
        else if (SyncMode(int(a[P::Sync])) == SyncMode::Ratio) r.bpm *= double(a[P::RatioNum]) / double(a[P::RatioDen]);
        a[P::Enabled] = a[P::Run] = 1; r.tsNum = int(a[P::TsNum]); r.tsDen = 1 << int(a[P::TsDen]);
        if (SyncMode(int(a[P::Sync])) == SyncMode::Ratio) { a[P::RatioNum] = a[P::RatioDen] = 1; }
    }
    r.beats = j.bars * 4.0 * r.tsNum / r.tsDen;
    switch (j.kind) {
        case Kind::Pattern: a[P::Chain] = 0; a[P::Pattern] = float(j.pattern + 1); r.beats = cycleBeats(*pj, j.seq, j.pattern); break;
        case Kind::Chain: { auto& q = pj->seq[size_t(j.seq)]; if (int(a[P::Chain]) == 0) a[P::Chain] = float(int(ChainMode::Loop)); double b = 0; for (int i = 0; i < q.chainLen; ++i) b += q.chain[size_t(i)].repeats * cycleBeats(*pj, j.seq, q.chain[size_t(i)].pattern % kPatterns); r.beats = b; break; }
        case Kind::Generated: a[P::ArpMode] = 0; break;
        case Kind::Arpeggiator: if (int(a[P::ArpMode]) == 0) a[P::ArpMode] = float(int(ArpRoute::Hybrid)); break;
        default: break;
    }
    r.start = {}; r.beats = std::min(r.beats, 100000.0);
    juce::MidiFile f; f.setTicksPerQuarterNote(kTpb);
    juce::MidiMessageSequence meta;
    meta.addEvent(juce::MidiMessage::tempoMetaEvent(int(std::lround(60000000.0 / r.bpm))), 0);
    meta.addEvent(juce::MidiMessage::timeSignatureMetaEvent(r.tsNum, r.tsDen), 0);
    meta.addEvent(juce::MidiMessage::endOfTrack(), r.beats * kTpb);
    f.addTrack(meta);
    for (int s = 0; s < kSeqs; ++s) {
        if (!all && s != j.seq) continue;
        if (all && (pj->seq[size_t(s)].params[P::Enabled] < 0.5f || pj->seq[size_t(s)].params[P::Run] < 0.5f)) continue;
        r.mask = 1 << s;
        juce::MidiMessageSequence t; t.addEvent(juce::MidiMessage::textMetaEvent(3, "Quadraphase " + juce::String(s + 1)), 0);
        for (const auto& e : offline::render(r, kTpb)) { if (e.b0 >= 0xF0) continue; t.addEvent(e.len == 2 ? juce::MidiMessage(e.b0, e.b1, e.beat * kTpb) : juce::MidiMessage(e.b0, e.b1, e.b2, e.beat * kTpb)); }
        t.addEvent(juce::MidiMessage::endOfTrack(), r.beats * kTpb); t.updateMatchedPairs(); f.addTrack(t);
    }
    return f;
}
}
