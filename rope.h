#pragma once

#include <cmath>
#include <optional>
#include <vector>

namespace rope {

struct Vec {
    double x = 0.0;
    double y = 0.0;

    Vec operator+(Vec other) const { return { x + other.x, y + other.y }; }
    Vec operator-(Vec other) const { return { x - other.x, y - other.y }; }
    Vec operator*(double scale) const { return { x * scale, y * scale }; }
    double length() const { return std::hypot(x, y); }
};

struct Rect {
    double x, y, width, height;
};

//scene sizes are in meters and positive y points down
inline constexpr Rect platform{ 5.95, 3.90, 2.45, 0.18 };
inline constexpr Vec mouth{ 7.98, platform.y - 0.25 };
inline constexpr double mouthRadius = 0.20;
inline constexpr double roomWidth = 9.0;
inline constexpr double wallThickness = 0.30;
inline constexpr double pitDepth = 5.15;
inline constexpr double timeStep = 1.0 / 240.0;
inline constexpr double minimumLength = 0.10;
//leave room to swing past the platform even when the rope stretches
inline constexpr double maximumLength = 3.80;

struct Settings {
    double length = 2.65;
    int iterations = 32;
};

struct Particle {
    Vec position;
    Vec previous;
    Vec velocity;
    double inverseMass; //use zero for the fixed point
    double radius;
};

//a link stops two points from moving too far apart
struct Link {
    std::size_t first, second;
    double maximumLength;
    bool active = true;
};

struct Cut {
    std::size_t link;
    int step;
    Vec position;
    Vec velocity;
    Vec ropePosition;
};

enum class Outcome { hit, miss };

struct Contacts {
    std::optional<Vec> platform;
    Vec room; //store the wall and ceiling normals on separate axes
};

class Scene {
public:
    explicit Scene(Settings settings = {});
    void advance();
    bool sever(std::size_t index);
    bool swipe(Vec first, Vec last);
    void severNearCandy();
    void severMiddleRope();
    void severUpperRope();

    const Settings& settings() const { return settings_; }
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Link>& links() const { return links_; }
    const Particle& candy() const { return particles_.back(); }
    int steps() const { return steps_; }
    double seconds() const { return steps_ * timeStep; }
    double maximumStretch() const { return maximumStretch_; }
    const std::optional<Cut>& cut() const { return cut_; }
    std::optional<Outcome> outcome() const { return outcome_; }
    bool mouthOpen() const;
    double candyAngle() const { return candyAngle_; }
    const Contacts& candyContacts() const { return candyContacts_; }

private:
    void predictPositions();
    Contacts solveConstraints();
    void updateVelocities(const Contacts& contacts);
    void updateCandy(bool onPlatform);
    void measureStretch();

    Settings settings_;
    std::vector<Particle> particles_;
    std::vector<Link> links_;
    int steps_ = 0;
    double maximumStretch_ = 0.0;
    std::optional<Cut> cut_;
    std::optional<Outcome> outcome_;
    Contacts candyContacts_;
    double candyAngle_ = 0.0;
    int stoppedSteps_ = 0;
};

} 
