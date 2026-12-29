// window + input + render targets + text. kind of a grab bag tbh
#pragma once
#include "core.h"
#ifdef __linux__
#include <filesystem>
#include "stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#endif
#include <map>
#include "names.h"
#include "steam.h"
#include "accounts.h"
#include "audio.h"
#include "shaders.h"

// --- window and input ---
#ifdef _WIN32
static HWND wnd;
static HDC dc;
#else
static SDL_Window* wnd;
static SDL_GLContext glctx;
#endif
static int W = 1120, H = 630;
static bool keys[256], hit[256], mouse_hit, // keys[VK_LBUTTON] / [VK_RBUTTON] = mouse
     running = true, captured, lost_focus, testing, clipping; // clipping: --clip, a test run that films a match
static float mdx, mdy, mx, my;
static int wheel;
static std::string typed;
static std::string test_dir;
static double test_clock;

static double now() {
    if (testing) return test_clock;
#ifdef _WIN32
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c); QueryPerformanceFrequency(&f);
    return double(c.QuadPart) / f.QuadPart;
#else
    timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
#endif
}
#ifdef _WIN32
static void capture(bool on) {
    if (testing || on == captured) return;
    captured = on;
    if (on) {
        RECT r; GetClientRect(wnd, &r); MapWindowPoints(wnd, nullptr, (POINT*)&r, 2);
        ClipCursor(&r);
        while (ShowCursor(FALSE) >= 0) {}
    } else {
        ClipCursor(nullptr);
        POINT c{W / 2, H / 2}; ClientToScreen(wnd, &c); SetCursorPos(c.x, c.y);
        mx = W / 2.f; my = H / 2.f;
        while (ShowCursor(TRUE) < 0) {}
    }
    mdx = mdy = 0;
}
static LRESULT CALLBACK on_message(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: running = false; return 0;
    case WM_SIZE: if (LOWORD(l) && HIWORD(l)) { W = LOWORD(l); H = HIWORD(l); } return 0;
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w < 256) { if (!(l & 1 << 30)) hit[w] = true; keys[w] = true; }
        if (m == WM_SYSKEYDOWN) break;
        return 0;
    case WM_SYSCHAR: if (w == VK_RETURN) return 0; break; // alt+enter = fullscreen, kill the beep
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) keys[w] = false; if (m == WM_SYSKEYUP) break; return 0;
    case WM_LBUTTONDOWN: mouse_hit = true; keys[VK_LBUTTON] = hit[VK_LBUTTON] = true; return 0;
    case WM_LBUTTONUP: keys[VK_LBUTTON] = false; return 0;
    case WM_RBUTTONDOWN: keys[VK_RBUTTON] = hit[VK_RBUTTON] = true; return 0;
    case WM_RBUTTONUP: keys[VK_RBUTTON] = false; return 0;
    case WM_MBUTTONDOWN: keys[VK_MBUTTON] = hit[VK_MBUTTON] = true; return 0;
    case WM_MBUTTONUP: keys[VK_MBUTTON] = false; return 0;
    case WM_XBUTTONDOWN: { const int b = GET_XBUTTON_WPARAM(w) == XBUTTON2 ? VK_XBUTTON2 : VK_XBUTTON1; keys[b] = hit[b] = true; return TRUE; }
    case WM_XBUTTONUP: keys[GET_XBUTTON_WPARAM(w) == XBUTTON2 ? VK_XBUTTON2 : VK_XBUTTON1] = false; return TRUE;
    case WM_CHAR: if (w > 0 && w < 128) typed += char(w); return 0;
    case WM_MOUSEWHEEL: wheel += GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; return 0;
    case WM_MOUSEMOVE: mx = (float)GET_X_LPARAM(l); my = (float)GET_Y_LPARAM(l); return 0;
    case WM_KILLFOCUS: lost_focus = true; memset(keys, 0, sizeof keys); return 0;
    case WM_INPUT: {
        RAWINPUT r; UINT n = sizeof r;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != UINT(-1) && r.header.dwType == RIM_TYPEMOUSE && captured && !(r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            mdx += r.data.mouse.lLastX; mdy += r.data.mouse.lLastY;
        }
        break;
    }
    }
    return DefWindowProc(h, m, w, l);
}
#else
// sdl scancode -> the same vk number windows would have sent, so keybinds and saves stay in one language
static int sdl_to_vk(SDL_Scancode sc) {
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return 'A' + (sc - SDL_SCANCODE_A);
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return '1' + (sc - SDL_SCANCODE_1);
    if (sc == SDL_SCANCODE_0) return '0';
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return VK_F1 + (sc - SDL_SCANCODE_F1);
    if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) return VK_NUMPAD1 + (sc - SDL_SCANCODE_KP_1);
    if (sc == SDL_SCANCODE_KP_0) return VK_NUMPAD0;
    switch (sc) {
    case SDL_SCANCODE_SPACE: return VK_SPACE; case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return VK_RETURN;
    case SDL_SCANCODE_ESCAPE: return VK_ESCAPE; case SDL_SCANCODE_BACKSPACE: return VK_BACK; case SDL_SCANCODE_TAB: return VK_TAB;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return VK_SHIFT; case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return VK_CONTROL;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return VK_MENU;
    case SDL_SCANCODE_UP: return VK_UP; case SDL_SCANCODE_DOWN: return VK_DOWN; case SDL_SCANCODE_LEFT: return VK_LEFT; case SDL_SCANCODE_RIGHT: return VK_RIGHT;
    case SDL_SCANCODE_PAGEUP: return VK_PRIOR; case SDL_SCANCODE_PAGEDOWN: return VK_NEXT; case SDL_SCANCODE_HOME: return VK_HOME; case SDL_SCANCODE_END: return VK_END;
    case SDL_SCANCODE_INSERT: return VK_INSERT; case SDL_SCANCODE_DELETE: return VK_DELETE; case SDL_SCANCODE_CAPSLOCK: return VK_CAPITAL;
    case SDL_SCANCODE_MINUS: return VK_OEM_MINUS; case SDL_SCANCODE_EQUALS: return VK_OEM_PLUS; case SDL_SCANCODE_LEFTBRACKET: return VK_OEM_4;
    case SDL_SCANCODE_RIGHTBRACKET: return VK_OEM_6; case SDL_SCANCODE_BACKSLASH: return VK_OEM_5; case SDL_SCANCODE_SEMICOLON: return VK_OEM_1;
    case SDL_SCANCODE_APOSTROPHE: return VK_OEM_7; case SDL_SCANCODE_GRAVE: return VK_OEM_3; case SDL_SCANCODE_COMMA: return VK_OEM_COMMA;
    case SDL_SCANCODE_PERIOD: return VK_OEM_PERIOD; case SDL_SCANCODE_SLASH: return VK_OEM_2; case SDL_SCANCODE_KP_PERIOD: return VK_DECIMAL;
    case SDL_SCANCODE_KP_PLUS: return VK_ADD; case SDL_SCANCODE_KP_MINUS: return VK_SUBTRACT; case SDL_SCANCODE_KP_MULTIPLY: return VK_MULTIPLY;
    case SDL_SCANCODE_KP_DIVIDE: return VK_DIVIDE; case SDL_SCANCODE_NUMLOCKCLEAR: return VK_NUMLOCK; case SDL_SCANCODE_PRINTSCREEN: return VK_SNAPSHOT;
    case SDL_SCANCODE_PAUSE: return VK_PAUSE;
    }
    return 0;
}
static int sdl_button_vk(Uint8 b) {
    switch (b) { case SDL_BUTTON_LEFT: return VK_LBUTTON; case SDL_BUTTON_RIGHT: return VK_RBUTTON; case SDL_BUTTON_MIDDLE: return VK_MBUTTON; case SDL_BUTTON_X1: return VK_XBUTTON1; case SDL_BUTTON_X2: return VK_XBUTTON2; }
    return 0;
}
static void capture(bool on) {
    if (testing || on == captured) return;
    captured = on;
    if (on) SDL_SetRelativeMouseMode(SDL_TRUE);
    else { SDL_SetRelativeMouseMode(SDL_FALSE); SDL_WarpMouseInWindow(wnd, W / 2, H / 2); mx = W / 2.f; my = H / 2.f; }
    mdx = mdy = 0;
}
// folds sdl's queue into the same keys[]/hit[]/typed state the win32 message loop used to fill
static void pump_events() {
    if (testing) return;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: running = false; break;
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || e.window.event == SDL_WINDOWEVENT_RESIZED) {
                if (e.window.data1 > 0 && e.window.data2 > 0) { W = e.window.data1; H = e.window.data2; }
            } else if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { lost_focus = true; memset(keys, 0, sizeof keys); }
            break;
        case SDL_KEYDOWN: {
            const int vk = sdl_to_vk(e.key.keysym.scancode);
            if (vk) { if (!e.key.repeat) hit[vk] = true; keys[vk] = true; }
            if (e.key.keysym.scancode == SDL_SCANCODE_BACKSPACE) typed += '\b';
            else if (e.key.keysym.scancode == SDL_SCANCODE_RETURN || e.key.keysym.scancode == SDL_SCANCODE_KP_ENTER) typed += '\r';
            break;
        }
        case SDL_KEYUP: { const int vk = sdl_to_vk(e.key.keysym.scancode); if (vk) keys[vk] = false; break; }
        case SDL_TEXTINPUT:
            for (const char* p = e.text.text; *p; p++) if ((unsigned char)*p >= 32 && (unsigned char)*p < 127) typed += *p;
            break;
        case SDL_MOUSEBUTTONDOWN: { const int b = sdl_button_vk(e.button.button); if (b) { keys[b] = hit[b] = true; if (b == VK_LBUTTON) mouse_hit = true; } break; }
        case SDL_MOUSEBUTTONUP: { const int b = sdl_button_vk(e.button.button); if (b) keys[b] = false; break; }
        case SDL_MOUSEWHEEL: if (e.wheel.y) wheel += e.wheel.y > 0 ? 1 : -1; break;
        case SDL_MOUSEMOTION: mx = (float)e.motion.x; my = (float)e.motion.y; if (captured) { mdx += e.motion.xrel; mdy += e.motion.yrel; } break;
        }
    }
}
#endif
// --- shaders and render targets ---
struct Prog { GLuint id = 0; GLint M, A, B, C, D, mode, bones; };
static Prog make_prog(const char* vs, const char* fs) {
    Prog p;
    p.id = glCreateProgram();
    for (int i = 0; i < 2; i++) {
        GLuint s = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char* src[2] = {GLSL_COMMON, i ? fs : vs};
        glShaderSource(s, 2, src, nullptr);
        glCompileShader(s);
        GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) { char log[2048]; glGetShaderInfoLog(s, 2048, nullptr, log); fatal(std::string("A graphics program failed to compile.\n\n") + log); }
        glAttachShader(p.id, s);
    }
    glLinkProgram(p.id);
    GLint ok; glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
    if (!ok) { char log[2048]; glGetProgramInfoLog(p.id, 2048, nullptr, log); fatal(std::string("A graphics program failed to link.\n\n") + log); }
    GLuint block = glGetUniformBlockIndex(p.id, "Frame");
    if (block != 0xFFFFFFFF) glUniformBlockBinding(p.id, block, 0);
    auto loc = [&](const char* n) { return glGetUniformLocation(p.id, n); };
    p.M = loc("uM"); p.A = loc("uA"); p.B = loc("uB"); p.C = loc("uC"); p.D = loc("uD"); p.mode = loc("uMode"); p.bones = loc("uBones");
    glUseProgram(p.id);
    glUniform1i(loc("uT"), 0); glUniform1i(loc("uBloom"), 1); glUniform1i(loc("uRays"), 2); glUniform1i(loc("uShadow"), 3); glUniform1i(loc("uAva"), 4);
    return p;
}
struct Target { GLuint fbo = 0, tex = 0; int w = 0, h = 0; };
static void make_target(Target& t, int w, int h) {
    if (t.fbo) { glDeleteFramebuffers(1, &t.fbo); glDeleteTextures(1, &t.tex); }
    t.w = std::max(1, w); t.h = std::max(1, h);
    glGenTextures(1, &t.tex); glBindTexture(GL_TEXTURE_2D, t.tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, t.w, t.h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR);
    for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &t.fbo); glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
}

