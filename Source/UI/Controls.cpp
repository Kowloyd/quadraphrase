#include "Controls.h"
namespace qp::ui {
Theme::Theme() {
    auto c = [this](int id, juce::Colour x) { setColour(id, x); };
    c(juce::ResizableWindow::backgroundColourId, col::bg);
    c(juce::Slider::textBoxTextColourId, col::text); c(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); c(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack); c(juce::Slider::trackColourId, col::line);
    c(juce::ComboBox::backgroundColourId, col::raised); c(juce::ComboBox::textColourId, col::text); c(juce::ComboBox::arrowColourId, col::dim); c(juce::ComboBox::outlineColourId, col::line);
    c(juce::PopupMenu::backgroundColourId, col::raised); c(juce::PopupMenu::textColourId, col::text); c(juce::PopupMenu::highlightedBackgroundColourId, col::line); c(juce::PopupMenu::highlightedTextColourId, col::text);
    c(juce::TextButton::buttonColourId, col::raised); c(juce::TextButton::buttonOnColourId, col::text); c(juce::TextButton::textColourOffId, col::text); c(juce::TextButton::textColourOnId, col::bg);
    c(juce::ToggleButton::textColourId, col::text); c(juce::Label::textColourId, col::text);
    c(juce::TextEditor::backgroundColourId, col::raised); c(juce::TextEditor::textColourId, col::text); c(juce::TextEditor::outlineColourId, col::line); c(juce::TextEditor::focusedOutlineColourId, col::dim); c(juce::CaretComponent::caretColourId, col::text);
    c(juce::ScrollBar::thumbColourId, col::line); c(juce::ListBox::backgroundColourId, col::panel);
    c(juce::BubbleComponent::backgroundColourId, col::raised); c(juce::TooltipWindow::backgroundColourId, col::raised); c(juce::TooltipWindow::textColourId, col::text);
}
void Theme::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) {
    const float d = float(juce::jmin(w, h)) - 6, r = d / 2, cx = float(x) + float(w) / 2, cy = float(y) + float(h) / 2, a = a0 + pos * (a1 - a0);
    const auto c = s.findColour(juce::Slider::rotarySliderFillColourId);
    juce::Path bg, fg; bg.addCentredArc(cx, cy, r, r, 0, a0, a1, true);
    const bool bip = s.getMinimum() < 0 && s.getMaximum() > 0; const float mid = bip ? a0 + float(-s.getMinimum() / (s.getMaximum() - s.getMinimum())) * (a1 - a0) : a0;
    fg.addCentredArc(cx, cy, r, r, 0, juce::jmin(mid, a), juce::jmax(mid, a), true);
    g.setColour(col::line); g.strokePath(bg, juce::PathStrokeType(3.0f)); g.setColour(c); g.strokePath(fg, juce::PathStrokeType(3.0f));
    g.setColour(col::raised); g.fillEllipse(cx - r + 5, cy - r + 5, d - 10, d - 10);
    g.setColour(col::text); g.drawLine(cx + std::sin(a) * (r - 13), cy - std::cos(a) * (r - 13), cx + std::sin(a) * (r - 6), cy - std::cos(a) * (r - 6), 2.0f);
    if (s.hasKeyboardFocus(true)) { g.setColour(col::text); g.drawEllipse(cx - r - 2, cy - r - 2, d + 4, d + 4, 1); }
}
void Theme::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle st, juce::Slider& s) {
    if (st != juce::Slider::LinearBar) { LookAndFeel_V4::drawLinearSlider(g, x, y, w, h, pos, 0, 0, st, s); return; }
    const auto b = juce::Rectangle<int>(x, y, w, h).toFloat(); g.setColour(col::raised); g.fillRoundedRectangle(b, 3);
    const float zero = s.getMinimum() < 0 && s.getMaximum() > 0 ? float(x) + float(w) * float(-s.getMinimum() / (s.getMaximum() - s.getMinimum())) : float(x);
    g.setColour(s.findColour(juce::Slider::rotarySliderFillColourId).withAlpha(0.35f)); g.fillRect(juce::jmin(zero, pos), float(y) + 1, std::abs(pos - zero), float(h) - 2);
}
void Theme::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) {
    auto r = b.getLocalBounds().toFloat().reduced(1); const auto c = b.findColour(juce::ToggleButton::tickColourId); const bool on = b.getToggleState();
    g.setColour(on ? c : over ? col::line : col::raised); g.fillRoundedRectangle(r, 4); g.setColour(on ? c : col::line); g.drawRoundedRectangle(r, 4, 1);
    g.setColour(on ? col::bg : col::text); g.setFont(font(13, on)); g.drawFittedText(b.getButtonText().isEmpty() ? (on ? "On" : "Off") : b.getButtonText(), b.getLocalBounds().reduced(4, 0), juce::Justification::centred, 1);
    if (b.hasKeyboardFocus(true)) { g.setColour(col::text); g.drawRoundedRectangle(r, 4, 1); }
}
void Theme::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool over, bool down) { auto r = b.getLocalBounds().toFloat().reduced(1); g.setColour(down ? col::line : over ? c.brighter(0.12f) : c); g.fillRoundedRectangle(r, 4); g.setColour(b.hasKeyboardFocus(true) ? col::text : col::line); g.drawRoundedRectangle(r, 4, 1); }
void Theme::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) { auto r = juce::Rectangle<int>(w, h).toFloat().reduced(0.5f); g.setColour(col::raised); g.fillRoundedRectangle(r, 4); g.setColour(b.hasKeyboardFocus(true) ? col::text : col::line); g.drawRoundedRectangle(r, 4, 1); juce::Path p; const float x = float(w) - 13, y = float(h) / 2; p.addTriangle(x - 4, y - 2, x + 4, y - 2, x, y + 3); g.setColour(col::dim); g.fillPath(p); }

