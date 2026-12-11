// What's drawn over the game: the HUD, and the menus. Flat, quiet, one accent colour.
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
    float u = 2 + (tile % 4) / 4.f, v = (tile / 4) / 3.f;
    const float q[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
    for (auto& k : q) ui.push_back({x + w * k[0], y + h * k[1], u + (0.012f + 0.976f * k[0]) / 4, v + (0.012f + 0.976f * (1 - k[1])) / 3, 1, 1, 1, 1});
}
static void ink(int f, float x, float y, float px, const std::string& s, Col c = LINE, int align = 0) { text(f, x, y, px, s, c, align, false); } // no outline, for paper
// --- controls: flat, quiet, one accent colour -------------------------------------------
static const Col ACCENT{1, 0.76f, 0.33f}, DANGER{1, 0.36f, 0.29f}, PANEL{0.05f, 0.05f, 0.056f, 0.86f}, FAINT{1, 1, 1, 0.12f}, SOFT{1, 1, 1, 0.6f};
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
static void text_box(const std::string& id, float x, float y, float w, std::string& s, size_t most, const char* hint, bool address) {
    bool over = hover(x, y, w, 38);
    if (mouse_hit && !over && typing == id) { typing.clear(); write_save(); }
    if (clicked(over)) typing = id;
    bool on = typing == id;
    if (on) for (char c : typed) {
        if (c == 8) { if (!s.empty()) s.pop_back(); }
        else if (c == 13) { typing.clear(); write_save(); }
        else if (s.size() < most && (address ? (c >= '0' && c <= '9') || c == '.' : (c > 32 && c < 127))) s += c;
    }
    ui_rect(x, y, w, 38, {1, 1, 1, on ? 0.14f : 0.07f}); ui_rect(x, y + 36, w, 2, on ? ACCENT : FAINT);
    ink(SMALL, x + 14, y + 8, 18, s.empty() && !on ? hint : s + (on && fmodf(g.time, 1) < 0.5f ? "|" : ""), s.empty() && !on ? Col{1, 1, 1, 0.4f} : WHITE);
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
    for (int i = 0; i < PLAYERS; i++) o.push_back(i);
    std::stable_sort(o.begin(), o.end(), [](int a, int b) { const Player &p = g.w.pl[a], &q = g.w.pl[b]; return p.lives != q.lives ? p.lives > q.lives : p.kills > q.kills; });
    return o;
}

// --- what you can earn ---------------------------------------------------------------------
static const char* GLOVE_NAMES[4] = {"Springers", "Clappers", "Hammers", "Pinchers"};
static const char* GLOVE_SMASH[4] = {"Smash: the glove flies out on its spring. Seven metres, if you aim.", "Smash: a thunderclap that hits everyone around you.", "Smash: slam the ground. In the air, dive at it.", "Smash: grab someone, throw them behind you, steal time."};
static const char* GLOVE_FEEL[4] = {"All-round. Three-hit combo, longest reach.", "Fast, and hits everyone in front of you.", "Slow and heavy. Two-hit combo, huge shove.", "Quick four-hit combo. Steals the most time from behind."};
static const char* FIGHTERS[6] = {"Conductor", "Drummer", "Acrobat", "Knight", "Robot", "Diver"};
static const char* PAINT_NAMES[PAINT_COUNT] = {"Station blue", "Fern", "Mustard", "Plum", "Orange", "Teal", "Soot", "Rose", "Brick", "Mint", "Ivory", "Gold"};
static const int FIGHTER_AT[6] = {1, 1, 1, 3, 5, 8}, PAINT_AT[PAINT_COUNT] = {1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 4, 10}, TRAIL_AT[5] = {1, 2, 4, 7, 1}, FINISHER_AT[4] = {1, 2, 4, 6}; // the level that unlocks each
struct Feat { const char *name, *what; const int* have; int need; };
static const Feat FEATS[] = {
    {"First Wind", "Win a fight", &save.kills, 1}, {"Clockwork", "100 kills", &save.kills, 100}, {"Thousand Ticks", "1,000 kills", &save.kills, 1000}, {"Overwound", "5 kills in one life", &save.streak, 5},
    {"Back Already", "10 rewind kills", &save.rewinds, 10}, {"Pickpocket", "Steal time 100 times", &save.steals, 100}, {"Untouchable", "50 perfect blocks", &save.parries, 50}, {"Heavy Hands", "50 smash kills", &save.smashes, 50},
    {"Headcase", "25 stomps", &save.stomps, 25}, {"Mind the Gap", "10 train or fall kills", &save.hazards, 10}, {"Station Master", "Win 10 matches", &save.wins, 10}, {"Regular", "Play 25 matches", &save.games, 25}};
