#include "Pages.h"
#include "../PatternManager/PatternOps.h"
#include "../Presets/FactoryPresets.h"
namespace qp::ui {
using namespace juce;
StringArray tabNames() { return {"Main", "Sequencer Editor", "Arpeggiator", "Generative", "Modulation", "Scenes & Presets", "MIDI Export"}; }
StringArray editorTabs() { return {"Steps", "Chain", "Clock", "Voice & MIDI", "Tuning", "Feel & Morph"}; }
static StringArray numbers(int a, int b, const String& pre = {}) { StringArray s; for (int i = a; i <= b; ++i) s.add(pre + String(i)); return s; }
static void freezeMenu(QuadraphaseProcessor& p, int seq, Component* at) {
    PopupMenu m; const bool on = p.project().seq[size_t(seq)].clip.stage != FreezeStage::None;
    m.addSectionHeader("Freeze a loop of 4 bars"); m.addItem(4, "Freeze sequencer"); m.addItem(3, "Freeze arpeggiator"); m.addItem(1, "Freeze generated notes"); m.addItem(2, "Freeze this pattern"); m.addItem(5, "Freeze random seed", true, p.getParam(seq, P::FreezeSeed) > .5f); m.addSeparator(); m.addItem(9, "Release", on);
    m.showMenuAsync(PopupMenu::Options().withTargetComponent(at), [&p, seq](int r) { if (r >= 1 && r <= 4) p.freeze(seq, FreezeStage(r), 4); if (r == 5) p.setParam(seq, P::FreezeSeed, p.getParam(seq, P::FreezeSeed) > .5f ? 0.f : 1.f); if (r == 9) p.unfreeze(seq); });
}
// -------------------------------------------------------------------------------- MAIN
class Strip : public Component {
public:
    Strip(QuadraphaseProcessor& p, int s, std::function<void(int)> o) : proc(p), seq(s), open(std::move(o)) {
        for (int i : {P::Run, P::Pattern, P::Sync, P::Bpm, P::TsNum, P::TsDen, P::Div, P::Dir, P::VMode, P::ArpMode, P::Channel, P::Enabled}) { ctl.push_back(std::make_unique<ParamControl>(p, s, i, true)); addAndMakeVisible(*ctl.back()); }
        len = std::make_unique<NumBox>(2, 64, 1, p.project().seq[size_t(s)].patterns[0].length, [this](double v) { const int pt = pattern(); proc.edit([&](Project& q) { q.seq[size_t(seq)].patterns[size_t(pt)].length = uint8_t(v); }); }); len->setTitle("Steps"); len->setColour(Slider::rotarySliderFillColourId, col::seq(s)); addAndMakeVisible(*len);
        frz = std::make_unique<Button>("Freeze", [this] { freezeMenu(proc, seq, frz.get()); }); addAndMakeVisible(*frz);
        edit = std::make_unique<Button>("Edit", [this] { open(seq); }); addAndMakeVisible(*edit); }
    int pattern() const { return juce::jlimit(0, 15, proc.status().seq[size_t(seq)].pattern.load()); }
    void resized() override { auto r = getLocalBounds().reduced(12, 6).withTrimmedLeft(6); auto top = r.removeFromTop(44); auto place = [&](Component& c, int w) { c.setBounds(top.removeFromLeft(w)); top.removeFromLeft(4); };
        auto title = top.removeFromLeft(108); ignoreUnused(title); const int ws[] = {52, 64, 96, 66, 54, 50, 66, 100, 76, 116, 60, 56}; for (size_t i = 0; i < ctl.size(); ++i) { if (i == 2) { len->setBounds(top.removeFromLeft(60).withTrimmedTop(16).removeFromTop(24)); top.removeFromLeft(4); } place(*ctl[i], ws[i]); }
        auto b = getLocalBounds().removeFromRight(86).withTrimmedTop(62); edit->setBounds(b.removeFromTop(30).reduced(4, 1)); frz->setBounds(b.removeFromTop(30).reduced(4, 1)); cells = r.withTrimmedTop(8).withTrimmedRight(84); }
    void paint(Graphics& g) override {
        g.setColour(col::panel); g.fillRoundedRectangle(getLocalBounds().toFloat(), 6); const auto c = col::seq(seq); g.setColour(c); g.fillRoundedRectangle(0, 0, 6, float(getHeight()), 3);
        const auto& st = proc.status().seq[size_t(seq)]; const int pt = pattern(); const auto& p = proc.project().seq[size_t(seq)].patterns[size_t(pt)];
        g.setColour(col::text); g.setFont(font(17, true)); g.drawText("Seq " + String(seq + 1), 18, 8, 90, 20, Justification::left);
        g.setColour(col::dim); g.setFont(font(12)); g.drawText(st.running ? "Step " + String(st.step.load() + 1) + ", " + String(st.voices.load()) + " v" : "Stopped", 18, 29, 100, 16, Justification::left);
        g.drawText("Steps", len->getX(), 6, len->getWidth(), 16, Justification::centred);
        const float w = float(cells.getWidth()) / float(p.length); int lo = 127, hi = 0; for (int i = 0; i < p.length; ++i) for (auto& v : p.steps[size_t(i)].v) if (v.on && p.steps[size_t(i)].active) { lo = jmin(lo, int(v.pitch)); hi = jmax(hi, int(v.pitch)); } if (hi - lo < 12) { const int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
        for (int i = 0; i < p.length; ++i) { const auto& s = p.steps[size_t(i)]; Rectangle<float> q(float(cells.getX()) + float(i) * w + 1, float(cells.getY()), w - 2, float(cells.getHeight())); g.setColour(i % 4 == 0 ? col::raised.brighter(.06f) : col::raised); g.fillRoundedRectangle(q, 3);
            if (s.active) for (auto& v : s.v) if (v.on) { const float y = q.getBottom() - 6 - (q.getHeight() - 12) * float(v.pitch - lo) / float(hi - lo); g.setColour(c.withAlpha(.35f + .65f * float(v.vel) / 127.f)); g.fillRoundedRectangle(q.getX() + 2, y - 3, jmax(3.f, (q.getWidth() - 4) * jlimit(.2f, 1.f, v.gate * v.dur)), 6, 2); }
            if (i == st.step.load()) { g.setColour(col::text); g.drawRoundedRectangle(q, 3, 2); } }
        const auto fz = proc.project().seq[size_t(seq)].clip.stage; if (fz != FreezeStage::None || proc.getParam(seq, P::FreezeSeed) > .5f) { g.setColour(col::ice); g.setFont(font(12, true)); g.drawText(fz == FreezeStage::None ? "Seed frozen" : "Frozen", getWidth() - 86, 124, 80, 16, Justification::centred); } }
    void mouseDown(const MouseEvent& e) override { if (!cells.contains(e.getPosition())) return; const int pt = pattern(); proc.edit([&](Project& q) { auto& p = q.seq[size_t(seq)].patterns[size_t(pt)]; auto& s = p.steps[size_t(jlimit(0, p.length - 1, (e.x - cells.getX()) * p.length / jmax(1, cells.getWidth())))]; s.active = !s.active; }); }
    void sync() { const int l = proc.project().seq[size_t(seq)].patterns[size_t(pattern())].length; if (int(len->getValue()) != l && !len->isMouseButtonDown()) len->setValue(l, dontSendNotification); repaint(); }
private: QuadraphaseProcessor& proc; int seq; std::function<void(int)> open; std::vector<std::unique_ptr<ParamControl>> ctl; std::unique_ptr<NumBox> len; std::unique_ptr<Button> frz, edit; Rectangle<int> cells;
};
class MainPage : public Page { public: MainPage(QuadraphaseProcessor& p, View& v) : Page(p, v) { for (int s = 0; s < 4; ++s) { strips[size_t(s)] = add<Strip>(p, s, [this](int k) { if (openEditor) openEditor(k); }); strips[size_t(s)]->setBounds(12, 6 + s * 167, kW - 24, 160); } } void tick() override { for (auto* s : strips) s->sync(); }
private: std::array<Strip*, 4> strips{}; };
// -------------------------------------------------------------------------------- STEPS
class StepsPage : public Page {
public:
    StepsPage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        const int sq = v.seq; int x = 12;
        auto put = [&](Component* c, int w, int y = 6) { c->setBounds(x, y, w, 26); x += w + 5; };
        for (int i = 0; i < 16; ++i) { auto* b = add<Button>(String(i + 1), [this, i] { view.pattern = i; view.follow = false; proc.setParam(view.seq, P::Pattern, float(i + 1)); rebuild(); }); b->setColour(TextButton::buttonOnColourId, col::seq(sq)); put(b, 34); pats[size_t(i)] = b; }
        x += 8; auto op = [&](const char* n, int w, std::function<void()> f) { put(add<Button>(n, std::move(f)), w); };
        auto cur = [this](Project& q) -> Pattern& { return q.seq[size_t(view.seq)].patterns[size_t(view.pattern)]; };
        op("Copy", 48, [this] { view.clipboard = std::make_unique<Pattern>(proc.project().seq[size_t(view.seq)].patterns[size_t(view.pattern)]); });
        op("Paste", 50, [this, cur] { if (view.clipboard) proc.edit([&](Project& q) { cur(q) = *view.clipboard; }); });
        op("Duplicate", 74, [this] { if (view.pattern < 15) { proc.edit([&](Project& q) { auto& a = q.seq[size_t(view.seq)].patterns; a[size_t(view.pattern + 1)] = a[size_t(view.pattern)]; }); view.pattern++; view.follow = false; proc.setParam(view.seq, P::Pattern, float(view.pattern + 1)); rebuild(); } });
        op("Clear", 48, [this, cur] { proc.edit([&](Project& q) { ops::clear(cur(q)); }); });
        op("Randomize", 80, [this, cur] { const auto a = proc.liveParams(view.seq); proc.edit([&](Project& q) { ops::randomize(cur(q), uint64_t(Random::getSystemRandom().nextInt64()), .55f, q, a); }); });
        op("Mutate", 60, [this, cur] { const auto a = proc.liveParams(view.seq); proc.edit([&](Project& q) { ops::mutate(cur(q), uint64_t(Random::getSystemRandom().nextInt64()), .25f, q, a); }); });
        op("<", 28, [this, cur] { proc.edit([&](Project& q) { ops::rotate(cur(q), -1); }); }); op(">", 28, [this, cur] { proc.edit([&](Project& q) { ops::rotate(cur(q), 1); }); });
        x = 12; const auto& pt = p.project().seq[size_t(sq)].patterns[size_t(v.pattern)];
        lx.push_back({"Edit", x}); auto* lane = add<Choice>(laneNames(), int(v.lane), [this](int i) { view.lane = Lane(i); rebuild(); }); put(lane, 140, 56);
        lx.push_back({"Voice", x}); put(add<Choice>(numbers(1, 16), v.voice, [this](int i) { view.voice = i; grid->repaint(); }), 66, 56);
        lx.push_back({"Click adds", x}); put(add<Choice>(StringArray{"One voice", "Chord notes"}, v.chord, [this](int i) { view.chord = i != 0; grid->repaint(); }), 110, 56);
        lx.push_back({"Steps", x}); len = add<NumBox>(2, 64, 1, pt.length, [this, cur](double d) { proc.edit([&](Project& q) { cur(q).length = uint8_t(d); }); grid->repaint(); }); put(len, 90, 56);
        if (v.lane == Lane::Cc) { int cc = 74; for (auto& s : pt.steps) if (s.ccNum >= 0) { cc = s.ccNum; break; } lx.push_back({"Step CC number", x}); put(add<NumBox>(0, 119, 1, cc, [this, cur](double d) { proc.edit([&](Project& q) { for (auto& s : cur(q).steps) if (s.ccNum >= 0) s.ccNum = int8_t(d); }); }), 90, 56); }
        lx.push_back({"Pattern settings", x}); auto* lock = add<Button>(pt.locked ? "Locked to pattern: release" : "Lock current settings", [this, was = pt.locked != 0] { proc.lockPattern(view.seq, view.pattern, !was); rebuild(); }); if (pt.locked) lock->setColour(TextButton::buttonColourId, col::seq(sq).darker(.6f)); put(lock, 190, 56);
        lx.push_back({"View", x}); auto* f = add<Button>("Follow playback", [this] { view.follow = !view.follow; tick(); }); follow = f; put(f, 120, 56);
        grid = add<StepGrid>(p, v); grid->setBounds(12, 94, kW - 24, kH - 104); tick(); }
    void paint(Graphics& g) override { for (auto& l : lx) text(g, l.first, l.second, 37, 130); }
    void tick() override { const auto& st = proc.status().seq[size_t(view.seq)]; const int play = jlimit(0, 15, st.pattern.load()); if (view.follow && play != view.pattern && st.running) { view.pattern = play; rebuild(); return; } for (int i = 0; i < 16; ++i) { pats[size_t(i)]->setToggleState(i == view.pattern, dontSendNotification); pats[size_t(i)]->setButtonText(i == play && st.running ? "[" + String(i + 1) + "]" : String(i + 1)); } follow->setToggleState(view.follow, dontSendNotification); grid->setPlayhead(play == view.pattern ? st.step.load() : -1); }
    void stateChanged() override { len->setValue(proc.project().seq[size_t(view.seq)].patterns[size_t(view.pattern)].length, dontSendNotification); grid->repaint(); }
private: std::array<Button*, 16> pats{}; StepGrid* grid = nullptr; NumBox* len = nullptr; Button* follow = nullptr; std::vector<std::pair<String, int>> lx;
};
// -------------------------------------------------------------------------------- CHAIN
class ChainPage : public Page {
public:
    ChainPage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        const int s = v.seq; const auto& q = p.project().seq[size_t(s)];
        add<Section>(p, s, "Pattern chain", std::vector<int>{P::Chain, P::SwitchQ, P::Phrase, P::Fill}, 4)->setBounds(12, 6, 520, 112);
        add<NumBox>(1, 16, 1, q.chainLen, [this, s](double d) { proc.edit([&](Project& z) { z.seq[size_t(s)].chainLen = uint8_t(d); }); repaint(); })->setBounds(556, 50, 110, 28);
        add<Button>("Next entry", [this, s] { proc.nextChainEntry(s); })->setBounds(686, 50, 120, 28);
        for (int i = 0; i < 16; ++i) { const auto& e = q.chain[size_t(i)]; const int x = 12 + (i / 8) * 594, y = 160 + (i % 8) * 60; auto ed = [this, s, i](auto f) { proc.edit([&](Project& z) { f(z.seq[size_t(s)].chain[size_t(i)]); }); };
            add<Choice>(numbers(1, 16, "Pattern "), e.pattern, [ed](int k) { ed([k](ChainEntry& c) { c.pattern = uint8_t(k); }); })->setBounds(x + 44, y + 20, 130, 28);
            add<NumBox>(1, 64, 1, e.repeats, [ed](double k) { ed([k](ChainEntry& c) { c.repeats = uint8_t(k); }); })->setBounds(x + 184, y + 20, 90, 28);
            add<NumBox>(0, 100, 1, e.weight, [ed](double k) { ed([k](ChainEntry& c) { c.weight = uint8_t(k); }); })->setBounds(x + 284, y + 20, 90, 28);
            add<Choice>(conditionNames(), int(e.cond), [ed](int k) { ed([k](ChainEntry& c) { c.cond = Condition(k); }); })->setBounds(x + 384, y + 20, 130, 28); } }
    void paint(Graphics& g) override { text(g, "Entries used", 556, 28, 120); const auto& q = proc.project().seq[size_t(view.seq)]; for (int i = 0; i < 16; ++i) { const int x = 12 + (i / 8) * 594, y = 160 + (i % 8) * 60; const bool used = i < q.chainLen; g.setColour(i == cur ? col::seq(view.seq) : used ? col::raised : col::panel); g.fillRoundedRectangle(float(x), float(y) + 20, 34, 28, 4); g.setColour(i == cur ? col::bg : used ? col::text : col::dim); g.setFont(font(14, true)); g.drawText(String(i + 1), x, y + 20, 34, 28, Justification::centred); text(g, "Pattern", x + 46, y + 1, 90); text(g, "Repeats", x + 186, y + 1, 90); text(g, "Weight", x + 286, y + 1, 90); text(g, "Condition", x + 386, y + 1, 120); } }
    void tick() override { const int c = proc.getParam(view.seq, P::Chain) > .5f && proc.status().seq[size_t(view.seq)].running ? proc.status().seq[size_t(view.seq)].chainPos.load() : -1; if (c != cur) { cur = c; repaint(); } }
private: int cur = -1;
};
struct Box { const char* title; std::vector<int> ids; int cols; int x, y, w, h; int power = -1; };
class SectionPage : public Page { public: SectionPage(QuadraphaseProcessor& p, View& v, const std::vector<Box>& b) : Page(p, v) { for (auto& s : b) add<Section>(p, v.seq, s.title, s.ids, s.cols, s.power)->setBounds(s.x, s.y, s.w, s.h); } };
static std::vector<Box> clockBoxes() { return {{"Tempo", {P::Sync, P::Bpm, P::RatioNum, P::RatioDen}, 4, 12, 6, 580, 130}, {"Meter and length", {P::TsNum, P::TsDen, P::ResetBars, P::LenOverride}, 4, 608, 6, 580, 130}, {"Step division", {P::Div, P::Tup, P::Swing, P::Groove, P::GrooveAmt}, 5, 12, 148, 580, 130}, {"Direction", {P::Dir, P::PingEnd, P::RotAmt}, 3, 608, 148, 580, 130}, {"Pattern output", {P::Prob, P::Transpose, P::Octave, P::VelScale, P::DurScale, P::GateScale, P::Accent, P::Ratchet}, 8, 12, 290, 1176, 130}}; }
static std::vector<Box> voiceBoxes() { return {{"Voices", {P::VMode, P::MMode, P::MaxPoly}, 3, 12, 6, 430, 130}, {"Unison", {P::UniVoices, P::UniDetune, P::UniOct, P::UniInt, P::UniVel}, 5, 456, 6, 732, 130}, {"MIDI routing", {P::Channel, P::InCh, P::ChMode, P::MpeFirst, P::MpeCount, P::BendRange}, 6, 12, 148, 700, 130}, {"Step aftertouch", {P::AtType}, 1, 726, 148, 462, 130}, {"Controllers (-1 = not sent)", {P::Program, P::ModWheel, P::Expression, P::Sustain, P::CcNum, P::CcVal, P::Pressure}, 7, 12, 290, 1176, 130}}; }
static std::vector<Box> feelBoxes() { return {{"Humanize", {P::HTime, P::HVel, P::HDur, P::HPitch, P::HDrift}, 5, 12, 6, 720, 130}, {"Ratchet shape", {P::VelDecay, P::GateDecay}, 2, 746, 6, 442, 130}, {"Pattern morph", {P::MorphSrc, P::MorphTgt, P::MorphAmt, P::MorphCurve, P::MorphMode, P::MorphSpeed}, 6, 12, 148, 1176, 130, P::MorphOn}}; }
// -------------------------------------------------------------------------------- TUNING
static std::vector<float> parseCents(const String& t) { std::vector<float> v; for (auto& s : StringArray::fromTokens(t, ", ;\n\t", "")) { s = s.trim(); if (s.isEmpty()) continue; if (s.containsChar('/')) { const double a = s.upToFirstOccurrenceOf("/", false, false).getDoubleValue(), b = s.fromFirstOccurrenceOf("/", false, false).getDoubleValue(); if (a > 0 && b > 0) v.push_back(float(1200 * std::log2(a / b))); } else v.push_back(s.getFloatValue()); } return v; }
class TuningPage : public Page {
public:
    TuningPage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        add<Section>(p, v.seq, "Tuning", std::vector<int>{P::Tuning, P::TuneRoot, P::ChMode, P::BendRange}, 4)->setBounds(12, 6, 580, 130);
        String t; const auto& pj = p.project(); for (int i = 0; i < pj.userTuningLen; ++i) t << (i ? ", " : "") << String(pj.userTuning[size_t(i)], 2);
        auto* e = add<TextField>(t, [this](String s) { const auto c = parseCents(s); if (c.empty() || c.back() <= 0) { note = "Not changed: enter cents or ratios; the last value is the octave and must be above 0."; repaint(); return; } proc.edit([&](Project& z) { z.userTuningLen = uint8_t(jmin<size_t>(64, c.size())); for (size_t i = 0; i < z.userTuningLen; ++i) z.userTuning[i] = c[i]; }); note = "User tuning has " + String(int(c.size())) + " degrees."; repaint(); }); e->setMultiLine(true); e->setReturnKeyStartsNewLine(false); e->setBounds(12, 180, 1176, 70);
        for (int i = 0; i < 12; ++i) { auto* n = add<NumBox>(-100, 100, .1, pj.centsOffset[size_t(i)], [this, i](double d) { proc.edit([&](Project& z) { z.centsOffset[size_t(i)] = float(d); }); }); n->setBounds(12 + i * 98, 330, 92, 28); }
        for (int i = 0; i < 12; ++i) { auto* b = add<ToggleButton>(String(StringArray::fromTokens(QP_NOTES, "|", "")[i])); b->setColour(ToggleButton::tickColourId, col::seq(v.seq)); b->setToggleState(pj.userScale[size_t(i)] != 0, dontSendNotification); b->onClick = [this, i, b] { proc.edit([&](Project& z) { z.userScale[size_t(i)] = b->getToggleState(); }); }; b->setBounds(12 + i * 98, 420, 92, 28); } }
    void paint(Graphics& g) override { text(g, "User tuning: cents or ratios, for example 100, 9/8, 316, 2/1. The last value is the octave.", 12, 158, 900, true); text(g, note, 12, 254, 900); text(g, "Cents offset per note (all sequencers)", 12, 306, 600, true); for (int i = 0; i < 12; ++i) text(g, StringArray::fromTokens(QP_NOTES, "|", "")[i], 16 + i * 98, 358, 60); text(g, "User scale, relative to the root (used when Scale is set to User)", 12, 396, 700, true); text(g, "Chords in a tuning other than 12-TET need Channel Mode set to MPE Zone and an MPE instrument: MIDI bends a whole channel at once.", 12, 470, 1100); }
