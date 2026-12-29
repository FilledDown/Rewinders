// the matchmaker on cloudflare (server.txt holds its https:// address, the worker is in server/cloudflare).
// cloudflare can't take UDP, so the game asks a STUN server what its own public address looks like and passes
// that on. hosts keep a websocket open, so they hear right away when someone's coming and can open their router
#pragma once
#include "updates.h"
#include <condition_variable>
#include <random>
#ifndef _WIN32
#include <netdb.h>
#include <openssl/ssl.h>
#include <openssl/rand.h>
#include <sys/time.h>
#endif

namespace web {
struct Url { std::string host; int port = 443; bool secure = true, local = false; };
// "https://name.workers.dev" or "http://127.0.0.1:8787". false for a plain IP, which is the UDP matchmaker
inline bool parse(const std::string& s, Url& u) {
    u = {};
    size_t at;
    if (s.rfind("https://", 0) == 0) at = 8;
    else if (s.rfind("http://", 0) == 0) { at = 7; u.secure = false; u.port = 80; }
    else return false;
    std::string host;
    for (; at < s.size() && s[at] != '/' && s[at] != ':'; at++) host += s[at];
    if (at < s.size() && s[at] == ':') { const int p = atoi(s.c_str() + at + 1); if (p <= 0 || p > 65535) return false; u.port = p; }
    if (host.empty()) return false;
    u.host = host;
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
#ifdef _WIN32
    if (sscanf_s(line.c_str(), "%31s %d", t, (unsigned)sizeof t, &port) != 2 || port < 1 || port > 65535) return false;
#else
    if (sscanf(line.c_str(), "%31s %d", t, &port) != 2 || port < 1 || port > 65535) return false;
#endif
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons((u_short)port);
    if (inet_pton(AF_INET, t, &a.sin_addr) != 1) return false;
    out = a; return true;
}

// a GET on its own thread. check done, then read body ("" if it failed)
struct Job { std::atomic<bool> done{false}; std::string body; };
inline std::shared_ptr<Job> fetch(const Url& u, const std::string& path) {
    auto job = std::make_shared<Job>();
    std::thread([job, u, path] { job->body = updates::get(u.host, path, u.port, u.secure); job->done = true; }).detach();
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

#ifdef _WIN32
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
    void stop() { std::lock_guard l(m); quit = true; cv.notify_all(); }
    void run() {
        for (int wait = 1;; wait = std::min(wait * 2, 30)) { // reconnects if it drops, backing off up to 30s
            HINTERNET s = WinHttpOpen(L"Rewinders", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0), c = nullptr, r = nullptr, w = nullptr;
            if (s) { WinHttpSetTimeouts(s, 5000, 5000, 10000, 10000); c = WinHttpConnect(s, std::wstring(url.host.begin(), url.host.end()).c_str(), (INTERNET_PORT)url.port, 0); }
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
#else
    // linux: a small websocket client of our own over a TCP socket (tls via openssl when it's https)
    std::atomic<int> fd_cur{-1};
    SSL* ssl_cur = nullptr;
    std::mutex wm; // one writer at a time
    static bool wr(int fd, SSL* ssl, const void* data, size_t n) {
        const char* p = (const char*)data;
        while (n) {
            const int k = ssl ? SSL_write(ssl, p, (int)n) : (int)::send(fd, p, n, MSG_NOSIGNAL);
            if (k <= 0) return false;
            p += k; n -= (size_t)k;
        }
        return true;
    }
    static bool rd(int fd, SSL* ssl, void* data, size_t n) {
        char* p = (char*)data;
        while (n) {
            const int k = ssl ? SSL_read(ssl, p, (int)n) : (int)::recv(fd, p, n, 0);
            if (k <= 0) return false;
            p += k; n -= (size_t)k;
        }
        return true;
    }
    static std::string b64(const unsigned char* p, size_t n) {
        static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string o;
        for (size_t i = 0; i < n; i += 3) {
            const uint32_t v = uint32_t(p[i]) << 16 | (i + 1 < n ? uint32_t(p[i + 1]) << 8 : 0) | (i + 2 < n ? uint32_t(p[i + 2]) : 0);
            o += t[(v >> 18) & 63]; o += t[(v >> 12) & 63]; o += i + 1 < n ? t[(v >> 6) & 63] : '='; o += i + 2 < n ? t[v & 63] : '=';
        }
        return o;
    }
    static bool send_frame(int fd, SSL* ssl, uint8_t opcode, const std::string& payload) {
        std::vector<uint8_t> f;
        f.push_back(uint8_t(0x80 | opcode));
        const size_t n = payload.size();
        if (n < 126) f.push_back(uint8_t(0x80 | n));
        else if (n < 65536) { f.push_back(0x80 | 126); f.push_back(uint8_t(n >> 8)); f.push_back(uint8_t(n)); }
        else { f.push_back(0x80 | 127); for (int i = 7; i >= 0; i--) f.push_back(uint8_t(uint64_t(n) >> (i * 8))); }
        uint8_t mask[4]; if (RAND_bytes(mask, 4) != 1) for (auto& x : mask) x = uint8_t(rand());
        f.insert(f.end(), mask, mask + 4);
        for (size_t i = 0; i < n; i++) f.push_back(uint8_t(payload[i]) ^ mask[i & 3]);
        return wr(fd, ssl, f.data(), f.size());
    }
    bool say(const std::string& s) { std::lock_guard<std::mutex> lg(wm); return send_frame(fd_cur.load(), ssl_cur, 0x1, s); }
    bool pong(const std::string& s) { std::lock_guard<std::mutex> lg(wm); return send_frame(fd_cur.load(), ssl_cur, 0xA, s); }
    void read() {
        std::vector<unsigned char> msg;
        const int fd = fd_cur.load(); SSL* ssl = ssl_cur;
        for (;;) {
            uint8_t h[2];
            if (!rd(fd, ssl, h, 2)) break;
            const bool fin = (h[0] & 0x80) != 0; const uint8_t op = h[0] & 0x0F; const bool masked = (h[1] & 0x80) != 0;
            uint64_t len = h[1] & 0x7F;
            if (len == 126) { uint8_t e[2]; if (!rd(fd, ssl, e, 2)) break; len = uint64_t(e[0]) << 8 | e[1]; }
            else if (len == 127) { uint8_t e[8]; if (!rd(fd, ssl, e, 8)) break; len = 0; for (int i = 0; i < 8; i++) len = len << 8 | e[i]; }
            if (len > 65536) break;
            uint8_t mask[4] = {}; if (masked && !rd(fd, ssl, mask, 4)) break;
            std::vector<uint8_t> payload((size_t)len);
            if (len && !rd(fd, ssl, payload.data(), (size_t)len)) break;
            if (masked) for (size_t i = 0; i < payload.size(); i++) payload[i] ^= mask[i & 3];
            if (op == 0x8) break; // close
            if (op == 0x9) { pong(std::string(payload.begin(), payload.end())); continue; } // ping -> pong
            if (op == 0xA) continue;
            msg.insert(msg.end(), payload.begin(), payload.end());
            if (msg.size() > 4096) msg.clear();
            if (fin && (op == 0x1 || op == 0x2 || op == 0x0)) {
                std::string line(msg.begin(), msg.end()); msg.clear(); sockaddr_in a;
                if (read_addr(line, a)) { std::lock_guard l(m); if (waiting.size() < 64) waiting.push_back(a); }
            }
        }
        std::lock_guard l(m); dead = true; cv.notify_all();
    }
    void stop() {
        { std::lock_guard l(m); quit = true; cv.notify_all(); }
        const int fd = fd_cur.load();
        if (fd >= 0) shutdown(fd, SHUT_RDWR); // wakes the reader
    }
    void run() {
        for (int wait = 1;; wait = std::min(wait * 2, 30)) { // reconnects if it drops, backing off up to 30s
            int fd = -1; SSL_CTX* ctx = nullptr; SSL* ssl = nullptr;
            bool ok = false;
            addrinfo hints{}, *res = nullptr; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
            if (!getaddrinfo(url.host.c_str(), std::to_string(url.port).c_str(), &hints, &res) && res) {
                for (addrinfo* a = res; a && !ok; a = a->ai_next) {
                    fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
                    if (fd < 0) continue;
                    timeval tv{10, 0};
                    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
                    if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) ok = true; else { ::close(fd); fd = -1; }
                }
                freeaddrinfo(res);
            }
            if (ok && url.secure) {
                ctx = SSL_CTX_new(TLS_client_method());
                if (ctx) { SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr); SSL_CTX_set_default_verify_paths(ctx); ssl = SSL_new(ctx); }
                if (ssl) {
                    SSL_set_fd(ssl, fd);
                    SSL_set_tlsext_host_name(ssl, const_cast<char*>(url.host.c_str()));
                    X509_VERIFY_PARAM_set1_host(SSL_get0_param(ssl), url.host.c_str(), 0);
                    if (SSL_connect(ssl) != 1) { SSL_free(ssl); ssl = nullptr; ok = false; }
                } else ok = false;
            }
            if (ok) { // websocket upgrade
                unsigned char key[16]; if (RAND_bytes(key, 16) != 1) for (auto& k : key) k = (unsigned char)rand();
                const bool def = url.port == (url.secure ? 443 : 80);
                const std::string req = "GET /host HTTP/1.1\r\nHost: " + url.host + (def ? "" : ":" + std::to_string(url.port)) +
                    "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + b64(key, 16) + "\r\nSec-WebSocket-Version: 13\r\n\r\n";
                ok = wr(fd, ssl, req.data(), req.size());
                std::string hdr; char c;
                while (ok && hdr.find("\r\n\r\n") == std::string::npos) { if (!rd(fd, ssl, &c, 1)) { ok = false; break; } hdr += c; if (hdr.size() > 8192) ok = false; }
                if (ok && hdr.find(" 101") == std::string::npos) ok = false;
                if (ok) { timeval tv{0, 0}; setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv); }
            }
            if (ok) {
                fd_cur = fd; ssl_cur = ssl;
                wait = 1; up = true;
                { std::lock_guard l(m); dead = false; }
                std::thread reader([this] { read(); });
                std::string said;
                std::unique_lock l(m);
                while (!quit && !dead) {
                    if (!want.empty() && want != said) { const std::string line = want; l.unlock(); const bool sent = say(line); l.lock(); if (!sent) break; said = line; continue; }
                    if (!cv.wait_for(l, std::chrono::seconds(25), [&] { return quit || dead || (!want.empty() && want != said); })) { l.unlock(); const bool sent = say("ping"); l.lock(); if (!sent) break; } // keeps it listed
                }
                l.unlock();
                { std::lock_guard<std::mutex> lg(wm); send_frame(fd, ssl, 0x8, ""); }
                shutdown(fd, SHUT_RDWR);
                reader.join();
                up = false;
                fd_cur = -1; ssl_cur = nullptr;
            }
            if (ssl) SSL_free(ssl);
            if (ctx) SSL_CTX_free(ctx);
            if (fd >= 0) ::close(fd);
            std::unique_lock l(m);
            if (quit || cv.wait_for(l, std::chrono::seconds(wait), [&] { return quit; })) return;
        }
    }
#endif
};
} // namespace web
