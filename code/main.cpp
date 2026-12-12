// Rewinders - your clock is your life. hit people to take their time, spend it to rewind.
// This file is the player's side: input, camera, pictures, sound and menus. The rules are in sim.h.
#include "engine.h"
#include "models.h"
#include "rig.h"
#include "net.h"
#include <map>

enum State { MENU, PLAY, PAUSE, OVER };
struct Bit { V3 p, v, c; float t, life, size, grav; };
struct Chunk { V3 p, v; float a, spin, t, size; V3 c; bool key; };
struct Beam { V3 a, b, c; float w, t, life; };
struct Ghost { V3 p; float yaw, t; int who; };
constexpr float DYING = 0.85f; // how long the beaten take to fall apart
struct Corpse { int style, glove, finisher, who; V3 p, v, paint; float yaw, spin, rate, t, key; };
struct Feed { std::string by, who, how; bool mine; float t; };

static Rng rng(GetTickCount());
constexpr int PAINT_COUNT = 12;
static const V3 PAINTS[PAINT_COUNT] = {hex(0x2F6BFF), hex(0x8FD11F), hex(0xFFA918), hex(0x8448FF), hex(0xFF5C1F), hex(0x18BFD6), hex(0x8C95A6), hex(0xFF3F86), hex(0xD81E34), hex(0x3FDB98), hex(0xE4DED0), hex(0xD9A11A)};
static const char* HOW[HOWS] = {"punch", "hook", "smash", "kick", "tackle", "stomp", "wall slam", "rush", "dive kick", "riser", "ricochet", "phase", "echo", "power", "train", "out of time"};
static const float SKILL[3] = {0.12f, 0.45f, 0.85f};
static int ME = 0; // which of the eight is you
static void animate(float dt);
static void animate_hands(float dt);
static void animate_stage(float dt);
static void animate_shop(float dt);
static bool in_shop();
static void squish(int i, float push);
static void feel_hit(int victim, int by, bool big, float power, bool by_me);
static void skins_update(float dt);
static void dress_avatars();

static struct Game {
    State state = MENU;
    int tab = 0;
    World w;
    Input in[PLAYERS];
    V3 was[PLAYERS];
    float yaw = 0, pitch = 0, acc = 0, time = 0, state_t = 0;
    int over_page = 0; float page_t = 0; // after a match: 0 the podium, 1 the full results
    int count = 4, look = 0; // look: whoever you last hit
    struct { bool fire, jump, slide, rewind, kick, block, power; } latch{};
    V3 cam; M4 cam_b; float fov = 1.15f, tanx = 1, tany = 1, step_off = 0, eye = 1.62f, look_t = 0, hit_kick = 0, rush = 0, frame_dt = 0, show_off = 9; // show_off: since you last changed your look
    int try_style = 0, try_paint = 0; // what the shop is showing you
    std::string page; // which menu page is open
    float dial = LIFE, hitmark = 0, hurt = 0, shake = 0, kill_t = 0, blur = 0, sepia = 0, flash_t = 0;
    bool head_hit = false;
    std::string kill_a, kill_b;
    struct { std::string small_, big, after; Col c; float t = 0, age = 0; } pop;
    float turn_x = 0, turn_y = 0, lean = 0, lean_v = 0, dip = 0, dip_v = 0, kill_pop = 0;
    std::vector<Bit> bits; std::vector<Chunk> chunks; std::vector<Beam> beams; std::vector<Ghost> ghosts; std::vector<Feed> feed; std::vector<Corpse> corpses;
    int watch = -1; V3 watch_cam; bool watch_snap = true; // who you're watching while dead or out, and where the camera is
    float tick_at[PLAYERS] = {}, key[PLAYERS] = {}, land = 0, slow = 0; // slow: a moment of slow motion after you win a fight
    bool tock = false;
} g;

static int today() { return int(time(nullptr) / 86400); } // days since 1970, UTC
static int featured_mode() { return today() % MODE_PICKS; }
static bool ltm_on = false; // queued from the Home ad: plays the limited-time mode instead of your usual one
static int match_mode() { return ltm_on ? MODE_1V1 : save.mode; }
static int with_bonus(int coins) { return g.w.mode == featured_mode() ? coins + coins / 2 : coins; } // today's mode pays half again
static std::string online_name() { return save.anon ? std::string("Player") : save.name; } // what other people see of you
static std::string shown_name(int i) { return save.streamer && i != ME ? "Player " + std::to_string(i + 1) : std::string(g.w.pl[i].name); } // streamer mode hides everyone else
static V3 tint(int i) { return g.w.rule().teams ? (i % 2 ? hex(0xE02A38) : hex(0x2F6BFF)) : PAINTS[g.w.pl[i].colour % PAINT_COUNT]; }
static bool playing() { return g.state == PLAY || g.state == PAUSE; }
static bool me_alive() { return playing() && g.w.pl[ME].alive; }
enum { OFFLINE, HOSTING, GUEST };
static int online = OFFLINE;
static net::Host host;
static net::Client guest;
static net::Finder finder;
static std::string net_note, net_address;
static V3 where(int i) { return (i == ME && online == GUEST ? guest.slip : V3{}) + mix(g.was[i], g.w.pl[i].p, clampf(g.acc / TICK, 0, 1)); }
static void sound(audio::Id id, V3 at, float vol = 1, float rate = 1) {
    V3 d = at - g.cam; float l = len(d);
    audio::play(id, vol / (1 + l * 0.11f), rate * rng.in(0.96f, 1.04f), l > 0.5f ? dot(d, col(g.cam_b, 0)) / l * clampf(l / 4, 0, 1) : 0);
}
static void spray(V3 p, V3 c, int n, float speed, float size, float life, float grav = 14) {
    for (int i = 0; i < n && g.bits.size() < 600; i++) { float t = life * rng.in(0.5f, 1); g.bits.push_back({p, V3{rng.in(-1, 1), rng.in(-0.4f, 1), rng.in(-1, 1)} * speed, c, t, t, size * rng.in(0.6f, 1.3f), grav}); }
}
static void popup(const std::string& small_, const std::string& big, const std::string& after, Col c, float t = 2.2f) { g.pop = {small_, big, after, c, t, 0}; }
static const Col CALM{1, 1, 1}, HOT{1, 0.36f, 0.29f};
#include "effects.h"
#include "avatar.h"
#include "friends.h"
static void dress_avatars() { // a picture for everyone in the match: theirs if it arrived, a block face if not
    if (!p_ui.id) return;
    for (int i = 0; i < PLAYERS; i++) if (i != ME) avatar::made_up(i, tint(i), i);
    if (!avatar::big.empty()) avatar::put(ME, avatar::big.data()); else avatar::made_up(ME, tint(ME), 0);
}

static bool ranked = false; // a match made by the matchmaker
static int best_tier() { return STYLES_[save.form].tier; } // one style at a time: it decides your league
static void load_map(int map);
static void fresh_match() {
    uint32_t seed = testing ? 7 : GetTickCount();
    if (save.map != map_now) load_map(save.map);
    g.w.league = online == HOSTING && ranked ? best_tier() : -1;
    g.w.begin(seed, g.w.league >= 0 ? LEAGUE_SKILL[g.w.league] : SKILL[save.bots], match_mode());
    g.w.pl[ME].colour = save.paint; g.w.pl[ME].trail = save.trail; g.w.pl[ME].finisher = save.finisher; g.w.pl[ME].aura = save.aura; g.w.pl[ME].skin = save.skin;
    for (int i = 0; i < PLAYERS; i++) if (i != ME && g.w.pl[i].colour == save.paint) g.w.pl[i].colour = 8; // nobody else wears your colour
    g.w.pl[ME].glove = save.glove; g.w.pl[ME].style = save.style; g.w.pl[ME].form = save.form; g.w.pl[ME].person = true;
    if (online != OFFLINE) strcpy_s(g.w.pl[ME].name, online_name().c_str());
    if (online == HOSTING) host.dress(g.w);
    g.bits.clear(); g.chunks.clear(); g.beams.clear(); g.ghosts.clear(); g.w.echoes.clear(); g.feed.clear(); g.corpses.clear(); clear_effects();
    for (int i = 0; i < PLAYERS; i++) g.was[i] = g.w.pl[i].p;
    g.yaw = g.w.pl[ME].yaw; g.pitch = 0; g.dial = LIFE; g.acc = 0; g.kill_t = g.pop.t = g.hurt = 0; g.count = 4;
    g.w.events.clear();
    dress_avatars();
}
static void begin() { fresh_match(); g.state = PLAY; g.state_t = 0; capture(true); }
static void find_step(float real);
static void become_guest();
static void leave_online() {
    if (online == HOSTING) host.close();
    if (online == GUEST) guest.close();
    online = OFFLINE; ME = 0;
}
static std::string next_room; static uint32_t next_key = 0; // the room you're about to host, set by the With Friends panel
static void host_match() {
    if (!host.open(testing)) { net_note = "Port 27020 is busy. Is another match running?"; return; }
    strcpy_s(host.name, online_name().c_str());
    strncpy_s(host.room, ranked ? "" : (next_room.empty() ? online_name() + "'s room" : next_room).c_str(), _TRUNCATE);
    memcpy(host.mine, avatar::little, sizeof host.mine); host.have_mine = !avatar::big.empty(); host.host_slot = ME;
    host.key = ranked ? 0 : next_key; host.findable = !ranked && save.findable; next_room.clear(); next_key = 0; // a ranked match never has a password
    if (!save.server.empty()) host.list(save.server.c_str(), ranked ? best_tier() : -1); // ranked matches by league; friends' rooms by name
    online = HOSTING;
    set_fullscreen(save.full);
    begin();
}
static void join_match(const std::string& ip, uint32_t key = 0) {
    if (!guest.open(ip.c_str(), now(), testing)) { net_note = "That address doesn't look right."; return; }
    guest.key = key; memcpy(guest.mine, avatar::little, sizeof guest.mine); guest.have_mine = !avatar::big.empty();
    strcpy_s(guest.look.name, online_name().c_str());
    guest.look.style = save.style; guest.look.colour = save.paint; guest.look.trail = save.trail; guest.look.finisher = save.finisher; guest.look.glove = save.glove; guest.look.form = save.form; guest.look.aura = save.aura; guest.look.skin = save.skin;
    online = GUEST;
    net_note = "Joining...";
}
static void to_menu() { ranked = false; ltm_on = false; leave_online(); fresh_match(); g.w.countdown = 0; g.state = MENU; g.state_t = 0; capture(false); }

