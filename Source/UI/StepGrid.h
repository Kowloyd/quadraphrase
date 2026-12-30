#pragma once
#include "Controls.h"
namespace qp::ui {
enum class Lane { Pitch, Velocity, Duration, Gate, Probability, Ratchet, Timing, NoteShift, Octave, Repeat, Bend, Pressure, Cc, VoiceBend, VoiceCc, VoicePressure, Count };
juce::StringArray laneNames();
juce::StringArray conditionNames();
// Shared by the pages: what the editor is looking at.
struct View { int seq = 0, pattern = 0, voice = 0; bool chord = false, follow = true; Lane lane = Lane::Pitch; int lowNote = 48; std::unique_ptr<Pattern> clipboard; };
class StepGrid : public juce::Component {
public:
    StepGrid(QuadraphaseProcessor& p, View& v) : proc(p), view(v) { setTitle("Step grid"); }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void setPlayhead(int s) { if (s != head) { head = s; repaint(); } }
private:
    static constexpr int kFlag = 20, kFlags = 5, kNotes = 32, kLeft = 74;
    const Pattern& pat() const { return proc.project().seq[size_t(view.seq)].patterns[size_t(view.pattern)]; }
    juce::Rectangle<int> plot() const { return getLocalBounds().withTrimmedLeft(kLeft).withTrimmedBottom(kFlag * kFlags + 6).withTrimmedTop(16); }
    int stepAt(int x) const { return juce::jlimit(0, int(pat().length) - 1, (x - kLeft) * int(pat().length) / juce::jmax(1, getWidth() - kLeft)); }
    void change(const juce::MouseEvent&, bool down);
    static float get(const Step&, Lane, int voice); static void set(Step&, Lane, int voice, float);
    static juce::String show(const Step&, Lane, int voice);
    QuadraphaseProcessor& proc; View& view; int head = -1, dragRow = -1; bool paintOn = false;
};
}
