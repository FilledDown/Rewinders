// What speed looks like. Three ideas, used everywhere: twin ribbons drawn by the loops of a fighter's wind-up key,
// shards of their colour left hanging in the air, and clock faces stamped on the world when something big happens.
#pragma once

static void fx_tri(V3 a, V3 b, V3 c, V3 k, float alpha);
static void streak(V3 a, V3 b, float w, V3 c, float alpha);

constexpr int TRAIL = 30; // ticks of ribbon, half a second
struct Ring { V3 p, x, y, c; float to, t, life; };
struct Shard { V3 p, v, x, y, c; float t, life, size; };
struct Trail { V3 a[TRAIL], b[TRAIL]; float heat[TRAIL] = {}, spin = 0, shed = 0; int n = 0; };
static std::vector<Ring> rings;
static std::vector<Shard> shards;
static Trail trails[PLAYERS];

static V3 bright_of(V3 c) { float m = std::max(c.x, std::max(c.y, c.z)); return mix(c * (1 / std::max(m, 0.05f)), {1, 1, 1}, 0.2f); }
static const char* TRAILS[TRAIL_COUNT] = {"Your colour", "Gold", "Frost", "Rainbow", "None", "Ember", "Toxic", "Void", "Static", "Clockwork"};
static V3 trail_colour(int t, V3 own, float seed = 0) { // the light a fighter's trail and fists leave
    const float k = g.time + seed;
    switch (t) {
    case 1: return {1, 0.72f, 0.2f};
    case 2: return {0.7f, 0.95f, 1};
    case 3: { float h = fmodf(k * 0.5f, 1) * 6; auto c = [&](float o) { return clampf(fabsf(fmodf(h + o, 6.f) - 3) - 1, 0, 1); }; return mix({c(0), c(4), c(2)}, {1, 1, 1}, 0.15f); }
    case 5: return V3{1, 0.34f + 0.16f * sinf(k * 17), 0.08f} * (0.85f + 0.25f * sinf(k * 29)); // flickers like a fire
    case 6: return V3{0.55f, 1, 0.15f} * (0.8f + 0.25f * sinf(k * 6));
    case 7: return V3{0.5f, 0.18f, 1} * (0.7f + 0.3f * sinf(k * 2));
    case 8: return fmodf(k * 23.7f, 1) < 0.5f ? V3{1, 1, 1} : V3{0.45f, 0.85f, 1}; // crackles
    case 9: return V3{1, 0.78f, 0.36f} * (0.65f + 0.6f * expf(-fmodf(k, 1) * 6)); // brightens on every tick of a second
    }
    return bright_of(own);
}
static V3 bright(int i) { return trail_colour(g.w.pl[i].trail, tint(i), i * 0.13f); }
static float heat_of(const Player& p) { return p.trail == TRAIL_NONE ? 0.f : p.k.dash_t < 0.3f ? 1.f : smooth(10, 15, len(p.v)); }
static void ring(V3 p, V3 n, float to, V3 c, float life = 0.4f) {
    n = norm(n);
    V3 x = norm(cross(n, fabsf(n.y) > 0.8f ? V3{1, 0, 0} : V3{0, 1, 0}));
    if (rings.size() < 24) rings.push_back({p, x, cross(n, x), c, to, life, life});
}
static void shard(V3 p, V3 v, V3 c, float size, float life) {
    if (shards.size() > 220) return;
    V3 x = norm({rng.in(-1, 1), rng.in(-1, 1), rng.in(-1, 1)}), y = norm(cross(x, {rng.in(-1, 1), rng.in(-1, 1), 0.3f}));
    shards.push_back({p, v, x, y, c, life, life, size});
}
struct Burst { int k; V3 at, own; float t; };
constexpr float BURST = 0.9f;
static std::vector<Burst> bursts; // finishers playing out
static void clear_effects() { rings.clear(); shards.clear(); bursts.clear(); for (auto& t : trails) t.n = 0; }

