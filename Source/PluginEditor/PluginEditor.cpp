#include "PluginEditor.h"
using namespace qp; using namespace qp::ui;
QuadraphaseEditor::QuadraphaseEditor(QuadraphaseProcessor& p) : AudioProcessorEditor(p), proc(p) {
    setLookAndFeel(&theme); addAndMakeVisible(surface); surface.setSize(kWidth, kHeight); surface.onPaint = [this](juce::Graphics& g) { header(g); };
    auto tog = [&](const char* text, const char* id, int x, int w, const char* tip) { auto b = std::make_unique<juce::ToggleButton>(text); b->setColour(juce::ToggleButton::tickColourId, col::text); b->setTooltip(tip); surface.addAndMakeVisible(*b); b->setBounds(x, 11, w, 28); att.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.params, id, *b)); return b; };
    play = tog("Play", "play", 640, 64, "Run without the host transport"); thru = tog("Thru", "thru", 856, 56, "Pass incoming MIDI to the output"); clock = tog("Clock out", "clockOut", 918, 82, "Send MIDI clock and transport messages");
    tempo = std::make_unique<juce::Slider>(juce::Slider::LinearBar, juce::Slider::TextBoxLeft); tempo->setTitle("Internal tempo"); tempo->setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack); tempo->setTooltip("Tempo used when the host reports none"); surface.addAndMakeVisible(*tempo); tempo->setBounds(710, 12, 140, 26); tatt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.params, "tempo", *tempo); tempo->setNumDecimalPlacesToDisplay(2); tempo->setTextValueSuffix(" BPM");
    freeze = std::make_unique<Button>("Freeze all", [this] { bool any = false; for (auto& q : proc.project().seq) any |= q.clip.stage != FreezeStage::None; for (int s = 0; s < kSeqs; ++s) if (any) proc.unfreeze(s); else proc.freeze(s, FreezeStage::Sequencer, 4); }); surface.addAndMakeVisible(*freeze); freeze->setBounds(1006, 11, 100, 28);
    panic = std::make_unique<Button>("Panic", [this] { proc.panic(); }); panic->setTooltip("Stop every note now"); panic->setColour(juce::TextButton::textColourOffId, col::warn); surface.addAndMakeVisible(*panic); panic->setBounds(1112, 11, 76, 28);
    const auto tn = tabNames(); for (int i = 0; i < tn.size(); ++i) { auto b = std::make_unique<Button>(tn[i], [this, i] { show(i, sub, view.seq); }); b->setBounds(12 + i * 168, kHead, 164, 30); surface.addAndMakeVisible(*b); tabs.push_back(std::move(b)); }
    for (int i = 0; i < 4; ++i) { auto b = std::make_unique<Button>("Seq " + juce::String(i + 1), [this, i] { show(tab, sub, i); }); b->setColour(juce::TextButton::buttonOnColourId, col::seq(i)); b->setBounds(12 + i * 76, kHead + kTabs + 4, 72, 28); surface.addChildComponent(*b); seqs.push_back(std::move(b)); }
    const auto sn = editorTabs(); for (int i = 0; i < sn.size(); ++i) { auto b = std::make_unique<Button>(sn[i], [this, i] { show(1, i, view.seq); }); b->setBounds(340 + i * 122, kHead + kTabs + 4, 118, 28); surface.addChildComponent(*b); subs.push_back(std::move(b)); }
    rev = proc.revision; show(0, 0, 0);
    setResizable(true, true); getConstrainer()->setFixedAspectRatio(double(kWidth) / kHeight); setResizeLimits(kWidth * 6 / 10, kHeight * 6 / 10, kWidth * 2, kHeight * 2); setSize(kWidth, kHeight); startTimerHz(30);
}
QuadraphaseEditor::~QuadraphaseEditor() { stopTimer(); page.reset(); setLookAndFeel(nullptr); }
void QuadraphaseEditor::resized() { surface.setTransform(juce::AffineTransform::scale(float(getWidth()) / float(kWidth))); }
void QuadraphaseEditor::show(int t, int s, int q) { tab = t; sub = s; if (view.seq != q || t != 1) { view.seq = q; if (view.follow) view.pattern = juce::jlimit(0, 15, proc.status().seq[size_t(q)].pattern.load()); } rebuild(); }
void QuadraphaseEditor::rebuild() {
    page = makePage(tab, sub, proc, view); page->openEditor = [this](int s) { juce::Component::SafePointer<QuadraphaseEditor> self(this); juce::MessageManager::callAsync([self, s] { if (self) self->show(1, 0, s); }); };
    page->rebuild = [this] { dirty = true; };          // deferred: the caller is a control inside the page
    surface.addAndMakeVisible(*page); page->setTopLeftPosition(0, kHead + kTabs + (tab == 0 || tab >= 4 ? 8 : kSub));
    for (size_t i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState(int(i) == tab, juce::dontSendNotification);
    for (size_t i = 0; i < subs.size(); ++i) { subs[i]->setVisible(tab == 1); subs[i]->setToggleState(int(i) == sub, juce::dontSendNotification); }
    for (size_t i = 0; i < seqs.size(); ++i) { seqs[i]->setVisible(tab >= 1 && tab <= 3); seqs[i]->setToggleState(int(i) == view.seq, juce::dontSendNotification); }
    page->tick(); surface.repaint();
}
void QuadraphaseEditor::timerCallback() {
    if (dirty) { dirty = false; rebuild(); }
    if (const auto r = proc.revision.load(); r != rev) { rev = r; page->stateChanged(); surface.repaint(0, 0, kWidth, kHead); }
    page->tick(); if (dirty) { dirty = false; rebuild(); }
}
void QuadraphaseEditor::header(juce::Graphics& g) {
    g.fillAll(col::bg); for (int i = 0; i < 4; ++i) { g.setColour(col::seq(i)); g.fillRect(14 + i * 7, 26 - i * 4, 5, 10 + i * 4); }
    g.setColour(col::text); g.setFont(font(21, true)); g.drawText("Quadraphase", 48, 8, 180, 32, juce::Justification::centredLeft); g.setColour(col::dim); g.setFont(font(14)); g.drawText(proc.presetName(), 196, 9, 300, 32, juce::Justification::centredLeft);
    if (tab >= 1 && tab <= 3) { const auto& q = proc.project().seq[size_t(view.seq)]; if (q.patterns[size_t(view.pattern)].locked) { g.setColour(col::seq(view.seq)); g.setFont(font(12)); g.drawText(tab == 1 ? "" : "Pattern " + juce::String(view.pattern + 1) + " plays its own locked settings; release the lock in Steps to edit them.", 340, kHead + kTabs + 4, 850, 28, juce::Justification::centredLeft); } }
}
