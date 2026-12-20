#include "sculpt.hpp"
#include "example.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unordered_map>

namespace vrs {
static_assert(sizeof(vec3) == 12 && sizeof(uvec3) == 12);
Sculpt::Sculpt() {
    const float g = (1 + std::sqrt(5.f)) / 2;
    p = {{-1, g, 0},  {1, g, 0},  {-1, -g, 0}, {1, -g, 0}, {0, -1, g},  {0, 1, g},
         {0, -1, -g}, {0, 1, -g}, {g, 0, -1},  {g, 0, 1},  {-g, 0, -1}, {-g, 0, 1}};
    for (auto &v : p)
        v = normalize(v);
    faces = {{0, 11, 5},  {0, 5, 1},  {0, 1, 7},  {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4},
             {11, 10, 2}, {10, 7, 6}, {7, 1, 8},  {3, 9, 4},  {3, 4, 2},   {3, 2, 6}, {3, 6, 8},
             {3, 8, 9},   {4, 9, 5},  {2, 4, 11}, {6, 2, 10}, {8, 6, 7},   {9, 8, 1}};
    for (int level = 0; level < 6; ++level) {
        std::unordered_map<uint64_t, unsigned> mid;
        auto split = [&](unsigned a, unsigned b) {
            uint64_t key = (uint64_t(std::min(a, b)) << 32) | std::max(a, b);
            auto pair = mid.emplace(key, p.size());
            if (pair.second)
                p.push_back(normalize(p[a] + p[b]));
            return pair.first->second;
        };
        std::vector<uvec3> next;
        for (auto tri : faces) {
            unsigned a = tri.x, b = tri.y, c = tri.z;
            unsigned i = split(a, b), j = split(b, c), k = split(c, a);
            next.insert(next.end(), {{a, i, k}, {b, j, i}, {c, k, j}, {i, j, k}});
        }
        faces.swap(next);
    }
    base = p;
    adj.resize(p.size());
    // Each directed edge occurs once in the closed, consistently oriented mesh.
    for (auto f : faces)
        for (int i = 0; i < 3; i++) {
            auto &a = adj[f[i]];
            a.ids[a.n++] = f[(i + 1) % 3];
        }
    normals();
}

void Sculpt::normals() {
    n.assign(p.size(), vec3(0));
    for (auto tri : faces) {
        unsigned a = tri.x, b = tri.y, c = tri.z;
        vec3 s = cross(p[b] - p[a], p[c] - p[a]);
        n[a] += s;
        n[b] += s;
        n[c] += s;
    }
    for (size_t i = 0; i < n.size(); i++)
        n[i] = dot(n[i], n[i]) > 1e-18f ? normalize(n[i]) : base[i];
    ++revision;
}

Hit Sculpt::pick(Ray r) const {
    Hit best;
    for (auto tri : faces) {
        unsigned a = tri.x, b = tri.y, c = tri.z;
        vec3 e = p[b] - p[a], f = p[c] - p[a], q = cross(r.d, f);
        float det = dot(e, q);
        if (det < 1e-10f)
            continue;
        vec3 s = r.o - p[a];
        float u = dot(s, q);
        if (u < 0 || u > det)
            continue;
        vec3 k = cross(s, e);
        float v = dot(r.d, k);
        if (v < 0 || u + v > det)
            continue;
        float t = dot(f, k) / det;
        if (t > 0 && t < best.t) {
            vec3 normal = n[a] * (det - u - v) + n[b] * u + n[c] * v;
            best = {true, t, r.o + t * r.d,
                    dot(normal, normal) > 1e-20f ? normalize(normal) : normalize(cross(e, f))};
        }
    }
    return best;
}
void Sculpt::remember() {
    if (past.size() >= 32)
        past.pop_front();
    past.push_back(p);
    future.clear();
}
void Sculpt::restore(std::deque<Points> &from, std::deque<Points> &to) {
    end();
    if (from.empty())
        return;
    to.push_back(std::move(p));
    p = std::move(from.back());
    from.pop_back();
    normals();
}
const Points &Sculpt::examplePoints() {
    static const Points cat = catStudy();
    return cat;
}
void Sculpt::example() {
    const auto &cat = examplePoints();
    end();
    remember();
    p = cat;
    normals();
}
void Sculpt::reset() {
    end();
    remember();
    p = base;
    normals();
}
void Sculpt::begin(Hit h, Ray r) {
    if (!h.valid || drawing)
        return;
    changed = false;
    drawing = true;
    start = h;
    plane = r.d;
}
void Sculpt::stroke(Brush b, Hit h, Ray r, float radius, float flow, bool mirror) {
    if (!drawing)
        return;
    vec3 delta(0);
    if (b == Grab) {
        // Drag in the initial tangent-to-view plane even beyond the silhouette.
        h = start;
        float den = dot(plane, r.d);
        if (den < 0.25f)
            return;
        delta = r.o + r.d * (dot(plane, h.p - r.o) / den) - h.p;
        if (length(delta) > radius * 1.6f)
            delta = normalize(delta) * radius * 1.6f;
    }
    if (!h.valid)
        return;
    // On the symmetry plane a lateral drag has no unique mirrored side.
    if (mirror && std::abs(h.p.x) < 1e-6f) {
        h.p.x = h.n.x = delta.x = 0;
    }
    if (b == Grab && dot(delta, delta) < 1e-12f)
        delta = vec3(0);
    const auto &source = b == Grab && changed ? past.back() : p;
    temp = source;
    for (size_t i = 0; i < p.size(); i++) {
        vec3 v = source[i];
        // Reflect the brush on the opposite half. Avoid double application at X=0.
        float side = mirror && v.x * h.p.x < 0 ? -1.f : 1.f;
        vec3 reflectX(side, 1, 1);
        vec3 off = v - h.p * reflectX;
        float w = 1 - dot(off, off) / (radius * radius);
        if (w <= 0)
            continue;
        w = w * w * (3 - 2 * w);
        vec3 axis = h.n * reflectX;
        vec3 change(0);
        switch (b) {
        case Add:
        case Cut:
            change = axis * (radius * flow * (b == Add ? 1.f : -1.f));
            break;
        case Smooth: {
            vec3 avg(0);
            auto &a = adj[i];
            for (int j = 0; j < a.n; ++j)
                avg += source[a.ids[j]];
            change = (avg / float(a.n) - v) * std::min(flow * 28.f, 1.f);
            break;
        }
        case Flatten:
            change = -axis * dot(off, axis) * std::min(flow * 8.f, 1.f);
            break;
        case Grab:
            change = delta * reflectX;
            break;
        case Pinch:
            change = (axis * dot(axis, off) - off) * std::min(flow * 2.f, .12f);
            break;
        }
        if (mirror && std::abs(v.x) < 1e-6f)
            change.x = 0;
        vec3 result = v + w * change;
        if (mirror && v.x * result.x < 0)
            result.x = v.x * .1f;
        if (dot(result, result) < 16.f)
            temp[i] = result;
    }
    // A tap with Grab or an empty stroke must leave Redo intact.
    if (temp == p)
        return;
    if (!changed) {
        remember();
        changed = true;
    }
    p.swap(temp);
    normals();
}

static bool commit(FILE *f, const std::string &path) {
    bool ok = !ferror(f);
    ok = fclose(f) == 0 && ok;
    auto tmp = path + ".tmp";
    if (ok && !rename(tmp.c_str(), path.c_str()))
        return true;
    remove(tmp.c_str());
    return false;
}
bool Sculpt::save(const std::string &path) const {
    FILE *f = fopen((path + ".tmp").c_str(), "wb");
    if (!f)
        return false;
    uint32_t count = p.size();
    fwrite("VRS1", 1, 4, f);
    fwrite(&count, 4, 1, f);
    fwrite(p.data(), sizeof(vec3), count, f);
    return commit(f, path);
}
bool Sculpt::load(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    char id[4];
    uint32_t count;
    Points q(p.size());
    bool ok = fread(id, 1, 4, f) == 4 && !memcmp(id, "VRS1", 4) && fread(&count, 4, 1, f) == 1 &&
              count == q.size() && fread(q.data(), sizeof(vec3), count, f) == count &&
              fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (!ok)
        return false;
    for (auto v : q)
        if (!(dot(v, v) < 16.f))
            return false;
    end();
    remember();
    p.swap(q);
    normals();
    return true;
}
bool Sculpt::writeObj(const std::string &path, const Points &p, const std::vector<uvec3> &faces) {
    FILE *f = fopen((path + ".tmp").c_str(), "wb");
    if (!f)
        return false;
    fprintf(f, "# VrSculpting 0.1.0\no Escultura\n");
    for (auto v : p)
        fprintf(f, "v %.8g %.8g %.8g\n", v.x, v.y, v.z);
    fprintf(f, "s 1\n");
    for (auto v : faces)
        fprintf(f, "f %u %u %u\n", v.x + 1, v.y + 1, v.z + 1);
    return commit(f, path);
}
} // namespace vrs
