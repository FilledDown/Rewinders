// the actual game, no graphics or sound: movement, fighting, clocks, rewind, bots
// World::step takes one Input per player and nothing else, so a game server could run this file alone.
#pragma once
#include "rules.h"

// --- fighting: what can stop you ---------------------------------------------
enum { PUNCH, HOOK, SMASH, KICK, TACKLE, STOMP, SLAM, RUSH, DIVE, RISER, RICOCHET, PHASE, ECHO, POWER, BY_TRAIN, BY_CLOCK, HOWS };
// back: damage times this when you hit the key on their back. steal: seconds you take off their clock doing it.
struct Glove { const char *name, *feel; float jab, hook, smash, gap, reach, knock, back, steal, arc; int chain; float cool; }; // chain: clean hits in a combo; cool: seconds to fill the attack bar
inline const Glove GLOVES[4] = {
    {"springers", "gloves on springs. long reach, good at everything.", 14, 25, 42, 0.30f, 3.0f, 1, 1.4f, 2.5f, 0.70f, 3, 0.62f},
    {"clappers", "cymbals. fast, and they hit everyone in front of you.", 11, 19, 32, 0.24f, 2.6f, 0.8f, 1.4f, 2.5f, 0.25f, 3, 0.5f},
    {"hammers", "slow and huge. send people flying into walls.", 23, 39, 60, 0.45f, 2.8f, 1.7f, 1.3f, 2.5f, 0.65f, 2, 0.95f},
    {"pinchers", "quick claws. made for stealing time from behind.", 12, 21, 36, 0.25f, 2.6f, 0.5f, 1.8f, 5.0f, 0.70f, 4, 0.45f},
};
constexpr float PARRY = 0.2f, CHARGE = 0.6f, KICK_WAIT = 1.4f;

#include "maps.h"

// --- players ---------------------------------------------------------------
struct Input { float x = 0, z = 0, yaw = 0, pitch = 0; bool fire = false, jump = false, slide = false, rewind = false, kick = false, block = false, power = false; };
// The last five depend on how you are moving when you attack: sprinting, falling, sliding, on a wall, or out of a dash.
enum { IDLE, JABBING, HOOKING, CHARGING, SMASHING, KICKING, RUSHING, DIVING, RISING, REBOUNDING, PHASING };
struct Past { V3 p; float hp; };
struct Frame_ { V3 p, v; float yaw, pitch, act_t; int act, combo, glove; bool low, ground, hit; }; // one tick of what someone did
struct Echo { int who; size_t at; std::vector<Frame_> tape; };
enum { ON_FEET, VAULT, MANTLE, ZIPPING };
struct Parkour {
    int move = ON_FEET, kicks = 0, zip = 0;
    float t = 0, secs = 1, flow = 0, air = 0, climb = 0.6f, prime = 9;   // prime: how long ago slide was pressed
    float wall_t = 0, wall_gap = 9, lock = 0;                            // time on this wall, since leaving it, until the next
    float roll_t = 9, hard_t = 9, land_t = 9, kick_t = 9, dash_t = 9, dash_cd = 0, slide_t = 0, entry = 0; // entry: your speed when you dashed
    V3 from, to, vel, wall, last_wall, touch, dash; // wall: which way the wall you are running on faces
    bool climbing = false, rising = false;   // rising: still holding the jump that got you here
};
struct Body { // everything about a player that can be sent over a network as it is
    V3 p, v;
    float yaw = 0, pitch = 0, hp = 100, clock = LIFE, age = 0, dead_t = 0;
    bool alive = false, ground = false, started = false, low = false, out = false;
    float slide = 0, slide_cd = 0, coyote = 0, jump_buf = 0, stride = 0;
    int glove = 0, act = IDLE, combo = 0, knock_by = -1;
    bool struck = false, queued = false; // struck: this swing has already done its damage
    float ready = 1, power = 1, build = 0; // ready: the attack bar, 0 to 1; power: how hard this swing hits; build: how far into a sprint you are
    float act_t = 0, since = 9, charge = 0, guard = -1, guard_cd = 0, stun = 0, kick_cd = 0, knock_t = 9, hit_t = 9, tackle_cd = 0;
    float rewind_cd = 0, rewinding = -1, since_rewind = 9;
    Parkour k;
    Input was;
    int kills = 0, deaths = 0, streak = 0, best_streak = 0, rewind_kills = 0, timeouts = 0, life_rewind_kills = 0;
    float left_sum = 0, dealt[PLAYERS] = {}, hurt_t = 9, key = 0;
    float taken = 0; // seconds you've taken off other people's clocks: the score, in modes with a clock
    int hurt_by = -1, style = 0, colour = 0, trail = 0, finisher = 0, lives = 0, aura = 0, skin = 0; // aura: drip you can see across the map; skin: what your gloves look like
    int form = 0; // which style: see STYLES_
    float power_cd = 0, power_t = 0, slow = 0, special_cd = 0;
    bool slam = false; // diving hammers first
    bool person = false; // someone real, not a bot
    char name[16] = "";
    // How long the current swing lasts, and when in it the hit lands
    float swing() const { float g = GLOVES[glove].gap; return act == JABBING ? g : act == HOOKING ? g * 1.5f : act == SMASHING ? 0.5f : act == KICKING ? 0.42f : act == RUSHING ? 0.44f : act == DIVING ? 0.6f : act == RISING ? 0.46f : act == REBOUNDING ? 0.5f : act == PHASING ? 0.36f : 0; }
    float impact() const { return act == SMASHING ? 0.08f : act == KICKING ? 0.12f : act == RUSHING ? 0.13f : act == RISING ? 0.1f : act == REBOUNDING ? 0.13f : act == PHASING ? 0.08f : swing() * 0.33f; }
    int form_tier() const { return STYLES_[form].tier; }
    const Style& gift() const { return STYLES_[form]; }
    float most_hp() const { return 100 + gift().hp; }
    bool cloaked() const { return power_t > 0 && gift().power == CLOAK; }
    float tall() const { return low ? LOW : TALL; }
    V3 eye() const { return p + V3{0, low ? 1.0f : 1.62f, 0}; }
};
static_assert(std::is_trivially_copyable_v<Body>);
struct Player : Body { std::vector<Past> past; std::vector<Frame_> tape; };
inline V3 facing(float yaw, float pitch) { return {-sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)}; }
inline float wrap(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }

