// discord roles for your style's tier (code/discord.h is the game side).
// 1. Settings in the game asks /discord/code for a code, sending a random key that stands for that save
// 2. you type /link CODE in the discord. discord sends that here (/discord/interactions) and the key becomes yours
// 3. after every roll the game sends /discord/style, and the bot swaps your tier role
// setup: npx wrangler secret put DISCORD_TOKEN (the bot's token), deploy, then open /discord/setup once
import { DurableObject } from "cloudflare:workers";

const API = "https://discord.com/api/v10";
export const TIERS = ["Common", "Rare", "Epic", "Legendary", "Mythic"]; // TIER_NAMES in code/rules.h, and the role names
const CODE_MS = 15 * 60_000, MAX_CODES = 5000, MAX_TRIES = 5; // wrong codes before a 15 minute lockout, so nobody can guess someone's code
const KEY = /^[0-9a-f]{32}$/;
const COMMANDS = [
    { name: "link", description: "Link Rewinders to get a role for your style's tier", options: [{ type: 3, name: "code", description: "The code from Settings in the game", required: true, min_length: 6, max_length: 6 }] },
    { name: "unlink", description: "Unlink Rewinders and remove your style role" },
];

export const tierOf = (s) => { const t = Number(s); return s !== null && s !== "" && Number.isInteger(t) && t >= 0 && t < TIERS.length ? t : -1; };
export function newCode() { // no 0/O or 1/I, people type these
    const abc = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789", b = crypto.getRandomValues(new Uint8Array(6));
    return [...b].map((x) => abc[x % abc.length]).join("");
}
const bytes = (hex) => new Uint8Array(hex.match(/../g).map((h) => parseInt(h, 16)));
const text = (s, status = 200) => new Response(s, { status, headers: { "Content-Type": "text/plain" } });
const reply = (content) => Response.json({ type: 4, data: { content, flags: 64 } }); // only the person who typed it sees it

