#include "studio.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
using namespace vrs;
const Ray front{{0, 0, 4}, {0, 0, -1}};

void topology() {
    Sculpt m;
    assert(m.p.size() == 40962 && m.faces.size() == 81920);
    std::set<std::pair<unsigned, unsigned>> edges;
    for (auto f : m.faces) {
        for (int i = 0; i < 3; i++) {
            assert(f[i] < m.p.size());
            assert(edges.emplace(f[i], f[(i + 1) % 3]).second);
        }
        vec3 a = m.p[f.x], b = m.p[f.y], c = m.p[f.z];
        assert(dot(cross(b - a, c - a), a) > 0);
    }
    for (auto e : edges)
        assert(edges.count({e.second, e.first}));
    auto h = m.pick(front);
    assert(h.valid && std::abs(h.t - 3) < .001f && h.n.z > .99f);
    assert(!m.pick({{0, 3, 4}, {0, 0, -1}}).valid);
    std::cout << "PASS topology, normals, closed surface, ray cast\n";
}

void brushes() {
    Sculpt m;
    auto initial = m.p;
    for (auto b : {Add, Cut, Smooth, Flatten, Grab, Pinch}) {
        auto h = m.pick(front);
        m.begin(h, front);
        Ray r = front;
        r.o.x += .09f;
        for (int i = 0; i < 5; i++)
            m.stroke(b, h, r, .3f, .02f, false);
        m.end();
        auto after = m.p;
        assert(after != initial);
        for (size_t i = 0; i < m.p.size(); i++) {
            assert(std::isfinite(length(m.p[i])) && std::abs(length(m.n[i]) - 1) < .001);
            if (length(initial[i] - h.p) > .31f)
                assert(initial[i] == after[i]);
        }
        if (b == Add)
            assert(m.pick(front).p.z > 1);
        if (b == Cut)
            assert(m.pick(front).p.z < 1);
        m.undo();
        assert(m.p == initial && !m.canUndo());
        m.redo();
        assert(m.p == after);
        m.undo();
    }
    Ray r = front;
    r.o.x = .42f;
    auto h = m.pick(r);
    m.begin(h, r);
    m.stroke(Add, h, r, .25f, .05f, true);
    m.end();
    assert(!m.canRedo());
    float z = m.pick(r).p.z;
    r.o.x *= -1;
    assert(z > .91f && std::abs(z - m.pick(r).p.z) < .0005f);
    for (int i = 0; i < 40; i++)
        m.reset();
    int count = 0;
    while (m.canUndo()) {
        m.undo();
        count++;
    }
    assert(count == 32);
    std::cout << "PASS 6 brushes, mirror X, history cap and branch\n";
}

void files() {
    Sculpt m;
    auto hit = m.pick(front);
    m.begin(hit, front);
    m.stroke(Cut, hit, front, .22f, .1f, false);
    m.end();
    auto deformed = m.p;
    const char *path = "build/test.vrs";
    assert(m.save(path));
    m.reset();
    assert(m.load(path) && m.p == deformed);
    assert(!m.save("build/unavailable/invalid.vrs"));
    assert(!m.load("build/missing.vrs"));
    {
        std::ofstream(path, std::ios::binary) << "VRS1";
    }
    assert(!m.load(path) && m.p == deformed);
    assert(m.save(path));
    {
        std::fstream f(path, std::ios::in | std::ios::out | std::ios::binary);
        f.seekp(8);
        float nan = std::nanf("");
        f.write((char *)&nan, 4);
    }
    assert(!m.load(path) && m.p == deformed);
    assert(m.obj("build/test.obj"));
    std::ifstream obj("build/test.obj");
    std::string line;
    size_t vertices = 0, faces = 0;
    while (std::getline(obj, line)) {
        if (line[0] == 'v')
            vertices++;
        if (line[0] == 'f') {
            std::istringstream s(line.substr(1));
            unsigned a, b, c;
            assert(s >> a >> b >> c);
            assert(uvec3(a, b, c) == m.faces.at(faces) + 1u);
            faces++;
        }
    }
    assert(vertices == m.p.size() && faces == m.faces.size());
    std::cout << "PASS VRS round trip, corrupt input, OBJ vertices and all indices\n";
}

void interaction() {
    Studio s("build", true);
    Input in;
    float dt = 1.f / 72;
    in.tracked = true;
    in.ray.d = normalize(s.pos);
    s.tick(in, dt);
    assert(s.hit.valid);
    auto original = s.mesh.p;
    in.trigger = .8f;
    auto before = std::chrono::steady_clock::now();
    for (int i = 0; i < 72; ++i)
        s.tick(in, dt);
    std::cout << "Desktop CPU tick (72 samples, ms avg) "
              << std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - before)
                         .count() /
                     72
              << "\n";
    assert(s.mesh.p != original && s.mesh.drawing);
    in.tracked = false;
    s.tick(in, dt);
    assert(!s.mesh.drawing);
    in.trigger = 0;
    in.undo = true;
    s.tick(in, dt);
    assert(s.mesh.p == original);
    in.undo = false;
    in.tracked = true;
    s.tick(in, dt); // Reacquire tracking with the trigger released.
    auto click = [&](int side, float x, float y) {
        vec3 point =
            vec3(.409f * side, -.018f, -.756f) +
            angleAxis(-side * .43f, vec3(0, 1, 0)) * vec3((x - 112) / 1000, (216 - y) / 1000, 0);
        in.ray.d = normalize(point);
        in.trigger = 1;
        s.tick(in, dt);
        assert(s.pulse && !s.mesh.drawing);
        in.trigger = 0;
        s.tick(in, dt);
    };
    click(-1, 110, 410);
    assert(s.mesh.p != original);
    assert(s.mesh.pick(front).p.z > 1.f);
    s.mesh.undo();
    assert(s.mesh.p == original);
    in.center = true;
    s.tick(in, dt);
    in.center = false;
    s.tick(in, dt);
    click(-1, 150, 100);
    assert(s.brush == Cut);
    click(-1, 100, 290);
    assert(!s.mirror);
    click(1, 112, 217);
    assert(s.material == 2);
    click(1, 145, 260);
    assert(s.slot == 2);
    click(1, 50, 300);
    in.ray.d = normalize(s.pos);
    in.trigger = 1;
    s.tick(in, dt);
    assert(s.mesh.p != original);
    in.trigger = 0;
    s.tick(in, dt);
    click(1, 156, 300);
    assert(s.mesh.p == original);
    in.left = in.grip = true;
    s.tick(in, dt);
    auto start = s.pos;
    in.hand.x = .05f;
    s.tick(in, dt);
    assert(s.pos.x > start.x);
    in.grip = false;
    in.center = true;
    s.tick(in, dt);
    assert(s.pos == start);
    std::cout << "PASS pointer, tracking loss, panels, slot save/load, grip and recenter\n";
}
void usability();
int main() {
    // Isolate every run, including repeated runs with existing save slots.
    char path[] = "build/core-XXXXXX";
    auto dir = mkdtemp(path);
    assert(dir);
    auto cwd = std::filesystem::current_path();
    std::filesystem::current_path(dir);
    std::filesystem::create_directory("build");
    topology();
    brushes();
    files();
    usability();
    interaction();
    std::filesystem::current_path(cwd);
    std::filesystem::remove_all(dir);
}
