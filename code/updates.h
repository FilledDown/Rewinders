// on startup, on a background thread so nothing waits: asks github what the newest release is,
// and reads server.txt from the repo (the matchmaker's address, so it can move without a new release)
#pragma once
#include <winhttp.h>
#include <thread>
#include <atomic>
#pragma comment(lib, "winhttp.lib")

constexpr const char* VERSION = "1.8.1"; // bump with every release, the update check compares against it
constexpr const char* RELEASES = "https://github.com/FilledDown/Rewinders/releases/latest";

namespace updates {
inline std::atomic<bool> ready{false};
inline std::string latest, server; // only read these once ready is true

inline std::string get(const wchar_t* host, const wchar_t* path, INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT, bool secure = true) { // GET, "" on any failure
    std::string out;
    HINTERNET s = WinHttpOpen(L"Rewinders", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return out;
    WinHttpSetTimeouts(s, 4000, 4000, 4000, 4000);
    HINTERNET c = WinHttpConnect(s, host, port, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0) : nullptr;
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
        DWORD code = 0, len = sizeof code;
        WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &len, WINHTTP_NO_HEADER_INDEX);
        for (DWORD n = 0; code == 200 && WinHttpQueryDataAvailable(r, &n) && n && out.size() < (1 << 20);) {
            std::string chunk(n, '\0'); DWORD got = 0;
            if (!WinHttpReadData(r, chunk.data(), n, &got) || !got) break;
            out.append(chunk.data(), got);
        }
    }
    if (r) WinHttpCloseHandle(r);
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return out;
}
// "v1.10.2" -> part i (1, 10, 2), missing parts are 0
inline int part(const std::string& v, int i) {
    int k = 0, n = 0; bool any = false;
    for (char ch : v) {
        if (ch >= '0' && ch <= '9') { n = n * 10 + (ch - '0'); any = true; if (n > 100000) return 0; }
        else if (ch == '.') { if (k == i) return n; k++; n = 0; any = false; }
    }
    return k == i && any ? n : 0;
}
inline bool newer(const std::string& a, const std::string& b) { for (int i = 0; i < 3; i++) if (part(a, i) != part(b, i)) return part(a, i) > part(b, i); return false; }
inline std::string tag_from(const std::string& json) { // the "tag_name" out of github's release json
    size_t k = json.find("\"tag_name\"");
    if (k == std::string::npos) return "";
    size_t a = json.find('"', json.find(':', k) + 1), b = a == std::string::npos ? a : json.find('"', a + 1);
    if (b == std::string::npos || b - a > 20) return "";
    return json.substr(a + 1, b - a - 1);
}
inline std::string ip_from(const std::string& text) { // first line, digits and dots only, or ""
    std::string ip;
    for (char ch : text) { if (ch == '\n' || ch == '\r') break; if ((ch >= '0' && ch <= '9') || ch == '.') ip += ch; else if (ch != ' ') return ""; }
    in_addr check{};
    return ip.size() >= 7 && ip.size() <= 15 && inet_pton(AF_INET, ip.c_str(), &check) == 1 ? ip : "";
}
// server.txt's first line: an IP (the UDP matchmaker) or an https:// address (the cloudflare one)
inline std::string server_from(const std::string& text) {
    std::string line = text.substr(0, text.find_first_of("\r\n"));
    while (!line.empty() && (line.back() == ' ' || line.back() == '/')) line.pop_back();
    if (line.rfind("https://", 0) != 0) return ip_from(line);
    if (line.size() > 120) return "";
    for (char ch : line) if (!isalnum((unsigned char)ch) && !strchr(".-:/", ch)) return "";
    return line;
}
inline void start() {
    std::thread([] {
        latest = tag_from(get(L"api.github.com", L"/repos/FilledDown/Rewinders/releases/latest"));
        server = server_from(get(L"raw.githubusercontent.com", L"/FilledDown/Rewinders/main/server.txt"));
        ready = true;
    }).detach();
}
inline bool update_out() { return ready && !latest.empty() && newer(latest, VERSION); }
} // namespace updates
