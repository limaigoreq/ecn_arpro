#include "display.h"

#include <opencv2/opencv.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

static std::string g_shipName = "Boat";
static std::string shipName() { return g_shipName; }
void setShipName(const std::string &name) { g_shipName = name; }

View fitView(const std::vector<Obstacle> &obstacles, const Graph &graph) {
    double min_x = 1e9, max_x = -1e9;
    double min_y = 1e9, max_y = -1e9;
    for (const auto &o : obstacles) {
        min_x = std::min(min_x, o.x - o.rad);
        max_x = std::max(max_x, o.x + o.rad);
        min_y = std::min(min_y, o.y - o.rad);
        max_y = std::max(max_y, o.y + o.rad);
    }
    for (const auto &p : graph.nodes) {
        min_x = std::min(min_x, p.x);
        max_x = std::max(max_x, p.x);
        min_y = std::min(min_y, p.y);
        max_y = std::max(max_y, p.y);
    }
    if (min_x > max_x) {
        min_x = -5; max_x = 5;
        min_y = -5; max_y = 5;
    }
    double pad_x = std::max((max_x - min_x) * 0.08, 1.0);
    double pad_y = std::max((max_y - min_y) * 0.08, 1.0);
    min_x -= pad_x; max_x += pad_x;
    min_y -= pad_y; max_y += pad_y;

    View v;
    const int margin = 40;
    double span_x = std::max(max_x - min_x, 1.0);
    double span_y = std::max(max_y - min_y, 1.0);
    v.scale = std::min((v.width - 2 * margin) / span_x, (v.height - 2 * margin) / span_y);
    v.cx = (min_x + max_x) / 2.0;
    v.cy = (min_y + max_y) / 2.0;
    return v;
}

