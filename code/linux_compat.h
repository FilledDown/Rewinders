// linux shims for the small set of Windows/CRT things the game uses.
// only included when building for linux (see core.h).
#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <ctime>
#include <string>
#include <cerrno>
#include <unistd.h>

#ifndef APIENTRY
#define APIENTRY
#endif
typedef uint32_t DWORD;

// virtual-key codes, same numbers windows uses so saves/keybinds keep their meaning
enum {
    VK_LBUTTON = 0x01, VK_RBUTTON = 0x02, VK_CANCEL = 0x03, VK_MBUTTON = 0x04, VK_XBUTTON1 = 0x05, VK_XBUTTON2 = 0x06,
    VK_BACK = 0x08, VK_TAB = 0x09, VK_CLEAR = 0x0C, VK_RETURN = 0x0D, VK_SHIFT = 0x10, VK_CONTROL = 0x11, VK_MENU = 0x12,
    VK_PAUSE = 0x13, VK_CAPITAL = 0x14, VK_ESCAPE = 0x1B, VK_SPACE = 0x20, VK_PRIOR = 0x21, VK_NEXT = 0x22, VK_END = 0x23,
    VK_HOME = 0x24, VK_LEFT = 0x25, VK_UP = 0x26, VK_RIGHT = 0x27, VK_DOWN = 0x28, VK_SNAPSHOT = 0x2C, VK_INSERT = 0x2D,
    VK_DELETE = 0x2E, VK_LWIN = 0x5B, VK_RWIN = 0x5C, VK_NUMPAD0 = 0x60, VK_NUMPAD1 = 0x61, VK_NUMPAD2 = 0x62,
    VK_NUMPAD3 = 0x63, VK_NUMPAD4 = 0x64, VK_NUMPAD5 = 0x65, VK_NUMPAD6 = 0x66, VK_NUMPAD7 = 0x67, VK_NUMPAD8 = 0x68,
    VK_NUMPAD9 = 0x69, VK_MULTIPLY = 0x6A, VK_ADD = 0x6B, VK_SUBTRACT = 0x6D, VK_DECIMAL = 0x6E, VK_DIVIDE = 0x6F,
    VK_F1 = 0x70, VK_F2 = 0x71, VK_F3 = 0x72, VK_F4 = 0x73, VK_F5 = 0x74, VK_F6 = 0x75, VK_F7 = 0x76, VK_F8 = 0x77,
    VK_F9 = 0x78, VK_F10 = 0x79, VK_F11 = 0x7A, VK_F12 = 0x7B, VK_NUMLOCK = 0x90, VK_OEM_1 = 0xBA, VK_OEM_PLUS = 0xBB,
    VK_OEM_COMMA = 0xBC, VK_OEM_MINUS = 0xBD, VK_OEM_PERIOD = 0xBE, VK_OEM_2 = 0xBF, VK_OEM_3 = 0xC0, VK_OEM_4 = 0xDB,
    VK_OEM_5 = 0xDC, VK_OEM_6 = 0xDD, VK_OEM_7 = 0xDE,
};

// MSVC's "secure" CRT functions -> plain ones
inline int fopen_s(FILE** f, const char* path, const char* mode) { *f = fopen(path, mode); return *f ? 0 : 1; }
template <size_t N> inline int strcpy_s(char (&d)[N], const char* s) { if (N) { std::strncpy(d, s, N - 1); d[N - 1] = 0; } return 0; }
#define _TRUNCATE ((size_t)-1)
template <size_t N> inline int strncpy_s(char (&d)[N], const char* s, size_t count) {
    size_t n = count == _TRUNCATE || count >= N ? N - 1 : count;
    size_t l = strnlen(s, n); std::memcpy(d, s, l); d[l] = 0; return 0;
}
template <size_t N> inline int strncpy_s(char (&d)[N], size_t, const char* s, size_t count) { return strncpy_s(d, s, count); }
inline int strncpy_s(char* d, size_t n, const char* s, size_t count) {
    if (!n) return 0;
    const size_t k = count == _TRUNCATE || count >= n ? n - 1 : count;
    std::strncpy(d, s, k); d[k] = 0; return 0;
}

inline void Sleep(unsigned ms) { timespec ts{ms / 1000, (long)(ms % 1000) * 1000000L}; nanosleep(&ts, nullptr); }
inline uint32_t GetTickCount() { timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return uint32_t(uint64_t(ts.tv_sec) * 1000 + ts.tv_nsec / 1000000); }
typedef int SOCKET;
#define INVALID_SOCKET (-1)
inline unsigned long GetEnvironmentVariableA(const char* name, char* out, unsigned long n) {
    const char* v = getenv(name);
    if (!v) { if (out && n) out[0] = 0; return 0; }
    snprintf(out, n, "%s", v);
    return (unsigned long)std::strlen(out);
}

// open a URL or folder with the desktop's default handler
inline void xdg_open(const std::string& target) {
    std::string q = "'";
    for (char c : target) { if (c == '\'') q += "'\\''"; else q += c; }
    q += "'";
    std::string cmd = "xdg-open " + q + " >/dev/null 2>&1 &";
    if (std::system(cmd.c_str())) {}
}

// the asset blobs, linked in from linux/embed/*.o (ld -r -b binary)
extern "C" {
    extern const unsigned char _binary_art_bin_start[], _binary_art_bin_end[];
    extern const unsigned char _binary_photos_bin_start[], _binary_photos_bin_end[];
    extern const unsigned char _binary_sounds_bin_start[], _binary_sounds_bin_end[];
    extern const unsigned char _binary_icon_png_start[], _binary_icon_png_end[];
    extern const unsigned char _binary_font_big_ttf_start[], _binary_font_big_ttf_end[];
    extern const unsigned char _binary_font_small_ttf_start[], _binary_font_small_ttf_end[];
}
