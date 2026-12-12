// all the gameplay numbers live here. balance changes go in this file
#pragma once
#include "core.h"

constexpr int PLAYERS = 8;
constexpr float TICK = 1 / 60.f, LIFE = 20, FINAL_LIFE = 10, FINAL = 45;
constexpr float GRAVITY = 20, RUN = 8, FLOW = 3.5f, SLIDE = 11.5f, TOP_SPEED = 16, JOG = 0.62f, SPRINT_UP = 1.1f, JUMP = 7.6f, STEP = 0.55f, CLIMB = 1.65f, VAULT_UP = 1.35f, MANTLE_UP = 2.3f, HARD_FALL = 9.5f, WIDE = 0.4f, TALL = 1.8f, LOW = 1.2f;
constexpr float RESPAWN = 3; // seconds dead: the death cam watches your killer this long
constexpr float REWIND_COST = 5, REWIND_TIME = 0.35f, REWIND_BACK = 2.5f, REWIND_WAIT = 4;
constexpr float EARSHOT = 14, WARN = 8; // how far ticking carries; below WARN seconds you sense the nearest enemy
constexpr float HX = 40, HZ = 30; // half the biggest arena's size
constexpr int GX = int(HX * 2), GZ = int(HZ * 2); // the bots' map of where you can stand, one cell a metre
constexpr float HIT_SLACK = 0.45f, ARC_SLACK = 0.12f; // blows reach a little further and wider than they look, so hitting feels fair
constexpr float DASH_TIME = 0.15f, DASH_SPEED = 17, DASH_WAIT = 2.2f;
// Attack cooldown, like Minecraft: after each swing a bar refills at your weapon's speed. Swing at CLEAN or more and the hit is clean;
// earlier, it's weak (WEAK_FLOOR of the damage at an empty bar, rising with the bar).
constexpr float CLEAN = 0.8f, WEAK_FLOOR = 0.2f;

// Every way to play. lives: 0 means come back forever. goal: kills to win (seconds taken, with a clock), 0 for none.
// seats: how many fight (the rest of the 8 slots sit out). ltm: a limited-time mode, only reachable from the ad on Home
struct Mode { const char *name, *what; bool teams; int lives; bool clock; int goal; float secs, gravity; int seats = PLAYERS; bool ltm = false; };
inline const Mode MODES[] = {
    {"Rewinders", "Every hit takes their time. First to take ten minutes of it.", false, 0, true, 600, 300, 1},
    {"Team Rewinders", "Four against four. Take twenty minutes of theirs as a team.", true, 0, true, 1200, 300, 1},
    {"Elimination", "Three lives each. Last one running wins.", false, 3, true, 0, 300, 1},
    {"Free for All", "No clock to worry about. First to 25.", false, 0, false, 25, 300, 1},
    {"Low Gravity", "Rewinders, but everyone floats.", false, 0, true, 600, 300, 0.45f},
    {"1v1", "Just you and one other person. First to take three minutes of their time.", false, 0, true, 180, 240, 1, 2, true},
};
constexpr int MODE_COUNT = 6, MODE_PICKS = 5, MODE_1V1 = 5; // MODE_PICKS: the normal ones you can choose. LTMs sit after them
constexpr int FIGHTER_COUNT = 10, TRAIL_COUNT = 10, TRAIL_NONE = 4, FINISHER_COUNT = 10, VICTORY_COUNT = 10, AURA_COUNT = 10, SKIN_COUNT = 24; // what the shop sells

// Styles: what you roll for. The rarer the tier, the more it gives you, and the stronger the players you are matched with.
enum { COMMON, RARE, EPIC, LEGENDARY, MYTHIC, TIERS };
inline const char* TIER_NAMES[TIERS] = {"Common", "Rare", "Epic", "Legendary", "Mythic"};
constexpr float TIER_ODDS[TIERS] = {0.52f, 0.28f, 0.13f, 0.055f, 0.015f};
enum { NO_POWER, BLINK, QUAKE, CLOAK, UNSTOPPABLE, STASIS, DOUBLE, ZERO_HOUR };
// Everything is a multiple of normal, except hp and leech. power is what F does, every `wait` seconds.
struct Style { const char *name, *what; int tier; float dmg, speed, hp, dash, clock, steal, leech; int power; float wait; const char* does; };
inline const Style STYLES_[] = {
    {"Unset", "A watch nobody has set yet. No edge.", COMMON, 1, 1, 0, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Quickset", "4% faster. Named for the crown that jumps the hour hand.", COMMON, 1, 1.04f, 0, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Hard Tick", "5% more damage. A loud, heavy beat.", COMMON, 1.05f, 1, 0, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Shockproof", "10 more health. Built to take a knock.", COMMON, 1, 1, 10, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Heavy Movement", "10% more damage. The thickest gears there are.", RARE, 1.10f, 1, 0, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Gaining", "8% faster. A watch that runs fast is gaining.", RARE, 1, 1.08f, 0, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Steel Case", "20 more health. Armour round the works.", RARE, 1, 1, 20, 1, 1, 1, 0, NO_POWER, 0, ""},
    {"Borrowed Time", "Steals 60% more time from behind.", RARE, 1, 1, 0, 1, 1, 1.6f, 0, NO_POWER, 0, ""},
    {"Skip", "6% faster, dash recharges 30% faster. A quartz hand skips from second to second.", EPIC, 1, 1.06f, 0, 0.7f, 1, 1, 0, BLINK, 8, "Blink: jump seven metres forward"},
    {"Grand Strike", "10% more damage. The clock that strikes the hour.", EPIC, 1.10f, 1, 0, 1, 1, 1, 0, QUAKE, 10, "Quake: knock everyone near you flying"},
    {"Self-Winding", "Heals for a quarter of the damage you do. Powered by your own moving.", EPIC, 1, 1, 0, 1, 1, 1, 0.25f, NO_POWER, 0, ""},
    {"Skeleton", "8% faster, 6% more damage. A watch you can see straight through.", LEGENDARY, 1.06f, 1.08f, 0, 1, 1, 1, 0, CLOAK, 14, "Cloak: almost invisible for three seconds"},
    {"Perpetual", "30 more health, 10% more damage. Never needs setting, never stops.", LEGENDARY, 1.10f, 1, 30, 1, 1, 1, 0, UNSTOPPABLE, 14, "Unstoppable: nothing moves or stuns you for three seconds"},
    {"Slow Beat", "Your clock runs 20% slower. Fewer ticks to the hour.", LEGENDARY, 1, 1.04f, 0, 1, 0.8f, 1, 0, STASIS, 13, "Stasis: slow everyone near you"},
    {"Split Second", "10% more damage, 6% faster. Two hands, one of them doubles back.", MYTHIC, 1.10f, 1.06f, 0, 0.85f, 1, 1.3f, 0, DOUBLE, 9, "Double: send out an echo without rewinding"},
    {"Midnight", "8% faster, clock runs 15% slower. The moment every hand stops.", MYTHIC, 1.05f, 1.08f, 10, 1, 0.85f, 1, 0, ZERO_HOUR, 15, "Midnight: freeze everyone near you"},
};
constexpr int STYLE_COUNT = 16;
// Leagues: you are matched by the best style you own. These are how good the bots are when they fill in.
constexpr float LEAGUE_SKILL[TIERS] = {0.2f, 0.4f, 0.6f, 0.8f, 0.95f};
constexpr int COINS_KILL = 10, COINS_REWIND = 5, COINS_WIN = 100, COINS_LOSS = 25, KILLS_PER_ROLL = 10, DUPLICATE[TIERS] = {25, 60, 150, 400, 1000};
