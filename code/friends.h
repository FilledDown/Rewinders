#pragma once
// --- friends: names you keep, and people you've played with recently. Kept in your account folder. ---------------
// shortcut: a list on this PC, not requests both sides accept; that needs the account server. Rooms are still found by name.
namespace friends {
inline std::vector<std::string> list, recent;
inline std::string file(const char* n) { return account.empty() ? "" : accounts::folder(account) + "\\" + n; }
inline void read_into(std::vector<std::string>& v, const char* n) { v.clear(); FILE* f; const std::string p = file(n); if (p.empty() || fopen_s(&f, p.c_str(), "r")) return; char b[32]; while (v.size() < 60 && fscanf_s(f, "%31s", b, 32) == 1) { const std::string c = clean_name(b, ""); if (!c.empty()) v.push_back(c); } fclose(f); }
inline void write_from(const std::vector<std::string>& v, const char* n) { FILE* f; const std::string p = file(n); if (p.empty() || testing || fopen_s(&f, p.c_str(), "w")) return; for (auto& s : v) fprintf(f, "%s\n", s.c_str()); fclose(f); }
inline void load() { read_into(list, "friends.txt"); read_into(recent, "recent.txt"); }
inline bool is(const std::string& name) { for (auto& s : list) if (accounts::same(s, name)) return true; return false; }
inline std::string add(const std::string& name) {
    const std::string c = clean_name(name, "");
    if (c.size() < 3) return "Names are at least 3 letters.";
    if (accounts::same(c, save.name)) return "That's you.";
    if (is(c)) return "Already a friend.";
    if (list.size() >= 60) return "That's the most friends you can keep.";
    list.push_back(c); write_from(list, "friends.txt"); return "";
}
inline void drop(const std::string& name) { std::erase_if(list, [&](const std::string& s) { return accounts::same(s, name); }); write_from(list, "friends.txt"); }
inline void met(const std::string& name) { // someone real was in your match
    const std::string c = clean_name(name, ""); if (c.empty() || c == "Player" || accounts::same(c, save.name)) return;
    std::erase_if(recent, [&](const std::string& s) { return accounts::same(s, c); }); recent.insert(recent.begin(), c); if (recent.size() > 20) recent.resize(20); write_from(recent, "recent.txt");
}
} // namespace friends
