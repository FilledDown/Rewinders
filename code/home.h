// The front door: the block logo, the home screen, choosing a match, and the Community page.
#pragma once

// --- the logo: letters stacked from blocks, like the fighters ------------------------------------
static const char* GLYPH(char c) { // five rows each, '1' is a block
    switch (c) {
    case 'R': return "1110,1001,1110,1010,1001";
    case 'E': return "1111,1000,1110,1000,1111";
    case 'W': return "10001,10001,10101,10101,01010";
    case 'I': return "111,010,010,010,111";
    case 'N': return "1001,1101,1011,1001,1001";
    case 'D': return "1110,1001,1001,1001,1110";
    case 'S': return "0111,1000,0110,0001,1110";
    }
    return "0";
}
static void block(float x, float y, float s, Col face, Col side) { // one block: its side first, then its face with a lit top edge
    const float d = s * 0.42f;
    ui_rect(x + d * 0.33f, y + d * 0.33f, s, s, side); ui_rect(x + d * 0.66f, y + d * 0.66f, s, s, side); ui_rect(x + d, y + d, s, s, blend(side, LINE, 0.35f));
    ui_rect(x, y, s, s, face); ui_rect(x, y, s, s * 0.18f, blend(face, WHITE, 0.6f)); ui_rect(x + s * 0.82f, y, s * 0.18f, s, blend(face, LINE, 0.12f));
}
// `born`: seconds since it appeared. Letters drop in one by one; after that a ripple runs through them now and then.
static void logo(float x, float y, float s, float born, bool emblem = true) {
    static const float TILT[9] = {-0.05f, 0.03f, -0.02f, 0.04f, -0.03f, 0.02f, -0.04f, 0.03f, -0.02f}, LIFT[9] = {2, -3, 1, -2, 3, -1, 2, -3, 1};
    const Col face{0.97f, 0.95f, 0.9f}, side{0.42f, 0.55f, 0.06f};
    if (emblem) { // a stopwatch of blocks, its hand winding backwards
        const float r = s * 2.6f, cx = x + r, cy = y + s * 2.5f;
        for (int k = 0; k < 16; k++) { float a = TAU * k / 16; block(cx + sinf(a) * r - s / 2, cy - cosf(a) * r - s / 2, s * 0.92f, k % 4 ? face : ACCENT, side); }
        block(cx - s / 2, cy - r - s * 1.5f, s, face, side);
        const float a = -g.time * 1.4f;
        ui_line(cx, cy, cx + sinf(a) * r * 0.72f, cy - cosf(a) * r * 0.72f, s * 0.5f, ACCENT);
        disc(cx, cy, s * 0.45f, face);
        for (int k = 0; k < 2; k++) { float tx = cx - s * 0.9f + k * s * 0.85f; ui_tri(tx, cy + s * 1.35f, tx + s * 0.8f, cy + s * 0.95f, tx + s * 0.8f, cy + s * 1.75f, fade(face, 0.75f)); } // the rewind mark
        x += r * 2 + s * 1.6f;
    }
    int i = 0;
    for (char c : std::string("REWINDERS")) {
        const char* gl = GLYPH(c);
        const int cols = int(strchr(gl, ',') - gl);
        const float drop = born < 2.5f ? (1 - bounce(std::max(0.f, born - i * 0.07f))) * -80 : 0;
        const float ripple = sinf(clampf(fmodf(g.time, 7) - i * 0.08f, 0, 1) * PI) * -s * 0.5f; // every seven seconds
        size_t from = ui.size();
        for (int row_ = 0, col_ = 0; *gl; gl++) {
            if (*gl == ',') { row_++; col_ = 0; continue; }
            if (*gl == '1') block(x + col_ * s, y + row_ * s + drop + LIFT[i] * s * 0.06f + ripple, s, face, side);
            col_++;
        }
        ui_xform(from, x + cols * s / 2, y + s * 2.5f, 1, TILT[i], clampf(born * 4 - i * 0.3f, 0, 1));
        x += (cols + 1) * s; i++;
    }
}

