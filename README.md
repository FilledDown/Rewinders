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
| Shift | Slide. Press it just before a big landing to roll and keep your speed. |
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
| `code/sim.h` | All the rules: arena, movement, fighting, clocks, rewind, bots. It has no graphics, so a server could run it. |
| `code/main.cpp` | Input, drawing the world, sound cues |
| `code/anim.h` | Fighter poses, your hands, the camera |
| `code/screens.h` | The HUD and menus |
| `code/models.h` | The station, train, fighters and gloves, built from triangles |
| `code/shaders.h` | Lighting and effects |
| `code/audio.h` | Every sound, made from scratch at startup |
| `REWINDERS - Game Design.md` | The full plan |

## License

MIT. See `LICENSE`.