#include "Morph.h"
namespace qp::morph {
Step blend(const Step& a, const Step& b, float x, float flip) noexcept {
    if (x <= 0) return a;
    if (x >= 1) return b;
    const bool far = x >= flip;
    auto lerp = [x](float p, float q) { return p + (q - p) * x; };
    auto li = [&](int p, int q) { return iround(double(lerp(float(p), float(q)))); };
    Step o = far ? b : a;          // discrete: active, accent, tie, skip, condition, CC number
    o.ratchet = uint8_t(clampv(li(a.ratchet, b.ratchet), 1, kMaxRatchet));
    o.repeat = far ? b.repeat : a.repeat;
    o.noteShift = int8_t(li(a.noteShift, b.noteShift)); o.octShift = int8_t(li(a.octShift, b.octShift));
    if (a.ccNum == b.ccNum) o.ccVal = uint8_t(li(a.ccVal, b.ccVal));
    if (a.press >= 0 && b.press >= 0) o.press = int8_t(li(a.press, b.press));
    o.prob = lerp(a.prob, b.prob); o.timing = lerp(a.timing, b.timing); o.bend = lerp(a.bend, b.bend);
    for (size_t i = 0; i < kVoices; ++i) {
        const auto &p = a.v[i], &q = b.v[i]; auto& r = o.v[i];
        if (p.on && q.on) {
            r.pitch = uint8_t(li(p.pitch, q.pitch)); r.vel = uint8_t(li(p.vel, q.vel));
            r.dur = lerp(p.dur, q.dur); r.gate = lerp(p.gate, q.gate); r.bend = lerp(p.bend, q.bend);
            if (p.cc >= 0 && q.cc >= 0) r.cc = int8_t(li(p.cc, q.cc));
            if (p.press >= 0 && q.press >= 0) r.press = int8_t(li(p.press, q.press));
        } else if (p.on || q.on) {
            r = p.on ? p : q; r.vel = uint8_t(clampv(iround(r.vel * (p.on ? 1 - x : x)), 0, 127)); r.on = r.vel > 0;
        }
    }
    return o;
}
}
