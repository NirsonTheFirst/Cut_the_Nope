#pragma once

namespace rope { class Scene; }
namespace sf { class Event; class RenderWindow; }

namespace view {

class Painter;

class Debug {
public:
    bool handle(const sf::Event& event, const sf::RenderWindow& window);
    void draw(sf::RenderWindow& window, Painter& painter, const rope::Scene& scene) const;

private:
    bool enabled_ = false;
};

}
