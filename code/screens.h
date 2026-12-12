// menus + UI widgets. flat look, one accent colour, try to keep it that way
#pragma once

static const Col PAPER{1, 0.965f, 0.885f}, LINE{0.05f, 0.055f, 0.06f}, GREY{0.90f, 0.85f, 0.75f}, WHITE{1, 1, 1}, RED{0.90f, 0.29f, 0.22f}, BLUE{0.22f, 0.50f, 0.80f}, YELLOW{1, 0.78f, 0.24f}, GREEN{0.35f, 0.66f, 0.42f}, ORANGE{1, 0.56f, 0.22f}, MUTE{0.47f, 0.41f, 0.35f};
static Col fade(Col c, float a) { c.a *= a; return c; }
static Col blend(Col a, Col b, float t) { return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)}; }

// --- shapes and controls -------------------------------------------------------------
static float ui_dt;
static float radio_from = 0, radio_to = 0; // the gap in the top bar between the tabs and your name, worked out as they're drawn
static std::map<std::string, float> warm; // how far each control's hover animation has got
static std::string dragging;
static bool hover(float x, float y, float w, float h) {
    float px = mx / W * VW, py = my / H * VH;
    return !captured && px >= x && py >= y && px < x + w && py < y + h;
}
static bool clicked(bool over) { if (!over || !mouse_hit) return false; mouse_hit = false; audio::play(audio::CLICK, 0.8f); return true; }
static float& warmth(const std::string& id, bool on, float rate = 16) { float& a = warm[id]; a = lerpf(a, on ? 1.f : 0.f, ease(rate, ui_dt)); return a; }
static float bounce(float t) { return 1 - expf(-t * 10) * cosf(t * 15); } // 0 to 1, overshooting a little
// Scales, turns and fades everything drawn since `from`.
static void ui_xform(size_t from, float cx, float cy, float s, float rot = 0, float alpha = 1) {
    float c = cosf(rot) * s, n = sinf(rot) * s;
    for (size_t i = from; i < ui.size(); i++) { float x = ui[i].x - cx, y = ui[i].y - cy; ui[i].x = cx + x * c - y * n; ui[i].y = cy + x * n + y * c; ui[i].a *= alpha; }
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
static void disc(float x, float y, float r, Col c) { ui_slice(x, y, 0, r, 0, TAU, c); }
static void ui_round(float x, float y, float w, float h, float r, Col c) {
    r = std::min(r, std::min(w, h) / 2);
    const float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
    float px = 0, py = 0, fx_ = 0, fy = 0;
    for (int k = 0; k < 4; k++) for (int i = 0; i <= 5; i++) {
        float a = k * PI / 2 + i * PI / 10, qx = cx[k] + sinf(a) * r, qy = cy[k] - cosf(a) * r;
        if (k || i) ui_tri(x + w / 2, y + h / 2, px, py, qx, qy, c); else { fx_ = qx; fy = qy; }
        px = qx; py = qy;
    }
    ui_tri(x + w / 2, y + h / 2, px, py, fx_, fy, c);
}
static void ui_box(float x, float y, float w, float h, float r, Col fill, float line = 3) { ui_round(x - line, y - line, w + line * 2, h + line * 2, r + line, {LINE.r, LINE.g, LINE.b, fill.a}); ui_round(x, y, w, h, r, fill); }
static void ui_image(float x, float y, float w, float h, int tile, float alpha = 1) { // one of the pictures from pictures.h
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + h * k[1], 2 + (tile % PIC_COLS + 0.015f + 0.97f * k[0]) / PIC_COLS, (tile / PIC_COLS + 0.015f + 0.97f * (1 - k[1])) / PIC_COLS, 1, 1, 1, alpha});
}
static void ui_avatar(float x, float y, float w, int slot, float alpha = 1) { // a profile picture, square, with a thin dark edge
    ui_rect(x - 2, y - 2, w + 4, w + 4, {0, 0, 0, 0.6f * alpha});
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + w * k[1], 6 + (slot + 0.004f + 0.992f * k[0]) / avatar::SLOTS, 0.004f + 0.992f * k[1], 1, 1, 1, alpha});
}
static void ui_photo(float x, float y, float w, float h, int map, float bright = 1, float alpha = 1) {
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + h * k[1], 4 + (map + k[0]) * 512.f / PIC_SHEET, (PIC_PHOTOS + 288 * (1 - k[1])) / float(PIC_SHEET), bright, bright, bright, alpha});
}
static void coin(float x, float y, float r) { disc(x, y, r, {0.55f, 0.36f, 0.05f}); disc(x, y, r * 0.88f, {1, 0.76f, 0.22f}); ui_slice(x, y, r * 0.5f, r * 0.64f, 0, TAU, {0.75f, 0.5f, 0.1f}); ui_rect(x - r * 0.09f, y - r * 0.34f, r * 0.18f, r * 0.5f, {0.75f, 0.5f, 0.1f}); }
static void die(float x, float y, float r, Col c) { ui_round(x - r, y - r, r * 2, r * 2, r * 0.35f, c); for (float a : {-0.5f, 0.f, 0.5f}) disc(x + a * r, y + a * r, r * 0.17f, LINE); }
static void medal(float x, float y, float r, Col c) { ui_tri(x - r * 0.8f, y + r * 0.4f, x + r * 0.1f, y + r * 0.5f, x - r * 0.5f, y + r * 2, fade(c, 0.7f)); ui_tri(x + r * 0.8f, y + r * 0.4f, x - r * 0.1f, y + r * 0.5f, x + r * 0.5f, y + r * 2, fade(c, 0.7f)); disc(x, y, r, c); ui_slice(x, y, r * 0.55f, r * 0.72f, 0, TAU, {0, 0, 0, 0.35f}); }
static bool to_screen(V3 p, float& x, float& y) { // where a spot in the world is on the page
    const float* m = view_proj.m; float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w < 0.1f) return false;
    x = ((m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12]) / w * 0.5f + 0.5f) * VW; y = (0.5f - (m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13]) / w * 0.5f) * VH;
    return true;
}
static void ink(int f, float x, float y, float px, const std::string& s, Col c = LINE, int align = 0) { text(f, x, y, px, s, c, align, false); } // no outline, for paper
// --- controls: flat, quiet, one accent colour -------------------------------------------
static const Col ACCENT{0.83f, 1, 0.23f}, DANGER{1, 0.23f, 0.31f}, PANEL{0.04f, 0.04f, 0.048f, 0.9f}, FAINT{1, 1, 1, 0.12f}, SOFT{1, 1, 1, 0.6f};
static std::string typing; // which text box has the cursor
static void rule_(float x, float y, float w) { ui_rect(x, y, w, 1, FAINT); }
static bool button(const std::string& id, float x, float y, float w, float h, const std::string& label, float px, bool strong, bool can = true) {
    bool over = can && hover(x, y, w, h);
    float a = warmth(id, over);
    ui_rect(x, y, w, h, strong ? blend(ACCENT, WHITE, a * 0.35f) : Col{1, 1, 1, 0.08f + 0.1f * a});
    ink(SMALL, x + w / 2, y + h / 2 - px * 0.6f, px, label, strong ? LINE : can ? WHITE : Col{1, 1, 1, 0.35f}, 1);
    return clicked(over);
}
// A line you can click: name on the left, value on the right.
static bool row(const std::string& id, float x, float& y, float w, const std::string& name, const std::string& value, bool on = false, float h = 40) {
    bool over = hover(x, y, w, h);
    float a = warmth(id, over);
    if (a > 0.02f) ui_rect(x, y, w, h, {1, 1, 1, 0.07f * a});
    if (on) ui_rect(x, y, 3, h, ACCENT);
    ink(SMALL, x + 16 + a * 4, y + h / 2 - 12, 19, name, on ? ACCENT : WHITE);
    ink(SMALL, x + w - 16, y + h / 2 - 11, 17, value, on ? ACCENT : SOFT, 2);
    rule_(x, y + h, w);
    y += h + 1;
    return clicked(over);
}
static bool chip(const std::string& id, float x, float y, float w, const std::string& label, bool on) {
    bool over = hover(x, y, w, 34);
    float a = warmth(id, over);
    ui_rect(x, y, w, 34, {1, 1, 1, on ? 0.16f : 0.05f + 0.07f * a});
    if (on) ui_rect(x, y + 32, w, 2, ACCENT);
    ink(SMALL, x + w / 2, y + 7, 17, label, on ? WHITE : SOFT, 1);
    return clicked(over);
}
static void slider(const std::string& id, float x, float& y, float w, const std::string& name, float& v, float lo, float hi, const std::string& shown) {
    const float tw = 220, tx = x + w - tw - 16;
    bool over = hover(tx - 12, y, tw + 24, 38);
    if (over && mouse_hit) { dragging = id; mouse_hit = false; }
    if (dragging == id) { if (keys[VK_LBUTTON]) v = clampf(lo + (mx / W * VW - tx) / tw * (hi - lo), lo, hi); else { dragging.clear(); write_save(); } }
    float a = warmth(id, over || dragging == id), f = (v - lo) / (hi - lo);
    ink(SMALL, x + 16, y + 8, 19, name, WHITE); ink(SMALL, tx - 18, y + 9, 17, shown, SOFT, 2);
    ui_rect(tx, y + 18, tw, 3, {1, 1, 1, 0.2f}); ui_rect(tx, y + 18, tw * f, 3, ACCENT); disc(tx + tw * f, y + 19.5f, 6 + 2 * a, WHITE);
    rule_(x, y + 38, w);
    y += 39;
}
static void text_box(const std::string& id, float x, float y, float w, std::string& s, size_t most, const char* hint, bool address, bool secret = false, bool words = false) {
    bool over = hover(x, y, w, 38);
    if (mouse_hit && !over && typing == id) { typing.clear(); write_save(); }
    if (clicked(over)) typing = id;
    bool on = typing == id;
    if (on) for (char c : typed) {
        if (c == 8) { if (!s.empty()) s.pop_back(); }
        else if (c == 13) { typing.clear(); write_save(); }
        else if (s.size() < most && (address ? (c >= '0' && c <= '9') || c == '.' : words ? name_char(c) || c == ' ' || c == '\'' : (c > 32 && c < 127))) s += c;
    }
    ui_rect(x, y, w, 38, {1, 1, 1, on ? 0.14f : 0.07f}); ui_rect(x, y + 36, w, 2, on ? ACCENT : FAINT);
    const std::string shown_ = secret ? std::string(s.size(), '*') : s;
    ink(SMALL, x + 14, y + 8, 18, s.empty() && !on ? hint : shown_ + (on && fmodf(g.time, 1) < 0.5f ? "|" : ""), s.empty() && !on ? Col{1, 1, 1, 0.4f} : WHITE);
}
static int level(float* progress = nullptr) {
    int l = 1 + int(sqrtf(save.xp / 60.f));
    if (progress) *progress = clampf((save.xp / 60.f - (l - 1) * (l - 1)) / float(2 * l - 1), 0, 1);
    return l;
}
static void meter(float x, float y, float w, float f, Col c = ACCENT) { ui_rect(x, y, w, 4, {1, 1, 1, 0.15f}); ui_rect(x, y, w * clampf(f, 0, 1), 4, c); }
static Col swatch(int i) { V3 c = tint(i); return {powf(c.x, 1 / 2.2f), powf(c.y, 1 / 2.2f), powf(c.z, 1 / 2.2f)}; }
static std::vector<int> standings() {
    std::vector<int> o;
    for (int i = 0; i < g.w.rule().seats; i++) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [](int a, int b) { const Player &p = g.w.pl[a], &q = g.w.pl[b]; return p.lives != q.lives ? p.lives > q.lives : g.w.score(a) > g.w.score(b); });
    return o;
}

