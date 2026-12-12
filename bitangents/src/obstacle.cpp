#include "obstacle.h"
#include "point.h"

#include <algorithm>


bool Obstacle::collidesWithArc(const Point &p1, const Point &p2) const {
  const Obstacle &other = *p1.obs;
  double delta = p2.angle - p1.angle;
  if (delta > M_PI) delta -= 2 * M_PI;
  if (delta < -M_PI) delta += 2 * M_PI;
  double sign = delta < 0 ? -1 : 1, len = std::abs(delta);

  double d = distance(other);
  // circles do not cross or one is inside the other
  if (d >= rad + other.rad || d <= std::abs(rad - other.rad)) return false;

  const auto w{std::acos((rad * rad + d * d - other.rad * other.rad) / (2 * rad * d))};
  double c = std::remainder(std::atan2(y - other.y, x - other.x) - p1.angle, 2 * M_PI) * sign;
  for (double shift : {-2 * M_PI, 0.0, 2 * M_PI})
	if (c + shift - w < len - EPS && c + shift + w > EPS) return true;
  return false;
}


bool Obstacle::collidesWithSegment(const Point &p1, const Point &p2) const {
  double dx = p2.x - p1.x, dy = p2.y - p1.y;
  double len2 = dx * dx + dy * dy;
  double t = 0;
  if (len2 > 0) t = std::clamp(((x - p1.x) * dx + (y - p1.y) * dy) / len2, 0.0, 1.0);
  return Point(p1.x + t * dx, p1.y + t * dy).distance(Point(x, y)) < rad - EPS;
}

// TODO bitangents with another obstacle
std::vector<std::pair<Point, Point>> Obstacle::bitangents(const Obstacle &other) const
{
    const double d = Obstacle::distance(other);
    double theta = atan2(other.y - y, other.x - x);
    double rad = Obstacle::rad;
    double absRadDiff = std::abs(rad - other.rad);

    std::vector<std::pair<Point, Point>> outputVector = {};

    if (d <= rad){
        //point is inside the circlle
        return {};
    }else {
        if(d > absRadDiff){
            double beta = acos((rad - other.rad)/d);
//            for (double s  std::clamp(+1, -1))
//            for (std::clamp(+1. , -1.) : s ) {
//                Point p1 = Point(this , theta + beta);
//                Point p2 = Point(this , theta - beta);
//                std::pair<Point,Point> vPoint = {p1,p2};
//                outputVector.push_back(vPoint);
//            }
            for (int s = -1 ; s <= 1 ; s++){
                Point p1 = Point(this , theta + s*beta);
                Point p2 = Point(this , theta - s*beta);
                std::pair<Point,Point> vPoint = {p1,p2};
                outputVector.push_back(vPoint);
            }
        }
        if(d > rad + other.rad){
            double gamma = acos((rad+other.rad)/d);
            for (int s = -1 ; s <= 1 ; s++){
                Point p1 = Point(this , theta + s*gamma);
                Point p2 = Point(this , theta - s*gamma);
                std::pair<Point,Point> vPoint = {p1,p2};
                outputVector.push_back(vPoint);
            }
        }
        return {outputVector};
    }
}

// Tangent points of the (up to 2) tangents from an external point p to
// this circle. Empty if p is inside or on the circle.
// TODO tangents from a point
std::vector<Point> Obstacle::tangentsFrom(const Point &p) const
{
    const Point obstaclePoint = Point(Obstacle::x, Obstacle::y);
    const double d = p.distance(obstaclePoint);
    double rad = Obstacle::rad;
    if (d <= rad){
        //point is inside the circlle
        return {};
    }else {
        double theta = atan2(p.y - y, p.x - x);
        double beta = acos(rad/d);
        Point p1 = Point(this , theta + beta);
        Point p2 = Point(this , theta - beta);
        //std::pair<Point,Point> vPoint = {p1,p2};
        return {p1, p2};
    }
}


