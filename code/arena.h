// The station: its boxes, how to ask what they touch, and how bots find their way round.
#pragma once
#include "rules.h"
#include <queue>

enum { ENAMEL, TILE, WALL, WOOD, BRASS, IRON, GLOW, STONE }; // how the graphics card should paint a surface
struct Box { V3 lo, hi, col; int mat; };
namespace paint {
inline const V3 CREAM = hex(0xB4B3AF), INK = hex(0x131417), RED = hex(0x9C2420), BLUE = hex(0x24405F), BRASSY = hex(0x8C8577),
                GREEN = hex(0x35504A), YELLOW = hex(0xB5852A), OAK = hex(0x55463A), DARK = hex(0x2C3036), SAND = hex(0x86857F), VOLT = hex(0xD4FF3A), HOT = hex(0xFF3B4E), ICE = hex(0xBFE4FF);
}
struct Node { V3 p; std::vector<std::pair<int, float>> next; };
struct Zip { V3 a, b; };
struct Sky { V3 sun, light, top, horizon, ambient, bounce; float fog; V3 lamp; };
struct Arena {
    const char* name = "";
    bool train = false, drop = false; // drop: there is a long way to fall
    float tallest = 6;                // bots don't climb above this
    float hx = 30, hz = 22;            // how far from the middle anyone can go: inside the outer walls
    Sky sky;
    std::vector<V3> lamps;
    std::vector<Box> boxes;
    std::vector<V3> pads; // trampolines
    std::vector<Zip> zips;
    std::vector<V3> spawns;
    std::vector<Node> nodes;
    std::vector<int> column[GX * GZ];
    V3 stage; // where your fighter stands in the menus
};
inline Arena arena;

inline float ray_box(V3 o, V3 d, V3 lo, V3 hi) { // distance along d, or 1e9
    float a = 0, b = 1e9f;
    const float O[3] = {o.x, o.y, o.z}, D[3] = {d.x, d.y, d.z}, L[3] = {lo.x, lo.y, lo.z}, U[3] = {hi.x, hi.y, hi.z};
    for (int k = 0; k < 3; k++) {
        if (fabsf(D[k]) < 1e-8f) { if (O[k] < L[k] || O[k] > U[k]) return 1e9f; continue; }
        float t = (L[k] - O[k]) / D[k], u = (U[k] - O[k]) / D[k];
        a = std::max(a, std::min(t, u)); b = std::min(b, std::max(t, u));
    }
    return a <= b ? a : 1e9f;
}
inline bool touches(const Box& b, V3 feet, float tall) {
    return b.hi.x > feet.x - WIDE && b.lo.x < feet.x + WIDE && b.hi.z > feet.z - WIDE && b.lo.z < feet.z + WIDE && b.hi.y > feet.y && b.lo.y < feet.y + tall;
}
// The highest top among everything a body standing here would overlap, or -1e9 if it fits.
inline float overlap_top(V3 feet, float tall) {
    float top = -1e9f;
    for (auto& b : arena.boxes) if (touches(b, feet, tall)) top = std::max(top, b.hi.y);
    return top;
}
inline bool blocked(V3 feet, float tall) { return overlap_top(feet, tall) > -1e8f; }
// Is there something tall enough to run along or climb, right next to you in this direction?
inline bool wall_beside(V3 feet, V3 dir) {
    V3 q = feet + dir * 0.2f;
    for (auto& b : arena.boxes) if (touches(b, q, TALL) && b.hi.y > feet.y + 1.2f && b.lo.y < feet.y + 0.6f) return true;
    return false;
}
inline float wall_ray(V3 o, V3 d, float reach) {
    float t = reach;
    for (auto& b : arena.boxes) t = std::min(t, ray_box(o, d, b.lo, b.hi));
    return t;
}

