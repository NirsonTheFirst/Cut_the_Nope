#pragma once

#include "rope.h"

#include <SFML/Graphics/RenderTexture.hpp>
#include <vector>

namespace game { enum class Action; class State; }

namespace view {

class Painter;
class Assets;

class SliderPanel {
public:
    void draw(sf::RenderTarget& target, Painter& painter, const Assets& assets, const rope::Scene& scene);

private:
    sf::RenderTexture texture_;
    sf::Vector2u failedSize_;
    sf::FloatRect bounds_;
    std::vector<double> values_;
};

game::Action buttonAt(rope::Vec p);
std::optional<std::size_t> sliderAt(rope::Vec p);
std::optional<rope::Settings> settingsAt(std::size_t index, double x, rope::Settings settings);
void drawHud(Painter& painter, const game::State& state, game::Action hovered);

}
