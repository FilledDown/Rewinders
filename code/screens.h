// What's drawn over the game: the HUD, and menus made of toy blocks, train tickets and market-stall cards.
#pragma once

static const Col PAPER{1, 0.965f, 0.885f}, LINE{0.13f, 0.10f, 0.09f}, GREY{0.90f, 0.85f, 0.75f}, WHITE{1, 1, 1}, RED{0.90f, 0.29f, 0.22f}, BLUE{0.22f, 0.50f, 0.80f}, YELLOW{1, 0.78f, 0.24f}, GREEN{0.35f, 0.66f, 0.42f}, ORANGE{1, 0.56f, 0.22f}, MUTE{0.47f, 0.41f, 0.35f};
static Col fade(Col c, float a) { c.a *= a; return c; }
static Col blend(Col a, Col b, float t) { return {lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)}; }

// --- shapes and controls -------------------------------------------------------------
static float ui_dt;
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
static void ui_image(float x, float y, float w, float h, int tile) { // one of the 3D pictures from draw_icons
    float u = 2 + (tile % 4) / 4.f, v = (tile / 4) / 2.f;
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + h * k[1], u + (0.012f + 0.976f * k[0]) / 4, v + (0.012f + 0.976f * (1 - k[1])) / 2, 1, 1, 1, 1});
}
static void ink(int f, float x, float y, float px, const std::string& s, Col c = LINE, int align = 0) { text(f, x, y, px, s, c, align, false); } // no outline, for paper
// A train ticket: a card with a bite out of each end.
static void ticket_cut(float x, float y, float w, float h, float g_, Col c) {
    float r = h * 0.15f - g_, m = y + h / 2;
    ui_rect(x - g_, y - g_, w + g_ * 2, h / 2 - r + g_, c);
    ui_rect(x - g_, m + r, w + g_ * 2, h / 2 - r + g_, c);
    const int N = 14;
    for (int i = 0; i < N; i++) {
        float a = -r + 2 * r * i / N, b = a + 2 * r / N, mid = (a + b) / 2, in = sqrtf(std::max(0.f, r * r - mid * mid));
        ui_rect(x - g_ + in, m + a, w + g_ * 2 - in * 2, b - a + 0.5f, c);
    }
}
static void ticket(float x, float y, float w, float h, Col fill, float stub = 0) {
    ticket_cut(x + 5, y + 6, w, h, 2, {0, 0, 0, 0.28f});
    ticket_cut(x, y, w, h, 3, LINE);
    ticket_cut(x, y, w, h, 0, fill);
    if (stub > 0) for (float d = y + 7; d < y + h - 8; d += 9) ui_rect(x + w - stub, d, 2.5f, 5, fade(LINE, 0.45f));
}
// A toy block with a letter on it.
static void block(float x, float y, float s, const std::string& ch, Col c, float rot) {
    size_t from = ui.size();
    ui_round(x + 5, y + 7, s, s, 9, {0, 0, 0, 0.3f});
    ui_box(x, y, s, s, 8, c, 3.5f);
    ui_tri(x + 3, y + 3, x + s - 3, y + 3, x + s * 0.5f, y + s * 0.5f, {1, 1, 1, 0.22f});
    ui_round(x + s * 0.13f, y + s * 0.13f, s * 0.74f, s * 0.74f, 6, PAPER);
    ink(BIG, x + s / 2, y + s / 2 - s * 0.45f, s * 0.64f, ch, blend(c, LINE, 0.12f), 1);
    ui_xform(from, x + s / 2, y + s / 2, 1, rot);
}
static void awning(float x, float y, float w, float h, Col c) { // striped, with a scalloped edge
    int n = std::max(4, int(w / 34)); float sw = w / n;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n; i++) ui_slice(x + sw * (i + 0.5f), y + h, 0, sw / 2 + (pass ? 0.f : 3.f), PI / 2, 3 * PI / 2, pass ? (i % 2 ? PAPER : c) : LINE);
    ui_rect(x - 3, y - 3, w + 6, h + 4, LINE);
    for (int i = 0; i < n; i++) ui_rect(x + sw * i, y, sw + 0.5f, h + 0.5f, i % 2 ? PAPER : c);
}
static void card(float x, float y, float w, float h, Col c) {
    ui_round(x + 7, y + 8, w, h, 14, {0, 0, 0, 0.3f});
    ui_box(x, y, w, h, 14, PAPER, 3.5f);
    awning(x - 8, y - 6, w + 16, 26, c);
}
static bool push(const std::string& id, float x, float y, float w, float h, const std::string& label, float px, Col fill, Col tc = LINE) {
    bool over = hover(x, y, w, h);
    float a = warmth(id, over);
    size_t from = ui.size();
    ui_round(x + 3, y + 5, w, h, h / 2, {0, 0, 0, 0.28f});
    ui_box(x, y, w, h, h / 2, blend(fill, WHITE, a * 0.25f));
    ink(SMALL, x + w / 2, y + h / 2 - px * 0.62f, px, label, tc, 1);
    ui_xform(from, x + w / 2, y + h / 2, 1 + 0.04f * a - (over && keys[VK_LBUTTON] ? 0.06f : 0));
    return clicked(over);
}
static bool check(const std::string& id, float x, float y, float w, const std::string& label, bool on) { // true if clicked
    bool over = hover(x, y, w, 32);
    float a = warmth(id, over), k = warmth(id + "k", on, 18);
    ink(SMALL, x + a * 4, y + 5, 18, label);
    ui_box(x + w - 56, y + 4, 52, 24, 12, blend(GREY, GREEN, k), 2.5f);
    disc(x + w - 44 + 28 * k, y + 16, 11.5f, LINE); disc(x + w - 44 + 28 * k, y + 16, 9, PAPER);
    return clicked(over);
}
static void slider(const std::string& id, float x, float y, float w, const std::string& label, float& v, float lo, float hi, const std::string& shown) {
    const float tw = 190, tx = x + w - tw - 8;
    bool over = hover(tx - 12, y, tw + 24, 32);
    if (over && mouse_hit) { dragging = id; mouse_hit = false; }
    if (dragging == id) { if (keys[VK_LBUTTON]) v = clampf(lo + (mx / W * VW - tx) / tw * (hi - lo), lo, hi); else { dragging.clear(); write_save(); } }
    float a = warmth(id, over || dragging == id), f = (v - lo) / (hi - lo), kx = tx + f * tw;
    ink(SMALL, x + a * 4, y + 5, 18, label);
    ink(SMALL, tx - 18, y + 6, 17, shown, MUTE, 2);
    ui_box(tx, y + 12, tw, 8, 4, GREY, 2.5f);
    ui_round(tx, y + 12, tw * f, 8, 4, YELLOW);
    disc(kx, y + 16, 12 + a * 2, LINE); disc(kx, y + 16, 9 + a * 2, RED);
}
static int level(float* progress = nullptr) {
    int l = 1 + int(sqrtf(save.xp / 60.f));
    if (progress) *progress = clampf((save.xp / 60.f - (l - 1) * (l - 1)) / float(2 * l - 1), 0, 1);
    return l;
}
static void bar(float x, float y, float w, float h, float f, Col c, Col under = {0.3f, 0.26f, 0.23f, 0.85f}) { ui_box(x, y, w, h, h / 2, under, 2.5f); if (f > 0.02f) ui_round(x, y, std::max(h, w * clampf(f, 0, 1)), h, h / 2, c); }
static Col swatch(int i) { V3 c = tint(i); return {powf(c.x, 1 / 2.2f), powf(c.y, 1 / 2.2f), powf(c.z, 1 / 2.2f)}; }

