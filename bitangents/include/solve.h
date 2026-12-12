#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "graph.h"
#include "scene.h"
#include <a_star.h>

// Boat clearance: the boat is a disc of radius `clearance`, so planning for
// its center amounts to planning for a point among obstacles inflated by that
// radius. Build the Graph from the returned vector (it must outlive the graph),
// and keep the original obstacles for display. Rocks closer than
// 2 * clearance give overlapping inflated obstacles: the passage is closed.
inline std::vector<Obstacle> inflate(const std::vector<Obstacle> &obstacles, double clearance) {
    std::vector<Obstacle> res = obstacles;
    for (auto &o : res) o.rad += clearance;
    return res;
}

// Runs A* between node 0 and node 1 of g. Returns the node ids along the
// path (empty if unreachable); dist = sum of the edge distances along the path.
inline std::vector<int> solve(const Graph &g, double &dist) {
  auto path = Astar(g.asNode(0), g.asNode(1));
  std::vector<int> ids;
  dist = 0;
  for (auto &n : path) ids.push_back(n.id);
  for (size_t i = 0; i + 1 < ids.size(); i++) {
    double best = INFINITY;
    for (auto &e : g.adj[ids[i]])
      if (e.to == ids[i + 1]) best = std::min(best, e.dist);
    dist += best;
  }
  return ids;
}

// Shortest distance of a scene (with its clearance); INFINITY if the goal is unreachable.
inline double shortestDistance(const Scene &sc) {
    std::vector<Obstacle> inflated = inflate(sc.obstacles, sc.clearance);
    Graph g(inflated, sc.start, sc.goal);
    double dist = 0;
    return solve(g, dist).empty() ? INFINITY : dist;
}
