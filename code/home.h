// home screen, the block logo, match setup, community page
#pragma once

// --- the logo ---
static const char* GLYPH(char c) { // 5 rows each, 1 = block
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
static void block(float x, float y, float s, Col face, Col side) {
    const float d = s * 0.42f;
    ui_rect(x + d * 0.33f, y + d * 0.33f, s, s, side); ui_rect(x + d * 0.66f, y + d * 0.66f, s, s, side); ui_rect(x + d, y + d, s, s, blend(side, LINE, 0.35f));
    ui_rect(x, y, s, s, face); ui_rect(x, y, s, s * 0.18f, blend(face, WHITE, 0.6f)); ui_rect(x + s * 0.82f, y, s * 0.18f, s, blend(face, LINE, 0.12f));
}
// born = secs since it appeared. letters drop in, then a ripple every now and then
static void logo(float x, float y, float s, float born, bool emblem = true) {
    static const float TILT[9] = {-0.05f, 0.03f, -0.02f, 0.04f, -0.03f, 0.02f, -0.04f, 0.03f, -0.02f}, LIFT[9] = {2, -3, 1, -2, 3, -1, 2, -3, 1};
    const Col face{0.97f, 0.95f, 0.9f}, side{0.42f, 0.55f, 0.06f};
    if (emblem) {
        const float r = s * 2.6f, cx = x + r, cy = y + s * 2.5f;
        for (int k = 0; k < 16; k++) { float a = TAU * k / 16; block(cx + sinf(a) * r - s / 2, cy - cosf(a) * r - s / 2, s * 0.92f, k % 4 ? face : ACCENT, side); }
        block(cx - s / 2, cy - r - s * 1.5f, s, face, side);
        const float a = -g.time * 1.4f;
        ui_line(cx, cy, cx + sinf(a) * r * 0.72f, cy - cosf(a) * r * 0.72f, s * 0.5f, ACCENT);
        disc(cx, cy, s * 0.45f, face);
        for (int k = 0; k < 2; k++) { float tx = cx - s * 0.9f + k * s * 0.85f; ui_tri(tx, cy + s * 1.35f, tx + s * 0.8f, cy + s * 0.95f, tx + s * 0.8f, cy + s * 1.75f, fade(face, 0.75f)); }
        x += r * 2 + s * 1.6f;
    }
    int i = 0;
    for (char c : std::string("REWINDERS")) {
        const char* gl = GLYPH(c);
        const int cols = int(strchr(gl, ',') - gl);
        const float drop = born < 2.5f ? (1 - bounce(std::max(0.f, born - i * 0.07f))) * -80 : 0;
        const float ripple = sinf(clampf(fmodf(g.time, 7) - i * 0.08f, 0, 1) * PI) * -s * 0.5f;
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

// --- what changes from day to day ---
struct Daily { const char* what; const int* have; int need; };
static const Daily DAILIES[] = {{"Win 3 fights with a smash", &save.smashes, 3}, {"Land 2 rewind kills", &save.rewinds, 2}, {"Steal time 10 times", &save.steals, 10}, {"Win 12 fights", &save.kills, 12},
    {"Make 5 perfect blocks", &save.parries, 5}, {"Stomp 2 people", &save.stomps, 2}, {"Play 2 matches", &save.games, 2}};
constexpr int DAILY_COUNT = 7, DAILY_COINS = 150;
static const Daily& daily() { return DAILIES[today() % DAILY_COUNT]; }
static void daily_check() { if (save.day != today()) { save.day = today(); save.day_base = *daily().have; save.day_done = 0; write_save(); } } // rolls over at midnight UTC
static int daily_got() { return std::clamp(*daily().have - save.day_base, 0, daily().need); }
static void open_url(const char* u) { if (*u && !testing) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", u, nullptr, nullptr, SW_SHOWNORMAL);
#else
    xdg_open(u);
#endif
} }
static const char* GITHUB = "https://github.com/FilledDown/rewinders";
static const char* DISCORD = "https://discord.gg/Sj6kK2Nxnm"; // only if the matchmaker is unreachable
// the worker redirects /join to the current invite, so a new invite never needs a new version
static std::string discord_url() { const std::string& s = updates::server; return updates::ready && s.rfind("https://", 0) == 0 ? s + "/join" : DISCORD; }

// --- choosing a match ---
enum { SETUP_NONE, SETUP_FIND, SETUP_PRACTICE, SETUP_FRIENDS };
static int setup = SETUP_NONE;
static float setup_t = 0;
static void open_setup(int s) { setup = s; setup_t = 0; ltm_on = false; audio::play(audio::OPEN, 0.6f); }
static void close_setup() { setup = SETUP_NONE; audio::play(audio::SHUT, 0.5f); if (searching >= 0) { searching = -1; guest.close(); finder.close(); } }
static void mode_cards(float x, float y, float w, float h, float t) {
    const float gap = 14, cw = (w - gap * (MODE_PICKS - 1)) / MODE_PICKS;
    for (int i = 0; i < MODE_PICKS; i++) {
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
        ui_photo(mx_, y, w, h, i, 0.4f + 0.6f * a);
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
    // slow diagonal stripes in the background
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
        para(600, 648, 14, 290, "Set by your style. Roll for a rarer one on the Styles page.", SOFT);
        if (searching >= 0) {
            const float spin = g.time * 5;
            ui_slice(VW - 350, 616, 14, 19, spin, spin + 4, ACCENT);
            ink(SMALL, VW - 322, 606, 18, "Looking for players" + std::string(1 + int(searching * 2) % 3, '.'), WHITE);
            if (big_button("cancelf", VW - 368, 646, 320, 44, "CANCEL", 20, SOFT)) { searching = -1; guest.close(); finder.close(); }
        } else if (big_button("search", VW - 368, 594, 320, 84, "SEARCH", 38) || (hit[VK_RETURN] && typing.empty())) find_match();
    }
    reveal(from, t, 8, 26);
}


// --- signing in ---
static int login_mode = -1; // 0 log in, 1 make an account, 2 forgot password
static std::string login_user, login_pass, login_again, login_error;
// older versions renamed only your fighter and not the login. line the two up so you log in with the name you see
static void match_account_name() {
    if (account.empty() || steam::on || save.name == account) return;
    const auto rows = accounts::list();
    if (!accounts::find(rows, account)) return;
    if (accounts::rename(account, save.name).empty()) { account = save.name; accounts::claim(account); }
}
static void sign_in_as(const std::string& user, bool fresh) {
    account = user; save = Save{}; load_save(); match_account_name(); avatar::load_mine(); friends::load();
    if (fresh) { save.name = user; save.name_day = today() - 7; save.signed_in = 1; write_save(); }
    login_pass.clear(); login_again.clear(); login_error.clear(); typing.clear();
    set_fullscreen(save.full); fresh_match(); g.w.countdown = 0; g.tab = 0;
    audio::play(audio::OK, 0.7f);
}
static void log_out() { write_save(); accounts::forget(); accounts::release(); account.clear(); save = Save{}; avatar::big.clear(); login_mode = 0; login_user.clear(); g.tab = 0; }
static void draw_sign_in(float t) {
    if (login_mode < 0) login_mode = accounts::list().empty() ? 1 : 0;
    ui_rect(0, 0, VW, VH, {0.025f, 0.025f, 0.03f, 1});
    for (int k = -4; k < 30; k++) { float sx = k * 70 + fmodf(g.time * 12, 70.f); ui_tri(sx, VH, sx + 26, VH, sx + 326, 0, {1, 1, 1, 0.014f}); ui_tri(sx, VH, sx + 326, 0, sx + 300, 0, {1, 1, 1, 0.014f}); }
    logo(VW / 2 - 280, 96, 11, t);
    size_t from = ui.size();
    const float w = 560, x = VW / 2 - w / 2, y = 250;
    card_back(x, y, w, login_mode ? 372 : 316, 0.5f, ACCENT);
    for (int i = 0; i < 2; i++) if (chip("lmode" + std::to_string(i), x + 30 + i * 150.f, y + 22, 142, i ? "Make an account" : "Log in", login_mode == i)) { login_mode = i; login_error.clear(); typing = "luser"; }
    if (login_mode != 2 && button("lforgot", x + w - 232, y + 22, 202, 34, "Forgot name or password?", 14, false)) { login_mode = 2; login_error.clear(); login_pass.clear(); login_again.clear(); typing = "lpass"; }
    if (typing.empty() && t < 0.1f) typing = "luser";
    if (login_mode == 2) { // pick yours from the accounts on this PC, then set a new password
        ink(SMALL, x + 32, y + 78, 13, "WHICH ONE IS YOURS?", SOFT);
        const auto rows = accounts::list(); float cx = x + 30;
        for (size_t i = 0; i < rows.size() && cx + 122 <= x + w - 30; i++, cx += 128) if (chip("lacc" + std::to_string(i), cx, y + 98, 122, rows[i].user, accounts::same(rows[i].user, login_user))) { login_user = rows[i].user; typing = "lpass"; }
        if (rows.empty()) ink(SMALL, x + 32, y + 104, 15, "There are no accounts on this PC yet.", WHITE);
    } else {
        ink(SMALL, x + 32, y + 78, 13, "NAME", SOFT);
        text_box("luser", x + 30, y + 98, w - 60, login_user, 12, "Your name", false);
    }
    ink(SMALL, x + 32, y + 146, 13, login_mode == 2 ? "NEW PASSWORD" : "PASSWORD", SOFT);
    text_box("lpass", x + 30, y + 166, w - 60, login_pass, 64, login_mode ? "At least 6 characters" : "Your password", false, true);
    float by = y + 222;
    if (login_mode) { text_box("lagain", x + 30, y + 214, w - 60, login_again, 64, "The same password again", false, true); by = y + 270; }
    { std::string kept; for (char c : login_user) if (name_char(c) && kept.size() < 12) kept += c; login_user = kept; }
    const bool enter = hit[VK_RETURN] && !typing.empty();
    if (hit[VK_TAB]) typing = typing == "luser" ? "lpass" : typing == "lpass" && login_mode ? "lagain" : login_mode == 2 ? "lpass" : "luser";
    if (big_button("lgo", x + 30, by, w - 60, 64, login_mode == 2 ? "SET NEW PASSWORD" : login_mode ? "MAKE ACCOUNT" : "LOG IN", 28) || enter) {
        login_error = login_mode == 2 ? accounts::reset(login_user, login_pass, login_again) : login_mode ? accounts::create(login_user, login_pass, login_again) : accounts::login(login_user, login_pass, now());
        if (login_error.empty()) {
            const auto rows = accounts::list(); const auto* r = accounts::find(rows, login_user); const std::string who = r ? r->user : login_user;
            if (accounts::claim(who)) { sign_in_as(who, login_mode == 1); return; }
            login_error = "That account is already playing in another window.";
        }
        audio::play(audio::NOPE, 0.7f);
    }
    if (!login_error.empty()) ink(SMALL, x + 32, by + 76, 15, login_error, Col{1, 0.45f, 0.4f});
    para(x, y + (login_mode ? 396 : 340), 13, w, login_mode == 2 ? "Accounts only live on this PC, so whoever uses it can set a new password. Your progress stays exactly where it was." : "Your account lives on this PC: it stays signed in until you log out, and each account keeps its own progress. Your password is never saved, only a scrambled fingerprint of it.", SOFT);
    if (button("lquit", VW - 168, 24, 120, 40, "Quit game", 16, false)) running = false;
    reveal(from, t, 0, 0);
}
// --- home ---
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
    if (button("quit", 48, VH - 70, 160, 40, "Quit game", 16, false)) running = false;
    ink(SMALL, 222, VH - 58, 13, std::string("v") + VERSION, SOFT);
    if (updates::update_out() && big_button("update", 48, VH - 132, 380, 50, "UPDATE TO " + up(updates::latest) + " - DOWNLOAD", 19)) open_url(RELEASES); // a newer release is out
    reveal(from, t - 0.2f, 1);
    // bottom right card: 1v1, today's mode, daily job, news, discord. auto slides
    // TODO: first slot is for events later
    enum { AD_LTM, AD_TODAY, AD_JOB, AD_NEWS, AD_DISCORD, ADS };
    static int slide = 0; static float since = 0;
    const float w = 430, h = 150, x = VW - 48 - w, y = VH - 48 - h;
    const bool over = hover(x, y, w, h), looking = ltm_on && searching >= 0;
    const Daily& d = daily(); const int got = daily_got(); const bool claim = got >= d.need && !save.day_done;
    since += ui_dt;
    if (!over && !looking && since > 6) { slide = (slide + 1) % ADS; since = 0; } // pause while hovered
    static const Col EDGE[ADS] = {{1, 0.35f, 0.3f}, {1, 0.78f, 0.24f}, ACCENT, {0.5f, 0.7f, 1}, {0.45f, 0.5f, 1}};
    from = ui.size();
    card_back(x, y - 4 * warmth("ad", over), w, h, warmth("ad", over), EDGE[slide]);
    const size_t body = ui.size();
    const float f = smooth(0, 0.3f, since), tx = x + 18, ty = y + 16;
    switch (slide) {
    case AD_LTM:
        sticker(x + 14, y - 12, "LIMITED TIME", EDGE[slide], -0.05f);
        ui_image(x + w - 222, y + 10, 104, 104, PIC_FACE + save.style); ui_image(x + w - 112, y + 10, 104, 104, PIC_FACE + (save.style + 3 + today()) % FIGHTER_COUNT);
        ink(BIG, x + w - 115, y + 48, 24, "VS", WHITE, 1);
        ink(BIG, tx, ty + 6, 40, "1V1", WHITE); para(tx, ty + 54, 13, 175, "You vs one person. Nobody on? You get a bot.", SOFT);
        if (looking) {
            ui_slice(tx + 10, y + h - 26, 8, 11, g.time * 5, g.time * 5 + 4, ACCENT);
            ink(SMALL, tx + 28, y + h - 37, 15, "Looking" + std::string(1 + int(searching * 2) % 3, '.'), WHITE);
            if (button("adstop", tx + 120, y + h - 44, 84, 30, "Cancel", 14, false)) { searching = -1; guest.close(); finder.close(); ltm_on = false; }
        } else if (big_button("adplay", tx, y + h - 46, 180, 34, "PLAY 1V1", 19, EDGE[slide])) { ltm_on = true; find_match(); audio::play(audio::OPEN, 0.6f); }
        break;
    case AD_TODAY:
        ui_image(x + w - 140, y + 4, 136, 136, PIC_MODE + featured_mode());
        ink(SMALL, tx, ty, 13, "TODAY'S MODE", EDGE[slide]); ink(BIG, tx, ty + 20, 30, up(MODES[featured_mode()].name), WHITE);
        para(tx, ty + 62, 14, w - 180, "+50% coins all day. Click to play it.", SOFT);
        if (clicked(over)) { save.mode = featured_mode(); write_save(); open_setup(SETUP_FIND); }
        break;
    case AD_JOB:
        ink(SMALL, tx, ty, 13, save.day_done ? "DAILY JOB: DONE" : "DAILY JOB", EDGE[slide]); para(tx, ty + 22, 19, w - 130, d.what, WHITE);
        coin(x + w - 70, ty + 8, 7); ink(SMALL, x + w - 18, ty, 15, "+" + std::to_string(DAILY_COINS), WHITE, 2);
        meter(tx, y + h - 26, w - 110, float(got) / d.need); ink(SMALL, x + w - 18, y + h - 36, 15, std::to_string(got) + "/" + std::to_string(d.need), SOFT, 2);
        if (claim) sticker(x + w - 110, y - 12, "CLAIM IT", ACCENT, -0.06f);
        if (clicked(over)) { if (claim) { save.day_done = 1; save.coins += DAILY_COINS; write_save(); audio::play(audio::DONE, 0.8f); audio::play(audio::COINS, 0.7f); } else g.tab = 1; }
        break;
    case AD_NEWS:
        ink(SMALL, tx, ty, 13, "NEW: UPDATE 1.8", EDGE[slide]); ink(BIG, tx, ty + 20, 30, "YOUR STYLE ON DISCORD", WHITE);
        para(tx, ty + 62, 14, w - 36, "Link the game in Settings and the Rewinders Discord gives you a role for your style's tier. Click for the full notes.", SOFT);
        if (clicked(over)) g.tab = 1;
        break;
    case AD_DISCORD:
        ink(SMALL, tx, ty, 13, "COMMUNITY", EDGE[slide]); ink(BIG, tx, ty + 20, 30, "JOIN THE DISCORD", WHITE);
        para(tx, ty + 62, 14, w - 36, "Find people to play with, post your best rewind kills, tell us what's broken.", SOFT);
        if (clicked(over)) open_url(discord_url().c_str());
        break;
    }
    for (size_t v = body; v < ui.size(); v++) { ui[v].x += (1 - f) * 24; ui[v].a *= f; }
    for (int k = 0; k < ADS; k++) {
        const float px = x + w / 2 - (ADS - 1) * 11 + k * 22, py = y + h + 16;
        const bool on = hover(px - 9, py - 9, 18, 18);
        disc(px, py, k == slide ? 5.f : 3.5f, k == slide ? EDGE[k] : Col{1, 1, 1, on ? 0.6f : 0.3f});
        if (clicked(on) && !looking) { slide = k; since = 0; }
    }
    if (claim && slide != AD_JOB) disc(x + w / 2 - (ADS - 1) * 11 + AD_JOB * 22 + 7, y + h + 10, 3, ACCENT);
    reveal(from, t - 0.3f, 2, 26);
}

// --- your profile ---
static int profile_tab = 0;
static void page_friends_list(float t);
static void page_progress(float t);
static void page_profile(float t) {
    size_t from = ui.size();
    ink(BIG, 48, 112, 48, "PROFILE", WHITE);
    static const char* TABS[3] = {"Account", "Progress", "Friends"};
    for (int i = 0; i < 3; i++) if (chip("ptab" + std::to_string(i), 300 + i * 112.f, 122, 106, TABS[i], profile_tab == i)) profile_tab = i;
    reveal(from, t, 0);
    if (profile_tab == 1) { page_progress(t); return; }
    if (profile_tab == 2) { page_friends_list(t); return; }
    from = ui.size();
    const float lx = 48, lw = 400;
    float f; const int lv = level(&f);
    card_back(lx, 210, lw, 470, 0.5f, ACCENT);
    static std::string pic_note;
    ui_avatar(lx + 22, 228, 72, avatar::MINE);
    ink(BIG, lx + 110, 228, 32, save.name, WHITE);
    ink(SMALL, lx + 112, 268, 14, save.title ? FEATS[save.title - 1].name : "No title yet", save.title ? Col{1, 0.78f, 0.28f} : SOFT);
    if (button("pic", lx + 110, 292, 150, 30, "Change picture", 14, false)) { const std::string file = avatar::choose(); if (!file.empty()) { pic_note = avatar::from_file(file); dress_avatars(); } }
    if (!avatar::big.empty() && button("picx", lx + 268, 292, 90, 30, "Remove", 14, false)) { avatar::remove_mine(); dress_avatars(); pic_note.clear(); }
    if (!pic_note.empty()) ink(SMALL, lx + 22, 326, 12, pic_note, Col{1, 0.45f, 0.4f});
    ink(SMALL, lx + 22, 344, 14, "LEVEL " + std::to_string(lv), ACCENT); meter(lx + 22, 366, lw - 44, f);
    const Style& st = STYLES_[save.form];
    ink(SMALL, lx + 22, 380, 14, std::string(st.name) + " style, " + TIER_NAMES[st.tier] + " league", TIER_COL[st.tier]);
    ink(SMALL, lx + 22, 410, 13, "NAME", SOFT);
    if (steam::on) ink(SMALL, lx + 22, 430, 16, "From your Steam account", WHITE);
    else {
        static std::string draft; static bool fresh = true;
        const int wait = 7 - (today() - save.name_day);
        if (wait > 0) { ink(SMALL, lx + 22, 430, 16, save.name, WHITE); ink(SMALL, lx + 22, 454, 13, "You can change it again in " + std::to_string(wait) + (wait == 1 ? " day." : " days."), SOFT); }
        else {
            if (fresh || typing != "pname") { draft = save.name; fresh = false; }
            { std::string kept; for (char c : draft) if (name_char(c) && kept.size() < 12) kept += c; draft = kept; }
            text_box("pname", lx + 22, 428, lw - 150, draft, 12, "Your name", false);
            const bool bad = rude(draft), good = draft.size() >= 3 && !bad && draft != save.name;
            static std::string name_err;
            if (button("psave", lx + lw - 118, 428, 96, 38, "Save", 16, true, good) || (good && typing == "pname" && hit[VK_RETURN])) {
                const auto rows = accounts::list(); const bool local = accounts::find(rows, account) != nullptr;
                name_err = local ? accounts::rename(account, draft) : ""; // your login changes with it
                if (name_err.empty()) { if (local) { account = draft; accounts::claim(account); } save.name = draft; save.name_day = today(); typing.clear(); write_save(); audio::play(audio::OK, 0.6f); }
                else audio::play(audio::NOPE, 0.6f);
            }
            if (typing == "pname" && !typed.empty()) name_err.clear();
            ink(SMALL, lx + 22, 472, 13, bad ? "That name isn't allowed." : !name_err.empty() ? name_err : "You can change your name once a week. It's your login name too.", bad || !name_err.empty() ? Col{1, 0.45f, 0.4f} : SOFT);
        }
    }
    ink(SMALL, lx + 22, 500, 13, "TITLE", SOFT);
    std::vector<int> mine_; for (int i = 0; i < FEAT_COUNT; i++) if (earned(i)) mine_.push_back(i + 1);
    if (mine_.empty()) ink(SMALL, lx + 22, 520, 15, "Earn one on the Progress page.", SOFT);
    else {
        const auto at = std::find(mine_.begin(), mine_.end(), save.title); int k = at == mine_.end() ? -1 : int(at - mine_.begin());
        if (button("tprev", lx + 22, 518, 40, 36, "<", 18, false)) { k = k <= 0 ? (int)mine_.size() - 1 : k - 1; save.title = mine_[k]; write_save(); }
        ink(SMALL, lx + lw / 2, 526, 16, k < 0 ? "None" : FEATS[save.title - 1].name, WHITE, 1);
        if (button("tnext", lx + lw - 62, 518, 40, 36, ">", 18, false)) { k = (k + 1) % (int)mine_.size(); save.title = mine_[k]; write_save(); }
    }
    ink(SMALL, lx + 22, 580, 13, steam::on ? "Signed in with Steam" : "Account: " + account, SOFT);
    if (!steam::on && button("signout", lx + 22, 616, lw - 44, 42, "Log out", 16, false)) { log_out(); return; }
    reveal(from, t, 1);
    from = ui.size();
    const float mx_ = lx + lw + 24, mw = 400;
    char kd[16], wr[16]; snprintf(kd, sizeof kd, "%.2f", save.kills / float(std::max(1, save.deaths))); snprintf(wr, sizeof wr, "%d%%", int(100.f * save.wins / std::max(1, save.games) + 0.5f));
    const struct { const char* n; std::string v; } nums[12] = {{"KILLS", thousands(save.kills)}, {"DEATHS", thousands(save.deaths)}, {"K / D", kd}, {"MATCHES", thousands(save.games)}, {"WINS", thousands(save.wins)}, {"WIN RATE", wr},
        {"BEST MATCH", thousands(save.best)}, {"BEST RUN", thousands(save.streak)}, {"REWIND KILLS", thousands(save.rewinds)}, {"PERFECT BLOCKS", thousands(save.parries)}, {"TIME STOLEN", thousands(save.steals)}, {"STOMPS", thousands(save.stomps)}};
    ink(SMALL, mx_, 192, 13, "YOUR NUMBERS", SOFT);
    for (int i = 0; i < 12; i++) { const float x = mx_ + (i % 2) * (mw / 2 + 6), y = 214 + (i / 2) * 78.f; card_back(x, y, mw / 2 - 6, 70, 0, WHITE); ink(BIG, x + 14, y + 8, 28, nums[i].v, WHITE); ink(SMALL, x + 14, y + 44, 12, nums[i].n, SOFT); }
    reveal(from, t, 2, 26);
    from = ui.size();
    const float rx = mx_ + mw + 24, rw = VW - 48 - rx;
    ink(SMALL, rx, 192, 13, "PRIVACY", SOFT);
    float y = 214;
    auto flip = [&](const char* id, const char* name, int& v, const char* says) { if (row(id, rx, y, rw, name, v ? "On" : "Off", v != 0, 44)) { v = !v; write_save(); } y = para(rx + 16, y + 4, 13, rw - 32, says, SOFT) + 10; };
    flip("pv1", "Friends can find my rooms", save.findable, "Your rooms show up when someone searches your name.");
    flip("pv2", "Hide my name online", save.anon, "Everyone else sees you as Player.");
    flip("pv3", "Streamer mode", save.streamer, "Other people's names and pictures are hidden on your screen.");
    flip("pv4", "Show other players' pictures", save.pics, "Turn off to see everyone as a block face.");
    reveal(from, t, 3, 26);
}

// --- the Community page ---
struct News { const char *when, *title; const char* lines[6]; };
static const News NEWS[] = {
    {"December 2026", "1.8.1  FIXES", {"The Discord buttons work again. The old invite had run out.", "", "", "", "", ""}},
    {"December 2026", "1.8  YOUR STYLE ON DISCORD", {"Link the game to the Rewinders Discord in Settings > Game. You get a role for your style's tier, like Epic or Mythic.", "Your role changes by itself every time you roll a new style.", "Type /unlink in the Discord to remove it whenever you want.", "1.7 and 1.8 can still play together.", "", ""}},
    {"December 2026", "1.7  MATCHMAKING IS LIVE", {"Find Match and 1v1 now put you with people anywhere. The matchmaker is up for real this time, nothing to set up.", "Find a friend's room by their name, from any network.", "Two people on the same wifi can find each other through matchmaking too.", "Older versions can't use it, so update if a friend can't find you.", "", ""}},
    {"December 2026", "1.6  ALWAYS ONLINE", {"Find Match and 1v1 can now find people anywhere, not just on your network, through an always-on matchmaker.", "The game tells you when a new version is out, with a button to grab it. Turn it off in Settings if you want.", "Forgot your name or password? There's a button for that on the sign in screen now.", "Your version shows at the bottom of Home, handy for bug reports.", "", ""}},
    {"December 2026", "1.5  BETTER MAPS", {"Terminus got benches, a newsstand, trolleys, ticket gates and departure boards. More to fight around.", "Skyline got low walls along the roof edges, plus vents, skylights and lights over the plaza.", "Rolling is rare now: slide just before you land and about 1 time in 20 you roll.", "Resolution actually changes the picture in fullscreen.", "Effects don't float around in the menus anymore.", ""}},
    {"December 2026", "1.4  1V1", {"1v1 is here as a limited-time mode. Hit Play 1v1 on the right of Home.", "It finds whoever else is looking, from any league. Nobody on? You get a bot, and a real player takes its place if they join.", "An arrow always points at your opponent in 1v1, the maps are big for two.", "The Discord is up. Button's on Home and on Community.", "", ""}},
    {"December 2026", "1.3  TIME IS THE SCORE", {"Every hit takes time off them and puts it on you. The scoreboard counts seconds now, not kills.", "A kill takes whatever they had left. Hunt the full clocks.", "A podium for the top 3 after every match, then the full results.", "Change any key in Settings. Proper video settings too, and F11 for fullscreen.", "Fixed blocking sometimes not working. Holding slide doesn't chain slides anymore.", "One window per account, so you can't join your own match twice."}},
    {"14 December 2026", "1.2  ACCOUNTS", {"Accounts with a password, remembered on your PC until you log out.", "Profile pictures, on your profile and in the player list.", "Friends, and a death cam that follows whoever got you.", "An attack bar like Minecraft: wait for the mark for a clean hit. New hit sounds.", "Spectate when you're out in Elimination. Depot dressed properly.", "Every fighter and style now named for a part of a watch."}},
    {"13 December 2026", "1.1  THE ARMORY", {"Glove skins: 24 of them, five rarities. The Armory sells six a day, new stock every 24 hours.", "Rooms for friends: give yours a name and a password; friends find it by your name.", "A Profile page: your numbers, your title, and privacy settings.", "One style at a time now, for fairness: a roll replaces it.", "Every shop item has a picture, with its effect running. New finisher and aura effects.", "Every fighter and style renamed for a part of a watch."}},
    {"12 December 2026", "1.0  RHYTHM", {"Fights are about timing now: click as a punch lands for harder hits; mash and you're winded.", "Misses leave you open. Hit someone mid-swing for a Counter. Jabs interrupt.", "A new map, Depot: a big container yard full of corners.", "You build into a sprint now, and hits land a little easier.", "Drip: ten auras you can spot across the map. Play your own music.", "Rude names are refused, and the save file notices tampering."}},
    {"12 December 2026", "0.9  READY TO FIGHT", {"Ten of everything in the shop, and Victories: ten animations for when you win.", "Four new fighters: Quartz, Sundial, Crown and Lume.", "Smoother blows: the hips lead, the fist arcs and snaps out, then settles.", "Sign in with your name. Everyone's name floats over their head.", "Hints while you play, until you've got the hang of it.", "C slides. Shift dashes in the air. Settings and Progress, tidied up."}},
    {"11 December 2026", "0.8  BLOCK PARTY", {"Every fighter rebuilt from blocks, with hit-stop and real sound.", "Find Match and Practice ask what you want to play.", "Daily jobs, a featured mode and a deal every day.", "", "", ""}},
    {"10 December 2026", "0.7  COINS, ROLLS AND STYLES", {"Coins for every fight you win, spent in the shop.", "A roll every ten kills. Sixteen styles, five tiers.", "Leagues: your best style decides who you meet.", "", "", ""}},
    {"10 December 2026", "0.6  NIGHT ARENAS", {"Terminus and Skyline after dark.", "Attacks that change with how you move: rush, dive, riser, ricochet, phase.", "Rewind echoes that repeat your hits.", "", "", ""}},
};
static void page_community(float t) {
    daily_check();
    size_t from = ui.size();
    ink(BIG, 48, 112, 48, "COMMUNITY", WHITE); ink(SMALL, 50, 166, 17, "What's new, what's on today, and where to find everyone else.", SOFT);
    reveal(from, t, 0);
    float y = 214;
    for (int n = 0; n < 7; n++) {
        from = ui.size();
        const News& e = NEWS[n];
        float h = 66; for (auto* l : e.lines) if (*l) { std::string w_ = l; float lw_ = text_w(SMALL, 15, w_); h += 22 * std::max(1.f, ceilf(lw_ / 500)); } // wrap long lines
        if (y + h > VH - 20) break;
        card_back(48, y, 600, h, n == 0 ? 0.6f : 0, n == 0 ? ACCENT : WHITE);
        ink(SMALL, 66, y + 14, 13, e.when, SOFT); ink(BIG, 66, y + 32, 24, e.title, n == 0 ? ACCENT : WHITE);
        float ly = y + 64;
        for (auto* l : e.lines) if (*l) { ui_rect(68, ly + 8, 6, 6, n == 0 ? ACCENT : SOFT); ly = para(84, ly, 15, 548, l, WHITE) + 2; }
        if (n == 0) sticker(560, y - 10, "NEW", ACCENT, 0.08f);
        reveal(from, t, n + 1);
        y += h + 16;
    }
    const float rx = VW - 560, rw = 512;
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
    from = ui.size();
    ink(SMALL, rx, 540, 14, "JOIN IN", SOFT);
    if (big_button("discord", rx, 562, rw / 2 - 7, 56, *DISCORD ? "DISCORD" : "DISCORD SOON", 22, {0.45f, 0.5f, 1}, *DISCORD)) open_url(discord_url().c_str());
    if (big_button("github", rx + rw / 2 + 7, 562, rw / 2 - 7, 56, "THE CODE", 22, {0.93f, 0.92f, 0.88f})) open_url(GITHUB);
    para(rx, 632, 13, rw, "Rewinders is open source. Read it, fix it, make a map for it. Music by Tsorthan Grove, isaiah658 and Joth; sounds by Kenney. All free to share (CC0).", SOFT);
    reveal(from, t, 2, 26);
}

static void page_friends_list(float t) {
    static std::string who, note;
    size_t from = ui.size();
    const float lx = 48, lw = 560, rx = VW - 600, rw = 552;
    ink(SMALL, lx, 192, 13, "ADD A FRIEND", SOFT);
    text_box("fadd", lx, 214, lw - 130, who, 12, "Their name", false);
    if (button("faddgo", lx + lw - 118, 214, 118, 38, "Add", 17, true, who.size() >= 3) || (typing == "fadd" && hit[VK_RETURN])) { note = friends::add(who); if (note.empty()) { who.clear(); audio::play(audio::OK, 0.6f); } }
    if (!note.empty()) ink(SMALL, lx, 258, 13, note, Col{1, 0.45f, 0.4f});
    ink(SMALL, lx, 284, 13, "FRIENDS (" + std::to_string(friends::list.size()) + ")", SOFT);
    float y = 306;
    if (friends::list.empty()) para(lx, y, 14, lw, "No friends yet. Add someone by name, or from the people you've played with.", SOFT);
    for (size_t k = 0; k < friends::list.size() && y < VH - 60; k++) {
        const std::string n = friends::list[k];
        ui_rect(lx, y, lw, 40, {1, 1, 1, 0.05f}); ui_rect(lx, y, 3, 40, GREEN);
        ink(SMALL, lx + 16, y + 10, 18, n, WHITE);
        if (button("ffind" + n, lx + lw - 214, y + 4, 120, 32, "Find rooms", 14, true)) { find_who = n; g.tab = 0; open_setup(SETUP_FRIENDS); found_rooms.clear(); chosen_room = -1; room_asked = true; if (const std::string sv = match_server(); !sv.empty()) guest.ask_rooms(sv.c_str(), n.c_str(), now()); }
        if (button("fdrop" + n, lx + lw - 86, y + 4, 80, 32, "Remove", 14, false)) { friends::drop(n); break; }
        y += 46;
    }
    reveal(from, t, 1);
    from = ui.size();
    ink(SMALL, rx, 192, 13, "PLAYED WITH RECENTLY", SOFT);
    y = 214;
    if (friends::recent.empty()) para(rx, y, 14, rw, "People you meet in online matches show up here.", SOFT);
    for (size_t k = 0; k < friends::recent.size() && y < VH - 60; k++) {
        const std::string n = friends::recent[k]; const bool already = friends::is(n);
        ui_rect(rx, y, rw, 40, {1, 1, 1, 0.05f});
        ink(SMALL, rx + 16, y + 10, 18, n, already ? GREEN : WHITE);
        if (already) ink(SMALL, rx + rw - 16, y + 12, 14, "Friend", GREEN, 2);
        else if (button("frec" + n, rx + rw - 106, y + 4, 100, 32, "Add", 14, true)) { note = friends::add(n); }
        y += 46;
    }
    para(rx, VH - 74, 13, rw, "Friends are kept on this PC. Find their rooms by name; they find yours if Friends can find my rooms is on.", SOFT);
    reveal(from, t, 2, 26);
}
