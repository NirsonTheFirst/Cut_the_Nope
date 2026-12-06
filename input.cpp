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
    case Key::N: return Action::step;
    case Key::R: return Action::reset;
    case Key::C: return Action::cutNearCandy;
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
    cancelDrag();
    return true;
}

bool Input::press(rope::Vec position, State& state)
{
    //a new press starts a new drag even if the last release was missed
    cancelDrag();
    const Action button = view::buttonAt(position);
    if (button != Action::none) return trigger(button, state);
    if (const auto slider = view::sliderAt(position)) {
        drag_ = Drag::slider;
        slider_ = *slider;
        return move(position, state);
    } else if (view::isInScene(position) && state.canCut()) {
        drag_ = Drag::cut;
        previousPointer_ = view::toWorld(position);
    }
    return false;
}

bool Input::move(rope::Vec position, State& state, double blend)
{
    if (drag_ == Drag::slider) {
        const auto settings = view::settingsAt(slider_, position.x, state.scene().settings());
        if (!settings) return false;
        state.setSettings(*settings);
        return true;
    }
    if (drag_ == Drag::cut) {
        //check the path between the last two mouse positions
        const auto next = view::toWorld(position);
        const bool cut = state.swipe(previousPointer_, next, blend);
        if (cut) cancelDrag();
        previousPointer_ = next;
        return cut;
    }
    return false;
}

bool Input::handle(const sf::Event& event, const sf::RenderWindow& window, State& state, double blend)
{
    //a resize changes the mapping from the mouse to the scene
    if (event.is<sf::Event::FocusLost>() || event.is<sf::Event::Resized>()) {
        cancelDrag();
        return false;
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        return trigger(keyAction(key->code), state);
    }

    if (!view::hasViewport(window)) {
        cancelDrag();
        return false;
    }
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button == sf::Mouse::Button::Left) {
            return press(pointerPosition(window, click->position), state);
        }
    } else if (const auto* motion = event.getIf<sf::Event::MouseMoved>()) {
        return move(pointerPosition(window, motion->position), state, blend);
    } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button == sf::Mouse::Button::Left) {
            const bool changed = move(pointerPosition(window, release->position), state, blend);
            cancelDrag();
            return changed;
        }
    }
    return false;
}

void Input::cancelDrag()
{
    drag_ = Drag::none;
}

void Input::finishFrame()
{
    //end a drag even if the mouse was released outside the window
    if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) cancelDrag();
}

Action Input::hovered(const sf::RenderWindow& window) const
{
    if (!view::hasViewport(window)) return Action::none;
    return view::buttonAt(pointerPosition(window, sf::Mouse::getPosition(window)));
}

}
