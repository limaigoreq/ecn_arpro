// Provided code: do not modify.
// Interactive demo (see interactive.h).
//  - left-drag a boat / treasure, or an obstacle, to move it
//  - right-drag: always moves the goal
//  - middle-button drag on an obstacle: up = bigger, down = smaller
//  - q / Esc: quit
// The graph and the A* path are recomputed after every change. A change that
// would bring rocks closer than the boat clearance allows, or put the boat
// too close to a rock, is refused.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "display.h"
#include "interactive.h"
#include "scene.h"
#include "solve.h"

constexpr double MIN_RADIUS = 0.3, MAX_RADIUS = 6;
double CLEARANCE = 0.5;  // ship radius (from the scene): planning is done on rocks inflated by it

struct State {
    std::vector<Obstacle> obstacles;
    Point start{-8, 0}, goal{14, 0};
    View view;
    enum { NONE, START, GOAL, OBSTACLE } dragging = NONE;
    int dragged = -1;           // obstacle index
    double offx = 0, offy = 0;  // grab offset inside the dragged obstacle
    bool resizing = false;      // middle button held on obstacle `dragged`
    int resizeV0 = 0;
    double resizeR0 = 0;
    bool dirty = true;
};

static double dist(double ax, double ay, double bx, double by) { return std::hypot(ax - bx, ay - by); }

// true if rock i, as it is now, overlaps another rock or gets too close to
// start/goal (the boat must fit). Rocks may get closer to each other than the
// clearance (that closes the passage), but never touch.
static bool invalid(const State &s, size_t i) {
    const Obstacle &a = s.obstacles[i];
    for (size_t j = 0; j < s.obstacles.size(); j++)
        if (j != i && dist(a.x, a.y, s.obstacles[j].x, s.obstacles[j].y) < a.rad + s.obstacles[j].rad + 1e-3)
            return true;
    return dist(a.x, a.y, s.start.x, s.start.y) <= a.rad + CLEARANCE ||
           dist(a.x, a.y, s.goal.x, s.goal.y) <= a.rad + CLEARANCE;
}

static bool insideObstacle(const State &s, double x, double y) {
    for (const auto &o : s.obstacles)
        if (dist(x, y, o.x, o.y) <= o.rad + CLEARANCE) return true;
    return false;
}

static int obstacleAt(const State &s, double x, double y) {
    for (size_t i = 0; i < s.obstacles.size(); i++)
        if (dist(x, y, s.obstacles[i].x, s.obstacles[i].y) <= s.obstacles[i].rad) return (int)i;
    return -1;
}

static void onMouse(int event, int u, int v, int flags, void *data) {
    State &s = *static_cast<State *>(data);
    Point w = s.view.toWorld(u, v);

    if (event == cv::EVENT_MBUTTONDOWN) {
        s.dragged = obstacleAt(s, w.x, w.y);
        s.resizing = s.dragged >= 0;
        s.resizeV0 = v;
        if (s.resizing) s.resizeR0 = s.obstacles[s.dragged].rad;
        return;
    }
    if (event == cv::EVENT_MBUTTONUP) {
        s.resizing = false;
        return;
    }
    if (s.resizing) {
        if (event == cv::EVENT_MOUSEMOVE) {
            Obstacle &o = s.obstacles[s.dragged];
            double old = o.rad;
            // 100 pixels up = x e
            o.rad = std::clamp(s.resizeR0 * std::exp((s.resizeV0 - v) / 100.0), MIN_RADIUS, MAX_RADIUS);
            if (invalid(s, s.dragged)) o.rad = old;
            else s.dirty = true;
        }
        return;
    }

    if (event == cv::EVENT_LBUTTONDOWN || event == cv::EVENT_RBUTTONDOWN) {
        const double grab = 12 / s.view.scale;  // 12 pixels, in world units
        double ds = dist(w.x, w.y, s.start.x, s.start.y), dg = dist(w.x, w.y, s.goal.x, s.goal.y);
        int i = obstacleAt(s, w.x, w.y);
        if (event == cv::EVENT_RBUTTONDOWN) {
            s.dragging = State::GOAL;
        } else if (std::min(ds, dg) <= grab) {
            s.dragging = ds <= dg ? State::START : State::GOAL;
        } else if (i >= 0) {
            s.dragging = State::OBSTACLE;
            s.dragged = i;
            s.offx = s.obstacles[i].x - w.x;
            s.offy = s.obstacles[i].y - w.y;
        } else {
            s.dragging = ds <= dg ? State::START : State::GOAL;  // click in free space: nearest marker
        }
    } else if (event == cv::EVENT_LBUTTONUP || event == cv::EVENT_RBUTTONUP) {
        s.dragging = State::NONE;
        return;
    }

    if (s.dragging == State::NONE) return;
    if (event != cv::EVENT_MOUSEMOVE && event != cv::EVENT_LBUTTONDOWN && event != cv::EVENT_RBUTTONDOWN) return;

    if (s.dragging == State::OBSTACLE) {
        Obstacle &o = s.obstacles[s.dragged];
        double ox = o.x, oy = o.y;
        o.x = w.x + s.offx;
        o.y = w.y + s.offy;
        if (invalid(s, s.dragged)) o.x = ox, o.y = oy;  // keep the last valid position
        else s.dirty = true;
    } else {
        if (insideObstacle(s, w.x, w.y)) return;
        (s.dragging == State::START ? s.start : s.goal) = Point(w.x, w.y);
        s.dirty = true;
    }
}

