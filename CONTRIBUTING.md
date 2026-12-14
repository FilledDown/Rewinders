# Contributing to Rewinders

Thanks for wanting to help. This is a small project, so the rules are simple.

## Before you start

- **Small fixes** (a bug, a typo, a number that feels off): just send a PR.
- **Anything bigger** (a new mode, a new map, reworking a system): open an issue or ask in the Discord first, so nobody builds the same thing twice or something that won't get merged.
- Discord: https://discord.gg/Sj6kK2Nxnm

## Building

You need Windows and Visual Studio 2022 with the "Desktop development with C++" workload. Nothing else.

```
code\build.bat
```

That builds `Rewinders.exe` in the root folder. If the game is already running, build somewhere else:

```
code\build.bat C:\temp\Rewinders.exe
```

## Testing

Run this before every PR:

```
Rewinders.exe --test some_folder
```

It runs the rule checks and a bunch of bot matches in a hidden window, then saves `log.txt` and screenshots of every screen into the folder. Every check line must say `ok`. If you changed something you can see, look through the screenshots too.

If you add a feature, add a check for it in `code/selftest.h`. Most checks are a few lines: set up a `World`, step it, `check(condition, "what should be true")`.

## How the code is laid out

- `code/sim.h` and the files it pulls in (`movement.h`, `combat.h`, `bots.h`, `arena.h`, `rules.h`) are the game itself. **No graphics, sound or input in there.** `World::step` only takes one `Input` per player and runs at a fixed 60 ticks a second. That's what lets the host run the match for everyone online, so keep it that way.
- `code/rules.h` holds the gameplay numbers. Balance changes go there.
- Everything else is the client: drawing, menus, sound, input.
- `code/net.h` is online play. The host runs the sim and guests only send inputs. **If you change any struct that goes over the network (including `Body` in sim.h), bump `MAGIC` in `code/lobby.h`** so old and new versions don't try to talk to each other.
- `code/lobby.h` is the matchmaker and the packets it shares with the game. It also builds on linux for the always-on server (`server/`), so keep game code and Windows-only stuff out of it. A GitHub Action builds it on Ubuntu whenever it changes.
- Releases: bump `VERSION` in `code/updates.h`, then tag the release `vX.Y`. The game compares the two to tell players an update is out.

## Code style

- Match the code around you. Short functions, `static` everything, headers included once from `main.cpp`.
- No new libraries or engines. The only third party code is the stb and dr_mp3 single-file libraries in `code/`.
- Comments are for *why*, not *what*. Keep them short and lowercase like the rest.
- Keep whatever line endings a file already has (most are CRLF).

## Art and sound

- Fighters, gloves and animations are Python scripts in `art/` that Blender runs: `blender --background --python art/build.py`. That writes `art/art.bin`, which gets packed into the exe. Commit the scripts and the new `art.bin`.
- Sounds and music must be **CC0** (public domain). Put the file in `art/sounds/`, add a line to `art/sounds/CREDITS.md`, then run `python art/sounds.py` (needs `pip install soundfile numpy`) to rebuild `art/sounds.bin`.

## Pull requests

- One thing per PR.
- Say what you changed and why, and how you tested it. A screenshot or clip helps a lot for anything visual.
- Keep commit messages short and plain, like "fix block not working after release".

Once a PR is merged you'll get the Contributor role on the Discord.

## License

Rewinders is MIT licensed. By sending a PR you agree your contribution is under the same license.
