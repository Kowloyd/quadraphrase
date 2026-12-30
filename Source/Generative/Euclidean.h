#pragma once
#include "GenTypes.h"
namespace qp::gen {
struct Euclidean { // k pulses spread as evenly as possible over n steps
    static bool pulse(int64_t i, int k, int n, int rot) noexcept { n = std::max(1, n); k = clampv(k, 0, n); return ((((i + rot) % n + n) % n) * k) % n < k; }
};
}