// --- what happened in the rules, turned into sparks and noise ---------------------
static void react(const Event& e) {
    World& w = g.w;
    bool mine = playing() && e.a == ME;
    switch (e.type) {
    case E_HIT: {
        V3 at = e.p + V3{0, 1.15f, 0};
        bool big = e.n == SMASH || e.n == STOMP || e.n == SLAM || e.n == KICK || (e.n >= RUSH && e.n <= POWER), by_me = playing() && e.b == ME && e.a != ME;
        float power = e.n == PUNCH ? 0.5f : e.n == HOOK ? 0.75f : 1.f;
        if (e.b >= 0 && e.n != SLAM) at += norm(w.pl[e.b].p - e.p) * 0.35f;
        for (int i = 0; i < 2; i++) g.bits.push_back({at, {}, i ? V3{3, 2.2f, 0.7f} : V3{2.5f, 0.8f, 0.2f}, 0.09f, 0.09f, (i ? 0.25f : 0.55f) * (big ? 1.5f : 1), 0});
        V3 spark = e.b >= 0 ? bright(e.b) * 2.2f : V3{2.2f, 1.6f, 0.5f};
        spray(at, spark, big ? 14 : 7, big ? 6.f : 4.f, 0.024f, 0.35f);
        spray(at, {0.5f, 0.45f, 0.4f}, big ? 5 : 2, 2, 0.14f, 0.3f, -0.2f);
        squish(e.a, big ? -8.f : -4.f);
        audio::Id id = e.n == SLAM ? audio::BOOM : big ? audio::SMASH_ : audio::PUNCH_;
        float rate = e.n == PUNCH ? 1.15f : e.n == HOOK ? 0.9f : 1.f;
        if (by_me || mine) audio::play(id, by_me ? 0.95f : 0.8f, rate * rng.in(0.95f, 1.05f)); else sound(id, at, 1, rate);
        feel_hit(e.a, e.b, big, power, by_me);
        for (int s = 0; s < (big ? 6 : 4); s++) { V3 dir = norm(V3{rng.in(-1, 1), rng.in(-1, 1), rng.in(-1, 1)}); g.beams.push_back({at + dir * 0.05f, at + dir * (big ? 0.45f : 0.25f) * rng.in(0.6f, 1), {3, 2.6f, 1.8f}, big ? 0.028f : 0.016f, 0.08f, 0.08f}); } // a small star where it landed
        if (by_me) audio::play(audio::CONFIRM, w.pl[ME].power >= 1 ? 0.85f : 0.45f, big ? 0.85f : w.pl[ME].power >= 1 ? 1.f : 1.2f); // a clean hit snaps; a weak one ticks
        if (mine) audio::play(audio::TAKEN, 0.8f, big ? 0.85f : 1.f);
        if (by_me) { g.hitmark = 1; g.look = e.a; g.look_t = 2; g.hit_kick = power * 0.6f; g.shake = std::max(g.shake, 0.1f + 0.14f * power); g.lean_v += (e.n == PUNCH && w.pl[ME].combo % 2 == 0 ? -0.25f : 0.25f) * power; }
        if (mine) { g.hurt = std::min(1.f, g.hurt + e.x * 0.012f); g.lean_v += rng.in(-0.5f, 0.5f) * (1 + power); g.dip_v -= 0.5f * power; g.shake = std::max(g.shake, 0.18f + 0.15f * power); }
        break;
    }
    case E_BLOCK: spray(e.p + V3{0, 1.2f, 0}, {1.6f, 1.6f, 1.8f}, 8, 4, 0.03f, 0.3f); mine || (playing() && e.b == ME) ? audio::play(audio::BLOCK_, 0.8f) : sound(audio::BLOCK_, e.p, 0.8f); break;
    case E_PARRY:
        spray(e.p + V3{0, 1.3f, 0}, {2.5f, 2.2f, 1}, 20, 6, 0.05f, 0.4f);
        mine || (playing() && e.b == ME) ? audio::play(audio::PARRY_, 0.9f) : sound(audio::PARRY_, e.p, 0.9f);
        if (mine) { save.parries++; g.kill_t = 1.2f; g.kill_a = "Perfect block!"; g.kill_b = "Stunned. Hit back!"; g.hit_kick = 0.8f; }
        break;
    case E_BREAK: sound(audio::BLOCK_, e.p, 1, 0.6f); if (mine) { g.kill_t = 1.2f; g.kill_a = "Block broken"; g.kill_b = ""; } break;
    case E_STEAL:
        spray(e.p + V3{0, 1.2f, 0}, {2, 1.5f, 0.4f}, 8, 3, 0.04f, 0.5f, 2);
        if (mine || (playing() && e.b == ME)) {
            char b[32]; snprintf(b, sizeof b, "%c%.1f seconds", mine ? '+' : '-', e.x);
            save.steals += mine;
            g.kill_t = 1.1f; g.kill_a = mine ? "Stole time!" : "They stole your time!"; g.kill_b = b;
            mine ? audio::play(audio::DING, 0.7f, 1.2f) : audio::play(audio::REWIND, 0.5f, 0.8f);
        }
        break;
    case E_SLAM: g.shake = std::max(g.shake, mine ? 0.8f : 0.3f - 0.02f * len(e.p - g.cam)); spray(e.p + V3{0, 1, 0}, {0.5f, 0.45f, 0.4f}, 14, 3, 0.25f, 0.6f, -0.3f); break;
    case E_SHOCK:
        ring(e.p + V3{0, 0.1f, 0}, {0, 1, 0}, e.x, e.n == 1 ? V3{1.8f, 1.5f, 0.6f} : V3{1.6f, 0.7f, 0.3f}, 0.45f);
        if (e.n == 1) ring(e.p + V3{0, 1, 0}, {0, 1, 0}, e.x * 0.8f, {1.8f, 1.5f, 0.6f}, 0.35f); else spray(e.p, {0.5f, 0.44f, 0.36f}, 18, 5, 0.25f, 0.6f, -0.3f);
        sound(e.n == 1 ? audio::PARRY_ : audio::BOOM, e.p, 1.3f, e.n == 1 ? 0.7f : 1.f);
        g.shake = std::max(g.shake, 0.55f - 0.04f * len(e.p - g.cam));
        break;
    case E_GRAB:
        ring(e.p + V3{0, 1, 0}, {0, 1, 0}, 1.2f, {0.6f, 1.6f, 0.7f}); sound(audio::SPRING_, e.p, 0.9f, 1.3f);
        if (mine) { char b[32]; snprintf(b, sizeof b, "+%.1f seconds", e.x); g.kill_t = 1.1f; g.kill_a = "Thrown!"; g.kill_b = w.rule().clock ? b : ""; }
        break;
    case E_CHARGE: if (mine) audio::play(audio::CHARGE_, 0.7f); break;
    case E_KILL: {
        V3 c = tint(e.a), at = e.p + V3{0, 1, 0};
        const Player& dead = w.pl[e.a];
        int fin = e.b >= 0 ? w.pl[e.b].finisher : 0;
        g.corpses.push_back({dead.style, dead.glove, fin, e.a, e.p, e.q * 0.7f + V3{0, e.n == BY_CLOCK ? 1.f : 4.f, 0}, c, dead.yaw, 0, e.n == BY_CLOCK ? 0.f : rng.in(7, 13), DYING, 0});
        ring(at, g.cam - at, 1.9f, {1.6f, 1.1f, 0.4f}, 0.5f);
        if (e.b >= 0 && w.rule().clock) ring(w.pl[e.b].p + V3{0, 0.08f, 0}, {0, 1, 0}, 4.5f, {1.8f, 1.2f, 0.35f}, 0.7f); // time coming back
        g.feed.push_back({e.b >= 0 ? shown_name(e.b) : "", shown_name(e.a), e.x > 0 ? "rewind kill" : e.n == BY_TRAIN && arena.drop ? "long drop" : HOW[e.n], playing() && (e.a == ME || e.b == ME), 4});
        if (g.feed.size() > 4) g.feed.erase(g.feed.begin());
        if (playing() && e.b == ME) {
            audio::play(audio::KILL, 0.9f); audio::play(audio::COINS, 0.6f);
            if (e.x > 0) audio::play(audio::DING, 0.8f);
            if (!testing && online == OFFLINE) g.slow = 0.22f;
            g.kill_t = 1.3f; g.kill_a = shown_name(e.a); g.kill_pop = 1; g.kill_b = e.x > 0 ? "Rewind kill" : e.n == BY_TRAIN ? arena.drop ? "Long drop" : "Hit by the train" : e.n == SMASH ? "Smash" : e.n == STOMP ? "Stomp" : e.n == SLAM ? "Wall slam" : e.n == TACKLE ? "Swept" : e.n == KICK ? "Kick" : e.n == RUSH ? "Rush" : e.n == DIVE ? "Dive kick" : e.n == RISER ? "Riser" : e.n == RICOCHET ? "Ricochet" : e.n == PHASE ? "Phase" : e.n == ECHO ? "Echo kill" : "";
            int coins = with_bonus(COINS_KILL + (e.x > 0 ? COINS_REWIND : 0));
            save.coins += coins; g.kill_b += (g.kill_b.empty() ? "+" : "   +") + std::to_string(coins) + " coins";
            if (++save.to_roll >= KILLS_PER_ROLL) { save.to_roll = 0; save.rolls++; popup("", "ROLL EARNED", "Spend it on the Styles page", CALM, 2.5f); }
            save.xp += e.x > 0 ? 20 : 10; save.kills++; save.with[w.pl[ME].glove]++; save.rewinds += e.x > 0; save.stomps += e.n == STOMP; save.smashes += e.n == SMASH; save.hazards += e.n == BY_TRAIN; save.streak = std::max(save.streak, w.pl[ME].streak);
        }
        if (mine) { g.watch = e.b >= 0 && e.b != ME ? e.b : -1; g.watch_snap = true; } // the death cam: follow whoever did it
        if (mine) { save.deaths++; audio::play(audio::STOPPED, 0.8f); g.shake = 0.6f; popup("", "STOPPED", e.n == BY_CLOCK ? "Your clock ran out" : e.n == BY_TRAIN ? arena.drop ? "You fell" : "Hit by a train" : e.b >= 0 ? std::string(shown_name(e.b)) + " got you" : "", HOT, 1.9f); } else sound(audio::STOPPED, e.p, e.n == BY_CLOCK ? 1.f : 0.5f, 1.2f);
        break;
    }
    case E_REWIND: {
        Player& p = w.pl[e.a];
        g.ghosts.push_back({e.q, p.yaw, REWIND_TIME + 0.25f, e.a});
        if (online == GUEST) w.echoes.push_back({e.a, 0, p.tape}); // the host works out who it hits; this is so you can see it coming
        if (!mine) for (size_t i = 6; i < p.past.size(); i += 6) g.beams.push_back({p.past[i - 6].p + V3{0, 1, 0}, p.past[i].p + V3{0, 1, 0}, tint(e.a) * 1.6f + V3{0.5f, 0.35f, 0.1f}, 0.07f, 0.8f, 0.8f});
        if (mine) audio::play(audio::REWIND, 0.9f); else sound(audio::REWIND, e.p, 1.1f);
        break;
    }
    case E_REWOUND: ring(e.p + V3{0, 0.06f, 0}, V3{0, 1, 0}, 1.5f, bright(e.a)); spray(e.p + V3{0, 1, 0}, {1.4f, 1.0f, 0.4f}, 14, 3, 0.035f, 0.5f, 4); break;
    case E_JUMP: squish(e.a, 4); mine ? audio::play(audio::JUMP_, 0.5f) : sound(audio::JUMP_, e.p, 0.4f); break;
    case E_LAND: squish(e.a, -0.7f * e.x); if (e.x > 6) ring(e.p + V3{0, 0.05f, 0}, V3{0, 1, 0}, 0.12f * e.x, bright(e.a) * 0.5f, 0.28f); if (mine) g.dip_v -= e.x * 0.2f; mine ? audio::play(audio::LAND, 0.5f) : sound(audio::LAND, e.p, 0.5f); break;
    case E_SLIDE: mine ? audio::play(audio::SLIDE_, 0.7f) : sound(audio::SLIDE_, e.p, 0.7f); break;
    case E_STEP: mine ? audio::play(audio::STEP_, e.n ? 0.4f : 0.28f, rng.in(0.9f, 1.1f) * (e.n ? 1.35f : 1.f)) : sound(audio::STEP_, e.p, 0.6f); break;
    case E_SWING: {
        float rate = e.n == JABBING ? 1.2f : e.n == HOOKING ? 0.95f : e.n == KICKING ? 1.f : 0.7f;
        mine ? audio::play(audio::SWING, e.n == SMASHING ? 0.9f : 0.55f, rate) : sound(audio::SWING, e.p, 0.5f, rate);
        if (e.n == SMASHING) { mine ? audio::play(audio::SPRING_, 0.7f, 1.2f) : sound(audio::SPRING_, e.p, 0.7f, 1.2f); squish(e.a, 4); }
        if (mine) g.lean_v += e.n == HOOKING ? 0.6f : e.n == SMASHING ? 0.9f : 0;
        break;
    }
    case E_DRY: if (mine) audio::play(audio::DRY, 0.7f); break;
    case E_POWER: {
        V3 c = bright(e.a) * 1.8f;
        ring(e.p + V3{0, 0.1f, 0}, {0, 1, 0}, e.n == STASIS || e.n == ZERO_HOUR ? 8.f : 2.5f, c, 0.6f); ring(e.p + V3{0, 1, 0}, e.q, 1.6f, c, 0.4f);
        for (int i = 0; i < 16; i++) shard(e.p + V3{rng.in(-0.4f, 0.4f), rng.in(0.2f, 1.8f), rng.in(-0.4f, 0.4f)}, {rng.in(-3, 3), rng.in(0, 4), rng.in(-3, 3)}, c, 0.14f, 0.6f);
        if (e.n == BLINK) g.beams.push_back({e.p + V3{0, 1, 0}, w.pl[e.a].p + V3{0, 1, 0}, c, 0.3f, 0.35f, 0.35f});
        mine ? audio::play(audio::REWIND, 0.8f, 0.7f) : sound(audio::REWIND, e.p, 1, 0.7f);
        mine ? audio::play(audio::BOOM, 0.5f, 1.4f) : sound(audio::BOOM, e.p, 0.6f, 1.4f);
        if (mine) g.rush = 1;
        break;
    }
    case E_RHYTHM: // a clean hit: a crisp ring where it landed
        ring(e.p + V3{0, 1.2f, 0}, g.cam - e.p, 0.35f, {2.6f, 2.4f, 2}, 0.12f);
        break;
    case E_ECHO: if (online == GUEST) w.echoes.push_back({e.a, 0, w.pl[e.a].tape}); break;
    case E_ASSIST: if (mine) { audio::play(audio::DING, 0.6f, 0.8f); g.kill_t = 1.1f; g.kill_a = "Assist"; g.kill_b = w.rule().clock ? "+4 seconds" : ""; save.xp += 5; } break;
    case E_STREAK: if (mine) popup(std::to_string(e.n) + " kills in one life", e.n == 3 ? "ON A RUN" : e.n == 5 ? "RELENTLESS" : "UNSTOPPABLE", "", CALM); break;
    case E_HORN: if (playing()) sound(audio::HORN, e.p, 2.2f); break;
    case E_FINAL: if (playing()) { w.overtime ? popup("It's a tie", "LAST ONE RUNNING WINS", "", CALM, 3) : popup("Last 45 seconds", "FINAL 45", "Ten second clocks", HOT, 3); audio::play(audio::GO, 0.8f); } break;
    case E_GO: audio::play(audio::GO, 0.8f, 1.2f); if (playing()) popup("", "FIGHT", w.rule().what, CALM, 2.2f); break;
    case E_VAULT: squish(e.a, 3); mine ? audio::play(audio::SWING, 0.45f, 1.25f) : sound(audio::SWING, e.p, 0.4f, 1.25f); if (mine) { audio::play(audio::STEP_, 0.5f, 0.8f); g.dip_v -= 0.7f; } break;
    case E_MANTLE: mine ? audio::play(audio::STEP_, 0.5f, 0.75f) : sound(audio::STEP_, e.p, 0.6f, 0.75f); break;
    case E_WALL: mine ? audio::play(audio::SLIDE_, 0.35f, 1.5f) : sound(audio::SLIDE_, e.p, 0.4f, 1.5f); break;
    case E_KICK: squish(e.a, 5); ring(e.p + V3{0, 0.8f, 0} - e.q * 0.36f, e.q, 0.9f, bright(e.a)); mine ? audio::play(audio::JUMP_, 0.7f, 1.2f) : sound(audio::JUMP_, e.p, 0.6f, 1.2f); if (mine) audio::play(audio::LAND, 0.5f, 1.3f); spray(e.p + V3{0, 0.6f, 0}, {0.5f, 0.45f, 0.35f}, 6, 2, 0.1f, 0.35f, -0.3f); break;
    case E_ROLL: squish(e.a, -4); ring(e.p + V3{0, 0.05f, 0}, V3{0, 1, 0}, 1.4f, bright(e.a)); mine ? audio::play(audio::SLIDE_, 0.8f, 1.2f) : sound(audio::SLIDE_, e.p, 0.8f, 1.2f); spray(e.p, {0.4f, 0.36f, 0.3f}, 8, 2.5f, 0.16f, 0.4f, -0.3f); break;
    case E_HARD: squish(e.a, -7); ring(e.p + V3{0, 0.05f, 0}, V3{0, 1, 0}, 1.7f, {0.6f, 0.5f, 0.4f}); if (mine) { g.dip_v -= 5; g.shake = std::max(g.shake, 0.35f); } mine ? audio::play(audio::LAND, 1.f, 0.7f) : sound(audio::LAND, e.p, 0.9f, 0.7f); spray(e.p, {0.4f, 0.36f, 0.3f}, 10, 3, 0.2f, 0.5f, -0.3f); break;
    case E_BOUNCE: squish(e.a, 8); ring(e.p + V3{0, 0.3f, 0}, V3{0, 1, 0}, 1.5f, {1.5f, 1.0f, 0.3f}); mine ? audio::play(audio::SPRING_, 0.8f, 1.4f) : sound(audio::SPRING_, e.p, 0.7f, 1.4f); break;
    case E_ZIP: mine ? audio::play(audio::REWIND, 0.5f, 1.4f) : sound(audio::REWIND, e.p, 0.5f, 1.4f); break;
    case E_DASH:
        squish(e.a, 4); ring(e.p + V3{0, 1, 0} + e.q * (mine ? 1.6f : 0.f), e.q, 1.2f, bright(e.a) * 1.3f, 0.35f);
        mine ? audio::play(audio::DASH_, 0.9f) : sound(audio::DASH_, e.p, 0.8f);
        if (mine) { g.rush = 1; g.lean_v -= 1.1f * dot(e.q, col(g.cam_b, 0)); }
        break;
    case E_LAUNCH:
        squish(e.a, 8); ring(e.p + V3{0, 1, 0} + e.q * 1.2f, e.q, 2.0f, {1.6f, 1.0f, 0.3f}, 0.45f); spray(e.p + e.q, {1.8f, 1.2f, 0.4f}, 16, 5, 0.04f, 0.4f);
        mine ? audio::play(audio::SPRING_, 1, 0.85f) : sound(audio::SPRING_, e.p, 1, 0.85f);
        if (mine) { g.rush = 1; g.shake = std::max(g.shake, 0.4f); }
        break;
    case E_SPAWN: if (e.a == ME) g.watch = -1; trails[e.a].n = 0; g.was[e.a] = w.pl[e.a].p; if (mine) { g.yaw = w.pl[ME].yaw; g.pitch = 0; g.step_off = 0; g.pop.t = std::min(g.pop.t, 0.25f); g.look_t = 0; } break;
    case E_OVER:
        if (playing() && online != OFFLINE) for (int i = 0; i < PLAYERS; i++) if (i != ME && w.pl[i].person) friends::met(w.pl[i].name); // for Played with recently
        if (playing()) {
            g.state = OVER; g.state_t = 0; g.over_page = 0; g.page_t = 0; capture(false);
            bool won = e.a >= 0 && (e.a == ME || (w.rule().teams && e.a % 2 == ME % 2));
            audio::play(won ? audio::WIN : audio::LOSE, 0.9f);
            save.games++; save.wins += won; save.xp += won ? 100 : 25; save.coins += with_bonus(won ? COINS_WIN : COINS_LOSS); save.best = std::max(save.best, w.pl[ME].kills);
            write_save();
        }
        break;
    }
}
// How a beaten toy comes apart. The winner chooses.
static const char* FINISHERS[FINISHER_COUNT] = {"Shards", "Burst", "Stopwatch", "Rewound", "Confetti", "Lightning", "Implode", "Ink", "Spiral", "Jackpot"};
static void finish(const Corpse& q) {
    V3 at = q.p + V3{0, 1, 0};
    if (bursts.size() < 16) bursts.push_back({q.finisher, at, q.paint, 0});
    auto any = [](float a) { return V3{rng.in(-a, a), rng.in(-a, a), rng.in(-a, a)}; };
    sound(audio::TINK, at, 0.8f, 0.7f);
    if (q.finisher == 1) for (int i = 0; i < int(50 * std::max(0.3f, save.fx)); i++) shard(at + any(0.3f), any(4) + V3{0, 4, 0}, bright_of(PAINTS[rng.below(PAINT_COUNT)]), rng.in(0.08f, 0.2f), rng.in(0.6f, 1.2f));
    else if (q.finisher == 2) { for (V3 n : {V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0, 1}}) ring(at, n, 1.6f, {1.8f, 1.2f, 0.4f}, 0.6f); for (int i = 0; i < 12; i++) g.chunks.push_back({at + any(0.3f), any(4) + V3{0, 3, 0}, rng.f() * 6, rng.in(-15, 15), rng.in(1.2f, 2.2f), 0.09f, paint::BRASSY, i % 3 == 0}); }
    else if (q.finisher == 3) { for (int i = 0; i < 14; i++) { V3 p = q.p + any(0.5f); p.y = q.p.y; g.beams.push_back({p, p + V3{0, rng.in(1.5f, 4), 0}, bright_of(q.paint) * 1.5f, 0.05f, 0.6f, 0.6f}); } ring(q.p + V3{0, 0.1f, 0}, {0, 1, 0}, 1.8f, bright_of(q.paint), 0.6f); for (int i = 0; i < 16; i++) shard(at + any(0.6f), V3{0, rng.in(2, 5), 0}, bright_of(q.paint), 0.14f, 0.7f); }
    else if (q.finisher == 3) { for (int i = 0; i < 12; i++) g.chunks.push_back({at + any(0.25f), q.v * 0.5f + any(3) + V3{0, 3, 0}, rng.f() * 6, rng.in(-12, 12), rng.in(1.6f, 3), rng.in(0.07f, 0.17f), i % 3 ? q.paint : paint::BRASSY, i == 0}); spray(at, {1.6f, 1.2f, 0.5f}, 18, 5, 0.04f, 0.6f); }
    else if (q.finisher == 4) { // confetti: paper of every colour, fluttering down
        for (int i = 0; i < 60; i++) g.bits.push_back({at + any(0.3f), any(3) + V3{0, rng.in(4, 7), 0}, bright_of(PAINTS[rng.below(PAINT_COUNT)]) * 1.4f, rng.in(1.2f, 2), 2, rng.in(0.03f, 0.06f), 5});
        sound(audio::DING, at, 0.6f, 1.3f);
    } else if (q.finisher == 5) { // lightning: a crooked bolt from the sky
        V3 top = q.p + V3{rng.in(-1, 1), 9, rng.in(-1, 1)}, was = top;
        for (int k = 1; k <= 9; k++) { V3 p = mix(top, at, k / 9.f) + (k < 9 ? V3{rng.in(-0.5f, 0.5f), 0, rng.in(-0.5f, 0.5f)} : V3{}); g.beams.push_back({was, p, {1.6f, 1.9f, 3}, 0.09f, 0.35f, 0.35f}); was = p; }
        ring(q.p + V3{0, 0.05f, 0}, {0, 1, 0}, 2.4f, {1.4f, 1.8f, 3}, 0.5f); spray(at, {1.6f, 1.9f, 3}, 30, 7, 0.04f, 0.5f); sound(audio::BOOM, at, 1, 1.5f);
    } else if (q.finisher == 6) { // implode: everything rushes into a point, then a flash
        for (int i = 0; i < 40; i++) { V3 d = norm(any(1)); shard(at + d * 1.6f, d * -3.2f, bright_of(q.paint), 0.12f, 0.5f); }
        ring(at, g.cam - at, 0.4f, {2, 2, 2}, 0.5f); ring(at, g.cam - at, 2.2f, bright_of(q.paint) * 1.5f, 0.3f);
    } else if (q.finisher == 7) { // ink: a splash of black that stains the floor
        spray(at, {0.03f, 0.03f, 0.04f}, 40, 5, 0.12f, 0.9f, -0.2f);
        for (int i = 0; i < 3; i++) ring(q.p + V3{0, 0.03f, 0}, {0, 1, 0}, 0.8f + i * 0.6f, {0.15f, 0.15f, 0.2f}, 0.8f);
    } else if (q.finisher == 8) { // spiral: shards climbing a corkscrew
        for (int i = 0; i < 36; i++) { float a = i * 0.55f, y = i * 0.07f; shard(q.p + V3{cosf(a) * 0.6f, y, sinf(a) * 0.6f}, V3{-sinf(a) * 2, 3, cosf(a) * 2}, i % 2 ? bright_of(q.paint) : V3{1, 1, 1}, 0.11f, 0.4f + i * 0.02f); }
    } else { // jackpot: a fountain of coins
        for (int i = 0; i < 22; i++) g.chunks.push_back({at + any(0.2f), any(2.5f) + V3{0, rng.in(4, 7), 0}, rng.f() * 6, rng.in(-14, 14), rng.in(1.6f, 2.6f), 0.11f, paint::BRASSY, false});
        sound(audio::COINS, at, 1); sound(audio::DING, at, 0.7f, 1.5f);
    }
}
static Input my_input() {
    Input c;
    c.yaw = g.yaw; c.pitch = g.pitch;
    if (g.state != PLAY) return c;
    c.x = float(held_(A_RIGHT)) - float(held_(A_LEFT));
    c.z = float(held_(A_FORWARD)) - float(held_(A_BACK));
    c.fire = held_(A_ATTACK) || g.latch.fire;
    c.jump = held_(A_JUMP) || g.latch.jump;
    c.slide = held_(A_SLIDE) || (held_(A_DASH) && !g.w.pl[ME].ground) || g.latch.slide; // the dash key only dashes, in the air
    c.rewind = held_(A_REWIND) || g.latch.rewind;
    c.kick = held_(A_KICK) || g.latch.kick;
    c.block = held_(A_BLOCK) || g.latch.block;
    c.power = held_(A_POWER) || g.latch.power;
    return c;
}
static void tick() {
    World& w = g.w;
    for (int i = 0; i < PLAYERS; i++) g.was[i] = w.pl[i].p;
    bool mine = playing() && !testing;
    if (mine) g.in[ME] = my_input();
    if (online == GUEST) {
        guest.receive(w, now());
        if (guest.ended) { to_menu(); net_note = "The match ended."; return; }
        if (guest.map != map_now) load_map(guest.map);
        guest.coast(w); guest.press(g.in[ME], save.glove); guest.predict(w, g.in[ME]);
        for (int i = 0; i < PLAYERS; i++) { Player& p = w.pl[i]; if (!p.alive) { p.tape.clear(); continue; } p.tape.push_back({p.p, p.v, p.yaw, p.pitch, p.act_t, p.act, p.combo, p.glove, p.low, p.ground, false}); if (p.tape.size() > size_t(REWIND_BACK / TICK)) p.tape.erase(p.tape.begin()); }
        for (auto& q : w.echoes) q.at++;
        std::erase_if(w.echoes, [](const Echo& q) { return q.at >= q.tape.size(); });
        if (g.state == OVER && !w.over) { g.state = PLAY; g.state_t = 0; capture(true); }
    } else {
        if (online == HOSTING) host.receive(w, ME, map_now, now());
        for (int i = 0; i < PLAYERS; i++) if (!(i == ME && mine)) g.in[i] = w.think(i);
        if (online == HOSTING) host.fill(g.in);
        if (playing() && !mine) { g.yaw = g.in[ME].yaw; g.pitch = g.in[ME].pitch; }
        if (playing() && (!w.pl[ME].alive || w.countdown > 0)) w.pl[ME].glove = save.glove;
    }
    g.latch = {};
    Player& me = w.pl[ME];
    float y = g.was[ME].y; bool ground = me.ground && me.rewinding < 0;
    if (online != GUEST) { w.step(g.in); if (online == HOSTING) host.send(w, map_now); }
    effects_tick();
    float rise = me.p.y - y;
    if (ground && me.ground && me.rewinding < 0 && fabsf(rise) > 0.05f && fabsf(rise) < 0.7f) g.step_off -= rise; // smooths the camera on stairs
    for (size_t i = 0; i < w.events.size(); i++) { Event e = w.events[i]; react(e); }
    w.events.clear();
}
static void podium_sparks();
static void update(float real) {
    World& w = g.w;
    g.time += real; g.state_t += real; g.page_t += real; g.frame_dt = real;
    if (g.state == OVER && g.over_page == 0) podium_sparks();
    find_step(real);
    if (online == GUEST && g.state == MENU) { // waiting to be let in
        guest.knock(now()); guest.receive(w, now());
        w.events.clear();
        if (guest.full || guest.ended || guest.wrong) { bool full = guest.full, wrong = guest.wrong; leave_online(); net_note = wrong ? "Wrong password." : full ? "That match is full." : "Nobody answered at that address."; fresh_match(); w.countdown = 0; }
        else if (guest.state) { ME = guest.slot; if (guest.map != map_now) load_map(guest.map); set_fullscreen(save.full); clear_effects(); g.yaw = w.pl[ME].yaw; g.pitch = 0; g.state = PLAY; g.state_t = g.acc = 0; capture(true); }
    } else if (g.state != PAUSE || online != OFFLINE) {
        g.acc = std::min(g.acc + (g.slow > 0 ? real * 0.3f : real), 0.1f);
        while (g.acc >= TICK) { g.acc -= TICK; tick(); }
    }
    if (g.state == PLAY) {
        g.turn_x = lerpf(g.turn_x, clampf(mdx * 0.0021f * save.sens / std::max(real, 0.001f), -9, 9), ease(14, real));
        g.turn_y = lerpf(g.turn_y, clampf(mdy * 0.0021f * save.sens / std::max(real, 0.001f), -9, 9), ease(14, real));
        float sens = 0.0021f * save.sens;
        if (me_alive() || w.countdown > 0) { g.yaw = wrap(g.yaw - mdx * sens); g.pitch = clampf(g.pitch - mdy * sens, -1.5f, 1.5f); }
        g.latch.fire |= tapped(A_ATTACK); g.latch.jump |= tapped(A_JUMP); g.latch.slide |= tapped(A_SLIDE) || (tapped(A_DASH) && !g.w.pl[ME].ground);
        g.latch.rewind |= tapped(A_REWIND); g.latch.kick |= tapped(A_KICK); g.latch.block |= tapped(A_BLOCK); g.latch.power |= tapped(A_POWER);
        bool choosing = !me_alive() || w.countdown > 0;
        for (int k = 0; k < 4; k++) if (choosing && hit['1' + k]) { save.glove = k; write_save(); audio::play(audio::CLICK); }
        int c = int(ceilf(w.countdown));
        if (c < g.count && c > 0) audio::play(audio::TICK, 0.9f, 0.7f);
        g.count = c;
    }
    wheel = 0; mdx = mdy = 0;
    if (g.state == MENU && online == OFFLINE && w.over && w.over_t > 1) { fresh_match(); w.countdown = 0; }
    guest.slip = guest.slip * (1 - ease(12, real));
    float dt = g.state == PAUSE && online == OFFLINE ? 0 : g.slow > 0 ? real * 0.3f : real;
    g.slow = std::max(0.f, g.slow - real);
    auto fade = [&](float& x, float rate) { x = toward(x, 0, dt * rate); };
    fade(g.hitmark, 6); fade(g.hurt, 1.4f); fade(g.shake, 1.6f); fade(g.kill_t, 1); fade(g.pop.t, 1); fade(g.kill_pop, 4); fade(g.look_t, 1); fade(g.hit_kick, 5); fade(g.rush, 4);
    g.step_off *= 1 - ease(14, dt);
    if (dt > 0) { animate(dt); animate_hands(dt); }
    animate_stage(real);
    animate_shop(real);
    const Player& me = w.pl[ME];
    float goal = me.alive ? me.clock : 0;
    g.dial = goal > g.dial + 0.5f ? lerpf(g.dial, goal, ease(11, dt)) : goal;
    g.sepia = lerpf(g.sepia, playing() && me.rewinding >= 0 ? 1.f : 0.f, ease(18, dt));
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = w.pl[i];
        if (!p.alive || w.over) continue;
        g.key[i] += dt * (0.4f + p.clock * 0.55f);
        if (p.started && playing() && w.rule().clock && (g.tick_at[i] -= dt) <= 0) { // no clock in this mode: no ticking
            g.tick_at[i] = p.clock > WARN ? 1.f : p.clock > 4 ? 0.5f : 0.25f;
            float rate = fmodf(p.clock, 2) < 1 ? 1.f : 0.86f;
            if (i == ME) audio::play(audio::TICK, p.clock > WARN ? 0.16f : 0.5f, rate);
            else sound(audio::TICK, p.p, p.clock > WARN ? 0.5f : 1.2f, rate * 1.15f);
        }
    }
    for (auto& b : g.bits) { b.t -= dt; b.v.y -= b.grav * dt; b.v = b.v * (1 - std::min(1.f, dt * 1.5f)); b.p += b.v * dt; }
    std::erase_if(g.bits, [](const Bit& b) { return b.t <= 0; });
    for (auto& c : g.chunks) {
        c.t -= dt; c.v.y -= GRAVITY * dt; c.p += c.v * dt; c.a += c.spin * dt;
        float f = floor_under(c.p.x, c.p.z, c.p.y + 0.3f) + c.size * 0.5f;
        if (c.p.y < f) { c.p.y = f; c.v = {c.v.x * 0.6f, fabsf(c.v.y) * 0.4f, c.v.z * 0.6f}; c.spin *= 0.6f; }
    }
    std::erase_if(g.chunks, [](const Chunk& c) { return c.t <= 0; });
    effects_update(dt);
    skins_update(dt);
    for (size_t k = 0; k < g.corpses.size();) {
        Corpse& q = g.corpses[k];
        q.t -= dt; q.v.y -= GRAVITY * dt; q.p += q.v * dt; q.spin += q.rate * dt;
        float f = floor_under(q.p.x, q.p.z, q.p.y + 0.5f);
        if (q.p.y < f) { if (q.v.y < -3) sound(audio::THUD, q.p, 0.8f); q.p.y = f; q.v = {q.v.x * 0.6f, fabsf(q.v.y) * 0.4f, q.v.z * 0.6f}; }
        if (q.t > 0) { k++; continue; }
        finish(q);
        g.corpses.erase(g.corpses.begin() + k);
    }
    for (auto& b : g.beams) b.t -= dt;
    std::erase_if(g.beams, [](const Beam& b) { return b.t <= 0; });
    for (auto& q : g.ghosts) q.t -= dt;
    std::erase_if(g.ghosts, [](const Ghost& q) { return q.t <= 0; });
    for (auto& f : g.feed) f.t -= dt;
    std::erase_if(g.feed, [](const Feed& f) { return f.t <= 0; });

    audio::master = save.volume;
    audio::loop_goal[audio::ROOM] = 0.25f;
    audio::loop_goal[audio::SHOP] = in_shop() ? 0.85f * save.music : 0;
    audio::loop_goal[audio::MENU_] = !in_shop() && g.state == MENU ? 0.8f * save.music : 0;
    audio::loop_goal[audio::MUSIC] = in_shop() || g.state == MENU ? 0 : (g.state == OVER ? 0.5f : w.final_wind || w.overtime ? 0.f : 0.42f) * save.music;
    audio::loop_goal[audio::RUSH] = g.state == PLAY && (w.final_wind || w.overtime) && !w.over ? 0.6f * save.music : 0;
    audio::loop_goal[audio::AIR] = g.state == PLAY && me.alive ? clampf((len(me.v) - 9) / 9, 0, 1) * 0.55f : 0;
    audio::loop_goal[audio::TRAIN] = playing() && fabsf(w.train_x) < 60 ? 0.9f / (1 + 0.06f * len(V3{w.train_x, 1, 16} - g.cam)) : 0;
}

