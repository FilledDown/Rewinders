// How everything moves: the fighters, your hands, and the camera.
#pragma once

// --- fighters ------------------------------------------------------------------
// A fighter plays one whole-body animation, with whatever its fists are doing laid over the top. When the animation changes,
// it carries the last pose across and lets the difference melt away, so nothing ever snaps.
struct Spring1 { float x = 0, v = 0; void go(float to, float stiff, float damp, float dt) { v += ((to - x) * stiff - v * damp) * dt; x += v * dt; } };
struct Melt { // carries the last pose into a new animation, then lets go of it
    Rig last, gap; float t = 1, secs = 0.16f;
    void start(const Rig& to, float over) { for (int b = 0; b < BONES; b++) gap.q[b] = last.q[b] * conj(to.q[b]); gap.loc = last.loc - to.loc; t = 0; secs = over; }
    void go(Rig& pose, float dt) {
        if (t < 1) {
            t = std::min(1.f, t + dt / secs);
            float left = 1 - t * t * (3 - 2 * t);
            for (int b = 0; b < BONES; b++) pose.q[b] = slerp(Quat{}, gap.q[b], left) * pose.q[b];
            pose.loc += gap.loc * left;
        }
        last = pose;
    }
};
static struct Figure {
    Rig rig;
    Melt body, hands; // one for each layer
    const Clip* base = nullptr; const Clip* over = nullptr;
    float phase = 0, idle = 0, fists = 0, over_t = 0, act_was = 0;
    float squash = 1, squash_v = 0, left = 0, right = 0; // left, right: how far each glove has sprung out
    Spring1 lean, tip, twist, nod, flinch;
    V3 v;
} figures[PLAYERS];
static void squish(int i, float push) { figures[i].squash_v += push; }