private: String note;
};
// -------------------------------------------------------------------------------- ARP
class ArpPage : public Page {
public:
    ArpPage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        const int s = v.seq; auto sec = [&](const char* t, std::vector<int> ids, int c, int x, int y, int w) { add<Section>(p, s, t, ids, c)->setBounds(x, y, w, 130); };
        sec("Mode and input", {P::ArpMode, P::ArpExt, P::InCh}, 3, 12, 6, 400); sec("Order", {P::ArpType, P::ArpDir, P::ArpRange, P::ArpOct}, 4, 426, 6, 762);
        sec("Timing", {P::ArpRate, P::ArpTup, P::ArpGate, P::ArpSwing, P::ArpRatchet}, 5, 12, 148, 580); sec("Hold", {P::ArpHold, P::ArpHoldMode, P::ArpLatch, P::ArpRetrig}, 4, 608, 148, 580); sec("Expression", {P::ArpProb, P::ArpVel, P::ArpHuman}, 3, 12, 290, 400);
        const auto& q = p.project().seq[size_t(s)]; String o, iv; for (int i = 0; i < q.arpOrderLen; ++i) o << (i ? ", " : "") << (q.arpOrder[size_t(i)] + 1); for (int i = 0; i < q.arpIntervalLen; ++i) iv << (i ? ", " : "") << int(q.arpIntervals[size_t(i)]);
        auto list = [](const String& t) { std::vector<int> r; for (auto& x : StringArray::fromTokens(t, ", ;", "")) if (x.trim().isNotEmpty()) r.push_back(x.getIntValue()); return r; };
        add<TextField>(o, [this, s, list](String t) { const auto l = list(t); if (!l.empty()) proc.edit([&](Project& z) { auto& a = z.seq[size_t(s)]; a.arpOrderLen = uint8_t(jmin<size_t>(16, l.size())); for (size_t i = 0; i < a.arpOrderLen; ++i) a.arpOrder[i] = uint8_t(jlimit(1, 128, l[i]) - 1); }); })->setBounds(440, 330, 360, 28);
        add<TextField>(iv, [this, s, list](String t) { const auto l = list(t); if (!l.empty()) proc.edit([&](Project& z) { auto& a = z.seq[size_t(s)]; a.arpIntervalLen = uint8_t(jmin<size_t>(8, l.size())); for (size_t i = 0; i < a.arpIntervalLen; ++i) a.arpIntervals[i] = int8_t(jlimit(-24, 24, l[i])); }); })->setBounds(820, 330, 360, 28); }
    void paint(Graphics& g) override { text(g, "Custom Order: note numbers, lowest is 1", 440, 308, 360); text(g, "Interval Seq: jumps between notes", 820, 308, 360); text(g, "Notes held by this arpeggiator: " + String(proc.status().seq[size_t(view.seq)].held.load()), 12, 440, 500, true);
        const float w = float(kW - 24) / 75.f; int white = 0; for (int pass = 0; pass < 2; ++pass) { white = 0; for (int n = 0; n < 128; ++n) { const int pc = n % 12; const bool b = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; const bool on = ((n < 64 ? lo : hi) >> (n & 63)) & 1; Rectangle<float> r = b ? Rectangle<float>(12 + float(white) * w - w * .3f, 470, w * .6f, 60) : Rectangle<float>(12 + float(white) * w, 470, w - 1, 100); if ((pass == 1) == b) { g.setColour(on ? col::seq(view.seq) : b ? col::bg : Colour(0xffc6ccd1)); g.fillRect(r); if (pc == 0) { g.setColour(col::dim); g.setFont(font(11)); g.drawText("C" + String(n / 12 - 1), int(r.getX()), 572, 30, 14, Justification::left); } } if (!b) ++white; } } }
    void tick() override { const auto& s = proc.status().seq[size_t(view.seq)]; const auto a = s.heldLo.load(), b = s.heldHi.load(); if (a != lo || b != hi) { lo = a; hi = b; repaint(); } }
