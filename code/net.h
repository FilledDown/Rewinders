// Online play. One player's PC runs the match. Everyone else sends it only the buttons they press, and it sends back what
// happened, so no player can claim a kill, a clock or a score. Packets are UDP: some get lost, and nothing here minds.
#pragma once
#include "sim.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <deque>
#pragma comment(lib, "ws2_32.lib")

namespace net {
constexpr uint32_t MAGIC = 0x52574E06; // change the last digits whenever a packet changes shape
constexpr int PORT = 27020, LOBBY_PORT = 27021, TICKS_PER_STATE = 2, KEEP = 12, EVENTS = 24;
constexpr double GONE = 8; // seconds of silence before someone counts as disconnected
enum { HELLO, WELCOME, FULL, INPUTS, STATE, EVENTS_, BYE, LOOK, HERE, OPEN, FIND, FOUND, WRONG, ASK, ROOMS, PICK, PIC };

struct Head { uint32_t magic = MAGIC, kind = 0; };
struct Look_ { int style = 0, colour = 0, trail = 0, finisher = 0, glove = 0, form = 0, aura = 0, skin = 0; char name[16] = ""; };
struct Hello : Head { Look_ look; uint32_t key = 0; }; // key: the room's password, scrambled
struct Welcome : Head { int slot = 0; };
struct Press { float x, z, yaw, pitch; uint32_t buttons; };
struct Inputs : Head { uint32_t newest = 0; int glove = 0; Press in[KEEP]; };
struct State : Head { uint32_t id = 0, acked = 0; int map = 0; Match match; Body body[PLAYERS]; };
struct Events : Head { uint32_t first = 0; int count = 0; Event e[EVENTS]; };
struct Here : Head { char name[16] = ""; int mode = 0, map = 0, people = 0, tier = -1; char room[24] = ""; uint8_t locked = 0, findable = 1; }; // tier: which league, or -1 for a room between friends
struct Ask : Head { char who[16] = ""; };
constexpr int PIC_BYTES = 32 * 32 * 3;
struct Pic : Head { int slot = 0; uint8_t px[PIC_BYTES]; }; // a profile picture, 32 by 32
inline uint8_t pics[PLAYERS][PIC_BYTES]; inline bool pic_new[PLAYERS]; // pictures that have arrived, waiting to go on screen       // rooms hosted by someone with this name
struct Pick : Head { uint32_t ip = 0, port = 0; }; // take me to this room, and tell its router I'm coming
struct Rooms : Head { int count = 0; struct { Here what; uint32_t ip, port; } r[8]; };
// A password never travels as itself: both ends scramble it with the room's name first.
inline uint32_t room_key(const std::string& password, const char* room) {
    if (password.empty()) return 0;
    uint32_t h = 2166136261u;
    for (const char* s : {room, "/rewinders/", password.c_str()}) for (; *s; s++) { h ^= (uint8_t)*s; h *= 16777619u; }
    return h ? h : 1;
}
inline bool same_name(const char* a, const char* b) { for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false; return !*a && !*b; }
inline void clean_room(char* r, size_t room) { r[room - 1] = 0; for (char* c = r; *c; c++) if (!name_char(*c) && *c != ' ' && *c != '\'') *c = ' '; }
struct Find : Head { int tier = 0, mode = 0; }; // tier -2: any league (limited-time modes)
struct Found : Head { uint32_t ip = 0, port = 0; };

inline float sane(float v, float lo, float hi) { return std::isfinite(v) ? clampf(v, lo, hi) : 0; }
inline Press pack(const Input& c) { return {c.x, c.z, c.yaw, c.pitch, uint32_t(int(c.fire) | int(c.jump) << 1 | int(c.slide) << 2 | int(c.rewind) << 3 | int(c.kick) << 4 | int(c.block) << 5 | int(c.power) << 6)}; }
inline Input unpack(const Press& p) {
    Input c;
    c.x = sane(p.x, -1, 1); c.z = sane(p.z, -1, 1); c.yaw = sane(p.yaw, -100, 100); c.pitch = sane(p.pitch, -1.5f, 1.5f);
    c.fire = p.buttons & 1; c.jump = p.buttons >> 1 & 1; c.slide = p.buttons >> 2 & 1; c.rewind = p.buttons >> 3 & 1; c.kick = p.buttons >> 4 & 1; c.block = p.buttons >> 5 & 1; c.power = p.buttons >> 6 & 1;
    return c;
}
inline Look_ sane(Look_ l) {
    l.style = std::clamp(l.style, 0, FIGHTER_COUNT - 1); l.colour = std::clamp(l.colour, 0, 11); l.trail = std::clamp(l.trail, 0, TRAIL_COUNT - 1); l.finisher = std::clamp(l.finisher, 0, FINISHER_COUNT - 1); l.glove = std::clamp(l.glove, 0, 3); l.form = std::clamp(l.form, 0, STYLE_COUNT - 1); l.aura = std::clamp(l.aura, 0, AURA_COUNT - 1); l.skin = std::clamp(l.skin, 0, SKIN_COUNT - 1);
    clean_name(l.name, sizeof l.name, "Player"); // letters, digits, _ and - only, and nothing rude
    return l;
}

struct Socket {
    SOCKET s = INVALID_SOCKET;
    float lose = 0; // tests only: the share of packets to throw away
    Rng dice{3};
    bool open(int port, bool local) { // port 0: any
        static bool started = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
        if (!started) return false;
        s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET) return false;
        u_long yes = 1; BOOL on = TRUE; int room = 1 << 20;
        ioctlsocket(s, FIONBIO, &yes); // never wait
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, (char*)&on, sizeof on); setsockopt(s, SOL_SOCKET, SO_RCVBUF, (char*)&room, sizeof room);
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = htonl(local ? INADDR_LOOPBACK : INADDR_ANY);
        if (bind(s, (sockaddr*)&a, sizeof a)) { close(); return false; }
        return true;
    }
    void close() { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; }
    template <class T> void send(T& t, uint32_t kind, const sockaddr_in& to) { t.kind = kind; if (dice.f() >= lose) sendto(s, (const char*)&t, sizeof t, 0, (const sockaddr*)&to, sizeof to); }
    int get(char* buf, int room, sockaddr_in& from) { // 0 when there is nothing left
        for (int tries = 0; tries < 64; tries++) {
            int l = sizeof from, n = recvfrom(s, buf, room, 0, (sockaddr*)&from, &l);
            if (n >= (int)sizeof(Head) && ((Head*)buf)->magic == MAGIC) return n;
            if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK) return 0;
        }
        return 0;
    }
};
inline bool same(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port; }
alignas(16) inline char buffer[65536]; // as big as a UDP packet can be: the match state outgrew 8 KB once, and guests silently stopped hearing it
static_assert(sizeof(State) < 8192 && sizeof(Events) < 8192);
template <class T> inline const T* as(int n) { return n == (int)sizeof(T) ? (const T*)buffer : nullptr; } // only if it is exactly the right size