// --- menu pages --------------------------------------------------------------------------
static const char* GLOVE_NAMES[4] = {"Springers", "Clappers", "Hammers", "Pinchers"};
static const char* GLOVE_FEEL[4] = {"Gloves on springs. Long reach, good at everything.", "Cymbals. Fast, and they hit everyone in front.", "Slow and huge. Send people into walls.", "Quick claws. Made for stealing time from behind."};
static const char* FIGHTERS[3] = {"Conductor", "Drummer", "Acrobat"};
static void page_gloves(float x, float y, float w) {
    static const float STATS[4][3] = {{0.55f, 0.7f, 0.5f}, {0.4f, 1, 0.4f}, {1, 0.3f, 1}, {0.5f, 0.95f, 0.25f}};
    float cw = (w - 40 - 3 * 12) / 4;
    for (int i = 0; i < 4; i++) {
        float cx = x + 20 + i * (cw + 12), cy = y, ch = 262;
        bool over = hover(cx, cy, cw, ch), mine = save.glove == i;
        float a = warmth("glove" + std::to_string(i), over);
        size_t from = ui.size();
        ui_box(cx, cy, cw, ch, 12, mine ? YELLOW : blend(GREY, WHITE, 0.3f + 0.5f * a), mine ? 4.f : 2.5f);
        ui_image(cx + cw / 2 - 70, cy - 2, 140, 140, i);
        ink(SMALL, cx + cw / 2, cy + 136, 19, GLOVE_NAMES[i], LINE, 1);
        static const char* N[3] = {"Power", "Speed", "Shove"}; const Col C[3] = {RED, BLUE, GREEN};
        for (int k = 0; k < 3; k++) { ink(SMALL, cx + 10, cy + 168 + k * 29.f, 15, N[k], MUTE); ui_box(cx + 58, cy + 174 + k * 29.f, cw - 70, 9, 4, PAPER, 1.5f); ui_round(cx + 58, cy + 174 + k * 29.f, (cw - 70) * STATS[i][k], 9, 4, C[k]); }
        ui_xform(from, cx + cw / 2, cy + ch / 2, 1 + 0.04f * a, (i % 2 ? 0.015f : -0.015f) * a);
        if (clicked(over)) { save.glove = i; write_save(); }
    }
    ink(SMALL, x + w / 2, y + 280, 18, GLOVE_FEEL[save.glove], LINE, 1);
    if (g.state == PAUSE) ink(SMALL, x + w / 2, y + 306, 16, "You get them the next time you wind up.", MUTE, 1);
}
static void page_fighters(float x, float y, float w) {
    float cw = (w - 40 - 2 * 16) / 3;
    for (int i = 0; i < 3; i++) {
        float cx = x + 20 + i * (cw + 16), cy = y, ch = 278;
        bool over = hover(cx, cy, cw, ch), mine = save.style == i;
        float a = warmth("fig" + std::to_string(i), over);
        size_t from = ui.size();
        ui_box(cx, cy, cw, ch, 12, mine ? YELLOW : blend(GREY, WHITE, 0.3f + 0.5f * a), mine ? 4.f : 2.5f);
        ui_image(cx + cw / 2 - 118, cy + 4, 236, 236, 4 + i);
        ink(SMALL, cx + cw / 2, cy + 240, 20, FIGHTERS[i], LINE, 1);
        ui_xform(from, cx + cw / 2, cy + ch / 2, 1 + 0.04f * a, (i % 2 ? 0.015f : -0.015f) * a);
        if (clicked(over)) { save.style = i; write_save(); }
    }
    ink(SMALL, x + w / 2, y + 296, 17, "Looks only. Everyone is the same size to hit.", MUTE, 1);
}
static void page_settings(float x, float y, float w) {
    float cx = x + 34, cw = w - 68;
    auto flip = [&](const char* id, const char* name, int& v) { bool hit_ = check(id, cx, y, cw, name, v); if (hit_) { v = !v; write_save(); } y += 34; return hit_; };
    if (flip("s1", "Fullscreen", save.full) && g.state != MENU) set_fullscreen(save.full);
    flip("s2", "High graphics", save.high);
    flip("s3", "Show keys on screen", save.keys);
    auto pct = [](float v) { return std::to_string(int(v * 100 + 0.5f)) + "%"; };
    auto slide = [&](const char* id, const char* name, float& v, float lo, float hi, const std::string& shown) { slider(id, cx, y, cw, name, v, lo, hi, shown); y += 35; };
    slide("s4", "Volume", save.volume, 0, 1, pct(save.volume));
    slide("s8", "Music", save.music, 0, 1, pct(save.music));
    slide("s5", "Mouse speed", save.sens, 0.2f, 3, pct(save.sens));
    slide("s6", "Field of view", save.fov, 80, 125, std::to_string(int(save.fov + 0.5f)));
    slide("s7", "Camera lean", save.tilt, 0, 1.5f, pct(save.tilt));
    slide("s9", "Screen shake", save.shake, 0, 1, pct(save.shake));
    slide("s0", "Speed effects", save.fx, 0, 1, pct(save.fx));
}
static void page_moves(float x, float y) {
    static const char* rows[12][2] = {{"Left click", "Punch. The third one is a hook."}, {"Hold click", "After a punch: wind up a smash, let go."}, {"Right click", "Block. Time it well to stun them."}, {"E", "Kick. Breaks a block."}, {"Q", "Rewind 2.5 seconds. Costs 5."}, {"From behind", "Hit their key to steal time."},
        {"Shift", "Slide. In the air: dash."}, {"Land on heads", "Stomp and bounce off."}, {"Smash a wall", "Or the floor: it throws you off it."}, {"Jump by a wall", "Run along it. Space kicks off."}, {"Space at wires", "Hold it to ride the zip line."}, {"Shift, landing", "Roll out of a big fall."}};
    for (int i = 0; i < 12; i++) { float yy = y - 6 + i * 28.5f; ui_box(x + 24, yy + 1, 128, 22, 11, i < 6 ? YELLOW : GREY, 2); ink(SMALL, x + 88, yy + 2, 15, rows[i][0], LINE, 1); ink(SMALL, x + 170, yy + 1, 17, rows[i][1]); }
}
static void logo(float x, float y, float s) {
    static const Col c[4] = {RED, YELLOW, BLUE, GREEN};
    const std::string word = "REWINDERS";
    for (int i = 0; i < (int)word.size(); i++) {
        float t = g.time * 2 - i * 0.5f, hop = std::max(0.f, sinf(g.time * 1.1f - i * 0.55f) - 0.75f) * 60;
        block(x + i * (s + 7), y - hop + sinf(t) * 2, s, std::string(1, word[i]), c[i % 4], 0.06f * sinf(t * 0.8f + i) + (i % 2 ? 0.04f : -0.04f));
    }
}
static std::vector<int> standings() {
    std::vector<int> o;
    for (int i = 0; i < PLAYERS; i++) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g.w.winner == a || (g.w.winner != b && g.w.pl[a].kills > g.w.pl[b].kills); });
    return o;
}
static void score_card(float x, float y, float w) { // the timetable
    auto o = standings();
    card(x, y, w, 8 * 36 + 60, RED);
    y += 46;
    for (int k = 0; k < PLAYERS; k++, y += 36) {
        const Player& p = g.w.pl[o[k]];
        if (o[k] == ME) ui_round(x + 8, y, w - 16, 34, 8, fade(YELLOW, 0.75f));
        ink(SMALL, x + 34, y + 7, 18, std::to_string(k + 1), MUTE, 1);
        disc(x + 66, y + 17, 11, LINE); disc(x + 66, y + 17, 8.5f, p.alive ? swatch(o[k]) : GREY);
        ink(SMALL, x + 88, y + 6, 19, p.name);
        if (p.streak >= 3) ink(SMALL, x + 98 + text_w(SMALL, 19, p.name), y + 10, 14, std::to_string(p.streak) + " in a row", RED);
        ink(SMALL, x + w - 26, y + 5, 21, std::to_string(p.kills), LINE, 2);
        if (k < PLAYERS - 1) for (float d = x + 20; d < x + w - 22; d += 10) ui_rect(d, y + 34.5f, 5, 1.5f, fade(LINE, 0.18f));
    }
}
static int nav(const std::vector<std::string>& names, float x, float y, int chosen) { // a stack of tickets; returns the one you clicked
    int pick = -1;
    for (int i = 0; i < (int)names.size(); i++) {
        bool first = i == 0, last = i == (int)names.size() - 1;
        float h = first ? 84.f : 58.f, w = first ? 250.f : 222.f;
        bool over = hover(x, y, w + 20, h);
        float a = warmth("nav" + names[i], over || (i && i == chosen));
        size_t from = ui.size();
        ticket(x, y, w, h, first ? BLUE : last ? RED : i == chosen ? YELLOW : PAPER, first ? 0.f : 44.f);
        ink(SMALL, x + 26, y + h / 2 - (first ? 40.f : 23.f) * 0.63f, first ? 40.f : 23.f, names[i], first || last ? PAPER : LINE);
        if (!first) ui_tri(x + w - 29, y + h / 2 - 8, x + w - 15, y + h / 2, x + w - 29, y + h / 2 + 8, fade(last ? PAPER : LINE, 0.4f + 0.6f * a));
        else { float px = x + w - 46, py = y + h / 2; ui_tri(px - 8, py - 18, px + 20, py, px - 8, py + 18, PAPER); }
        ui_xform(from, x, y + h / 2, 1 + 0.02f * a, -0.015f * a);
        for (size_t v = from; v < ui.size(); v++) ui[v].x += 16 * a;
        if (clicked(over)) pick = i;
        y += h + 16;
    }
    return pick;
}
static bool close_button(float x, float y) {
    bool over = hover(x - 17, y - 17, 34, 34);
    float a = warmth("close", over);
    disc(x, y, 18 + a * 2, LINE); disc(x, y, 15 + a * 2, RED);
    ui_line(x - 6, y - 6, x + 6, y + 6, 4, PAPER); ui_line(x + 6, y - 6, x - 6, y + 6, 4, PAPER);
    return clicked(over);
}
static void draw_menus() {
    static State last = PLAY;
    static float open = 0, page_t = 0;
    static int last_tab = -1;
    if (g.state != last) { last = g.state; open = 0; g.tab = 0; }
    if (g.tab != last_tab) { last_tab = g.tab; page_t = 0; }
    open += ui_dt; page_t += ui_dt;
    if (g.state == MENU || g.state == PAUSE) {
        const bool menu = g.state == MENU;
        const std::vector<std::string> names = menu ? std::vector<std::string>{"Play", "Gloves", "Fighter", "Settings", "How to fight", "Quit"} : std::vector<std::string>{"Resume", "Gloves", "Settings", "How to fight", "Leave match"};
        ui_grad(0, 0, VW, VH, {0.16f, 0.09f, 0.06f, menu ? 0.5f : 0.62f}, {0.16f, 0.09f, 0.06f, menu ? 0.05f : 0.4f}, true);
        size_t from = ui.size();
        if (menu) logo(56, 54, 72);
        else for (int i = 0; i < 6; i++) block(56 + i * 79.f, 54, 72, std::string(1, "PAUSED"[i]), i % 2 ? YELLOW : BLUE, i % 2 ? 0.05f : -0.05f);
        ui_xform(from, 56, 90, lerpf(0.9f, 1, bounce(open)));
        if (menu) ui_image(VW - (g.tab ? 420.f : 560.f), g.tab ? 230.f : 120.f, g.tab ? 420.f : 560.f, g.tab ? 420.f : 560.f, 7);
        from = ui.size();
        int k = nav(names, 56, 176, g.tab);
        for (size_t v = from; v < ui.size(); v++) ui[v].x -= (1 - smooth(0, 0.35f, open)) * 320;
        if (k == 0 || hit[VK_RETURN]) { if (menu) { set_fullscreen(save.full); begin(); } else { g.state = PLAY; capture(true); } return; }
        if (k == (int)names.size() - 1) { if (menu) running = false; else to_menu(); return; }
        if (k > 0) g.tab = g.tab == k ? 0 : k;
        const std::string page = names[g.tab];
        if (g.tab) {
            const float w = 560, x = 340, y = 186, py = y + 62;
            from = ui.size();
            card(x, y, w, 420, page == "Gloves" ? RED : page == "Fighter" ? GREEN : page == "Settings" ? BLUE : ORANGE);
            if (page == "Gloves") page_gloves(x, py, w); else if (page == "Fighter") page_fighters(x, py, w); else if (page == "Settings") page_settings(x, py, w); else page_moves(x, py);
            bool shut = close_button(x + w + 2, y - 4);
            ui_xform(from, x, y + 200, lerpf(0.85f, 1, bounce(page_t)), 0, clampf(page_t * 9, 0, 1));
            if (shut) g.tab = 0;
        } else if (menu) { // how hard, and how you are doing
            from = ui.size();
            card(346, 462, 346, 170, BLUE);
            ink(SMALL, 370, 506, 18, "Bots");
            for (int i = 0; i < 3; i++) if (push("lv" + std::to_string(i), 424 + i * 86.f, 504, 78, 32, i == 0 ? "Easy" : i == 1 ? "Normal" : "Hard", 16, save.bots == i ? YELLOW : GREY)) { save.bots = i; write_save(); }
            float f; int lv = level(&f);
            ink(SMALL, 370, 552, 18, "Level " + std::to_string(lv)); bar(470, 559, 198, 12, f, GREEN, GREY);
            ink(SMALL, 370, 590, 16, save.games ? std::to_string(save.wins) + (save.wins == 1 ? " win in " : " wins in ") + std::to_string(save.games) + (save.games == 1 ? " match.  Best: " : " matches.  Best: ") + std::to_string(save.best) + " kills." : "New? Read How to fight first.", MUTE);
            ui_xform(from, 520, 550, lerpf(0.85f, 1, bounce(page_t)), 0, clampf(open * 6, 0, 1));
        }
    }
    if (g.state == OVER) {
        const Player& me = g.w.pl[ME];
        ui_rect(0, 0, VW, VH, {0.16f, 0.09f, 0.06f, smooth(0, 1, g.state_t) * 0.55f});
        if (g.state_t < 0.8f) { open = 0; return; }
        bool won = g.w.winner == ME;
        std::string big = won ? "YOU WIN" : g.w.winner >= 0 ? std::string(g.w.pl[g.w.winner].name) + " WINS" : "DRAW";
        for (auto& c : big) c = (char)toupper(c);
        float s = std::min(68.f, 900.f / big.size()), x0 = VW / 2 - big.size() * (s + 7) / 2;
        for (int i = 0; i < (int)big.size(); i++) if (big[i] != ' ') { float drop = bounce(std::max(0.f, open - i * 0.05f)); block(x0 + i * (s + 7), 30 - (1 - drop) * 120, s, std::string(1, big[i]), won ? (i % 2 ? YELLOW : GREEN) : (i % 2 ? YELLOW : RED), 0.05f * sinf(g.time * 2 + i)); }
        size_t from = ui.size();
        score_card(VW / 2 - 440, 150, 430);
        float x = VW / 2 + 30, w = 410;
        card(x, 150, w, 348, GREEN);
        char b[96];
        auto line = [&](int n, const char* name, const std::string& v) { ink(SMALL, x + 26, 200 + n * 40.f, 18, name, MUTE); ink(SMALL, x + w - 26, 198 + n * 40.f, 21, v, LINE, 2); };
        line(0, "Kills", std::to_string(me.kills)); line(1, "Deaths", std::to_string(me.deaths)); line(2, "Ran out of time", std::to_string(me.timeouts)); line(3, "Rewind kills", std::to_string(me.rewind_kills)); line(4, "Best run", std::to_string(me.best_streak));
        snprintf(b, sizeof b, "%.1f s", me.kills ? me.left_sum / me.kills : 0.f);
        line(5, "Time left when you killed", b);
        float f; int lv = level(&f);
        ink(SMALL, x + 26, 446, 18, "Level " + std::to_string(lv)); bar(x + 120, 453, w - 146, 12, f, GREEN, GREY);
        bool ready = g.state_t > 1.3f;
        bool again = push("again", VW / 2 - 440, 560, 560, 76, "Play again", 34, BLUE, PAPER), home = push("home", VW / 2 + 150, 560, 290, 76, "Menu", 26, PAPER);
        ui_xform(from, VW / 2, 400, lerpf(0.88f, 1, bounce(open)), 0, clampf(open * 8, 0, 1));
        if (ready && (again || hit[VK_RETURN])) return begin();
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
    cap(left + s + gap, y, s, "W", c.z > 0.3f);
    cap(left, y + 38, s, "A", c.x < -0.3f); cap(left + s + gap, y + 38, s, "S", c.z < -0.3f); cap(left + (s + gap) * 2, y + 38, s, "D", c.x > 0.3f);
    cap(left - 50, y + 76, 50 - gap, "Shift", c.slide); cap(left, y + 76, s * 3 + gap * 2, "", c.jump);
}
#include "hud.h"

static void draw_ui(float dt) {
    VW = VH * W / H;
    ui.clear();
    ui_dt = dt;
    if (g.state == PLAY) draw_hud();
    draw_menus();
    glBindFramebuffer(GL_FRAMEBUFFER, testing ? shot.fbo : 0);
    glViewport(0, 0, W, H);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(p_ui.id);
    glUniform4f(p_ui.A, VW, VH, 0, 0);
    glActiveTexture(GL_TEXTURE0 + 1); glBindTexture(GL_TEXTURE_2D, icons.tex);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, font_tex);
    glBindVertexArray(vao_ui);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_ui);
    glBufferData(GL_ARRAY_BUFFER, ui.size() * sizeof(UiVtx), ui.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)ui.size());
    glDisable(GL_BLEND);
}
