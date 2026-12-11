# Rewinders

Your clock is your life. Kill to refill it. Spend it to rewind.

A fast hand-to-hand arena fighter. Everyone has 20 seconds to live. A kill puts you back to 20. At zero, you're out. You can pay 5 seconds to rewind to where you stood 2.5 seconds ago, and the past you stays behind as an echo that repeats your hits.

How you attack depends on how you're moving: sprint, fall, slide, wall-run or dash into it, and you throw something different.

Two maps, five ways to play, four weapons, sixteen styles. Play against seven bots, or with up to seven friends online.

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
| Left mouse | Attack. Keep clicking for a combo. Keep holding after a hit to wind up a smash. |
| Left mouse while moving | Sprinting: rush. Falling: dive kick. Sliding: riser. On a wall: ricochet. After a dash: phase. |
| F | Your style's power, if it has one |
| Right mouse | Block. Block at the last moment to stun the attacker. |
| Q | Rewind, and leave an echo |
| E | Kick. Breaks a block. |
| 1 to 4 | Choose a weapon while you wait to come back |
| Tab | Scores |
| Esc | Pause |

## Coins, rolls and styles

Every kill pays 10 coins, and winning pays 100. Coins buy looks in the shop, which never help you win.

Every 10 kills earns a roll. A roll gives you a random style, from Common to Mythic. A style makes you a little stronger, and the good ones come with a power. Chances are shown on the Styles page. Rolls can only be earned.

## Find a match

The best style you own sets your league, and **Find Match** only ever puts you with people in the same league. Bots with that league's styles fill the empty seats.

It looks on your own network. To match people over the internet, run `Rewinders.exe --lobby` on one PC that everyone can reach (UDP port 27021), and have players type its address into **Online**, **Match server**.

## Play with friends

One person opens **Online** and hosts. On the same network, everyone else sees the match there and clicks it. Over the internet, the host's router must forward UDP port 27020, and friends type in the host's address. Bots fill the empty seats. Windows may ask once whether to allow Rewinders through the firewall.

## Build

You need Windows and Visual Studio 2022 with C++. Run `code\build.bat`. There is no engine and nothing else to install.

`Rewinders.exe --test <folder>` checks the rules, lets bots play a match, and saves a log and pictures in that folder.

## Change the fighters and animations

They are made in Blender. `art/fighters.py` shapes the fighters and weapons. `art/moves.py` holds the movement animations, and `art/fight.py` the fighting ones, including your own hands. Run `blender --background --python art/build.py`, then build the game. To only look, open `art/rewinders.blend` and pick an action.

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
| `code/maps.h` | The two maps |
| `code/net.h` | Online play and the matchmaker |
| `art/` | The Blender fighters and animations |
| `code/rig.h`, `anim.h` | Playing and blending those animations |
| `code/models.h` | The maps and the train, built from triangles |
| `code/shaders.h` | Lighting and effects |
| `code/audio.h` | Every sound, made from scratch at startup |
| `PLAN.md` | What is done and what is next |
| `REWINDERS - Game Design.md` | The full design |

## License

MIT. See `LICENSE`.