constexpr int FEAT_COUNT = 12;
static bool earned(int i) { return *FEATS[i].have >= FEATS[i].need; }
static std::string thousands(int n) { std::string s = std::to_string(n); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return s; }
// --- pages ---------------------------------------------------------------------------------
// Slides something in, one piece after another.
static void reveal(size_t from, float t, int i, float dx = -26) { float f = smooth(0, 0.26f, t - i * 0.04f); for (size_t v = from; v < ui.size(); v++) { ui[v].x += (1 - f) * dx; ui[v].a *= f; } }
static bool big_button(const std::string& id, float x, float y, float w, float h, const std::string& label, float px) { // lifts as you reach for it
    bool over = hover(x, y, w, h);
    float a = warmth(id, over, 18), down = warmth(id + "d", over && keys[VK_LBUTTON], 30), lift = -4 * a + 6 * down;
    ui_rect(x, y + 6, w, h, {0, 0, 0, 0.35f + 0.15f * a});
    ui_rect(x, y + lift, w, h, blend(ACCENT, WHITE, a * 0.3f));
    ink(SMALL, x + w / 2, y + lift + h / 2 - px * 0.6f, px, label, LINE, 1);
    return clicked(over);
}
static void page_play(float t) {
    float y = 176;
    for (int i = 0; i < MODE_COUNT; i++) { // the chosen one grows, the rest make room
        std::string id = "mode" + std::to_string(i);
        float a = warmth(id, save.mode == i, 13), px = lerpf(24, 42, a), h = px * 1.3f + 30 * a;
        bool over = hover(40, y, 460, h);
        float hv = warmth(id + "h", over);
        size_t from = ui.size();
        ink(BIG, 48 + 8 * hv * (1 - a), y, px, MODES[i].name, blend(SOFT, WHITE, std::max(a, hv)));
        if (a > 0.02f) ink(SMALL, 50, y + px * 1.3f - 2, 17, MODES[i].what, fade(ACCENT, a * a));
        reveal(from, t, i);
        if (clicked(over)) { save.mode = i; write_save(); }
        y += h + 7;
    }
    size_t from = ui.size();
    ink(SMALL, 48, 588, 14, "Map", SOFT);
    for (int i = 0; i < MAP_COUNT; i++) if (chip("map" + std::to_string(i), 48 + i * 128.f, 614, 120, MAP_NAMES[i], save.map == i)) { save.map = i; write_save(); fresh_match(); g.w.countdown = 0; }
    ink(SMALL, 338, 588, 14, "Bots", SOFT);
    static const char* LV[3] = {"Easy", "Normal", "Hard"};
    for (int i = 0; i < 3; i++) if (chip("lv" + std::to_string(i), 338 + i * 98.f, 614, 90, LV[i], save.bots == i)) { save.bots = i; write_save(); }
    reveal(from, t, 6);
    from = ui.size();
    bool go = big_button("start", VW - 328, 588, 280, 72, "Start", 28) || (hit[VK_RETURN] && typing.empty());
    reveal(from, t, 5, 26);
    if (go) { set_fullscreen(save.full); begin(); }
}
static void page_gloves(float t) {
    const Glove& k = GLOVES[save.glove];
    size_t from = ui.size();
    ink(BIG, 48, 176, 42, GLOVE_NAMES[save.glove], WHITE); ink(SMALL, 50, 232, 18, GLOVE_FEEL[save.glove], SOFT);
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
static void pick(const char* id, float& y, float t, int order, const char* label, int& v, const char* const* names, const int* at, int n, const char* hint) {
    int l = level(), next = 99; const char* what = "";
    for (int i = 0; i < n; i++) if (at[i] > l && at[i] < next) { next = at[i]; what = names[i]; }
    if (v >= n || at[v] > l) v = 0;
    bool over = hover(40, y, 380, 72);
    float a = warmth(id, over);
    size_t from = ui.size();
    if (a > 0.02f) ui_rect(40, y, 3, 60, fade(ACCENT, a));
    float x = 48 + 10 * a;
    ink(SMALL, x, y, 14, label, SOFT); ink(BIG, x, y + 15, 28, names[v], blend(WHITE, ACCENT, a));
    ink(SMALL, x, y + 50, 13, hint ? hint : next < 99 ? std::string(what) + " at level " + std::to_string(next) : "Everything unlocked", {1, 1, 1, 0.62f});
    reveal(from, t, order);
    if (clicked(over)) { do v = (v + 1) % n; while (at[v] > l); write_save(); g.show_off = 0; }
    y += 86;
}
static void page_style(float t) {
    static const char* titles[FEAT_COUNT + 1]; static int at[FEAT_COUNT + 1];
    titles[0] = "None"; at[0] = 1;
    for (int i = 0; i < FEAT_COUNT; i++) { titles[i + 1] = FEATS[i].name; at[i + 1] = earned(i) ? 1 : 1000; }
    float y = 170;
    pick("st1", y, t, 0, "Fighter", save.style, FIGHTERS, FIGHTER_AT, 6, nullptr); pick("st2", y, t, 1, "Paint", save.paint, PAINT_NAMES, PAINT_AT, PAINT_COUNT, nullptr); pick("st3", y, t, 2, "Speed ribbon", save.trail, TRAILS, TRAIL_AT, 5, nullptr);
    pick("st4", y, t, 3, "Finisher", save.finisher, FINISHERS, FINISHER_AT, 4, nullptr); pick("st5", y, t, 4, "Title", save.title, titles, at, FEAT_COUNT + 1, "Earn titles on the Progress page");
    ink(SMALL, VW / 2, 668, 14, "Looks never change how you fight. Click one to change it.", SOFT, 1);
}
static void page_online(float x, float y, float w) {
    static std::string address;
    ink(SMALL, x + 16, y + 8, 17, "Your name", SOFT);
    text_box("name", x + 150, y, 220, save.name, 12, "Player", false);
    y += 56;
    if (button("host", x, y, w, 48, std::string("Host ") + MODES[save.mode].name + " on " + MAP_NAMES[save.map], 19, true)) { if (save.name.empty()) save.name = "Player"; host_match(); return; }
    y += 58;
    ink(SMALL, x + 16, y, 15, "Friends on your network will see it. Your address is " + net_address + ".", SOFT); y += 22;
    ink(SMALL, x + 16, y, 15, "Over the internet, your router must forward UDP port 27020 to this PC.", SOFT); y += 40;
    ink(SMALL, x + 16, y + 8, 17, "Join address", SOFT);
    text_box("address", x + 150, y, 220, address, 15, "192.168.1.20", true);
    if (button("join", x + 384, y, w - 384, 38, "Join", 18, false, online == OFFLINE)) join_match(address);
    y += 62;
    ink(SMALL, x + 16, y, 17, finder.games.empty() ? "Looking for games on your network..." : "On your network", SOFT); y += 30;
    for (auto& it : finder.games) if (row(std::string("game") + it.ip, x, y, w, std::string(it.what.name) + "'s match", std::string(MODES[it.what.mode].name) + ", " + MAP_NAMES[it.what.map] + ", " + std::to_string(it.what.people) + " of 8")) { join_match(it.ip); return; }
    if (!net_note.empty()) ink(SMALL, x + 16, 640, 18, net_note, ACCENT);
}
static void page_progress(float x, float y, float w) {
    float f; int l = level(&f);
    ink(BIG, x, y - 6, 34, "Level " + std::to_string(l), WHITE); meter(x + 190, y + 16, w - 190, f); y += 52;
    const struct { const char* n; std::string v; } st[6] = {{"Kills", thousands(save.kills)}, {"Deaths", thousands(save.deaths)}, {"Matches", thousands(save.games)}, {"Wins", thousands(save.wins)}, {"Best match", thousands(save.best)}, {"Best run", thousands(save.streak)}};
    for (int i = 0; i < 6; i++) { float sx = x + i * w / 6; ink(SMALL, sx, y, 24, st[i].v, WHITE); ink(SMALL, sx, y + 30, 14, st[i].n, SOFT); }
    y += 74;
    for (int i = 0; i < FEAT_COUNT; i++) {
        float sx = x + (i % 2) * (w / 2 + 10), sy = y + (i / 2) * 52.f, sw = w / 2 - 10;
        bool done = earned(i);
        ink(SMALL, sx, sy, 17, FEATS[i].name, done ? ACCENT : WHITE); ink(SMALL, sx + sw, sy + 2, 14, done ? "Done" : FEATS[i].what, SOFT, 2);
        meter(sx, sy + 28, sw, float(*FEATS[i].have) / FEATS[i].need, done ? ACCENT : Col{1, 1, 1, 0.6f});
    }
}
static void page_settings(float x, float y, float w) {
    auto flip = [&](const char* id, const char* name, int& v) { bool c = row(id, x, y, w, name, v ? "On" : "Off", false, 36); if (c) { v = !v; write_save(); } return c; };
    if (flip("s1", "Fullscreen", save.full) && g.state != MENU) set_fullscreen(save.full);
    flip("s2", "High graphics", save.high); flip("s3", "Show keys on screen", save.keys);
    auto pct = [](float v) { return std::to_string(int(v * 100 + 0.5f)) + "%"; };
    slider("s4", x, y, w, "Volume", save.volume, 0, 1, pct(save.volume)); slider("s8", x, y, w, "Music", save.music, 0, 1, pct(save.music)); slider("s5", x, y, w, "Mouse speed", save.sens, 0.2f, 3, pct(save.sens));
    slider("s6", x, y, w, "Field of view", save.fov, 80, 125, std::to_string(int(save.fov + 0.5f))); slider("s7", x, y, w, "Camera lean", save.tilt, 0, 1.5f, pct(save.tilt)); slider("s9", x, y, w, "Screen shake", save.shake, 0, 1, pct(save.shake)); slider("s0", x, y, w, "Speed effects", save.fx, 0, 1, pct(save.fx));
}
static void page_moves(float x, float y, float w) {
    static const char* rows[13][2] = {{"Left click", "Punch. Keep clicking for a combo."}, {"Hold after a punch", "Wind up a smash. Let go to throw it."}, {"Right click", "Block. At the last moment, it stuns them."}, {"E", "Kick. Breaks a block."}, {"Q", "Rewind 2.5 seconds. Costs 5."}, {"Hit their back", "The key is the weak spot. It steals time."}, {"Land on heads", "Stomp, and bounce."},
        {"Shift", "Slide on the ground. Dash in the air."}, {"Shift on landing", "Roll out of a big fall."}, {"Run at things", "Vault. Jump first to climb."}, {"Jump by a wall", "Run along it. Space again kicks off."}, {"Space at a wire", "Hold it to ride."}, {"Go fast", "Speed adds damage."}};
    for (auto& r : rows) { ink(SMALL, x, y, 17, r[0], ACCENT); ink(SMALL, x + 190, y, 17, r[1], WHITE); rule_(x, y + 27, w); y += 34; }
}
static void score_rows(float x, float y, float w) {
    auto o = standings();
    for (int k = 0; k < PLAYERS; k++) {
        const Player& p = g.w.pl[o[k]];
        float yy = y + k * 40.f;
        Col c = o[k] == ME ? ACCENT : WHITE;
        rule_(x, yy, w);
        ink(SMALL, x, yy + 10, 17, std::to_string(k + 1), {1, 1, 1, 0.45f}); ui_rect(x + 28, yy + 13, 4, 16, swatch(o[k]));
        ink(SMALL, x + 44, yy + 9, 19, p.name, c); if (o[k] == ME && save.title) ink(SMALL, x + 54 + text_w(SMALL, 19, p.name), yy + 13, 14, FEATS[save.title - 1].name, SOFT); ink(SMALL, x + w - 70, yy + 11, 16, std::to_string(p.deaths), {1, 1, 1, 0.4f}, 2); ink(SMALL, x + w, yy + 9, 19, std::to_string(p.kills), c, 2);
    }
}
static void wordmark(float x, float y, float px) {
    float t = 1 - fmodf(g.time, 20) / 20, r = px * 0.36f, cy = y + px * 0.62f;
    ui_rect(x + r - 4, cy - r - 10, 8, 8, WHITE); disc(x + r, cy, r, WHITE); disc(x + r, cy, r - 4, {0.05f, 0.05f, 0.056f}); ui_slice(x + r, cy, 0, r - 7, 0, TAU * t, ACCENT);
    float cx = x + r * 2 + 20;
    for (char c : std::string("REWINDERS")) { std::string s(1, c); ink(BIG, cx, y, px, s, WHITE); cx += text_w(BIG, px, s) + px * 0.09f; }
}
static void draw_menus() {
    static State last = PLAY;
    static float open = 0, page_t = 0, line_x = 330, line_w = 40;
    if (g.state != last) { last = g.state; open = 0; g.tab = 0; g.page.clear(); typing.clear(); }
    open += ui_dt; page_t += ui_dt;
    if (g.state == MENU || g.state == PAUSE) {
        const bool menu = g.state == MENU;
        static const std::vector<std::string> HOME = {"Play", "Online", "Loadout", "Style", "Progress", "Settings", "Moves", "Quit"}, HALT = {"Resume", "Loadout", "Settings", "Moves", "Leave match"};
        const auto& names = menu ? HOME : HALT;
        std::string page = !menu && !g.tab ? "" : names[g.tab];
        const bool staged = page == "Play" || page == "Loadout" || page == "Style"; // the fighter has the middle to themselves
        float plain = warmth("plain", !staged && !page.empty(), 10);
        if (!menu) ui_rect(0, 0, VW, VH, {0.03f, 0.03f, 0.035f, 0.62f * smooth(0, 0.15f, open)});
        ui_grad(0, 0, VW * 0.5f, VH, {0.03f, 0.03f, 0.035f, 0.8f}, {0.03f, 0.03f, 0.035f, 0}, true); ui_grad(0, VH - 220, VW, 220, {0.03f, 0.03f, 0.035f, 0}, {0.03f, 0.03f, 0.035f, 0.75f}, false);
        float right = warmth("right", page == "Loadout", 10);
        if (right > 0.01f) ui_grad(VW * 0.62f, 84, VW * 0.38f, VH - 84, {0.03f, 0.03f, 0.035f, 0}, {0.03f, 0.03f, 0.035f, 0.85f * right}, true);
        if (plain > 0.01f) ui_rect(0, 84, 680, VH - 84, {0.03f, 0.03f, 0.035f, 0.72f * plain});
        ui_rect(0, 0, VW, 84, {0.03f, 0.03f, 0.035f, 0.78f});
        wordmark(48, 22, 30);
        float x = 330, want_x = x, want_w = 40;
        int pick_ = -1;
        for (int i = 0; i < (int)names.size(); i++) {
            float w = text_w(SMALL, 19, names[i]);
            bool here = i == g.tab && (menu || i), over = hover(x - 12, 14, w + 24, 60);
            float a = warmth("nav" + names[i], over);
            ink(SMALL, x, 30 - 2 * a, 19, names[i], here ? WHITE : blend(SOFT, WHITE, a));
            if (here) { want_x = x; want_w = w; }
            if (clicked(over)) pick_ = i;
            x += w + 36;
        }
        line_x = lerpf(line_x, want_x, ease(16, ui_dt)); line_w = lerpf(line_w, want_w, ease(16, ui_dt)); // the underline glides between tabs
        if (menu || g.tab) ui_rect(line_x, 62, line_w, 3, ACCENT);
        float f; int lv = level(&f);
        if (menu) { ink(SMALL, VW - 48, 26, 17, "Level " + std::to_string(lv), WHITE, 2); meter(VW - 128, 56, 80, f); }
        if (!menu && (pick_ == 0 || (hit[VK_RETURN] && open > 0.2f))) { g.state = PLAY; capture(true); return; }
        if (pick_ == (int)names.size() - 1) { if (menu) running = false; else to_menu(); return; }
        if (pick_ >= 0) g.tab = pick_;
        page = !menu && !g.tab ? "" : names[g.tab];
        if (page != g.page) { g.page = page; page_t = 0; typing.clear(); net_note.clear(); if (page == "Online") net_address = testing ? "192.168.1.20" : net::my_address(); }
        if (page == "Online" && !testing) finder.look(now()); else finder.close();
        size_t from = ui.size();
        if (page == "Play") page_play(page_t); else if (page == "Loadout") page_gloves(page_t); else if (page == "Style") page_style(page_t);
        else if (!page.empty()) {
            if (page == "Online") page_online(48, 140, 584); else if (page == "Progress") page_progress(48, 140, 584); else if (page == "Settings") page_settings(48, 130, 584); else page_moves(48, 140, 584);
            reveal(from, page_t, 0);
        }
        if (!menu && page.empty()) { ink(BIG, VW / 2, 300, 44, "Paused", WHITE, 1); if (big_button("resume", VW / 2 - 140, 380, 280, 68, "Keep fighting", 24)) { g.state = PLAY; capture(true); } }
    }
    if (g.state == OVER) {
        const Player& me = g.w.pl[ME];
        const Mode& m = g.w.rule();
        float t = g.state_t;
        ui_grad(0, 0, VW * 0.5f, VH, {0.03f, 0.03f, 0.035f, 0.86f * smooth(0, 0.5f, t)}, {0.03f, 0.03f, 0.035f, 0}, true); ui_grad(VW * 0.6f, 0, VW * 0.4f, VH, {0.03f, 0.03f, 0.035f, 0}, {0.03f, 0.03f, 0.035f, 0.92f * smooth(0, 0.5f, t)}, true);
        int win = g.w.winner;
        bool won = win >= 0 && (win == ME || (m.teams && win % 2 == ME % 2));
        std::string big = won ? "You win" : win < 0 ? "Draw" : m.teams ? (win % 2 ? "Red wins" : "Blue wins") : std::string(g.w.pl[win].name) + " wins";
        size_t from = ui.size();
        ink(BIG, 48, 46, 62, big, won ? ACCENT : WHITE);
        ui_xform(from, 48, 90, lerpf(1.25f, 1, smooth(0, 0.35f, t)), 0, smooth(0, 0.2f, t));
        ink(SMALL, 50, 128, 18, std::string(m.name) + " on " + MAP_NAMES[std::max(0, map_now)], SOFT);
        auto o = standings();
        for (int k = 0; k < PLAYERS; k++) {
            from = ui.size();
            const Player& p = g.w.pl[o[k]];
            float y = 178 + k * 43.f;
            Col c = o[k] == ME ? ACCENT : WHITE;
            rule_(48, y, 380); ink(SMALL, 48, y + 11, 16, std::to_string(k + 1), {1, 1, 1, 0.45f}); ui_rect(74, y + 13, 4, 18, swatch(o[k])); ink(SMALL, 90, y + 10, 20, p.name, c); ink(SMALL, 428, y + 10, 20, std::to_string(p.kills), c, 2);
            reveal(from, t - 0.3f, k);
        }
        float rx = VW - 328;
        char b[32]; snprintf(b, sizeof b, "%.1f", me.kills ? me.left_sum / me.kills : 0.f);
        const struct { const char* n; std::string v; } st[6] = {{"Kills", std::to_string(me.kills)}, {"Deaths", std::to_string(me.deaths)}, {"Rewind kills", std::to_string(me.rewind_kills)}, {"Best run", std::to_string(me.best_streak)}, {"Ran out of time", std::to_string(me.timeouts)}, {"Seconds to spare", b}};
        for (int i = 0; i < 6; i++) { from = ui.size(); float x = rx + (i % 2) * 150, y = 178 + (i / 2) * 92.f; ink(BIG, x, y, 40, st[i].v, WHITE); ink(SMALL, x, y + 50, 15, st[i].n, SOFT); reveal(from, t - 0.5f, i, 26); }
        float f; int lv = level(&f);
        ink(SMALL, rx, 474, 16, "Level " + std::to_string(lv), SOFT); meter(rx, 502, 280, f * smooth(0.6f, 1.6f, t));
        bool ready = t > 1;
        from = ui.size();
        bool again = false, home = false;
        if (online == GUEST) ink(SMALL, rx, 560, 17, "Waiting for the host...", SOFT); else again = big_button("again", rx, 536, 280, 68, "Play again", 24);
        home = button("home", rx, 624, 280, 44, "Menu", 18, false);
        reveal(from, t - 0.7f, 0, 26);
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
