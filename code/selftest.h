// rewinders.exe --test <folder>
// runs a bunch of checks + bot matches in a hidden window, dumps log.txt and screenshots into the folder
// run this before you push anything, it catches most of the dumb stuff
#pragma once

static void snap(const std::string& name) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, shot.fbo);
    std::vector<uint8_t> px(W * H * 4);
    glReadPixels(0, 0, W, H, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, px.data());
#ifdef _WIN32
    BITMAPFILEHEADER fh{0x4D42, DWORD(54 + px.size()), 0, 0, 54};
    BITMAPINFOHEADER ih{sizeof ih, W, H, 1, 32};
#else
    struct { uint16_t magic; uint32_t size; uint16_t r1, r2; uint32_t off; } __attribute__((packed)) fh{0x4D42, uint32_t(54 + px.size()), 0, 0, 54};
    struct { uint32_t sz; int32_t w, h; uint16_t planes, bpp; uint32_t comp, imgsz; int32_t xppm, yppm; uint32_t used, important; } ih{40, W, H, 1, 32, 0, 0, 0, 0, 0, 0};
#endif
    FILE* f;
    if (fopen_s(&f, (test_dir + "/" + name + ".bmp").c_str(), "wb")) return;
    fwrite(&fh, 14, 1, f); fwrite(&ih, 40, 1, f); fwrite(px.data(), 1, px.size(), f);
    fclose(f);
}
// rewinders.exe --clip <folder> [seconds]
// a bot plays you through a match at full skill. writes clip.mp4 (silent, piped through ffmpeg: REWINDERS_FFMPEG or ffmpeg on PATH),
// clip.pcm (the game's own sound, 44100 hz stereo 16 bit) and clip.txt (one line a frame: frame kills alive rewinding clock streak hits_landed hits_taken)
static int record_clip(int secs) {
    save.signed_in = 1; save.hints = 0; avatar::load_mine();
    audio::make_all(); // no speaker, mixed a frame at a time below
    const char* ff = getenv("REWINDERS_FFMPEG"); if (!ff || !*ff) ff = "ffmpeg";
    char cmd[2048];
#ifdef _WIN32
    snprintf(cmd, sizeof cmd, "\"\"%s\" -loglevel error -y -f rawvideo -pix_fmt bgra -s %dx%d -r 60 -i - -vf vflip -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p \"%s\\clip.mp4\"\"", ff, W, H, test_dir.c_str());
    FILE* vid = _popen(cmd, "wb");
#else
    snprintf(cmd, sizeof cmd, "\"%s\" -loglevel error -y -f rawvideo -pix_fmt bgra -s %dx%d -r 60 -i - -vf vflip -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p \"%s/clip.mp4\"", ff, W, H, test_dir.c_str());
    FILE* vid = popen(cmd, "w");
#endif
    FILE *pcm = nullptr, *txt = nullptr;
    if (!vid || fopen_s(&pcm, (test_dir + "/clip.pcm").c_str(), "wb") || fopen_s(&txt, (test_dir + "/clip.txt").c_str(), "w")) {
        fprintf(stderr, "record_clip: couldn't start ffmpeg or write to %s\n", test_dir.c_str());
        return 1;
    }
    begin();
    for (int k = 0; k < PLAYERS; k++) g.w.brain[k].skill = k == ME ? 1.f : 0.25f; // a bot lobby, so you get to show off
    std::vector<uint8_t> px(W * H * 4);
    int16_t s[512 * 2];
    const float dt = 1 / 60.f;
    for (int f = 0; f < secs * 60 && g.state == PLAY; f++) {
        test_clock += dt;
        update(dt); set_camera(dt); draw_scene(); draw_ui(dt);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, shot.fbo);
        glReadPixels(0, 0, W, H, 0x80E1 /* BGRA */, GL_UNSIGNED_BYTE, px.data());
        fwrite(px.data(), 1, px.size(), vid);
        for (int n = audio::SR / 60; n > 0; n -= 512) { int k = std::min(n, 512); audio::mix_block(s, k); fwrite(s, 4, k, pcm); }
        const Player& p = g.w.pl[ME];
        fprintf(txt, "%d %d %d %d %.2f %d %d %d\n", f, p.kills, p.alive ? 1 : 0, p.rewinding >= 0 ? 1 : 0, p.clock, p.streak, hits_landed, hits_taken);
    }
    fclose(txt); fclose(pcm);
    return
#ifdef _WIN32
        _pclose(vid);
#else
        pclose(vid);