export class Links extends DurableObject {
    // storage: code:XXXXXX -> {key, tier, until}   key:<key> -> {user, tier}   user:<id> -> key   tries:<id> -> {n, since}   pub -> the app's public key
    async fetch(req) {
        const url = new URL(req.url), q = url.searchParams, kv = this.ctx.storage;

        if (url.pathname === "/discord/code") {
            const key = q.get("key") || "", tier = tierOf(q.get("tier"));
            if (!KEY.test(key)) return text("bad key", 400);
            const codes = await kv.list({ prefix: "code:" }), now = Date.now();
            for (const [k, v] of codes) if (v.until < now) await kv.delete(k);
            if (codes.size >= MAX_CODES) return text("busy", 503);
            const code = newCode();
            await kv.put("code:" + code, { key, tier, until: now + CODE_MS });
            return text(code);
        }

        if (url.pathname === "/discord/style") {
            const key = q.get("key") || "", tier = tierOf(q.get("tier"));
            if (!KEY.test(key) || tier < 0) return text("bad request", 400);
            const link = await kv.get("key:" + key);
            if (!link) return text("not linked");
            await kv.put("key:" + key, { user: link.user, tier });
            return text(await this.give(link.user, tier));
        }

        if (url.pathname === "/discord/interactions" && req.method === "POST") {
            const body = await req.text();
            if (!(await this.signed(req, body))) return text("bad signature", 401);
            const i = JSON.parse(body);
            if (i.type === 1) return Response.json({ type: 1 }); // discord checking we're here
            const user = i.member?.user?.id || i.user?.id, name = i.data?.name;
            if (i.type !== 2 || !user) return text("", 400);
            if (name === "link") {
                const now = Date.now(), tries = (await kv.get("tries:" + user)) || { n: 0, since: now };
                if (now - tries.since > CODE_MS) { tries.n = 0; tries.since = now; }
                if (tries.n >= MAX_TRIES) return reply("Too many wrong codes. Wait 15 minutes, then try again with a new code from the game.");
                const code = String(i.data.options?.[0]?.value || "").trim().toUpperCase(), c = await kv.get("code:" + code);
                if (!c || c.until < now) {
                    tries.n++; await kv.put("tries:" + user, tries);
                    return reply("That code didn't work. Open Settings in Rewinders, press **Discord role for your style**, and use the new code.");
                }
                await kv.delete("code:" + code); await kv.delete("tries:" + user);
                const old = await kv.get("user:" + user);
                if (old && old !== c.key) await kv.delete("key:" + old);
                const before = await kv.get("key:" + c.key);
                if (before && before.user !== user) { await kv.delete("user:" + before.user); this.ctx.waitUntil(this.give(before.user, -1)); }
                await kv.put("key:" + c.key, { user, tier: c.tier });
                await kv.put("user:" + user, c.key);
                if (c.tier >= 0) this.ctx.waitUntil(this.give(user, c.tier));
                return reply(`Linked! ${c.tier >= 0 ? `You're **${TIERS[c.tier]}** right now. ` : ""}Your role changes every time you roll a new style.`);
            }
            if (name === "unlink") {
                const key = await kv.get("user:" + user);
                if (key) { await kv.delete("user:" + user); await kv.delete("key:" + key); }
                this.ctx.waitUntil(this.give(user, -1));
                return reply(key ? "Unlinked. Your style role is gone and the link is deleted." : "You weren't linked.");
            }
            return text("", 400);
        }

        if (url.pathname === "/discord/setup") { // safe to open again: it only re-sends the same settings
            if (!this.env.DISCORD_TOKEN) return text("set the DISCORD_TOKEN secret first", 500);
            const me = await this.bot("/applications/@me");
            if (!me.ok) return text(`bot token didn't work: ${me.status}`, 500);
            const app = await me.json();
            await kv.put("pub", app.verify_key);
            await kv.delete("roles");
            const cmds = await this.bot(`/applications/${app.id}/guilds/${this.env.GUILD_ID}/commands`, "PUT", COMMANDS);
            const hook = await this.bot("/applications/@me", "PATCH", { interactions_endpoint_url: `${url.origin}/discord/interactions` });
            const roles = await this.roles();
            return text([`commands: ${cmds.status}`, `interactions url: ${hook.status}`, `tier roles found: ${roles.filter(Boolean).length} of ${TIERS.length}`,
                cmds.ok && hook.ok ? "ready" : (await cmds.text()) + "\n" + (await hook.text())].join("\n"));
        }

        return text("not found", 404);
    }

    bot(path, method = "GET", body) {
        return fetch(API + path, { method, headers: { Authorization: `Bot ${this.env.DISCORD_TOKEN}`, "Content-Type": "application/json", "X-Audit-Log-Reason": "Rewinders style role" }, body: body && JSON.stringify(body) });
    }

    async signed(req, body) {
        const pub = this.env.DISCORD_PUBLIC_KEY || (await this.ctx.storage.get("pub")), sig = req.headers.get("X-Signature-Ed25519"), ts = req.headers.get("X-Signature-Timestamp");
        if (!pub || !sig || !ts || !/^[0-9a-f]{128}$/.test(sig)) return false;
        const key = await crypto.subtle.importKey("raw", bytes(pub), { name: "Ed25519" }, false, ["verify"]);
        return crypto.subtle.verify("Ed25519", key, bytes(sig), new TextEncoder().encode(ts + body));
    }

    async roles() { // tier role ids, by name, found once
        let ids = await this.ctx.storage.get("roles");
        if (ids) return ids;
        const r = await this.bot(`/guilds/${this.env.GUILD_ID}/roles`);
        if (!r.ok) return [];
        const all = await r.json();
        ids = TIERS.map((t) => all.find((x) => x.name === t)?.id || null);
        await this.ctx.storage.put("roles", ids);
        return ids;
    }

    // tier -1 takes them all away
    async give(user, tier) {
        if (!this.env.DISCORD_TOKEN) return "no token";
        const m = await this.bot(`/guilds/${this.env.GUILD_ID}/members/${user}`);
        if (!m.ok) return "not in the server";
        const has = new Set((await m.json()).roles), ids = await this.roles();
        for (let t = 0; t < TIERS.length; t++) {
            if (!ids[t]) continue;
            if (t === tier && !has.has(ids[t])) await this.bot(`/guilds/${this.env.GUILD_ID}/members/${user}/roles/${ids[t]}`, "PUT");
            if (t !== tier && has.has(ids[t])) await this.bot(`/guilds/${this.env.GUILD_ID}/members/${user}/roles/${ids[t]}`, "DELETE");
        }
        return "ok";
    }
}
