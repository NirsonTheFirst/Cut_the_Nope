#pragma once

namespace game {

class State;

class Frame {
public:
    void reset();
    void advance(State& state, double elapsed);
    double blend() const { return blend_; }

private:
    double accumulator_ = 0.0;
    double blend_ = 1.0;
    bool hasPreviousStep_ = false;
};

}
