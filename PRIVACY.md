# Privacy Policy

Last updated: 13 December 2026

Rewinders is a free, open-source game made by one developer (FilledDown on GitHub). This page explains what the game, its matchmaker and the Rewinders Discord bot do with information about you. The short version: there are no ads, no analytics, no tracking and no payments, and almost everything stays on your own PC.

All of the code is public at https://github.com/FilledDown/Rewinders, so you can check everything below yourself.

## What stays on your PC

- **Your account.** Your name, your password and your progress (coins, styles, stats, settings) are saved in `%APPDATA%\Rewinders` on your computer. Your password is stored as a salted PBKDF2-SHA256 hash, never as the password itself. Accounts are not uploaded anywhere.
- **Your friends list and profile picture** are also stored on your PC.

## What goes online, and to whom

**When you play online**, the game uses a matchmaker that runs on Cloudflare. To put you in a match it receives:
- your public IP address and port, and your home network address (so two people on the same Wi-Fi can connect directly)
- your display name, and basic match info (game mode, league, how many seats are free, whether friends can find your room)

The matchmaker only keeps this while a match is open, so it can introduce players to each other. It does not save it afterwards. Cloudflare may keep its own short-term server logs; see Cloudflare's privacy policy at https://www.cloudflare.com/privacypolicy/.

**Other players in your match.** Matches run directly between players' PCs, not on a server. That means the players in your match can see your IP address, the same as in most peer-to-peer games. They also see your display name and profile picture. You can control this in the game, under Profile > Privacy:
- **Hide my name online:** everyone else sees you as "Player"
- **Friends can find my rooms:** turn off so your rooms don't show up in name searches
- **Streamer mode** and **Show other players' pictures** control what *you* see

**Connection check.** To find your public address, the game asks a STUN server (Google's `stun.l.google.com` or Cloudflare's `stun.cloudflare.com`). Those servers see your IP address, the same as any website you visit.

**Update check.** When the game starts, it asks GitHub for the newest version number and the matchmaker's address. GitHub sees your IP address when this happens. You can turn this off in Settings > Game > Check for updates on startup. See GitHub's privacy statement at https://docs.github.com/site-policy/privacy-policies/github-general-privacy-statement.

**Steam.** If you launch the game through Steam, it uses your Steam name and ID to name your local account. Nothing is sent to us.

## The Discord style role (optional)

If you choose to link the game to Discord (Settings > Game > Discord role for your style, then `/link` in the Discord server), the Rewinders bot stores:
- a random key that the game made for your save (it isn't connected to your name or your PC)
- your Discord user ID
- your current style's tier (Common, Rare, Epic, Legendary or Mythic)

It uses this only to give you the matching role in the Rewinders Discord server. Type `/unlink` in the server at any time to delete the link and remove the role.

## The Discord server

The Rewinders Discord server is run on Discord, so Discord's own privacy policy applies to it: https://discord.com/privacy. Moderators can see messages posted in the server, like in any Discord server.

## What we don't do

- No ads, analytics or tracking
- No selling or sharing information with anyone
- No payments. Coins in the shop are earned by playing and can't be bought

## Children

Rewinders doesn't ask for your age, real name, email or any other personal information. Discord requires users to be at least 13 (or older in some countries).

## Deleting your information

- **Game:** delete the `%APPDATA%\Rewinders` folder. Nothing about your account exists anywhere else.
- **Discord link:** type `/unlink` in the Rewinders Discord.
- **Matchmaker:** nothing is kept after your match closes.

## Changes

If this policy changes, the new version will be posted here, and the change will be visible in this file's GitHub history.

## Contact

Questions or requests: open an issue at https://github.com/FilledDown/Rewinders/issues, or message a Developer or Mod in the Rewinders Discord: https://discord.gg/Sj6kK2Nxnm
