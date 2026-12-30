#include "FactoryPresets.h"
#include <initializer_list>
namespace qp::factory {
namespace {
struct B {
    Project& p;
    ParamArray& on(int s) { for (int i = 0; i < kSeqs; ++i) if (i == s) p.seq[size_t(i)].params[P::Enabled] = 1; return p.seq[size_t(s)].params; }
    // Notes in order; -1 is a rest.
    void line(int s, std::initializer_list<int> n, int pat = 0, int vel = 100, float gate = 0.5f) { auto& t = p.seq[size_t(s)].patterns[size_t(pat)]; t.length = uint8_t(n.size()); size_t i = 0; for (int k : n) { auto& st = t.steps[i++]; st = Step{}; if (k >= 0) { st.active = 1; st.v[0].pitch = uint8_t(k); } st.v[0].vel = uint8_t(vel); st.v[0].gate = gate; } }
    void chord(int s, int step, std::initializer_list<int> n, float dur, int pat = 0, int vel = 85) { auto& st = p.seq[size_t(s)].patterns[size_t(pat)].steps[size_t(step)]; st.active = 1; size_t i = 0; for (int k : n) { auto& v = st.v[i++]; v.on = 1; v.pitch = uint8_t(k); v.dur = dur; v.gate = 0.95f; v.vel = uint8_t(vel); } }
    void mod(int slot, int ss, int kind, int ds, int dp, float amt, int pol = 0, float slew = 0) { auto& m = p.mods[size_t(slot)]; m = {}; m.on = 1; m.srcSeq = uint8_t(ss); m.srcKind = uint8_t(kind); m.dstSeq = uint8_t(ds); m.dstParam = int16_t(dp); m.amount = amt; m.polarity = uint8_t(pol); m.slew = slew; }
};
const char* names[] = {"Init", "Juno Chord Arp", "Four Against Five", "Euclidean Engine", "Markov Garden", "Cellular Bass", "Fractal Bells", "Acid Mono", "Phase Drift", "Cross-Mod Machine", "19-TET Lattice", "Ratchet Storm", "Morphing Pads"};
}
int count() { return int(std::size(names)); }
const char* name(int i) { return names[clampv(i, 0, count() - 1)]; }
std::unique_ptr<Project> make(int idx) {
    auto pj = std::make_unique<Project>(); B b{*pj};
    for (auto& q : pj->seq) q.params[P::Enabled] = 0;
    switch (idx) {
        case 1: { auto& p = b.on(0); p[P::ArpMode] = 2; p[P::ArpType] = 2; p[P::ArpRange] = 2; p[P::ArpGate] = .6f; b.p.seq[0].patterns[0].length = 32; b.chord(0, 0, {57, 60, 64}, 16); b.chord(0, 16, {53, 57, 60}, 8); b.chord(0, 24, {55, 59, 62}, 8); b.on(1); b.line(1, {33, -1, -1, 33, -1, -1, 33, -1, 29, -1, -1, 29, 31, -1, 31, -1}); break; }
        case 2: { b.on(0); b.line(0, {48, 55, 60, 63}); auto& q = b.on(1); b.line(1, {72, 75, 79, 82, 84}); q[P::Sync] = 2; q[P::RatioNum] = 5; q[P::RatioDen] = 4; auto& r = b.on(2); b.line(2, {36, -1, -1, 36, -1, 43, -1}); r[P::Tup] = 0; auto& t = b.on(3); b.line(3, {67, -1, 70}); t[P::Tup] = 2; break; }
        case 3: { const int k[] = {4, 7, 5, 11}, l[] = {16, 16, 13, 24}, n[] = {36, 42, 48, 63}; for (int s = 0; s < 4; ++s) { auto& p = b.on(s); b.line(s, {n[s], n[s]}); p[P::GenOn] = p[P::EucOn] = 1; p[P::EucPulses] = float(k[s]); p[P::EucLen] = float(l[s]); p[P::EucRot] = float(s * 2); p[P::HVel] = .3f; } break; }
        case 4: { auto& p = b.on(0); b.line(0, {60, 62, 64, 67, 69, 67, 64, 62, 60, 64, 67, 72, 69, 67, 64, 60}); p[P::GenOn] = p[P::MkOn] = p[P::PsOn] = 1; p[P::MkTemp] = .25f; p[P::Scale] = 10; p[P::HTime] = .2f; auto& q = b.on(1); b.line(1, {48, -1, -1, 43, -1, -1, 45, -1}, 0, 80, .9f); q[P::Div] = 3; q[P::GenOn] = q[P::RwOn] = 1; q[P::RwRange] = 4; q[P::Scale] = 10; break; }
        case 5: { auto& p = b.on(0); b.line(0, {33, 33, 36, 33, 40, 33, 38, 36}); p[P::VMode] = 0; p[P::GenOn] = p[P::CaOn] = 1; p[P::CaRule] = 90; p[P::Scale] = 11; p[P::Root] = 9; break; }
        case 6: { auto& p = b.on(0); b.line(0, {72, 72, 72, 72, 72, 72, 72, 72}, 0, 80, 1.5f); p[P::GenOn] = p[P::FrOn] = p[P::StoOn] = 1; p[P::FrAmt] = 10; p[P::StoDensity] = .45f; p[P::Scale] = 16; p[P::HTime] = .3f; auto& q = b.on(1); b.line(1, {48, 48, 48, 48}, 0, 70, .95f); q[P::Div] = 1; q[P::GenOn] = q[P::FrOn] = 1; q[P::FrAmt] = 5; q[P::Scale] = 16; break; }
        case 7: { auto& p = b.on(0); b.line(0, {36, 36, 48, 36, 39, 36, 46, 48, 36, 36, 34, 36, 51, 48, 39, 41}); p[P::VMode] = 0; p[P::Swing] = .15f; auto& s = b.p.seq[0].patterns[0].steps; for (size_t i : {2u, 6u, 11u}) { s[i].v[0].gate = 1.1f; } for (size_t i : {0u, 6u, 12u}) s[i].accent = 1; s[15].ratchet = 3; s[13].cond = Condition::Every2; break; }
        case 8: { for (int s = 0; s < 4; ++s) { auto& p = b.on(s); b.line(s, {64, 66, 71, 73, 74, 66, 64, 73, 71, 66, 74, 73}); p[P::Sync] = 1; p[P::Bpm] = 120 + float(s) * .4f; p[P::VelScale] = .8f; p[P::Octave] = s == 3 ? -1.f : 0.f; } break; }
        case 9: { for (int s = 0; s < 4; ++s) b.on(s); b.line(0, {48, 51, 55, 58, 60}); b.line(1, {60, 63, 67}); b.line(2, {72, -1, 75, 79, -1, 70, 67}); b.line(3, {36, -1, 36, -1, 43, 36}); for (auto& q : b.p.seq) { q.params[P::Scale] = 5; q.params[P::GenOn] = 0; } b.mod(0, 0, 3, 1, P::Transpose, .12f, 2); b.mod(1, 1, 5, 2, P::Ratchet, .2f); b.mod(2, 3, 0, 0, P::GateScale, .4f, 0, .1f); b.mod(3, 2, 10, 3, P::Prob, -.4f); break; }
        case 10: { auto& p = b.on(0); b.line(0, {60, 65, 71, 76, 79, 76, 71, 65}, 0, 90, .9f); p[P::Tuning] = 1; p[P::ChMode] = 1; auto& q = b.on(1); b.line(1, {41, -1, -1, 46, -1, -1}, 0, 80, .95f); q[P::Tuning] = 1; q[P::Div] = 3; q[P::ChMode] = 0; q[P::VMode] = 0; q[P::Channel] = 1; break; }
        case 11: { auto& p = b.on(0); b.line(0, {60, 60, 63, 60, 67, 60, 65, 63}); p[P::VelDecay] = .35f; p[P::GateDecay] = .2f; auto& s = b.p.seq[0].patterns[0].steps; const int r[] = {1, 4, 1, 3, 1, 6, 2, 8}; for (size_t i = 0; i < 8; ++i) { s[i].ratchet = uint8_t(r[i]); s[i].prob = i & 1 ? .6f : 1; } break; }
        case 12: { auto& p = b.on(0); p[P::Div] = 2; auto& q = b.p.seq[0]; q.patterns[0].length = 8; q.patterns[1].length = 8; b.chord(0, 0, {48, 55, 60, 64}, 4); b.chord(0, 4, {45, 52, 57, 60}, 4); b.chord(0, 0, {53, 57, 64, 69}, 4, 1); b.chord(0, 4, {50, 57, 62, 65}, 4, 1); p[P::MorphOn] = 1; p[P::MorphMode] = 1; p[P::MorphSpeed] = 8; p[P::Scale] = 1; break; }
        default: { b.on(0); b.line(0, {60, -1, 63, -1, 67, -1, 63, -1, 70, -1, 67, -1, 63, -1, 60, 58}); for (int s = 1; s < 4; ++s) b.on(s); break; }
    }
    return pj;
}
}
