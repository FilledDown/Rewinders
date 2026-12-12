# plan / notes

Rough priority order: movement > combat > the clock > maps > online > clean UI > cosmetics > more modes.

## decisions so far

- **C++ and OpenGL, no engine, Windows only.** Sticking with it.
- **Sim runs at a fixed 60Hz**, separate from rendering. That's what makes online work: the host just runs sim.h.
- **Fists, no guns.** "Ranged" just means a glove with longer reach. Keeps fights close.
- **No grapple.** Smashing a wall or the floor launches you off it instead, same idea but it uses the fists.
- **Speed effects:** twin ribbons, shards and clock faces stamped on the world. Wanted something only this game has.
- **HUD:** the clock is always there, everything else pops in when it matters.
- **Slide is C, dash is Shift in the air.** Used to be one button, too many accidental slides.
- **Time is the score (1.3).** It played like a normal FFA with a timer bolted on, so now every hit moves seconds from them to you and the scoreboard counts seconds taken.

## changelog

**1.3 Time is the score**
- every hit steals time (clean 1s, smash 3s, weak 0.4s), a kill takes their whole clock + 5. score = seconds taken, goal 600 (1200 for teams)
- perfect block takes 1s from the attacker
- green number by the dial whenever you gain time, red when you lose it
- podium after the match (top 3 on blocks, cards pop in 3rd, 2nd, then 1st) then a Halo style results table
- rebindable keys, two per action, swaps if the key is already used
- video settings: display mode, window size, render scale, vsync, frame cap, fps counter, AA, shadows, glow, sun rays, brightness. F11 / Alt+Enter for fullscreen
- fix: a comment in fight() was swallowing the cooldown code since 1.2.1, so guard_cd/kick_cd/special_cd never went down. that's the "sometimes I can't block" bug
- fix: holding slide chained slides forever, now needs a fresh press
- fix: same account could be open in two windows and join its own match. named mutex per account now
- green clock icon

**1.2.1 Clean hits**
- Minecraft style attack bar per glove (Pistons 0.62s, Sonics 0.5s, Anvils 0.95s, Talons 0.45s). 80%+ is clean, earlier hits are weak
- combos only build on clean hits. ripped out rhythm, mashing, winded and counters
- calmer hit-stop/shake/knockback

**1.2 Accounts**
- local accounts, PBKDF2 passwords, remembered session
- profile pictures (sent online at 32x32), friends + recently played
- 3s death cam on your killer, spectating when you're out in Elimination
- per-map boundaries, falling out of the map counts as a death (fixed guests drifting off Terminus)
- fighters and styles renamed after watch parts

**1.1 The Armory**
- one style slot, Profile tab, privacy options (findable rooms, anon online, streamer mode)
- named + passworded rooms, Steam name hook (steam.h)
- 24 glove skins, six a day in the Armory

**1.0 Rhythm**
- anti mash combat (since replaced by the attack bar), Depot map, auras, your own music, name filter, save file seal

**0.9 Ready to fight** - loading screen, sign in, names over heads, hints, settings tabs, ten fighters/trails/finishers/victories
**0.8 Block Party** - block fighters, motion layer on top of the clips, real sounds + music, new home screen, community page, daily deal
**earlier** - movement, combat, Terminus and Skyline, menus, modes, online for 8

The first menu layout was done in Figma: https://www.figma.com/design/AkGnlbmjKKDw6rbeAlpdwa (colours are old)

## not done yet

- **Steam.** steam.h is ready, needs a Steamworks account, an App ID and steam_api64.dll next to the exe
- **Public match server.** `--lobby` works, somebody just has to host it somewhere
- **Discord button.** Needs an actual invite link in `DISCORD` in code/home.h (the server ID isn't enough)
- **Online accounts.** Accounts and saves are local, so someone determined can edit their save. Fixing that properly needs a server
- **Lag compensation.** Host judges hits from its own view. Fine on LAN, less fair long distance
- emotes, hats, seasons... later, if people stick around

## known problems

- basically only bots have played it so far
- online only tested with both ends on one PC
- clock deaths are a bit low, aiming for 10-15% of lives
- bots fall off Skyline way too much (about a third of their deaths there)
- bots don't wall run or use zip lines on purpose
- the 1.3 time numbers are a first guess, need real matches to tune
