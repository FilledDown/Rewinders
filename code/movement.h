// How a fighter moves. Speed is something you build and keep: "flow" raises your top speed, and every trick feeds it.
// walk() runs once a tick: dash, jump, steer, walls, zip lines, then travel() moves the body without passing through anything.
#pragma once
#include "sim.h"

inline void World::start_move(Player& p, int move, V3 to, V3 vel, float secs) {
    p.k.move = move; p.k.t = 0; p.k.secs = secs; p.k.from = p.p; p.k.to = to; p.k.vel = vel; p.k.dash_t = 9; p.slide = 0;
}
inline void World::feed(Player& p, float n) { p.k.flow = clampf(p.k.flow + n, 0, 1); }

// Vaults, climbs over ledges and zip lines move you along a set path. True while one is running.
inline bool World::scripted(int i, const Input& c) {
    Player& p = pl[i];
    Parkour& k = p.k;
    if (k.move == ON_FEET) return false;
    k.t += TICK;
    p.low = p.ground = false;
    if (k.move == ZIPPING) {
        V3 d = k.to - k.from; float l = len(d), f = k.t * 15 / l; d = d * (1 / l);
        p.p = k.from + d * std::min(k.t * 15, l) - V3{0, 2.2f, 0};
        p.v = d * 15.f;
        if ((c.jump && !p.was.jump) || (c.slide && !p.was.slide) || f >= 1) { k.move = ON_FEET; k.lock = 0.4f; k.air = 0; p.v = d * 14.f + V3{0, f >= 1 ? 2.f : 5.f, 0}; say(E_JUMP, i, -1, p.p); }
        return true;
    }
    float f = std::min(1.f, k.t / k.secs), xz = k.move == VAULT ? f : smooth(0.45f, 1, f), y = k.move == VAULT ? smooth(0, 0.6f, f) : smooth(0, 0.8f, f);
    p.p = {lerpf(k.from.x, k.to.x, xz), lerpf(k.from.y, k.to.y, y) + (k.move == VAULT ? sinf(f * PI) * 0.1f : 0), lerpf(k.from.z, k.to.z, xz)};
    p.v = k.vel;
    bool leap = k.move == VAULT && f > 0.4f && p.jump_buf > 0; // jumping off the top of a vault
    if (f < 1 && !leap) return true;
    if (leap) p.p = k.to;
    k.move = ON_FEET; p.ground = true; p.v.y = 0; k.air = 0; k.climb = 0.6f; p.coyote = 0.1f;
    return !leap;
}

// A short burst wherever you are steering. Shift in the air.
inline bool World::dash(int i, const Input& c, V3 wish, V3& h) {
    Player& p = pl[i];
    Parkour& k = p.k;
    bool landing = p.v.y < -HARD_FALL * 0.8f && wall_ray(p.p + V3{0, 0.3f, 0}, {0, -1, 0}, 3.5f) < 3.5f; // then Shift means "roll"
    if (c.slide && !p.was.slide && !p.ground && p.coyote <= 0 && k.dash_cd <= 0 && !landing) {
        k.dash = norm(wish); k.dash_t = 0; k.dash_cd = DASH_WAIT * p.gift().dash; k.entry = len(h); k.lock = 0.15f; k.wall = {}; k.rising = false;
        feed(p, 0.08f);
        say(E_DASH, i, -1, p.p, k.dash);
    }
    if (k.dash_t < DASH_TIME) { h = k.dash * std::max(DASH_SPEED, k.entry + 3); p.v.y = 0.6f; return true; }
    if (k.dash_t < DASH_TIME + TICK) h = k.dash * clampf(k.entry + 1.5f, RUN + 3, TOP_SPEED);
    return false;
}

