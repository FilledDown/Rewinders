// Rewinders: your clock is your life. Kill to refill it, spend it to rewind.
// This file is the player's side: input, camera, pictures, sound and menus. The rules are in sim.h.
#include "engine.h"
#include "models.h"
#include <map>

enum State { MENU, PLAY, PAUSE, OVER };
struct Bit { V3 p, v, c; float t, life, size, grav; };
struct Chunk { V3 p, v; float a, spin, t, size; V3 c; bool key; };
struct Beam { V3 a, b, c; float w, t, life; };
struct Ghost { V3 p; float yaw, t; int who; };
struct Feed { std::string by, who, how; bool mine; float t; };

static Rng rng(GetTickCount());
static const V3 SUN = norm(V3{0.45f, 0.74f, 0.50f});
static const V3 COLOURS[PLAYERS] = {hex(0x2F6FB0), hex(0x5E9E62), hex(0xE0AE3F), hex(0x8A5AA0), hex(0xE5853A), hex(0x3FA39C), hex(0x35323A), hex(0xD4608A)};
static const char* HOW[8] = {"Ratchet", "Longhand", "Knocker", "Mainspring", "Winder", "Crank", "Train", "Out of time"};
static const char* STYLES[3] = {"Conductor", "Drummer", "Acrobat"};
static const char* LEVELS[3] = {"Easy", "Normal", "Hard"};
static const float SKILL[3] = {0.15f, 0.5f, 0.9f};
constexpr int ME = 0;

static struct Game {
    State state = MENU;
    bool settings = false;
    World w;
    Input in[PLAYERS];
    V3 was[PLAYERS];
    float yaw = 0, pitch = 0, acc = 0, time = 0, state_t = 0;
    int slot = 0, count = 4;
    struct { bool fire, jump, slide, rewind, reload, melee; } latch{};
    V3 cam; M4 cam_b; float fov = 1.15f, tanx = 1, tany = 1, step_off = 0, eye = 1.62f, zoom = 0;
    float dial = LIFE, hitmark = 0, hurt = 0, shake = 0, kill_t = 0, blur = 0, sepia = 0, flash_t = 0;
    bool head_hit = false;
    std::string kill_a, kill_b, banner; float banner_t = 0;
    std::vector<Bit> bits; std::vector<Chunk> chunks; std::vector<Beam> beams; std::vector<Ghost> ghosts; std::vector<Feed> feed;
    float tick_at[PLAYERS] = {}, key[PLAYERS] = {}, land = 0;
    bool tock = false;
} g;

static bool playing() { return g.state == PLAY || g.state == PAUSE; }
static bool me_alive() { return playing() && g.w.pl[ME].alive; }
static V3 where(int i) { return mix(g.was[i], g.w.pl[i].p, clampf(g.acc / TICK, 0, 1)); }
static void sound(audio::Id id, V3 at, float vol = 1, float rate = 1) {
    V3 d = at - g.cam; float l = len(d);
    audio::play(id, vol / (1 + l * 0.11f), rate * rng.in(0.96f, 1.04f), l > 0.5f ? dot(d, col(g.cam_b, 0)) / l * clampf(l / 4, 0, 1) : 0);
}
static void spray(V3 p, V3 c, int n, float speed, float size, float life, float grav = 14) {
    for (int i = 0; i < n && g.bits.size() < 600; i++) { float t = life * rng.in(0.5f, 1); g.bits.push_back({p, V3{rng.in(-1, 1), rng.in(-0.4f, 1), rng.in(-1, 1)} * speed, c, t, t, size * rng.in(0.6f, 1.3f), grav}); }
}
static void banner(const std::string& s, float t = 2) { g.banner = s; g.banner_t = t; }

static void fresh_match() {
    uint32_t seed = testing ? 7 : GetTickCount();
    g.w.begin(seed, SKILL[save.bots]);
    g.w.pl[ME].main = save.gun; g.w.pl[ME].style = save.style; g.w.pl[ME].ammo[0] = WEAPONS[save.gun].mag;
    g.bits.clear(); g.chunks.clear(); g.beams.clear(); g.ghosts.clear(); g.feed.clear();
    for (int i = 0; i < PLAYERS; i++) g.was[i] = g.w.pl[i].p;
    g.yaw = g.w.pl[ME].yaw; g.pitch = 0; g.slot = 0; g.dial = LIFE; g.acc = 0; g.kill_t = g.banner_t = g.hurt = 0; g.count = 4;
    g.w.events.clear();
}
static void begin() { fresh_match(); g.state = PLAY; g.settings = false; g.state_t = 0; capture(true); }
static void to_menu() { fresh_match(); g.w.countdown = 0; g.state = MENU; g.settings = false; g.state_t = 0; capture(false); }

