#pragma once
#include "../Source/SequencerEngine/Engine.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
struct TestCase { const char* name; void (*fn)(); };
inline std::vector<TestCase>& tests() { static std::vector<TestCase> t; return t; }
inline int& fails() { static int f = 0; return f; }
struct Reg { Reg(const char* n, void (*f)()) { tests().push_back({n, f}); } };
#define TEST(id, name) static void id(); static Reg reg_##id(name, id); static void id()
#define CHECK(c) do { if (!(c)) { ++fails(); std::printf("    FAILED %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define EQ(a, b) do { const auto va = (a); const auto vb = (b); if (!(va == vb)) { ++fails(); std::printf("    FAILED %s:%d  %s == %s (%g vs %g)\n", __FILE__, __LINE__, #a, #b, double(va), double(vb)); } } while (0)
#define NEAR(a, b, e) do { const double va = double(a), vb = double(b); if (!(std::abs(va - vb) <= (e))) { ++fails(); std::printf("    FAILED %s:%d  %s ~ %s (%g vs %g)\n", __FILE__, __LINE__, #a, #b, va, vb); } } while (0)
struct Msg { int64_t at; uint8_t b0, b1, b2; int st() const { return b0 & 0xF0; } int ch() const { return (b0 & 15) + 1; } bool on() const { return st() == 0x90 && b2; } bool off() const { return st() == 0x80; } bool operator==(const Msg& o) const { return at == o.at && b0 == o.b0 && b1 == o.b1 && b2 == o.b2; } };
// Simulated host. Checks note on/off pairing on everything that comes out.
struct Host {
    std::unique_ptr<qp::Project> p = std::make_unique<qp::Project>(); std::unique_ptr<qp::Engine> e = std::make_unique<qp::Engine>();
    double sr = 48000, bpm = 120, ppq = 0; int block = 256; int64_t at = 0; bool playing = true, hostPos = true, loop = false; double ls = 0, le = 0; int tsN = 4, tsD = 4; bool clockOut = false, panicNext = false;
    std::vector<Msg> out; std::vector<qp::MidiIn> in; int sounding[16][128] = {}; int doubleOn = 0, strayOff = 0; int64_t lastAt = 0; int disorder = 0;
    explicit Host(double r = 48000, int b = 256) : sr(r), block(b) { for (auto& q : p->seq) q.params[qp::P::Enabled] = 0; e->prepare(sr); e->setProject(p.get()); }
    auto sink() { return [this](int off, uint8_t a, uint8_t b, uint8_t c, int) { Msg m{at + off, a, b, c}; if (m.at < lastAt) ++disorder; lastAt = m.at; out.push_back(m); int& s = sounding[a & 15][b & 127]; if (m.st() == 0x90) { if (s) ++doubleOn; s = 1; } else if (m.st() == 0x80) { if (!s) ++strayOff; s = 0; } }; }
    void step(int n) { qp::BlockInfo b; b.numSamples = n; b.playing = playing; b.ppq = ppq; b.bpm = bpm; b.hostPosition = hostPos; b.looping = loop; b.loopStart = ls; b.loopEnd = le; b.tsNum = tsN; b.tsDen = tsD; b.clockOut = clockOut; b.panic = panicNext; panicNext = false;
        e->process(b, in.data(), int(in.size()), sink()); in.clear(); at += n; if (playing) { ppq += n * bpm / 60 / sr; if (loop && ppq >= le - 1e-9) ppq = ls + (ppq - le); } }
    void run(double beats) { int64_t n = std::llround(beats * 60 / bpm * sr); while (n > 0) { const int k = int(std::min<int64_t>(n, block)); step(k); n -= k; } }
    void stop() { playing = false; step(block); }
    int stuck() const { int n = 0; for (auto& c : sounding) for (int k : c) n += k; return n; }
    std::vector<Msg> ons(int ch = 0) const { std::vector<Msg> v; for (auto& m : out) if (m.on() && (!ch || m.ch() == ch)) v.push_back(m); return v; }
    std::vector<int> notes(int ch = 0) const { std::vector<int> v; for (auto& m : ons(ch)) v.push_back(m.b1); return v; }
    void clean() { CHECK(doubleOn == 0); CHECK(strayOff == 0); CHECK(stuck() == 0); CHECK(disorder == 0); }
};
// One active note per step: 60, 61, 62 ...
inline qp::ParamArray& ramp(Host& h, int s = 0, int len = 8, int first = 60, int pat = 0) {
    auto& q = h.p->seq[size_t(s)]; q.params[qp::P::Enabled] = 1; auto& pt = q.patterns[size_t(pat)]; pt.length = uint8_t(len);
    for (int i = 0; i < len; ++i) { auto& st = pt.steps[size_t(i)]; st.active = 1; st.v[0].pitch = uint8_t(first + i); } return q.params; }
