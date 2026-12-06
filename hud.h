#pragma once

#include "rope.h"

#include <SFML/Graphics/RenderTexture.hpp>
#include <optional>

namespace game { enum class Action; class State; }

namespace view {

class Painter;
class Assets;

class SliderPanel {
public:
    void invalidate() { dirty_ = true; }
    void draw(sf::RenderTarget& target, Painter& painter, const Assets& assets, const rope::Scene& scene);

private:
    std::optional<sf::Vector2i> refresh(sf::RenderTarget& target, const Assets& assets, const rope::Scene& scene);

    sf::RenderTexture texture_;
    std::optional<sf::Vector2i> position_;
    bool dirty_ = true;
};

game::Action buttonAt(rope::Vec p);
std::optional<std::size_t> sliderAt(rope::Vec p);
std::optional<rope::Settings> settingsAt(std::size_t index, double x, rope::Settings settings);
void drawHud(Painter& painter, const game::State& state, game::Action hovered);

}