private: uint64_t lo = 0, hi = 0;
};
// -------------------------------------------------------------------------------- GENERATIVE
static std::vector<Box> genBoxes() { return {
    {"Generative engine", {P::Seed, P::Evolve, P::FreezeSeed, P::GenLoop, P::Combine, P::Chaos}, 6, 12, 6, 580, 116, P::GenOn}, {"Euclidean", {P::EucPulses, P::EucLen, P::EucRot}, 3, 604, 6, 286, 116, P::EucOn}, {"Cellular Automata", {P::CaRule, P::CaWidth, P::CaSeed}, 3, 902, 6, 286, 116, P::CaOn},
    {"Stochastic", {P::StoDensity, P::StoTilt}, 2, 12, 130, 190, 116, P::StoOn}, {"Probability", {P::PsLow, P::PsHigh}, 2, 212, 130, 190, 116, P::PsOn}, {"Markov", {P::MkAmt, P::MkTemp}, 2, 412, 130, 190, 116, P::MkOn}, {"Brownian", {P::BrAmt, P::BrRate}, 2, 612, 130, 186, 116, P::BrOn}, {"Fractal", {P::FrAmt, P::FrOct}, 2, 808, 130, 186, 116, P::FrOn}, {"Walk", {P::RwStep, P::RwRange}, 2, 1004, 130, 184, 116, P::RwOn},
    {"Mutation", {P::MuAmt, P::MuRate}, 2, 12, 254, 190, 116, P::MuOn}, {"Randomization (active while the engine is on)", {P::RDensity, P::RPitch, P::RVel, P::RDur, P::RTime, P::RDir, P::RVoice, P::RInsert, P::RDelete, P::RReplace}, 10, 212, 254, 976, 116},
    {"Constraints (always active)", {P::Scale, P::Root, P::NoteLo, P::NoteHi, P::MaxInt, P::RhythmGrid, P::GenPoly, P::VelLo, P::VelHi, P::DurLo, P::DurHi, P::DurGrid}, 6, 12, 378, 1176, 210}}; }
