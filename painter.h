#pragma once

#include "assets.h"
#include "rope.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/View.hpp>
#include <string>

namespace sf { class RenderTarget; }

namespace view {

class Painter {
public:
    Painter(sf::RenderTarget& target, const Assets& assets);

    void rectangle(double x, double y, double w, double h, sf::Color color);
    void circle(double x, double y, float radius, sf::Color color);
    void line(rope::Vec a, rope::Vec b, double thickness, sf::Color color);
    void text(double x, double y, const std::string& label, unsigned size, sf::Color color,
        bool bold = false, bool centered = false);
    void sprite(Assets::Sprite id, double x, double y, double w, double h, double angle = 0);
    void backdrop(double x, double y, double w, double h);
    void ropeSegment(rope::Vec a, rope::Vec b);

private:
    sf::RenderTarget& target_;
    const Assets& assets_;
    sf::View sceneView_;
    sf::View pixelView_;
    float textScale_ = 1.f;
};

}
