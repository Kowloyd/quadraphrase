#pragma once
#include "../Freeze/OfflineRenderer.h"
#include <juce_audio_basics/juce_audio_basics.h>
namespace qp::midiexport {
enum class Kind { Sequencer, AllSequencers, Pattern, Chain, Scene, Generated, Arpeggiator };
struct Job { Kind kind = Kind::AllSequencers; int seq = 0, pattern = 0, bars = 8; offline::Request base; };  // base.project: the live project, or the scene
double cycleBeats(const Project&, int seq, int pattern);
juce::MidiFile build(const Job&);
}
