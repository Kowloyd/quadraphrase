#pragma once
#include "Params.h"
#include <type_traits>
// The complete musical state. Everything here is fixed-size and trivially copyable, so a
// snapshot is a plain copy and the audio thread never allocates.
namespace qp {
struct StepVoice {
    uint8_t on = 0, pitch = 60, vel = 100;
    int8_t cc = -1, press = -1;   // -1 = none
    float dur = 1.0f;             // in steps
    float gate = 0.5f;            // fraction of dur
    float bend = 0.0f;            // -1..1 of bend range
};
struct Step {
    uint8_t active = 0, ratchet = 1, accent = 0, tie = 0, skip = 0, repeat = 1;
    Condition cond = Condition::Always;
    int8_t noteShift = 0, octShift = 0;
    int8_t ccNum = -1; uint8_t ccVal = 0;
    int8_t press = -1;
    float prob = 1.0f, timing = 0.0f /* -0.5..0.5 step */, bend = 0.0f;
    std::array<StepVoice, kVoices> v{};
    Step() { v[0].on = 1; }
};
struct Pattern {
    uint8_t length = 16;
    uint8_t locked = 0;           // when set, `params` replaces the live values of lockable parameters
    std::array<Step, kSteps> steps{};
    ParamArray params = defaultParams();
};
struct ChainEntry { uint8_t pattern = 0, repeats = 1, weight = 50; Condition cond = Condition::Always; };
struct ClipNote { float t, len; int16_t pitch; uint8_t vel; float cents, bend; int8_t cc, press; };
struct Clip {                     // frozen material
    static constexpr int kMax = 1024;
    FreezeStage stage = FreezeStage::None;
    uint8_t pattern = 0;
    int32_t count = 0;
    double length = 0;            // quarter notes in the sequencer's own clock
    std::array<ClipNote, kMax> notes{};
};
struct Sequencer {
    ParamArray params = defaultParams();
    std::array<Pattern, kPatterns> patterns{};
    std::array<ChainEntry, kChain> chain{};
    uint8_t chainLen = 1;
    std::array<uint8_t, 16> arpOrder{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    uint8_t arpOrderLen = 4;
    std::array<int8_t, 8> arpIntervals{2, -1, 2, -1, 2, -1, 2, -1};
    uint8_t arpIntervalLen = 2;
    Clip clip;
};
struct ModConn {
    uint8_t on = 0, srcSeq = 0, srcKind = 0, dstSeq = 0, polarity = 0, curve = 0;
    int16_t srcParam = 0, dstParam = P::Transpose;
    float amount = 0.0f, slew = 0.0f;   // slew in seconds
};
struct Project {
    std::array<Sequencer, kSeqs> seq{};
    std::array<ModConn, kMods> mods{};
    std::array<uint8_t, 12> userScale{1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
    std::array<float, 12> centsOffset{};          // added per pitch class (12-TET) or degree % 12
    std::array<float, 64> userTuning{};           // cents of degree i+1; the last one is the period
    uint8_t userTuningLen = 12;
    Project() { for (size_t i = 0; i < 64; ++i) userTuning[i] = float(i + 1) * 100.0f;
                for (size_t s = 0; s < kSeqs; ++s) { seq[s].params[P::Channel] = float(s + 1); seq[s].params[P::Seed] = float(s + 1); } }
};
static_assert(std::is_trivially_copyable_v<Project>);
}
