#include "Serializer.h"
#include <cstring>
namespace qp::io {
namespace {
constexpr uint32_t kMagic = 0x44415551, kVersion = 1;     // "QUAD"
struct Writer {
    Bytes b;
    static constexpr bool reading = false;
    void u8(uint8_t v) { b.push_back(v); }
    template <class T> void num(T v) { static_assert(std::is_arithmetic_v<T>); uint64_t u = 0; std::memcpy(&u, &v, sizeof(T)); for (size_t i = 0; i < sizeof(T); ++i) u8(uint8_t(u >> (8 * i))); }
    template <class T> void operator()(T& v) { if constexpr (std::is_enum_v<T>) num(std::underlying_type_t<T>(v)); else num(v); }
    void str(const std::string& s) { num(uint16_t(s.size())); for (char c : s) u8(uint8_t(c)); }
};
struct Reader {
    const Bytes& b; size_t p = 0; bool ok = true;
    static constexpr bool reading = true;
    template <class T> T num() { if (p + sizeof(T) > b.size()) { ok = false; return T{}; } uint64_t u = 0; for (size_t i = 0; i < sizeof(T); ++i) u |= uint64_t(b[p++]) << (8 * i); T v; std::memcpy(&v, &u, sizeof(T)); return v; }
    template <class T> void operator()(T& v) { if constexpr (std::is_enum_v<T>) v = T(num<std::underlying_type_t<T>>()); else v = num<T>(); }
    std::string str() { const auto n = num<uint16_t>(); if (!ok || p + n > b.size()) { ok = false; return {}; } std::string s(b.begin() + long(p), b.begin() + long(p + n)); p += n; return s; }
};
template <class A> void visit(A& a, StepVoice& v) { a(v.on); a(v.pitch); a(v.vel); a(v.cc); a(v.press); a(v.dur); a(v.gate); a(v.bend); }
template <class A> void visit(A& a, Step& s) {
    a(s.active); a(s.ratchet); a(s.accent); a(s.tie); a(s.skip); a(s.repeat); a(s.cond); a(s.noteShift); a(s.octShift); a(s.ccNum); a(s.ccVal); a(s.press); a(s.prob); a(s.timing); a(s.bend);
    uint16_t m = 0;     // which voices are stored
    if constexpr (!A::reading) for (size_t i = 0; i < kVoices; ++i) { Writer x, y; StepVoice d; visit(x, s.v[i]); visit(y, d); if (x.b != y.b) m |= uint16_t(1u << i); }
    a(m);
    if constexpr (A::reading) s.v.fill(StepVoice{});
    for (size_t i = 0; i < kVoices; ++i) if (m & (1u << i)) visit(a, s.v[i]);
}
float fin(float v, float lo, float hi, float d) { return v == v ? clampv(v, lo, hi) : d; }
void sane(Step& s) {
    s.ratchet = clampv<uint8_t>(s.ratchet, 1, kMaxRatchet); s.repeat = clampv<uint8_t>(s.repeat, 1, kMaxRepeat); if (s.cond >= Condition::Count) s.cond = Condition::Always;
    s.ccNum = clampv<int8_t>(s.ccNum, -1, 119); s.ccVal &= 127; s.press = clampv<int8_t>(s.press, -1, 127); s.octShift = clampv<int8_t>(s.octShift, -8, 8);
    s.prob = fin(s.prob, 0, 1, 1); s.timing = fin(s.timing, -0.5f, 0.5f, 0); s.bend = fin(s.bend, -1, 1, 0);
    for (auto& v : s.v) { v.pitch &= 127; v.vel &= 127; v.cc = clampv<int8_t>(v.cc, -1, 127); v.press = clampv<int8_t>(v.press, -1, 127); v.dur = fin(v.dur, 0.02f, 64, 1); v.gate = fin(v.gate, 0.01f, 2, 0.5f); v.bend = fin(v.bend, -1, 1, 0); }
}
void params(Writer& w, const ParamArray& p) { w.num(uint16_t(P::Count)); for (size_t i = 0; i < P::Count; ++i) { w.str(kParams[i].id); w.num(p[i]); } }
void params(Reader& r, ParamArray& p) { p = defaultParams(); const int n = r.num<uint16_t>(); for (int i = 0; i < n && r.ok; ++i) { const auto id = r.str(); const float v = r.num<float>(); if (const int k = findParam(id.c_str()); k >= 0) p[size_t(k)] = sanitize(k, v); } }
bool fresh(const Step& s) { Writer x, y; Step a = s, d; visit(x, a); visit(y, d); return x.b == y.b; }
template <class A> void misc(A& a, Project& p) {
    for (auto& c : p.mods) { a(c.on); a(c.srcSeq); a(c.srcKind); a(c.dstSeq); a(c.polarity); a(c.curve); a(c.amount); a(c.slew);
        if constexpr (A::reading) { c.srcParam = int16_t(std::max(0, findParam(a.str().c_str()))); const int d = findParam(a.str().c_str()); if (d < 0) c.on = 0; c.dstParam = int16_t(std::max(0, d)); c.srcSeq &= 3; c.dstSeq &= 3; c.amount = fin(c.amount, -1, 1, 0); c.slew = fin(c.slew, 0, 10, 0); }
        else { a.str(kParams[size_t(clampv<int>(c.srcParam, 0, P::Count - 1))].id); a.str(kParams[size_t(clampv<int>(c.dstParam, 0, P::Count - 1))].id); } }
    for (auto& x : p.userScale) a(x);
    for (auto& x : p.centsOffset) { a(x); if constexpr (A::reading) x = fin(x, -1200, 1200, 0); }
    a(p.userTuningLen); for (auto& x : p.userTuning) { a(x); if constexpr (A::reading) x = fin(x, -12000, 12000, 0); }
    if constexpr (A::reading) p.userTuningLen = clampv<uint8_t>(p.userTuningLen, 1, 64);
}
template <class A> void seqMisc(A& a, Sequencer& q) {
    a(q.chainLen); for (auto& c : q.chain) { a(c.pattern); a(c.repeats); a(c.weight); a(c.cond); }
    a(q.arpOrderLen); for (auto& x : q.arpOrder) a(x);
    a(q.arpIntervalLen); for (auto& x : q.arpIntervals) a(x);
    auto& c = q.clip; a(c.stage); a(c.pattern); a(c.count); a(c.length);
    if constexpr (A::reading) { c.count = clampv(c.count, 0, Clip::kMax); if (c.stage > FreezeStage::Sequencer || !(c.length > 0)) { c.stage = FreezeStage::None; c.length = 0; }
        q.chainLen = clampv<uint8_t>(q.chainLen, 1, kChain); q.arpOrderLen = clampv<uint8_t>(q.arpOrderLen, 1, 16); q.arpIntervalLen = clampv<uint8_t>(q.arpIntervalLen, 1, 8);
        for (auto& e : q.chain) { e.pattern &= 15; e.repeats = std::max<uint8_t>(1, e.repeats); if (e.cond >= Condition::Count) e.cond = Condition::Always; } }
    for (int i = 0; i < c.count; ++i) { auto& n = c.notes[size_t(i)]; a(n.t); a(n.len); a(n.pitch); a(n.vel); a(n.cents); a(n.bend); a(n.cc); a(n.press); if constexpr (A::reading) { n.t = fin(n.t, 0, 1e6f, 0); n.len = fin(n.len, 0, 1e4f, 0.1f); n.vel &= 127; n.cents = fin(n.cents, -1200, 1200, 0); n.bend = fin(n.bend, -1, 1, 0); } }
}
void put(Writer& w, const Project& src) {
    auto p = std::make_unique<Project>(src);
    for (auto& q : p->seq) {
        params(w, q.params); seqMisc(w, q);
        for (auto& pat : q.patterns) { w(pat.length); w(pat.locked); if (pat.locked) params(w, pat.params); uint64_t m = 0; for (size_t i = 0; i < kSteps; ++i) if (!fresh(pat.steps[i])) m |= 1ull << i; w.num(m); for (size_t i = 0; i < kSteps; ++i) if ((m >> i) & 1) visit(w, pat.steps[i]); }
    }
    misc(w, *p);
}
bool get(Reader& r, Project& p) {
    for (auto& q : p.seq) {
        params(r, q.params); seqMisc(r, q);
        for (auto& pat : q.patterns) { r(pat.length); r(pat.locked); pat.length = clampv<uint8_t>(pat.length, kMinSteps, kSteps); if (pat.locked) params(r, pat.params); else pat.params = defaultParams(); const auto m = r.num<uint64_t>(); for (size_t i = 0; i < kSteps; ++i) { pat.steps[i] = Step{}; if ((m >> i) & 1) { visit(r, pat.steps[i]); sane(pat.steps[i]); } } if (!r.ok) return false; }
    }
    misc(r, p); return r.ok;
}
}
Bytes save(const State& s) {
    Writer w; w.num(kMagic); w.num(kVersion); w.str(s.presetName); w.num(int32_t(s.sceneMode)); w.num(int32_t(s.sceneBars)); put(w, s.project);
    uint32_t m = 0; for (size_t i = 0; i < kScenes; ++i) if (s.scenes[i]) m |= 1u << i;
    w.num(m); for (size_t i = 0; i < kScenes; ++i) if (s.scenes[i]) { w.str(s.sceneNames[i]); put(w, *s.scenes[i]); }
    return std::move(w.b);
}
bool load(const Bytes& b, State& out) {
    Reader r{b}; if (r.num<uint32_t>() != kMagic) return false; if (r.num<uint32_t>() != kVersion) return false;
    const auto name = r.str(); const int mode = clampv(r.num<int32_t>(), 0, 4), bars = clampv(r.num<int32_t>(), 1, 64);
    auto p = std::make_unique<Project>(); if (!get(r, *p)) return false;
    std::array<std::unique_ptr<Project>, kScenes> sc; std::array<std::string, kScenes> names;
    const auto m = r.num<uint32_t>();
    for (size_t i = 0; i < kScenes; ++i) if ((m >> i) & 1) { names[i] = r.str(); sc[i] = std::make_unique<Project>(); if (!get(r, *sc[i])) return false; }
    if (!r.ok) return false;
    out.project = *p; out.scenes = std::move(sc); out.sceneNames = std::move(names); out.sceneMode = mode; out.sceneBars = bars; out.presetName = name; return true;
}
Bytes saveProject(const Project& p) { Writer w; w.num(kMagic); w.num(kVersion); put(w, p); return std::move(w.b); }
bool loadProject(const Bytes& b, Project& out) { Reader r{b}; if (r.num<uint32_t>() != kMagic || r.num<uint32_t>() != kVersion) return false; auto p = std::make_unique<Project>(); if (!get(r, *p)) return false; out = *p; return true; }
}
