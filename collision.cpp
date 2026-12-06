#include "collision.h"

#include <algorithm>
#include <iterator>

namespace rope {
namespace {

constexpr double minimumBounceSpeed = 0.25;
constexpr double bounceFactor = 0.25;
constexpr double frictionFactor = 0.2;
constexpr double supportNormalY = -0.65;

double dot(Vec a, Vec b)
{
    return a.x * b.x + a.y * b.y;
}

void respondToContact(Vec& velocity, Vec incoming, Vec normal)
{
  //use the part of the incoming velocity that points into the surface
  const double approach = -dot(incoming, normal);

  if (approach <= 0.0) return;

  //skip small bounces so the candy can settle
  const double rebound =
    approach > minimumBounceSpeed
    ? approach * bounceFactor
    : 0.0;

  const double normalVelocity = dot(velocity, normal);

  //keep the part of the velocity along the surface
  Vec tangent = velocity - normal * normalVelocity;

  velocity = tangent + normal * rebound;

  if (!isSupport(normal)) return;

  const double tangentSpeed = tangent.length();

  if (tangentSpeed <= 0.0) return;

  //limit friction so it cannot make the candy roll backward
  const double friction = std::min(
    tangentSpeed,
    frictionFactor * (approach + rebound)
  );

  velocity = velocity - tangent * (friction / tangentSpeed);
}

}

std::optional<Vec> resolvePlatform(Particle& point)
{
    const auto [x, y] = point.position;
    constexpr double right = platform.x + platform.width;
    constexpr double bottom = platform.y + platform.height;
    const double radius = point.radius;
    //most rope points are too far away to touch the platform
    if (x + radius < platform.x || x - radius > right ||
        y + radius < platform.y || y - radius > bottom) return std::nullopt;

    //find the closest point on the platform to the center of the particle
    const Vec nearest{
        std::clamp(x, platform.x, right),
        std::clamp(y, platform.y, bottom)
    };
    const Vec difference = point.position - nearest;
    //skip the square root when the point is outside the platform
    const double distanceSquared = difference.lengthSquared();
    if (distanceSquared >= radius * radius) return std::nullopt;
    if (distanceSquared > 0.0) {
        const double distance = std::sqrt(distanceSquared);
        const Vec normal = difference * (1.0 / distance);
        point.position = point.position + normal * (radius - distance);
        return normal;
    }

    //push the center out through the nearest side if it is inside
    struct Face { double depth; Vec normal; };
    const Face faces[]{
        { y - platform.y, { 0, -1 } },
        { bottom - y, { 0, 1 } },
        { x - platform.x, { -1, 0 } },
        { right - x, { 1, 0 } }
    };
    const auto& closest = *std::min_element(std::begin(faces), std::end(faces),
        [](Face a, Face b) { return a.depth < b.depth; });
    point.position = point.position + closest.normal * (closest.depth + radius);
    return closest.normal;
}

Vec resolveRoom(Particle& point)
{
    const double left = wallThickness + point.radius;
    const double right = roomWidth - wallThickness - point.radius;
    const double ceiling = wallThickness + point.radius;
    const auto [x, y] = point.position;
    //leave the bottom open so the candy can fall out of the scene
    point.position = { std::clamp(x, left, right), std::max(y, ceiling) };
    return { x < left ? 1.0 : x > right ? -1.0 : 0.0,
        y < ceiling ? 1.0 : 0.0 };
}

bool isSupport(Vec normal)
{
    return normal.y < supportNormalY;
}

void respondToContacts(Vec& velocity, Vec incoming, const Contacts& contacts)
{
    if (contacts.platform) respondToContact(velocity, incoming, *contacts.platform);
    if (contacts.room.y) respondToContact(velocity, incoming, {0, contacts.room.y});
    //handle the wall last so platform friction cannot cancel its bounce
    if (contacts.room.x) respondToContact(velocity, incoming, {contacts.room.x, 0});
}

}
