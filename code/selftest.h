// "Rewinders.exe --test <folder>" checks the rules and lets bots play in a hidden window, saving a log and pictures.
#pragma once

static void snap(const std::string& name) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, shot.fbo);
    std::vector<uint8_t> px(W * H * 4);
    glReadPixels(0, 0, W, H, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, px.data());
    BITMAPFILEHEADER fh{0x4D42, DWORD(54 + px.size()), 0, 0, 54};
    BITMAPINFOHEADER ih{sizeof ih, W, H, 1, 32};
    FILE* f;
    if (fopen_s(&f, (test_dir + "\\" + name + ".bmp").c_str(), "wb")) return;
    fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); fwrite(px.data(), 1, px.size(), f);
    fclose(f);
}
static int self_test() {
    FILE* log; fopen_s(&log, (test_dir + "\\log.txt").c_str(), "w");
    if (!log) return 1;
    bool ok = true;
    auto check = [&](bool good, const char* what) { fprintf(log, "%s  %s\n", good ? "ok  " : "FAIL", what); fflush(log); ok &= good; };

    // --- rules
    auto quiet = [](uint32_t seed) { World w; w.begin(seed, 0.5f); w.countdown = 0; for (int i = 2; i < PLAYERS; i++) { w.pl[i].alive = false; w.pl[i].out = true; } return w; };
    auto place = [](World& w, int i, V3 p) { w.pl[i].p = p; w.pl[i].started = true; w.pl[i].age = 3; w.pl[i].v = {}; };
    Input none[PLAYERS];
    {
        World w = quiet(1);
        place(w, 0, {-12, 0.01f, 5}); place(w, 1, {12, 0.01f, 5});
        w.pl[0].hp = 90;
        Input in[PLAYERS]; in[0].yaw = -PI / 2; in[0].z = 1;
        V3 start = w.pl[0].p;
        for (int i = 0; i < 60; i++) w.step(in);
        bool ran = len(w.pl[0].p - start) > 2;
        w.pl[0].hp = 20;
        float clock = w.pl[0].clock;
        in[0].z = 0; in[0].rewind = true;
        for (int i = 0; i < 30; i++) w.step(in);
        check(ran && len(w.pl[0].p - start) < 0.6f && w.pl[0].hp == 90, "rewind returns you to where you were, with your health");
        check(fabsf(clock - w.pl[0].clock - 5.5f) < 0.1f, "rewind costs five seconds");
        w.pl[0].clock = 5.5f; w.pl[0].rewind_cd = 0; in[0].rewind = false;
        for (int i = 0; i < 40; i++) w.step(in);
        w.pl[0].clock = 5.5f; w.pl[0].rewind_cd = 0; in[0].rewind = true;
        w.step(in);
        check(w.pl[0].rewinding < 0, "you can't rewind with under six seconds left");
    }
    {
        World w = quiet(2);
        place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, -2});
        w.pl[0].clock = 3; w.pl[0].hp = 30; w.pl[1].hp = 5; w.pl[0].main = RATCHET;
        Input in[PLAYERS]; in[0].fire = true;
        in[0].pitch = -0.06f;
        for (int i = 0; i < 20 && w.pl[1].alive; i++) w.step(in);
        check(!w.pl[1].alive && w.pl[0].kills == 1 && w.pl[0].clock > 19 && w.pl[0].hp == 80, "a kill refills your clock and heals 50");
    }
    {
        World w = quiet(3);
        place(w, 0, {-12, 0.01f, 8}); w.pl[0].clock = 0.1f;
        for (int i = 0; i < 12; i++) w.step(none);
        check(!w.pl[0].alive && w.pl[0].timeouts == 1 && w.pl[0].kills == 0, "an empty clock stops you");
        for (int i = 0; i < 130; i++) w.step(none);
        check(w.pl[0].alive && w.pl[0].clock > 19, "you wind up again two seconds later");
    }
    {
        World w = quiet(4);
        place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 5}); w.pl[0].hp = w.pl[1].hp = 5;
        w.harms = {{0, 1, RATCHET, 10}, {1, 0, RATCHET, 10}};
        w.step(none);
        check(w.pl[0].kills == 1 && w.pl[1].kills == 1, "two players can kill each other");
    }
    {
        World w = quiet(7);
        Input in[PLAYERS];
        auto seen = [&](int type) { bool yes = false; for (auto& e : w.events) yes |= e.type == type && e.a == 0; return yes; };
        auto go = [&](V3 at, float yaw) { place(w, 0, at); w.pl[0].k = {}; w.pl[0].clock = LIFE; w.pl[0].hp = 100; w.pl[0].ground = false; w.events.clear(); in[0] = {}; in[0].yaw = yaw; in[0].z = 1; w.pl[0].was = {}; w.time = 1; };
        go({-12, 0.01f, 7}, PI);
        for (int i = 0; i < 60; i++) w.step(in);
        check(seen(E_VAULT) && w.pl[0].p.y > 0.85f, "running at a low wall vaults it");
        go({-14, 0.01f, -21.5f}, -PI / 2);
        float most = 0;
        for (int i = 0; i < 100; i++) { in[0].jump = i == 25; w.step(in); most = std::max(most, hypotf(w.pl[0].v.x, w.pl[0].v.z)); }
        check(seen(E_WALL) && most > RUN + 1.5f, "jumping beside a wall runs along it, faster than running");
        go({-29, 0.01f, 2.5f}, PI / 2);
        for (int i = 0; i < 60; i++) { in[0].jump = i == 3 || i == 24; w.step(in); }
        check(seen(E_KICK), "jumping again kicks off the wall");
        go({-12, 0.01f, -12}, PI / 2);
        for (int i = 0; i < 60; i++) { in[0].jump = i == 18; w.step(in); }
        check(seen(E_MANTLE), "you can climb over a 3.4 metre wall");
        go({24, 12, 9.5f}, 0);
        in[0].z = 0;
        for (int i = 0; i < 120 && !w.pl[0].ground; i++) { in[0].slide = w.pl[0].p.y < 3.2f; w.step(in); }
        check(seen(E_ROLL) && !seen(E_HARD), "pressing slide before a big landing rolls");
        go({24, 12, 9.5f}, 0);
        in[0].z = 0;
        for (int i = 0; i < 120 && !w.pl[0].ground; i++) w.step(in);
        check(seen(E_HARD), "not pressing it lands hard");
        go({18.5f, 4.02f, -18.5f}, PI);
        for (int i = 0; i < 260; i++) { in[0].jump = i >= 8 && i < 40; w.step(in); }
        check(seen(E_ZIP) && w.pl[0].p.z > 18, "zip lines carry you across");
    }
    {
        World w = quiet(5);
        place(w, 0, {5, 0.01f, 16}); w.time = 41.9f;
        for (int i = 0; i < 90 && w.pl[0].alive; i++) w.step(none);
        check(!w.pl[0].alive && w.kills_by[BY_TRAIN] == 1, "the train is deadly");
    }
    {
        World w; w.begin(6, 0.5f); w.countdown = 0; w.left = 0.05f;
        w.pl[2].kills = w.pl[5].kills = 9;
        Input in[PLAYERS];
        for (int i = 0; i < 3600 && !w.over; i++) { for (int k = 0; k < PLAYERS; k++) in[k] = w.think(k); w.step(in); }
        check(w.overtime && w.over && (w.winner == 2 || w.winner == 5), "a tie is settled between the tied players");
    }
    {
        bool reach = true;
        for (auto& a : arena.spawns) for (auto& b : arena.spawns) if (len(a - b) > 1 && find_path(a, b, false).empty()) reach = false;
        check(reach, "every spawn can walk to every other");
        World w; w.begin(8, SKILL[1]);
        Input in[PLAYERS];
        bool sane = true;
        while (!w.over && w.time < 420) { for (int k = 0; k < PLAYERS; k++) in[k] = w.think(k); w.step(in); w.events.clear(); for (auto& p : w.pl) sane &= std::isfinite(p.p.x + p.p.y + p.p.z) && p.p.y > -0.1f && p.p.y < 14; }
        int kills = 0, deaths = 0, outs = 0;
        for (auto& p : w.pl) { kills += p.kills; deaths += p.deaths; outs += p.timeouts; }
        float rate = kills / ((w.time - 3) / 60) / PLAYERS;
        fprintf(log, "      bots: %.2f kills a minute each (aim for 4), %.0f%% of lives ended by the clock\n", rate, 100.f * outs / std::max(1, deaths));
        check(w.over && sane && rate > 2.5f && rate < 6, "a full bot match runs at the right pace");
    }

    // --- pictures
    const float dt = 1 / 60.f;
    auto frame_ = [&](bool wait = false) {
        test_clock += dt;
        update(dt); set_camera(dt); draw_scene(); draw_ui(dt);
        memset(hit, 0, sizeof hit); mouse_hit = false;
        if (wait) glFinish();
    };
    to_menu();
    for (int i = 0; i < 240; i++) frame_();
    snap("01-menu");
    for (int t = 1; t < 5; t++) { g.tab = t; for (int i = 0; i < 60; i++) frame_(); snap("02-tab" + std::to_string(t)); }
    begin();
    for (int i = 0; i < 100; i++) frame_();
    snap("03-countdown");
    int pics = 0, rewinds = 0, deaths = 0, lows = 0, guns = 0;
    for (int i = 0; i < 60 * 100 && g.state == PLAY; i++) {
        save.gun = (i / 900) % 4;
        frame_();
        const Player& p = g.w.pl[ME];
        if (i % 400 == 390 && pics < 14) snap("04-play-" + std::to_string(10 + pics++));
        if (p.rewinding > 0.15f && p.rewinding < 0.18f && rewinds < 2) snap("05-rewind-" + std::to_string(rewinds++));
        if (!p.alive && p.dead_t > 1 && p.dead_t < 1.02f && deaths < 2) snap("06-stopped-" + std::to_string(deaths++));
        if (p.alive && p.clock < 5 && p.clock > 4.98f && lows < 2) snap("07-low-" + std::to_string(lows++));
        if (p.alive && p.shot_t < 0.02f && p.main == guns && p.slot == 0 && guns < 4) snap("08-gun-" + std::to_string(guns++));
    }
    LARGE_INTEGER a, b, fq;
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&a);
    for (int i = 0; i < 200; i++) frame_(true);
    QueryPerformanceCounter(&b);
    fprintf(log, "      average frame %.2f ms at %dx%d\n", double(b.QuadPart - a.QuadPart) / fq.QuadPart * 1000 / 200, W, H);
    for (int i = 0; i < 300 && !g.w.pl[ME].alive; i++) frame_();
    for (int i = 0; i < 100 && g.w.pl[ME].past.size() < 60; i++) frame_();
    { Player& p = g.w.pl[ME]; p.clock = 14; p.rewinding = 0; V3 q = p.past[0].p; g.w.say(E_REWIND, ME, -1, p.p, q); react(g.w.events.back()); g.w.events.clear(); for (int i = 0; i < 14; i++) frame_(); snap("05-rewind"); }
    g.state = PAUSE;
    for (int i = 0; i < 60; i++) frame_();
    snap("09-pause");
    g.state = PLAY;
    // Beauty shots, from fixed spots around the station
    // Each kind of move, seen from the side and through your eyes
    {
        g.w.countdown = 0;
        struct { const char* name; std::function<void(Player&)> set; } moves[] = {
            {"run", [](Player& p) { p.v = {0, 0, -11}; p.ground = true; p.stride = 0.6f; }}, {"slide", [](Player& p) { p.v = {0, 0, -12}; p.slide = 0.5f; p.low = true; p.ground = true; }},
            {"wallrun", [](Player& p) { p.v = {0, 0, -11}; p.ground = false; p.k.wall = {1, 0, 0}; p.stride = 0.5f; }}, {"vault", [](Player& p) { p.v = {0, 0, -9}; p.ground = false; p.k.move = VAULT; p.k.t = 0.12f; p.k.secs = 0.24f; }},
            {"climb", [](Player& p) { p.v = {0, 5, 0}; p.ground = false; p.k.climbing = true; }}, {"roll", [](Player& p) { p.v = {0, 0, -11}; p.ground = true; p.k.roll_t = 0.2f; p.low = true; }},
            {"zip", [](Player& p) { p.v = {0, 0, -15}; p.ground = false; p.k.move = ZIPPING; }}, {"air", [](Player& p) { p.v = {0, -4, -9}; p.ground = false; }}};
        g.sepia = 0; g.hurt = 0;
        State was = g.state;
        int at = 0;
        for (auto& m : moves) {
            for (int k = 0; k < PLAYERS; k++) { Player& q = g.w.pl[k]; q.alive = true; q.rewinding = -1; q.melee = q.reload = 0; q.hurt_t = q.shot_t = 9; q.pitch = 0; q.low = false; q.slide = 0; q.k = {}; q.yaw = 0; q.p = g.was[k] = V3{-2.f + k * 1.25f, m.name == std::string("run") || m.name == std::string("slide") || m.name == std::string("roll") ? 0.9f : 1.4f, 12}; m.set(q); q.stride += k * 0.35f; }
            g.state = PLAY; g.yaw = 0; g.pitch = -0.1f; g.acc = 0;
            for (int i = 0; i < 40; i++) { animate(dt); animate_hands(dt); set_camera(dt); }
            test_clock += dt; draw_scene(); draw_ui(dt); snap("12-" + std::to_string(at) + m.name + "-you");
            g.state = MENU;
            set_camera(0);
            g.sepia = 0; g.hurt = 0; g.cam = {2.4f, 2.3f, 18.5f}; g.cam_b = M4{}; g.tany = tanf(0.4f); g.tanx = g.tany * W / H;
            V3 c = g.cam; const float ne = 0.05f, f = 300;
            view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * move(-c);
            for (int k = 0; k < PLAYERS; k++) g.w.pl[k].yaw = k * 0.8f;
            draw_scene(); snap("12-" + std::to_string(at++) + m.name);
        }
        g.state = was;
    }
    const struct { V3 p; float yaw, pitch; } views[] = {{{-27, 1.7f, 8}, -1.0f, 0.02f}, {{28, 4, 9}, 1.1f, -0.1f}, {{0, 6, -20}, PI, -0.15f}, {{-14.7f, 6, 18}, -0.7f, -0.1f}, {{0, 4.2f, 5.5f}, 0, -0.12f}, {{-20, 1.7f, -8}, -1.6f, 0}};
    int n = 0;
    for (auto& v : views) {
        for (int i = 0; i < 20; i++) frame_();
        set_camera(0);
        g.cam = v.p;
        State was = g.state; g.state = MENU; // hides the hands and the HUD
        M4 m = euler(v.pitch, v.yaw, 0); g.cam_b = m; g.tany = tanf(0.6f); g.tanx = g.tany * W / H;
        V3 r = col(m, 0), u = col(m, 1), z = col(m, 2), c = v.p;
        M4 view{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
        const float ne = 0.05f, f = 300;
        view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * view;
        if (n == 4) for (int k = 0; k < PLAYERS; k++) { Player& q = g.w.pl[k]; q.alive = true; q.v = {}; q.low = false; q.ground = true; q.hurt_t = 9; q.pitch = 0; q.slot = 0; q.main = k % 4; q.rewinding = q.melee = -1; q.p = g.was[k] = c + V3{(k - 3.5f) * 0.85f, -1.8f, -3.6f}; q.yaw = k % 2 ? PI + 0.5f : 0.6f; }
        draw_scene();
        g.state = was;
        snap("11-view-" + std::to_string(n++));
    }
    if (g.state == PLAY) { g.w.over = true; g.w.winner = ME; g.w.say(E_OVER, ME); react(g.w.events.back()); g.w.events.clear(); }
    for (int i = 0; i < 150; i++) frame_();
    check(g.state == OVER, "the match ends on the results board");
    snap("10-over");
    check(glGetError() == 0, "no graphics errors");
    audio::make_all();
    bool sound_ok = true;
    for (auto& s : audio::bank) { float m = 0; for (float v : s.l) m = std::max(m, fabsf(v)); if (!(m > 0.05f && m < 1)) sound_ok = false; }
    check(sound_ok, "every sound has a sane level");
    fclose(log);
    return ok ? 0 : 1;
}
