// HUD. the clock is always on screen, everything else only shows up when it matters and then gets out of the way
#pragma once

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

// --- hints: one at a time, about what you're doing right now, until you've shown you know it -----------
enum { H_RUSH, H_DIVE, H_SLIDE, H_RISER, H_WALL, H_DASH, H_BREAK, H_SMASH, H_REWIND, H_ROLL, HINT_COUNT };
static const int HINT_ACT[HINT_COUNT] = {A_ATTACK, A_ATTACK, A_SLIDE, A_ATTACK, A_JUMP, A_DASH, A_KICK, A_ATTACK, A_REWIND, A_SLIDE};
static std::string hint_key(int h) { return (h == H_SMASH ? "Hold " : "") + act_key(HINT_ACT[h]); }
static const char* HINT_SAY[HINT_COUNT] = {"Rush: a flying punch while you sprint", "Dive kick while you fall", "Slide and keep your speed", "Riser: an uppercut out of a slide", "Kick off the wall. Click for a ricochet",
    "Dash in the air", "They're blocking. A kick breaks it", "Wind up a smash after a hit", "Low on time: rewind, or win a fight", "Roll as you land to keep your speed"};
static int hint_done[HINT_COUNT];
static void learn(int h) { if (++hint_done[h] >= 3 && !(save.learned >> h & 1)) { save.learned |= 1 << h; } } // three times and it stops reminding you
static int hint_now() {
    const World& w = g.w; const Player& p = w.pl[ME]; const Parkour& k = p.k;
    if (!save.hints || !me_alive() || w.countdown > 0 || p.act != IDLE && p.act != CHARGING) return -1;
    const float sp = hypotf(p.v.x, p.v.z);
    auto want = [&](int h, bool when) { return when && !(save.learned >> h & 1); };
    if (want(H_BREAK, g.look_t > 0 && w.pl[g.look].alive && w.pl[g.look].guard >= 0 && len(w.pl[g.look].p - p.p) < 3.5f)) return H_BREAK;
    if (want(H_REWIND, w.rule().clock && p.clock < 6 && p.rewind_cd <= 0 && p.clock > REWIND_COST + 1)) return H_REWIND;
    if (want(H_SMASH, g.hitmark > 0.3f)) return H_SMASH;
    if (want(H_WALL, dot(k.wall, k.wall) > 0)) return H_WALL;
    if (want(H_RISER, p.slide > 0)) return H_RISER;
    if (want(H_ROLL, !p.ground && p.v.y < -14)) return H_ROLL;
    if (want(H_DIVE, !p.ground && k.air > 0.35f && p.v.y < 1)) return H_DIVE;
    if (want(H_DASH, !p.ground && k.air > 0.15f && k.dash_cd <= 0)) return H_DASH;
    if (want(H_RUSH, p.ground && sp > RUN * 1.1f)) return H_RUSH;
    if (want(H_SLIDE, p.ground && sp > 7)) return H_SLIDE;
    return -1;
}
static void draw_hint() {
    static int shown = -1, was = 0; static float held = 0, since = 9;
    { // doing the thing teaches it: watch for each move starting
        const Player& p = g.w.pl[ME]; const Parkour& k = p.k;
        const bool now_[HINT_COUNT] = {p.act == RUSHING, p.act == DIVING, p.slide > 0, p.act == RISING, p.act == REBOUNDING || k.kick_t < 0.05f, k.dash_t < 0.05f, p.act == KICKING && shown == H_BREAK, p.act == CHARGING, p.rewinding >= 0, k.roll_t < 0.05f};
        int f = 0; for (int i = 0; i < HINT_COUNT; i++) f |= int(now_[i]) << i;
        if (me_alive()) for (int i = 0; i < HINT_COUNT; i++) if ((f >> i & 1) && !(was >> i & 1)) learn(i);
        was = f;
    }
    const int h = hint_now();
    if (h >= 0) { if (h != shown && held <= 0.05f) { shown = h; since = 0; } if (h == shown) held = 1.2f; } // stays a moment after it stops applying, so it doesn't flicker
    held = std::max(0.f, held - ui_dt); since += ui_dt;
    const float a = warmth("hint", held > 0 && shown >= 0, 10);
    if (a < 0.02f || shown < 0) return;
    size_t from = ui.size();
    const float tw = text_w(SMALL, 17, HINT_SAY[shown]), kw = std::max(34.f, text_w(SMALL, 14, hint_key(shown)) + 18), w = kw + tw + 34, x = VW / 2 - w / 2, y = VH - 232;
    ui_rect(x, y, w, 44, {0.03f, 0.03f, 0.035f, 0.78f}); ui_rect(x, y + 41, w, 3, ACCENT);
    keycap(x + 9, y + 7, hint_key(shown));
    ink(SMALL, x + kw + 22, y + 11, 17, HINT_SAY[shown], WHITE);
    ui_xform(from, VW / 2, y + 22, lerpf(0.9f, 1, bounce(since * 1.5f)), 0, a);
}
// --- names over heads: everyone you can see, fading with distance --------------------------------------
static void draw_names() {
    const World& w = g.w;
    for (int i = 0; i < PLAYERS; i++) {
        const Player& q = w.pl[i];
        if (i == ME || !q.alive || q.cloaked()) continue;
        const V3 head = where(i) + V3{0, 2.1f, 0}, d = head - g.cam; const float dist = len(d);
        float a = 1 - smooth(14, 30, dist);
        if (a < 0.02f || dot(d, col(g.cam_b, 2)) > 0) continue; // behind you
        if (wall_ray(g.cam, d * (1 / dist), dist) < dist - 0.4f) continue; // behind a wall
        float x, y; if (!to_screen(head, x, y)) continue;
        const float px = lerpf(16, 11, smooth(4, 26, dist));
        const Col team = swatch(i);
        const std::string tag = shown_name(i);
        const float tw = text_w(SMALL, px, tag);
        ui_rect(x - tw / 2 - 8, y - px - 4, tw + 16, px + 9, {0.02f, 0.02f, 0.03f, 0.45f * a}); ui_rect(x - tw / 2 - 8, y + 5, tw + 16, 2, fade(team, a));
        ink(SMALL, x, y - px - 2, px, tag, fade(friends::is(q.name) ? Col{0.45f, 1, 0.55f} : w.foe(ME, i) ? WHITE : Col{0.6f, 0.85f, 1}, a), 1); // friends in green
        if (q.aura) { const float dx = x - tw / 2 - 16, dy = y - px * 0.45f; ui_tri(dx, dy - 6, dx + 6, dy, dx, dy + 6, fade(Col{1, 0.8f, 0.3f}, a)); ui_tri(dx, dy - 6, dx - 6, dy, dx, dy + 6, fade(Col{1, 0.8f, 0.3f}, a)); } // a gold mark: they have drip
    }
}

