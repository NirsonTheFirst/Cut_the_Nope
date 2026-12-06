#include "rope.h"
#include "collision.h"

#include <algorithm>

namespace rope {
namespace {

constexpr double gravity = 9.81;
constexpr double damping = 0.07;
constexpr double segmentSize = 0.09;
constexpr double density = 0.045;
constexpr double candyMass = 0.18;
constexpr double candyRadius = 0.145;
constexpr double ropePointRadius = 0.023;
constexpr double startAngle = -0.97;
constexpr Vec anchor{ 3.42, 0.54 };
constexpr int minimumIterations = 4;
constexpr int maximumIterations = 64;
constexpr double mouthOpenDistance = 0.95;
constexpr double stoppedSpeed = 1e-5;
constexpr double stoppedTime = 1.0;

void enforceLength(Particle& a, Particle& b, double limit)
{
    const Vec difference = b.position - a.position;
    const double distance = difference.length();
    if (distance <= limit) return;

    //the lighter point moves more, and the fixed point stays in place
    const double correction = (distance - limit) / (distance * (a.inverseMass + b.inverseMass));
    a.position = a.position + difference * (correction * a.inverseMass);
    b.position = b.position - difference * (correction * b.inverseMass);
}

}

Scene::Scene(Settings input)
    : settings_{ std::isnan(input.length) ? Settings{}.length : std::clamp(input.length, minimumLength, maximumLength),
        std::clamp(input.iterations, minimumIterations, maximumIterations) }
{
    //round up to get the link count and avoid an extra link from rounding errors
    const double segments = std::nextafter(settings_.length / segmentSize, 0.0);
    const auto count = static_cast<std::size_t>(std::ceil(segments));
    const double length = settings_.length / count;
    //use a smaller angle for long ropes so the candy starts inside the room
    const double leftTravel = anchor.x - wallThickness - candyRadius;
    const double largestAngle = std::asin(std::min(1.0, leftTravel / settings_.length));
    const double angle = std::max(startAngle, -largestAngle);
    const Vec direction{ std::sin(angle), std::cos(angle) };
    //start with a straight rope at an angle, with the candy on the last point
    for (std::size_t index = 0; index <= count; ++index) {
        const Vec position = anchor + direction * (length * index);
        const bool isCandy = index == count;
        const double mass = isCandy ? candyMass + density * length / 2.0 : density * length;
        particles_.push_back({ position, position, {}, index == 0 ? 0.0 : 1.0 / mass,
            isCandy ? candyRadius : ropePointRadius });
        if (index > 0) links_.push_back({ index - 1, index, length });
    }
}

void Scene::advance()
{
    if (outcome_) return;

    //predict positions, fix them, then get the new velocities
    predictPositions();
    candyContacts_ = solveConstraints();
    updateVelocities(candyContacts_);
    updateCandy(candyContacts_.platform && isSupport(*candyContacts_.platform));
    measureStretch();
    ++steps_;
}

void Scene::predictPositions()
{
    //damping slowly reduces the swing
    const double decay = std::exp(-damping * timeStep);
    for (std::size_t index = 1; index < particles_.size(); ++index) {
        auto& point = particles_[index];
        point.previous = point.position;
        point.velocity = point.velocity * decay + Vec{ 0.0, gravity * timeStep };
        //semi-implicit euler uses the new velocity to move the point
        point.position = point.position + point.velocity * timeStep;
    }
}

Contacts Scene::solveConstraints()
{
    Contacts candyContacts;
    //fixing one link can stretch the next one, so repeat the corrections
    for (int pass = 0; pass < settings_.iterations; ++pass) {
        for (const auto& link : links_) {
            if (link.active) {
                enforceLength(particles_[link.first], particles_[link.second], link.maximumLength);
            }
        }
        //fix collisions after moving the points to fix link lengths
        for (std::size_t index = 1; index < particles_.size(); ++index) {
            auto& point = particles_[index];
            const auto platformNormal = resolvePlatform(point);
            const Vec roomNormal = resolveRoom(point);

            if (index != particles_.size() - 1) continue;
            //save contacts from all passes for bounce and friction
            if (platformNormal) candyContacts.platform = platformNormal;
            if (roomNormal.x) candyContacts.room.x = roomNormal.x;
            if (roomNormal.y) candyContacts.room.y = roomNormal.y;
        }
    }
    return candyContacts;
}

void Scene::updateVelocities(const Contacts& candyContacts)
{
    for (std::size_t index = 1; index < particles_.size(); ++index) {
        auto& point = particles_[index];
        //use the incoming velocity for bounce and the corrected motion for sliding
        const Vec incoming = point.velocity;
        point.velocity = (point.position - point.previous) * (1.0 / timeStep);
        if (index == particles_.size() - 1) respondToContacts(point.velocity, incoming, candyContacts);
    }
}

void Scene::updateCandy(bool onPlatform)
{
    const auto& sweet = candy();
    if (onPlatform) {
        //rolling angle is the distance moved divided by the radius
        candyAngle_ += (sweet.position.x - sweet.previous.x) / sweet.radius;
    }

    if (cut_) {
        //count how long the candy stays almost still on the platform
        stoppedSteps_ = onPlatform && sweet.velocity.length() < stoppedSpeed ? stoppedSteps_ + 1 : 0;
        //the candy is caught when its center enters the mouth circle
        if ((sweet.position - mouth).length() <= mouthRadius) {
            outcome_ = Outcome::hit;
        } else if (sweet.position.y - sweet.radius >= pitDepth || stoppedSteps_ * timeStep >= stoppedTime) {
            outcome_ = Outcome::miss;
        }
    }
}

void Scene::measureStretch()
{
    //measure the largest stretch as a fraction of the link length
    maximumStretch_ = 0.0;
    for (const auto& link : links_) {
        if (!link.active) continue;
        const double length = (particles_[link.first].position - particles_[link.second].position).length();
        maximumStretch_ = std::max(maximumStretch_, length / link.maximumLength - 1.0);
    }
}

bool Scene::mouthOpen() const
{
    return cut_ && !outcome_ && (candy().position - mouth).length() <= mouthOpenDistance;
}

}
