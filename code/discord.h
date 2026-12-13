// a role in the rewinders discord for your style's tier. Settings asks the worker (server/cloudflare/discord.js)
// for a code, you type /link CODE in the discord, and after every roll the game tells it your new tier.
// the save keeps a random key that stands for you. nothing else about you goes anywhere
#pragma once

namespace discord {
inline std::shared_ptr<web::Job> asking;
inline std::string code; // what to type after /link, once the worker answers
inline bool failed = false;
inline bool online(const std::string& server, web::Url& u) { return !testing && web::parse(server, u); } // only the cloudflare matchmaker does this
inline void link(const std::string& server, int tier) {
    web::Url u;
    code.clear();
    if (!online(server, u)) { failed = true; return; }
    if (save.discord.empty()) { std::random_device r; uint8_t b[16]; for (auto& x : b) x = uint8_t(r()); save.discord = web::hex(b, 16); write_save(); }
    failed = false;
    asking = web::fetch(u, "/discord/code?key=" + save.discord + "&tier=" + std::to_string(tier));
}
inline void step() { // while the settings page is up
    if (!asking || !asking->done) return;
    const std::string b = asking->body; asking.reset();
    if (b.size() == 6 && std::all_of(b.begin(), b.end(), [](char c) { return isalnum((unsigned char)c) != 0; })) code = b; else failed = true;
}
inline void tell(const std::string& server, int tier) { // does nothing until you've linked once
    web::Url u;
    if (!save.discord.empty() && online(server, u)) web::fetch(u, "/discord/style?key=" + save.discord + "&tier=" + std::to_string(tier));
}
} // namespace discord
