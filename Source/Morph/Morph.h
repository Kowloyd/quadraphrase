#pragma once
#include "../Core/Model.h"
namespace qp::morph {
inline float curve(float a, float c) noexcept { return c == 0 ? a : (c > 0 ? std::pow(a, 1 + 4 * c) : 1 - std::pow(1 - a, 1 - 4 * c)); }
// Continuous values interpolate. Discrete values switch at `flip` (0.5, or a per-step random
// threshold). A voice present on one side only fades in or out by velocity.
Step blend(const Step& a, const Step& b, float amt, float flip = 0.5f) noexcept;
}