// Turns what you are pressing into horizontal speed.
inline void World::steer(int i, const Input& c, V3 wish, V3& h) {
    Player& p = pl[i];
    Parkour& k = p.k;
    float wl = len(wish), sp = len(h);
    V3 d = norm(wish);
    if (c.slide && (!p.was.slide || k.prime < 0.2f) && p.ground && p.slide <= 0 && p.slide_cd <= 0 && sp > 4) { // a fresh press (or one just before): holding the key doesn't chain slides
        p.slide = 1; p.slide_cd = 0.9f; k.slide_t = 0;
        h = (wl > 0.1f ? d : norm(h)) * clampf(sp + 2, SLIDE, TOP_SPEED);
        feed(p, 0.06f);
        say(E_SLIDE, i, -1, p.p);
    }
    if (p.slide > 0) { // glides at first, then grips
        k.slide_t += TICK;
        sp = std::max(0.f, len(h) - (k.slide_t < 0.6f ? 3.f : k.slide_t < 1.2f ? 7.f : 14.f) * TICK);
        h = (wl > 0.1f ? turn(norm(h), d, 2.4f * TICK) : norm(h)) * sp;
        if (!c.slide || sp < 6) p.slide = 0;
    } else if (p.ground) {
        // You build into a sprint: a jog at first, full speed after about a second of running forwards
        const bool pushing = wl > 0.1f && dot(d, V3{-sinf(p.yaw), 0, -cosf(p.yaw)}) > 0.6f && p.knock_t > 0.4f && p.guard < 0;
        p.build = clampf(p.build + (pushing ? TICK / SPRINT_UP : -TICK * 2.5f), 0, 1);
        float most = (RUN * lerpf(JOG, 1, p.build) + FLOW * k.flow) * (k.hard_t < 0.28f ? 0.6f : 1.f);
        most *= p.gift().speed;
        if (p.guard >= 0) most = 5.5f;
        if (p.slow > 0) most *= 0.5f;
        if (sp > most && dot(h, wish) > 0) most = std::max(most, sp - 8 * TICK); // faster than you can run: bleed it off slowly
        V3 gap = wish * most - h;
        float grip = (p.knock_t < 0.4f || p.stun > 0 ? 14 : wl < 0.1f ? 55 : dot(h, wish) < 0 ? 115 : 80) * TICK, l = len(gap); // you skid when hit, and turn on a pin
        h += l > grip ? gap * (grip / l) : gap;
    } else if (wl > 0.1f) { // in the air you keep your speed and bend where it points
        float cur = dot(h, d);
        if (cur < RUN * 0.95f && (sp < RUN || cur < 0)) h += d * std::min(RUN * 0.95f - cur, 28 * TICK);
        else if (cur > 0) h = turn(norm(h), d, 3.2f * TICK) * sp;
    }
}

// Run along walls, climb them, kick off them. True while running on one.
inline bool World::walls(int i, const Input& c, V3 ahead, V3& h) {
    Player& p = pl[i];
    Parkour& k = p.k;
    k.climbing = false;
    bool running = false, touching = false;
    for (V3 d : {V3{1, 0, 0}, V3{-1, 0, 0}, V3{0, 0, 1}, V3{0, 0, -1}}) {
        if (!wall_beside(p.p, d)) continue;
        V3 n = -d, along = h - n * dot(h, n);
        bool same = dot(n, k.last_wall) > 0.5f;
        float into = dot(ahead, d), as = len(along);
        touching = true; k.touch = n;
        if (k.lock > 0 || c.z < 0.1f || p.slide > 0) continue;
        if (into > 0.72f) {
            if (k.climb > 0 && p.v.y < 6) { k.climb -= TICK; k.climbing = true; p.v.y = std::max(p.v.y, 5.4f); }
        } else if (as > 3.5f && k.wall_t < 1.3f && dot(along, ahead) > 0 && (!same || k.kicks == 0 || k.wall_t > 0)) {
            if (k.wall_t <= 0) { p.v.y = clampf(p.v.y, 2, 5); say(E_WALL, i, -1, p.p, n); }
            running = true; k.rising = false;
            k.wall = n; k.wall_t += TICK;
            p.v.y = std::max(p.v.y - 5 * TICK, lerpf(1.6f, -2.2f, k.wall_t / 1.3f));
            h = norm(along) * std::min(std::max(as, std::min(RUN + 3, as + 14 * TICK)), TOP_SPEED);
            feed(p, 0.2f * TICK);
            break;
        }
    }
    k.wall_gap = touching ? 0 : k.wall_gap + TICK;
    // A kick goes where you are looking, keeps the speed you had, and forgives you for being a moment late
    bool same = dot(k.touch, k.last_wall) > 0.5f;
    if (p.jump_buf > 0 && k.air > 0.12f && k.lock <= 0 && k.wall_gap < 0.14f && !(same && k.kicks >= 2)) {
        V3 n = k.touch, along = h - n * dot(h, n);
        float out = std::max(0.f, dot(ahead, n));
        h = along + n * 6.8f + ahead * (out * 3.5f);
        if (len(h) < RUN + 0.5f) h = norm(h) * (RUN + 0.5f);
        p.v.y = JUMP; p.jump_buf = 0; k.lock = 0.28f; k.kick_t = 0; k.rising = true;
        k.kicks = same ? k.kicks + 1 : 1; k.last_wall = n; k.wall_t = 0; k.wall = {}; k.climb = std::max(k.climb, 0.25f);
        feed(p, 0.12f);
        say(E_KICK, i, -1, p.p, n);
        return false;
    }
    if (!running) { if (dot(k.wall, k.wall) > 0) k.last_wall = k.wall; k.wall = {}; }
    return running;
}
// Jump into a zip line and keep holding jump. True if you caught one.
inline bool World::catch_zip(int i, const Input& c, V3 ahead) {
    Player& p = pl[i];
    Parkour& k = p.k;
    if (p.ground || k.lock > 0 || !c.jump || k.air < 0.15f) return false;
    for (size_t z = 0; z < arena.zips.size(); z++) {
        auto& q = arena.zips[z];
        V3 d = q.b - q.a, o = p.p + V3{0, 2.2f, 0} - q.a;
        float f = clampf(dot(o, d) / dot(d, d), 0.02f, 0.98f);
        if (len(o - d * f) > 1.3f) continue;
        start_move(p, ZIPPING, dot(d, ahead) > 0 ? q.b : q.a, {}, 1);
        k.from = q.a + d * f; k.zip = (int)z;
        feed(p, 0.2f);
        say(E_ZIP, i, -1, p.p);
        return true;
    }
    return false;
}

