// Provided code: do not modify.
#pragma once

#include <utility>
#include <vector>
#include <cmath>

class Point;

// A circular obstacle.
class Obstacle {
public:
    double x, y, rad;

    bool operator==(const Obstacle &other) const { return x == other.x && y == other.y && rad == other.rad; }
    bool operator!=(const Obstacle &other) const { return !(*this == other); }

    Obstacle(double x, double y, double rad) : x(x), y(y), rad(rad) {}

    double distance(const Obstacle &o) const { return std::hypot(x - o.x, y - o.y); }

    // true if segment [p1,p2] enters the *interior* of the circle, i.e. its
    // distance to the center is smaller than rad - EPS. A segment tangent to
    // the circle is NOT a collision.
    bool collidesWithSegment(const Point &p1, const Point &p2) const;

    // true if the shorter arc between p1 and p2 enters the *interior* of this
    // circle. p1 and p2 lie on the same other obstacle (p1.obs == p2.obs, different
    // from *this). Touching the circle is NOT a collision.
    bool collidesWithArc(const Point &p1, const Point &p2) const;

    // Tangent segments between this obstacle and other: up to 2 external
    // and 2 internal ones. first lies on *this, second on other (build them
    // with Point(obstacle, angle)). Internal tangents exist only if the
    // circles are disjoint (d > r1 + r2); no tangent at all if d <= |r1 - r2|.
    // Collisions with other obstacles are NOT tested here.
    std::vector<std::pair<Point, Point>> bitangents(const Obstacle &other) const;

    // Tangent points of the (up to 2) tangents from an external point p to
    // this circle. Empty if p is inside or on the circle.
    std::vector<Point> tangentsFrom(const Point &p) const;
};
