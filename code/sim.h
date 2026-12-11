// The whole game without pictures or sound: arena, movement, fighting, clocks, rewind and bots.
// World::step takes one Input per player and nothing else, so a game server could run this file alone.
#pragma once
#include "core.h"
#include <queue>

constexpr int PLAYERS = 8, GOAL = 25;
constexpr float TICK = 1 / 60.f, LIFE = 20, FINAL_LIFE = 10, MATCH = 300, FINAL = 45;
constexpr float GRAVITY = 20, RUN = 9, FLOW = 4.5f, SLIDE = 12.5f, TOP_SPEED = 18, JUMP = 7.6f, STEP = 0.55f, CLIMB = 1.65f, VAULT_UP = 1.35f, MANTLE_UP = 2.3f, HARD_FALL = 9.5f, WIDE = 0.4f, TALL = 1.8f, LOW = 1.2f;
constexpr float REWIND_COST = 5, REWIND_TIME = 0.35f, REWIND_BACK = 2.5f, REWIND_WAIT = 4;
constexpr float EARSHOT = 14, WARN = 8; // how far ticking carries; below WARN seconds you sense the nearest enemy
constexpr float HX = 30, HZ = 22; // half the arena's size

// --- fighting: what can stop you ---------------------------------------------
enum { PUNCH, HOOK, SMASH, KICK, TACKLE, STOMP, SLAM, BY_TRAIN, BY_CLOCK, HOWS };
// back: damage times this when you hit the key on their back. steal: seconds you take off their clock doing it.
struct Glove { const char *name, *feel; float jab, hook, smash, gap, reach, knock, back, steal, arc; };
inline const Glove GLOVES[4] = {
    {"springers", "gloves on springs. long reach, good at everything.", 14, 25, 42, 0.30f, 3.0f, 1, 1.4f, 2.5f, 0.70f},
    {"clappers", "cymbals. fast, and they hit everyone in front of you.", 11, 19, 32, 0.24f, 2.6f, 0.8f, 1.4f, 2.5f, 0.25f},
    {"hammers", "slow and huge. send people flying into walls.", 23, 39, 60, 0.45f, 2.8f, 1.7f, 1.3f, 2.5f, 0.65f},
    {"pinchers", "quick claws. made for stealing time from behind.", 12, 21, 36, 0.25f, 2.6f, 0.5f, 1.8f, 5.0f, 0.70f},
};
constexpr float PARRY = 0.2f, CHARGE = 0.6f, KICK_WAIT = 1.4f;

// --- arena -----------------------------------------------------------------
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

// --- players ---------------------------------------------------------------
struct Input { float x = 0, z = 0, yaw = 0, pitch = 0; bool fire = false, jump = false, slide = false, rewind = false, kick = false, block = false; };
enum { IDLE, JABBING, HOOKING, CHARGING, SMASHING, KICKING };
struct Past { V3 p; float hp; };
enum { ON_FEET, VAULT, MANTLE, ZIPPING };
struct Parkour {
    int move = ON_FEET, kicks = 0, zip = 0;
    float t = 0, secs = 1, flow = 0, air = 0, wall_t = 0, lock = 0, climb = 0.6f, roll_t = 9, hard_t = 9, land_t = 9, prime = 9, kick_t = 9;
    V3 from, to, vel, wall, last_wall; // wall: which way the wall you are running on faces
    bool climbing = false;
};
struct Player {
    V3 p, v;
    float yaw = 0, pitch = 0, hp = 100, clock = LIFE, age = 0, dead_t = 0;
    bool alive = false, ground = false, started = false, low = false, out = false;
    float slide = 0, slide_cd = 0, coyote = 0, jump_buf = 0, stride = 0;
    int glove = 0, act = IDLE, combo = 0, knock_by = -1;
    bool struck = false, queued = false; // struck: this swing has already done its damage
    float act_t = 0, since = 9, charge = 0, guard = -1, guard_cd = 0, stun = 0, kick_cd = 0, knock_t = 9, hit_t = 9, tackle_cd = 0;
    float rewind_cd = 0, rewinding = -1, since_rewind = 9;
    std::vector<Past> past;
    Parkour k;
    Input was;
    int kills = 0, deaths = 0, streak = 0, best_streak = 0, rewind_kills = 0, timeouts = 0, life_rewind_kills = 0;
    float left_sum = 0, dealt[PLAYERS] = {}, hurt_t = 9, key = 0;
    int hurt_by = -1, style = 0;
    std::string name;
    // How long the current swing lasts, and when in it the hit lands
    float swing() const { float g = GLOVES[glove].gap; return act == JABBING ? g : act == HOOKING ? g * 1.5f : act == SMASHING ? 0.5f : act == KICKING ? 0.42f : 0; }
    float impact() const { return act == SMASHING ? 0.08f : act == KICKING ? 0.12f : swing() * 0.33f; }
    float tall() const { return low ? LOW : TALL; }
    V3 eye() const { return p + V3{0, low ? 1.0f : 1.62f, 0}; }
};
inline V3 facing(float yaw, float pitch) { return {-sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)}; }
inline float wrap(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }

enum { E_HIT, E_KILL, E_REWIND, E_REWOUND, E_BLOCK, E_PARRY, E_BREAK, E_STEAL, E_SLAM, E_CHARGE, E_JUMP, E_LAND, E_SLIDE, E_STEP, E_SWING, E_SPAWN, E_HORN, E_FINAL, E_OVER, E_STREAK, E_ASSIST, E_DRY, E_GO, E_VAULT, E_MANTLE, E_WALL, E_KICK, E_ROLL, E_HARD, E_BOUNCE, E_ZIP };
struct Event { int type, a = -1, b = -1, n = 0; V3 p, q; float x = 0; };
struct Brain { // what a bot is thinking
    int target = -1, prey = -1;
    float skill = 0.5f, scan = 0, react = 0, strafe = 1, strafe_t = 0, repath = 0, prey_t = 0, stuck_t = 0, hit_t = 0, hold = 0, guard = 0;
    V3 seen, stuck_p, roam;
    std::vector<int> path;
    size_t at = 0;
};

