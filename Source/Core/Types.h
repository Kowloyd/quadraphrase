#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
namespace qp {
inline constexpr int kSeqs = 4, kPatterns = 16, kSteps = 64, kMinSteps = 2, kVoices = 16;
inline constexpr int kScenes = 32, kMods = 32, kChain = 16, kMaxRepeat = 8, kMaxRatchet = 16;
inline constexpr int kMaxOrder = kSteps * 2 * kMaxRepeat;
enum class Condition : uint8_t { Always, Every2, Every3, Every4, First, Last, Fill, NotFill, LatchedProb, Count };
enum class Direction { Forward, Reverse, PingPong, Random, Brownian, Pendulum, Rotate, RandomStart };
enum class PingEnds { Single, RepeatBoth, RepeatFirst, RepeatLast };
enum class SyncMode { Daw, Independent, Ratio };
enum class VoiceMode { Mono, Poly, Unison };
enum class MonoMode { Legato, Retrigger, Replace };
enum class ArpRoute { SequencerOnly, ArpOnly, Hybrid };
enum class ArpType { Up, Down, UpDown, UpDownRepeat, Random, AsPlayed, AsPlayedPoly, RandomWalk, Brownian, Shuffle, OctaveCycle, RandomOctave,
    IntervalSeq, PatternDir, WeightedRandom, Custom };
enum class HoldMode { NextChord, Forever, PatternChange, SceneChange };
enum class ChainMode { Off, Sequential, Manual, Random, Weighted, Conditional, Loop, OneShot };
enum class SwitchQuant { Immediate, Beat, Bar, Cycle };
enum class SceneSwitch { Immediate, NextBar, NextCycle, Quantized, Morph };
enum class FreezeStage : uint8_t { None, Generated, Pattern, Arp, Sequencer };
enum class MorphMode { Manual, Continuous, Quantized, Random };
template <class T> T clampv(T v, T lo, T hi) noexcept { return v < lo ? lo : (hi < v ? hi : v); }
inline int iround(double v) noexcept { return int(std::lround(v)); }
}