// --- watching someone: their picture, name, health, clock and how they're doing, along the bottom ---------------
static void draw_watch() {
    const World& w = g.w; const Player& me = w.pl[ME];
    if (g.watch < 0 || !w.pl[g.watch].alive || (me.alive && !me.out)) return;
    const Player& q = w.pl[g.watch]; const int i = g.watch;
    const float pw = 520, px = VW / 2 - pw / 2, py = me.out ? VH - 146 : VH - 262; // above the glove choice while you wait
    ui_rect(px, py, pw, 96, {0.03f, 0.03f, 0.035f, 0.85f}); ui_rect(px, py, pw, 3, swatch(i));
    ui_avatar(px + 14, py + 16, 64, i);
    ink(SMALL, px + 92, py + 12, 13, me.out ? "SPECTATING" : "YOU WERE TAKEN OUT BY", me.out ? SOFT : DANGER);
    ink(BIG, px + 92, py + 30, 26, shown_name(i), WHITE);
    ink(SMALL, px + 92, py + 66, 13, std::string(q.gift().name) + " style  -  " + GLOVE_NAMES[q.glove] + (q.streak >= 2 ? "  -  " + std::to_string(q.streak) + " in a row" : ""), TIER_COL[q.form_tier()]);
    const float hp = clampf(q.hp / q.most_hp(), 0, 1); // their health and their clock
    ink(SMALL, px + pw - 16, py + 14, 13, "HEALTH " + std::to_string(int(ceilf(q.hp))), SOFT, 2); ui_rect(px + pw - 156, py + 34, 140, 6, {1, 1, 1, 0.12f}); ui_rect(px + pw - 156, py + 34, 140 * hp, 6, hp < 0.35f ? DANGER : ACCENT);
    if (w.rule().clock) { char b[16]; snprintf(b, sizeof b, "%.1fs", q.clock); ink(SMALL, px + pw - 16, py + 50, 13, std::string("CLOCK ") + b, SOFT, 2); ui_rect(px + pw - 156, py + 70, 140, 6, {1, 1, 1, 0.12f}); ui_rect(px + pw - 156, py + 70, 140 * clampf(q.clock / LIFE, 0, 1), 6, q.clock < WARN ? DANGER : WHITE); }
    if (me.out) soft(SMALL, VW / 2, py - 28, 15, "Click to watch someone else", SOFT, 1);
    else { const float left = std::max(0.f, RESPAWN - me.dead_t); char b[24]; snprintf(b, sizeof b, "Back in %.1f", left); soft(SMALL, VW / 2, py - 28, 15, b, WHITE, 1); }
}
static void draw_dial(float x, float y, float R) {
    const Player& p = g.w.pl[ME];
    float turn_ = TAU / LIFE, t = clampf(g.dial, 0, LIFE);
    bool low = t < WARN, ready = p.clock > REWIND_COST + 1 && p.rewind_cd <= 0;
    size_t from = ui.size();
    const Col CASE{0.09f, 0.095f, 0.11f}, STEEL{0.60f, 0.63f, 0.68f}, HAND = low ? DANGER : ACCENT;
    disc(x + 2, y + 5, R + 8, {0, 0, 0, 0.4f});
    ui_rect(x - 6, y - R - 18, 12, 14, STEEL); ui_rect(x - 10, y - R - 22, 20, 7, STEEL); // the crown
    for (float s : {-1.f, 1.f}) { float a = s * 0.72f; ui_line(x + sinf(a) * (R + 4), y - cosf(a) * (R + 4), x + sinf(a) * (R + 14), y - cosf(a) * (R + 14), 9, STEEL); }
    disc(x, y, R + 8, STEEL); disc(x, y, R + 5.5f, LINE); disc(x, y, R + 2, CASE);
    ui_slice(x, y, R - 17, R - 4, 0, TAU, {1, 1, 1, 0.07f}); ui_slice(x, y, R - 17, R - 4, 0, t * turn_, HAND);
    if (ready) ui_slice(x, y, R - 17, R - 4, std::max(0.f, t - REWIND_COST) * turn_, t * turn_, WHITE); // what a rewind would cost
    for (int i = 0; i < 20; i++) { float a = i * turn_, r = R + 1; ui_line(x + sinf(a) * (r - (i % 5 ? 3 : 6)), y - cosf(a) * (r - (i % 5 ? 3 : 6)), x + sinf(a) * r, y - cosf(a) * r, i % 5 ? 1.5f : 2.5f, STEEL); }
    ui_line(x + sinf(t * turn_) * (R - 22), y - cosf(t * turn_) * (R - 22), x + sinf(t * turn_) * (R + 1), y - cosf(t * turn_) * (R + 1), 4, WHITE);
    ink(BIG, x, y - 29, 48, std::to_string(int(ceilf(p.alive ? p.clock : 0))), low ? DANGER : WHITE, 1);
    { // time changing hands shows beside the dial: green when you take it, red when it's taken
        static float last = 0, sum = 0, show_t = 0; static bool was_alive = false;
        const float d = p.clock - last;
        if (p.alive && was_alive && fabsf(d) > 0.2f) { if (show_t <= 0 || (d > 0) != (sum > 0)) sum = 0; sum += d; show_t = 1.4f; } // ticking down is tiny per frame, so it never counts
        last = p.clock; was_alive = p.alive; show_t -= ui_dt;
        if (show_t > 0) { char b[16]; snprintf(b, sizeof b, "%+.1fs", sum); soft(BIG, x + R + 26, y - 30 - 10 * (1.4f - show_t), 30, b, fade(sum > 0 ? ACCENT : DANGER, std::min(1.f, show_t * 2)), 0); }
    }
    float ring_ = low ? sinf(g.time * (t < 4 ? 60.f : 30.f)) * (t < 4 ? 0.07f : 0.03f) : 0;
    ui_xform(from, x, y, 1 + g.kill_pop * 0.2f, ring_ + g.kill_pop * 0.25f * sinf(g.time * 40));
}
static void draw_scores() {
    const float w = 440, x = VW / 2 - w / 2, y = 150;
    ui_rect(x, y, w, 8 * 40 + 70, PANEL);
    ink(SMALL, x + 26, y + 18, 19, g.w.rule().name, WHITE); ink(SMALL, x + w - 26, y + 18, 19, clock_text(g.w.left), WHITE, 2);
    score_rows(x + 26, y + 56, w - 52);
}
static void draw_glove_choice(float y) {
    float x = VW / 2 - 270;
    for (int i = 0; i < 4; i++) { bool on = save.glove == i; soft(SMALL, x + 90 + i * 120.f, y, 18, std::to_string(i + 1) + "  " + GLOVE_NAMES[i], on ? ACCENT : Col{1, 1, 1, 0.85f}, 1); if (on) ui_rect(x + 50 + i * 120.f, y + 26, 80, 2, ACCENT); }
}
static void draw_hud() {
    World& w = g.w;
    const Player& p = w.pl[ME];
    const float cx = VW / 2, cy = VH / 2, sp = hypotf(p.v.x, p.v.z);
    draw_names();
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
    for (int i = 0; i < PLAYERS; i++) place += w.score(i) > w.score(ME);
    soft(SMALL, cx, 18, 21, w.overtime ? "Last one running wins" : clock_text(w.left), w.final_wind ? DANGER : Col{1, 1, 1, 0.9f}, 1);
    if (w.countdown <= 0) soft(SMALL, cx, 44, 15, w.rule().teams ? "Blue " + std::to_string(w.team_score(0)) + "   Red " + std::to_string(w.team_score(1)) : w.rule().lives ? std::to_string(p.lives) + (p.lives == 1 ? " life left" : " lives left") : std::string(place_name(place)) + "   " + std::to_string(w.score(ME)) + " of " + std::to_string(w.rule().goal) + (w.timed() ? "s" : ""), {1, 1, 1, 0.9f}, 1);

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
        if (g.watch >= 0 && w.pl[g.watch].alive) draw_watch();
        else if (p.out) soft(SMALL, cx, VH - 150, 18, w.rule().lives ? "Out of lives. Watching." : "Watching the tie-break", WHITE, 1);
        if (!p.out) { ui_rect(cx - 60, 120, 120, 3, {1, 1, 1, 0.2f}); ui_rect(cx - 60, 120, 120 * clampf(p.dead_t / RESPAWN, 0, 1), 3, WHITE); draw_glove_choice(VH - 90); }
        return;
    }
    // Crosshair
    if (p.rewinding < 0) {
        bool can = w.in_reach(ME, GLOVES[p.glove].reach, GLOVES[p.glove].arc) >= 0;
        disc(cx, cy, 3.6f, {0, 0, 0, 0.5f}); disc(cx, cy, 2.2f, can ? ACCENT : WHITE);
        if (p.act == CHARGING && p.charge > 0.12f) ui_slice(cx, cy, 17, 19.5f, 0, TAU * p.charge, p.charge >= 1 ? ACCENT : WHITE);
        if (p.guard >= 0) ui_slice(cx, cy, 17, 19.5f, -0.8f, 0.8f, p.guard < PARRY ? ACCENT : WHITE);
        if (p.stun > 0) soft(SMALL, cx, cy + 74, 15, w.rule().clock ? "Stunned: " + act_key(A_REWIND) + " to rewind out" : std::string("Stunned"), WHITE, 1); // below the bar, clear of the messages above
        if (g.hitmark > 0) for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, r = 9 + 5 * g.hitmark; ui_line(cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(a) * (r + 9), cy + sinf(a) * (r + 9), 2.5f, fade(WHITE, g.hitmark)); }
    }
    if (w.rule().clock && (p.clock < WARN || w.rule().seats == 2)) { // points at the nearest enemy. in a 1v1 always, the maps are big for two
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < PLAYERS; i++) if (w.foe(ME, i) && w.pl[i].alive) { float d = len(w.pl[i].p - p.p); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { V3 d = w.pl[best].p - p.p; float a = -wrap(atan2f(-d.x, -d.z) - g.yaw); ui_slice(cx, cy, 52, 55, a - 0.25f, a + 0.25f, DANGER); }
    }
    if (g.look_t > 0 && w.pl[g.look].alive) { float a = clampf(g.look_t * 3, 0, 1); ui_rect(cx - 34, cy + 58, 68, 3, {0, 0, 0, 0.45f * a}); ui_rect(cx - 34, cy + 58, 68 * clampf(w.pl[g.look].hp / w.pl[g.look].most_hp(), 0, 1), 3, fade(DANGER, a)); soft(SMALL, cx, cy + 38, 13, shown_name(g.look) + "  " + w.pl[g.look].gift().name, fade(TIER_COL[w.pl[g.look].form_tier()], a), 1); } // below the attack bar, never on it
    { // the attack bar, like Minecraft's: it fills after each swing; once it passes the mark the next hit is clean
        const float r = p.ready, a = linger("cool", r < 1, 0.2f);
        if (a > 0.02f && p.alive) {
            const float bw = 44, bx = cx - bw / 2, by = cy + 22, clean_ = r >= CLEAN;
            ui_rect(bx - 1, by - 1, bw + 2, 6, {0, 0, 0, 0.5f * a});
            ui_rect(bx, by, bw * r, 4, fade(clean_ ? WHITE : Col{0.6f, 0.6f, 0.62f}, a));
            ui_rect(bx + bw * CLEAN - 0.5f, by - 2, 1, 8, fade(WHITE, 0.7f * a)); // the mark
        }
    }
    if (g.kill_t > 0) {
        float a = clampf(g.kill_t * 4, 0, 1);
        soft(SMALL, cx, cy - 104, 20, g.kill_a, fade(WHITE, a), 1); // above the crosshair, clear of the timing bar and the hints
        soft(SMALL, cx, cy - 78, 16, g.kill_b, fade(ACCENT, a), 1);
    }
    const float y = VH - 124;
    if (w.rule().clock) draw_dial(cx, VH - 88, 58);
    float hp = linger("hp", p.hp < p.most_hp(), 1.5f);
    if (hp > 0.02f) {
        Col c = p.hp < 35 ? DANGER : WHITE;
        soft(SMALL, cx - 124, y + 36, 24, std::to_string(int(ceilf(p.hp))), fade(c, hp), 2);
        ui_rect(cx - 204, y + 72, 80, 3, {0, 0, 0, 0.35f * hp}); ui_rect(cx - 124 - 80 * clampf(p.hp / p.most_hp(), 0, 1), y + 72, 80 * clampf(p.hp / p.most_hp(), 0, 1), 3, fade(c, hp));
    }
    const std::string pk = act_key(A_POWER);
    const struct { const char* name; float f; } waits[4] = {{p.gift().power ? "Power" : "", p.gift().power ? std::max(0.f, p.power_cd / p.gift().wait) : 0.f}, {"Dash", p.k.dash_cd / (DASH_WAIT * p.gift().dash)}, {w.rule().clock ? "Rewind" : "", w.rule().clock ? p.rewind_cd / REWIND_WAIT : 0.f}, {"Kick", p.kick_cd / KICK_WAIT}};
    float x = cx + 124;
    for (auto& q : waits) {
        float a = linger(std::string("w") + q.name, *q.name == 'P' || q.f > 0, 0.25f); // your power always shows
        if (a < 0.02f) continue;
        if (*q.name == 'P') ui_image(x - 6, y - 14, 62, 62, PIC_STYLE + p.form, a * (q.f <= 0 ? 1.f : 0.45f));
        soft(SMALL, x, y + 44, 15, *q.name == 'P' ? (q.f <= 0 ? pk + " ready" : pk) : std::string(q.name), {1, 1, 1, 0.8f * a});
        ui_rect(x, y + 72, 52, 3, {0, 0, 0, 0.35f * a}); ui_rect(x, y + 72, 52 * (1 - clampf(q.f, 0, 1)), 3, fade(q.f <= 0 ? ACCENT : WHITE, a));
        x += 66 * a;
    }
    if (save.keys) draw_keys(VW - 30, VH - 150);
    draw_hint();
}