// Moves the body, stepping up, vaulting, climbing and landing as it meets things.
inline void World::travel(int i, const Input& c, V3 wish, V3 ahead, bool on_wall) {
    Player& p = pl[i];
    Parkour& k = p.k;
    float tall = p.tall(), fall = p.v.y, wl = len(wish), sp = hypotf(p.v.x, p.v.z);
    bool was_ground = p.ground;
    for (int axis = 0; axis < 2; axis++) {
        V3 q = p.p;
        float& v = axis ? p.v.z : p.v.x;
        (axis ? q.z : q.x) += v * TICK;
        float top = overlap_top(q, tall);
        if (top < -1e8f) { p.p = q; continue; }
        float rise = top - p.p.y;
        bool fits = rise < MANTLE_UP && !blocked({q.x, top + 0.001f, q.z}, TALL), into = wl > 0.1f && (axis ? wish.z : wish.x) * v > 0;
        if (fits && rise <= STEP) { p.p = {q.x, top + 0.001f, q.z}; p.v.y = std::max(p.v.y, 0.f); p.ground = was_ground = true; }
        else if (fits && into && rise > 0.2f && (rise <= VAULT_UP ? fabsf(v) > 3 || !p.ground : !p.ground && p.v.y < 6.5f)) {
            V3 to{q.x, top + 0.001f, q.z}, push = to;
            (axis ? push.z : push.x) += v > 0 ? 0.35f : -0.35f;
            if (!blocked(push, TALL)) to = push;
            bool vault = rise <= VAULT_UP && sp > 5;
            start_move(p, vault ? VAULT : MANTLE, to, vault ? V3{p.v.x, 0, p.v.z} : norm(wish) * 6.f, vault ? 0.22f : 0.18f + rise * 0.09f);
            feed(p, vault ? 0.12f : 0.04f);
            say(vault ? E_VAULT : E_MANTLE, i, -1, p.p);
            return;
        } else {
            if (p.knock_t < 0.8f && fabsf(v) > 7 && rise > CLIMB) { // knocked into a wall
                p.knock_t = 9; p.stun = std::max(p.stun, 0.35f);
                harm(i, p.knock_by, 18, SLAM);
                say(E_SLAM, i, p.knock_by, p.p);
            }
            v = 0;
        }
    }
    if (!on_wall && k.dash_t >= DASH_TIME && !(p.act == DIVING && p.act_t < 0.35f)) p.v.y -= GRAVITY * rule().gravity * (p.v.y < 0 ? 1.15f : 1.f) * TICK;
    V3 q = p.p;
    q.y += p.v.y * TICK;
    float top = overlap_top(q, tall);
    bool land_ = false;
    if (top < -1e8f) { p.p = q; p.ground = false; }
    else if (p.v.y <= 0) { p.p.y = std::max(top, q.y) + 0.0005f; land_ = !was_ground; p.ground = true; p.v.y = 0; }
    else p.v.y = 0;
    if (was_ground && !p.ground && p.v.y <= 0) { // stay glued to stairs going down
        float t = overlap_top(p.p - V3{0, STEP, 0}, tall);
        if (t > -1e8f && t <= p.p.y + 0.01f) {
            if (p.slide > 0) { float gain = 1 + (p.p.y - t) * 0.35f; p.v.x *= gain; p.v.z *= gain; } // sliding downstairs speeds you up
            p.p.y = t + 0.0005f; p.ground = true; p.v.y = 0;
        }
    }
    p.p.x = clampf(p.p.x, -arena.hx + WIDE, arena.hx - WIDE); p.p.z = clampf(p.p.z, -arena.hz + WIDE, arena.hz - WIDE); // never past the map's own outer walls
    if (p.ground) for (auto& pad : arena.pads) if (hypotf(p.p.x - pad.x, p.p.z - pad.z) < 1.1f && fabsf(p.p.y - pad.y) < 0.4f) {
        p.v.y = 13; p.ground = land_ = false; p.slide = 0; k.air = 0; k.climb = 0.6f; k.last_wall = {};
        feed(p, 0.1f);
        say(E_BOUNCE, i, -1, p.p);
    }
    if (!land_) return;
    k.land_t = 0;
    if (p.slam) { p.slam = false; shock(i, 4.4f, 44); return; } // hammers first
    if (fall > -HARD_FALL) { if (fall < -4) say(E_LAND, i, -1, p.p, {}, 0, -fall); return; }
    V3 f{p.v.x, 0, p.v.z};
    if (k.prime < 0.35f) { // pressing slide just before you land turns the fall into a roll
        V3 d = wl > 0.1f ? norm(wish) : len(f) > 1 ? norm(f) : ahead;
        f = d * std::min(std::max(len(f) + 1.5f, RUN + 2), TOP_SPEED);
        k.roll_t = 0; p.slide_cd = 0.4f;
        feed(p, 0.25f);
        say(E_ROLL, i, -1, p.p);
    } else { f = f * 0.65f; k.hard_t = 0; feed(p, -0.3f); say(E_HARD, i, -1, p.p, {}, 0, -fall); }
    p.v.x = f.x; p.v.z = f.z;
}

