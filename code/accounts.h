// local accounts. passwords are salted PBKDF2-SHA256 (100k rounds), never stored as-is
// saves go in %APPDATA%\Rewinders\accounts\<name>\ on windows, $XDG_DATA_HOME/rewinders on linux
// TODO: accounts only live on this PC, syncing them needs a server
#pragma once
#ifdef _WIN32
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sys/file.h>
#include <fcntl.h>
#include <unistd.h>
#include <cctype>
#include <filesystem>
#endif

namespace accounts {
struct Row { std::string user, salt, hash; };
inline std::string root() {
#ifdef _WIN32
    char* a = nullptr; size_t n; _dupenv_s(&a, &n, "APPDATA");
    std::string d = std::string(a ? a : ".") + "\\Rewinders"; free(a);
    CreateDirectoryA(d.c_str(), nullptr);
    return d;
#else
    const char* x = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    std::string d = (x && *x) ? std::string(x) : (std::string(home ? home : ".") + "/.local/share");
    d += "/rewinders";
    std::error_code ec; std::filesystem::create_directories(d, ec);
    return d;
#endif
}
inline std::string hexs(const unsigned char* p, size_t n) { static const char* H = "0123456789abcdef"; std::string s; for (size_t i = 0; i < n; i++) { s += H[p[i] >> 4]; s += H[p[i] & 15]; } return s; }
inline std::vector<unsigned char> unhex(const std::string& s) { std::vector<unsigned char> o; for (size_t i = 0; i + 1 < s.size(); i += 2) o.push_back((unsigned char)strtoul(s.substr(i, 2).c_str(), nullptr, 16)); return o; }
inline std::string derive(const std::string& password, const std::string& salt_hex) {
    unsigned char out[32] = {};
    const auto salt = unhex(salt_hex);
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG) != 0) return "";
    const NTSTATUS st = BCryptDeriveKeyPBKDF2(alg, (PUCHAR)password.data(), (ULONG)password.size(), (PUCHAR)salt.data(), (ULONG)salt.size(), 100000, out, sizeof out, 0);
    BCryptCloseAlgorithmProvider(alg, 0);
    return st == 0 ? hexs(out, sizeof out) : "";
#else
    if (PKCS5_PBKDF2_HMAC(password.data(), (int)password.size(), salt.data(), (int)salt.size(), 100000, EVP_sha256(), (int)sizeof out, out) != 1) return "";
    return hexs(out, sizeof out);
#endif
}
inline std::string random_hex(size_t n) {
    std::vector<unsigned char> b(n);
#ifdef _WIN32
    BCryptGenRandom(nullptr, b.data(), (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
#else
    if (RAND_bytes(b.data(), (int)n) != 1) for (auto& c : b) c = (unsigned char)rand();
#endif
    return hexs(b.data(), n);
}
inline std::vector<Row> list() {
    std::vector<Row> rows; FILE* f = fopen((root() + "/accounts.txt").c_str(), "r");
    if (!f) return rows;
    char u[32], s[64], h[80];
    while (fscanf(f, "%31s %63s %79s", u, s, h) == 3) if (clean_name(u, "") == u) rows.push_back({u, s, h});
    fclose(f);
    return rows;
}
inline void keep(const std::vector<Row>& rows) {
    FILE* f = fopen((root() + "/accounts.txt").c_str(), "w"); if (!f) return;
    for (auto& r : rows) fprintf(f, "%s %s %s\n", r.user.c_str(), r.salt.c_str(), r.hash.c_str());
    fclose(f);
}
inline bool same(const std::string& a, const std::string& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); i++) if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false; return true; }
inline const Row* find(const std::vector<Row>& rows, const std::string& user) { for (auto& r : rows) if (same(r.user, user)) return &r; return nullptr; }
inline std::string folder(const std::string& user) {
    std::string d = root() + "/accounts";
#ifdef _WIN32
    CreateDirectoryA(d.c_str(), nullptr); d += "\\" + user; CreateDirectoryA(d.c_str(), nullptr);
#else
    std::error_code ec; std::filesystem::create_directories(d + "/" + user, ec);
#endif
    return d + "/" + user;
}
inline bool exists(const std::string& p) {
#ifdef _WIN32
    return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    return access(p.c_str(), F_OK) == 0;
#endif
}
inline bool move_it(const std::string& a, const std::string& b) {
#ifdef _WIN32
    return MoveFileA(a.c_str(), b.c_str()) != 0;
#else
    return rename(a.c_str(), b.c_str()) == 0;
#endif
}
// remembered login. token is tied to the account hash so you can't just write the file by hand
inline std::string token(const Row& r) { return derive(r.hash, r.salt).substr(0, 32); }
inline void remember(const Row& r) { FILE* f = fopen((root() + "/session.txt").c_str(), "w"); if (f) { fprintf(f, "%s %s\n", r.user.c_str(), token(r).c_str()); fclose(f); } }
inline void forget() {
#ifdef _WIN32
    DeleteFileA((root() + "\\session.txt").c_str());
#else
    std::remove((root() + "/session.txt").c_str());
#endif
}
inline std::string remembered() {
    FILE* f = fopen((root() + "/session.txt").c_str(), "r"); if (!f) return "";
    char u[32] = "", t[80] = ""; const bool ok = fscanf(f, "%31s %79s", u, t) == 2; fclose(f);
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
    const std::string old = root() + "/save.txt", mine = folder(user) + "/save.txt";
    if (first && exists(old)) move_it(old, mine);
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
    const std::string a = root() + "/accounts/" + me->user, b = root() + "/accounts/" + to;
    if (exists(a) && !move_it(a, b)) return "Couldn't rename it, try again.";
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
// one running game per account (lock file on linux, named mutex on windows), otherwise you can join your own match twice
#ifdef _WIN32
inline HANDLE held = nullptr;
#else
inline int held = -1;
inline std::string lock_path(const std::string& user) {
    std::string k;
    for (char c : user) k += (char)tolower((unsigned char)c);
    return root() + "/locks/" + k + ".lock";
}
#endif
inline void release() {
#ifdef _WIN32
    if (held) { CloseHandle(held); held = nullptr; }
#else
    if (held >= 0) { flock(held, LOCK_UN); ::close(held); held = -1; }
#endif
}
inline bool claim(const std::string& user) {
    release();
    if (user.empty()) return true;
#ifdef _WIN32
    std::string key = "Local\\Rewinders-account-";
    for (char c : user) key += (char)tolower((unsigned char)c);
    HANDLE h = CreateMutexA(nullptr, FALSE, key.c_str());
    if (h && GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(h); return false; }
    held = h;
    return true;
#else
    std::error_code ec; std::filesystem::create_directories(root() + "/locks", ec);
    const int fd = ::open(lock_path(user).c_str(), O_CREAT | O_RDWR, 0600);
    if (fd < 0) return false;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) { ::close(fd); return false; }
    held = fd;
    return true;
#endif
}
} // namespace accounts
