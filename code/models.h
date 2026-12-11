// Everything you can see, built from triangles: the station, the train, the tin fighters and their weapons.
#pragma once
#include "mesh.h"
#include "sim.h"

inline const V3 PAINT{2, 1, 0}, PAINT_DARK{2, 0.55f, 0}; // red above 1.5 means "the player's own colour"

inline void quad(Mesh& m, V3 a, V3 b, V3 c, V3 d, V3 k) { m.tri(a, b, c, k); m.tri(a, c, d, k); }
template <class T> requires std::is_same_v<T, M4> // so that {x, y, z} can only mean the other one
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
inline Mesh ring(float R, float r, V3 k, int n = 22, int s = 8) { // lies in the XY plane
    Mesh m; m.mat = BRASS;
    auto at = [&](int i, int j) { float a = TAU * i / n, b = TAU * j / s; return V3{cosf(a) * (R + r * cosf(b)), sinf(a) * (R + r * cosf(b)), r * sinf(b)}; };
    for (int i = 0; i < n; i++) for (int j = 0; j < s; j++) quad(m, at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1), k);
    for (auto& v : m.v) v.n = norm(v.p - norm(V3{v.p.x, v.p.y, 0}) * R);
    return m;
}
inline Mesh rod(float r, float z0, float z1, V3 k, int mat, float r2 = -1) { // a tube along Z
    Mesh out; out.add(of(tube(r2 < 0 ? r : r2, r, z1 - z0, 14, true, plain(k)), mat), move({0, 0, (z0 + z1) / 2}) * rotX(PI / 2));
    return out;
}

