#pragma once
#include "sculpt.hpp"
#include <stdexcept>

namespace vrs {
// Repeatable studio study constructed only from symmetric brush strokes.
inline Points catStudy() {
    Sculpt mesh;
    auto stamp = [&](Brush b, float x, float y, float radius, float amount) {
        Ray r{{x, y, 4}, {0, 0, -1}};
        auto hit = mesh.pick(r);
        if (!hit.valid)
            throw std::runtime_error("Example stroke missed");
        mesh.begin(hit, r);
        int steps = std::max(1, int(std::ceil(amount / .025f)));
        for (int i = 0; i < steps; i++)
            mesh.stroke(b, hit, r, radius, amount / steps, true);
        mesh.end();
    };
    auto pull = [&](float x, float y, float r, float dx, float dy) {
        Ray ray{{x, y, 4}, {0, 0, -1}};
        auto h = mesh.pick(ray);
        mesh.begin(h, ray);
        ray.o += vec3(dx, dy, 0);
        mesh.stroke(Grab, h, ray, r, 1, true);
        mesh.end();
    };
    pull(.63f, .77f, .64f, .12f, .32f);
    pull(.76f, 1.075f, .39f, .03f, .15f);
    stamp(Cut, .63f, .88f, .21f, .39f);
    stamp(Cut, .40f, .18f, .30f, .27f);
    stamp(Add, .38f, .16f, .185f, .50f);
    stamp(Add, .20f, -.235f, .332f, .31f);
    stamp(Add, 0, -.08f, .18f, .71f);
    stamp(Cut, .085f, -.10f, .046f, .49f);
    for (int i = 0; i <= 20; i++) {
        float t = i / 20.f;
        stamp(Cut, .34f * t, -.36f - .07f * std::sin(3.14159f * t), .071f, .12f);
    }
    for (auto p : {vec2(.265f, -.21f), vec2(.365f, -.25f), vec2(.26f, -.31f)})
        stamp(Cut, p.x, p.y, .039f, .56f);
    return std::move(mesh.p);
}
} // namespace vrs
