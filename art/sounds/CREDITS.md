# Sounds and music

Everything here is CC0 (public domain): free to use, change and share, no permission needed. Credit is given because it's deserved.

| What | By | Where |
|---|---|---|
| Menu and match music: "Electric City" parts 1 and 2 | Tsorthan Grove | https://opengameart.org/content/electric-city |
| Last 45 seconds: "Final Hour" | isaiah658 | https://opengameart.org/content/final-hour |
| Shop music: "8bit Bossa" | Joth | https://opengameart.org/content/bossa-nova |
| Punches, footsteps, blocks, bells, glass (Impact Sounds) | Kenney | https://kenney.nl/assets/impact-sounds |
| Menu clicks and ticks (Interface Sounds) | Kenney | https://kenney.nl/assets/interface-sounds |
| Low booms (Sci-fi Sounds) | Kenney | https://kenney.nl/assets/sci-fi-sounds |
| Cloth swishes and coins (RPG Audio) | Kenney | https://kenney.nl/assets/rpg-audio |
| Chips (Casino Audio) | Kenney | https://kenney.nl/assets/casino-audio |
| Win, lose and reward jingles (Music Jingles) | Kenney | https://kenney.nl/assets/music-jingles |

`code/stb_vorbis.c`, which plays them, is Sean Barrett's public domain Ogg Vorbis decoder (https://github.com/nothings/stb). `code/dr_mp3.h`, which plays your own MP3s, is David Reid's public domain decoder (https://github.com/mackron/dr_libs).

To change which recording plays where, edit `art/sounds.py` and run `python art/sounds.py`, then `code/build.bat`.
