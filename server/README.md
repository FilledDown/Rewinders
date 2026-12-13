# The matchmaker server

This is what lets strangers find each other over the internet with **Find Match** and **Play 1v1**, and lets friends find each other's rooms by name. It doesn't run matches. A player's PC still hosts each match, and the matchmaker just introduces people. It uses almost no CPU or bandwidth, so the smallest server anywhere is plenty.

There are two versions. Both do the same thing, and `server.txt` decides which one the game uses.

- **Cloudflare (free, the live one).** In `cloudflare/`. Runs on Cloudflare Workers' free plan, no card needed.
- **Linux server (about $4-6/month).** Everything else in this folder. For when there are enough players to outgrow the free plan.

## Cloudflare (free)

Cloudflare can't take UDP, so the game asks a STUN server (Google's) what its public address is and sends that to the worker over https. Hosts keep a websocket open so they hear instantly when someone's joining. The match itself still goes straight between players.

1. Make a free account at [dash.cloudflare.com](https://dash.cloudflare.com/sign-up). Only an email.
2. In a terminal, from this repo:
   ```
   cd server/cloudflare
   npx wrangler login
   npx wrangler deploy
   ```
   The first command opens your browser to allow it. The second prints the address, like `https://rewinders-lobby.yourname.workers.dev`.
3. Put that address in `server.txt` at the repo root and commit. Every copy of the game (1.7 or newer) picks it up on startup.

Testing it locally: `npx wrangler dev --port 8787` in `server/cloudflare`, then run the self-test with `REWINDERS_WEB_TEST=http://127.0.0.1:8787` set.

**Free plan limits (roughly):** 100,000 requests a day. A host costs one request when it lists its match, plus one each time it changes, and the pings in between are almost free. A Find Match costs up to 3. That's a lot of matches a day before it runs out, and if it ever does, matchmaking stops until the next day (UTC) while everything else keeps working. Check usage on the Cloudflare dashboard, Workers & Pages > rewinders-lobby.

**Switching to the paid server later:** set up the Linux one below, then change `server.txt` from the https address to the server's IP. No game update needed.

## Linux server (paid)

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
