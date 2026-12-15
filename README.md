# Rewinders

Fist fighting arena game where your clock is your life.

![Rewinders gameplay](art/readme.gif)

**[Download the latest version](https://github.com/FilledDown/Rewinders/releases/latest)** (free, Windows) · **[Discord](https://discord.gg/Sj6kK2Nxnm)** · **[TikTok](https://www.tiktok.com/@rewindersofficial)** · **[X](https://x.com/mainrewinders)**

You spawn with 20 seconds. Every hit you land takes time off the other person and puts it on your clock. Get a kill and you take whatever they had left. Hit zero and you're out. You can also spend 5 seconds to rewind yourself 2.5 seconds back, and the old you stays behind as an echo that keeps throwing your punches.

What you throw depends on how you're moving. Sprint into someone and it's a rush, fall on them for a dive kick, slide into an uppercut, click off a wall for a ricochet.

3 maps, 5 modes, 4 gloves, 16 styles to roll for. Play against bots or with up to 7 friends online.

It's Windows only and it's written in plain C++ and OpenGL. No engine. I wanted to see if I could do it that way and it kind of snowballed.

## Playing

Grab `Rewinders.exe` from the releases page, or build it yourself (see below).

Default keys. You can change all of them in Settings > Controls.

| Key | What it does |
|---|---|
| W A S D | Move. You speed up the longer you keep running |
| Space | Jump. Next to a wall you'll wall run, jump again to kick off |
| C | Slide. Let go and press again for another one |
| Shift | Dash, only in the air. Slide right before you land and every so often (about 1 in 20) you'll roll |
| Left click | Attack. Wait for the bar under the crosshair to fill for a clean hit |
| Hold left click | After a hit, winds up a smash |
| Right click | Block. Block right as they swing and they get stunned |
| E | Kick. Breaks blocks |
| Q | Rewind |
| F | Your style's power, if it has one |
| 1 - 4 | Pick a glove while you wait to respawn |
| Tab | Scoreboard |
| F11 / Alt+Enter | Fullscreen |
| Esc | Pause |

### Scoring

In Rewinders, Team Rewinders and Low Gravity the score is **seconds taken**, not kills. A clean hit takes 1s, a smash 3s, a weak (early) hit 0.4s, a hit from behind a lot more. A kill gets you whatever was left on their clock plus 5. First to 10 minutes taken wins, or whoever's ahead when the 5 minute match timer runs out.

Free for All has no clock and is just first to 25 kills. Elimination is 3 lives, last one standing.

### Coins, rolls, styles

Kills pay 10 coins, winning pays 100. Coins buy cosmetics in the shop. None of it makes you stronger.

Every 10 kills gets you a roll. A roll gives you a random style, Common up to Mythic. Styles are small buffs and the rare ones get a power on F. Odds are on the Styles page. You can't buy rolls.

Your style also decides your league, and Find Match only puts you with people in the same league. Empty spots get filled with bots at that league's skill level.

## Online

You don't have to set anything up. Download the game, open it, hit **Find Match** or **Play 1v1**. Windows will probably ask about the firewall the first time, say yes.

**Find Match / Play 1v1:** puts you in a match with anyone else playing, anywhere. The game finds the official matchmaker on its own when it starts.

**With friends:** one person hosts from With Friends. On the same network everyone else just sees it and clicks it. Over the internet, friends search the host's name and join. If that doesn't work (some strict routers block it), the host can forward **UDP 27020** and friends type in the host's IP.

Matches run on the host player's PC. The matchmaker only introduces players to each other, so there's nothing for players to host. (If you're curious how the matchmaker itself runs, or want your own for a private group, see [server/README.md](server/README.md).)

The host is the authority on everything, so a guest can't give themselves kills or time.

## Building

You need Windows and Visual Studio 2022 with the C++ workload. Then:

```
code\build.bat
```

That's it. Output is `Rewinders.exe` in the root folder. `code\build.bat somewhere\else.exe` builds to a different path, handy when the game is already running.

Before you push anything, run the self test:

```
Rewinders.exe --test some_folder
```

It checks a lot of the rules, plays a bunch of bot matches, and saves `log.txt` plus screenshots of every screen into that folder. Every check in the log should say `ok`. The indented lines are just stats.

`Rewinders.exe --clip some_folder` films a bot playing you through a whole match, tall like a phone, for trailers and clips. It needs ffmpeg (on PATH, or set `REWINDERS_FFMPEG`) and writes `clip.mp4`, the game's sound as `clip.pcm` and a line per frame in `clip.txt`.

## Fighters and animations

They're made in Blender, but as Python scripts so they diff properly. `art/fighters.py` builds the fighters and gloves, `art/moves.py` has the movement animations, `art/fight.py` the fighting ones (including your first person hands) and `art/victory.py` the victory dances.

To rebuild them run `blender --background --python art/build.py`, then rebuild the game. If you just want to look, open `art/rewinders.blend`.

## Where stuff is

| File | What's in it |
|---|---|
| `code/rules.h` | All the gameplay numbers. Start here if you want to mess with balance |
| `code/sim.h` | The match itself: players, clocks, rewind, the train, scoring. No graphics, so a server could run it alone |
| `code/movement.h`, `combat.h`, `bots.h`, `arena.h` | Moving, fighting, bots, collision |
| `code/main.cpp` | Input, drawing the world, reacting to events with sound and effects |
| `code/anim.h`, `rig.h` | Fighter poses, your hands, the camera, playing the Blender animations |
| `code/effects.h`, `effects_draw.h` | Trails, shards, the clock faces |
| `code/hud.h`, `screens.h`, `home.h`, `shop.h` | HUD and menus |
| `code/maps.h`, `models.h` | The three maps and the train |
| `code/net.h`, `lobby.h`, `weblobby.h` | Online play, and the matchmaker (lobby.h also builds on linux for the server, weblobby.h talks to the cloudflare one) |
| `code/updates.h` | The update check and `server.txt` lookup on startup |
| `server/` | The matchmaker: `cloudflare/` is the free one that's live, the rest is the linux version for a paid server |
| `code/shaders.h` | Lighting and post processing |
| `code/audio.h` | Sound mixing |
| `code/accounts.h`, `friends.h`, `avatar.h` | Local accounts, friends list, profile pictures |
| `code/selftest.h` | The `--test` run |
| `art/` | Blender scripts, sounds and their credits |

## Contributing

PRs are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) first, it's short.

Come hang out on the Discord too: https://discord.gg/Sj6kK2Nxnm

## License

MIT, see `LICENSE`. Sound credits are in `art/sounds/CREDITS.md`.

[Privacy Policy](PRIVACY.md) and [Terms of Use](TERMS.md). All music and sounds are CC0 (public domain).
