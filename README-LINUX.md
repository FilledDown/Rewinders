# Rewinders on Linux

Native Linux port of [FilledDown/Rewinders](https://github.com/FilledDown/Rewinders) (upstream `v1.8.1`, `main` @ `7fc979a`).
Same game, same online protocol, same save format — no Wine, no emulation.

Demo: [`linux/demo.mp4`](linux/demo.mp4) — the port running on Arch Linux (Hyprland/XWayland): launcher, loading screen, practice setup, a match, pause menu, matchmaking.

## Build

Needs a C++20 compiler and these dev packages:

- Arch: `sudo pacman -S base-devel sdl2 libgl libcurl openssl gtk3`
- Debian/Ubuntu: `sudo apt install build-essential pkg-config libsdl2-dev libgl-dev libcurl4-openssl-dev libssl-dev libgtk-3-dev`

```sh
make -j4          # -> ./Rewinders
```

Run it:

```sh
./Rewinders                     # play
./Rewinders --lobby             # host the UDP matchmaker on this machine
./Rewinders --test <folder>     # built-in self-test (rules, bots, network, screenshots)
./Rewinders --clip <folder> [s] # renders a bot match to <folder>/clip.mp4 via ffmpeg
```

There is also `linux/rewinders.desktop` + `linux/icon.png` as a starter app-menu entry: put your checkout path into its `Exec=`/`Path=` lines, copy it to `~/.local/share/applications/`, copy the icon to `~/.local/share/icons/hicolor/256x256/apps/rewinders.png`, done.

## Where things live

- Accounts, saves, friends, avatar: `$XDG_DATA_HOME/rewinders` (default `~/.local/share/rewinders`), same file formats as Windows.
  The old `%APPDATA%\Rewinders` folder from a Wine install can be copied into `~/.local/share/rewinders` as-is.
- Your own music folder (Settings > Audio): `~/.local/share/rewinders/Music` — `.mp3` and `.ogg`.
- One game per account is enforced with a `flock` lock file in `rewinders/locks/`.

## What changed vs. upstream

Everything Windows-only is behind `#ifdef _WIN32`; the Windows code paths are still there so upstream stays buildable (untested after these edits, of course).

| Area | Windows | Linux |
|---|---|---|
| Window, input, GL context, vsync | Win32 + WGL + RawInput | SDL2 (X11 / XWayland) + OpenGL 3.3, scancodes mapped to the same VK numbers |
| Fonts | GDI + Bahnschrift | stb_truetype + bundled **Barlow / Barlow Condensed Bold** (SIL OFL, `linux/fonts/`) |
| Audio out | waveOut | SDL2 audio queue (PipeWire/Pulse/ALSA) |
| Embedded assets | `app.rc` RCDATA | `ld -r -b binary` blobs (`build/embed.o`) |
| Accounts crypto | bcrypt PBKDF2 / RNG | OpenSSL `PKCS5_PBKDF2_HMAC` / `RAND_bytes` |
| HTTP | WinHTTP | libcurl |
| Matchmaker WebSocket | WinHTTP WebSocket | small RFC6455 client over OpenSSL TLS (`code/weblobby.h`) |
| Sockets | Winsock | BSD sockets (`code/net.h`; `lobby.h` already had the Linux branch) |
| File picker | `GetOpenFileNameW` | GTK3 file chooser (`linux/dialog.cpp`) |
| Open URL/folder | `ShellExecute` | `xdg-open` |
| Steam | `steam_api64.dll` | stubbed off for now |
| Build | `code/build.bat` (MSVC) | `Makefile` (g++/clang++) |

New files: `Makefile`, `code/linux_compat.h`, `code/stb_truetype.h`, `linux/` (fonts, icon, dialog.cpp, desktop file), `README-LINUX.md`.

## Status

Verified on this machine (Arch, Intel Haswell iGPU, Hyprland with XWayland):

- Main menu, sign-in/make-account flow, account persistence, settings screens, shop screens render correctly.
- A live bot match was played in the real window: account creation, menu clicks, Find Match, countdown, HUD, hits, KO state all work.
- `Rewinders --test <dir>` got through **101 checks with 0 failures** before being stopped by hand (to not hog the CPU). That covers the whole rules/sim/bot suite, matchmaker packet tests, accounts/password/rename tests, key-rebind checks, graphics-preset checks and the settings screenshot sweep. It did not reach the later screenshot/match sections.
- `--clip 1` renders and encodes (`clip.mp4`, `clip.pcm` with non-zero audio).
- PulseAudio shows the `Rewinders` stream open and unmuted.

Not verified yet / known gaps:

- Full `--test` run to completion (remaining screenshots, bot match checks, audio sanity, own-music check).
- Live online play through the Cloudflare matchmaker (`wss://` + STUN) and the GitHub update check — the TLS/WebSocket code is new and untested against the real servers. `--test` with `REWINDERS_WEB_TEST` set to a local `wrangler dev` worker exercises it.
- Steam integration, own-music playback in-game, the GTK picture picker dialog.
- Text metrics/font are Barlow, not Bahnschrift: layout is close but not pixel-identical. Key names assume a US layout.
- Windowed/fullscreen toggle and resolution presets were only exercised through the render-target checks, not by hand.
- No HiDPI handling (SDL reports pixels as-is).
