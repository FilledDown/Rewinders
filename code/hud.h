// The HUD. One rule: look at the game. The clock is always there. Everything else shows up when it matters, then leaves.
#pragma once

static const Col ACCENT{1, 0.76f, 0.33f}, DANGER{1, 0.36f, 0.29f};
static void soft(int f, float x, float y, float px, const std::string& s, Col c, int align = 0) { // clean type with a faint shadow
    ink(f, x + 1, y + 2, px, s, {0, 0, 0, 0.7f * c.a}, align); ink(f, x - 1, y, px, s, {0, 0, 0, 0.35f * c.a}, align);
    ink(f, x, y, px, s, c, align);
}
// Fades something in while `on`, and lets it linger before it goes.
static float linger(const std::string& id, bool on, float secs) {
    float& t = warm["t:" + id];
    t = on ? secs : std::max(0.f, t - ui_dt);
    return warmth("l:" + id, t > 0, 12);
}
static const char* place_name(int n) { static const char* T[8] = {"1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th"}; return T[std::clamp(n, 1, 8) - 1]; }
static std::string clock_text(float secs) { char b[16]; int s = int(ceilf(std::max(0.f, secs))); snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); return b; }

static void draw_dial(float x, float y, float R) {
    const Player& p = g.w.pl[ME];
    float turn_ = TAU / LIFE, t = clampf(g.dial, 0, LIFE);
    bool low = t < WARN, ready = p.clock > REWIND_COST + 1 && p.rewind_cd <= 0;
    size_t from = ui.size();
    disc(x + 3, y + 5, R + 8, {0, 0, 0, 0.3f});
    for (float s : {-1.f, 1.f}) { disc(x + s * R * 0.62f, y - R * 0.95f, 15, LINE); disc(x + s * R * 0.62f, y - R * 0.95f, 12, YELLOW); } // alarm bells
    disc(x, y, R + 8, LINE); disc(x, y, R + 5, RED); disc(x, y, R + 1.5f, LINE); disc(x, y, R - 1, PAPER);
    ui_slice(x, y, 0, R - 3, 0, t * turn_, low ? RED : BLUE);
    if (ready) ui_slice(x, y, R - 14, R - 3, std::max(0.f, t - REWIND_COST) * turn_, t * turn_, YELLOW);
    for (int i = 0; i < 20; i++) { float a = i * turn_, r = i % 5 ? R - 8 : R - 12; ui_line(x + sinf(a) * r, y - cosf(a) * r, x + sinf(a) * (R - 2), y - cosf(a) * (R - 2), i % 5 ? 1.5f : 3.5f, LINE); }
    ui_line(x, y, x + sinf(t * turn_) * (R - 8), y - cosf(t * turn_) * (R - 8), 5, LINE);
    disc(x, y, 25, LINE);
    ink(BIG, x, y - 23, 32, std::to_string(int(ceilf(p.alive ? p.clock : 0))), low ? Col{1, 0.62f, 0.55f} : PAPER, 1);
    float ring_ = low ? sinf(g.time * (t < 4 ? 60.f : 30.f)) * (t < 4 ? 0.07f : 0.03f) : 0;
    ui_xform(from, x, y, 1 + g.kill_pop * 0.2f, ring_ + g.kill_pop * 0.25f * sinf(g.time * 40));
}
static void draw_scores() {
    const World& w = g.w;
    auto o = standings();
    const float W_ = 440, x = VW / 2 - W_ / 2, y = 150;
    ui_rect(x, y, W_, 8 * 42 + 62, {0.05f, 0.05f, 0.055f, 0.82f});
    soft(SMALL, x + 26, y + 18, 19, w.rule().name, WHITE); soft(SMALL, x + W_ - 26, y + 18, 19, clock_text(w.left), WHITE, 2);
    for (int k = 0; k < PLAYERS; k++) {
        const Player& p = w.pl[o[k]];
        float yy = y + 54 + k * 42.f, a = p.alive ? 1 : 0.45f;
        ui_rect(x + 26, yy, W_ - 52, 1, {1, 1, 1, 0.12f});
        Col c = o[k] == ME ? ACCENT : WHITE;
        soft(SMALL, x + 26, yy + 11, 17, std::to_string(k + 1), {1, 1, 1, 0.45f});
        ui_rect(x + 54, yy + 14, 4, 16, fade(swatch(o[k]), a));
        soft(SMALL, x + 70, yy + 9, 19, p.name, fade(c, a));
        soft(SMALL, x + W_ - 100, yy + 11, 16, std::to_string(p.deaths), {1, 1, 1, 0.4f}, 2);
        soft(SMALL, x + W_ - 26, yy + 9, 19, std::to_string(p.kills), fade(c, a), 2);
    }
}
static void draw_glove_choice(float y) {
    float x = VW / 2 - 270;
    for (int i = 0; i < 4; i++) { bool on = save.glove == i; soft(SMALL, x + 90 + i * 120.f, y, 18, std::to_string(i + 1) + "  " + GLOVE_NAMES[i], on ? ACCENT : Col{1, 1, 1, 0.85f}, 1); if (on) ui_rect(x + 50 + i * 120.f, y + 26, 80, 2, ACCENT); }
}
static void draw_hud() {
    World& w = g.w;
    const Player& p = w.pl[ME];
    const float cx = VW / 2, cy = VH / 2, sp = hypotf(p.v.x, p.v.z);
    // Wind, when you are really moving
    float wind = p.alive ? std::max(clampf((sp - 12) / 5, 0, 1) * 0.28f, g.rush * 0.4f) * save.fx : 0;
    if (wind > 0.01f) {
        uint32_t seed = uint32_t(g.time * 24);
        for (int i = 0; i < 20; i++) { float t = hash3(i, seed, 1) / 4294967296.f * TAU, r = 340 + 150 * (hash3(i, seed, 2) / 4294967296.f), l = 60 + 130 * (hash3(i, seed, 3) / 4294967296.f); ui_line(cx + cosf(t) * r * 1.5f, cy + sinf(t) * r, cx + cosf(t) * (r + l) * 1.5f, cy + sinf(t) * (r + l), 1.6f, {1, 1, 1, wind}); }
    }
    // A kill: the clock face bursts outward as your time comes back
    if (g.kill_pop > 0) {
        float f = 1 - g.kill_pop, R = 30 + 260 * (1 - powf(1 - f, 3));
        for (int k = 0; k < 12; k++) { float a = TAU * k / 12, n = k % 3 ? 10.f : 22.f; ui_line(cx + sinf(a) * R, cy - cosf(a) * R, cx + sinf(a) * (R + n), cy - cosf(a) * (R + n), k % 3 ? 2.f : 4.f, fade(ACCENT, g.kill_pop * 0.9f)); }
    }
    ui_grad(0, 0, VW, 90, {0, 0, 0, 0.3f}, {0, 0, 0, 0}, false); ui_grad(0, VH - 170, VW, 170, {0, 0, 0, 0}, {0, 0, 0, 0.4f}, false); // so white text reads on white tiles
    // Match, small and out of the way
    int place = 1;
    for (int i = 0; i < PLAYERS; i++) place += w.pl[i].kills > p.kills;
    soft(SMALL, cx, 18, 21, w.overtime ? "Last one running wins" : clock_text(w.left), w.final_wind ? DANGER : Col{1, 1, 1, 0.9f}, 1);
    if (w.countdown <= 0) soft(SMALL, cx, 44, 15, w.rule().teams ? "Blue " + std::to_string(w.team_kills(0)) + "   Red " + std::to_string(w.team_kills(1)) : w.rule().lives ? std::to_string(p.lives) + (p.lives == 1 ? " life left" : " lives left") : std::string(place_name(place)) + "   " + std::to_string(p.kills) + " of " + std::to_string(w.rule().goal), {1, 1, 1, 0.9f}, 1);

    if (keys[VK_TAB]) draw_scores();
    if (g.pop.t > 0) {
        g.pop.age += ui_dt;
        size_t from = ui.size();
        soft(BIG, cx, 128, 44, g.pop.big, g.pop.c, 1);
        if (!g.pop.after.empty()) soft(SMALL, cx, 182, 18, g.pop.after, {1, 1, 1, 0.8f}, 1);
        ui_xform(from, cx, 150, 1 + 0.12f * expf(-g.pop.age * 12), 0, clampf(g.pop.t * 4, 0, 1));
    }
    if (w.countdown > 0) {
        float f = w.countdown - floorf(w.countdown);
        size_t from = ui.size();
        soft(BIG, cx, cy - 80, 120, std::to_string(int(ceilf(w.countdown))), WHITE, 1);
        ui_xform(from, cx, cy, 1 + 0.25f * smooth(0.8f, 1, f), 0, clampf(f * 5, 0, 1));
        draw_glove_choice(VH - 90);
        return;
    }
    if (!p.alive) {
        if (p.out) soft(SMALL, cx, VH - 150, 18, w.rule().lives ? "Out of lives. Watching." : "Watching the tie-break", WHITE, 1);
        else { ui_rect(cx - 60, VH - 124, 120, 3, {1, 1, 1, 0.2f}); ui_rect(cx - 60, VH - 124, 120 * clampf(p.dead_t / 2, 0, 1), 3, WHITE); draw_glove_choice(VH - 90); }
        return;
    }
    // Crosshair
    if (p.rewinding < 0) {
        bool can = w.in_reach(ME, GLOVES[p.glove].reach, GLOVES[p.glove].arc) >= 0;
        disc(cx, cy, 3.6f, {0, 0, 0, 0.5f}); disc(cx, cy, 2.2f, can ? ACCENT : WHITE);
        if (p.act == CHARGING && p.charge > 0.12f) ui_slice(cx, cy, 17, 19.5f, 0, TAU * p.charge, p.charge >= 1 ? ACCENT : WHITE);
        if (p.guard >= 0) ui_slice(cx, cy, 17, 19.5f, -0.8f, 0.8f, p.guard < PARRY ? ACCENT : WHITE);
        if (p.stun > 0) soft(SMALL, cx, cy - 52, 17, "Q to rewind out", WHITE, 1);
        if (g.hitmark > 0) for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, r = 9 + 5 * g.hitmark; ui_line(cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(a) * (r + 9), cy + sinf(a) * (r + 9), 2.5f, fade(WHITE, g.hitmark)); }
    }
    if (p.clock < WARN) { // points at the nearest enemy
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < PLAYERS; i++) if (w.foe(ME, i) && w.pl[i].alive) { float d = len(w.pl[i].p - p.p); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { V3 d = w.pl[best].p - p.p; float a = -wrap(atan2f(-d.x, -d.z) - g.yaw); ui_slice(cx, cy, 52, 55, a - 0.25f, a + 0.25f, DANGER); }
    }
    if (g.look_t > 0 && w.pl[g.look].alive) { float a = clampf(g.look_t * 3, 0, 1); ui_rect(cx - 34, cy + 30, 68, 3, {0, 0, 0, 0.45f * a}); ui_rect(cx - 34, cy + 30, 68 * clampf(w.pl[g.look].hp / 100, 0, 1), 3, fade(DANGER, a)); }
    if (g.kill_t > 0) {
        float a = clampf(g.kill_t * 4, 0, 1);
        soft(SMALL, cx, cy + 46, 20, g.kill_a, fade(WHITE, a), 1);
        soft(SMALL, cx, cy + 72, 16, g.kill_b, fade(ACCENT, a), 1);
    }
    const float y = VH - 124;
    if (w.rule().clock) draw_dial(cx, VH - 88, 58);
    float hp = linger("hp", p.hp < 100, 1.5f);
    if (hp > 0.02f) {
        Col c = p.hp < 35 ? DANGER : WHITE;
        soft(SMALL, cx - 124, y + 36, 24, std::to_string(int(ceilf(p.hp))), fade(c, hp), 2);
        ui_rect(cx - 204, y + 72, 80, 3, {0, 0, 0, 0.35f * hp}); ui_rect(cx - 124 - 80 * clampf(p.hp / 100, 0, 1), y + 72, 80 * clampf(p.hp / 100, 0, 1), 3, fade(c, hp));
    }
    const struct { const char* name; float f; } waits[3] = {{"Dash", p.k.dash_cd / DASH_WAIT}, {"Rewind", p.rewind_cd / REWIND_WAIT}, {"Kick", p.kick_cd / KICK_WAIT}};
    float x = cx + 124;
    for (auto& q : waits) {
        float a = linger(q.name, q.f > 0, 0.25f);
        if (a < 0.02f) continue;
        soft(SMALL, x, y + 44, 15, q.name, {1, 1, 1, 0.8f * a});
        ui_rect(x, y + 72, 52, 3, {0, 0, 0, 0.35f * a}); ui_rect(x, y + 72, 52 * (1 - clampf(q.f, 0, 1)), 3, fade(q.f <= 0 ? ACCENT : WHITE, a));
        x += 66 * a;
    }
    if (save.keys) draw_keys(VW - 30, VH - 150);
}