// --- what changes from day to day ---------------------------------------------------------------
struct Daily { const char* what; const int* have; int need; };
static const Daily DAILIES[] = {{"Win 3 fights with a smash", &save.smashes, 3}, {"Land 2 rewind kills", &save.rewinds, 2}, {"Steal time 10 times", &save.steals, 10}, {"Win 12 fights", &save.kills, 12},
    {"Make 5 perfect blocks", &save.parries, 5}, {"Stomp 2 people", &save.stomps, 2}, {"Play 2 matches", &save.games, 2}};
constexpr int DAILY_COUNT = 7, DAILY_COINS = 150;
static const Daily& daily() { return DAILIES[today() % DAILY_COUNT]; }
static void daily_check() { if (save.day != today()) { save.day = today(); save.day_base = *daily().have; save.day_done = 0; write_save(); } } // a fresh one at midnight (UTC)
static int daily_got() { return std::clamp(*daily().have - save.day_base, 0, daily().need); }
static void open_url(const char* u) { if (*u && !testing) ShellExecuteA(nullptr, "open", u, nullptr, nullptr, SW_SHOWNORMAL); }
static const char* GITHUB = "https://github.com/FilledDown/rewinders"; // the code, open to everyone
static const char* DISCORD = ""; // put the invite link here once the server exists

