# REWINDERS: Game Design

**Your clock is your life. Kill to refill it. Spend it to rewind.**

Eight wind-up tin fighters in one arena. Each has a key turning in its back and 20 seconds left. A kill winds you back to 20. At zero, you stop forever.

All numbers are starting points to test. Items marked (unchecked) are from memory, because web search was unavailable.

## 1. Problems with the original idea, and the fixes

| Problem | Fix |
|---|---|
| **It already exists.** Call of Duty's *Cranked* mode (2013) used a 30-second kill timer (unchecked). The timer alone can't carry a game. | Make time a currency. You can **spend** 5 seconds to rewind yourself. |
| **Nothing rewinds.** A reset timer isn't a rewind. | Same fix. Now the name, timer and best skill are one idea. |
| **The clock rarely decides anything.** See the math below. | Spending time makes the clock matter in every fight. |
| **Stolen last hits feel awful** when a kill is your life. | Deal 40+ damage to someone who dies and you get 6 seconds. |
| **Twenty seconds is too short to search for people.** | Below 8 seconds you see the nearest enemy's direction, and they hear you coming. |
| **Online games die empty.** One queue needs roughly 120 players online per region for 30-second waits. | Bots fill empty seats, one queue at launch, and you can join mid-match. |
| **The name may clash** with *The Rewinder*, a Steam game (unchecked). | Do a proper name and trademark search before making a logo. |
| **Progression is scoped for a studio.** | Skins, seasons and mastery wait until people come back on their own. |

### The clock math
If everyone gets *k* kills a minute, the share of lives ended by the clock is:

| Kills per minute each | Lives the clock ends |
|---|---|
| 2 | 42% (frustrating) |
| 3 | 24% |
| **4 (our target)** | **13%** |
| 6 | 4% (clock is decoration) |

So map size, player count and weapon damage must be tuned until players average **4 kills a minute**. This is the most important number in the game.

## 2. Match

- **Rush:** 8 players, everyone for themselves, 5 minutes or first to 25 kills.
- **Respawn:** 2 seconds. Your clock starts when you move or shoot, or after 2 seconds.
- **Final Wind:** in the last 45 seconds, clocks max out at 10. Every match ends in a frenzy.
- **Running out of time** counts as a death, with no points lost.
- **Tie:** one life each, 10 seconds, last one running wins.

## 3. Rewind

Press **Q**. Pay **5 seconds**. Over 0.35 seconds you travel back along your path to where you were 2.5 seconds ago, with the health you had then.

- Needs more than 6 seconds left. 4-second cooldown.
- You can be shot while travelling, and enemies see where you'll land.
- **The skill:** run through a door, let them chase, rewind, and you're behind them. A kill within 1.5 seconds is a **Rewind Kill**, the game's highlight clip.
- **The tradeoff:** every escape brings you closer to death.

### How a kill feels
| Time | What happens |
|---|---|
| 0 ms | Crisp bell. Enemy's key flies off. |
| 0-250 ms | Your dial sweeps back to 20 with a rising ratchet sound. |
| 100 ms | Name of the kill, small, below the crosshair. Heal 50. |
| 250 ms | Dial snaps shut with a click. Done. |

Nothing covers the middle of the screen, and the camera never shakes on a kill. Below 8 seconds, a thin arc appears under the crosshair. Below 4, ticking doubles and the edges dim slightly.

**Streaks:** at 3, 5 and 8 kills your key glows hotter and ticks louder. Streaks make you famous and easier to find, never stronger.

## 4. Movement

Speed is something you build and keep. Running and every trick fill a **flow** bar, and flow raises your top speed. Stopping or landing badly drains it.

| Move | How | Value |
|---|---|---|
| Run | W A S D | 9 m/s, up to 13.5 with full flow |
| Jump | Space | 1.4 m high, with 0.1 s forgiveness off ledges |
| Slide | Shift | Starts at 12.5 m/s or more, faster down stairs. Jump out of it to keep the speed. |
| Dash | Shift in the air | 19 m/s for 0.15 s, then 2.2 s to recharge. A kill recharges it. |
| Floor smash | Wind up a smash and hit a wall or floor | Throws you off it, about 4 m up |
| Vault | Run at something up to 1.35 m | Keeps your speed |
| Climb | Jump at a wall | Up a wall and over ledges, about 4 m in all |
| Wall run | Jump beside a wall | Up to 1.3 s |
| Wall kick | Space by a wall | Goes where you look. Twice off the same wall. |
| Roll | Shift just before a big landing | Keeps your speed. Miss it and you stumble. |
| Trampolines, zip lines | Step on one, or hold Space near a wire | 4 m up, or 15 m/s along |

Nothing goes faster than 18 m/s. The style is inspired by Untitled Tag Game on Roblox.

## 5. Fighting

Hand to hand, decided 2026-12-10. 100 health. There are no guns.

| Attack | How | Damage (Springers) | Notes |
|---|---|---|---|
| Jab, jab, hook | Click three times | 14, 14, 25 | The hook shoves |
| Smash | Hold after a punch, let go | Up to 42 | Goes through a block |
| Kick | E | 14 | Breaks a block. Big shove. |
| Slide tackle | Slide into someone | 16 | Trips them |
| Stomp | Land on a head | 42 | You bounce off |
| Wall slam | Shove someone into a wall | 18 extra | |

