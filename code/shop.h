// The shop: a real room you walk into. Every fighter stands on a plinth, and someone minds the till.
#pragma once
#include "models.h"

static const V3 SHOP_AT{0, 100, 0}; // far above the maps, where nobody can see it
static const V3 TILL{7.4f, 0, -2.35f}, FITTING{5.7f, 0.12f, 0.3f}; // where the keeper stands, and where you try things on
static struct Shop { int shelf = 0, pick[7] = {-1, -1, -1, -1, -1, -1, -1}, greeting = 0; float since = 0, talk = 0, cheer = 9, cam_x = 4.6f, cam_z = 5.4f; std::string says; Figure fig[FIGHTER_COUNT + 2]; bool was = false; } shop;
static bool in_shop() { return g.state == MENU && g.page == "Shop"; }
static V3 plinth(int i) { return {-8.f + i * 1.45f, 0.36f, -1.9f}; }
constexpr int KEEPER = FIGHTER_COUNT, YOU = FIGHTER_COUNT + 1; // shop.fig: the plinths, then the keeper, then you
static void say(const std::string& s) { shop.says = s; shop.talk = 0; }
static const Sky SHOP_SKY = {norm({0.35f, 0.8f, 0.62f}), hex(0xFFD9B0) * 0.75f, hex(0x14101C), hex(0x1C1622), hex(0x6A5A78) * 0.75f, hex(0x4A3428) * 0.7f, 0.004f, V3{1.0f, 0.62f, 0.32f} * 1.7f};
static const Sky& sky_now() { return in_shop() ? SHOP_SKY : arena.sky; }