// --- the one running the match -----------------------------------------------------
struct Host {
    struct Peer { sockaddr_in at; int slot; Look_ look; uint32_t newest = 0, used = 0; Press ring[64] = {}; Input last; double heard = 0; bool pic = false; };
    uint8_t mine[PIC_BYTES] = {}; bool have_mine = false; uint32_t pic_turn = 0; // the host's own picture, and whose picture goes out next
    Socket sock;
    std::vector<Peer> peers;
    std::deque<Event> recent;
    uint32_t events = 0, states = 0;
    char name[16] = "", room[24] = "";
    int tier = -1;
    uint32_t key = 0; bool findable = true; // key: the password, scrambled; 0 for none
    sockaddr_in lobby{}; double told = -9;
    bool open(bool local = false) { tier = -1; lobby = {}; return sock.open(PORT, local); }
    void list(const char* server, int tier_) { tier = tier_; lobby.sin_family = AF_INET; lobby.sin_port = htons(LOBBY_PORT); if (inet_pton(AF_INET, server, &lobby.sin_addr) != 1) lobby = {}; } // asks the matchmaker to send players here
    Here about(int mode, int map) const { Here h; strcpy_s(h.name, name); strcpy_s(h.room, room); h.mode = mode; h.map = map; h.people = 1 + (int)peers.size(); h.tier = tier; h.locked = key != 0; h.findable = findable; return h; }
    void close() { Head bye; for (auto& p : peers) sock.send(bye, BYE, p.at); sock.close(); peers.clear(); }
    bool taken(int slot) const { for (auto& p : peers) if (p.slot == slot) return true; return false; }
    void dress(World& w) { // after a match begins, puts everyone's name and looks back
        for (auto& p : peers) { Player& q = w.pl[p.slot]; q.style = p.look.style; q.colour = p.look.colour; q.trail = p.look.trail; q.finisher = p.look.finisher; q.glove = p.look.glove; q.form = p.look.form; q.aura = p.look.aura; q.skin = p.look.skin; q.person = true; strcpy_s(q.name, p.look.name); }
    }
    void leave(World& w, size_t k) { w.pl[peers[k].slot].person = false; strcpy_s(w.pl[peers[k].slot].name, "Bot"); peers.erase(peers.begin() + k); } // a bot takes over
    void receive(World& w, int me, int map, double now) {
        sockaddr_in from;
        if (lobby.sin_port && now - told > 2) { told = now; Here h = about(w.mode, map); sock.send(h, OPEN, lobby); }
        while (int n = sock.get(buffer, sizeof buffer, from)) {
            uint32_t kind = ((Head*)buffer)->kind;
            if (auto* f = as<Found>(n); f && kind == FOUND && lobby.sin_port && same(from, lobby)) { sockaddr_in to{}; to.sin_family = AF_INET; to.sin_addr.s_addr = f->ip; to.sin_port = (u_short)f->port; Head hi; for (int i = 0; i < 3; i++) sock.send(hi, HERE, to); continue; } // opens our router to someone on their way
            Peer* who = nullptr;
            for (auto& p : peers) if (same(p.at, from)) who = &p;
            if (who) who->heard = now;
            if (kind == LOOK) { Here h = about(w.mode, map); sock.send(h, HERE, from); }
            else if (auto* h = as<Hello>(n); h && kind == HELLO) {
                if (!who && key && h->key != key) { Head no; sock.send(no, WRONG, from); continue; } // wrong password: not let in
                if (!who) {
                    int slot = -1;
                    for (int i = w.rule().seats - 1; i >= 0; i--) if (i != me && !taken(i)) slot = i; // only real seats: in a 1v1 that's one
                    if (slot < 0) { Head full; sock.send(full, FULL, from); continue; }
                    peers.push_back({from, slot, sane(h->look)});
                    who = &peers.back(); who->heard = now;
                    dress(w);
                }
                Welcome wel; wel.slot = who->slot; sock.send(wel, WELCOME, from);
            } else if (auto* q = as<Inputs>(n); q && who && kind == INPUTS) {
                if (q->newest > who->newest && q->newest < who->newest + 10000) {
                    for (int i = 0; i < KEEP; i++) { uint32_t id = q->newest - KEEP + 1 + i; if (int32_t(id) > 0 && id > who->newest) who->ring[id % 64] = q->in[i]; }
                    if (q->newest - who->used > 40) who->used = q->newest - 3;
                    who->newest = q->newest;
                }
                who->look.glove = std::clamp(q->glove, 0, 3);
                Player& p = w.pl[who->slot];
                if (!p.alive || w.countdown > 0) p.glove = who->look.glove;
            } else if (auto* q = as<Pic>(n); q && who && kind == PIC) { memcpy(pics[who->slot], q->px, PIC_BYTES); pic_new[who->slot] = true; who->pic = true; } // only ever into their own slot
            else if (kind == BYE && who) leave(w, size_t(who - peers.data()));
        }
        for (size_t k = 0; k < peers.size();) if (now - peers[k].heard > GONE) leave(w, k); else k++;
    }
    void fill(Input* in) { // one press per tick each; if someone's are late, their last one carries on
        for (auto& p : peers) {
            if (p.used < p.newest) { if (p.newest - p.used > 8) p.used = p.newest - 4; p.used++; p.last = unpack(p.ring[p.used % 64]); }
            in[p.slot] = p.last;
        }
    }
    void send(const World& w, int map) { // call right after each step, before the events are cleared
        for (auto& e : w.events) { recent.push_back(e); events++; if (recent.size() > EVENTS) recent.pop_front(); }
        if (++states % TICKS_PER_STATE) return;
        static State st;
        st.id = states; st.map = map; st.match = w;
        for (int i = 0; i < PLAYERS; i++) st.body[i] = w.pl[i];
        Events ev; ev.count = (int)recent.size(); ev.first = events - (uint32_t)recent.size() + 1;
        for (int i = 0; i < ev.count; i++) ev.e[i] = recent[i];
        for (auto& p : peers) { st.acked = p.used; sock.send(st, STATE, p.at); sock.send(ev, EVENTS_, p.at); }
        if (states % 30 == 0 && !peers.empty()) { // twice a second, one picture goes round to everyone
            static Pic pic; const uint32_t k = pic_turn++ % (peers.size() + 1);
            if (k == peers.size()) { if (!have_mine) return; pic.slot = host_slot; memcpy(pic.px, mine, PIC_BYTES); }
            else { if (!peers[k].pic) return; pic.slot = peers[k].slot; memcpy(pic.px, pics[peers[k].slot], PIC_BYTES); }
            for (auto& p : peers) sock.send(pic, PIC, p.at);
        }
    }
    int host_slot = 0;
};