// keybinds, 2 per action
enum { A_FORWARD, A_BACK, A_LEFT, A_RIGHT, A_JUMP, A_SLIDE, A_DASH, A_ATTACK, A_BLOCK, A_KICK, A_REWIND, A_POWER, ACTS };
static const char* ACT_NAME[ACTS] = {"Forward", "Back", "Left", "Right", "Jump", "Slide", "Dash (in the air)", "Attack (hold: smash)", "Block", "Kick", "Rewind", "Style power"};
static const int ACT_KEYS[ACTS][2] = {{'W', VK_UP}, {'S', VK_DOWN}, {'A', VK_LEFT}, {'D', VK_RIGHT}, {VK_SPACE, 0}, {'C', VK_CONTROL}, {VK_SHIFT, 0}, {VK_LBUTTON, 0}, {VK_RBUTTON, 0}, {'E', VK_XBUTTON1}, {'Q', 0}, {'F', 0}};
struct Save {
    float volume = 0.7f, music = 0.6f, sens = 1, fov = 103, tilt = 1, shake = 0.6f, fx = 1;
    float scale = 1, bright = 1;
    int bind[ACTS][2] = {};
    Save() { memcpy(bind, ACT_KEYS, sizeof bind); }
    int updates = 1; // check github for a new version on startup
    int vsync = 1, cap = 0, show_fps = 0, aa = 2, shadows = 3, glow = 1, sunrays = 1, win = 0; // cap -> FRAME_CAPS, aa -> 2^aa samples, win -> WIN_SIZES
    int full = 1, high = 1, keys = 0, hints = 1, own_music = 0, findable = 1, streamer = 0, anon = 0, pics = 1,
         // privacy: friends can find your rooms by name; hide others' names; hide yours online
         bots = 1, mode = 0, map = 0;
    int glove = 0, style = 0, paint = 0, trail = 0, finisher = 0, title = 0;
    int xp = 0, games = 0, wins = 0, best = 0, kills = 0, deaths = 0, rewinds = 0, stomps = 0, smashes = 0, parries = 0, steals = 0, hazards = 0, streak = 0, with[4] = {};
    int coins = 0, rolls = 3, to_roll = 0, form = 0;
    int styles = 1, fighters = 1, paints = 15, ribbons = 17, finishers = 1; // bitmasks
    int signed_in = 0, learned = 0, name_day = -100; // name_day = last rename (once a week), learned = hint bitmask
    int victory = 0, victories = 1, aura = 0, auras = 1, skin = 0, skins = 1; // more bitmasks
    int day = -1, day_base = 0, day_done = 0; // daily job
    std::string name = "Player", server, discord; // discord: random key tying this save to a discord account (code/discord.h)
} save;
static void each_number(const std::function<void(const char*, int*, float*, float, float)>& f) { // name, ptr, min, max
    Save& s = save;
    f("volume", 0, &s.volume, 0, 1); f("music", 0, &s.music, 0, 1); f("sens", 0, &s.sens, 0.2f, 3); f("fov", 0, &s.fov, 80, 125); f("tilt", 0, &s.tilt, 0, 1.5f); f("shake", 0, &s.shake, 0, 1); f("fx", 0, &s.fx, 0, 1);
    f("scale", 0, &s.scale, 0.5f, 1); f("bright", 0, &s.bright, 0.7f, 1.3f);
    f("full", &s.full, 0, 0, 1); f("high", &s.high, 0, 0, 1); f("keys", &s.keys, 0, 0, 1); f("hints", &s.hints, 0, 0, 1); f("own_music", &s.own_music, 0, 0, 1); f("findable", &s.findable, 0, 0, 1); f("streamer", &s.streamer, 0, 0, 1); f("anon", &s.anon, 0, 0, 1); f("pics", &s.pics, 0, 0, 1); f("bots", &s.bots, 0, 0, 2); f("mode", &s.mode, 0, 0, 4); f("map", &s.map, 0, 0, 2);
    f("glove", &s.glove, 0, 0, 3); f("style", &s.style, 0, 0, 9); f("paint", &s.paint, 0, 0, 11); f("trail", &s.trail, 0, 0, 9); f("finisher", &s.finisher, 0, 0, 9); f("victory", &s.victory, 0, 0, 9); f("aura", &s.aura, 0, 0, 9); f("skin", &s.skin, 0, 0, 23); f("title", &s.title, 0, 0, 20);
    f("xp", &s.xp, 0, 0, 1e8f); f("games", &s.games, 0, 0, 1e8f); f("wins", &s.wins, 0, 0, 1e8f); f("best", &s.best, 0, 0, 1e4f); f("kills", &s.kills, 0, 0, 1e8f); f("deaths", &s.deaths, 0, 0, 1e8f);
    f("rewinds", &s.rewinds, 0, 0, 1e8f); f("stomps", &s.stomps, 0, 0, 1e8f); f("smashes", &s.smashes, 0, 0, 1e8f); f("parries", &s.parries, 0, 0, 1e8f); f("steals", &s.steals, 0, 0, 1e8f); f("hazards", &s.hazards, 0, 0, 1e8f); f("streak", &s.streak, 0, 0, 1e4f);
    f("coins", &s.coins, 0, 0, 1e7f); f("rolls", &s.rolls, 0, 0, 1e5f); f("to_roll", &s.to_roll, 0, 0, 9); f("form", &s.form, 0, 0, 15);
    f("styles", &s.styles, 0, 1, 65535); f("fighters", &s.fighters, 0, 1, 1023); f("paints", &s.paints, 0, 15, 4095); f("ribbons", &s.ribbons, 0, 17, 1023); f("finishers", &s.finishers, 0, 1, 1023); f("victories", &s.victories, 0, 1, 1023); f("auras", &s.auras, 0, 1, 1023); f("skins", &s.skins, 0, 1, 16777215); f("signed_in", &s.signed_in, 0, 0, 1); f("name_day", &s.name_day, 0, -100, 1e7f); f("learned", &s.learned, 0, 0, 1023);
    f("day", &s.day, 0, -1, 1e7f); f("day_base", &s.day_base, 0, 0, 1e8f); f("day_done", &s.day_done, 0, 0, 1);
    f("with0", &s.with[0], 0, 0, 1e8f); f("with1", &s.with[1], 0, 0, 1e8f); f("with2", &s.with[2], 0, 0, 1e8f); f("with3", &s.with[3], 0, 0, 1e8f);
}
// video settings. NOT in each_number because the seal covers that list and old saves would look edited
static void each_video(const std::function<void(const char*, int*, float*, float, float)>& f) {
    Save& s = save;
    f("vsync", &s.vsync, 0, 0, 1); f("cap", &s.cap, 0, 0, 5); f("show_fps", &s.show_fps, 0, 0, 1); f("aa", &s.aa, 0, 0, 3); f("shadows", &s.shadows, 0, 0, 3); f("glow", &s.glow, 0, 0, 1); f("sunrays", &s.sunrays, 0, 0, 1); f("win", &s.win, 0, 0, 4); f("updates", &s.updates, 0, 0, 1);
    static char names[ACTS][2][8];
    for (int a = 0; a < ACTS; a++) for (int k = 0; k < 2; k++) { snprintf(names[a][k], 8, "key%d%c", a, k ? 'b' : 'a'); f(names[a][k], &s.bind[a][k], 0, 0, 255); }
}
static bool held_(int a) { return keys[save.bind[a][0]] || keys[save.bind[a][1]]; } // keys[0] is never down, so 0 = unbound
static bool tapped(int a) { return hit[save.bind[a][0]] || hit[save.bind[a][1]]; }
#ifdef _WIN32
static std::string key_name(int vk) {
    switch (vk) {
    case 0: return "-"; case VK_LBUTTON: return "Left click"; case VK_RBUTTON: return "Right click"; case VK_MBUTTON: return "Middle click";
    case VK_XBUTTON1: return "Mouse 4"; case VK_XBUTTON2: return "Mouse 5"; case VK_SPACE: return "Space"; case VK_SHIFT: return "Shift"; case VK_CONTROL: return "Ctrl"; case VK_MENU: return "Alt";
    }
    const bool ext = (vk >= VK_PRIOR && vk <= VK_DOWN) || vk == VK_INSERT || vk == VK_DELETE || vk == VK_DIVIDE || vk == VK_NUMLOCK; // arrows etc need the extended bit or the name comes out wrong
    char b[32] = {};
    if (GetKeyNameTextA(LONG(MapVirtualKeyA(vk, MAPVK_VK_TO_VSC) << 16 | (ext ? 1 << 24 : 0)), b, sizeof b) > 0) return b;
    return "Key " + std::to_string(vk);
}
#else
static std::string key_name(int vk) {
    switch (vk) {
    case 0: return "-"; case VK_LBUTTON: return "Left click"; case VK_RBUTTON: return "Right click"; case VK_MBUTTON: return "Middle click";
    case VK_XBUTTON1: return "Mouse 4"; case VK_XBUTTON2: return "Mouse 5"; case VK_SPACE: return "Space"; case VK_SHIFT: return "Shift"; case VK_CONTROL: return "Ctrl"; case VK_MENU: return "Alt";
    case VK_RETURN: return "Enter"; case VK_ESCAPE: return "Esc"; case VK_TAB: return "Tab"; case VK_BACK: return "Backspace";
    case VK_INSERT: return "Insert"; case VK_DELETE: return "Delete"; case VK_HOME: return "Home"; case VK_END: return "End";
    case VK_PRIOR: return "Page Up"; case VK_NEXT: return "Page Down"; case VK_LEFT: return "Left"; case VK_RIGHT: return "Right"; case VK_UP: return "Up"; case VK_DOWN: return "Down";
    case VK_CAPITAL: return "Caps Lock"; case VK_NUMLOCK: return "Num Lock"; case VK_SNAPSHOT: return "Print Screen"; case VK_PAUSE: return "Pause";
    case VK_OEM_1: return ";"; case VK_OEM_PLUS: return "="; case VK_OEM_COMMA: return ","; case VK_OEM_MINUS: return "-"; case VK_OEM_PERIOD: return "."; case VK_OEM_2: return "/"; case VK_OEM_3: return "`";
    case VK_OEM_4: return "["; case VK_OEM_5: return "\\"; case VK_OEM_6: return "]"; case VK_OEM_7: return "'";
    case VK_MULTIPLY: return "Num *"; case VK_ADD: return "Num +"; case VK_SUBTRACT: return "Num -"; case VK_DECIMAL: return "Num ."; case VK_DIVIDE: return "Num /";
    }
    if (vk >= 'A' && vk <= 'Z') return std::string(1, char(vk));
    if (vk >= '0' && vk <= '9') return std::string(1, char(vk));
    if (vk >= VK_F1 && vk <= VK_F12) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num " + std::to_string(vk - VK_NUMPAD0);
    return "Key " + std::to_string(vk);
}
#endif
static std::string act_key(int a) { return key_name(save.bind[a][0] ? save.bind[a][0] : save.bind[a][1]); }
static void set_key(int a, int slot, int vk) { // swap if the key's already bound
    const int old = save.bind[a][slot];
    for (int b = 0; b < ACTS; b++) for (int k = 0; k < 2; k++) if (vk && save.bind[b][k] == vk) save.bind[b][k] = old;
    save.bind[a][slot] = vk;
}
static const int FRAME_CAPS[6] = {0, 60, 120, 144, 165, 240};
static const int WIN_SIZES[5][2] = {{0, 0}, {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}};
static const char* QUALITY[3] = {"Low", "Medium", "High"};
static void graphics_preset(int q) {
    static const float SCALE[3] = {0.67f, 0.85f, 1};
    static const int AA[3] = {0, 1, 2}, SHADOWS[3] = {1, 2, 3}, RAYS[3] = {0, 0, 1};
    save.scale = SCALE[q]; save.aa = AA[q]; save.shadows = SHADOWS[q]; save.glow = 1; save.sunrays = RAYS[q]; save.high = q == 2;
}
static int preset_now() {
    const Save keep = save;
    for (int q = 0; q < 3; q++) { graphics_preset(q); const bool same = save.scale == keep.scale && save.aa == keep.aa && save.shadows == keep.shadows && save.glow == keep.glow && save.sunrays == keep.sunrays; save = keep; if (same) return q; }
    return -1;
}
static std::string account; // empty = nobody signed in
static std::string save_path() { return account.empty() ? "" : accounts::folder(account) + "/save.txt"; }
// checksum over the ints in the save (coins, unlocks, stats) so hand edits get caught
// TODO: this is open source so it only stops casual edits. real fix is server side
static uint32_t save_seal() {
    uint32_t h = 2166136261u;
    auto stir = [&](const char* s) { for (; *s; s++) { h ^= (uint8_t)*s; h *= 16777619u; } };
    stir("rewinders/seal/1");
    each_number([&](const char* k, int* n, float*, float, float) { if (!n) return; char b[48]; snprintf(b, sizeof b, "%s=%d;", k, *n); stir(b); });
    return h;
}
#ifdef _WIN32
static std::wstring music_dir() {
    wchar_t* a = nullptr; size_t n; _wdupenv_s(&a, &n, L"APPDATA");
    std::wstring d = std::wstring(a ? a : L".") + L"\\Rewinders"; free(a);
    CreateDirectoryW(d.c_str(), nullptr); d += L"\\Music"; CreateDirectoryW(d.c_str(), nullptr);
    return d;
}
#else
static std::string music_dir() {
    const char* x = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    std::string d = (x && *x) ? std::string(x) : (std::string(home ? home : ".") + "/.local/share");
    d += "/rewinders/Music";
    std::error_code ec; std::filesystem::create_directories(d, ec);
    return d;
}
#endif
static void load_save() {
    const std::string path = save_path();
    FILE* f; if (testing || path.empty() || fopen_s(&f, path.c_str(), "r")) return;
    char key[32], val[64];
    std::map<std::string, std::string> got;
    int c = fgetc(f); ungetc(c, f);
    if (c >= '0' && c <= '9') { // v1 saves were just a row of numbers
        static const char* old[17] = {"volume", "sens", "full", "high", "bots", "glove", "style", "wins", "games", "best", "xp", "-", "fov", "tilt", "music", "shake", "fx"};
#ifdef _WIN32
        for (auto k : old) if (fscanf_s(f, "%63s", val, 64) == 1) got[k] = val;
    } else while (fscanf_s(f, "%31s %63[^\n]", key, 32, val, 64) == 2) got[key] = val;
#else
        for (auto k : old) if (fscanf(f, "%63s", val) == 1) got[k] = val;
    } else while (fscanf(f, "%31s %63[^\n]", key, val) == 2) got[key] = val;