static Mesh make_shop() {
    using namespace paint;
    Mesh m;
    const V3 wall = hex(0x3A2E44), floor_ = hex(0x3B3A44), wood = hex(0x6B4A36), dark = hex(0x1A171F);
    auto sheet = [&](V3 o, V3 u, V3 v, V3 k, int mat) { // a big flat surface in small pieces, so light can pool on it
        m.mat = float(mat);
        int nu = int(len(u) / 0.45f), nv = int(len(v) / 0.45f);
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { V3 a = o + u * (float(i) / nu) + v * (float(j) / nv), x = u * (1.f / nu), y = v * (1.f / nv); quad(m, a, a + x, a + x + y, a + y, k); }
    };
    sheet({-9, 0, 5}, {18, 0, 0}, {0, 0, -9}, floor_, TILE);
    sheet({-9, 0, -4}, {18, 0, 0}, {0, 4.6f, 0}, wall, STONE);
    sheet({-9, 0, 5}, {0, 0, -9}, {0, 4.6f, 0}, wall * 0.8f, STONE); sheet({9, 0, -4}, {0, 0, 9}, {0, 4.6f, 0}, wall * 0.8f, STONE);
    slab(m, {0, 0.14f, -3.95f}, {9, 0.14f, 0.06f}, dark, ENAMEL); slab(m, {0, 4.55f, -3.9f}, {9, 0.16f, 0.16f}, dark, IRON);
    for (float x : {-6.f, -2.f, 2.f, 6.f}) slab(m, {x, 4.75f, 0}, {0.14f, 0.16f, 5}, dark, IRON);
    std::vector<V3> lights;
    for (int i = 0; i < FIGHTER_COUNT; i++) { // plinths, each under its own lamp
        V3 p = plinth(i);
        slab(m, {p.x, 0.16f, p.z}, {0.56f, 0.16f, 0.56f}, dark, ENAMEL); slab(m, {p.x, 0.34f, p.z}, {0.5f, 0.02f, 0.5f}, hex(0x8A8794), STONE); slab(m, {p.x, 0.30f, p.z}, {0.575f, 0.018f, 0.575f}, VOLT * 0.8f, GLOW);
        slab(m, {p.x, 4.15f, p.z + 0.5f}, {0.012f, 0.45f, 0.012f}, INK, IRON); m.add(of(lathe({{0.05f, 0.26f}, {0.28f, 0}, {0.26f, -0.02f}, {0, 0.02f}}, 8, false, plain(dark)), IRON), move({p.x, 3.5f, p.z + 0.5f})); slab(m, {p.x, 3.5f, p.z + 0.5f}, {0.13f, 0.05f, 0.13f}, hex(0xFFC88A), GLOW);
        lights.push_back({p.x, 3.3f, p.z + 0.5f});
        slab(m, {p.x, 2.0f, -3.96f}, {0.62f, 1.55f, 0.03f}, hex(0x2A2232), ENAMEL); // a panel behind each one
    }
    // The counter, its till, and the paint on the shelves behind
    slab(m, {7.4f, 0.52f, -1.3f}, {1.55f, 0.52f, 0.36f}, wood, WOOD); slab(m, {7.4f, 1.08f, -1.3f}, {1.65f, 0.05f, 0.46f}, hex(0x8C6446), WOOD); slab(m, {7.4f, 0.96f, -0.93f}, {1.55f, 0.02f, 0.02f}, paint::HOT, GLOW);
    slab(m, {8.2f, 1.25f, -1.3f}, {0.24f, 0.13f, 0.2f}, hex(0x9C2420), ENAMEL); slab(m, move({8.2f, 1.43f, -1.36f}) * rotX(-0.5f), {0.22f, 0.10f, 0.03f}, INK, ENAMEL); slab(m, move({8.2f, 1.44f, -1.325f}) * rotX(-0.5f), {0.17f, 0.05f, 0.01f}, VOLT * 0.5f, GLOW);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4 - i / 2; k++) m.add(of(tube(0.075f, 0.075f, 0.022f, 10, true, plain(hex(0xE0A81E))), BRASS), move({6.7f + (i % 2) * 0.2f, 1.145f + k * 0.024f, -1.25f + (i / 2) * 0.18f})); // coins
    for (int row_ = 0; row_ < 3; row_++) {
        float y = 1.35f + row_ * 0.75f;
        slab(m, {7.4f, y, -3.75f}, {1.45f, 0.04f, 0.24f}, wood, WOOD);
        for (int i = 0; i < 4; i++) { V3 c = PAINTS[row_ * 4 + i]; float x = 6.35f + i * 0.7f; slab(m, {x, y + 0.2f, -3.72f}, {0.16f, 0.16f, 0.16f}, hex(0x9A9AA2), IRON); slab(m, {x, y + 0.2f, -3.555f}, {0.13f, 0.09f, 0.01f}, c, GLOW); slab(m, {x, y + 0.38f, -3.72f}, {0.17f, 0.025f, 0.17f}, c, ENAMEL); }
    }
    slab(m, {7.4f, 3.95f, -1.3f}, {0.012f, 0.6f, 0.012f}, INK, IRON); slab(m, {7.4f, 3.3f, -1.3f}, {0.5f, 0.04f, 0.07f}, hex(0xFFC88A), GLOW); lights.push_back({7.4f, 3.0f, -1.1f});
    // Where you try things on
    slab(m, {FITTING.x, 0.05f, FITTING.z}, {0.8f, 0.06f, 0.8f}, dark, ENAMEL); slab(m, {FITTING.x, 0.075f, FITTING.z}, {0.83f, 0.015f, 0.83f}, paint::HOT, GLOW); lights.push_back({FITTING.x - 0.6f, 3, FITTING.z + 1.2f});
    // The sign, in neon
    static const char* SIGN[5] = {"111 101 111 111", "100 101 101 101", "111 111 101 111", "001 101 101 100", "111 101 111 100"};
    for (int y = 0; y < 5; y++) for (int x = 0; SIGN[y][x]; x++) if (SIGN[y][x] == '1') slab(m, {-1.3f + x * 0.17f, 4.2f - y * 0.17f - 0.1f, -3.86f}, {0.072f, 0.072f, 0.04f}, paint::HOT, GLOW);
    for (float s : {-1.f, 1.f}) { m.add(of(ring(0.36f, 0.035f, VOLT, 12, 4), GLOW), move({s * 2.2f, 3.8f, -3.86f})); slab(m, move({s * 2.2f, 3.8f, -3.86f}) * rotZ(0.7f) * move({0, 0.12f, 0}), {0.025f, 0.14f, 0.02f}, VOLT, GLOW); }
    lights.push_back({0, 3.6f, -2.6f});
    // A rug, so it feels lived in
    slab(m, {0, 0.012f, 1.6f}, {4.6f, 0.012f, 1.5f}, hex(0x4A1F38), WOOD); slab(m, {0, 0.014f, 1.6f}, {4.3f, 0.012f, 1.25f}, hex(0x2C1A30), WOOD);
    for (auto& v : m.v) { float l = 0.05f; for (auto& q : lights) { V3 d = q - v.p; float r = len(d); l += std::max(0.15f, dot(d, v.n) / r) * 1.5f / (1 + r * r * 0.5f); } v.lamp = std::min(l, 1.6f); }
    return m;
}
static void animate_shop(float dt) {
    Shop& s = shop;
    const bool here = in_shop();
    if (here && !s.was) {
        static const char* HELLO[4] = {"Back again? Good. Spend something.", "Everything here is looks. Winning is on you.", "Take your time. Yours is running out anyway.", "Coins on the counter, please."};
        say(HELLO[s.greeting++ % 4]); audio::play(audio::DING, 0.8f, 0.8f); s.cam_x = 3; s.cam_z = 7.5f; s.shelf = 0;
        s.pick[0] = save.style; s.pick[1] = save.paint; s.pick[2] = save.trail; s.pick[3] = save.finisher; s.pick[4] = save.victory; s.pick[5] = save.aura; s.pick[6] = save.skin;
    }
    s.was = here;
    if (!here) return;
    s.since += dt; s.talk += dt; s.cheer += dt;
    for (int i = 0; i < FIGHTER_COUNT + 2; i++) {
        Figure& f = s.fig[i];
        f.idle += dt;
        const bool keeper = i == KEEPER, chosen = i == s.pick[0] && s.shelf == 0;
        const Clip* want = keeper ? &clip(s.cheer < 1.3f ? "hook0" : "winner") : chosen && fmodf(s.since, 3) < 0.9f ? &clip(fmodf(s.since, 3) < 0.45f ? "jabL0" : "jabR0") : i == YOU && s.shelf == 4 ? &clip("win" + std::to_string(std::max(0, s.pick[4]))) : i == YOU && s.cheer < 1.2f ? &clip("win" + std::to_string(save.victory)) : &clip("idle");
        if (want != f.base) { f.base = want; f.over_t = 0; f.body.start(sample(*want, 0), 0.2f); }
        f.over_t += dt;
        Rig pose = sample(*want, want->loop ? f.idle + i * 0.37f : f.over_t);
        f.body.go(pose, dt); f.rig = pose;
        for (int n = 0; n < 3; n++) f.rig.q[TAIL_A + n] = about({1, 0, 0}, -0.06f - 0.03f * sinf(g.time * 1.3f - n + i));
    }
    // The camera strolls over to whatever you are looking at
    float x = s.shelf ? 4.7f : std::max(-6.8f, plinth(std::max(0, s.pick[0])).x - 1.05f); // never into the wall
    s.cam_x = lerpf(s.cam_x, x, ease(3.2f, dt)); s.cam_z = lerpf(s.cam_z, s.shelf ? 4.6f : 3.6f, ease(3.2f, dt));
}
template <class F> static void draw_shop(F f) {
    f(models.shop, move(SHOP_AT), Look{});
    for (int i = 0; i < FIGHTER_COUNT; i++) {
        Look l{PAINTS[save.paint], bright_of(PAINTS[save.paint]), i == shop.pick[0] && !shop.shelf ? 0.7f : 0.2f};
        draw_figure(i, move(SHOP_AT + plinth(i)) * rotY(PI + 0.25f * sinf(g.time * 0.4f + i)), shop.fig[i], -1, l, false, f);
    }
    Look k{hex(0xE0A81E), hex(0xFFC860), 0.4f};
    draw_figure(4, move(SHOP_AT + TILL) * rotY(PI + 0.25f), shop.fig[KEEPER], -1, k, false, f);
    V3 c = PAINTS[std::max(0, shop.pick[1])];
    draw_figure(save.style, move(SHOP_AT + FITTING) * rotY(PI + 0.2f + (shop.shelf ? 0.5f * sinf(g.time * 0.6f) : 0)), shop.fig[YOU], save.glove, Look{c, bright_of(c), 0.5f}, false, f, shop.shelf == 6 && shop.pick[6] >= 0 ? shop.pick[6] : save.skin);
}
static void streak(V3 a, V3 b, float w, V3 c, float alpha);
static void aura_draw(V3 base, float yaw, float tall, int kind, V3 own, float seed, bool card = false);
static void shop_effects() { // the trail or aura you are looking at, on you
    if (shop.shelf == 5) { static float acc = 0; const int k = std::max(0, shop.pick[5]); aura_emit(SHOP_AT + FITTING, TALL, k, PAINTS[save.paint], g.frame_dt, acc); aura_draw(SHOP_AT + FITTING, PI + 0.2f, TALL, k, PAINTS[save.paint], 0); return; }
    if (shop.shelf != 2 || shop.pick[2] == TRAIL_NONE) return;
    V3 c = trail_colour(shop.pick[2], PAINTS[save.paint]) * 1.6f;
    for (int s = 0; s < 2; s++) for (int k = 0; k < 40; k++) {
        auto at = [&](int n) { float u = n / 40.f, a = g.time * 2.4f - u * 7 + s * PI; return SHOP_AT + FITTING + V3{cosf(a) * 0.7f, 0.25f + u * 1.7f, sinf(a) * 0.7f}; };
        float u = k / 40.f; streak(at(k), at(k + 1), 0.05f * sinf(u * PI) + 0.004f, c, 0.8f * sinf(u * PI));
    }
}