int runInteractive(const std::string &shipName, const std::string &sceneFile, int argc, char **argv) {
    // optional command line: [scene.yaml] [--no-display]
    std::string file = sceneFile;
    bool show = true;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--no-display" || a == "-n") show = false;
        else file = a;
    }
    setShipName(shipName);
    State s;
    try {
        Scene sc = loadScene(file);
        s.obstacles = sc.obstacles;
        s.start = sc.start;
        s.goal = sc.goal;
        CLEARANCE = sc.clearance;
        double d = shortestDistance(sc);
        if (std::isinf(d)) std::cout << file << ": no path" << std::endl;
        else std::cout << file << ": shortest distance = " << d << std::endl;
    } catch (const std::exception &e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    if (!show) {
        std::vector<Obstacle> inflated = inflate(s.obstacles, CLEARANCE);
        Graph g(inflated, s.start, s.goal);
        double dist;
        g.display(s.obstacles, solve(g, dist), -1, CLEARANCE);  // writes bitangents.png
        return 0;
    }

    // fixed view so that moving things does not rescale the scene
    s.view = fitView(s.obstacles, Graph(s.obstacles, s.start, s.goal));
    s.view.scale *= 0.8;
    const std::string title = "Bitangents (drag: start/goal/obstacles, middle-drag: radius, q: quit)";
    cv::namedWindow(title, cv::WINDOW_AUTOSIZE | cv::WINDOW_GUI_NORMAL);
    cv::setMouseCallback(title, onMouse, &s);

    while (true) {
        if (s.dirty) {
            s.dirty = false;
            // the graph points into `inflated`: build it, use it, drop it before any change
            std::vector<Obstacle> inflated = inflate(s.obstacles, CLEARANCE);
            Graph g(inflated, s.start, s.goal);
            double dist;
            auto path = solve(g, dist);
            cv::Mat img = render(s.obstacles, g, path, s.view, CLEARANCE);
            char txt[96];
            if (path.empty())
                std::snprintf(txt, sizeof txt, "no path, nodes = %zu", g.nodes.size());
            else
                std::snprintf(txt, sizeof txt, "distance = %.3f, nodes = %zu", dist, g.nodes.size());
            cv::putText(img, txt, {20, s.view.height - 20}, cv::FONT_HERSHEY_SIMPLEX, 0.6, {70, 50, 20}, 1,
                        cv::LINE_AA);
            cv::imshow(title, img);
        }
        int k = cv::waitKey(15);
        if (k == 'q' || k == 27) break;
        if (cv::getWindowProperty(title, cv::WND_PROP_VISIBLE) < 1) break;
    }
    return 0;
}
