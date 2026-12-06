#pragma once

#include "rope.h"

#include <optional>

namespace game {

enum class Action {
    none, pause, reset, cutNearCandy, cutMiddleRope, cutUpperRope,
    veryEarly, early, accurate, late, shorter, longer
};

class State {
public:
    const rope::Scene& scene() const { return scene_; }
    bool running() const { return running_; }
    bool canCut() const;
    bool finished() const;
    bool trigger(Action action);
    bool setLength(double length);
    bool swipe(rope::Vec first, rope::Vec last);
    void advance();

private:
    void reset(rope::Settings settings);
    void startDemo(int cutStep);

    rope::Scene scene_;
    bool running_ = false;
    std::optional<int> scheduledCut_;
};

}
