#pragma once
#include "../UI/Pages.h"
// Draws at a fixed logical size and scales the whole surface, so every control stays in proportion.
class QuadraphaseEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit QuadraphaseEditor(QuadraphaseProcessor&);
    ~QuadraphaseEditor() override;
    void paint(juce::Graphics& g) override { g.fillAll(qp::ui::col::bg); }
    void resized() override;
    void show(int tab, int sub, int seq);
private:
    struct Surface : juce::Component { std::function<void(juce::Graphics&)> onPaint; void paint(juce::Graphics& g) override { onPaint(g); } };
    void timerCallback() override; void rebuild(); void header(juce::Graphics&);
    static constexpr int kWidth = qp::ui::kW, kHead = 48, kTabs = 34, kSub = 38, kHeight = kHead + kTabs + kSub + qp::ui::kH;
    QuadraphaseProcessor& proc; qp::ui::Theme theme; Surface surface; qp::ui::View view; int tab = 0, sub = 0; uint32_t rev = 0; bool dirty = false;
    std::vector<std::unique_ptr<juce::TextButton>> tabs, subs, seqs; std::unique_ptr<juce::ToggleButton> play, clock, thru; std::unique_ptr<juce::Slider> tempo; std::unique_ptr<juce::TextButton> panic, freeze;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> att; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tatt; std::unique_ptr<qp::ui::Page> page; juce::TooltipWindow tips{this};
};