// --- what you can earn ---------------------------------------------------------------------
static const char* GLOVE_NAMES[4] = {"Pistons", "Sonics", "Anvils", "Talons"};
static const char* GLOVE_SMASH[4] = {"Smash: a piston fires seven metres, if you aim.", "Smash: a shockwave that hits everyone around you.", "Smash: slam the ground. In the air, come down on it.", "Smash: grab someone, throw them behind you, steal time."};
static const char* GLOVE_FEEL[4] = {"Boxing. Three-hit combo, longest reach.", "Fast sweeps that hit everyone in front.", "Slow and heavy. Two-hit combo, huge shove.", "Quick four-hit slashes. Steals the most time."};
struct Feat { const char *name, *what; const int* have; int need; };
static const Feat FEATS[] = {
    {"First Wind", "Win a fight", &save.kills, 1}, {"Clockwork", "100 kills", &save.kills, 100}, {"Thousand Ticks", "1,000 kills", &save.kills, 1000}, {"Overwound", "5 kills in one life", &save.streak, 5},
    {"Back Already", "10 rewind kills", &save.rewinds, 10}, {"Pickpocket", "Steal time 100 times", &save.steals, 100}, {"Untouchable", "50 perfect blocks", &save.parries, 50}, {"Heavy Hands", "50 smash kills", &save.smashes, 50},
    {"Headcase", "25 stomps", &save.stomps, 25}, {"Mind the Gap", "10 train or fall kills", &save.hazards, 10}, {"Station Master", "Win 10 matches", &save.wins, 10}, {"Regular", "Play 25 matches", &save.games, 25}};
constexpr int FEAT_COUNT = 12;
static bool earned(int i) { return *FEATS[i].have >= FEATS[i].need; }
static std::string thousands(int n) { std::string s = std::to_string(n); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return s; }
// --- pages ---------------------------------------------------------------------------------
static const Col TIER_COL[TIERS] = {{0.72f, 0.75f, 0.78f}, {0.30f, 0.64f, 1}, {0.70f, 0.42f, 1}, {1, 0.69f, 0.18f}, {1, 0.24f, 0.36f}};
static std::string up(std::string s) { for (char& c : s) c = (char)toupper(c); return s; }
static Col raw(V3 c) { return {powf(c.x, 1 / 2.2f), powf(c.y, 1 / 2.2f), powf(c.z, 1 / 2.2f)}; }
// Slides something in, one piece after another.
static void reveal(size_t from, float t, int i, float dx = -26) { float f = smooth(0, 0.26f, t - i * 0.04f); for (size_t v = from; v < ui.size(); v++) { ui[v].x += (1 - f) * dx; ui[v].a *= f; } }
static bool big_button(const std::string& id, float x, float y, float w, float h, const std::string& label, float px, Col c = ACCENT, bool can = true) { // lifts as you reach for it, with a cut corner
    bool over = can && hover(x, y, w, h);
    float a = warmth(id, over, 18), down = warmth(id + "d", over && keys[VK_LBUTTON], 30), lift = -4 * a + 6 * down, cut = h * 0.28f, yy = y + lift;
    Col k = can ? blend(c, WHITE, a * 0.35f) : Col{1, 1, 1, 0.12f};
    ui_rect(x, yy, w - cut, h, k); ui_rect(x + w - cut, yy, cut, h - cut, k); ui_tri(x + w - cut, yy + h - cut, x + w, yy + h - cut, x + w - cut, yy + h, k);
    ink(BIG, x + w / 2, yy + h / 2 - px * 0.6f, px, label, can ? LINE : Col{1, 1, 1, 0.4f}, 1);
    return clicked(over);
}
// Wraps words into lines, and says how far down it got.
static float para(float x, float y, float px, float w, const std::string& s, Col c) {
    std::string line, word;
    auto flush = [&] { ink(SMALL, x, y, px, line, c); y += px * 1.35f; line.clear(); };
    for (size_t i = 0; i <= s.size(); i++) {
        if (i < s.size() && s[i] != ' ') { word += s[i]; continue; }
        if (!line.empty() && text_w(SMALL, px, line + " " + word) > w) flush();
        line += (line.empty() ? "" : " ") + word; word.clear();
    }
    flush();
    return y;
}
static float searching = -1; // seconds spent looking for a match
static void find_match() { if (save.name.empty()) save.name = "Player"; searching = 0; net_note.clear(); if (!save.server.empty()) guest.seek(save.server.c_str(), ltm_on ? -2 : best_tier(), now(), false, match_mode()); }
// --- styles: what you roll for -------------------------------------------------------------
constexpr int REEL = 48, REEL_WIN = 42;
constexpr float REEL_TIME = 4.6f;
static struct { float t = -1; int card[REEL] = {}, won = 0, back = 0, last = -1; bool shown = false; } reel; // t: seconds since the roll began, or -1; back: coins for a style you already had
static void roll() {
    if (save.rolls <= 0 || (reel.t >= 0 && reel.t < REEL_TIME)) return;
    save.rolls--;
    for (int& c : reel.card) c = World::roll_style(rng.f(), rng.f());
    reel.won = reel.card[REEL_WIN]; reel.t = 0; reel.last = -1; reel.shown = false;
    reel.back = 0;
    save.form = reel.won; save.styles = 1 << reel.won; // the new style replaces the old one: there's only one slot
    write_save(); // it's yours the moment you roll, even if the game closes
}
static void draw_reel() {
    if (reel.t < 0) return;
    reel.t += ui_dt;
    const float w = 168, cx = VW / 2, cy = 330, f = clampf(reel.t / REEL_TIME, 0, 1), at = (REEL_WIN + 0.5f + 0.32f * sinf(float(reel.won * 7 + save.kills))) * (1 - powf(1 - f, 4)); // slows to a crawl
    ui_rect(0, 84, VW, VH - 84, {0.02f, 0.02f, 0.025f, 0.9f * smooth(0, 0.2f, reel.t)});
    const bool done = reel.t > REEL_TIME;
    if (!done && int(at) != reel.last) { reel.last = int(at); audio::play(audio::CLICK, 0.5f, 1.3f); }
    const float show = smooth(0, 0.35f, reel.t - REEL_TIME);
    for (int i = 0; i < REEL; i++) {
        float x = cx + (i - at) * w;
        if (x < -w || x > VW + w) continue;
        const Style& s = STYLES_[reel.card[i]]; Col c = TIER_COL[s.tier];
        float a = clampf(1 - fabsf(x + w / 2 - cx) / (VW * 0.55f), 0, 1) * (1 - show);
        if (a < 0.01f) continue;
        ui_rect(x + 5, cy - 92, w - 10, 184, {0.09f, 0.09f, 0.105f, a}); ui_grad(x + 5, cy - 10, w - 10, 102, fade(c, 0), fade(c, 0.45f * a), false); ui_rect(x + 5, cy + 86, w - 10, 6, fade(c, a));
        ui_image(x + w / 2 - 62, cy - 92, 124, 124, PIC_STYLE + reel.card[i], a);
        ink(BIG, x + w / 2, cy + 28, 27, up(s.name), fade(WHITE, a), 1); ink(SMALL, x + w / 2, cy + 62, 14, TIER_NAMES[s.tier], fade(c, a), 1);
    }
    ui_rect(cx - 1.5f, cy - 112, 3, 224, fade(ACCENT, 1 - show)); ui_tri(cx - 10, cy - 116, cx + 10, cy - 116, cx, cy - 100, fade(ACCENT, 1 - show));
    if (!done) { if (reel.t > 0.4f && (hit[VK_SPACE] || hit[VK_RETURN])) reel.t = std::max(reel.t, REEL_TIME - 0.35f); return; }
    const Style& s = STYLES_[reel.won]; Col c = TIER_COL[s.tier];
    if (!reel.shown) { reel.shown = true; audio::play(audio::KILL, 0.9f, 1.1f); if (s.tier >= EPIC) audio::play(audio::WIN, 0.9f); if (s.tier >= LEGENDARY) audio::play(audio::BOOM, 0.9f); }
    // Rays of light behind the winner: the better it is, the more of them
    for (int k = 0; k < 6 + s.tier * 5; k++) { float a = TAU * k / (6 + s.tier * 5) + reel.t * 0.15f, r0 = 60, r1 = (260 + 70 * s.tier) * show, sp = 0.05f; ui_tri(cx + cosf(a) * r0, 300 + sinf(a) * r0, cx + cosf(a - sp) * r1, 300 + sinf(a - sp) * r1, cx + cosf(a + sp) * r1, 300 + sinf(a + sp) * r1, fade(c, 0.13f * show)); }
    size_t from = ui.size();
    ui_image(cx - 125, 110, 250, 250, PIC_STYLE + reel.won);
    ink(SMALL, cx, 352, 20, up(TIER_NAMES[s.tier]), c, 1); ink(BIG, cx, 364, 84, up(s.name), WHITE, 1);
    ink(SMALL, cx, 468, 21, s.what, WHITE, 1); if (*s.does) ink(SMALL, cx, 498, 18, std::string("F: ") + s.does, c, 1);
    ink(SMALL, cx, 526, 16, "It's your style now. Your old one is gone.", SOFT, 1);
    ui_xform(from, cx, 280, lerpf(1.5f, 1, show), 0, show);
    if (show < 0.8f) return;
    if (big_button("again", cx - 190, 566, 180, 60, "ROLL (" + std::to_string(save.rolls) + ")", 26, c, save.rolls > 0)) { roll(); return; }
    if (big_button("shut", cx + 10, 566, 180, 60, "DONE", 26, {0.75f, 0.76f, 0.78f})) reel.t = -1;
}
static void page_styles(float t) {
    if (reel.t >= 0) return;
    const Style& s = STYLES_[save.form]; Col c = TIER_COL[s.tier];
    size_t from = ui.size();
    ink(SMALL, 50, 130, 15, up(TIER_NAMES[s.tier]), c); ink(BIG, 48, 146, 56, up(s.name), WHITE);
    float y = para(50, 218, 17, 320, s.what, WHITE);
    if (*s.does) para(50, y + 4, 16, 320, std::string("F: ") + s.does, ACCENT);
    const int tier = best_tier();
    para(50, 320, 15, 320, std::string("You fight in the ") + TIER_NAMES[tier] + " league. One style at a time, for fairness: a roll replaces it.", TIER_COL[tier]);
    reveal(from, t, 0);
    from = ui.size();
    bool go = big_button("roll", 48, 544, 320, 76, save.rolls ? "ROLL (" + std::to_string(save.rolls) + ")" : "NO ROLLS", 34, ACCENT, save.rolls > 0);
    const int left = KILLS_PER_ROLL - save.to_roll;
    ink(SMALL, 50, 640, 15, std::to_string(left) + (left == 1 ? " kill" : " kills") + " to your next roll", SOFT); meter(50, 664, 318, float(save.to_roll) / KILLS_PER_ROLL);
    for (int k = 0; k < TIERS; k++) { char b[16]; snprintf(b, sizeof b, "%.1f%%", TIER_ODDS[k] * 100); ink(SMALL, 50, 406 + k * 24.f, 15, TIER_NAMES[k], TIER_COL[k]); ink(SMALL, 368, 406 + k * 24.f, 15, b, SOFT, 2); }
    reveal(from, t, 2);
    int look = -1;
    for (int i = 0; i < STYLE_COUNT; i++) {
        from = ui.size();
        const Style& q = STYLES_[i]; Col k = TIER_COL[q.tier];
        float x = VW - 468 + (i % 3) * 142.f, yy = 118 + (i / 3) * 84.f;
        const bool on = save.form == i, own = on, over = hover(x, yy, 134, 76); // every style you could roll; only yours lit up
        float a = warmth("sty" + std::to_string(i), over);
        ui_rect(x, yy, 134, 76, {0.05f, 0.05f, 0.06f, 0.72f + 0.2f * a}); if (own) ui_grad(x, yy + 20, 134, 56, fade(k, 0), fade(k, 0.18f + 0.2f * a + (on ? 0.2f : 0)), false);
        ui_rect(x, yy + 73, 134, 3, fade(k, own ? 1 : 0.25f));
        ui_image(x + 62, yy + 2, 74, 74, PIC_STYLE + i, own ? 1.f : 0.22f);
        { const float px_ = std::min(21.f, 21 * 116 / std::max(1.f, text_w(BIG, 21, up(q.name)))); ink(BIG, x + 10, yy + 10 + (21 - px_) * 0.5f, px_, up(q.name), own ? WHITE : Col{1, 1, 1, 0.3f}); } // long names shrink to fit ink(SMALL, x + 10, yy + 44, 13, on ? "Yours" : TIER_NAMES[q.tier], on ? ACCENT : fade(k, 0.5f));
        reveal(from, t, i / 3, 26);
        if (over) look = i;
    }
    if (look >= 0) para(VW - 468, 632, 14, 420, std::string(STYLES_[look].what) + (*STYLES_[look].does ? std::string(". ") + STYLES_[look].does : ""), WHITE);
    if (go) roll();
}

