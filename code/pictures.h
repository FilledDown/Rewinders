// Little 3D pictures for the menus, drawn by the game itself: weapons, fighters, styles, modes, moves, victories, and every
// cosmetic in the shop with its effect running. Twelve by twelve tiles on one sheet; the bottom two rows hold the map photos.
#pragma once

enum { PIC_GEAR = 0, PIC_FACE = 4, PIC_STYLE = PIC_FACE + FIGHTER_COUNT, PIC_MODE = PIC_STYLE + 16, PIC_MOVE = PIC_MODE + 5, PIC_KEEPER = PIC_MOVE + 5, PIC_WIN = PIC_KEEPER + 1,
    PIC_PAINT = PIC_WIN + VICTORY_COUNT, PIC_TRAIL = PIC_PAINT + PAINT_COUNT, PIC_FINISH = PIC_TRAIL + TRAIL_COUNT, PIC_AURA = PIC_FINISH + FINISHER_COUNT, PIC_SKIN = PIC_AURA + AURA_COUNT, PICTURES = PIC_SKIN + SKIN_COUNT,
    PIC_COLS = 12, PIC_TILE = 256, PIC_SHEET = PIC_COLS * PIC_TILE, PIC_PHOTOS = 10 * PIC_TILE };
static_assert(PICTURES <= PIC_COLS * 10, "the picture sheet is full");
static const V3 TIER_PAINT[TIERS] = {hex(0x9AA3AE), hex(0x2F7BFF), hex(0x9A4DFF), hex(0xFFA11C), hex(0xFF2E4A)};
static Target icons;
static void picture(int t) {
    struct Who { int body, gear; const char* clip; float at, turn; V3 p, paint; };
    static const struct { int body, gear; const char* clip; float at, turn; } STYLE[STYLE_COUNT] = {{0, 0, "idle", 0, 0.5f}, {1, 3, "run", 0.1f, 1.1f}, {2, 2, "jabR0", 0.13f, 0.7f}, {5, 2, "block", 0.3f, 0.4f}, {0, 0, "hook0", 0.15f, 0.3f}, {3, 3, "run", 0.36f, 1.2f}, {5, 2, "charge2", 0.2f, 0.5f}, {3, 3, "jabR3", 0.1f, 0.6f},
        {1, 1, "dash", 0.1f, 1.0f}, {2, 2, "smash2", 0.14f, 0.9f}, {4, 3, "smash3", 0.14f, 0.8f}, {4, 3, "rush", 0.14f, 1.0f}, {5, 2, "winner", 1, 0.3f}, {1, 1, "rewind", 0.2f, 0.2f}, {3, 0, "ricochet", 0.14f, 0.9f}, {4, 1, "hook1", 0.17f, 0.4f}};
    static const char* MOVE[5] = {"rush", "dive", "riser", "ricochet", "phase"}; static const float MOVE_AT[5] = {0.14f, 0.12f, 0.15f, 0.14f, 0.11f};
    const V3 mine = PAINTS[save.paint], red = hex(0xE02A38), blue = hex(0x2F6BFF);
    std::vector<Who> who;
    V3 cam{0, 0.98f, 3.5f}; float T = 0.36f;
    if (t < PIC_FACE) cam = {0, 0.1f, 1.75f};
    else if (t < PIC_STYLE) { who.push_back({t - PIC_FACE, -1, "winner", g.time, 0.45f, {}, mine}); cam = {0, 1.56f, 1.25f}; T = 0.30f; }
    else if (t < PIC_MODE) { int i = t - PIC_STYLE; auto& s = STYLE[i]; who.push_back({s.body, s.gear, s.clip, s.at, s.turn, {}, TIER_PAINT[STYLES_[i].tier]}); if (i == 14) who.push_back({s.body, s.gear, "ricochet", 0.06f, s.turn + 0.5f, {-0.7f, 0, -0.9f}, TIER_PAINT[MYTHIC] * 0.5f}); T = 0.33f; }
    else if (t < PIC_MOVE) switch (t - PIC_MODE) {
        case 0: who = {{0, 0, "smash0", 0.16f, 0.9f, {}, mine}}; break;
        case 1: who = {{0, 0, "idle", 0, 0.5f, {-0.45f, 0, 0}, blue}, {5, 2, "idle", 0.3f, 0.3f, {0.45f, 0, -0.3f}, blue}}; break;
        case 2: who = {{4, 3, "charge3", 0, 0.2f, {}, red}}; break;
        case 3: who = {{2, 2, "jabR2", 0.14f, 1.3f, {-0.65f, 0, 0}, hex(0xFFA918)}, {3, 3, "block", 0, -1.3f, {0.6f, 0, 0}, hex(0x8448FF)}}; break;
        default: who = {{1, 1, "fall", 0.2f, 0.6f, {0, 0.25f, 0}, hex(0x18BFD6)}};
    }
    else if (t < PIC_KEEPER) { int i = t - PIC_MOVE; who.push_back({i == 3 ? 3 : i == 4 ? 1 : i == 1 ? 2 : 0, i == 4 ? 3 : 0, MOVE[i], MOVE_AT[i], 1.15f, {0, i == 2 ? 0.1f : 0, 0}, mine}); }
    else if (t == PIC_KEEPER) { who.push_back({4, -1, "winner", 0, 0.4f, {}, hex(0xE0A81E)}); cam = {0, 1.56f, 1.15f}; T = 0.28f; }
    else if (t < PIC_PAINT) { static const char* WINS[VICTORY_COUNT] = {"win0", "win1", "win2", "win3", "win4", "win5", "win6", "win7", "win8", "win9"}; who.push_back({save.style, -1, WINS[t - PIC_WIN], fmodf(g.time, 3), 0.25f, {}, mine}); } // live: they keep moving on the card
    else if (t < PIC_TRAIL) who.push_back({save.style, save.glove, "idle", fmodf(g.time, 1.68f), 0.4f, {}, PAINTS[t - PIC_PAINT]}); // you, in that colour
    else if (t < PIC_FINISH) who.push_back({save.style, -1, "run", fmodf(g.time * 1.2f, 1), 1.2f, {}, mine});
    else if (t < PIC_AURA) { cam = {0, 1.0f, 3.5f}; T = 0.42f; } // the burst on its own
    else if (t < PIC_SKIN) { who.push_back({save.style, -1, "idle", fmodf(g.time, 1.68f), 0.3f, {}, mine}); T = 0.42f; cam = {0, 1.1f, 3.5f}; }
    else cam = {0, 0.1f, 1.75f}; // a skin: the weapons, held up
    glViewport(t % PIC_COLS * PIC_TILE, t / PIC_COLS * PIC_TILE, PIC_TILE, PIC_TILE); glScissor(t % PIC_COLS * PIC_TILE, t / PIC_COLS * PIC_TILE, PIC_TILE, PIC_TILE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    M4 lit; memset(lit.m, 0, sizeof lit.m); lit.m[14] = -1; lit.m[15] = 1; // nothing casts a shadow here
    const float n = 0.1f, f = 20;
    upload_frame(M4{{1 / T, 0, 0, 0, 0, 1 / T, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}} * move(-cam), lit, cam, M4{}, T, T);
    glUseProgram(p_solid.id);
    auto show = [&](const Batch& b, const M4& m, const Look& l) { put(p_solid, b, m, l); };
    if (t < PIC_FACE || t >= PIC_SKIN) { // a pair of weapons, held up
        static M4 bone[BONES];
        Look l{mine, bright_of(mine), 0.3f}; l.hands = 1;
        if (t >= PIC_SKIN) l = gear_look(t - PIC_SKIN, l, float(t));
        const int gear = t < PIC_FACE ? t : save.glove;
        Rig r; for (int s = 0; s < 2; s++) { r.q[s ? ARM_R : ARM_L] = about({0, 0, 1}, (s ? -1 : 1) * 0.12f); r.q[s ? KNUC_R : KNUC_L] = about({0, 0, 1}, (s ? -1 : 1) * 1.4f); }
        pose_bones(r, 0, 0, bone); to_skin(bone); skin = bone;
        show(art.gear[gear], rotX(0.35f) * rotY(0.5f + 0.35f * sinf(g.time * 0.9f + t)) * scale({1.75f, 1.75f, 1.75f}) * rotX(PI) * move({0, -0.9f, 0}), l);
        skin = nullptr;
    }
    for (auto& w : who) {
        static Figure fig; fig.rig = sample(clip(w.clip), w.at);
        Look l{w.paint, bright_of(w.paint), 0.9f}; l.hands = 1;
        draw_figure(w.body, move(w.p) * rotY(PI + w.turn), fig, w.gear, l, false, show);
    }
    // Trails, finishers and auras are light, not solid: drawn with the effects, as if this tile were the camera
    if (t >= PIC_TRAIL && t < PIC_SKIN) {
        const V3 was = g.cam; const M4 was_b = g.cam_b;
        g.cam = cam; g.cam_b = M4{};
        glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ONE, GL_ONE); glDepthMask(0); glDisable(GL_CULL_FACE); // light adds up, and so does how solid the card thinks it is
        if (t < PIC_FINISH) { const int k = t - PIC_TRAIL; if (k != TRAIL_NONE) for (int s = 0; s < 2; s++) for (int q = 0; q < 40; q++) { // the ribbon, wound round the runner
            auto at = [&](int n) { const float u = n / 40.f, a = g.time * 2.4f - u * 7 + s * PI; return V3{cosf(a) * 0.55f, 0.2f + u * 1.6f, sinf(a) * 0.55f}; };
            const float u = q / 40.f; streak(at(q), at(q + 1), 0.06f * sinf(u * PI) + 0.006f, trail_colour(k, mine, u * 0.5f) * 1.6f, sinf(u * PI)); } }
        else if (t < PIC_AURA) for (int twice = 0; twice < 2; twice++) finisher_burst(t - PIC_FINISH, {0, 0.95f, 0}, 0.12f + 0.4f * fmodf(g.time * 0.5f + t * 0.13f, 1), mine); // drawn twice: it's small, so it needs to shine
        else for (int twice = 0; twice < 2; twice++) aura_draw({}, PI + 0.3f, TALL, t - PIC_AURA, mine, float(t), true);
        flush_fx();
        glDepthMask(1); glDisable(GL_BLEND); glEnable(GL_CULL_FACE); glUseProgram(p_solid.id);
        g.cam = was; g.cam_b = was_b;
    }
}
static void draw_icons() { // all of them the first time, then three a frame to keep them fresh
    static int next = 0; bool first = !icons.fbo;
    if (first) {
        make_target(icons, PIC_SHEET, PIC_SHEET);
        GLuint depth;
        glGenRenderbuffers(1, &depth); glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, 0, GL_DEPTH_COMPONENT32F, PIC_SHEET, PIC_SHEET);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        if (HRSRC r = FindResourceW(nullptr, L"PHOTOS", RT_RCDATA); r && SizeofResource(nullptr, r) >= 512 * 288 * 3) { // a photo of each map, on the bottom two rows
            const char* p = (const char*)LockResource(LoadResource(nullptr, r));
            glBindTexture(GL_TEXTURE_2D, icons.tex); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            const int n = std::min<int>(MAP_COUNT, SizeofResource(nullptr, r) / (512 * 288 * 3));
            for (int i = 0; i < n; i++) glTexSubImage2D(GL_TEXTURE_2D, 0, i * 512, PIC_PHOTOS, 512, 288, GL_RGB, GL_UNSIGNED_BYTE, p + i * 512 * 288 * 3);
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, icons.fbo);
    glClearColor(0, 0, 0, 0); glDepthMask(1); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glEnable(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE0 + 3); glBindTexture(GL_TEXTURE_2D, shadow_tex);
    for (int k = 0; k < (first ? (int)PICTURES : 3); k++) { picture(next); next = (next + 1) % PICTURES; }
    if (in_shop()) { // the shelf you're looking at plays at full speed
        static const int FIRST[7] = {PIC_FACE, PIC_PAINT, PIC_TRAIL, PIC_FINISH, PIC_WIN, PIC_AURA, PIC_SKIN}, COUNT[7] = {0, 0, TRAIL_COUNT, FINISHER_COUNT, VICTORY_COUNT, AURA_COUNT, SKIN_COUNT};
        const int s = std::clamp(shop.shelf, 0, 6); for (int k = 0; k < COUNT[s]; k++) picture(FIRST[s] + k);
    }
    glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE); glDisable(GL_DEPTH_TEST);
}
