#pragma once
#include "../Core/Model.h"
#include "../MIDI/MidiCore.h"
namespace qp {
// Turns note events into channel voice messages: mono / poly / unison allocation, deterministic
// voice stealing (oldest first), MPE channel rotation, tuning and detune through pitch bend.
class VoiceEngine {
public:
    struct Ctx { const ParamArray& p; const Project& pr; EventQueue& q; OutBlock& out; int off; int64_t block; double t; };
    void noteOn(const Ctx&, const Ev&) noexcept;
    void noteOff(const Ctx&, uint32_t id) noexcept;
    void control(const Ctx&, const Ev&) noexcept;        // step-level CC and aftertouch
    void flush(OutBlock&, int off, int64_t block) noexcept;   // end every voice, centre bends
    int activeCount() const noexcept { int n = 0; for (auto& v : voices) n += v.on; return n; }
    void setIdBase(uint32_t b) noexcept { nextId = b; }
    bool muted = false;
private:
    struct Voice { bool on = false; uint32_t outId = 0, evId = 0; uint8_t ch = 0, note = 0; double start = 0; uint64_t age = 0; int64_t onBlock = -1; int onOff = 0; };
    struct Stacked { Ev e; double end; };
    std::array<Voice, kVoices> voices{};
    std::array<Stacked, 8> stack{}; int stackN = 0; Ev monoEv{}; double monoEnd = 0;
    std::array<int, 16> lastBend = filled(); std::array<uint64_t, 16> chUse{};
    uint32_t nextId = 1, cfg = 0; uint64_t age = 0;
    static std::array<int, 16> filled() { std::array<int, 16> a{}; a.fill(8192); return a; }
    uint32_t newId() noexcept { nextId += 4; if (nextId < 4) nextId += 4; return nextId; }
    void end(OutBlock&, Voice&, int off, int64_t block, bool late = false) noexcept;
    bool start(const Ctx&, const Ev&, int key, int vel, float detune, double end, uint32_t evId) noexcept;
    void bend(const Ctx&, int ch, float cents) noexcept;
    int pickChannel(const Ctx&) noexcept;
};
}
