#pragma once
#include <array>
#include <deque>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>

namespace vrs {
using namespace glm;
using Points = std::vector<vec3>;
enum Brush { Add, Cut, Smooth, Flatten, Grab, Pinch };
struct Ray {
    vec3 o{}, d{0, 0, -1};
};
struct Hit {
    bool valid = false;
    float t = 1e6f;
    vec3 p{}, n{};
};

class Sculpt {
    struct Neighbors {
        int n = 0;
        int ids[6];
    };
    std::vector<Neighbors> adj;
    Points temp, base;
    std::deque<Points> past, future;
    Hit start;
    bool changed = false;
    vec3 plane;
    void normals();
    void remember();
    void restore(std::deque<Points> &from, std::deque<Points> &to);

  public:
    Points p, n;
    std::vector<uvec3> faces;
    unsigned revision = 0;
    bool drawing = false;
    Sculpt();
    Hit pick(Ray ray) const;
    void begin(Hit hit, Ray ray);
    void stroke(Brush b, Hit h, Ray ray, float radius, float flow, bool mirror);
    void end() { drawing = false; }
    bool canUndo() const { return !past.empty(); }
    bool canRedo() const { return !future.empty(); }
    void undo() { restore(past, future); }
    void redo() { restore(future, past); }
    void reset();
    static const Points &examplePoints();
    void example();
    bool save(const std::string &path) const;
    bool load(const std::string &path);
    static bool writeObj(const std::string &path, const Points &p, const std::vector<uvec3> &faces);
    bool obj(const std::string &path) const { return writeObj(path, p, faces); }
};
} // namespace vrs