enum { E_HIT, E_KILL, E_REWIND, E_REWOUND, E_BLOCK, E_PARRY, E_BREAK, E_STEAL, E_SLAM, E_CHARGE, E_JUMP, E_LAND, E_SLIDE, E_STEP, E_SWING, E_SPAWN, E_HORN, E_FINAL, E_OVER, E_STREAK, E_ASSIST, E_DRY, E_GO, E_VAULT, E_MANTLE, E_WALL, E_KICK, E_ROLL, E_HARD, E_BOUNCE, E_ZIP, E_DASH, E_LAUNCH, E_SHOCK, E_GRAB, E_POWER, E_ECHO, E_WINDED, E_RHYTHM, E_COUNTER };
struct Event { int type, a = -1, b = -1, n = 0; V3 p, q; float x = 0; };
struct Brain { // what a bot is thinking
    int target = -1, prey = -1;
    float skill = 0.5f, scan = 0, react = 0, strafe = 1, strafe_t = 0, repath = 0, prey_t = 0, stuck_t = 0, hit_t = 0, hold = 0, guard = 0;
    V3 seen, stuck_p, roam;
    std::vector<int> path;
    size_t at = 0;
};

struct Match { // the rest of what a network needs to know
    float time = 0, left = 300, countdown = 3, train_x = 1e6f, over_t = 0;
    bool over = false, overtime = false, final_wind = false;
    int winner = -1, kills_by[HOWS] = {}, last_out = -1, mode = 0;
};
struct World : Match {
    Player pl[PLAYERS];
    Brain brain[PLAYERS];
    std::vector<Event> events;
    Rng rng{1};
    struct Harm { int to, from, how; float n; };
    std::vector<Harm> harms;
    std::vector<Echo> echoes;
    int league = -1;

