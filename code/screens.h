// What's drawn over the game: the HUD, and menus that look like windows on a toy computer.
#pragma once

static const Col PAPER{1, 0.985f, 0.945f}, LINE{0.07f, 0.06f, 0.055f}, GREY{0.87f, 0.855f, 0.82f}, WHITE{1, 1, 1}, RED{0.94f, 0.31f, 0.29f}, BLUE{0.27f, 0.47f, 0.96f}, YELLOW{1, 0.80f, 0.22f}, GREEN{0.38f, 0.79f, 0.38f}, ORANGE{1, 0.58f, 0.20f}, MUTE{0.42f, 0.40f, 0.37f}, BRASSY{0.83f, 0.64f, 0.28f};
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
static float& warmth(const std::string& id, bool on, float rate = 16) { float& a = warm[id]; a = lerpf(a, on ? 1.f : 0.f, ease(rate, ui_dt)); return a; }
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
static void ui_box(float x, float y, float w, float h, float r, Col fill, float line = 2.5f) { ui_round(x - line, y - line, w + line * 2, h + line * 2, r + line, {LINE.r, LINE.g, LINE.b, fill.a}); ui_round(x, y, w, h, r, fill); }
static void ui_image(float x, float y, float w, float h, int tile) { // one of the 3D pictures from draw_icons
    float u = 2 + (tile % 4) / 4.f, v = (tile / 4) / 2.f;
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + h * k[1], u + (0.012f + 0.976f * k[0]) / 4, v + (0.012f + 0.976f * (1 - k[1])) / 2, 1, 1, 1, 1});
}
static void ink(int f, float x, float y, float px, const std::string& s, Col c = LINE, int align = 0) { text(f, x, y, px, s, c, align, false); } // no outline, for paper
static bool push(const std::string& id, float x, float y, float w, float h, const std::string& label, float px, Col fill, Col tc = LINE) {
    bool over = hover(x, y, w, h);
    float a = warmth(id, over);
    size_t from = ui.size();
    ui_round(x + 4, y + 5, w, h, 9, {0, 0, 0, 0.3f});
    ui_box(x, y, w, h, 8, blend(fill, WHITE, a * 0.3f));
    ink(SMALL, x + w / 2, y + h / 2 - px * 0.7f, px, label, tc, 1);
    bool held = over && keys[VK_LBUTTON];
    ui_xform(from, x + w / 2, y + h / 2, 1 + 0.035f * a - (held ? 0.05f : 0), -0.012f * a);
    if (over && mouse_hit) { mouse_hit = false; audio::play(audio::CLICK, 0.8f); return true; }
    return false;
}
static bool check(const std::string& id, float x, float y, float w, const std::string& label, bool on) { // true if clicked
    bool over = hover(x, y, w, 32);
    float a = warmth(id, over);
    ink(SMALL, x + a * 4, y + 3, 18, label);
    ui_box(x + w - 24, y + 5, 22, 22, 3, PAPER, 2);
    if (on) { ui_line(x + w - 20, y + 9, x + w - 6, y + 23, 4, LINE); ui_line(x + w - 6, y + 9, x + w - 20, y + 23, 4, LINE); }
    if (over && mouse_hit) { mouse_hit = false; audio::play(audio::CLICK, 0.8f); return true; }
    return false;
}
static void slider(const std::string& id, float x, float y, float w, const std::string& label, float& v, float lo, float hi, const std::string& shown) {
    const float tw = 210, tx = x + w - tw;
    bool over = hover(tx - 10, y, tw + 20, 32);
    if (over && mouse_hit) { dragging = id; mouse_hit = false; }
    if (dragging == id) { if (keys[VK_LBUTTON]) v = clampf(lo + (mx / W * VW - tx) / tw * (hi - lo), lo, hi); else { dragging.clear(); write_save(); } }
    float a = warmth(id, over || dragging == id), kx = tx + (v - lo) / (hi - lo) * tw;
    ink(SMALL, x + a * 4, y + 3, 18, label);
    ui_box(tx - 84, y + 4, 58, 24, 3, GREY, 2);
    ink(SMALL, tx - 55, y + 4, 16, shown, LINE, 1);
    ui_rect(tx, y + 14, tw, 3, LINE);
    ui_box(kx - 5, y + 5 - a, 10, 21 + a * 2, 3, YELLOW, 2);
}
static float bounce(float t) { return 1 - expf(-t * 11) * cosf(t * 15); } // 0 to 1, overshooting a little
static void mini_dial(float x, float y, float r, float f, Col c) {
    ui_slice(x, y, 0, r + 2, 0, TAU, LINE); ui_slice(x, y, 0, r, 0, TAU, PAPER); ui_slice(x, y, 0, r - 1, 0, TAU * f, c);
    ui_line(x, y, x + sinf(TAU * f) * r * 0.8f, y - cosf(TAU * f) * r * 0.8f, 2, LINE);
}
static int level(float* progress = nullptr) {
    int l = 1 + int(sqrtf(save.xp / 60.f));
    if (progress) *progress = clampf((save.xp / 60.f - (l - 1) * (l - 1)) / float(2 * l - 1), 0, 1);
    return l;
}
static void xp_bar(float x, float y, float w) {
    float f; level(&f);
    ui_rect(x - 1.5f, y - 1.5f, w + 3, 10, LINE); ui_rect(x, y, w, 7, {1, 1, 1, 0.35f});
    ui_grad(x, y, w * f, 7, RED, GREEN, true);
}

