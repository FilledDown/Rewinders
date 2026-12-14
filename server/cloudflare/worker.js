// the matchmaker, cloudflare version. same job as code/lobby.h: hosts list their match, players get
// sent to one, and both sides get told each other's address so their routers let the match through.
// cloudflare can't take UDP, so the game learns its own public address from a STUN server and sends it here.
//
// one durable object holds everything. every open match is a websocket from its host, and the match info
// lives on the socket itself (serializeAttachment), so the object can sleep between requests and costs nothing
import { DurableObject } from "cloudflare:workers";
export { Links } from "./discord.js";

const MAGIC = 0x52574e08; // has to match MAGIC in code/lobby.h
const HERE_BYTES = 72; // sizeof(net::Here)
const QUIET_MS = 90_000; // a host that hasn't pinged in this long is gone
const MAX_HOSTS = 2000;

export default {
    fetch(req, env) {
        if (new URL(req.url).pathname === "/join") return Response.redirect(env.DISCORD_INVITE, 302); // the game's Discord button
        if (new URL(req.url).pathname.startsWith("/discord/")) return env.LINKS.get(env.LINKS.idFromName("links")).fetch(req); // style roles
        return env.LOBBY.get(env.LOBBY.idFromName("lobby")).fetch(req);
    },
};

const V4 = /^\d{1,3}(\.\d{1,3}){3}$/;
// the address to send people to. the port comes from the game (its STUN answer), the IP from what cloudflare
// saw when it can, so nobody can point players at someone else's machine
export function address(ip, port, seen) {
    port = Number(port);
    if (!Number.isInteger(port) || port < 1 || port > 65535) return null;
    if (V4.test(seen || "") && seen !== "127.0.0.1") ip = seen;
    if (!V4.test(ip || "") || ip.split(".").some((n) => Number(n) > 255)) return null;
    return { ip, port };
}

// net::Here, sent as hex. layout: magic, kind, name[16], mode, map, people, tier, seats, room[24], locked, findable
export function readHere(hex) {
    if (typeof hex !== "string" || hex.length !== HERE_BYTES * 2 || !/^[0-9a-f]+$/i.test(hex)) return null;
    const b = new Uint8Array(HERE_BYTES);
    for (let i = 0; i < HERE_BYTES; i++) b[i] = parseInt(hex.substr(i * 2, 2), 16);
    const d = new DataView(b.buffer);
    if (d.getUint32(0, true) !== MAGIC) return null;
    const text = (at, n) => { let s = ""; for (let i = at; i < at + n && b[i]; i++) s += String.fromCharCode(b[i]); return s; };
    return {
        name: text(8, 16), mode: d.getInt32(24, true), people: d.getInt32(32, true), tier: d.getInt32(36, true),
        seats: Math.min(8, Math.max(2, d.getInt32(40, true))), findable: b[69] !== 0,
    };
}

const text = (body, status = 200) => new Response(body, { status, headers: { "content-type": "text/plain" } });

export class Lobby extends DurableObject {
    constructor(ctx, env) {
        super(ctx, env);
        // pings get answered without waking the object up
        ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
    }

    // every match that's listed right now
    open() {
        const now = Date.now(), out = [];
        for (const ws of this.ctx.getWebSockets()) {
            const a = ws.deserializeAttachment();
            const pinged = this.ctx.getWebSocketAutoResponseTimestamp(ws)?.getTime() ?? 0;
            if (now - Math.max(a.heard, pinged) > QUIET_MS) { try { ws.close(1000, "quiet"); } catch {} continue; }
            if (a.here) out.push({ ws, ...a });
        }
        return out;
    }

    // tell the host someone's on the way, so the host sends a few packets out and its router opens up
    knock(row, me) {
        try { row.ws.send(`${me.ip} ${me.port}`); } catch {}
    }

    // where to send someone. same public IP means same house, and plenty of routers won't loop back to
    // their own public address, so those get the host's home-network address instead
    where(row, me) {
        return row.lan && row.ip === me.ip ? `${row.lan.ip} ${row.lan.port}` : `${row.ip} ${row.port}`;
    }

    async fetch(req) {
        const url = new URL(req.url), q = url.searchParams, seen = req.headers.get("CF-Connecting-IP") || "";

        if (url.pathname === "/host") {
            if (req.headers.get("Upgrade") !== "websocket") return text("websocket only", 426);
            if (this.ctx.getWebSockets().length >= MAX_HOSTS) return text("full", 503);
            const [client, server] = Object.values(new WebSocketPair());
            this.ctx.acceptWebSocket(server);
            server.serializeAttachment({ seen, heard: Date.now() });
            return new Response(null, { status: 101, webSocket: client });
        }

        if (url.pathname === "/find") { // the fullest match in your league and mode, never any other league
            const me = address(q.get("ip"), q.get("port"), seen), tier = Number(q.get("tier")), mode = Number(q.get("mode"));
            if (!me) return text("bad address", 400);
            let best = null;
            for (const r of this.open()) {
                const h = r.here;
                if (h.mode === mode && (tier === -2 ? h.tier >= 0 : h.tier === tier) && h.people < h.seats && (!best || h.people > best.here.people)) best = r;
            }
            if (!best) return text("");
            this.knock(best, me);
            return text(this.where(best, me));
        }

        if (url.pathname === "/ask") { // friends' rooms by name
            const who = (q.get("who") || "").toLowerCase().slice(0, 15);
            const lines = [];
            for (const r of this.open()) if (r.here.tier < 0 && r.here.findable && r.here.name.toLowerCase() === who && lines.length < 8) lines.push(`${r.hex} ${r.ip} ${r.port}`);
            return text(lines.join("\n"));
        }

        if (url.pathname === "/pick") { // joining one of those rooms
            const me = address(q.get("ip"), q.get("port"), seen);
            if (!me) return text("bad address", 400);
            const room = this.open().find((r) => r.ip === q.get("hip") && r.port === Number(q.get("hport")));
            if (!room) return text("");
            this.knock(room, me);
            return text(this.where(room, me));
        }

        return text("rewinders matchmaker\n");
    }

    // a host saying what its match looks like: "ip port <hex of net::Here> lanip lanport"
    webSocketMessage(ws, msg) {
        if (typeof msg !== "string" || msg.length > 400) return;
        const [ip, port, hex, lanIp, lanPort] = msg.split(" ");
        const a = ws.deserializeAttachment(), at = address(ip, port, a.seen), here = readHere(hex), lan = address(lanIp, lanPort, "");
        if (!at || !here) return;
        ws.serializeAttachment({ seen: a.seen, heard: Date.now(), ip: at.ip, port: at.port, hex: hex.toLowerCase(), here, lan });
    }

    webSocketClose(ws, code) {
        try { ws.close(code === 1005 || code === 1006 ? 1000 : code); } catch {}
    }
}
