#include "painter.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>

namespace view {
namespace {

constexpr double minimumDrawnLink = 0.01;
constexpr double linkOverlap = 0.5;
constexpr double ropeWidth = 6.0;
constexpr int ropeTextureTop = 150;
constexpr int ropeTextureHeight = 45;

sf::Vector2f point(double x, double y)
{
    return {static_cast<float>(x), static_cast<float>(y)};
}

void appendQuad(std::vector<sf::Vertex>& vertices, rope::Vec a, rope::Vec b, rope::Vec c, rope::Vec d,
    float width, float top, float bottom)
{
    const sf::Vertex first{point(a.x, a.y), sf::Color::White, {0, top}};
    const sf::Vertex second{point(b.x, b.y), sf::Color::White, {width, top}};
    const sf::Vertex third{point(c.x, c.y), sf::Color::White, {width, bottom}};
    const sf::Vertex fourth{point(d.x, d.y), sf::Color::White, {0, bottom}};
    vertices.insert(vertices.end(), {first, second, third, first, third, fourth});
}

}

Painter::Painter(sf::RenderTarget& target, const Assets& assets)
    : target_(target), assets_(assets), sceneView_(target.getView()),
      pixelView_(sf::FloatRect({0.f, 0.f}, sf::Vector2f(target.getSize())))
{
    const auto viewport = target_.getViewport(sceneView_);
    const auto size = sceneView_.getSize();
    textScale_ = std::min(viewport.size.x / size.x, viewport.size.y / size.y);
}

void Painter::rectangle(double x, double y, double w, double h, sf::Color color)
{
    sf::RectangleShape shape(point(w, h));
    shape.setPosition(point(x, y));
    shape.setFillColor(color);
    target_.draw(shape);
}

void Painter::circle(double x, double y, float radius, sf::Color color)
{
    sf::CircleShape shape(radius);
    shape.setOrigin({radius, radius});
    shape.setPosition(point(x, y));
    shape.setFillColor(color);
    target_.draw(shape);
}

void Painter::line(rope::Vec a, rope::Vec b, double thickness, sf::Color color)
{
    const auto delta = b - a;
    sf::RectangleShape line(point(delta.length(), thickness));
    line.setOrigin(point(0, thickness / 2));
    line.setPosition(point(a.x, a.y));
    line.setRotation(sf::radians(static_cast<float>(std::atan2(delta.y, delta.x))));
    line.setFillColor(color);
    target_.draw(line);
}

void Painter::text(double x, double y, const std::string& label, unsigned size, sf::Color color,
    bool bold, bool centered)
{
    //draw text in window pixels to keep it sharp when the window is resized
    const auto pixelSize = static_cast<unsigned>(std::max(1.f, std::round(size * textScale_)));
    const auto pixel = target_.mapCoordsToPixel(point(x, y), sceneView_);
    sf::Text text(assets_.font(), label, pixelSize);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);
    const auto bounds = text.getLocalBounds();
    const float left = centered ? bounds.position.x + bounds.size.x / 2 : 0;
    text.setPosition({std::round(pixel.x - left), std::round(pixel.y - bounds.position.y)});
    const auto previousView = target_.getView();
    target_.setView(pixelView_);
    target_.draw(text);
    target_.setView(previousView);
}

void Painter::sprite(Assets::Sprite id, double x, double y, double w, double h, double angle)
{
    const auto& texture = assets_.get(id);
    const auto size = texture.getSize();
    sf::Sprite sprite(texture);
    sprite.setOrigin(point(size.x / 2.0, size.y / 2.0));
    sprite.setPosition(point(x + w / 2, y + h / 2));
    sprite.setScale(point(w / size.x, h / size.y));
    sprite.setRotation(sf::radians(static_cast<float>(angle)));
    target_.draw(sprite);
}

void Painter::backdrop(double x, double y, double w, double h)
{
    const auto& texture = assets_.get(Assets::backdrop);
    const auto size = texture.getSize();
    //crop the middle of the image so it fills the scene without stretching
    const auto scale = std::max(w / size.x, h / size.y);
    const int cropWidth = static_cast<int>(std::round(w / scale));
    const int cropHeight = static_cast<int>(std::round(h / scale));
    const int left = (static_cast<int>(size.x) - cropWidth) / 2;
    const int top = (static_cast<int>(size.y) - cropHeight) / 2;
    sf::Sprite sprite(texture, {{left, top}, {cropWidth, cropHeight}});
    sprite.setPosition(point(x, y));
    sprite.setScale(point(w / cropWidth, h / cropHeight));
    target_.draw(sprite);
}

void Painter::tiles(Assets::Sprite id, const std::vector<rope::Rect>& rects)
{
    const auto& texture = assets_.get(id);
    const auto size = sf::Vector2f(texture.getSize());
    std::vector<sf::Vertex> vertices;
    vertices.reserve(rects.size() * 6);
    //draw tiles with the same texture in one call
    for (const auto& [x, y, w, h] : rects) {
        appendQuad(vertices, {x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, size.x, 0, size.y);
    }
    target_.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Triangles, sf::RenderStates(&texture));
}

void Painter::ropeSegments(const std::vector<Segment>& segments)
{
    const auto& texture = assets_.get(Assets::ropeTile);
    const auto textureWidth = static_cast<float>(texture.getSize().x);
    std::vector<sf::Vertex> vertices;
    vertices.reserve(segments.size() * 6);
    //draw all rope segments with one texture and one draw call
    for (const auto& [a, b] : segments) {
        const auto delta = b - a;
        const double length = delta.length();
        if (length < minimumDrawnLink) continue;
        const auto direction = delta * (1.0 / length);
        const rope::Vec side{-direction.y * ropeWidth / 2, direction.x * ropeWidth / 2};
        //overlap the ends of the rope links to hide small gaps
        const auto start = a - direction * linkOverlap;
        const auto end = b + direction * linkOverlap;
        appendQuad(vertices, start + side, start - side, end - side, end + side,
            textureWidth, ropeTextureTop, ropeTextureTop + ropeTextureHeight);
    }
    target_.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Triangles, sf::RenderStates(&texture));
}

}
