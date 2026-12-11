// The station: its boxes, how to ask what they touch, and how bots find their way round.
#pragma once
#include "rules.h"
#include <queue>

enum { ENAMEL, TILE, WALL, WOOD, BRASS, IRON, GLOW, STONE }; // how the graphics card should paint a surface
struct Box { V3 lo, hi, col; int mat; };
namespace paint {
inline const V3 CREAM = hex(0xF3E7CF), INK = hex(0x22201D), RED = hex(0xD6402B), BLUE = hex(0x2B5C8A), BRASSY = hex(0xC69A45),
                GREEN = hex(0x4F7F5B), YELLOW = hex(0xE0AE3F), OAK = hex(0x8A5F38), DARK = hex(0x3A3F45), SAND = hex(0xCFC0A2);
}
struct Node { V3 p; std::vector<std::pair<int, float>> next; };
struct Zip { V3 a, b; };
struct Arena {
    std::vector<Box> boxes;
    std::vector<V3> pads; // trampolines
    std::vector<Zip> zips;
    std::vector<V3> spawns;
    std::vector<Node> nodes;
    std::vector<int> column[60 * 44];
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
    for (int cz = 0; cz < 44; cz++) for (int cx = 0; cx < 60; cx++) {
        auto& c = arena.column[cz * 60 + cx];
        c.clear();
        float x = cx - HX + 0.5f, z = cz - HZ + 0.5f;
        for (auto& b : arena.boxes) {
            if (x < b.lo.x || x > b.hi.x || z < b.lo.z || z > b.hi.z || b.hi.y > 6) continue;
            if (blocked({x, b.hi.y + STEP, z}, TALL - STEP)) continue;
            bool dup = false;
            for (int n : c) dup |= fabsf(arena.nodes[n].p.y - b.hi.y) < 0.3f;
            if (dup) continue;
            c.push_back((int)arena.nodes.size());
            arena.nodes.push_back({{x, b.hi.y, z}, {}});
        }
    }
    for (int cz = 0; cz < 44; cz++) for (int cx = 0; cx < 60; cx++) for (int a : arena.column[cz * 60 + cx])
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
            int nx = cx + dx, nz = cz + dz;
            if ((!dx && !dz) || nx < 0 || nz < 0 || nx >= 60 || nz >= 44) continue;
            for (int b : arena.column[nz * 60 + nx]) {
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
}
inline int nearest_node(V3 p) {
    int cx = int(p.x + HX), cz = int(p.z + HZ), best = -1;
    float bd = 1e9f;
    for (int r = 1; r <= 4 && best < 0; r++) for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) {
        int x = cx + dx, z = cz + dz;
        if (x < 0 || z < 0 || x >= 60 || z >= 44) continue;
        for (int n : arena.column[z * 60 + x]) {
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
    float top = 0;
    for (auto& b : arena.boxes) if (x >= b.lo.x && x <= b.hi.x && z >= b.lo.z && z <= b.hi.z && b.hi.y <= y + 0.01f) top = std::max(top, b.hi.y);
    return top;
}

inline void build_arena() { // Terminus: x is west to east, z is north to south
    using namespace paint;
    arena.boxes.clear();
    auto add = [&](float x0, float y0, float z0, float x1, float y1, float z1, V3 c, int m) { arena.boxes.push_back({{x0, y0, z0}, {x1, y1, z1}, c, m}); };
    // Floors
    add(-30, -1, -22, 30, 0, -14, mix(CREAM, RED, 0.55f), TILE);
    add(-30, -1, -14, -16, 0, 10.5f, mix(CREAM, GREEN, 0.7f), TILE);
    add(-16, -1, -14, 16, 0, 10.5f, CREAM, TILE);
    add(16, -1, -14, 30, 0, 10.5f, mix(CREAM, YELLOW, 0.8f), TILE);
    add(-30, -1, 10.5f, 30, 0.9f, 14, mix(CREAM, BLUE, 0.6f), TILE);
    add(-30, -1, 14, 30, 0, 18, DARK * 0.9f, STONE);
    add(-30, -1, 18, 30, 0.9f, 22, mix(CREAM, BLUE, 0.6f), TILE);
    // Outer walls
    add(-31, -1, -23, 31, 13, -22, RED, WALL);
    add(-31, -1, 22, 31, 9, 23, BLUE, WALL);
    add(-31, -1, -22, -30, 11, 22, GREEN, WALL);
    add(30, -1, -22, 31, 11, 22, YELLOW, WALL);

    // North: the high gallery under the clock, with stairs at both ends
    add(-20, 3.6f, -22, 20, 4, -16.5f, OAK, WOOD);
    for (float x : {-18.f, -12.f, -6.f, 6.f, 12.f, 18.f}) add(x - 0.3f, 0, -17.3f, x + 0.3f, 3.6f, -16.7f, RED, ENAMEL);
    for (auto [a, b] : {std::pair{-20.f, -14.f}, {-10.f, -3.f}, {3.f, 10.f}, {14.f, 20.f}}) add(a, 4, -16.7f, b, 4.9f, -16.5f, CREAM, ENAMEL);
    for (int i = 0; i < 16; i++) for (float s : {-1.f, 1.f}) {
        float a = s * (28 - i * 0.5f), b = s * (27.5f - i * 0.5f);
        add(std::min(a, b), 0, -22, std::max(a, b), 0.25f * (i + 1), -18.5f, SAND, STONE);
    }
    // The grand stair from the gallery down to the concourse
    for (int i = 0; i < 8; i++) add(-2.2f, 3.4f - i * 0.2f, -16.5f + i * 1.3125f, 2.2f, 3.8f - i * 0.2f, -15.1875f + i * 1.3125f, SAND, STONE);
    for (float x : {-10.f, 9.f}) add(x, 0, -12.5f, x + 1, 1.3f, -9.5f, OAK, WOOD); // luggage below

    // Centre: the raised concourse, with a tunnel through it
    add(-9, 0, -6, -1.6f, 2.25f, 6, SAND, STONE);
    add(1.6f, 0, -6, 9, 2.25f, 6, SAND, STONE);
    add(-1.6f, 2.05f, -6, 1.6f, 2.25f, 6, SAND, STONE);
    add(-9, 2.25f, -6, 9, 2.4f, 6, mix(CREAM, RED, 0.25f), TILE);
    add(-1.3f, 2.4f, -1.3f, 1.3f, 5.2f, 1.3f, RED, ENAMEL); // kiosk
    for (int i = 0; i < 10; i++) {
        float h = 0.24f * (i + 1), r = 13.8f - i * 0.48f;
        add(-r, 0, -3, -r + 0.48f, h, 3, SAND, STONE);
        add(r - 0.48f, 0, -3, r, h, 3, SAND, STONE);
        add(4, 0, 10.4f - i * 0.44f - 0.44f, 8, h, 10.4f - i * 0.44f, SAND, STONE);
    }
    add(-9, 2.4f, -6, -4.5f, 3.3f, -5.75f, CREAM, ENAMEL);
    add(4.5f, 2.4f, -6, 9, 3.3f, -5.75f, CREAM, ENAMEL);
    add(-4.5f, 2.4f, 5.75f, 2.5f, 3.3f, 6, CREAM, ENAMEL);
    add(-6.5f, 2.4f, 2, -4, 3.2f, 2.7f, OAK, WOOD);
    add(4, 2.4f, -2.7f, 6.5f, 3.2f, -2, OAK, WOOD);
    add(-8, 0, 6, -6.8f, 1.2f, 7.2f, OAK, WOOD);
    add(6.8f, 0, -7.2f, 8, 1.2f, -6, OAK, WOOD);

    // West: the workshop, all tight corners
    for (auto [a, b] : {std::pair{-14.f, -10.f}, {-7.f, -2.f}, {2.f, 6.f}}) add(-16.2f, 0, a, -15.8f, 3.4f, b, GREEN, WALL);
    add(-30, 0, -14.2f, -26, 3.4f, -13.8f, GREEN, WALL);
    add(-22, 0, -14.2f, -16.2f, 3.4f, -13.8f, GREEN, WALL);
    add(-24, 0, -10, -23.2f, 2.6f, -3, OAK, WOOD);
    add(-21.5f, 0, -6, -18, 2.6f, -5.2f, OAK, WOOD);
    add(-28, 0, 0, -25, 1, 1.2f, OAK, WOOD);
    add(-22, 0, 2.5f, -19, 1.4f, 5.5f, DARK, IRON);
    add(-28.5f, 0, 5, -25.5f, 2.4f, 5.8f, OAK, WOOD);
    add(-29.5f, 0, -8, -28, 1.2f, -6.5f, OAK, WOOD);

    // East: market stalls. Counter, then roof, then the next roof.
    for (auto [x, z] : {std::pair{20.5f, -10.f}, {26.f, -5.5f}, {20.5f, -1.f}, {26.f, 3.5f}, {20.5f, 7.5f}}) {
        add(x - 2, 0, z - 1.25f, x + 2, 1, z - 0.6f, OAK, WOOD);
        add(x - 2, 2.4f, z - 1.25f, x + 2, 2.6f, z + 1.25f, fmodf(x, 1) > 0.1f ? RED : YELLOW, ENAMEL);
        for (float sx : {-1.93f, 1.93f}) for (float sz : {-1.18f, 1.18f}) add(x + sx - 0.07f, 0, z + sz - 0.07f, x + sx + 0.07f, 2.4f, z + sz + 0.07f, BRASSY, BRASS);
        add(x + 0.6f, 0, z + 0.2f, x + 1.6f, 0.9f, z + 1.2f, OAK, WOOD);
    }
    for (float z : {-12.f, -5.5f, 5.5f, 9.f}) add(15.6f, 0, z - 0.4f, 16.4f, 5, z + 0.4f, YELLOW, ENAMEL);

    // South: the platforms, a footbridge over the track, and a signal box
    for (int i = 0; i < 14; i++) {
        float x = -7.9f - i * 0.4f, h = 0.9f + (i + 1) * 3.4f / 14;
        add(x - 0.4f, h - 0.3f, 11, x, h, 13, DARK, IRON);
        add(-21.6f + i * 0.4f, h - 0.3f, 18.6f, -21.2f + i * 0.4f, h, 20.5f, DARK, IRON);
    }
    add(-16, 4, 11, -13.5f, 4.3f, 20.5f, DARK, IRON);
    add(-16, 4.3f, 11, -15.88f, 5.2f, 18.5f, BLUE, ENAMEL);
    add(-13.62f, 4.3f, 13.1f, -13.5f, 5.2f, 20.5f, BLUE, ENAMEL);
    add(-16, 4.3f, 20.4f, -13.5f, 5.2f, 20.5f, BLUE, ENAMEL);
    add(14, 0.9f, 19, 20, 3.7f, 22, BLUE, ENAMEL);
    add(12.6f, 0.9f, 20.2f, 14, 2.2f, 21.6f, OAK, WOOD);
    for (float x : {-26.f, -4.f, 8.f, 26.f}) add(x - 0.35f, 0.9f, 20.6f, x + 0.35f, 5, 21.3f, CREAM, ENAMEL);
    add(-1, 0.9f, 20, 5, 1.7f, 20.6f, OAK, WOOD);
    add(-25, 0.9f, 11.2f, -22.6f, 2.2f, 12.4f, OAK, WOOD);
    add(12, 0.9f, 11.3f, 14, 2.1f, 12.5f, OAK, WOOD);
    add(22, 0.9f, 11, 23.2f, 2.3f, 12.2f, OAK, WOOD);

    arena.pads = {{-12.6f, 0, -9.5f}, {12.5f, 0, 7.8f}, {23, 0, -15.6f}};
    arena.zips = {{{18.5f, 6.5f, -17}, {17, 6.0f, 19.6f}}, {{-18.5f, 6.5f, -17}, {-14.75f, 6.6f, 11.4f}}};
    arena.spawns.clear();
    const float places[12][3] = {{-28, 0, -11}, {-27, 0, 8}, {-18, 0, -11}, {28, 0, -12}, {28, 0, 8}, {18, 0, 4}, {0, 0, -20}, {-17, 5, -20}, {17, 5, -20}, {-27, 2, 20}, {27, 2, 20}, {1, 2, 12}};
    for (auto& s : places) arena.spawns.push_back({s[0], floor_under(s[0], s[2], s[1]) + 0.02f, s[2]});
    build_nav();
}