// --- the station ------------------------------------------------------------
// Paints one box, working out how enclosed and how lamp-lit each patch of it is.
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
    // Trampolines and zip lines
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
inline void dress_skyline(Mesh& m) {
    using namespace paint;
    for (auto& l : arena.lamps) { // street lamps
        float y = floor_under(l.x, l.z, l.y);
        slab(m, {l.x, (y + l.y) / 2, l.z}, {0.06f, (l.y - y) / 2, 0.06f}, INK, IRON);
        m.add(of(lathe({{0.06f, 0.3f}, {0.34f, 0.05f}, {0.36f, 0}, {0.05f, 0.02f}}, 16, true, plain(BRASSY)), BRASS), move(l));
        m.add(of(ball(0.17f, 1, 8, 12, true, {1, 0.62f, 0.28f}), GLOW), move(l - V3{0, 0.08f, 0}));
    }
    // Neon clock faces on the billboards
    auto neon = [&](V3 p, float yaw, V3 c) {
        M4 f = move(p) * rotY(yaw);
        m.add(of(ring(1.4f, 0.07f, c, 32, 8), GLOW), f);
        for (int k = 0; k < 12; k++) slab(m, f * rotZ(TAU * k / 12) * move({0, 1.12f, 0}), {k % 3 ? 0.03f : 0.06f, 0.1f, 0.03f}, c, GLOW);
        slab(m, f * rotZ(0.7f) * move({0, 0.4f, 0}), {0.05f, 0.42f, 0.03f}, c, GLOW); slab(m, f * rotZ(-1.2f) * move({0, 0.55f, 0}), {0.035f, 0.55f, 0.03f}, c, GLOW);
    };
    const V3 hot = hex(0xFF5A7A), cool = hex(0x4AD8E8), warm = hex(0xFFC24A);
    neon({-11.2f, 5.6f, -10.7f}, 0, warm); neon({10.2f, 5.6f, -10.9f}, 0, hot); neon({-14.7f, 4.8f, 7.5f}, PI / 2, cool); neon({11.1f, 6.2f, 8}, -PI / 2, warm); neon({0, 7.2f, 1.7f}, 0, cool);
    for (V3 p : {V3{0, 4.6f, 7.08f}, {0, 1.7f, 20.06f}}) slab(m, p, {7, 0.05f, 0.04f}, hot, GLOW); // strip lights
    slab(m, {-8.06f, 4.6f, 0}, {0.04f, 0.05f, 6.6f}, cool, GLOW); slab(m, {8.06f, 4.6f, 0}, {0.04f, 0.05f, 6.6f}, cool, GLOW);
    m.add(of(tube(0.1f, 2.1f, 1.2f, 20, true, plain(RED)), ENAMEL), move({0, 9.6f, 0})); // water tower roof
    // The city beyond, and the haze below
    Rng r(4);
    for (int i = 0; i < 46; i++) {
        float a = TAU * i / 46 + r.in(-0.05f, 0.05f), R = r.in(52, 92), h = r.in(16, 46), w = r.in(4, 9);
        V3 c{cosf(a) * R, 0, sinf(a) * R};
        slab(m, {c.x, h / 2 - 12, c.z}, {w, h / 2 + 12, w}, mix(hex(0x4A4670), hex(0x7A5078), r.f()), STONE);
        for (int k = 0; k < 14; k++) { float y = r.in(8, h - 2); if (y > 4) slab(m, {c.x - (c.x > 0 ? w + 0.1f : -w - 0.1f), y, c.z + r.in(-w, w) * 0.8f}, {0.1f, 0.6f, 0.4f}, hex(0xFFC070) * r.in(0.2f, 0.7f), GLOW); }
    }
    slab(m, {0, -16, 0}, {140, 0.2f, 140}, hex(0xB0607A) * 0.22f, GLOW);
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

    // Decoration. None of it can be bumped into.
    dress_traversal(m);
    if (arena.drop) { dress_skyline(m); return m; }
    for (float z : {15.2f, 16.8f}) slab(m, {0, 0.1f, z}, {30, 0.08f, 0.06f}, hex(0x8C8F94), BRASS);
    for (float x = -29.5f; x < 30; x += 1) slab(m, {x, 0.02f, 16}, {0.14f, 0.05f, 1.3f}, OAK * 0.5f, WOOD);
    for (float z : {13.8f, 18.2f}) slab(m, {0, 0.905f, z}, {30, 0.01f, 0.16f}, CREAM, ENAMEL);
    for (float s : {-1.f, 1.f}) {
        slab(m, {s * 29.99f, 2.3f, 16}, {0.02f, 2.3f, 2}, {0.004f, 0.004f, 0.005f}, STONE);
        slab(m, {s * 29.95f, 4.7f, 16}, {0.1f, 0.2f, 2.4f}, CREAM, ENAMEL);
        for (float z : {13.8f, 18.2f}) slab(m, {s * 29.95f, 2.8f, z}, {0.1f, 1.9f, 0.2f}, CREAM, ENAMEL);
    }
    // Roof arches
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
    // Lamps: a brass hood over a warm globe, on a rod
    for (auto& l : arena.lamps) {
        float up = l.z < -15 ? 0.4f : l.z > 15 ? 0.4f : 7.5f;
        slab(m, l + V3{0, up / 2 + 0.15f, 0}, {0.025f, up / 2, 0.025f}, INK, IRON);
        m.add(of(lathe({{0.06f, 0.35f}, {0.34f, 0.05f}, {0.36f, 0}, {0.05f, 0.02f}}, 16, true, plain(BRASSY)), BRASS), move(l));
        m.add(of(ball(0.16f, 1, 8, 12, true, {1, 0.72f, 0.38f}), GLOW), move(l - V3{0, 0.08f, 0}));
    }
    // The station clock, on the north wall
    M4 face = move({0, 9.2f, -21.85f});
    m.add(of(rod(3.9f, -0.15f, 0.1f, BRASSY, BRASS), BRASS), face);
    m.add(of(rod(3.55f, 0, 0.14f, CREAM, ENAMEL), ENAMEL), face);
    for (int i = 0; i < 60; i++) { float a = TAU * i / 60; bool big = i % 12 == 0; slab(m, face * rotZ(a) * move({0, big ? 3.0f : 3.25f, 0.16f}), {big ? 0.1f : 0.03f, big ? 0.36f : 0.14f, 0.02f}, INK, ENAMEL); }
    // Kiosk clocks and awning
    slab(m, {0, 5.35f, 0}, {1.7f, 0.15f, 1.7f}, CREAM, ENAMEL);
    slab(m, {0, 3.0f, 0}, {1.34f, 0.5f, 1.34f}, CREAM, ENAMEL);
    for (int i = 0; i < 4; i++) {
        M4 f = rotY(i * PI / 2) * move({0, 4.4f, 1.3f});
        m.add(rod(0.62f, 0, 0.05f, BRASSY, BRASS), f); m.add(rod(0.54f, 0, 0.07f, CREAM, ENAMEL), f);
        for (int k = 0; k < 12; k++) slab(m, f * rotZ(TAU * k / 12) * move({0, 0.45f, 0.07f}), {0.02f, 0.06f, 0.01f}, INK, ENAMEL);
        slab(m, f * rotZ(0.9f) * move({0, 0.14f, 0.075f}), {0.03f, 0.18f, 0.01f}, INK, ENAMEL); slab(m, f * rotZ(-0.6f) * move({0, 0.2f, 0.08f}), {0.02f, 0.24f, 0.01f}, RED, ENAMEL);
    }
    // Hanging banners in each corner's colour
    const struct { float x, z; V3 c; } flags[] = {{-24, -14, GREEN}, {-24, 2, GREEN}, {24, -14, YELLOW}, {24, 2, YELLOW}, {-12, -18, RED}, {12, -18, RED}, {-12, 10, BLUE}, {12, 10, BLUE}};
    for (auto& f : flags) { slab(m, {f.x, 9.2f, f.z}, {0.03f, 1.5f, 0.75f}, f.c, WOOD); slab(m, {f.x, 9.2f, f.z}, {0.04f, 1.1f, 0.16f}, CREAM, WOOD); slab(m, {f.x, 10.75f, f.z}, {0.06f, 0.06f, 0.9f}, BRASSY, BRASS); }
    // Railings along the gallery and footbridge
    for (float x = -19.5f; x < 20; x += 1) slab(m, {x, 4.96f, -16.6f}, {0.06f, 0.06f, 0.06f}, BRASSY, BRASS);
    // Goods on the workshop shelves and market counters
    Rng r(9);
    auto toys = [&](float x0, float x1, float z0, float z1, float y, int n) { for (int i = 0; i < n; i++) { V3 c = std::initializer_list<V3>{RED, BLUE, YELLOW, GREEN, CREAM}.begin()[r.below(5)]; float s = r.in(0.07f, 0.16f); V3 p{r.in(x0, x1), y + s, r.in(z0, z1)}; if (r.f() < 0.5f) m.add(ball(s, 1, 8, 10, true, c), move(p)); else slab(m, move(p) * rotY(r.f() * 3), {s, s, s}, c, ENAMEL); } };
    toys(-27.8f, -25.2f, 0.2f, 1, 1, 10);
    toys(-23.9f, -23.3f, -9.8f, -3.2f, 2.6f, 14);
    toys(-21.3f, -18.2f, -5.9f, -5.3f, 2.6f, 8);
    for (auto [x, z] : {std::pair{20.5f, -10.f}, {26.f, -5.5f}, {20.5f, -1.f}, {26.f, 3.5f}, {20.5f, 7.5f}}) {
        toys(x - 1.8f, x + 1.8f, z - 1.15f, z - 0.7f, 1, 9);
        for (int i = 0; i < 8; i += 2) slab(m, {x - 1.75f + i * 0.5f, 2.5f, z}, {0.25f, 0.115f, 1.27f}, CREAM, ENAMEL);
    }
    return m;
}