// --- what happened in the rules, turned into sparks and noise ---------------------
static V3 muzzle(int i) {
    const Player& p = g.w.pl[i];
    M4 m = i == ME && me_alive() ? g.cam_b : euler(p.pitch, p.yaw, 0);
    V3 o = i == ME && me_alive() ? g.cam : where(i) + V3{0, p.low ? 0.8f : 1.35f, 0};
    float side = i == ME ? lerpf(0.17f, 0, g.zoom) : 0.3f;
    return o + col(m, 0) * side - col(m, 1) * (i == ME ? 0.13f : 0.0f) - col(m, 2) * 0.85f;
}
static void react(const Event& e) {
    World& w = g.w;
    bool mine = playing() && e.a == ME;
    switch (e.type) {
    case E_SHOT: {
        const audio::Id ids[5] = {audio::RATCHET_, audio::LONGHAND_, audio::KNOCKER_, audio::SPRING_, audio::WINDER_};
        V3 m = muzzle(e.a);
        if (mine) audio::play(ids[e.n], 0.75f, rng.in(0.97f, 1.03f)); else sound(ids[e.n], e.p, 0.9f);
        if (e.n != MAINSPRING) {
            V3 d = e.q - m; m += d * std::min(0.4f, 1.2f / std::max(len(d), 0.01f));
            g.beams.push_back({m, e.q, {1.6f, 1.2f, 0.7f}, e.n == LONGHAND ? 0.022f : 0.012f, 0.07f, 0.07f});
            if (e.b < 0) { spray(e.q - norm(e.q - e.p) * 0.05f, {1.5f, 1.0f, 0.5f}, 3, 2.5f, 0.02f, 0.25f); spray(e.q - norm(e.q - e.p) * 0.1f, {0.2f, 0.17f, 0.13f}, 1, 0.5f, 0.12f, 0.5f, -0.4f); }
        }
        g.bits.push_back({m, {}, {2.2f, 1.4f, 0.6f}, 0.05f, 0.05f, e.n == KNOCKER ? 0.16f : 0.08f, 0});
        break;
    }
    case E_HIT:
        spray(e.p + V3{0, 1.1f, 0}, {1.6f, 1.1f, 0.4f}, 5, 3.5f, 0.03f, 0.4f);
        if (playing() && e.b == ME && e.a != ME) { g.hitmark = 1; audio::play(audio::TINK, 0.6f, 0.9f + e.x * 0.004f); }
        if (mine) { g.hurt = std::min(1.f, g.hurt + e.x * 0.012f); audio::play(audio::OUCH, 0.6f); }
        break;
    case E_KILL: {
        V3 c = COLOURS[e.a], at = e.p + V3{0, 1, 0};
        for (int i = 0; i < 11; i++) g.chunks.push_back({at + V3{rng.in(-0.2f, 0.2f), rng.in(-0.5f, 0.5f), rng.in(-0.2f, 0.2f)}, e.q * 0.35f + V3{rng.in(-3, 3), rng.in(1, 5), rng.in(-3, 3)}, rng.f() * 6, rng.in(-12, 12), rng.in(1.6f, 3), rng.in(0.07f, 0.17f), i % 3 ? c : paint::BRASSY, i == 0});
        spray(at, {1.6f, 1.2f, 0.5f}, 18, 5, 0.04f, 0.6f);
        g.feed.push_back({e.b >= 0 ? w.pl[e.b].name : "", w.pl[e.a].name, e.x > 0 ? "Rewind kill" : HOW[e.n], playing() && (e.a == ME || e.b == ME), 4});
        if (g.feed.size() > 4) g.feed.erase(g.feed.begin());
        if (playing() && e.b == ME) {
            audio::play(audio::KILL, 0.9f);
            if (e.x > 0) audio::play(audio::DING, 0.8f);
            g.kill_t = 1.3f; g.kill_a = w.pl[e.a].name; g.kill_b = e.x > 0 ? "Rewind kill" : e.n == BY_TRAIN ? "Mind the gap" : "";
        }
        if (mine) { audio::play(audio::STOPPED, 0.8f); g.shake = 0.6f; } else sound(audio::STOPPED, e.p, e.n == BY_CLOCK ? 1.f : 0.5f, 1.2f);
        break;
    }
    case E_REWIND: {
        Player& p = w.pl[e.a];
        g.ghosts.push_back({e.q, p.yaw, REWIND_TIME + 0.25f, e.a});
        for (size_t i = 6; i < p.past.size(); i += 6) g.beams.push_back({p.past[i - 6].p + V3{0, 1, 0}, p.past[i].p + V3{0, 1, 0}, COLOURS[e.a] * 1.6f + V3{0.5f, 0.35f, 0.1f}, 0.07f, 0.8f, 0.8f});
        if (mine) audio::play(audio::REWIND, 0.9f); else sound(audio::REWIND, e.p, 1.1f);
        break;
    }
    case E_REWOUND: spray(e.p + V3{0, 1, 0}, {1.4f, 1.0f, 0.4f}, 14, 3, 0.035f, 0.5f, 4); break;
    case E_BOOM: spray(e.p, {2.2f, 1.3f, 0.5f}, 26, 7, 0.07f, 0.5f); spray(e.p, {0.25f, 0.2f, 0.15f}, 10, 2, 0.5f, 0.9f, -0.5f); sound(audio::BOOM, e.p, 1.3f); g.shake = std::max(g.shake, 0.6f - 0.04f * len(e.p - g.cam)); break;
    case E_JUMP: mine ? audio::play(audio::JUMP_, 0.5f) : sound(audio::JUMP_, e.p, 0.4f); break;
    case E_LAND: if (mine) g.land = std::min(1.f, e.x * 0.06f); mine ? audio::play(audio::LAND, 0.5f) : sound(audio::LAND, e.p, 0.5f); break;
    case E_SLIDE: mine ? audio::play(audio::SLIDE_, 0.7f) : sound(audio::SLIDE_, e.p, 0.7f); break;
    case E_STEP: mine ? audio::play(audio::STEP_, 0.28f, rng.in(0.9f, 1.1f)) : sound(audio::STEP_, e.p, 0.6f); break;
    case E_RELOAD: mine ? audio::play(audio::RELOAD, 0.6f, 1.4f / WEAPONS[e.n].reload) : sound(audio::RELOAD, e.p, 0.4f); break;
    case E_SWING: mine ? audio::play(audio::SWING, 0.7f) : sound(audio::SWING, e.p, 0.6f); break;
    case E_DRY: if (mine) audio::play(audio::DRY, 0.7f); break;
    case E_ASSIST: if (mine) { audio::play(audio::DING, 0.6f, 0.8f); g.kill_t = 1.1f; g.kill_a = "Assist"; g.kill_b = "6 seconds"; } break;
    case E_STREAK: if (mine) banner(std::to_string(e.n) + " kills in one life"); break;
    case E_HORN: if (playing()) sound(audio::HORN, e.p, 2.2f); break;
    case E_FINAL: if (playing()) { banner(w.overtime ? "Tie. Last one running wins" : "Final wind. Ten seconds each", 3); audio::play(audio::GO, 0.8f); } break;
    case E_GO: audio::play(audio::GO, 0.8f, 1.2f); banner("Wind up", 1); break;
    case E_SPAWN: g.was[e.a] = w.pl[e.a].p; if (mine) { g.yaw = w.pl[ME].yaw; g.pitch = 0; g.step_off = 0; g.slot = 0; } break;
    case E_OVER:
        if (playing()) {
            g.state = OVER; g.state_t = 0; capture(false);
            audio::play(e.a == ME ? audio::WIN : audio::LOSE, 0.9f);
            save.games++; save.wins += e.a == ME; save.best = std::max(save.best, w.pl[ME].kills);
            write_save();
        }
        break;
    }
}
static void tick() {
    World& w = g.w;
    for (int i = 0; i < PLAYERS; i++) g.was[i] = w.pl[i].p;
    for (int i = playing() && !testing ? 1 : 0; i < PLAYERS; i++) g.in[i] = w.think(i);
    if (playing() && !testing) {
        Input& c = g.in[ME];
        c.yaw = g.yaw; c.pitch = g.pitch;
        c.x = float(keys['D'] || keys[VK_RIGHT]) - float(keys['A'] || keys[VK_LEFT]);
        c.z = float(keys['W'] || keys[VK_UP]) - float(keys['S'] || keys[VK_DOWN]);
        c.fire = keys[VK_LBUTTON] || g.latch.fire;
        c.jump = keys[VK_SPACE] || g.latch.jump;
        c.slide = keys[VK_SHIFT] || keys[VK_CONTROL] || keys['C'] || g.latch.slide;
        c.rewind = keys['Q'] || g.latch.rewind;
        c.reload = keys['R'] || g.latch.reload;
        c.melee = keys['E'] || keys['V'] || keys[VK_XBUTTON1] || g.latch.melee;
        c.slot = g.slot;
    } else if (playing()) { g.yaw = g.in[ME].yaw; g.pitch = g.in[ME].pitch; g.slot = g.in[ME].slot; }
    g.latch = {};
    Player& me = w.pl[ME];
    if (playing() && (!me.alive || w.countdown > 0) && me.main != save.gun) { me.main = save.gun; me.ammo[0] = WEAPONS[save.gun].mag; }
    float y = me.p.y; bool ground = me.ground && me.rewinding < 0;
    w.step(g.in);
    float rise = me.p.y - y;
    if (ground && me.ground && me.rewinding < 0 && fabsf(rise) > 0.05f && fabsf(rise) < 0.7f) g.step_off -= rise; // smooths the camera on stairs
    for (size_t i = 0; i < w.events.size(); i++) react(w.events[i]);
    w.events.clear();
}
static void update(float real) {
    World& w = g.w;
    g.time += real; g.state_t += real;
    if (g.state != PAUSE) {
        g.acc = std::min(g.acc + real, 0.1f);
        while (g.acc >= TICK) { g.acc -= TICK; tick(); }
    }
    if (g.state == PLAY) {
        float sens = 0.0021f * save.sens * lerpf(1, 0.5f, g.zoom);
        if (me_alive() || w.countdown > 0) { g.yaw = wrap(g.yaw - mdx * sens); g.pitch = clampf(g.pitch - mdy * sens, -1.5f, 1.5f); }
        g.latch.fire |= hit[VK_LBUTTON]; g.latch.jump |= hit[VK_SPACE]; g.latch.slide |= hit[VK_SHIFT] || hit[VK_CONTROL] || hit['C'];
        g.latch.rewind |= hit['Q']; g.latch.reload |= hit['R']; g.latch.melee |= hit['E'] || hit['V'] || hit[VK_XBUTTON1];
        bool choosing = !me_alive() || w.countdown > 0;
        for (int k = 0; k < 4; k++) if (hit['1' + k]) { if (choosing) { save.gun = k; write_save(); audio::play(audio::CLICK); } else if (k < 2) g.slot = k; }
        if (wheel) g.slot = !g.slot;
        int c = int(ceilf(w.countdown));
        if (c < g.count && c > 0) audio::play(audio::TICK, 0.9f, 0.7f);
        g.count = c;
    }
    wheel = 0; mdx = mdy = 0;
    if (g.state == MENU && w.over && w.over_t > 1) { fresh_match(); w.countdown = 0; }
    float dt = g.state == PAUSE ? 0 : real;
    auto fade = [&](float& x, float rate) { x = toward(x, 0, dt * rate); };
    fade(g.hitmark, 6); fade(g.hurt, 1.4f); fade(g.shake, 1.6f); fade(g.kill_t, 1); fade(g.banner_t, 1); fade(g.land, 5);
    g.step_off *= 1 - ease(14, dt);
    const Player& me = w.pl[ME];
    float goal = me.alive ? me.clock : 0;
    g.dial = goal > g.dial + 0.5f ? lerpf(g.dial, goal, ease(11, dt)) : goal;
    g.sepia = lerpf(g.sepia, playing() && me.rewinding >= 0 ? 1.f : 0.f, ease(18, dt));
    g.zoom = toward(g.zoom, g.state == PLAY && me_alive() && keys[VK_RBUTTON] && me.reload <= 0 ? 1.f : 0.f, dt * 8);
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = w.pl[i];
        if (!p.alive || w.over) continue;
        g.key[i] += dt * (0.4f + p.clock * 0.55f);
        if (p.started && playing() && (g.tick_at[i] -= dt) <= 0) {
            g.tick_at[i] = p.clock > WARN ? 1.f : p.clock > 4 ? 0.5f : 0.25f;
            float rate = fmodf(p.clock, 2) < 1 ? 1.f : 0.86f;
            if (i == ME) audio::play(audio::TICK, p.clock > WARN ? 0.16f : 0.5f, rate);
            else sound(audio::TICK, p.p, p.clock > WARN ? 0.5f : 1.2f, rate * 1.15f);
        }
    }
    for (auto& b : g.bits) { b.t -= dt; b.v.y -= b.grav * dt; b.v = b.v * (1 - std::min(1.f, dt * 1.5f)); b.p += b.v * dt; }
    std::erase_if(g.bits, [](const Bit& b) { return b.t <= 0; });
    for (auto& c : g.chunks) {
        c.t -= dt; c.v.y -= GRAVITY * dt; c.p += c.v * dt; c.a += c.spin * dt;
        float f = floor_under(c.p.x, c.p.z, c.p.y + 0.3f) + c.size * 0.5f;
        if (c.p.y < f) { c.p.y = f; c.v = {c.v.x * 0.6f, fabsf(c.v.y) * 0.4f, c.v.z * 0.6f}; c.spin *= 0.6f; }
    }
    std::erase_if(g.chunks, [](const Chunk& c) { return c.t <= 0; });
    for (auto& b : g.beams) b.t -= dt;
    std::erase_if(g.beams, [](const Beam& b) { return b.t <= 0; });
    for (auto& q : g.ghosts) q.t -= dt;
    std::erase_if(g.ghosts, [](const Ghost& q) { return q.t <= 0; });
    for (auto& f : g.feed) f.t -= dt;
    std::erase_if(g.feed, [](const Feed& f) { return f.t <= 0; });

    audio::master = save.volume;
    audio::loop_goal[audio::ROOM] = 0.25f;
    audio::loop_goal[audio::MUSIC] = g.state == MENU ? 0.5f : g.state == OVER ? 0.35f : 0;
    audio::loop_goal[audio::RUSH] = g.state == PLAY && (w.final_wind || w.overtime) && !w.over ? 0.5f : 0;
    audio::loop_goal[audio::TRAIN] = playing() && fabsf(w.train_x) < 60 ? 0.9f / (1 + 0.06f * len(V3{w.train_x, 1, 16} - g.cam)) : 0;
}

