// triangle soup helpers
#pragma once
#include "core.h"

// --- meshes ---------------------------------------------------------------
struct Vtx { V3 p, n, k; float ao = 1, mat = 0, lamp = 0.12f; uint8_t bone[4] = {}, weight[4] = {}; }; // k = colour, ao = how open to the sky
struct Mesh {
    std::vector<Vtx> v;
    GLuint vbo = 0;
    float mat = 0; // given to every triangle added from here on
    void tri(V3 a, V3 b, V3 c, V3 ka, V3 kb, V3 kc) {
        V3 n = cross(b - a, c - a);
        if (dot(n, n) < 1e-10f) return;
        n = norm(n);
        v.push_back({a, n, ka, 1, mat}); v.push_back({b, n, kb, 1, mat}); v.push_back({c, n, kc, 1, mat});
    }
    void tri(V3 a, V3 b, V3 c, V3 k) { tri(a, b, c, k, k, k); }
    void add(const Mesh& o, const M4& m) { for (auto& x : o.v) v.push_back({apply(m, x.p), norm(rotate(m, x.n)), x.k, x.ao, x.mat, x.lamp}); }
};
struct Batch { GLuint vao = 0; int verts = 0, count = 0; };

inline Batch make_batch(Mesh& m, const std::vector<M4>& places) {
    Batch b;
    if (places.empty()) return b;
    b.verts = (int)m.v.size(); b.count = (int)places.size();
    if (!m.vbo) {
        glGenBuffers(1, &m.vbo);
        glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
        glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(Vtx), m.v.data(), GL_STATIC_DRAW);
    }
    std::vector<float> rows;
    rows.reserve(places.size() * 12);
    for (auto& t : places) for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) rows.push_back(t.m[c * 4 + r]);
    GLuint ib;
    glGenVertexArrays(1, &b.vao); glBindVertexArray(b.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    for (int i = 0; i < 3; i++) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, 3, GL_FLOAT, 0, sizeof(Vtx), (void*)(size_t)(i * 12)); }
    glEnableVertexAttribArray(6); glVertexAttribPointer(6, 3, GL_FLOAT, 0, sizeof(Vtx), (void*)36);
    glEnableVertexAttribArray(7); glVertexAttribPointer(7, 4, GL_UNSIGNED_BYTE, 0, sizeof(Vtx), (void*)48);
    glEnableVertexAttribArray(8); glVertexAttribPointer(8, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vtx), (void*)52);
    glGenBuffers(1, &ib);
    glBindBuffer(GL_ARRAY_BUFFER, ib);
    glBufferData(GL_ARRAY_BUFFER, rows.size() * 4, rows.data(), GL_STATIC_DRAW);
    for (int i = 0; i < 3; i++) { glEnableVertexAttribArray(3 + i); glVertexAttribPointer(3 + i, 4, GL_FLOAT, 0, 48, (void*)(size_t)(i * 16)); glVertexAttribDivisor(3 + i, 1); }
    glBindVertexArray(0);
    return b;
}
inline Batch make_batch(Mesh& m) { return make_batch(m, {M4{}}); }

// Spins a (radius, height) outline, listed top to bottom, into a solid.
struct P2 { float r, y; };
inline Mesh lathe(const std::vector<P2>& o, int segs, bool soft, std::function<V3(float)> colour) {
    Mesh m;
    float y0 = o.front().y, y1 = o.back().y;
    auto kAt = [&](size_t i) { return colour(y0 == y1 ? 0 : (o[i].y - y1) / (y0 - y1)); };
    auto nAt = [&](size_t i, float a) {
        P2 p = o[i ? i - 1 : 0], q = o[std::min(i + 1, o.size() - 1)];
        float nr = p.y - q.y, ny = q.r - p.r;
        return norm(V3{cosf(a) * nr, ny, sinf(a) * nr});
    };
    for (size_t i = 0; i + 1 < o.size(); i++) for (int j = 0; j < segs; j++) {
        float a = TAU * j / segs, b = TAU * (j + 1) / segs;
        auto at = [&](size_t k, float t) { return V3{cosf(t) * o[k].r, o[k].y, sinf(t) * o[k].r}; };
        struct C { size_t k; float t; } six[6] = {{i, a}, {i + 1, b}, {i + 1, a}, {i, a}, {i, b}, {i + 1, b}};
        for (int t = 0; t < 6; t += 3) {
            size_t was = m.v.size();
            m.tri(at(six[t].k, six[t].t), at(six[t + 1].k, six[t + 1].t), at(six[t + 2].k, six[t + 2].t), kAt(six[t].k), kAt(six[t + 1].k), kAt(six[t + 2].k));
            if (soft && m.v.size() > was) for (int c = 0; c < 3; c++) m.v[was + c].n = nAt(six[t + c].k, six[t + c].t);
        }
    }
    return m;
}
inline std::function<V3(float)> plain(V3 k) { return [=](float) { return k; }; }
inline Mesh ball(float r, float squash, int rings, int segs, bool soft, V3 k) {
    std::vector<P2> o;
    for (int i = 0; i <= rings; i++) o.push_back({sinf(PI * i / rings) * r, cosf(PI * i / rings) * r * squash});
    return lathe(o, segs, soft, plain(k));
}
inline Mesh capsule(float r, float h, V3 k) {
    std::vector<P2> o;
    for (int i = 0; i <= 4; i++) o.push_back({sinf(PI / 2 * i / 4) * r, h / 2 - r + cosf(PI / 2 * i / 4) * r});
    for (int i = 0; i <= 4; i++) o.push_back({cosf(PI / 2 * i / 4) * r, -h / 2 + r - sinf(PI / 2 * i / 4) * r});
    return lathe(o, 12, true, plain(k));
}
inline Mesh tube(float top, float bottom, float h, int segs, bool caps, std::function<V3(float)> k) {
    std::vector<P2> o;
    if (caps) o.push_back({0, h / 2});
    o.push_back({top, h / 2}); o.push_back({bottom, -h / 2});
    if (caps) o.push_back({0, -h / 2});
    return lathe(o, segs, !caps, k);
}

