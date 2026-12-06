#pragma once

#include "state.h"

namespace sf { class Event; class RenderWindow; }

namespace game {

class Input {
public:
    bool handle(const sf::Event& event, const sf::RenderWindow& window, State& state, double blend = 1.0);
    void cancelDrag();
    void finishFrame();
    Action hovered(const sf::RenderWindow& window) const;

private:
    enum class Drag { none, slider, cut };

    bool trigger(Action action, State& state);
    bool press(rope::Vec position, State& state);
    bool move(rope::Vec position, State& state, double blend = 1.0);

    Drag drag_ = Drag::none;
    std::size_t slider_ = 0;
    rope::Vec previousPointer_;
};

}
