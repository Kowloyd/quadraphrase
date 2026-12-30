#pragma once
#include "../Core/Model.h"
// Editing operations. Message thread only.
namespace qp::ops {
void clear(Pattern&);
void randomize(Pattern&, uint64_t seed, float density, const Project&, const ParamArray&);
void mutate(Pattern&, uint64_t seed, float amount, const Project&, const ParamArray&);
void rotate(Pattern&, int steps);
}