// --- drawing ------------------------------------------------------------------------
struct FrameData { M4 vp, lvp; float v[12][4]; };
struct Model3 { Batch station, train, cube, shop; };
static Model3 models;
static M4 view_proj, light_proj;
static int SHADOW = 0; // the shadow map's size, from Settings
constexpr float SHADOW_HALF = 40;

struct Look { V3 paint, glow; float power = 0, flash = 0, ghost = 0, hands = 0, gone = 0; V3 metal; float skin = 0; }; // gone: how far it has fallen apart; metal and skin: a glove skin's colour for bare metal, and how much
static const M4* skin;
static void put(const Prog& p, const Batch& b, const M4& m, const Look& l) {
    if (!b.count) return;
    glUniformMatrix4fv(p.M, 1, 0, m.m);
    if (p.A >= 0) { glUniform4f(p.A, l.paint.x, l.paint.y, l.paint.z, 1); glUniform4f(p.B, l.glow.x, l.glow.y, l.glow.z, l.power); glUniform4f(p.C, l.flash, l.ghost, l.hands, l.gone); }
    if (p.D >= 0) glUniform4f(p.D, l.metal.x, l.metal.y, l.metal.z, l.skin);
    if (p.bones >= 0 && skin) glUniformMatrix4fv(p.bones, BONES, 0, skin[0].m);
    glBindVertexArray(b.vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, b.verts, b.count);
}
static Look gear_look(int k, Look l, float seed);
#include "anim.h"
#include "skins.h"
// Echoes: the past selves that rewinding leaves behind.
template <class F> static void draw_echoes(F f) {
    for (auto& e : g.w.echoes) {
        if (e.at >= e.tape.size()) continue;
        const Frame_& t = e.tape[e.at];
        Body b = g.w.pl[e.who];
        b.v = t.v; b.act = t.act; b.act_t = t.act_t; b.combo = t.combo; b.glove = t.glove; b.low = t.low; b.ground = t.ground; b.rewinding = -1; b.stun = 0; b.guard = -1; b.slide = t.low && t.ground ? 1.f : 0.f; b.k = Parkour{};
        static Figure fig;
        Choice c = whole_body(b, g.time, e.at * TICK * 2.6f);
        fig.rig = sample(*c.clip, c.t);
        if (const Clip* o = fist_clip(b)) { Rig r = sample(*o, b.swing() > 0 ? b.act_t / b.swing() * o->secs : 0); for (int k = 0; k < BONES; k++) if (!is_leg(k) && k != HIPS) fig.rig.q[k] = r.q[k]; }
        Look l{tint(e.who), bright(e.who) * 0.7f}; l.ghost = 0.75f * std::min(1.f, (e.tape.size() - e.at) / 20.f);
        draw_figure(b.style, move(t.p) * rotY(t.yaw), fig, t.glove, l, false, f);
    }
}
// --- the podium after a match ----------------------------------------------------------
static std::vector<int> standings();
constexpr float PODIUM_H[3] = {0.7f, 0.45f, 0.25f}, PODIUM_IN[3] = {1.5f, 1.0f, 0.6f}, PODIUM_TIME = 6.5f; // third pops up first, the winner last
static std::vector<int> podium() { // the winner in front, then everyone by score
    auto o = standings();
    const int win = g.w.winner;
    if (win >= 0) { o.erase(std::find(o.begin(), o.end(), win)); o.insert(o.begin(), win); }
    return o;
}
static V3 podium_spot(int k) { // where 1st, 2nd and 3rd stand: 2nd on the left as you look, 3rd on the right
    V3 r = col(g.cam_b, 0); r.y = 0; r = norm(r);
    const float side = k == 0 ? 0.f : k == 1 ? -1.6f : 1.6f;
    return stage.at + r * side + V3{0, PODIUM_H[k], 0};
}
static void podium_sparks() { // a burst as each one arrives, and a big one for the winner
    static float was = 0;
    auto any = [](float a) { return V3{rng.in(-a, a), rng.in(-a, a), rng.in(-a, a)}; };
    const float t = g.state_t;
    if (t < was) was = 0;
    for (int k = std::min(2, (int)podium().size() - 1); k >= 0; k--) if (was < PODIUM_IN[k] && t >= PODIUM_IN[k]) {
        const V3 at = podium_spot(k) + V3{0, 1, 0}, c = tint(podium()[k]);
        ring(podium_spot(k) + V3{0, 0.05f, 0}, {0, 1, 0}, k ? 1.6f : 2.6f, c * 1.5f, 0.6f);
        for (int i = 0; i < (k ? 25 : 70); i++) shard(at + any(0.3f), any(k ? 3.f : 5.f) + V3{0, k ? 3.f : 6.f, 0}, bright_of(PAINTS[rng.below(PAINT_COUNT)]), rng.in(0.06f, 0.16f), rng.in(0.7f, 1.4f));
        audio::play(k ? audio::CLICK : audio::DING, k ? 0.6f : 0.8f, k ? 1.2f : 1.f);
    }
    was = t;
}
template <class F> static void moving_things(bool include_me, F f) {
    World& w = g.w;
    for (int i = 0; i < PLAYERS; i++) if (w.pl[i].alive && (i != ME || include_me) && g.state != OVER && !(g.state == MENU && len(w.pl[i].p - stage.at - V3{0, 0, arena.drop ? -1.5f : 1.5f}) < 3.4f)) {
        if (w.pl[i].cloaked()) continue; // drawn later, as a shimmer
        Look l{tint(i), bright_of(tint(i)), 0.3f}; // lit round the edges, so nobody hides in the shade
        if (w.pl[i].power_t > 0) l.power = 1.6f;
        if (w.pl[i].slow > 0) { l.glow = {0.3f, 0.6f, 1.6f}; l.power = 1.2f; }
        l.flash = std::max(0.f, 0.35f - w.pl[i].hurt_t * 4);
        if (w.pl[i].rewinding >= 0) { l.glow = tint(i); l.power = 0.6f; }
        fighter(i, where(i), w.pl[i].yaw, l, f);
    }
    if (fabsf(w.train_x) < 60 && g.state != MENU && g.state != OVER) f(models.train, move({w.train_x, 0, 16}), Look{});
    for (auto& c : g.chunks) {
        float k = std::min(1.f, c.t * 2);
        M4 m = move(c.p) * rotY(c.a * 0.7f) * rotX(c.a);
        f(models.cube, m * scale(V3{1, 0.6f, 0.8f} * (c.size * k)), Look{c.c});
    }
    for (auto& q : g.corpses) {
        static Figure fig;
        float age = DYING - q.t;
        fig.rig = crossfade(sample(clip("hit"), 0), sample(clip("fall"), q.yaw), smooth(0.05f, 0.3f, age));
        Look l{q.paint, bright_of(q.paint), 0.5f, clampf(0.35f - age * 2, 0, 0.35f)};
        l.gone = smooth(0.15f, DYING, age);
        draw_figure(q.style, move(q.p) * rotY(q.yaw) * move({0, 0.9f, 0}) * rotX(0.9f * smooth(0, 0.4f, age)) * move({0, -0.9f, 0}), fig, q.glove, l, false, f);
    }
    if (g.state == OVER && g.over_page == 0) { // the podium: the top three on blocks, the winner doing their victory
        static Figure rest[3];
        const V3 PODIUM_COL[3] = {{1, 0.72f, 0.18f}, {0.72f, 0.74f, 0.8f}, {0.8f, 0.45f, 0.22f}};
        const auto top = podium();
        for (int k = 0; k < 3; k++) {
            if (k >= (int)top.size()) break;
            const int who = top[k]; const V3 at = podium_spot(k); const float h = PODIUM_H[k];
            Look block{PODIUM_COL[k]}; block.glow = PODIUM_COL[k] * 0.15f;
            f(models.cube, move(at - V3{0, h / 2, 0}) * scale({1.2f, h, 1.2f}), block);
            const float rise = smooth(0, 0.5f, g.state_t - PODIUM_IN[k]); // each one pops up when their card does
            if (rise <= 0) continue;
            Look l{tint(who)}; l.glow = l.paint; l.power = 0.5f;
            Figure& fig = k == 0 ? stage.fig : rest[k];
            if (k) rest[k].rig = sample(clip("idle"), g.time + k * 0.7f);
            draw_figure(w.pl[who].style, move(at - V3{0, 0.6f * (1 - rise), 0}) * rotY((arena.drop ? 0 : PI) + stage.turn), fig, w.pl[who].glove, l, false, f, w.pl[who].skin);
        }
    } else if (g.state == MENU || g.state == OVER) { // your fighter, on show
        const bool over = g.state == OVER;
        int who = over ? std::max(0, w.winner) : -1;
        Look l{over ? tint(who) : PAINTS[g.try_paint]};
        l.glow = l.paint; l.power = 0.5f;
        draw_figure(over ? w.pl[who].style : g.try_style, move(stage.at) * rotY((arena.drop ? 0 : PI) + stage.turn), stage.fig, over ? w.pl[who].glove : save.glove, l, false, f, over ? w.pl[who].skin : save.skin);
    }
    if (!arena.train) return;
    // The station clock shows how much of the match is left
    float a = -TAU * clampf(w.left / w.rule().secs, 0, 1) * (w.rule().secs / 3600.f) * 12, b = -TAU * fmodf(std::max(w.left, 0.f), 60) / 60;
    M4 face = move({0, 9.2f, -21.6f});
    f(models.cube, face * rotZ(a) * move({0, 1.0f, 0}) * scale({0.28f, 2.2f, 0.06f}), Look{paint::INK});
    f(models.cube, face * rotZ(b) * move({0, 1.4f, 0.06f}) * scale({0.12f, 3.2f, 0.06f}), Look{paint::RED});
}
static void full_screen(const Prog& p, GLuint fbo, int w, int h, GLuint tex, float x, float y, float z, float q) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glUseProgram(p.id);
    glUniform4f(p.A, x, y, z, q);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    glBindVertexArray(vao_empty);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
