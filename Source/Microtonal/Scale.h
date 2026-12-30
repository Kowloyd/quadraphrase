#pragma once
#include "../Core/Model.h"
namespace qp::scale {
inline uint16_t mask(int id, const std::array<uint8_t, 12>& user) noexcept {
    static constexpr uint16_t m[] = {0xFFF, 0xAB5, 0x5AD, 0x9AD, 0xAAD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x56B, 0x295, 0x4A9, 0x4E9, 0x555, 0xB6D, 0x5B3, 0x18D};
    if (id == 17) { uint16_t r = 0; for (int i = 0; i < 12; ++i) if (user[size_t(i)]) r |= uint16_t(1 << i); return r ? r : uint16_t(0xFFF); }
    return m[clampv(id, 0, 16)];
}
inline bool has(int pitch, uint16_t m, int root) noexcept { return (m >> (((pitch - root) % 12 + 12) % 12)) & 1; }
// Nearest scale note; ties go down.
inline int quantize(int pitch, uint16_t m, int root) noexcept {
    for (int d = 0; d < 12; ++d) { if (has(pitch - d, m, root)) return pitch - d; if (has(pitch + d, m, root)) return pitch + d; }
    return pitch;
}
inline int move(int pitch, int degrees, uint16_t m, int root) noexcept {
    pitch = quantize(pitch, m, root);
    const int dir = degrees < 0 ? -1 : 1;
    for (int k = std::abs(degrees); k > 0; --k) do pitch += dir; while (!has(pitch, m, root));
    return pitch;
}
// Bring a pitch into [lo, hi] by octaves, then clamp, staying in scale where the range allows it.
inline int fit(int p, int lo, int hi, uint16_t m, int root) noexcept {
    if (lo > hi) std::swap(lo, hi);
    while (p > hi && p - 12 >= lo) p -= 12;
    while (p < lo && p + 12 <= hi) p += 12;
    p = clampv(p, lo, hi);
    if (has(p, m, root)) return p;
    for (int d = 1; d < 12; ++d) { if (p - d >= lo && has(p - d, m, root)) return p - d; if (p + d <= hi && has(p + d, m, root)) return p + d; }
    return p;
}
}
