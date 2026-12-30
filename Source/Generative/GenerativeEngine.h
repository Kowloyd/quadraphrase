#pragma once
#include "CellularAutomata.h"
#include "Euclidean.h"
#include "Markov.h"
#include "Stochastic.h"
#include "Walks.h"
namespace qp {
// Order of application: triggers -> pitch -> mutation -> randomisation -> constraints.
class GenerativeEngine {
public:
    void learn(const Pattern& p, int len) noexcept { markov.learn(p, len); }
    void reset() noexcept { lastKey = -1; }
    static int remapStep(const GenCtx&, int idx) noexcept;       // mutation swaps and random direction
    void apply(const GenCtx&, StepOut&, const Step& src) noexcept;
    void constrain(const GenCtx&, StepOut&, bool scaleOk) noexcept; // always active
private:
    gen::CellularAutomata ca; gen::Markov markov; gen::Brownian brown; gen::RandomWalk walk;
    int lastKey = -1;
};
}
