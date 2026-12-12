// builds the station, the train and the old tin fighters out of triangles in code
#pragma once
#include "mesh.h"
#include "sim.h"

inline const V3 PAINT{2, 1, 0}; // red > 1.5 means use the player's colour

inline void quad(Mesh& m, V3 a, V3 b, V3 c, V3 d, V3 k) { m.tri(a, b, c, k); m.tri(a, c, d, k); }
template <class T> requires std::is_same_v<T, M4>
inline void slab(Mesh& m, const T& t, V3 half, V3 k, int mat) {
    m.mat = float(mat);
    const V3 ax[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    const float h[3] = {half.x, half.y, half.z};
    for (int f = 0; f < 6; f++) {
        int a = f / 2; float s = f % 2 ? -1.f : 1.f;
        V3 n = ax[a] * (h[a] * s), u = ax[(a + 1) % 3] * h[(a + 1) % 3], v = ax[(a + 2) % 3] * (h[(a + 2) % 3] * s);
        quad(m, apply(t, n - u - v), apply(t, n + u - v), apply(t, n + u + v), apply(t, n - u + v), k);
    }
}
inline void slab(Mesh& m, V3 c, V3 half, V3 k, int mat) { slab(m, move(c), half, k, mat); }
inline Mesh of(Mesh m, int mat) { for (auto& v : m.v) v.mat = float(mat); return m; }
inline Mesh ring(float R, float r, V3 k, int n = 22, int s = 8) {
    Mesh m; m.mat = BRASS;
    auto at = [&](int i, int j) { float a = TAU * i / n, b = TAU * j / s; return V3{cosf(a) * (R + r * cosf(b)), sinf(a) * (R + r * cosf(b)), r * sinf(b)}; };
    for (int i = 0; i < n; i++) for (int j = 0; j < s; j++) quad(m, at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1), k);
    for (auto& v : m.v) v.n = norm(v.p - norm(V3{v.p.x, v.p.y, 0}) * R);
    return m;
}
inline Mesh rod(float r, float z0, float z1, V3 k, int mat, float r2 = -1) {
    Mesh out; out.add(of(tube(r2 < 0 ? r : r2, r, z1 - z0, 14, true, plain(k)), mat), move({0, 0, (z0 + z1) / 2}) * rotX(PI / 2));
    return out;
}