// -------------------------------------------------------------------------------- MODULATION
static StringArray modSources() { return {"Step trigger", "Step pitch", "Step velocity", "Step position", "Pattern number", "Random per step", "Arp trigger", "Arp pitch", "Arp velocity", "Beat phase", "Bar phase", "Gate open", "Parameter"}; }
static String readable(const char* id) { String o; for (const char* c = id; *c; ++c) { if (c != id && *c >= 'A' && *c <= 'Z') o << ' '; o << String::charToString(juce_wchar(c == id ? CharacterFunctions::toUpperCase(juce_wchar(*c)) : juce_wchar(*c))); } return o; }
class ModRow : public Component { public: ModRow(QuadraphaseProcessor& p, int i) : proc(p), idx(i) { build(); }
    void build() { items.clear(); const auto c = proc.project().mods[size_t(idx)]; int x = 40; auto put = [&](Component* k, int w) { items.add(k); addAndMakeVisible(k); k->setBounds(x, 4, w, 26); x += w + 6; }; auto ed = [this](auto f) { proc.edit([&](Project& z) { f(z.mods[size_t(idx)]); }); };
        auto* t = new ToggleButton(); t->setColour(ToggleButton::tickColourId, col::text); t->setToggleState(c.on, dontSendNotification); t->onClick = [ed, t] { ed([t](ModConn& m) { m.on = t->getToggleState(); }); }; put(t, 46);
        put(new Choice(numbers(1, 4, "Seq "), c.srcSeq, [ed](int k) { ed([k](ModConn& m) { m.srcSeq = uint8_t(k); }); }), 74);
        put(new Choice(modSources(), c.srcKind, [ed, this](int k) { ed([k](ModConn& m) { m.srcKind = uint8_t(k); }); juce::Component::SafePointer<ModRow> s(this); MessageManager::callAsync([s] { if (s) s->build(); }); }), 134);
        StringArray all, dst; std::vector<int> ids; int di = 0; for (int i = 0; i < P::Count; ++i) { all.add(readable(kParams[size_t(i)].id)); if (kParams[size_t(i)].flags & M) { if (i == c.dstParam) di = int(ids.size()); ids.push_back(i); dst.add(readable(kParams[size_t(i)].id)); } }
        auto* sp = new Choice(all, c.srcParam, [ed](int k) { ed([k](ModConn& m) { m.srcParam = int16_t(k); }); }); sp->setEnabled(c.srcKind == int(ModSrc::Parameter)); sp->setAlpha(sp->isEnabled() ? 1.f : .35f); put(sp, 116);
        put(new Choice(numbers(1, 4, "Seq "), c.dstSeq, [ed](int k) { ed([k](ModConn& m) { m.dstSeq = uint8_t(k); }); }), 74); put(new Choice(dst, di, [ed, ids](int k) { ed([k, &ids](ModConn& m) { m.dstParam = int16_t(ids[size_t(k)]); }); }), 130);
        put(new NumBox(-100, 100, .5, c.amount * 100, [ed](double k) { ed([k](ModConn& m) { m.amount = float(k / 100); }); }), 150);
        put(new Choice({"Unipolar", "Inverted", "Bipolar"}, c.polarity, [ed](int k) { ed([k](ModConn& m) { m.polarity = uint8_t(k); }); }), 96); put(new Choice({"Linear", "Exponential", "Logarithmic", "S-curve", "4 steps"}, c.curve, [ed](int k) { ed([k](ModConn& m) { m.curve = uint8_t(k); }); }), 110); put(new NumBox(0, 5, .01, c.slew, [ed](double k) { ed([k](ModConn& m) { m.slew = float(k); }); }), 100); }
    void paint(Graphics& g) override { g.setColour(idx & 1 ? col::bg : col::panel); g.fillAll(); g.setColour(col::dim); g.setFont(font(13)); g.drawText(String(idx + 1), 4, 4, 28, 26, Justification::centredRight); }
private: QuadraphaseProcessor& proc; int idx; OwnedArray<Component> items; };
class ModPage : public Page { public: ModPage(QuadraphaseProcessor& p, View& v) : Page(p, v) { auto* c = add<Component>(); removeChildComponent(c); for (int i = 0; i < kMods; ++i) { auto* r = new ModRow(p, i); rows.add(r); c->addAndMakeVisible(r); r->setBounds(0, i * 34, kW - 40, 34); } c->setSize(kW - 40, kMods * 34); auto* vp = add<Viewport>(); vp->setViewedComponent(c, false); vp->setScrollBarsShown(true, false); vp->setBounds(12, 34, kW - 24, kH - 70); }
    void paint(Graphics& g) override { const std::pair<const char*, int> h[] = {{"On", 40}, {"Source", 92}, {"Signal", 172}, {"Source param", 312}, {"Target", 434}, {"Parameter", 514}, {"Amount %", 650}, {"Polarity", 806}, {"Curve", 908}, {"Slew s", 1024}}; for (auto& k : h) text(g, k.first, k.second + 14, 12, 130); text(g, "Rows apply from top to bottom. Every source is read from the previous control tick, so feedback loops stay bounded.", 12, kH - 28, 1100); }
private: OwnedArray<ModRow> rows; };
// -------------------------------------------------------------------------------- SCENES & PRESETS
class ScenePage : public Page, public ListBoxModel {
public:
    ScenePage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        for (int i = 0; i < 32; ++i) { auto* b = add<Button>("", [this, i] { if (sel == i && proc.hasScene(i)) proc.recallScene(i); sel = i; name->setText(proc.sceneName(i), false); tick(); }); b->setBounds(12 + (i % 4) * 176, 40 + (i / 4) * 48, 170, 42); cell[size_t(i)] = b; }
        name = add<TextEditor>(); name->setFont(font(14)); name->setBounds(12, 454, 240, 30); auto btn = [&](const char* t, int x, int w, int y, std::function<void()> f) { add<Button>(t, std::move(f))->setBounds(x, y, w, 30); };
        btn("Store", 262, 80, 454, [this] { proc.storeScene(sel, name->getText()); tick(); }); btn("Recall", 348, 80, 454, [this] { proc.recallScene(sel); }); btn("Rename", 434, 80, 454, [this] { proc.renameScene(sel, name->getText()); tick(); }); btn("Duplicate", 520, 90, 454, [this] { duplicate(); }); btn("Clear", 616, 90, 454, [this] { proc.clearScene(sel); tick(); });
        add<Choice>(StringArray{"Immediately", "Next bar", "Next pattern cycle (Seq 1)", "Every N bars", "Morph over N bars"}, p.sceneMode(), [this](int k) { proc.sceneMode() = k; })->setBounds(12, 520, 240, 30); add<NumBox>(1, 64, 1, p.sceneBars(), [this](double d) { proc.sceneBars() = int(d); })->setBounds(262, 520, 120, 30);
        list = add<ListBox>("Presets", this); list->setRowHeight(24); list->setBounds(740, 40, 448, 404); pname = add<TextEditor>(); pname->setFont(font(14)); pname->setBounds(740, 454, 448, 30); refresh();
        btn("Load", 740, 84, 492, [this] { load(list->getSelectedRow()); }); btn("Save", 831, 84, 492, [this] { const auto n = File::createLegalFileName(pname->getText().trim()); if (n.isEmpty()) return say("Type a name first."); say(proc.savePreset(QuadraphaseProcessor::presetFolder().getChildFile(n + ".qpreset"), n) ? "Saved " + n : "Could not write the preset file"); refresh(); });
        btn("Rename", 922, 84, 492, [this] { const auto f = file(); const auto n = File::createLegalFileName(pname->getText().trim()); if (!f.existsAsFile() || n.isEmpty()) return say("Select a user preset and type the new name."); const auto t = f.getSiblingFile(n + ".qpreset"); say(!t.exists() && f.moveFileTo(t) ? "Renamed to " + n : "That name is already used"); refresh(); });
        btn("Duplicate", 1013, 84, 492, [this] { const auto f = file(); if (!f.existsAsFile()) return say("Select a user preset."); say(f.copyFileTo(f.getNonexistentSibling()) ? "Duplicated" : "Could not copy the file"); refresh(); }); btn("Delete", 1104, 84, 492, [this] { const auto f = file(); if (!f.existsAsFile()) return say("Factory presets cannot be deleted."); say(f.moveToTrash() ? "Moved to the trash" : "Could not delete the file"); refresh(); });
        btn("Import file", 740, 130, 530, [this] { fc = std::make_unique<FileChooser>("Import preset", File{}, "*.qpreset"); fc->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c) { const auto f = c.getResult(); if (f == File{}) return; if (!proc.loadPreset(f)) return say("This is not a Quadraphase preset, or it is damaged."); auto t = QuadraphaseProcessor::presetFolder().getChildFile(f.getFileName()); if (t != f) f.copyFileTo(t.exists() ? t.getNonexistentSibling() : t); say("Imported " + f.getFileNameWithoutExtension()); refresh(); }); });
        btn("Export file", 877, 130, 530, [this] { fc = std::make_unique<FileChooser>("Export preset", File::getSpecialLocation(File::userDocumentsDirectory).getChildFile((proc.presetName().isEmpty() ? "Preset" : proc.presetName()) + ".qpreset"), "*.qpreset"); fc->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this](const FileChooser& c) { const auto f = c.getResult(); if (f != File{}) say(proc.savePreset(f.withFileExtension("qpreset"), f.getFileNameWithoutExtension()) ? "Exported" : "Could not write the file"); }); }); tick(); }
    void paint(Graphics& g) override { text(g, "Scenes: click to select, click again to recall", 12, 14, 500, true); text(g, "Presets", 740, 14, 300, true); text(g, "Switch scenes", 12, 498, 200); text(g, "N bars", 262, 498, 100); text(g, msg, 740, 566, 448); }
    void tick() override { for (int i = 0; i < 32; ++i) { auto* b = cell[size_t(i)]; const bool has = proc.hasScene(i); const String t = String(i + 1) + (has ? "  " + proc.sceneName(i) : "") + (i == proc.pendingScene ? "  ..." : ""); if (b->getButtonText() != t) b->setButtonText(t); const auto c = i == proc.currentScene ? col::seq(1).darker(.7f) : has ? col::raised : col::panel; if (b->findColour(TextButton::buttonColourId) != c) b->setColour(TextButton::buttonColourId, c); const auto tc = i == sel ? col::seq(0) : col::text; if (b->findColour(TextButton::textColourOffId) != tc) b->setColour(TextButton::textColourOffId, tc); } }
