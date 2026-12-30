#include "VoiceEngine.h"
#include "../Microtonal/Tuning.h"
namespace qp {
static int period(const ParamArray& p, const Project& pr) noexcept { static constexpr int t[] = {12, 19, 24, 31, 53}; const int i = int(p[P::Tuning]); return i < 5 ? t[i] : clampv<int>(pr.userTuningLen, 1, 64); }

void VoiceEngine::end(OutBlock& out, Voice& v, int off, int64_t block, bool late) noexcept {
    if (!v.on) return;
    v.on = false;
    if (muted) return;
    late |= v.onBlock == block && v.onOff >= off;       // never let an off overtake its own on
    out.push(v.onBlock == block ? std::max(off, v.onOff) : off, late ? Prio::LateOff : Prio::Off, uint8_t(0x80 | v.ch), v.note, 0, 3, v.outId);
}
int VoiceEngine::pickChannel(const Ctx& c) noexcept {
    if (int(c.p[P::ChMode]) == 0) return int(c.p[P::Channel]) - 1;
    const int first = int(c.p[P::MpeFirst]) - 1, n = std::min(int(c.p[P::MpeCount]), 16 - first);
    std::array<bool, 16> used{};
    for (auto& v : voices) if (v.on) used[v.ch] = true;
    int best = -1;
    for (int i = 0; i < n; ++i) { const int ch = first + i; if (!used[size_t(ch)] && (best < 0 || chUse[size_t(ch)] < chUse[size_t(best)])) best = ch; }
    if (best < 0) {   // zone full: take over the oldest voice so every sounding note keeps its own bend
        Voice* o = nullptr; for (auto& v : voices) if (v.on && (!o || v.age < o->age)) o = &v;
        best = o ? o->ch : first; if (o) end(c.out, *o, c.off, c.block);
    }
    chUse[size_t(best)] = ++age;
    return best;
}
void VoiceEngine::bend(const Ctx& c, int ch, float cents) noexcept {
    const int range = int(c.p[P::BendRange]);
    const int v = clampv(8192 + iround(double(cents) / (100.0 * range) * 8192.0), 0, 16383);
    if (v == lastBend[size_t(ch)] || muted) return;
    const uint32_t key = 1u + uint32_t(range) + (uint32_t(c.p[P::ChMode]) << 8) + (uint32_t(c.p[P::MpeFirst]) << 9) + (uint32_t(c.p[P::MpeCount]) << 14) + (uint32_t(c.p[P::Channel]) << 19);
    if (key != cfg) {   // tell the receiver our bend range (RPN 0) and, for an MPE zone, its size (RPN 6)
        cfg = key;
        auto rpn = [&](int cch, int num, int val) { const uint8_t b = uint8_t(0xB0 | cch); c.out.push(c.off, Prio::Control, b, 101, 0); c.out.push(c.off, Prio::Control, b, 100, uint8_t(num)); c.out.push(c.off, Prio::Control, b, 6, uint8_t(val)); c.out.push(c.off, Prio::Control, b, 38, 0); };
        if (int(c.p[P::ChMode]) == 0) rpn(ch, 0, range);
        else {
            const int first = int(c.p[P::MpeFirst]) - 1, n = std::min(int(c.p[P::MpeCount]), 16 - first);
            if (first == 1) rpn(0, 6, n);
            for (int i = 0; i < n; ++i) rpn(first + i, 0, range);
        }
    }
    if (c.out.push(c.off, Prio::Control, uint8_t(0xE0 | ch), uint8_t(v & 127), uint8_t(v >> 7))) lastBend[size_t(ch)] = v;
}
bool VoiceEngine::start(const Ctx& c, const Ev& e, int key, int vel, float detune, double endT, uint32_t evId) noexcept {
    const auto tn = tuning::map(key, int(c.p[P::Tuning]), int(c.p[P::TuneRoot]), c.pr);
    const int limit = int(c.p[P::VMode]) == int(VoiceMode::Mono) ? kVoices : int(c.p[P::MaxPoly]);
    while (activeCount() >= limit) { Voice* o = nullptr; for (auto& v : voices) if (v.on && (!o || v.age < o->age)) o = &v; end(c.out, *o, c.off, c.block); }
    const int ch = pickChannel(c);
    for (auto& v : voices) if (v.on && v.ch == ch && v.note == tn.note) end(c.out, v, c.off, c.block);
    Voice* v = nullptr; for (auto& x : voices) if (!x.on) { v = &x; break; }
    if (!v) return false;
    Ev off{}; off.type = EvType::Off; off.t = endT; off.id = evId;
    if (!c.q.push(off)) return false;
    bend(c, ch, tn.cents + e.cents + detune + e.bend * c.p[P::BendRange] * 100.0f);
    if (!muted) {
        if (e.cc >= 0) c.out.push(c.off, Prio::Control, uint8_t(0xB0 | ch), uint8_t(c.p[P::CcNum]), uint8_t(e.cc));
        if (e.press >= 0 && int(c.p[P::AtType]) == 0) c.out.push(c.off, Prio::Control, uint8_t(0xD0 | ch), uint8_t(e.press), 0, 2);
    }
    const uint32_t id = newId();
    if (!muted && !c.out.push(c.off, Prio::On, uint8_t(0x90 | ch), uint8_t(tn.note), uint8_t(clampv(vel, 1, 127)), 3, id)) return false;
    if (!muted && e.press >= 0 && int(c.p[P::AtType]) == 1) c.out.push(c.off, Prio::LateOff, uint8_t(0xA0 | ch), uint8_t(tn.note), uint8_t(e.press));
    *v = Voice{true, id, evId, uint8_t(ch), uint8_t(tn.note), c.t, ++age, c.block, c.off};
    return true;
}
void VoiceEngine::noteOn(const Ctx& c, const Ev& e) noexcept {
    const double endT = c.t + double(e.len);
    const auto mode = VoiceMode(int(c.p[P::VMode]));
    if (mode == VoiceMode::Mono) {
        Voice* cur = nullptr; for (auto& v : voices) if (v.on) cur = &v;
        const auto mm = MonoMode(int(c.p[P::MMode]));
        const uint32_t ev = newId();
        if (cur && mm == MonoMode::Legato && monoEv.key == e.key && monoEv.cents == e.cents && monoEv.bend == e.bend) {
            Ev off{}; off.type = EvType::Off; off.t = endT; off.id = ev;    // same note: just extend it
            if (c.q.push(off)) { cur->evId = ev; monoEv = e; monoEnd = endT; }
            return;
        }
        if (cur && mm == MonoMode::Replace && monoEnd > endT) { if (stackN == int(stack.size())) { std::copy(stack.begin() + 1, stack.end(), stack.begin()); --stackN; } stack[size_t(stackN++)] = {monoEv, monoEnd}; }
        std::array<Voice, kVoices> old = voices;
        if (mm != MonoMode::Legato) for (auto& v : voices) end(c.out, v, c.off, c.block);
        if (start(c, e, e.key, e.vel, 0, endT, ev)) { monoEv = e; monoEnd = endT; }
        if (mm == MonoMode::Legato) for (size_t i = 0; i < voices.size(); ++i) if (old[i].on && voices[i].on && voices[i].outId == old[i].outId) end(c.out, voices[i], c.off, c.block, true);
        return;
    }
    stackN = 0;
    if (mode == VoiceMode::Poly) { start(c, e, e.key, e.vel, 0, endT, newId()); return; }
    const int n = std::min(int(c.p[P::UniVoices]), int(c.p[P::MaxPoly])), oct = int(c.p[P::UniOct]) + 1, per = period(c.p, c.pr);
    std::array<int, kVoices> done{}; int nd = 0;
    for (int i = 0; i < n; ++i) {
        const int key = e.key + (i % oct) * per + ((i / oct) % 3) * int(c.p[P::UniInt]);
        if (int(c.p[P::ChMode]) == 0 && std::find(done.begin(), done.begin() + nd, key) != done.begin() + nd) continue;   // one channel cannot sound the same key twice
        done[size_t(nd++)] = key;
        const float x = n > 1 ? float(i) / float(n - 1) : 0.5f;
        start(c, e, key, iround(e.vel * (1.0f - c.p[P::UniVel] * (n > 1 ? x : 0))), int(c.p[P::ChMode]) ? (2 * x - 1) * c.p[P::UniDetune] : 0.0f, endT, newId());
    }
}
void VoiceEngine::noteOff(const Ctx& c, uint32_t id) noexcept {
    for (auto& v : voices) if (v.on && v.evId == id) {
        end(c.out, v, c.off, c.block);
        while (stackN > 0) { const auto s = stack[size_t(--stackN)]; if (s.end > c.t + 1e-3) { if (start(c, s.e, s.e.key, s.e.vel, 0, s.end, newId())) { monoEv = s.e; monoEnd = s.end; } break; } }
        return;
    }
}
void VoiceEngine::control(const Ctx& c, const Ev& e) noexcept {
    if (muted) return;
    const int ch = int(c.p[P::ChMode]) ? std::max(0, int(c.p[P::MpeFirst]) - 2) : int(c.p[P::Channel]) - 1;
    if (e.ccNum >= 0) c.out.push(c.off, Prio::Control, uint8_t(0xB0 | ch), uint8_t(e.ccNum), uint8_t(e.vel));
    if (e.press >= 0) c.out.push(c.off, Prio::Control, uint8_t(0xD0 | ch), uint8_t(e.press), 0, 2);
}
void VoiceEngine::flush(OutBlock& out, int off, int64_t block) noexcept {
    for (auto& v : voices) end(out, v, off, block);
    stackN = 0;
    for (size_t c = 0; c < 16; ++c) if (lastBend[c] != 8192) { if (!muted) out.push(off, Prio::Control, uint8_t(0xE0 | c), 0, 64); lastBend[c] = 8192; }
}
}