// --- drawing ------------------------------------------------------------------------
struct FrameData { M4 vp, lvp; float v[12][4]; };
struct Model3 { Batch station, train, key, spring, cube, key_bit, guns[6]; FighterModel fighter[3]; };
static Model3 models;
static M4 view_proj, light_proj;
constexpr int SHADOW = 4096;
constexpr float SHADOW_HALF = 40;

static void set_camera(float dt) {
    World& w = g.w;
    const Player& me = w.pl[ME];
    V3 c; float yaw, pitch, roll = 0, want = 1.18f;
    if (playing()) {
        V3 p = where(ME);
        yaw = g.yaw; pitch = g.pitch + me.punch;
        if (me.alive) {
            g.eye = lerpf(g.eye, me.low ? 1.0f : 1.62f, ease(16, dt));
            c = p + V3{0, g.eye + g.step_off - 0.12f * g.land, 0};
            roll = me.slide > 0 ? 0.04f : 0;
            float sp = hypotf(me.v.x, me.v.z);
            want += clampf(sp - 8, 0, 5) * 0.018f;
            if (g.zoom > 0) want = lerpf(want, me.weapon() == LONGHAND ? 0.6f : 0.92f, g.zoom);
            if (me.rewinding >= 0) want += 0.25f;
        } else {
            M4 m = euler(pitch, yaw, 0);
            float back = clampf(me.dead_t * 6, 0, 4);
            V3 from = p + V3{0, 1.4f, 0}, dir = norm(V3{col(m, 2).x, 0.8f, col(m, 2).z});
            c = from + dir * std::max(0.f, std::min(back, wall_ray(from, dir, 4.2f) - 0.2f));
            pitch = lerpf(pitch, -0.35f, clampf(me.dead_t * 2, 0, 1));
        }
    } else {
        float a = sinf(g.time * 0.12f);
        c = {-14.4f + a, 6.5f, 17.6f};
        yaw = -0.38f + a * 0.09f; pitch = -0.13f; want = 1.08f;
    }
    g.fov = playing() ? lerpf(g.fov, want, ease(10, dt)) : want;
    g.tany = tanf(g.fov / 2); g.tanx = g.tany * W / H;
    float q = g.shake * g.shake * 0.12f;
    M4 m = euler(pitch + q * noise({g.time * 24, 0, 0}), yaw + q * noise({0, g.time * 24, 9}), roll);
    g.cam = c; g.cam_b = m;
    V3 r = col(m, 0), u = col(m, 1), z = col(m, 2);
    M4 view{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
    const float n = 0.05f, f = 300;
    M4 proj{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}};
    view_proj = proj * view;
    V3 lx = norm(cross(V3{0, 1, 0}, SUN)), ly = cross(SUN, lx);
    float s = 1 / SHADOW_HALF, k = 1 / 60.f;
    light_proj = M4{{lx.x * s, ly.x * s, -SUN.x * k, 0, lx.y * s, ly.y * s, -SUN.y * k, 0, lx.z * s, ly.z * s, -SUN.z * k, 0, 0, 0, 0, 1}};
}