struct FxVtx { V3 p; float r, g, b, a, u, v; };
static std::vector<FxVtx> fx;
static void fx_quad(V3 p, V3 x, V3 y, V3 c, float a, float u = 1) {
    const float q[6][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}};
    for (auto& k : q) fx.push_back({p + x * k[0] + y * k[1], c.x, c.y, c.z, a, k[0] * u, k[1]});
}
static void fx_tri(V3 a, V3 b, V3 c, V3 k, float alpha) { for (V3 p : {a, b, c}) fx.push_back({p, k.x, k.y, k.z, alpha, 2, 2}); } // hard-edged
static void streak(V3 a, V3 b, float w, V3 c, float alpha) {
    V3 d = b - a, s = cross(d, a - g.cam);
    if (dot(s, s) < 1e-9f) return;
    fx_quad((a + b) * 0.5f, d * 0.5f, norm(s) * w, c, alpha, 0.25f);
}
#include "effects_draw.h"
static void shop_effects();
static void flush_fx() {
    if (fx.empty()) return;
    glUseProgram(p_fx.id);
    glBindVertexArray(vao_fx);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_fx);
    glBufferData(GL_ARRAY_BUFFER, fx.size() * sizeof(FxVtx), fx.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (int)fx.size());
    fx.clear();
}
static void upload_frame(const M4& vp, const M4& lvp, V3 cam, const M4& basis, float tx, float ty) {
    FrameData fd;
    fd.vp = vp; fd.lvp = lvp;
    auto set = [&](int i, V3 a, float w) { fd.v[i][0] = a.x; fd.v[i][1] = a.y; fd.v[i][2] = a.z; fd.v[i][3] = w; };
    set(0, cam, g.time); set(1, col(basis, 0), tx); set(2, col(basis, 1), ty); set(3, col(basis, 2) * -1.f, 0);
    const Sky& k = sky_now();
    set(4, k.top, 0); set(5, k.horizon, 0); set(6, k.light, 0); set(7, k.sun, 0);
    set(8, k.ambient, 0); set(9, k.bounce, 0); set(10, {1.f / SHADOW, SHADOW_HALF * 2 / SHADOW * 2.5f, 0}, k.fog); set(11, k.lamp, 0);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fd, &fd, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
}
#include "pictures.h"
static void size_shadow() { // bigger is sharper, and slower. Off keeps a small one, left empty: everything lit
    const int want = 512 << std::max(1, save.shadows); // low 1024, medium 2048, high 4096
    if (want == SHADOW) return;
    SHADOW = want;
    if (!shadow_tex) { glGenTextures(1, &shadow_tex); glGenFramebuffers(1, &shadow_fbo); }
    glBindTexture(GL_TEXTURE_2D, shadow_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW, SHADOW, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR);
    for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_COMPARE_MODE_, GL_COMPARE_REF_);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadow_tex, 0);
    glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
