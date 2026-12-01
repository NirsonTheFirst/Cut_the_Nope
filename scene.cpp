#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include "scene.h"

#include "state.h"
#include "assets.h"

#include <algorithm>
#include <iomanip>
#include <iterator>
#include <locale>
#include <sstream>
#include <string_view>

namespace view {

namespace {

constexpr double minimumDrawnLink = 0.01;
constexpr double linkOverlap = 0.5;
constexpr double ropeHalfWidth = 3.0;
constexpr float ropeTextureTop = 150.0f;
constexpr float ropeTextureHeight = 45.0f;

class Painter {
public:
    Painter(Gdiplus::Graphics& graphics, const Assets& assets) : graphics_(graphics), assets_(assets) {}
    void rectangle(double x, double y, double w, double h, double radius, Color color);
    void line(rope::Vec a, rope::Vec b, double thickness, Color color);
    void text(double x, double y, std::wstring_view label, int size, Color color, bool bold = false,
        bool centered = false);

    void sprite(Assets::Sprite sprite, double x, double y, double w, double h)
    {
        auto* image = assets_.get(sprite);
        graphics_.DrawImage(image, Gdiplus::RectF(static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(w), static_cast<float>(h)));
    }

    void backdrop(double x, double y, double w, double h)
    {
        auto* image = assets_.get(Assets::backdrop);
        //crop the middle of the image so it fills the scene without stretching
        const double scale = std::max(w / image->GetWidth(), h / image->GetHeight());
        const double srcWidth = w / scale;
        const double srcHeight = h / scale;
        const Gdiplus::RectF bounds(static_cast<float>(x), static_cast<float>(y),
            static_cast<float>(w), static_cast<float>(h));
        graphics_.DrawImage(image, bounds,
            static_cast<float>((image->GetWidth() - srcWidth) / 2),
            static_cast<float>((image->GetHeight() - srcHeight) / 2),
            static_cast<float>(srcWidth), static_cast<float>(srcHeight), Gdiplus::UnitPixel);
    }