static_assert(sizeof(State) < 60000 && sizeof(Rooms) < 60000, "a packet is too big for UDP");
// --- everyone else --------------------------------------------------------------------
struct Client {
    Socket sock;
    sockaddr_in host{};
    Look_ look;
    int slot = -1, map = 0;
    bool full = false, ended = false, wrong = false;
    uint32_t key = 0; // the password for the room you're knocking on, scrambled
    uint8_t mine[PIC_BYTES] = {}; bool have_mine = false; double pic_sent = -9;
    uint32_t seq = 0, state = 0, event = 0;
    Input sent[128];
    double heard = 0, asked = 0;
    V3 slip; // how far the last correction moved you, so the picture can glide there
    bool open(const char* ip, double now, bool local = false) {
        *this = Client{};
        host.sin_family = AF_INET; host.sin_port = htons(PORT);
        if (inet_pton(AF_INET, ip, &host.sin_addr) != 1) return false;
        heard = now;
        return sock.open(0, local);
    }
    // Asking the matchmaker for a match. The same socket then joins it, so routers let the answer through.
    bool seeking = false;
    int tier = 0, mode = 0;
    void seek(const char* server, int tier_, double now, bool local = false, int mode_ = 0) { close(); if (!open(server, now, local)) return; host.sin_port = htons(LOBBY_PORT); seeking = true; tier = tier_; mode = mode_; }
    bool found(double now) { // true once the matchmaker has sent us somewhere
        if (now - asked > 1 && tier != -1) { asked = now; Find f; f.tier = tier; f.mode = mode; sock.send(f, FIND, host); } // tier -1: a room we picked, already asked for
        sockaddr_in from;
        while (int n = sock.get(buffer, sizeof buffer, from)) if (auto* q = as<Found>(n); q && ((Head*)buffer)->kind == FOUND && same(from, host)) { host.sin_addr.s_addr = q->ip; host.sin_port = (u_short)q->port; seeking = false; heard = now; asked = 0; return true; }
        return false;
    }
    // Friends' rooms: ask the matchmaker which rooms someone of this name is hosting, then ask to be taken to one.
    std::vector<Rooms> answers; double asked_rooms = -9;
    void ask_rooms(const char* server, const char* who, double now) {
        close(); if (!open(server, now)) return; host.sin_port = htons(LOBBY_PORT); answers.clear();
        Ask a; strncpy_s(a.who, who, _TRUNCATE); sock.send(a, ASK, host); asked_rooms = now;
    }
    bool rooms_heard(std::vector<std::pair<Here, sockaddr_in>>& out) { // collects answers; true if any came
        sockaddr_in from; bool any = false;
        while (int n = sock.get(buffer, sizeof buffer, from)) if (auto* q = as<Rooms>(n); q && ((Head*)buffer)->kind == ROOMS && same(from, host)) {
            for (int i = 0; i < std::clamp(q->count, 0, 8); i++) { Here h = q->r[i].what; h.name[15] = 0; clean_name(h.name, sizeof h.name, "Someone"); clean_room(h.room, sizeof h.room); h.mode = std::clamp(h.mode, 0, MODE_COUNT - 1); h.map = std::clamp(h.map, 0, MAP_COUNT - 1); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = q->r[i].ip; a.sin_port = (u_short)q->r[i].port; out.push_back({h, a}); any = true; }
        }
        return any;
    }
    void pick_room(const sockaddr_in& room, double now) { tier = -1; Pick p; p.ip = room.sin_addr.s_addr; p.port = room.sin_port; sock.send(p, PICK, host); seeking = true; asked = now; } // then found() takes us there
    void close() { seeking = false; Head bye; if (slot >= 0) sock.send(bye, BYE, host); sock.close(); slot = -1; }
    void knock(double now) { if (slot < 0 && now - asked > 0.4) { asked = now; Hello h; h.look = look; h.key = key; sock.send(h, HELLO, host); } }
    void press(const Input& c, int glove) {
        sent[++seq % 128] = c;
        Inputs q; q.newest = seq; q.glove = glove;
        for (int i = 0; i < KEEP; i++) { uint32_t id = seq - KEEP + 1 + i; q.in[i] = pack(int32_t(id) > 0 ? sent[id % 128] : Input{}); }
        sock.send(q, INPUTS, host);
    }
    // Your own moves come from here, at once. The host has the last word.
    void predict(World& w, const Input& c) {
        Player& p = w.pl[slot];
        size_t n = w.events.size();
        if (!p.alive || w.countdown > 0) { p.yaw = c.yaw; p.pitch = c.pitch; p.was = c; return; }
        w.act(slot, c);
        w.harms.clear();
        std::erase_if(w.events, [&, k = size_t(0)](const Event& e) mutable { return k++ >= n && !own(e); });
    }
    bool own(const Event& e) const { // events you can show without asking, because they are only about how you move
        if (e.a != slot) return false;
        switch (e.type) { case E_JUMP: case E_LAND: case E_SLIDE: case E_STEP: case E_SWING: case E_CHARGE: case E_DRY: case E_VAULT: case E_MANTLE: case E_WALL: case E_KICK: case E_ROLL: case E_HARD: case E_BOUNCE: case E_ZIP: case E_DASH: case E_LAUNCH: return true; }
        return false;
    }
    void receive(World& w, double now) {
        if (slot >= 0 && have_mine && now - pic_sent > 3) { pic_sent = now; static Pic p; p.slot = slot; memcpy(p.px, mine, PIC_BYTES); sock.send(p, PIC, host); } // yours, to the host, now and then
        sockaddr_in from;
        while (int n = sock.get(buffer, sizeof buffer, from)) {
            if (!same(from, host)) continue;
            heard = now;
            uint32_t kind = ((Head*)buffer)->kind;
            if (auto* q = as<Welcome>(n); q && kind == WELCOME && q->slot >= 0 && q->slot < PLAYERS) slot = q->slot;
            else if (kind == FULL) full = true;
            else if (kind == WRONG) wrong = true;
            else if (kind == BYE) ended = true;
            else if (auto* q = as<Pic>(n); q && kind == PIC && q->slot >= 0 && q->slot < PLAYERS && q->slot != slot) { memcpy(pics[q->slot], q->px, PIC_BYTES); pic_new[q->slot] = true; }
            else if (auto* q = as<State>(n); q && kind == STATE && slot >= 0 && q->id > state) apply(w, *q);
            else if (auto* q = as<Events>(n); q && kind == EVENTS_ && slot >= 0 && state) {
                for (int i = 0; i < std::clamp(q->count, 0, EVENTS); i++) {
                    uint32_t id = q->first + i;
                    if (id <= event) continue;
                    event = id;
                    Event e = q->e[i];
                    e.a = std::clamp(e.a, -1, PLAYERS - 1); e.b = std::clamp(e.b, -1, PLAYERS - 1); e.n = std::clamp(e.n, 0, HOWS - 1);
                    if (e.type >= 0 && e.type <= E_COUNTER && !own(e)) w.events.push_back(e);
                }
            }
        }
        if (now - heard > GONE) ended = true;
    }
    void apply(World& w, const State& s) {
        bool first = !state;
        state = s.id; map = std::clamp(s.map, 0, MAP_COUNT - 1);
        (Match&)w = s.match;
        w.mode = std::clamp(w.mode, 0, MODE_COUNT - 1); w.winner = std::clamp(w.winner, -1, PLAYERS - 1);
        V3 was = w.pl[slot].p;
        for (int i = 0; i < PLAYERS; i++) {
            Player& p = w.pl[i];
            V3 shown = p.p;
            (Body&)p = s.body[i];
            p.glove = std::clamp(p.glove, 0, 3); p.style = std::clamp(p.style, 0, FIGHTER_COUNT - 1); p.colour = std::clamp(p.colour, 0, 11); p.trail = std::clamp(p.trail, 0, TRAIL_COUNT - 1); p.finisher = std::clamp(p.finisher, 0, FINISHER_COUNT - 1); p.act = std::clamp(p.act, 0, int(PHASING)); p.form = std::clamp(p.form, 0, STYLE_COUNT - 1); p.aura = std::clamp(p.aura, 0, AURA_COUNT - 1); p.skin = std::clamp(p.skin, 0, SKIN_COUNT - 1); p.name[15] = 0; for (char* c = p.name; *c; c++) if (!name_char(*c) && *c != ' ') *c = '_';
            p.k.zip = 0;
            if (!std::isfinite(p.p.x + p.p.y + p.p.z + p.v.x + p.v.y + p.v.z)) { p.p = shown; p.v = {}; }
            if (i != slot && !first && len(shown - p.p) < 2.5f) p.p = mix(shown, p.p, 0.4f); // others glide to where they are
        }
        // Replay what you have pressed since the host last heard from you
        size_t n = w.events.size();
        Player& me = w.pl[slot];
        if (me.alive && w.countdown <= 0) for (uint32_t id = std::max(s.acked + 1, seq > 60 ? seq - 60 : 1); id <= seq; id++) { w.act(slot, sent[id % 128]); w.harms.clear(); }
        w.events.resize(n);
        V3 jump = was - me.p;
        slip = first || len(jump) > 3 ? V3{} : slip + jump;
        if (len(slip) > 3) slip = {};
    }
    void coast(World& w) { // between updates, everyone else keeps going the way they were
        w.time += TICK; w.left -= TICK;
        if (w.countdown > 0) w.countdown -= TICK;
        for (int i = 0; i < PLAYERS; i++) {
            Player& p = w.pl[i];
            if (i == slot || !p.alive) continue;
            V3 q = p.p + V3{p.v.x, p.ground ? 0 : p.v.y, p.v.z} * TICK;
            if (!blocked(q, p.tall())) p.p = q;
            p.act_t += TICK; p.since += TICK; p.hurt_t += TICK; p.k.roll_t += TICK; p.k.dash_t += TICK; p.k.kick_t += TICK; p.k.hard_t += TICK; p.k.t += TICK;
            if (p.alive && p.started && w.rule().clock) p.clock = std::max(0.f, p.clock - TICK);
            if (!p.alive) p.dead_t += TICK;
        }
        if (!w.pl[slot].alive) w.pl[slot].dead_t += TICK;
    }
};

