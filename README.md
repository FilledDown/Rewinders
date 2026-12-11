# Rewinders

Your clock is your life. Kill to refill it. Spend it to rewind.

Eight wind-up tin fighters share one railway station, and each has 20 seconds left. A kill winds you back to 20. At zero, you stop. You can pay 5 seconds to rewind yourself to where you stood 2.5 seconds ago.

This is the first playable prototype: one arena, hand-to-hand fighting with four kinds of gloves, and seven bots. Online play is not built yet.

## Play

Build it (below), then run `Rewinders.exe`.

| Key | Does |
|---|---|
| W A S D | Run. Speed builds the longer you keep it. |
| Space | Jump. By a wall, kick off it. Hold it near a wire to ride the wire. |
| Shift | Slide. In the air, dash. Just before a big landing, roll. |
| Smash a wall or the floor | Throws you off it |
| Run at something | Vault it, or climb it if you jump first |
| Jump beside a wall | Run along it |
| Left mouse | Punch. The third in a row is a hook. Keep holding after a punch to wind up a smash. |
| Right mouse | Block. Block at the last moment to stun the attacker. |
| Q | Rewind |
| E | Kick. Breaks a block. |
| 1 to 4 | Choose gloves while you wait to come back |
| Tab | Scores |
| Esc | Pause |

## Build

You need Windows and Visual Studio 2022 with C++. Run `code\build.bat`. There is no engine and nothing else to install.

`Rewinders.exe --test <folder>` checks the rules, lets bots play a match, and saves a log and pictures in that folder.

## Where things are

| File | What it holds |
|---|---|
| `code/rules.h` | Every number that sets how the game plays |
| `code/sim.h` | The match: players, clocks, rewind, the train. It and the next four have no graphics, so a server could run them. |
| `code/movement.h`, `combat.h`, `bots.h`, `arena.h` | Moving, fighting, computer players, the station |
| `code/main.cpp` | Input, drawing the world, sound cues |
| `code/anim.h` | Fighter poses, your hands, the camera |
| `code/effects.h` | Ribbons, shards and clock faces |
| `code/hud.h`, `screens.h` | The HUD, and the menus |
| `code/models.h` | The station, train, fighters and gloves, built from triangles |
| `code/shaders.h` | Lighting and effects |
| `code/audio.h` | Every sound, made from scratch at startup |
| `PLAN.md` | What is done and what is next |
| `REWINDERS - Game Design.md` | The full design |

## License

MIT. See `LICENSE`.