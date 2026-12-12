// Glove skins: what your weapons look like. Sold in the Armory, six at a time, new stock every 24 hours.
// The rarer the skin, the more it does: commons are a colour, rares pulse, epics glow and shed, legendaries and mythics are alive.
#pragma once

enum { FX_NONE, FX_PULSE, FX_EMBER, FX_FROST, FX_FLAME, FX_BOLT, FX_GOLD, FX_PRISM, FX_VOID };
struct Skin { const char* name; int tier; V3 base, metal, glow; int fx; };
static const Skin SKINS[SKIN_COUNT] = {
    {"Factory", COMMON, {}, {}, {}, FX_NONE}, // your own colour, as it came
    {"Graphite", COMMON, hex(0x3A3D44), hex(0x24262B), hex(0x9AA3AE), FX_NONE}, {"Sandstone", COMMON, hex(0xC9A97A), hex(0x8C7354), hex(0xFFE0A8), FX_NONE},
    {"Olive Drab", COMMON, hex(0x5C6B3A), hex(0x3E4628), hex(0xC8E07A), FX_NONE}, {"Brick", COMMON, hex(0x9C3B2A), hex(0x5A2A22), hex(0xFF8A6A), FX_NONE},
    {"Navy", COMMON, hex(0x1F3A6B), hex(0x22283A), hex(0x7AA8FF), FX_NONE}, {"Bone", COMMON, hex(0xE6DFCF), hex(0xB8B0A0), hex(0xFFFFFF), FX_NONE},
    {"Rust", COMMON, hex(0x8A4A24), hex(0x5E3A26), hex(0xFFA060), FX_NONE},
    {"Cobalt Pulse", RARE, hex(0x1F5BFF), hex(0x2A3550), hex(0x5AA8FF), FX_PULSE}, {"Toxic", RARE, hex(0x7BE01F), hex(0x2C3A1A), hex(0xB8FF3A), FX_PULSE},
    {"Sunset", RARE, hex(0xFF6A3A), hex(0x6A2A5A), hex(0xFFC060), FX_PULSE}, {"Glacier", RARE, hex(0x9FE6FF), hex(0x5A7A90), hex(0xDFFBFF), FX_FROST},
    {"Cherry", RARE, hex(0xE0244A), hex(0x3A1A22), hex(0xFF6A8A), FX_PULSE}, {"Mint Chrome", RARE, hex(0x5FE0B8), hex(0xC8D8D4), hex(0xA8FFE0), FX_PULSE},
    {"Neon Grid", EPIC, hex(0x0E1A24), hex(0x18E0FF), hex(0x18E0FF), FX_PULSE}, {"Molten", EPIC, hex(0x1A1412), hex(0xFF6A1A), hex(0xFF8A2A), FX_EMBER},
    {"Arctic", EPIC, hex(0xF2FAFF), hex(0x7FB8E0), hex(0xBFE8FF), FX_FROST}, {"Hazard", EPIC, hex(0xFFC21A), hex(0x18181A), hex(0xFFE04A), FX_PULSE},
    {"Royal", EPIC, hex(0x5A2A9A), hex(0xE0B040), hex(0xC890FF), FX_GOLD},
    {"Inferno", LEGENDARY, hex(0x2A0E08), hex(0xFF4A12), hex(0xFFB02A), FX_FLAME}, {"Thunder", LEGENDARY, hex(0x141C3A), hex(0x8AB8FF), hex(0x9AD0FF), FX_BOLT},
    {"Midas", LEGENDARY, hex(0xE8B23A), hex(0xFFD86A), hex(0xFFE9A0), FX_GOLD},
    {"Prism", MYTHIC, hex(0xFFFFFF), hex(0xFFFFFF), hex(0xFFFFFF), FX_PRISM}, {"Void Heart", MYTHIC, hex(0x0A0610), hex(0x8A3AFF), hex(0xB06AFF), FX_VOID},
};
static const int SKIN_PRICE[TIERS] = {300, 800, 1800, 4000, 9000};
static V3 rainbow(float h) { h = fmodf(fmodf(h, 1) + 1, 1) * 6; auto c = [&](float o) { return clampf(fabsf(fmodf(h + o, 6.f) - 3) - 1, 0, 1); }; return {c(0), c(4), c(2)}; }

// The look the gloves are drawn with, on top of the body's
static Look gear_look(int k, Look l, float seed) {
    if (k <= 0 || k >= SKIN_COUNT) return l;
    const Skin& s = SKINS[k];
    const float t = g.time + seed;
    l.paint = s.base; l.glow = s.glow; l.metal = s.metal; l.skin = 0.85f;
    l.power = std::max(l.power, s.tier >= EPIC ? 0.8f : s.tier >= RARE ? 0.45f : 0.15f);
    switch (s.fx) {
    case FX_PULSE: l.power += 0.6f + 0.6f * sinf(t * 4); break;
    case FX_EMBER: l.power = 1 + 0.35f * sinf(t * 9); break;
    case FX_FROST: l.power = 0.8f + 0.2f * sinf(t * 2); break;
    case FX_FLAME: l.glow = mix(hex(0xFF5A12), hex(0xFFD040), 0.5f + 0.5f * sinf(t * 23)); l.power = 1.6f + 0.5f * sinf(t * 17); break;
    case FX_BOLT: l.power = fmodf(t * 6, 1) < 0.25f ? 2.6f : 0.9f; break;
    case FX_GOLD: l.power = 1 + 0.4f * sinf(t * 2.4f); break;
    case FX_PRISM: l.paint = rainbow(t * 0.35f) * 0.9f + V3{0.1f, 0.1f, 0.1f}; l.metal = rainbow(t * 0.35f + 0.5f); l.glow = rainbow(t * 0.35f + 0.25f); l.power = 1.6f; break;
    case FX_VOID: l.power = 1.4f + 0.6f * sinf(t * 3); break;
    }
    return l;
}