inline void build_nav() {
    arena.nodes.clear();
    for (int cz = 0; cz < GZ; cz++) for (int cx = 0; cx < GX; cx++) {
        auto& c = arena.column[cz * GX + cx];
        c.clear();
        float x = cx - HX + 0.5f, z = cz - HZ + 0.5f;
        for (auto& b : arena.boxes) {
            if (x < b.lo.x || x > b.hi.x || z < b.lo.z || z > b.hi.z || b.hi.y > arena.tallest) continue;
            if (blocked({x, b.hi.y + STEP, z}, TALL - STEP)) continue;
            bool dup = false;
            for (int n : c) dup |= fabsf(arena.nodes[n].p.y - b.hi.y) < 0.3f;
            if (dup) continue;
            c.push_back((int)arena.nodes.size());
            arena.nodes.push_back({{x, b.hi.y, z}, {}});
        }
    }
    for (int cz = 0; cz < GZ; cz++) for (int cx = 0; cx < GX; cx++) for (int a : arena.column[cz * GX + cx])
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            int nx = cx + dx, nz = cz + dz;
            if ((!dx && !dz) || nx < 0 || nz < 0 || nx >= GX || nz >= GZ) continue;
            for (int b : arena.column[nz * GX + nx]) {
                V3 p = arena.nodes[a].p, q = arena.nodes[b].p;
                float up = q.y - p.y;
                if (up > CLIMB - 0.1f || up < -5) continue;
                V3 mid = mix(p, q, 0.5f);
                mid.y = std::max(p.y, q.y) + STEP;
                if (blocked(mid, TALL - STEP)) continue;
                float far_ = sqrtf(float(dx * dx + dz * dz));
                arena.nodes[a].next.push_back({b, far_ + (up > STEP ? 1.5f : 0) + (up < -1 ? 0.5f : 0)});
            }
        }
    if (!arena.drop) return;
    // Gaps worth jumping
    auto floor_near = [&](int cx, int cz, float y) { for (int n : arena.column[cz * GX + cx]) if (arena.nodes[n].p.y > y - 4 && arena.nodes[n].p.y < y + 1.5f) return n; return -1; };
    for (int cz = 0; cz < GZ; cz++) for (int cx = 0; cx < GX; cx++) for (int a : arena.column[cz * GX + cx])
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            if (!dx == !dz) continue;
            V3 p = arena.nodes[a].p;
            for (int k = 1; k <= 5; k++) {
                int nx = cx + dx * k, nz = cz + dz * k;
                if (nx < 0 || nz < 0 || nx >= GX || nz >= GZ) break;
                int n = floor_near(nx, nz, p.y);
                if (n < 0) continue;
                V3 q = arena.nodes[n].p;
                if (k > 1 && q.y < p.y + 0.8f && wall_ray(p + V3{0, 1.4f, 0}, norm(q - p), len(q - p)) >= len(q - p) - 0.1f) arena.nodes[a].next.push_back({n, k + 3.f});
                break;
            }
        }
}
inline int nearest_node(V3 p) {
    int cx = int(p.x + HX), cz = int(p.z + HZ), best = -1;
    float bd = 1e9f;
    for (int r = 1; r <= 4 && best < 0; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int x = cx + dx, z = cz + dz;
        if (x < 0 || z < 0 || x >= GX || z >= GZ) continue;
        for (int n : arena.column[z * GX + x]) {
            V3 d = arena.nodes[n].p - p;
            float s = d.x * d.x + d.z * d.z + d.y * d.y * (d.y > STEP ? 9 : 2);
            if (s < bd) { bd = s; best = n; }
        }
    }
    return best;
}
// Shortest walk between two places. Empty if there isn't one.
inline std::vector<int> find_path(V3 from, V3 to, bool avoid_track) {
    int a = nearest_node(from), b = nearest_node(to);
    if (a < 0 || b < 0) return {};
    size_t n = arena.nodes.size();
    std::vector<float> cost(n, 1e9f);
    std::vector<int> came(n, -1);
    typedef std::pair<float, int> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> open;
    V3 goal = arena.nodes[b].p;
    cost[a] = 0; open.push({0.f, a});
    while (!open.empty()) {
        int c = open.top().second; float f = open.top().first; open.pop();
        if (c == b) break;
        if (f > cost[c] + len(goal - arena.nodes[c].p) + 0.01f) continue;
        for (auto& [m, w] : arena.nodes[c].next) {
            V3 p = arena.nodes[m].p;
            float g = cost[c] + w + (avoid_track && p.z > 13.6f && p.z < 18.4f && p.y < 0.5f ? 40 : 0);
            if (g < cost[m]) { cost[m] = g; came[m] = c; open.push({g + len(goal - p), m}); }
        }
    }
    if (a != b && came[b] < 0) return {};
    std::vector<int> path;
    for (int c = b; c >= 0; c = came[c]) path.push_back(c);
    std::reverse(path.begin(), path.end());
    return path;
}
inline float floor_under(float x, float z, float y) {
    float top = arena.drop ? -40.f : 0.f;
    for (auto& b : arena.boxes) if (x >= b.lo.x && x <= b.hi.x && z >= b.lo.z && z <= b.hi.z && b.hi.y <= y + 0.01f) top = std::max(top, b.hi.y);
    return top;
}