    void begin(uint32_t seed, float skill, int mode_ = 0) {
        *this = World{};
        mode = mode_; left = rule().secs;
        rng = Rng(seed);
        static const char* names[PLAYERS] = {"You", "Vex", "Kilo", "Nyx", "Rook", "Jett", "Halo", "Sable"};
        for (int i = 0; i < PLAYERS; i++) {
            strcpy_s(pl[i].name, names[i]);
            pl[i].colour = i; pl[i].lives = rule().lives; pl[i].finisher = rng.below(4);
            if (i) { // bots in a league fight with its styles
                do pl[i].form = roll_style(rng.f(), rng.f(), clampf(skill + 0.1f, 0.2f, 1)); while (league >= 0 && pl[i].form_tier() != league && rng.f() < 0.97f);
            }
            pl[i].glove = i ? rng.below(4) : 0;
            pl[i].style = (i * 7) % FIGHTER_COUNT;
            pl[i].aura = i && rng.f() < 0.3f + 0.15f * std::max(0, league) ? 1 + rng.below(AURA_COUNT - 1) : 0; // the better the league, the more drip about
            brain[i].skill = clampf(skill + rng.in(-0.12f, 0.12f), 0.05f, 1);
        }
        for (int i = 0; i < PLAYERS; i++) if (i < rule().seats) spawn(i); else pl[i].out = true; // empty seats just sit out
    }
    // Which style a roll gives. Two numbers from 0 to 1, and how generous to be with bots.
    static int roll_style(float a, float b, float luck = -1) {
        int tier = 0;
        float left_ = luck < 0 ? a : powf(a, 1.6f - luck); // a plain roll uses the odds as printed
        for (float sum = 0; tier < TIERS - 1; tier++) if (left_ < (sum += TIER_ODDS[tier])) break;
        int n = 0, pick = 0;
        for (auto& st : STYLES_) n += st.tier == tier;
        n = std::min(n - 1, int(b * n));
        for (int i = 0; i < STYLE_COUNT; i++) if (STYLES_[i].tier == tier && n-- == 0) pick = i;
        return pick;
    }
    void say(int type, int a = -1, int b = -1, V3 p = {}, V3 q = {}, int n = 0, float x = 0) { events.push_back({type, a, b, n, p, q, x}); }
    const Mode& rule() const { return MODES[mode]; }
    bool foe(int a, int b) const { return a != b && !(rule().teams && a % 2 == b % 2); }
    // With a clock (and no lives), time is the score: every hit takes seconds off them and puts them on you.
    bool timed() const { return rule().clock && !rule().lives; }
    int score(int i) const { return timed() ? int(pl[i].taken) : pl[i].kills; }
    int team_score(int t) const { int n = 0; for (int i = t; i < PLAYERS; i += 2) n += score(i); return n; }
    float take(int from, int to, float s) { // returns what actually moved: nobody's clock is taken right to zero by a hit
        Player &p = pl[from], &q = pl[to];
        s = std::min(s, std::max(0.f, q.clock - 0.2f));
        q.clock -= s; p.clock = std::min(cap(), p.clock + s); p.taken += s;
        return s;
    }
    float cap() const { return final_wind || overtime ? FINAL_LIFE : LIFE; }

    // --- the train: five seconds of crossing at the end of every 45
    float train_phase() const { return fmodf(time, 45); }
    bool train_soon() const { return arena.train && train_phase() > 36.5f; }
    Box train() const { return {{train_x - 12, 0.2f, 14.6f}, {train_x + 12, 3.6f, 17.4f}, {}, 0}; }
    float ray(V3 o, V3 d, float reach) const {
        float t = wall_ray(o, d, reach);
        if (fabsf(train_x) < 60) { Box b = train(); t = std::min(t, ray_box(o, d, b.lo, b.hi)); }
        return t;
    }
    bool sees(V3 a, V3 b) const { V3 d = b - a; float l = len(d); return ray(a, d * (1 / std::max(l, 0.01f)), l) >= l - 0.01f; }

    struct Hit { float t; int who = -1; bool head = false; };
    Hit trace(int from, V3 o, V3 d, float reach) const {
        Hit h{ray(o, d, reach)};
        for (int i = 0; i < PLAYERS; i++) {
            if (i == from || !pl[i].alive) continue;
            const Player& q = pl[i];
            float tall = q.tall(), t = ray_box(o, d, q.p + V3{-0.38f, 0, -0.38f}, q.p + V3{0.38f, tall - 0.3f, 0.38f});
            V3 c = q.p + V3{0, tall - 0.18f, 0} - o;
            float along = dot(c, d), off = dot(c, c) - along * along, r = 0.25f;
            float th = along > 0 && off < r * r ? along - sqrtf(r * r - off) : 1e9f;
            if (std::min(t, th) < h.t) h = {std::min(t, th), i, th < 1e8f};
        }
        return h;
    }

