#include "input.h"

#include "hud.h"
#include "layout.h"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>

namespace game {
namespace {

Action keyAction(sf::Keyboard::Key key)
{
    using Key = sf::Keyboard::Key;
    switch (key) {
    case Key::Escape:
    case Key::Space: return Action::pause;
    case Key::R: return Action::reset;
    case Key::C:
    case Key::X: return Action::cutNearCandy;
    case Key::V: return Action::cutMiddleRope;
    case Key::B: return Action::cutUpperRope;
    case Key::Num1: return Action::veryEarly;
    case Key::Num2: return Action::early;
    case Key::Num3: return Action::accurate;
    case Key::Num4: return Action::late;
    case Key::Hyphen:
    case Key::Subtract: return Action::shorter;
    case Key::Equal:
    case Key::Add: return Action::longer;
    default: return Action::none;
    }
}

rope::Vec pointerPosition(const sf::RenderWindow& window, sf::Vector2i pixel)
{
    const auto [x, y] = window.mapPixelToCoords(pixel);
    return {x, y};
}

}

bool Input::trigger(Action action, State& state)
{
    if (!state.trigger(action)) return false;
    drag_ = Drag::none;
    return true;
}

bool Input::press(rope::Vec position, State& state)
{
    const Action button = view::buttonAt(position);
    if (button != Action::none) return trigger(button, state);
    if (view::isOnLengthSlider(position)) {
        drag_ = Drag::length;
        return move(position, state);
    } else if (view::isInScene(position) && state.canCut()) {
        drag_ = Drag::cut;
        previousPointer_ = view::toWorld(position);
    }
    return false;
}

bool Input::move(rope::Vec position, State& state)
{
    if (drag_ == Drag::length) return state.setLength(view::ropeLengthAt(position.x));
    if (drag_ == Drag::cut) {
        //check the path between the last two mouse positions
        const auto next = view::toWorld(position);
        const bool cut = state.swipe(previousPointer_, next);
        if (cut) drag_ = Drag::none;
        previousPointer_ = next;
        return cut;
    }
    return false;
}

bool Input::handle(const sf::Event& event, const sf::RenderWindow& window, State& state)
{
    //a resize changes the mapping from the mouse to the scene
    if (event.is<sf::Event::FocusLost>() || event.is<sf::Event::Resized>()) {
        drag_ = Drag::none;
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        return trigger(keyAction(key->code), state);
    } else if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            return press(pointerPosition(window, click->position), state);
        }
    } else if (const auto* motion = event.getIf<sf::Event::MouseMoved>()) {
        return move(pointerPosition(window, motion->position), state);
    } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button == sf::Mouse::Button::Left) {
            const bool changed = move(pointerPosition(window, release->position), state);
            drag_ = Drag::none;
            return changed;
        }
    }
    return false;
}

void Input::finishFrame()
{
    //end a drag even if the mouse was released outside the window
    if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) drag_ = Drag::none;
}

Action Input::hovered(const sf::RenderWindow& window) const
{
    return view::buttonAt(pointerPosition(window, sf::Mouse::getPosition(window)));
}

}