// --- choosing a match: what, where, and against whom ---------------------------------------------
enum { SETUP_NONE, SETUP_FIND, SETUP_PRACTICE, SETUP_FRIENDS };
static int setup = SETUP_NONE;
static float setup_t = 0;
static void open_setup(int s) { setup = s; setup_t = 0; audio::play(audio::OPEN, 0.6f); }
static void close_setup() { setup = SETUP_NONE; audio::play(audio::SHUT, 0.5f); if (searching >= 0) { searching = -1; guest.close(); finder.close(); } }
static void mode_cards(float x, float y, float w, float h, float t) {
    const float gap = 14, cw = (w - gap * (MODE_COUNT - 1)) / MODE_COUNT;
    for (int i = 0; i < MODE_COUNT; i++) {
        size_t from = ui.size();
        const float cx = x + i * (cw + gap);
        const bool on = save.mode == i, over = hover(cx, y, cw, h);
        if (over && warm["mc" + std::to_string(i)] < 0.05f) audio::play(audio::HOVER, 0.3f);
        const float a = warmth("mc" + std::to_string(i), over), m = warmth("mcon" + std::to_string(i), on, 12), yy = y - 10 * a - 6 * m;
        card_back(cx, yy, cw, h, std::max(a, m), on ? ACCENT : WHITE);
        if (m > 0.02f) { ui_rect(cx, yy, cw, 3, fade(ACCENT, m)); ui_rect(cx, yy, 3, h, fade(ACCENT, m)); ui_rect(cx + cw - 3, yy, 3, h, fade(ACCENT, m)); }
        const float z = std::min(cw - 16, h * 0.55f) * (1 + 0.06f * a);
        ui_image(cx + cw / 2 - z / 2, yy + 8, z, z, PIC_MODE + i, 0.6f + 0.4f * std::max(a, m));
        ink(BIG, cx + 14, yy + h - 92, 25, up(MODES[i].name), on ? ACCENT : WHITE);
        para(cx + 14, yy + h - 58, 14, cw - 26, MODES[i].what, SOFT);
        if (i == featured_mode()) sticker(cx + cw - 128, yy - 10, "+50% COINS", {1, 0.78f, 0.24f}, 0.07f);
        ui_xform(from, cx + cw / 2, yy + h, 1, 0, smooth(0, 0.3f, t - i * 0.05f));
        if (clicked(over)) { save.mode = i; write_save(); }
    }
}
static void map_cards(float x, float y, float t) {
    const float w = 168, h = 100;
    for (int i = 0; i < MAP_COUNT; i++) {
        size_t from = ui.size();
        const float mx_ = x + i * (w + 10); const bool over = hover(mx_, y, w, h), on = save.map == i;
        if (over && !on && warm["mapc" + std::to_string(i)] < 0.06f) audio::play(audio::HOVER, 0.3f);
        const float a = warmth("mapc" + std::to_string(i), over || on);
        ui_rect(mx_ + 4, y + 6, w, h, {0, 0, 0, 0.35f});
        if (i < 2) ui_photo(mx_, y, w, h, i, 0.4f + 0.6f * a);
        else { // no photo yet: the yard, drawn as stacked containers under floodlight
            ui_grad(mx_, y, w, h, Col{0.1f, 0.13f, 0.2f}, Col{0.25f, 0.2f, 0.16f}, false);
            static const Col CAN[4] = {{0.64f, 0.27f, 0.18f}, {0.18f, 0.36f, 0.66f}, {0.79f, 0.6f, 0.18f}, {0.18f, 0.5f, 0.48f}};
            for (int k = 0; k < 7; k++) { const float cx = mx_ + 8 + k * 23.f, top = y + 52 - (k % 3 == 1 ? 16 : 0); ui_rect(cx, top, 21, y + 70 - top, fade(CAN[k % 4], 0.45f + 0.55f * a)); }
            disc(mx_ + w - 30, y + 18, 6, {1, 0.85f, 0.6f, 0.8f});
        }
        ui_grad(mx_, y + h - 50, w, 50, {0, 0, 0, 0}, {0, 0, 0, 0.85f}, false);
        if (on) { ui_rect(mx_, y + h - 3, w, 3, ACCENT); sticker(mx_ + w - 74, y - 8, "PICKED", ACCENT, 0.06f); }
        ink(BIG, mx_ + 10, y + h - 32, 21, up(MAP_NAMES[i]), on ? WHITE : SOFT);
        reveal(from, t, 6 + i, 0);
        if (clicked(over) && !on) { save.map = i; write_save(); fresh_match(); g.w.countdown = 0; }
    }
}
static void draw_setup() {
    if (!setup) return;
    setup_t += ui_dt;
    const float t = setup_t, in = smooth(0, 0.25f, t);
    if (hit[VK_ESCAPE]) { close_setup(); return; }
    ui_rect(0, 84, VW, VH - 84, {0.025f, 0.025f, 0.03f, 0.9f * in});
    // Faint diagonal stripes drifting by, so the panel feels like a place, not a box
    for (int k = -4; k < 30; k++) { float sx = k * 70 + fmodf(g.time * 12, 70.f); ui_tri(sx, VH, sx + 26, VH, sx + 26 + 300, 84, {1, 1, 1, 0.012f * in}); ui_tri(sx, VH, sx + 26 + 300, 84, sx + 300, 84, {1, 1, 1, 0.012f * in}); }
    size_t from = ui.size();
    static const char* TITLE[4] = {"", "FIND MATCH", "PRACTICE", "WITH FRIENDS"}, *SUB[4] = {"", "Real people in your league. Bots fill any empty places.", "Seven bots, as hard as you like. Nothing to lose.", "Host a match for friends, or join theirs."};
    ink(BIG, 48, 108, 52, TITLE[setup], WHITE); ink(SMALL, 50, 166, 17, SUB[setup], SOFT);
    if (button("back", VW - 168, 112, 120, 40, "Back   Esc", 16, false)) { close_setup(); return; }
    reveal(from, t, 0);
    if (setup == SETUP_FRIENDS) {
        page_friends(t);
        return;
    }
    ink(SMALL, 48, 206, 14, "MODE", SOFT);
    mode_cards(48, 234, VW - 96, 300, t);
    ink(SMALL, 48, 562, 14, "MAP", SOFT);
    map_cards(48, 584, t);
    from = ui.size();
    if (setup == SETUP_PRACTICE) {
        static const char* LV[3] = {"Easy", "Normal", "Hard"}, *LV_SAY[3] = {"They miss a lot, and they forgive.", "A fair fight.", "They block, they punish, they don't wait."};
        ink(SMALL, 600, 584, 14, "BOTS", SOFT);
        for (int i = 0; i < 3; i++) if (chip("lv" + std::to_string(i), 600 + i * 98.f, 606, 92, LV[i], save.bots == i)) { save.bots = i; write_save(); }
        ink(SMALL, 600, 652, 15, LV_SAY[save.bots], WHITE);
        if (big_button("startp", VW - 368, 594, 320, 84, "START", 38) || (hit[VK_RETURN] && typing.empty())) { setup = SETUP_NONE; searching = -1; guest.close(); ranked = false; set_fullscreen(save.full); begin(); return; }
    } else {
        const int tier = best_tier();
        ink(SMALL, 600, 584, 14, "YOUR LEAGUE", SOFT); ink(BIG, 600, 604, 34, up(TIER_NAMES[tier]), TIER_COL[tier]);
        para(600, 648, 14, 290, "Set by the best style you own. Roll for better ones on the Styles page.", SOFT);
        if (searching >= 0) {
            const float spin = g.time * 5;
            ui_slice(VW - 350, 616, 14, 19, spin, spin + 4, ACCENT);
            ink(SMALL, VW - 322, 606, 18, "Looking for players" + std::string(1 + int(searching * 2) % 3, '.'), WHITE);
            if (big_button("cancelf", VW - 368, 646, 320, 44, "CANCEL", 20, SOFT)) { searching = -1; guest.close(); finder.close(); }
        } else if (big_button("search", VW - 368, 594, 320, 84, "SEARCH", 38) || (hit[VK_RETURN] && typing.empty())) find_match();
    }
    reveal(from, t, 8, 26);
}

