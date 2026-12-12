// the maps
#pragma once
#include "arena.h"

inline void add(float x0, float y0, float z0, float x1, float y1, float z1, V3 c, int m) { arena.boxes.push_back({{x0, y0, z0}, {x1, y1, z1}, c, m}); }
// stairs from one spot to another along x or z, w wide
inline void steps(float x0, float z0, float y0, float x1, float z1, float y1, float w, V3 c, int m) {
    bool along_x = fabsf(x1 - x0) > fabsf(z1 - z0);
    int n = std::max(1, int(ceilf(fabsf(y1 - y0) / 0.25f)));
    for (int i = 0; i < n; i++) {
        float a = float(i) / n, b = float(i + 1) / n, y = lerpf(y0, y1, y1 > y0 ? b : a), u = along_x ? lerpf(x0, x1, a) : lerpf(z0, z1, a), v = along_x ? lerpf(x0, x1, b) : lerpf(z0, z1, b);
        float lo = std::min(u, v), hi = std::max(u, v);
        along_x ? add(lo, y - 0.3f, z0 - w / 2, hi, y, z0 + w / 2, c, m) : add(x0 - w / 2, y - 0.3f, lo, x0 + w / 2, y, hi, c, m);
    }
}

// Terminus: old train station. x = west->east, z = north->south
inline void build_terminus() {
    using namespace paint;
    arena.name = "Terminus"; arena.train = true; arena.drop = false; arena.tallest = 6; arena.hx = 30; arena.hz = 22;
    arena.sky = {norm({0.45f, 0.74f, 0.50f}), hex(0x9DB8F0) * 0.75f, hex(0x060A18), hex(0x24375E), hex(0x5A74AC) * 0.62f, hex(0x4A4038) * 0.5f, 0.005f, V3{1.0f, 0.60f, 0.27f} * 2.3f};
    for (float x : {-23.f, -12.f, 12.f, 23.f}) for (float z : {-8.f, 5.f}) arena.lamps.push_back({x, 5.4f, z});
    for (float x : {-15.f, -5.f, 5.f, 15.f}) arena.lamps.push_back({x, 3.2f, -19.5f});
    for (float x : {-20.f, 0.f, 10.f, 24.f}) arena.lamps.push_back({x, 4.6f, 20.5f});
    // floors
    add(-30, -1, -22, 30, 0, -14, mix(CREAM, RED, 0.55f), TILE);
    add(-30, -1, -14, -16, 0, 10.5f, mix(CREAM, GREEN, 0.7f), TILE);
    add(-16, -1, -14, 16, 0, 10.5f, CREAM, TILE);
    add(16, -1, -14, 30, 0, 10.5f, mix(CREAM, YELLOW, 0.8f), TILE);
    add(-30, -1, 10.5f, 30, 0.9f, 14, mix(CREAM, BLUE, 0.6f), TILE);
    add(-30, -1, 14, 30, 0, 18, DARK * 0.9f, STONE);
    add(-30, -1, 18, 30, 0.9f, 22, mix(CREAM, BLUE, 0.6f), TILE);
    // outer walls
    add(-31, -1, -23, 31, 13, -22, RED, WALL);
    add(-31, -1, 22, 31, 9, 23, BLUE, WALL);
    add(-31, -1, -22, -30, 11, 22, GREEN, WALL);
    add(30, -1, -22, 31, 11, 22, YELLOW, WALL);

    // north: the high gallery under the clock, with stairs at both ends
    add(-20, 3.6f, -22, 20, 4, -16.5f, OAK, WOOD);
    for (float x : {-18.f, -12.f, -6.f, 6.f, 12.f, 18.f}) add(x - 0.3f, 0, -17.3f, x + 0.3f, 3.6f, -16.7f, RED, ENAMEL);
    for (auto [a, b] : {std::pair{-20.f, -14.f}, {-10.f, -3.f}, {3.f, 10.f}, {14.f, 20.f}}) add(a, 4, -16.7f, b, 4.9f, -16.5f, CREAM, ENAMEL);
    for (int i = 0; i < 16; i++) for (float s : {-1.f, 1.f}) {
        float a = s * (28 - i * 0.5f), b = s * (27.5f - i * 0.5f);
        add(std::min(a, b), 0, -22, std::max(a, b), 0.25f * (i + 1), -18.5f, SAND, STONE);
    }
    // the grand stair from the gallery down to the concourse
    for (int i = 0; i < 8; i++) add(-2.2f, 3.4f - i * 0.2f, -16.5f + i * 1.3125f, 2.2f, 3.8f - i * 0.2f, -15.1875f + i * 1.3125f, SAND, STONE);
    for (float x : {-10.f, 9.f}) add(x, 0, -12.5f, x + 1, 1.3f, -9.5f, OAK, WOOD);

    // centre: the raised concourse, with a tunnel through it
    add(-9, 0, -6, -1.6f, 2.25f, 6, SAND, STONE);
    add(1.6f, 0, -6, 9, 2.25f, 6, SAND, STONE);
    add(-1.6f, 2.05f, -6, 1.6f, 2.25f, 6, SAND, STONE);
    add(-9, 2.25f, -6, 9, 2.4f, 6, mix(CREAM, RED, 0.25f), TILE);
    add(-1.3f, 2.4f, -1.3f, 1.3f, 5.2f, 1.3f, RED, ENAMEL);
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

    // west: the workshop, all tight corners
    for (auto [a, b] : {std::pair{-14.f, -10.f}, {-7.f, -2.f}, {2.f, 6.f}}) add(-16.2f, 0, a, -15.8f, 3.4f, b, GREEN, WALL);
    add(-30, 0, -14.2f, -26, 3.4f, -13.8f, GREEN, WALL);
    add(-22, 0, -14.2f, -16.2f, 3.4f, -13.8f, GREEN, WALL);
    add(-24, 0, -10, -23.2f, 2.6f, -3, OAK, WOOD);
    add(-21.5f, 0, -6, -18, 2.6f, -5.2f, OAK, WOOD);
    add(-28, 0, 0, -25, 1, 1.2f, OAK, WOOD);
    add(-22, 0, 2.5f, -19, 1.4f, 5.5f, DARK, IRON);
    add(-28.5f, 0, 5, -25.5f, 2.4f, 5.8f, OAK, WOOD);
    add(-29.5f, 0, -8, -28, 1.2f, -6.5f, OAK, WOOD);

    // east: market stalls. Counter, then roof, then the next roof
    for (auto [x, z] : {std::pair{20.5f, -10.f}, {26.f, -5.5f}, {20.5f, -1.f}, {26.f, 3.5f}, {20.5f, 7.5f}}) {
        add(x - 2, 0, z - 1.25f, x + 2, 1, z - 0.6f, OAK, WOOD);
        add(x - 2, 2.4f, z - 1.25f, x + 2, 2.6f, z + 1.25f, fmodf(x, 1) > 0.1f ? RED : YELLOW, ENAMEL);
        for (float sx : {-1.93f, 1.93f}) for (float sz : {-1.18f, 1.18f}) add(x + sx - 0.07f, 0, z + sz - 0.07f, x + sx + 0.07f, 2.4f, z + sz + 0.07f, BRASSY, BRASS);
        add(x + 0.6f, 0, z + 0.2f, x + 1.6f, 0.9f, z + 1.2f, OAK, WOOD);
    }
    for (float z : {-12.f, -5.5f, 5.5f, 9.f}) add(15.6f, 0, z - 0.4f, 16.4f, 5, z + 0.4f, YELLOW, ENAMEL);

    // south: the platforms, a footbridge over the track, and a signal box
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

    for (float x : {-8.f, 8.f}) arena.lamps.push_back({x, 4.9f, -5});
    for (float z : {-3.f, 3.f}) arena.lamps.push_back({0, 1.8f, z});
    arena.pads = {{-12.6f, 0, -9.5f}, {12.5f, 0, 7.8f}, {23, 0, -15.6f}};
    arena.zips = {{{18.5f, 6.5f, -17}, {17, 6.0f, 19.6f}}, {{-18.5f, 6.5f, -17}, {-14.75f, 6.6f, 11.4f}}};
    // cover so fights don't all pile up in the middle
    for (auto [x, z] : {std::pair{-5.f, -10.f}, {5.f, -9.5f}, {-14.6f, -5.f}, {14.6f, 5.2f}, {-14.6f, 5.2f}, {14.6f, -5.f}}) add(x - 0.4f, 0, z - 0.4f, x + 0.4f, 3.6f, z + 0.4f, RED, ENAMEL);
    for (auto [x, z] : {std::pair{-13.f, -7.6f}, {13.5f, -11.f}, {-4.f, 8.4f}, {0.f, -12.5f}}) add(x - 0.75f, 0, z - 0.75f, x + 0.75f, 1.2f, z + 0.75f, OAK, WOOD);
    add(-1, 0, 8.3f, 2, 1, 8.8f, CREAM, ENAMEL);
    // waiting room stuff: benches, a newsstand, trolleys, ticket gates. keeps the x = -12 lane clear, the self test runs there
    for (auto [x0, z0, x1, z1] : {std::tuple{-8.5f, -12.6f, -6.2f, -12.f}, {5.8f, -8.7f, 8.2f, -8.1f}}) add(x0, 0, z0, x1, 0.5f, z1, OAK, WOOD);
    add(11, 0, -3.2f, 13, 2.3f, -1, GREEN, ENAMEL); add(10.7f, 2.3f, -3.5f, 13.3f, 2.45f, -0.7f, CREAM, ENAMEL);
    for (auto [x, z] : {std::pair{4.3f, -12.8f}, {-2.8f, 9.6f}}) add(x - 0.8f, 0, z - 0.4f, x + 0.8f, 1, z + 0.4f, DARK, IRON);
    for (float x : {-8.5f, -7.f, -5.5f, 9.5f, 11.f, 12.5f, 14.f}) add(x - 0.4f, 0, 9.6f, x + 0.4f, 1.1f, 9.9f, CREAM, ENAMEL);
    add(-8.6f, 4, -20.2f, -7.4f, 5.2f, -19, OAK, WOOD); add(7.4f, 4, -21.2f, 8.6f, 5.2f, -20, OAK, WOOD);
    for (auto [x0, y, z0] : {std::tuple{-9.5f, 0.9f, 20.8f}, {21.5f, 0.9f, 20.8f}, {16.f, 0.9f, 11.2f}}) add(x0, y, z0, x0 + 2.4f, y + 0.5f, z0 + 0.6f, OAK, WOOD);
    arena.stage = {0.6f, 0.9f, 12.4f};
    const float places[12][3] = {{-28, 0, -11}, {-27, 0, 8}, {-18, 0, -11}, {28, 0, -12}, {28, 0, 8}, {18, 0, 4}, {0, 0, -20}, {-17, 5, -20}, {17, 5, -20}, {-27, 2, 20}, {27, 2, 20}, {1, 2, 12}};
    for (auto& s : places) arena.spawns.push_back({s[0], floor_under(s[0], s[2], s[1]) + 0.02f, s[2]});
}

