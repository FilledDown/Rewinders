// What the computer players do. They only use what a player could see or hear.
#pragma once
#include "sim.h"

inline Input World::think(int i) {
    Player& p = pl[i];
    Brain& b = brain[i];
    Input c;
    c.yaw = p.yaw; c.pitch = p.pitch;
    if (!p.alive || countdown > 0) return c;
    V3 eye = p.eye();
    if ((b.scan -= TICK) <= 0) {
        b.scan = 0.15f;
        int best = -1; float bs = 1e9f;
        for (int j = 0; j < PLAYERS; j++) {
            if (!foe(i, j) || !pl[j].alive) continue;
            V3 d = pl[j].eye() - V3{0, 0.4f, 0} - eye;
            float l = len(d);
            if (pl[j].cloaked() && l > 3) continue;
            bool aware = dot(norm(d), facing(p.yaw, 0)) > 0.25f || l < 6 || (p.hurt_by == j && p.hurt_t < 1) || j == b.target;
            if (l > 45 || !aware || !sees(eye, pl[j].eye() - V3{0, 0.4f, 0})) continue;
            float score = l + pl[j].hp * 0.06f - (j == b.target ? 4 : 0) + (pl[j].person ? lerpf(10, 0, std::min(1.f, b.skill * 1.5f)) : 0); // gentler bots would rather fight each other
            if (score < bs) { bs = score; best = j; }
        }
        if (best >= 0 && best != b.target) b.react = lerpf(0.5f, 0.17f, b.skill) * rng.in(0.8f, 1.3f);
        b.target = best;
    }
    if ((b.strafe_t -= TICK) <= 0) { b.strafe_t = rng.in(0.35f, 1.0f); b.strafe = rng.f() < 0.5f ? -1.f : 1.f; }
    V3 go; // where to walk, in the world
    float want_yaw = p.yaw, want_pitch = 0;
    bool follow = true, leap = false;
    b.guard -= TICK; b.hold -= TICK; b.hit_t -= TICK;
    if (b.target >= 0 && pl[b.target].alive) {
        const Player& t = pl[b.target];
        b.seen = t.p; b.react -= TICK;
        V3 d = t.p + V3{0, t.tall() * 0.65f, 0} - eye;
        float l = std::max(len(d), 0.5f), off = lerpf(0.2f, 0.05f, b.skill);
        want_yaw = atan2f(-d.x, -d.z) + off * 2 * noise({time * 1.6f, i * 9.f, 0});
        want_pitch = atan2f(d.y, hypotf(d.x, d.z));
        V3 toward = norm({d.x, 0, d.z}), across{-toward.z, 0, toward.x};
        follow = fabsf(t.p.y - p.p.y) > 1.3f || l > 9;
        if (!follow) go = l > 2.3f ? toward + across * (b.strafe * 0.35f) : across * (b.strafe * 0.9f) + toward * (l < 1.3f ? -0.5f : 0.25f);
        float reach = GLOVES[p.glove].reach;
        bool ready = b.react <= 0 && fabsf(wrap(want_yaw - p.yaw)) < 0.5f;
        const bool in_time = p.act == IDLE || p.act_t / std::max(p.swing(), 0.01f) > SWEET_FROM + 0.05f || rng.f() < 0.25f * (1 - b.skill); // good bots keep the rhythm; bad ones mash
        if (ready && in_time && l < reach + 0.7f && b.hit_t <= 0) { c.fire = !p.was.fire; if (c.fire) b.hit_t = lerpf(0.75f, 0.08f, sqrtf(b.skill)) * rng.in(0.6f, 1.5f); }
        if (ready && l < 6 && l > 2.5f && b.hold < -3 && rng.f() < 0.01f) b.hold = rng.in(0.7f, 1.1f); // winds up a smash on the way in
        if (b.hold > 0) c.fire = true;
        bool threat = l < 3.6f && (t.act == JABBING || t.act == HOOKING || t.act == SMASHING) && t.act_t < 0.12f && dot(facing(t.yaw, 0), toward) < -0.6f;
        if (threat && b.guard < -0.4f && rng.f() < 0.02f + 0.05f * b.skill) b.guard = rng.in(0.25f, 0.5f);
        if (b.guard > 0) { c.block = true; c.fire = false; }
        if (l < 2.4f && ready && rng.f() < b.skill * 2 && rng.f() < (t.guard >= 0 ? 0.03f + 0.08f * b.skill : 0.004f)) c.kick = true;
        if (p.ground && l > 3 && l < 6.5f && len(p.v) > 7 && rng.f() < 0.012f * b.skill) c.slide = true;
        if (p.ground && rng.f() < 0.006f + 0.01f * b.skill) c.jump = true;
        if (!p.ground && l > 4 && rng.f() < 0.04f * b.skill) c.slide = true; // dashes in
        if (p.gift().power && p.power_cd <= 0 && l < 6 && rng.f() < 0.03f * b.skill) c.power = true;
        if (p.hp < 45 && p.hurt_t < 0.4f && p.clock > 9 && rng.f() < 0.05f * b.skill) c.rewind = true;
    }
    if (follow) { // hunt: walk to the nearest ticking you can hear
        b.prey_t -= TICK;
        if ((b.prey >= 0 && !pl[b.prey].alive) || b.prey_t <= 0 || len(p.p - b.roam) < 2) {
            b.prey = -1; b.prey_t = 2.5f; b.roam = arena.nodes[rng.below((int)arena.nodes.size())].p;
            float bd = 1e9f;
            for (int j = 0; j < PLAYERS; j++) if (foe(i, j) && pl[j].alive) { float d = len(pl[j].p - p.p); if (d > EARSHOT && p.clock > WARN) continue; d *= rng.in(0.8f, 1.2f); if (d < bd) { bd = d; b.prey = j; } }
            b.repath = 0;
        }
        if ((b.repath -= TICK) <= 0) { b.repath = rng.in(0.6f, 0.9f); b.path = find_path(p.p, b.target >= 0 ? pl[b.target].p : b.prey >= 0 ? pl[b.prey].p : b.roam, train_soon()); b.at = 0; }
        while (b.at < b.path.size()) {
            V3 d = arena.nodes[b.path[b.at]].p - p.p;
            if (hypotf(d.x, d.z) < 0.75f) b.at++; else break;
        }
        if (b.at < b.path.size()) {
            V3 d = arena.nodes[b.path[b.at]].p - p.p;
            go = norm({d.x, 0, d.z});
            if (b.at > 0) { V3 hop = arena.nodes[b.path[b.at]].p - arena.nodes[b.path[b.at - 1]].p; leap = hypotf(hop.x, hop.z) > 1.6f; }
            if (d.y > STEP && p.ground && hypotf(d.x, d.z) < 1.4f) c.jump = true;
            if (b.target < 0) {
                V3 look = arena.nodes[b.path[std::min(b.at + 3, b.path.size() - 1)]].p - p.p;
                want_yaw = atan2f(-look.x, -look.z);
                if (b.path.size() - b.at > 8 && p.ground && rng.f() < 0.006f * b.skill) c.slide = true;
            }
        } else if (b.prey >= 0) { V3 d = pl[b.prey].p - p.p; go = norm({d.x, 0, d.z}); want_yaw = atan2f(-d.x, -d.z); }
    }
    if (p.slide > 0) c.slide = true;
    if (p.k.rising) c.jump = true;
    if (!p.ground && leap) c.jump = true;
    if (train_soon() && p.p.z > 13.3f && p.p.z < 18.7f && p.p.y < 0.9f) go = {0, 0, p.p.z < 16 ? -1.f : 1.f};
    if (arena.drop && !leap) { // look where you are going, and brake before the edge
        auto edge = [&](V3 d, float far_) { V3 a = p.p + norm({d.x, 0, d.z}) * far_; return floor_under(a.x, a.z, p.p.y + 0.6f) < p.p.y - 4; };
        float sp = hypotf(p.v.x, p.v.z);
        if (sp > 1 && edge(p.v, 0.5f + sp * 0.11f)) { go = norm({-p.v.x, 0, -p.v.z}); c.jump = c.slide = false; b.repath = 0; }
        else if (len(go) > 0.1f && edge(go, 1)) { go = go * -0.7f; b.strafe = -b.strafe; c.slide = false; }
        if (sp > 4 && edge(p.v, sp * 0.75f)) { if (p.ground && !p.k.rising) c.jump = false; if (!p.ground) c.slide = false; }
    } else if (leap && p.ground) {
        V3 a = p.p + norm(go) * 0.9f;
        if (floor_under(a.x, a.z, p.p.y + 0.6f) < p.p.y - 1.5f) c.jump = true;
    }
    b.stuck_t += TICK;
    if (b.stuck_t > 0.8f) {
        if (len(p.p - b.stuck_p) < 0.7f) { c.jump = true; b.strafe = -b.strafe; b.repath = 0; V3 q = norm({go.z * b.strafe, 0, -go.x * b.strafe}); p.v += q * 3.f; }
        b.stuck_p = p.p; b.stuck_t = 0;
    }
    float turn_ = ease(lerpf(7, 14, b.skill), TICK), most = lerpf(4, 9, b.skill) * TICK;
    c.yaw = p.yaw + clampf(wrap(want_yaw - p.yaw) * turn_, -most, most);
    c.pitch = p.pitch + clampf((want_pitch - p.pitch) * turn_, -most, most);
    V3 ahead{-sinf(c.yaw), 0, -cosf(c.yaw)}, side{cosf(c.yaw), 0, -sinf(c.yaw)};
    c.x = dot(go, side); c.z = dot(go, ahead);
    return c;
}