// What the fists shed. Every fighter's fists, and yours in first person.
static float skin_acc[PLAYERS][2];
static void fist_fx(V3 p, int fx, float dt, float& acc, float scale, float seed) {
    static const float RATE[9] = {0, 0, 16, 14, 70, 12, 20, 40, 30};
    acc += dt * RATE[fx] * scale * std::max(0.3f, save.fx);
    for (; acc >= 1 && g.bits.size() < 900; acc -= 1) {
        const V3 j{rng.in(-0.06f, 0.06f), rng.in(-0.06f, 0.06f), rng.in(-0.06f, 0.06f)};
        switch (fx) {
        case FX_EMBER: g.bits.push_back({p + j, {rng.in(-0.3f, 0.3f), rng.in(0.6f, 1.4f), rng.in(-0.3f, 0.3f)}, {2.6f, 0.9f, 0.2f}, 0.6f, 0.6f, 0.025f, 0}); break;
        case FX_FROST: g.bits.push_back({p + j * 2, {rng.in(-0.2f, 0.2f), rng.in(-0.6f, -0.2f), rng.in(-0.2f, 0.2f)}, {1.1f, 1.4f, 1.8f}, 0.7f, 0.7f, 0.03f, 0.5f}); break;
        case FX_FLAME: g.bits.push_back({p + j, {rng.in(-0.4f, 0.4f), rng.in(1.6f, 2.8f), rng.in(-0.4f, 0.4f)}, mix(V3{2.8f, 0.8f, 0.12f}, V3{3.0f, 2.2f, 0.6f}, rng.f()), 0.32f, 0.32f, rng.in(0.04f, 0.07f), 0}); break;
        case FX_BOLT: { V3 a = p, d = V3{rng.in(-1, 1), rng.in(-1, 1), rng.in(-1, 1)} * 0.12f; for (int k = 0; k < 3; k++) { V3 b = a + d + V3{rng.in(-0.05f, 0.05f), rng.in(-0.05f, 0.05f), rng.in(-0.05f, 0.05f)}; g.beams.push_back({a, b, {1.6f, 2.1f, 3.4f}, 0.012f, 0.07f, 0.07f}); a = b; } break; }
        case FX_GOLD: g.bits.push_back({p + j * 3, {0, rng.in(0.1f, 0.4f), 0}, rng.f() < 0.5f ? V3{3, 2.4f, 1} : V3{3, 3, 2.6f}, 0.45f, 0.45f, 0.025f, 0}); break;
        case FX_PRISM: g.bits.push_back({p + j * 2, {rng.in(-0.5f, 0.5f), rng.in(0.2f, 0.9f), rng.in(-0.5f, 0.5f)}, rainbow(g.time * 0.35f + seed + rng.f() * 0.3f) * 2.6f, 0.5f, 0.5f, 0.03f, 0}); break;
        case FX_VOID: { const float a = rng.f() * TAU; g.bits.push_back({p + V3{cosf(a), rng.in(-0.6f, 0.6f), sinf(a)} * 0.2f, V3{-cosf(a), 0, -sinf(a)} * 0.6f, {1.2f, 0.4f, 2.6f}, 0.35f, 0.35f, 0.03f, 0}); break; }
        }
    }
}
static void skins_update(float dt) {
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        if (!p.alive || p.cloaked() || p.skin <= 0 || p.skin >= SKIN_COUNT) continue;
        const int fx = SKINS[p.skin].fx;
        if (fx < FX_EMBER) continue;
        const bool fp = i == ME && me_alive();
        for (int n = 0; n < 2; n++) fist_fx(fp ? apply(eyes(), hand_state.fist[n]) : figures[i].fist[n], fx, dt, skin_acc[i][n], fp ? 0.35f : 1.f, i * 0.37f); // in your own view, gentler, so you can still see
    }
}

// The Armory: six skins for today. Two commons, two rares, an epic, and a legendary (one day in four, a mythic instead).
static void armory_today(int out[6]) {
    Rng r(uint32_t(today()) * 7919u + 17);
    std::vector<int> by[TIERS];
    for (int k = 1; k < SKIN_COUNT; k++) by[SKINS[k].tier].push_back(k);
    auto take = [&](int tier) { auto& v = by[tier]; const int i = r.below((int)v.size()); const int k = v[i]; v.erase(v.begin() + i); return k; };
    out[0] = take(COMMON); out[1] = take(COMMON); out[2] = take(RARE); out[3] = take(RARE); out[4] = take(EPIC); out[5] = r.f() < 0.25f ? take(MYTHIC) : take(LEGENDARY);
}
static int seconds_to_restock() { return 86400 - int(time(nullptr) % 86400); }