// --- finding games on your own network ---------------------------------------------------
struct Finder {
    struct Game { char ip[32]; Here what; double heard; u_short port = 0; };
    Socket sock;
    std::vector<Game> games;
    double asked = -9;
    void look(double now) {
        if (sock.s == INVALID_SOCKET && !sock.open(0, false)) return;
        if (now - asked > 1) { asked = now; Head h; sockaddr_in all{}; all.sin_family = AF_INET; all.sin_port = htons(PORT); all.sin_addr.s_addr = INADDR_BROADCAST; sock.send(h, LOOK, all); }
        sockaddr_in from;
        while (int n = sock.get(buffer, sizeof buffer, from)) if (auto* q = as<Here>(n); q && ((Head*)buffer)->kind == HERE) {
            Game it{}; it.what = *q; clean_name(it.what.name, sizeof it.what.name, "Someone"); clean_room(it.what.room, sizeof it.what.room); it.port = from.sin_port; it.what.mode = std::clamp(it.what.mode, 0, MODE_COUNT - 1); it.what.map = std::clamp(it.what.map, 0, MAP_COUNT - 1); it.heard = now;
            inet_ntop(AF_INET, &from.sin_addr, it.ip, sizeof it.ip);
            bool known = false;
            for (auto& g_ : games) if (!strcmp(g_.ip, it.ip)) { g_ = it; known = true; }
            if (!known) games.push_back(it);
        }
        std::erase_if(games, [&](const Game& g_) { return now - g_.heard > 4; });
    }
    void close() { sock.close(); games.clear(); }
};
// --- the matchmaker --------------------------------------------------------------------
// Runs on one PC that everyone can reach ("Rewinders.exe --lobby"). Matches list themselves here by league, and players
// are sent to one in their own league. It never sees a fight, only who is open for one.
struct Lobby {
    struct Row { sockaddr_in at; Here what; double heard; };
    Socket sock;
    std::vector<Row> rows;
    void step(double now) {
        sockaddr_in from;
        while (int n = sock.get(buffer, sizeof buffer, from)) {
            uint32_t kind = ((Head*)buffer)->kind;
            if (auto* h = as<Here>(n); h && kind == OPEN) {
                Row* row = nullptr;
                for (auto& r : rows) if (same(r.at, from)) row = &r;
                if (!row && rows.size() < 2000) { rows.push_back({from}); row = &rows.back(); }
                if (row) { row->what = *h; row->heard = now; row->what.name[15] = 0; row->what.room[23] = 0; }
            } else if (auto* q = as<Ask>(n); q && kind == ASK) { // rooms by a friend's name; only rooms that agreed to be found
                char who[16]; memcpy(who, q->who, 15); who[15] = 0;
                Rooms out;
                for (auto& r : rows) if (r.what.tier < 0 && r.what.findable && same_name(r.what.name, who) && out.count < 8) { out.r[out.count].what = r.what; out.r[out.count].ip = r.at.sin_addr.s_addr; out.r[out.count].port = r.at.sin_port; out.count++; }
                sock.send(out, ROOMS, from);
            } else if (auto* p = as<Pick>(n); p && kind == PICK) { // introduce the two, so both routers open
                for (auto& r : rows) if (r.at.sin_addr.s_addr == p->ip && r.at.sin_port == p->port) { Found to; to.ip = r.at.sin_addr.s_addr; to.port = r.at.sin_port; sock.send(to, FOUND, from); Found knock; knock.ip = from.sin_addr.s_addr; knock.port = from.sin_port; sock.send(knock, FOUND, r.at); }
            } else if (auto* f = as<Find>(n); f && kind == FIND) {
                Row* best = nullptr; // the fullest match in your league, and never any other league
                for (auto& r : rows) if (r.what.mode == f->mode && (f->tier == -2 ? r.what.tier >= 0 : r.what.tier == f->tier) && r.what.people < MODES[std::clamp(r.what.mode, 0, MODE_COUNT - 1)].seats && (!best || r.what.people > best->what.people)) best = &r;
                if (!best) continue;
                Found to; to.ip = best->at.sin_addr.s_addr; to.port = best->at.sin_port; sock.send(to, FOUND, from);
                Found knock; knock.ip = from.sin_addr.s_addr; knock.port = from.sin_port; sock.send(knock, FOUND, best->at);
            }
        }
        std::erase_if(rows, [&](const Row& r) { return now - r.heard > 7; });
    }
};
// What friends on the same network type in. Asking which way the internet is sends nothing.
inline std::string my_address() {
    Socket probe;
    if (!probe.open(0, false)) return "unknown";
    sockaddr_in far_{}; far_.sin_family = AF_INET; far_.sin_port = htons(53); inet_pton(AF_INET, "8.8.8.8", &far_.sin_addr);
    char ip[32] = "unknown";
    sockaddr_in me{}; int l = sizeof me;
    if (!connect(probe.s, (sockaddr*)&far_, sizeof far_) && !getsockname(probe.s, (sockaddr*)&me, &l)) inet_ntop(AF_INET, &me.sin_addr, ip, sizeof ip);
    probe.close();
    return ip;
}
} // namespace net