// --- the train ----------------------------------------------------------------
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

// --- fighters -------------------------------------------------------------------
struct FighterModel { Batch body, thigh, shin, upper, fore; };
inline Mesh make_body(int style) {
    using namespace paint;
    Mesh m;
    auto spin = [&](const std::vector<P2>& o, V3 k, int mat = ENAMEL) { m.add(of(lathe(o, 20, true, plain(k)), mat), M4{}); };
    auto blob = [&](V3 p, float r, V3 k) { m.add(of(ball(r, 1, 10, 14, true, k), ENAMEL), move(p)); };
    if (style == 0) { // Conductor: tall coat, peaked cap, moustache
        spin({{0, 1.47f}, {0.14f, 1.46f}, {0.28f, 1.38f}, {0.26f, 1.05f}, {0.29f, 0.85f}, {0.36f, 0.66f}, {0, 0.68f}}, PAINT);
        m.add(of(ring(0.27f, 0.03f, BRASSY), BRASS), move({0, 0.98f, 0}) * rotX(PI / 2));
        for (float y : {1.1f, 1.2f, 1.3f}) blob({0, y, -0.27f}, 0.03f, BRASSY);
        spin({{0, 1.9f}, {0.25f, 1.88f}, {0.21f, 1.74f}, {0, 1.74f}}, PAINT_DARK);
        spin({{0.215f, 1.8f}, {0.22f, 1.74f}}, BRASSY, BRASS);
        slab(m, move({0, 1.74f, -0.22f}) * rotX(-0.2f), {0.15f, 0.015f, 0.1f}, INK, ENAMEL);
        for (float s : {-1.f, 1.f}) slab(m, move({s * 0.06f, 1.555f, -0.2f}) * rotZ(s * -0.35f), {0.065f, 0.02f, 0.02f}, INK, ENAMEL);
    } else if (style == 1) { // Drummer: round as a drum, tall fur hat
        m.add(of(ball(0.39f, 1.02f, 14, 20, true, PAINT), ENAMEL), move({0, 1.05f, 0}));
        for (float y : {0.85f, 1.25f}) m.add(ring(0.35f, 0.03f, BRASSY), move({0, y, 0}) * rotX(PI / 2));
        for (int i = 0; i < 8; i++) { float a = TAU * i / 8; slab(m, rotY(a) * move({0, 1.05f, -0.385f}) * rotZ(i % 2 ? 0.5f : -0.5f), {0.02f, 0.2f, 0.01f}, CREAM, ENAMEL); }
        spin({{0, 2.0f}, {0.15f, 1.98f}, {0.22f, 1.88f}, {0.2f, 1.7f}, {0, 1.7f}}, INK, WOOD);
    } else if (style == 3) { // Knight: breastplate, closed helmet, plume
        spin({{0, 1.46f}, {0.16f, 1.45f}, {0.33f, 1.36f}, {0.31f, 1.15f}, {0.2f, 0.95f}, {0.3f, 0.7f}, {0, 0.7f}}, PAINT);
        spin({{0.34f, 1.4f}, {0.36f, 1.34f}}, BRASSY, BRASS);
        spin({{0, 1.9f}, {0.14f, 1.87f}, {0.23f, 1.74f}, {0.24f, 1.5f}, {0.2f, 1.44f}, {0, 1.44f}}, hex(0x9AA2AA), BRASS);
        slab(m, V3{0, 1.66f, -0.22f}, {0.14f, 0.018f, 0.03f}, INK, ENAMEL);
        for (int i = 0; i < 4; i++) slab(m, V3{-0.06f + i * 0.04f, 1.55f, -0.235f}, {0.008f, 0.05f, 0.01f}, INK, ENAMEL);
        for (int i = 0; i < 5; i++) blob({0, 1.93f + 0.03f * sinf(i * 0.7f), -0.1f + i * 0.08f}, 0.07f, PAINT);
    } else if (style == 4) { // Robot: all boxes and dials
        slab(m, V3{0, 1.1f, 0}, {0.29f, 0.36f, 0.2f}, PAINT, ENAMEL);
        slab(m, V3{0, 1.15f, -0.205f}, {0.2f, 0.2f, 0.012f}, hex(0x9AA2AA), BRASS);
        m.add(of(rod(0.1f, 0, 0.03f, CREAM, ENAMEL), ENAMEL), move({0, 1.2f, -0.24f})); slab(m, V3{0.02f, 1.22f, -0.25f}, {0.008f, 0.05f, 0.005f}, RED, GLOW);
        for (int i = 0; i < 3; i++) blob({-0.12f + i * 0.12f, 1.02f, -0.22f}, 0.028f, i == 1 ? YELLOW : RED);
        slab(m, V3{0, 1.64f, 0}, {0.21f, 0.17f, 0.18f}, PAINT_DARK, ENAMEL);
        for (float s : {-1.f, 1.f}) { m.add(of(rod(0.06f, 0, 0.05f, {1, 0.8f, 0.4f}, GLOW), GLOW), move({s * 0.09f, 1.68f, -0.22f})); blob({s * 0.23f, 1.64f, 0}, 0.06f, BRASSY); }
        slab(m, V3{0, 1.55f, -0.185f}, {0.11f, 0.02f, 0.01f}, INK, IRON);
        slab(m, V3{0, 1.88f, 0}, {0.012f, 0.1f, 0.012f}, BRASSY, BRASS); blob({0, 2.0f, 0}, 0.045f, RED);
    } else if (style == 5) { // Diver: a big brass helmet with windows
        m.add(of(ball(0.33f, 1.1f, 14, 20, true, PAINT), ENAMEL), move({0, 1.05f, 0}));
        spin({{0.2f, 1.42f}, {0.32f, 1.38f}, {0.32f, 1.3f}}, BRASSY, BRASS);
        m.add(of(ball(0.28f, 1, 14, 20, true, BRASSY), BRASS), move({0, 1.64f, 0}));
        for (float a : {0.f, 1.4f, -1.4f}) { m.add(ring(0.14f, 0.03f, BRASSY), rotY(a) * move({0, 1.65f, -0.24f})); m.add(of(rod(0.13f, -0.02f, 0, hex(0x9AD8E8), ENAMEL), ENAMEL), rotY(a) * move({0, 1.65f, -0.255f})); }
        slab(m, V3{0, 0.95f, -0.32f}, {0.14f, 0.03f, 0.03f}, OAK, WOOD);
    } else { // Acrobat: thin, ruffed, pointed hat
        spin({{0, 1.44f}, {0.12f, 1.43f}, {0.19f, 1.34f}, {0.12f, 1.08f}, {0.16f, 0.86f}, {0.2f, 0.72f}, {0, 0.72f}}, PAINT);
        spin({{0, 1.5f}, {0.27f, 1.47f}, {0.27f, 1.43f}, {0, 1.42f}}, CREAM);
        for (float y : {1.15f, 1.28f}) blob({0, y, -0.17f}, 0.04f, CREAM);
        spin({{0, 2.06f}, {0.17f, 1.73f}, {0, 1.73f}}, PAINT_DARK);
        blob({0, 2.06f, 0}, 0.05f, CREAM);
    }
    if (style < 3) blob({0, 1.61f, 0}, 0.2f, mix(CREAM, {1, 0.7f, 0.55f}, 0.35f));
    if (style < 3) for (float s : {-1.f, 1.f}) { blob({s * 0.075f, 1.65f, -0.175f}, 0.035f, INK); blob({s * 0.12f, 1.585f, -0.135f}, 0.04f, mix(CREAM, RED, 0.6f)); }
    slab(m, {0, 1.15f, 0.3f}, {0.09f, 0.09f, 0.04f}, BRASSY, BRASS);
    return m;
}
inline FighterModel make_fighter(int style) {
    using namespace paint;
    static Mesh body[6], part[6][4];
    float t = style == 2 ? 0.8f : 1;
    V3 trousers = style == 2 ? CREAM : PAINT_DARK;
    body[style] = make_body(style);
    Mesh *thigh = &part[style][0], *shin = &part[style][1], *upper = &part[style][2], *fore = &part[style][3];
    auto limb = [&](Mesh& m, float r0, float r1, float l, V3 k) {
        m.add(of(ball(r0 * t, 1, 8, 12, true, k), ENAMEL), M4{});
        m.add(of(lathe({{r0 * t, 0}, {r1 * t, -l}, {0, -l}}, 12, true, plain(k)), ENAMEL), M4{});
    };
    limb(*thigh, 0.105f, 0.085f, 0.35f, trousers);
    limb(*shin, 0.085f, 0.07f, 0.3f, trousers);
    slab(*shin, V3{0, -0.335f, -0.05f}, {0.085f, 0.055f, 0.16f}, INK, ENAMEL);
    limb(*upper, 0.095f, 0.075f, 0.26f, PAINT);
    limb(*fore, 0.075f, 0.06f, 0.22f, PAINT);
    fore->add(of(ball(0.088f, 1, 8, 10, true, CREAM), ENAMEL), move({0, -0.27f, 0}));
    return {make_batch(body[style]), make_batch(*thigh), make_batch(*shin), make_batch(*upper), make_batch(*fore)};
}
inline Mesh make_key() {
    using namespace paint;
    Mesh m = rod(0.045f, -0.04f, 0.24f, BRASSY, BRASS);
    for (float s : {-1.f, 1.f}) m.add(ring(0.13f, 0.04f, BRASSY), move({s * 0.16f, 0, 0.3f}));
    slab(m, {0, 0, 0.3f}, {0.06f, 0.05f, 0.04f}, BRASSY, BRASS);
    return m;
}

