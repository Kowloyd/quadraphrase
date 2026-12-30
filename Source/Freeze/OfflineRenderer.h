#pragma once
#include "../SequencerEngine/Engine.h"
#include <memory>
#include <vector>
// Runs a private copy of the engine faster than real time. Used by Freeze and MIDI Export.
// Message thread only.
namespace qp::offline {
struct Event { double beat; uint8_t b0, b1, b2, len; };
struct Request {
    const Project* project = nullptr;
    int mask = 15; double bpm = 120; int tsNum = 4, tsDen = 4; double beats = 16;
    std::array<double, kSeqs> start{};
    uint32_t evolve = 0;
    std::array<std::array<uint64_t, 2>, kSeqs> held{};     // chord held in each arpeggiator
};
std::vector<Event> render(const Request&, int ticksPerBeat = 960);
struct FreezeRequest { Request r; int seq = 0; FreezeStage stage = FreezeStage::Sequencer; int bars = 4; double pos = 0; };
bool freeze(const FreezeRequest&, Clip& out);
}