static void draw_scene() {
    size_targets(); size_shadow();
    if (g.state != PLAY) draw_icons();
    const Player& me = g.w.pl[ME];
    upload_frame(view_proj, light_proj, g.cam, g.cam_b, g.tanx, g.tany);

    glActiveTexture(GL_TEXTURE0 + 3); glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, shadow_fbo);
    glViewport(0, 0, SHADOW, SHADOW);
    glDepthMask(1); glEnable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(p_depth.id);
    auto cast = [&](const Batch& b, const M4& m, const Look& l) { put(p_depth, b, m, l); };
    if (!save.shadows) {} else if (in_shop()) draw_shop(cast); else { cast(models.station, M4{}, {}); moving_things(true, cast); }

    glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
    glViewport(0, 0, rw, rh);
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(p_sky.id);
    glBindVertexArray(vao_empty);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0 + 3); glBindTexture(GL_TEXTURE_2D, shadow_tex);
    glUseProgram(p_solid.id);
    auto show = [&](const Batch& b, const M4& m, const Look& l) { put(p_solid, b, m, l); };
    if (in_shop()) draw_shop(show); else { show(models.station, M4{}, {}); moving_things(!me_alive(), show); }
    if (me_alive()) { // your own legs, when you look down or slide
        V3 ahead{-sinf(g.yaw), 0, -cosf(g.yaw)};
        fighter(ME, where(ME) + ahead * (me.slide > 0 ? 0.45f : me.act == KICKING ? 0.35f : -0.2f) + V3{0, me.slide > 0 ? 0.2f : me.act == KICKING ? 0.35f : 0, 0}, g.yaw, Look{tint(ME)}, show, true);
    }
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); glDepthMask(0);
    for (int i = 0; i < PLAYERS; i++) if (g.w.pl[i].alive && g.w.pl[i].cloaked() && (i != ME || !me_alive())) { Look l{tint(i), bright(i) * 0.25f}; l.ghost = 0.22f; fighter(i, where(i), g.w.pl[i].yaw, l, show); }
    draw_echoes(show);
    for (auto& q : g.ghosts) if (q.who != ME || !me_alive()) { Look l{tint(q.who), tint(q.who) * 0.8f + V3{0.3f, 0.2f, 0.05f}}; l.ghost = clampf(q.t * 4, 0, 1); fighter(q.who, q.p, q.yaw, l, show); }
    glDisable(GL_CULL_FACE);

    V3 r = col(g.cam_b, 0), u = col(g.cam_b, 1);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& q : g.bits) if (q.grav < 0) { float f = q.t / q.life, s = q.size * (1.6f - f * 0.8f); fx_quad(q.p, r * s, u * s, q.c, 0.5f * f); }
    flush_fx();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (auto& q : g.bits) if (q.grav >= 0) { float f = q.t / q.life; fx_quad(q.p, r * (q.size * f), u * (q.size * f), q.c, f); }
    for (auto& q : g.beams) { float f = q.t / q.life; streak(q.a, q.b, q.w, q.c, f); }
    if (in_shop()) shop_effects(); effects_draw();
    flush_fx();
    glDepthMask(1); glDisable(GL_BLEND);
    if (me_alive() && g.w.countdown <= 0) {
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_CULL_FACE);
        glUseProgram(p_solid.id);
        hands(show);
        glDisable(GL_CULL_FACE);
    }
    glDisable(GL_DEPTH_TEST);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fbo);
    glBlitFramebuffer(0, 0, rw, rh, 0, 0, rw, rh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    auto blank = [](const Target& t) { glBindFramebuffer(GL_FRAMEBUFFER, t.fbo); glViewport(0, 0, t.w, t.h); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT); };
    const int down = save.glow ? 6 : save.sunrays ? 2 : 0; // the sun's rays start from the second blur
    for (int i = 0; i < down; i++) {
        Target& src = i ? bloom[i - 1] : hdr;
        full_screen(p_down, bloom[i].fbo, bloom[i].w, bloom[i].h, src.tex, 1.f / src.w, 1.f / src.h, i ? 0.f : 1.1f, 0);
    }
    float away = -dot(sky_now().sun, col(g.cam_b, 2)), sx = 0.5f, sy = 0.5f, power = 0;
    if (away > 0.05f) {
        sx = 0.5f + dot(sky_now().sun, r) / (away * g.tanx) * 0.5f; sy = 0.5f + dot(sky_now().sun, u) / (away * g.tany) * 0.5f;
        power = smooth(0.05f, 0.6f, away) * 0.12f;
    }
    if (save.sunrays) full_screen(p_rays, rays.fbo, rays.w, rays.h, bloom[1].tex, sx, sy, power, 0); else blank(rays);
    if (!save.glow) blank(bloom[0]);
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE);
    for (int i = 4; i >= 0 && save.glow; i--) full_screen(p_up, bloom[i].fbo, bloom[i].w, bloom[i].h, bloom[i + 1].tex, 1.f / bloom[i + 1].w, 1.f / bloom[i + 1].h, 0.9f, 0);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0 + 1); glBindTexture(GL_TEXTURE_2D, bloom[0].tex);
    glActiveTexture(GL_TEXTURE0 + 2); glBindTexture(GL_TEXTURE_2D, rays.tex);
    float low = me_alive() && g.w.rule().clock && me.clock < 4 ? 0.5f + 0.2f * sinf(g.time * 12) : 0;
    float hurt = me_alive() ? g.hurt * 0.8f + clampf((35 - me.hp) / 35, 0, 1) * 0.25f : 0;
    glUseProgram(p_final.id); glUniform4f(p_final.B, save.bright, 0, 0, 0);
    full_screen(p_final, testing ? shot.fbo : 0, W, H, hdr.tex, 0.02f + g.sepia * 1.1f, hurt, g.sepia, low);
}

