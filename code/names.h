// name filtering. used for your name, names coming in over the network, and the save file
#pragma once
#include <string>
#include <cctype>
#include <cstring>

inline bool name_char(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; }
// lowercase, undo leetspeak, drop the rest, collapse repeats (fuuuck -> fuck)
inline std::string squash(const std::string& s) {
    std::string o;
    for (char c : s) {
        c = (char)tolower((unsigned char)c);
        switch (c) { case '0': c = 'o'; break; case '1': case '!': case '|': c = 'i'; break; case '3': c = 'e'; break; case '4': case '@': c = 'a'; break; case '5': case '$': c = 's'; break; case '7': c = 't'; break; case '8': c = 'b'; break; case '9': c = 'g'; break; }
        if (c < 'a' || c > 'z') continue;
        if (o.empty() || o.back() != c) o += c;
    }
    return o;
}
// blocked anywhere in a name:
inline const char* RUDE_ANYWHERE[] = {"fuck", "fuk", "fck", "shit", "bitch", "btch", "cunt", "cock", "pusy", "whore", "slut", "fag", "niga", "niger", "nigr", "retard", "nazi", "hitler", "penis", "vagina", "porn", "twat", "wank", "bastard", "ashole", "chink", "kike", "trany", "dyke", "molest", "pedo", "dick", "jizm", "jiz"};
// only blocked as a whole word since they show up inside normal words:
inline const char* RUDE_WORD[] = {"rape", "kys", "sex", "cum", "as", "tit", "tits", "nig", "cok", "hoe"};
inline bool rude(const std::string& name) {
    const std::string all = squash(name);
    for (auto* w : RUDE_ANYWHERE) if (all.find(w) != std::string::npos) return true;
    std::string word;
    for (size_t i = 0; i <= name.size(); i++) {
        const char c = i < name.size() ? name[i] : '_';
        if (c == '_' || c == '-' || c == ' ') { const std::string w = squash(word); for (auto* r : RUDE_WORD) if (!word.empty() && w == r) return true; word.clear(); }
        else word += c;
    }
    return false;
}
// cleaned name, or the fallback if it's too short or rude
inline std::string clean_name(const std::string& s, const char* fallback, size_t most = 12) {
    std::string o;
    for (char c : s) if (name_char(c) && o.size() < most) o += c;
    return o.size() < 3 || rude(o) ? std::string(fallback) : o;
}
inline void clean_name(char* s, size_t room, const char* fallback) {
    s[room - 1] = 0;
    const std::string c = clean_name(std::string(s), fallback, room - 1);
    strncpy_s(s, room, c.c_str(), _TRUNCATE);
}
