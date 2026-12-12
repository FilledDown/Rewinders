// local accounts. passwords are salted PBKDF2-SHA256 (100k rounds), never stored as-is
// saves go in %APPDATA%\Rewinders\accounts\<name>\
// TODO: accounts only live on this PC, syncing them needs a server
#pragma once
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")

namespace accounts {
struct Row { std::string user, salt, hash; };
inline std::string root() {
    char* a = nullptr; size_t n; _dupenv_s(&a, &n, "APPDATA");
    std::string d = std::string(a ? a : ".") + "\\Rewinders"; free(a);
    CreateDirectoryA(d.c_str(), nullptr);
    return d;
}
inline std::string hexs(const unsigned char* p, size_t n) { static const char* H = "0123456789abcdef"; std::string s; for (size_t i = 0; i < n; i++) { s += H[p[i] >> 4]; s += H[p[i] & 15]; } return s; }
inline std::vector<unsigned char> unhex(const std::string& s) { std::vector<unsigned char> o; for (size_t i = 0; i + 1 < s.size(); i += 2) o.push_back((unsigned char)strtoul(s.substr(i, 2).c_str(), nullptr, 16)); return o; }
inline std::string derive(const std::string& password, const std::string& salt_hex) {
    BCRYPT_ALG_HANDLE alg = nullptr; unsigned char out[32] = {};
    const auto salt = unhex(salt_hex);
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) return "";
    const NTSTATUS st = BCryptDeriveKeyPBKDF2(alg, (PUCHAR)password.data(), (ULONG)password.size(), (PUCHAR)salt.data(), (ULONG)salt.size(), 100000, out, sizeof out, 0);
    BCryptCloseAlgorithmProvider(alg, 0);
    return st == 0 ? hexs(out, sizeof out) : "";
}
inline std::string random_hex(size_t n) { std::vector<unsigned char> b(n); BCryptGenRandom(nullptr, b.data(), (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG); return hexs(b.data(), n); }
inline std::vector<Row> list() {
    std::vector<Row> rows; FILE* f;
    if (fopen_s(&f, (root() + "\\accounts.txt").c_str(), "r")) return rows;
    char u[32], s[64], h[80];
    while (fscanf_s(f, "%31s %63s %79s", u, 32, s, 64, h, 80) == 3) if (clean_name(u, "") == u) rows.push_back({u, s, h});
    fclose(f);
    return rows;
}
inline void keep(const std::vector<Row>& rows) {
    FILE* f; if (fopen_s(&f, (root() + "\\accounts.txt").c_str(), "w")) return;
    for (auto& r : rows) fprintf(f, "%s %s %s\n", r.user.c_str(), r.salt.c_str(), r.hash.c_str());
    fclose(f);
}
inline bool same(const std::string& a, const std::string& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); i++) if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false; return true; }
inline const Row* find(const std::vector<Row>& rows, const std::string& user) { for (auto& r : rows) if (same(r.user, user)) return &r; return nullptr; }
inline std::string folder(const std::string& user) { std::string d = root() + "\\accounts"; CreateDirectoryA(d.c_str(), nullptr); d += "\\" + user; CreateDirectoryA(d.c_str(), nullptr); return d; }
// remembered login. token is tied to the account hash so you can't just write the file by hand
inline std::string token(const Row& r) { return derive(r.hash, r.salt).substr(0, 32); }
inline void remember(const Row& r) { FILE* f; if (!fopen_s(&f, (root() + "\\session.txt").c_str(), "w")) { fprintf(f, "%s %s\n", r.user.c_str(), token(r).c_str()); fclose(f); } }
inline void forget() { DeleteFileA((root() + "\\session.txt").c_str()); }
inline std::string remembered() {
    FILE* f; if (fopen_s(&f, (root() + "\\session.txt").c_str(), "r")) return "";
    char u[32] = "", t[80] = ""; const bool ok = fscanf_s(f, "%31s %79s", u, 32, t, 80) == 2; fclose(f);
    const auto rows = list(); const Row* r = ok ? find(rows, u) : nullptr;
    return r && token(*r) == t ? r->user : "";
}
// returns an error message, or "" if it worked
inline std::string create(const std::string& user, const std::string& pass, const std::string& again) {
    if (user.size() < 3 || user.size() > 12 || clean_name(user, "") != user) return "Names are 3 to 12 letters, digits, _ or -.";
    if (rude(user)) return "That name isn't allowed.";
    if (pass.size() < 6) return "Passwords need at least 6 characters.";
    if (pass != again) return "The passwords don't match.";
    auto rows = list();
    if (find(rows, user)) return "That name is taken on this PC.";
    Row r{user, random_hex(16), ""}; r.hash = derive(pass, r.salt);
    if (r.hash.empty()) return "Couldn't make the account. Try again.";
    const bool first = rows.empty();
    rows.push_back(r); keep(rows);
    // first account ever gets the pre-accounts save
    const std::string old = root() + "\\save.txt", mine = folder(user) + "\\save.txt";
    if (first && GetFileAttributesA(old.c_str()) != INVALID_FILE_ATTRIBUTES) MoveFileA(old.c_str(), mine.c_str());
    remember(r);
    return "";
}
// forgot password: accounts only live on this PC (no email), so whoever's on it can set a new one. the save stays
inline std::string reset(const std::string& user, const std::string& pass, const std::string& again) {
    auto rows = list();
    Row* r = nullptr; for (auto& q : rows) if (same(q.user, user)) r = &q;
    if (!r) return "Pick your account first.";
    if (pass.size() < 6) return "Passwords need at least 6 characters.";
    if (pass != again) return "The passwords don't match.";
    r->salt = random_hex(16); r->hash = derive(pass, r->salt);
    if (r->hash.empty()) return "Couldn't change it. Try again.";
    keep(rows); remember(*r);
    return "";
}
// renaming your fighter renames the login too (the row, the save folder, the remembered session)
inline std::string rename(const std::string& from, const std::string& to) {
    if (to.size() < 3 || to.size() > 12 || clean_name(to, "") != to) return "Names are 3 to 12 letters, digits, _ or -.";
    if (rude(to)) return "That name isn't allowed.";
    auto rows = list();
    Row* me = nullptr; for (auto& r : rows) if (same(r.user, from)) me = &r;
    if (!me) return "No account by that name on this PC.";
    for (auto& r : rows) if (&r != me && same(r.user, to)) return "That name is taken on this PC.";
    if (me->user == to) return "";
    const std::string a = root() + "\\accounts\\" + me->user, b = root() + "\\accounts\\" + to;
    if (GetFileAttributesA(a.c_str()) != INVALID_FILE_ATTRIBUTES && !MoveFileA(a.c_str(), b.c_str())) return "Couldn't rename it, try again.";
    me->user = to; keep(rows); remember(*me);
    return "";
}
inline int fails = 0; inline double locked_until = 0;
inline std::string login(const std::string& user, const std::string& pass, double now) {
    if (now < locked_until) return "Too many tries. Wait " + std::to_string(int(locked_until - now) + 1) + " seconds.";
    const auto rows = list(); const Row* r = find(rows, user);
    const std::string h = r ? derive(pass, r->salt) : derive(pass, "00"); // same work either way so timing doesn't leak which names exist
    if (!r || h != r->hash) { if (++fails >= 5) { fails = 0; locked_until = now + 30; } return "Wrong name or password."; }
    fails = 0; remember(*r);
    return "";
}
// one running game per account (named mutex), otherwise you can join your own match twice
inline HANDLE held = nullptr;
inline void release() { if (held) { CloseHandle(held); held = nullptr; } }
inline bool claim(const std::string& user) {
    release();
    if (user.empty()) return true;
    std::string key = "Local\\Rewinders-account-";
    for (char c : user) key += (char)tolower((unsigned char)c);
    HANDLE h = CreateMutexA(nullptr, FALSE, key.c_str());
    if (h && GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(h); return false; }
    held = h;
    return true;
}
}
