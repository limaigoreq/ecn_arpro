// Provided code: do not modify.
#pragma once

#include <memory>
#include <vector>

#include "obstacle.h"
#include "point.h"

struct Edge {
  int to;       // what node index this edge points to
  double dist;  // corresponding distance
};

template<class T>
std::vector<std::pair<T, T>> allPairs(const std::vector<T> &v) {
  std::vector<std::pair<T, T>> res;
  for (int i = 0; i < v.size(); i++)
    for (int j = i + 1; j < v.size(); j++)
      res.emplace_back(v[i], v[j]);
  return res;
}

class GraphNode;

// Nodes are Points, edges are segments or arcs. Node 0 is start, node 1 is goal.
// The obstacles passed to the constructor must outlive the graph.
class Graph
{

  // add a node and return its index
  int addNode(const Point &p){
    nodes.push_back(p);
    adj.emplace_back();
    return (int)nodes.size() - 1;
  }

  // index means the node is here, otherwise add it
  void addEdge(int i1, int i2, const std::vector<Obstacle> &obstacles);

  void addEdge(int i1, const Point &p2, const std::vector<Obstacle> &obstacles)
  {
    addEdge(i1, addNode(p2), obstacles);
  }
  void addEdge(const Point &p1, const Point &p2, const std::vector<Obstacle> &obstacles)
  {
	// ensure p1 is added before p2
	const auto i1{addNode(p1)};
	const auto i2{addNode(p2)};
    addEdge(i1, i2, obstacles);
  }


public:
  std::vector<Point> nodes;
  std::vector<std::vector<Edge>> adj;  // adj[i]: edges leaving node i

  // Build the graph:
  //  - for each pair of obstacles, each bitangent that collides with no
  //    obstacle adds its 2 nodes and a segment edge (length of the segment);
  //  - start and goal are linked by a segment to each tangent point (tangentsFrom)
  //    that is collision-free, and to each other if they see each other;
  //  - on each obstacle, every pair of its nodes is linked by an arc edge
  //    (distance: arcLength) unless that arc collides with another obstacle (collidesWithArc).
  // Obstacles may overlap.
  Graph(const std::vector<Obstacle> &obstacles, const Point &start, const Point &goal);

  // g[i]: node i as a GraphNode (for A*, see below). g[0] is start, g[1] is goal.
  GraphNode asNode(int i) const;

  // Display rocks, overall bitangent graph (in blue), and shortest path (in orange).
  // obstacles: the real rocks; clearance: radius the graph was inflated by.
  void display(const std::vector<Obstacle> &obstacles, const std::vector<int> &path = {}, int delay = 0,
               double clearance = 0) const;
};

// Provided (not a question): adapter making a graph node usable by duels::Astar (see a_star.h):
//   auto path = duels::Astar<GraphNode, double>(g[0], g[1]);
// The result is the list of GraphNodes from start to goal (empty if unreachable).
class GraphNode {
public:
  const Graph *graph;
  int id;               // index in graph->nodes
  double dist = 0;      // length of the edge from the parent that created this node

  GraphNode(const Graph &g, int id, double dist = 0) : graph(&g), id(id), dist(dist) {}

  // same graph node
  bool operator==(const GraphNode &other) const;
  // heuristic: euclidean distance to the goal node
  double h(const GraphNode &goal) const;
  bool isGoal(const GraphNode &goal) const;
  // one new GraphNode per edge leaving this node, with dist = edge length
  std::vector<std::unique_ptr<GraphNode>> children() const;
  double distToParent() const { return dist; }
};

inline GraphNode Graph::asNode(int i) const { return GraphNode(*this, i); }