private:
    int getNumRows() override { return factory::count() + user.size(); }
    void paintListBoxItem(int r, Graphics& g, int w, int h, bool s) override { if (s) { g.setColour(col::line); g.fillRect(0, 0, w, h); } const bool f = r < factory::count(); g.setColour(col::text); g.setFont(font(14)); g.drawText(f ? String(factory::name(r)) : user[r - factory::count()], 10, 0, w - 90, h, Justification::centredLeft); g.setColour(col::dim); g.setFont(font(12)); g.drawText(f ? "Factory" : "User", w - 70, 0, 60, h, Justification::centredRight); }
    void selectedRowsChanged(int r) override { if (r >= factory::count() && r < getNumRows()) pname->setText(user[r - factory::count()], false); }
    void listBoxItemDoubleClicked(int r, const MouseEvent&) override { load(r); }
    void load(int r) { if (r < 0) return say("Select a preset first."); if (r < factory::count()) { proc.loadFactory(r); say("Loaded " + String(factory::name(r))); } else say(proc.loadPreset(file()) ? "Loaded " + user[r - factory::count()] : "This preset file is damaged."); }
    File file() const { const int r = list->getSelectedRow() - factory::count(); return r >= 0 && r < user.size() ? QuadraphaseProcessor::presetFolder().getChildFile(user[r] + ".qpreset") : File{}; }
    void duplicate() { if (!proc.hasScene(sel)) return; for (int k = 1; k < 32; ++k) { const int t = (sel + k) % 32; if (!proc.hasScene(t)) { proc.copyScene(sel, t); sel = t; tick(); return; } } }
    void refresh() { user = proc.userPresets(); list->updateContent(); list->repaint(); } void say(const String& s) { msg = s; repaint(); }
    std::array<Button*, 32> cell{}; TextEditor *name = nullptr, *pname = nullptr; ListBox* list = nullptr; StringArray user; int sel = 0; String msg; std::unique_ptr<FileChooser> fc;
};
// -------------------------------------------------------------------------------- EXPORT
class ExportPage : public Page {
public:
    ExportPage(QuadraphaseProcessor& p, View& v) : Page(p, v) {
        kind = add<Choice>(StringArray{"One sequencer", "All sequencers (one track each)", "One pattern (one cycle)", "Pattern chain (one pass)", "Current scene, as stored", "Generated notes, before the arpeggiator", "Arpeggiator output"}, 1, [this](int) { sync(); }); kind->setBounds(12, 40, 360, 32);
        seq = add<Choice>(numbers(1, 4, "Sequencer "), v.seq, [](int) {}); seq->setBounds(12, 110, 170, 32); pat = add<Choice>(numbers(1, 16, "Pattern "), v.pattern, [](int) {}); pat->setBounds(202, 110, 170, 32); bars = add<NumBox>(1, 512, 1, 8, [](double) {}); bars->setBounds(12, 180, 170, 32);
        add<Button>("Export MIDI file", [this] { go(); })->setBounds(12, 240, 200, 40); sync(); }
    void paint(Graphics& g) override { text(g, "What to export", 12, 18, 300); text(g, "Sequencer", 12, 88, 160); text(g, "Pattern", 202, 88, 160); text(g, "Length in bars", 12, 158, 160); text(g, msg, 12, 292, 1100, true); text(g, "The file contains the notes, velocities, durations, channels, controllers, tempo and time signature of a playback from the start.", 12, 330, 1100); text(g, "Chords currently held in an arpeggiator are included.", 12, 350, 1100); }
private:
    void sync() { using K = midiexport::Kind; const auto k = K(kind->getSelectedItemIndex()); seq->setEnabled(k != K::AllSequencers && k != K::Scene); pat->setEnabled(k == K::Pattern); bars->setEnabled(k != K::Pattern && k != K::Chain); for (Component* c : {static_cast<Component*>(seq), static_cast<Component*>(pat), static_cast<Component*>(bars)}) c->setAlpha(c->isEnabled() ? 1.f : .35f); }
    void go() { auto j = proc.exportJob(); j.kind = midiexport::Kind(kind->getSelectedItemIndex()); j.seq = seq->getSelectedItemIndex(); j.pattern = pat->getSelectedItemIndex(); j.bars = int(bars->getValue());
        if (j.kind == midiexport::Kind::Scene && !proc.sceneProject(proc.currentScene)) { msg = "No scene is active. Store or recall one first."; repaint(); return; }
        fc = std::make_unique<FileChooser>("Export MIDI", File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("Quadraphase.mid"), "*.mid");
        fc->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this, j](const FileChooser& c) mutable { const auto f = c.getResult(); if (f == File{}) return; if (j.kind == midiexport::Kind::Scene) { j.base.project = proc.sceneProject(proc.currentScene); if (!j.base.project) return; } msg = proc.exportMidi(j, f.withFileExtension("mid")) ? "Saved " + f.withFileExtension("mid").getFileName() : "Could not write the file"; repaint(); }); }
    Choice *kind = nullptr, *seq = nullptr, *pat = nullptr; NumBox* bars = nullptr; String msg; std::unique_ptr<FileChooser> fc;
};
std::unique_ptr<Page> makePage(int tab, int sub, QuadraphaseProcessor& p, View& v) {
    std::unique_ptr<Page> r;
    switch (tab) {
        case 1: switch (sub) { case 1: r = std::make_unique<ChainPage>(p, v); break; case 2: r = std::make_unique<SectionPage>(p, v, clockBoxes()); break; case 3: r = std::make_unique<SectionPage>(p, v, voiceBoxes()); break; case 4: r = std::make_unique<TuningPage>(p, v); break; case 5: r = std::make_unique<SectionPage>(p, v, feelBoxes()); break; default: r = std::make_unique<StepsPage>(p, v); } break;
        case 2: r = std::make_unique<ArpPage>(p, v); break; case 3: r = std::make_unique<SectionPage>(p, v, genBoxes()); break; case 4: r = std::make_unique<ModPage>(p, v); break; case 5: r = std::make_unique<ScenePage>(p, v); break; case 6: r = std::make_unique<ExportPage>(p, v); break; default: r = std::make_unique<MainPage>(p, v); }
    r->setSize(kW, kH); return r;
}
}
