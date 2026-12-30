#pragma once
#include <cstdint>
// Stateless, hash-based randomness. Every random decision is a pure function of
// (seed, index, salt), so playback is repeatable and can be located to any position.
namespace qp::rng {
constexpr uint64_t mix(uint64_t x) noexcept {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}
constexpr uint64_t hash(uint64_t seed, int64_t index, uint32_t salt) noexcept {
    return mix(mix(seed ^ (uint64_t(salt) << 40)) + uint64_t(index));
}
// [0, 1)
inline float uni(uint64_t seed, int64_t i, uint32_t salt) noexcept { return float(hash(seed, i, salt) >> 40) * (1.0f / 16777216.0f); }
// [-1, 1)
inline float bi(uint64_t seed, int64_t i, uint32_t salt) noexcept { return uni(seed, i, salt) * 2.0f - 1.0f; }
// [0, n)
inline int range(uint64_t seed, int64_t i, uint32_t salt, int n) noexcept { return n <= 1 ? 0 : int(hash(seed, i, salt) % uint64_t(n)); }
enum Salt : uint32_t { Dir = 1, DirStart, Prob, LatchedProb, Chain, Arp, ArpOct, ArpProb, ArpHum, ArpShuffle, HumTime, HumVel, HumDur, HumPitch,
    Drift, GenDensity, GenPitch, GenVel, GenDur, GenTime, GenDir, GenVoice, GenInsert, GenDelete, GenReplace, Mutate, MutateKind, Sto, Markov, Brown,
    Walk, Fractal, CA, MetricProb, MorphRnd, MorphAmt, ModRnd };
}
