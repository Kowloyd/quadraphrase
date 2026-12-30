#pragma once
#include "../Core/Model.h"
namespace qp {
// Chord memory plus note selection. Timing lives in the sequencer engine.
class Arpeggiator {
public:
    enum Source : uint8_t { External, Internal };
    struct Note { int key; int vel; };
    struct Ctx { const ParamArray& p; const Sequencer& s; uint64_t seed; int period; };
    static constexpr int kMaxHeld = 32;
    void noteOn(const ParamArray& p, int key, int vel, Source src, double t) noexcept;
    void noteOff(const ParamArray& p, int key, Source src) noexcept;
    void patternChanged(const ParamArray& p) noexcept { if (holding(p) && HoldMode(int(p[P::ArpHoldMode])) == HoldMode::PatternChange) prune(); }
    void sceneChanged(const ParamArray& p) noexcept { if (holding(p) && HoldMode(int(p[P::ArpHoldMode])) != HoldMode::Forever) prune(); }
    void dropInternal() noexcept { removeIf([](const Held& h) { return h.src == Internal; }); }
    void clear() noexcept { n = 0; idx = 0; walk = 0; }
    void setIndex(int64_t i) noexcept { idx = i; walk = 0; }
    // Notes for the next arpeggio step; advances the position.
    int next(const Ctx&, std::array<Note, kMaxHeld>& out) noexcept;
    int heldCount() const noexcept { return n; }
    void heldMask(uint64_t& lo, uint64_t& hi) const noexcept { lo = hi = 0; for (int i = 0; i < n; ++i) { const int k = held[size_t(i)].key; if (k >= 0 && k < 128) (k < 64 ? lo : hi) |= 1ull << (k & 63); } }
private:
    struct Held { int key; int vel; uint32_t order; uint32_t group; bool down; Source src; };
    std::array<Held, kMaxHeld> held{}; int n = 0;
    uint32_t order = 0, group = 0; double lastOn = -1e9; int64_t idx = 0; int walk = 0;
    static bool holding(const ParamArray& p) noexcept { return p[P::ArpHold] > 0.5f || p[P::ArpLatch] > 0.5f; }
    template <class F> void removeIf(F f) noexcept { n = int(std::remove_if(held.begin(), held.begin() + n, f) - held.begin()); }
    void prune() noexcept { removeIf([](const Held& h) { return !h.down; }); }
};
}
