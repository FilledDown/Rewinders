// the matchmaker on cloudflare (server.txt holds its https:// address, the worker is in server/cloudflare).
// cloudflare can't take UDP, so the game asks a STUN server what its own public address looks like and passes
// that on. hosts keep a websocket open, so they hear right away when someone's coming and can open their router
#pragma once
#include "updates.h"
#include <condition_variable>
#include <random>

namespace web {
struct Url { std::wstring host; INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT; bool secure = true, local = false; };
// "https://name.workers.dev" or "http://127.0.0.1:8787". false for a plain IP, which is the UDP matchmaker
inline bool parse(const std::string& s, Url& u) {
    u = {};
    size_t at;
    if (s.rfind("https://", 0) == 0) at = 8;
    else if (s.rfind("http://", 0) == 0) { at = 7; u.secure = false; u.port = INTERNET_DEFAULT_HTTP_PORT; }
    else return false;
    std::string host;
    for (; at < s.size() && s[at] != '/' && s[at] != ':'; at++) host += s[at];
    if (at < s.size() && s[at] == ':') { const int p = atoi(s.c_str() + at + 1); if (p <= 0 || p > 65535) return false; u.port = (INTERNET_PORT)p; }
    if (host.empty()) return false;
    u.host.assign(host.begin(), host.end());
    u.local = host == "127.0.0.1" || host == "localhost"; // tests: no STUN, everyone's on this PC
    return true;
}

inline std::string hex(const void* p, size_t n) {
    static const char d[] = "0123456789abcdef";
    std::string s; const uint8_t* b = (const uint8_t*)p;
    for (size_t i = 0; i < n; i++) { s += d[b[i] >> 4]; s += d[b[i] & 15]; }
    return s;
}
inline bool unhex(const std::string& s, void* p, size_t n) {
    if (s.size() != n * 2) return false;
    auto v = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    for (size_t i = 0; i < n; i++) { const int a = v(s[i * 2]), b = v(s[i * 2 + 1]); if (a < 0 || b < 0) return false; ((uint8_t*)p)[i] = uint8_t(a << 4 | b); }
    return true;
}
inline std::string escape(const std::string& s) { // for a query string
    std::string out;
    for (unsigned char c : s) if (isalnum(c)) out += (char)c; else { out += '%'; out += hex(&c, 1); }
    return out;
}
inline std::string ip(const sockaddr_in& a) { char t[32] = ""; inet_ntop(AF_INET, &a.sin_addr, t, sizeof t); return t; }
inline std::string text(const sockaddr_in& a) { return ip(a) + " " + std::to_string(ntohs(a.sin_port)); }
inline bool read_addr(const std::string& line, sockaddr_in& out) { // "203.0.113.7 27020"
    char t[32] = ""; int port = 0;
    if (sscanf_s(line.c_str(), "%31s %d", t, (unsigned)sizeof t, &port) != 2 || port < 1 || port > 65535) return false;
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port);
    if (inet_pton(AF_INET, t, &a.sin_addr) != 1) return false;
    out = a; return true;
}

// a GET on its own thread. check done, then read body ("" if it failed)
struct Job { std::atomic<bool> done{false}; std::string body; };
inline std::shared_ptr<Job> fetch(const Url& u, const std::string& path) {
    auto job = std::make_shared<Job>();
    std::thread([job, u, w = std::wstring(path.begin(), path.end())] { job->body = updates::get(u.host.c_str(), w.c_str(), u.port, u.secure); job->done = true; }).detach();
    return job;
}

// --- STUN: what our UDP socket looks like from outside ---
inline sockaddr_in stun{}; inline std::atomic<bool> stun_ready{false};
inline void find_stun() { // once, in the background, a DNS lookup can take a moment
    static std::once_flag once;
    std::call_once(once, [] { std::thread([] {
        for (const char* host : {"stun.l.google.com", "stun.cloudflare.com"}) {
            addrinfo hints{}, *res = nullptr; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
            if (getaddrinfo(host, strcmp(host, "stun.l.google.com") ? "3478" : "19302", &hints, &res) || !res) continue;
            memcpy(&stun, res->ai_addr, sizeof stun); freeaddrinfo(res); stun_ready = true; return;
        }
    }).detach(); });
}
inline void new_id(uint8_t id[12]) { static std::random_device rd; for (int i = 0; i < 12; i++) id[i] = (uint8_t)rd(); }
inline int stun_request(uint8_t out[20], const uint8_t id[12]) { const uint8_t head[8] = {0, 1, 0, 0, 0x21, 0x12, 0xA4, 0x42}; memcpy(out, head, 8); memcpy(out + 8, id, 12); return 20; }
// a binding response to our request -> the address in it. XOR-MAPPED-ADDRESS wins over plain MAPPED-ADDRESS
inline bool stun_read(const uint8_t* b, int n, const uint8_t id[12], sockaddr_in& out) {
    if (n < 20 || b[0] != 1 || b[1] != 1 || memcmp(b + 4, "\x21\x12\xA4\x42", 4) || memcmp(b + 8, id, 12)) return false;
    sockaddr_in got{}; bool xored = false;
    for (int at = 20; at + 4 <= n;) {
        const int type = b[at] << 8 | b[at + 1], size = b[at + 2] << 8 | b[at + 3];
        if (at + 4 + size > n) break;
        const uint8_t* v = b + at + 4;
        if ((type == 0x0020 || (type == 0x0001 && !xored)) && size >= 8 && v[1] == 1) {
            uint16_t port = uint16_t(v[2] << 8 | v[3]); uint32_t addr; memcpy(&addr, v + 4, 4);
            if (type == 0x0020) { port ^= 0x2112; addr ^= htonl(0x2112A442); xored = true; }
            got = {}; got.sin_family = AF_INET; got.sin_port = htons(port); got.sin_addr.s_addr = addr;
        }
        at += 4 + ((size + 3) & ~3);
    }
    if (!got.sin_port) return false;
    out = got; return true;
}