cv::Mat render(const std::vector<Obstacle> &obstacles,
               const Graph &graph,
               const std::vector<int> &path,
               const View &view,
               double clearance) {
    const int img_w = view.width;
    const int img_h = view.height;
    const double scale = view.scale;
    auto toCv = [&](double x, double y) { return view.toPixel(x, y); };

    auto drawArc = [&](cv::Mat &img, const Point &p1, const Point &p2, const cv::Scalar &color, int thickness) {
        if (!p1.obs) return;
        double da = p2.angle - p1.angle;
        while (da > M_PI) da -= 2 * M_PI;
        while (da <= -M_PI) da += 2 * M_PI;
        int steps = std::max(6, static_cast<int>(std::abs(da) * 35));
        std::vector<cv::Point> pts;
        pts.reserve(steps + 1);
        for (int s = 0; s <= steps; ++s) {
            double t = static_cast<double>(s) / steps;
            double ang = p1.angle + t * da;
            double px = p1.obs->x + p1.obs->rad * std::cos(ang);
            double py = p1.obs->y + p1.obs->rad * std::sin(ang);
            pts.push_back(toCv(px, py));
        }
        cv::polylines(img, pts, false, color, thickness, cv::LINE_AA);
    };

    const cv::Scalar sea(235, 215, 140), seaDeep(215, 175, 90), sand(170, 215, 240);
    const cv::Scalar webBlue(170, 70, 20), orangeColor(0, 130, 255);

    // 2. Sea with a few deterministic little waves
    cv::Mat img(img_h, img_w, CV_8UC3, sea);
    for (int gy = 30; gy < img_h; gy += 55)
        for (int gx = 30; gx < img_w; gx += 70) {
            int ox = (gx * 7 + gy * 13) % 31, oy = (gx * 11 + gy * 5) % 23;
            cv::Point c(gx + ox, gy + oy);
            cv::ellipse(img, c, {9, 5}, 0, 20, 160, cv::Scalar(250, 235, 190), 2, cv::LINE_AA);
            cv::ellipse(img, c + cv::Point(14, 3), {9, 5}, 0, 20, 160, cv::Scalar(250, 235, 190), 2, cv::LINE_AA);
        }

    // A sailing ship centered on b; sc = 1 is about 60 px long.
    auto drawShip = [&](cv::Point b, double sc, const cv::Scalar &wood, const cv::Scalar &canvas, bool enemy) {
        const cv::Scalar woodDark = wood * 0.5, black(25, 25, 25);
        auto P = [&](double dx, double dy) { return b + cv::Point((int)std::lround(dx * sc), (int)std::lround(dy * sc)); };
        int th = std::max(1, (int)std::lround(2 * sc));
        std::vector<cv::Point> hull{P(-26, -6), P(28, -6), P(20, 8), P(8, 12), P(-14, 12), P(-24, 6)};
        cv::fillConvexPoly(img, hull, wood, cv::LINE_AA);
        cv::polylines(img, hull, true, woodDark, 1, cv::LINE_AA);
        cv::line(img, P(-23, 0), P(25, 0), woodDark, 1, cv::LINE_AA);
        for (int p = -16; p <= 16; p += 8) cv::circle(img, P(p, 4), std::max(1, (int)std::lround(sc)), black, -1);
        cv::line(img, P(28, -6), P(40, -14), woodDark, th, cv::LINE_AA);
        cv::line(img, P(-26, -6), P(-26, -14), woodDark, th, cv::LINE_AA);
        cv::line(img, P(-26, -14), P(-14, -14), woodDark, th, cv::LINE_AA);
        for (int m : {-10, 8}) {
            int top = m == 8 ? 42 : 34;
            cv::line(img, P(m, -6), P(m, -top), woodDark, th, cv::LINE_AA);
            std::vector<cv::Point> sail{P(m - 10, -top + 4), P(m + 10, -top + 4), P(m + 8, -12), P(m - 8, -12)};
            cv::fillConvexPoly(img, sail, canvas, cv::LINE_AA);
            cv::polylines(img, sail, true, cv::Scalar(120, 140, 160), 1, cv::LINE_AA);
        }
        cv::Point fl = P(8, -46);  // Jolly Roger (the other boats fly a red flag)
        cv::Rect flag(fl.x, fl.y, std::max(4, (int)std::lround(12 * sc)), std::max(3, (int)std::lround(8 * sc)));
        cv::rectangle(img, flag, enemy ? cv::Scalar(40, 40, 210) : black, -1);
        if (!enemy) cv::circle(img, fl + cv::Point(flag.width / 2, flag.height / 3), std::max(1, (int)std::lround(2 * sc)), cv::Scalar(255, 255, 255), -1);
    };

    // 3. Obstacles: the kind (rock, island, monster, maelstrom) and its details
    // are derived from the obstacle index, so they stay stable while moving it.
    // The kind depends on the size, like on old maps: other boats are the
    // smallest, then sea monsters, maelstroms, volcano islands, and the biggest
    // are tree-and-beach islands.
    enum Kind { BOAT, MONSTER, MAELSTROM, VOLCANO, ISLAND };
    auto hashOf = [](size_t i) { return (unsigned)((i + 1) * 2654435761u) >> 8; };
    auto kindOf = [&](size_t i) {
        double r = obstacles[i].rad;
        return r < 0.9 ? BOAT : r < 1.3 ? MONSTER : r < 1.8 ? MAELSTROM : r < 2.4 ? VOLCANO : ISLAND;
    };
    const int safe = (int)std::round(clearance * scale);  // boat clearance ring

    // shallow water around solid obstacles
    for (size_t i = 0; i < obstacles.size(); i++) {
        Kind k = kindOf(i);
        if (k != VOLCANO && k != ISLAND) continue;
        int r = (int)std::round(obstacles[i].rad * scale);
        cv::circle(img, toCv(obstacles[i].x, obstacles[i].y), r + safe + 6, cv::Scalar(245, 232, 175), -1, cv::LINE_AA);
    }

    // sea-level hazards: maelstroms and monsters
    for (size_t i = 0; i < obstacles.size(); i++) {
        Kind k = kindOf(i);
        cv::Point c = toCv(obstacles[i].x, obstacles[i].y);
        int r = (int)std::round(obstacles[i].rad * scale);
        unsigned h = hashOf(i);
        if (k == BOAT) {
            cv::circle(img, c, r, cv::Scalar(225, 195, 120), -1, cv::LINE_AA);  // churned water
            drawShip(c + cv::Point(0, r / 6), std::max(0.15, r / 34.0), cv::Scalar(30, 30, 30), cv::Scalar(75, 75, 85), true);
        } else if (k == MAELSTROM) {
            cv::circle(img, c, r, cv::Scalar(120, 70, 20), -1, cv::LINE_AA);
            cv::circle(img, c, r, cv::Scalar(235, 200, 140), 2, cv::LINE_AA);
            for (int arm = 0; arm < 3; arm++) {
                std::vector<cv::Point> pts;
                for (double t = 0; t <= 1.0; t += 0.02) {
                    double ang = 2 * M_PI * arm / 3 + t * 4.5 + (h % 7);
                    double rr = r * (1 - 0.92 * t);
                    pts.push_back(c + cv::Point((int)(rr * std::cos(ang)), (int)(rr * std::sin(ang))));
                }
                cv::polylines(img, pts, false, cv::Scalar(255, 235, 200), std::max(2, r / 14), cv::LINE_AA);
            }
            cv::circle(img, c, std::max(r / 8, 2), cv::Scalar(60, 30, 5), -1, cv::LINE_AA);
} else if (k == MONSTER) {
            // old-map sea monster: dark scarred whale with spikes, red eye, gaping toothy jaws, steam spout
            const cv::Scalar skin(65, 50, 40), skinLight(100, 85, 65), dark(25, 20, 15), mouth(30, 20, 130), tooth(235, 245, 250);
            const cv::Scalar spray(245, 245, 245), sprayEdge(150, 130, 110);
            double dir = (h % 2 ? 0.0 : M_PI) + ((h >> 4) % 5 - 2) * 0.12;  // swims to the right or to the left
            double cd = std::cos(dir), sd = std::sin(dir), deg = dir * 180 / M_PI;
            auto F = [&](double u, double v) {  // u along the monster (head = +1), v across; in units of r
                return c + cv::Point((int)std::lround(r * (u * cd - v * sd)), (int)std::lround(r * (u * sd + v * cd)));
            };
            auto R = [&](double x) { return std::max(1, (int)std::lround(r * x)); };
            auto poly = [&](std::vector<cv::Point> p, const cv::Scalar &fill) {
                cv::fillConvexPoly(img, p, fill, cv::LINE_AA);
                cv::polylines(img, p, true, dark, 1, cv::LINE_AA);
            };
            // tail with two jagged flukes
            cv::ellipse(img, F(-0.62, 0), {R(0.35), R(0.16)}, deg, 0, 360, skin, -1, cv::LINE_AA);
            poly({F(-0.75, 0), F(-1.0, 0.55), F(-0.93, 0.2), F(-0.88, 0.05), F(-0.93, -0.2), F(-1.0, -0.55)}, skin);
            // spiky dorsal ridge (back is v < 0)
            for (int t = 0; t < 6; t++) {
                double u = -0.45 + 0.2 * t;
                poly({F(u - 0.07, -0.37), F(u + 0.03, -0.62 + 0.03 * t), F(u + 0.09, -0.37)}, dark);
            }
            // body and paler throat
            cv::ellipse(img, F(0.1, 0), {R(0.68), R(0.4)}, deg, 0, 360, skin, -1, cv::LINE_AA);
            cv::ellipse(img, F(0.25, 0.2), {R(0.5), R(0.14)}, deg, 0, 360, skinLight, -1, cv::LINE_AA);
            cv::ellipse(img, F(0.1, 0), {R(0.68), R(0.4)}, deg, 0, 360, dark, 1, cv::LINE_AA);
            // old scars
            for (int t = 0; t < 3; t++)
                cv::line(img, F(-0.2 + 0.2 * t, -0.28), F(-0.1 + 0.2 * t, -0.05), skinLight, 1, cv::LINE_AA);
            // sharp side fin
            poly({F(0.2, 0.35), F(-0.05, 0.85), F(-0.12, 0.3)}, skin);
            // gaping mouth with jagged teeth along the upper and lower jaw
            poly({F(0.3, 0.12), F(0.86, -0.02), F(0.74, 0.42)}, mouth);
            for (int t = 0; t < 5; t++) {
                double a = 0.38 + 0.1 * t;
                poly({F(a, 0.12 - 0.14 * (a - 0.3) / 0.56 + 0.0), F(a + 0.05, 0.12 - 0.14 * (a - 0.3) / 0.56 + 0.1), F(a + 0.1, 0.12 - 0.14 * (a + 0.1 - 0.3) / 0.56)}, tooth);
                double lv = 0.12 + 0.3 * (a - 0.3) / 0.44;
                poly({F(a, lv), F(a + 0.04, lv - 0.1), F(a + 0.09, lv + 0.02)}, tooth);
            }
            // glowing red eye under an angry brow
            cv::circle(img, F(0.5, -0.1), R(0.1), cv::Scalar(60, 220, 255), -1, cv::LINE_AA);
            cv::circle(img, F(0.52, -0.1), R(0.065), cv::Scalar(20, 20, 230), -1, cv::LINE_AA);
            cv::circle(img, F(0.54, -0.1), std::max(1, R(0.025)), dark, -1, cv::LINE_AA);
            cv::line(img, F(0.36, -0.27), F(0.64, -0.12), dark, std::max(2, R(0.05)), cv::LINE_AA);
            // steam spout from the blowhole
            cv::Point bh = F(0.1, -0.38);
            for (int sgn : {-1, 1}) {
                std::vector<cv::Point> jet;
                for (double t = 0; t <= 1.0; t += 0.1)
                    jet.push_back(bh + cv::Point((int)std::lround(sgn * r * 0.35 * t), (int)std::lround(-r * (0.7 * t - 0.5 * t * t) * 1.3)));
                cv::polylines(img, jet, false, sprayEdge, std::max(2, R(0.05)) + 2, cv::LINE_AA);
                cv::polylines(img, jet, false, spray, std::max(2, R(0.05)), cv::LINE_AA);
                cv::circle(img, jet.back(), std::max(2, R(0.05)) + 1, sprayEdge, -1, cv::LINE_AA);
                cv::circle(img, jet.back(), std::max(2, R(0.05)), spray, -1, cv::LINE_AA);
            }
            cv::line(img, bh, bh + cv::Point(0, -R(0.55)), sprayEdge, std::max(2, R(0.06)) + 2, cv::LINE_AA);
            cv::line(img, bh, bh + cv::Point(0, -R(0.55)), spray, std::max(2, R(0.06)), cv::LINE_AA);
        }
    }

    // clearance rings above the water
    if (safe > 0)
        for (const auto &o : obstacles)
            cv::circle(img, toCv(o.x, o.y), (int)std::round(o.rad * scale) + safe, cv::Scalar(60, 60, 200), 1, cv::LINE_AA);

    // rocks and islands stand above the sea: draw them over neighbours' water
    for (size_t i = 0; i < obstacles.size(); i++) {
        Kind k = kindOf(i);
        if (k != VOLCANO && k != ISLAND) continue;
        cv::Point c = toCv(obstacles[i].x, obstacles[i].y);
        int r = (int)std::round(obstacles[i].rad * scale);
        unsigned h = hashOf(i);
        cv::circle(img, c, r + 4, sand, -1, cv::LINE_AA);
        if (k == VOLCANO) {
            cv::circle(img, c, std::max(r - 4, 1), cv::Scalar(80, 95, 110), -1, cv::LINE_AA);  // dark ash ground
            cv::circle(img, c, std::max(r * 2 / 3, 1), cv::Scalar(60, 75, 95), -1, cv::LINE_AA);
            int cr = std::max(r / 3, 3);
            cv::circle(img, c, cr + 3, cv::Scalar(45, 55, 75), -1, cv::LINE_AA);  // crater rim
            cv::circle(img, c, cr, cv::Scalar(30, 90, 235), -1, cv::LINE_AA);       // lava
            cv::circle(img, c, std::max(cr / 2, 1), cv::Scalar(60, 200, 255), -1, cv::LINE_AA);
            for (int t = 0; t < 4; t++) {  // lava streams
                double ang = t * M_PI / 2 + (h % 10) * 0.3;
                cv::line(img, c + cv::Point((int)(cr * std::cos(ang)), (int)(cr * std::sin(ang))),
                         c + cv::Point((int)(r * 0.8 * std::cos(ang)), (int)(r * 0.8 * std::sin(ang))), cv::Scalar(30, 100, 240),
                         std::max(2, r / 25), cv::LINE_AA);
            }
            for (int t = 0; t < 3; t++)  // smoke
                cv::circle(img, c + cv::Point(t * cr / 3, -cr - t * cr / 2), std::max(cr / 2 + t * 2, 2), cv::Scalar(200, 200, 200), -1, cv::LINE_AA);
        } else {
            cv::circle(img, c, std::max(r - 4, 1), cv::Scalar(70, 170, 90), -1, cv::LINE_AA);
            cv::circle(img, c + cv::Point(r / 6, r / 6), std::max(r / 2, 1), cv::Scalar(60, 150, 75), -1, cv::LINE_AA);
            int trees = 3 + (int)(r / 14);
            for (int t = 0; t < trees; t++) {  // palm trees / bushes at pseudo-random spots
                double ang = ((h >> 3) % 100) / 16.0 + t * 2.4;
                double rr = r * 0.62 * std::sqrt(((t * 37 + h) % 100) / 100.0 + 0.05);
                cv::Point p = c + cv::Point((int)(rr * std::cos(ang)), (int)(rr * std::sin(ang)));
                int s = std::max(r / 9, 3);
                if (t % 3 == 0) {  // palm: trunk and fronds
                    cv::line(img, p, p + cv::Point(0, -s), cv::Scalar(40, 80, 120), 2, cv::LINE_AA);
                    for (int f = 0; f < 5; f++) {
                        double fa = f * 2 * M_PI / 5 + 0.3;
                        cv::line(img, p + cv::Point(0, -s), p + cv::Point(0, -s) + cv::Point((int)(s * 1.3 * std::cos(fa)), (int)(s * 0.8 * std::sin(fa))),
                                 cv::Scalar(40, 120, 40), 2, cv::LINE_AA);
                    }
                } else {
                    cv::circle(img, p, s, cv::Scalar(40, 120, 45), -1, cv::LINE_AA);
                    cv::circle(img, p - cv::Point(s / 3, s / 3), std::max(s / 2, 1), cv::Scalar(80, 180, 90), -1, cv::LINE_AA);
                }
            }
        }
    }

    // 3b. Graph not built yet (graph not built): show the raw tangents (bitangents, tangentsFrom) in
    // green, with their tangent points, so that partial work is visible.
    size_t nEdges = 0;
    for (const auto &a : graph.adj) nEdges += a.size();
    const bool rawTangents = nEdges == 0;
    const cv::Scalar tanGreen(60, 150, 40);
    if (rawTangents) {
        std::vector<Obstacle> inflated = obstacles;
        for (auto &o : inflated) o.rad += clearance;
        auto seg = [&](const Point &a, const Point &b) {
            cv::line(img, toCv(a.x, a.y), toCv(b.x, b.y), tanGreen, 1, cv::LINE_AA);
            for (const Point *p : {&a, &b}) cv::circle(img, toCv(p->x, p->y), 2, cv::Scalar(255, 255, 255), -1, cv::LINE_AA);
        };
        for (size_t i = 0; i < inflated.size(); i++)
            for (size_t j = i + 1; j < inflated.size(); j++)
                for (auto &[p, q] : inflated[i].bitangents(inflated[j])) seg(p, q);
        for (int n = 0; n < 2 && n < (int)graph.nodes.size(); n++)
            for (const auto &o : inflated)
                for (const Point &q : o.tangentsFrom(graph.nodes[n])) seg(graph.nodes[n], q);
    }

    // 4. Sea lanes (the bitangent graph, in blue) and their nodes (buoys)
    for (size_t i = 0; i < graph.nodes.size(); ++i) {
        for (const auto &[to,_] : graph.adj[i]) {
            if (to < static_cast<int>(i)) continue;
            const Point &p1 = graph.nodes[i];
            const Point &p2 = graph.nodes[to];
            if (p1.onSameObstacle(p2))
                drawArc(img, p1, p2, webBlue, 1);
            else
                cv::line(img, toCv(p1.x, p1.y), toCv(p2.x, p2.y), webBlue, 1, cv::LINE_AA);
        }
    }
    for (size_t i = 2; i < graph.nodes.size(); ++i) {
        cv::Point c = toCv(graph.nodes[i].x, graph.nodes[i].y);
        cv::circle(img, c, 2, cv::Scalar(255, 255, 255), -1, cv::LINE_AA);
    }

    // 5. Optimal route in ORANGE, on top of the lanes
    if (path.size() >= 2) {
        for (size_t i = 0; i + 1 < path.size(); ++i) {
            int u = path[i];
            int v = path[i + 1];
            if (u < 0 || u >= static_cast<int>(graph.nodes.size()) ||
                v < 0 || v >= static_cast<int>(graph.nodes.size())) continue;

            const Point &p1 = graph.nodes[u];
            const Point &p2 = graph.nodes[v];
            if (p1.onSameObstacle(p2)) {
                drawArc(img, p1, p2, orangeColor, 4);
            } else {
                cv::line(img, toCv(p1.x, p1.y), toCv(p2.x, p2.y), orangeColor, 4, cv::LINE_AA);
            }
        }
    }

    // 6. Boat at the start, treasure flag at the goal
    if (graph.nodes.size() >= 2) {
        cv::Point b = toCv(graph.nodes[0].x, graph.nodes[0].y);
        drawShip(b, 1.0, cv::Scalar(30, 60, 110), cv::Scalar(215, 235, 245), false);
        cv::Size ts = cv::getTextSize(shipName(), cv::FONT_HERSHEY_SIMPLEX, 0.55, 2, nullptr);
        cv::putText(img, shipName(), {b.x - ts.width / 2, b.y + 30}, cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(20, 60, 110), 2,
                    cv::LINE_AA);

        cv::Point g = toCv(graph.nodes[1].x, graph.nodes[1].y);
        // tiny treasure island: shallows, sand, grass, palm tree, chest marked with an X, flag
        cv::circle(img, g, 30, cv::Scalar(245, 232, 175), -1, cv::LINE_AA);
        cv::circle(img, g, 26, sand, -1, cv::LINE_AA);
        cv::circle(img, g, 21, cv::Scalar(70, 170, 90), -1, cv::LINE_AA);
        cv::circle(img, g + cv::Point(3, 4), 14, cv::Scalar(60, 150, 75), -1, cv::LINE_AA);
        cv::Point palm = g + cv::Point(-10, -6);
        cv::line(img, palm, palm + cv::Point(0, -11), cv::Scalar(40, 80, 120), 2, cv::LINE_AA);
        for (int f = 0; f < 5; f++) {
            double fa = f * 2 * M_PI / 5 + 0.3;
            cv::line(img, palm + cv::Point(0, -11), palm + cv::Point((int)(9 * std::cos(fa)), -11 + (int)(5 * std::sin(fa))),
                     cv::Scalar(40, 120, 40), 2, cv::LINE_AA);
        }
        cv::rectangle(img, cv::Rect(g.x - 6, g.y - 4, 12, 8), cv::Scalar(40, 90, 150), -1);  // chest
        cv::rectangle(img, cv::Rect(g.x - 6, g.y - 4, 12, 8), cv::Scalar(20, 50, 90), 1);
        cv::line(img, {g.x - 6, g.y - 1}, {g.x + 6, g.y - 1}, cv::Scalar(40, 200, 255), 1, cv::LINE_AA);
        cv::line(img, {g.x - 3, g.y - 8}, {g.x + 3, g.y - 15}, cv::Scalar(40, 40, 220), 2, cv::LINE_AA);  // X marks the spot
        cv::line(img, {g.x + 3, g.y - 8}, {g.x - 3, g.y - 15}, cv::Scalar(40, 40, 220), 2, cv::LINE_AA);
        cv::putText(img, "Treasure", {g.x - 28, g.y + 50}, cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(20, 60, 110), 2,
                    cv::LINE_AA);
    }

    // 7. Legend
    int lx = 20, ly = 25;
    cv::rectangle(img, cv::Rect(lx - 8, ly - 18, 250, 50 + (clearance > 0 ? 25 : 0) + (rawTangents ? 25 : 0) + 3), cv::Scalar(255, 250, 235), -1);
    cv::rectangle(img, cv::Rect(lx - 8, ly - 18, 250, 50 + (clearance > 0 ? 25 : 0) + (rawTangents ? 25 : 0) + 3), cv::Scalar(150, 120, 60), 1);
    const cv::Scalar ink(70, 50, 20);
    cv::line(img, {lx, ly}, {lx + 25, ly}, webBlue, 2, cv::LINE_AA);
    cv::putText(img, "Sea lanes (bitangent graph)", {lx + 35, ly + 4}, cv::FONT_HERSHEY_SIMPLEX, 0.45, ink, 1,
                cv::LINE_AA);
    cv::line(img, {lx, ly + 25}, {lx + 25, ly + 25}, orangeColor, 3, cv::LINE_AA);
    cv::putText(img, "Shortest path (A*)", {lx + 35, ly + 29}, cv::FONT_HERSHEY_SIMPLEX, 0.45, ink, 1, cv::LINE_AA);
    int row = 50;
    if (clearance > 0) {
        cv::circle(img, {lx + 12, ly + row}, 9, cv::Scalar(60, 60, 200), 1, cv::LINE_AA);
        cv::putText(img, "Ship clearance", {lx + 35, ly + row + 4}, cv::FONT_HERSHEY_SIMPLEX, 0.45, ink, 1, cv::LINE_AA);
        row += 25;
    }
    if (rawTangents) {
        cv::line(img, {lx, ly + row}, {lx + 25, ly + row}, tanGreen, 2, cv::LINE_AA);
        cv::putText(img, "Tangents (graph not built)", {lx + 35, ly + row + 4}, cv::FONT_HERSHEY_SIMPLEX, 0.45, ink, 1, cv::LINE_AA);
        //row += 25;
    }

    return img;
}

void display(const std::vector<Obstacle> &obstacles,
             const Graph &graph,
             const std::vector<int> &path,
             int delay,
             const std::string &title,
             double clearance) {
    if (graph.nodes.empty() && obstacles.empty()) return;
    cv::Mat img = render(obstacles, graph, path, fitView(obstacles, graph), clearance);
    cv::imwrite("bitangents.png", img);

    // 10. Window display if requested
    if (delay >= 0) {
        const char *disp = std::getenv("DISPLAY");
        const char *wld = std::getenv("WAYLAND_DISPLAY");
        if (disp || wld) {
        //  setenv("QT_LOGGING_RULES", "*.debug=false;qt.*=false", 1);  // hide OpenCV warning about missing qt.conf
            cv::namedWindow(title, cv::WINDOW_AUTOSIZE);
            cv::imshow(title, img);
            if (delay == 0) {
                std::printf("Showing '%s'. Press any key on the OpenCV window to close it...\n", title.c_str());
            }
            cv::waitKey(delay);
        }
    }
}

void Graph::display(const std::vector<Obstacle> &obstacles, const std::vector<int> &path, int delay,
                    double clearance) const {
    ::display(obstacles, *this, path, delay, "Bitangent Graph & A*", clearance);
}
