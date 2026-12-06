#pragma once

#include "rope.h"

#include <optional>

namespace game {

enum class Action {
    none, pause, step, reset, cutNearCandy, cutMiddleRope, cutUpperRope,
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
    void setSettings(rope::Settings settings);
    bool swipe(rope::Vec first, rope::Vec last, double blend = 1.0);
    void advance();

private:
    void reset(rope::Settings settings);
    void startDemo(int cutStep);
    void tick();

    rope::Scene scene_;
    bool running_ = false;
    std::optional<int> scheduledCut_;
};

}