- **Speed is damage.** Moving faster than a run adds up to 60%.
- **The key is the weak spot.** Hitting someone's back does 40% more and moves 2.5 seconds from their clock to yours.
- **Block** soaks up 80% from the front. **Block in the last 0.2 seconds** and the attacker is stunned, and you gain a second.
- **Rewind gets you out of a stun.** That is the main reason to save 5 seconds.
- **The train** is fair game: kick people into it.

| Gloves | Feel |
|---|---|
| Springers | Boxing gloves on springs. All-round, longest reach. |
| Clappers | Cymbals. Fast, and hit everyone in front. |
| Hammers | Slow, heavy, biggest shove. |
| Pinchers | Fast and weak, but 80% more from behind and steals 5 seconds. |

## 6. First arena: Terminus

A toy railway station under a giant clock, about 60 x 44 metres.

```
               NORTH  red: THE CLOCK
        +---------------------------------+
        |   high gallery, long sightline  |
 WEST   |  o      +-------------+     o   |  EAST
 green  |         |  CONCOURSE  |         |  yellow
WORKSHOP|===ramp==|  open, mid  |==ramp===| MARKET
 tight  |         |    level    |         | stalls,
 corners|  o      +-------------+     o   | jump routes
        |   low platforms, cover          |
        +====== TRAIN, every 45 s ========+
               SOUTH  blue: PLATFORMS
```

- **Know where you are by colour**, without a minimap.
- Every room has at least three exits. No sightline over 35 m. A full loop takes 8 seconds.
- **The train** crosses every 45 seconds. It's deadly, and it's moving cover.
- **The station clock** shows match time, so the map is the scoreboard.
- 12 spawn points, always chosen away from enemies.

## 7. Look and sound

**Enamelled tin toys in a grand old railway station.** No neon, no holograms, no hexagons.

- **The key on your back is your timer.** It turns fast when full and slows as you die, so enemies can read your time. This is the image people will remember.
- **Fighters:** tall Conductor, round Drummer, thin Acrobat. Different shapes, identical hitboxes.
- **Materials:** chipped paint, brass, printed tin, warm window light.
- **Colours:** cream `#F3E7CF`, ink `#22201D`, signal red `#D6402B`, station blue `#2B5C8A`, brass `#C69A45`. Red is reserved for danger.
- **Screen:** only the clock stays up, with the time and your place small at the top. Health, cooldowns and kills appear when they matter and fade. Tab shows everyone.
- **Menus:** a title in toy blocks, buttons that are train tickets, and cards with market-stall awnings.
- **Sound:** ticking is the music. Each player's ticking speeds up as they run low, so good players fight by ear.

## 8. Progression (nothing affects power)

- **Ranks:** Tin, Copper, Brass, Silver, Gold, Chronometer. 8 placement matches.
- **Rating:** each match counts as seven small duels, based on where you finished against each player. Quitting counts as last.
- **Stats:** kills per minute, Rewind Kills, and **average time left when you kill**, a number only this game has.
- **Mastery:** paint for a weapon at 50, 250 and 1,000 kills.
- **Customization:** paint, keys, kill bells and key trails.
- **Titles and achievements:** "Last Second" (kill under 1 s), "Back Already" (3 Rewind Kills in a life), "Mind the Gap" (kill with the train).
- **Leaderboards:** per region, reset every 10-week season.

## 9. Multiplayer design

- **The server decides everything** at 60 updates a second: movement, hits, clocks. Your computer only sends inputs.
- Your own moves show instantly and are corrected if the server disagrees. Others are drawn about 100 ms behind.
- **Lag fairness:** the server checks shots against where you saw the target, up to 150 ms back. That same history powers Rewind, so one system does both.
- **Hard cases:** a kill and a timeout on the same tick counts as the kill. Two players killing each other both score. Shots fired before a Rewind starts still land; later ones must hit your new position.
- **Disconnects:** your seat is held for 60 seconds, then a bot takes it.
- **Private matches:** a 5-letter code.
- **Cheating:** the server never trusts the player's computer and flags impossible stats. Proper anti-cheat comes before ranked.

## 10. Roadmap

Realistic for one person working with AI: **16 to 24 months** to full release. Each stage has a test, and failing it means fix or stop.

| Stage | Time | What's in it | Move on when |
|---|---|---|---|
| **1. Prototype** | 2-3 weeks | Grey-box Terminus, bots, Ratchet and Longhand, clock, Rewind | 5 of 8 friends ask for another match, and clock deaths are 10-15% |
| **2. Online test** | 2-3 months | 8 real players on a server | Fair at 100 ms ping, 10 matches with no crash |
| **3. Public alpha** | 2-3 months | All weapons, finished Terminus, Steam Playtest, website | 25% of players return the next day |
| **4. Early access** | 4-6 months | Ranked, skins, second map, anti-cheat | 300+ online at peak for a month |
| **5. Full release** | 6-9 months | Four maps, seasons, replays | |
| **Later** | | Duos, 1v1, map editor | |

## 11. Decisions that are yours

1. **Engine.** You asked for no engine. That's fine for the prototype, since we already have working C++ code. For online play I'd switch to Unreal, which still uses C++ and saves roughly a year of networking and animation work. Decide after the prototype.
2. **Open source: decided.** The game is open source under the MIT license. The cost is that cheats are easier to write, so proper anti-cheat still comes before ranked.
3. **Price.** I suggest free with paid cosmetics, because an online game needs a crowd first.