// --- windows ---------------------------------------------------------------------------
static bool win_closed;
static float window_(float x, float y, float w, float h, const std::string& title, const std::string& url, const std::vector<std::string>& tabs, int& tab) { // returns where the page starts
    ui_round(x + 9, y + 11, w, h, 5, {0, 0, 0, 0.35f});
    ui_box(x, y, w, h, 4, PAPER, 3);
    mini_dial(x + 18, y + 16, 8, 1 - fmodf(g.time, 20) / 20, BLUE);
    ink(SMALL, x + 34, y + 3, 18, title);
    win_closed = false;
    for (int i = 0; i < 3; i++) {
        float bx = x + w - 30 * (3 - i), cx = bx + 15, cy = y + 16;
        bool over = hover(bx, y, 30, 31);
        if (i == 2) ui_rect(bx, y, 30, 31, over ? blend(RED, WHITE, 0.3f) : RED);
        else if (over) ui_rect(bx, y, 30, 31, GREY);
        ui_rect(bx, y, 2, 31, LINE);
        if (over && i < 2 && mouse_hit) { mouse_hit = false; if (i == 0) ShowWindow(wnd, SW_MINIMIZE); else { save.full = !save.full; set_fullscreen(save.full); write_save(); } }
        if (i == 0) ui_rect(cx - 6, cy + 4, 13, 2.5f, LINE);
        if (i == 1) { ui_rect(cx - 6, cy - 6, 13, 13, LINE); ui_rect(cx - 4, cy - 3, 9, 8, over ? GREY : PAPER); }
        if (i == 2) { ui_line(cx - 5, cy - 5, cx + 6, cy + 6, 3, WHITE); ui_line(cx + 6, cy - 5, cx - 5, cy + 6, 3, WHITE); if (over && mouse_hit) { win_closed = true; mouse_hit = false; audio::play(audio::CLICK, 0.8f); } }
    }
    float yy = y + 31;
    ui_rect(x, yy, w, 2.5f, LINE);
    for (float s : {-1.f, 1.f}) ui_tri(x + 22 + s * 12 + s * 7, yy + 17, x + 22 + s * 12 - s * 4, yy + 10, x + 22 + s * 12 - s * 4, yy + 24, MUTE);
    ui_box(x + 56, yy + 6, w - 170, 21, 3, WHITE, 1.5f);
    ink(SMALL, x + 63, yy + 5, 15, url, MUTE);
    ink(SMALL, x + w - 12, yy + 4, 17, "level " + std::to_string(level()), LINE, 2);
    yy += 33;
    ui_rect(x, yy, w, 2, LINE);
    if (!tabs.empty()) {
        float tw = w / tabs.size();
        ui_grad(x, yy + 2, w, 34, {0.93f, 0.92f, 0.89f}, {0.80f, 0.785f, 0.75f}, false);
        for (int i = 0; i < (int)tabs.size(); i++) {
            float tx = x + tw * i;
            bool over = hover(tx, yy + 2, tw, 34);
            if (i == tab) ui_rect(tx, yy + 2, tw, 36, PAPER); else if (over) ui_rect(tx, yy + 2, tw, 34, {1, 1, 1, 0.4f});
            if (i) ui_rect(tx - 1, yy + 2, 2, 34, LINE);
            ink(SMALL, tx + tw / 2, yy + 5 - (over ? 1 : 0), 18, tabs[i], i == tab ? LINE : MUTE, 1);
            if (over && mouse_hit) { if (tab != i) warm["page"] = 0; tab = i; mouse_hit = false; audio::play(audio::CLICK, 0.8f); }
        }
        for (int i = 0; i < (int)tabs.size(); i++) if (i != tab) ui_rect(x + tw * i, yy + 35, tw, 2, LINE);
        yy += 37;
    }
    return yy;
}
static void stat(float x, float y, float w, const char* name, float f, Col c) {
    ink(SMALL, x, y, 16, name, MUTE);
    ui_box(x + 72, y + 5, w - 72, 11, 2, GREY, 1.5f);
    ui_rect(x + 72, y + 5, (w - 72) * clampf(f, 0, 1), 11, c);
}
static const char* GUN_NAMES[4] = {"ratchet", "longhand", "knocker", "mainspring"};
static const char* GUN_FEEL[4] = {"chatters fast. forgiving up close.", "slow and exact. two headshots kill.", "one huge blast. get close.", "fires springs. launches you too."};
static const char* FIGHTERS[3] = {"conductor", "drummer", "acrobat"};
static void page_weapons(float x, float y, float w) {
    static const float STATS[4][3] = {{0.45f, 1, 0.35f}, {0.6f, 0.4f, 1}, {1, 0.2f, 0.12f}, {0.85f, 0.15f, 0.6f}};
    float cw = (w - 44 - 3 * 14) / 4;
    for (int i = 0; i < 4; i++) {
        float cx = x + 22 + i * (cw + 14), cy = y + 16, ch = 268;
        bool over = hover(cx, cy, cw, ch), mine = save.gun == i;
        float a = warmth("gun" + std::to_string(i), over);
        size_t from = ui.size();
        ui_round(cx + 4, cy + 5, cw, ch, 8, {0, 0, 0, 0.25f});
        ui_box(cx, cy, cw, ch, 7, mine ? YELLOW : blend(WHITE, GREY, 0.35f - 0.3f * a), mine ? 3.f : 2.f);
        ui_image(cx + 2, cy + 2, cw - 4, cw - 4, i);
        ink(SMALL, cx + cw / 2, cy + cw - 12, 21, GUN_NAMES[i], LINE, 1);
        stat(cx + 12, cy + cw + 18, cw - 24, "power", STATS[i][0], RED);
        stat(cx + 12, cy + cw + 38, cw - 24, "speed", STATS[i][1], BLUE);
        stat(cx + 12, cy + cw + 58, cw - 24, "range", STATS[i][2], GREEN);
        ui_xform(from, cx + cw / 2, cy + ch / 2, 1 + 0.03f * a, (i % 2 ? 0.01f : -0.01f) * a);
        if (over && mouse_hit) { save.gun = i; write_save(); mouse_hit = false; audio::play(audio::CLICK, 0.8f); }
    }
    ink(SMALL, x + w / 2, y + 290, 19, std::string(GUN_NAMES[save.gun]) + ": " + GUN_FEEL[save.gun], MUTE, 1);
    ink(SMALL, x + w / 2, y + 319, 17, g.state == PAUSE ? "you get it next time you wind up." : "everyone also carries the winder pistol and the crank.", MUTE, 1);
}
static void page_fighters(float x, float y, float w) {
    float cw = (w - 44 - 2 * 18) / 3;
    for (int i = 0; i < 3; i++) {
        float cx = x + 22 + i * (cw + 18), cy = y + 18, ch = 278;
        bool over = hover(cx, cy, cw, ch), mine = save.style == i;
        float a = warmth("fig" + std::to_string(i), over);
        size_t from = ui.size();
        ui_round(cx + 4, cy + 5, cw, ch, 8, {0, 0, 0, 0.25f});
        ui_box(cx, cy, cw, ch, 7, mine ? YELLOW : blend(WHITE, GREY, 0.35f - 0.3f * a), mine ? 3.f : 2.f);
        ui_image(cx + cw / 2 - 120, cy + 2, 240, 240, 4 + i);
        ink(SMALL, cx + cw / 2, cy + 240, 22, FIGHTERS[i], LINE, 1);
        ui_xform(from, cx + cw / 2, cy + ch / 2, 1 + 0.03f * a, (i % 2 ? 0.01f : -0.01f) * a);
        if (over && mouse_hit) { save.style = i; write_save(); mouse_hit = false; audio::play(audio::CLICK, 0.8f); }
    }
    ink(SMALL, x + w / 2, y + 312, 17, "looks only. everyone is the same size to hit.", MUTE, 1);
}
static void page_settings(float x, float y, float w) {
    float cx = x + 60, cw = w - 120;
    y += 16;
    auto flip = [&](const char* id, const char* name, int& v) { bool hit_ = check(id, cx, y, cw, name, v); if (hit_) { v = !v; write_save(); } y += 37; return hit_; };
    if (flip("s1", "fullscreen", save.full) && g.state != MENU) set_fullscreen(save.full);
    flip("s2", "high graphics", save.high);
    flip("s3", "show keys on screen", save.keys);
    auto pct = [](float v) { return std::to_string(int(v * 100 + 0.5f)) + "%"; };
    slider("s4", cx, y, cw, "volume", save.volume, 0, 1, pct(save.volume)); y += 40;
    slider("s5", cx, y, cw, "mouse speed", save.sens, 0.2f, 3, pct(save.sens)); y += 40;
    slider("s6", cx, y, cw, "field of view", save.fov, 80, 125, std::to_string(int(save.fov + 0.5f))); y += 40;
    slider("s7", cx, y, cw, "camera lean", save.tilt, 0, 1.5f, pct(save.tilt));
}
static void cap(float x, float y, float w, const std::string& s, bool down, bool paper = false) {
    Col line = paper ? LINE : Col{1, 1, 1, down ? 0.95f : 0.4f}, fill = paper ? WHITE : Col{1, 1, 1, down ? 0.75f : 0.16f};
    float d = down ? 1.5f : 0;
    ui_round(x - 1.5f, y - 1.5f + d, w + 3, 33, 7, paper ? line : Col{0, 0, 0, 0.45f});
    ui_round(x, y + d, w, 30, 6, fill);
    if (!paper) ui_round(x + 1, y + 1 + d, w - 2, 28, 5, {1, 1, 1, 0.08f});
    float px = s.size() > 1 ? 13.f : 17.f;
    ink(SMALL, x + w / 2, y + 15 - px * 0.7f + d, px, s, paper || down ? LINE : Col{1, 1, 1, 0.9f}, 1);
}
static void page_moves(float x, float y, float w) {
    static const char* rows[12][2] = {{"w a s d", "run. speed builds the longer you keep it."}, {"space", "jump"}, {"shift", "slide. jump out of it to keep the speed."}, {"run at it", "vault anything up to your chest."}, {"jump at it", "climb walls and ledges."}, {"run beside", "jump next to a wall to run along it."},
        {"space", "by a wall: kick off it. hold near a wire: ride it."}, {"shift", "just before a big landing: roll, and keep your speed."}, {"q", "rewind 2.5 seconds. costs 5 off your clock."}, {"e", "crank. deadly from behind."}, {"r", "reload"}, {"1  2", "swap weapon. right mouse aims."}};
    for (int i = 0; i < 12; i++) { float yy = y + 12 + i * 29.f; ui_box(x + 34, yy + 2, 106, 23, 5, i < 8 ? GREY : YELLOW, 1.5f); ink(SMALL, x + 87, yy + 2, 15, rows[i][0], LINE, 1); ink(SMALL, x + 158, yy + 1, 17, rows[i][1]); }
    (void)w;
}
static void logo(float cx, float y, float px) {
    static const Col c[4] = {RED, YELLOW, BLUE, GREEN};
    const std::string s = "rewinders";
    float x = cx - text_w(BIG, px, s) / 2;
    for (int i = 0; i < (int)s.size(); i++) {
        std::string ch(1, s[i]);
        float w = text_w(BIG, px, ch), t = g.time * 2.2f - i * 0.45f;
        size_t from = ui.size();
        for (int k = 0; k < 12; k++) ink(BIG, x + cosf(TAU * k / 12) * px * 0.055f, y + sinf(TAU * k / 12) * px * 0.055f + px * 0.02f, px, ch, LINE);
        ink(BIG, x, y, px, ch, c[i % 4]);
        ui_xform(from, x + w / 2, y + px * 0.7f, 1 + 0.03f * sinf(t * 1.3f), 0.07f * sinf(t));
        for (size_t v = from; v < ui.size(); v++) ui[v].y += sinf(t) * px * 0.035f;
        x += w;
    }
}
static std::vector<int> standings() {
    std::vector<int> o;
    for (int i = 0; i < PLAYERS; i++) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [](int a, int b) { return g.w.winner == a || (g.w.winner != b && g.w.pl[a].kills > g.w.pl[b].kills); });
    return o;
}
static Col swatch(int i) { V3 c = COLOURS[i]; return {powf(c.x, 1 / 2.2f), powf(c.y, 1 / 2.2f), powf(c.z, 1 / 2.2f)}; }
static void score_panel(float x, float y, float w) {
    auto o = standings();
    auto head = [&](const std::string& s, Col c) { ui_grad(x, y, w, 30, fade(c, 0.95f), fade(blend(c, LINE, 0.25f), 0.8f), true); text(SMALL, x + 10, y + 1, 19, s, WHITE); text(SMALL, x + w - 10, y + 1, 19, "kills", WHITE, 2); y += 30; };
    auto row = [&](int i, Col c, float alpha) {
        const Player& p = g.w.pl[i];
        bool me = i == ME;
        ui_grad(x, y, w, 35, fade(c, alpha), fade(c, alpha * 0.75f), true);
        ui_box(x + 8, y + 6, 22, 22, 4, p.alive ? swatch(i) : MUTE, 2);
        text(SMALL, x + 42, y + 4, 19, p.name, me ? YELLOW : WHITE);
        if (p.streak >= 3) text(SMALL, x + 50 + text_w(SMALL, 19, p.name), y + 8, 14, std::to_string(p.streak) + " in a row", ORANGE);
        text(SMALL, x + w - 12, y + 3, 21, std::to_string(p.kills), me ? YELLOW : WHITE, 2);
        y += 35;
    };
    head("leader", YELLOW);
    row(o[0], {0.85f, 0.62f, 0.10f}, 0.8f);
    head("rewinders - 7", BLUE);
    for (int k = 1; k < PLAYERS; k++) row(o[k], k % 2 ? Col{0.10f, 0.09f, 0.09f} : Col{0.15f, 0.13f, 0.13f}, 0.72f);
}

