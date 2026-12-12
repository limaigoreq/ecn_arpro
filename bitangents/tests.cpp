// Provided tests: prints OK / FAIL for each question.
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>

#include "display.h"
#include "graph.h"
#include "solve.h"

static int failures = 0;
static void check(const std::string &name, bool ok) {
  std::cout << "[" << (ok ? "OK" : "FAIL") << "] " << name << '\n';
    if (!ok) failures++;
}
static bool near(double a, double b, double tol = 1e-4) { return std::abs(a - b) < tol; }

int main(int argc, char **argv) {

    bool show_gui = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--no-display" || std::string(argv[i]) == "-n")
            show_gui = false;
    }
    // arcLength
    Obstacle c0(0, 0, 1);
    check("Point::arcLength: arcLength (short way around)",
          near(Point(c0, 0.1).arcLength(Point(c0, 2 * M_PI - 0.1)), 0.2) &&
              near(Point(c0, 0).arcLength(Point(c0, M_PI / 2)), M_PI / 2));

    // collidesWithSegment
    check("collidesWithSegment: segment crossing", c0.collidesWithSegment({-2, 0}, {2, 0}));
    check("collidesWithSegment: segment passing by", !c0.collidesWithSegment({-2, 2}, {2, 2}));
    check("collidesWithSegment: tangent segment is free", !c0.collidesWithSegment({-2, 1}, {2, 1}));
    check("collidesWithSegment: segment ending before circle", !c0.collidesWithSegment({-5, 0}, {-2, 0}));
    check("collidesWithSegment: segment ending inside", c0.collidesWithSegment({-5, 0}, {0., 0}));

    // collidesWithArc
    {
        Obstacle b(1.5, 0, 1);  // overlaps c0
        check("collidesWithArc: arc through another obstacle", c0.collidesWithArc(Point(b, 3 * M_PI / 4), Point(b, 5 * M_PI / 4)));
        check("collidesWithArc: arc far from the obstacle", !c0.collidesWithArc(Point(b, M_PI / 4), Point(b, -M_PI / 4)));
        Obstacle far(5, 0, 1);
        check("collidesWithArc: arc of a disjoint obstacle", !c0.collidesWithArc(Point(far, 0), Point(far, 2)));
    }

    // bitangents
    {
        Obstacle o1(0, 0, 1), o2(5, 0, 2), o3(1.5, 0, 1), o4(10, 0, 1);
        auto bt = o1.bitangents(o2);
        bool ok = bt.size() == 4;
        for (auto &[p, q] : bt) {
            // tangency: radius perpendicular to the segment
            double sx = q.x - p.x, sy = q.y - p.y;
            ok = ok && p.obs == o1 && q.obs == o2 && near((p.x - o1.x) * sx + (p.y - o1.y) * sy, 0) &&
                 near((q.x - o2.x) * sx + (q.y - o2.y) * sy, 0);
        }
        check("bitangents: four tangents between disjoint circles", ok);
        check("bitangents: two tangents for overlapping circles", o1.bitangents(o3).size() == 2);
        check("bitangents: none for nested circles", Obstacle(0, 0, 5).bitangents(Obstacle(1, 0, 1)).empty());
        auto bt4 = o1.bitangents(o4);
        check("bitangents: external length", bt4.size() == 4 && near(bt4[0].first.distance(bt4[0].second), 10));
    }

    // tangentsFrom
    {
        auto t = c0.tangentsFrom({2, 0});
        bool ok = t.size() == 2;
        for (auto &p : ok ? t : decltype(t){})
            ok = ok && p.obs == c0 && near(p.x, 0.5) && near(std::abs(p.y), std::sqrt(0.75));
        check("tangentsFrom: tangent points", ok);
        check("tangentsFrom: inside point", c0.tangentsFrom({0.5, 0}).empty());
    }

    // Clearance: boat of radius 0.5 around a rock of radius 1 = rock of radius 1.5
    {
        std::vector<Obstacle> rocks{{0, 0, 1}}, obs = inflate(rocks, 0.5);
        Graph g(obs, Point(-3, 0), Point(3, 0));
        double dist;
        auto path = solve(g, dist);
        double expect = 2 * std::sqrt(9 - 2.25) + 1.5 * (M_PI - 2 * std::acos(1.5 / 3));
        check("Graph: with boat clearance (inflated obstacles)", path.size() == 4 && near(dist, expect));
    }

    // Graph: one big obstacle between start and goal
    {
        std::vector<Obstacle> obs{{0, 0, 1}};
        Graph g(obs, Point(-3, 0), Point(3, 0));
        double dist;
        auto path = solve(g, dist);
        double expect = 2 * std::sqrt(8.0) + (M_PI - 2 * std::acos(1.0 / 3));
        check("Graph: node count (start, goal, 4 tangent points)", g.nodes.size() == 6);
        check("Graph: around one obstacle", path.size() == 4 && path.front() == 0 && path.back() == 1 && near(dist, expect));
    }
    {
        std::vector<Obstacle> obs{{0, 0, 1}};
        Graph g(obs, Point(-3, 3), Point(3, 3));
        double dist;
        auto path = solve(g, dist);
        check("Graph: direct line", path == std::vector<int>{0, 1} && near(dist, 6));
    }
    {
        // goal enclosed: no way in
        std::vector<Obstacle> obs{{0, 0, 5}, {0, 0, 1}};
        Graph g(obs, Point(-8, 0), Point(0., 0));
        double dist;
        check("Graph: unreachable goal", solve(g, dist).empty());
    }
    {
        // overlapping rocks form a wall (closed passage): go around, never through
        std::vector<Obstacle> obs{{0, -3, 2}, {0, 0, 2}, {0, 3, 2}};
        Graph g(obs, Point(-6, 0), Point(6, 0));
        double dist;
        auto path = solve(g, dist);
        bool outside = !path.empty();
        for (int id : path)
            for (auto &o : obs)
                if (g.nodes[id].distance(Point(o.x, o.y)) < o.rad - 1e-6) outside = false;
        check("Graph: overlapping obstacles (closed passage)", outside && dist > 12);
    }
    {
        // corridor of circles
        const double clearance = 0.5;
        std::vector<Obstacle> rocks{{0, 0, 2}, {5, 3, 2}, {5, -3, 2}, {10, 0, 2}, {-4, 6, 1}};
        std::vector<Obstacle> obs = inflate(rocks, clearance);
        Graph g(obs, Point(-8, 0), Point(14, 0));
        double dist;
        auto path = solve(g, dist);
        bool cont = !path.empty();
        for (size_t i = 0; i + 1 < path.size(); i++) {
            bool linked = false;
            for (auto &e : g.adj[path[i]]) linked |= e.to == path[i + 1];
            cont &= linked;
        }
        check("Graph: several obstacles: valid path", cont && path.front() == 0 && path.back() == 1);
        std::printf("    distance = %.4f, nodes = %zu\n", dist, g.nodes.size());

        std::cout << std::endl;

        // shown even if the graph or path is not built yet
        g.display(rocks, path, show_gui ? 0 : -1, clearance);
    }
    std::printf("%s\n", failures ? "Some tests FAIL" : "All tests passed");
    return failures != 0;
}
