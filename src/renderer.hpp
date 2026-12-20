#pragma once
#include "studio.hpp"

namespace vrs {
// The current GL context owns all resources for its lifetime.
class Renderer {
    unsigned bg, clay, hud, vao, vbo, normalBuffer, indices, stream, atlas;
    unsigned revision = 0;

  public:
    Renderer(bool srgb);
    void draw(const Studio &, mat4 vp, vec3 eye);
};
} // namespace vrs
