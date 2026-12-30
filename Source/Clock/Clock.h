#pragma once
#include "../Core/Types.h"
namespace qp::clock {
// Length in quarter notes of a division index (0 = 1/1 .. 6 = 1/64) with a tuplet modifier.
inline double divisionPpq(int div, int tup) noexcept {
    static constexpr double mod[] = {1.0, 1.5, 2.0 / 3.0, 4.0 / 5.0, 4.0 / 7.0};
    return 4.0 / double(1 << clampv(div, 0, 6)) * mod[clampv(tup, 0, 4)];
}
inline double barPpq(int num, int denIndex) noexcept { return double(num) * 4.0 / double(1 << clampv(denIndex, 0, 5)); }
inline double beatPpq(int denIndex) noexcept { return 4.0 / double(1 << clampv(denIndex, 0, 5)); }
struct GrooveStep { float time, vel; };
// Offsets in steps and velocity multipliers, over a 4-step cell pair.
inline GrooveStep groove(int g, int64_t n) noexcept {
    static constexpr GrooveStep t[7][8] = {
        {{0,1},{0,1},{0,1},{0,1},{0,1},{0,1},{0,1},{0,1}},
        {{0,1.05f},{.12f,.88f},{0,.97f},{.12f,.86f},{0,1.02f},{.12f,.88f},{0,.97f},{.12f,.9f}},
        {{0,1.1f},{.30f,.8f},{0,.95f},{.30f,.78f},{0,1.05f},{.30f,.8f},{0,.95f},{.30f,.84f}},
        {{.04f,1},{.12f,.9f},{.10f,.96f},{.14f,.88f},{.04f,1.05f},{.12f,.9f},{.10f,.96f},{.14f,.9f}},
        {{0,1.05f},{-.08f,.92f},{-.05f,1},{-.10f,.9f},{0,1.02f},{-.08f,.92f},{-.05f,1},{-.10f,.95f}},
        {{0,1.1f},{-.06f,.8f},{-.10f,.75f},{-.04f,1.05f},{0,1.0f},{-.06f,.8f},{-.10f,.75f},{-.04f,1.05f}},
        {{0,1.1f},{.22f,.72f},{.05f,.98f},{.26f,.7f},{-.03f,1.12f},{.20f,.75f},{.05f,.92f},{.28f,.82f}}};
    return t[clampv(g, 0, 6)][size_t(n & 7)];
}
}
