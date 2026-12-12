// Provided code: do not modify.
#pragma once

#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "obstacle.h"
#include "point.h"

// A scene, loaded from a (small subset of) YAML file:
//   clearance: 0.5
//   start: [-8, 0]
//   goal: [14, 0]
//   obstacles:
//     - {x: 0, y: 0, r: 2}
struct Scene {
    double clearance = 0;
    Point start, goal;
    std::vector<Obstacle> obstacles;
};

namespace scene_detail {

inline std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

inline double number(const std::string &s) {
    char *end;
    double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) throw std::runtime_error("scene: number expected, got '" + s + "'");
    return v;
}

inline std::vector<std::string> items(const std::string &s) {  // content of [..] or {..} split on ','
    size_t a = s.find_first_of("[{"), b = s.find_last_of("]}");
    if (a == std::string::npos || b == std::string::npos || b < a) throw std::runtime_error("scene: bad list '" + s + "'");
    std::vector<std::string> res;
    std::string cur;
    for (char c : s.substr(a + 1, b - a - 1)) {
        if (c == ',') res.push_back(trim(cur)), cur.clear();
        else cur += c;
    }
    if (!trim(cur).empty()) res.push_back(trim(cur));
    return res;
}

inline double field(const std::string &s, const std::string &key) {
    for (const std::string &it : items(s))
        if (it.compare(0, key.size() + 1, key + ":") == 0) return number(it.substr(key.size() + 1));
    throw std::runtime_error("scene: missing '" + key + "' in '" + s + "'");
}

inline Point point(const std::string &s) {
    auto v = items(s);
    if (v.size() != 2) throw std::runtime_error("scene: point expected, got '" + s + "'");
    return Point(number(v[0]), number(v[1]));
}

}  // namespace scene_detail

inline Scene loadScene(const std::string &filename) {
    using namespace scene_detail;
    std::ifstream in(filename);
#ifdef SCENES_DIR
    // not found as given (e.g. run from build/): look in the scenes folder
    if (!in) in.open(std::string(SCENES_DIR) + "/" + filename);
    if (!in) in.open(std::string(SCENES_DIR) + "/" + filename.substr(filename.find_last_of('/') + 1));
#endif
    if (!in) throw std::runtime_error("cannot open scene file " + filename);
    Scene sc;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line.substr(0, line.find('#')));
        if (line.empty()) continue;
        if (line.rfind("clearance:", 0) == 0) sc.clearance = number(line.substr(10));
        else if (line.rfind("start:", 0) == 0) sc.start = point(line.substr(6));
        else if (line.rfind("goal:", 0) == 0) sc.goal = point(line.substr(5));
        else if (line.rfind("obstacles:", 0) == 0) continue;  // "[]" or the list below
        else if (line.rfind("-", 0) == 0) {
            std::string o = line.substr(1);
            sc.obstacles.emplace_back(field(o, "x"), field(o, "y"), field(o, "r"));
        } else throw std::runtime_error("scene: cannot parse line '" + line + "'");
    }
    return sc;
}