// --- signing in: the name everyone sees over your head ---------------------------------------------
static bool profile_open = false;
static void draw_sign_in(float t) {
    const bool editing = save.signed_in != 0;
    ui_rect(0, 0, VW, VH, {0.025f, 0.025f, 0.03f, editing ? 0.94f : 1});
    for (int k = -4; k < 30; k++) { float sx = k * 70 + fmodf(g.time * 12, 70.f); ui_tri(sx, VH, sx + 26, VH, sx + 326, 0, {1, 1, 1, 0.014f}); ui_tri(sx, VH, sx + 326, 0, sx + 300, 0, {1, 1, 1, 0.014f}); }
    logo(VW / 2 - 280, 120, 11, editing ? 9 : t);
    size_t from = ui.size();
    const float w = 560, x = VW / 2 - w / 2, y = 290;
    card_back(x, y, w, 300, 0.5f, ACCENT);
    ink(BIG, x + 30, y + 24, 38, editing ? "YOUR PROFILE" : "SIGN IN", WHITE);
    ink(SMALL, x + 32, y + 72, 16, "Pick the name everyone sees over your head.", SOFT);
    if (typing.empty() && t < 0.1f) typing = "signname"; // the cursor is already in the box
    text_box("signname", x + 30, y + 112, w - 60, save.name, 12, "Your name", false);
    { std::string kept; for (char c : save.name) if (name_char(c) && kept.size() < 12) kept += c; save.name = kept; } // letters, digits, _ and - only
    const bool bad = rude(save.name), good = save.name.size() >= 3 && !bad;
    ink(SMALL, x + 32, y + 160, 13, bad ? "That name isn't allowed. Pick another." : good ? std::to_string(save.name.size()) + " of 12 letters, digits, _ or -" : "At least 3 letters", good ? SOFT : Col{1, 0.45f, 0.4f});
    // a little card of how you'll look to everyone else
    const Col me = raw(PAINTS[save.paint]);
    block(x + 32, y + 196, 26, me, blend(me, LINE, 0.5f)); ink(SMALL, x + 74, y + 196, 18, save.name.empty() ? "..." : save.name, WHITE); ink(SMALL, x + 74, y + 218, 13, "Level " + std::to_string(level()) + (save.title ? "   " + std::string(FEATS[save.title - 1].name) : ""), SOFT);
    const bool go = big_button("signgo", x + w - 230, y + 196, 200, 64, editing ? "SAVE" : "PLAY", 30, ACCENT, good) || (good && hit[VK_RETURN]);
    para(x, y + 320, 13, w, "Your name and progress are kept on this PC. Online accounts, so they follow you to any computer, come later.", SOFT);
    if (editing && button("signback", VW - 168, 112, 120, 40, "Back   Esc", 16, false) || (editing && hit[VK_ESCAPE])) { profile_open = false; typing.clear(); }
    reveal(from, t, 0, 0);
    if (go) { save.signed_in = 1; profile_open = false; typing.clear(); write_save(); audio::play(audio::OK, 0.7f); }
}
// --- home --------------------------------------------------------------------------------------
static void page_home(float t) {
    daily_check();
    logo(48, 116, 9.5f, t);
    size_t from = ui.size();
    ink(SMALL, 50, 186, 18, "Your clock is your life. Win a fight to wind it back.", SOFT);
    reveal(from, t - 0.4f, 0);
    from = ui.size();
    const int tier = best_tier();
    if (big_button("find", 48, 238, 380, 92, "FIND MATCH", 42)) open_setup(SETUP_FIND);
    ink(SMALL, 60, 338, 14, std::string(TIER_NAMES[tier]) + " league", TIER_COL[tier]);
    if (big_button("practice", 48, 368, 380, 66, "PRACTICE", 30, {0.93f, 0.92f, 0.88f})) open_setup(SETUP_PRACTICE);
    if (big_button("friends", 48, 448, 380, 56, "WITH FRIENDS", 24, {0.55f, 0.57f, 0.62f})) open_setup(SETUP_FRIENDS);
    reveal(from, t - 0.2f, 1);
    // Today: the featured mode, the daily job, and what's new. Click any to go there.
    const float y = VH - 168, w = 254, gap = 14;
    float x = VW - 48 - (w * 3 + gap * 2);
    for (int k = 0; k < 3; k++, x += w + gap) {
        from = ui.size();
        const bool over = hover(x, y, w, 120);
        if (over && warm["today" + std::to_string(k)] < 0.05f) audio::play(audio::HOVER, 0.3f);
        const float a = warmth("today" + std::to_string(k), over), yy = y - 6 * a;
        card_back(x, yy, w, 120, a, k == 0 ? Col{1, 0.78f, 0.24f} : k == 1 ? ACCENT : Col{0.5f, 0.7f, 1});
        if (k == 0) { // featured mode
            ui_image(x + w - 112, yy + 6, 108, 108, PIC_MODE + featured_mode());
            ink(SMALL, x + 14, yy + 14, 13, "TODAY'S MODE", {1, 0.78f, 0.24f}); ink(BIG, x + 14, yy + 34, 24, up(MODES[featured_mode()].name), WHITE); ink(SMALL, x + 14, yy + 88, 14, "+50% coins all day", SOFT);
            if (clicked(over)) { save.mode = featured_mode(); write_save(); open_setup(SETUP_FIND); }
        } else if (k == 1) { // the daily job
            const Daily& d = daily(); const int got = daily_got(); const bool ready = got >= d.need && !save.day_done;
            ink(SMALL, x + 14, yy + 14, 13, save.day_done ? "DAILY JOB: DONE" : "DAILY JOB", ACCENT); para(x + 14, yy + 34, 17, w - 28, d.what, WHITE);
            meter(x + 14, yy + 92, w - 100, float(got) / d.need); ink(SMALL, x + w - 14, yy + 84, 15, std::to_string(got) + "/" + std::to_string(d.need), SOFT, 2);
            coin(x + w - 66, yy + 22, 7); ink(SMALL, x + w - 14, yy + 13, 15, "+" + std::to_string(DAILY_COINS), WHITE, 2);
            if (ready) sticker(x + w - 96, yy - 12, "CLAIM IT", ACCENT, -0.06f);
            if (clicked(over)) { if (ready) { save.day_done = 1; save.coins += DAILY_COINS; write_save(); audio::play(audio::DONE, 0.8f); audio::play(audio::COINS, 0.7f); } else g.tab = 1; }
        } else { // the news
            ink(SMALL, x + 14, yy + 14, 13, "NEW: UPDATE 1.0", {0.5f, 0.7f, 1}); ink(BIG, x + 14, yy + 34, 24, "RHYTHM", WHITE); para(x + 14, yy + 68, 14, w - 28, "Timing beats mashing. A new map. Drip you can see.", SOFT);
            if (clicked(over)) g.tab = 1;
        }
        reveal(from, t - 0.3f, k, 26);
    }
}

