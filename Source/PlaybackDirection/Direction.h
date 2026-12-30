#pragma once
#include "../Core/Model.h"
#include "../Utilities/Rng.h"
#include <utility>
namespace qp {
struct PlayOrder { std::array<uint8_t, kMaxOrder> idx{}; int len = 0; };
struct DirConfig { Direction dir; PingEnds ends; int rotate; uint64_t seed; };
// Builds the visiting order of one pattern cycle: skipped steps are removed, repeated steps
// are expanded. Length never depends on `cycle`, which is what makes locating exact.
template <class GetFlags> // GetFlags(i) -> pair{skip, repeat}
void buildOrder(PlayOrder& o, int length, const DirConfig& c, int64_t cycle, GetFlags&& flags) noexcept {
    std::array<uint8_t, kSteps> s{}, rep{};
    int n = 0;
    length = clampv(length, 1, kSteps);
    for (int i = 0; i < length; ++i) { const auto f = flags(i); rep[size_t(i)] = uint8_t(clampv<int>(f.second, 1, kMaxRepeat)); if (!f.first) s[size_t(n++)] = uint8_t(i); }
    o.len = 0;
    if (!n) { o.idx[0] = 0xFF; o.len = 1; return; }   // everything skipped: one silent step
    auto put = [&](int k) { const uint8_t i = s[size_t(k)]; for (int r = 0; r < rep[i] && o.len < kMaxOrder; ++r) o.idx[size_t(o.len++)] = i; };
    auto wrap = [n](int64_t k) { return int(((k % n) + n) % n); };
    // Random orders must keep the cycle length constant: draw steps but emit a fixed count.
    int total = 0; for (int i = 0; i < n; ++i) total += rep[s[size_t(i)]];
    auto putFixed = [&](auto next) { int k = 0; while (o.len < total) { const uint8_t i = s[size_t(next(k++))]; for (int r = 0; r < rep[i] && o.len < total; ++r) o.idx[size_t(o.len++)] = i; } };
    switch (c.dir) {
        case Direction::Forward: for (int i = 0; i < n; ++i) put(i); break;
        case Direction::Reverse: for (int i = n; --i >= 0;) put(i); break;
        case Direction::PingPong: {
            for (int i = 0; i < n; ++i) put(i);
            const bool last = c.ends == PingEnds::RepeatBoth || c.ends == PingEnds::RepeatLast, first = c.ends == PingEnds::RepeatBoth || c.ends == PingEnds::RepeatFirst;
            for (int i = last ? n - 1 : n - 2; i >= (first ? 0 : 1); --i) put(i);
            break; }
        case Direction::Random: putFixed([&](int k) { return rng::range(c.seed, cycle * 1024 + k, rng::Dir, n); }); break;
        case Direction::Brownian: {
            int pos = rng::range(c.seed, cycle, rng::DirStart, n);
            putFixed([&](int k) { if (k) { pos += rng::range(c.seed, cycle * 1024 + k, rng::Dir, 3) - 1; if (pos < 0) pos = std::min(1, n - 1); if (pos >= n) pos = std::max(0, n - 2); } return pos; });
            break; }
        case Direction::Pendulum: { // swings around the centre with growing amplitude
            const int mid = (n - 1) / 2;
            for (int k = 0; k < n; ++k) put(mid + ((k & 1) ? (k + 1) / 2 : -(k / 2)));
            break; }
        case Direction::Rotate: for (int i = 0; i < n; ++i) put(wrap(i + cycle * c.rotate)); break;
        case Direction::RandomStart: { const int st = rng::range(c.seed, cycle, rng::DirStart, n); for (int i = 0; i < n; ++i) put(wrap(i + st)); break; }
    }
}
}
