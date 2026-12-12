# The matchmaker server

This is what lets strangers find each other over the internet with **Find Match** and **Play 1v1**, and lets friends find each other's rooms by name. It doesn't run matches. A player's PC still hosts each match, and the matchmaker just introduces people. It uses almost no CPU or bandwidth, so the smallest server anywhere is plenty.

## Setting one up

1. **Get a small Linux server** running Ubuntu (22.04 or 24.04). Any of these work:
   - DigitalOcean "Basic Droplet", about $4-6/month, easiest to use
   - Vultr or Hetzner, about $4-5/month
   - Oracle Cloud "Always Free" VM, free, but signing up is fiddlier
2. **Open UDP port 27021** in the provider's firewall (look for "Firewall", "Security list" or "Network rules", add an inbound rule: UDP, port 27021, from anywhere).
3. **Run the setup.** Open the server's console (every provider has a "Console" button in the browser, or use SSH) and paste:
   ```
   curl -fsSL https://raw.githubusercontent.com/FilledDown/Rewinders/main/server/setup.sh | sudo sh
   ```
   It installs a compiler, builds the matchmaker, sets it to start on boot and restart if it ever crashes, and opens the port on the server itself. At the end it prints the server's public IP.
4. **Tell the game about it.** On GitHub, in the repo: **Add file → Create new file**, name it `server.txt`, put just the IP in it (like `203.0.113.7`), and commit.

That's it. Every copy of the game (1.6 or newer) reads `server.txt` when it starts, so players pick it up without downloading anything new. If the server ever moves, change `server.txt`.

## Looking after it

- Is it running? `systemctl status rewinders-lobby`
- Watch it live (shows how many matches are open): `journalctl -u rewinders-lobby -f`
- Update it after the code changes: run the setup command again.
- Players can still type their own server in **With Friends → Match server**, which overrides `server.txt`.

## Building it by hand

```
g++ -O2 -std=c++20 server/main.cpp -o rewinders-lobby
./rewinders-lobby
```

It's the same code as `Rewinders.exe --lobby` (both use `code/lobby.h`).