struct Choice { const Clip* clip; float t; float melt; };
static Choice whole_body(const Player& p, const Figure& f) { // which animation, and where in it
    const Parkour& k = p.k;
    float sp = hypotf(p.v.x, p.v.z);
    auto c = [](const char* n, float t, float melt = 0.16f) { return Choice{&clip(n), t, melt}; };
    if (p.rewinding >= 0) return c("rewind", p.rewinding, 0.1f);
    if (p.stun > 0) return c("stun", f.idle, 0.12f);
    if (k.roll_t < 0.46f) return c("roll", k.roll_t, 0.06f);
    if (k.move == VAULT) return c("vault", k.t / k.secs * clip("vault").secs, 0.07f);
    if (k.move == MANTLE) return c("mantle", k.t / k.secs * clip("mantle").secs, 0.1f);
    if (k.move == ZIPPING) return c("zip", f.idle, 0.14f);
    if (k.climbing) return c("climb", f.idle * 1.15f, 0.1f);
    if (p.act == KICKING) return c("kick", p.act_t, 0.07f);
    if (p.act == SMASHING && sp < 14) return c("smash", p.act_t, 0.1f);
    if (p.slide > 0) return c("slide", f.idle, 0.12f);
    if (k.dash_t < 0.34f) return c("dash", k.dash_t, 0.06f);
    if (k.kick_t < 0.36f && !p.ground) return c("kickoff", k.kick_t, 0.07f);
    if (dot(k.wall, k.wall) > 0) return c("run", f.phase, 0.12f);
    if (!p.ground) return k.air < 0.5f && p.v.y > -3 ? c("jump", k.air, 0.08f) : c("fall", f.idle, 0.25f);
    if ((k.land_t < 0.3f && sp < 5) || k.hard_t < 0.3f) return c("land", std::min(k.land_t, k.hard_t), 0.08f);
    if (sp < 0.6f) return c("idle", f.idle, 0.22f);
    return c("run", f.phase, 0.16f);
}
static const Clip* fist_clip(const Player& p) {
    if (p.guard >= 0) return &clip("block");
    switch (p.act) { case JABBING: return &clip(p.combo % 2 ? "jabR" : "jabL"); case HOOKING: return &clip("hook"); case CHARGING: return &clip("charge"); case SMASHING: return &clip("smash"); }
    return nullptr;
}
static void animate(float dt) {
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        Figure& f = figures[i];
        const Parkour& k = p.k;
        V3 ahead{-sinf(p.yaw), 0, -cosf(p.yaw)}, side{cosf(p.yaw), 0, -sinf(p.yaw)};
        float sp = hypotf(p.v.x, p.v.z), fwd = dot(p.v, ahead), across = dot(p.v, side);
        f.idle += dt;
        float run = smooth(2.5f, 7, sp), back = fwd < -0.5f && fabsf(across) < -fwd * 1.5f ? -1.f : 1.f;
        f.phase += dt * sp / (lerpf(1.35f, 3.2f, run) + std::max(0.f, sp - RUN) * 0.2f) * back; // one whole cycle every so many metres, so feet never skate
        f.phase -= floorf(f.phase);
        // The whole body
        Choice c = whole_body(p, f);
        Rig pose = sample(*c.clip, c.t);
        if (c.clip == &clip("run")) { if (run < 1) pose = crossfade(sample(clip("walk"), f.phase), pose, run); if (sp < 2.5f) pose = crossfade(sample(clip("idle"), f.idle), pose, smooth(0.4f, 2.5f, sp)); }
        if (c.clip != f.base) {
            f.base = c.clip;
            f.body.start(pose, c.melt);
        }
        f.body.go(pose, dt);
        // Hips turn towards where you are going, shoulders stay on the target
        float go = p.ground && sp > 1 && c.clip == &clip("run") ? clampf(atan2f(across * back, fwd * back), -1.1f, 1.1f) : 0;
        f.twist.go(go, 180, 24, dt);
        pose.q[HIPS] = about(Y, -f.twist.x) * pose.q[HIPS]; pose.q[CHEST] = about(Y, f.twist.x * 0.9f) * pose.q[CHEST];
        // Fists over the top
        const Clip* fists = fist_clip(p);
        bool again = fists && (fists != f.over || p.act_t < f.act_was); // a new punch, even if it's the same kind
        f.act_was = p.act_t;
        if (fists) { f.over = fists; f.over_t = p.act == JABBING || p.act == HOOKING || p.act == SMASHING ? p.act_t / std::max(p.swing(), 0.01f) * fists->secs : f.idle; }
        f.fists = fists ? std::min(1.f, f.fists + dt / 0.05f) : std::max(0.f, f.fists - dt / 0.2f);
        if (f.over && f.fists > 0) {
            if (!fists) f.over_t += dt;
            Rig o = sample(*f.over, f.over_t);
            if (again && f.fists > 0.2f) f.hands.start(o, 0.09f);
            f.hands.go(o, dt);
            float w = f.fists * f.fists * (3 - 2 * f.fists), legs = w * (1 - smooth(0.5f, 3, sp)) * (p.ground ? 1 : 0);
            for (int b = 0; b < BONES; b++) pose.q[b] = slerp(pose.q[b], o.q[b], b == HIPS ? std::max(legs, w * 0.3f) : b < THIGH_L ? w : legs);
            pose.loc = mix(pose.loc, o.loc, legs);
        }
        f.rig = pose;
        // Weight: lean into speeding up, tip into corners, flinch when hit, look where you are aiming
        V3 push = (p.v - f.v) * (1 / std::max(dt, 0.001f)); f.v = p.v;
        f.lean.go(clampf(-dot(push, ahead) * 0.004f - fwd * 0.006f, -0.4f, 0.4f), 120, 17, dt);
        f.tip.go(clampf(-dot(push, side) * 0.005f, -0.35f, 0.35f) - 0.45f * dot(k.wall, side) + (p.slide > 0 ? -across * 0.02f : 0), 120, 15, dt);
        f.nod.go(p.stun > 0 ? 0 : p.pitch, 200, 26, dt);
        f.rig.q[HIPS] = about(Z, f.tip.x) * about(X, f.lean.x) * f.rig.q[HIPS];
        f.rig.q[CHEST] = about(X, f.nod.x * 0.35f) * f.rig.q[CHEST]; f.rig.q[SKULL] = about(X, f.nod.x * 0.45f) * f.rig.q[SKULL];
        for (int b : {ARM_L, ARM_R}) f.rig.q[b] = about(X, f.nod.x * 0.5f * f.fists) * f.rig.q[b];
        f.flinch.go(p.hurt_t < 0.09f ? 1.f : 0.f, 420, 30, dt);
        if (fabsf(f.flinch.x) > 0.01f) { static const Rig hurt = sample(clip("hit"), 0); for (int b : {CHEST, SKULL, ARM_L, ARM_R}) f.rig.q[b] = f.rig.q[b] * slerp(Quat{}, hurt.q[b], clampf(f.flinch.x * 1.6f, -0.3f, 1.2f)); }
        // Springs: squash and stretch, and gloves flying out
        float t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0, out = smooth(0.05f, 0.33f, t) * (1 - smooth(0.4f, 0.9f, t)), far_ = p.glove == 0 ? 1.f : 0.45f;
        f.left = p.act == JABBING && p.combo % 2 == 0 ? 0.5f * out * far_ : 0;
        f.right = p.act == SMASHING ? (p.glove == 0 ? 4.5f : 0.5f) * out : (p.act == JABBING && p.combo % 2 ? 0.5f * out : p.act == HOOKING ? 0.35f * out : 0) * far_;
        f.squash_v += ((1 - f.squash) * 260 - f.squash_v * 15) * dt;
        f.squash = clampf(f.squash + f.squash_v * dt, 0.6f, 1.35f);
    }
}
// Draws a toy in a pose. f(batch, matrix, look) does the drawing.
template <class F> static void draw_figure(int style, const M4& at, const Figure& fig, int glove, float key, const Look& l, const Look& key_look, bool legs_only, F f) {
    M4 bone[BONES];
    float sq = fig.squash, fat = 1 / sqrtf(sq);
    M4 root = at * scale({fat, sq, fat});
    for (int b = 0; b < BONES; b++) {
        int up = BONE_PARENT[b];
        bone[b] = up < 0 ? root * matrix(fig.rig.q[b], BONE_AT[b] + fig.rig.loc) : bone[up] * matrix(fig.rig.q[b], BONE_AT[b] - BONE_AT[up]);
        if (legs_only && b < THIGH_L) continue;
        if (b == KEY) f(toys_.key, bone[b] * rotZ(key), key_look);
        else f(toys_.part[style][b], bone[b], l);
    }
    if (legs_only || glove < 0) return;
    for (bool right : {false, true}) {
        const M4& fore = bone[right ? FORE_R : FORE_L];
        float reach = right ? fig.right : fig.left;
        if (reach > 0.03f) f(models.coil, fore * move({0, -0.25f, 0}) * scale({1, reach, 1}), l);
        f(toys_.glove[glove], fore * move({0, -0.25f - reach, 0}), l);
    }
}
template <class F> static void fighter(int i, V3 at, float yaw, const Look& l, F f, bool legs_only = false) {
    const Player& p = g.w.pl[i];
    Look k = l;
    if (p.streak >= 3) { k.glow = {1, 0.45f, 0.1f}; k.power = p.streak >= 8 ? 1.2f : p.streak >= 5 ? 0.7f : 0.35f; }
    draw_figure(p.style, move(at) * rotY(yaw), figures[i], p.glove, g.key[i], l, k, legs_only, f);
}