// --- the station ---
// paints a box, works out AO and lamp light per patch
inline void bake_box(Mesh& m, const Box& b, const std::vector<V3>& lamps) {
    m.mat = float(b.mat);
    const float lo[3] = {b.lo.x, b.lo.y, b.lo.z}, hi[3] = {b.hi.x, b.hi.y, b.hi.z};
    const V3 ax[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int f = 0; f < 6; f++) {
        int a = f / 2, p = (a + 1) % 3, q = (a + 2) % 3;
        bool neg = f % 2;
        if (a == 1 && neg && b.lo.y <= 0.01f) continue;
        V3 n = ax[a] * (neg ? -1.f : 1.f), base = ax[a] * (neg ? lo[a] : hi[a]) + ax[p] * lo[p] + ax[q] * lo[q];
        V3 U = ax[p] * (hi[p] - lo[p]), Q = ax[q] * (hi[q] - lo[q]);
        int nu = (int)clampf(ceilf(len(U) / 0.8f), 1, 80), nv = (int)clampf(ceilf(len(Q) / 0.8f), 1, 80);
        std::vector<float> ao((nu + 1) * (nv + 1)), lit(ao.size());
        auto at = [&](int i, int j) { return base + U * (float(i) / nu) + Q * (float(j) / nv); };
        for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) {
            V3 o = at(i, j) + n * 0.03f;
            float& A = ao[j * (nu + 1) + i]; float& L = lit[j * (nu + 1) + i];
            bool inside = false;
            for (auto& s : arena.boxes) inside |= &s != &b && o.x > s.lo.x && o.x < s.hi.x && o.y > s.lo.y && o.y < s.hi.y && o.z > s.lo.z && o.z < s.hi.z;
            if (inside) { A = 0.4f; L = 0; continue; }
            V3 x = norm(cross(n, fabsf(n.y) > 0.5f ? V3{1, 0, 0} : V3{0, 1, 0})), z = cross(n, x);
            float dark = 0;
            const int RAYS = 28;
            for (int r = 0; r < RAYS; r++) {
                float c = (r + 0.5f) / RAYS, rr = sqrtf(c), th = r * 2.399963f;
                V3 d = x * (cosf(th) * rr) + z * (sinf(th) * rr) + n * sqrtf(1 - c);
                dark += 1 - wall_ray(o, d, 5) / 5;
            }
            A = clampf(1 - 0.95f * dark / RAYS, 0.12f, 1);
            for (auto& l : lamps) {
                V3 d = l - o; float dist = len(d), face = dot(d, n) / dist;
                if (dist < 11 && face > 0 && wall_ray(o, d * (1 / dist), dist) >= dist - 0.01f) L += face * 2.2f / (1 + dist * dist * 0.22f);
            }
        }
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) {
            int id[4] = {j * (nu + 1) + i, j * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i};
            V3 c[4] = {at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)};
            if (neg) { std::swap(id[1], id[3]); std::swap(c[1], c[3]); }
            int s = ao[id[0]] + ao[id[2]] < ao[id[1]] + ao[id[3]] ? 1 : 0; // split along the smoother diagonal
            for (int t : {0, 1, 2, 0, 2, 3}) { int k = (t + s) % 4; m.v.push_back({c[k], n, b.col, ao[id[k]], float(b.mat), lit[id[k]]}); }
        }
    }
}
inline void dress_traversal(Mesh& m) {
    using namespace paint;
    // trampolines and zip lines
    for (auto& p : arena.pads) {
        m.add(of(ring(1.0f, 0.09f, RED, 28, 10), ENAMEL), move(p + V3{0, 0.24f, 0}) * rotX(PI / 2));
        m.add(of(lathe({{0, 0.2f}, {0.95f, 0.22f}, {0.95f, 0.18f}, {0, 0.18f}}, 28, true, plain(INK)), IRON), move(p));
        m.add(of(lathe({{0, 0.24f}, {0.4f, 0.235f}}, 24, true, plain(YELLOW)), ENAMEL), move(p));
        for (int i = 0; i < 6; i++) slab(m, move(p) * rotY(TAU * i / 6) * move({0.98f, 0.12f, 0}), {0.05f, 0.12f, 0.05f}, CREAM, ENAMEL);
    }
    for (auto& z : arena.zips) {
        V3 d = z.b - z.a; float l = len(d); V3 f = d * (1 / l), x = norm(cross({0, 1, 0}, f));
        slab(m, frame(x, cross(f, x), f, (z.a + z.b) * 0.5f), {0.03f, 0.03f, l / 2}, YELLOW, GLOW);
        for (V3 e : {z.a, z.b}) { float y = floor_under(e.x, e.z, e.y); slab(m, {e.x, (y + e.y) / 2, e.z}, {0.07f, (e.y - y) / 2, 0.07f}, YELLOW, ENAMEL); m.add(of(ball(0.14f, 1, 8, 12, true, RED), ENAMEL), move(e)); }
    }
}
// depot details. nothing here has collision so it hugs the walls/floor
inline void dress_depot(Mesh& m) {
    using namespace paint;
    const V3 dark = hex(0x1C1D21), yellow = hex(0xE0B020), white = hex(0xD8D6CC), wood_ = hex(0x8A6440), steel = hex(0x55595F);
    for (auto& b : arena.boxes) {
        const V3 s = b.hi - b.lo; const bool along_x = s.x > s.z;
        if (b.mat != ENAMEL || s.y < 2 || s.y > 2.4f || std::max(s.x, s.z) < 5.5f || std::min(s.x, s.z) > 2.6f) continue;
        const V3 c = (b.lo + b.hi) * 0.5f, rib = b.col * 0.72f;
        const float len_ = along_x ? s.x : s.z, wid = along_x ? s.z : s.x;
        for (float u = -len_ / 2 + 0.3f; u < len_ / 2 - 0.2f; u += 0.42f) for (float side : {-1.f, 1.f}) {
            const V3 at = along_x ? V3{c.x + u, c.y, c.z + side * (wid / 2 + 0.02f)} : V3{c.x + side * (wid / 2 + 0.02f), c.y, c.z + u};
            slab(m, at, along_x ? V3{0.05f, s.y / 2 - 0.08f, 0.025f} : V3{0.025f, s.y / 2 - 0.08f, 0.05f}, rib, ENAMEL);
        }
        for (float end : {-1.f, 1.f}) {
            const V3 face = along_x ? V3{c.x + end * (len_ / 2 + 0.02f), c.y, c.z} : V3{c.x, c.y, c.z + end * (len_ / 2 + 0.02f)};
            for (float k : {-0.35f, 0.35f}) { const V3 bar = along_x ? face + V3{0, 0, k * wid} : face + V3{k * wid, 0, 0}; slab(m, bar, V3{0.03f, s.y / 2 - 0.1f, 0.03f}, steel, IRON); }
            slab(m, face, along_x ? V3{0.02f, s.y / 2 - 0.06f, 0.012f} : V3{0.012f, s.y / 2 - 0.06f, 0.02f}, dark, IRON);
            slab(m, face + V3{0, s.y / 2 - 0.12f, 0}, along_x ? V3{0.025f, 0.05f, wid / 2 - 0.05f} : V3{wid / 2 - 0.05f, 0.05f, 0.025f}, white, ENAMEL);
        }
    }
    // lane markings, dashed, and hatching outside each warehouse door
    for (float z : {-12.f, 12.f}) for (float x = -36; x < 36; x += 3) slab(m, {x, 0.012f, z}, {0.9f, 0.01f, 0.07f}, yellow, ENAMEL);
    for (float x : {-13.f, 13.f}) for (float z = -9; z < 10; z += 3) slab(m, {x, 0.012f, z}, {0.07f, 0.01f, 0.9f}, yellow, ENAMEL);
    for (auto [dx, dz] : {std::pair{0.f, -1.f}, {0.f, 1.f}, {-1.f, 0.f}, {1.f, 0.f}}) for (int k = -3; k <= 3; k++) {
        const V3 at{dx * 9 + (dz != 0 ? k * 0.55f : dx * 1.6f), 0.013f, dz * 8.6f + (dx != 0 ? k * 0.55f : dz * 0.2f)};
        slab(m, move(at) * rotY(0.785f), {0.06f, 0.01f, 0.5f}, white, ENAMEL);
    }
    // the warehouse: a hazard band round its foot and a lip round the roof
    for (float s : {-1.f, 1.f}) for (float u = -9.8f; u < 9.8f; u += 0.8f) {
        const bool door = fabsf(u) < 1.7f; if (door) continue;
        const V3 col_ = int(floorf(u / 0.8f)) % 2 ? yellow : dark;
        slab(m, {u + 0.4f, 0.35f, s * 7.23f}, {0.4f, 0.35f, 0.02f}, col_, ENAMEL);
        if (fabsf(u) < 6.8f) slab(m, {s * 10.23f, 0.35f, u + 0.4f}, {0.02f, 0.35f, 0.4f}, col_, ENAMEL);
    }
    for (float s : {-1.f, 1.f}) { slab(m, {0, 6.2f, s * 7.25f}, {10.3f, 0.12f, 0.06f}, yellow, ENAMEL); slab(m, {s * 10.3f, 6.2f, 0}, {0.06f, 0.12f, 7.3f}, yellow, ENAMEL); }
    // lamp heads on the poles
    for (auto& l : arena.lamps) if (l.y > 6.5f) { slab(m, {l.x, l.y + 0.12f, l.z}, {0.45f, 0.08f, 0.18f}, steel, IRON); slab(m, {l.x, l.y + 0.03f, l.z}, {0.38f, 0.02f, 0.13f}, hex(0xFFD49A), GLOW); }
    // pallets and barrels along the outer walls
    for (int i = 0; i < 18; i++) {
        const float t = i / 18.f * 4; const int side = int(t); const float f = t - side;
        const V3 at = side == 0 ? V3{-36 + f * 72, 0, -28.4f} : side == 1 ? V3{38.4f, 0, -26 + f * 52} : side == 2 ? V3{36 - f * 72, 0, 28.4f} : V3{-38.4f, 0, 26 - f * 52};
        if (i % 3 == 0) { for (int k = 0; k < 3; k++) slab(m, at + V3{0, 0.06f + k * 0.13f, 0}, {0.6f, 0.05f, 0.5f}, wood_ * (0.85f + 0.1f * k), WOOD); }
        else { const V3 bc = i % 2 ? hex(0x2F5DA8) : hex(0xA4442E); m.add(of(tube(0.3f, 0.3f, 0.9f, 10, true, plain(bc)), ENAMEL), move(at + V3{0, 0.45f, 0})); slab(m, at + V3{0, 0.9f, 0}, {0.22f, 0.01f, 0.22f}, bc * 0.6f, IRON); }
    }
}
inline void dress_skyline(Mesh& m) {
    using namespace paint;
    for (auto& l : arena.lamps) {
        float y = floor_under(l.x, l.z, l.y);
        slab(m, {l.x, (y + l.y) / 2, l.z}, {0.06f, (l.y - y) / 2, 0.06f}, INK, IRON);
        m.add(of(lathe({{0.06f, 0.3f}, {0.34f, 0.05f}, {0.36f, 0}, {0.05f, 0.02f}}, 16, true, plain(BRASSY)), BRASS), move(l));
        m.add(of(ball(0.17f, 1, 8, 12, true, {1, 0.62f, 0.28f}), GLOW), move(l - V3{0, 0.08f, 0}));
    }
    // neon clock faces on the billboards
    auto neon = [&](V3 p, float yaw, V3 c) {
        M4 f = move(p) * rotY(yaw);
        m.add(of(ring(1.4f, 0.07f, c, 32, 8), GLOW), f);
        for (int k = 0; k < 12; k++) slab(m, f * rotZ(TAU * k / 12) * move({0, 1.12f, 0}), {k % 3 ? 0.03f : 0.06f, 0.1f, 0.03f}, c, GLOW);
        slab(m, f * rotZ(0.7f) * move({0, 0.4f, 0}), {0.05f, 0.42f, 0.03f}, c, GLOW); slab(m, f * rotZ(-1.2f) * move({0, 0.55f, 0}), {0.035f, 0.55f, 0.03f}, c, GLOW);
    };
    const V3 hot = hex(0xFF5A7A), cool = hex(0x4AD8E8), warm = hex(0xFFC24A);
    neon({-11.2f, 5.6f, -10.7f}, 0, warm); neon({10.2f, 5.6f, -10.9f}, 0, hot); neon({-14.7f, 4.8f, 7.5f}, PI / 2, cool); neon({11.1f, 6.2f, 8}, -PI / 2, warm); neon({0, 7.2f, 1.7f}, 0, cool);
    for (V3 p : {V3{0, 4.6f, 7.08f}, {0, 1.7f, 20.06f}}) slab(m, p, {7, 0.05f, 0.04f}, hot, GLOW);
    slab(m, {-8.06f, 4.6f, 0}, {0.04f, 0.05f, 6.6f}, cool, GLOW); slab(m, {8.06f, 4.6f, 0}, {0.04f, 0.05f, 6.6f}, cool, GLOW);
    m.add(of(tube(0.1f, 2.1f, 1.2f, 20, true, plain(RED)), ENAMEL), move({0, 9.6f, 0}));
    // the city beyond, and the haze below
    Rng r(4);
    for (int i = 0; i < 46; i++) {
        float a = TAU * i / 46 + r.in(-0.05f, 0.05f), R = r.in(52, 92), h = r.in(16, 46), w = r.in(4, 9);
        V3 c{cosf(a) * R, 0, sinf(a) * R};
        slab(m, {c.x, h / 2 - 12, c.z}, {w, h / 2 + 12, w}, mix(hex(0x4A4670), hex(0x7A5078), r.f()), STONE);
        for (int k = 0; k < 14; k++) { float y = r.in(8, h - 2); if (y > 4) slab(m, {c.x - (c.x > 0 ? w + 0.1f : -w - 0.1f), y, c.z + r.in(-w, w) * 0.8f}, {0.1f, 0.6f, 0.4f}, hex(0xFFC070) * r.in(0.2f, 0.7f), GLOW); }
    }
    slab(m, {0, -16, 0}, {140, 0.2f, 140}, hex(0xB0607A) * 0.22f, GLOW);
    // roof clutter: antennas on the AC units, vent pipes, skylights, string lights over the plaza
    for (auto& b : arena.boxes) {
        const V3 s = b.hi - b.lo, c = (b.lo + b.hi) * 0.5f;
        if (b.mat != IRON || fabsf(s.y - 1.1f) > 0.05f) continue; // the AC units
        slab(m, {c.x, b.hi.y + 0.02f, c.z}, {s.x / 2 - 0.15f, 0.02f, s.z / 2 - 0.15f}, INK, IRON); // fan grille
        m.add(of(ring(0.32f, 0.04f, hex(0x8A8E96), 16, 6), IRON), move({c.x, b.hi.y + 0.05f, c.z}) * rotX(PI / 2));
        if (int(fabsf(c.x * 3 + c.z)) % 3 == 0) { slab(m, {b.lo.x + 0.2f, b.hi.y + 0.9f, b.lo.z + 0.2f}, {0.03f, 0.9f, 0.03f}, hex(0x9A9EA6), IRON); slab(m, {b.lo.x + 0.2f, b.hi.y + 1.6f, b.lo.z + 0.2f}, {0.35f, 0.02f, 0.02f}, hex(0x9A9EA6), IRON); m.add(of(ball(0.05f, 1, 6, 8, true, {1, 0.2f, 0.15f}), GLOW), move({b.lo.x + 0.2f, b.hi.y + 1.82f, b.lo.z + 0.2f})); }
    }
    const float vents[][3] = {{-20, 3, -18}, {-16.5f, 3, -12}, {-27, 1, 5}, {-20, 1, 18}, {20, 2, -15}, {27, 2, -11}, {17, 4, 2}, {27, 4, 16}, {-6, 0, 18.5f}, {6, 0, 13.5f}, {-2, 1, -18.5f}};
    for (auto& v : vents) { m.add(of(tube(0.14f, 0.14f, 0.9f, 10, true, plain(hex(0x8A8E96))), IRON), move({v[0], v[1] + 0.45f, v[2]})); m.add(of(lathe({{0, 0.22f}, {0.26f, 0.06f}, {0.26f, 0}}, 10, true, plain(hex(0x6A6E76))), IRON), move({v[0], v[1] + 0.92f, v[2]})); }
    const float skylights[][4] = {{-24, 3, -10, 0}, {21, 2, -16, 1}, {22, 4, 9, 0}, {-23, 1, 14, 1}, {-1, 0, 15.5f, 0}};
    for (auto& k : skylights) { const V3 at{k[0], k[1] + 0.03f, k[2]}; const V3 h = k[3] > 0 ? V3{1.4f, 0.02f, 0.9f} : V3{0.9f, 0.02f, 1.4f}; slab(m, at, h + V3{0.12f, 0.03f, 0.12f}, INK, IRON); slab(m, at + V3{0, 0.03f, 0}, h, hex(0xFFC27A) * 0.5f, GLOW); }
    for (int line = 0; line < 2; line++) for (int i = 0; i <= 24; i++) { // two strings of bulbs across the plaza, sagging a little
        const float f = i / 24.f, x = -7.5f + f * 15, z = line ? 6.2f - f * 12.4f : -6.2f + f * 12.4f, y = 8.6f - sinf(f * PI) * 0.9f;
        m.add(of(ball(0.06f, 1, 6, 8, true, i % 3 == 0 ? V3{1, 0.45f, 0.6f} : i % 3 == 1 ? V3{1, 0.8f, 0.35f} : V3{0.35f, 0.9f, 1}), GLOW), move({x, y, z}));
    }
}
inline Mesh make_station() {
    using namespace paint;
    const auto& lamps = arena.lamps;
    size_t N = arena.boxes.size();
    std::vector<Mesh> parts(N);
    std::vector<std::thread> crew;
    std::atomic<size_t> next{0};
    for (unsigned i = 0; i < std::max(2u, std::thread::hardware_concurrency()); i++) crew.emplace_back([&] { for (size_t k; (k = next++) < N;) bake_box(parts[k], arena.boxes[k], lamps); });
    for (auto& t : crew) t.join();
    Mesh m;
    for (auto& p : parts) m.v.insert(m.v.end(), p.v.begin(), p.v.end());

    // decoration, no collision
    dress_traversal(m);
    if (arena.drop) { dress_skyline(m); return m; }
    if (!arena.train) { dress_depot(m); return m; } // rails and platforms are Terminus's
    for (float z : {15.2f, 16.8f}) slab(m, {0, 0.1f, z}, {30, 0.08f, 0.06f}, hex(0x8C8F94), BRASS);
    for (float x = -29.5f; x < 30; x += 1) slab(m, {x, 0.02f, 16}, {0.14f, 0.05f, 1.3f}, OAK * 0.5f, WOOD);
    for (float z : {13.8f, 18.2f}) slab(m, {0, 0.905f, z}, {30, 0.01f, 0.16f}, CREAM, ENAMEL);
    for (float s : {-1.f, 1.f}) {
        slab(m, {s * 29.99f, 2.3f, 16}, {0.02f, 2.3f, 2}, {0.004f, 0.004f, 0.005f}, STONE);
        slab(m, {s * 29.95f, 4.7f, 16}, {0.1f, 0.2f, 2.4f}, CREAM, ENAMEL);
        for (float z : {13.8f, 18.2f}) slab(m, {s * 29.95f, 2.8f, z}, {0.1f, 1.9f, 0.2f}, CREAM, ENAMEL);
    }
    // roof arches
    const V3 rib = hex(0x3F5F63);
    for (float x : {-24.f, -12.f, 0.f, 12.f, 24.f}) {
        V3 was;
        for (int i = 0; i <= 18; i++) {
            float a = PI * i / 18;
            V3 p{x, 10.5f + sinf(a) * 7, -cosf(a) * 22};
            if (i) {
                V3 d = p - was; float l = len(d); V3 z = d * (1 / l), y = cross(z, {1, 0, 0});
                slab(m, frame({1, 0, 0}, y, z, (p + was) * 0.5f), {0.22f, 0.3f, l / 2 + 0.04f}, rib, IRON);
            }
            was = p;
        }
    }
    for (int i = 3; i <= 15; i += 3) { float a = PI * i / 18; slab(m, {0, 10.5f + sinf(a) * 7, -cosf(a) * 22}, {30, 0.12f, 0.12f}, rib, IRON); }
    // lamps: a brass hood over a warm globe, on a rod
    for (auto& l : arena.lamps) {
        if (l.y < 2) { slab(m, l + V3{0, 0.2f, 0}, {0.5f, 0.02f, 0.06f}, hex(0xFFB868), GLOW); continue; }
        float up = l.z < -15 ? 0.4f : l.z > 15 ? 0.4f : 7.5f;
        slab(m, l + V3{0, up / 2 + 0.15f, 0}, {0.025f, up / 2, 0.025f}, INK, IRON);
        m.add(of(lathe({{0.06f, 0.35f}, {0.34f, 0.05f}, {0.36f, 0}, {0.05f, 0.02f}}, 16, true, plain(BRASSY)), BRASS), move(l));
        m.add(of(ball(0.16f, 1, 8, 12, true, {1, 0.72f, 0.38f}), GLOW), move(l - V3{0, 0.08f, 0}));
    }
    // the station clock, on the north wall
    M4 face = move({0, 9.2f, -21.85f});
    m.add(of(rod(3.9f, -0.15f, 0.1f, BRASSY, BRASS), BRASS), face);
    m.add(of(rod(3.55f, 0, 0.14f, CREAM, ENAMEL), ENAMEL), face);
    for (int i = 0; i < 60; i++) { float a = TAU * i / 60; bool big = i % 12 == 0; slab(m, face * rotZ(a) * move({0, big ? 3.0f : 3.25f, 0.16f}), {big ? 0.1f : 0.03f, big ? 0.36f : 0.14f, 0.02f}, INK, ENAMEL); }
    // kiosk clocks and awning
    slab(m, {0, 5.35f, 0}, {1.7f, 0.15f, 1.7f}, CREAM, ENAMEL);
    slab(m, {0, 3.0f, 0}, {1.34f, 0.5f, 1.34f}, CREAM, ENAMEL);
    for (int i = 0; i < 4; i++) {
        M4 f = rotY(i * PI / 2) * move({0, 4.4f, 1.3f});
        m.add(rod(0.62f, 0, 0.05f, BRASSY, BRASS), f); m.add(rod(0.54f, 0, 0.07f, CREAM, ENAMEL), f);
        for (int k = 0; k < 12; k++) slab(m, f * rotZ(TAU * k / 12) * move({0, 0.45f, 0.07f}), {0.02f, 0.06f, 0.01f}, INK, ENAMEL);
        slab(m, f * rotZ(0.9f) * move({0, 0.14f, 0.075f}), {0.03f, 0.18f, 0.01f}, INK, ENAMEL); slab(m, f * rotZ(-0.6f) * move({0, 0.2f, 0.08f}), {0.02f, 0.24f, 0.01f}, RED, ENAMEL);
    }
    // posters on the walls and departure boards under the gallery
    const V3 poster[5] = {hex(0xD94A3A), hex(0x2F5DA8), hex(0xE0B020), hex(0x3E8A5A), hex(0x8A4AA8)};
    int pn = 0;
    for (float x = -26; x <= 26; x += 6.5f) { if (fabsf(x) < 3) continue; const V3 c = poster[pn++ % 5]; slab(m, {x, 2.2f, 21.97f}, {0.75f, 1.0f, 0.02f}, CREAM, ENAMEL); slab(m, {x, 2.25f, 21.94f}, {0.65f, 0.88f, 0.02f}, c, ENAMEL); slab(m, {x, 2.65f, 21.92f}, {0.5f, 0.12f, 0.01f}, CREAM, ENAMEL); }
    for (float z : {-10.f, -2.f, 6.f}) for (float s : {-1.f, 1.f}) { const V3 c = poster[pn++ % 5]; slab(m, {s * 29.97f, 3.8f, z}, {0.02f, 1.0f, 0.75f}, CREAM, ENAMEL); slab(m, {s * 29.94f, 3.85f, z}, {0.02f, 0.88f, 0.65f}, c, ENAMEL); }
    for (float x : {-10.f, 10.f}) {
        slab(m, {x, 7.0f, -16.55f}, {1.6f, 0.55f, 0.08f}, hex(0x101114), IRON);
        for (int r = 0; r < 4; r++) slab(m, {x - 0.25f, 7.32f - r * 0.2f, -16.46f}, {1.15f, 0.05f, 0.01f}, hex(0xFFB030) * (r ? 0.55f : 0.9f), GLOW);
        for (float s : {-1.f, 1.f}) slab(m, {x + s * 1.3f, 8.6f, -16.55f}, {0.02f, 1.05f, 0.02f}, INK, IRON);
    }
    // light strips
    for (float s : {-1.f, 1.f}) { slab(m, {0, 2.36f, s * 6.02f}, {9, 0.03f, 0.03f}, VOLT, GLOW); slab(m, {s * 9.02f, 2.36f, 0}, {0.03f, 0.03f, 6}, VOLT, GLOW); }
    slab(m, {0, 3.75f, -16.46f}, {20, 0.04f, 0.03f}, HOT, GLOW);
    for (float z : {13.98f, 18.02f}) slab(m, {0, 0.8f, z}, {30, 0.03f, 0.03f}, ICE, GLOW);
    for (float s : {-1.f, 1.f}) for (float y : {0.06f, 2.0f}) slab(m, {s * 1.57f, y, 0}, {0.02f, 0.02f, 6}, ICE, GLOW);
    for (float s : {-1.f, 1.f}) for (float z : {-13.f, -4.f, 5.f}) slab(m, {s * 29.95f, 2.31f, z}, {0.03f, 0.04f, 3.5f}, s < 0 ? ICE : VOLT, GLOW);
    const struct { float x, z; V3 c; } flags[] = {{-24, -14, GREEN}, {-24, 2, GREEN}, {24, -14, YELLOW}, {24, 2, YELLOW}, {-12, -18, RED}, {12, -18, RED}, {-12, 10, BLUE}, {12, 10, BLUE}};
    for (auto& f : flags) { slab(m, {f.x, 9.2f, f.z}, {0.03f, 1.5f, 0.75f}, f.c, WOOD); slab(m, {f.x, 9.2f, f.z}, {0.04f, 1.1f, 0.16f}, CREAM, WOOD); slab(m, {f.x, 10.75f, f.z}, {0.06f, 0.06f, 0.9f}, BRASSY, BRASS); }
    // railings along the gallery and footbridge
    for (float x = -19.5f; x < 20; x += 1) slab(m, {x, 4.96f, -16.6f}, {0.06f, 0.06f, 0.06f}, BRASSY, BRASS);
    for (auto [x, z] : {std::pair{20.5f, -10.f}, {26.f, -5.5f}, {20.5f, -1.f}, {26.f, 3.5f}, {20.5f, 7.5f}}) {
        for (int i = 0; i < 8; i += 2) slab(m, {x - 1.75f + i * 0.5f, 2.5f, z}, {0.25f, 0.115f, 1.27f}, CREAM, ENAMEL);
    }
    return m;
}

