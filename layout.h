#pragma once

#include "rope.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace view {

inline constexpr unsigned width = 960;
inline constexpr unsigned height = 815;
inline constexpr double sceneX = 30;
inline constexpr double sceneY = 98;
inline constexpr double pixelsPerMeter = 100;
inline constexpr double fieldWidth = rope::roomWidth * pixelsPerMeter;
inline constexpr double fieldHeight = rope::pitDepth * pixelsPerMeter;
inline constexpr sf::Color background{243, 213, 164};

inline bool hasViewport(const sf::RenderTarget& target)
{
    const auto size = target.getViewport(target.getView()).size;
    return size.x > 0 && size.y > 0;
}

//the physics uses meters while the scene uses pixels
inline rope::Vec toPixels(rope::Vec p)
{
    return {sceneX + p.x * pixelsPerMeter, sceneY + p.y * pixelsPerMeter};
}

inline rope::Vec toWorld(rope::Vec p)
{
    return {(p.x - sceneX) / pixelsPerMeter, (p.y - sceneY) / pixelsPerMeter};
}

inline bool isInScene(rope::Vec p)
{
    return p.x >= sceneX && p.x <= sceneX + fieldWidth && p.y >= sceneY && p.y <= sceneY + fieldHeight;
}

}