#endif
}
static int self_test() {
    FILE* log; fopen_s(&log, (test_dir + "/log.txt").c_str(), "w");
    if (!log) return 1;
    bool ok = true;
    save.signed_in = 1; avatar::load_mine();
    auto check = [&](bool good, const char* what) { fprintf(log, "%s  %s\n", good ? "ok  " : "FAIL", what); fflush(log); ok &= good; };

    // --- rules ---
    auto quiet = [](uint32_t seed) { World w; w.begin(seed, 0.5f); w.countdown = 0; for (auto& p : w.pl) { p.form = 0; p.hp = 100; } for (int i = 2; i < PLAYERS; i++) { w.pl[i].alive = false; w.pl[i].out = true; } return w; };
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
        place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 6});
        w.pl[0].clock = 3; w.pl[0].hp = 30; w.pl[1].hp = 5;
        Input in[PLAYERS]; in[0].fire = true;
        for (int i = 0; i < 20 && w.pl[1].alive; i++) w.step(in);
        check(!w.pl[1].alive && w.pl[0].kills == 1 && w.pl[0].clock > 19 && w.pl[0].hp == 80, "a kill refills your clock and heals 50");
    }
    {
        World w = quiet(3);
        place(w, 0, {-12, 0.01f, 8}); w.pl[0].clock = 0.1f;
        for (int i = 0; i < 12; i++) w.step(none);
        check(!w.pl[0].alive && w.pl[0].timeouts == 1 && w.pl[0].kills == 0, "an empty clock stops you");
        for (int i = 0; i < int(RESPAWN * 60) + 10; i++) w.step(none);
        check(w.pl[0].alive && w.pl[0].clock > 19, "you wind up again once the death cam is over");
    }
    {
        World w = quiet(4);
        place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 5}); w.pl[0].hp = w.pl[1].hp = 5;
        w.harms = {{0, 1, PUNCH, 10}, {1, 0, PUNCH, 10}};
        w.step(none);
        check(w.pl[0].kills == 1 && w.pl[1].kills == 1, "two players can kill each other");
    }
    {
        int got[TIERS] = {}; Rng dice(11);
        for (int i = 0; i < 200000; i++) { float a = dice.f(); got[STYLES_[World::roll_style(a, dice.f())].tier]++; }
        bool fair = true;
        for (int t = 0; t < TIERS; t++) fair &= fabsf(got[t] / 200000.f - TIER_ODDS[t]) < 0.005f;
        check(fair, "rolls come out at the odds shown");
        auto hit_with = [&](int form) { World w = quiet(9); place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 6}); w.pl[1].yaw = PI; w.pl[0].form = form; Input in[PLAYERS]; in[0].fire = true; in[1].yaw = PI; for (int i = 0; i < 14; i++) w.step(in); return 100 - w.pl[1].hp; };
        float plain = hit_with(0), boxer = hit_with(4);
        check(plain > 3 && fabsf(boxer / plain - 1.1f) < 0.02f, "a Boxer hits ten percent harder");
        auto power = [&](int form, int ticks) { World w = quiet(9); place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 5.5f}); w.pl[1].yaw = PI; w.pl[0].form = form; Input in[PLAYERS]; in[1].yaw = PI; for (int i = 0; i < 60; i++) w.step(in); w.pl[0].p.x = w.pl[1].p.x = -12; in[0].power = true; for (int i = 0; i < ticks; i++) w.step(in); return w; };
        check(len(power(8, 1).pl[0].p - V3{-12, 0, 8}) > 1.2f, "Blink moves you");
        check(power(9, 4).pl[1].hp < 80, "Quake hurts everyone near");
        check(power(11, 4).pl[0].cloaked(), "Cloak hides you");
        check(power(13, 4).pl[1].slow > 2, "Stasis slows them");
        check(power(14, 2).echoes.size() == 1, "Double sends out an echo");
        check(power(15, 4).pl[1].stun > 0.8f, "Zero Hour freezes them");
        World t = power(12, 4); t.shove(1, 1, {0, 0, 1}, 1, 0); t.shove(0, 1, {0, 0, 1}, 20, 1); check(t.pl[0].stun <= 0, "nothing moves you while Unstoppable");
        // attacks that come out of moving
        auto moving = [&](std::function<void(Player&)> set) { World w = quiet(9); place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 5}); w.pl[1].yaw = PI; Input in[PLAYERS]; in[1].yaw = PI; in[0].z = 1; w.pl[0].ground = true; set(w.pl[0]); in[0].slide = w.pl[0].slide > 0; w.pl[0].was.slide = in[0].slide; in[0].fire = true; w.step(in); return w.pl[0].act; };
        check(moving([](Player& p) { p.v = {0, 0, -13}; }) == RUSHING, "hitting at a sprint is a rush");
        check(moving([](Player& p) { p.p.y = 3; p.ground = false; p.v = {0, -3, -8}; p.k.air = 0.5f; }) == DIVING, "hitting on the way down is a dive kick");
        check(moving([](Player& p) { p.v = {0, 0, -12}; p.slide = 0.5f; p.low = true; }) == RISING, "hitting out of a slide is a riser");
        check(moving([](Player& p) { p.k.dash_t = 0.1f; p.v = {0, 0, -14}; }) == PHASING, "hitting after a dash phases through");
        // an echo hits where you hit
        World w = quiet(9); Input in[PLAYERS];
        place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 6}); in[1].yaw = PI;
        for (int i = 0; i < 70; i++) { in[0].fire = i % 6 < 3; w.pl[1].hp = 100; w.pl[1].v = {}; w.pl[1].p = {-12, 0.01f, 6}; w.step(in); }
        in[0].fire = false; in[0].rewind = true;
        for (int i = 0; i < 30; i++) w.step(in);
        bool sent = w.echoes.size() == 1; float worst = 100;
        for (int i = 0; i < 160; i++) { w.pl[0].p = {8, 0.01f, 8}; w.pl[1].hp = 100; w.pl[1].p = {-12, 0.01f, 6}; w.step(in); worst = std::min(worst, w.pl[1].hp); }
        check(sent && worst < 100 && w.echoes.empty(), "rewinding leaves an echo that repeats your hits");
    }
    {
        net::Lobby lobby; net::Host h; net::Client same_, other; World w = quiet(1); double t = 1;
        bool up_ = lobby.sock.open(net::LOBBY_PORT, true) && h.open(true);
        h.list("127.0.0.1", EPIC); same_.seek("127.0.0.1", EPIC, t, true); other.seek("127.0.0.1", MYTHIC, t, true);
        bool yes = false, no = false;
        for (int i = 0; i < 60 && up_; i++) { t += 0.1; h.receive(w, 0, 0, t); lobby.step(t); yes |= same_.seeking && same_.found(t); no |= other.seeking && other.found(t); Sleep(1); }
        check(up_ && yes && !no && ntohs(same_.host.sin_port) == net::PORT, "the matchmaker only sends you to your own league");
        h.close(); lobby.sock.close(); same_.close(); other.close();
    }
    {
        World w; w.begin(5, 0.5f, 3); w.countdown = 0; for (int k = 1; k < PLAYERS; k++) { w.pl[k].alive = false; w.pl[k].out = true; }
        Input in[PLAYERS]; place(w, 0, {-12, 0.01f, 8}); w.pl[0].alive = true; w.time = 1;
        for (int i = 0; i < 90; i++) { in[0].z = 1; w.step(in); }
        const float before = w.pl[0].clock; in[0] = {}; in[0].rewind = true; for (int i = 0; i < 30; i++) w.step(in);
        bool rewound = false; for (auto& e : w.events) rewound |= e.type == E_REWIND;
        check(!w.rule().clock && !rewound && w.pl[0].rewinding < 0 && w.pl[0].clock == before, "Free for All has no rewind and no time to gain");
    }
    {
        World w = quiet(9);
        Input in[PLAYERS];
        auto seen = [&](int type) { bool yes = false; for (auto& e : w.events) yes |= e.type == type; return yes; };
        auto face = [&](float gap, float yaw1) {
            w = quiet(9); w.time = 1;
            place(w, 0, {-12, 0.01f, 8}); place(w, 1, {-12, 0.01f, 8 - gap});
            for (auto& q : in) q = {};
            w.pl[0].yaw = in[0].yaw = 0; w.pl[1].yaw = in[1].yaw = yaw1;
        };
        auto run = [&](int ticks, std::function<void(int)> each = [](int) {}) { for (int i = 0; i < ticks; i++) { each(i); w.step(in); } };
        face(2, PI);
        const int gap = int(GLOVES[0].cool * 60) + 4;
        run(gap * 3, [&](int i) { in[0].fire = i % gap < 3; });
        check(w.pl[1].hp <= 100 - (GLOVES[0].jab * 2 + GLOVES[0].hook) + 1, "three clean clicks throw a jab, a jab and a hook");
        face(2, PI);
        run(20, [&](int i) { in[0].fire = i < 3; }); const float first = 100 - w.pl[1].hp;
        run(20, [&](int i) { in[0].fire = i < 3; }); const float second = 100 - w.pl[1].hp - first;
        check(first > GLOVES[0].jab * 0.9f && second > 0 && second < first * 0.6f, "clicking before the bar fills hits weak");
        check(w.timed() && w.pl[0].taken > 1.2f && w.pl[0].taken < 1.5f && w.pl[1].clock < w.pl[0].clock, "hits take time: a clean one a second, a weak one less");
        face(2, PI);
        in[0].fire = true; run(58);
        float charged = w.pl[0].charge, before = w.pl[1].hp;
        in[0].fire = false; w.pl[1].p = w.pl[0].p + V3{0, 0, -2}; run(20);
        check(charged >= 1 && before - w.pl[1].hp > GLOVES[0].smash - 1, "holding winds up a smash");
        face(2, PI);
        in[1].block = true; run(20); in[0].fire = true; run(20);
        check(seen(E_BLOCK) && w.pl[1].hp > 96, "blocking soaks up most of a punch");
        face(2, PI);
        in[0].fire = true; run(2); in[1].block = true; run(20);
        check(seen(E_PARRY) && w.pl[0].stun > 0 && w.pl[1].hp == 100, "blocking at the last moment stuns the attacker");
        face(2, PI);
        in[1].block = true; run(20); in[0].kick = true; run(20);
        check(seen(E_BREAK) && w.pl[1].stun > 0, "a kick breaks a block");
        face(2, PI);
        in[1].block = true; run(10); in[1].block = false; run(60); in[1].block = true; run(5);
        check(w.pl[1].guard >= 0, "you can block again after letting go");
        in[1].block = false;
        face(2, 0);
        w.pl[0].clock = 10; w.pl[1].clock = 10; in[0].fire = true; run(15);
        check(seen(E_STEAL) && w.pl[0].clock > 11.5f && w.pl[1].clock < 8, "hitting someone's back steals their time");
        face(2, PI);
        w.pl[0].p = {-27, 0.01f, 8}; w.pl[1].p = {-28.4f, 0.01f, 8}; w.pl[0].yaw = in[0].yaw = PI / 2; w.pl[1].yaw = in[1].yaw = -PI / 2;
        in[0].kick = true; run(40);
        check(seen(E_SLAM), "kicking someone into a wall hurts them more");
        face(5, PI);
        w.pl[0].p.y = 4; w.pl[0].p.z = w.pl[1].p.z; w.pl[0].ground = false; run(40);
        check(w.pl[1].hp < 60, "landing on a head stomps it");
        face(4, PI);
        w.pl[0].v = {0, 0, -11}; in[0].z = 1; in[0].slide = true; run(40);
        check(w.pl[1].hp < 90 && w.pl[1].hp > 70, "sliding into legs trips them");
        auto smash = [&](int glove, float gap) { face(gap, PI); w.pl[0].glove = glove; w.pl[0].act = CHARGING; w.pl[0].act_t = 1; w.pl[0].charge = 1; w.pl[0].ground = true; run(25); };
        smash(0, 3.9f); w.pl[1].p.z = 8 - 3.9f;
        smash(0, 3.9f);
        check(w.pl[1].hp < 100, "springers smash from far away");
        face(2, PI); w.pl[2].alive = true; w.pl[2].out = false; place(w, 2, {-12, 0.01f, 10}); w.pl[0].glove = 1; w.pl[0].act = CHARGING; w.pl[0].act_t = 1; w.pl[0].charge = 1; run(25);
        check(w.pl[1].hp < 100 && w.pl[2].hp < 100, "clappers hit all round you");
        face(3, PI); w.pl[0].glove = 2; w.pl[0].p.y = 3.5f; w.pl[0].ground = false; w.pl[0].act = CHARGING; w.pl[0].act_t = 1; w.pl[0].charge = 1; run(40);
        check(w.pl[1].hp < 90, "hammers dive out of the air");
        smash(3, 2);
        check(seen(E_GRAB) && w.pl[1].p.z > 7, "pinchers throw people over your shoulder");
        face(2, PI);
        run(40); w.pl[0].stun = 1; in[0].rewind = true; run(3);
        check(w.pl[0].rewinding >= 0, "you can rewind out of a stun");
    }
    {
        World w = quiet(7);
        Input in[PLAYERS];
        auto seen = [&](int type) { bool yes = false; for (auto& e : w.events) yes |= e.type == type && e.a == 0; return yes; };
        auto go = [&](V3 at, float yaw) { place(w, 0, at); w.pl[0].k = {}; w.pl[0].slide = w.pl[0].slide_cd = 0; w.pl[0].clock = LIFE; w.pl[0].hp = 100; w.pl[0].ground = false; w.events.clear(); in[0] = {}; in[0].yaw = yaw; in[0].z = 1; w.pl[0].was = {}; w.time = 1; };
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
        check(!seen(E_DASH) && (seen(E_ROLL) || seen(E_HARD)), "slide right before a big landing doesn't dash");
        { // its own world, so 20000 ticks of jumping doesn't disturb the tests after it
            World r; r.begin(5, 0.5f); r.countdown = 0; place(r, 0, {-12, 0.01f, 8}); r.pl[0].k = {}; r.pl[0].yaw = 0;
            Input ri[PLAYERS] = {};
            int rolls = 0, jumps = 0;
            for (int i = 0; i < 400 * 50; i++) { // 400 jumps in place, slide pressed just before each landing
                Player& q = r.pl[0];
                ri[0].jump = i % 50 >= 2 && i % 50 < 6; ri[0].slide = i % 50 > 10 && q.v.y < -3 && q.p.y < 0.5f;
                r.left = 300; q.clock = LIFE; q.hp = 100; // way longer than a match, don't let anything end
                r.step(ri);
                for (auto& ev : r.events) { rolls += ev.type == E_ROLL && ev.a == 0; jumps += ev.type == E_JUMP && ev.a == 0; }
                r.events.clear();
                if (q.ground && (fabsf(q.p.z - 8) > 2 || fabsf(q.p.x + 12) > 2)) { q.p = {-12, q.p.y, 8}; q.v.x = q.v.z = 0; } // rolls push you forward, keep it in place
            }
            fprintf(log, "      %d rolls in %d jumps\n", rolls, jumps);
            check(jumps > 300 && rolls >= jumps / ROLL_ODDS / 3 && rolls <= jumps * 3 / ROLL_ODDS, "rolls only happen about 1 time in 20");
        }
        go({24, 12, 9.5f}, 0);
        in[0].z = 0;
        for (int i = 0; i < 120 && !w.pl[0].ground; i++) w.step(in);
        check(seen(E_HARD), "not pressing it lands hard");
        auto speed = [&] { return hypotf(w.pl[0].v.x, w.pl[0].v.z); };
        auto top_of = [&](int hold) { go({-12, 0.01f, 8}, 0); in[0].z = 0; w.pl[0].ground = true; float y = 0; for (int i = 0; i < 80; i++) { in[0].jump = i >= 2 && i < 2 + hold; w.step(in); y = std::max(y, w.pl[0].p.y); } return y; };
        float hop = top_of(3), leap = top_of(40);
        check(leap > 1.2f && hop < leap * 0.75f, "letting go of jump early makes a short hop");
        go({-29, 0.92f, 13.2f}, -PI / 2);
        float dashed = 0;
        for (int i = 0; i < 60; i++) { in[0].jump = i >= 20 && i < 40; in[0].slide = i == 30; in[0].yaw = i < 30 ? -PI / 2 : -PI / 2 + 0.5f; w.step(in); if (i > 30 && i < 38) dashed = std::max(dashed, speed()); }
        check(seen(E_DASH) && dashed > DASH_SPEED - 2, "shift in the air dashes");
        int dashes = 0;
        for (int i = 0; i < 30; i++) { in[0].jump = i == 2; in[0].slide = i % 6 == 0; w.step(in); }
        for (auto& e : w.events) dashes += e.type == E_DASH && e.a == 0;
        check(dashes == 1, "you can't dash again straight away");
        go({-29, 0.92f, 13.2f}, -PI / 2);
        for (int i = 0; i < 90; i++) { in[0].slide = in[0].slide || (i > 25 && speed() > 6); in[0].jump = i > 40 && i < 60; w.step(in); if (i == 44) dashed = speed(); } // slide pressed once you're actually moving
        check(dashed > SLIDE - 1.5f, "jumping out of a slide keeps its speed");
        go({-12, 0.01f, 8}, 0); w.pl[0].ground = true;
        for (int i = 0; i < 150; i++) { in[0].slide = i > 30; w.step(in); }
        int slides = 0; for (auto& e : w.events) slides += e.type == E_SLIDE && e.a == 0;
        check(slides == 1, "holding slide slides once: press it again for another");
        go({-12, 0.01f, 8}, 0);
        in[0].z = 0; w.pl[0].act = CHARGING; w.pl[0].act_t = 1; w.pl[0].charge = 1; w.pl[0].ground = true; in[0].pitch = -1.45f;
        float up = 0;
        for (int i = 0; i < 60; i++) { w.step(in); up = std::max(up, w.pl[0].p.y); }
        check(seen(E_LAUNCH) && up > 2.5f, "smashing the floor throws you into the air");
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
        w.pl[2].kills = w.pl[5].kills = 9; w.pl[2].taken = w.pl[5].taken = 200;
        Input in[PLAYERS];
        for (int i = 0; i < 3600 && !w.over; i++) { for (int k = 0; k < PLAYERS; k++) in[k] = w.think(k); w.step(in); }
        check(w.overtime && w.over && (w.winner == 2 || w.winner == 5), "a tie is settled between the tied players");
    }
    {
        World w; w.begin(9, 0.5f, MODE_1V1); w.countdown = 0;
        int in_ = 0; for (auto& p : w.pl) in_ += p.alive;
        Input in[PLAYERS];
        for (int i = 0; i < 60 * 60 && !w.over; i++) { for (int k = 0; k < PLAYERS; k++) in[k] = w.think(k); w.step(in); }
        int ever = 0; for (int i = 2; i < PLAYERS; i++) ever += w.pl[i].alive || w.pl[i].kills || w.pl[i].deaths;
        check(in_ == 2 && ever == 0 && w.pl[0].kills + w.pl[1].kills > 0, "1v1 only ever has two fighters in it");
    }
    {
        World w; w.begin(3, 0.5f, 1);
        w.countdown = 0; for (auto& p : w.pl) { p.started = true; p.age = 3; }
        w.harm(2, 0, 30, PUNCH); w.harm(1, 0, 30, PUNCH);
        Input idle[PLAYERS]; w.step(idle);
        check(w.pl[2].hp == 100 && w.pl[1].hp == 70, "teammates can't hurt each other");
        for (int map = 0; map < MAP_COUNT; map++) for (int mode = 0; mode < MODE_COUNT; mode++) {
            build_arena(map);
            World m; m.begin(11 + mode, 0.5f, mode);
            Input in[PLAYERS];
            while (!m.over && m.time < 420) { for (int k = 0; k < PLAYERS; k++) in[k] = m.think(k); m.step(in); m.events.clear(); }
            int n = 0; for (auto& p : m.pl) n += p.kills;
            fprintf(log, "      %s on %s: %.0f s, %d kills, %d by falling or the train, %d by the clock\n", MODES[mode].name, MAP_NAMES[map], m.time, n, m.kills_by[BY_TRAIN], m.kills_by[BY_CLOCK]);
            check(m.over && m.winner >= 0 && n > (MODES[mode].seats < PLAYERS ? 4 : 8), (std::string(MODES[mode].name) + " finishes on " + MAP_NAMES[map]).c_str());
        }
        build_arena(0);
        for (int lv = 0; lv < 3; lv++) {
            int k = 0, d = 0;
            for (int n = 0; n < 4; n++) {
                World m; m.begin(50 + n, SKILL[lv]); m.pl[0].person = true; m.brain[0].skill = 0.3f;
                Input in[PLAYERS];
                while (!m.over && m.time < 320) { for (int i = 0; i < PLAYERS; i++) in[i] = m.think(i); m.step(in); m.events.clear(); }
                k += m.pl[0].kills; d += m.pl[0].deaths;
            }
            fprintf(log, "      against %s bots: %d kills, %d deaths\n", lv == 0 ? "easy" : lv == 1 ? "normal" : "hard", k, d);
            if (!lv) check(k > d, "easy bots are easy");
        }
    }
    { // host + guest in one process, dropping 10% of packets
        auto guest = std::make_unique<net::Client>();
        auto host = std::make_unique<net::Host>();
        auto hw = std::make_unique<World>(), gw = std::make_unique<World>();
        hw->begin(21, 0.5f); hw->countdown = 0.5f;
        bool opened = host->open(true) && guest->open("127.0.0.1", 0, true);
        check(opened, "online sockets open");
        host->sock.lose = guest->sock.lose = 0.1f;
        strcpy_s(guest->look.name, "Guest"); guest->look.colour = 99;
        Input in[PLAYERS];
        float worst = 0; int heard = 0, hits = 0;
        double t = 0;
        auto turn_ = [&](bool still) {
            t += TICK;
            guest->knock(t);
            Input c;
            if (!still) { c.z = 1; c.yaw = sinf(float(t) * 0.7f) * 2; c.jump = fmodf(float(t), 1.1f) < 0.3f; c.slide = fmodf(float(t), 2.3f) < 0.4f; c.fire = fmodf(float(t), 0.5f) < 0.1f; }
            if (guest->slot >= 0) { guest->coast(*gw); guest->press(c, 2); guest->predict(*gw, c); }
            host->receive(*hw, 0, 0, t);
            for (int i = 0; i < PLAYERS; i++) if (!host->taken(i)) in[i] = hw->think(i);
            host->fill(in);
            hw->step(in);
            host->send(*hw, 0);
            hw->events.clear();
            guest->slip = {};
            guest->receive(*gw, t);
            if (guest->slot >= 0 && hw->pl[guest->slot].alive && gw->pl[guest->slot].alive && t > 2) worst = std::max(worst, len(guest->slip));
            for (auto& e : gw->events) { heard++; hits += e.type == E_HIT; }
            gw->events.clear();
        };
        for (int i = 0; i < 1500; i++) turn_(false);
        check(guest->slot > 0 && !strcmp(hw->pl[guest->slot].name, "Guest") && hw->pl[guest->slot].colour == 11, "a guest joins, and silly values are refused");
        fprintf(log, "      online: worst correction %.2f m, %d events heard, %d hits\n", worst, heard, hits);
        check(heard > 200 && hits > 5, "the guest hears what happens");
        for (int i = 0; i < 400; i++) turn_(true);
        int s = std::max(guest->slot, 0);
        fprintf(log, "      guest at the end: %.2f m apart, alive %d/%d, age %.2f, slot %d, peers %zu, ended %d, states %u/%u, stun %.2f, act %d/%d\n", len(hw->pl[s].p - gw->pl[s].p), hw->pl[s].alive, gw->pl[s].alive, hw->pl[s].age, s, host->peers.size(), guest->ended, guest->state, host->states, hw->pl[s].stun, hw->pl[s].act, gw->pl[s].act);
        check(len(hw->pl[s].p - gw->pl[s].p) < 0.5f || !hw->pl[s].alive || hw->pl[s].age < 1, "both agree where the guest is");
        check(hw->pl[s].kills == gw->pl[s].kills && hw->pl[0].kills == gw->pl[0].kills, "both agree on the score");
        gw->pl[s].hp = 9999; gw->pl[s].kills = 500; // cheat attempt
        for (int i = 0; i < 20; i++) turn_(true);
        check(hw->pl[s].hp <= 100 && hw->pl[s].kills < 100 && gw->pl[s].kills < 100, "a guest can't give itself kills");
        char junk[64]; memset(junk, 0xAB, sizeof junk);
        sendto(guest->sock.s, junk, sizeof junk, 0, (sockaddr*)&guest->host, sizeof guest->host);
        turn_(true);
        guest->sock.lose = 0; guest->close();
        for (int i = 0; i < 5; i++) { t += TICK; host->receive(*hw, 0, 0, t); }
        check(host->peers.empty(), "a guest who leaves is replaced by a bot");
        host->close();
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

    { // same match at 30 and 240 fps
        V3 ended[2]; int kills[2];
        for (int k = 0; k < 2; k++) { begin(); float step_ = k ? 1 / 240.f : 1 / 30.f; for (int i = 0; i < int(20 / step_ + 0.5f); i++) update(step_); ended[k] = g.w.pl[3].p; kills[k] = 0; for (auto& p : g.w.pl) kills[k] += p.kills; }
        check(len(ended[0] - ended[1]) < 0.5f && kills[0] == kills[1], "the game plays the same at any frame rate");
    }

    // --- pictures ---
    const float dt = 1 / 60.f;
    auto frame_ = [&](bool wait = false) {
        test_clock += dt;
        update(dt); set_camera(dt); draw_scene(); draw_ui(dt);
        memset(hit, 0, sizeof hit); mouse_hit = false;
        if (wait) glFinish();
    };
    {
        to_menu();
        auto far_ = std::make_unique<net::Host>();
        auto fw = std::make_unique<World>();
        fw->begin(31, 0.5f); fw->countdown = 1;
        bool up = far_->open(true);
        Input in[PLAYERS];
        auto both = [&](int n) { for (int i = 0; i < n; i++) { far_->receive(*fw, 0, 1, test_clock); for (int k = 0; k < PLAYERS; k++) if (!far_->taken(k)) in[k] = fw->think(k); far_->fill(in); fw->step(in); far_->send(*fw, 1); fw->events.clear(); frame_(); } };
        join_match("127.0.0.1");
        both(240);
        int s = ME;
        check(up && online == GUEST && g.state == PLAY && s > 0 && map_now == 1, "joining takes you into the host's match, on their map");
        check(len(fw->pl[s].p - g.w.pl[s].p) < 0.5f || !fw->pl[s].alive, "and puts you where the host says you are");
        snap("15-guest");
        far_->close();
        for (int i = 0; i < 20; i++) frame_();
        check(online == OFFLINE && g.state == MENU && ME == 0, "when the host leaves, you are back at the menu");
        // and the other way round
        save.map = 0;
        host_match();
        auto friend_ = std::make_unique<net::Client>();
        auto gw = std::make_unique<World>();
        bool went = friend_->open("127.0.0.1", test_clock, true);
        strcpy_s(friend_->look.name, "Friend");
        for (int i = 0; i < 200; i++) { friend_->knock(test_clock); Input c; c.z = 1; if (friend_->slot >= 0) { friend_->coast(*gw); friend_->press(c, 1); friend_->predict(*gw, c); } frame_(); friend_->receive(*gw, test_clock); gw->events.clear(); }
        int f = std::max(0, friend_->slot);
        check(went && online == HOSTING && g.state == PLAY && f > 0 && !strcmp(g.w.pl[f].name, "Friend"), "friends can join the match you host");
        friend_->close();
        to_menu();
        check(online == OFFLINE, "leaving closes it");
    }
    {
        net::Lobby lobby; const bool up = lobby.sock.open(net::LOBBY_PORT, true);
        net::Host h; h.open(true); strcpy_s(h.name, "Kilo"); strcpy_s(h.room, "Kilo's den"); h.key = net::room_key("hunter2", h.room); h.findable = true; h.list("127.0.0.1", -1);
        World hw = quiet(3);
        auto pump = [&](int n, auto&& f) { for (int i = 0; i < n; i++) { const double t = now(); lobby.step(t); h.receive(hw, 0, 0, t); f(t); Sleep(2); } };
        pump(20, [](double) {});
        net::Client c; c.ask_rooms("127.0.0.1", "kilo", now());
        std::vector<std::pair<net::Here, sockaddr_in>> rooms;
        pump(60, [&](double) { c.rooms_heard(rooms); });
        const bool listed = rooms.size() == 1 && rooms[0].first.locked && !strcmp(rooms[0].first.room, "Kilo's den");
        auto attempt = [&](const char* pw) {
            net::Client g_; g_.ask_rooms("127.0.0.1", "kilo", now()); std::vector<std::pair<net::Here, sockaddr_in>> r;
            pump(40, [&](double) { g_.rooms_heard(r); });
            if (r.empty()) return -2;
            g_.key = net::room_key(pw, r[0].first.room); g_.pick_room(r[0].second, now());
            World gw = quiet(4); bool there = false;
            pump(150, [&](double t) { if (!there) there = g_.seeking && g_.found(t); else { g_.knock(t); g_.receive(gw, t); } });
            const int got = g_.wrong ? -1 : g_.slot; g_.close(); return got;
        };
        const int bad = attempt("letmein"), good = attempt("hunter2");
        check(up && listed && bad == -1 && good >= 0, "a friend's locked room is found by name, and only the right password gets in");
        h.close(); lobby.sock.close();
    }
    {
        // a STUN answer as google sends it: XOR-MAPPED-ADDRESS for 203.0.113.7:51234
        uint8_t id[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12}, other_id[12] = {};
        uint8_t r[32] = {1, 1, 0, 12, 0x21, 0x12, 0xA4, 0x42};
        memcpy(r + 8, id, 12);
        const uint8_t attr[12] = {0, 0x20, 0, 8, 0, 1, uint8_t((51234 ^ 0x2112) >> 8), uint8_t((51234 ^ 0x2112) & 255), 203 ^ 0x21, 0 ^ 0x12, 113 ^ 0xA4, 7 ^ 0x42};
        memcpy(r + 20, attr, 12);
        sockaddr_in a{}, b{};
        const bool read_ = web::stun_read(r, 32, id, a) && web::text(a) == "203.0.113.7 51234", stranger = web::stun_read(r, 32, other_id, b);
        web::Url u, v, ip_;
        net::Here h; strcpy_s(h.name, "Kilo"); h.people = 3; net::Here back;
        check(read_ && !stranger && web::parse("https://rewinders-lobby.someone.workers.dev", u) && u.secure && u.port == 443 && !u.local
              && web::parse("http://127.0.0.1:8787", v) && !v.secure && v.port == 8787 && v.local && !web::parse("203.0.113.7", ip_)
              && web::unhex(web::hex(&h, sizeof h), &back, sizeof back) && !memcmp(&h, &back, sizeof h) && web::escape("Kilo's den") == "Kilo%27s%20den"
              && updates::server_from("https://rewinders-lobby.someone.workers.dev/\n") == "https://rewinders-lobby.someone.workers.dev" && updates::server_from("https://x.dev/<script>").empty() && updates::server_from("203.0.113.7") == "203.0.113.7",
              "the cloudflare matchmaker's address, STUN answers and match info all read right");
    }
    if (char web_[128] = ""; GetEnvironmentVariableA("REWINDERS_WEB_TEST", web_, sizeof web_)) { // a worker running locally: npx wrangler dev in server/cloudflare
        auto until = [](double secs, auto&& f) { for (int i = 0; i < secs * 200; i++, Sleep(5)) { test_clock += 0.005; if (f(now())) return true; } return false; }; // the test clock only moves when we move it
        net::Host h; World w = quiet(1);
        web::Url where_; web::parse(web_, where_); const bool loop = where_.local; // a live worker needs real sockets, loopback ones cannot reach STUN
        const bool up_ = h.open(loop); h.list(web_, EPIC);
        until(3, [&](double t) { h.receive(w, 0, 0, t); return false; }); // let it get listed
        net::Client same_, other; same_.seek(web_, EPIC, now()); other.seek(web_, MYTHIC, now());
        bool no = false;
        const bool yes = until(6, [&](double t) { h.receive(w, 0, 0, t); no |= other.seeking && other.found(t); return same_.seeking && same_.found(t); });
        fprintf(log, "      web: host link %d, host outside %s, guest outside %s, found %d, up %d, stun ready %d, sock %d\n", h.link && h.link->up ? 1 : 0, web::text(h.sock.outside).c_str(), web::text(same_.sock.outside).c_str(), yes ? 1 : 0, up_ ? 1 : 0, web::stun_ready ? 1 : 0, h.sock.s != INVALID_SOCKET ? 1 : 0);
        check(up_ && yes && !no && (!loop || ntohs(same_.host.sin_port) == net::PORT), "the cloudflare matchmaker only sends you to your own league");
        h.close(); same_.close(); other.close();

        net::Host k; k.open(loop); strcpy_s(k.name, "Kilo"); strcpy_s(k.room, "Kilo's den"); k.key = net::room_key("hunter2", k.room); k.findable = true; k.list(web_, -1);
        World kw = quiet(3);
        until(3, [&](double t) { k.receive(kw, 0, 0, t); return false; });
        auto attempt = [&](const char* pw) {
            net::Client g_; g_.ask_rooms(web_, "kilo", now()); std::vector<std::pair<net::Here, sockaddr_in>> r;
            until(4, [&](double t) { k.receive(kw, 0, 0, t); return g_.rooms_heard(r); });
            if (r.size() != 1 || !r[0].first.locked || strcmp(r[0].first.room, "Kilo's den")) return -2;
            g_.key = net::room_key(pw, r[0].first.room); g_.pick_room(r[0].second, now());
            World gw = quiet(4); bool there = false;
            until(6, [&](double t) { k.receive(kw, 0, 0, t); if (!there) there = g_.seeking && g_.found(t); else { g_.knock(t); g_.receive(gw, t); } return g_.wrong || g_.slot >= 0; });
            const int got = g_.wrong ? -1 : g_.slot >= 0 ? g_.slot : -3; g_.close(); return got;
        };
        const int bad = attempt("letmein"), good = attempt("hunter2");
        fprintf(log, "      web rooms: bad %d, good %d (-2 = room not listed, -1 = wrong password, -3 = never reached the host, 0+ = joined)\n", bad, good);
        check(bad == -1 && good >= 0, "on the cloudflare matchmaker too, a friend's room is found by name and the password works");
        k.close();
    }
    to_menu();
    for (int i = 0; i < 240; i++) frame_();
    snap("01-menu");
    save.kills = 130; save.xp = 900; save.with[0] = 90;
    save.coins = 1240; save.styles = 0x1595; save.form = 8;
    account.clear(); for (int i = 0; i < 40; i++) frame_(); snap("00-signin"); login_mode = 2; for (int i = 0; i < 20; i++) frame_(); snap("00-forgot"); login_mode = 0; account = "tester";
    { const std::string a = accounts::derive("hunter2", "00ff00ff"), b = accounts::derive("hunter2", "00ff00ff"), c = accounts::derive("hunter3", "00ff00ff");
      check(a.size() == 64 && a == b && a != c && a.find("hunter2") == std::string::npos, "passwords are kept only as a salted hash"); }
    {
#ifdef _WIN32
        HANDLE other = CreateMutexA(nullptr, FALSE, "Local\\Rewinders-account-selftest");
        const bool refused = !accounts::claim("SelfTest"); CloseHandle(other); const bool free_ = accounts::claim("selftest"); accounts::release();
#else
        std::error_code ec; std::filesystem::create_directories(accounts::root() + "/locks", ec);
        const int lfd = ::open(accounts::lock_path("SelfTest").c_str(), O_CREAT | O_RDWR, 0600);
        const bool locked = lfd >= 0 && flock(lfd, LOCK_EX | LOCK_NB) == 0;
        const bool refused = locked && !accounts::claim("SelfTest");
        if (lfd >= 0) { flock(lfd, LOCK_UN); ::close(lfd); }
        const bool free_ = accounts::claim("selftest"); accounts::release();
#endif
        check(refused && free_, "an account can't be signed in twice on one PC");
    }
    { // renaming: done in a throwaway data folder inside the test folder, never the real accounts
#ifdef _WIN32
        char* was = nullptr; size_t n = 0; _dupenv_s(&was, &n, "APPDATA"); const std::string keep_ = was ? was : ""; free(was);
        _putenv_s("APPDATA", test_dir.c_str());
#else
        const char* was = getenv("XDG_DATA_HOME"); const std::string keep_ = was ? was : ""; const bool had_ = was != nullptr;
        setenv("XDG_DATA_HOME", test_dir.c_str(), 1);
#endif
        std::remove((accounts::root() + "/accounts.txt").c_str());
        const bool made = accounts::create("OldName", "secret1", "secret1").empty();
        FILE* f; if (!fopen_s(&f, (accounts::folder("OldName") + "/save.txt").c_str(), "w")) { fputs("coins 5\n", f); fclose(f); }
        const bool renamed = accounts::rename("OldName", "NewName").empty();
        const bool taken = !accounts::create("Other1", "secret1", "secret1").empty() || !accounts::rename("Other1", "newname").empty();
        const bool moved = accounts::exists(accounts::root() + "/accounts/NewName/save.txt");
        const bool logs_in = accounts::login("NewName", "secret1", 0).empty() && !accounts::login("OldName", "secret1", 0).empty();
#ifdef _WIN32
        _putenv_s("APPDATA", keep_.c_str());
#else
        if (had_) setenv("XDG_DATA_HOME", keep_.c_str(), 1); else unsetenv("XDG_DATA_HOME");
#endif
        check(made && renamed && taken && moved && logs_in, "changing your name changes your login name and keeps your save");
    }
    check(updates::newer("v1.10", "1.6") && !updates::newer("v1.6", "1.6") && updates::newer("1.6.1", "1.6") && !updates::newer("v1.5.9", "1.6")
          && updates::tag_from("{\"url\": \"x\", \"tag_name\": \"v1.7\", \"name\": \"y\"}") == "v1.7" && updates::tag_from("{\"message\": \"Not Found\"}").empty()
          && updates::ip_from("203.0.113.7\n") == "203.0.113.7" && updates::ip_from("<html>404</html>").empty() && updates::ip_from("999.1.1.1").empty(), "the update check reads versions and the server address right");
    for (int t = 0; t < 6; t++) { g.tab = t; for (int i = 0; i < 60; i++) frame_(); snap("02-tab" + std::to_string(t)); }
    settings_tab = 1; g.tab = 5; for (int i = 0; i < 60; i++) frame_(); snap("02-video"); settings_tab = 0;
    settings_tab = 3; for (int i = 0; i < 60; i++) frame_(); snap("02-controls"); settings_tab = 0;
    { const Save keep = save; set_key(A_JUMP, 0, 'Q'); keys['Q'] = true; const bool jumps = held_(A_JUMP) && !held_(A_REWIND); keys['Q'] = false;
      check(jumps && save.bind[A_REWIND][0] == VK_SPACE && key_name(VK_SPACE) == "Space" && key_name('Q') == "Q", "changing a key swaps it with whatever used it before");
      save = keep; }
    { const Save keep = save; graphics_preset(0); save.shadows = 0; save.glow = 0; save.sunrays = 0; save.scale = 0.5f;
      check(preset_now() == -1, "graphics settings off the presets read as custom");
      save.full = 1; save.win = 1; // 720p in fullscreen, at half scale
      g.tab = 0; for (int i = 0; i < 30; i++) frame_(); snap("02-lowest");
      check(rw == 640 && rh == 360, "fullscreen resolution and render scale change what the 3D is drawn at");
      save = keep; for (int i = 0; i < 5; i++) frame_(); }
    save.skins |= 1 << 20 | 1 << 23 | 1 << 15; save.skin = 20; save.auras |= 1 << 9;
    g.tab = 3; for (int k = 0; k < 7; k++) { shop.shelf = k; for (int i = 0; i < 40; i++) frame_(); snap("02-shop" + std::to_string(k)); }
    shop.shelf = 0; g.tab = 6; for (int i = 0; i < 40; i++) frame_(); snap("02-profile");
    profile_tab = 1; for (int i = 0; i < 40; i++) frame_(); snap("02-profile1"); profile_tab = 2; friends::list = {"Kilo", "Vex"}; friends::recent = {"Nyx", "Kilo"}; for (int i = 0; i < 40; i++) frame_(); snap("02-profile2"); profile_tab = 0;
    g.tab = 4; for (int i = 0; i < 40; i++) frame_(); snap("02-loadout");
    for (int k = SETUP_FIND; k <= SETUP_FRIENDS; k++) { g.tab = 0; setup = k; setup_t = 0; for (int i = 0; i < 60; i++) frame_(); snap("02-setup" + std::to_string(k)); }
    setup = SETUP_NONE;
    g.tab = 2; roll(); for (int i = 0; i < 100; i++) frame_(); snap("17-roll-a"); for (int i = 0; i < 280; i++) frame_(); snap("17-roll-b");
    check(reel.t > REEL_TIME && save.rolls == 2 && save.form == reel.won && save.styles == 1 << reel.won, "a roll replaces your one style");
    reel.t = -1; save.styles = 0x1595; save.form = 8; save.coins = 1240; g.tab = 0;
    finder.close();
    begin();
    for (int i = 0; i < 100; i++) frame_();
    snap("03-countdown");
    int pics = 0, rewinds = 0, deaths = 0, lows = 0, was_act = IDLE, hits = 0;
    for (int i = 0; i < 60 * 100 && g.state == PLAY; i++) {
        save.glove = (i / 900) % 4;
        frame_();
        const Player& p = g.w.pl[ME];
        if (i % 400 == 390 && pics < 14) snap("04-play-" + std::to_string(10 + pics++));
        if (p.alive && p.act != was_act && hits < 12 && p.act >= JABBING) { was_act = p.act; hits++; for (int k = 0; k < 5; k++) frame_(); snap("08-hit-" + std::to_string(10 + hits)); }
        if (p.act == IDLE) was_act = IDLE;
        if (p.rewinding > 0.15f && p.rewinding < 0.18f && rewinds < 2) snap("05-rewind-" + std::to_string(rewinds++));
        if (!p.alive && p.dead_t > 1 && p.dead_t < 1.02f && deaths < 2) { if (g.watch < 0) for (int j = 1; j < PLAYERS; j++) if (g.w.pl[j].alive) { g.watch = j; g.watch_snap = true; break; } frame_(); snap("06-stopped-" + std::to_string(deaths++)); }
        if (p.alive && p.clock < 5 && p.clock > 4.98f && lows < 2) snap("07-low-" + std::to_string(lows++));
    }
#ifdef _WIN32
    LARGE_INTEGER a, b, fq;
    QueryPerformanceFrequency(&fq);
    QueryPerformanceCounter(&a);
    for (int i = 0; i < 200; i++) frame_(true);
    QueryPerformanceCounter(&b);
    fprintf(log, "      average frame %.2f ms at %dx%d\n", double(b.QuadPart - a.QuadPart) / fq.QuadPart * 1000 / 200, W, H);
#else
    const auto ta = std::chrono::steady_clock::now();
    for (int i = 0; i < 200; i++) frame_(true);
    const auto tb = std::chrono::steady_clock::now();
    fprintf(log, "      average frame %.2f ms at %dx%d\n", std::chrono::duration<double, std::milli>(tb - ta).count() / 200, W, H);
#endif
    for (int i = 0; i < 300 && !g.w.pl[ME].alive; i++) frame_();
    for (int i = 0; i < 100 && g.w.pl[ME].past.size() < 60; i++) frame_();
    { Player& p = g.w.pl[ME]; p.clock = 14; p.rewinding = 0; V3 q = p.past[0].p; g.w.say(E_REWIND, ME, -1, p.p, q); react(g.w.events.back()); g.w.events.clear(); for (int i = 0; i < 14; i++) frame_(); snap("05-rewind"); }
    g.state = PAUSE;
    for (int i = 0; i < 60; i++) frame_();
    snap("09-pause");
    g.state = PLAY;
    // beauty shots, from fixed spots around the station
    {
        std::vector<float> turns_;
        Rig old[PLAYERS]; bool had[PLAYERS] = {};
        float worst_seen = 0; int worst_bone = 0, worst_act = 0; std::string worst_clip;
        for (int i = 0; i < 1200 && g.state == PLAY; i++) {
            frame_();
            for (int k = 0; k < PLAYERS; k++) {
                const Player& p = g.w.pl[k];
                if (!p.alive || p.age < 0.5f) { had[k] = false; continue; }
                for (int b = 0; b < BONES && had[k]; b++) {
                    Quat d = figures[k].rig.q[b] * conj(old[k].q[b]); const float a = 2 * acosf(clampf(fabsf(d.w), 0, 1)) * 180 / PI; turns_.push_back(a);
                    if (a > worst_seen) { worst_seen = a; worst_bone = b; worst_act = p.act; worst_clip.clear(); for (auto& [n, c] : art.clips) if (&c == figures[k].base) worst_clip = n; }
                }
                old[k] = figures[k].rig; had[k] = true;
            }
        }
        std::sort(turns_.begin(), turns_.end());
        float usual = turns_.empty() ? 0 : turns_[turns_.size() / 2], fast = turns_.empty() ? 0 : turns_[size_t(turns_.size() * 0.999)], worst = turns_.empty() ? 0 : turns_.back();
        fprintf(log, "      joints turn %.1f degrees a frame, 999 in 1000 under %.0f, worst %.0f (bone %d, %s, act %d)\n", usual, fast, worst, worst_bone, worst_clip.c_str(), worst_act);
        check(turns_.size() > 10000 && fast < 45 && worst < 160, "animations never snap");
    }
    // trails: wait for someone to get going, then look at them from the side
    {
        State was = g.state;
        int shots = 0;
        for (int i = 0; i < 3000 && shots < 4; i++) {
            frame_();
            int who = -1;
            for (int k = 1; k < PLAYERS; k++) if (g.w.pl[k].alive && trails[k].n == TRAIL && trails[k].heat[0] > 0.6f && trails[k].heat[8] > 0.4f && !(i % 7)) who = k;
            if (who < 0 || g.state != PLAY) continue;
            const Player& p = g.w.pl[who];
            V3 side = norm({p.v.z, 0.0f, -p.v.x}), c = p.p + side * 4.5f + V3{0, 1.8f, 0} - p.v * 0.12f;
            if (wall_ray(p.p + V3{0, 1.2f, 0}, side, 5) < 5) continue;
            g.state = MENU; set_camera(0);
            V3 look = p.p + V3{0, 0.9f, 0} - p.v * 0.15f - c;
            M4 m = euler(atan2f(look.y, hypotf(look.x, look.z)), atan2f(-look.x, -look.z), 0);
            g.cam = c; g.cam_b = m; g.tany = tanf(0.45f); g.tanx = g.tany * W / H;
            V3 r = col(m, 0), u = col(m, 1), z = col(m, 2);
            const float ne = 0.05f, f = 300;
            view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * M4{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
            draw_scene(); snap("13-trail-" + std::to_string(shots++));
            g.state = was;
            for (int k = 0; k < 60; k++) frame_();
        }
    }
    // each kind of move, seen from the side and through your eyes
    {
        g.w.countdown = 0;
        struct { const char* name; std::function<void(Player&)> set; } moves[] = {
            {"run", [](Player& p) { p.v = {0, 0, -11}; p.ground = true; p.stride = 0.6f; }}, {"slide", [](Player& p) { p.v = {0, 0, -12}; p.slide = 0.5f; p.low = true; p.ground = true; }},
            {"wallrun", [](Player& p) { p.v = {0, 0, -11}; p.ground = false; p.k.wall = {1, 0, 0}; p.stride = 0.5f; }}, {"vault", [](Player& p) { p.v = {0, 0, -9}; p.ground = false; p.k.move = VAULT; p.k.t = 0.12f; p.k.secs = 0.24f; }},
            {"climb", [](Player& p) { p.v = {0, 5, 0}; p.ground = false; p.k.climbing = true; }}, {"roll", [](Player& p) { p.v = {0, 0, -11}; p.ground = true; p.k.roll_t = 0.2f; p.low = true; }},
            {"dash", [](Player& p) { p.v = {0, 0, -19}; p.ground = false; p.k.dash_t = 0.1f; }}, {"zip", [](Player& p) { p.v = {0, 0, -15}; p.ground = false; p.k.move = ZIPPING; }}, {"air", [](Player& p) { p.v = {0, -4, -9}; p.ground = false; }},
            {"jab", [](Player& p) { p.ground = true; p.act = JABBING; p.act_t = GLOVES[p.glove].gap * 0.35f; }}, {"hook", [](Player& p) { p.ground = true; p.act = HOOKING; p.act_t = GLOVES[p.glove].gap * 0.5f; }},
            {"charge", [](Player& p) { p.ground = true; p.act = CHARGING; }}, {"smash", [](Player& p) { p.ground = true; p.act = SMASHING; p.act_t = 0.17f; }},
            {"kick", [](Player& p) { p.ground = true; p.act = KICKING; p.act_t = 0.15f; }}, {"block", [](Player& p) { p.ground = true; p.guard = 0.5f; }}, {"stun", [](Player& p) { p.ground = true; p.stun = 0.5f; }},
            {"skins", [](Player& p) { p.ground = true; p.act = JABBING; p.act_t = GLOVES[p.glove].gap * 0.35f; }}};
        g.sepia = 0; g.hurt = 0;
        State was = g.state;
        int at = 0;
        for (auto& m : moves) {
            for (int k = 0; k < PLAYERS; k++) { Player& q = g.w.pl[k]; q.alive = true; q.rewinding = -1; q.act = IDLE; q.stun = 0; q.guard = -1; q.act_t = 0; q.combo = 1; q.charge = 1; q.hurt_t = q.since = 9; q.glove = k % 4; q.pitch = 0; q.low = false; q.slide = 0; q.k = {}; q.yaw = 0; static const int SK[PLAYERS] = {0, 4, 8, 11, 15, 19, 20, 22}; q.skin = m.name == std::string("skins") ? SK[k] : 0; q.p = g.was[k] = V3{-2.f + k * 1.25f, m.name == std::string("run") || m.name == std::string("slide") || m.name == std::string("roll") || at > 8 ? 0.9f : 1.4f, 12}; m.set(q); q.stride += k * 0.35f; }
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
        State was = g.state; g.state = MENU;
        M4 m = euler(v.pitch, v.yaw, 0); g.cam_b = m; g.tany = tanf(0.6f); g.tanx = g.tany * W / H;
        V3 r = col(m, 0), u = col(m, 1), z = col(m, 2), c = v.p;
        M4 view{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
        const float ne = 0.05f, f = 300;
        view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * view;
        if (n == 4) for (int k = 0; k < PLAYERS; k++) { Player& q = g.w.pl[k]; q.alive = true; q.v = {}; q.low = false; q.ground = true; q.hurt_t = 9; q.pitch = 0; q.style = k % 6; q.act = IDLE; q.guard = -1; q.stun = 0; q.since = 0.2f; q.glove = k % 4; q.rewinding = -1; q.p = g.was[k] = c + V3{(k - 3.5f) * 0.85f, -1.8f, -3.6f}; q.yaw = k % 2 ? PI + 0.5f : 0.6f; }
        draw_scene();
        g.state = was;
        snap("11-view-" + std::to_string(n++));
    }
    for (int map = 1; map < MAP_COUNT; map++) {
        save.map = map; to_menu();
        for (int i = 0; i < 400; i++) frame_();
        snap("14-map" + std::to_string(map) + "-menu");
        const struct { V3 p; float yaw, pitch; } spots[] = {{{-28, 8, -2}, -1.4f, -0.2f}, {{2, 8, 6.5f}, PI, -0.25f}, {{27, 6, 18}, 0.8f, -0.05f}, {{-12, 4, 18}, -0.6f, 0.05f}};
        int k = 0;
        for (auto& v : spots) {
            for (int i = 0; i < 30; i++) frame_();
            M4 m = euler(v.pitch, v.yaw, 0); g.cam = v.p; g.cam_b = m; g.tany = tanf(0.6f); g.tanx = g.tany * W / H;
            V3 r = col(m, 0), u = col(m, 1), z = col(m, 2), c = v.p;
            const float ne = 0.05f, f = 300;
            view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * M4{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
            draw_scene(); snap("14-map" + std::to_string(map) + "-" + std::to_string(k++));
        }
        begin(); g.w.countdown = 0;
        for (int i = 0; i < 500 && g.state == PLAY; i++) { frame_(); if (i % 160 == 150) snap("14-map" + std::to_string(map) + "-play" + std::to_string(i / 160)); }
        save.map = 0; load_map(0); begin(); g.w.countdown = 0;
        for (int i = 0; i < 60; i++) frame_();
    }
    if (g.state == PLAY) {
        g.state = MENU; set_camera(0); g.state = PLAY;
        for (int k = 0; k < PLAYERS; k++) { Player& q = g.w.pl[k]; q = Player{}; q.alive = q.ground = true; q.style = k % 6; q.colour = k; q.hurt_t = 9; q.glove = k % 4; q.yaw = PI + (k - 2.5f) * 0.12f; q.p = g.was[k] = k < 6 ? V3{(k - 2.5f) * 0.95f, 2.4f, 4} : V3{20, 0, -9}; }
        for (int i = 0; i < 30; i++) animate(dt);
        g.cam = {0, 3.7f, 8.4f}; g.cam_b = euler(-0.04f, 0, 0); g.tany = tanf(0.26f); g.tanx = g.tany * W / H;
        V3 c = g.cam, r = col(g.cam_b, 0), u = col(g.cam_b, 1), z = col(g.cam_b, 2); const float ne = 0.05f, f = 300;
        view_proj = M4{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + ne) / (ne - f), -1, 0, 0, 2 * f * ne / (ne - f), 0}} * M4{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
        g.state = MENU; g.sepia = 0; draw_scene(); snap("16-closeup"); g.state = PLAY;
    }
    if (g.state == PLAY) { g.w.over = true; g.w.winner = ME; g.w.say(E_OVER, ME); react(g.w.events.back()); g.w.events.clear(); }
    for (int i = 0; i < 150; i++) frame_();
    check(g.state == OVER && g.over_page == 0, "the match ends on the podium");
    snap("10-over");
    mouse_hit = true; frame_(); for (int i = 0; i < 60; i++) frame_();
    check(g.state == OVER && g.over_page == 1, "a click goes from the podium to the full results");
    snap("10-results");
    check(glGetError() == 0, "no graphics errors");
    audio::make_all();
    bool sound_ok = true;
    auto sane = [](const audio::Sound& s) { float m = 0; for (float v : s.l) m = std::max(m, fabsf(v)); return m > 0.05f && m < 1; };
    int recorded = 0;
    for (int k = 0; k < audio::COUNT; k++) {
        if (k < audio::LOOPS && *audio::RECORDED[k]) { recorded += audio::streams[k].v != nullptr; if (!audio::streams[k].v) sound_ok = false; continue; }
        if (!audio::takes[k].empty()) { recorded++; for (auto& s : audio::takes[k]) sound_ok &= sane(s); continue; }
        sound_ok &= sane(audio::bank[k]);
    }
    fprintf(log, "      %d sounds are recordings or music\n", recorded);
    check(sound_ok, "every sound has a sane level");
    {
        bool ok_ = rude("Fuuuck") && rude("xX_sh1t_Xx") && rude("kys") && rude("N1GGA") && !rude("Classic") && !rude("Sussex") && !rude("Grapes") && !rude("Assassin");
        const std::string c = clean_name("<script>alert(1)</script>", "Player");
        for (char ch : c) ok_ &= name_char(ch);
        ok_ &= clean_name("ab", "Player") == "Player" && clean_name("Kilo", "Player") == "Kilo";
        check(ok_, "rude names are refused, and names keep only letters, digits, _ and -");
    }
    {
#ifdef _WIN32
        wchar_t me[MAX_PATH]; GetModuleFileNameW(nullptr, me, MAX_PATH); std::wstring dir = me; dir = dir.substr(0, dir.rfind(L'\\')) + L"\\art\\sounds\\music";
        if (GetFileAttributesW(dir.c_str()) != INVALID_FILE_ATTRIBUTES) {
            const int n = audio::load_mine(dir);
            static float buf[4096 * 2]; float loud = 0;
            for (int k = 0; k < 6; k++) { audio::own_fill(buf, 4096); for (float v : buf) loud = std::max(loud, fabsf(v)); }
            const bool first = loud > 0.02f; loud = 0;
            audio::own_open(1); for (int k = 0; k < 6; k++) { audio::own_fill(buf, 4096); for (float v : buf) loud = std::max(loud, fabsf(v)); }
            check(n >= 2 && first && loud > 0.02f, "your own .mp3 and .ogg songs play");
            audio::load_mine(L"Z:\\nowhere");
        }
#else
        char exe[4096] = ""; const ssize_t en = readlink("/proc/self/exe", exe, sizeof exe - 1);
        std::string dir;
        if (en > 0) { exe[en] = 0; dir = (std::filesystem::path(exe).parent_path() / "art" / "sounds" / "music").string(); }
        std::error_code ec;
        if (!dir.empty() && std::filesystem::is_directory(dir, ec)) {
            const int n = audio::load_mine(dir);
            static float buf[4096 * 2]; float loud = 0;
            for (int k = 0; k < 6; k++) { audio::own_fill(buf, 4096); for (float v : buf) loud = std::max(loud, fabsf(v)); }
            const bool first = loud > 0.02f; loud = 0;
            audio::own_open(1); for (int k = 0; k < 6; k++) { audio::own_fill(buf, 4096); for (float v : buf) loud = std::max(loud, fabsf(v)); }
            check(n >= 2 && first && loud > 0.02f, "your own .mp3 and .ogg songs play");
            audio::load_mine("/nowhere");
        }
#endif
    }
    fclose(log);
    return ok ? 0 : 1;
}