struct Look { V3 paint, glow; float power = 0, flash = 0, ghost = 0, hands = 0; };
static void put(const Prog& p, const Batch& b, const M4& m, const Look& l) {
    if (!b.count) return;
    glUniformMatrix4fv(p.M, 1, 0, m.m);
    if (p.A >= 0) { glUniform4f(p.A, l.paint.x, l.paint.y, l.paint.z, 1); glUniform4f(p.B, l.glow.x, l.glow.y, l.glow.z, l.power); glUniform4f(p.C, l.flash, l.ghost, l.hands, 0); }
    glBindVertexArray(b.vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, b.verts, b.count);
}
template <class F> static void fighter(int i, V3 at, float yaw, Look l, F f) {
    const Player& p = g.w.pl[i];
    const FighterModel& m = models.fighter[p.style];
    float sp = std::min(1.2f, hypotf(p.v.x, p.v.z) / RUN), walk = p.stride * 2.6f, sw = p.ground ? sinf(walk) * 0.85f * sp : 0.5f;
    V3 fwd{-sinf(yaw), 0, -cosf(yaw)};
    float lean = -0.14f * dot(p.v, fwd) / RUN, bob = p.ground ? fabsf(sinf(walk)) * 0.05f * sp : 0;
    bool low = p.low;
    if (low) lean = 0.75f;
    M4 base = move(at + V3{0, low ? -0.35f : bob, 0}) * rotY(yaw) * rotX(lean * 0.6f);
    if (low) base = base * move({0, 0.1f, 0.1f});
    f(m.body, base, l);
    for (float s : {-1.f, 1.f}) f(m.leg, base * move({s * 0.13f, 0.74f, 0}) * rotX(low ? 0.75f + s * 0.15f : s * sw), l);
    float lift = PI / 2 + p.pitch - lean * 0.6f;
    float kick = 0.25f * expf(-p.shot_t * 12);
    float wind = p.melee > 0 ? sinf(p.melee / 0.25f * PI) * 1.2f : 0;
    M4 shoulder = base * move({0.31f, 1.3f, 0});
    f(m.arm, shoulder * rotX(lift + kick - wind), l);
    f(m.arm, base * move({-0.31f, 1.3f, 0}) * rotY(-0.5f) * rotX(lift * 0.92f + kick), l);
    f(models.guns[p.melee > 0 ? CRANK : p.weapon()], shoulder * rotX(p.pitch - lean * 0.6f + kick - wind) * move({0, 0.08f, -0.52f}), l);
    Look k = l;
    if (p.streak >= 3) { k.glow = {1, 0.45f, 0.1f}; k.power = p.streak >= 8 ? 1.2f : p.streak >= 5 ? 0.7f : 0.35f; }
    f(models.key, base * move({0, 1.15f, 0.34f}) * rotZ(g.key[i]), k);
}
template <class F> static void moving_things(bool include_me, F f) {
    World& w = g.w;
    for (int i = 0; i < PLAYERS; i++) if (w.pl[i].alive && (i != ME || include_me)) {
        Look l{COLOURS[i], COLOURS[i], 0.12f}; // a little glow, so nobody hides in the shade
        l.flash = std::max(0.f, 0.35f - w.pl[i].hurt_t * 4);
        if (w.pl[i].rewinding >= 0) { l.glow = COLOURS[i]; l.power = 0.6f; }
        fighter(i, where(i), w.pl[i].yaw, l, f);
    }
    if (fabsf(w.train_x) < 60) f(models.train, move({w.train_x, 0, 16}), Look{});
    for (auto& s : w.springs) f(models.spring, frame(col(euler(atan2f(s.v.y, hypotf(s.v.x, s.v.z)), atan2f(-s.v.x, -s.v.z), 0), 0), col(euler(atan2f(s.v.y, hypotf(s.v.x, s.v.z)), atan2f(-s.v.x, -s.v.z), 0), 1), norm(-s.v), s.p) * rotZ(s.t * 20), Look{{}, {1, 0.6f, 0.2f}, 0.4f});
    for (auto& c : g.chunks) {
        float k = std::min(1.f, c.t * 2);
        M4 m = move(c.p) * rotY(c.a * 0.7f) * rotX(c.a);
        c.key ? f(models.key, m * scale({k, k, k}), Look{}) : f(models.cube, m * scale(V3{1, 0.6f, 0.8f} * (c.size * k)), Look{c.c});
    }
    // The station clock shows how much of the match is left
    float a = -TAU * clampf(w.left / MATCH, 0, 1) * (MATCH / 3600.f) * 12, b = -TAU * fmodf(std::max(w.left, 0.f), 60) / 60;
    M4 face = move({0, 9.2f, -21.6f});
    f(models.cube, face * rotZ(a) * move({0, 1.0f, 0}) * scale({0.28f, 2.2f, 0.06f}), Look{paint::INK});
    f(models.cube, face * rotZ(b) * move({0, 1.4f, 0.06f}) * scale({0.12f, 3.2f, 0.06f}), Look{paint::RED});
}
static void full_screen(const Prog& p, GLuint fbo, int w, int h, GLuint tex, float x, float y, float z, float q) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glUseProgram(p.id);
    glUniform4f(p.A, x, y, z, q);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(vao_empty);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
