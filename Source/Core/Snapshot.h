#pragma once
#include "Model.h"
#include <atomic>
#include <memory>
// Wait-free hand-over of immutable Project snapshots from the message thread to the audio
// thread. Buffers are preallocated; a buffer is only ever written while nobody else owns it.
namespace qp {
struct Snapshot {
    Project project;
    uint32_t epoch = 0;                 // scene/preset generation this data belongs to
    SceneSwitch mode = SceneSwitch::Immediate;
    int bars = 1, scene = -1;
    std::atomic<bool> busy{false};
};
class SnapshotPool {
public:
    enum Slot { Live, Scene };
    SnapshotPool() { for (auto& s : pool) s = std::make_unique<Snapshot>(); }
    // Message thread.
    bool publish(Slot slot, const Project& p, uint32_t epoch, SceneSwitch mode = SceneSwitch::Immediate, int bars = 1, int scene = -1) {
        Snapshot* s = pending[slot].exchange(nullptr, std::memory_order_acq_rel);
        if (!s) for (auto& c : pool) if (!c->busy.load(std::memory_order_acquire)) { s = c.get(); break; }
        if (!s) return false;
        s->busy.store(true, std::memory_order_relaxed);
        s->project = p; s->epoch = epoch; s->mode = mode; s->bars = bars; s->scene = scene;
        pending[slot].store(s, std::memory_order_release);
        return true;
    }
    void cancel(Slot slot) { release(pending[slot].exchange(nullptr, std::memory_order_acq_rel)); }
    // Audio thread.
    Snapshot* take(Slot slot) noexcept { return pending[slot].load(std::memory_order_relaxed) ? pending[slot].exchange(nullptr, std::memory_order_acq_rel) : nullptr; }
    static void release(Snapshot* s) noexcept { if (s) s->busy.store(false, std::memory_order_release); }
private:
    std::array<std::unique_ptr<Snapshot>, 8> pool;
    std::atomic<Snapshot*> pending[2]{{nullptr}, {nullptr}};
};
}