// --- your hands -------------------------------------------------------------------
static struct Hands { float sway_x = 0, sway_y = 0, sprint = 0, wall = 0, vault = 0, mantle = 0, zip = 0, climb = 0, slide = 0, air = 0, guard = 0, stun = 0, charge = 0, dash = 0; } hand_state;
static void animate_hands(float dt) {
    const Player& p = g.w.pl[ME];
    const Parkour& k = p.k;
    Hands& h = hand_state;
    V3 right{cosf(p.yaw), 0, -sinf(p.yaw)};
    auto to = [&](float& x, float goal, float rate = 12) { x = lerpf(x, goal, ease(rate, dt)); };
    float sp = hypotf(p.v.x, p.v.z);
    to(h.sway_x, clampf(g.turn_x * 0.035f, -0.09f, 0.09f), 10); to(h.sway_y, clampf(g.turn_y * 0.03f, -0.07f, 0.07f), 10);
    to(h.sprint, p.ground && p.slide <= 0 && sp > RUN * 0.8f && p.act == IDLE && p.guard < 0 && p.since > 0.5f ? 1.f : 0.f, 8);
    to(h.wall, dot(k.wall, right), 14); to(h.vault, k.move == VAULT ? 1.f : 0.f, 26); to(h.mantle, k.move == MANTLE ? 1.f : 0.f, 22);
    to(h.zip, k.move == ZIPPING ? 1.f : 0.f); to(h.climb, k.climbing ? 1.f : 0.f, 16); to(h.slide, p.slide > 0 ? 1.f : 0.f);
    to(h.air, p.ground ? 0.f : clampf(-p.v.y * 0.1f, -1, 1), 9);
    to(h.dash, k.dash_t < 0.2f ? 1.f : 0.f, 22);
    to(h.guard, p.guard >= 0 ? 1.f : 0.f, 26); to(h.stun, p.stun > 0 ? 1.f : 0.f, 14); to(h.charge, p.act == CHARGING ? p.charge : 0.f, p.act == SMASHING ? 40.f : 14.f);
}
// Positions are in front of the camera: x right, y up, z towards you. e is where the elbow trails off to.
template <class F> static void hands(F f) {
    const Player& p = g.w.pl[ME];
    const Hands& h = hand_state;
    const float K = 0.7f;
    Look l{tint(ME)}; l.hands = 1;
    float run = p.ground && p.slide <= 0 ? std::min(1.2f, hypotf(p.v.x, p.v.z) / RUN) : 0, ph = figures[ME].phase * TAU;
    struct Arm { V3 at, e; float reach = 0; } L{{-0.46f, -0.47f, -0.8f}, {-0.35f, -0.75f, 0.7f}}, R{{0.46f, -0.47f, -0.8f}, {0.35f, -0.75f, 0.7f}};
    V3 off = V3{sinf(ph) * 0.025f, -fabsf(cosf(ph)) * 0.035f, 0} * run + V3{h.sway_x * 0.7f, -h.sway_y * 0.7f + h.air * 0.05f + g.dip * 0.3f, 0};
    L.at += V3{0, -0.05f + sinf(ph) * 0.07f, sinf(ph) * 0.2f} * h.sprint; R.at += V3{0, -0.05f - sinf(ph) * 0.07f, -sinf(ph) * 0.2f} * h.sprint;
    auto put_ = [&](Arm& a, float w, V3 at, V3 e) { w = clampf(w, 0, 1); a.at = mix(a.at, at, w); a.e = mix(a.e, e, w); };
    // Parkour
    float c = sinf(g.time * 15) * 0.14f;
    put_(L, h.slide * 0.8f, {-0.6f, -0.45f, -0.7f}, {-0.3f, 0.1f, 0.9f});
    put_(L, h.wall, {-0.66f, 0.02f, -0.66f}, {0.4f, -0.8f, 0.45f}); put_(R, -h.wall, {0.66f, 0.02f, -0.66f}, {-0.4f, -0.8f, 0.45f});
    put_(L, h.climb, {-0.3f, 0.05f + c, -0.75f}, {-0.3f, -0.85f, 0.5f}); put_(R, h.climb, {0.3f, 0.05f - c, -0.75f}, {0.3f, -0.85f, 0.5f});
    put_(L, h.vault, {-0.34f, -0.5f, -0.8f}, {-0.35f, 0.5f, 0.8f});
    put_(L, h.mantle, {-0.3f, -0.1f - p.k.t * 0.8f, -0.75f}, {-0.3f, -0.7f, 0.5f}); put_(R, h.mantle, {0.3f, -0.1f - p.k.t * 0.8f, -0.75f}, {0.3f, -0.7f, 0.5f});
    put_(L, h.zip, {-0.12f, 0.5f, -0.7f}, {-0.45f, -0.5f, 1.2f});
    put_(L, h.dash, {-0.8f, -0.55f, -0.75f}, {-0.3f, -0.2f, 1}); put_(R, h.dash, {0.8f, -0.55f, -0.75f}, {0.3f, -0.2f, 1});
    // Fighting
    put_(L, h.guard, {-0.25f, -0.4f, -0.72f}, {-0.12f, -1, 0.25f}); put_(R, h.guard, {0.25f, -0.4f, -0.72f}, {0.12f, -1, 0.25f});
    put_(L, h.stun, {-0.5f, -0.62f + c * 0.4f, -0.7f}, {-0.3f, -0.4f, 0.8f}); put_(R, h.stun, {0.5f, -0.62f - c * 0.4f, -0.7f}, {0.3f, -0.4f, 0.8f});
    put_(R, h.charge, {0.5f, -0.3f, -0.5f}, {0.3f, -0.35f, 0.9f});
    if (p.act == CHARGING) R.at += V3{sinf(g.time * 60), cosf(g.time * 53), 0} * (0.012f * p.charge);
    float t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0, out = smooth(0, 0.28f, t) * (1 - smooth(0.42f, 1, t)), far_ = p.glove == 0 ? 1.f : 0.4f;
    if (p.act == JABBING) {
        Arm& a = p.combo % 2 ? R : L;
        float s = p.combo % 2 ? 1.f : -1.f;
        put_(a, out, {s * 0.05f, -0.13f, -1.15f}, {s * 0.25f, -0.4f, 1}); a.reach = 0.5f * out * far_;
    } else if (p.act == HOOKING) {
        float s = smooth(0.05f, 0.5f, t), w = smooth(0, 0.1f, t) * (1 - smooth(0.6f, 1, t));
        put_(R, w, {lerpf(0.85f, -0.35f, s), -0.12f + 0.05f * sinf(s * PI), -0.75f - 0.4f * sinf(s * PI)}, {0.75f, -0.35f, 0.65f}); R.reach = 0.3f * w * far_;
    } else if (p.act == SMASHING) {
        float w = smooth(0, 0.16f, t) * (1 - smooth(0.5f, 1, t));
        put_(R, w, {0.03f, -0.12f, -1.25f}, {0.2f, -0.35f, 1}); R.reach = 1.3f * w * far_;
        put_(L, w, {-0.55f, -0.5f, -0.6f}, {-0.3f, -0.5f, 0.8f});
    } else if (p.act == KICKING) off += V3{0, -0.12f * out, 0.1f * out};
    if (p.rewinding >= 0) { L.at += V3{-0.15f, 0.1f, 0}; R.at += V3{0.15f, 0.1f, 0}; }
    // Hands never jump: they chase where they should be, faster in a fight
    static Arm was[2];
    float rate = p.act == JABBING || p.act == HOOKING || p.act == SMASHING ? 60.f : 20.f, e_ = ease(rate, g.frame_dt);
    for (int k = 0; k < 2; k++) { Arm& a = k ? R : L; was[k].at = mix(was[k].at, a.at, e_); was[k].e = mix(was[k].e, a.e, e_); was[k].reach = lerpf(was[k].reach, a.reach, ease(50, g.frame_dt)); a = was[k]; }
    M4 cam = g.cam_b; cam.m[12] = g.cam.x; cam.m[13] = g.cam.y; cam.m[14] = g.cam.z;
    M4 space = cam * rotZ(h.sway_x * 0.6f) * scale({K, K, K});
    for (Arm* a : {&L, &R}) {
        V3 e = norm(a->e), x = norm(cross(e, {0, 0, 1})), at = a->at + off;
        M4 m = space * frame(x, e, cross(x, e), at + e * 0.53f);
        bool right_ = a == &R;
        f(toys_.part[p.style][right_ ? ARM_R : ARM_L], m * move({0, 1.1f, 0}) * scale({1, 5.1f, 1}), l); // long enough to leave the screen
        f(toys_.part[p.style][right_ ? FORE_R : FORE_L], m * move({0, -0.28f, 0}), l);
        if (a->reach > 0.03f) f(models.coil, m * move({0, -0.53f, 0}) * scale({1, a->reach, 1}), l);
        f(toys_.glove[p.glove], m * move({0, -0.53f - a->reach, 0}), l);
    }
}

