#include "studio.hpp"
#include "atlas.hpp"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <sys/stat.h>

namespace vrs {
static vec3 rgb(unsigned c) {
    return vec3(c >> 16, (c >> 8) & 255, c & 255) / 255.f;
}
static const auto panel = rgb(0x15212c), tile = rgb(0x233440), mint = rgb(0x7be5c1),
                  muted = rgb(0xabc0cb), ink = rgb(0x11282a), white = rgb(0xf4f8fc);
static const char *names[] = {"Añadir", "Hundir", "Suavizar", "Aplanar", "Mover", "Pellizcar"};
static const char *materials[] = {"Terracota", "Porcelana", "Jade", "Grafito", "Ocre"};
vec3 Studio::clay(int i) {
    static const unsigned colors[] = {0xde8d69, 0xe6e1da, 0x65baae, 0x737f96, 0xe4b85f};
    return rgb(colors[i]);
}
mat4 Studio::model() const {
    return translate(mat4(1), pos) * mat4_cast(rot) * glm::scale(mat4(1), vec3(scale));
}

enum Command {
    Sym = 6,
    Smaller,
    Larger,
    Less,
    More,
    Undo,
    Redo,
    Save,
    Load,
    Export,
    Reset,
    Slot,
    Home,
    Demo,
    Cancel,
    Replace,
    Color
};
void Studio::prepareExample() {
    if (preparing())
        return;
    exampleFailed = false;
    try {
        warmup = std::async(std::launch::async, [] { Sculpt::examplePoints(); });
    } catch (const std::exception &) {
        exampleFailed = true;
    }
}

void Studio::pollJobs() {
    using namespace std::chrono_literals;
    if (preparing() && warmup.wait_for(0ms) == std::future_status::ready) {
        try {
            warmup.get();
        } catch (const std::exception &) {
            exampleFailed = true;
        }
    }
    if (exporting() && writer.wait_for(0ms) == std::future_status::ready) {
        try {
            toast(writer.get() ? "OBJ exportado · Pieza 0" + std::to_string(exportSlot)
                               : "Error al exportar");
        } catch (const std::exception &) {
            toast("Error al exportar");
        }
    }
}

void Studio::example() {
    mesh.example();
    pos = {0, -.015f, -.8f};
    scale = .17f;
    rot = angleAxis(.18f, vec3(0, 1, 0)) * angleAxis(.055f, vec3(1, 0, 0));
    brush = Smooth;
    size = .126f;
}
void Studio::action(int id) {
    pulse = true;
    const int pending = pendingWrite;
    pendingWrite = -1;
    if (id < 6) {
        brush = Brush(id);
        return;
    }
    if (id >= Color) {
        material = id - Color;
        return;
    }
    auto prefix = dir + "/pieza-" + std::to_string(slot);
    if (id == Cancel) {
        toast("Operación cancelada");
        return;
    }
    if (id == Save || id == Export || id == Replace) {
        int operation = id == Replace ? pending : id;
        if (operation != Save && operation != Export)
            return;
        bool save = operation == Save;
        auto path = prefix + (save ? ".vrs" : ".obj");
        if (id != Replace) {
            struct stat info;
            if (stat(path.c_str(), &info) == 0) {
                pendingWrite = id;
                timeout = 0;
                return;
            }
            if (errno != ENOENT) {
                toast("Error al consultar el archivo");
                return;
            }
        }
        if (save) {
            toast(mesh.save(path) ? "Pieza guardada" : "Error al guardar");
        } else if (!exporting()) {
            // Own a snapshot, including the destination. Never access Studio on the worker.
            try {
                exportSlot = slot;
                writer = std::async(std::launch::async, Sculpt::writeObj, path, mesh.p, mesh.faces);
                toast("Exportando · Pieza 0" + std::to_string(exportSlot));
            } catch (const std::exception &) {
                toast("Error al exportar");
            }
        }
        return;
    }
    switch (id) {
    case Demo:
        example();
        break;
    case Sym:
        mirror = !mirror;
        break;
    case Smaller:
        size -= .04f;
        break;
    case Larger:
        size += .04f;
        break;
    case Less:
        flow -= .1f;
        break;
    case More:
        flow += .1f;
        break;
    case Undo:
        if (mesh.canUndo())
            mesh.undo();
        else
            toast("Sin cambios previos");
        break;
    case Redo:
        if (mesh.canRedo())
            mesh.redo();
        else
            toast("Nada que rehacer");
        break;
    case Load:
        toast(mesh.load(prefix + ".vrs") ? "Pieza cargada" : "Sin archivo válido");
        break;
    case Reset:
        mesh.reset();
        toast("Esfera nueva · Deshacer para volver");
        break;
    case Slot:
        slot = slot % 3 + 1;
        break;
    case Home:
        pos = {0, -.015f, -.8f};
        rot = {1, 0, 0, 0};
        scale = .19f;
        break;
    }
}

// Hit targets and visuals share the same millimetre coordinates on each panel.
void Studio::layout(bool render) {
    mat4 frame(1);
    vec2 cursor(-1000);
    auto place = [&](float x, float y, float z, float yaw, float w, float h) {
        frame = translate(mat4(1), vec3(x, y, z)) * rotate(mat4(1), yaw, vec3(0, 1, 0)) *
                glm::scale(mat4(1), vec3(.001f, -.001f, 1)) *
                translate(mat4(1), vec3(-w / 2, -h / 2, 0));
        cursor = vec2(-1000);
        if (!render && distance > 0) {
            mat4 inv = inverse(frame);
            vec3 o = vec3(inv * vec4(pointer.o, 1)), d = vec3(inv * vec4(pointer.d, 0));
            if (d.z >= -.0001f)
                return;
            float t = -o.z / d.z;
            vec2 q = vec2(o + t * d);
            if (t > 0 && t < distance && q.x >= 0 && q.x < w && q.y >= 0 && q.y < h) {
                cursor = q;
                hover = -2;
                distance = t;
            }
        }
    };
    auto box = [&](float x, float y, float w, float h, float r, vec3 c, int glyph = -1) {
        if (render)
            ui.push_back({translate(frame, vec3(x + w / 2, y + h / 2, 0)), {w, h}, c, r, glyph});
    };
    auto label = [&](float x, float y, const std::string &str, float s, vec3 c, bool centered = false) {
        if (!render)
            return;
        static const std::string special = "áéíóúñÁÉÍÓÚÑ·";
        std::vector<int> ids;
        float len = 0;
        for (size_t j = 0; j < str.size(); j++) {
            int id = (unsigned char)str[j] - 32;
            if (id >= 95) {
                auto loc = special.find(str.substr(j, 2));
                id = loc == std::string::npos ? 31 : 95 + int(loc / 2);
                j++;
            }
            ids.push_back(id);
            len += advances[id];
        }
        float k = s / 44;
        if (centered)
            x -= len * k / 2;
        for (int id : ids) {
            if (id)
                box(x - 6 * k, y - 31 * k, 64 * k, 64 * k, 0, c, id);
            x += advances[id] * k;
        }
    };
    auto button = [&](int id, float x, float y, float w, float h, const std::string &text,
                      bool active = false, bool enabled = true) {
        if (!render && enabled && cursor.x >= x && cursor.x <= x + w && cursor.y >= y &&
            cursor.y <= y + h)
            hover = id;
        auto bg = active ? mint : tile;
        if (hover == id)
            bg = mix(bg, mint, .38f);
        box(x, y, w, h, 8, bg);
        auto fg = active ? ink : enabled ? white : rgb(0x758895);
        if (id < 6) {
            box(x + w / 2 - 15, y + 4, 30, 30, 0, fg, 113 + id);
            label(x + w / 2, y + 44, text, 12.5f, fg, true);
        } else
            label(x + w / 2, y + h / 2, text, 13, fg, true);
    };
    place(-.409f, -.018f, -.756f, .43f, 224, 432);
    box(0, 0, 224, 432, 17, panel);
    box(15, 14, 27, 27, 0, mint, 112);
    label(49, 27, "VrSculpting", 19, white);
    label(17, 62, "PINCELES", 11, muted);
    label(163, 62, "40 962 vértices", 10, muted, true);
    for (int i = 0; i < 6; ++i)
        button(i, 15 + (i % 2) * 101, 78 + (i / 2) * 64, 93, 57, names[i], brush == i);
    button(Sym, 15, 276, 194, 34, mirror ? "Simetría X    ON" : "Simetría X    OFF", mirror);
    label(17, 332, "HISTORIAL", 11, muted);
    button(Undo, 15, 347, 93, 36, "Deshacer", false, mesh.canUndo());
    button(Redo, 116, 347, 93, 36, "Rehacer", false, mesh.canRedo());
    button(Demo, 15, 397, 194, 27,
           exampleFailed ? "Gato no disponible" : preparing() ? "Preparando gato..." : "Ejemplo   ·   Gato",
           false, !preparing() && !exampleFailed);

    place(.409f, -.018f, -.756f, -.43f, 224, 432);
    box(0, 0, 224, 432, 17, panel);
    label(16, 26, "Ajustes", 18, white);
    auto slider = [&](int y, int id, const std::string &name, float value) {
        label(17, y, name, 13, white);
        label(184, y, std::to_string(int(round(value * 100))) + "%", 12, mint, true);
        button(id, 15, y + 13, 29, 28, "-");
        button(id + 1, 180, y + 13, 29, 28, "+");
        box(55, y + 25, 114, 4, 2, rgb(0x364954));
        box(55, y + 25, 114 * value, 4, 2, mint);
        box(50 + 114 * value, y + 22, 10, 10, 5, mint);
    };
    slider(58, Smaller, "Radio", size / .65f);
    slider(119, Less, "Intensidad", flow);
    label(16, 185, "MATERIAL", 11, muted);
    label(163, 185, materials[material], 11, white, true);
    for (int i = 0; i < 5; ++i) {
        int x = 16 + 40 * i;
        if (!render && length(cursor - vec2(x + 16, 217)) < 19)
            hover = Color + i;
        if (material == i || hover == Color + i)
            box(x - 1, 200, 34, 34, 17, material == i ? white : mint);
        box(x + 1, 202, 30, 30, 15, panel);
        box(x + 3, 204, 26, 26, 13, clay(i));
    }
    label(16, 262, "ARCHIVO", 11, muted);
    button(Slot, 114, 248, 95, 28, "Pieza 0" + std::to_string(slot));
    if (pendingWrite != -1) {
        auto file = "pieza-" + std::to_string(slot) + (pendingWrite == Save ? ".vrs" : ".obj");
        label(112, 301, "Ya existe " + file, 14, white, true);
        label(112, 334, "Se perderá la copia anterior", 12, muted, true);
        button(Cancel, 15, 374, 93, 37, "Cancelar");
        button(Replace, 116, 374, 93, 37, "Reemplazar");
    } else {
        button(Save, 15, 286, 93, 36, "Guardar");
        button(Load, 116, 286, 93, 36, "Cargar");
        button(Export, 15, 330, 194, 36, exporting() ? "Exportando..." : "Exportar OBJ", false,
               !exporting());
        button(Reset, 15, 374, 93, 37, "Nueva");
        button(Home, 116, 374, 93, 37, "Centrar");
    }
    if (!render)
        return;
    place(0, .247f, -.81f, 0, 400, 38);
    if (timeout > 0) {
        box(32, 0, 336, 38, 16, panel);
        label(200, 19, message, 14, mint, true);
    } else {
        box(90, 0, 220, 38, 18, panel);
        box(106, 14, 10, 10, 5, mint);
        label(164, 19, names[brush], 14, white, true);
        label(255, 19, "Pieza 0" + std::to_string(slot), 12, muted, true);
    }
    place(0, -.292f, -.82f, 0, 460, 52);
    box(0, 0, 460, 52, 14, panel);
    label(230, 16,
          vr ? "Gatillo D   Esculpir      ·      Agarre I   Mover y girar"
             : "Clic   Esculpir      ·      Clic derecho   Girar      ·      Rueda   Zoom",
          12.5f, white, true);
    label(230, 36,
          vr ? "A / B   Historial     ·     X   Pincel     ·     Y   Centrar"
             : "Z / Y   Historial      ·      1 a 6   Pinceles      ·      C   Centrar",
          11.5f, muted, true);
}
void Studio::tick(Input in, float dt) {
    dt = clamp(dt, 0.f, .04f);
    timeout -= dt;
    pollJobs();
    pulse = false;
    bool manipulating = in.left && in.grip;
    // A held trigger must not become a fresh click when aim or focus returns.
    if (!in.tracked || manipulating || in.center) {
        waitForRelease = true;
        pendingWrite = -1;
    } else if (in.trigger <= .14f) {
        waitForRelease = false;
    }
    bool pressed = !waitForRelease && in.trigger > .14f;
    bool down = pressed && prev.trigger <= .14f;
    if (!pressed) {
        mesh.end();
        held = -1;
        if (in.undo && !prev.undo)
            action(Undo);
        if (in.redo && !prev.redo)
            action(Redo);
        if (in.cycle && !prev.cycle)
            action((brush + 1) % 6);
        if (in.center && !prev.center)
            action(Home);
    }
    if (manipulating && prev.left && prev.grip) {
        quat q = in.rotation * inverse(prev.rotation);
        rot = normalize(q * rot);
        pos = clamp(in.hand + q * (pos - prev.hand), vec3(-.5, -.5, -1.5), vec3(.5, .5, -.38));
    }
    if (!mesh.drawing) {
        vec2 angle = in.orbit + vec2(in.turnZoom.x * dt * 2, 0);
        rot = normalize(angleAxis(angle.x, vec3(0, 1, 0)) * angleAxis(angle.y, vec3(1, 0, 0)) * rot);
        scale = clamp(scale * std::exp(in.turnZoom.y * dt), .07f, .32f);
        size += in.sizeFlow.y * dt * .32f;
        flow += in.sizeFlow.x * dt * .65f;
    }
    pointer = in.ray;
    distance = in.tracked ? 2.f : 0;
    hover = -1;
    layout(false);
    if (down && hover != -1) {
        held = hover;
        if (hover >= 0)
            action(hover);
    }
    size = clamp(size, .055f, .65f);
    flow = clamp(flow, .05f, 1.f);
    hit = {};
    if (in.tracked && !manipulating && held == -1 && (hover == -1 || mesh.drawing)) {
        Ray local{inverse(rot) * (pointer.o - pos) / scale, inverse(rot) * pointer.d};
        hit = mesh.pick(local);
        if (hit.valid)
            distance = hit.t * scale;
        if (pressed) {
            if (!mesh.drawing && hit.valid) {
                pendingWrite = -1;
                mesh.begin(hit, local);
                pulse = true;
            }
            mesh.stroke(brush, hit, local, size, flow * in.trigger * dt * 2.6f, mirror);
        }
    }
    ui.clear();
    layout(true);
    prev = in;
}
} // namespace vrs
