// Plays the fighters and animations made in Blender (see the art folder). They travel inside the game as one resource.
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

enum { HIPS, BELLY, CHEST, NECK, SKULL, CLAV_L, ARM_L, FORE_L, HAND_L, KNUC_L, TIP_L, CLAV_R, ARM_R, FORE_R, HAND_R, KNUC_R, TIP_R, THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, BLOCK_L, BLOCK_R, TAIL_A, TAIL_B, TAIL_C, BONES };
// These two must match art/body.py
inline const int BONE_PARENT[BONES] = {-1, 0, 1, 2, 3, 2, 5, 6, 7, 8, 9, 2, 11, 12, 13, 14, 15, 0, 17, 18, 0, 20, 21, 8, 14, 2, 25, 26};
inline const V3 BONE_AT[BONES] = {{0, 0.96f, 0}, {0, 1.08f, 0}, {0, 1.24f, 0}, {0, 1.49f, 0.01f}, {0, 1.57f, 0},
    {-0.04f, 1.44f, 0}, {-0.185f, 1.42f, 0}, {-0.185f, 1.14f, 0}, {-0.185f, 0.89f, 0}, {-0.185f, 0.80f, 0}, {-0.185f, 0.755f, 0},
    {0.04f, 1.44f, 0}, {0.185f, 1.42f, 0}, {0.185f, 1.14f, 0}, {0.185f, 0.89f, 0}, {0.185f, 0.80f, 0}, {0.185f, 0.755f, 0},
    {-0.095f, 0.93f, 0}, {-0.095f, 0.50f, 0}, {-0.095f, 0.09f, 0.02f}, {0.095f, 0.93f, 0}, {0.095f, 0.50f, 0}, {0.095f, 0.09f, 0.02f},
    {-0.185f, 0.80f, 0}, {0.185f, 0.80f, 0}, {0, 1.40f, 0.10f}, {0, 1.18f, 0.13f}, {0, 0.96f, 0.15f}};
inline bool is_arm(int b) { return (b >= CLAV_L && b <= TIP_L) || (b >= CLAV_R && b <= TIP_R) || b == BLOCK_L || b == BLOCK_R; }
inline bool is_leg(int b) { return b >= THIGH_L && b <= FOOT_R; }

struct Rig { V3 loc; Quat q[BONES]; }; // a pose: where the hips are, and how each bone is turned
inline Rig crossfade(const Rig& a, const Rig& b, float t) { Rig r; r.loc = mix(a.loc, b.loc, t); for (int i = 0; i < BONES; i++) r.q[i] = slerp(a.q[i], b.q[i], t); return r; }
struct Clip { int frames = 0; float secs = 1; bool loop = false; const float* data = nullptr; };
// Your own two fists: for each, right, up, towards you, roll, elbow, wrist. Then how it turns your head.
constexpr int FISTS = 15;
struct Fists { float v[FISTS] = {}; };
struct Art {
    Batch body[FIGHTER_COUNT], arms[FIGHTER_COUNT], legs[FIGHTER_COUNT], gear[4];
    std::map<std::string, Clip> clips, fists;
};
inline Art art;

inline float clip_at(const Clip& c, float t) { float f = c.loop ? t / c.secs - floorf(t / c.secs) : clampf(t / c.secs, 0, 1); return f * (c.frames - 1); }
inline Rig sample(const Clip& c, float t) { // a clip's pose at a moment
    Rig r;
    if (!c.frames) return r;
    float f = clip_at(c, t);
    int a = std::min((int)f, c.frames - 1), b = std::min(a + 1, c.frames - 1); f -= a;
    const int N = 3 + BONES * 4;
    const float *p = c.data + a * N, *q = c.data + b * N;
    r.loc = mix(V3{p[0], p[1], p[2]}, V3{q[0], q[1], q[2]}, f);
    for (int i = 0; i < BONES; i++) { const float *x = p + 3 + i * 4, *y = q + 3 + i * 4; r.q[i] = slerp(Quat{x[0], x[1], x[2], x[3]}, Quat{y[0], y[1], y[2], y[3]}, f); }
    return r;
}
inline Fists sample_fists(const Clip& c, float t) {
    Fists r;
    if (!c.frames) return r;
    float f = clip_at(c, t);
    int a = std::min((int)f, c.frames - 1), b = std::min(a + 1, c.frames - 1); f -= a;
    for (int i = 0; i < FISTS; i++) r.v[i] = lerpf(c.data[a * FISTS + i], c.data[b * FISTS + i], f);
    return r;
}
inline const Clip& find_clip(const std::map<std::string, Clip>& m, const std::string& name) { static const Clip none; auto it = m.find(name); return it == m.end() ? none : it->second; }
inline const Clip& clip(const std::string& name) { return find_clip(art.clips, name); }
inline const Clip& fist_clip_(const std::string& name) { return find_clip(art.fists, name); }