struct FxVtx { V3 p; float r, g, b, a, u, v; };
static std::vector<FxVtx> fx;
static void fx_quad(V3 p, V3 x, V3 y, V3 c, float a, float u = 1) {
    const float q[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (auto& k : q) fx.push_back({p + x * k[0] + y * k[1], c.x, c.y, c.z, a, k[0] * u, k[1]});
}
static void streak(V3 a, V3 b, float w, V3 c, float alpha) {
    V3 d = b - a, s = cross(d, a - g.cam);
    if (dot(s, s) < 1e-9f) return;
    fx_quad((a + b) * 0.5f, d * 0.5f, norm(s) * w, c, alpha, 0.25f);
}
static void flush_fx() {
    if (fx.empty()) return;
    glUseProgram(p_fx.id);
    glBindVertexArray(vao_fx);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_fx);
    glBufferData(GL_ARRAY_BUFFER, fx.size() * sizeof(FxVtx), fx.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)fx.size());
    fx.clear();
}
template <class F> static void hands(F f) { // your own weapon, close to the camera
    const Player& p = g.w.pl[ME];
    int w = p.melee > 0 ? CRANK : p.weapon();
    Look l{COLOURS[ME]}; l.hands = 1;
    float kick = expf(-p.shot_t * 13) * (w == KNOCKER || w == MAINSPRING ? 2.f : w == LONGHAND ? 1.4f : 0.7f), z = w == LONGHAND ? g.zoom : g.zoom * 0.6f;
    float sp = p.ground && p.slide <= 0 ? std::min(1.f, hypotf(p.v.x, p.v.z) / RUN) : 0, st = p.stride * 2.6f;
    V3 off = mix(V3{0.17f, -0.155f, -0.4f}, V3{0, -0.079f, -0.34f}, z);
    off += V3{sinf(st) * 0.011f, -fabsf(cosf(st)) * 0.012f, 0} * (sp * (1 - z * 0.8f));
    off += V3{0, -0.3f * clampf(p.swap / 0.35f, 0, 1) - 0.04f * g.land, 0.05f * kick};
    float tip = 0.09f * kick, roll = p.slide > 0 ? 0.22f : 0;
    if (p.reload > 0) { float r = 1 - p.reload / WEAPONS[p.weapon()].reload, s = sinf(r * PI); off.y -= 0.09f * s; tip += 0.5f * s; roll += 0.4f * s; }
    if (p.melee > 0) { float r = 1 - p.melee / 0.25f; off = {0.28f - r * 0.5f, -0.05f - 0.15f * r, -0.45f}; tip = 0.9f - r * 1.9f; roll = 0.5f; }
    if (p.rewinding >= 0) { off.y -= 0.1f; roll = -0.5f; }
    M4 cam = g.cam_b; cam.m[12] = g.cam.x; cam.m[13] = g.cam.y; cam.m[14] = g.cam.z;
    M4 m = cam * move(off) * rotZ(roll) * rotX(tip) * scale({0.64f, 0.64f, 0.64f});
    f(models.guns[w], m, l);
    auto arm = [&](V3 hand, V3 e) { e = norm(e); V3 x = norm(cross(e, {0, 0, 1})); f(models.fighter[p.style].arm, m * frame(x, e, cross(x, e), hand + e * 0.54f), l); };
    arm({0.005f, -0.1f, 0.05f}, {0.3f, -0.45f, 0.85f});
    if (w != WINDER && w != CRANK) arm({-0.01f, -0.05f, w == LONGHAND ? -0.42f : -0.27f}, {-0.45f, -0.6f, 0.6f});
}
static void draw_scene() {
    size_targets();
    const Player& me = g.w.pl[ME];
    FrameData fd;
    fd.vp = view_proj; fd.lvp = light_proj;
    auto set = [&](int i, V3 a, float w) { fd.v[i][0] = a.x; fd.v[i][1] = a.y; fd.v[i][2] = a.z; fd.v[i][3] = w; };
    set(0, g.cam, g.time); set(1, col(g.cam_b, 0), g.tanx); set(2, col(g.cam_b, 1), g.tany); set(3, col(g.cam_b, 2) * -1.f, 0);
    set(4, hex(0x4A8CC4), 0); set(5, hex(0xF0D9B5), 0); set(6, hex(0xFFDDA8), 0); set(7, SUN, 0);
    set(8, hex(0xA9BBD0) * 0.75f, 0); set(9, hex(0xC9A57C) * 0.42f, 0); set(10, {1.f / SHADOW, SHADOW_HALF * 2 / SHADOW * 2.5f, 0}, 0.0035f); set(11, {}, 0);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fd, &fd, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);

    glActiveTexture(GL_TEXTURE0 + 3); glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo);
    glViewport(0, 0, SHADOW, SHADOW);
    glDepthMask(1); glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(p_depth.id);
    auto cast = [&](const Batch& b, const M4& m, const Look& l) { put(p_depth, b, m, l); };
    cast(models.station, M4{}, {});
    moving_things(true, cast);

    glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
    glViewport(0, 0, rw, rh);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(p_sky.id);
    glBindVertexArray(vao_empty);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0 + 3); glBindTexture(GL_TEXTURE_2D, shadow_tex);
    glUseProgram(p_solid.id);
    auto show = [&](const Batch& b, const M4& m, const Look& l) { put(p_solid, b, m, l); };
    show(models.station, M4{}, {});
    moving_things(!me_alive(), show);
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glDepthMask(0);
    for (auto& q : g.ghosts) if (q.who != ME || !me_alive()) { Look l{COLOURS[q.who], COLOURS[q.who] * 0.8f + V3{0.3f, 0.2f, 0.05f}}; l.ghost = clampf(q.t * 4, 0, 1); fighter(q.who, q.p, q.yaw, l, show); }
    glDisable(GL_CULL_FACE);

    V3 r = col(g.cam_b, 0), u = col(g.cam_b, 1);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& q : g.bits) if (q.grav < 0) { float f = q.t / q.life, s = q.size * (1.6f - f * 0.8f); fx_quad(q.p, r * s, u * s, q.c, 0.5f * f); }
    flush_fx();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (auto& q : g.bits) if (q.grav >= 0) { float f = q.t / q.life; fx_quad(q.p, r * (q.size * f), u * (q.size * f), q.c, f); }
    for (auto& q : g.beams) { float f = q.t / q.life; streak(q.a, q.b, q.w, q.c, f); }
    flush_fx();
    glDepthMask(1); glDisable(GL_BLEND);
    if (me_alive() && g.w.countdown <= 0) {
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_CULL_FACE);
        glUseProgram(p_solid.id);
        hands(show);
        glDisable(GL_CULL_FACE);
    }
    glDisable(GL_DEPTH_TEST);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fbo);
    glBlitFramebuffer(0, 0, rw, rh, 0, 0, rw, rh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    for (int i = 0; i < 6; i++) {
        Target& src = i ? bloom[i - 1] : hdr;
        full_screen(p_down, bloom[i].fbo, bloom[i].w, bloom[i].h, src.tex, 1.f / src.w, 1.f / src.h, i ? 0.f : 1.1f, 0);
    }
    float away = -dot(SUN, col(g.cam_b, 2)), sx = 0.5f, sy = 0.5f, power = 0;
    if (away > 0.05f) {
        sx = 0.5f + dot(SUN, r) / (away * g.tanx) * 0.5f; sy = 0.5f + dot(SUN, u) / (away * g.tany) * 0.5f;
        power = smooth(0.05f, 0.6f, away) * 0.12f;
    }
    full_screen(p_rays, rays.fbo, rays.w, rays.h, bloom[1].tex, sx, sy, power, 0);
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE);
    for (int i = 4; i >= 0; i--) full_screen(p_up, bloom[i].fbo, bloom[i].w, bloom[i].h, bloom[i + 1].tex, 1.f / bloom[i + 1].w, 1.f / bloom[i + 1].h, 0.9f, 0);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0 + 1); glBindTexture(GL_TEXTURE_2D, bloom[0].tex);
    glActiveTexture(GL_TEXTURE0 + 2); glBindTexture(GL_TEXTURE_2D, rays.tex);
    float low = me_alive() && me.clock < 4 ? 0.5f + 0.2f * sinf(g.time * 12) : 0;
    float hurt = me_alive() ? g.hurt * 0.8f + clampf((35 - me.hp) / 35, 0, 1) * 0.25f : 0;
    full_screen(p_final, testing ? shot.fbo : 0, W, H, hdr.tex, 0.02f + g.sepia * 1.1f, hurt, g.sepia, low);
}