    void spawn(int i) {
        Player& p = pl[i];
        float best = -1e9f; V3 at = arena.spawns[0];
        for (auto& s : arena.spawns) {
            float score = rng.in(0, 8), near_ = 30;
            for (int j = 0; j < PLAYERS; j++) if (foe(i, j) && pl[j].alive) { near_ = std::min(near_, len(pl[j].p - s)); if (sees(pl[j].eye(), s + V3{0, 1, 0})) score -= 5; }
            if (score + near_ > best) { best = score + near_; at = s; }
        }
        p.p = at; p.v = {};
        p.yaw = atan2f(at.x, at.z); p.pitch = 0;
        p.hp = p.most_hp(); p.power_t = p.slow = p.special_cd = 0; p.clock = cap(); p.age = 0; p.alive = true; p.started = false; p.ground = true; p.low = false;
        p.slide = p.slide_cd = p.stun = p.kick_cd = p.guard_cd = p.tackle_cd = p.charge = p.rewind_cd = 0; p.act = IDLE; p.guard = -1; p.queued = p.slam = false;
        p.build = 0; p.ready = 1; p.power = 1;
        p.rewinding = -1; p.since_rewind = p.hurt_t = p.hit_t = p.knock_t = p.since = 9; p.knock_by = -1; p.hurt_by = -1; p.streak = 0; p.life_rewind_kills = 0;
        p.past.clear(); p.tape.clear(); p.k = {};
        memset(p.dealt, 0, sizeof p.dealt);
        brain[i].path.clear(); brain[i].target = brain[i].prey = -1; brain[i].prey_t = 0; brain[i].roam = at; brain[i].stuck_p = at;
        say(E_SPAWN, i, -1, at);
    }
    void die(int i, int from, int how) {
        Player& p = pl[i];
        if (!p.alive) return;
        p.alive = false; p.dead_t = 0; p.deaths++;
        last_out = i;
        if (rule().lives && --p.lives <= 0) p.out = true;
        kills_by[how]++;
        if (how == BY_CLOCK) p.timeouts++;
        if (from >= 0 && !foe(i, from)) from = -1;
        bool rewound = false;
        if (from >= 0) {
            Player& k = pl[from];
            rewound = k.since_rewind < 1.5f;
            k.left_sum += k.clock;
            if (timed()) k.taken += p.clock + 5; // you get whatever they had left, so a full clock is worth hunting
            k.kills++; k.streak++; k.best_streak = std::max(k.best_streak, k.streak);
            if (rewound) { k.rewind_kills++; k.life_rewind_kills++; }
            k.clock = cap();
            k.k.dash_cd = 0;
            k.hp = std::min(k.most_hp(), k.hp + 50);
            if (rule().teams && rule().clock) for (int j = from % 2; j < PLAYERS; j += 2) if (j != from && pl[j].alive) pl[j].clock = std::min(cap(), pl[j].clock + 3);
            if (k.streak == 3 || k.streak == 5 || k.streak == 8) say(E_STREAK, from, -1, k.p, {}, k.streak);
        }
        for (int j = 0; j < PLAYERS; j++) if (j != i && j != from && pl[j].alive && pl[j].dealt[i] >= 40) { if (rule().clock) { pl[j].clock = std::min(cap(), pl[j].clock + 4); pl[j].taken += timed() ? 4 : 0; } say(E_ASSIST, j, i); }
        for (auto& q : pl) q.dealt[i] = 0;
        say(E_KILL, i, from, p.p, p.v, how, rewound ? 1.f : 0.f);
    }

    // movement.h
    void start_move(Player& p, int move, V3 to, V3 vel, float secs);
    void feed(Player& p, float n);
    bool scripted(int i, const Input& c);
    bool dash(int i, const Input& c, V3 wish, V3& h);
    void steer(int i, const Input& c, V3 wish, V3& h);
    bool walls(int i, const Input& c, V3 ahead, V3& h);
    bool catch_zip(int i, const Input& c, V3 ahead);
    void travel(int i, const Input& c, V3 wish, V3 ahead, bool on_wall);
    void walk(int i, const Input& c);
    // combat.h
    void harm(int to, int from, float n, int how);
    int in_reach(int i, float reach, float arc) const;
    void swing(int i, int act_);
    void land(int i, int j, int how);
    void shove(int j, int by, V3 d, float knock, float stun);
    void fight(int i, const Input& c);
    void collide();
    void shock(int i, float reach, float dmg);
    void special(int i, int act_);
    void use_power(int i);
    void run_echoes();