static void effects_tick() { // once per tick of the rules
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        Trail& t = trails[i];
        if (!p.alive) { t.n = 0; continue; }
        t.spin += TICK * 13;
        V3 right{cosf(p.yaw), 0, -sinf(p.yaw)}, back{sinf(p.yaw), 0, cosf(p.yaw)};
        V3 at = p.p + V3{0, p.low ? 0.7f : 1.15f, 0} + back * 0.4f, off = right * (cosf(t.spin) * 0.24f) + V3{0, sinf(t.spin) * 0.24f, 0};
        float h = heat_of(p);
        for (int k = std::min(t.n, TRAIL - 1); k > 0; k--) { t.a[k] = t.a[k - 1]; t.b[k] = t.b[k - 1]; t.heat[k] = t.heat[k - 1]; }
        t.a[0] = at + off; t.b[0] = at - off; t.heat[0] = h;
        t.n = std::min(t.n + 1, TRAIL);
        bool me = i == ME && me_alive();
        t.shed += h * TICK * 16 * save.fx * (me ? 0.3f : 1);
        while (t.shed > 1) { t.shed -= 1; shard(at + V3{rng.in(-0.3f, 0.3f), rng.in(-0.5f, 0.4f), rng.in(-0.3f, 0.3f)}, p.v * 0.12f, bright(i), rng.in(0.07f, 0.16f), rng.in(0.35f, 0.7f)); }
        float f = save.fx;
        if (p.slide > 0 && p.ground && rng.f() < 0.8f * f) g.bits.push_back({p.p + V3{rng.in(-0.2f, 0.2f), 0.05f, rng.in(-0.2f, 0.2f)}, p.v * -0.15f + V3{rng.in(-1, 1), rng.in(0.5f, 2.2f), rng.in(-1, 1)}, {2.2f, 1.3f, 0.4f}, 0.3f, 0.3f, 0.03f, 12});
        if (dot(p.k.wall, p.k.wall) > 0 && rng.f() < 0.7f * f) g.bits.push_back({p.p - p.k.wall * 0.4f + V3{0, 0.1f, 0}, p.k.wall * rng.in(0.5f, 2) + V3{0, rng.in(-0.5f, 1.5f), 0} - p.v * 0.1f, {2.0f, 1.4f, 0.6f}, 0.3f, 0.3f, 0.028f, 10});
    }
}
// --- auras: drip you can spot from across the map. Particles come from here; the shapes are drawn in effects_draw.h.
static void aura_emit(V3 base, float tall, int kind, V3 own, float dt, float& acc) {
    static const float RATE[AURA_COUNT] = {0, 45, 22, 5, 4, 0, 10, 14, 30, 8};
    acc += dt * RATE[std::clamp(kind, 0, AURA_COUNT - 1)] * std::max(0.3f, save.fx);
    for (; acc >= 1 && g.bits.size() < 900; acc -= 1) {
        const float a = rng.f() * TAU, r = rng.in(0.15f, 0.45f);
        const V3 ring_{cosf(a) * r, 0, sinf(a) * r};
        switch (kind) {
        case 1: { const float y = rng.f() < 0.5f ? rng.in(0, 0.3f) : rng.in(tall * 0.7f, tall * 0.85f); g.bits.push_back({base + ring_ + V3{0, y, 0}, {rng.in(-0.3f, 0.3f), rng.in(1.8f, 3.2f), rng.in(-0.3f, 0.3f)}, mix(V3{2.6f, 0.9f, 0.15f}, V3{2.8f, 2.0f, 0.5f}, rng.f()), 0.5f, 0.5f, rng.in(0.05f, 0.09f), 0}); break; } // fire off the feet and shoulders
        case 2: g.bits.push_back({base + ring_ * 1.6f + V3{0, tall + 0.4f, 0}, {rng.in(-0.2f, 0.2f), -0.7f, rng.in(-0.2f, 0.2f)}, {0.9f, 1.15f, 1.6f}, 1.4f, 1.4f, 0.035f, 0.4f}); break; // snow from just above
        case 3: case 4: g.bits.push_back({base + ring_ + V3{0, tall + rng.in(0.1f, 0.5f), 0}, {0, 0.4f, 0}, {2.4f, 1.8f, 0.6f}, 0.6f, 0.6f, 0.03f, 0}); break; // gold motes
        case 6: g.bits.push_back({base + ring_ * 2 + V3{0, rng.in(0.2f, tall), 0}, {rng.in(-2, 2), rng.in(-2, 2), rng.in(-2, 2)}, {1.3f, 1.8f, 3.2f}, 0.18f, 0.18f, 0.03f, 0}); break; // sparks
        case 7: g.bits.push_back({base + ring_ + V3{0, rng.in(0, 0.4f), 0}, {rng.in(-0.2f, 0.2f), rng.in(0.4f, 0.9f), rng.in(-0.2f, 0.2f)}, {0.06f, 0.06f, 0.08f}, 1.3f, 1.3f, rng.in(0.18f, 0.3f), -0.3f}); break; // smoke rolling off you
        case 8: { const V3 d = norm(V3{rng.in(-1, 1), rng.in(-0.6f, 1), rng.in(-1, 1)}); g.bits.push_back({base + V3{0, tall * 0.55f, 0} + d * rng.in(0.4f, 0.75f), {}, rng.f() < 0.5f ? V3{2.5f, 2.5f, 2.6f} : V3{2.6f, 2.0f, 0.8f}, 0.35f, 0.35f, 0.04f, 0}); break; } // stardust
        case 9: g.bits.push_back({base + ring_ + V3{0, rng.in(0.3f, tall), 0}, {0, 0.3f, 0}, {1.4f, 0.5f, 2.6f}, 0.8f, 0.8f, 0.04f, 0}); break;
        }
    }
}
static float aura_acc[PLAYERS + 1];
static void auras_update(float dt) { for (int i = 0; i < PLAYERS; i++) { const Player& p = g.w.pl[i]; if (p.alive && p.aura && !p.cloaked() && !(i == ME && me_alive())) aura_emit(where(i), p.tall(), p.aura, tint(i), dt, aura_acc[i]); } }
static void effects_update(float dt) {
    auras_update(dt);
    for (auto& b : bursts) b.t += dt;
    std::erase_if(bursts, [](const Burst& b) { return b.t > BURST; });
    for (auto& r : rings) r.t -= dt;
    std::erase_if(rings, [](const Ring& r) { return r.t <= 0; });
    for (auto& s : shards) { s.t -= dt; s.p += s.v * dt; s.x = norm(s.x + s.y * (dt * 1.5f)); }
    std::erase_if(shards, [](const Shard& s) { return s.t <= 0; });
}