static void draw_menus() {
    static State last = PLAY;
    static float open = 0;
    if (g.state != last) { last = g.state; open = 0; warm["page"] = 0; g.tab = 0; }
    open += ui_dt;
    const float w = 800, h = 462, x = VW / 2 - w / 2, y = g.state == MENU ? 208.f : 150.f;
    float page = warmth("page", true, 12);
    if (g.state == MENU || g.state == PAUSE) {
        ui_rect(0, 0, VW, VH, {0.05f, 0.05f, 0.08f, g.state == MENU ? 0.18f : 0.45f});
        if (g.state == MENU) logo(VW / 2, 34, 118);
        size_t from = ui.size();
        const bool menu = g.state == MENU;
        std::vector<std::string> tabs = menu ? std::vector<std::string>{"play", "weapons", "fighters", "settings", "moves"} : std::vector<std::string>{"paused", "weapons", "settings", "moves"};
        static const char* MENU_PAGE[5] = {"play", "weapons", "fighters", "settings", "moves"};
        static const char* PAUSE_PAGE[4] = {"paused", "weapons", "settings", "moves"};
        std::string now_ = menu ? MENU_PAGE[g.tab] : PAUSE_PAGE[g.tab];
        float py = window_(x, y, w, h, menu ? "rewinders" : "paused", "station://" + now_, tabs, g.tab);
        size_t body = ui.size();
        if (now_ == "play") {
            ui_box(x + 24, py + 20, 250, 316, 5, GREY, 2);
            ui_grad(x + 24, py + 20, 250, 316, {0.96f, 0.95f, 0.92f}, {0.78f, 0.77f, 0.74f}, false);
            ui_image(x + 24 - 13, py + 18, 276, 276, 7);
            ink(SMALL, x + 149, py + 284, 18, std::string(FIGHTERS[save.style]) + " with " + GUN_NAMES[save.gun], LINE, 1);
            xp_bar(x + 50, py + 318, 198);
            if (push("play", x + 306, py + 22, 466, 104, "play rush", 48, BLUE, WHITE) || hit[VK_RETURN]) { set_fullscreen(save.full); begin(); return; }
            ink(SMALL, x + 539, py + 142, 18, "eight players. five minutes, or first to 25 kills.", MUTE, 1);
            ink(SMALL, x + 306, py + 186, 19, "bots");
            static const char* LV[3] = {"easy", "normal", "hard"};
            for (int i = 0; i < 3; i++) if (push("lv" + std::to_string(i), x + 372 + i * 136.f, py + 182, 126, 38, LV[i], 19, save.bots == i ? YELLOW : WHITE)) { save.bots = i; write_save(); }
            if (save.games) ink(SMALL, x + 306, py + 246, 18, std::to_string(save.wins) + (save.wins == 1 ? " win, " : " wins, ") + std::to_string(save.games) + (save.games == 1 ? " match, best " : " matches, best ") + std::to_string(save.best) + " kills", MUTE);
            else ink(SMALL, x + 306, py + 246, 18, "new here? look at the moves tab first.", MUTE);
            if (push("quit", x + 646, py + 296, 126, 38, "quit", 19, RED, WHITE)) running = false;
        } else if (now_ == "paused") {
            if (push("res", x + 180, py + 46, 440, 92, "keep going", 42, BLUE, WHITE) || hit[VK_RETURN]) { g.state = PLAY; capture(true); }
            if (push("leave", x + 280, py + 178, 240, 52, "leave match", 23, RED, WHITE)) { to_menu(); return; }
            ink(SMALL, x + w / 2, py + 268, 18, "your clock is stopped while you look at this.", MUTE, 1);
        } else if (now_ == "weapons") page_weapons(x, py, w);
        else if (now_ == "fighters") page_fighters(x, py, w);
        else if (now_ == "settings") page_settings(x, py, w);
        else page_moves(x, py, w);
        for (size_t i = body; i < ui.size(); i++) { ui[i].y += (1 - page) * 14; ui[i].a *= page; }
        if (win_closed) { if (menu) running = false; else { g.state = PLAY; capture(true); } }
        ui_xform(from, VW / 2, y + h / 2, lerpf(0.86f, 1, bounce(open)), 0, clampf(open * 8, 0, 1));
    }
    if (g.state == OVER) {
        const Player& me = g.w.pl[ME];
        ui_rect(0, 0, VW, VH, {0.05f, 0.05f, 0.08f, smooth(0, 1, g.state_t) * 0.45f});
        if (g.state_t < 0.8f) { open = 0; return; }
        bool won = g.w.winner == ME;
        size_t from = ui.size();
        std::string big = won ? "you win!!" : g.w.winner >= 0 ? g.w.pl[g.w.winner].name + " wins" : "draw";
        for (int k = 0; k < 12; k++) ink(BIG, VW / 2 + cosf(TAU * k / 12) * 5, 26 + sinf(TAU * k / 12) * 5, 92, big, LINE, 1);
        ink(BIG, VW / 2, 26, 92, big, won ? YELLOW : RED, 1);
        ui_xform(from, VW / 2, 90, lerpf(0.5f, 1, bounce(open)), 0.02f * sinf(g.time * 2));
        from = ui.size();
        int none = 0;
        float py = window_(x, 160, w, 500, "results", "station://results", {}, none);
        score_panel(x + 20, py + 18, 400);
        float rx = x + 450;
        char b[96];
        auto line = [&](int n, const char* name, const std::string& v) { ink(SMALL, rx, py + 22 + n * 34.f, 18, name, MUTE); ink(SMALL, x + w - 28, py + 20 + n * 34.f, 21, v, LINE, 2); };
        line(0, "kills", std::to_string(me.kills)); line(1, "deaths", std::to_string(me.deaths)); line(2, "ran out of time", std::to_string(me.timeouts)); line(3, "rewind kills", std::to_string(me.rewind_kills)); line(4, "best run", std::to_string(me.best_streak));
        snprintf(b, sizeof b, "%.1f s", me.kills ? me.left_sum / me.kills : 0.f);
        line(5, "time left when you killed", b);
        ink(SMALL, rx, py + 240, 18, "level " + std::to_string(level())); xp_bar(rx + 80, py + 249, x + w - 28 - rx - 80);
        bool ready = g.state_t > 1.3f;
        if ((push("again", rx, py + 284, x + w - 28 - rx, 72, "play again", 32, BLUE, WHITE) || hit[VK_RETURN]) && ready) { begin(); return; }
        if (push("home", rx, py + 372, x + w - 28 - rx, 42, "back to menu", 20, WHITE) && ready) { to_menu(); return; }
        if (win_closed) { to_menu(); return; }
        ui_xform(from, VW / 2, 400, lerpf(0.86f, 1, bounce(open)), 0, clampf(open * 8, 0, 1));
    }
}

