#include "graph.h"
#include <algorithm>

template <class T>
static std::vector<std::pair<T, T>> allPairsOf(const std::vector<T> &v)
{
  std::vector<std::pair<T, T>> pairs;
  for (size_t i = 0; i < v.size(); i++)
	for (size_t j = i + 1; j < v.size(); j++)
	  pairs.emplace_back(v[i], v[j]);
  return pairs;
};

// store which point is on which obstacle, skip start and goal as they are not on an obstacle
std::vector<std::vector<int>> obstaclePoints(const std::vector<Point> &nodes)
{
  std::vector<std::vector<int>> obstaclePoints;
  for(int i = 2; i < nodes.size(); i++)
  {
	auto same = std::find_if(obstaclePoints.begin(), obstaclePoints.end(), [&](const auto &points) {
	  return std::any_of(points.begin(), points.end(), [&](int idx) {return nodes[idx].onSameObstacle(nodes[i]);});});
	if(same == obstaclePoints.end())
	  obstaclePoints.push_back({i});
	else
	  same->push_back(i);
  }
  return obstaclePoints;
}


// TODO addEdge under non-collision condition
void Graph::addEdge(int i1, int i2, const std::vector<Obstacle> &obstacles)
{
    Point p1 = nodes[i1];
    Point p2 = nodes[i2];
    double dist;

    if (p1.distance(p2) < p1.obs->rad) //
    {
        if(p1.obs->collidesWithArc(p1,p2)){
            return;
        }
        dist = p1.arcLength(p2);
    }else{
        if(p1.obs->collidesWithSegment(p1,p2)){
            return;
        }
        dist = p1.distance(p2);

    }
//    adj[i1].push_back(i2, dist);
//    adj[i2].pop_back(i1,dist);

//    // add a node and return its index
//    int addNode(const Point &p){
//      nodes.push_back(p);
//      adj.emplace_back();
//      return (int)nodes.size() - 1;
//    }

//    // index means the node is here, otherwise add it
//    void addEdge(int i1, int i2, const std::vector<Obstacle> &obstacles);

//    void addEdge(int i1, const Point &p2, const std::vector<Obstacle> &obstacles)
//    {
//      addEdge(i1, addNode(p2), obstacles);
//    }
//    void addEdge(const Point &p1, const Point &p2, const std::vector<Obstacle> &obstacles)
//    {
//      // ensure p1 is added before p2
//      const auto i1{addNode(p1)};
//      const auto i2{addNode(p2)};
//      addEdge(i1, i2, obstacles);
//    }

}

// TODO constructor that builds the whole graph
Graph::Graph(const std::vector<Obstacle> &obstacles, const Point &start, const Point &goal)
{



}
