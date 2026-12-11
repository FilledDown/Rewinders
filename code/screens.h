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
static Col swatch(int i) { V3 c = COLOURS[i]; return {powf(c.x, 1 / 2.2f), powf(c.y, 1 / 2.2f), powf(c.z, 1 / 2.2f)}; }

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
    auto flip = [&](const char* id, const char* name, int& v) { bool hit_ = check(id, cx, y, cw, name, v); if (hit_) { v = !v; write_save(); } y += 42; return hit_; };
    if (flip("s1", "Fullscreen", save.full) && g.state != MENU) set_fullscreen(save.full);
    flip("s2", "High graphics", save.high);
    flip("s3", "Show keys on screen", save.keys);
    auto pct = [](float v) { return std::to_string(int(v * 100 + 0.5f)) + "%"; };
    slider("s4", cx, y, cw, "Volume", save.volume, 0, 1, pct(save.volume)); y += 44;
    slider("s5", cx, y, cw, "Mouse speed", save.sens, 0.2f, 3, pct(save.sens)); y += 44;
    slider("s6", cx, y, cw, "Field of view", save.fov, 80, 125, std::to_string(int(save.fov + 0.5f))); y += 44;
    slider("s7", cx, y, cw, "Camera lean", save.tilt, 0, 1.5f, pct(save.tilt));
}
static void page_moves(float x, float y) {
    static const char* rows[12][2] = {{"Left click", "Punch. The third one is a hook."}, {"Hold click", "After a punch: wind up a smash, let go."}, {"Right click", "Block. Time it well to stun them."}, {"E", "Kick. Breaks a block."}, {"Q", "Rewind 2.5 seconds. Costs 5."}, {"From behind", "Hit their key to steal time."},
        {"Shift", "Slide. Slide into legs to trip them."}, {"Land on heads", "Stomp and bounce off."}, {"Run at things", "Vault. Jump first to climb."}, {"Jump by a wall", "Run along it. Space kicks off."}, {"Space at wires", "Hold it to ride the zip line."}, {"Shift, landing", "Roll out of a big fall."}};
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
        std::string big = won ? "YOU WIN" : g.w.winner >= 0 ? g.w.pl[g.w.winner].name + " WINS" : "DRAW";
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
// A round ability button. `full` is how ready it is.
static void ability(float x, float y, Col c, const char* key, int icon, float full) {
    bool ready = full >= 1;
    size_t from = ui.size();
    disc(x + 2, y + 4, 29, {0, 0, 0, 0.3f}); disc(x, y, 29, LINE);
    disc(x, y, 25.5f, ready ? c : blend(c, {0.35f, 0.31f, 0.28f}, 0.75f));
    if (!ready) ui_slice(x, y, 20, 25.5f, 0, TAU * full, c);
    Col k = fade(PAPER, ready ? 1.f : 0.6f);
    if (icon == 0) for (float s : {-8.f, 4.f}) ui_tri(x + s - 7, y, x + s + 6, y - 10, x + s + 6, y + 10, k); // rewind
    if (icon == 1) { ui_line(x - 7, y - 13, x - 5, y + 6, 8, k); ui_line(x - 8, y + 8, x + 13, y + 8, 9, k); } // boot
    if (icon == 2) { ui_rect(x - 11, y - 12, 22, 12, k); ui_tri(x - 11, y, x + 11, y, x, y + 14, k); } // shield
    float lw = std::max(30.f, text_w(SMALL, 14, key) + 14);
    ui_box(x - lw / 2, y + 20, lw, 18, 6, PAPER, 2.5f);
    ink(SMALL, x, y + 20, 14, key, LINE, 1);
    float& a = warm[std::string("ab") + key];
    if (ready && a < 0.5f) a = 1.7f; // pops when it's ready again
    a = ready ? lerpf(a, 1, ease(9, ui_dt)) : 0;
    ui_xform(from, x, y, ready ? 1 + (a - 1) * 0.35f : 1);
}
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
static void draw_popup() { // a ribbon
    auto& p = g.pop;
    if (p.t <= 0) return;
    p.age += ui_dt;
    size_t from = ui.size();
    float cx = VW / 2, y = 186, w = text_w(BIG, 50, p.big) / 2 + 40;
    if (!p.small_.empty()) text(SMALL, cx, y - 34, 24, p.small_, WHITE, 1);
    auto ribbon = [&](float e, Col c, Col dark) {
        for (float s : {-1.f, 1.f}) {
            float a = cx + s * (w - 16), b = cx + s * (w + 46 + e * 2), m = cx + s * (w + 26), t = y + 14 - e, u = y + 76 + e, n = y + 45;
            ui_tri(a, t, b, t, m, n, dark); ui_tri(a, t, m, n, a, u, dark); ui_tri(m, n, b, u, a, u, dark);
        }
        ui_rect(cx - w - e, y - e, w * 2 + e * 2, 66 + e * 2, c);
    };
    ribbon(4, LINE, LINE); ribbon(0, p.c, blend(p.c, LINE, 0.35f));
    ink(BIG, cx, y - 3, 50, p.big, PAPER, 1);
    if (!p.after.empty()) text(SMALL, cx, y + 80, 24, p.after, WHITE, 1);
    ui_xform(from, cx, y + 33, lerpf(0.4f, 1, bounce(p.age)), -0.03f + 0.015f * sinf(p.age * 4), clampf(p.t * 3, 0, 1));
}
static void draw_hud() {
    World& w = g.w;
    const Player& p = w.pl[ME];
    float cx = VW / 2, cy = VH / 2, sp = hypotf(p.v.x, p.v.z);
    char b[64];
    if (p.alive && sp > 11.5f) { // wind lines when you are really moving
        float a = clampf((sp - 11.5f) / 5, 0, 1) * 0.4f;
        uint32_t seed = uint32_t(g.time * 24);
        for (int i = 0; i < 22; i++) { float t = hash3(i, seed, 1) / 4294967296.f * TAU, r = 330 + 160 * (hash3(i, seed, 2) / 4294967296.f), l = 60 + 130 * (hash3(i, seed, 3) / 4294967296.f); ui_line(cx + cosf(t) * r * 1.5f, cy + sinf(t) * r, cx + cosf(t) * (r + l) * 1.5f, cy + sinf(t) * (r + l), 2, {1, 1, 1, a}); }
    }
    // A ticket along the top: your place, the time, your kills
    auto o = standings();
    int place = 1;
    for (int i = 0; i < PLAYERS; i++) place += w.pl[i].kills > p.kills;
    static const char* TH[8] = {"1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th"};
    int s = int(ceilf(std::max(0.f, w.left)));
    ticket(cx - 190, 14, 380, 56, w.final_wind ? blend(PAPER, RED, 0.35f + 0.2f * sinf(g.time * 6)) : PAPER);
    for (float d : {-74.f, 72.f}) for (float yy = 21; yy < 62; yy += 9) ui_rect(cx + d, yy, 2.5f, 5, fade(LINE, 0.45f));
    ink(BIG, cx - 130, 20, 32, TH[place - 1], place == 1 ? RED : LINE, 1);
    snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60);
    ink(BIG, cx, 17, 36, w.overtime ? "Tie" : b, LINE, 1);
    ink(SMALL, cx + 130, 29, 21, std::to_string(p.kills) + (p.kills == 1 ? " kill" : " kills"), LINE, 1);
    text(SMALL, cx, 78, 16, w.overtime ? "Last one running wins" : w.final_wind ? "Final wind: ten second clocks" : place > 1 ? w.pl[o[0]].name + " leads with " + std::to_string(w.pl[o[0]].kills) : "First to 25 wins", WHITE, 1);
    // Kill feed, top right
    for (size_t i = 0; i < g.feed.size(); i++) {
        auto& f = g.feed[g.feed.size() - 1 - i];
        float a = clampf(f.t * 2, 0, 1), in_ = smooth(4, 3.75f, f.t), fy = 22 + i * 38.f, rx = VW - 24 + (1 - in_) * 160;
        float wb = f.by.empty() ? 0 : text_w(SMALL, 17, f.by) + 10, wh = text_w(SMALL, 14, f.how) + 10, ww = wb + wh + text_w(SMALL, 17, f.who) + 22;
        ui_box(rx - ww, fy, ww, 28, 9, fade(f.mine ? YELLOW : PAPER, a * 0.95f), 2.5f);
        float tx = rx - ww + 11;
        if (!f.by.empty()) { ink(SMALL, tx, fy + 4, 17, f.by, fade(LINE, a)); tx += wb; }
        ink(SMALL, tx, fy + 6, 14, f.how, fade(RED, a)); tx += wh;
        ink(SMALL, tx, fy + 4, 17, f.who, fade(LINE, a));
    }
    // Bottom right: keys and level
    float lf; int lv = level(&lf);
    if (save.keys) draw_keys(VW - 30, VH - 172);
    text(SMALL, VW - 182, VH - 47, 17, "Level " + std::to_string(lv), WHITE, 2); bar(VW - 170, VH - 40, 140, 9, lf, GREEN);

    float show = warmth("board", keys[VK_TAB] || w.countdown > 0, 14);
    if (show > 0.02f) score_card(VW - (370 + 30) * show, 150, 370);
    draw_popup();
    if (w.countdown > 0) {
        float f = w.countdown - floorf(w.countdown);
        size_t from = ui.size();
        int n = int(ceilf(w.countdown));
        block(cx - 66, cy - 60, 132, std::to_string(n), n == 1 ? GREEN : n == 2 ? YELLOW : RED, -0.06f + 0.06f * n);
        ui_xform(from, cx, cy, 1 + 0.5f * smooth(0.75f, 1, f));
    }
    if (w.countdown > 0 || !p.alive) { // choosing gloves
        if (!p.alive && !p.out) { snprintf(b, sizeof b, "Winding up in %.1f", std::max(0.f, 2 - p.dead_t)); text(SMALL, cx, cy + 40, 22, b, WHITE, 1); }
        if (p.out) text(SMALL, cx, cy + 40, 22, "Watching the tie-break", WHITE, 1);
        else for (int i = 0; i < 4; i++) { float x = cx - 334 + i * 170.f; ticket(x, VH - 118, 158, 54, save.glove == i ? YELLOW : PAPER); ink(SMALL, x + 79, VH - 103, 19, std::to_string(i + 1) + "  " + GLOVE_NAMES[i], LINE, 1); }
        return;
    }
    // Crosshair: a dot that lights up when a punch would land, inside a ring that fills as you wind up a smash
    if (p.rewinding < 0) {
        bool can = w.in_reach(ME, GLOVES[p.glove].reach, GLOVES[p.glove].arc) >= 0;
        disc(cx, cy, can ? 6.f : 4.5f, {0, 0, 0, 0.75f}); disc(cx, cy, can ? 4.2f : 2.8f, can ? YELLOW : WHITE);
        if (p.act == CHARGING && p.charge > 0.12f) { ui_slice(cx, cy, 17, 27, 0, TAU, {0, 0, 0, 0.45f}); ui_slice(cx, cy, 19, 25, 0, TAU * p.charge, p.charge >= 1 ? RED : YELLOW); }
        if (p.guard >= 0) { ui_slice(cx, cy, 17, 27, -0.9f, 0.9f, {0, 0, 0, 0.6f}); ui_slice(cx, cy, 19, 25, -0.86f, 0.86f, p.guard < PARRY ? YELLOW : GREEN); }
        if (p.stun > 0) text(SMALL, cx, cy - 64, 24, "Stunned! Q to rewind out", WHITE, 1);
        if (g.hitmark > 0) for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, c = cosf(a), n = sinf(a), r = 13 + 7 * g.hitmark; ui_line(cx + c * (r - 1), cy + n * (r - 1), cx + c * (r + 14), cy + n * (r + 14), 7, {0, 0, 0, 0.7f * g.hitmark}); ui_line(cx + c * r, cy + n * r, cx + c * (r + 13), cy + n * (r + 13), 4, fade(YELLOW, g.hitmark)); }
    }
    if (g.look_t > 0 && w.pl[g.look].alive) { // whoever you last hit
        const Player& q = w.pl[g.look];
        float a = clampf(g.look_t * 3, 0, 1);
        text(SMALL, cx, cy + 36, 17, q.name, fade(WHITE, a), 1);
        if (a > 0.9f) bar(cx - 55, cy + 62, 110, 9, q.hp / 100, RED);
    }
    if (p.clock < WARN) { // points at the nearest enemy
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < PLAYERS; i++) if (i != ME && w.pl[i].alive) { float d = len(w.pl[i].p - p.p); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { V3 d = w.pl[best].p - p.p; float a = -wrap(atan2f(-d.x, -d.z) - g.yaw); ui_slice(cx, cy, 60, 70, a - 0.31f, a + 0.31f, {0, 0, 0, 0.6f}); ui_slice(cx, cy, 62, 68, a - 0.28f, a + 0.28f, RED); }
    }
    if (g.kill_t > 0) {
        float a = clampf(g.kill_t * 3, 0, 1);
        size_t from = ui.size();
        text(SMALL, cx, cy + 84, 24, g.kill_a, fade(WHITE, a), 1);
        text(SMALL, cx, cy + 114, 19, g.kill_b, fade(YELLOW, a), 1);
        ui_xform(from, cx, cy + 100, lerpf(0.5f, 1, bounce(1.3f - g.kill_t)));
    }
    // Bottom left: abilities
    ability(62, VH - 66, BLUE, "Q", 0, p.clock <= REWIND_COST + 1 ? 0 : 1 - clampf(p.rewind_cd / REWIND_WAIT, 0, 1));
    ability(138, VH - 66, RED, "E", 1, 1 - clampf(p.kick_cd / KICK_WAIT, 0, 1));
    ability(214, VH - 66, GREEN, "Right", 2, 1 - clampf(p.guard_cd / 1.5f, 0, 1));
    // Bottom middle: the clock, health to its left, combo to its right, speed above
    const float dy = VH - 88;
    draw_dial(cx, dy, 58);
    text(BIG, cx - 90, dy - 36, 46, std::to_string(int(ceilf(p.hp))), p.hp < 35 ? Col{1, 0.5f, 0.45f} : WHITE, 2);
    bar(cx - 226, dy + 24, 136, 12, p.hp / 100, p.hp < 35 ? RED : GREEN);
    text(SMALL, cx + 92, dy - 16, 19, GLOVE_NAMES[p.glove], WHITE);
    int done = p.act == JABBING || p.act == HOOKING || p.since < 0.55f ? p.combo + 1 : 0;
    for (int i = 0; i < 3; i++) { float r = i == 2 ? 11.f : 8.f, x = cx + 104 + i * 30.f; disc(x, dy + 28, r + 3, LINE); disc(x, dy + 28, r, i < done ? (i == 2 ? RED : YELLOW) : Col{0.3f, 0.26f, 0.23f, 0.85f}); }
    bar(cx - 50, dy - 98, 100, 8, p.k.flow, blend(BLUE, YELLOW, p.k.flow));
}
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
