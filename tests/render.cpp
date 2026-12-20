// Exercise the GLES shaders on Linux without a headset or XR runtime.
#include "renderer.hpp"
#include <GLES3/gl3.h>
#include <SDL.h>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
using namespace vrs;

int main(int argc, char **argv) {
    assert(argc == 2);
    assert(!SDL_Init(SDL_INIT_VIDEO));
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    auto window = SDL_CreateWindow("QA", 0, 0, 1600, 1000, SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL);
    if (!window || !SDL_GL_CreateContext(window)) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    printf("%s %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    Studio s(argv[1], true);
    s.example();
    assert(s.mesh.save(s.dir + "/pieza-1.vrs"));
    assert(s.mesh.obj(s.dir + "/pieza-1.obj"));

    // Open the overwrite panel, then point at neither response.
    Input in;
    in.tracked = true;
    in.ray.o = {.12f, -.1f, -.25f};
    vec3 target = vec3(.409f, -.018f, -.756f) +
                  angleAxis(-.43f, vec3(0, 1, 0)) * vec3(-.057f, -.084f, 0);
    in.ray.d = normalize(target - in.ray.o);
    s.tick(in, 1.f / 72);
    in.trigger = 1;
    s.tick(in, 1.f / 72);
    assert(s.pulse);
    in.trigger = 0;
    in.ray.d = normalize(vec3(.30f, -.16f, -.75f) - in.ray.o);
    s.tick(in, 1.f / 72);

    for (bool srgb : {false, true}) {
        Renderer renderer(srgb);
        for (float eyeX : {-.032f, 0.f, .032f}) {
            vec3 eye(eyeX, 0, 0);
            for (auto size : {ivec2(1600, 1000), ivec2(1200, 750), ivec2(640, 480), ivec2(720, 960),
                              ivec2(1280, 600)}) {
                int w = size.x, h = size.y;
                float aspect = float(w) / h;
                auto vp = perspective(2.f * atan(std::max(.46f, .77f / aspect)), aspect, .025f, 20.f) *
                          translate(mat4(1), -eye);
                for (const auto &q : s.ui) {
                    assert(q.glyph >= -1 && q.glyph < 128);
                    vec4 p = vp * q.model[3];
                    assert(std::abs(p.x / p.w) < 1 && std::abs(p.y / p.w) < 1);
                }
                glViewport(0, 0, w, h);
                renderer.draw(s, vp, eye);
                std::vector<unsigned char> pixels(w * h * 4);
                glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                assert(glGetError() == GL_NO_ERROR);
                // The clay at the center must be brighter than the upper left background.
                assert(pixels[4 * ((h / 2) * w + w / 2)] > pixels[4 * (h - 1) * w]);
                if (!srgb && eyeX == 0 && w == 1600) {
                    std::ofstream f(s.dir + "/confirm.rgba", std::ios::binary);
                    f.write(reinterpret_cast<const char *>(pixels.data()), pixels.size());
                    assert(f.good());
                }
            }
        }
    }
    puts("PASS 30 GLES renders, atlas indices, panel centers and readback");
}