// --- your profile: who you are, your numbers, and who can see what ---------------------------------
static void page_profile(float t) {
    size_t from = ui.size();
    ink(BIG, 48, 112, 48, "PROFILE", WHITE); ink(SMALL, 50, 166, 17, steam::on ? "Signed in with Steam." : "Your account lives on this PC.", SOFT);
    reveal(from, t, 0);
    // You
    from = ui.size();
    const float lx = 48, lw = 400;
    float f; const int lv = level(&f);
    card_back(lx, 210, lw, 470, 0.5f, ACCENT);
    const Col me = raw(PAINTS[save.paint]);
    block(lx + 22, 232, 56, me, blend(me, LINE, 0.5f));
    ink(BIG, lx + 100, 228, 34, save.name, WHITE);
    ink(SMALL, lx + 102, 270, 14, save.title ? FEATS[save.title - 1].name : "No title yet", save.title ? Col{1, 0.78f, 0.28f} : SOFT);
    ink(SMALL, lx + 22, 312, 14, "LEVEL " + std::to_string(lv), ACCENT); meter(lx + 22, 336, lw - 44, f);
    const Style& st = STYLES_[save.form];
    ink(SMALL, lx + 22, 356, 14, std::string(st.name) + " style, " + TIER_NAMES[st.tier] + " league", TIER_COL[st.tier]);
    ink(SMALL, lx + 22, 396, 13, "NAME", SOFT);
    if (steam::on) ink(SMALL, lx + 22, 418, 16, "From your Steam account", WHITE);
    else {
        static std::string draft; static bool fresh = true;
        if (fresh || typing != "pname") { draft = save.name; fresh = false; }
        { std::string kept; for (char c : draft) if (name_char(c) && kept.size() < 12) kept += c; draft = kept; }
        text_box("pname", lx + 22, 414, lw - 150, draft, 12, "Your name", false);
        const bool bad = rude(draft), good = draft.size() >= 3 && !bad && draft != save.name;
        if (button("psave", lx + lw - 118, 414, 96, 38, "Save", 16, true, good) || (good && typing == "pname" && hit[VK_RETURN])) { save.name = draft; typing.clear(); write_save(); audio::play(audio::OK, 0.6f); }
        if (bad) ink(SMALL, lx + 22, 458, 13, "That name isn't allowed.", Col{1, 0.45f, 0.4f});
    }
    ink(SMALL, lx + 22, 490, 13, "TITLE", SOFT);
    std::vector<int> mine_; for (int i = 0; i < FEAT_COUNT; i++) if (earned(i)) mine_.push_back(i + 1);
    if (mine_.empty()) ink(SMALL, lx + 22, 512, 15, "Earn one on the Progress page.", SOFT);
    else {
        const auto at = std::find(mine_.begin(), mine_.end(), save.title); int k = at == mine_.end() ? -1 : int(at - mine_.begin());
        if (button("tprev", lx + 22, 508, 40, 36, "<", 18, false)) { k = k <= 0 ? (int)mine_.size() - 1 : k - 1; save.title = mine_[k]; write_save(); }
        ink(SMALL, lx + lw / 2, 516, 16, k < 0 ? "None" : FEATS[save.title - 1].name, WHITE, 1);
        if (button("tnext", lx + lw - 62, 508, 40, 36, ">", 18, false)) { k = (k + 1) % (int)mine_.size(); save.title = mine_[k]; write_save(); }
    }
    if (!steam::on && button("signout", lx + 22, 616, lw - 44, 42, "Sign out", 16, false)) { save.signed_in = 0; write_save(); }
    reveal(from, t, 1);
    // Your numbers
    from = ui.size();
    const float mx_ = lx + lw + 24, mw = 400;
    char kd[16], wr[16]; snprintf(kd, sizeof kd, "%.2f", save.kills / float(std::max(1, save.deaths))); snprintf(wr, sizeof wr, "%d%%", int(100.f * save.wins / std::max(1, save.games) + 0.5f));
    const struct { const char* n; std::string v; } nums[12] = {{"KILLS", thousands(save.kills)}, {"DEATHS", thousands(save.deaths)}, {"K / D", kd}, {"MATCHES", thousands(save.games)}, {"WINS", thousands(save.wins)}, {"WIN RATE", wr},
        {"BEST MATCH", thousands(save.best)}, {"BEST RUN", thousands(save.streak)}, {"REWIND KILLS", thousands(save.rewinds)}, {"PERFECT BLOCKS", thousands(save.parries)}, {"TIME STOLEN", thousands(save.steals)}, {"STOMPS", thousands(save.stomps)}};
    ink(SMALL, mx_, 192, 13, "YOUR NUMBERS", SOFT);
    for (int i = 0; i < 12; i++) { const float x = mx_ + (i % 2) * (mw / 2 + 6), y = 214 + (i / 2) * 78.f; card_back(x, y, mw / 2 - 6, 70, 0, WHITE); ink(BIG, x + 14, y + 8, 28, nums[i].v, WHITE); ink(SMALL, x + 14, y + 44, 12, nums[i].n, SOFT); }
    reveal(from, t, 2, 26);
    // Who sees what
    from = ui.size();
    const float rx = mx_ + mw + 24, rw = VW - 48 - rx;
    ink(SMALL, rx, 192, 13, "PRIVACY", SOFT);
    float y = 214;
    auto flip = [&](const char* id, const char* name, int& v, const char* says) { if (row(id, rx, y, rw, name, v ? "On" : "Off", v != 0, 44)) { v = !v; write_save(); } y = para(rx + 16, y + 4, 13, rw - 32, says, SOFT) + 10; };
    flip("pv1", "Friends can find my rooms", save.findable, "Your rooms show up when someone searches your name.");
    flip("pv2", "Hide my name online", save.anon, "Everyone else sees you as Player.");
    flip("pv3", "Streamer mode", save.streamer, "Other people's names are hidden on your screen.");
    reveal(from, t, 3, 26);
}