#endif
    fclose(f);
    auto take = [&](const char* k, int* n, float* x, float lo, float hi) {
        auto it = got.find(k);
        if (it == got.end()) return;
        float v = (float)atof(it->second.c_str());
        if (!std::isfinite(v)) return;
        v = clampf(v, lo, hi);
        if (n) *n = int(v); else *x = v;
    };
    each_number(take); each_video(take);
    if (!got.count("shadows") && !save.high) graphics_preset(0);
    if (got.count("seal") && strtoul(got["seal"].c_str(), nullptr, 16) != save_seal()) { // hand edited: keep settings, wipe purchases
        const Save fresh;
        save.coins = 0; save.rolls = 0; save.styles = fresh.styles; save.fighters = fresh.fighters; save.paints = fresh.paints; save.ribbons = fresh.ribbons; save.finishers = fresh.finishers; save.victories = fresh.victories; save.auras = fresh.auras; save.skins = fresh.skins;
    }
    if (got.count("server")) { save.server.clear(); for (char c : got["server"]) if (((c >= '0' && c <= '9') || c == '.') && save.server.size() < 15) save.server += c; }
    if (!got.count("coins")) { save.fighters |= 1 << save.style; save.paints |= 1 << save.paint; save.ribbons |= 1 << save.trail; save.finishers |= 1 << save.finisher; }
    if (!(save.styles >> save.form & 1)) save.form = 0;
    save.styles = 1 << save.form; // one style slot now, old saves keep whatever was equipped
    if (!(save.fighters >> save.style & 1)) save.style = 0;
    if (!(save.paints >> save.paint & 1)) save.paint = 0;
    if (!(save.ribbons >> save.trail & 1)) save.trail = 0;
    if (!(save.victories >> save.victory & 1)) save.victory = 0;
    if (!(save.auras >> save.aura & 1)) save.aura = 0;
    if (!(save.skins >> save.skin & 1)) save.skin = 0;
    if (!(save.finishers >> save.finisher & 1)) save.finisher = 0;
    if (got.count("name")) save.name = clean_name(got["name"], "Player");
    if (got.count("discord") && got["discord"].size() == 32 && got["discord"].find_first_not_of("0123456789abcdef") == std::string::npos) save.discord = got["discord"];
}
static void write_save() {
    const std::string path = save_path();
    FILE* f; if (testing || path.empty() || fopen_s(&f, path.c_str(), "w")) return;
    auto put = [&](const char* k, int* n, float* x, float, float) { n ? fprintf(f, "%s %d\n", k, *n) : fprintf(f, "%s %g\n", k, *x); };
    each_number(put); each_video(put);
    fprintf(f, "name %s\n", save.name.c_str());
    if (!save.server.empty()) fprintf(f, "server %s\n", save.server.c_str());
    if (!save.discord.empty()) fprintf(f, "discord %s\n", save.discord.c_str());
    fprintf(f, "seal %08x\n", save_seal());
    fclose(f);
}

