#include "StepGrid.h"
namespace qp::ui {
juce::StringArray laneNames() { return {"Pitch", "Velocity", "Duration", "Gate", "Probability", "Ratchet", "Timing Offset", "Note Shift", "Octave Shift", "Repeat", "Pitch Bend", "Aftertouch", "MIDI CC", "Voice Bend", "Voice CC", "Voice Aftertouch"}; }
juce::StringArray conditionNames() { return {"Always", "Every 2nd", "Every 3rd", "Every 4th", "First", "Last", "Fill", "Not Fill", "Cycle Prob."}; }
// Lane values are edited as 0..1.
float StepGrid::get(const Step& s, Lane l, int v) {
    const auto& x = s.v[size_t(v)];
    switch (l) { case Lane::Velocity: return x.vel / 127.f; case Lane::Duration: return std::sqrt(x.dur / 16.f); case Lane::Gate: return x.gate / 2; case Lane::Probability: return s.prob; case Lane::Ratchet: return (s.ratchet - 1) / 15.f; case Lane::Timing: return s.timing + .5f; case Lane::NoteShift: return (s.noteShift + 24) / 48.f; case Lane::Octave: return (s.octShift + 4) / 8.f; case Lane::Repeat: return (s.repeat - 1) / 7.f; case Lane::Bend: return (s.bend + 1) / 2; case Lane::Pressure: return (s.press + 1) / 128.f; case Lane::Cc: return s.ccNum < 0 ? 0 : (s.ccVal + 1) / 128.f; case Lane::VoiceBend: return (x.bend + 1) / 2; case Lane::VoiceCc: return (x.cc + 1) / 128.f; case Lane::VoicePressure: return (x.press + 1) / 128.f; default: return 0; }
}
void StepGrid::set(Step& s, Lane l, int v, float f) {
    auto& x = s.v[size_t(v)]; f = juce::jlimit(0.f, 1.f, f); auto r = [f](float a, float b) { return juce::roundToInt(a + f * (b - a)); }; const float c = std::abs(f - .5f) < .03f ? .5f : f;
    switch (l) { case Lane::Velocity: x.vel = uint8_t(r(1, 127)); break; case Lane::Duration: x.dur = juce::jmax(.05f, std::round(f * f * 16 * 20) / 20); break; case Lane::Gate: x.gate = juce::jmax(.02f, f * 2); break; case Lane::Probability: s.prob = f; break; case Lane::Ratchet: s.ratchet = uint8_t(r(1, 16)); break; case Lane::Timing: s.timing = c - .5f; break; case Lane::NoteShift: s.noteShift = int8_t(r(-24, 24)); break; case Lane::Octave: s.octShift = int8_t(r(-4, 4)); break; case Lane::Repeat: s.repeat = uint8_t(r(1, 8)); break; case Lane::Bend: s.bend = c * 2 - 1; break; case Lane::Pressure: s.press = int8_t(r(-1, 127)); break; case Lane::Cc: { const int k = r(-1, 127); if (k < 0) s.ccNum = -1; else { if (s.ccNum < 0) s.ccNum = 74; s.ccVal = uint8_t(k); } break; } case Lane::VoiceBend: x.bend = c * 2 - 1; break; case Lane::VoiceCc: x.cc = int8_t(r(-1, 127)); break; case Lane::VoicePressure: x.press = int8_t(r(-1, 127)); break; default: break; }
}
juce::String StepGrid::show(const Step& s, Lane l, int v) {
    const auto& x = s.v[size_t(v)]; auto off = [](int k) { return k < 0 ? juce::String("-") : juce::String(k); };
    switch (l) { case Lane::Velocity: return juce::String(x.vel); case Lane::Duration: return juce::String(x.dur, 2); case Lane::Gate: return juce::String(juce::roundToInt(x.gate * 100)); case Lane::Probability: return juce::String(juce::roundToInt(s.prob * 100)); case Lane::Ratchet: return juce::String(s.ratchet); case Lane::Timing: return juce::String(juce::roundToInt(s.timing * 100)); case Lane::NoteShift: return juce::String(s.noteShift); case Lane::Octave: return juce::String(s.octShift); case Lane::Repeat: return juce::String(s.repeat); case Lane::Bend: return juce::String(juce::roundToInt(s.bend * 100)); case Lane::Pressure: return off(s.press); case Lane::Cc: return s.ccNum < 0 ? "-" : juce::String(s.ccVal); case Lane::VoiceBend: return juce::String(juce::roundToInt(x.bend * 100)); case Lane::VoiceCc: return off(x.cc); case Lane::VoicePressure: return off(x.press); default: return {}; }
}
void StepGrid::paint(juce::Graphics& g) {
    const auto& p = pat(); const int n = p.length; const auto r = plot(); const float w = float(getWidth() - kLeft) / float(n); const auto c = col::seq(view.seq);
    g.setColour(col::panel); g.fillRect(r); g.setFont(font(11));
    auto X = [&](int i) { return float(kLeft) + float(i) * w; };
    if (view.lane == Lane::Pitch) {
        const float h = float(r.getHeight()) / kNotes; static const char* nn[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const auto lp = proc.liveParams(view.seq);
        for (int k = 0; k < kNotes; ++k) { const int note = view.lowNote + k; const float y = float(r.getBottom()) - float(k + 1) * h; const int pc = note % 12; const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; if (black) { g.setColour(col::bg.withAlpha(.45f)); g.fillRect(float(kLeft), y, float(r.getWidth()), h); } if (pc == 0) { g.setColour(col::line); g.fillRect(float(kLeft), y + h - 1, float(r.getWidth()), 1.f); } g.setColour(pc == 0 ? col::text : col::dim); if (pc == 0 || h > 11) g.drawText(juce::String(nn[pc]) + juce::String(note / 12 - 1), 0, int(y), kLeft - 8, int(h) + 1, juce::Justification::centredRight); }
        for (int i = 0; i < n; ++i) { const auto& s = p.steps[size_t(i)]; for (int v = kVoices; --v >= 0;) { const auto& x = s.v[size_t(v)]; if (!x.on) continue; const int k = x.pitch - view.lowNote; if (k < 0 || k >= kNotes) continue; const float len = juce::jlimit(.25f, float(n - i), x.dur * x.gate); juce::Rectangle<float> q(X(i) + 1, float(r.getBottom()) - float(k + 1) * h + 1, len * w - 2, h - 2); g.setColour(!s.active ? col::line : c.withAlpha(v == view.voice || view.chord ? 1.f : .5f)); g.fillRoundedRectangle(q, 2); if (v == view.voice && s.active) { g.setColour(col::text); g.drawRoundedRectangle(q, 2, 1); } } }
    } else {
        const bool bip = view.lane == Lane::Timing || view.lane == Lane::NoteShift || view.lane == Lane::Octave || view.lane == Lane::Bend || view.lane == Lane::VoiceBend; const float H = float(r.getHeight());
        for (int i = 0; i < n; ++i) { const auto& s = p.steps[size_t(i)]; const float f = juce::jlimit(0.f, 1.f, get(s, view.lane, view.voice)), y = float(r.getBottom()) - f * H, base = bip ? float(r.getCentreY()) : float(r.getBottom()); g.setColour(s.active ? c.withAlpha(.8f) : col::line); g.fillRect(X(i) + 2, juce::jmin(y, base), w - 4, juce::jmax(2.f, std::abs(base - y))); if (w > 17) { g.setColour(col::text); g.drawText(show(s, view.lane, view.voice), int(X(i)), r.getY() + 4, int(w), 14, juce::Justification::centred); } }
        g.setColour(col::dim); g.drawFittedText(laneNames()[int(view.lane)], 0, r.getCentreY() - 16, kLeft - 8, 32, juce::Justification::centredRight, 2);
    }
    for (int i = 0; i <= n; ++i) { g.setColour(i % 4 == 0 ? col::line : col::line.withAlpha(.35f)); g.fillRect(X(i), float(r.getY()), 1.f, float(r.getHeight())); }
    for (int i = 0; i < n; ++i) if (w > 13 || i % 4 == 0) { g.setColour(i == head ? col::text : col::dim); g.drawText(juce::String(i + 1), int(X(i)), 0, juce::jmax(20, int(w)), 15, w > 13 ? juce::Justification::centred : juce::Justification::centredLeft); }
    static const char* rows[] = {"Active", "Accent", "Tie", "Skip", "Condition"};
    for (int k = 0; k < kFlags; ++k) { const int y = r.getBottom() + 6 + k * kFlag; g.setColour(col::dim); g.setFont(font(12)); g.drawText(rows[k], 0, y, kLeft - 8, kFlag, juce::Justification::centredRight);
        for (int i = 0; i < n; ++i) { const auto& s = p.steps[size_t(i)]; const bool on = k == 0 ? s.active : k == 1 ? s.accent : k == 2 ? s.tie : k == 3 ? s.skip : s.cond != Condition::Always; juce::Rectangle<float> q(X(i) + 1, float(y) + 1, w - 2, kFlag - 2); g.setColour(on ? (k == 0 ? c : k == 3 ? col::warn : c.withAlpha(.6f)) : col::raised); g.fillRoundedRectangle(q, 2); if (k == 4 && on && w > 13) { static const char* sh[] = {"", "/2", "/3", "/4", "1st", "end", "F", "!F", "%"}; g.setColour(col::bg); g.setFont(font(11, true)); g.drawText(sh[int(s.cond)], q.toNearestInt(), juce::Justification::centred); } } }
    if (head >= 0 && head < n) { g.setColour(col::text.withAlpha(.14f)); g.fillRect(X(head), 0.f, w, float(getHeight())); }
}
void StepGrid::mouseDown(const juce::MouseEvent& e) {
    dragRow = -1; if (e.x < kLeft) return; const int i = stepAt(e.x), fy = e.y - plot().getBottom() - 6; const auto s = pat().steps[size_t(i)];
    if (fy >= 0) { dragRow = juce::jlimit(0, kFlags - 1, fy / kFlag);
        if (dragRow == 4) { juce::PopupMenu m; const auto cn = conditionNames(); for (int k = 0; k < cn.size(); ++k) m.addItem(k + 1, cn[k], true, int(s.cond) == k); const int sq = view.seq, pt = view.pattern; juce::Component::SafePointer<StepGrid> self(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(), [self, i, sq, pt](int r) { if (r > 0 && self) { self->proc.edit([&](Project& p) { p.seq[size_t(sq)].patterns[size_t(pt)].steps[size_t(i)].cond = Condition(r - 1); }); self->repaint(); } }); dragRow = -2; return; }
        paintOn = !(dragRow == 0 ? s.active : dragRow == 1 ? s.accent : dragRow == 2 ? s.tie : s.skip); }
    change(e, true);
}
void StepGrid::mouseDrag(const juce::MouseEvent& e) { if (dragRow != -2) change(e, false); }
void StepGrid::change(const juce::MouseEvent& e, bool down) {
    if (e.x < kLeft && down) return; const int i = stepAt(e.x); const auto r = plot();
    proc.edit([&](Project& p) { auto& s = p.seq[size_t(view.seq)].patterns[size_t(view.pattern)].steps[size_t(i)];
        if (dragRow >= 0) { (dragRow == 0 ? s.active : dragRow == 1 ? s.accent : dragRow == 2 ? s.tie : s.skip) = paintOn; return; }
        if (e.mods.isRightButtonDown()) { s.active = 0; return; }
        if (view.lane == Lane::Pitch) { const int note = juce::jlimit(0, 127, view.lowNote + juce::jlimit(0, kNotes - 1, (r.getBottom() - e.y) * kNotes / juce::jmax(1, r.getHeight())));
            if (view.chord) { if (!down) return; if (!s.active) { for (auto& v : s.v) v.on = 0; s.active = 1; } for (auto& v : s.v) if (v.on && v.pitch == note) { v.on = 0; if (std::none_of(s.v.begin(), s.v.end(), [](const StepVoice& q) { return q.on; })) s.active = 0; return; } for (auto& v : s.v) if (!v.on) { v = StepVoice{}; v.on = 1; v.pitch = uint8_t(note); return; } }
            else { auto& v = s.v[size_t(view.voice)]; if (down && s.active && v.on && v.pitch == note) { v.on = 0; if (std::none_of(s.v.begin(), s.v.end(), [](const StepVoice& q) { return q.on; })) { v.on = 1; s.active = 0; } return; } if (!s.active && view.voice) for (auto& q : s.v) q.on = 0; v.on = 1; v.pitch = uint8_t(note); s.active = 1; } }
        else set(s, view.lane, view.voice, float(r.getBottom() - e.y) / float(juce::jmax(1, r.getHeight()))); });
    repaint();
}
void StepGrid::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& d) { if (view.lane == Lane::Pitch) { view.lowNote = juce::jlimit(0, 128 - kNotes, view.lowNote + (d.deltaY > 0 ? 2 : -2)); repaint(); } }
}