// --- your fighter on show in the menus --------------------------------------------------
static struct Stage { V3 at; Figure fig; Melt melt; const Clip* clip = nullptr; float t = 0, turn = 0, side = 0, dist = 4.6f; } stage;
static void animate_stage(float dt) {
    Stage& s = stage;
    if (g.state != MENU && g.state != OVER) { s.dist = 5.6f; return; }
    s.at = arena.drop ? V3{-5, 5, 0.6f} : V3{0.6f, 0.9f, 12.4f}; // where the light is good
    g.show_off += dt; s.t += dt;
    const bool style = g.page == "Style", gloves = g.page == "Loadout", play = g.page == "Play" || g.page.empty();
    static const char* SHOW[4] = {"jabR", "hook", "smash", "jabL"};
    const Clip* want = g.state == OVER ? &clip("dance") : gloves && g.show_off < 0.55f ? &clip(SHOW[save.glove]) : style && g.show_off < 1 ? &clip("dance") : &clip("idle");
    if (want != s.clip) { s.clip = want; s.t = 0; Rig first = sample(*want, 0); s.melt.start(first, 0.25f); }
    Rig pose = sample(*s.clip, s.t);
    s.melt.go(pose, dt);
    s.fig.rig = pose;
    float turn_ = g.state == OVER ? 0 : style ? 0.35f + 0.5f * sinf(g.time * 0.45f) : gloves ? 0.3f : 0.2f;
    s.turn = lerpf(s.turn, turn_, ease(4, dt));
    s.side = lerpf(s.side, g.state == OVER || play || style || gloves ? 0.f : -1.15f, ease(5, dt));
    s.dist = lerpf(s.dist, g.state == OVER ? 4.4f : style || gloves ? 3.7f : 4.4f, ease(4.5f, dt));
}