// --- gloves: worn at the end of an arm, pointing down -Y --------------------------
inline Mesh make_glove(int w) {
    using namespace paint;
    Mesh m;
    auto blob = [&](V3 p, float r, V3 k, float squash = 1) { m.add(of(ball(r, squash, 12, 16, true, k), ENAMEL), move(p)); };
    auto pipe = [&](V3 p, float r0, float r1, float l, V3 k, int mat) { m.add(of(tube(r0, r1, l, 18, true, plain(k)), mat), move(p)); };
    if (w == 0) { // a boxing glove
        pipe({0, -0.05f, 0}, 0.1f, 0.115f, 0.1f, CREAM, ENAMEL);
        blob({0, -0.2f, 0}, 0.165f, RED, 1.05f);
        blob({0, -0.16f, -0.13f}, 0.075f, RED, 1.3f);
    } else if (w == 1) { // a cymbal
        blob({0, -0.03f, 0}, 0.075f, RED);
        m.add(of(lathe({{0, -0.04f}, {0.08f, -0.06f}, {0.27f, -0.13f}, {0.27f, -0.15f}, {0.1f, -0.1f}, {0, -0.12f}}, 28, true, plain(BRASSY)), BRASS), M4{});
        m.add(ring(0.265f, 0.014f, BRASSY, 28, 6), move({0, -0.14f, 0}) * rotX(PI / 2));
    } else if (w == 2) { // a mallet
        pipe({0, -0.1f, 0}, 0.04f, 0.04f, 0.22f, OAK, WOOD);
        m.add(rod(0.15f, -0.2f, 0.2f, OAK, WOOD), move({0, -0.28f, 0}));
        for (float z : {-0.215f, 0.165f}) m.add(rod(0.162f, z, z + 0.05f, RED, ENAMEL), move({0, -0.28f, 0}));
    } else { // pincers
        blob({0, -0.05f, 0}, 0.1f, GREEN);
        for (float s : {-1.f, 1.f}) {
            slab(m, move({s * 0.095f, -0.15f, 0}) * rotZ(s * -0.45f), {0.03f, 0.1f, 0.05f}, BRASSY, BRASS);
            slab(m, move({s * 0.085f, -0.31f, 0}) * rotZ(s * 0.4f), {0.026f, 0.1f, 0.045f}, BRASSY, BRASS);
        }
    }
    return m;
}
inline Mesh make_coil() { // one unit long, so it can be stretched
    Mesh m;
    for (int i = 0; i < 9; i++) m.add(ring(0.065f, 0.016f, paint::BRASSY, 16, 6), move({0, -(i + 0.5f) / 9, 0}) * rotX(PI / 2));
    return m;
}
