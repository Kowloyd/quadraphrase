#pragma once
#include "../Core/Model.h"
namespace qp {
enum class ModSrc : uint8_t { StepTrigger, StepPitch, StepVelocity, StepPosition, PatternIndex, StepRandom, ArpTrigger, ArpPitch, ArpVelocity, BeatPhase, BarPhase, GateOpen, Parameter, Count };
using ModSources = std::array<std::array<float, size_t(ModSrc::Count)>, kSeqs>;
// Evaluated on a fixed control grid. Every connection reads the sources and effective parameters
// committed at the *previous* tick and is applied in slot order, then clamped to the parameter
// range. Feedback between sequencers therefore has one tick of delay and stays bounded.
class ModMatrix {
public:
    void reset() noexcept { state.fill(0); primed = false; }
    // base: unmodulated values; eff: in = previous tick, out = this tick.
    void tick(const Project&, const std::array<ParamArray, kSeqs>& base, std::array<ParamArray, kSeqs>& eff, const ModSources&, double dt) noexcept;
    static float shape(float x, int polarity, int curve) noexcept;
private: std::array<float, kMods> state{}; bool primed = false;
};
}