ParamControl::ParamControl(QuadraphaseProcessor& pr, int seq, int p, bool cmp) : label(kParams[size_t(p)].name), compact(cmp) {
    const auto id = QuadraphaseProcessor::paramId(seq, p); const auto& d = kParams[size_t(p)]; const auto c = col::seq(seq);
    if (d.type == PType::Bool) { toggle = std::make_unique<juce::ToggleButton>(); toggle->setTitle(label); toggle->setColour(juce::ToggleButton::tickColourId, c); addAndMakeVisible(*toggle); ba = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(pr.params, id, *toggle); }
    else if (d.type == PType::Choice) { combo = std::make_unique<juce::ComboBox>(); combo->setTitle(label); combo->addItemList(juce::StringArray::fromTokens(d.choices, "|", ""), 1); addAndMakeVisible(*combo); ca = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(pr.params, id, *combo); }
    else { slider = std::make_unique<juce::Slider>(cmp ? juce::Slider::LinearBar : juce::Slider::RotaryHorizontalVerticalDrag, cmp ? juce::Slider::TextBoxLeft : juce::Slider::TextBoxBelow); slider->setTitle(label); slider->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); if (!cmp) slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 16); slider->setColour(juce::Slider::rotarySliderFillColourId, c); addAndMakeVisible(*slider);
        sa = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(pr.params, id, *slider); if (d.type == PType::Float) slider->setNumDecimalPlacesToDisplay(2); slider->setDoubleClickReturnValue(true, d.def); }
}
void ParamControl::paint(juce::Graphics& g) { g.setColour(col::dim); g.setFont(font(12)); g.drawFittedText(label, getLocalBounds().removeFromTop(16), juce::Justification::centred, 1, 0.8f); }
void ParamControl::resized() { auto r = getLocalBounds(); r.removeFromTop(16); if (slider) slider->setBounds(compact ? r.removeFromTop(24).reduced(2, 0) : r); auto m = compact ? getLocalBounds().withTrimmedTop(16).removeFromTop(24).reduced(2, 0) : r.withSizeKeepingCentre(r.getWidth() - 6, 26); if (combo) combo->setBounds(m); if (toggle) toggle->setBounds(m.withSizeKeepingCentre(juce::jmin(60, m.getWidth()), m.getHeight())); }

Section::Section(QuadraphaseProcessor& p, int seq, juce::String t, std::vector<int> ids, int columns, int pw) : title(std::move(t)), colour(col::seq(seq)), cols(columns) {
    for (int i : ids) { items.push_back(std::make_unique<ParamControl>(p, seq, i)); addAndMakeVisible(*items.back()); }
    if (pw >= 0) { power = std::make_unique<ParamControl>(p, seq, pw, true); power->hideLabel(); addAndMakeVisible(*power); }
}
void Section::paint(juce::Graphics& g) { g.setColour(col::panel); g.fillRoundedRectangle(getLocalBounds().toFloat(), 6); g.setColour(col::text); g.setFont(font(14, true)); g.drawText(title, 12, 6, getWidth() - 90, 20, juce::Justification::centredLeft); }
void Section::resized() {
    auto r = getLocalBounds().reduced(6); if (power) power->setBounds(getWidth() - 66, -11, 60, 42); r.removeFromTop(22);
    const int rows = juce::jmax(1, (int(items.size()) + cols - 1) / cols), w = r.getWidth() / cols, h = juce::jmin(88, r.getHeight() / rows);
    for (size_t i = 0; i < items.size(); ++i) items[i]->setBounds(r.getX() + int(i) % cols * w, r.getY() + int(i) / cols * h, w, h - 2);
}
}
