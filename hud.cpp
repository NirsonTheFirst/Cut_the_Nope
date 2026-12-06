#include "hud.h"

#include "layout.h"
#include "painter.h"
#include "state.h"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
#include <array>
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
constexpr rope::Rect stepButton{312, 28, 95, 42};
constexpr int slidersPerRow = 3;
constexpr double sliderWidth = 255;
constexpr double sliderTrackOffset = 28;
constexpr double sliderKnobRadius = 7;
constexpr float panelTop = 619.f;
constexpr float panelBottom = 753.f;

struct Slider {
    const char* label;
    const char* unit;
    rope::Range range;
    double step;
    double rope::Settings::* field;
};

constexpr std::array sliders{
    Slider{"Rope length", " m", {rope::minimumLength, rope::maximumLength}, 0.05, &rope::Settings::length},
    Slider{"Candy mass", " kg", rope::massRange, 0.05, &rope::Settings::candyMass},
    Slider{"Iterations", "", {rope::minimumIterations, rope::maximumIterations}, 1, nullptr},
    Slider{"Gravity", " m/s2", rope::gravityRange, 0.01, &rope::Settings::gravity},
    Slider{"Damping", "", rope::dampingRange, 0.01, &rope::Settings::damping},
    Slider{"Target link size", " m", rope::segmentRange, 0.01, &rope::Settings::segmentSize},
    Slider{"Start angle", " rad", rope::angleRange, 0.01, &rope::Settings::startAngle},
    Slider{"Anchor x", " m", rope::anchorXRange, 0.01, &rope::Settings::anchorX},
    Slider{"Anchor y", " m", rope::anchorYRange, 0.01, &rope::Settings::anchorY}
};

rope::Vec sliderPosition(std::size_t index)
{
    return {38 + 305.0 * (index % slidersPerRow), 624 + 44.0 * (index / slidersPerRow)};
}

double sliderValue(const Slider& slider, const rope::Settings& settings)
{
    //iterations use a whole number
    return slider.field ? settings.*slider.field : settings.iterations;
}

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

void drawSliders(Painter& p, const rope::Scene& scene)
{
    for (std::size_t index = 0; index < sliders.size(); ++index) {
        const auto& slider = sliders[index];
        const auto [x, y] = sliderPosition(index);
        const double track = y + sliderTrackOffset;
        const double value = sliderValue(slider, scene.settings());
        const double ratio = (value - slider.range.min) / (slider.range.max - slider.range.min);
        const double knob = x + ratio * sliderWidth;
        std::string label = slider.field ? decimal(value) + slider.unit : std::to_string(scene.settings().iterations);
        if (slider.field == &rope::Settings::length) label += " / " + std::to_string(scene.links().size()) + " links";
        p.text(x, y, slider.label, 16, muted);
        p.text(x + 135, y, label, 16, darkText, true);
        p.line({x, track}, {x + sliderWidth, track}, 6, sf::Color(0xCB9B6FFF));
        if (knob > x) p.line({x, track}, {knob, track}, 6, mint);
        p.circle(knob, track, sliderKnobRadius, border);
        p.circle(knob, track, 5, sf::Color(0xFFF2D4FF));
    }
}

}

void SliderPanel::draw(sf::RenderTarget& target, Painter& painter, const Assets& assets, const rope::Scene& scene)
{
    const auto first = target.mapCoordsToPixel({0.f, panelTop});
    const auto last = target.mapCoordsToPixel({width, panelBottom});
    const auto extent = last - first;
    if (extent.x <= 0 || extent.y <= 0) return;
    const auto size = sf::Vector2u(extent);
    if (failedSize_ == size) {
        drawSliders(painter, scene);
        return;
    }

    bool changed = values_.size() != sliders.size();
    if (!changed) {
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            if (sliderValue(sliders[i], scene.settings()) != values_[i]) {
                changed = true;
                break;
            }
        }
    }

    if (texture_.getSize() != size) {
        values_.clear();
        if (!texture_.resize(size)) {
            failedSize_ = size;
            drawSliders(painter, scene);
            return;
        }
        changed = true;
    }

    const auto topLeft = target.mapPixelToCoords(first);
    const sf::FloatRect bounds(topLeft, target.mapPixelToCoords(last) - topLeft);
    //redraw the sliders when a value or their position in the view changes
    changed = changed || bounds != bounds_;
    if (changed) {
        bounds_ = bounds;
        texture_.setView(sf::View(bounds_));
        texture_.clear(background);
        Painter cachedPainter(texture_, assets);
        drawSliders(cachedPainter, scene);
        texture_.display();
        values_.resize(sliders.size());
        for (std::size_t i = 0; i < sliders.size(); ++i) values_[i] = sliderValue(sliders[i], scene.settings());
    }

    //draw at the same pixel size so the labels stay sharp
    const auto sceneView = target.getView();
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, sf::Vector2f(target.getSize()))));
    sf::Sprite sprite(texture_.getTexture());
    sprite.setPosition(sf::Vector2f(first));
    target.draw(sprite);
    target.setView(sceneView);
}

game::Action buttonAt(rope::Vec p)
{
    if (contains(playButton, p)) return game::Action::pause;
    if (contains(stepButton, p)) return game::Action::step;
    if (contains(resetButton, p)) return game::Action::reset;
    return game::Action::none;
}

std::optional<std::size_t> sliderAt(rope::Vec p)
{
    for (std::size_t index = 0; index < sliders.size(); ++index) {
        const auto [x, y] = sliderPosition(index);
        if (contains({x - sliderKnobRadius, y, sliderWidth + 2 * sliderKnobRadius, 40}, p)) return index;
    }
    return std::nullopt;
}

std::optional<rope::Settings> settingsAt(std::size_t index, double x, rope::Settings settings)
{
    if (index >= sliders.size() || !std::isfinite(x)) return std::nullopt;
    const auto& slider = sliders[index];
    const double ratio = std::clamp((x - sliderPosition(index).x) / sliderWidth, 0.0, 1.0);
    //snap the slider to the nearest allowed value
    const double steps = std::round(ratio * (slider.range.max - slider.range.min) / slider.step);
    const double value = std::clamp(slider.range.min + steps * slider.step, slider.range.min, slider.range.max);
    if (std::abs(value - sliderValue(slider, settings)) < 1e-8) return std::nullopt;
    if (slider.field) settings.*slider.field = value;
    else settings.iterations = static_cast<int>(value);
    return settings;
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
    drawButton(p, stepButton, "Step", hovered == game::Action::step && !outcome ? sf::Color(0xE2E9AFFF) : sf::Color(0xFFF2D4FF));
    drawButton(p, resetButton, "Reset", hovered == game::Action::reset ? sf::Color(0xF9DCA5FF) : sf::Color(0xFFF2D4FF));
    p.text(38, 762, "Max link stretch " + decimal(scene.maximumStretch() * 100) +
        "% / peak " + decimal(scene.peakStretch() * 100) + "%", 17, darkText, true);
    p.text(563, 762, "Step " + std::to_string(scene.steps()), 17, muted);
    if (outcome) {
        const bool hit = outcome == rope::Outcome::hit;
        p.text(835, 760, hit ? "Hit!" : "Miss!", 23, hit ? mint : coral, true);
    }
    p.text(38, 787, "Drag to cut. Space to play or pause. N to step 0.05 s. R for defaults.", 17, muted);
}

}