inline void World::walk(int i, const Input& c) {
    Player& p = pl[i];
    Parkour& k = p.k;
    k.roll_t += TICK; k.hard_t += TICK; k.land_t += TICK; k.kick_t += TICK; k.dash_t += TICK; k.dash_cd -= TICK; k.lock -= TICK; p.slide_cd -= TICK;
    k.prime = c.slide && !p.was.slide ? 0 : k.prime + TICK;
    p.jump_buf = c.jump && !p.was.jump ? 0.12f : p.jump_buf - TICK;
    if (scripted(i, c)) return;
    V3 ahead{-sinf(p.yaw), 0, -cosf(p.yaw)}, side{cosf(p.yaw), 0, -sinf(p.yaw)}, wish = ahead * c.z + side * c.x;
    if (len(wish) > 1) wish = norm(wish);
    V3 h{p.v.x, 0, p.v.z};
    float sp = len(h);
    p.coyote = p.ground ? 0.1f : p.coyote - TICK;
    k.air = p.ground ? 0 : k.air + TICK;
    if (p.ground) { k.wall_t = 0; k.climb = 0.6f; k.kicks = 0; k.last_wall = {}; k.wall_gap = 9; }
    if (sp < 5) feed(p, -1.2f * TICK);
    else if (p.ground && c.z > 0.5f && k.hard_t > 0.5f) feed(p, 0.15f * TICK);

    bool jumped = p.jump_buf > 0 && p.coyote > 0;
    if (jumped) {
        if (k.land_t < 0.1f && sp > RUN) feed(p, 0.05f); // jumping the moment you land
        p.v.y = JUMP; p.ground = false; k.rising = true;
        p.coyote = p.jump_buf = p.slide = 0;
        say(E_JUMP, i, -1, p.p);
    }
    if (k.rising && !c.jump) { if (p.v.y > 2.5f) p.v.y *= 0.6f; k.rising = false; } // let go early for a short hop
    if (p.v.y <= 0) k.rising = false;

    bool dashing = dash(i, c, len(wish) > 0.1f ? wish : ahead, h), on_wall = false;
    if (!dashing) {
        steer(i, c, wish, h);
        if (p.ground || jumped) { k.climbing = false; k.wall = {}; } else on_wall = walls(i, c, ahead, h);
        if (catch_zip(i, c, ahead)) return;
        if (len(h) > TOP_SPEED) h = norm(h) * TOP_SPEED;
    }
    p.v.x = h.x; p.v.z = h.z;
    p.low = p.slide > 0 || k.roll_t < 0.3f || (p.low && blocked(p.p, TALL));
    travel(i, c, wish, ahead, on_wall);
    if ((p.ground && p.slide <= 0 && k.roll_t > 0.3f) || on_wall || k.climbing) {
        float before = p.stride;
        p.stride += (k.climbing ? 5 : hypotf(p.v.x, p.v.z)) * TICK;
        if (int(before / 2.4f) != int(p.stride / 2.4f)) say(E_STEP, i, -1, p.p, {}, on_wall ? 1 : 0);
    }
}
