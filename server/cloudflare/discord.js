// discord roles for your style's tier (code/discord.h is the game side).
// 1. Settings in the game asks /discord/code for a code, sending a random key that stands for that save
// 2. you type /link CODE in the discord. discord sends that here (/discord/interactions) and the key becomes yours
// 3. after every roll the game sends /discord/style, and the bot swaps your tier role
// it also runs playtest applications (see playtest below)
// setup: npx wrangler secret put DISCORD_TOKEN (the bot's token), deploy, then open /discord/setup once
import { DurableObject } from "cloudflare:workers";

const API = "https://discord.com/api/v10";
export const TIERS = ["Common", "Rare", "Epic", "Legendary", "Mythic"]; // TIER_NAMES in code/rules.h, and the role names
const CODE_MS = 15 * 60_000, MAX_CODES = 5000, MAX_TRIES = 5; // wrong codes before a 15 minute lockout, so nobody can guess someone's code
const KEY = /^[0-9a-f]{32}$/;
const RETRY_MS = 7 * 24 * 3600_000; // after a no, you can apply to playtest again in a week
const ask = (custom_id, label, style, required, max_length, placeholder) => ({ type: 1, components: [{ type: 4, custom_id, label, style, required, max_length, placeholder }] });
const FORM = [ // the playtest application. style 1 = one line, 2 = a paragraph
    ask("why", "Why do you want to playtest?", 2, true, 600, "What do you like about Rewinders, and what would you look out for?"),
    ask("time", "How much do you play Rewinders?", 1, true, 100, "For example: a few matches a day"),
    ask("pc", "What PC do you play on?", 1, true, 150, "CPU, graphics card, RAM"),
    ask("before", "Tested games or reported bugs before?", 2, false, 400, "Optional"),
];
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
            if ((i.type === 3 || i.type === 5) && i.member) return this.playtest(i, user);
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

    // playtest applications. the Apply button in #playtest opens a form, the answers go to the private
    // applications channel with Accept and Deny, and only an admin can press those
    async playtest(i, user) {
        const kv = this.ctx.storage, env = this.env, id = i.data?.custom_id || "";
        if (i.type === 3 && id === "apply") {
            if ((i.member.roles || []).includes(env.TESTER_ROLE)) return reply(`You're already a playtester! Post what you find in <#${env.REPORTS_CHANNEL}>.`);
            const app = await kv.get("app:" + user);
            if (app?.state === "pending") return reply("Your application is already in. You'll get a DM when it's been reviewed.");
            if (app?.state === "denied" && Date.now() - app.at < RETRY_MS) return reply(`You can apply again <t:${Math.floor((app.at + RETRY_MS) / 1000)}:R>.`);
            return Response.json({ type: 9, data: { custom_id: "apply_form", title: "Apply to playtest Rewinders", components: FORM } });
        }
        if (i.type === 5 && id === "apply_form") {
            if ((await kv.get("app:" + user))?.state === "pending") return reply("Your application is already in.");
            const a = {};
            for (const row of i.data.components || []) for (const c of row.components || []) a[c.custom_id] = String(c.value || "").slice(0, 1000);
            await kv.put("app:" + user, { state: "pending", at: Date.now() });
            this.ctx.waitUntil(this.bot(`/channels/${env.APPLY_CHANNEL}/messages`, "POST", {
                embeds: [{ title: "\ud83e\uddea Playtest application", color: 0xb8ff02, description: `<@${user}> (${i.member.user.username})`, timestamp: new Date().toISOString(),
                    fields: FORM.map((r) => r.components[0]).map((c) => ({ name: c.label, value: a[c.custom_id] || "-" })) }],
                components: [{ type: 1, components: [{ type: 2, style: 3, label: "Accept", custom_id: "accept:" + user }, { type: 2, style: 4, label: "Deny", custom_id: "deny:" + user }] }],
                allowed_mentions: { parse: [] },
            }));
            return reply("Application sent! You'll get a DM when it's been reviewed.");
        }
        const [act, who] = id.split(":");
        if (i.type === 3 && (act === "accept" || act === "deny") && /^\d{17,20}$/.test(who || "")) {
            if (!(BigInt(i.member.permissions || 0) & 8n)) return reply("Only the developer can review applications."); // 8 = Administrator
            if ((await kv.get("app:" + who))?.state !== "pending") return reply("This one was already reviewed.");
            const yes = act === "accept";
            await kv.put("app:" + who, { state: yes ? "accepted" : "denied", at: Date.now() });
            if (yes) this.ctx.waitUntil(this.bot(`/guilds/${env.GUILD_ID}/members/${who}/roles/${env.TESTER_ROLE}`, "PUT"));
            this.ctx.waitUntil(this.dm(who, yes
                ? `You're in! \ud83c\udf89 Your Rewinders playtest application was accepted. You have the **Tester** role now, so post what you find in <#${env.REPORTS_CHANNEL}>.`
                : "Thanks for applying to playtest Rewinders. We can't take you this time, but you can apply again in a week."));
            const e = i.message.embeds[0];
            e.color = yes ? 0x2ecc71 : 0xe74c3c; e.footer = { text: `${yes ? "Accepted" : "Denied"} by ${i.member.user.username}` };
            return Response.json({ type: 7, data: { embeds: [e], components: [] } }); // the buttons go away
        }
        return text("", 400);
    }

    async dm(user, content) { // fails quietly if they don't take DMs
        const c = await this.bot("/users/@me/channels", "POST", { recipient_id: user });
        if (c.ok) await this.bot(`/channels/${(await c.json()).id}/messages`, "POST", { content });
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
