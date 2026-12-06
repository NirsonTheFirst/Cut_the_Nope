#include "frame.h"
#include "state.h"

#include <algorithm>

namespace game {
namespace {

constexpr double maximumFrameTime = 0.05;

}

void Frame::reset()
{
    accumulator_ = 0;
    blend_ = 1;
    hasPreviousStep_ = false;
}

void Frame::advance(State& state, double elapsed)
{
    if (!state.running()) {
        reset();
        return;
    }

    //limit how much time we catch up after a long frame
    if (elapsed > 0) accumulator_ += std::min(elapsed, maximumFrameTime);
    while (state.running() && accumulator_ >= rope::timeStep) {
        state.advance();
        accumulator_ -= rope::timeStep;
        hasPreviousStep_ = true;
    }

    //draw between physics steps while playing and use the exact state when stopped
    blend_ = state.running() && hasPreviousStep_ ? accumulator_ / rope::timeStep : 1.0;
}

}
