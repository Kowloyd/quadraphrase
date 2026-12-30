#pragma once
#include "../Core/Model.h"
namespace qp::tuning {
struct Tuned { int note; float cents; };
// Maps a key number to the nearest MIDI note plus a deviation in cents. Keys count scale
// degrees from the reference note, so 19 keys above it is one octave in 19-TET.
inline Tuned map(int key, int tuningId, int ref, const Project& p) noexcept {
    static constexpr int tet[] = {12, 19, 24, 31, 53};
    const int d = key - ref;
    double cents = ref * 100.0;
    if (tuningId < 5) cents += d * 1200.0 / tet[clampv(tuningId, 0, 4)];
    else {
        const int n = clampv<int>(p.userTuningLen, 1, 64);
        const int oct = d >= 0 ? d / n : -((-d + n - 1) / n), deg = d - oct * n;
        cents += oct * double(p.userTuning[size_t(n - 1)]) + (deg ? double(p.userTuning[size_t(deg - 1)]) : 0.0);
    }
    cents += double(p.centsOffset[size_t(tuningId == 0 ? ((key % 12) + 12) % 12 : ((d % 12) + 12) % 12)]);
    const int note = clampv(iround(cents / 100.0), 0, 127);
    return {note, float(cents - note * 100.0)};
}
}