    void act(int i, const Input& c) {
        Player& p = pl[i];
        p.yaw = c.yaw; p.pitch = clampf(c.pitch, -1.5f, 1.5f);
        p.age += TICK; p.hurt_t += TICK; p.rewind_cd -= TICK; p.since_rewind += TICK;
        if (!p.started && (p.age > 2 || c.x || c.z || c.fire || c.jump)) p.started = true;
        if (p.rewinding >= 0) {
            if (p.past.empty()) p.past.push_back({p.p, p.hp}); // an online player who has only just heard about it
            p.rewinding += TICK;
            float f = std::min(1.f, p.rewinding / REWIND_TIME), at = (p.past.size() - 1) * (1 - f);
            size_t a = size_t(at), b = std::min(a + 1, p.past.size() - 1);
            p.p = mix(p.past[a].p, p.past[b].p, at - a);
            if (f >= 1) {
                p.hp = std::max(p.hp, p.past[0].hp);
                p.rewinding = -1; p.since_rewind = 0; p.v = {}; p.past.clear(); p.k = {}; p.ground = true;
                say(E_REWOUND, i, -1, p.p);
            }
            p.was = c;
            return;
        }
        if (c.rewind && !p.was.rewind && rule().clock) { // rewinding spends time, so modes without a clock don't have it
            if (p.clock > REWIND_COST + 1 && p.rewind_cd <= 0 && p.past.size() > 30) {
                p.clock -= REWIND_COST;
                p.rewind_cd = REWIND_WAIT; p.rewinding = 0; p.slide = p.stun = p.charge = 0; p.act = IDLE; p.guard = -1; p.k = {};
                say(E_REWIND, i, -1, p.p, p.past[0].p);
                echoes.push_back({i, 0, p.tape}); // your past self stays, and does it all again
            } else say(E_DRY, i, -1, p.p);
        }
        Input can = c;
        if (p.stun > 0) { can.x = can.z = 0; can.jump = can.slide = false; }
        walk(i, can);
        p.past.push_back({p.p, p.hp});
        if (p.past.size() > size_t(REWIND_BACK / TICK)) p.past.erase(p.past.begin());
        p.power_cd -= TICK; p.power_t -= TICK; p.slow -= TICK;
        if (c.power && !p.was.power && p.power_cd <= 0 && p.stun <= 0 && p.gift().power) use_power(i);
        bool struck = p.struck;
        fight(i, c);
        p.tape.push_back({p.p, p.v, p.yaw, p.pitch, p.act_t, p.act, p.combo, p.glove, p.low, p.ground, p.struck && !struck});
        if (p.tape.size() > size_t(REWIND_BACK / TICK)) p.tape.erase(p.tape.begin());
        p.was = c;
    }

