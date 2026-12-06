#pragma once

namespace rope { class Scene; }
namespace sf { class Event; class RenderWindow; }

namespace view {

class Painter;

struct FrameTimes {
    double frame, physics, draw, present;
};

class FrameStats {
public:
    void toggle() { visible_ = !visible_; }
    void reset();
    void record(FrameTimes times);
    void draw(Painter& painter, bool vsync) const;

private:
    FrameTimes total_{};
    FrameTimes average_{};
    double longest_ = 0;
    double worst_ = 0;
    int count_ = 0;
    bool visible_ = false;
};

class Debug {
public:
    bool handle(const sf::Event& event, const sf::RenderWindow& window);
    void draw(sf::RenderWindow& window, Painter& painter, const rope::Scene& scene, double blend = 1.0) const;

private:
    bool enabled_ = false;
};

}