// --- the host's line to the matchmaker ---
// a websocket on its own thread. tell() what the match looks like, knocks() is who's on the way
struct HostLink {
    Url url;
    std::mutex m; std::condition_variable cv;
    bool quit = false, dead = false;
    std::string want; // "ip port <hex of Here>"
    std::vector<sockaddr_in> waiting;
    std::atomic<bool> up{false};

    static std::shared_ptr<HostLink> start(const Url& u) { auto me = std::make_shared<HostLink>(); me->url = u; std::thread([me] { me->run(); }).detach(); return me; }
    void tell(std::string line) { std::lock_guard l(m); if (line != want) { want = std::move(line); cv.notify_all(); } }
    std::vector<sockaddr_in> knocks() { std::lock_guard l(m); return std::exchange(waiting, {}); }
    void stop() { std::lock_guard l(m); quit = true; cv.notify_all(); }

    static bool say(HINTERNET w, const std::string& s) { return !WinHttpWebSocketSend(w, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE, (PVOID)s.data(), (DWORD)s.size()); }
    void read(HINTERNET w) {
        char buf[256];
        for (;;) {
            DWORD got = 0; WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
            const DWORD e = WinHttpWebSocketReceive(w, buf, sizeof buf - 1, &got, &type);
            if (e == ERROR_WINHTTP_TIMEOUT) continue;
            if (e || type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE) break;
            buf[got] = 0; sockaddr_in a;
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE && read_addr(buf, a)) { std::lock_guard l(m); if (waiting.size() < 64) waiting.push_back(a); }
        }
        std::lock_guard l(m); dead = true; cv.notify_all();
    }
    void run() {
        for (int wait = 1;; wait = std::min(wait * 2, 30)) { // reconnects if it drops, backing off up to 30s
            HINTERNET s = WinHttpOpen(L"Rewinders", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0), c = nullptr, r = nullptr, w = nullptr;
            if (s) { WinHttpSetTimeouts(s, 5000, 5000, 10000, 10000); c = WinHttpConnect(s, url.host.c_str(), url.port, 0); }
            if (c) r = WinHttpOpenRequest(c, L"GET", L"/host", nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, url.secure ? WINHTTP_FLAG_SECURE : 0);
            if (r && WinHttpSetOption(r, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0) && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) w = WinHttpWebSocketCompleteUpgrade(r, 0);
            if (r) WinHttpCloseHandle(r);
            if (w) {
                wait = 1; up = true;
                { std::lock_guard l(m); dead = false; }
                std::thread reader([this, w] { read(w); });
                std::string said;
                std::unique_lock l(m);
                while (!quit && !dead) {
                    if (!want.empty() && want != said) { const std::string line = want; l.unlock(); const bool ok = say(w, line); l.lock(); if (!ok) break; said = line; continue; }
                    if (!cv.wait_for(l, std::chrono::seconds(25), [&] { return quit || dead || (!want.empty() && want != said); })) { l.unlock(); const bool ok = say(w, "ping"); l.lock(); if (!ok) break; } // keeps it listed
                }
                l.unlock();
                WinHttpWebSocketShutdown(w, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, nullptr, 0);
                WinHttpCloseHandle(w); // also wakes the reader if it's still waiting
                reader.join();
                up = false;
            }
            if (c) WinHttpCloseHandle(c);
            if (s) WinHttpCloseHandle(s);
            std::unique_lock l(m);
            if (quit || cv.wait_for(l, std::chrono::seconds(wait), [&] { return quit; })) return;
        }
    }
};
} // namespace web
