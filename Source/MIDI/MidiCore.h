#pragma once
#include "../Core/Types.h"
#include <cstring>
namespace qp {
// ---- Scheduling queue ------------------------------------------------------------------
enum class EvType : uint8_t { Off, ArpOff, Ui, Ctrl, On, ArpOn };   // also the order at equal times
struct Ev {
    double t = 0; uint32_t ord = 0; EvType type{}; uint8_t vel = 0; int16_t key = 0;
    uint32_t id = 0; float len = 0, cents = 0, bend = 0; int8_t cc = -1, press = -1, ccNum = -1; uint8_t src = 0;
};
// Bounded min-heap. Room for note-offs is reserved, so an accepted note can always end.
class EventQueue {
public:
    static constexpr int kCap = 4096, kReserve = 512;
    void clear() noexcept { n = 0; }
    int size() const noexcept { return n; }
    bool empty() const noexcept { return n == 0; }
    const Ev& top() const noexcept { return h[0]; }
    bool push(Ev e) noexcept {
        const bool off = e.type == EvType::Off || e.type == EvType::ArpOff;
        if (n >= (off ? kCap : kCap - kReserve)) { ++dropped; return false; }
        e.t = std::round(e.t * 67108864.0) / 67108864.0;   // so that "same time" compares equal
        e.ord = ++ord; h[size_t(n++)] = e;
        std::push_heap(h.begin(), h.begin() + n, later);
        return true;
    }
    Ev pop() noexcept { std::pop_heap(h.begin(), h.begin() + n, later); return h[size_t(--n)]; }
    uint32_t dropped = 0;
private:
    static bool later(const Ev& a, const Ev& b) noexcept { return a.t != b.t ? a.t > b.t : (a.type != b.type ? a.type > b.type : int32_t(a.ord - b.ord) > 0); }
    std::array<Ev, kCap> h{}; int n = 0; uint32_t ord = 0;
};
// ---- Block output ------------------------------------------------------------------------
enum class Prio : uint8_t { RealTime, Off, Control, On, LateOff };
struct OutEv { int off; Prio prio; uint32_t ord; uint32_t id; uint8_t b0, b1, b2, len; };
class OutBlock {
public:
    static constexpr int kCap = 8192, kReserve = 1024;
    void clear() noexcept { n = 0; ord = 0; }
    bool push(int off, Prio p, uint8_t b0, uint8_t b1 = 0, uint8_t b2 = 0, uint8_t len = 3, uint32_t id = 0) noexcept {
        const bool isOff = p == Prio::Off || p == Prio::LateOff;
        if (n >= (isOff ? kCap : kCap - kReserve)) return false;
        ev[size_t(n++)] = {off, p, ord++, id, b0, b1, b2, len};
        return true;
    }
    void sort() noexcept { std::sort(ev.begin(), ev.begin() + n, [](const OutEv& a, const OutEv& b) { return a.off != b.off ? a.off < b.off : (a.prio != b.prio ? a.prio < b.prio : a.ord < b.ord); }); }
    const OutEv* begin() const noexcept { return ev.data(); }
    const OutEv* end() const noexcept { return ev.data() + n; }
private:
    std::array<OutEv, kCap> ev{}; int n = 0; uint32_t ord = 0;
};
// ---- Final note ownership ------------------------------------------------------------------
// One owner per (channel, note) across all four sequencers. A note-off is forwarded only for the
// current owner, so an off is never duplicated and a retriggered key always gets its off first.
class NoteLedger {
public:
    template <class Emit> void process(const OutBlock& b, Emit&& emit) noexcept {
        for (const auto& e : b) {
            const int ch = e.b0 & 15, st = e.b0 & 0xF0;
            if (e.prio == Prio::On && st == 0x90) {
                auto& o = owner[size_t(ch)][e.b1];
                if (o) emit(e.off, uint8_t(0x80 | ch), e.b1, uint8_t(0), 3); else ++active;
                o = e.id; emit(e.off, e.b0, e.b1, e.b2, 3);
            } else if ((e.prio == Prio::Off || e.prio == Prio::LateOff) && st == 0x80) {
                auto& o = owner[size_t(ch)][e.b1];
                if (o && o == e.id) { o = 0; --active; emit(e.off, e.b0, e.b1, uint8_t(0), 3); }
            } else emit(e.off, e.b0, e.b1, e.b2, int(e.len));
        }
    }
    template <class Emit> void releaseAll(int off, Emit&& emit) noexcept {
        if (!active) return;
        for (size_t c = 0; c < 16; ++c) for (size_t k = 0; k < 128; ++k) if (owner[c][k]) { emit(off, uint8_t(0x80 | c), uint8_t(k), uint8_t(0), 3); owner[c][k] = 0; }
        active = 0;
    }
    int activeNotes() const noexcept { return active; }
private:
    std::array<std::array<uint32_t, 128>, 16> owner{}; int active = 0;
};
}