#include "screens.h"

// Looking for a match: the first one on this network or at the match server, in your own league. If there isn't one, start it, and let others find you.
static void become_guest() { // the matchmaker found us a host: knock on its door as ourselves
    strcpy_s(guest.look.name, online_name().c_str());
    guest.look.style = save.style; guest.look.colour = save.paint; guest.look.trail = save.trail; guest.look.finisher = save.finisher; guest.look.glove = save.glove; guest.look.form = save.form; guest.look.aura = save.aura; guest.look.skin = save.skin;
    memcpy(guest.mine, avatar::little, sizeof guest.mine); guest.have_mine = !avatar::big.empty();
    online = GUEST; net_note = "Joining...";
}
static void find_step(float real) {
    if (searching < 0) return;
    if (g.state != MENU || online != OFFLINE) { searching = -1; return; }
    searching += real;
    // LTMs ignore leagues: anyone will do
    for (auto& it : finder.games) if (it.what.mode == match_mode() && (ltm_on || it.what.tier == best_tier()) && it.what.people < MODES[it.what.mode].seats) { std::string ip = it.ip; searching = -1; guest.close(); join_match(ip); return; }
    if (guest.seeking && guest.found(now())) { searching = -1; become_guest(); return; }
    if (searching > 5) { searching = -1; guest.close(); ranked = true; host_match(); }
}