// --- the train ---
inline Mesh make_train() {
    using namespace paint;
    Mesh m;
    for (int car = -1; car <= 1; car++) {
        float x = car * 8.f;
        slab(m, {x, 1.75f, 0}, {3.8f, 1.2f, 1.4f}, car ? RED : BLUE, ENAMEL);
        slab(m, {x, 0.5f, 0}, {3.9f, 0.18f, 1.2f}, INK, IRON);
        slab(m, {x, 1.25f, 0}, {3.82f, 0.1f, 1.42f}, CREAM, ENAMEL);
        Mesh roof = of(tube(1.45f, 1.45f, 7.8f, 20, true, plain(CREAM)), ENAMEL);
        m.add(roof, move({x, 2.9f, 0}) * scale({1, 0.42f, 1}) * rotZ(PI / 2));
        for (int i = -3; i <= 3; i++) for (float s : {-1.f, 1.f}) slab(m, {x + i * 1.02f, 2.3f, s * 1.41f}, {0.36f, 0.4f, 0.02f}, {1, 0.78f, 0.45f}, GLOW);
        for (float wx : {-2.6f, -1.6f, 1.6f, 2.6f}) for (float s : {-1.f, 1.f}) m.add(rod(0.42f, -0.06f, 0.06f, BRASSY, BRASS), move({x + wx, 0.42f, s * 1.2f}));
    }
    for (float s : {-1.f, 1.f}) {
        m.add(of(ball(0.34f, 1, 10, 14, true, {1, 0.85f, 0.55f}), GLOW), move({s * 12, 1.7f, 0}));
        slab(m, {s * 11.95f, 0.45f, 0}, {0.3f, 0.3f, 1.3f}, BRASSY, BRASS);
    }
    return m;
}