// Skyline: rooftops, miss a jump and you fall
inline void build_skyline() {
    using namespace paint;
    arena.name = "Skyline"; arena.train = false; arena.drop = true; arena.tallest = 9.5f; arena.hx = 30; arena.hz = 22;
    arena.sky = {norm({-0.62f, 0.34f, -0.45f}), hex(0xFF8A5A) * 0.9f, hex(0x141640), hex(0xC0567A), hex(0x8A86D8) * 0.75f, hex(0xA06A88) * 0.6f, 0.006f, V3{1.0f, 0.5f, 0.28f} * 1.6f};
    const V3 slate = hex(0x5B6078), plum = hex(0x7A5570), teal = hex(0x3F6F78), brick = hex(0xA8573F), tar = hex(0x6E6A72);
    // the tall buildings all round
    add(-31, -40, -23, 31, 15, -22, plum, WALL); add(-31, -40, 22, 31, 15, 23, teal, WALL); add(-31, -40, -22, -30, 15, 22, brick, WALL); add(30, -40, -22, 31, 15, 22, slate, WALL);
    // roofs: a ring of them round a tall plaza
    auto roof = [&](float x0, float z0, float x1, float z1, float y, V3 c) {
        add(x0, -40, z0, x1, y - 0.3f, z1, c, WALL); add(x0, y - 0.3f, z0, x1, y, z1, mix(tar, c, 0.3f), TILE);
    };
    roof(-29, -20, -14, -5, 3, brick);
    roof(-29, 0, -17, 20, 1, teal);
    roof(-8, -7, 8, 7, 5, plum);
    roof(12, -20, 29, -6, 2, slate);
    roof(14, -1, 29, 20, 4, brick);
    roof(-11, 12, 9, 20, 0, slate);
    roof(-9, -20, 7, -12, 1, teal);
    // ways across
    const V3 plank = hex(0x9A6B42);
    steps(-14, -16, 3, -9, -16, 1, 2, plank, WOOD); steps(7, -16, 1, 12, -16, 2, 2, plank, WOOD);
    steps(-14, -5.8f, 3, -8, -5.8f, 5, 1.8f, plank, WOOD); steps(12, -6.2f, 2, 8, -6.2f, 5, 1.8f, plank, WOOD);
    steps(-23, -5, 3, -23, 0, 1, 2, plank, WOOD); steps(24, -6, 2, 24, -1, 4, 2, plank, WOOD);
    steps(-17, 16, 1, -11, 16, 0, 2, plank, WOOD); steps(9, 16, 0, 14, 16, 4, 2, plank, WOOD);
    steps(0, 12, 0, 0, 7, 5, 2, plank, WOOD);
    // billboards to run along, over the gaps
    add(-13, -1, -11.2f, -9.5f, 8, -10.8f, RED, ENAMEL); add(8.5f, 0, -11.4f, 12, 8, -11, BLUE, ENAMEL);
    add(-15.2f, -1, 4, -14.8f, 7, 11, YELLOW, ENAMEL); add(11.2f, 0, 5, 11.6f, 9, 11, RED, ENAMEL);
    // things on the roofs
    add(-1.6f, 5, -1.6f, 1.6f, 9, 1.6f, OAK, WOOD);
    for (auto [x, z, y] : {std::tuple{-6.f, 4.5f, 5.f}, {5.5f, -4.5f, 5.f}, {-25.f, -15.f, 3.f}, {-18.f, -9.f, 3.f}, {17.f, -12.f, 2.f}, {25.f, -16.f, 2.f}, {19.f, 5.f, 4.f}, {25.f, 13.f, 4.f}, {-26.f, 6.f, 1.f}, {-20.f, 13.f, 1.f}, {-4.f, 17.f, 0.f}, {-5.f, -17.f, 1.f}})
        add(x - 1.1f, y, z - 0.8f, x + 1.1f, y + 1.1f, z + 0.8f, DARK, IRON);
    add(-22.5f, 3, -20, -20, 6, -17.5f, plum, WALL); add(20, 2, -20, 23, 5.2f, -17, teal, WALL); add(26, 4, 4, 29, 7.4f, 8, plum, WALL); add(-29, 1, 15, -25.5f, 4.2f, 18.5f, brick, WALL);
    for (auto [x, z, y] : {std::tuple{-28.8f, -20.f, 3.f}, {28.f, -20.f, 2.f}, {28.f, 19.f, 4.f}, {-28.8f, 19.4f, 1.f}}) add(x, y, z, x + 0.8f, y + 2.4f, z + 0.8f, brick, STONE);
    for (auto [x0, z0, x1, z1, y] : {std::tuple{-8.f, 6.7f, -2.f, 7.f, 5.f}, {2.f, 6.7f, 8.f, 7.f, 5.f}, {-8.f, -7.f, -1.f, -6.7f, 5.f}, {1.f, -7.f, 6.f, -6.7f, 5.f}, {14.f, 1.f, 14.3f, 9.f, 4.f}, {-14.3f, -14.f, -14.f, -7.f, 3.f}}) add(x0, y, z0, x1, y + 0.8f, z1, CREAM, ENAMEL);
    for (auto [x, z, y] : {std::tuple{-23.f, 9.5f, 1.f}, {21.f, -9.f, 2.f}, {14.6f, -15.f, 2.f}, {22.f, 17.f, 4.f}, {17.f, 11.f, 4.f}, {-22.f, -7.6f, 3.f}, {-27.f, -11.f, 3.f}, {4.f, 15.5f, 0.f}, {-8.f, 14.f, 0.f}, {3.f, -15.f, 1.f}})
        add(x - 1.1f, y, z - 0.8f, x + 1.1f, y + 1.1f, z + 0.8f, DARK, IRON);
    // low parapets along the roof edges: cover, and fewer people falling. gaps every few metres and at every plank crossing
    {
        const float roofs[6][5] = {{-29, -20, -14, -5, 3}, {-29, 0, -17, 20, 1}, {12, -20, 29, -6, 2}, {14, -1, 29, 20, 4}, {-11, 12, 9, 20, 0}, {-9, -20, 7, -12, 1}};
        const float crossings[18][2] = {{-14, -16}, {-9, -16}, {7, -16}, {12, -16}, {-14, -5.8f}, {-8, -5.8f}, {12, -6.2f}, {8, -6.2f}, {-23, -5}, {-23, 0}, {24, -6}, {24, -1}, {-17, 16}, {-11, 16}, {9, 16}, {14, 16}, {0, 12}, {0, 7}};
        for (auto& r : roofs) for (int side = 0; side < 4; side++) {
            const bool along_x = side < 2; const float from = along_x ? r[0] : r[1], to = along_x ? r[2] : r[3];
            for (float a = from + 1; a + 3 <= to - 0.5f; a += 5.5f) {
                const float b = a + 3, mid = (a + b) / 2;
                const float ex = along_x ? mid : (side == 2 ? r[0] : r[2]), ez = along_x ? (side == 0 ? r[1] : r[3]) : mid;
                bool near_crossing = false;
                for (auto& c : crossings) near_crossing |= fabsf(c[0] - ex) < (along_x ? 3.2f : 1.5f) && fabsf(c[1] - ez) < (along_x ? 1.5f : 3.2f);
                if (near_crossing) continue;
                const float y = r[4];
                if (along_x) { const float z = side == 0 ? r[1] : r[3] - 0.3f; add(a, y, z, b, y + 0.55f, z + 0.3f, tar, STONE); }
                else { const float x = side == 2 ? r[0] : r[2] - 0.3f; add(x, y, a, x + 0.3f, y + 0.55f, b, tar, STONE); }
            }
        }
    }
    arena.stage = {-5, 5, 0.6f};
    arena.pads = {{6.5f, 0, 14}, {-27, 1, 2}, {-7, 1, -14}, {14, 2, -18.5f}};
    arena.zips = {{{27, 8.6f, 18}, {-20, 5.4f, 18.6f}}, {{0, 11.2f, 0}, {-26, 6.2f, -7}}, {{0, 11.2f, 0.5f}, {27, 7.0f, -9}}};
    arena.lamps = {{-21, 6, -12}, {20, 5, -13}, {21, 7.4f, 10}, {-23, 4.4f, 9}, {-1, 3.2f, 16}, {-1, 4.2f, -16}, {-5, 8.2f, -4}, {5, 8.2f, 4}};
    const float places[12][3] = {{-27, 4, -8}, {-16, 4, -18}, {-27, 2, 12}, {-19, 2, 3}, {-6, 6, -5}, {6, 6, 5}, {27, 3, -8}, {14, 3, -8}, {16, 5, 18}, {27, 5, 1}, {-9, 1, 18}, {4, 2, -18}};
    for (auto& s : places) arena.spawns.push_back({s[0], floor_under(s[0], s[2], s[1]) + 0.02f, s[2]});
}