// --- screens ----------------------------------------------------------------------------
static const Col CREAM{0.953f, 0.906f, 0.812f}, INK{0.11f, 0.102f, 0.093f}, RED{0.87f, 0.27f, 0.18f}, BLUE{0.19f, 0.39f, 0.58f}, BRASSY{0.80f, 0.63f, 0.30f}, DIM{0.76f, 0.71f, 0.62f};
static Col fade(Col c, float a) { c.a *= a; return c; }
static bool hover(float x, float y, float w, float h) {
    float px = mx / W * VW, py = my / H * VH;
    return !captured && px >= x && py >= y && px < x + w && py < y + h;
}
static void ui_line(float ax, float ay, float bx, float by, float w, Col c) {
    float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy) + 1e-4f, nx = -dy / l * w / 2, ny = dx / l * w / 2;
    ui_tri(ax + nx, ay + ny, bx + nx, by + ny, bx - nx, by - ny, c); ui_tri(ax + nx, ay + ny, bx - nx, by - ny, ax - nx, ay - ny, c);
}
// A slice of a ring, clockwise from the top, with a soft outer edge.
static void ui_slice(float x, float y, float r0, float r1, float a0, float a1, Col c) {
    int n = std::max(2, int((a1 - a0) / 0.06f));
    auto v = [&](float a, float r, float alpha) { ui.push_back({x + sinf(a) * r, y - cosf(a) * r, -1, 0, c.r, c.g, c.b, c.a * alpha}); };
    auto strip = [&](float ra, float rb, float aa, float ab) {
        for (int i = 0; i < n; i++) {
            float p = lerpf(a0, a1, float(i) / n), q = lerpf(a0, a1, float(i + 1) / n);
            v(p, ra, aa); v(p, rb, ab); v(q, rb, ab); v(p, ra, aa); v(q, rb, ab); v(q, ra, aa);
        }
    };
    strip(r0, r1, 1, 1);
    strip(r1, r1 + 1.2f, 1, 0);
}
// Split-flap letters, like an old departure board.
struct Cell { char c = ' '; float t = 0; };
static std::map<std::string, std::vector<Cell>> flap_cells;
static float flap_dt, flap_noise;
static void flaps(const std::string& id, float x, float y, float cw, float ch, std::string s, int n, Col ink = CREAM) {
    static const std::string wheel_ = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:%-'+";
    auto& cells = flap_cells[id];
    cells.resize(n);
    s.resize(n, ' ');
    for (int i = 0; i < n; i++) {
        char want = (char)toupper(s[i]);
        Cell& c = cells[i];
        size_t goal = wheel_.find(want), at = wheel_.find(c.c), m = wheel_.size();
        if (goal == std::string::npos) goal = 0;
        if (at == std::string::npos) at = 0;
        bool turning = at != goal;
        if (turning) {
            size_t far_ = (goal + m - at) % m;
            if (far_ > 9) at = (goal + m - 9) % m;
            c.t += flap_dt;
            while (c.t > 0.03f && at != goal) { c.t -= 0.03f; at = (at + 1) % m; }
            c.c = wheel_[at];
            if (flap_noise <= 0) { audio::play(audio::FLAP, 0.35f, rng.in(0.85f, 1.2f)); flap_noise = 0.045f; }
        }
        float px = x + i * cw;
        ui_grad(px + 0.75f, y, cw - 1.5f, ch / 2, {0.16f, 0.15f, 0.135f}, {0.13f, 0.12f, 0.11f}, false);
        ui_grad(px + 0.75f, y + ch / 2, cw - 1.5f, ch / 2, {0.10f, 0.093f, 0.085f}, {0.125f, 0.117f, 0.105f}, false);
        if (c.c != ' ') text(ch > 50 ? BIG : SMALL, px + cw / 2, y + ch / 2 - ch * 0.46f, ch * 0.76f, std::string(1, c.c), turning ? fade(ink, 0.6f) : ink, 1, false);
        ui_rect(px + 0.75f, y + ch / 2 - 0.6f, cw - 1.5f, 1.2f, {0.04f, 0.035f, 0.03f, 0.9f});
    }
}
struct Row { std::string left, right, note; };
constexpr int COLS = 27;
constexpr float CW = 20, CH = 38, PITCH = 45;
static std::string board_note;
static float board_w() { return COLS * CW; }
static std::string two_ends(const std::string& a, const std::string& b) { return a + std::string(std::max(1, COLS - (int)a.size() - (int)b.size()), ' ') + b; }
static int board(const std::string& id, float x, float y, const std::vector<Row>& rows, bool live = true) { // returns the row you clicked
    int pick = -1;
    for (int i = 0; i < (int)rows.size(); i++) {
        float ry = y + i * PITCH;
        bool on = live && hover(x - 14, ry - 3, board_w() + 28, PITCH);
        if (on) { ui_rect(x - 14, ry, 5, CH, RED); board_note = rows[i].note; }
        flaps(id + char('a' + i), x, ry, CW, CH, two_ends(rows[i].left, rows[i].right), COLS, on ? Col{1, 0.86f, 0.5f} : CREAM);
        if (on && mouse_hit) { pick = i; mouse_hit = false; audio::play(audio::CLICK, 0.8f); }
    }
    return pick;
}
static void panel(float x, float y, float w, float h) {
    ui_rect(x - 3, y - 3, w + 6, h + 6, fade(BRASSY, 0.9f));
    ui_rect(x, y, w, h, {0.075f, 0.068f, 0.06f, 0.96f});
}
static void next_gun() { save.gun = (save.gun + 1) % 4; write_save(); }
static bool settings_board(float x, float y) { // true when you press Back
    int k = board("set", x, y, {
        {"Screen", save.full ? "Fullscreen" : "Window", "Fullscreen starts when you press Play."},
        {"Graphics", save.high ? "High" : "Fast", "Fast looks softer and runs quicker."},
        {"Volume", std::to_string(int(save.volume * 100 + 0.5f)) + "%", "Ticking tells you who is close. Keep it audible."},
        {"Mouse speed", std::to_string(int(save.sens * 100 + 0.5f)) + "%", "How fast you turn."},
        {"Back", "", ""}});
    if (k == 0) { save.full = !save.full; if (g.state != MENU) set_fullscreen(save.full); }
    if (k == 1) save.high = !save.high;
    if (k == 2) save.volume = save.volume > 0.95f ? 0.f : std::min(1.f, save.volume + 0.1f);
    if (k == 3) save.sens = save.sens > 2.55f ? 0.3f : save.sens + 0.1f;
    if (k >= 0) write_save();
    return k == 4;
}
static std::vector<int> standings() {
    std::vector<int> o;
    for (int i = 0; i < PLAYERS; i++) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g.w.winner == a || (g.w.winner != b && g.w.pl[a].kills > g.w.pl[b].kills); });
    return o;
}
static void score_lines(const std::string& id, float x, float y) {
    auto o = standings();
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[o[i]];
        flaps(id + char('a' + i), x, y + i * 35.f, CW, 31, two_ends(std::to_string(i + 1) + " " + p.name, std::to_string(p.kills)), COLS, o[i] == ME ? Col{1, 0.86f, 0.5f} : CREAM);
    }
}
static const char* HELP[2] = {"W A S D run    Space jump    Shift slide    Mouse shoot    Right mouse aim", "Q rewind    E crank    R reload    1 and 2 swap    Tab scores    Esc pause"};
static void draw_menus() {
    float h = VH;
    board_note.clear();
    if (g.state == MENU) {
        const float x = 64, pw = board_w() + 44;
        ui_grad(0, 0, VW * 0.75f, h, {0.05f, 0.04f, 0.03f, 0.72f}, {0.05f, 0.04f, 0.03f, 0}, true);
        panel(x - 22, 46, pw, 604);
        flaps("title", x, 68, 60, 86, "REWINDERS", 9, {1, 0.86f, 0.5f});
        text(SMALL, x, 168, 21, "Your clock is your life. Kill to refill it. Spend it to rewind.", CREAM, 0, false);
        if (g.settings) { if (settings_board(x, 216) || hit[VK_ESCAPE]) g.settings = false; }
        else {
            int k = board("main", x, 216, {
                {"Play", "Rush", "Eight players. Five minutes, or first to 25 kills."},
                {"Weapon", WEAPONS[save.gun].name, WEAPONS[save.gun].feel},
                {"Fighter", STYLES[save.style], "Looks only. Everyone is the same size to hit."},
                {"Bots", LEVELS[save.bots], "How well the other seven play."},
                {"Settings", "", "Screen, graphics, sound and mouse."},
                {"Quit", "", ""}});
            if (k == 0 || hit[VK_RETURN]) { set_fullscreen(save.full); begin(); return; }
            if (k == 1) next_gun();
            if (k == 2) { save.style = (save.style + 1) % 3; write_save(); }
            if (k == 3) { save.bots = (save.bots + 1) % 3; write_save(); }
            if (k == 4) g.settings = true;
            if (k == 5) running = false;
        }
        if (!board_note.empty()) text(SMALL, x, 508, 19, board_note, BRASSY, 0, false);
        else if (save.games) text(SMALL, x, 508, 19, std::to_string(save.wins) + (save.wins == 1 ? " win in " : " wins in ") + std::to_string(save.games) + (save.games == 1 ? " match.  Best: " : " matches.  Best: ") + std::to_string(save.best) + " kills.", DIM, 0, false);
        for (int i = 0; i < 2; i++) text(SMALL, x, 566 + i * 28.f, 16, HELP[i], DIM, 0, false);
    }
    float cx = VW / 2, bx = cx - board_w() / 2;
    if (g.state == PAUSE) {
        ui_rect(0, 0, VW, h, {0.04f, 0.035f, 0.03f, 0.6f});
        panel(bx - 22, 120, board_w() + 44, 420);
        flaps("pause", bx, 140, 45, 64, g.settings ? "SETTINGS" : "PAUSED", 12, {1, 0.86f, 0.5f});
        if (g.settings) { if (settings_board(bx, 226)) g.settings = false; }
        else {
            int k = board("pz", bx, 226, {{"Resume", "", ""}, {"Weapon", WEAPONS[save.gun].name, "You get it the next time you wind up."}, {"Settings", "", ""}, {"Leave match", "", ""}});
            if (k == 0 || hit[VK_RETURN]) { g.state = PLAY; capture(true); }
            if (k == 1) next_gun();
            if (k == 2) g.settings = true;
            if (k == 3) return to_menu();
        }
        if (!board_note.empty()) text(SMALL, cx, 468, 19, board_note, BRASSY, 1, false);
        for (int i = 0; i < 2; i++) text(SMALL, cx, 566 + i * 28.f, 17, HELP[i], CREAM, 1);
    }
    if (g.state == OVER) {
        const Player& me = g.w.pl[ME];
        ui_rect(0, 0, VW, h, {0.04f, 0.035f, 0.03f, smooth(0, 1, g.state_t) * 0.6f});
        if (g.state_t < 0.7f) return;
        panel(bx - 22, 40, board_w() + 44, 640);
        auto o = standings();
        flaps("over", bx, 58, 45, 64, g.w.winner == ME ? "YOU WIN" : (g.w.winner >= 0 ? g.w.pl[g.w.winner].name + " WINS" : "DRAW"), 12, {1, 0.86f, 0.5f});
        score_lines("res", bx, 140);
        char b[160];
        snprintf(b, sizeof b, "%d deaths, %d by the clock.   Rewind kills: %d.   Best run: %d.", me.deaths, me.timeouts, me.rewind_kills, me.best_streak);
        text(SMALL, cx, 438, 18, b, CREAM, 1, false);
        if (me.kills) { snprintf(b, sizeof b, "You had %.1f seconds left on average when you killed.", me.left_sum / me.kills); text(SMALL, cx, 466, 18, b, BRASSY, 1, false); }
        int k = board("ov", bx, 520, {{"Play again", "", ""}, {"Weapon", WEAPONS[save.gun].name, ""}, {"Station", "", ""}}, g.state_t > 1.2f);
        if (k == 0 || (hit[VK_RETURN] && g.state_t > 1.2f)) return begin();
        if (k == 1) next_gun();
        if (k == 2) return to_menu();
    }
}
static void draw_dial(float x, float y, float R) {
    const Player& p = g.w.pl[ME];
    float turn_ = TAU / LIFE, t = clampf(g.dial, 0, LIFE);
    bool low = t < WARN, ready = p.clock > REWIND_COST + 1 && p.rewind_cd <= 0;
    ui_slice(x, y, 0, R + 9, 0, TAU, {0.05f, 0.045f, 0.04f, 0.55f});
    ui_slice(x, y, R, R + 6, 0, TAU, BRASSY);
    ui_slice(x, y, 0, R, 0, TAU, CREAM);
    ui_slice(x, y, 24, R - 4, 0, t * turn_, low ? RED : BLUE);
    if (ready) ui_slice(x, y, R - 13, R - 4, std::max(0.f, t - REWIND_COST) * turn_, t * turn_, BRASSY);
    for (int i = 0; i < 20; i++) { float a = i * turn_, r = i % 5 ? R - 7 : R - 12; ui_line(x + sinf(a) * r, y - cosf(a) * r, x + sinf(a) * (R - 1), y - cosf(a) * (R - 1), i % 5 ? 1.5f : 3, INK); }
    float a = t * turn_;
    ui_line(x, y, x + sinf(a) * (R - 6), y - cosf(a) * (R - 6), 4, INK);
    ui_slice(x, y, 0, 24, 0, TAU, INK);
    text(SMALL, x, y - 18, 29, std::to_string(int(ceilf(p.alive ? p.clock : 0))), low ? Col{1, 0.55f, 0.42f} : CREAM, 1, false);
}
static void draw_hud() {
    World& w = g.w;
    const Player& p = w.pl[ME];
    float cx = VW / 2, cy = VH / 2;
    // Time and score, top centre
    int lead = 0;
    for (int i = 0; i < PLAYERS; i++) if (i != ME) lead = std::max(lead, w.pl[i].kills);
    int s = int(ceilf(std::max(0.f, w.left)));
    char b[64]; snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60);
    text(SMALL, cx, 18, 26, b, w.final_wind ? Col{1, 0.6f, 0.45f} : CREAM, 1);
    text(SMALL, cx - 56, 20, 23, "You " + std::to_string(p.kills), p.kills >= lead ? Col{1, 0.86f, 0.5f} : CREAM, 2);
    text(SMALL, cx + 56, 20, 23, "Best " + std::to_string(lead), CREAM);
    // Kills, top right
    for (size_t i = 0; i < g.feed.size(); i++) {
        auto& f = g.feed[i];
        std::string line = f.by.empty() ? f.who + ": " + f.how : f.by + "  >  " + f.who;
        float a = clampf(f.t * 2, 0, 1), y = 22 + i * 28.f;
        if (!f.by.empty()) text(SMALL, VW - 28, y, 17, f.how, fade(DIM, a), 2);
        text(SMALL, VW - (f.by.empty() ? 28.f : 138.f), y, 18, line, fade(f.mine ? Col{1, 0.86f, 0.5f} : CREAM, a), 2);
    }
    if (g.banner_t > 0) text(BIG, cx, 118, 40, g.banner, fade(CREAM, clampf(g.banner_t * 2, 0, 1)), 1);
    if (w.countdown > 0) {
        text(BIG, cx, cy - 130, 120, std::to_string(int(ceilf(w.countdown))), CREAM, 1);
        text(SMALL, cx, cy + 10, 23, std::string("Weapon: ") + WEAPONS[save.gun].name, {1, 0.86f, 0.5f}, 1);
        text(SMALL, cx, cy + 44, 19, "1 Ratchet    2 Longhand    3 Knocker    4 Mainspring", CREAM, 1);
        return;
    }
    if (!p.alive) {
        bool clock = p.hurt_by < 0 && p.clock <= 0;
        text(BIG, cx, cy - 120, 56, "Stopped", CREAM, 1);
        if (clock || p.clock <= 0) text(SMALL, cx, cy - 48, 22, "Your clock ran out.", {1, 0.6f, 0.45f}, 1);
        else if (p.hurt_by >= 0) text(SMALL, cx, cy - 48, 22, w.pl[p.hurt_by].name + " got you.", CREAM, 1);
        if (p.out) text(SMALL, cx, cy - 14, 20, "Watching the tie-break.", CREAM, 1);
        else { snprintf(b, sizeof b, "Winding up in %.1f", std::max(0.f, 2 - p.dead_t)); text(SMALL, cx, cy - 14, 20, b, CREAM, 1); text(SMALL, cx, cy + 26, 19, "1 Ratchet    2 Longhand    3 Knocker    4 Mainspring", CREAM, 1); text(SMALL, cx, cy + 54, 19, std::string("Next: ") + WEAPONS[save.gun].name, {1, 0.86f, 0.5f}, 1); }
        return;
    }
    // Crosshair
    if (p.rewinding < 0) {
        int wp = p.weapon();
        float gap = wp == KNOCKER ? 22.f : wp == RATCHET ? 11.f : 7.f, l = 9;
        gap = lerpf(gap, gap * 0.6f, g.zoom) + std::max(0.f, 0.15f - p.shot_t) * 50;
        for (int k = 0; k < 4; k++) { float a = k * PI / 2, c = cosf(a), n = sinf(a); ui_line(cx + c * (gap - 1), cy + n * (gap - 1), cx + c * (gap + l + 1), cy + n * (gap + l + 1), 4, {0.05f, 0.04f, 0.03f, 0.65f}); ui_line(cx + c * gap, cy + n * gap, cx + c * (gap + l), cy + n * (gap + l), 2, CREAM); }
        ui_rect(cx - 1.5f, cy - 1.5f, 3, 3, CREAM);
        if (g.hitmark > 0) for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, c = cosf(a), n = sinf(a); ui_line(cx + c * 13, cy + n * 13, cx + c * 25, cy + n * 25, 3, fade({1, 0.75f, 0.35f}, g.hitmark)); }
    }
    if (p.clock < WARN) { // points at the nearest enemy
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < PLAYERS; i++) if (i != ME && w.pl[i].alive) { float d = len(w.pl[i].p - p.p); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { V3 d = w.pl[best].p - p.p; float a = -wrap(atan2f(-d.x, -d.z) - g.yaw); ui_slice(cx, cy, 58, 64, a - 0.28f, a + 0.28f, fade(RED, 0.9f)); }
    }
    if (g.kill_t > 0) {
        float a = clampf(g.kill_t * 3, 0, 1);
        text(SMALL, cx, cy + 52, 22, g.kill_a, fade(CREAM, a), 1);
        text(SMALL, cx, cy + 80, 18, g.kill_b, fade({1, 0.86f, 0.5f}, a), 1);
    }
    draw_dial(cx, VH - 96, 62);
    text(SMALL, cx, VH - 26, 15, p.rewind_cd > 0 ? "Rewind cooling" : p.clock > REWIND_COST + 1 ? "Q  rewind for 5" : "Too late to rewind", p.rewind_cd <= 0 && p.clock > REWIND_COST + 1 ? CREAM : DIM, 1);
    // Health, left. Ammo, right.
    text(BIG, 44, VH - 108, 56, std::to_string(int(ceilf(p.hp))), p.hp < 35 ? Col{1, 0.55f, 0.42f} : CREAM);
    ui_rect(46, VH - 40, 160, 7, {0.05f, 0.045f, 0.04f, 0.6f});
    ui_rect(46, VH - 40, 160 * clampf(p.hp / 100, 0, 1), 7, p.hp < 35 ? RED : CREAM);
    int ammo = p.ammo[p.slot], mag = WEAPONS[p.weapon()].mag;
    text(BIG, VW - 44, VH - 108, 56, p.reload > 0 ? "..." : std::to_string(ammo), ammo <= mag / 4 ? Col{1, 0.55f, 0.42f} : CREAM, 2);
    text(SMALL, VW - 44, VH - 44, 18, WEAPONS[p.weapon()].name, CREAM, 2);
    if (keys[VK_TAB]) { panel(cx - board_w() / 2 - 20, 150, board_w() + 40, 300); score_lines("tab", cx - board_w() / 2, 164); }
}
static void draw_ui(float dt) {
    VW = VH * W / H;
    ui.clear();
    flap_dt = dt; flap_noise -= dt;
    if (g.state == PLAY) draw_hud();
    draw_menus();
    glBindFramebuffer(GL_FRAMEBUFFER, testing ? shot.fbo : 0);
    glViewport(0, 0, W, H);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(p_ui.id);
    glUniform4f(p_ui.A, VW, VH, 0, 0);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, font_tex);
    glBindVertexArray(vao_ui);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_ui);
    glBufferData(GL_ARRAY_BUFFER, ui.size() * sizeof(UiVtx), ui.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)ui.size());
    glDisable(GL_BLEND);
}

