#include "studio.hpp"
#include <cassert>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <thread>

using namespace vrs;
namespace fs = std::filesystem;

namespace {
struct Session {
    Studio s{"build/slots", true};
    Input in;

    Session() {
        in.tracked = true;
        step(0);
    }
    void step(float trigger) {
        in.trigger = trigger;
        s.tick(in, 1.f / 72);
    }
    void waitForJobs() {
        using namespace std::chrono_literals;
        auto deadline = std::chrono::steady_clock::now() + 30s;
        while (s.preparing() || s.exporting()) {
            assert(std::chrono::steady_clock::now() < deadline);
            std::this_thread::sleep_for(1ms);
            step(0);
        }
    }
    void aim(int side, float x, float y) {
        vec3 point =
            vec3(.409f * side, -.018f, -.756f) +
            angleAxis(-side * .43f, vec3(0, 1, 0)) * vec3((x - 112) / 1000, (216 - y) / 1000, 0);
        in.ray.d = normalize(point - in.ray.o);
    }
    void click(int side, float x, float y) {
        aim(side, x, y);
        step(1);
        assert(s.pulse && !s.mesh.drawing);
        step(0);
    }
};

void tracking() {
    Session t;
    auto &s = t.s;
    auto original = s.mesh.p;
    for (auto y : {15, 365}) { // Blank area and disabled Undo.
        t.aim(-1, 50, y);
        t.step(1);
        assert(!s.pulse);
        t.in.ray.d = normalize(s.pos);
        t.step(1);
        assert(!s.mesh.drawing && s.mesh.p == original);
        t.step(0);
    }
    t.step(.14f);
    assert(!s.mesh.drawing);
    t.step(.15f);
    assert(s.mesh.drawing && s.pulse);
    auto edited = s.mesh.p;
    t.in.tracked = false;
    t.step(0);
    t.in.tracked = true;
    t.aim(1, 145, 260);
    t.step(1);
    assert(!s.pulse && s.slot == 1);
    t.in.ray.d = normalize(s.pos);
    t.step(1);
    assert(!s.mesh.drawing && s.mesh.p == edited);
    t.step(0);
    t.step(1);
    assert(s.mesh.drawing);
    t.in.left = t.in.grip = true;
    t.step(1);
    t.in.grip = false;
    t.step(1);
    assert(!s.mesh.drawing);
    t.step(0);
    t.click(1, 145, 260);
    assert(s.slot == 2);
    std::cout << "PASS trigger threshold, panel capture, tracking and grip recovery\n";
}

void controls() {
    Session t;
    auto &s = t.s;
    t.in.ray.o = {.14f, -.1f, -.18f};
    for (int i = 0; i < 6; ++i) {
        t.click(-1, 60 + 101 * (i % 2), 106 + 64 * (i / 2));
        assert(s.brush == i);
    }
    t.in.cycle = true;
    t.step(0);
    t.step(0);
    assert(s.brush == Add);
    t.in.cycle = false;
    for (int i = 0; i < 5; ++i) {
        t.click(1, 32 + 40 * i, 217);
        assert(s.material == i);
    }
    for (int direction : {1, -1}) {
        t.in.sizeFlow = vec2(direction);
        t.in.turnZoom = vec2(direction);
        for (int i = 0; i < 90; ++i)
            s.tick(t.in, .04f);
        assert(s.size == (direction > 0 ? .65f : .055f));
        assert(s.flow == (direction > 0 ? 1.f : .05f));
        assert(s.scale == (direction > 0 ? .32f : .07f));
        assert(std::abs(length(s.rot) - 1) < .0001f);
    }
    t.in.sizeFlow = t.in.turnZoom = vec2(0);
    t.click(1, 195, 86);
    t.click(1, 195, 145);
    assert(s.size > .055f && s.flow > .05f);
    t.click(1, 25, 86);
    t.click(1, 25, 145);
    assert(std::abs(s.size - .055f) < 1e-6f && std::abs(s.flow - .05f) < 1e-6f);
    t.click(1, 156, 390);
    assert(s.scale == .19f && s.rot == quat(1, 0, 0, 0));
    std::cout << "PASS six tool targets, five materials, sticks, +/- and recenter\n";
}

std::string contents(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    assert(file);
    return {std::istreambuf_iterator<char>(file), {}};
}

void slots() {
    Session t;
    auto &s = t.s;
    fs::create_directory(s.dir);
    for (int i = 1; i <= 3; ++i) {
        assert(s.slot == i);
        t.click(1, 55, 300);
        assert(fs::file_size(s.dir + "/pieza-" + std::to_string(i) + ".vrs") == 491552);
        t.click(1, 145, 260);
    }
    assert(s.slot == 1);
    t.click(1, 100, 348);
    t.waitForJobs();
    const auto vrs = s.dir + "/pieza-1.vrs", obj = s.dir + "/pieza-1.obj";
    auto sphere = contents(vrs), originalObj = contents(obj);
    t.click(-1, 110, 410);
    auto cat = s.mesh.p;
    for (int y : {300, 348}) {
        t.aim(1, 55, y);
        t.step(1);
        t.aim(1, 160, 390);
        t.step(1); // Moving over Replace without releasing must be harmless.
        assert(!s.pulse);
        t.step(0);
        t.click(1, 55, 390); // Cancel
        assert(contents(vrs) == sphere && contents(obj) == originalObj && s.mesh.p == cat);
    }
    t.click(1, 55, 300);
    t.click(1, 145, 260); // Changing the slot disarms Replace.
    t.click(1, 160, 390);
    assert(contents(s.dir + "/pieza-2.vrs") == sphere);
    t.click(1, 145, 260);
    t.click(1, 145, 260);
    t.click(1, 55, 300);
    t.click(1, 160, 390);
    assert(contents(vrs) != sphere && contents(obj) == originalObj);
    t.click(1, 100, 348);
    t.click(1, 160, 390);
    t.waitForJobs();
    assert(contents(obj) != originalObj);
    t.click(1, 55, 390); // New
    auto blank = s.mesh.p;
    assert(blank != cat);
    t.click(1, 160, 300);
    assert(s.mesh.p == cat);
    t.click(-1, 55, 365);
    assert(s.mesh.p == blank);
    t.click(-1, 160, 365);
    assert(s.mesh.p == cat);
    std::cout << "PASS three slots, VRS/OBJ cancel and replace, new/load/undo/redo\n";
}

void jobs() {
    const std::string dir = "build/jobs";
    fs::create_directory(dir);
    Session t;
    auto &s = t.s;
    s.dir = dir;
    s.prepareExample();
    t.waitForJobs();
    t.click(-1, 110, 410);
    assert(s.brush == Smooth);
    assert(s.mesh.obj(dir + "/expected.obj"));
    t.aim(1, 100, 348);
    t.step(1);
    assert(s.exporting());
    s.mesh.reset();
    t.step(0);
    t.click(1, 145, 260);
    t.waitForJobs();
    assert(contents(dir + "/pieza-1.obj") == contents(dir + "/expected.obj"));
    assert(!fs::exists(dir + "/pieza-2.obj"));
    fs::create_directory(dir + "/pieza-2.obj.tmp");
    t.click(1, 100, 348);
    t.waitForJobs();
    assert(!fs::exists(dir + "/pieza-2.obj"));
    fs::remove(dir + "/pieza-2.obj.tmp");
    {
        Session closing;
        closing.s.dir = dir;
        closing.click(1, 145, 260);
        closing.click(1, 100, 348);
    }
    assert(s.mesh.obj(dir + "/expected.obj"));
    assert(contents(dir + "/pieza-2.obj") == contents(dir + "/expected.obj"));
    std::cout << "PASS example preparation, export snapshot, slot change, failure and shutdown\n";
}

void damagedFiles() {
    Sculpt m;
    m.example();
    m.undo();
    auto original = m.p;
    const std::string path = "build/qa.vrs";
    assert(m.save(path));
    auto bytes = contents(path);
    for (size_t offset : {0, 4, 8, 12}) {
        auto damaged = bytes;
        if (offset < 8)
            damaged[offset] ^= 1;
        else {
            float value = offset == 8 ? 4.f : std::numeric_limits<float>::infinity();
            std::memcpy(&damaged[offset], &value, sizeof(value));
        }
        std::ofstream(path, std::ios::binary) << damaged;
        assert(!m.load(path) && m.p == original && m.canRedo());
    }
    for (auto damaged : {bytes.substr(0, bytes.size() - 1), bytes + "x"}) {
        std::ofstream(path, std::ios::binary) << damaged;
        assert(!m.load(path) && m.p == original && m.canRedo());
    }
    assert(m.save(path));
    m.redo();
    fs::create_directory(path + ".tmp");
    assert(!m.save(path) && contents(path) == bytes);
    fs::remove(path + ".tmp");
    assert(!m.save("build/slots") && !fs::exists("build/slots.tmp"));
#ifdef __linux__
    // Simulate ENOSPC during write/flush. commit must only unlink the temporary link.
    if (fs::exists("/dev/full")) {
        fs::create_symlink("/dev/full", path + ".tmp");
        assert(!m.save(path) && !fs::exists(path + ".tmp") && contents(path) == bytes);
        const std::string obj = "build/qa.obj";
        std::ofstream(obj) << "prior";
        fs::create_symlink("/dev/full", obj + ".tmp");
        assert(!m.obj(obj) && !fs::exists(obj + ".tmp") && contents(obj) == "prior");
    }
#endif
    std::cout << "PASS invalid VRS, failed writes, rename and previous file preservation\n";
}

void symmetry() {
    Sculpt m;
    const Ray front{{0, 0, 4}, {0, 0, -1}};
    Ray drag = front;
    drag.o.x = .1f;
    auto initial = m.p;
    auto h = m.pick(front);
    m.begin(h, front);
    m.stroke(Grab, h, drag, .3f, 1, false);
    m.end();
    assert(m.p != initial);
    m.undo();
    m.begin(h, front);
    m.stroke(Grab, h, drag, .3f, 1, true);
    m.end();
    assert(m.p == initial && m.canRedo() && !m.canUndo());
    drag.o.y = .1f;
    m.begin(h, front);
    m.stroke(Grab, h, drag, .3f, 1, true);
    m.end();
    assert(m.p != initial && !m.canRedo());
    for (size_t i = 0; i < m.p.size(); ++i)
        assert(m.p[i].x == initial[i].x);
    std::cout << "PASS centered Grab symmetry and Redo after empty stroke\n";
}
} // namespace

void usability() {
    jobs();
    tracking();
    controls();
    slots();
    damagedFiles();
    symmetry();
}