    void ropeSegment(rope::Vec a, rope::Vec b)
    {
        const auto delta = b - a;
        const auto length = delta.length();
        if (length < minimumDrawnLink) return;
        const auto direction = delta * (1.0 / length);
        //overlap the ends of the rope links to hide small gaps
        const auto step = direction * linkOverlap;
        const rope::Vec side{direction.y * ropeHalfWidth, -direction.x * ropeHalfWidth};
        const auto start = a - step;
        const auto end = b + step;
        const auto point = [](rope::Vec p) {
            return Gdiplus::PointF(static_cast<float>(p.x), static_cast<float>(p.y));
        };
        //three corners tell GDI+ how to turn and stretch the texture
        const Gdiplus::PointF corners[]{point(start - side), point(start + side), point(end - side)};
        auto* texture = assets_.get(Assets::ropeTile);
        graphics_.DrawImage(texture, corners, static_cast<int>(std::size(corners)), 0.0f, ropeTextureTop,
            static_cast<float>(texture->GetWidth()), ropeTextureHeight, Gdiplus::UnitPixel);
    }

private:
    Gdiplus::Graphics& graphics_;
    const Assets& assets_;
};

Gdiplus::Color color(Color rgb)
{
    return Gdiplus::Color(0xFF000000u | rgb);
}

constexpr Color border = 0x855435;
constexpr Color darkText = 0x492B27, muted = 0x75513D;
constexpr Color mint = 0x37704F, coral = 0xBE3657;

constexpr rope::Rect playButton{621, 28, 157, 42};
constexpr rope::Rect resetButton{790, 28, 140, 42};
constexpr double fieldWidth = rope::roomWidth * pixelsPerMeter;
constexpr double fieldHeight = 515;
constexpr double sliderLeft = 38;
constexpr double sliderRight = 340;
constexpr double sliderY = 665;
constexpr double sliderStep = 0.05;
constexpr double sliderKnobRadius = 8;
constexpr double sliderHitHalfHeight = 11;
constexpr int floorTiles = 5;
constexpr int sideTiles = 15;
constexpr int cutMarkSteps = 36;
constexpr double cutMarkGrowth = 0.02;

rope::Vec toPixels(rope::Vec p)
{
    return { sceneX + p.x * pixelsPerMeter, sceneY + p.y * pixelsPerMeter };
}

bool contains(rope::Rect bounds, rope::Vec p)
{
    return p.x >= bounds.x && p.x < bounds.x + bounds.width &&
        p.y >= bounds.y && p.y < bounds.y + bounds.height;
}

std::wstring decimal(double value)
{
    std::wostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

void drawButton(Painter& p, rope::Rect bounds, std::wstring_view label, Color fill)
{
    const auto [x, y, w, h] = bounds;
    p.rectangle(x, y, w, h, 8, border);
    p.rectangle(x + 1, y + 1, w - 2, h - 2, 7, fill);
    p.text(x + w * 0.5, y + 9, label, 19, darkText, true, true);
}

void drawLength(Painter& p, const rope::Scene& scene)
{
    const auto length = scene.settings().length;
    const double ratio = (length - rope::minimumLength) / (rope::maximumLength - rope::minimumLength);
    const double knob = sliderLeft + ratio * (sliderRight - sliderLeft);
    p.text(30, 629, L"Rope length", 17, muted);
    p.text(140, 628, decimal(length) + L" m / " + std::to_wstring(scene.links().size()) + L" links",
        18, darkText, true);
    p.line({sliderLeft, sliderY}, {sliderRight, sliderY}, 6, 0xCB9B6F);
    if (knob > sliderLeft) p.line({sliderLeft, sliderY}, {knob, sliderY}, 6, mint);
    p.rectangle(knob - sliderKnobRadius, sliderY - sliderKnobRadius,
        2 * sliderKnobRadius, 2 * sliderKnobRadius, sliderKnobRadius, border);
    p.rectangle(knob - 6, sliderY - 6, 12, 12, 6, 0xFFF2D4);
}

void drawField(Painter& p)
{
    constexpr double tile = rope::wallThickness * pixelsPerMeter;
    const double floor = toPixels({0, rope::floorY}).y;
    p.backdrop(sceneX, sceneY, fieldWidth, fieldHeight);
    const int ceilingTiles = static_cast<int>(std::ceil(fieldWidth / tile));
    for (int i = 0; i < ceilingTiles; ++i) {
        p.sprite(Assets::wall, sceneX + i * tile, sceneY, tile, tile);
    }
    constexpr double floorTile = fieldWidth / floorTiles;
    const double floorHeight = sceneY + fieldHeight - floor;
    for (int i = 0; i < floorTiles; ++i) {
        p.sprite(Assets::floor, sceneX + i * floorTile, floor, floorTile, floorHeight);
    }
    const double sideHeight = (floor - sceneY - tile) / sideTiles;
    for (int i = 0; i < sideTiles; ++i) {
        const double y = sceneY + tile + i * sideHeight;
        p.sprite(Assets::wall, sceneX, y, tile, sideHeight);
        p.sprite(Assets::wall, sceneX + fieldWidth - tile, y, tile, sideHeight);
    }

    const auto top = toPixels({rope::platform.x, rope::platform.y});
    //use the same platform size for the picture and for collisions
    p.sprite(Assets::platform, top.x, top.y, rope::platform.width * pixelsPerMeter,
        rope::platform.height * pixelsPerMeter);
}

void drawCandy(Painter& p, rope::Vec center, double radius)
{
    p.sprite(Assets::candy, center.x - radius, center.y - radius, radius * 2, radius * 2);
}

void drawMascot(Painter& p, bool happy)
{
    const auto floor = toPixels({0, rope::floorY}).y;
    constexpr double centerX = sceneX + 798.5;
    //both pictures stand on the same spot
    if (happy) {
        p.sprite(Assets::characterHappy, centerX - 28, floor - 44, 56, 44);
    } else {
        p.sprite(Assets::characterIdle, centerX - 26.5, floor - 57, 53, 57);
    }
}

}

void Painter::rectangle(double x, double y, double w, double h, double radius, view::Color rgb)
{
    const auto left = static_cast<float>(x);
    const auto top = static_cast<float>(y);
    const auto width = static_cast<float>(w);
    const auto height = static_cast<float>(h);
    Gdiplus::SolidBrush brush(color(rgb));
    if (radius == 0) {
        graphics_.FillRectangle(&brush, left, top, width, height);
        return;
    }
    //four arcs make the rounded corners
    const auto d = static_cast<float>(radius * 2);
    Gdiplus::GraphicsPath path;
    path.AddArc(left, top, d, d, 180.0f, 90.0f);
    path.AddArc(left + width - d, top, d, d, 270.0f, 90.0f);
    path.AddArc(left + width - d, top + height - d, d, d, 0.0f, 90.0f);
    path.AddArc(left, top + height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    graphics_.FillPath(&brush, &path);
}

void Painter::line(rope::Vec a, rope::Vec b, double thickness, view::Color rgb)
{
    Gdiplus::Pen pen(color(rgb), static_cast<float>(thickness));
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    graphics_.DrawLine(&pen, static_cast<float>(a.x), static_cast<float>(a.y),
        static_cast<float>(b.x), static_cast<float>(b.y));
}

void Painter::text(double x, double y, std::wstring_view label, int size, view::Color rgb, bool bold, bool centered)
{
    Gdiplus::SolidBrush brush(color(rgb));
    Gdiplus::Font font(L"Segoe UI", static_cast<float>(size),
        bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    const Gdiplus::PointF origin(static_cast<float>(x), static_cast<float>(y));
    Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
    if (centered) format.SetAlignment(Gdiplus::StringAlignmentCenter);
    graphics_.DrawString(label.data(), static_cast<int>(label.size()), &font, origin, &format, &brush);
}

game::Action buttonAt(rope::Vec p)
{
    if (contains(playButton, p)) return game::Action::toggle;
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

rope::Vec toWorld(rope::Vec p)
{
    return { (p.x - sceneX) / pixelsPerMeter, (p.y - sceneY) / pixelsPerMeter };
}

bool isInScene(rope::Vec p)
{
    return p.x >= sceneX && p.x <= sceneX + fieldWidth && p.y >= sceneY && p.y <= sceneY + fieldHeight;
}

void drawBackground(Gdiplus::Graphics& graphics, const Assets& assets)
{
    Painter p(graphics, assets);
    p.rectangle(0, 0, width, height, 0, background);
    drawCandy(p, {52, 48}, 19);
    p.text(83, 27, L"Cut the Nope", 35, darkText, true);
    p.text(424, 27, L"Time", 15, muted);
    p.text(30, 690, L"Hold the left mouse button and drag across the rope. Space to start or pause. R to reset.", 17, muted);
    drawField(p);
}

void draw(Gdiplus::Graphics& graphics, const game::State& app, const Assets& assets, game::Action hovered)
{
    Painter p(graphics, assets);
    const auto& scene = app.scene;
    const auto& landing = scene.landing();

    p.text(424, 45, decimal(scene.seconds()) + L" s", 22, darkText, true);
    const wchar_t* playLabel = L"Start";
    if (app.running) playLabel = L"Pause";
    else if (app.finished()) playLabel = L"Replay";
    else if (scene.steps() > 0) playLabel = L"Resume";
    drawButton(p, playButton, playLabel, hovered == game::Action::toggle ? 0xE2E9AF : 0xCFDA95);
    drawButton(p, resetButton, L"Reset", hovered == game::Action::reset ? 0xF9DCA5 : 0xFFF2D4);
    drawLength(p, scene);
    drawMascot(p, landing && landing->hit);
    if (landing) {
        p.text(790, 641, landing->hit ? L"Hit!" : L"Miss!", 23,
            landing->hit ? mint : coral, true);
    }

    //skip the cut link so the gap stays visible
    const auto& particles = scene.particles();
    for (const auto& link : scene.links()) {
        if (!link.active) continue;
        p.ropeSegment(toPixels(particles[link.first].position), toPixels(particles[link.second].position));
    }

    const auto anchor = toPixels(particles.front().position);
    p.sprite(Assets::anchor, anchor.x - 9, anchor.y - 14, 18, 18);

    const auto candy = toPixels(scene.candy().position);
    drawCandy(p, candy, scene.candy().radius * pixelsPerMeter);

    //show the cut marks for a short time after the cut
    if (const auto& cut = scene.cut(); cut && scene.steps() - cut->step < cutMarkSteps) {
        const auto center = toPixels(cut->ropePosition);
        const double size = 1.0 + (scene.steps() - cut->step) * cutMarkGrowth;
        for (const rope::Vec direction : {rope::Vec{-1, -0.5}, {1, -0.5}, {-0.75, 0.8}, {0.75, 0.8}}) {
            const auto inner = center + direction * (5 * size);
            const auto outer = center + direction * (12 * size);
            p.line(inner, outer, 2.5, darkText);
        }
    }
}

}
