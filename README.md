# Rewinders

Your clock is your life. Kill to refill it. Spend it to rewind.

Eight wind-up tin fighters share one railway station, and each has 20 seconds left. A kill winds you back to 20. At zero, you stop. You can pay 5 seconds to rewind yourself to where you stood 2.5 seconds ago.

This is the first playable prototype: one arena, six weapons, and seven bots. Online play is not built yet.

## Play

Build it (below), then run `Rewinders.exe`.

| Key | Does |
|---|---|
| W A S D | Run |
| Space | Jump |
| Shift | Slide. Jump out of a slide to keep the speed. |
| Left mouse | Shoot |
| Right mouse | Aim |
| Q | Rewind |
| E | Crank (melee) |
| R | Reload |
| 1, 2 | Swap weapon |
| Tab | Scores |
| Esc | Pause |

## Build

You need Windows and Visual Studio 2022 with C++. Run `code\build.bat`. There is no engine and nothing else to install.

`Rewinders.exe --test <folder>` checks the rules, lets bots play a match, and saves a log and pictures in that folder.

## Where things are

| File | What it holds |
|---|---|
| `code/sim.h` | All the rules: arena, movement, weapons, clocks, rewind, bots. It has no graphics, so a server could run it. |
| `code/main.cpp` | Input, camera, drawing, menus |
| `code/models.h` | The station, train, fighters and weapons, built from triangles |
| `code/shaders.h` | Lighting and effects |
| `code/audio.h` | Every sound, made from scratch at startup |
| `REWINDERS - Game Design.md` | The full plan |

## License

MIT. See `LICENSE`.