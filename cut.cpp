#include "rope.h"

#include <limits>

namespace rope {
namespace {

constexpr double minimumSwipeLengthSquared = 1e-10;
constexpr double parallelTolerance = 1e-10;
constexpr std::size_t cutLinksFromEnd = 3;
constexpr std::size_t halfRope = 2;
constexpr std::size_t quarterRope = 4;

double dot(Vec a, Vec b)
{
    return a.x * b.x + a.y * b.y;
}

double cross(Vec a, Vec b)
{
    return a.x * b.y - a.y * b.x;
}

}

bool Scene::sever(std::size_t index)
{
    if (outcome_ || index >= links_.size() || !links_[index].active) return false;
    auto& link = links_[index];
    //remove the link and keep the velocities on both sides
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
        //values between zero and one are inside each segment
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
    //short ropes can have fewer links than the usual cut offset
    const auto index = links_.size() >= cutLinksFromEnd ? links_.size() - cutLinksFromEnd : 0;
    sever(index);
}

void Scene::severMiddleRope()
{
    sever(links_.size() / halfRope);
}

void Scene::severUpperRope()
{
    //cut about a quarter of the way down from the anchor
    sever(links_.size() / quarterRope);
}

}