static void setup_graphics() {
    p_sky = make_prog(SKY_VS, SKY_FS); p_solid = make_prog(SOLID_VS, SOLID_FS); p_depth = make_prog(DEPTH_VS, DEPTH_FS); p_fx = make_prog(FX_VS, FX_FS);
    p_down = make_prog(POST_VS, DOWN_FS); p_up = make_prog(POST_VS, UP_FS); p_rays = make_prog(POST_VS, RAYS_FS); p_final = make_prog(POST_VS, FINAL_FS); p_ui = make_prog(UI_VS, UI_FS);
    glGenBuffers(1, &ubo);
    glGenVertexArrays(1, &vao_empty);
    auto stream = [](GLuint& vao, GLuint& vbo, int stride, std::initializer_list<int> sizes) {
        glGenVertexArrays(1, &vao); glBindVertexArray(vao);
        glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        int i = 0, off = 0;
        for (int n : sizes) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, GL_FLOAT, 0, stride, (void*)(size_t)off); i++; off += n * 4; }
    };
    stream(vao_fx, vbo_fx, sizeof(FxVtx), {3, 4, 2});
    stream(vao_ui, vbo_ui, sizeof(UiVtx), {2, 2, 4});
    make_fonts();
    Mesh station = make_station(), train = make_train(), key = make_key(), spring = make_spring(), cube;
    slab(cube, V3{}, {0.5f, 0.5f, 0.5f}, PAINT, ENAMEL);
    models.station = make_batch(station); models.train = make_batch(train); models.key = make_batch(key); models.spring = make_batch(spring); models.cube = make_batch(cube);
    for (int i = 0; i < 6; i++) { Mesh m = make_gun(i); models.guns[i] = make_batch(m); }
    for (int i = 0; i < 3; i++) models.fighter[i] = make_fighter(i);
    glBindVertexArray(0);
    glGenTextures(1, &shadow_tex); glBindTexture(GL_TEXTURE_2D, shadow_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW, SHADOW, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR);
    for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_COMPARE_MODE_, GL_COMPARE_REF_);
    glGenFramebuffers(1, &shadow_fbo); glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadow_tex, 0);
    glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

