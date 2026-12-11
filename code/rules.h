// Every number that sets how the game plays.
#pragma once
#include "core.h"

constexpr int PLAYERS = 8;
constexpr float TICK = 1 / 60.f, LIFE = 20, FINAL_LIFE = 10, FINAL = 45;
constexpr float GRAVITY = 20, RUN = 9, FLOW = 4.5f, SLIDE = 12.5f, TOP_SPEED = 18, JUMP = 7.6f, STEP = 0.55f, CLIMB = 1.65f, VAULT_UP = 1.35f, MANTLE_UP = 2.3f, HARD_FALL = 9.5f, WIDE = 0.4f, TALL = 1.8f, LOW = 1.2f;
constexpr float REWIND_COST = 5, REWIND_TIME = 0.35f, REWIND_BACK = 2.5f, REWIND_WAIT = 4;
constexpr float EARSHOT = 14, WARN = 8; // how far ticking carries; below WARN seconds you sense the nearest enemy
constexpr float HX = 30, HZ = 22; // half the arena's size
constexpr float DASH_TIME = 0.15f, DASH_SPEED = 19, DASH_WAIT = 2.2f;

// Every way to play. lives: 0 means come back forever. goal: kills to win, 0 for none.
struct Mode { const char *name, *what; bool teams; int lives; bool clock; int goal; float secs, gravity; };
inline const Mode MODES[] = {
    {"Rewinders", "A kill refills your clock. First to 25.", false, 0, true, 25, 300, 1},
    {"Team Rewinders", "Four against four. Your kills give your team time. First to 50.", true, 0, true, 50, 300, 1},
    {"Elimination", "Three lives each. Last one running wins.", false, 3, true, 0, 300, 1},
    {"Free for All", "No clock to worry about. First to 25.", false, 0, false, 25, 300, 1},
    {"Moon", "Rewinders with hardly any gravity.", false, 0, true, 25, 300, 0.45f},
};
constexpr int MODE_COUNT = 5;
