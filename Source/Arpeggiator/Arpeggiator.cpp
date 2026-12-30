#include "Arpeggiator.h"
#include "../PlaybackDirection/Direction.h"
namespace qp {
void Arpeggiator::noteOn(const ParamArray& p, int key, int vel, Source src, double t) noexcept {
    const bool latch = p[P::ArpLatch] > 0.5f, hold = p[P::ArpHold] > 0.5f;
    auto it = std::find_if(held.begin(), held.begin() + n, [&](const Held& h) { return h.key == key && h.src == src; });
    if (latch && src == External && it != held.begin() + n && !it->down) { std::copy(it + 1, held.begin() + n, it); --n; return; }   // latch: second press removes the note
    const bool anyDown = std::any_of(held.begin(), held.begin() + n, [](const Held& h) { return h.down; });
    if (hold && !latch && !anyDown && HoldMode(int(p[P::ArpHoldMode])) == HoldMode::NextChord) { n = 0; it = held.begin(); }
    const bool fresh = !anyDown || n == 0;
    if (t - lastOn > 0.06 || t < lastOn) ++group;       // notes within 0.06 beat count as one chord
    lastOn = t;
    if (n > 0 && it != held.begin() + n) { it->down = true; it->vel = vel; }
    else if (n < kMaxHeld) held[size_t(n++)] = {key, vel, ++order, group, true, src};
    if (fresh && src == External && p[P::ArpRetrig] > 0.5f) { idx = 0; walk = 0; }
}
void Arpeggiator::noteOff(const ParamArray& p, int key, Source src) noexcept {
    for (int i = 0; i < n; ++i) if (held[size_t(i)].key == key && held[size_t(i)].src == src) held[size_t(i)].down = false;
    if (!holding(p)) prune();
}
int Arpeggiator::next(const Ctx& c, std::array<Note, kMaxHeld>& out) noexcept {
    if (!holding(c.p)) prune();
    if (!n) return 0;
    const auto type = ArpType(int(c.p[P::ArpType]));
    std::array<Held, kMaxHeld> v = held;
    const bool played = type == ArpType::AsPlayed || type == ArpType::AsPlayedPoly;
    if (played) std::sort(v.begin(), v.begin() + n, [](const Held& a, const Held& b) { return a.order < b.order; });
    else {
        std::sort(v.begin(), v.begin() + n, [](const Held& a, const Held& b) { return a.key != b.key ? a.key < b.key : a.order < b.order; });
    }
    int cnt = n;
    if (!played) cnt = int(std::unique(v.begin(), v.begin() + n, [](const Held& a, const Held& b) { return a.key == b.key; }) - v.begin());
    const int R = int(c.p[P::ArpRange]), om = int(c.p[P::ArpOct]);
    const int octN = om == 2 && R > 1 ? 2 * R - 2 : R;
    const int64_t i = idx++;
    auto octave = [&](int64_t k) -> int { const int j = int(k % octN); switch (om) { case 1: return R - 1 - j; case 2: return j < R ? j : octN - j; case 3: return rng::range(c.seed, k, rng::ArpOct, R); default: return j; } };
    // Group start indices for polyphonic "as played" playback.
    std::array<int, kMaxHeld + 1> gs{}; int groups = 0;
    if (type == ArpType::AsPlayedPoly) { for (int k = 0; k < cnt; ++k) if (!k || v[size_t(k)].group != v[size_t(k - 1)].group) gs[size_t(groups++)] = k; gs[size_t(groups)] = cnt; }
    const int unit = type == ArpType::AsPlayedPoly ? groups : cnt;
    const int M = unit * octN;
    auto pp = [](int64_t k, int m, bool rep) { if (m < 2) return 0; const int per = rep ? 2 * m : 2 * m - 2; const int j = int(k % per); return j < m ? j : (rep ? per - 1 - j : per - j); };
    int k = int(i % M); int64_t octBase = i / M * octN; int octForce = -1;
    switch (type) {
        case ArpType::Up: case ArpType::AsPlayed: case ArpType::AsPlayedPoly: break;
        case ArpType::Down: k = M - 1 - k; break;
        case ArpType::UpDown: k = pp(i, M, false); break;
        case ArpType::UpDownRepeat: k = pp(i, M, true); break;
        case ArpType::Random: k = rng::range(c.seed, i, rng::Arp, M); break;
        case ArpType::RandomWalk: { if (i) { const int d = 1 + rng::range(c.seed, i, rng::Arp, 3); walk += rng::uni(c.seed, i, rng::ArpShuffle) < 0.5f ? -d : d; } walk = ((walk % M) + M) % M; k = walk; break; }
        case ArpType::Brownian: { if (i) walk += rng::range(c.seed, i, rng::Arp, 3) - 1; if (walk < 0) walk = std::min(1, M - 1); if (walk >= M) walk = std::max(0, M - 2); k = walk; break; }
        case ArpType::Shuffle: { std::array<uint8_t, kMaxHeld * 6> perm{}; for (int j = 0; j < M; ++j) perm[size_t(j)] = uint8_t(j);
            for (int j = M - 1; j > 0; --j) std::swap(perm[size_t(j)], perm[size_t(rng::range(c.seed, i / M * 256 + j, rng::ArpShuffle, j + 1))]); k = perm[size_t(k)]; break; }
        case ArpType::OctaveCycle: k = (k / octN) + (k % octN) * unit; break;
        case ArpType::RandomOctave: k = int(i % unit); octForce = rng::range(c.seed, i, rng::ArpOct, R); break;
        case ArpType::IntervalSeq: { const int l = clampv<int>(c.s.arpIntervalLen, 1, 8); int64_t tot = 0, part = 0; for (int j = 0; j < l; ++j) { if (j < i % l) part += c.s.arpIntervals[size_t(j)]; tot += c.s.arpIntervals[size_t(j)]; } const int64_t q = i / l * tot + part; k = int(((q % M) + M) % M); break; }
        case ArpType::PatternDir: { PlayOrder o; const int len = std::min(M, kSteps); const DirConfig dc{Direction(int(c.p[P::Dir])), PingEnds(int(c.p[P::PingEnd])), int(c.p[P::RotAmt]), c.seed};
            auto f = [](int) { return std::pair{false, 1}; }; buildOrder(o, len, dc, 0, f); const int ol = o.len; buildOrder(o, len, dc, i / ol, f); k = o.idx[size_t(i % ol)]; break; }
        case ArpType::WeightedRandom: { int tot = 0; for (int j = 0; j < cnt; ++j) tot += v[size_t(j)].vel; int r = rng::range(c.seed, i, rng::Arp, std::max(1, tot)), j = 0; while (j < cnt - 1 && r >= v[size_t(j)].vel) r -= v[size_t(j++)].vel; k = j + unit * rng::range(c.seed, i, rng::ArpOct, octN); break; }
        case ArpType::Custom: k = c.s.arpOrder[size_t(i % clampv<int>(c.s.arpOrderLen, 1, 16))] % M; break;
    }
    const int dir = int(c.p[P::ArpDir]);
    if (dir == 1 || (dir == 2 && ((i / M) & 1))) k = M - 1 - clampv(k, 0, M - 1);
    const int oct = octForce >= 0 ? octForce : octave(om == 3 ? octBase + k / unit : k / unit);
    const int u = k % unit;
    int m = 0;
    if (type == ArpType::AsPlayedPoly) for (int j = gs[size_t(u)]; j < gs[size_t(u + 1)]; ++j) out[size_t(m++)] = {v[size_t(j)].key + oct * c.period, v[size_t(j)].vel};
    else out[size_t(m++)] = {v[size_t(u)].key + oct * c.period, v[size_t(u)].vel};
    return m;
}
}