// --- in the match ------------------------------------------------------------------------
static void draw_dial(float x, float y, float R) {
    const Player& p = g.w.pl[ME];
    float turn_ = TAU / LIFE, t = clampf(g.dial, 0, LIFE);
    bool low = t < WARN, ready = p.clock > REWIND_COST + 1 && p.rewind_cd <= 0;
    size_t from = ui.size();
    ui_slice(x + 3, y + 4, 0, R + 5, 0, TAU, {0, 0, 0, 0.35f});
    ui_slice(x, y, 0, R + 5, 0, TAU, LINE);
    ui_slice(x, y, 0, R, 0, TAU, PAPER);
    ui_slice(x, y, 0, R - 2, 0, t * turn_, low ? RED : BLUE);
    if (ready) ui_slice(x, y, R - 14, R - 2, std::max(0.f, t - REWIND_COST) * turn_, t * turn_, YELLOW);
    for (int i = 0; i < 20; i++) { float a = i * turn_, r = i % 5 ? R - 7 : R - 12; ui_line(x + sinf(a) * r, y - cosf(a) * r, x + sinf(a) * R, y - cosf(a) * R, i % 5 ? 1.5f : 3.5f, LINE); }
    ui_line(x, y, x + sinf(t * turn_) * (R - 6), y - cosf(t * turn_) * (R - 6), 4.5f, LINE);
    ui_slice(x, y, 0, 25, 0, TAU, LINE);
    ink(BIG, x, y - 24, 34, std::to_string(int(ceilf(p.alive ? p.clock : 0))), low ? Col{1, 0.62f, 0.55f} : PAPER, 1);
    float beat = low ? 0.06f * std::max(0.f, sinf(g.time * (t < 4 ? 24.f : 12.f))) : 0;
    ui_xform(from, x, y, 1 + beat + g.kill_pop * 0.22f, g.kill_pop * 0.25f * sinf(g.time * 40));
}
// An ability, drawn as a little file with a folded corner. `full` is how ready it is.
static void file_icon(float x, float y, Col c, const char* key, bool rewind_, float full) {
    const float w = 46, h = 56, fold = 15;
    bool ready = full >= 1;
    Col q = ready ? c : blend(c, {0.3f, 0.3f, 0.32f}, 0.65f);
    size_t from = ui.size();
    auto page = [&](float g_, Col k) { ui_rect(x - g_, y - g_, w - fold + g_, h + g_ * 2, k); ui_rect(x + w - fold, y + fold - g_, fold + g_, h - fold + g_ * 2, k); ui_tri(x + w - fold, y - g_, x + w + g_, y + fold, x + w - fold, y + fold, k); };
    page(3, LINE); page(0, q);
    if (!ready) ui_rect(x, y + h * full, w, h * (1 - full), {0, 0, 0, 0.28f});
    ui_tri(x + w - fold, y, x + w, y + fold, x + w - fold, y + fold, blend(q, WHITE, 0.55f));
    float cx = x + w / 2, cy = y + 34;
    if (rewind_) for (float s : {-9.f, 4.f}) ui_tri(cx + s - 7, cy, cx + s + 6, cy - 11, cx + s + 6, cy + 11, {1, 1, 1, 0.85f});
    else { ui_slice(cx - 2, cy + 4, 5, 10, 0, TAU, {1, 1, 1, 0.85f}); ui_line(cx - 2, cy - 4, cx + 10, cy - 13, 5, {1, 1, 1, 0.85f}); }
    text(SMALL, x - 8, y - 14, 22, key, WHITE);
    float& a = warm[std::string("file") + key];
    if (ready && a < 0.5f) a = 1.6f; // pops when it becomes ready
    a = ready ? lerpf(a, 1, ease(9, ui_dt)) : 0;
    ui_xform(from, cx, y + h / 2, ready ? 1 + (a - 1) * 0.4f : 1);
}
static void draw_keys(float x, float y) { // x is the right edge
    const Input& c = g.in[ME];
    const float s = 34, gap = 6;
    float left = x - (s * 3 + gap * 2);
    cap(left + s + gap, y, s, "w", c.z > 0.3f);
    cap(left, y + 36, s, "a", c.x < -0.3f); cap(left + s + gap, y + 36, s, "s", c.z < -0.3f); cap(left + (s + gap) * 2, y + 36, s, "d", c.x > 0.3f);
    cap(left - 46, y + 72, 46 - gap, "shift", c.slide); cap(left, y + 72, s * 2 + gap, "", c.jump); cap(left + (s + gap) * 2, y + 72, s, "q", c.rewind);
}
static void draw_popup() {
    auto& p = g.pop;
    if (p.t <= 0) return;
    p.age += ui_dt;
    size_t from = ui.size();
    float cx = VW / 2, y = 168;
    if (!p.small_.empty()) text(BIG, cx, y, 34, p.small_, WHITE, 1);
    for (int k = 0; k < 12; k++) ink(BIG, cx + cosf(TAU * k / 12) * 4, y + 34 + sinf(TAU * k / 12) * 4, 64, p.big, LINE, 1);
    ink(BIG, cx, y + 34, 64, p.big, p.c, 1);
    if (!p.after.empty()) text(SMALL, cx, y + 116, 25, p.after, WHITE, 1);
    ui_xform(from, cx, y + 60, lerpf(0.4f, 1, bounce(p.age)), 0.025f * sinf(p.age * 5), clampf(p.t * 3, 0, 1));
}
static void draw_hud() {
    World& w = g.w;
    const Player& p = w.pl[ME];
    float cx = VW / 2, cy = VH / 2, sp = hypotf(p.v.x, p.v.z);
    char b[64];
    // Wind lines when you are really moving
    if (p.alive && sp > 11.5f) {
        float a = clampf((sp - 11.5f) / 5, 0, 1) * 0.4f;
        uint32_t seed = uint32_t(g.time * 24);
        for (int i = 0; i < 22; i++) { float t = hash3(i, seed, 1) / 4294967296.f * TAU, r = 330 + 160 * (hash3(i, seed, 2) / 4294967296.f), l = 60 + 130 * (hash3(i, seed, 3) / 4294967296.f); ui_line(cx + cosf(t) * r * 1.5f, cy + sinf(t) * r, cx + cosf(t) * (r + l) * 1.5f, cy + sinf(t) * (r + l), 2, {1, 1, 1, a}); }
    }
    // Top: mode, time, what to do
    int s = int(ceilf(std::max(0.f, w.left)));
    if (w.countdown > 0) text(BIG, cx, 14, 30, "round starts in " + std::to_string(int(ceilf(w.countdown))) + "s", WHITE, 1);
    else {
        float tw = text_w(SMALL, 19, "rush");
        text(SMALL, cx, 8, 19, "rush", YELLOW, 1);
        mini_dial(cx - tw / 2 - 18, 22, 8, clampf(w.left / MATCH, 0, 1), YELLOW); mini_dial(cx + tw / 2 + 18, 22, 8, clampf(w.left / MATCH, 0, 1), YELLOW);
        snprintf(b, sizeof b, "time left: %d:%02d", s / 60, s % 60);
        text(BIG, cx, 28, 28, w.overtime ? "tie-break" : b, w.final_wind ? Col{1, 0.62f, 0.5f} : WHITE, 1);
        text(SMALL, cx, 66, 16, w.overtime ? "last one running wins!" : w.final_wind ? "final wind! ten second clocks" : "first to 25 kills wins", WHITE, 1);
    }
    // Where you stand, top left
    auto o = standings();
    int place = 1;
    for (int i = 0; i < PLAYERS; i++) place += w.pl[i].kills > p.kills;
    static const char* TH[8] = {"1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th"};
    text(BIG, 24, 12, 44, TH[place - 1], place == 1 ? YELLOW : WHITE);
    text(SMALL, 26, 66, 19, std::to_string(p.kills) + (p.kills == 1 ? " kill" : " kills"), WHITE);
    if (place > 1) text(SMALL, 26, 90, 16, w.pl[o[0]].name + " has " + std::to_string(w.pl[o[0]].kills), {1, 1, 1, 0.8f});
    // Abilities
    file_icon(30, 292, BLUE, "q", true, p.alive ? (p.clock <= REWIND_COST + 1 ? 0 : 1 - clampf(p.rewind_cd / REWIND_WAIT, 0, 1)) : 0);
    file_icon(30, 380, RED, "e", false, 1 - clampf(p.melee_cd / WEAPONS[CRANK].gap, 0, 1));
    // Kill feed
    for (size_t i = 0; i < g.feed.size(); i++) {
        auto& f = g.feed[g.feed.size() - 1 - i];
        float a = clampf(f.t * 2, 0, 1), in_ = smooth(4, 3.75f, f.t), fy = cy + 66 - i * 32.f, rx = VW - 16 + (1 - in_) * 120;
        std::string mid = f.by.empty() ? "" : f.by + " ";
        float ww = text_w(SMALL, 17, mid) + text_w(SMALL, 17, f.who) + text_w(SMALL, 14, f.how) + 40;
        ui_grad(rx - ww, fy, ww, 27, fade(f.mine ? Col{0.75f, 0.52f, 0.05f, 0.0f} : Col{0, 0, 0, 0}, a), fade(f.mine ? Col{0.95f, 0.70f, 0.10f, 0.75f} : Col{0, 0, 0, 0.55f}, a), true);
        float tx = rx - 12;
        text(SMALL, tx, fy + 1, 17, f.who, fade(WHITE, a), 2); tx -= text_w(SMALL, 17, f.who) + 10;
        text(SMALL, tx, fy + 3, 14, f.how, fade(f.mine ? WHITE : YELLOW, a), 2); tx -= text_w(SMALL, 14, f.how) + 8;
        if (!f.by.empty()) text(SMALL, tx, fy + 1, 17, f.by, fade(WHITE, a), 2);
    }
    // Bottom right: keys and level
    if (save.keys) draw_keys(VW - 26, VH - 178);
    text(SMALL, VW - 26, VH - 60, 17, "level " + std::to_string(level()), WHITE, 2);
    xp_bar(VW - 176, VH - 30, 150);

    bool board = keys[VK_TAB] || w.countdown > 0;
    float slide_in = warmth("board", board, 14);
    if (slide_in > 0.02f) score_panel(VW - (396 + 20) * slide_in, 108, 396);
    draw_popup();
    if (w.countdown > 0) {
        float f = w.countdown - floorf(w.countdown);
        size_t from = ui.size();
        for (int k = 0; k < 12; k++) ink(BIG, cx + cosf(TAU * k / 12) * 6, cy + 10 + sinf(TAU * k / 12) * 6, 130, std::to_string(int(ceilf(w.countdown))), LINE, 1);
        ink(BIG, cx, cy + 10, 130, std::to_string(int(ceilf(w.countdown))), YELLOW, 1);
        ui_xform(from, cx, cy + 100, 1 + 0.5f * smooth(0.75f, 1, f), 0);
    }
    if (w.countdown > 0 || !p.alive) { // choosing a weapon
        if (!p.alive && !p.out) { snprintf(b, sizeof b, "winding up in %.1f", std::max(0.f, 2 - p.dead_t)); text(SMALL, cx, cy + 40, 22, b, WHITE, 1); }
        if (p.out) text(SMALL, cx, cy + 40, 22, "watching the tie-break", WHITE, 1);
        else for (int i = 0; i < 4; i++) { float x = cx - 314 + i * 160.f; ui_box(x, VH - 116, 148, 46, 8, save.gun == i ? YELLOW : Col{1, 1, 1, 0.85f}, 2.5f); ink(SMALL, x + 74, VH - 112, 20, std::to_string(i + 1) + " " + GUN_NAMES[i], LINE, 1); }
        return;
    }
    // Crosshair
    if (p.rewinding < 0) {
        int wp = p.weapon();
        float gap = wp == KNOCKER ? 20.f : wp == RATCHET ? 10.f : 6.f, l = 7;
        gap = lerpf(gap, gap * 0.6f, g.zoom) + std::max(0.f, 0.15f - p.shot_t) * 50 + (sp > RUN ? 2.f : 0.f);
        for (int k = 0; k < 4; k++) { float a = k * PI / 2, c = cosf(a), n = sinf(a); ui_line(cx + c * (gap - 1.5f), cy + n * (gap - 1.5f), cx + c * (gap + l + 1.5f), cy + n * (gap + l + 1.5f), 5.5f, {0, 0, 0, 0.8f}); ui_line(cx + c * gap, cy + n * gap, cx + c * (gap + l), cy + n * (gap + l), 2.5f, WHITE); }
        ui_slice(cx, cy, 0, 3.2f, 0, TAU, {0, 0, 0, 0.8f}); ui_slice(cx, cy, 0, 1.8f, 0, TAU, WHITE);
        if (g.hitmark > 0) for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2, c = cosf(a), n = sinf(a), r = 11 + 5 * g.hitmark; ui_line(cx + c * (r - 1), cy + n * (r - 1), cx + c * (r + 13), cy + n * (r + 13), 6, {0, 0, 0, 0.7f * g.hitmark}); ui_line(cx + c * r, cy + n * r, cx + c * (r + 12), cy + n * (r + 12), 3, fade(YELLOW, g.hitmark)); }
    }
    if (p.clock < WARN) { // points at the nearest enemy
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < PLAYERS; i++) if (i != ME && w.pl[i].alive) { float d = len(w.pl[i].p - p.p); if (d < bd) { bd = d; best = i; } }
        if (best >= 0) { V3 d = w.pl[best].p - p.p; float a = -wrap(atan2f(-d.x, -d.z) - g.yaw); ui_slice(cx, cy, 56, 66, a - 0.31f, a + 0.31f, {0, 0, 0, 0.6f}); ui_slice(cx, cy, 58, 64, a - 0.28f, a + 0.28f, RED); }
    }
    if (g.kill_t > 0) {
        float a = clampf(g.kill_t * 3, 0, 1);
        size_t from = ui.size();
        text(SMALL, cx, cy + 44, 24, g.kill_a, fade(WHITE, a), 1);
        text(SMALL, cx, cy + 74, 19, g.kill_b, fade(YELLOW, a), 1);
        ui_xform(from, cx, cy + 66, lerpf(0.5f, 1, bounce(1.3f - g.kill_t)));
    }
    // Clock, with health to the left, ammo to the right and speed above
    const float dx = cx, dy = VH - 86;
    draw_dial(dx, dy, 60);
    text(BIG, dx - 88, dy - 44, 54, std::to_string(int(ceilf(p.hp))), p.hp < 35 ? Col{1, 0.5f, 0.45f} : WHITE, 2);
    ui_rect(dx - 208, dy + 28, 120, 10, LINE); ui_rect(dx - 206, dy + 30, 116, 6, {1, 1, 1, 0.3f});
    ui_rect(dx - 206, dy + 30, 116 * clampf(p.hp / 100, 0, 1), 6, p.hp < 35 ? RED : GREEN);
    int ammo = p.ammo[p.slot], mag = WEAPONS[p.weapon()].mag;
    text(BIG, dx + 88, dy - 44, 54, p.reload > 0 ? "..." : std::to_string(ammo), ammo <= mag / 4 ? Col{1, 0.5f, 0.45f} : WHITE);
    text(SMALL, dx + 90, dy + 20, 19, p.slot ? "winder" : GUN_NAMES[p.main], WHITE);
    float flow = p.k.flow;
    ui_rect(dx - 52, dy - 92, 104, 9, LINE); ui_rect(dx - 50, dy - 90, 100, 5, {1, 1, 1, 0.3f});
    ui_grad(dx - 50, dy - 90, 100 * flow, 5, BLUE, YELLOW, true);
    snprintf(b, sizeof b, "%.0f", sp);
    text(SMALL, dx, dy - 118, 18, b, sp > 11.5f ? YELLOW : WHITE, 1);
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
