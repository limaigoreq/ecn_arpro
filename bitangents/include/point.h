// Provided code: do not modify.
#pragma once

#include <cmath>
#include <optional>
#include "obstacle.h"

constexpr double EPS = 1e-6;

// Bring an angle in [0, 2*M_PI)
inline double normalizeAngle(double a) {
    a = std::fmod(a, 2 * M_PI);
    return a < 0 ? a + 2 * M_PI : a;
}


// A 2D point. If it lies on an obstacle, obs is valid and angle is its
// angle on this obstacle's circle, in [0, 2*M_PI). Start and goal have obs == nullptr.
class Point
{
public:
    double x = 0, y = 0;
    std::optional<Obstacle> obs{};
    double angle{0};

    Point() = default;
    Point(double x, double y) : x(x), y(y) {}
    // Point of the circle of obstacle o at the given angle (defined in obstacle.cpp)
    Point(const Obstacle &o, double angle);
    Point(const Obstacle *o, double angle) : Point(*o, angle) {}

    // Euclidean distance to other (provided).
    double distance(const Point &other) const { return std::hypot(x - other.x, y - other.y); }

    // if two points share the same obstacle (provided).
    bool onSameObstacle(const Point &other) const;

    // Length of the shortest arc between two points if on the same obstacle.
    double arcLength(const Point &other) const;
};