inline void load_art() {
    HRSRC res = FindResourceW(nullptr, L"ART", RT_RCDATA);
    const char* p = res ? (const char*)LockResource(LoadResource(nullptr, res)) : nullptr;
    if (!p || memcmp(p, "RWA2", 4)) fatal("The fighters are missing from the game file.");
    p += 4;
    auto u32 = [&] { uint32_t v; memcpy(&v, p, 4); p += 4; return v; };
    struct Mat { float c[3]; uint32_t kind; };
    std::vector<Mat> mats(u32());
    memcpy(mats.data(), p, mats.size() * sizeof(Mat)); p += mats.size() * sizeof(Mat);
#pragma pack(push, 1)
    struct Raw { int16_t p[3]; int8_t n[3]; uint8_t mat, ao, bone[4], weight[4]; };
#pragma pack(pop)
    for (uint32_t n = u32(); n; n--) {
        std::string name(p); p += 16;
        uint32_t count = u32(), corners = u32();
        const char* points = p; p += count * sizeof(Raw);
        Mesh all, arms, legs;
        for (uint32_t i = 0; i + 2 < corners; i += 3) {
            Vtx tri[3]; int in_arm = 0, in_leg = 0;
            for (int k = 0; k < 3; k++) {
                uint32_t id; memcpy(&id, p + (i + k) * 4, 4);
                Raw raw; memcpy(&raw, points + std::min(id, count - 1) * sizeof(Raw), sizeof raw);
                const Mat& m = mats[std::min<size_t>(raw.mat, mats.size() - 1)];
                Vtx& v = tri[k];
                v.p = V3{raw.p[0] / 8192.f, raw.p[1] / 8192.f, raw.p[2] / 8192.f}; v.n = norm(V3{float(raw.n[0]), float(raw.n[1]), float(raw.n[2])}); v.k = V3{m.c[0], m.c[1], m.c[2]}; v.ao = raw.ao / 255.f; v.mat = float(m.kind);
                for (int j = 0; j < 4; j++) { v.bone[j] = std::min<uint8_t>(raw.bone[j], BONES - 1); v.weight[j] = raw.weight[j]; }
                in_arm += is_arm(v.bone[0]); in_leg += is_leg(v.bone[0]);
            }
            for (auto& v : tri) { all.v.push_back(v); if (in_arm == 3) arms.v.push_back(v); if (in_leg == 3) legs.v.push_back(v); }
        }
        p += corners * 4;
        int i = name.back() - '0';
        if (name.rfind("glove", 0) == 0) art.gear[i & 3] = make_batch(all);
        else { i %= FIGHTER_COUNT; art.body[i] = make_batch(all); art.arms[i] = make_batch(arms); art.legs[i] = make_batch(legs); }
    }
    static std::vector<std::vector<float>> keep; // aligned copies
    keep.reserve(128);
    for (auto* m : {&art.clips, &art.fists}) {
        const int N = m == &art.clips ? 3 + BONES * 4 : FISTS;
        for (uint32_t n = u32(); n; n--) {
            std::string name(p); p += 16;
            Clip c;
            c.frames = (int)u32(); memcpy(&c.secs, p, 4); p += 4; c.loop = u32() != 0;
            keep.emplace_back(c.frames * N);
            memcpy(keep.back().data(), p, keep.back().size() * 4); p += keep.back().size() * 4;
            c.data = keep.back().data();
            (*m)[name] = c;
        }
    }
}
