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
    double lengthSquared() const { return x * x + y * y; }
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

struct Range {
    double min, max;
};

inline constexpr Range gravityRange{0.0, 20.0};
inline constexpr Range dampingRange{0.0, 1.0};
inline constexpr Range segmentRange{0.04, 0.20};
inline constexpr Range massRange{0.05, 12.50};
inline constexpr Range angleRange{-1.50, 0.0};
inline constexpr Range anchorXRange{1.00, 5.50};
inline constexpr Range anchorYRange{0.45, 0.95};
inline constexpr int minimumIterations = 4;
inline constexpr int maximumIterations = 64;

struct Settings {
    double length = 2.65;
    int iterations = 32;
    double gravity = 9.81;
    double damping = 0.07;
    double segmentSize = 0.09;
    double candyMass = 0.18;
    double startAngle = -0.97;
    double anchorX = 3.42;
    double anchorY = 0.54;
};

struct Particle {
    Vec position;
    Vec previous;
    Vec velocity;
    double inverseMass; //use zero for the fixed point
    double radius;

    Vec positionAt(double blend) const { return previous + (position - previous) * blend; }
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
    bool sever(std::size_t index, double blend = 1.0);
    bool swipe(Vec first, Vec last, double blend = 1.0);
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
    double peakStretch() const { return peakStretch_; }
    const std::optional<Cut>& cut() const { return cut_; }
    std::optional<Outcome> outcome() const { return outcome_; }
    bool mouthOpen() const;
    double candyAngle(double blend = 1.0) const { return previousCandyAngle_ + (candyAngle_ - previousCandyAngle_) * blend; }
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
    double peakStretch_ = 0.0;
    std::optional<Cut> cut_;
    std::optional<Outcome> outcome_;
    Contacts candyContacts_;
    double candyAngle_ = 0.0;
    double previousCandyAngle_ = 0.0;
    int stoppedSteps_ = 0;
};

} 
