#include "renderer.hpp"
#include <SDL.h>
#include <glm/gtc/matrix_transform.hpp>
#ifdef __linux__
#include <GLES3/gl3.h>
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#endif
#include <cstdio>
using namespace vrs;
int main(int argc, char **argv) {
    bool demo = argc > 1 && std::string(argv[1]) == "--example";
    bool capture = argc > (demo ? 2 : 1);
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return 1;
#ifdef __linux__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#endif
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    auto window = SDL_CreateWindow(
        "VrSculpting", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, capture ? 1600 : 1200,
        capture ? 1000 : 750, SDL_WINDOW_OPENGL | (capture ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE));
    if (!window || !SDL_GL_CreateContext(window)) {
        fprintf(stderr, "%s\n", SDL_GetError());
        return 2;
    }
    SDL_GL_SetSwapInterval(1);
    Renderer renderer(false);
    Studio studio("build/projects", false);
    if (demo)
        studio.example();
    else if (!capture)
        studio.prepareExample();
    Input in;
    Uint64 last = SDL_GetPerformanceCounter();
    for (;;) {
        SDL_Event e;
        in.orbit = {};
        in.turnZoom = {};
        in.sizeFlow = {};
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                studio.tick({}, 0);
            if (e.type == SDL_QUIT)
                return 0;
            if (e.type == SDL_MOUSEMOTION && (e.motion.state & SDL_BUTTON_RMASK))
                in.orbit += vec2(e.motion.xrel, e.motion.yrel) * .008f;
            if (e.type == SDL_MOUSEWHEEL) {
                if (SDL_GetModState() & KMOD_SHIFT)
                    studio.size += e.wheel.y * .02f;
                else
                    studio.scale += e.wheel.y * .01f;
            }
            if (e.type == SDL_KEYDOWN) {
                int k = e.key.keysym.sym;
                if (k == SDLK_ESCAPE)
                    return 0;
                if (k >= SDLK_1 && k <= SDLK_6 && !studio.mesh.drawing)
                    studio.brush = Brush(k - SDLK_1);
            }
        }
        const auto *keys = SDL_GetKeyboardState(nullptr);
        in.undo = keys[SDL_SCANCODE_Z];
        in.redo = keys[SDL_SCANCODE_Y];
        in.center = keys[SDL_SCANCODE_C];
        int x, y, w, h;
        auto buttons = SDL_GetMouseState(&x, &y);
        SDL_GetWindowSize(window, &w, &h);
        if (!w || !h) {
            SDL_Delay(20);
            continue;
        }
        float aspect = float(w) / h;
        mat4 vp = perspective(2.f * atan(std::max(.46f, .77f / aspect)), aspect, .025f, 20.f);
        in.ray.d = normalize(vec3(inverse(vp) * vec4(2.f * x / w - 1, 1 - 2.f * y / h, 0, 1)));
        in.tracked = capture || SDL_GetKeyboardFocus() == window;
        in.trigger = float((buttons & SDL_BUTTON_LMASK) != 0);
        auto now = SDL_GetPerformanceCounter();
        float dt = float(now - last) / SDL_GetPerformanceFrequency();
        last = now;
        if (capture && demo)
            in.tracked = false;
        else if (capture) {
            in.ray.d = normalize(vec3(.068f, .03f, -.8f));
        }
        studio.tick(in, dt);
        glViewport(0, 0, w, h);
        renderer.draw(studio, vp, vec3(0));
        if (capture) {
            std::vector<unsigned char> pixels(w * h * 4);
            glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            if (glGetError())
                return 3;
            auto f = fopen(argv[argc - 1], "wb");
            if (!f)
                return 4;
            fwrite(pixels.data(), 1, pixels.size(), f);
            fclose(f);
            return 0;
        }
        SDL_GL_SwapWindow(window);
    }
}
