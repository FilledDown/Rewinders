// How a fighter hits, blocks and gets knocked about.
#pragma once
#include "sim.h"

inline void World::harm(int to, int from, float n, int how) {
    if (from >= 0 && to != from && !foe(to, from)) return;
    if (from >= 0 && pl[to].person && !pl[from].person) n *= lerpf(0.4f, 1, clampf(brain[from].skill * 1.4f, 0, 1)); // easy bots pull their punches
    if (n <= 0 || !pl[to].alive || (!pl[to].started && pl[to].age < 2)) return;
    if (from >= 0 && from != to) n *= pl[from].gift().dmg;
    harms.push_back({to, from, how, n});
}
// The enemy you'd hit swinging now, or -1
inline int World::in_reach(int i, float reach, float arc) const {
    const Player& p = pl[i];
    V3 f = facing(p.yaw, p.pitch), eye = p.eye();
    int best = -1; float bs = 1e9f;
    for (int j = 0; j < PLAYERS; j++) {
        if (!foe(i, j) || !pl[j].alive) continue;
        V3 d = pl[j].p + V3{0, pl[j].tall() * 0.65f, 0} - eye;
        float l = len(d), a = dot(norm(d), f);
        if (l > reach + HIT_SLACK || (a < arc - ARC_SLACK && l > 1.1f) || (a < 0 && arc >= 0) || !sees(eye, pl[j].eye())) continue;
        if (l - a * 2 < bs) { bs = l - a * 2; best = j; }
    }
    return best;
}
inline void World::swing(int i, int act_) {
    Player& p = pl[i];
    const Glove& g = GLOVES[p.glove];
    p.act = act_; p.act_t = 0; p.struck = false; p.charge = act_ == SMASHING ? p.charge : 0;
    // Swings carry you at whoever you are swinging at
    int j = act_ == SMASHING && p.glove < 2 ? -1 : in_reach(i, g.reach + (act_ == SMASHING ? 3.5f : 1.8f), 0.8f); // springs and cymbals smash from where they stand
    if (j >= 0) {
        V3 d = pl[j].p - p.p; d.y = 0;
        float l = len(d), want = act_ == SMASHING ? 13.f : 8.5f;
        d = norm(d);
        if (l > 1.3f && dot(p.v, d) < want) p.v += d * (want - dot(p.v, d));
    } else if (act_ == SMASHING) p.v += V3{-sinf(p.yaw), 0, -cosf(p.yaw)} * 4.f;
    say(E_SWING, i, -1, p.p, {}, act_);
}
inline void World::land(int i, int j, int how) {
    Player &p = pl[i], &q = pl[j];
    if (!foe(i, j) || (!q.started && q.age < 2)) return;
    const Glove& g = GLOVES[p.glove];
    V3 d = q.p - p.p; d.y = 0; d = norm(d);
    float dmg = (how == PUNCH || how == HOOK ? 1 + RHYTHM_DMG * p.rhythm : 1.f) * (how == PUNCH ? g.jab : how == HOOK ? g.hook : how == SMASH ? g.smash * lerpf(0.7f, 1, p.charge) : how == RUSH ? 26 : how == DIVE ? 24 : how == RISER ? 22 : how == RICOCHET ? 30 : how == PHASE ? 20 : 14);
    dmg *= 1 + 0.6f * clampf((hypotf(p.v.x, p.v.z) - RUN) / 9, 0, 1); // speed is damage
    bool front = dot(facing(q.yaw, 0), d) < -0.25f, behind = dot(facing(q.yaw, 0), d) > 0.45f;
    float knock = how == PUNCH ? 3.f : how == HOOK ? 8.f : how == PHASE || how == RISER ? 2.f : how == RUSH ? 11.f : 13.f, stun = how == PUNCH ? 0.13f : how == HOOK ? 0.2f : how == SMASH ? 0.45f : 0.35f;
    if (how != KICK) knock *= g.knock;
    if (q.guard >= 0 && front) {
        if (how != KICK && q.guard < PARRY) { // caught it: they reel, you gain time
            p.stun = 0.8f; p.act = IDLE; p.v = d * -7.f; p.hit_t = 9;
            q.clock = std::min(cap(), q.clock + 1); q.guard_cd = 0;
            say(E_PARRY, j, i, q.p);
            return;
        }
        if (how == PUNCH || how == HOOK) {
            harm(j, i, dmg * 0.2f, how);
            q.v += d * (knock * 0.4f);
            say(E_BLOCK, j, i, q.p);
            return;
        }
        q.guard_cd = 1.5f; stun = 0.7f; // kicks and smashes go straight through
        say(E_BREAK, j, i, q.p);
    }
    if (behind && how != KICK) { // the key
        dmg *= g.back;
        float s = std::min(g.steal * p.gift().steal, std::max(0.f, q.clock - 0.2f));
        q.clock -= s; p.clock = std::min(cap(), p.clock + s);
        say(E_STEAL, i, j, q.p, {}, 0, s);
    }
    const bool counter = (q.act == JABBING || q.act == HOOKING || q.act == SMASHING || q.act == KICKING) && q.act_t < q.impact(); // caught them winding up
    if (counter) { dmg *= 1.4f; stun = std::max(stun, 0.3f); q.act = IDLE; q.queued = false; say(E_COUNTER, i, j, q.p); }
    p.hit_t = 0;
    harm(j, i, dmg, how);
    if (how == RISER) { // up you both go
        shove(j, i, d, 1, 0.55f);
        q.v = {p.v.x * 0.6f, 10, p.v.z * 0.6f}; q.ground = false; q.knock_t = 0; q.knock_by = i;
        return;
    }
    shove(j, i, d, knock, how == RUSH || how == DIVE || how == RICOCHET ? 0.35f : stun);
}
inline void World::shove(int j, int by, V3 d, float knock, float stun) {
    Player& q = pl[j];
    if (q.power_t > 0 && q.gift().power == UNSTOPPABLE) return;
    q.v = V3{q.v.x * 0.3f, q.v.y, q.v.z * 0.3f} + d * knock;
    if (knock > 5) { q.v.y = std::max(q.v.y, knock * 0.36f); q.ground = false; q.knock_t = 0; q.knock_by = by; }
    q.k.move = ON_FEET; q.k.wall = {}; q.k.dash_t = 9; q.k.rising = false; q.slide = 0; q.guard = -1;
    q.stun = std::max(q.stun, stun);
    q.rhythm = 0; q.mash = 0; q.sweet = false; // getting hit breaks your rhythm
}
inline void World::fight(int i, const Input& c) {
    Player& p = pl[i];
    const Glove& g = GLOVES[p.glove];
    p.act_t += TICK; p.since += TICK; p.winded -= TICK; p.hit_t += TICK; p.kick_cd -= TICK; p.guard_cd -= TICK; p.knock_t += TICK; p.tackle_cd -= TICK; p.special_cd -= TICK;
    if (p.stun > 0) { p.stun -= TICK; p.act = IDLE; p.guard = -1; p.charge = 0; p.queued = false; return; }
    bool press = c.fire && !p.was.fire && p.winded <= 0, free_ = p.act == IDLE || p.act == CHARGING;
    if (c.block && free_ && p.guard_cd <= 0) { p.act = IDLE; p.charge = 0; p.queued = false; p.guard = p.guard < 0 ? 0 : p.guard + TICK; return; }
    if (p.guard >= 0) p.guard_cd = 0.25f; // so tapping block can't parry everything
    p.guard = -1;
    if (c.kick && !p.was.kick && p.kick_cd <= 0 && free_) { p.kick_cd = KICK_WAIT; swing(i, KICKING); return; }
    if (p.act == IDLE) {
        float sp = hypotf(p.v.x, p.v.z);
        if ((press || p.queued) && p.special_cd <= 0) { // how you are moving decides what you throw
            V3 f{-sinf(p.yaw), 0, -cosf(p.yaw)};
            int s = p.k.dash_t < 0.45f ? PHASING : dot(p.k.wall, p.k.wall) > 0 ? REBOUNDING : p.slide > 0 ? RISING : !p.ground && p.k.air > 0.3f && p.v.y < 1 && p.k.move == ON_FEET ? DIVING : p.ground && sp > RUN * 1.1f && dot(p.v, f) > RUN * 0.85f ? RUSHING : IDLE;
            if (s != IDLE) { p.queued = false; special(i, s); return; }
        }
        if (press || p.queued) {
            p.queued = false;
            p.combo = p.since < 0.55f ? (p.combo + 1) % g.chain : 0;
            swing(i, p.combo == g.chain - 1 ? HOOKING : JABBING);
        }
    } else if (p.act == CHARGING) {
        float before = p.charge;
        p.charge = std::min(1.f, p.act_t / CHARGE);
        if (before < 1 && p.charge >= 1) say(E_CHARGE, i, -1, p.p);
        if (!c.fire) { if (p.charge > 0.4f) swing(i, SMASHING); else p.act = IDLE; }
    } else {
        if (press && p.act < RUSHING && p.act != CHARGING) { // timing: too early is a mash, the sweet spot powers the next blow
            const float u = p.act_t / std::max(p.swing(), 0.01f);
            if (u < CHAIN_OPEN) p.mash++; else { p.queued = true; p.sweet = u >= SWEET_FROM && u <= SWEET_TO; }
        }
        if (p.act == DIVING) { // a dive hits whatever it meets on the way down
            if (p.act_t > 0.05f && !p.struck) if (int j = in_reach(i, 2.2f, 0.4f); j >= 0) { p.struck = true; land(i, j, DIVE); p.v = {-p.v.x * 0.25f, 7.5f, -p.v.z * 0.25f}; p.k.air = 0; p.k.dash_cd = std::min(p.k.dash_cd, 0.2f); }
            if (p.ground || p.act_t >= p.swing()) { p.act = IDLE; p.since = 0; }
            return;
        }
        if (!p.struck && p.act_t >= p.impact()) {
            p.struck = true;
            int how = p.act == JABBING ? PUNCH : p.act == HOOKING ? HOOK : p.act == SMASHING ? SMASH : p.act == RUSHING ? RUSH : p.act == RISING ? RISER : p.act == REBOUNDING ? RICOCHET : p.act == PHASING ? PHASE : KICK;
            float reach = how == RUSH || how == RISER ? 3.2f : how == RICOCHET ? 3.6f : how == PHASE ? 3.4f : how == KICK ? 2.7f : how == SMASH && p.glove == 0 ? 7.5f : g.reach + (how == SMASH ? 0.6f : 0), arc = how == RICOCHET ? 0.1f : how == PHASE ? -1.f : how == RUSH || how == RISER ? 0.45f : how == KICK ? 0.6f : how == SMASH && p.glove == 0 ? 0.95f : g.arc; // a smashed spring flies
            if (how == SMASH && p.glove == 1) { // a thunderclap all round you; on the ground it also throws you up
                shock(i, 4.6f, 26 * p.charge);
                if (p.ground) { p.v.y = 8.5f; p.ground = false; }
            } else if (how == SMASH && p.glove == 2) { // slam the ground, or dive at it
                if (p.ground) shock(i, 3.4f, 40 * p.charge); else { p.slam = true; p.v = {p.v.x * 0.5f, -24, p.v.z * 0.5f}; }
            } else if (how == SMASH && p.glove == 3) { // grab, and throw them over your shoulder
                if (int j = in_reach(i, 3.6f, 0.6f); j >= 0) {
                    land(i, j, how);
                    Player& q = pl[j];
                    V3 f{-sinf(p.yaw), 0, -cosf(p.yaw)};
                    q.v = f * -10.f + V3{0, 7, 0}; q.ground = false;
                    float s = rule().clock ? std::min(3.f, std::max(0.f, q.clock - 0.2f)) : 0;
                    q.clock -= s; p.clock = std::min(cap(), p.clock + s);
                    say(E_GRAB, i, j, q.p, {}, 0, s);
                }
            } else if (arc < 0.5f && how != RUSH && how != RISER && how != PHASE) { // wide gloves hit everyone in front
                for (int j = 0; j < PLAYERS; j++) {
                    if (!foe(i, j) || !pl[j].alive) continue;
                    V3 d = pl[j].p + V3{0, pl[j].tall() * 0.65f, 0} - p.eye();
                    if (len(d) < reach + HIT_SLACK && dot(norm(d), facing(p.yaw, p.pitch)) > arc - ARC_SLACK && sees(p.eye(), pl[j].eye())) land(i, j, how);
                }
            } else if (int j = in_reach(i, reach, arc); j >= 0) land(i, j, how);
                else if (how == PUNCH || how == HOOK) { p.extra = p.swing() * WHIFF; p.rhythm = 0; } // a miss leaves you open
                else if (how == SMASH && p.hit_t > 0) {
                    V3 f = facing(p.yaw, p.pitch);
                    if (wall_ray(p.eye(), f, 2.8f) < 2.8f) { // nobody there, but a wall or the floor: spring off it
                        p.v = p.v * 0.5f - f * (8 + 5 * p.charge);
                        p.ground = p.k.rising = false; p.k.air = 0; p.k.climb = 0.6f; p.k.last_wall = {};
                        feed(p, 0.2f);
                        say(E_LAUNCH, i, -1, p.p, f);
                    }
                }
        }
        if (p.act != IDLE && p.act_t >= p.swing() + p.extra) {
            bool punch = p.act == JABBING || p.act == HOOKING;
            if (punch && p.mash >= 2) { p.queued = false; p.combo = 0; p.rhythm = 0; p.winded = WINDED; say(E_WINDED, i, -1, p.p); } // mashing: the chain breaks and you're open
            else if (punch && p.queued && p.sweet && p.hit_t < p.swing()) { p.rhythm = std::min(RHYTHM_MAX, p.rhythm + 1); say(E_RHYTHM, i, -1, p.p, {}, p.rhythm); }
            p.mash = 0; p.extra = 0; p.sweet = false;
            p.act = IDLE; p.since = 0;
            if (punch && c.fire && !p.queued) { p.act = CHARGING; p.act_t = 0; } // keep holding to wind up a smash
        }
    }
}
// Sliding into legs, and landing on heads
inline void World::collide() {
    for (int i = 0; i < PLAYERS; i++) for (int j = 0; j < PLAYERS; j++) {
        Player &p = pl[i], &q = pl[j];
        if (!foe(i, j) || !p.alive || !q.alive || p.rewinding >= 0) continue;
        V3 d = q.p - p.p;
        float flat = hypotf(d.x, d.z);
        if (p.slide > 0 && p.tackle_cd <= 0 && flat < 1.25f && fabsf(d.y) < 0.9f && hypotf(p.v.x, p.v.z) > 7 && (q.started || q.age > 2)) {
            p.tackle_cd = 0.8f; p.hit_t = 0;
            harm(j, i, 16, TACKLE);
            shove(j, i, norm({p.v.x, 0, p.v.z}), 6, 0.7f);
        }
        float above = p.p.y - (q.p.y + q.tall());
        if (!p.ground && p.v.y < -5 && flat < 0.95f && above > -0.6f && above < 0.3f && (q.started || q.age > 2)) {
            p.v.y = 9.5f; p.hit_t = 0; p.k.air = 0; p.k.climb = 0.6f;
            feed(p, 0.15f);
            harm(j, i, 42, STOMP);
            shove(j, i, {}, 0, 0.5f);
        }
    }
}
// Hits everyone near you that you can see.
inline void World::shock(int i, float reach, float dmg) {
    Player& p = pl[i];
    say(E_SHOCK, i, -1, p.p, {}, p.glove, reach);
    for (int j = 0; j < PLAYERS; j++) {
        Player& q = pl[j];
        if (!foe(i, j) || !q.alive || (!q.started && q.age < 2)) continue;
        V3 d = q.p - p.p;
        if (len(d) > reach || !sees(p.eye(), q.eye())) continue;
        d.y = 0; p.hit_t = 0;
        harm(j, i, dmg * lerpf(1, 0.6f, len(d) / reach), SMASH);
        shove(j, i, norm(d), 9 * GLOVES[p.glove].knock, 0.45f);
    }
}
// The attacks that come out of moving.
inline void World::special(int i, int act_) {
    Player& p = pl[i];
    V3 f{-sinf(p.yaw), 0, -cosf(p.yaw)}, aim = facing(p.yaw, p.pitch);
    float sp = hypotf(p.v.x, p.v.z);
    swing(i, act_);
    p.special_cd = act_ == DIVING ? 1.4f : 0.75f;
    if (act_ == RUSHING) { p.v = f * std::max(sp + 2, 13.f); p.v.y = 3.2f; p.ground = false; }
    if (act_ == DIVING) { aim.y = std::min(aim.y, -0.35f); p.v = norm(aim) * std::max(17.f, sp + 4); }
    if (act_ == RISING) { p.slide = 0; p.v = f * (sp * 0.75f); p.v.y = 9; p.ground = false; }
    if (act_ == REBOUNDING) { V3 n = p.k.wall; p.v = n * 7.f + f * std::max(9.f, sp * 0.8f); p.v.y = 4.5f; p.k.wall = {}; p.k.lock = 0.3f; p.k.last_wall = n; }
    if (act_ == PHASING) { p.k.dash_t = 9; int j = in_reach(i, 6, 0.5f); if (j >= 0) { V3 d = pl[j].p - p.p; d.y = 0; p.v = norm(d) * 20.f; } }
}
// Your style's power, on F.
inline void World::use_power(int i) {
    Player& p = pl[i];
    const Style& s = p.gift();
    p.power_cd = s.wait;
    say(E_POWER, i, -1, p.p, facing(p.yaw, 0), s.power);
    auto near_ = [&](float r, auto&& f) { for (int j = 0; j < PLAYERS; j++) if (foe(i, j) && pl[j].alive && len(pl[j].p - p.p) < r && sees(p.eye(), pl[j].eye())) f(j); };
    switch (s.power) {
    case BLINK: {
        V3 d = facing(p.yaw, 0), at = p.p;
        for (float go = 0.5f; go <= 7; go += 0.5f) { V3 q = p.p + d * go + V3{0, 0.1f, 0}; if (fabsf(q.x) > arena.hx - 0.5f || fabsf(q.z) > arena.hz - 0.5f || wall_ray(p.eye(), d, go + 0.4f) < go + 0.4f) break; if (!blocked(q, TALL)) at = q; }
        p.p = at; p.past.clear(); p.tape.clear();
        break;
    }
    case QUAKE: shock(i, 5.5f, 30); break;
    case CLOAK: case UNSTOPPABLE: p.power_t = 3; p.stun = 0; break;
    case STASIS: near_(8, [&](int j) { pl[j].slow = 3; }); break;
    case DOUBLE: if (p.tape.size() > 30) { echoes.push_back({i, 0, p.tape}); say(E_ECHO, i, -1, p.p); } else p.power_cd = 1; break;
    case ZERO_HOUR: near_(8, [&](int j) { if (!(pl[j].power_t > 0 && pl[j].gift().power == UNSTOPPABLE)) { pl[j].stun = std::max(pl[j].stun, 1.2f); pl[j].v = {}; } }); break;
    }
}
// Echoes walk through what their owner did, and hit half as hard.
inline void World::run_echoes() {
    for (size_t e = 0; e < echoes.size();) {
        Echo& q = echoes[e];
        if (q.at >= q.tape.size() || !pl[q.who].alive) { echoes.erase(echoes.begin() + e); continue; }
        const Frame_& t = q.tape[q.at++];
        if (t.hit) for (int j = 0; j < PLAYERS; j++) {
            if (!foe(q.who, j) || !pl[j].alive) continue;
            V3 d = pl[j].p + V3{0, 1, 0} - t.p - V3{0, 1.4f, 0};
            if (len(d) > 3.2f || dot(norm(d), facing(t.yaw, t.pitch)) < 0.5f) continue;
            harm(j, q.who, t.act == SMASHING ? 22.f : t.act == JABBING ? 9.f : 15.f, ECHO);
            d.y = 0; shove(j, q.who, norm(d), 4, 0.1f);
        }
        e++;
    }
}