// --- the shop: looks only, never anything that helps you win ----------------------------------
// Every fighter is named for a part of a watch, because in this game a watch is your life.
static const char* FIGHTERS[FIGHTER_COUNT] = {"Ratchet", "Flyback", "Mainspring", "Moonphase", "Pendulum", "Bezel", "Quartz", "Sundial", "Crown", "Lume"};
static const char* FIGHTER_WHY[FIGHTER_COUNT] = {"A ratchet only turns one way. Never back.", "A stopwatch hand that snaps back to zero and goes again.", "The spring that drives the whole watch. Pure force.",
    "The dial that shows the moon. Out after dark.", "Swings away, always swings back.", "The steel ring that guards the face.", "Runs on a crystal and a buzz of current.",
    "The oldest clock: a shadow under the sun.", "The knob you wind a watch with. Sits on top.", "The glow paint on the hands, so you can read them in the dark."};
static const char* AURAS[AURA_COUNT] = {"None", "Wildfire", "Frostbite", "Halo", "Block Crown", "Orbit", "Storm", "Smoke", "Stardust", "Void Wings"};
static const char* VICTORIES[VICTORY_COUNT] = {"Cool", "Flex", "Shadowbox", "Clock Check", "Bow", "Taunt", "Point", "Two Step", "Champion", "Kneel"};
static const char* PAINT_NAMES[PAINT_COUNT] = {"Cobalt", "Acid", "Amber", "Violet", "Ember", "Cyan", "Steel", "Hot pink", "Crimson", "Mint", "Bone", "Gold"};
static const int FIGHTER_COST[FIGHTER_COUNT] = {0, 500, 900, 1400, 2000, 3000, 1200, 1800, 2600, 1600}, PAINT_COST[PAINT_COUNT] = {0, 0, 0, 0, 150, 150, 150, 250, 250, 250, 400, 2000},
    RIBBON_COST[TRAIL_COUNT] = {0, 400, 400, 1200, 0, 600, 600, 900, 800, 1500}, FINISH_COST[FINISHER_COUNT] = {0, 300, 600, 1000, 400, 800, 700, 500, 900, 1500}, VICTORY_COST[VICTORY_COUNT] = {0, 300, 400, 500, 300, 400, 350, 600, 900, 700},
    AURA_COST[AURA_COUNT] = {0, 1500, 1500, 2500, 3500, 2000, 3000, 1800, 2200, 6000}; // drip is dear: you should be able to tell who's earned it
static void sticker(float x, float y, const std::string& s, Col c, float tilt = -0.08f) { // a slanted label, slapped on
    size_t from = ui.size();
    float w = text_w(BIG, 15, s) + 16;
    ui_rect(x + 3, y + 3, w, 24, {0, 0, 0, 0.35f}); ui_rect(x, y, w, 24, c); ink(BIG, x + w / 2, y + 3, 15, s, LINE, 1);
    ui_xform(from, x + w / 2, y + 12, 1, tilt);
}
static void card_back(float x, float y, float w, float h, float hot, Col edge) { // a dark card, lifted when you reach for it
    ui_rect(x + 4, y + 6, w, h, {0, 0, 0, 0.3f + 0.15f * hot});
    ui_rect(x, y, w, h, {0.06f, 0.06f, 0.07f, 0.88f}); ui_grad(x, y + h * 0.4f, w, h * 0.6f, fade(edge, 0), fade(edge, 0.1f + 0.14f * hot), false); ui_rect(x, y + h - 3, w, 3, fade(edge, 0.5f + 0.5f * hot));
}