// The first thing you see: the logo stacks itself up while the game loads behind it.
static void loading_frame(float progress) {
    if (testing) return;
    static const double start = now();
    MSG m; while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); }
    const float t = float(now() - start);
    g.time = t; VW = VH * W / H; ui.clear(); ui_dt = 1 / 60.f;
    ui_rect(0, 0, VW, VH, {0.03f, 0.03f, 0.035f, 1});
    for (int k = -4; k < 30; k++) { float sx = k * 70 + fmodf(t * 12, 70.f); ui_tri(sx, VH, sx + 26, VH, sx + 326, 0, {1, 1, 1, 0.014f}); ui_tri(sx, VH, sx + 326, 0, sx + 300, 0, {1, 1, 1, 0.014f}); }
    logo(VW / 2 - 280, VH / 2 - 110, 11, t);
    const int N = 24, done = int(progress * N);
    for (int k = 0; k < N; k++) {
        const bool on = k < done, next = k == done;
        const float lift = next ? -4 - 4 * sinf(t * 10) : 0;
        block(VW / 2 - N * 11 + k * 22, VH / 2 + 50 + lift, 16, on ? ACCENT : next ? Col{0.5f, 0.55f, 0.3f} : Col{0.15f, 0.15f, 0.17f}, on ? Col{0.42f, 0.55f, 0.06f} : Col{0.07f, 0.07f, 0.08f});
    }
    static const char* TIPS[] = {"Every kill winds your clock back up.", "Rewinding leaves an echo that repeats your hits.", "A kick breaks a block.", "Slide into someone, then click: riser.", "Today's featured mode pays half again."};
    ink(SMALL, VW / 2, VH / 2 + 100, 16, TIPS[(GetTickCount() / 60000) % 5], SOFT, 1);
    ink(SMALL, VW / 2, VH - 64, 13, progress < 1 ? "Loading" : "Ready", fade(WHITE, 0.45f + 0.25f * sinf(t * 4)), 1);
    flush_ui();
    SwapBuffers(dc);
}
static void load_map(int map) { // TODO: the old map's mesh stays on the graphics card (a few MB), free it if there are ever many maps
    build_arena(map);
    if (testing && !p_ui.id) return;
    Mesh station = make_station();
    models.station = make_batch(station);
}
static void setup_graphics() {
    p_sky = make_prog(SKY_VS, SKY_FS); p_solid = make_prog(SOLID_VS, SOLID_FS); p_depth = make_prog(DEPTH_VS, DEPTH_FS); p_fx = make_prog(FX_VS, FX_FS);
    p_down = make_prog(POST_VS, DOWN_FS); p_up = make_prog(POST_VS, UP_FS); p_rays = make_prog(POST_VS, RAYS_FS); p_final = make_prog(POST_VS, FINAL_FS); p_ui = make_prog(UI_VS, UI_FS);
    glGenBuffers(1, &ubo);
    glGenVertexArrays(1, &vao_empty);
    auto stream = [](GLuint& vao, GLuint& vbo, int stride, std::initializer_list<int> sizes) {
        glGenVertexArrays(1, &vao); glBindVertexArray(vao);
        glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        int i = 0, off = 0;
        for (int n : sizes) { glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, GL_FLOAT, 0, stride, (void*)(size_t)off); i++; off += n * 4; }
    };
    stream(vao_fx, vbo_fx, sizeof(FxVtx), {3, 4, 2});
    stream(vao_ui, vbo_ui, sizeof(UiVtx), {2, 2, 4});
    make_fonts();
    loading_frame(0.1f);
    load_art();
    loading_frame(0.45f);
    Mesh train = make_train(), cube;
    slab(cube, V3{}, {0.5f, 0.5f, 0.5f}, PAINT, ENAMEL);
    models.train = make_batch(train); models.cube = make_batch(cube);
    Mesh room = make_shop(); models.shop = make_batch(room);
    loading_frame(0.6f);
    glBindVertexArray(0);
    size_shadow();
}