// --- the camera ---------------------------------------------------------------------
static void set_camera(float dt) {
    World& w = g.w;
    const Player& me = w.pl[ME];
    V3 c; float yaw, pitch, roll = 0;
    float wide = 2 * atanf(tanf(save.fov * PI / 360) * 9 / 16), want = wide;
    if (playing()) {
        const Parkour& k = me.k;
        V3 p = where(ME);
        yaw = g.yaw; pitch = g.pitch;
        if (me.alive) {
            V3 right{cosf(yaw), 0, -sinf(yaw)};
            float sp = hypotf(me.v.x, me.v.z), run = me.ground && me.slide <= 0 ? std::min(1.2f, sp / RUN) : 0, ph = figures[ME].phase * TAU, lean = save.tilt;
            // Lean: a springy tilt that overshoots a little
            float goal = -0.035f * dot(me.v, right) / RUN - 0.23f * dot(k.wall, right) + (me.slide > 0 ? 0.075f : 0) + (k.move == VAULT ? 0.16f : 0) + clampf(-g.turn_x * 0.012f, -0.06f, 0.06f);
            g.lean_v += ((goal * lean - g.lean) * 150 - g.lean_v * 17) * dt;
            g.lean += g.lean_v * dt;
            g.dip_v += (-g.dip * 190 - g.dip_v * 17) * dt;
            g.dip = clampf(g.dip + g.dip_v * dt, -0.5f, 0.3f);
            roll = g.lean + sinf(ph) * 0.008f * run * lean;
            g.eye = lerpf(g.eye, me.low ? 0.95f : 1.62f, ease(15, dt));
            c = p + V3{0, g.eye + g.step_off + g.dip - fabsf(sinf(ph)) * 0.06f * run, 0} + right * (cosf(ph) * 0.025f * run);
            pitch += g.dip * 0.25f * lean;
            if (k.roll_t < 0.45f) { float f = k.roll_t / 0.45f; pitch -= sinf(f * PI) * 0.75f * lean; c.y -= sinf(f * PI) * 0.35f; roll += sinf(f * TAU) * 0.18f * lean; }
            if (k.move == VAULT) pitch -= sinf(clampf(k.t / k.secs, 0, 1) * PI) * 0.07f * lean;
            if (k.move == MANTLE) pitch += sinf(clampf(k.t / k.secs, 0, 1) * PI) * 0.08f * lean;
            want += clampf(sp - RUN, -2, 8) * 0.018f;
            want += g.rush * 0.11f - g.hit_kick * 0.06f;
            if (me.act == CHARGING) want -= 0.08f * me.charge;
            if (me.rewinding >= 0) want += 0.25f;
        } else {
            M4 m = euler(pitch, yaw, 0);
            float back = clampf(me.dead_t * 6, 0, 4);
            V3 from = p + V3{0, 1.4f, 0}, dir = norm(V3{col(m, 2).x, 0.8f, col(m, 2).z});
            c = from + dir * std::max(0.f, std::min(back, wall_ray(from, dir, 4.2f) - 0.2f));
            pitch = lerpf(pitch, -0.35f, clampf(me.dead_t * 2, 0, 1));
            g.lean = g.lean_v = g.dip = g.dip_v = 0;
        }
    } else { // the menu: your fighter on show, with a camera that glides between pages
        const float way = arena.drop ? -1.f : 1.f; // on the rooftops the sun is behind you, so look the other way
        c = stage.at + V3{stage.side * way, 1.5f + 0.03f * sinf(g.time * 0.5f), stage.dist * way};
        yaw = (arena.drop ? PI : 0) + 0.012f * sinf(g.time * 0.31f); pitch = -0.125f; want = 0.62f;
    }
    g.fov = playing() ? lerpf(g.fov, want, ease(9, dt)) : want;
    g.tany = tanf(g.fov / 2); g.tanx = g.tany * W / H;
    float q = g.shake * g.shake * 0.12f * save.shake;
    M4 m = euler(pitch + q * noise({g.time * 24, 0, 0}), yaw + q * noise({0, g.time * 24, 9}), roll);
    g.cam = c; g.cam_b = m;
    V3 r = col(m, 0), u = col(m, 1), z = col(m, 2);
    M4 view{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
    const float n = 0.05f, f = 300;
    M4 proj{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}};
    view_proj = proj * view;
    const V3 sun = arena.sky.sun;
    V3 lx = norm(cross(V3{0, 1, 0}, sun)), ly = cross(sun, lx);
    float s = 1 / SHADOW_HALF, k = 1 / 60.f;
    light_proj = M4{{lx.x * s, ly.x * s, -sun.x * k, 0, lx.y * s, ly.y * s, -sun.y * k, 0, lx.z * s, ly.z * s, -sun.z * k, 0, 0, 0, 0, 1}};
}