// --- the Community page: news from the workshop, today's jobs, and where everyone meets --------------
struct News { const char *when, *title; const char* lines[6]; };
static const News NEWS[] = {
    {"12 December 2026", "1.0  RHYTHM", {"Fights are about timing now: click as a punch lands for harder hits; mash and you're winded.", "Misses leave you open. Hit someone mid-swing for a Counter. Jabs interrupt.", "A new map, Depot: a big container yard full of corners.", "You build into a sprint now, and hits land a little easier.", "Drip: ten auras you can spot across the map. Play your own music.", "Rude names are refused, and the save file notices tampering."}},
    {"12 December 2026", "0.9  READY TO FIGHT", {"Ten of everything in the shop, and Victories: ten animations for when you win.", "Four new fighters: Static, Ronin, Monarch and Vandal.", "Smoother blows: the hips lead, the fist arcs and snaps out, then settles.", "Sign in with your name. Everyone's name floats over their head.", "Hints while you play, until you've got the hang of it.", "C slides. Shift dashes in the air. Settings and Progress, tidied up."}},
    {"11 December 2026", "0.8  BLOCK PARTY", {"Every fighter rebuilt from blocks, with hit-stop and real sound.", "Find Match and Practice ask what you want to play.", "Daily jobs, a featured mode and a deal every day.", "", "", ""}},
    {"10 December 2026", "0.7  COINS, ROLLS AND STYLES", {"Coins for every fight you win, spent in the shop.", "A roll every ten kills. Sixteen styles, five tiers.", "Leagues: your best style decides who you meet.", "", "", ""}},
    {"10 December 2026", "0.6  NIGHT ARENAS", {"Terminus and Skyline after dark.", "Attacks that change with how you move: rush, dive, riser, ricochet, phase.", "Rewind echoes that repeat your hits.", "", "", ""}},
};
static void page_community(float t) {
    daily_check();
    size_t from = ui.size();
    ink(BIG, 48, 112, 48, "COMMUNITY", WHITE); ink(SMALL, 50, 166, 17, "What's new, what's on today, and where to find everyone else.", SOFT);
    reveal(from, t, 0);
    float y = 214; // news, newest first
    for (int n = 0; n < 5; n++) {
        from = ui.size();
        const News& e = NEWS[n];
        int lines = 0; for (auto* l : e.lines) lines += *l ? 1 : 0;
        const float h = 66 + lines * 22.f;
        if (y + h > VH - 20) break;
        card_back(48, y, 600, h, n == 0 ? 0.6f : 0, n == 0 ? ACCENT : WHITE);
        ink(SMALL, 66, y + 14, 13, e.when, SOFT); ink(BIG, 66, y + 32, 24, e.title, n == 0 ? ACCENT : WHITE);
        float ly = y + 64;
        for (auto* l : e.lines) if (*l) { ui_rect(68, ly + 8, 6, 6, n == 0 ? ACCENT : SOFT); ink(SMALL, 84, ly, 15, l, WHITE); ly += 22; }
        if (n == 0) sticker(560, y - 10, "NEW", ACCENT, 0.08f);
        reveal(from, t, n + 1);
        y += h + 16;
    }
    const float rx = VW - 560, rw = 512; // today
    from = ui.size();
    ink(SMALL, rx, 214, 14, "TODAY", SOFT);
    {
        const Daily& d = daily(); const int got = daily_got(); const bool ready = got >= d.need && !save.day_done;
        card_back(rx, 238, rw, 132, 0.4f, ACCENT);
        ink(SMALL, rx + 18, 254, 13, "DAILY JOB", ACCENT); ink(BIG, rx + 18, 274, 28, up(d.what), WHITE);
        meter(rx + 18, 334, rw - 220, float(got) / d.need); ink(SMALL, rx + rw - 192, 326, 16, std::to_string(got) + " of " + std::to_string(d.need), SOFT);
        if (big_button("claim", rx + rw - 150, 300, 132, 52, save.day_done ? "DONE" : "+" + std::to_string(DAILY_COINS), 24, ACCENT, ready)) { save.day_done = 1; save.coins += DAILY_COINS; write_save(); audio::play(audio::DONE, 0.8f); audio::play(audio::COINS, 0.7f); }
    }
    {
        const int m = featured_mode(); const bool over = hover(rx, 386, rw, 132); const float a = warmth("featc", over);
        card_back(rx, 386, rw, 132, a, {1, 0.78f, 0.24f});
        ui_image(rx + rw - 140, 382, 136, 136, PIC_MODE + m);
        ink(SMALL, rx + 18, 402, 13, "FEATURED MODE", {1, 0.78f, 0.24f}); ink(BIG, rx + 18, 422, 28, up(MODES[m].name), WHITE); ink(SMALL, rx + 18, 462, 15, "Every coin is worth half again today.", SOFT);
        ink(SMALL, rx + 18, 488, 14, "Click to play it", fade(WHITE, 0.4f + 0.6f * a));
        if (clicked(over)) { save.mode = m; write_save(); g.tab = 0; open_setup(SETUP_FIND); }
    }
    reveal(from, t, 1, 26);
    from = ui.size(); // where everyone is
    ink(SMALL, rx, 540, 14, "JOIN IN", SOFT);
    if (big_button("discord", rx, 562, rw / 2 - 7, 56, *DISCORD ? "DISCORD" : "DISCORD SOON", 22, {0.45f, 0.5f, 1}, *DISCORD)) open_url(DISCORD);
    if (big_button("github", rx + rw / 2 + 7, 562, rw / 2 - 7, 56, "THE CODE", 22, {0.93f, 0.92f, 0.88f})) open_url(GITHUB);
    para(rx, 632, 13, rw, "Rewinders is open source. Read it, fix it, make a map for it. Music by Tsorthan Grove, isaiah658 and Joth; sounds by Kenney. All free to share (CC0).", SOFT);
    reveal(from, t, 2, 26);
}
