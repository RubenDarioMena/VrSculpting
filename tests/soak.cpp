#include "studio.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

using namespace vrs;

int main() {
    char dir[] = "build/soak-XXXXXX";
    assert(mkdtemp(dir));
    Studio s(dir, true);
    Input in;
    int strokes = 0;
    constexpr int hz = 72, seconds = 600;
    for (int second = 0; second < seconds; ++second) {
        s.brush = Brush(second % 6);
        s.mirror = (second / 6) % 2;
        s.size = .08f + .02f * (second % 15);
        for (int frame = 0; frame < hz; ++frame) {
            float t = second + float(frame) / hz;
            in.ray.d = normalize(s.pos + vec3(.09f * std::sin(t), .08f * std::cos(t * 2), 0));
            in.tracked = !(second % 13 == 0 && frame == 26);
            in.trigger = frame >= 8 && frame < 48 ? .4f : 0;
            in.undo = second % 5 == 0 && frame == 52;
            in.redo = second % 10 == 0 && frame == 55;
            in.turnZoom.x = frame >= 58 ? .5f : 0;
            s.tick(in, 1.f / hz);
            if (s.mesh.drawing && s.pulse)
                ++strokes;
            if (!in.tracked)
                assert(!s.mesh.drawing);
        }
        assert(!s.mesh.drawing && std::abs(length(s.rot) - 1) < .0001f);
        for (size_t i = 0; i < s.mesh.p.size(); ++i) {
            assert(length(s.mesh.p[i]) < 4);
            assert(std::abs(length(s.mesh.n[i]) - 1) < .001f);
        }
        if ((second + 1) % 60 == 0) {
            Sculpt copy;
            auto path = s.dir + "/sesion.vrs";
            assert(s.mesh.save(path) && copy.load(path) && s.mesh.p == copy.p);
            printf("%d frames, %d strokes, checkpoint OK\n", (second + 1) * hz, strokes);
            fflush(stdout);
        }
    }
    assert(strokes == seconds);
    std::filesystem::remove_all(dir);
}
