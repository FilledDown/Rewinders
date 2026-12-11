// Plays the toys and animations made in Blender (see the art folder). They travel inside the game as one resource.
#pragma once
#include "mesh.h"
#include <map>

struct Quat { float x = 0, y = 0, z = 0, w = 1; };
inline Quat operator*(Quat a, Quat b) { return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z}; }
inline Quat conj(Quat a) { return {-a.x, -a.y, -a.z, a.w}; }
inline Quat about(V3 axis, float angle) { float s = sinf(angle / 2); return {axis.x * s, axis.y * s, axis.z * s, cosf(angle / 2)}; }
inline Quat slerp(Quat a, Quat b, float t) { // the short way round
    float k = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0 ? -t : t, u = 1 - t;
    Quat q{a.x * u + b.x * k, a.y * u + b.y * k, a.z * u + b.z * k, a.w * u + b.w * k};
    float l = 1 / sqrtf(std::max(1e-9f, q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w));
    return {q.x * l, q.y * l, q.z * l, q.w * l};
}
inline M4 matrix(Quat q, V3 p) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    return frame({1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)}, {2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)}, {2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y)}, p);
}

enum { HIPS, CHEST, SKULL, KEY, ARM_L, FORE_L, ARM_R, FORE_R, THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, BONES };
// These two must match art/toys.py
inline const int BONE_PARENT[BONES] = {-1, 0, 1, 1, 1, 4, 1, 6, 0, 8, 9, 0, 11, 12};
inline const V3 BONE_AT[BONES] = {{0, 0.78f, 0}, {0, 0.92f, 0}, {0, 1.46f, 0}, {0, 1.15f, 0.28f}, {-0.31f, 1.33f, 0}, {-0.31f, 1.05f, 0}, {0.31f, 1.33f, 0}, {0.31f, 1.05f, 0}, {-0.13f, 0.76f, 0}, {-0.13f, 0.42f, 0}, {-0.13f, 0.09f, 0}, {0.13f, 0.76f, 0}, {0.13f, 0.42f, 0}, {0.13f, 0.09f, 0}};

struct Rig { V3 loc; Quat q[BONES]; }; // a pose: where the hips are, and how each bone is turned
inline Rig crossfade(const Rig& a, const Rig& b, float t) { Rig r; r.loc = mix(a.loc, b.loc, t); for (int i = 0; i < BONES; i++) r.q[i] = slerp(a.q[i], b.q[i], t); return r; }
struct Clip { int frames = 0; float secs = 1; bool loop = false; const float* data = nullptr; };
struct ToyBox {
    Batch part[6][BONES], key, glove[4];
    std::map<std::string, Clip> clips;
} toys_;

// A clip's pose at a moment, or at a fraction of its length.
inline Rig sample(const Clip& c, float t) {
    Rig r;
    if (!c.frames) return r;
    float f = c.loop ? t / c.secs - floorf(t / c.secs) : clampf(t / c.secs, 0, 1);
    f *= c.frames - 1;
    int a = std::min((int)f, c.frames - 1), b = std::min(a + 1, c.frames - 1); f -= a;
    const int N = 3 + BONES * 4;
    const float *p = c.data + a * N, *q = c.data + b * N;
    r.loc = mix(V3{p[0], p[1], p[2]}, V3{q[0], q[1], q[2]}, f);
    for (int i = 0; i < BONES; i++) { const float *x = p + 3 + i * 4, *y = q + 3 + i * 4; r.q[i] = slerp(Quat{x[0], x[1], x[2], x[3]}, Quat{y[0], y[1], y[2], y[3]}, f); }
    return r;
}
inline const Clip& clip(const char* name) { static const Clip none; auto it = toys_.clips.find(name); return it == toys_.clips.end() ? none : it->second; }

inline void load_toys() {
    HRSRC res = FindResourceW(nullptr, L"TOYS", RT_RCDATA);
    const char* p = res ? (const char*)LockResource(LoadResource(nullptr, res)) : nullptr;
    if (!p || memcmp(p, "RWT1", 4)) fatal("The toys are missing from the game file.");
    p += 4;
    auto u32 = [&] { uint32_t v; memcpy(&v, p, 4); p += 4; return v; };
    struct Mat { float c[3]; uint32_t kind; };
    std::vector<Mat> mats(u32());
    memcpy(mats.data(), p, mats.size() * sizeof(Mat)); p += mats.size() * sizeof(Mat);
    static const char* NAMES[BONES] = {"hips", "chest", "head", "key", "armL", "foreL", "armR", "foreR", "thighL", "shinL", "footL", "thighR", "shinR", "footR"};
    for (uint32_t n = u32(); n; n--) {
        std::string name(p); p += 24;
        uint32_t count = u32();
        Mesh m;
        m.v.reserve(count);
        struct Raw { int16_t p[3]; int8_t n[3]; uint8_t mat; } raw;
        for (uint32_t i = 0; i < count; i++) {
            memcpy(&raw, p, 10); p += 10;
            const Mat& k = mats[std::min<size_t>(raw.mat, mats.size() - 1)];
            m.v.push_back({V3{raw.p[0] / 8192.f, raw.p[1] / 8192.f, raw.p[2] / 8192.f}, norm(V3{float(raw.n[0]), float(raw.n[1]), float(raw.n[2])}), V3{k.c[0], k.c[1], k.c[2]}, 1, float(k.kind)});
        }
        Batch b = make_batch(m);
        std::string toy = name.substr(0, name.find('.')), bone = name.substr(name.find('.') + 1);
        if (toy == "key") toys_.key = b;
        else if (toy.rfind("glove", 0) == 0) toys_.glove[toy[5] - '0'] = b;
        else for (int i = 0; i < BONES; i++) if (bone == NAMES[i]) toys_.part[toy[7] - '0'][i] = b;
    }
    for (uint32_t n = u32(); n; n--) {
        std::string name(p); p += 16;
        Clip c;
        c.frames = (int)u32(); memcpy(&c.secs, p, 4); p += 4; c.loop = u32() != 0;
        static std::vector<std::vector<float>> keep; // aligned copies
        static const bool once = (keep.reserve(64), true); (void)once;
        keep.emplace_back(c.frames * (3 + BONES * 4));
        memcpy(keep.back().data(), p, keep.back().size() * 4); p += keep.back().size() * 4;
        c.data = keep.back().data();
        toys_.clips[name] = c;
    }
}