#include "selftest.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    int argc; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc > 2 && !wcscmp(argv[1], L"--test")) {
        testing = true;
        char d[MAX_PATH]; WideCharToMultiByte(CP_ACP, 0, argv[2], -1, d, MAX_PATH, nullptr, nullptr);
        test_dir = d;
        rng = Rng(5);
    }
    load_save();
    build_arena();
    open_window();
    if (testing) { W = 1600; H = 900; }
    setup_graphics();
    if (testing) return self_test();
    // Tapping Shift to slide must not pop up the Sticky Keys question
    STICKYKEYS sticky{sizeof sticky}, quiet;
    SystemParametersInfo(SPI_GETSTICKYKEYS, sizeof sticky, &sticky, 0);
    quiet = sticky;
    if (!(quiet.dwFlags & SKF_STICKYKEYSON)) { quiet.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY); SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof quiet, &quiet, 0); }
    audio::start();
    to_menu();
    double last = now();
    while (running) {
        MSG m;
        while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); }
        if (IsIconic(wnd)) { Sleep(30); last = now(); lost_focus = false; continue; }
        if ((hit[VK_ESCAPE] || lost_focus) && g.state == PLAY) { g.state = PAUSE; g.settings = false; capture(false); }
        else if (hit[VK_ESCAPE] && g.state == PAUSE) { if (g.settings) g.settings = false; else { g.state = PLAY; capture(true); } }
        lost_focus = false;
        double t = now();
        float dt = clampf(float(t - last), 0.0002f, 0.05f);
        last = t;
        update(dt);
        set_camera(dt);
        draw_scene();
        draw_ui(dt);
        memset(hit, 0, sizeof hit);
        mouse_hit = false;
        SwapBuffers(dc);
    }
    capture(false);
    SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof sticky, &sticky, 0);
    audio::stop();
    ExitProcess(0);
}