// Today's deal: one thing in the shop, 30% off, a different one each day
static void deal_of_day(int& shelf, int& item) {
    static const int* COST[6] = {FIGHTER_COST, PAINT_COST, RIBBON_COST, FINISH_COST, VICTORY_COST, AURA_COST}; static const int N[6] = {FIGHTER_COUNT, PAINT_COUNT, TRAIL_COUNT, FINISHER_COUNT, VICTORY_COUNT, AURA_COUNT};
    shelf = today() % 6; std::vector<int> paid; for (int i = 0; i < N[shelf]; i++) if (COST[shelf][i] > 0) paid.push_back(i);
    item = paid[(today() / 6) % paid.size()];
}
static int shop_price(int shelf, int i, int full) { int s, k; deal_of_day(s, k); return s == shelf && k == i ? full * 7 / 10 : full; }
struct Fly { float x, y, vx, vy, t, spin; };
static std::vector<Fly> flying; // coins thrown in the air when you buy something
// --- the Armory: six glove skins a day, the rarer the wilder ------------------------------------------
static void page_armory(float t, float shelf_t) {
    Shop& sh = shop;
    int offer[6]; armory_today(offer);
    const int left = seconds_to_restock();
    char clock_[32]; snprintf(clock_, sizeof clock_, "%02d:%02d:%02d", left / 3600, left / 60 % 60, left % 60);
    size_t from = ui.size();
    ink(BIG, 48, 196, 30, "THE ARMORY", WHITE); ink(SMALL, 476, 202, 14, "New stock in", SOFT, 2); ink(BIG, 476, 218, 22, clock_, ACCENT, 2);
    reveal(from, t, 0);
    for (int k = 0; k < 6; k++) {
        from = ui.size();
        const int i = offer[k]; const Skin& sk = SKINS[i]; const Col tc = TIER_COL[sk.tier];
        const float x = 48 + (k % 2) * 216.f, y = 254 + (k / 2) * 150.f, w = 208, h = 142;
        const bool own = save.skins >> i & 1, on = save.skin == i, held = sh.pick[6] == i, over = hover(x, y, w, h);
        const float a = warmth("arm" + std::to_string(k), over), m = warmth("armh" + std::to_string(k), held);
        if (over && a < 0.05f) audio::play(audio::HOVER, 0.3f);
        ui_rect(x + 4, y + 6, w, h, {0, 0, 0, 0.35f});
        ui_rect(x, y - 4 * a, w, h, {0.05f, 0.045f, 0.06f, 0.92f}); ui_grad(x, y - 4 * a, w, h, fade(tc, 0.04f), fade(tc, 0.22f + 0.2f * std::max(a, m)), false); ui_rect(x, y + h - 4 - 4 * a, w, 4, tc);
        if (sk.tier >= LEGENDARY) for (int q = 0; q < 6; q++) { const float sx = x + fmodf(g.time * 40 + q * 37, w), sy = y + 10 + fmodf(q * 53.f, h - 30); ui_rect(sx, sy - 4 * a, 2, 2, fade(tc, 0.5f + 0.5f * sinf(g.time * 6 + q))); } // the best ones sparkle on the shelf
        ui_image(x + w - 122, y - 4 - 4 * a, 120, 120, PIC_SKIN + i);
        ink(SMALL, x + 12, y + 12 - 4 * a, 13, up(TIER_NAMES[sk.tier]), tc); ink(BIG, x + 12, y + 30 - 4 * a, 22, up(sk.name), WHITE);
        if (own) ink(SMALL, x + 12, y + h - 30 - 4 * a, 14, on ? "Wearing it" : "Yours", on ? ACCENT : SOFT);
        else { coin(x + 20, y + h - 22 - 4 * a, 7); ink(SMALL, x + 32, y + h - 31 - 4 * a, 15, thousands(SKIN_PRICE[sk.tier]), save.coins >= SKIN_PRICE[sk.tier] ? WHITE : Col{1, 0.45f, 0.4f}); }
        if (m > 0.02f) { ui_rect(x, y - 4 * a, w, 2, fade(ACCENT, m)); ui_rect(x, y - 4 * a, 2, h, fade(ACCENT, m)); ui_rect(x + w - 2, y - 4 * a, 2, h, fade(ACCENT, m)); }
        reveal(from, t, 1 + k / 2, 0);
        ui_xform(from, x + w / 2, y + h / 2, lerpf(0.85f, 1, bounce(std::max(0.f, shelf_t - k * 0.05f))), 0, smooth(0, 0.12f, shelf_t - k * 0.05f));
        if (clicked(over)) {
            sh.pick[6] = i;
            static const char* SAY[TIERS] = {"Plain, honest metal.", "That one catches the light.", "Now we're talking.", "I only get one of those in a while.", "Don't touch it unless you mean it."};
            say(own ? "Already yours." : save.coins < SKIN_PRICE[sk.tier] ? "You're " + thousands(SKIN_PRICE[sk.tier] - save.coins) + " coins short." : SAY[sk.tier]);
        }
    }
    // The till, for whichever one you're holding
    const int i = sh.pick[6] >= 0 ? sh.pick[6] : save.skin; const Skin& sk = SKINS[i];
    const bool own = save.skins >> i & 1, on = save.skin == i, today_ = std::find(offer, offer + 6, i) != offer + 6, can = save.coins >= SKIN_PRICE[sk.tier];
    ui_grad(VW * 0.45f, VH - 300, VW * 0.55f, 300, {0.02f, 0.02f, 0.03f, 0}, {0.02f, 0.02f, 0.03f, 0.9f}, false);
    ink(SMALL, VW - 48, 466, 15, up(TIER_NAMES[sk.tier]) + " SKIN", TIER_COL[sk.tier], 2); ink(BIG, VW - 48, 486, 44, up(sk.name), WHITE, 2);
    if (own) ink(SMALL, VW - 48, 538, 17, on ? "Wearing it" : "Yours already", SOFT, 2); else if (today_) { std::string c = thousands(SKIN_PRICE[sk.tier]) + " coins"; ink(SMALL, VW - 48, 538, 18, c, can ? ACCENT : Col{1, 0.45f, 0.4f}, 2); coin(VW - 62 - text_w(SMALL, 18, c), 548, 8); }
    if (big_button("armtill", VW - 298, 568, 250, 58, on ? "WEARING" : own ? "WEAR IT" : !today_ ? "SOLD OUT" : can ? "BUY" : "NOT ENOUGH", 28, ACCENT, !on && (own || (today_ && can)))) {
        if (!own) { save.coins -= SKIN_PRICE[sk.tier]; save.skins |= 1 << i; audio::play(audio::CASH, 0.9f); audio::play(audio::COINS, 0.8f); sh.cheer = 0; say(sk.tier >= LEGENDARY ? "Wear it well. People will notice." : "Sold. Mind the edges."); for (int q = 0; q < 28; q++) flying.push_back({VW - 173 + rng.in(-90, 90), 590, rng.in(-260, 260), rng.in(-900, -420), 0, rng.in(-8, 8)}); }
        else say("There. Better.");
        save.skin = i; write_save();
    }
    for (auto& c : flying) { c.t += ui_dt; c.vy += 1900 * ui_dt; c.x += c.vx * ui_dt; c.y += c.vy * ui_dt; size_t st = ui.size(); coin(c.x, c.y, 9); ui_xform(st, c.x, c.y, 1, c.t * c.spin, clampf(2 - c.t * 1.5f, 0, 1)); }
    std::erase_if(flying, [](const Fly& c) { return c.t > 1.4f; });
}
static void page_shop(float t) {
    Shop& sh = shop;
    static int last_shelf = -1, stamp_shelf = -1, stamp_item = -1, hovered = -1; static float shelf_t = 0, stamp_t = 9;
    if (sh.shelf != last_shelf) { last_shelf = sh.shelf; shelf_t = 0; audio::play(audio::CHIPS, 0.5f); }
    shelf_t += ui_dt; stamp_t += ui_dt;
    int deal_shelf, deal_item; deal_of_day(deal_shelf, deal_item);
    static const char* SHELVES[7] = {"Fighters", "Colours", "Trails", "Finishers", "Victories", "Drip", "Armory"};
    struct { const char* const* names; const int* cost; int n; int* own; int* worn; } s[6] = {{FIGHTERS, FIGHTER_COST, FIGHTER_COUNT, &save.fighters, &save.style}, {PAINT_NAMES, PAINT_COST, PAINT_COUNT, &save.paints, &save.paint}, {TRAILS, RIBBON_COST, TRAIL_COUNT, &save.ribbons, &save.trail},
        {FINISHERS, FINISH_COST, FINISHER_COUNT, &save.finishers, &save.finisher}, {VICTORIES, VICTORY_COST, VICTORY_COUNT, &save.victories, &save.victory}, {AURAS, AURA_COST, AURA_COUNT, &save.auras, &save.aura}};
    auto look_at = [&](int i) { // picking something off the shelf
        sh.pick[sh.shelf] = i;
        if (sh.shelf == 3) { Corpse q{}; q.finisher = i; q.p = SHOP_AT + FITTING; q.paint = PAINTS[save.paint]; finish(q); }
        const bool own = *s[sh.shelf].own >> i & 1; const int short_ = s[sh.shelf].cost[i] - save.coins;
        static const char* PITCH[4] = {"That one wins fights before they start.", "Suits you. Obviously.", "Good eye. Not many people pick that.", "Take it. Nobody else is wearing it tonight."};
        say(own ? "That's already yours." : short_ > 0 ? "You're " + thousands(short_) + " coins short. Go hit somebody." : PITCH[(i + sh.shelf) % 4]);
    };
    auto icon = [&](int shelf_, int i, float cx, float cy) { // what each thing looks like on its card: all drawn by the game, effects running
        static const int FIRST[6] = {PIC_FACE, PIC_PAINT, PIC_TRAIL, PIC_FINISH, PIC_WIN, PIC_AURA};
        const float z = shelf_ == 0 ? 76 : 92;
        ui_image(cx - z / 2, cy - z / 2 - (shelf_ ? 6 : 0), z, z, FIRST[std::clamp(shelf_, 0, 5)] + i);
    };
    auto keeper = [&] { // whoever minds the shop
    // Whoever minds the shop
        ui_rect(500, VH - 84, VW - 548, 64, {0.05f, 0.045f, 0.06f, 0.92f}); ui_rect(500, VH - 84, 3, 64, {1, 0.72f, 0.25f});
        ui_image(508, VH - 112, 92, 92, PIC_KEEPER);
        const int said = std::min((int)sh.says.size(), int(sh.talk * 34)); static int heard = 0;
        if (said < heard) heard = 0;
        if (said > heard + 2) { heard = said; if (said < (int)sh.says.size()) audio::play(audio::FLAP, 0.5f, rng.in(0.55f, 0.8f)); }
        ink(SMALL, 612, VH - 76, 13, "Morrow, shopkeeper", {1, 0.78f, 0.4f}); ink(SMALL, 612, VH - 54, 19, sh.says.substr(0, said), WHITE);
    };
    size_t from = ui.size();
    for (int i = 0; i < 7; i++) if (chip("shelf" + std::to_string(i), 48 + (i % 4) * 106.f, 112 + (i / 4) * 40.f, 100, SHELVES[i], sh.shelf == i)) sh.shelf = i;
    reveal(from, t, 0);
    if (sh.shelf == 6) { page_armory(t, shelf_t); keeper(); return; }
    auto& q = s[sh.shelf];
    for (int i = 0; i < q.n; i++) { // what's on this shelf
        from = ui.size();
        const bool own = *q.own >> i & 1, on = own && *q.worn == i, held = sh.pick[sh.shelf] == i;
        const float x = 48 + (i % 3) * 142.f, y = 200 + (i / 3) * 118.f, w = 134, h = 110;
        const bool over = hover(x, y, w, h);
        if (over && hovered != sh.shelf * 20 + i) { hovered = sh.shelf * 20 + i; audio::play(audio::HOVER, 0.3f); }
        float a = warmth("card" + std::to_string(sh.shelf * 20 + i), over), m = warmth("held" + std::to_string(sh.shelf * 20 + i), held);
        const int price = shop_price(sh.shelf, i, q.cost[i]); const bool deal = sh.shelf == deal_shelf && i == deal_item;
        ui_rect(x, y, w, h, {0.05f, 0.045f, 0.06f, 0.78f + 0.1f * a}); ui_grad(x, y, w, h, fade(ACCENT, 0), fade(ACCENT, 0.10f * m), false);
        if (m > 0.02f) { ui_rect(x, y, w, 2, fade(ACCENT, m)); ui_rect(x, y + h - 2, w, 2, fade(ACCENT, m)); ui_rect(x, y, 2, h, fade(ACCENT, m)); ui_rect(x + w - 2, y, 2, h, fade(ACCENT, m)); }
        const float cx = x + w / 2, cy = y + 40 - 3 * a;
        icon(sh.shelf, i, cx, cy);
        { float sweep = fmodf(g.time * 0.35f + i * 0.07f, 1.6f) * (w + 120) - 60; ui_tri(x + sweep, y, x + sweep + 26, y, x + sweep - 14, y + h, {1, 1, 1, 0.05f}); ui_tri(x + sweep + 26, y, x + sweep + 12, y + h, x + sweep - 14, y + h, {1, 1, 1, 0.05f}); } // light catching the card
        if (!own) ui_rect(x, y, w, h, {0, 0, 0, 0.12f * (1 - a)});
        ink(SMALL, x + 10, y + h - 37, 15, q.names[i], on ? ACCENT : WHITE);
        if (own) ink(SMALL, x + 10, y + h - 20, 13, on ? "Wearing it" : "Yours", on ? ACCENT : SOFT); else { coin(x + 16, y + h - 12, 6); ink(SMALL, x + 27, y + h - 20, 13, thousands(price), save.coins >= price ? WHITE : Col{1, 0.45f, 0.4f}); if (deal) { float ox = x + 34 + text_w(SMALL, 13, thousands(price)); ink(SMALL, ox, y + h - 20, 12, thousands(q.cost[i]), SOFT); ui_rect(ox - 1, y + h - 12, text_w(SMALL, 12, thousands(q.cost[i])) + 2, 1.5f, SOFT); } }
        if (deal && !own) sticker(x + w - 62, y - 8, "-30%", {1, 0.78f, 0.24f}, 0.1f);
        if (stamp_shelf == sh.shelf && stamp_item == i && stamp_t < 2.5f) { size_t st = ui.size(); const float k = 1 - bounce(stamp_t * 1.4f) + 1; ui_rect(cx - 46, y + 30, 92, 36, fade(DANGER, 0.9f)); ink(BIG, cx, y + 34, 26, "SOLD", WHITE, 1); ui_xform(st, cx, y + 48, k, -0.2f, smooth(2.5f, 2.0f, stamp_t)); }
        reveal(from, t, 1 + i / 3, 0);
        ui_xform(from, cx, y + h / 2, lerpf(0.82f, 1, bounce(std::max(0.f, shelf_t - i * 0.035f))), 0, smooth(0, 0.12f, shelf_t - i * 0.035f)); // cards pop in when you change shelf
        if (clicked(over)) look_at(i);
    }
    if (sh.shelf == 0) for (int i = 0; i < FIGHTER_COUNT; i++) { // price tags on the plinths, and you can click whoever is standing there
        float px, py, hx, hy;
        if (!to_screen(SHOP_AT + plinth(i) + V3{0, -0.18f, 0.7f}, px, py) || !to_screen(SHOP_AT + plinth(i) + V3{0, 1.85f, 0}, hx, hy) || px < 560 || px > VW - 40) continue;
        const bool own = save.fighters >> i & 1, over = hover(px - 62, hy, 124, py - hy);
        float a = warmth("stand" + std::to_string(i), over || sh.pick[0] == i);
        std::string tag = own ? save.style == i ? "Wearing it" : "Yours" : thousands(FIGHTER_COST[i]);
        ui_rect(px - 48, py - 13, 96, 26, {0.96f, 0.93f, 0.86f, 0.75f + 0.25f * a}); if (!own) coin(px - 34, py, 7); ink(SMALL, px + (own ? 0 : 8), py - 9, 15, tag, LINE, 1);
        if (mx / W * VW > 480 && my / H * VH < 520 && clicked(over)) look_at(i);
    }
    // The till: what you are holding, and the button
    const int i = std::clamp(sh.pick[sh.shelf], 0, q.n - 1);
    const int price = shop_price(sh.shelf, i, q.cost[i]);
    const bool own = *q.own >> i & 1, on = own && *q.worn == i, can = save.coins >= price;
    ui_grad(VW * 0.45f, VH - 300, VW * 0.55f, 300, {0.02f, 0.02f, 0.03f, 0}, {0.02f, 0.02f, 0.03f, 0.9f}, false);
    if (sh.shelf == 0) ink(SMALL, VW - 48, 462, 14, FIGHTER_WHY[i], SOFT, 2); // why it's called that
    ink(BIG, VW - 48, 486, 44, up(q.names[i]), WHITE, 2);
    if (own) ink(SMALL, VW - 48, 538, 17, on ? "Wearing it" : "Yours already", SOFT, 2); else { std::string c = thousands(price) + " coins"; ink(SMALL, VW - 48, 538, 18, c, can ? ACCENT : Col{1, 0.45f, 0.4f}, 2); coin(VW - 62 - text_w(SMALL, 18, c), 548, 8); }
    if (big_button("till", VW - 298, 568, 250, 58, on ? "WEARING" : own ? "WEAR IT" : can ? "BUY" : "NOT ENOUGH", 28, ACCENT, !on && (own || can))) {
        if (!own) {
            save.coins -= price; *q.own |= 1 << i; audio::play(audio::CASH, 0.9f); audio::play(audio::COINS, 0.8f); sh.cheer = 0; stamp_shelf = sh.shelf; stamp_item = i; stamp_t = 0;
            for (int k = 0; k < 28; k++) flying.push_back({VW - 173 + rng.in(-90, 90), 590, rng.in(-260, 260), rng.in(-900, -420), 0, rng.in(-8, 8)}); static const char* SOLD[3] = {"Sold. No refunds, no rewinds.", "Pleasure doing business.", "Wear it like you've earned it. You did."}; say(SOLD[save.coins % 3]); } else say("There. Better.");
        *q.worn = i; write_save();
    }
    // Today's deal, on a board by the till
    {
        const auto& d = s[deal_shelf]; const bool have = *d.own >> deal_item & 1, over = hover(VW - 298, 330, 250, 132);
        const float a = warmth("dealb", over), dy = sinf(g.time * 1.3f) * 2 - 4 * a;
        size_t st = ui.size();
        ui_rect(VW - 294, 336 + dy, 250, 132, {0, 0, 0, 0.35f}); ui_rect(VW - 298, 330 + dy, 250, 132, {0.12f, 0.1f, 0.09f, 0.95f}); ui_rect(VW - 298, 330 + dy, 250, 26, {1, 0.78f, 0.24f});
        ink(BIG, VW - 286, 333 + dy, 19, "TODAY'S DEAL", LINE);
        icon(deal_shelf, deal_item, VW - 240, 408 + dy);
        ink(BIG, VW - 180, 370 + dy, 22, up(d.names[deal_item]), WHITE);
        if (have) ink(SMALL, VW - 180, 400 + dy, 15, "You got it", ACCENT);
        else { coin(VW - 172, 410 + dy, 7); ink(SMALL, VW - 160, 400 + dy, 17, thousands(d.cost[deal_item] * 7 / 10), ACCENT); ink(SMALL, VW - 160, 424 + dy, 13, "was " + thousands(d.cost[deal_item]), SOFT); }
        ui_xform(st, VW - 173, 396, 1, -0.025f);
        if (clicked(over)) { sh.shelf = deal_shelf; look_at(deal_item); }
    }
    // Coins in the air
    for (auto& c : flying) { c.t += ui_dt; c.vy += 1900 * ui_dt; c.x += c.vx * ui_dt; c.y += c.vy * ui_dt; size_t st = ui.size(); coin(c.x, c.y, 9); ui_xform(st, c.x, c.y, 1, c.t * c.spin, clampf(2 - c.t * 1.5f, 0, 1)); }
    std::erase_if(flying, [](const Fly& c) { return c.t > 1.4f; });
    keeper();
}
static void page_gloves(float t) {
    const Glove& k = GLOVES[save.glove];
    size_t from = ui.size();
    ink(BIG, 48, 166, 56, up(GLOVE_NAMES[save.glove]), WHITE); ink(SMALL, 50, 232, 18, GLOVE_FEEL[save.glove], SOFT);
    std::string s = GLOVE_SMASH[save.glove]; size_t cut = s.size() > 46 ? s.rfind(' ', 46) : s.size();
    ink(SMALL, 50, 262, 17, s.substr(0, cut), ACCENT); if (cut < s.size()) ink(SMALL, 50, 284, 17, s.substr(cut + 1), ACCENT);
    static const int NEXT[4] = {50, 250, 1000, 1000}; static const char* RANK[4] = {"New", "Bronze", "Silver", "Gold"};
    int n = save.with[save.glove], r = n >= 1000 ? 3 : n >= 250 ? 2 : n >= 50 ? 1 : 0;
    ink(SMALL, 50, 330, 15, std::string(RANK[r]) + " mastery, " + thousands(n) + (n == 1 ? " kill" : " kills"), SOFT); meter(50, 356, 240, float(n) / NEXT[r]);
    reveal(from, t, 0);
    const struct { const char* n; float f; } st[4] = {{"Damage", k.smash / 60}, {"Speed", 0.24f / k.gap}, {"Shove", k.knock / 1.7f}, {"Time stolen", k.steal / 5}};
    for (int i = 0; i < 4; i++) {
        from = ui.size();
        float x = VW - 328, y = 186 + i * 50.f, &f = warm[std::string("bar") + st[i].n];
        f = lerpf(f, st[i].f, ease(9, ui_dt)); // bars glide to the new glove
        ink(SMALL, x, y, 15, st[i].n, SOFT); meter(x, y + 24, 280, f);
        reveal(from, t, i + 1, 26);
    }
    { // your skins: click one to wear it on every glove
        from = ui.size();
        ink(SMALL, 50, 394, 14, "SKIN", SOFT);
        int n = 0;
        for (int i = 0; i < SKIN_COUNT; i++) if (save.skins >> i & 1) {
            const float x = 50 + (n % 6) * 62.f, y = 418 + (n / 6) * 62.f; n++;
            const bool on = save.skin == i, over = hover(x, y, 56, 56); const float a = warmth("lock" + std::to_string(i), over || on);
            ui_rect(x, y, 56, 56, {0.05f, 0.05f, 0.06f, 0.8f}); ui_rect(x, y + 53, 56, 3, fade(TIER_COL[SKINS[i].tier], 0.4f + 0.6f * a));
            ui_image(x - 4, y - 6, 64, 64, PIC_SKIN + i, 0.6f + 0.4f * a);
            if (over) ink(SMALL, 50, 546, 14, std::string(SKINS[i].name) + "  -  " + TIER_NAMES[SKINS[i].tier], TIER_COL[SKINS[i].tier]);
            if (clicked(over)) { save.skin = i; write_save(); g.show_off = 0; }
        }
        if (n <= 1) ink(SMALL, 50, 490, 13, "More skins in the shop's Armory. New stock every day.", SOFT);
        reveal(from, t, 1);
    }
    for (int i = 0; i < 4; i++) {
        from = ui.size();
        bool mine = save.glove == i, over = hover(VW / 2 - 300 + i * 152.f, 552, 144, 128);
        float a = warmth("glove" + std::to_string(i), over), m = warmth("gloved" + std::to_string(i), mine, 13), x = VW / 2 - 300 + i * 152.f, y = 552 - 8 * a;
        ui_rect(x, y, 144, 128, {0.04f, 0.04f, 0.05f, 0.5f + 0.3f * m}); ui_rect(x + 72 - 72 * m, y + 125, 144 * m, 3, ACCENT);
        float z = 92 + 10 * std::max(a, m);
        ui_image(x + 72 - z / 2, y + 52 - z / 2, z, z, i);
        ink(SMALL, x + 72, y + 98, 16, GLOVE_NAMES[i], blend(SOFT, WHITE, std::max(a, m)), 1);
        reveal(from, t, i + 1, 0);
        if (clicked(over)) { save.glove = i; write_save(); g.show_off = 0; }
    }
}
// --- friends: host a room with a name and a password, or find a friend's rooms by their name ---------------
static std::string room_name, room_pass, find_who, join_pass;
static std::vector<std::pair<net::Here, sockaddr_in>> found_rooms;
static int chosen_room = -1; // in found_rooms, or 1000 + a room on your network
static bool room_asked = false, room_going = false;
static void map_cards(float x, float y, float t);
static void host_room() { // called by the Host button
    std::string title = room_name.empty() ? online_name() + "'s room" : room_name;
    if (rude(title)) { net_note = "That room name isn't allowed."; return; }
    searching = -1; ranked = false;
    next_room = title.substr(0, 23); next_key = net::room_key(room_pass, next_room.c_str());
    host_match();
}
static void page_friends(float t) {
    const float lx = 48, lw = 520, rx = VW - 640, rw = 592;
    size_t from = ui.size();
    // Host
    ink(SMALL, lx, 214, 14, "HOST A ROOM", SOFT);
    text_box("rname", lx, 236, lw, room_name, 22, (online_name() + "'s room").c_str(), false, false, true);
    text_box("rpass", lx, 284, lw, room_pass, 16, "Password (leave empty for anyone)", false, true);
    float y = 336;
    for (int i = 0; i < MODE_PICKS; i++) if (row("fm" + std::to_string(i), lx, y, lw, MODES[i].name, i == featured_mode() ? "+50% coins today" : "", save.mode == i, 32)) { save.mode = i; write_save(); }
    map_cards(lx, y + 8, t);
    if (big_button("hostr", lx, 618, lw, 56, room_pass.empty() ? "HOST ROOM" : "HOST LOCKED ROOM", 24)) { host_room(); return; }
    reveal(from, t, 1);
    // Find
    from = ui.size();
    ink(SMALL, rx, 214, 14, "FIND A FRIEND'S ROOM", SOFT);
    text_box("fwho", rx, 236, rw - 130, find_who, 15, "Your friend's name", false);
    const bool can = find_who.size() >= 2;
    if (button("fgo", rx + rw - 118, 236, 118, 38, "Search", 17, true, can) || (can && typing == "fwho" && hit[VK_RETURN])) {
        found_rooms.clear(); chosen_room = -1; room_asked = true; typing.clear();
        if (!save.server.empty()) guest.ask_rooms(save.server.c_str(), find_who.c_str(), now());
    }
    for (size_t k = 0, x = 0; k < friends::list.size() && x < 5; k++, x++) if (chip("fq" + std::to_string(k), rx + x * 118.f, 280, 112, friends::list[k], find_who == friends::list[k])) { // your friends, one click away
        find_who = friends::list[k]; found_rooms.clear(); chosen_room = -1; room_asked = true; if (!save.server.empty()) guest.ask_rooms(save.server.c_str(), find_who.c_str(), now()); }
    if (room_asked && !save.server.empty() && !room_going) guest.rooms_heard(found_rooms);
    { static float waited = 0; // on our way to a friend's room through the match server
        if (!room_going) waited = 0; else if (guest.seeking && guest.found(now())) { room_going = false; become_guest(); } else if ((waited += ui_dt) > 6) { room_going = false; guest.close(); net_note = "Couldn't reach that room. Is it still open?"; } }
    // Results: from the match server, and from your own network
    std::vector<std::pair<net::Here, std::string>> list; // room, where (an address, or "" for the server's)
    for (auto& r : found_rooms) list.push_back({r.first, ""});
    for (auto& it : finder.games) if (it.what.tier < 0 && (find_who.empty() || net::same_name(it.what.name, find_who.c_str()))) list.push_back({it.what, it.ip});
    y = friends::list.empty() ? 290.f : 324.f;
    if (list.empty()) para(rx, y, 14, rw, room_asked ? (save.server.empty() ? "No rooms by that name on your network. To find friends anywhere, set a match server below." : "No rooms by that name yet. They have to be hosting, and have Friends can find my rooms switched on.") : "Rooms on your network show up here. Search a name to find a friend's.", SOFT);
    for (size_t k = 0; k < list.size() && k < 6; k++) {
        const auto& h = list[k].first; const int id = list[k].second.empty() ? int(k) : 1000 + int(k);
        const std::string title = *h.room ? std::string(h.room) : std::string(h.name) + "'s room";
        if (row("room" + std::to_string(k), rx, y, rw, (h.locked ? "[locked]  " : "") + title, std::string(h.name) + "   " + MODES[h.mode].name + "   " + std::to_string(h.people) + "/8", chosen_room == id, 40)) { chosen_room = id; join_pass.clear(); if (h.locked) typing = "jpass"; }
    }
    // Joining the chosen one
    for (size_t k = 0; k < list.size(); k++) {
        const int id = list[k].second.empty() ? int(k) : 1000 + int(k);
        if (id != chosen_room) continue;
        const auto& h = list[k].first; y += 8;
        if (h.locked) text_box("jpass", rx, y, rw - 130, join_pass, 16, "Password", false, true);
        if (button("jgo", rx + rw - 118, y, 118, 38, "Join", 17, true, online == OFFLINE) || (typing == "jpass" && hit[VK_RETURN])) {
            const uint32_t key = net::room_key(join_pass, h.room);
            searching = -1;
            if (list[k].second.empty()) { guest.key = key; guest.pick_room(found_rooms[k].second, now()); room_going = true; net_note = "Joining..."; }
            else { guest.close(); join_match(list[k].second, key); }
        }
        y += 50;
    }
    reveal(from, t, 2, 26);
    // The match server and plain addresses, for when nothing else works
    static std::string address;
    ink(SMALL, rx, 560, 14, "MATCH SERVER", SOFT); text_box("server", rx + 130, 552, 200, save.server, 15, "none: this network only", true);
    ink(SMALL, rx, 606, 14, "JOIN BY ADDRESS", SOFT); text_box("address", rx + 130, 598, 200, address, 15, "192.168.1.20", true);
    if (button("join", rx + 344, 598, rw - 344, 38, "Join", 17, false, online == OFFLINE)) { searching = -1; guest.close(); join_match(address, net::room_key(join_pass, "")); }
    ink(SMALL, rx, 648, 13, "Your address: " + net_address + ". To host over the internet, forward UDP port 27020.", SOFT);
    if (!net_note.empty()) ink(SMALL, lx, 682, 16, net_note, ACCENT);
}
// --- progress: your level, your numbers, and the titles you can earn ------------------------------
static void page_progress(float t) {
    size_t from = ui.size();
    float f; const int l = level(&f);
    const int need = (2 * l - 1) * 60, have = int(f * need);
    reveal(from, t, 0);
    from = ui.size(); // your level, as a big block
    card_back(48, 210, 300, 150, 0.5f, ACCENT);
    ink(SMALL, 68, 226, 13, "LEVEL", ACCENT); ink(BIG, 66, 240, 72, std::to_string(l), WHITE);
    meter(68, 330, 260, f); ink(SMALL, 328, 312, 13, thousands(need - have) + " xp to go", SOFT, 2);
    reveal(from, t, 1);
    const struct { const char* n; std::string v; } st[6] = {{"KILLS", thousands(save.kills)}, {"DEATHS", thousands(save.deaths)}, {"MATCHES", thousands(save.games)}, {"WINS", thousands(save.wins)}, {"BEST MATCH", thousands(save.best)}, {"BEST RUN", thousands(save.streak)}};
    for (int i = 0; i < 6; i++) {
        from = ui.size();
        const float x = 364 + (i % 3) * 196.f, y = 210 + (i / 3) * 79.f;
        card_back(x, y, 184, 71, 0, WHITE);
        ink(BIG, x + 14, y + 8, 30, st[i].v, WHITE); ink(SMALL, x + 14, y + 46, 12, st[i].n, SOFT);
        reveal(from, t, 1 + i / 3, 26);
    }
    ink(SMALL, 48, 384, 14, "TITLES", SOFT);
    for (int i = 0; i < FEAT_COUNT; i++) {
        from = ui.size();
        const float x = 48 + (i % 4) * ((VW - 96 + 12) / 4), y = 408 + (i / 4) * 92.f, w = (VW - 96 + 12) / 4 - 12;
        const bool done = earned(i), worn = save.title == i + 1, over = done && hover(x, y, w, 80);
        const float a = warmth("feat" + std::to_string(i), over);
        card_back(x, y - 4 * a, w, 80, a + (worn ? 0.6f : 0), done ? Col{1, 0.78f, 0.28f} : WHITE);
        medal(x + 24, y + 22 - 4 * a, 11, done ? Col{1, 0.78f, 0.28f} : Col{0.32f, 0.33f, 0.37f});
        ink(BIG, x + 46, y + 8 - 4 * a, 20, up(FEATS[i].name), done ? WHITE : SOFT);
        ink(SMALL, x + 46, y + 34 - 4 * a, 13, worn ? "Your title" : done ? "Click to wear" : FEATS[i].what, worn ? ACCENT : SOFT);
        meter(x + 14, y + 62 - 4 * a, w - 28, float(*FEATS[i].have) / FEATS[i].need, done ? Col{1, 0.78f, 0.28f} : Col{1, 1, 1, 0.5f});
        if (worn) sticker(x + w - 70, y - 10, "WORN", ACCENT, 0.07f);
        reveal(from, t, 2 + i / 4, 0);
        if (clicked(over)) { save.title = worn ? 0 : i + 1; write_save(); }
    }
}