// Depot: container yard at night. big but broken up so fights happen around corners
inline void build_depot() {
    using namespace paint;
    arena.name = "Depot"; arena.train = false; arena.drop = false; arena.tallest = 7; arena.hx = 39; arena.hz = 29;
    arena.sky = {norm({-0.3f, 0.62f, 0.72f}), hex(0xFFB070) * 0.7f, hex(0x05070F), hex(0x1E2A44), hex(0x48607E) * 0.6f, hex(0x3A3028) * 0.5f, 0.007f, V3{1.0f, 0.56f, 0.24f} * 2.4f};
    const V3 concrete = hex(0x6D6A66), rust = hex(0xA4442E), cobalt = hex(0x2F5DA8), mustard = hex(0xC99A2E), teal = hex(0x2E7F7A), grey = hex(0x7C8088), steel = hex(0x55595F);
    const V3 can[5] = {rust, cobalt, mustard, teal, grey};
    add(-39, -1, -29, 39, 0, 29, concrete, TILE);
    add(-40, -1, -30, 40, 10, -29, steel, WALL); add(-40, -1, 29, 40, 10, 30, steel, WALL); add(-40, -1, -29, -39, 10, 29, steel, WALL); add(39, -1, -29, 40, 10, 29, steel, WALL);
    // the warehouse in the middle: a door on every side, racks inside, a flat roof you can fight on
    for (float s : {-1.f, 1.f}) {
        add(-10, 0, s * 7 - 0.2f, -1.6f, 5.8f, s * 7 + 0.2f, grey, WALL); add(1.6f, 0, s * 7 - 0.2f, 10, 5.8f, s * 7 + 0.2f, grey, WALL);
        add(s * 10 - 0.2f, 0, -7, s * 10 + 0.2f, 5.8f, -1.6f, grey, WALL); add(s * 10 - 0.2f, 0, 1.6f, s * 10 + 0.2f, 5.8f, 7, grey, WALL);
    }
    add(-10.2f, 5.8f, -7.2f, 10.2f, 6.1f, 7.2f, steel, IRON);
    add(-6.2f, 0, 1, -5.4f, 2.4f, 5, OAK, WOOD); add(5.4f, 0, -5, 6.2f, 2.4f, -1, OAK, WOOD);
    add(-3.5f, 0, -4.2f, -2.1f, 1.2f, -2.8f, OAK, WOOD); add(2.1f, 0, 2.8f, 3.5f, 1.2f, 4.2f, OAK, WOOD); add(-1, 0, -0.6f, 1, 0.9f, 0.6f, OAK, WOOD);
    steps(11, -6, 0, 11, 4, 5.8f, 2, steel, IRON); steps(-11, 6, 0, -11, -4, 5.8f, 2, steel, IRON);
    // container rows north and south, every 3rd one stacked with a crate to climb
    int n = 0;
    for (float z : {-24.f, -17.f, 17.f, 24.f}) for (float x = -32; x <= 32; x += 8, n++) {
        if ((n * 7) % 9 == 4) continue;
        const V3 c = can[n % 5];
        add(x - 3, 0, z - 1.2f, x + 3, 2.25f, z + 1.2f, c, ENAMEL);
        if (n % 3 == 1) { add(x - 2.6f, 2.25f, z - 1.2f, x + 3.2f, 4.5f, z + 1.2f, can[(n + 2) % 5], ENAMEL); add(x - 4.4f, 0, z - 0.6f, x - 3.2f, 1.2f, z + 0.6f, OAK, WOOD); }
    }
    // shorter stacks east and west of the warehouse, the other way round
    for (float x : {-34.f, -28.f, -22.f, -16.f, 16.f, 22.f, 28.f, 34.f}) for (float z : {-4.5f, 4.5f}) {
        const V3 c = can[n++ % 5];
        add(x - 1.2f, 0, z - 3, x + 1.2f, 2.25f, z + 3, c, ENAMEL);
        if (n % 4 == 0) add(x - 0.6f, 0, z + (z > 0 ? 3.2f : -4.4f), x + 0.6f, 1.2f, z + (z > 0 ? 4.4f : -3.2f), OAK, WOOD);
    }
    // low cover in the open bands between the rows
    for (auto [x, z] : {std::pair{-26.f, -11.f}, {-12.f, -12.f}, {6.f, -11.5f}, {24.f, -12.f}, {-20.f, 11.5f}, {-4.f, 12.f}, {14.f, 11.f}, {30.f, 12.f}, {-36.f, -20.5f}, {36.f, 20.5f}, {0.f, -20.5f}, {0.f, 20.5f}})
        add(x - 1.5f, 0, z - 0.35f, x + 1.5f, 1.1f, z + 0.35f, mustard * 0.8f, ENAMEL);
    // light poles: tall, thin, and good to run round
    for (auto [x, z] : {std::pair{-20.f, -20.5f}, {20.f, -20.5f}, {-20.f, 20.5f}, {20.f, 20.5f}, {-36.f, -12.f}, {36.f, 12.f}}) { add(x - 0.18f, 0, z - 0.18f, x + 0.18f, 7, z + 0.18f, steel, IRON); arena.lamps.push_back({x, 6.8f, z}); }
    for (auto [x, z] : {std::pair{-5.f, 0.f}, {5.f, 0.f}}) arena.lamps.push_back({x, 4.8f, z});
    arena.lamps.push_back({0, 5.5f, 11.5f}); arena.lamps.push_back({-30, 5, 0}); arena.lamps.push_back({30, 5, 0});
    arena.pads = {{-36, 0, -27}, {36, 0, 27}, {-13, 0, 0}, {13, 0, -10}};
    arena.zips = {{{9.6f, 8.2f, 6.6f}, {35, 5.6f, 26.2f}}, {{-9.6f, 8.2f, -6.6f}, {-35, 5.6f, -26.2f}}};
    arena.stage = {0, 0, 10.6f};
    const float places[12][3] = {{-36, 0, -27}, {36, 0, -27}, {-36, 0, 27}, {36, 0, 27}, {0, 0, -27.5f}, {0, 0, 27.5f}, {-37, 0, 0}, {37, 0, 0}, {0, 0, 3}, {-20, 0, -12}, {20, 0, 12}, {-20, 0, 12}};
    for (auto& s : places) arena.spawns.push_back({s[0], floor_under(s[0], s[2], s[1]) + 0.02f, s[2]});
}

constexpr int MAP_COUNT = 3;
inline const char* MAP_NAMES[MAP_COUNT] = {"Terminus", "Skyline", "Depot"};
inline const char* MAP_FEEL[MAP_COUNT] = {"A station after midnight. Watch for the train.", "Rooftops at dusk. Do not fall."};
inline int map_now = -1;
inline void build_arena(int map) {
    map_now = map;
    arena.boxes.clear(); arena.pads.clear(); arena.zips.clear(); arena.spawns.clear(); arena.lamps.clear();
    map == 2 ? build_depot() : map == 1 ? build_skyline() : build_terminus();
    build_nav();
}