struct World {
    Player pl[PLAYERS];
    Brain brain[PLAYERS];
    std::vector<Event> events;
    float time = 0, left = MATCH, countdown = 3, train_x = 1e6f, over_t = 0;
    bool over = false, overtime = false, final_wind = false;
    int winner = -1, kills_by[HOWS] = {}, last_out = -1;
    Rng rng{1};
    struct Harm { int to, from, how; float n; };
    std::vector<Harm> harms;

    void begin(uint32_t seed, float skill) {
        *this = World{};
        rng = Rng(seed);
        static const char* names[PLAYERS] = {"You", "Bobbin", "Sprocket", "Mabel", "Tock", "Pip", "Ludo", "Flint"};
        for (int i = 0; i < PLAYERS; i++) {
            pl[i].name = names[i];
            pl[i].glove = i ? rng.below(4) : 0;
            pl[i].style = i % 3;
            brain[i].skill = clampf(skill + rng.in(-0.12f, 0.12f), 0.05f, 1);
        }
        for (int i = 0; i < PLAYERS; i++) spawn(i);
    }
    void say(int type, int a = -1, int b = -1, V3 p = {}, V3 q = {}, int n = 0, float x = 0) { events.push_back({type, a, b, n, p, q, x}); }
    float cap() const { return final_wind || overtime ? FINAL_LIFE : LIFE; }

    // --- the train: five seconds of crossing at the end of every 45
    float train_phase() const { return fmodf(time, 45); }
    bool train_soon() const { return train_phase() > 36.5f; }
    Box train() const { return {{train_x - 12, 0.2f, 14.6f}, {train_x + 12, 3.6f, 17.4f}, {}, 0}; }
    float ray(V3 o, V3 d, float reach) const {
        float t = wall_ray(o, d, reach);
        if (fabsf(train_x) < 60) { Box b = train(); t = std::min(t, ray_box(o, d, b.lo, b.hi)); }
        return t;
    }
    bool sees(V3 a, V3 b) const { V3 d = b - a; float l = len(d); return ray(a, d * (1 / std::max(l, 0.01f)), l) >= l - 0.01f; }

    struct Hit { float t; int who = -1; bool head = false; };
    Hit trace(int from, V3 o, V3 d, float reach) const {
        Hit h{ray(o, d, reach)};
        for (int i = 0; i < PLAYERS; i++) {
            if (i == from || !pl[i].alive) continue;
            const Player& q = pl[i];
            float tall = q.tall(), t = ray_box(o, d, q.p + V3{-0.38f, 0, -0.38f}, q.p + V3{0.38f, tall - 0.3f, 0.38f});
            V3 c = q.p + V3{0, tall - 0.18f, 0} - o;
            float along = dot(c, d), off = dot(c, c) - along * along, r = 0.25f;
            float th = along > 0 && off < r * r ? along - sqrtf(r * r - off) : 1e9f;
            if (std::min(t, th) < h.t) h = {std::min(t, th), i, th < 1e8f};
        }
        return h;
    }

    void spawn(int i) {
        Player& p = pl[i];
        float best = -1e9f; V3 at = arena.spawns[0];
        for (auto& s : arena.spawns) {
            float score = rng.in(0, 8), near_ = 30;
            for (int j = 0; j < PLAYERS; j++) if (j != i && pl[j].alive) { near_ = std::min(near_, len(pl[j].p - s)); if (sees(pl[j].eye(), s + V3{0, 1, 0})) score -= 5; }
            if (score + near_ > best) { best = score + near_; at = s; }
        }
        p.p = at; p.v = {};
        p.yaw = atan2f(at.x, at.z); p.pitch = 0;
        p.hp = 100; p.clock = cap(); p.age = 0; p.alive = true; p.started = false; p.ground = true; p.low = false;
        p.slide = p.slide_cd = p.stun = p.kick_cd = p.guard_cd = p.tackle_cd = p.charge = p.rewind_cd = 0; p.act = IDLE; p.guard = -1; p.queued = false;
        p.rewinding = -1; p.since_rewind = p.hurt_t = p.hit_t = p.knock_t = p.since = 9; p.knock_by = -1; p.hurt_by = -1; p.streak = 0; p.life_rewind_kills = 0;
        p.past.clear(); p.k = {};
        memset(p.dealt, 0, sizeof p.dealt);
        brain[i].path.clear(); brain[i].target = brain[i].prey = -1; brain[i].prey_t = 0; brain[i].roam = at; brain[i].stuck_p = at;
        say(E_SPAWN, i, -1, at);
    }
    void die(int i, int from, int how) {
        Player& p = pl[i];
        if (!p.alive) return;
        p.alive = false; p.dead_t = 0; p.deaths++;
        last_out = i;
        kills_by[how]++;
        if (how == BY_CLOCK) p.timeouts++;
        if (from == i) from = -1;
        bool rewound = false;
        if (from >= 0) {
            Player& k = pl[from];
            rewound = k.since_rewind < 1.5f;
            k.left_sum += k.clock;
            k.kills++; k.streak++; k.best_streak = std::max(k.best_streak, k.streak);
            if (rewound) { k.rewind_kills++; k.life_rewind_kills++; }
            k.clock = cap();
            k.hp = std::min(100.f, k.hp + 50);
            if (k.streak == 3 || k.streak == 5 || k.streak == 8) say(E_STREAK, from, -1, k.p, {}, k.streak);
        }
        for (int j = 0; j < PLAYERS; j++) if (j != i && j != from && pl[j].alive && pl[j].dealt[i] >= 40) { pl[j].clock = std::min(cap(), pl[j].clock + 6); say(E_ASSIST, j, i); }
        for (auto& q : pl) q.dealt[i] = 0;
        say(E_KILL, i, from, p.p, p.v, how, rewound ? 1.f : 0.f);
    }

