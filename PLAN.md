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
| 3. Advanced movement, effects, camera | Done. Needs a person to judge the feel. |
| In-game HUD (from stage 6) | Done early, because clutter hid the movement |
| 4. Combat: gloves that play differently, finishers, the clock-reset moment | **Next** |
| 5. Maps: rebuild Terminus for speed, then a second map. Blender props. | |
| 6. Menus designed in Figma, skins, progression | |
| 7. Team and elimination modes, online play | |
| 8. Polish | |

Online play is the biggest single piece: a server, lag handling, accounts and hosting that costs money every month.

## Known weak spots

- Nobody but bots has played the new movement.
- Bots vault, climb and dash, but don't wall run or ride zip lines on purpose.
- The clock ends about 5% of lives. The goal is 10 to 15%.
- The menus still have the toy-block look and don't match the new HUD.