// --- display ---
#ifdef _WIN32
static void set_fullscreen(bool on) {
    if (testing) return;
    MONITORINFO mi{sizeof mi};
    GetMonitorInfo(MonitorFromWindow(wnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    RECT r = mi.rcMonitor;
    DWORD style = WS_POPUP | WS_VISIBLE;
    if (!on) {
        RECT a = mi.rcWork;
        style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE;
        float s = std::max(1.f, GetDpiForWindow(wnd) / 96.f);
        int cw = save.win ? WIN_SIZES[save.win][0] : int(1120 * s), ch = save.win ? WIN_SIZES[save.win][1] : int(630 * s);
        RECT c{0, 0, cw, ch};
        AdjustWindowRectExForDpi(&c, style, FALSE, 0, GetDpiForWindow(wnd));
        const int fw = c.right - c.left - cw, fh = c.bottom - c.top - ch;
        const float k = std::min(1.f, std::min(float(a.right - a.left - fw) / cw, float(a.bottom - a.top - fh) / ch)); // clamp to the screen, keep 16:9
        int w = int(cw * k) + fw, h = int(ch * k) + fh;
        r.left = (a.left + a.right - w) / 2; r.top = (a.top + a.bottom - h) / 2; r.right = r.left + w; r.bottom = r.top + h;
    }
    SetWindowLongPtr(wnd, GWL_STYLE, style);
    SetWindowPos(wnd, HWND_TOP, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    if (captured) { RECT cr; GetClientRect(wnd, &cr); MapWindowPoints(wnd, nullptr, (POINT*)&cr, 2); ClipCursor(&cr); }
}
static BOOL(WINAPI* swap_interval)(int);
static void apply_vsync() { if (swap_interval) swap_interval(testing ? 0 : save.vsync); }
static void open_window(bool full) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASS c{};
    c.style = CS_OWNDC; c.lpfnWndProc = on_message; c.hInstance = GetModuleHandle(nullptr);
    c.hCursor = LoadCursor(nullptr, IDC_ARROW); c.hIcon = LoadIcon(c.hInstance, MAKEINTRESOURCE(1)); c.lpszClassName = L"Rewinders";
    RegisterClass(&c);
    wnd = CreateWindow(L"Rewinders", L"Rewinders", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, W, H, nullptr, nullptr, c.hInstance, nullptr);
    dc = GetDC(wnd);
    PIXELFORMATDESCRIPTOR p{sizeof p, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    if (!SetPixelFormat(dc, ChoosePixelFormat(dc, &p), &p)) fatal("No suitable graphics mode was found.");
    HGLRC old = wglCreateContext(dc);
    wglMakeCurrent(dc, old);
    auto make = (HGLRC(WINAPI*)(HDC, HGLRC, const int*))wglGetProcAddress("wglCreateContextAttribsARB");
    const int want[] = {0x2091, 3, 0x2092, 3, 0x9126, 1, 0};
    HGLRC gl = make ? make(dc, nullptr, want) : nullptr;
    if (!gl) fatal("Rewinders needs a graphics card with OpenGL 3.3 or newer.");
    wglMakeCurrent(dc, gl);
    wglDeleteContext(old);
    load_gl();
    swap_interval = (BOOL(WINAPI*)(int))wglGetProcAddress("wglSwapIntervalEXT"); apply_vsync();
    RAWINPUTDEVICE rid{1, 2, 0, wnd};
    RegisterRawInputDevices(&rid, 1, sizeof rid);
    if (!testing) set_fullscreen(full);
}
#else
static void set_fullscreen(bool on) {
    if (testing) return;
    if (on) {
        SDL_SetWindowFullscreen(wnd, SDL_WINDOW_FULLSCREEN_DESKTOP);
        SDL_ShowWindow(wnd);
        return;
    }
    SDL_SetWindowFullscreen(wnd, 0);
    int dw = save.win ? WIN_SIZES[save.win][0] : 1120, dh = save.win ? WIN_SIZES[save.win][1] : 630;
    SDL_Rect a{}; SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(wnd), &a);
    const float k = std::min(1.f, std::min(float(a.w) / dw, float(a.h) / dh));
    dw = int(dw * k); dh = int(dh * k);
    SDL_SetWindowSize(wnd, dw, dh);
    SDL_SetWindowPosition(wnd, a.x + (a.w - dw) / 2, a.y + (a.h - dh) / 2);
    SDL_ShowWindow(wnd);
}
static void apply_vsync() { SDL_GL_SetSwapInterval(testing ? 0 : (save.vsync ? 1 : 0)); }
static void open_window(bool full) {
    if (!getenv("SDL_VIDEODRIVER") && getenv("DISPLAY")) setenv("SDL_VIDEODRIVER", "x11", 0); // xwayland: gl + relative mouse just work
    if (SDL_Init(SDL_INIT_VIDEO) != 0) fatal(std::string("Couldn't open a window: ") + SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8); SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    wnd = SDL_CreateWindow("Rewinders", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
    if (!wnd) fatal(std::string("Couldn't open a window: ") + SDL_GetError());
    glctx = SDL_GL_CreateContext(wnd);
    if (!glctx) fatal("Rewinders needs a graphics card with OpenGL 3.3 or newer.");
    SDL_GL_MakeCurrent(wnd, glctx);
    load_gl();
    apply_vsync();
    { // window icon, best effort
        int iw = 0, ih = 0, ich = 0;
        unsigned char* px = stbi_load_from_memory(_binary_icon_png_start, int(_binary_icon_png_end - _binary_icon_png_start), &iw, &ih, &ich, 4);
        if (px) {
            SDL_Surface* ic = SDL_CreateRGBSurfaceWithFormatFrom(px, iw, ih, 32, iw * 4, SDL_PIXELFORMAT_ABGR8888);
            if (ic) { SDL_SetWindowIcon(wnd, ic); SDL_FreeSurface(ic); }
            stbi_image_free(px);
        }
    }
    if (!testing) set_fullscreen(full);
}
static void present() { if (!testing) SDL_GL_SwapWindow(wnd); }
static bool is_minimized() { return !testing && (SDL_GetWindowFlags(wnd) & SDL_WINDOW_MINIMIZED); }
#endif
static void toggle_fullscreen() { save.full = !save.full; set_fullscreen(save.full); write_save(); }

static Prog p_sky, p_solid, p_depth, p_fx, p_down, p_up, p_rays, p_final, p_ui;
static Target hdr, bloom[6], rays, shot;
static GLuint ms_fbo, ms_col, ms_depth, ubo, vao_empty, vao_fx, vbo_fx, vao_ui, vbo_ui, font_tex, shadow_fbo, shadow_tex;
static int rw, rh, made_w, made_h, made_aa = -1;

// what the 3D gets drawn at. in fullscreen the resolution setting picks this (stretched to the screen after),
// in a window the window itself is that size. the render scale slider goes on top
static void render_size(int& w, int& h) {
    const float s = roundf(save.scale * 20) / 20; // snap to 5% so dragging the slider doesn't rebuild buffers every frame
    const int base_h = save.full && save.win ? WIN_SIZES[save.win][1] : H;
    h = std::max(1, int(base_h * s)); w = std::max(1, int(base_h * s * W / std::max(1, H))); // keeps your screen's shape, so 16:10 doesn't stretch
}
static int made_rw, made_rh;
static void size_targets() {
    int want_w, want_h; render_size(want_w, want_h);
    if (made_w == W && made_h == H && made_aa == save.aa && made_rw == want_w && made_rh == want_h) return;
    made_w = W; made_h = H; made_aa = save.aa; made_rw = want_w; made_rh = want_h;
    rw = want_w; rh = want_h;
    make_target(hdr, rw, rh);
    for (int i = 0; i < 6; i++) make_target(bloom[i], rw >> (i + 1), rh >> (i + 1));
    make_target(rays, rw / 4, rh / 4);
    make_target(shot, W, H);
    if (ms_fbo) { glDeleteFramebuffers(1, &ms_fbo); glDeleteRenderbuffers(1, &ms_col); glDeleteRenderbuffers(1, &ms_depth); }
    static GLint most = 0; if (!most) glGetIntegerv(0x8D57, &most); // GL_MAX_SAMPLES
    const int n = save.aa ? std::min(1 << save.aa, (int)most) : 0;
    glGenFramebuffers(1, &ms_fbo); glBindFramebuffer(GL_FRAMEBUFFER, ms_fbo);
    glGenRenderbuffers(1, &ms_col); glBindRenderbuffer(GL_RENDERBUFFER, ms_col);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_RGBA16F, rw, rh);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, ms_col);
    glGenRenderbuffers(1, &ms_depth); glBindRenderbuffer(GL_RENDERBUFFER, ms_depth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, n, GL_DEPTH_COMPONENT32F, rw, rh);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, ms_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fatal("The graphics card refused the screen buffer.");
}

// --- text and menus ---
struct UiVtx { float x, y, u, v, r, g, b, a; };
struct Col { float r, g, b, a = 1; };
static std::vector<UiVtx> ui;
struct Glyph { float u, v, w; };
static Glyph glyphs[2][128];
static const float FONT_H[2] = {100, 44};
static float font_line[2];
static float VW = 1280; // menus are laid out on a 720 tall canvas
constexpr float VH = 720;
enum { BIG, SMALL };

#ifdef _WIN32
static void make_fonts() {
    const int TW = 2048, TH = 1024;
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), TW, -TH, 1, 32, BI_RGB};
    void* bits; HDC m = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(m, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    SelectObject(m, bmp);
    SetTextColor(m, 0xFFFFFF); SetBkColor(m, 0);
    int x = 4, y = 4;
    for (int f = 0; f < 2; f++) {
        HFONT font = CreateFontW(-(int)FONT_H[f], 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FF_SWISS, f ? L"Bahnschrift" : L"Bahnschrift Condensed");
        HGDIOBJ was = SelectObject(m, font);
        TEXTMETRIC tm; GetTextMetrics(m, &tm);
        font_line[f] = (float)tm.tmHeight;
        for (int c = 32; c < 127; c++) {
            wchar_t s = (wchar_t)c; SIZE z; GetTextExtentPoint32W(m, &s, 1, &z);
            if (x + z.cx + 8 > TW) { x = 4; y += tm.tmHeight + 6; }
            TextOutW(m, x, y, &s, 1);
            glyphs[f][c] = {float(x) / TW, float(y) / TH, float(z.cx)};
            x += z.cx + 8;
        }
        x = 4; y += tm.tmHeight + 6;
        SelectObject(m, was);
        DeleteObject(font);
    }
    GdiFlush();
    std::vector<uint8_t> px(TW * TH);
    for (int i = 0; i < TW * TH; i++) px[i] = ((uint8_t*)bits)[i * 4];
    DeleteDC(m); DeleteObject(bmp);
    glGenTextures(1, &font_tex); glBindTexture(GL_TEXTURE_2D, font_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, TW, TH, 0, GL_RED_, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
#else
static void make_fonts() {
    const int TW = 2048, TH = 1024;
    std::vector<uint8_t> px(TW * TH, 0);
    int x = 4, y = 4;
    for (int f = 0; f < 2; f++) {
        const unsigned char* data = f ? _binary_font_small_ttf_start : _binary_font_big_ttf_start;
        stbtt_fontinfo font;
        if (!stbtt_InitFont(&font, data, stbtt_GetFontOffsetForIndex(data, 0))) fatal("The font is missing from the game file.");
        // bahnschrift's line box is ~1.2x its em size. same here, so the menus keep the sizes they were laid out with
        const float scale = stbtt_ScaleForPixelHeight(&font, FONT_H[f] * 1.2f);
        int asc = 0, desc = 0, gap = 0;
        stbtt_GetFontVMetrics(&font, &asc, &desc, &gap);
        font_line[f] = ceilf((asc - desc) * scale);
        const int cell_h = int(font_line[f]);
        const int baseline = int(lroundf(asc * scale)); // from the top of the cell; matches how text() maps the whole cell onto its quad
        std::vector<unsigned char> glyph;
        for (int c = 32; c < 127; c++) {
            int adv = 0, lsb = 0;
            stbtt_GetCodepointHMetrics(&font, c, &adv, &lsb);
            const int gw = std::max(1, int(ceilf(adv * scale)));
            if (x + gw + 8 > TW) { x = 4; y += cell_h + 6; }
            if (y + cell_h + 6 > TH) fatal("The font atlas is full.");
            int bx0 = 0, by0 = 0, bx1 = 0, by1 = 0;
            stbtt_GetCodepointBitmapBox(&font, c, scale, scale, &bx0, &by0, &bx1, &by1);
            const int bw = bx1 - bx0, bh = by1 - by0;
            if (bw > 0 && bh > 0) {
                glyph.assign(size_t(bw) * bh, 0);
                stbtt_MakeCodepointBitmap(&font, glyph.data(), bw, bh, bw, scale, scale, c);
                for (int row = 0; row < bh; row++) {
                    const int dy = baseline + by0 + row;
                    if (dy < 0 || dy >= cell_h) continue;
                    for (int col = 0; col < bw; col++) {
                        const int dx = bx0 + col; // relative to the pen position (cell left)
                        if (dx < 0 || dx >= gw) continue;
                        px[(y + dy) * TW + (x + dx)] = glyph[size_t(row) * bw + col];
                    }
                }
            }
            glyphs[f][c] = {float(x) / TW, float(y) / TH, float(gw)};
            x += gw + 8;
        }
        x = 4; y += cell_h + 6;
    }
    glGenTextures(1, &font_tex); glBindTexture(GL_TEXTURE_2D, font_tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, TW, TH, 0, GL_RED_, GL_UNSIGNED_BYTE, px.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}
#endif
static void ui_tri(float ax, float ay, float bx, float by, float cx, float cy, Col c) {
    ui.push_back({ax, ay, -1, 0, c.r, c.g, c.b, c.a}); ui.push_back({bx, by, -1, 0, c.r, c.g, c.b, c.a}); ui.push_back({cx, cy, -1, 0, c.r, c.g, c.b, c.a});
}
static void ui_grad(float x, float y, float w, float h, Col a, Col b, bool sideways) {
    auto v = [&](float px, float py, bool end) { Col c = end ? b : a; ui.push_back({px, py, -1, 0, c.r, c.g, c.b, c.a}); };
    v(x, y, false); v(x + w, y, sideways); v(x + w, y + h, true);
    v(x, y, false); v(x + w, y + h, true); v(x, y + h, !sideways);
}
static void ui_rect(float x, float y, float w, float h, Col c) { ui_grad(x, y, w, h, c, c, false); }
static void ui_disc(float x, float y, float r, Col c) {
    for (int i = 0; i < 32; i++) ui_tri(x, y, x + cosf(TAU * i / 32) * r, y + sinf(TAU * i / 32) * r, x + cosf(TAU * (i + 1) / 32) * r, y + sinf(TAU * (i + 1) / 32) * r, c);
}
static float text_w(int f, float px, const std::string& s) { float w = 0; for (char c : s) if (c >= 32 && c < 127) w += glyphs[f][c].w; return w * px / FONT_H[f]; }
// align: 0 left, 1 center, 2 right. y = top of the line
static void text(int f, float x, float y, float px, const std::string& s, Col c, int align = 0, bool shadow = true) {
    if (align) x -= text_w(f, px, s) * align / 2;
    float k = px / FONT_H[f], h = font_line[f] * k;
    const float around[9][2] = {{0.062f, 0}, {-0.062f, 0}, {0, 0.07f}, {0, -0.055f}, {0.045f, 0.05f}, {-0.045f, 0.05f}, {0.045f, -0.04f}, {-0.045f, -0.04f}, {0, 0}};
    for (int pass = shadow ? 0 : 8; pass < 9; pass++) {
        float s1 = std::min(px, 40.f), cx = x + around[pass][0] * s1, cy = y + around[pass][1] * s1;
        Col q = pass == 8 ? c : Col{0.05f, 0.045f, 0.04f, c.a * 0.8f};
        for (char ch : s) if (ch >= 32 && ch < 127) {
            Glyph g = glyphs[f][ch];
            float w = g.w * k, u1 = g.u + g.w / 2048, v1 = g.v + font_line[f] / 1024;
            float quad[6][4] = {{cx, cy, g.u, g.v}, {cx + w, cy, u1, g.v}, {cx + w, cy + h, u1, v1}, {cx, cy, g.u, g.v}, {cx + w, cy + h, u1, v1}, {cx, cy + h, g.u, v1}};
            for (auto& v : quad) ui.push_back({v[0], v[1], v[2], v[3], q.r, q.g, q.b, q.a});
            cx += w;
        }
    }
}
