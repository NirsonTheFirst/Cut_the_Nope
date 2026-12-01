#pragma once

#include "rope.h"

namespace game {

enum class Action {
    none, toggle, reset, cut, early, accurate, shorter, longer
};

struct State {
    rope::Scene scene;
    bool running = false;
    int scheduledCut = 0;

    bool canCut() const { return running && scheduledCut == 0 && !scene.cut(); }
    bool finished() const;
    void trigger(Action action);
    void setLength(double length);
    void advance();

private:
    void reset(rope::Settings settings);
};

}
