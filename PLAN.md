# Rewinders: the plan

Order of importance: movement, combat, the clock, maps, online play, a quiet screen, cosmetics, more modes.

## Where things stood (audit, 2026-12-10)

- **Technology:** C++ with OpenGL and nothing else. No engine. Windows only. Keeping it.
- **Rules:** run at a fixed 60 times a second, apart from the graphics. A server can run them alone, which is what online play needs.
- **Online:** nothing exists yet. Seven bots fill every match.
- **Maps:** one, Terminus. Built from boxes in code.
- **Tests:** `Rewinders.exe --test <folder>` checks the rules, plays bot matches and saves pictures.

## Decisions

| Question | Decision | Why |
|---|---|---|
| Guns or fists? | Fists. "Ranged" means long reach, not guns. | Asked for directly, and it keeps fights close and moving. |
| Grapple? | No. Smashing a wall or the floor throws you off it instead. | It does the same job, costs wind-up time, and uses the fists you already have. |
| What does speed look like? | Twin ribbons behind a fighter, shards, and clock faces stamped on the world. | Only this game could have them. |
| What's on screen? | The clock. The rest appears when needed. | You should be looking at the game. |
| Dash button? | Shift: slide on the ground, dash in the air. | One button for "go". |

## Stages

| Stage | State |
|---|---|
| 1. Audit and plan | Done |
| 2. Movement foundation | Done |
| 3. Advanced movement, effects, camera | Done |
| 4. Combat | Done: each weapon's smash is its own move, four finishers, the clock-reset moment |
| 5. Maps | Two: Terminus and Skyline. Both built in code. |
| 6. Menus, skins, progression | Done: clean menus, six fighters, twelve colours, trails, finishers, titles, levels, mastery. The layout started in Figma (https://www.figma.com/design/AkGnlbmjKKDw6rbeAlpdwa), which still shows the old colours. Fighters, weapons and 45 animations made in Blender. |
| 7. Modes and online | Five modes. Online for up to eight: one player hosts and has the last word. |
| 8. Polish | Ongoing |
| 9. New direction | Done: competitive look instead of a toy one, skinned fighters, martial-arts animation, attacks that depend on movement, echoes, coins, rolls, sixteen styles, a shop, leagues |
| 15. Clean hits (1.2.1) | Done: Minecraft-style attack bar per weapon (Pistons 0.62 s, Sonics 0.5 s, Anvils 0.95 s, Talons 0.45 s); 80% or more is a clean hit, earlier is weak (20% damage rising with the bar, no stagger, half knockback); combos only build on clean hits; rhythm, mashing, winded and counters removed; calmer springs, hit-stop, shake, knockback and sparks |
| 14. Accounts (1.2) | Done: local accounts with salted PBKDF2 passwords and a remembered session (accounts.h); weekly name changes; profile pictures (avatar.h, stb_image) sent online at 32x32 and shown in the player list; friends and recently-met lists (friends.h); a 3-second death cam on your killer with their health, clock and style; spectating when out in Elimination; a timing bar and hit counter under the crosshair; separate sounds for hitting and being hit; punches re-timed to land on the hit; a per-frame joint speed limit; Depot dressed; per-map boundaries and falling out of any map counts as a death (this fixed guests drifting out of Terminus); Progress moved into Profile; Quit on Home; fighters and styles renamed for watch parts |
| 13. The Armory (1.1) | Done: one style slot (a roll replaces it); Profile tab with stats, name, title and privacy (findable rooms, anonymous online, streamer mode); rooms with names and passwords, found by the host's name through the match server or on your network; a Steam hook (steam.h) that uses your Steam name when steam_api64.dll is present; 24 glove skins in five rarities with fist effects, sold six a day in a 24-hour Armory; a skin locker on Loadout; every shop item, effect and skin rendered as a picture; a finisher burst for each finisher; richer auras; a photo for Depot; header overlap fixed |
| 12. Rhythm (1.0) | Done: anti-mash combat (presses before 45% of a swing are mashes; two winds you for 0.45 s; presses in the sweet spot build rhythm, up to +40% damage; misses add recovery; jabs interrupt; hitting a wind-up is a Counter); bigger hit zones; a jog that builds into a sprint and lower top speeds; Depot, an 80 by 60 m container yard; more cover on Terminus and Skyline; ten auras as a Drip shelf, synced online, with a gold mark on name tags; your own .mp3/.ogg music; a rude-name filter on every name (yours, network, save); a seal on the save file |
| 11. Ready to fight (0.9) | Done: fullscreen loading screen; sign-in with your name and names over everyone's heads; hints for what you're doing, until you've done it three times; Controls moved into Settings, Settings in four short tabs, Progress as cards; C slides and Shift only dashes in the air; ten fighters (Static, Ronin, Monarch, Vandal added in Blender), ten trails, ten finishers, ten victory animations (art/victory.py) as a new shop shelf; blows re-keyed so the hips lead and the fist arcs and settles; a fix for arms jumping after hit-stop |
| 10. Block Party (0.8) | Done: block fighters; a motion layer on top of the clips (wind-up, drive and follow-through on every blow, hit-stop, knockback with a head whip, the head leading turns, hip sway, breathing, spring-driven first-person arms); kill slow motion offline; recorded CC0 sounds and four music tracks (art/sounds/CREDITS.md); a block logo; Home with Find Match, Practice and With Friends, each opening a mode and map picker; a Community page with news, a daily job, a featured mode worth +50% coins, and links; a daily shop deal, coin shower and SOLD stamp |

## Not built, and why

- **Steam itself.** steam.h is ready, but the game needs a Steamworks account and App ID, and steam_api64.dll from the Steamworks SDK beside the exe.
- **A public match server.** Rooms and Find Match work across the internet once someone runs `Rewinders.exe --lobby` on a PC everyone can reach (UDP 27021 open).

- **Online accounts.** Signing in names your fighter on this PC. Accounts that follow you to another computer need a server.

- **A Discord server.** The Community page has the button; it stays greyed out until an invite link goes in `DISCORD` in code/home.h.
- **The code on GitHub.** The Community page links to github.com/FilledDown/rewinders, which exists only once the repo is pushed.

- **An always-on match server.** The matchmaker is written and tested, but somebody has to run it on a PC that everyone can reach.
- **Accounts.** Coins and styles live in a file on each player's PC, so a cheat could edit it. Stopping that needs accounts on a server.
- **Emotes, victory poses, hats, seasons.** Worth making once people come back to play.
- **Lag compensation.** The host judges hits by where people are on its screen. Fine on a home network, less fair across the world.

## Known weak spots

- Nobody but bots has played it.
- Online has been tested with both ends on one PC, not between two houses.
- The clock ends about 3% of lives. The goal is 10 to 15%.
- On Skyline, bots fall too often: about a third of deaths there.
- Bots don't wall run or ride zip lines on purpose.
