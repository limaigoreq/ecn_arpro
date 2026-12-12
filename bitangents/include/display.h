#pragma once

#include <opencv2/core.hpp>
#include <string>
#include <vector>

#include "graph.h"
#include "obstacle.h"

// Name displayed under the ship (default "Boat").
void setShipName(const std::string &name);

// Mapping between world coordinates (y up) and image pixels (y down).
struct View {
    int width = 1100, height = 750;
    double cx = 0, cy = 0;  // world point at the image center
    double scale = 1;       // pixels per world unit

    cv::Point toPixel(double x, double y) const {
        return {(int)std::lround(width / 2.0 + (x - cx) * scale), (int)std::lround(height / 2.0 - (y - cy) * scale)};
    }
    Point toWorld(int u, int v) const { return {cx + (u - width / 2.0) / scale, cy - (v - height / 2.0) / scale}; }
};

// View fitting all obstacles and graph nodes.
View fitView(const std::vector<Obstacle> &obstacles, const Graph &graph);

// Draw rocks, graph (blue) and path (orange) with the given view. obstacles are
// the real rocks; the graph was built on rocks inflated by clearance, which is
// drawn as a safety ring around each rock.
cv::Mat render(const std::vector<Obstacle> &obstacles, const Graph &graph, const std::vector<int> &path,
               const View &view, double clearance = 0);

// Render with a fitted view, save "bitangents.png" and show a window.
// delay == 0: wait for a key; delay > 0: wait delay ms; delay < 0: no window.
void display(const std::vector<Obstacle> &obstacles,
             const Graph &graph,
             const std::vector<int> &path = {},
             int delay = 0,
             const std::string &title = "Bitangent Graph & A*",
             double clearance = 0);
