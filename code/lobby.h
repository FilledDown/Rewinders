// the matchmaker, plus the packets it shares with the game. no game code in here on purpose:
// this file also builds on linux for the always-on server (see server/)
#pragma once
#include <cstdint>
#include <cstring>
#include <cctype>
#include <vector>
#include <algorithm>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#endif

namespace net {
constexpr uint32_t MAGIC = 0x52574E08; // bump this whenever a packet struct changes
constexpr int PORT = 27020, LOBBY_PORT = 27021;
enum { HELLO, WELCOME, FULL, INPUTS, STATE, EVENTS_, BYE, LOOK, HERE, OPEN, FIND, FOUND, WRONG, ASK, ROOMS, PICK, PIC };

struct Head { uint32_t magic = MAGIC, kind = 0; };
// a match telling the world it's open. tier -1 = friends room, seats = how many can play in it
struct Here : Head { char name[16] = ""; int mode = 0, map = 0, people = 0, tier = -1, seats = 8; char room[24] = ""; uint8_t locked = 0, findable = 1; };
struct Ask : Head { char who[16] = ""; };
struct Pick : Head { uint32_t ip = 0, port = 0; };
struct Rooms : Head { int count = 0; struct { Here what; uint32_t ip, port; } r[8]; };
struct Find : Head { int tier = 0, mode = 0; }; // -2 = any league (LTMs)
struct Found : Head { uint32_t ip = 0, port = 0; };

inline bool same_name(const char* a, const char* b) { for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false; return !*a && !*b; }
inline bool same(const sockaddr_in& a, const sockaddr_in& b) { return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port; }
alignas(16) inline char buffer[65536]; // max UDP size. state went over 8KB once and guests silently stopped getting it
template <class T> inline const T* as(int n) { return n == (int)sizeof(T) ? (const T*)buffer : nullptr; } // exact size only

// a plain non-blocking UDP socket that works on windows and linux
struct UdpSock {
#ifdef _WIN32
    SOCKET s = INVALID_SOCKET;
    bool ok() const { return s != INVALID_SOCKET; }
#else
    int s = -1;
    bool ok() const { return s >= 0; }
#endif
    bool open(int port, bool local) {
#ifdef _WIN32
        static bool started = [] { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }();
        if (!started) return false;
#endif
        s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (!ok()) return false;
#ifdef _WIN32
        u_long yes = 1; ioctlsocket(s, FIONBIO, &yes);
#else
        fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#endif
        int room = 1 << 20; setsockopt(s, SOL_SOCKET, SO_RCVBUF, (const char*)&room, sizeof room);
        sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(local ? INADDR_LOOPBACK : INADDR_ANY);
        if (bind(s, (sockaddr*)&a, sizeof a)) { close(); return false; }
        return true;
    }
    void close() {
#ifdef _WIN32
        if (ok()) closesocket(s);
        s = INVALID_SOCKET;
#else
        if (ok()) ::close(s);
        s = -1;
#endif
    }
    template <class T> void send(T& t, uint32_t kind, const sockaddr_in& to) { t.kind = kind; sendto(s, (const char*)&t, sizeof t, 0, (const sockaddr*)&to, sizeof to); }
    int get(char* buf, int room, sockaddr_in& from) {
        for (int tries = 0; tries < 64; tries++) {
#ifdef _WIN32
            int l = sizeof from;
#else
            socklen_t l = sizeof from;
#endif
            const int n = (int)recvfrom(s, buf, room, 0, (sockaddr*)&from, &l);
            if (n >= (int)sizeof(Head) && ((Head*)buf)->magic == MAGIC) return n;
            if (n < 0) return 0; // nothing left (or an error, same thing here)
        }
        return 0;
    }
};

// --- the matchmaker ---
// runs on a PC everyone can reach (the always-on server, or Rewinders.exe --lobby). hosts list themselves
// by league and mode, players get sent to one. it never sees any fighting
struct Lobby {
    struct Row { sockaddr_in at; Here what; double heard; };
    UdpSock sock;
    std::vector<Row> rows;
    void step(double now) {
        sockaddr_in from;
        while (int n = sock.get(buffer, sizeof buffer, from)) {
            const uint32_t kind = ((Head*)buffer)->kind;
            if (auto* h = as<Here>(n); h && kind == OPEN) {
                Row* row = nullptr;
                for (auto& r : rows) if (same(r.at, from)) row = &r;
                if (!row && rows.size() < 2000) { rows.push_back({from}); row = &rows.back(); }
                if (row) { row->what = *h; row->heard = now; row->what.name[15] = 0; row->what.room[23] = 0; row->what.seats = std::clamp(row->what.seats, 2, 8); }
            } else if (auto* q = as<Ask>(n); q && kind == ASK) {
                char who[16]; memcpy(who, q->who, 15); who[15] = 0;
                Rooms out;
                for (auto& r : rows) if (r.what.tier < 0 && r.what.findable && same_name(r.what.name, who) && out.count < 8) { out.r[out.count].what = r.what; out.r[out.count].ip = r.at.sin_addr.s_addr; out.r[out.count].port = r.at.sin_port; out.count++; }
                sock.send(out, ROOMS, from);
            } else if (auto* p = as<Pick>(n); p && kind == PICK) { // introduce the two so both routers open up
                for (auto& r : rows) if (r.at.sin_addr.s_addr == p->ip && r.at.sin_port == p->port) { Found to; to.ip = r.at.sin_addr.s_addr; to.port = r.at.sin_port; sock.send(to, FOUND, from); Found knock; knock.ip = from.sin_addr.s_addr; knock.port = from.sin_port; sock.send(knock, FOUND, r.at); }
            } else if (auto* f = as<Find>(n); f && kind == FIND) {
                Row* best = nullptr; // the fullest match in your league and mode, never any other league
                for (auto& r : rows) if (r.what.mode == f->mode && (f->tier == -2 ? r.what.tier >= 0 : r.what.tier == f->tier) && r.what.people < r.what.seats && (!best || r.what.people > best->what.people)) best = &r;
                if (!best) continue;
                Found to; to.ip = best->at.sin_addr.s_addr; to.port = best->at.sin_port; sock.send(to, FOUND, from);
                Found knock; knock.ip = from.sin_addr.s_addr; knock.port = from.sin_port; sock.send(knock, FOUND, best->at);
            }
        }
        rows.erase(std::remove_if(rows.begin(), rows.end(), [&](const Row& r) { return now - r.heard > 7; }), rows.end());
    }
};
} // namespace net
