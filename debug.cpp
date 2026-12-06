#include "debug.h"

#include "layout.h"
#include "painter.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <iomanip>
#include <locale>
#include <sstream>

namespace view {
namespace {

constexpr sf::Color links{0x078A9AFF};
constexpr sf::Color points{0x96F4FFFF};
constexpr sf::Color colliders{0x7347B9FF};
constexpr sf::Color mouthZone{0x359D59FF};
constexpr sf::Color velocity{0xF9B227FF};
constexpr sf::Color normals{0xDD507CFF};
constexpr double velocityScale = 14;
constexpr double maximumArrowLength = 100;
constexpr double normalLength = 32;
const sf::FloatRect button({500.f, 28.f}, {109.f, 42.f});

void drawRing(sf::RenderTarget& target, rope::Vec center, double radius, sf::Color color)
{
    const auto r = static_cast<float>(radius);
    sf::CircleShape shape(r);
    shape.setOrigin({r, r});
    shape.setPosition({static_cast<float>(center.x), static_cast<float>(center.y)});
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineColor(color);
    shape.setOutlineThickness(-1.5f);
    target.draw(shape);
}

void drawBorders(Painter& p, sf::RenderTarget& target)
{
    const double left = sceneX + rope::wallThickness * pixelsPerMeter;
    const double right = sceneX + fieldWidth - rope::wallThickness * pixelsPerMeter;
    const double top = sceneY + rope::wallThickness * pixelsPerMeter;
    const double bottom = sceneY + fieldHeight;
    p.line({left, top}, {right, top}, 2, colliders);
    p.line({left, top}, {left, bottom}, 2, colliders);
    p.line({right, top}, {right, bottom}, 2, colliders);

    const auto& box = rope::platform;
    const auto a = toPixels({box.x, box.y});
    const auto b = toPixels({box.x + box.width, box.y + box.height});
    p.line(a, {b.x, a.y}, 2, colliders);
    p.line({b.x, a.y}, b, 2, colliders);
    p.line(b, {a.x, b.y}, 2, colliders);
    p.line({a.x, b.y}, a, 2, colliders);
    drawRing(target, toPixels(rope::mouth), rope::mouthRadius * pixelsPerMeter, mouthZone);
}

void drawArrow(Painter& p, rope::Vec start, rope::Vec delta, sf::Color color)
{
    const auto length = delta.length();
    if (length < 1) return;
    const auto unit = delta * (1.0 / length);
    const auto end = start + unit * std::min(length, maximumArrowLength);
    const auto base = end - unit * std::min(length * 0.55, 8.0);
    const rope::Vec side{-unit.y * 4, unit.x * 4};
    p.line(start, end, 2.5, color);
    p.line(base + side, end, 2.5, color);
    p.line(base - side, end, 2.5, color);
}

void drawCandyDebug(Painter& p, sf::RenderTarget& target, const rope::Scene& scene, double blend)
{
    const auto& candy = scene.candy();
    const auto center = toPixels(candy.positionAt(blend));
    const double radius = candy.radius * pixelsPerMeter;
    drawRing(target, center, radius, colliders);
    drawArrow(p, center, candy.velocity * velocityScale, velocity);

    //start each normal arrow on the edge of the candy
    const auto normal = [&](rope::Vec direction) {
        const auto start = center - direction * radius;
        p.circle(start.x, start.y, 3, normals);
        drawArrow(p, start, direction * normalLength, normals);
    };
    const auto& contacts = scene.candyContacts();
    if (contacts.platform) normal(*contacts.platform);
    if (contacts.room.x) normal({contacts.room.x, 0});
    if (contacts.room.y) normal({0, contacts.room.y});
}

void drawLegend(Painter& p, const rope::Scene& scene, std::size_t activeLinks)
{
    p.rectangle(619, 145, 265, 73, sf::Color(0x302722EA));
    std::ostringstream status;
    status.imbue(std::locale::classic());
    status << "Links " << activeLinks << "/" << scene.links().size();
    if (!scene.outcome()) status << "   " << std::fixed << std::setprecision(2) << scene.candy().velocity.length() << " m/s";
    p.text(631, 154, status.str(), 16, sf::Color::White);
    p.text(631, 176, "Rope", 15, points);
    p.text(688, 176, "Colliders", 15, sf::Color(0xD2BAFFFF));
    p.text(775, 176, "Mouth", 15, sf::Color(0x8DE4ABFF));
    p.text(631, 196, "Velocity", 15, velocity);
    p.text(714, 196, "Contact normal", 15, sf::Color(0xFF91B7FF));
}

void drawOverlay(Painter& p, sf::RenderWindow& window, const rope::Scene& scene, double blend)
{
    const auto sceneView = window.getView();
    const auto size = sf::Vector2f(window.getSize());
    const auto first = sf::Vector2f(window.mapCoordsToPixel({sceneX, sceneY}));
    const auto last = sf::Vector2f(window.mapCoordsToPixel({sceneX + fieldWidth, sceneY + fieldHeight}));
    auto overlayView = sceneView;
    //keep arrows and rope points inside the play area
    overlayView.setScissor({first.componentWiseDiv(size), (last - first).componentWiseDiv(size)});
    window.setView(overlayView);

    drawBorders(p, window);
    const auto& particles = scene.particles();
    std::size_t activeLinks = 0;
    for (const auto& link : scene.links()) {
        if (!link.active) continue;
        p.line(toPixels(particles[link.first].positionAt(blend)), toPixels(particles[link.second].positionAt(blend)), 2, links);
        ++activeLinks;
    }

    for (std::size_t i = 0; i + 1 < particles.size(); ++i) {
        const auto point = toPixels(particles[i].positionAt(blend));
        p.circle(point.x, point.y, i == 0 ? 4 : 2.5f, i == 0 ? velocity : points);
    }
    if (!scene.outcome()) drawCandyDebug(p, window, scene, blend);
    window.setView(sceneView);
    drawLegend(p, scene, activeLinks);
}

}

void FrameStats::reset()
{
    //start a fresh timing sample when vsync changes
    total_ = {};
    average_ = {};
    longest_ = 0;
    worst_ = 0;
    count_ = 0;
}

void FrameStats::record(FrameTimes times)
{
    total_.frame += times.frame;
    total_.physics += times.physics;
    total_.draw += times.draw;
    total_.present += times.present;
    longest_ = std::max(longest_, times.frame);
    ++count_;

    //update twice a second so the numbers are easy to read
    if (total_.frame < 500) return;
    average_ = {total_.frame / count_, total_.physics / count_, total_.draw / count_, total_.present / count_};
    worst_ = longest_;
    total_ = {};
    longest_ = 0;
    count_ = 0;
}

void FrameStats::draw(Painter& painter, bool vsync) const
{
    if (!visible_ || average_.frame <= 0) return;
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text << std::fixed << std::setprecision(1);
    painter.rectangle(40, 108, 346, 74, sf::Color(0x302722EA));
    text << 1000 / average_.frame << " FPS  /  " << average_.frame << " ms  /  max " << worst_ << " ms";
    painter.text(49, 117, text.str(), 16, sf::Color::White);
    text.str("");
    text << "Physics " << average_.physics << "  /  Draw " << average_.draw
         << "  /  Present " << average_.present << " ms";
    painter.text(49, 139, text.str(), 16, sf::Color::White);
    painter.text(49, 160, vsync ? "VSync on  /  F4 to switch" : "VSync off  /  F4 to switch", 15, sf::Color::White);
}

bool Debug::handle(const sf::Event& event, const sf::RenderWindow& window)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::D) {
        enabled_ = !enabled_;
        return true;
    }

    const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
    if (!click || click->button != sf::Mouse::Button::Left) return false;
    const auto viewport = window.getViewport(window.getView()).size;
    if (viewport.x <= 0 || viewport.y <= 0 ||
        !button.contains(window.mapPixelToCoords(click->position))) return false;
    //keep this click from reaching the game controls
    enabled_ = !enabled_;
    return true;
}

void Debug::draw(sf::RenderWindow& window, Painter& p, const rope::Scene& scene, double blend) const
{
    const auto size = window.getSize();
    if (size.x == 0 || size.y == 0) return;

    const bool hovered = button.contains(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
    const sf::Color onFill = hovered ? sf::Color(0xCAEDE5FF) : sf::Color(0xADE0D5FF);
    const sf::Color offFill = hovered ? sf::Color(0xF9DCA5FF) : sf::Color(0xFFF2D4FF);
    const auto [x, y] = button.position;
    const auto [w, h] = button.size;
    p.rectangle(x, y, w, h, sf::Color(0x855435FF));
    p.rectangle(x + 1, y + 1, w - 2, h - 2, enabled_ ? onFill : offFill);
    p.text(x + w * 0.5, y + 9, enabled_ ? "Debug on" : "Debug", 19, sf::Color(0x492B27FF), true, true);

    if (enabled_) drawOverlay(p, window, scene, blend);
}

}