    void step(const Input* in) {
        time += TICK;
        if (over) { over_t += TICK; return; }
        if (countdown > 0) {
            countdown -= TICK;
            for (int i = 0; i < PLAYERS; i++) { pl[i].yaw = in[i].yaw; pl[i].pitch = in[i].pitch; pl[i].was = in[i]; pl[i].age = 0; }
            if (countdown <= 0) say(E_GO);
            return;
        }
        for (int i = 0; i < PLAYERS; i++) if (pl[i].alive) act(i, in[i]);
        collide();
        run_echoes();
        // Train
        float phase = train_phase(), was = fmodf(time - TICK + 45, 45);
        if (arena.train && phase >= 37.5f && was < 37.5f) say(E_HORN, -1, -1, {0, 2, 16});
        float way = int(time / 45) % 2 ? -1.f : 1.f;
        train_x = arena.train && phase >= 40 ? way * (-48 + (phase - 40) / 5 * 96) : 1e6f;
        Box t = train();
        for (int i = 0; i < PLAYERS; i++) if (pl[i].alive && touches(t, pl[i].p, pl[i].tall())) die(i, pl[i].hurt_t < 3 ? pl[i].hurt_by : -1, BY_TRAIN);
        for (int i = 0; i < PLAYERS; i++) if (pl[i].alive && pl[i].p.y < (arena.drop ? -7.f : -4.f)) die(i, pl[i].hurt_t < 4 ? pl[i].hurt_by : -1, BY_TRAIN); // off a roof, or somehow out of any map: a fall
        // Everyone's hits land at once, so two players can kill each other
        for (auto& q : harms) {
            Player& v = pl[q.to];
            if (!v.alive) continue;
            v.hp -= q.n; v.hurt_t = 0;
            if (q.from >= 0 && q.from != q.to && pl[q.from].alive) pl[q.from].hp = std::min(pl[q.from].most_hp(), pl[q.from].hp + q.n * pl[q.from].gift().leech);
            if (q.from != q.to) v.hurt_by = q.from;
            if (q.from >= 0 && q.from != q.to) pl[q.from].dealt[q.to] += q.n;
            say(E_HIT, q.to, q.from, v.p, {}, q.how, q.n);
        }
        struct Dead { int who, by, how; };
        std::vector<Dead> dead;
        for (auto& q : harms) if (pl[q.to].alive && pl[q.to].hp <= 0) dead.push_back({q.to, q.from, q.how});
        harms.clear();
        for (auto& d : dead) die(d.who, d.by, d.how);
        // Clocks run after kills, so a kill on the last tick saves you
        for (int i = 0; i < PLAYERS; i++) {
            Player& p = pl[i];
            if (p.alive && p.started) {
                if (rule().clock) p.clock = std::min(p.clock, cap()) - TICK * p.gift().clock;
                if (p.clock <= 0) die(i, -1, BY_CLOCK);
            } else if (!p.alive && !p.out) {
                p.dead_t += TICK;
                if (p.dead_t > RESPAWN) spawn(i); // long enough to watch who got you
            }
        }
        left -= TICK;
        if (!final_wind && rule().clock && !rule().lives && left < FINAL) { final_wind = true; say(E_FINAL); }
        // Is it over?
        auto finish = [&](int who) { over = true; winner = who; say(E_OVER, who); };
        auto best_of = [&](int first, int hop) { int b = first; for (int i = first; i < PLAYERS; i += hop) if (pl[i].lives * 100000 + score(i) > pl[b].lives * 100000 + score(b)) b = i; return b; };
        if (rule().lives) {
            int running = 0, who = last_out;
            for (int i = 0; i < PLAYERS; i++) if (!pl[i].out) { running++; who = i; }
            if (running <= 1) finish(std::max(who, 0)); else if (left <= 0) finish(best_of(0, 1));
            return;
        }
        if (rule().teams) {
            int a = team_score(0), b = team_score(1);
            if (a != b && (std::max(a, b) >= rule().goal || left <= 0)) finish(best_of(a > b ? 0 : 1, 2));
            left = std::max(left, 0.f); // level at the end: next kill wins
            return;
        }
        int top = 0, tied = 0;
        for (int i = 0; i < PLAYERS; i++) top = std::max(top, score(i));
        for (int i = 0; i < PLAYERS; i++) tied += score(i) == top;
        if (overtime) {
            int standing = 0, who = last_out;
            for (int i = 0; i < PLAYERS; i++) if (pl[i].alive && !pl[i].out) { standing++; who = i; }
            if (standing <= 1) finish(who);
        } else if (top >= rule().goal || left <= 0) {
            if (tied == 1) { for (int i = 0; i < PLAYERS; i++) if (score(i) == top) finish(i); }
            else { // tied: one life each, ten seconds, last one running wins
                overtime = true; left = 0;
                for (int i = 0; i < PLAYERS; i++) pl[i].alive = false;
                for (int i = 0; i < PLAYERS; i++) if (score(i) == top) spawn(i);
                for (auto& p : pl) p.out = true;
                for (int i = 0; i < PLAYERS; i++) if (pl[i].alive) pl[i].out = false;
                say(E_FINAL);
            }
        }
        if (overtime && !over) { left = 0; for (auto& p : pl) if (!p.alive) p.out = true; }
    }

    // bots.h
    Input think(int i);
};

#include "movement.h"
#include "combat.h"
#include "bots.h"
