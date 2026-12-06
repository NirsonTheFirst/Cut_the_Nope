#include "hud.h"

#include "painter.h"
#include "state.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace view {
namespace {

constexpr sf::Color border{0x855435FF};
constexpr sf::Color darkText{0x492B27FF}, muted{0x75513DFF};
constexpr sf::Color mint{0x37704FFF}, coral{0xBE3657FF};

constexpr rope::Rect playButton{621, 28, 157, 42};
constexpr rope::Rect resetButton{790, 28, 140, 42};
constexpr double sliderLeft = 38;
constexpr double sliderRight = 340;
constexpr double sliderY = 665;
constexpr double sliderStep = 0.05;
constexpr double sliderKnobRadius = 8;
constexpr double sliderHitHalfHeight = 11;

bool contains(rope::Rect bounds, rope::Vec p)
{
    return p.x >= bounds.x && p.x < bounds.x + bounds.width &&
        p.y >= bounds.y && p.y < bounds.y + bounds.height;
}

std::string decimal(double value)
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

void drawButton(Painter& p, rope::Rect bounds, const std::string& label, sf::Color fill)
{
    const auto [x, y, w, h] = bounds;
    p.rectangle(x, y, w, h, border);
    p.rectangle(x + 1, y + 1, w - 2, h - 2, fill);
    p.text(x + w * 0.5, y + 9, label, 19, darkText, true, true);
}

void drawLength(Painter& p, const rope::Scene& scene)
{
    const auto length = scene.settings().length;
    const double ratio = (length - rope::minimumLength) / (rope::maximumLength - rope::minimumLength);
    const double knob = sliderLeft + ratio * (sliderRight - sliderLeft);
    p.text(30, 629, "Rope length", 17, muted);
    p.text(140, 628, decimal(length) + " m / " + std::to_string(scene.links().size()) + " links",
        18, darkText, true);
    p.line({sliderLeft, sliderY}, {sliderRight, sliderY}, 6, sf::Color(0xCB9B6FFF));
    if (knob > sliderLeft) p.line({sliderLeft, sliderY}, {knob, sliderY}, 6, mint);
    p.circle(knob, sliderY, sliderKnobRadius, border);
    p.circle(knob, sliderY, 6, sf::Color(0xFFF2D4FF));
}

}

game::Action buttonAt(rope::Vec p)
{
    if (contains(playButton, p)) return game::Action::pause;
    if (contains(resetButton, p)) return game::Action::reset;
    return game::Action::none;
}

bool isOnLengthSlider(rope::Vec p)
{
    return contains({sliderLeft - sliderKnobRadius, sliderY - sliderHitHalfHeight,
        sliderRight - sliderLeft + 2 * sliderKnobRadius, 2 * sliderHitHalfHeight}, p);
}

double ropeLengthAt(double x)
{
    //round the mouse position to the closest length step
    const double ratio = std::clamp((x - sliderLeft) / (sliderRight - sliderLeft), 0.0, 1.0);
    const double steps = std::round(ratio * (rope::maximumLength - rope::minimumLength) / sliderStep);
    return rope::minimumLength + steps * sliderStep;
}

void drawHud(Painter& p, const game::State& app, game::Action hovered)
{
    const auto& scene = app.scene();
    const auto outcome = scene.outcome();
    p.sprite(Assets::candy, 33, 29, 38, 38);
    p.text(83, 27, "Cut the Nope", 35, darkText, true);
    p.text(424, 27, "Time", 15, muted);
    p.text(424, 45, decimal(scene.seconds()) + " s", 22, darkText, true);
    const char* playLabel = "Start";
    if (app.running()) playLabel = "Pause";
    else if (app.finished()) playLabel = "Replay";
    else if (scene.steps() > 0) playLabel = "Resume";
    drawButton(p, playButton, playLabel, hovered == game::Action::pause ? sf::Color(0xE2E9AFFF) : sf::Color(0xCFDA95FF));
    drawButton(p, resetButton, "Reset", hovered == game::Action::reset ? sf::Color(0xF9DCA5FF) : sf::Color(0xFFF2D4FF));
    drawLength(p, scene);
    if (outcome) {
        const bool hit = outcome == rope::Outcome::hit;
        p.text(790, 641, hit ? "Hit!" : "Miss!", 23, hit ? mint : coral, true);
    }
    p.text(30, 690, "Drag across the rope to feed Om Nom. Space to start or pause. R to reset.", 17, muted);
}

}
