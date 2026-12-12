// Provided code: do not modify.
#include "graph.h"
#include <algorithm>

bool GraphNode::operator==(const GraphNode &other) const { return id == other.id; }

double GraphNode::h(const GraphNode &goal) const {
  return graph->nodes[id].distance(goal.graph->nodes[goal.id]);
}

bool GraphNode::isGoal(const GraphNode &goal) const { return *this == goal; }

std::vector<std::unique_ptr<GraphNode>> GraphNode::children() const {
  const auto &edges{graph->adj[id]};
  std::vector<std::unique_ptr<GraphNode>> res;
  res.reserve(edges.size());

  std::transform(edges.begin(), edges.end(), std::back_inserter(res), [this](const auto &e) {
    return std::make_unique<GraphNode>(*graph, e.to, e.dist);});

  return res;
}
