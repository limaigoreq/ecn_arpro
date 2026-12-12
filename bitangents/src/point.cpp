#include "point.h"

// if two points share the same obstacle (provided).
bool Point::onSameObstacle(const Point &other) const
{
  if (!obs || !other.obs) return false;
  return obs == other.obs;
}

Point::Point(const Obstacle &o, double a)
    : x(o.x + o.rad * std::cos(a)), y(o.y + o.rad * std::sin(a)), obs(o), angle(normalizeAngle(a)) {}

double Point::arcLength(const Point &other) const {
  double da = std::abs(angle - other.angle);
  return obs->rad * std::min(da, 2 * M_PI - da);
}
