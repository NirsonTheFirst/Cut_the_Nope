#pragma once

#include "state.h"

namespace sf { class Event; class RenderWindow; }

namespace game {

class Input {
public:
    bool handle(const sf::Event& event, const sf::RenderWindow& window, State& state);
    void finishFrame();
    Action hovered(const sf::RenderWindow& window) const;

private:
    enum class Drag { none, length, cut };

    bool trigger(Action action, State& state);
    bool press(rope::Vec position, State& state);
    bool move(rope::Vec position, State& state);

    Drag drag_ = Drag::none;
    rope::Vec previousPointer_;
};

}
