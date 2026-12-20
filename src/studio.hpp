#pragma once
#include "sculpt.hpp"

namespace vrs {
struct Input {
    bool tracked = false, left = false, grip = false, undo = false, redo = false, cycle = false,
         center = false;
    float trigger = 0;
    vec2 sizeFlow{}, turnZoom{}, orbit{};
    vec3 hand{};
    quat rotation{1, 0, 0, 0};
    Ray ray;
};
struct Quad {
    mat4 model;
    vec2 size;
    vec3 color;
    float corner;
    int glyph;
};
struct Studio {
    explicit Studio(std::string dir, bool vr) : dir(std::move(dir)), vr(vr) {}
    Sculpt mesh;
    std::string dir;
    bool vr, mirror = true, pulse = false;
    int material = 0, slot = 1;
    float size = .265f, flow = .48f, scale = .19f;
    vec3 pos{0, -.015f, -.8f};
    quat rot{1, 0, 0, 0};
    Brush brush = Add;
    Hit hit;
    Ray pointer;
    float distance = 0;
    std::vector<Quad> ui;
    mat4 model() const;
    void tick(Input in, float dt);
    void example();
    static vec3 clay(int i);

  private:
    Input prev;
    int hover = -1, held = -1, pendingWrite = -1;
    bool waitForRelease = false;
    float timeout = 0;
    std::string message;
    void layout(bool render);
    void action(int id);
    void toast(std::string s) {
        message = s;
        timeout = 2.4f;
    }
};
} // namespace vrs