// --- settings: four short lists instead of one long one, and the controls -------------------------
static int settings_tab = 0, listen_act = -1, listen_slot = 0; // listen_act: the action waiting for a new key
static float listen_t;
static void keycap(float x, float y, const std::string& k) { // a key, drawn like one
    const float w = std::max(34.f, text_w(SMALL, 14, k) + 18);
    ui_rect(x, y + 3, w, 30, {0, 0, 0, 0.5f}); ui_rect(x, y, w, 30, {0.92f, 0.9f, 0.85f}); ui_rect(x, y + 25, w, 5, {0.72f, 0.7f, 0.66f});
    ink(SMALL, x + w / 2, y + 6, 14, k, LINE, 1);
}
static void page_settings(float t) {
    size_t from = ui.size();
    ink(BIG, 48, 112, 48, "SETTINGS", WHITE);
    static const char* TABS[4] = {"Game", "Video", "Sound", "Controls"};
    for (int i = 0; i < 4; i++) if (chip("st" + std::to_string(i), 48 + i * 112.f, 174, 106, TABS[i], settings_tab == i)) { settings_tab = i; listen_act = -1; }
    reveal(from, t, 0);
    from = ui.size();
    const float x = 48, w = 560; float y = 232;
    auto flip = [&](const char* id, const char* name, int& v) { bool c = row(id, x, y, w, name, v ? "On" : "Off", v != 0, 44); if (c) { v = !v; write_save(); } return c; };
    auto pct = [](float v) { return std::to_string(int(v * 100 + 0.5f)) + "%"; };
    if (settings_tab == 0) {
        slider("s5", x, y, w, "Mouse speed", save.sens, 0.2f, 3, pct(save.sens)); slider("s6", x, y, w, "Field of view", save.fov, 80, 125, std::to_string(int(save.fov + 0.5f)));
        slider("s7", x, y, w, "Camera lean", save.tilt, 0, 1.5f, pct(save.tilt)); slider("s9", x, y, w, "Screen shake", save.shake, 0, 1, pct(save.shake));
        flip("s10", "Hints while you play", save.hints); flip("s3", "Show keys on screen", save.keys);
    } else if (settings_tab == 1) { // display on the left, how it looks on the right
        auto pick = [&](const char* id, float px, float pw, const char* name, int& v, int n, const std::string& shown) { bool c = row(id, px, y, pw, name, shown, false, 44); if (c) { v = (v + 1) % n; write_save(); } return c; };
        ink(SMALL, x, y, 14, "DISPLAY", SOFT); y += 24;
        if (pick("v0", x, w, "Display mode", save.full, 2, save.full ? "Fullscreen" : "Window")) set_fullscreen(save.full);
        if (pick("v1", x, w, "Window size", save.win, 5, save.win ? std::to_string(WIN_SIZES[save.win][0]) + " x " + std::to_string(WIN_SIZES[save.win][1]) : "Fit the screen") && !save.full) set_fullscreen(false);
        slider("v2", x, y, w, "Render resolution", save.scale, 0.5f, 1, std::to_string(int(W * roundf(save.scale * 20) / 20)) + " x " + std::to_string(int(H * roundf(save.scale * 20) / 20)));
        if (pick("v3", x, w, "VSync", save.vsync, 2, save.vsync ? "On" : "Off")) apply_vsync();
        pick("v4", x, w, "Frame limit", save.cap, 6, save.vsync ? "Set by VSync" : save.cap ? std::to_string(FRAME_CAPS[save.cap]) + " fps" : "None");
        pick("v5", x, w, "Show frame rate", save.show_fps, 2, save.show_fps ? "On" : "Off");
        para(x, y + 12, 14, w, "F11 or Alt+Enter switches between fullscreen and a window at any time. Turn VSync off to use the frame limit.", SOFT);
        const float gx = 660, gw = VW - 48 - gx; y = 232;
        ink(SMALL, gx, y, 14, "GRAPHICS", SOFT); y += 24;
        const int q = preset_now();
        if (row("v6", gx, y, gw, "Quality", q < 0 ? "Custom" : QUALITY[q], false, 44)) { graphics_preset(q < 0 ? 2 : (q + 1) % 3); write_save(); }
        static const char* AA[4] = {"Off", "2x", "4x", "8x"}, *LEVEL[4] = {"Off", "Low", "Medium", "High"};
        pick("v7", gx, gw, "Anti-aliasing", save.aa, 4, AA[save.aa]);
        pick("v8", gx, gw, "Shadows", save.shadows, 4, LEVEL[save.shadows]);
        pick("v9", gx, gw, "Glow", save.glow, 2, save.glow ? "On" : "Off");
        pick("v10", gx, gw, "Sun rays", save.sunrays, 2, save.sunrays ? "On" : "Off");
        slider("s0", gx, y, gw, "Speed effects", save.fx, 0, 1, pct(save.fx));
        slider("v11", gx, y, gw, "Brightness", save.bright, 0.7f, 1.3f, pct(save.bright));
    } else if (settings_tab == 2) {
        slider("s4", x, y, w, "Volume", save.volume, 0, 1, pct(save.volume)); slider("s8", x, y, w, "Music", save.music, 0, 1, pct(save.music));
        static int songs = -1;
        if (songs < 0 && save.own_music) songs = (int)audio::mine.size();
        if (row("s11", x, y, w, "Play your own music", save.own_music ? (songs > 0 ? std::to_string(songs) + (songs == 1 ? " song" : " songs") : "No songs found") : "Off", save.own_music != 0, 44)) {
            save.own_music = !save.own_music; write_save();
            songs = save.own_music ? audio::load_mine(music_dir()) : -1; audio::use_mine = save.own_music != 0;
        }
        y += 10;
        if (button("s12", x, y, 270, 42, "Open your music folder", 17, false)) { if (!testing) ShellExecuteW(nullptr, L"open", music_dir().c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
        if (button("s13", x + 290, y, 270, 42, "Look for new songs", 17, false)) { songs = audio::load_mine(music_dir()); audio::use_mine = save.own_music != 0; }
        para(x, y + 58, 14, w, "Put .mp3 or .ogg files in the folder, then turn this on. They play in turn in the menus and in matches. The shop and the last 45 seconds keep their own music.", SOFT);
    } else {
        if (listen_act >= 0) { // waiting for the new key: Esc gives up, Backspace empties the slot
            listen_t += ui_dt;
            for (int k = 1; k < 256 && listen_t > 0.15f; k++) if (hit[k]) {
                if (k != VK_ESCAPE) set_key(listen_act, listen_slot, k == VK_BACK ? 0 : k);
                listen_act = -1; mouse_hit = false; hit[k] = false; write_save(); audio::play(audio::CLICK, 0.5f); break;
            }
        }
        ink(SMALL, x, y, 14, "CLICK A KEY TO CHANGE IT", SOFT); y += 24;
        for (int a = 0; a < ACTS; a++) {
            const bool over_row = hover(x, y, w, 33);
            if (over_row) ui_rect(x, y, w, 33, {1, 1, 1, 0.04f});
            ink(SMALL, x + 12, y + 7, 16, ACT_NAME[a], WHITE);
            for (int k = 0; k < 2; k++) {
                const float kx = x + w - 286 + k * 144;
                const bool here = listen_act == a && listen_slot == k, over = hover(kx, y + 3, 136, 27);
                const float glow_ = warmth("key" + std::to_string(a * 2 + k), over || here);
                ui_rect(kx, y + 3, 136, 27, here ? fade(ACCENT, 0.35f + 0.2f * sinf(g.time * 8)) : Col{1, 1, 1, 0.07f + 0.1f * glow_});
                ink(SMALL, kx + 68, y + 8, 14, here ? "Press a key..." : key_name(save.bind[a][k]), here || save.bind[a][k] ? WHITE : SOFT, 1);
                if (clicked(over) && listen_act < 0) { listen_act = a; listen_slot = k; listen_t = 0; }
            }
            rule_(x, y + 33, w); y += 34;
        }
        y += 8;
        if (button("kreset", x, y, 200, 36, "Reset to defaults", 15, false)) { memcpy(save.bind, ACT_KEYS, sizeof save.bind); listen_act = -1; write_save(); }
        ink(SMALL, x + 216, y + 3, 13, "1 2 3 4: change gloves while you wait to spawn.", SOFT); ink(SMALL, x + 216, y + 19, 13, "Esc: pause.  F11: fullscreen.  Backspace empties a slot.", SOFT);
        static const char* SHOW[5] = {"Rush", "Dive kick", "Riser", "Ricochet", "Phase"}, *HOW_[5] = {"Click while sprinting", "Click while falling", "Click while sliding", "Click on a wall", "Click after a dash"};
        ink(SMALL, 660, 232, 14, "ATTACKS THAT COME OUT OF MOVING", SOFT);
        for (int i = 0; i < 5; i++) { const float px = 660 + (i % 3) * 196.f, py = 256 + (i / 3) * 216.f; card_back(px, py, 186, 204, 0, ACCENT); ui_image(px + 18, py + 2, 150, 150, PIC_MOVE + i); ink(BIG, px + 14, py + 146, 22, up(SHOW[i]), WHITE); ink(SMALL, px + 14, py + 176, 13, HOW_[i], ACCENT); }
    }
    reveal(from, t, 1);
}
static std::string score_text(int i) { return std::to_string(g.w.score(i)) + (g.w.timed() ? "s" : ""); }
static void score_rows(float x, float y, float w) {
    auto o = standings();
    for (int k = 0; k < (int)o.size(); k++) {
        const Player& p = g.w.pl[o[k]];
        float yy = y + k * 40.f;
        Col c = o[k] == ME ? ACCENT : WHITE;
        rule_(x, yy, w);
        ink(SMALL, x, yy + 10, 17, std::to_string(k + 1), {1, 1, 1, 0.45f}); ui_rect(x + 28, yy + 13, 4, 16, swatch(o[k])); ui_avatar(x + 38, yy + 5, 30, o[k]);
        ink(SMALL, x + 78, yy + 9, 19, shown_name(o[k]), c); ink(SMALL, x + w - 100, yy + 13, 13, STYLES_[p.form].name, TIER_COL[p.form_tier()], 2); ink(SMALL, x + w - 70, yy + 11, 16, std::to_string(p.deaths), {1, 1, 1, 0.4f}, 2); ink(SMALL, x + w, yy + 9, 19, score_text(o[k]), c, 2);
    }
}
#include "home.h"
static void draw_menus() {
    static State last = PLAY;
    static float open = 0, page_t = 0, line_x = 330, line_w = 40;
    if (g.state != last) { last = g.state; open = 0; g.tab = 0; g.page.clear(); typing.clear(); setup = SETUP_NONE; }
    open += ui_dt; page_t += ui_dt;
    if (g.state == MENU && account.empty()) { static float since = 0; static bool was = false; if (!was) since = 0; was = true; since += ui_dt; draw_sign_in(since); return; }
    if (g.state == MENU || g.state == PAUSE) {
        const bool menu = g.state == MENU;
        static const std::vector<std::string> HOME = {"Home", "Community", "Styles", "Shop", "Loadout", "Settings", "Profile"}, HALT = {"Resume", "Loadout", "Settings", "Leave match"};
        const auto& names = menu ? HOME : HALT;
        std::string page = !menu && !g.tab ? "" : names[g.tab];
        const bool staged = page == "Home" || page ==  "Loadout" || page == "Shop" || page == "Styles" || page == "Moves"; // the fighter has the middle to themselves
        float plain = warmth("plain", !staged && !page.empty(), 10);
        if (!menu) ui_rect(0, 0, VW, VH, {0.03f, 0.03f, 0.035f, 0.62f * smooth(0, 0.15f, open)});
        ui_grad(0, 0, VW * 0.5f, VH, {0.03f, 0.03f, 0.035f, page == "Shop" ? 0.35f : page == "Moves" ? 0.95f : 0.8f}, {0.03f, 0.03f, 0.035f, 0}, true); ui_grad(0, VH - 220, VW, 220, {0.03f, 0.03f, 0.035f, 0}, {0.03f, 0.03f, 0.035f, 0.75f}, false);
        float right = warmth("right", page == "Loadout" || page == "Styles", 10);
        if (right > 0.01f) ui_grad(VW * 0.62f, 84, VW * 0.38f, VH - 84, {0.03f, 0.03f, 0.035f, 0}, {0.03f, 0.03f, 0.035f, 0.85f * right}, true);
        if (plain > 0.01f) ui_rect(0, 84, page == "Community" || page == "Settings" || page == "Profile" ? VW : 680, VH - 84, {0.03f, 0.03f, 0.035f, 0.72f * plain});
        ui_rect(0, 0, VW, 84, {0.03f, 0.03f, 0.035f, 0.78f});
        if (page != "Home" || setup) logo(48, 32, 4.4f, 9, true);
        float x = 296, want_x = x, want_w = 40;
        int pick_ = -1;
        for (int i = 0; i < (int)names.size(); i++) {
            if (names[i] == "Profile") continue; // opened from your name, top right
            float w = text_w(SMALL, 17, names[i]);
            bool here = i == g.tab && (menu || i), over = hover(x - 10, 14, w + 20, 60);
            float a = warmth("nav" + names[i], over);
            ink(SMALL, x, 31 - 2 * a, 17, names[i], here ? WHITE : blend(SOFT, WHITE, a));
            if (here) { want_x = x; want_w = w; }
            if (clicked(over)) pick_ = i;
            x += w + 22;
        }
        radio_from = x + 8;
        line_x = lerpf(line_x, want_x, ease(16, ui_dt)); line_w = lerpf(line_w, want_w, ease(16, ui_dt)); // the underline glides between tabs
        if (menu || g.tab) ui_rect(line_x, 62, line_w, 3, ACCENT);
        int lv = level();
        if (menu) { // coins at the edge; beside them one chip with your name, level and rolls, which opens your profile
            const std::string cash = thousands(save.coins), sub = "Level " + std::to_string(lv) + (save.rolls ? "  -  " + std::to_string(save.rolls) + (save.rolls == 1 ? " roll" : " rolls") : "");
            const float cw = text_w(SMALL, 21, cash) + 26, cx_ = VW - 48 - cw;
            ink(SMALL, VW - 48, 28, 21, cash, WHITE, 2); coin(cx_ + 8, 41, 10);
            const float pw = std::max(text_w(SMALL, 16, save.name), text_w(SMALL, 12, sub)) + 50, px_ = cx_ - 22 - pw;
            const bool over = hover(px_, 16, pw, 52); const float a = warmth("profile", over);
            radio_to = px_ - 12;
            ui_rect(px_, 16, pw, 52, {1, 1, 1, 0.04f + 0.08f * a}); if (g.page == "Profile") ui_rect(px_, 66, pw, 2, ACCENT);
            ui_avatar(px_ + 8, 24, 28, avatar::MINE);
            ink(SMALL, px_ + 40, 22, 16, save.name, blend(SOFT, WHITE, 0.6f + 0.4f * a)); ink(SMALL, px_ + 40, 44, 12, sub, save.rolls ? ACCENT : SOFT);
            if (clicked(over)) pick_ = int(std::find(HOME.begin(), HOME.end(), "Profile") - HOME.begin());
        }
        if (!menu && (pick_ == 0 || (hit[VK_RETURN] && open > 0.2f))) { g.state = PLAY; capture(true); return; }
        if (!menu && pick_ == (int)names.size() - 1) { to_menu(); return; } // Leave match. Quitting the game is a button on Home.
        if (pick_ >= 0 && (reel.t < 0 || reel.t > REEL_TIME)) { g.tab = pick_; reel.t = -1; if (setup) close_setup(); }
        page = !menu && !g.tab ? "" : names[g.tab];
        if (page != g.page) { g.page = page; page_t = 0; typing.clear(); net_note.clear(); listen_act = -1; }
        if (setup == SETUP_FRIENDS && net_address.empty()) net_address = testing ? "192.168.1.20" : net::my_address();
        if ((setup == SETUP_FRIENDS || searching >= 0) && !testing) finder.look(now()); else finder.close();
        g.try_style = save.style; g.try_paint = save.paint;
        size_t from = ui.size();
        if (setup) draw_setup();
        else if (page == "Home") page_home(page_t); else if (page == "Community") page_community(page_t); else if (page == "Settings") page_settings(page_t); else if (page == "Profile") page_profile(page_t); else if (page == "Loadout") page_gloves(page_t); else if (page == "Shop") page_shop(page_t); else if (page == "Styles") page_styles(page_t);
        if (menu) draw_reel();
        if (!menu && page.empty()) { ink(BIG, VW / 2, 300, 44, "PAUSED", WHITE, 1); if (big_button("resume", VW / 2 - 140, 380, 280, 68, "KEEP FIGHTING", 28)) { g.state = PLAY; capture(true); } }
    }
    if (g.state == OVER) {
        const Player& me = g.w.pl[ME];
        const Mode& m = g.w.rule();
        const int win = g.w.winner;
        const bool won = win >= 0 && (win == ME || (m.teams && win % 2 == ME % 2));
        const std::string big = won ? "Victory" : win < 0 ? "Draw" : m.teams ? (win % 2 ? "Red wins" : "Blue wins") : shown_name(win) + " wins";
        if (g.over_page == 0) { // the podium: cards pop up under the top three, then on to the results
            const float t = g.state_t;
            ui_grad(0, 0, VW, 200, {0.03f, 0.03f, 0.035f, 0.8f * smooth(0, 0.4f, t)}, {0.03f, 0.03f, 0.035f, 0}, false);
            size_t from = ui.size();
            ink(BIG, VW / 2, 22, 80, up(big), won ? ACCENT : WHITE, 1);
            ui_xform(from, VW / 2, 66, lerpf(1.6f, 1, bounce(t * 1.2f)), 0, smooth(0, 0.15f, t));
            ink(SMALL, VW / 2, 116, 17, std::string(m.name) + " on " + MAP_NAMES[std::max(0, map_now)], SOFT, 1);
            static const char* PLACE[3] = {"1ST", "2ND", "3RD"};
            const Col MEDAL[3] = {{1, 0.78f, 0.28f}, {0.78f, 0.8f, 0.86f}, {0.85f, 0.52f, 0.3f}};
            const auto top = podium();
            for (int k = 0; k < 3; k++) {
                float sx, sy;
                if (!to_screen(podium_spot(k) - V3{0, PODIUM_H[k], 0}, sx, sy)) continue; // the foot of their block
                const float f = t - PODIUM_IN[k]; if (f < 0) continue;
                if (k >= (int)top.size()) break;
                const int who = top[k]; const float w = k ? 220.f : 260.f, h = k ? 92.f : 108.f, x = sx - w / 2, y = std::min(sy + 14, VH - h - 60);
                from = ui.size();
                card_back(x, y, w, h, who == ME ? 0.6f : 0, MEDAL[k]);
                ui_rect(x, y, w, 4, MEDAL[k]);
                ink(BIG, x + 16, y + 12, k ? 34 : 42, PLACE[k], MEDAL[k]);
                ui_avatar(x + w - 52, y + 14, 38, who);
                ink(SMALL, x + 16, y + h - 42, k ? 17 : 20, shown_name(who), who == ME ? ACCENT : WHITE);
                ink(SMALL, x + 16, y + h - 20, 13, score_text(who) + (g.w.timed() ? " taken" : " kills"), SOFT);
                ui_xform(from, sx, y + h / 2, lerpf(0.4f, 1, bounce(f * 1.4f)), (1 - smooth(0, 0.3f, f)) * (k == 1 ? -0.3f : 0.3f), smooth(0, 0.12f, f));
            }
            const float left = PODIUM_TIME - t;
            if (t > 1) ink(SMALL, VW / 2, VH - 40, 15, "Click for the full results", fade(WHITE, 0.45f + 0.25f * sinf(t * 4)), 1);
            meter(VW / 2 - 80, VH - 16, 160, 1 - std::max(0.f, left) / PODIUM_TIME, {1, 1, 1, 0.3f});
            if (left <= 0 || (t > 1 && (mouse_hit || hit[VK_RETURN] || hit[VK_SPACE]))) { g.over_page = 1; g.page_t = 0; mouse_hit = false; hit[VK_RETURN] = false; }
            return;
        }
        // The results, Halo style: everyone in one table, then your rewards and what's next
        const float t = g.page_t;
        ui_rect(0, 0, VW, VH, {0.03f, 0.03f, 0.035f, 0.86f * smooth(0, 0.3f, t)});
        size_t from = ui.size();
        ink(BIG, 48, 30, 64, up(big), won ? ACCENT : WHITE);
        { const int played = int(std::max(0.f, m.secs - g.w.left)); char b[24]; snprintf(b, sizeof b, "%d:%02d played", played / 60, played % 60);
          ink(SMALL, 52, 104, 17, std::string(m.name) + " on " + MAP_NAMES[std::max(0, map_now)] + "   -   " + b, SOFT); }
        reveal(from, t, 0);
        const float x0 = 48, x1 = VW - 48, tw = x1 - x0;
        struct Colm { const char* name; float at; };
        const Colm C[6] = {{g.w.timed() ? "TIME TAKEN" : "KILLS", tw - 470}, {"KILLS", tw - 375}, {"DEATHS", tw - 285}, {"BEST RUN", tw - 190}, {"OUT OF TIME", tw - 85}, {"", tw}};
        from = ui.size();
        ink(SMALL, x0 + 12, 146, 12, "PLAYER", SOFT);
        for (int c = 0; c < 5; c++) if (c || g.w.timed()) ink(SMALL, x0 + C[c].at, 146, 12, C[c].name, SOFT, 1);
        reveal(from, t - 0.1f, 0);
        auto o = podium();
        for (int k = 0; k < (int)o.size(); k++) {
            from = ui.size();
            const int i = o[k]; const Player& p = g.w.pl[i];
            const float y = 168 + k * 44.f;
            const Col c = i == ME ? ACCENT : WHITE;
            ui_rect(x0, y, tw, 40, i == ME ? fade(ACCENT, 0.12f) : Col{1, 1, 1, k % 2 ? 0.025f : 0.05f});
            ui_rect(x0, y, 4, 40, swatch(i));
            ink(BIG, x0 + 16, y + 4, 26, std::to_string(k + 1), k < 3 ? Col{1, 0.78f, 0.28f} : SOFT);
            ui_avatar(x0 + 52, y + 4, 32, i);
            ink(SMALL, x0 + 94, y + 9, 19, shown_name(i), c);
            ink(SMALL, x0 + 94 + text_w(SMALL, 19, shown_name(i)) + 12, y + 13, 13, STYLES_[p.form].name, TIER_COL[p.form_tier()]);
            const std::string v[5] = {score_text(i), std::to_string(p.kills), std::to_string(p.deaths), std::to_string(p.best_streak), std::to_string(p.timeouts)};
            for (int col_ = 0; col_ < 5; col_++) if (col_ || g.w.timed()) ink(SMALL, x0 + C[col_].at, y + 9, 19, v[col_], col_ ? WHITE : c, 1);
            reveal(from, t - 0.15f, k);
        }
        // you: level, coins, and the way out
        from = ui.size();
        const float by = 168 + 8 * 44.f + 16; // same place whatever the head count
        float f; const int lv = level(&f);
        ink(SMALL, x0, by, 15, "Level " + std::to_string(lv), SOFT); meter(x0, by + 26, 300, f * smooth(0.4f, 1.4f, t));
        ink(SMALL, x0 + 330, by, 15, "+" + thousands(with_bonus(me.kills * COINS_KILL) + with_bonus(won ? COINS_WIN : COINS_LOSS)) + " coins", ACCENT);
        bool again = false;
        if (online == GUEST) ink(SMALL, x1 - 520, by + 8, 17, "Waiting for the host...", SOFT); else again = big_button("again", x1 - 520, by - 6, 300, 60, "PLAY AGAIN", 26);
        const bool home = button("home", x1 - 200, by - 6, 200, 60, "Menu", 18, false);
        reveal(from, t - 0.5f, 0, 26);
        const bool ready = t > 0.6f;
        if (ready && online != GUEST && (again || hit[VK_RETURN])) return begin();
        if (ready && home) return to_menu();
    }
}

// --- in the match ------------------------------------------------------------------------
static void cap(float x, float y, float w, const std::string& s, bool down) {
    float d = down ? 3.f : 0;
    ui_round(x - 2.5f, y - 2.5f, w + 5, 36, 8, fade(LINE, 0.85f));
    ui_round(x, y + d, w, 28, 6, down ? YELLOW : fade(PAPER, 0.82f));
    float px = s.size() > 1 ? 13.f : 16.f;
    ink(SMALL, x + w / 2, y + 14 - px * 0.62f + d, px, s, LINE, 1);
}
static void draw_keys(float x, float y) { // x is the right edge
    const Input& c = g.in[ME];
    const float s = 34, gap = 6;
    float left = x - (s * 3 + gap * 2);
    cap(left + s + gap, y, s, act_key(A_FORWARD), c.z > 0.3f);
    cap(left, y + 38, s, act_key(A_LEFT), c.x < -0.3f); cap(left + s + gap, y + 38, s, act_key(A_BACK), c.z < -0.3f); cap(left + (s + gap) * 2, y + 38, s, act_key(A_RIGHT), c.x > 0.3f);
    cap(left - 50, y + 76, 50 - gap, act_key(A_SLIDE), c.slide); cap(left, y + 76, s * 3 + gap * 2, "", c.jump);
}
#include "hud.h"

// --- the radio: what's playing. In a match it slides up bottom left when a song starts; in the menus it lives in the top bar.
// With your own music, N or a click skips to the next song.
static void draw_radio() {
    static const char* TRACK[audio::LOOPS][2] = {{"", ""}, {"Electric City (part two)", "Tsorthan Grove"}, {"Final Hour", "isaiah658"}, {"", ""}, {"", ""}, {"8-bit Bossa", "Joth"}, {"Electric City (part one)", "Tsorthan Grove"}};
    const bool yours = audio::use_mine && !audio::mine.empty();
    std::string title, by; int key;
    if (yours) { const int k = audio::song_now; key = 1000 + audio::song_serial; title = k >= 0 && k < (int)audio::mine_names.size() ? audio::mine_names[k] : "..."; by = "Your music  -  " + std::to_string(std::max(0, k) + 1) + " of " + std::to_string(audio::mine.size()); }
    else { int best = -1; float most = 0.02f; for (int k : {audio::MENU_, audio::MUSIC, audio::RUSH, audio::SHOP}) if (audio::loop_goal[k] > most) { most = audio::loop_goal[k]; best = k; } if (best < 0) return; key = best; title = TRACK[best][0]; by = TRACK[best][1]; }
    static int shown = -1; static float since = 99;
    if (key != shown) { shown = key; since = 0; }
    since += ui_dt;
    if (yours && (hit['N'] && typing.empty())) { audio::skip_song = true; audio::play(audio::CLICK, 0.5f); }
    auto record = [&](float x, float y, float r) { // a spinning record
        disc(x, y, r, {0.05f, 0.05f, 0.06f}); for (float k : {0.85f, 0.7f, 0.55f}) ui_slice(x, y, r * k - 0.6f, r * k, 0, TAU, {1, 1, 1, 0.08f});
        disc(x, y, r * 0.32f, ACCENT); const float a = g.time * 4; ui_line(x, y, x + sinf(a) * r * 0.3f, y - cosf(a) * r * 0.3f, 2, LINE);
    };
    if (g.state == MENU) { // a little radio in the top bar, always there
        if (radio_to - radio_from < 120) return; // no room in a narrow window
        const float x = std::max(radio_from, radio_to - 196), y = 26;
        const bool over = hover(x - 6, 16, 190, 52);
        record(x + 14, y + 16, 14);
        ink(SMALL, x + 36, y + 2, 11, yours ? (over ? "CLICK FOR NEXT" : "YOUR RADIO") : "NOW PLAYING", over && yours ? ACCENT : SOFT);
        std::string t = title; while (t.size() > 3 && text_w(SMALL, 14, t) > 140) t = t.substr(0, t.size() - 4) + "...";
        ink(SMALL, x + 36, y + 18, 14, t, WHITE);
        if (yours && clicked(over)) audio::skip_song = true;
        return;
    }
    if (g.state != PLAY) return;
    const float in = smooth(0, 0.4f, since) * (1 - smooth(5.5f, 6.5f, since)); // up for six seconds
    if (in < 0.01f) return;
    size_t from = ui.size(); // one small line: a turning record, the song, who made it
    const std::string line = title + (by.empty() || yours ? "" : "  -  " + by);
    const float w = text_w(SMALL, 13, line) + 40, x = 24, y = VH - 44 + (1 - in) * 20;
    ui_rect(x, y, w, 24, {0.03f, 0.03f, 0.035f, 0.7f});
    record(x + 12, y + 12, 8);
    ink(SMALL, x + 26, y + 5, 13, line, SOFT);
    ui_xform(from, x, y + 12, 1, 0, in);
}
static void flush_ui();
static void draw_ui(float dt) {
    VW = VH * W / H;
    ui.clear();
    ui_dt = dt;
    if (g.state == PLAY) draw_hud();
    draw_menus();
    if (!account.empty()) draw_radio();
    static int frames = 0, fps = 0; static double since = now(); // the frame rate, counted over half a second
    frames++; if (now() - since >= 0.5) { fps = int(frames / (now() - since) + 0.5); frames = 0; since = now(); }
    if (save.show_fps) ink(SMALL, VW - 10, 4, 13, std::to_string(fps) + " fps", SOFT, 2);
    flush_ui();
}
static void flush_ui() {
    glBindFramebuffer(GL_FRAMEBUFFER, testing ? shot.fbo : 0);
    glViewport(0, 0, W, H);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(p_ui.id);
    glUniform4f(p_ui.A, VW, VH, 0, 0);
    glActiveTexture(GL_TEXTURE0 + 1); glBindTexture(GL_TEXTURE_2D, icons.tex);
    avatar::ensure(); glActiveTexture(GL_TEXTURE0 + 4); glBindTexture(GL_TEXTURE_2D, avatar::tex);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, font_tex);
    glBindVertexArray(vao_ui);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_ui);
    glBufferData(GL_ARRAY_BUFFER, ui.size() * sizeof(UiVtx), ui.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)ui.size());
    glDisable(GL_BLEND);
}
