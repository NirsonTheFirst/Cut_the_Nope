#include "rope.h"
#include "collision.h"

#include <algorithm>
#include <limits>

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
constexpr double minimumSwipeLengthSquared = 1e-10;
constexpr double parallelTolerance = 1e-10;
constexpr std::size_t cutLinksFromEnd = 3;

double dot(Vec a, Vec b)
{
    return a.x * b.x + a.y * b.y;
}

double cross(Vec a, Vec b)
{
    return a.x * b.y - a.y * b.x;
}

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
    : settings_{ std::clamp(input.length, minimumLength, maximumLength),
        std::clamp(input.iterations, minimumIterations, maximumIterations) }
{
    //move the result slightly down so rounding does not add an extra link
    const double segments = std::nextafter(settings_.length / segmentSize, 0.0);
    const auto count = static_cast<std::size_t>(std::ceil(segments));
    const double length = settings_.length / count;
    const Vec direction{ std::sin(startAngle), std::cos(startAngle) };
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
    //gravity changes the speed, and damping slowly reduces the swing
    const double decay = std::exp(-damping * timeStep);
    for (std::size_t index = 1; index < particles_.size(); ++index) {
        auto& point = particles_[index];
        point.previous = point.position;
        point.velocity = point.velocity * decay + Vec{ 0.0, gravity * timeStep };
        //use the new velocity to move the point
        point.position = point.position + point.velocity * timeStep;
    }

    Contacts candyContacts;
    //the limits affect each other, so we check them several times
    for (int pass = 0; pass < settings_.iterations; ++pass) {
        for (const auto& link : links_) {
            if (link.active) {
                enforceLength(particles_[link.first], particles_[link.second], link.maximumLength);
            }
        }
        //check the new positions and keep the points inside the room
        for (std::size_t index = 1; index < particles_.size(); ++index) {
            auto& point = particles_[index];
            const auto platformNormal = resolvePlatform(point);
            const Vec roomNormal = resolveRoom(point);

            if (index != particles_.size() - 1) continue;
            //remember contacts even after the position has been fixed
            if (platformNormal) candyContacts.platform = platformNormal;
            if (roomNormal.x) candyContacts.room.x = roomNormal.x;
            if (roomNormal.y) candyContacts.room.y = roomNormal.y;

            //after the cut, the first landing on the floor or platform decides the result
            if (cut_ && !landing_) {
                const bool hitsFloor = roomNormal.y < 0.0;
                const bool hitsPlatform = platformNormal && isSupport(*platformNormal) && point.velocity.y > 0;
                if (hitsFloor || hitsPlatform) landing_ = Landing{ hitsPlatform && !hitsFloor, steps_ + 1, point.position };
            }
        }
    }

    //update each velocity using the position after all the corrections
    for (std::size_t index = 1; index < particles_.size(); ++index) {
        auto& point = particles_[index];
        const Vec incoming = point.velocity;
        point.velocity = (point.position - point.previous) * (1.0 / timeStep);
        if (index == particles_.size() - 1) respondToContacts(point.velocity, incoming, candyContacts);
    }

    //track how much the longest stretch goes over the link's limit
    maximumStretch_ = 0.0;
    for (const auto& link : links_) {
        if (!link.active) continue;
        const double length = (particles_[link.first].position - particles_[link.second].position).length();
        maximumStretch_ = std::max(maximumStretch_, length / link.maximumLength - 1.0);
    }
    ++steps_;
}

bool Scene::sever(std::size_t index)
{
    if (index >= links_.size() || !links_[index].active) return false;
    auto& link = links_[index];
    //turn off one link so both parts can keep moving
    link.active = false;
    if (!cut_) {
        const Vec middle = (particles_[link.first].position + particles_[link.second].position) * 0.5;
        cut_ = Cut{ index, steps_, candy().position, candy().velocity, middle };
    }
    return true;
}

bool Scene::swipe(Vec first, Vec last)
{
    const Vec stroke = last - first;
    if (dot(stroke, stroke) < minimumSwipeLengthSquared) return false;
    std::optional<std::size_t> nearest;
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t index = 0; index < links_.size(); ++index) {
        const auto& link = links_[index];
        if (!link.active) continue;
        const Vec a = particles_[link.first].position;
        const Vec edge = particles_[link.second].position - a;
        //find where the mouse path crosses this link
        const double denominator = cross(stroke, edge);
        if (std::abs(denominator) < parallelTolerance) continue;
        const double alongStroke = cross(a - first, edge) / denominator;
        const double alongLink = cross(a - first, stroke) / denominator;
        //keep the first link crossed along the mouse path
        if (alongStroke >= 0.0 && alongStroke <= 1.0 && alongLink >= 0.0 && alongLink <= 1.0 && alongStroke < best) {
            nearest = index;
            best = alongStroke;
        }
    }
    return nearest && sever(*nearest);
}

void Scene::severNearCandy()
{
    sever(links_.size() - cutLinksFromEnd);
}

}
