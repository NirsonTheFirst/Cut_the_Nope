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
    case Action::pause:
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
    case Action::cutNearCandy:
        if (canCut()) scene.severNearCandy();
        break;
    case Action::cutMiddleRope:
        if (canCut()) scene.severMiddleRope();
        break;
    case Action::cut3div4Rope:
      if (canCut()) scene.sever3div4Rope();
      break;
    case Action::veryEarly:
        reset({});
        scheduledCut = rope::veryEarlyCutStep;
        running = true;
        break;
    case Action::early:
        reset({});
        scheduledCut = rope::earlyCutStep;
        running = true;
        break;
    case Action::accurate:
        //both demos start with the default rope length
        reset({});
        scheduledCut = rope::accurateCutStep;
        running = true;
        break;
    case Action::late:
        reset({});
        scheduledCut = rope::lateCutStep;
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
    return scene.outcome().has_value();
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
