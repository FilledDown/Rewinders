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
| What does speed look like? | Twin ribbons from the key's loops, shards, and clock faces stamped on the world. | Only this game could have them. |
| What's on screen? | The clock. The rest appears when needed. | You should be looking at the game. |
| Dash button? | Shift: slide on the ground, dash in the air. | One button for "go". |

## Stages

| Stage | State |
|---|---|
| 1. Audit and plan | Done |
| 2. Movement foundation | Done |
| 3. Advanced movement, effects, camera | Done |
| 4. Combat | Done: each glove's smash is its own move, four finishers, the clock-reset moment |
| 5. Maps | Two: Terminus and Skyline. Both built in code. |
| 6. Menus, skins, progression | Done: clean menus, six fighters, twelve paints, ribbons, finishers, titles, levels, mastery. Menus designed in Figma (https://www.figma.com/design/AkGnlbmjKKDw6rbeAlpdwa). Fighters, gloves and 25 animations made in Blender. |
| 7. Modes and online | Five modes. Online for up to eight: one player hosts and has the last word. |
| 8. Polish | Ongoing |

## Not built, and why

- **Matchmaking, ranked, accounts, parties.** They need a server that is always on, which costs money every month, and an owner's account to run it.
- **Emotes, victory poses, hats, seasons.** Worth making once people come back to play.
- **Lag compensation.** The host judges hits by where people are on its screen. Fine on a home network, less fair across the world.

## Known weak spots

- Nobody but bots has played it.
- Online has been tested with both ends on one PC, not between two houses.
- The clock ends about 4% of lives. The goal is 10 to 15%.
- On Skyline, bots fall too often: about a third of deaths there.
- Bots don't wall run or ride zip lines on purpose.
