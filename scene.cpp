#include "scene.h"

#include "layout.h"
#include "painter.h"

#include <cmath>

namespace view {
namespace {

constexpr double pitLip = 4.65;
constexpr double pitTop = sceneY + pitLip * pixelsPerMeter;
constexpr sf::Color pitColor{0x2F1D19FF};
constexpr int sideTiles = 15;
constexpr int cutMarkSteps = 36;
constexpr double cutMarkGrowth = 0.02;

constexpr sf::Color cutColor{0x492B27FF};

void drawField(Painter& p)
{
    p.backdrop(sceneX, sceneY, fieldWidth, fieldHeight);
    static const auto walls = [] {
        constexpr double tile = rope::wallThickness * pixelsPerMeter;
        const int ceilingTiles = static_cast<int>(std::ceil(fieldWidth / tile));
        const double sideHeight = (pitTop - sceneY - tile) / sideTiles;
        std::vector<rope::Rect> tiles;
        for (int i = 0; i < ceilingTiles; ++i) {
            tiles.push_back({sceneX + i * tile, sceneY, tile, tile});
        }
        for (int i = 0; i < sideTiles; ++i) {
            const double y = sceneY + tile + i * sideHeight;
            tiles.push_back({sceneX, y, tile, sideHeight});
            tiles.push_back({sceneX + fieldWidth - tile, y, tile, sideHeight});
        }
        return tiles;
    }();
    p.tiles(Assets::wall, walls);
    p.rectangle(sceneX, pitTop, fieldWidth, sceneY + fieldHeight - pitTop, pitColor);

    const auto top = toPixels({rope::platform.x, rope::platform.y});
    //use the same platform size for the picture and for collisions
    p.sprite(Assets::platform, top.x, top.y, rope::platform.width * pixelsPerMeter,
        rope::platform.height * pixelsPerMeter);
}

void drawCandy(Painter& p, rope::Vec center, double radius, double angle = 0)
{
    p.sprite(Assets::candy, center.x - radius, center.y - radius, radius * 2, radius * 2, angle);
}

void drawMascot(Painter& p, bool mouthOpen)
{
    const auto base = toPixels({rope::mouth.x, rope::platform.y});
    //both pictures stand on the same spot
    if (mouthOpen) {
        p.sprite(Assets::characterOpen, base.x - 28, base.y - 44, 56, 44);
    } else {
        p.sprite(Assets::characterIdle, base.x - 26.5, base.y - 57, 53, 57);
    }
}

}

void drawScene(Painter& p, const rope::Scene& scene, double blend)
{
    drawField(p);
    const auto outcome = scene.outcome();
    drawMascot(p, scene.mouthOpen());

    const auto& particles = scene.particles();
    std::vector<Segment> segments;
    segments.reserve(scene.links().size());
    //skip the cut link so it leaves a gap in the rope
    for (const auto& link : scene.links()) {
        if (!link.active) continue;
        segments.push_back({toPixels(particles[link.first].positionAt(blend)),
            toPixels(particles[link.second].positionAt(blend))});
    }
    p.ropeSegments(segments);

    const auto anchor = toPixels(particles.front().position);
    p.sprite(Assets::anchor, anchor.x - 9, anchor.y - 14, 18, 18);

    if (outcome != rope::Outcome::hit) {
        const auto candy = toPixels(scene.candy().positionAt(blend));
        drawCandy(p, candy, scene.candy().radius * pixelsPerMeter, scene.candyAngle(blend));
    }

    //show the cut marks for a short time after the cut
    if (const auto& cut = scene.cut(); cut && scene.steps() - cut->step < cutMarkSteps) {
        const auto center = toPixels(cut->ropePosition);
        const double size = 1.0 + (scene.steps() - cut->step) * cutMarkGrowth;
        for (const rope::Vec direction : {rope::Vec{-1, -0.5}, {1, -0.5}, {-0.75, 0.8}, {0.75, 0.8}}) {
            const auto inner = center + direction * (5 * size);
            const auto outer = center + direction * (12 * size);
            p.line(inner, outer, 2.5, cutColor);
        }
    }

    //cover the part of the falling candy that leaves the scene
    const double fieldBottom = sceneY + fieldHeight;
    p.rectangle(0, fieldBottom, width, height - fieldBottom, background);
}

}
