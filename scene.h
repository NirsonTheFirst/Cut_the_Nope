#pragma once

#include "rope.h"

namespace game { enum class Action; struct State; }

namespace Gdiplus { class Graphics; }

namespace view {

inline constexpr int width = 960;
inline constexpr int height = 728;
inline constexpr double sceneX = 30;
inline constexpr double sceneY = 98;
inline constexpr double pixelsPerMeter = 100;

using Color = unsigned;
inline constexpr Color background = 0xF3D5A4;

class Assets;

game::Action buttonAt(rope::Vec p);
bool isOnLengthSlider(rope::Vec p);
double ropeLengthAt(double x);
rope::Vec toWorld(rope::Vec p);
bool isInScene(rope::Vec p);
void drawBackground(Gdiplus::Graphics& graphics, const Assets& assets);
void draw(Gdiplus::Graphics& graphics, const game::State& app, const Assets& assets, game::Action hovered);

}
