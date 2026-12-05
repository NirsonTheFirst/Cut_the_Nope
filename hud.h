#pragma once

#include "rope.h"

namespace game { enum class Action; struct State; }

namespace view {

class Painter;

game::Action buttonAt(rope::Vec p);
bool isOnLengthSlider(rope::Vec p);
double ropeLengthAt(double x);
void drawHud(Painter& painter, const game::State& state, game::Action hovered);

}
