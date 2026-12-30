#pragma once
#include "../Core/Model.h"
#include "../Microtonal/Scale.h"
#include "../Utilities/Rng.h"
namespace qp {
struct GenNote { int key = 60; float vel = 100, dur = 1, gate = 0.5f, bend = 0, cents = 0; int cc = -1, press = -1; };
struct StepOut { bool trig = false; int n = 0; std::array<GenNote, kVoices> v{}; float timing = 0; };
// Everything a generator may read. `g` counts steps (wrapped by Loop Steps when that is set);
// `local` is g within a 256-step epoch, which bounds how far stateful generators must replay
// after a jump. `seed` already includes the epoch.
struct GenCtx { const ParamArray& p; uint64_t seed; int64_t g; int local; int64_t cycle; int stepIdx, len; uint16_t mask; int root; };
inline constexpr int kGenEpoch = 256;
// Replays a one-step recurrence so that the state depends only on (seed, local).
class Replay {
public:
    template <class Reset, class Advance> void to(uint64_t seed, int local, Reset reset, Advance advance) noexcept {
        if (seed != lastSeed || local < at || at < 0) { reset(); at = 0; lastSeed = seed; }
        while (at < local) advance(++at);
    }
    void invalidate() noexcept { at = -1; }
private: uint64_t lastSeed = 0; int at = -1;
};
}
