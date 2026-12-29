// optional steam support. if steam_api64.dll is next to the exe and steam is running, your steam name is your account
// loaded at runtime so you don't need the SDK to build
// to turn it on: App ID from steamworks, steam_api64.dll + steam_appid.txt (with the App ID) next to the exe
#pragma once
#include <cstdint>
#include <string>
#ifndef _WIN32
// linux: steam isn't wired up yet, play without it
namespace steam { inline bool on = false; inline std::string name; inline uint64_t id = 0; inline void start() {} inline void tick() {} inline void stop() {} }
#else
#include <windows.h>

namespace steam {
inline bool on = false;
inline std::string name;
inline uint64_t id = 0;
inline HMODULE lib = nullptr;
inline void start() {
    lib = LoadLibraryW(L"steam_api64.dll");
    if (!lib) return;
    bool ok = false;
    if (auto flat = (int (*)(char*))GetProcAddress(lib, "SteamAPI_InitFlat")) { static char err[1024]; ok = flat(err) == 0; }
    else if (auto old = (bool (*)())GetProcAddress(lib, "SteamAPI_Init")) ok = old();
    if (!ok) { FreeLibrary(lib); lib = nullptr; return; }
    // interface names have versions in them, try the recent ones
    void* friends = nullptr; void* user = nullptr;
    for (const char* n : {"SteamAPI_SteamFriends_v017", "SteamAPI_SteamFriends_v018", "SteamAPI_SteamFriends_v016", "SteamAPI_SteamFriends_v015"}) if (auto f = (void* (*)())GetProcAddress(lib, n)) { friends = f(); break; }
    for (const char* n : {"SteamAPI_SteamUser_v023", "SteamAPI_SteamUser_v022", "SteamAPI_SteamUser_v021", "SteamAPI_SteamUser_v020"}) if (auto f = (void* (*)())GetProcAddress(lib, n)) { user = f(); break; }
    auto persona = (const char* (*)(void*))GetProcAddress(lib, "SteamAPI_ISteamFriends_GetPersonaName");
    auto sid = (uint64_t(*)(void*))GetProcAddress(lib, "SteamAPI_ISteamUser_GetSteamID");
    if (friends && persona) if (const char* s = persona(friends)) name.assign(s, strnlen(s, 64));
    if (user && sid) id = sid(user);
    on = !name.empty();
}
inline void tick() { static auto run = lib ? (void (*)())GetProcAddress(lib, "SteamAPI_RunCallbacks") : nullptr; if (run) run(); }
inline void stop() { if (!lib) return; if (auto f = (void (*)())GetProcAddress(lib, "SteamAPI_Shutdown")) f(); FreeLibrary(lib); lib = nullptr; }
} // namespace steam
#endif