    // --- moving. Speed is something you build and keep: "flow" raises your top speed, and every trick feeds it.
    void start_move(Player& p, int move, V3 to, V3 vel, float secs) { p.k.move = move; p.k.t = 0; p.k.secs = secs; p.k.from = p.p; p.k.to = to; p.k.vel = vel; p.slide = 0; }
    void feed(Player& p, float n) { p.k.flow = clampf(p.k.flow + n, 0, 1); }
    // Vaults, climbs over ledges and zip lines move you along a set path. True while one is running.
    bool scripted(int i, const Input& c) {
        Player& p = pl[i];
        Parkour& k = p.k;
        if (k.move == ON_FEET) return false;
        k.t += TICK;
        p.low = false; p.ground = false;
        if (k.move == ZIPPING) {
            V3 d = k.to - k.from; float l = len(d), f = k.t * 15 / l; d = d * (1 / l);
            p.p = k.from + d * std::min(k.t * 15, l) - V3{0, 2.2f, 0};
            p.v = d * 15.f;
            if ((c.jump && !p.was.jump) || (c.slide && !p.was.slide) || f >= 1) { k.move = ON_FEET; k.lock = 0.4f; k.air = 0; p.v = d * 14.f + V3{0, f >= 1 ? 2.f : 5.f, 0}; say(E_JUMP, i, -1, p.p); }
            return true;
        }
        float f = std::min(1.f, k.t / k.secs), xz = k.move == VAULT ? f : smooth(0.45f, 1, f), y = k.move == VAULT ? smooth(0, 0.6f, f) : smooth(0, 0.8f, f);
        p.p = {lerpf(k.from.x, k.to.x, xz), lerpf(k.from.y, k.to.y, y) + (k.move == VAULT ? sinf(f * PI) * 0.1f : 0), lerpf(k.from.z, k.to.z, xz)};
        p.v = k.vel;
        if (f >= 1) { k.move = ON_FEET; p.ground = true; p.v.y = 0; k.air = 0; k.climb = 0.6f; }
        return true;
    }
    void walk(int i, const Input& c) {
        Player& p = pl[i];
        Parkour& k = p.k;
        k.roll_t += TICK; k.hard_t += TICK; k.land_t += TICK; k.kick_t += TICK; k.lock -= TICK; p.slide_cd -= TICK;
        k.prime = c.slide && !p.was.slide ? 0 : k.prime + TICK;
        p.jump_buf = c.jump && !p.was.jump ? 0.12f : p.jump_buf - TICK;
        if (scripted(i, c)) return;
        V3 ahead{-sinf(p.yaw), 0, -cosf(p.yaw)}, side{cosf(p.yaw), 0, -sinf(p.yaw)}, wish = ahead * c.z + side * c.x;
        float wl = len(wish);
        if (wl > 1) wish = wish * (1 / wl);
        wl = std::min(wl, 1.f);
        V3 h{p.v.x, 0, p.v.z};
        float sp = len(h);
        p.coyote = p.ground ? 0.1f : p.coyote - TICK;
        k.air = p.ground ? 0 : k.air + TICK;
        if (p.ground) { k.wall_t = 0; k.climb = 0.6f; k.kicks = 0; k.last_wall = {}; }
        if (sp < 5) feed(p, -1.2f * TICK);
        else if (p.ground && c.z > 0.5f && k.hard_t > 0.5f) feed(p, 0.15f * TICK);
        bool jumped = false;
        if (p.jump_buf > 0 && p.coyote > 0) {
            p.v.y = JUMP; p.ground = false; jumped = true;
            p.coyote = p.jump_buf = p.slide = 0;
            say(E_JUMP, i, -1, p.p);
        }
        if (c.slide && p.ground && p.slide <= 0 && p.slide_cd <= 0 && sp > 4) {
            p.slide = 0.9f; p.slide_cd = 1.0f;
            V3 d = wl > 0.1f ? norm(wish) : norm(h);
            h = d * clampf(sp + 2, SLIDE, TOP_SPEED);
            feed(p, 0.06f);
            say(E_SLIDE, i, -1, p.p);
        }
        if (p.slide > 0) {
            p.slide -= TICK;
            sp = len(h);
            float want = sp - 4.5f * TICK;
            V3 d = norm(h);
            if (wl > 0.1f) d = norm(d + norm(wish) * (1.8f * TICK));
            h = d * std::max(want, 0.f);
            if (!c.slide || want < 6) p.slide = 0;
        } else if (p.ground) {
            float most = (RUN + FLOW * k.flow) * (k.hard_t < 0.35f ? 0.55f : 1.f);
            if (p.guard >= 0) most = 5.5f;
            float goal = sp > most && dot(h, wish) > 0 ? std::max(most, sp - 8 * TICK) : most;
            V3 d = wish * goal - h;
            float l = len(d), step_ = (p.knock_t < 0.4f || p.stun > 0 ? 14 : 75) * TICK; // you skid when you have been hit
            h += l > step_ ? d * (step_ / l) : d;
        } else if (wl > 0.1f) { // in the air you keep your speed and bend where it points
            V3 d = norm(wish);
            float cur = dot(h, d);
            if (cur < RUN * 0.9f && (sp < RUN || cur < 0)) h += d * std::min(RUN * 0.9f - cur, 24 * TICK);
            else if (cur > 0) h = turn(norm(h), d, 2.4f * TICK) * sp;
        }
        // Walls: run along them, climb them, kick off them
        k.climbing = false;
        bool running = false;
        if (!p.ground && !jumped) {
            for (V3 d : {V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 0, 1}, V3{0, 0, -1}}) {
                if (!wall_beside(p.p, d)) continue;
                V3 n = -d;
                bool same = dot(n, k.last_wall) > 0.5f;
                if (p.jump_buf > 0 && k.air > 0.12f && k.lock <= 0 && !(same && k.kicks >= 2)) {
                    h = h - n * dot(h, n) + n * 6.5f + ahead * 1.5f;
                    p.v.y = 7.6f; p.jump_buf = 0; k.lock = 0.3f; k.kick_t = 0;
                    k.kicks = same ? k.kicks + 1 : 1; k.last_wall = n; k.wall_t = 0; k.climb = std::max(k.climb, 0.25f);
                    feed(p, 0.12f);
                    say(E_KICK, i, -1, p.p, n);
                    break;
                }
                if (k.lock > 0 || c.z < 0.1f || p.slide > 0) continue;
                float facing_ = dot(ahead, d);
                V3 along = h - n * dot(h, n);
                float as = len(along);
                if (facing_ > 0.72f) {
                    if (k.climb > 0 && p.v.y < 6) { k.climb -= TICK; k.climbing = true; p.v.y = std::max(p.v.y, 5.4f); p.stride += 5 * TICK; }
                } else if (as > 4.5f && k.wall_t < 1.3f && dot(along, ahead) > 0 && (!same || k.kicks == 0 || k.wall_t > 0)) {
                    if (k.wall_t <= 0) { p.v.y = std::max(p.v.y, 2.f); say(E_WALL, i, -1, p.p, n); }
                    running = true;
                    k.wall = n; k.wall_t += TICK;
                    p.v.y = std::max(p.v.y - 5 * TICK, lerpf(1.6f, -2.2f, k.wall_t / 1.3f));
                    h = norm(along) * std::min(std::max(as, std::min(RUN + 3, as + 14 * TICK)), TOP_SPEED);
                    feed(p, 0.2f * TICK);
                }
                if (running) break;
            }
        }
        if (!running) { if (dot(k.wall, k.wall) > 0 && !p.ground) k.last_wall = k.wall; k.wall = {}; }
        // Zip lines: jump into one and keep holding jump
        if (!p.ground && k.lock <= 0 && c.jump && k.air > 0.15f) for (size_t z = 0; z < arena.zips.size(); z++) {
            auto& q = arena.zips[z];
            V3 d = q.b - q.a, o = p.p + V3{0, 2.2f, 0} - q.a;
            float f = clampf(dot(o, d) / dot(d, d), 0.02f, 0.98f);
            if (len(o - d * f) > 1.3f) continue;
            V3 at = q.a + d * f, end = dot(d, ahead) > 0 ? q.b : q.a;
            k.move = ZIPPING; k.zip = (int)z; k.t = 0; k.from = at; k.to = end; p.slide = 0;
            feed(p, 0.2f);
            say(E_ZIP, i, -1, p.p);
            return;
        }
        sp = len(h);
        if (sp > TOP_SPEED) h = h * (TOP_SPEED / sp);
        p.v.x = h.x; p.v.z = h.z;
        p.low = p.slide > 0 || (k.roll_t < 0.3f) || (p.low && blocked(p.p, TALL));
        float tall = p.tall(), fall = p.v.y;
        bool was_ground = p.ground;
        for (int axis = 0; axis < 2; axis++) {
            V3 q = p.p;
            float& v = axis ? p.v.z : p.v.x;
            (axis ? q.z : q.x) += v * TICK;
            float top = overlap_top(q, tall);
            if (top < -1e8f) { p.p = q; continue; }
            float rise = top - p.p.y;
            bool fits = rise < MANTLE_UP && !blocked({q.x, top + 0.001f, q.z}, TALL), into = wl > 0.1f && (axis ? wish.z : wish.x) * v > 0;
            if (fits && rise <= STEP && !blocked({q.x, top + 0.001f, q.z}, tall)) { p.p = {q.x, top + 0.001f, q.z}; p.v.y = std::max(p.v.y, 0.f); p.ground = was_ground = true; }
            else if (fits && into && rise > 0.2f && (rise <= VAULT_UP ? fabsf(v) > 3 || !p.ground : !p.ground && p.v.y < 6.5f)) {
                V3 to{q.x, top + 0.001f, q.z}, push = to;
                (axis ? push.z : push.x) += v > 0 ? 0.35f : -0.35f;
                if (!blocked(push, TALL)) to = push;
                bool vault = rise <= VAULT_UP && sp > 5;
                V3 vel{p.v.x, 0, p.v.z};
                if (!vault) vel = norm(wish) * 6.f;
                start_move(p, vault ? VAULT : MANTLE, to, vel, vault ? 0.24f : 0.2f + rise * 0.09f);
                feed(p, vault ? 0.12f : 0.04f);
                say(vault ? E_VAULT : E_MANTLE, i, -1, p.p);
                return;
            } else {
                if (p.knock_t < 0.8f && fabsf(v) > 7 && rise > CLIMB) { // knocked into a wall
                    p.knock_t = 9; p.stun = std::max(p.stun, 0.35f);
                    harm(i, p.knock_by, 18, SLAM);
                    say(E_SLAM, i, p.knock_by, p.p);
                }
                v = 0;
            }
        }
        p.v.y -= GRAVITY * TICK * (running ? 0.f : 1.f);
        V3 q = p.p;
        q.y += p.v.y * TICK;
        float top = overlap_top(q, tall);
        bool land = false;
        if (top < -1e8f) { p.p = q; p.ground = false; }
        else if (p.v.y <= 0) { p.p.y = std::max(top, q.y) + 0.0005f; land = !was_ground; p.ground = true; p.v.y = 0; }
        else p.v.y = 0;
        if (was_ground && !p.ground && p.v.y <= 0) { // stay glued to stairs going down
            V3 d = p.p - V3{0, STEP, 0};
            float t = overlap_top(d, tall);
            if (t > -1e8f && t <= p.p.y + 0.01f) { p.p.y = t + 0.0005f; p.ground = true; p.v.y = 0; }
        }
        p.p.x = clampf(p.p.x, -HX + WIDE, HX - WIDE); p.p.z = clampf(p.p.z, -HZ + WIDE, HZ - WIDE);
        if (p.ground) for (auto& pad : arena.pads) if (hypotf(p.p.x - pad.x, p.p.z - pad.z) < 1.1f && fabsf(p.p.y - pad.y) < 0.4f) {
            p.v.y = 13; p.ground = land = false; p.slide = 0; k.air = 0; k.climb = 0.6f; k.last_wall = {};
            feed(p, 0.1f);
            say(E_BOUNCE, i, -1, p.p);
        }
        if (land) {
            k.land_t = 0;
            if (fall < -HARD_FALL) {
                V3 f{p.v.x, 0, p.v.z};
                if (k.prime < 0.35f) { // pressing slide just before you land turns the fall into a roll
                    V3 d = wl > 0.1f ? norm(wish) : len(f) > 1 ? norm(f) : ahead;
                    f = d * std::min(std::max(len(f) + 1.5f, RUN + 2), TOP_SPEED);
                    k.roll_t = 0; p.slide_cd = 0.4f;
                    feed(p, 0.25f);
                    say(E_ROLL, i, -1, p.p);
                } else { f = f * 0.55f; k.hard_t = 0; feed(p, -0.35f); say(E_HARD, i, -1, p.p, {}, 0, -fall); }
                p.v.x = f.x; p.v.z = f.z;
            } else if (fall < -4) say(E_LAND, i, -1, p.p, {}, 0, -fall);
        }
        if ((p.ground && p.slide <= 0 && k.roll_t > 0.3f) || running || k.climbing) {
            float before = p.stride;
            p.stride += (k.climbing ? 0 : sp) * TICK;
            if (int(before / 2.4f) != int(p.stride / 2.4f)) say(E_STEP, i, -1, p.p, {}, running ? 1 : 0);
        }
    }

    // --- fighting
    void harm(int to, int from, float n, int how) {
        if (n <= 0 || !pl[to].alive || (!pl[to].started && pl[to].age < 2)) return;
        harms.push_back({to, from, how, n});
    }
    // The enemy you'd hit swinging now, or -1
    int in_reach(int i, float reach, float arc) const {
        const Player& p = pl[i];
        V3 f = facing(p.yaw, p.pitch), eye = p.eye();
        int best = -1; float bs = 1e9f;
        for (int j = 0; j < PLAYERS; j++) {
            if (j == i || !pl[j].alive) continue;
            V3 d = pl[j].p + V3{0, pl[j].tall() * 0.65f, 0} - eye;
            float l = len(d), a = dot(norm(d), f);
            if (l > reach || (a < arc && l > 0.9f) || a < 0 || !sees(eye, pl[j].eye())) continue;
            if (l - a * 2 < bs) { bs = l - a * 2; best = j; }
        }
        return best;
    }
    void swing(int i, int act_) {
        Player& p = pl[i];
        const Glove& g = GLOVES[p.glove];
        p.act = act_; p.act_t = 0; p.struck = false; p.charge = act_ == SMASHING ? p.charge : 0;
        // Swings carry you at whoever you are swinging at
        int j = in_reach(i, g.reach + (act_ == SMASHING ? 3.5f : 1.8f), 0.8f);
        if (j >= 0) {
            V3 d = pl[j].p - p.p; d.y = 0;
            float l = len(d), want = act_ == SMASHING ? 13.f : 8.5f;
            d = norm(d);
            if (l > 1.3f && dot(p.v, d) < want) p.v += d * (want - dot(p.v, d));
        } else if (act_ == SMASHING) p.v += V3{-sinf(p.yaw), 0, -cosf(p.yaw)} * 4.f;
        say(E_SWING, i, -1, p.p, {}, act_);
    }
    void land(int i, int j, int how) {
        Player &p = pl[i], &q = pl[j];
        if (!q.started && q.age < 2) return;
        const Glove& g = GLOVES[p.glove];
        V3 d = q.p - p.p; d.y = 0; d = norm(d);
        float dmg = how == PUNCH ? g.jab : how == HOOK ? g.hook : how == SMASH ? g.smash * lerpf(0.7f, 1, p.charge) : 14;
        dmg *= 1 + 0.6f * clampf((hypotf(p.v.x, p.v.z) - RUN) / 9, 0, 1); // speed is damage
        bool front = dot(facing(q.yaw, 0), d) < -0.25f, behind = dot(facing(q.yaw, 0), d) > 0.45f;
        float knock = how == PUNCH ? 3.f : how == HOOK ? 8.f : 13.f, stun = how == PUNCH ? 0 : how == HOOK ? 0.2f : how == SMASH ? 0.45f : 0.35f;
        if (how != KICK) knock *= g.knock;
        if (q.guard >= 0 && front) {
            if (how != KICK && q.guard < PARRY) { // caught it: they reel, you gain time
                p.stun = 0.8f; p.act = IDLE; p.v = d * -7.f; p.hit_t = 9;
                q.clock = std::min(cap(), q.clock + 1); q.guard_cd = 0;
                say(E_PARRY, j, i, q.p);
                return;
            }
            if (how == PUNCH || how == HOOK) {
                harm(j, i, dmg * 0.2f, how);
                q.v += d * (knock * 0.4f);
                say(E_BLOCK, j, i, q.p);
                return;
            }
            q.guard_cd = 1.5f; stun = 0.7f; // kicks and smashes go straight through
            say(E_BREAK, j, i, q.p);
        }
        if (behind && how != KICK) { // the key
            dmg *= g.back;
            float s = std::min(g.steal, std::max(0.f, q.clock - 0.2f));
            q.clock -= s; p.clock = std::min(cap(), p.clock + s);
            say(E_STEAL, i, j, q.p, {}, 0, s);
        }
        p.hit_t = 0;
        harm(j, i, dmg, how);
        shove(j, i, d, knock, stun);
    }
    void shove(int j, int by, V3 d, float knock, float stun) {
        Player& q = pl[j];
        q.v = V3{q.v.x * 0.3f, q.v.y, q.v.z * 0.3f} + d * knock;
        if (knock > 5) { q.v.y = std::max(q.v.y, knock * 0.36f); q.ground = false; q.knock_t = 0; q.knock_by = by; }
        q.k.move = ON_FEET; q.k.wall = {}; q.slide = 0; q.guard = -1;
        q.stun = std::max(q.stun, stun);
    }
    void fight(int i, const Input& c) {
        Player& p = pl[i];
        const Glove& g = GLOVES[p.glove];
        p.act_t += TICK; p.since += TICK; p.hit_t += TICK; p.kick_cd -= TICK; p.guard_cd -= TICK; p.knock_t += TICK; p.tackle_cd -= TICK;
        if (p.stun > 0) { p.stun -= TICK; p.act = IDLE; p.guard = -1; p.charge = 0; p.queued = false; return; }
        bool press = c.fire && !p.was.fire, free_ = p.act == IDLE || p.act == CHARGING;
        if (c.block && free_ && p.guard_cd <= 0) { p.act = IDLE; p.charge = 0; p.queued = false; p.guard = p.guard < 0 ? 0 : p.guard + TICK; return; }
        if (p.guard >= 0) p.guard_cd = 0.25f; // so tapping block can't parry everything
        p.guard = -1;
        if (c.kick && !p.was.kick && p.kick_cd <= 0 && free_) { p.kick_cd = KICK_WAIT; swing(i, KICKING); return; }
        if (p.act == IDLE) {
            if (press || p.queued) {
                p.queued = false;
                p.combo = p.since < 0.55f ? (p.combo + 1) % 3 : 0;
                swing(i, p.combo == 2 ? HOOKING : JABBING);
            }
        } else if (p.act == CHARGING) {
            float before = p.charge;
            p.charge = std::min(1.f, p.act_t / CHARGE);
            if (before < 1 && p.charge >= 1) say(E_CHARGE, i, -1, p.p);
            if (!c.fire) { if (p.charge > 0.4f) swing(i, SMASHING); else p.act = IDLE; }
        } else {
            if (press) p.queued = true;
            if (!p.struck && p.act_t >= p.impact()) {
                p.struck = true;
                int how = p.act == JABBING ? PUNCH : p.act == HOOKING ? HOOK : p.act == SMASHING ? SMASH : KICK;
                float reach = how == KICK ? 2.7f : g.reach + (how == SMASH ? 0.6f : 0), arc = how == KICK ? 0.6f : g.arc;
                if (arc < 0.5f) { // wide gloves hit everyone in front
                    for (int j = 0; j < PLAYERS; j++) {
                        if (j == i || !pl[j].alive) continue;
                        V3 d = pl[j].p + V3{0, pl[j].tall() * 0.65f, 0} - p.eye();
                        if (len(d) < reach && dot(norm(d), facing(p.yaw, p.pitch)) > arc && sees(p.eye(), pl[j].eye())) land(i, j, how);
                    }
                } else if (int j = in_reach(i, reach, arc); j >= 0) land(i, j, how);
            }
            if (p.act != IDLE && p.act_t >= p.swing()) {
                bool punch = p.act == JABBING || p.act == HOOKING;
                p.act = IDLE; p.since = 0;
                if (punch && c.fire && !p.queued) { p.act = CHARGING; p.act_t = 0; } // keep holding to wind up a smash
            }
        }
    }
    // Sliding into legs, and landing on heads
    void collide() {
        for (int i = 0; i < PLAYERS; i++) for (int j = 0; j < PLAYERS; j++) {
            Player &p = pl[i], &q = pl[j];
            if (i == j || !p.alive || !q.alive || p.rewinding >= 0) continue;
            V3 d = q.p - p.p;
            float flat = hypotf(d.x, d.z);
            if (p.slide > 0 && p.tackle_cd <= 0 && flat < 1.25f && fabsf(d.y) < 0.9f && hypotf(p.v.x, p.v.z) > 7 && (q.started || q.age > 2)) {
                p.tackle_cd = 0.8f; p.hit_t = 0;
                harm(j, i, 16, TACKLE);
                shove(j, i, norm({p.v.x, 0, p.v.z}), 6, 0.7f);
            }
            float above = p.p.y - (q.p.y + q.tall());
            if (!p.ground && p.v.y < -5 && flat < 0.95f && above > -0.6f && above < 0.3f && (q.started || q.age > 2)) {
                p.v.y = 9.5f; p.hit_t = 0; p.k.air = 0; p.k.climb = 0.6f;
                feed(p, 0.15f);
                harm(j, i, 42, STOMP);
                shove(j, i, {}, 0, 0.5f);
            }
        }
    }

    void act(int i, const Input& c) {
        Player& p = pl[i];
        p.yaw = c.yaw; p.pitch = clampf(c.pitch, -1.5f, 1.5f);
        p.age += TICK; p.hurt_t += TICK; p.rewind_cd -= TICK; p.since_rewind += TICK;
        if (!p.started && (p.age > 2 || c.x || c.z || c.fire || c.jump)) p.started = true;
        if (p.rewinding >= 0) {
            p.rewinding += TICK;
            float f = std::min(1.f, p.rewinding / REWIND_TIME), at = (p.past.size() - 1) * (1 - f);
            size_t a = size_t(at), b = std::min(a + 1, p.past.size() - 1);
            p.p = mix(p.past[a].p, p.past[b].p, at - a);
            if (f >= 1) {
                p.hp = std::max(p.hp, p.past[0].hp);
                p.rewinding = -1; p.since_rewind = 0; p.v = {}; p.past.clear(); p.k = {}; p.ground = true;
                say(E_REWOUND, i, -1, p.p);
            }
            p.was = c;
            return;
        }
        if (c.rewind && !p.was.rewind) {
            if (p.clock > REWIND_COST + 1 && p.rewind_cd <= 0 && p.past.size() > 30) {
                p.clock -= REWIND_COST; p.rewind_cd = REWIND_WAIT; p.rewinding = 0; p.slide = p.stun = p.charge = 0; p.act = IDLE; p.guard = -1; p.k = {};
                say(E_REWIND, i, -1, p.p, p.past[0].p);
            } else say(E_DRY, i, -1, p.p);
        }
        Input can = c;
        if (p.stun > 0) { can.x = can.z = 0; can.jump = can.slide = false; }
        walk(i, can);
        p.past.push_back({p.p, p.hp});
        if (p.past.size() > size_t(REWIND_BACK / TICK)) p.past.erase(p.past.begin());
        fight(i, c);
        p.was = c;
    }

    void step(const Input* in) {
        time += TICK;
        if (over) { over_t += TICK; return; }
        if (countdown > 0) {
            countdown -= TICK;
            for (int i = 0; i < PLAYERS; i++) { pl[i].yaw = in[i].yaw; pl[i].pitch = in[i].pitch; pl[i].was = in[i]; pl[i].age = 0; }
            if (countdown <= 0) say(E_GO);
            return;
        }
        for (int i = 0; i < PLAYERS; i++) if (pl[i].alive) act(i, in[i]);
        collide();
        // Train
        float phase = train_phase(), was = fmodf(time - TICK + 45, 45);
        if (phase >= 37.5f && was < 37.5f) say(E_HORN, -1, -1, {0, 2, 16});
        float way = int(time / 45) % 2 ? -1.f : 1.f;
        train_x = phase >= 40 ? way * (-48 + (phase - 40) / 5 * 96) : 1e6f;
        Box t = train();
        for (int i = 0; i < PLAYERS; i++) if (pl[i].alive && touches(t, pl[i].p, pl[i].tall())) die(i, pl[i].hurt_t < 3 ? pl[i].hurt_by : -1, BY_TRAIN);
        // Everyone's hits land at once, so two players can kill each other
        for (auto& q : harms) {
            Player& v = pl[q.to];
            if (!v.alive) continue;
            v.hp -= q.n; v.hurt_t = 0;
            if (q.from != q.to) v.hurt_by = q.from;
            if (q.from >= 0 && q.from != q.to) pl[q.from].dealt[q.to] += q.n;
            say(E_HIT, q.to, q.from, v.p, {}, q.how, q.n);
        }
        struct Dead { int who, by, how; };
        std::vector<Dead> dead;
        for (auto& q : harms) if (pl[q.to].alive && pl[q.to].hp <= 0) dead.push_back({q.to, q.from, q.how});
        harms.clear();
        for (auto& d : dead) die(d.who, d.by, d.how);
        // Clocks run after kills, so a kill on the last tick saves you
        for (int i = 0; i < PLAYERS; i++) {
            Player& p = pl[i];
            if (p.alive && p.started) {
                p.clock = std::min(p.clock, cap()) - TICK;
                if (p.clock <= 0) die(i, -1, BY_CLOCK);
            } else if (!p.alive && !p.out) {
                p.dead_t += TICK;
                if (p.dead_t > 2) spawn(i);
            }
        }
        left -= TICK;
        if (!final_wind && left < FINAL) { final_wind = true; say(E_FINAL); }
        // Is it over?
        int top = 0, tied = 0;
        for (auto& p : pl) top = std::max(top, p.kills);
        for (auto& p : pl) tied += p.kills == top;
        auto finish = [&](int who) { over = true; winner = who; say(E_OVER, who); };
        if (overtime) {
            int standing = 0, who = last_out;
            for (int i = 0; i < PLAYERS; i++) if (pl[i].alive && !pl[i].out) { standing++; who = i; }
            if (standing <= 1) finish(who);
        } else if (top >= GOAL || left <= 0) {
            if (tied == 1) { for (int i = 0; i < PLAYERS; i++) if (pl[i].kills == top) finish(i); }
            else { // tied: one life each, ten seconds, last one running wins
                overtime = true; left = 0;
                for (int i = 0; i < PLAYERS; i++) pl[i].alive = false;
                for (int i = 0; i < PLAYERS; i++) if (pl[i].kills == top) spawn(i);
                for (auto& p : pl) p.out = true;
                for (int i = 0; i < PLAYERS; i++) if (pl[i].alive) pl[i].out = false;
                say(E_FINAL);
            }
        }
        if (overtime && !over) { left = 0; for (auto& p : pl) if (!p.alive) p.out = true; }
    }

    // --- bots. They only use what a player could see or hear.
    Input think(int i) {
        Player& p = pl[i];
        Brain& b = brain[i];
        Input c;
        c.yaw = p.yaw; c.pitch = p.pitch;
        if (!p.alive || countdown > 0) return c;
        V3 eye = p.eye();
        if ((b.scan -= TICK) <= 0) {
            b.scan = 0.15f;
            int best = -1; float bs = 1e9f;
            for (int j = 0; j < PLAYERS; j++) {
                if (j == i || !pl[j].alive) continue;
                V3 d = pl[j].eye() - V3{0, 0.4f, 0} - eye;
                float l = len(d);
                bool aware = dot(norm(d), facing(p.yaw, 0)) > 0.25f || l < 6 || (p.hurt_by == j && p.hurt_t < 1) || j == b.target;
                if (l > 45 || !aware || !sees(eye, pl[j].eye() - V3{0, 0.4f, 0})) continue;
                float score = l + pl[j].hp * 0.06f - (j == b.target ? 4 : 0);
                if (score < bs) { bs = score; best = j; }
            }
            if (best >= 0 && best != b.target) b.react = lerpf(0.5f, 0.17f, b.skill) * rng.in(0.8f, 1.3f);
            b.target = best;
        }
        if ((b.strafe_t -= TICK) <= 0) { b.strafe_t = rng.in(0.35f, 1.0f); b.strafe = rng.f() < 0.5f ? -1.f : 1.f; }
        V3 go; // where to walk, in the world
        float want_yaw = p.yaw, want_pitch = 0;
        bool follow = true;
        b.guard -= TICK; b.hold -= TICK; b.hit_t -= TICK;
        if (b.target >= 0 && pl[b.target].alive) {
            const Player& t = pl[b.target];
            b.seen = t.p; b.react -= TICK;
            V3 d = t.p + V3{0, t.tall() * 0.65f, 0} - eye;
            float l = std::max(len(d), 0.5f), off = lerpf(0.2f, 0.05f, b.skill);
            want_yaw = atan2f(-d.x, -d.z) + off * 2 * noise({time * 1.6f, i * 9.f, 0});
            want_pitch = atan2f(d.y, hypotf(d.x, d.z));
            V3 toward = norm({d.x, 0, d.z}), across{-toward.z, 0, toward.x};
            follow = fabsf(t.p.y - p.p.y) > 1.3f || l > 9;
            if (!follow) go = l > 2.3f ? toward + across * (b.strafe * 0.35f) : across * (b.strafe * 0.9f) + toward * (l < 1.3f ? -0.5f : 0.25f);
            float reach = GLOVES[p.glove].reach;
            bool ready = b.react <= 0 && fabsf(wrap(want_yaw - p.yaw)) < 0.5f;
            if (ready && l < reach + 0.7f && b.hit_t <= 0) { c.fire = !p.was.fire; if (c.fire) b.hit_t = lerpf(0.34f, 0.08f, b.skill) * rng.in(0.6f, 1.5f); }
            if (ready && l < 6 && l > 2.5f && b.hold < -3 && rng.f() < 0.01f) b.hold = rng.in(0.7f, 1.1f); // winds up a smash on the way in
            if (b.hold > 0) c.fire = true;
            bool threat = l < 3.6f && (t.act == JABBING || t.act == HOOKING || t.act == SMASHING) && t.act_t < 0.12f && dot(facing(t.yaw, 0), toward) < -0.6f;
            if (threat && b.guard < -0.4f && rng.f() < 0.02f + 0.05f * b.skill) b.guard = rng.in(0.25f, 0.5f);
            if (b.guard > 0) { c.block = true; c.fire = false; }
            if (l < 2.4f && ready && rng.f() < (t.guard >= 0 ? 0.03f + 0.08f * b.skill : 0.004f)) c.kick = true;
            if (p.ground && l > 3 && l < 6.5f && len(p.v) > 7 && rng.f() < 0.012f * b.skill) c.slide = true;
            if (p.ground && rng.f() < 0.006f + 0.01f * b.skill) c.jump = true;
            if (p.hp < 45 && p.hurt_t < 0.4f && p.clock > 9 && rng.f() < 0.05f * b.skill) c.rewind = true;
        }
        if (follow) { // hunt: walk to the nearest ticking you can hear
            b.prey_t -= TICK;
            if ((b.prey >= 0 && !pl[b.prey].alive) || b.prey_t <= 0 || len(p.p - b.roam) < 2) {
                b.prey = -1; b.prey_t = 2.5f; b.roam = arena.nodes[rng.below((int)arena.nodes.size())].p;
                float bd = 1e9f;
                for (int j = 0; j < PLAYERS; j++) if (j != i && pl[j].alive) { float d = len(pl[j].p - p.p); if (d > EARSHOT && p.clock > WARN) continue; d *= rng.in(0.8f, 1.2f); if (d < bd) { bd = d; b.prey = j; } }
                b.repath = 0;
            }
            if ((b.repath -= TICK) <= 0) { b.repath = rng.in(0.6f, 0.9f); b.path = find_path(p.p, b.target >= 0 ? pl[b.target].p : b.prey >= 0 ? pl[b.prey].p : b.roam, train_soon()); b.at = 0; }
            while (b.at < b.path.size()) {
                V3 d = arena.nodes[b.path[b.at]].p - p.p;
                if (hypotf(d.x, d.z) < 0.75f) b.at++; else break;
            }
            if (b.at < b.path.size()) {
                V3 d = arena.nodes[b.path[b.at]].p - p.p;
                go = norm({d.x, 0, d.z});
                if (d.y > STEP && p.ground && hypotf(d.x, d.z) < 1.4f) c.jump = true;
                if (b.target < 0) {
                    V3 look = arena.nodes[b.path[std::min(b.at + 3, b.path.size() - 1)]].p - p.p;
                    want_yaw = atan2f(-look.x, -look.z);
                    if (b.path.size() - b.at > 8 && p.ground && rng.f() < 0.006f * b.skill) c.slide = true;
                }
            } else if (b.prey >= 0) { V3 d = pl[b.prey].p - p.p; go = norm({d.x, 0, d.z}); want_yaw = atan2f(-d.x, -d.z); }
        }
        if (p.slide > 0) c.slide = true;
        if (train_soon() && p.p.z > 13.3f && p.p.z < 18.7f && p.p.y < 0.9f) go = {0, 0, p.p.z < 16 ? -1.f : 1.f};
        b.stuck_t += TICK;
        if (b.stuck_t > 0.8f) {
            if (len(p.p - b.stuck_p) < 0.7f) { c.jump = true; b.strafe = -b.strafe; b.repath = 0; V3 q = norm({go.z * b.strafe, 0, -go.x * b.strafe}); p.v += q * 3.f; }
            b.stuck_p = p.p; b.stuck_t = 0;
        }
        float turn_ = ease(lerpf(7, 14, b.skill), TICK), most = lerpf(4, 9, b.skill) * TICK;
        c.yaw = p.yaw + clampf(wrap(want_yaw - p.yaw) * turn_, -most, most);
        c.pitch = p.pitch + clampf((want_pitch - p.pitch) * turn_, -most, most);
        V3 ahead{-sinf(c.yaw), 0, -cosf(c.yaw)}, side{cosf(c.yaw), 0, -sinf(c.yaw)};
        c.x = dot(go, side); c.z = dot(go, ahead);
        return c;
    }
};
