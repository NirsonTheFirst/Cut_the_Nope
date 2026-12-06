#include "state.h"

#include <algorithm>
#include <cmath>

namespace game {
namespace {

constexpr double keyboardLengthStep = 0.10;
constexpr double centimetersPerMeter = 100.0;
constexpr int ticksPerStep = 12;
constexpr int veryEarlyCutStep = 13;
constexpr int earlyCutStep = 132;
constexpr int accurateCutStep = 250;
constexpr int lateCutStep = 320;

}

void State::reset(rope::Settings settings)
{
    scene_ = rope::Scene(settings);
    running_ = false;
    scheduledCut_.reset();
}

void State::startDemo(int cutStep)
{
    //each demo starts from the same rope length and angle
    reset({});
    scheduledCut_ = cutStep;
    running_ = true;
}

bool State::trigger(Action action)
{
    const auto settings = scene_.settings();
    switch (action) {
    case Action::pause:
        if (finished()) {
            //replay the same demo if the last run was a demo
            if (scheduledCut_) {
                startDemo(*scheduledCut_);
            } else {
                reset(settings);
                running_ = true;
            }
        } else {
            running_ = !running_;
        }
        break;
    case Action::reset:
        reset({});
        break;
    case Action::step:
        if (finished()) return false;
        //advance by 50 ms using the same small steps as normal play
        running_ = false;
        for (int i = 0; i < ticksPerStep && !finished(); ++i) tick();
        break;
    case Action::cutNearCandy:
        if (!canCut()) return false;
        scene_.severNearCandy();
        break;
    case Action::cutMiddleRope:
        if (!canCut()) return false;
        scene_.severMiddleRope();
        break;
    case Action::cutUpperRope:
        if (!canCut()) return false;
        scene_.severUpperRope();
        break;
    case Action::veryEarly:
        startDemo(veryEarlyCutStep);
        break;
    case Action::early:
        startDemo(earlyCutStep);
        break;
    case Action::accurate:
        startDemo(accurateCutStep);
        break;
    case Action::late:
        startDemo(lateCutStep);
        break;
    case Action::shorter:
    case Action::longer:
        return setLength(settings.length + (action == Action::longer ? keyboardLengthStep : -keyboardLengthStep));
    case Action::none:
        return false;
    }
    return true;
}

bool State::setLength(double length)
{
    if (!std::isfinite(length)) return false;
    auto settings = scene_.settings();
    length = std::clamp(length, rope::minimumLength, rope::maximumLength);
    length = std::round(length * centimetersPerMeter) / centimetersPerMeter;
    if (length == settings.length) return false;
    settings.length = length;
    //build a new rope because the number of links can change
    reset(settings);
    return true;
}

bool State::canCut() const
{
    return (running_ || scene_.steps() > 0) && !scheduledCut_ && !scene_.cut() && !finished();
}

void State::setSettings(rope::Settings settings)
{
    reset(settings);
}

bool State::swipe(rope::Vec first, rope::Vec last, double blend)
{
    return canCut() && scene_.swipe(first, last, blend);
}

bool State::finished() const
{
    return scene_.outcome().has_value();
}

void State::advance()
{
    if (running_) tick();
}

void State::tick()
{
    //cut on a fixed physics step so the demo repeats the same motion
    if (scheduledCut_ == scene_.steps()) {
        scene_.severNearCandy();
    }
    scene_.advance();
    if (finished()) running_ = false;
}

}
