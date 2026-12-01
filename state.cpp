#include "state.h"

#include <algorithm>

namespace game {
namespace {

constexpr double keyboardLengthStep = 0.10;
constexpr double centimetersPerMeter = 100.0;

}

void State::reset(rope::Settings settings)
{
    scene = rope::Scene(settings);
    running = false;
    scheduledCut = 0;
}

void State::trigger(Action action)
{
    auto settings = scene.settings();
    switch (action) {
    case Action::toggle:
        if (finished()) {
            //replay the same demo if the last run was a demo
            const int previousCut = scheduledCut;
            reset(settings);
            scheduledCut = previousCut;
            running = true;
        } else {
            running = !running;
        }
        break;
    case Action::reset:
        reset(settings);
        break;
    case Action::cut:
        if (canCut()) scene.severNearCandy();
        break;
    case Action::early:
    case Action::accurate:
        //both demos start with the default rope length
        reset({});
        scheduledCut = action == Action::early ? rope::earlyCutStep : rope::accurateCutStep;
        running = true;
        break;
    case Action::shorter:
    case Action::longer:
        setLength(settings.length + (action == Action::longer ? keyboardLengthStep : -keyboardLengthStep));
        break;
    case Action::none:
        break;
    }
}

void State::setLength(double length)
{
    auto settings = scene.settings();
    length = std::clamp(std::round(length * centimetersPerMeter) / centimetersPerMeter,
        rope::minimumLength, rope::maximumLength);
    if (length == settings.length) return;
    settings.length = length;
    //build a new rope when the length changes
    reset(settings);
}

bool State::finished() const
{
    //let the candy move for a short time after it lands
    constexpr double settlingTime = 0.7;
    return scene.landing() && (scene.steps() - scene.landing()->step) * rope::timeStep >= settlingTime;
}

void State::advance()
{
    if (scene.steps() == scheduledCut && scheduledCut != 0 && !scene.cut()) {
        scene.severNearCandy();
    }
    scene.advance();
    if (finished()) running = false;
}

}
