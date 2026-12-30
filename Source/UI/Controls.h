#pragma once
#include "../PluginProcessor/PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
namespace qp::ui {
namespace col {
inline const juce::Colour bg{0xff111418}, panel{0xff1a1f25}, raised{0xff252c34}, line{0xff343d47}, text{0xffe8ecef}, dim{0xff93a0ac}, warn{0xffff6b57}, ice{0xff8fd3ff};
inline juce::Colour seq(int s) { static const juce::Colour c[] = {juce::Colour(0xfff2b04b), juce::Colour(0xff4ccfb4), juce::Colour(0xffb096ff), juce::Colour(0xfff57fa5)}; return c[size_t(s & 3)]; }
}
inline juce::Font font(float h, bool bold = false) { return juce::Font(juce::FontOptions(h, bold ? juce::Font::bold : juce::Font::plain)); }
class Theme : public juce::LookAndFeel_V4 {
public:
    Theme();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return font(13); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(13); }
    juce::Font getPopupMenuFont() override { return font(14); }
    void positionComboBoxText(juce::ComboBox& b, juce::Label& l) override { l.setBounds(6, 1, b.getWidth() - 22, b.getHeight() - 2); l.setFont(font(13)); }
};
// A labelled control bound to one host parameter. The widget follows the parameter's type.
class ParamControl : public juce::Component {
public:
    ParamControl(QuadraphaseProcessor&, int seq, int param, bool compact = false);
    void resized() override; void paint(juce::Graphics&) override;
    void hideLabel() { label.clear(); }
private:
    std::unique_ptr<juce::Slider> slider; std::unique_ptr<juce::ComboBox> combo; std::unique_ptr<juce::ToggleButton> toggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    juce::String label; bool compact;
};
// A titled group of parameters. When the first parameter is a switch it becomes the group's power button.
class Section : public juce::Component {
public:
    Section(QuadraphaseProcessor&, int seq, juce::String title, std::vector<int> params, int columns, int powerParam = -1);
    void resized() override; void paint(juce::Graphics&) override;
private:
    juce::String title; juce::Colour colour; std::vector<std::unique_ptr<ParamControl>> items; std::unique_ptr<ParamControl> power; int cols;
};
class Button : public juce::TextButton { public: Button(const juce::String& t, std::function<void()> f) : juce::TextButton(t) { onClick = std::move(f); } };
class Choice : public juce::ComboBox { public: Choice(const juce::StringArray& items, int sel, std::function<void(int)> f) { addItemList(items, 1); setSelectedItemIndex(sel, juce::dontSendNotification); onChange = [this, f = std::move(f)] { if (getSelectedItemIndex() >= 0) f(getSelectedItemIndex()); }; } };
class NumBox : public juce::Slider { public: NumBox(double lo, double hi, double step, double v, std::function<void(double)> f) : juce::Slider(juce::Slider::LinearBar, juce::Slider::TextBoxLeft) { setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); setRange(lo, hi, step); setValue(v, juce::dontSendNotification); onValueChange = [this, f = std::move(f)] { f(getValue()); }; } };
class TextField : public juce::TextEditor { public: TextField(const juce::String& t, std::function<void(juce::String)> f) { setFont(font(13)); setText(t, false); auto go = [this, f = std::move(f)] { if (getText() != last) { last = getText(); f(last); } }; last = t; onReturnKey = go; onFocusLost = go; } private: juce::String last; };
}