#include "selftest.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
    int argc; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc > 2 && !wcscmp(argv[1], L"--test")) {
        testing = true;
        char d[MAX_PATH]; WideCharToMultiByte(CP_ACP, 0, argv[2], -1, d, MAX_PATH, nullptr, nullptr);
        test_dir = d;
        rng = Rng(5);
    }
    if (argc > 1 && !wcscmp(argv[1], L"--lobby")) { // the matchmaker
        net::Lobby lobby;
        if (!lobby.sock.open(net::LOBBY_PORT, false)) fatal("The matchmaker could not start. Is one already running?");
        AllocConsole(); FILE* out; freopen_s(&out, "CONOUT$", "w", stdout);
        printf("Rewinders matchmaker. Players type this PC's address into Online, Match server.\nUDP port %d. Close this window to stop.\n", net::LOBBY_PORT);
        for (size_t had = 0;; Sleep(5)) { lobby.step(now()); if (lobby.rows.size() != had) { had = lobby.rows.size(); printf("%zu open matches\n", had); } }
    }
    steam::start(); // started from Steam: your Steam account is your account
    account = steam::on ? "steam_" + std::to_string(steam::id % 100000000000ull) : testing ? "tester" : accounts::remembered(); // otherwise: whoever signed in here last, unless they logged out
    if (!testing && !accounts::claim(account)) { account.clear(); login_error = "That account is already playing in another window."; }
    load_save();
    if (steam::on) save.name = clean_name(steam::name, "Player");
    build_arena(save.map);
    open_window(save.full != 0);
    if (testing) { W = 1600; H = 900; }
    setup_graphics();
    load_map(save.map);
    if (testing) return self_test();
    // Tapping Shift to slide must not pop up the Sticky Keys question
    STICKYKEYS sticky{sizeof sticky}, quiet;
    SystemParametersInfo(SPI_GETSTICKYKEYS, sizeof sticky, &sticky, 0);
    quiet = sticky;
    if (!(quiet.dwFlags & SKF_STICKYKEYSON)) { quiet.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY); SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof quiet, &quiet, 0); }
    loading_frame(0.7f);
    if (save.own_music) { audio::load_mine(music_dir()); audio::use_mine = true; }
    audio::start();
    draw_icons(); // every menu picture, drawn once now so the menus open instantly
    for (double begun = now(); running && (!audio::ready || now() - begun < 1.4); ) loading_frame(0.8f + 0.2f * std::min(1.f, float(now() - begun) / 1.4f) * (audio::ready ? 1.f : 0.9f));
    loading_frame(1);
    avatar::load_mine(); friends::load();
    to_menu();
    timeBeginPeriod(1); // so Sleep(1) in the frame limit sleeps 1 ms, not 15
    double last = now();
    while (running) {
        MSG m;
        while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessage(&m); }
        if (IsIconic(wnd)) { Sleep(30); last = now(); lost_focus = false; continue; }
        if ((hit[VK_ESCAPE] || lost_focus) && g.state == PLAY) { g.state = PAUSE; write_save(); capture(false); }
        else if (hit[VK_ESCAPE] && g.state == PAUSE && listen_act < 0) { g.state = PLAY; capture(true); } // Esc while choosing a key only stops choosing
        lost_focus = false;
        if (hit[VK_F11] || (hit[VK_RETURN] && keys[VK_MENU])) { toggle_fullscreen(); hit[VK_RETURN] = false; }
        double t = now();
        float dt = clampf(float(t - last), 0.0002f, 0.05f);
        last = t;
        steam::tick();
        for (int i = 0; i < PLAYERS; i++) if (net::pic_new[i]) { net::pic_new[i] = false; if (save.pics && !save.streamer) avatar::put_little(i, net::pics[i]); } // pictures from other players
        update(dt);
        set_camera(dt);
        draw_scene();
        draw_ui(dt);
        memset(hit, 0, sizeof hit);
        mouse_hit = false;
        typed.clear();
        SwapBuffers(dc);
        if (!save.vsync && save.cap) for (const double next = t + 1.0 / FRAME_CAPS[save.cap]; now() < next; ) if (next - now() > 0.002) Sleep(1); // frame limit: sleep most of the wait, then spin the last bit
    }
    leave_online();
    capture(false);
    write_save();
    SystemParametersInfo(SPI_SETSTICKYKEYS, sizeof sticky, &sticky, 0);
    audio::stop();
    steam::stop();
    ExitProcess(0);
}
