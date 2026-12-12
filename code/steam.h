// Steam, if it's there. When steam_api64.dll sits next to Rewinders.exe and Steam is running, your Steam name is your account name
// and your Steam ID marks you as you. Nothing from the Steamworks SDK is needed to build: the library is opened while the game runs.
// To switch it on: get an App ID from Steamworks, put steam_api64.dll (from the Steamworks SDK) and steam_appid.txt (holding the App ID) next to the exe.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>

namespace steam {
inline bool on = false;
inline std::string name;
inline uint64_t id = 0;
inline HMODULE lib = nullptr;
inline void start() {
    lib = LoadLibraryW(L"steam_api64.dll");
    if (!lib) return;
    bool ok = false;
    if (auto flat = (int (*)(char*))GetProcAddress(lib, "SteamAPI_InitFlat")) { static char err[1024]; ok = flat(err) == 0; } // newer SDKs
    else if (auto old = (bool (*)())GetProcAddress(lib, "SteamAPI_Init")) ok = old();
    if (!ok) { FreeLibrary(lib); lib = nullptr; return; }
    // The interfaces carry a version in their names; try the ones SDKs of the last few years use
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
