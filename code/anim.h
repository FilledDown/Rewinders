// animation stuff: fighters, your first person hands, camera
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
constexpr int SWOOSH = 9; // how many frames of fist trail
struct Swoosh { V3 p[SWOOSH]; int n = 0; float heat = 0; void add(V3 at) { for (int k = std::min(n, SWOOSH - 1); k > 0; k--) p[k] = p[k - 1]; p[0] = at; n = std::min(n + 1, SWOOSH); } };
static struct Figure {
    Rig rig;
    Melt body, hands; // one for each layer
    const Clip* base = nullptr; const Clip* over = nullptr;
    float phase = 0, idle = 0, fists = 0, over_t = 0, act_was = 0;
    float squash = 1, squash_v = 0, left = 0, right = 0; // left, right: how far each weapon has shot out
    Spring1 lean, tip, twist, nod, flinch, tail[3], sway;
    Spring1 coil, lunge, dip, kx, kz, whip, look; // the body behind each blow, getting hit, and the head leading turns
    float stop = 0, yaw_was = 0; // stop: hit-stop, the pose held for a few frames when a blow lands
    bool held = false; // just came out of a hit-stop, so blend out of the frozen pose instead of jumping
    Rig shown; bool seen = false; // last frame's pose, for the speed limit
    V3 v, fist[2]; // fist: where they last were in the world
    Swoosh trail[2];
} figures[PLAYERS];
static void squish(int i, float push) { figures[i].squash_v += push; }

static bool striking(const Body& p) { return p.act == JABBING || p.act == HOOKING || p.act == SMASHING || p.act >= KICKING; }
static const Clip& weapon_clip(const char* n, int glove) { return clip(n + std::to_string(glove)); }
struct Choice { const Clip* clip; float t; float melt; };
static Choice whole_body(const Body& p, float idle, float phase) { // which animation, and where in it
    const Parkour& k = p.k;
    float sp = hypotf(p.v.x, p.v.z);
    auto c = [](const char* n, float t, float melt = 0.16f) { return Choice{&clip(n), t, melt}; };
    auto at = [](const Clip& q, float t, float melt) { return Choice{&q, t, melt}; };
    if (p.rewinding >= 0) return c("rewind", p.rewinding, 0.1f);
    if (p.stun > 0) return c("stun", idle, 0.12f);
    switch (p.act) {
    case RUSHING: return c("rush", p.act_t, 0.08f); // these start from whatever you were doing, so they blend in a touch longer
    case DIVING: return c("dive", p.act_t, 0.08f);
    case RISING: return c("riser", p.act_t, 0.09f);
    case REBOUNDING: return c("ricochet", p.act_t, 0.08f);
    case PHASING: return c("phase", p.act_t, 0.07f);
    case KICKING: return c("kick", p.act_t, 0.06f);
    case HOOKING: if (p.glove == 1) return at(clip("hook1"), p.act_t / std::max(p.swing(), 0.01f) * clip("hook1").secs, 0.06f); break;
    case SMASHING: if (sp < 14) return at(weapon_clip("smash", p.glove), p.act_t, 0.08f); break;
    }
    if (k.roll_t < 0.46f) return c("roll", k.roll_t, 0.09f);
    if (k.move == VAULT) return c("vault", k.t / k.secs * clip("vault").secs, 0.07f);
    if (k.move == MANTLE) return c("mantle", k.t / k.secs * clip("mantle").secs, 0.1f);
    if (k.move == ZIPPING) return c("zip", idle, 0.14f);
    if (k.climbing) return c("climb", idle * 1.15f, 0.1f);
    if (p.slide > 0) return c("slide", idle, 0.12f);
    if (k.dash_t < 0.34f) return c("dash", k.dash_t, 0.06f);
    if (k.kick_t < 0.36f && !p.ground) return c("kickoff", k.kick_t, 0.07f);
    if (dot(k.wall, k.wall) > 0) return c("run", phase, 0.12f);
    if (!p.ground) return k.air < 0.5f && p.v.y > -3 ? c("jump", k.air, 0.08f) : c("fall", idle, 0.25f);
    if ((k.land_t < 0.3f && sp < 5) || k.hard_t < 0.3f) return c("land", std::min(k.land_t, k.hard_t), 0.08f);
    if (sp < 0.6f) return c("idle", idle, 0.22f);
    return c("run", phase, 0.16f);
}
static const Clip* fist_clip(const Body& p) {
    if (p.guard >= 0) return &clip("block");
    switch (p.act) {
    case JABBING: return &weapon_clip(p.combo % 2 ? "jabR" : "jabL", p.glove);
    case HOOKING: return p.glove == 1 ? nullptr : &weapon_clip("hook", p.glove);
    case CHARGING: return &weapon_clip("charge", p.glove);
    case SMASHING: return &weapon_clip("smash", p.glove);
    }
    return nullptr;
}
static void animate(float dt) {
    const V3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        Figure& f = figures[i];
        const Parkour& k = p.k;
        if (f.stop > 0) { f.stop -= dt; f.held = true; f.v = p.v; f.yaw_was = p.yaw; for (int n = 0; n < 2; n++) f.trail[n].add(f.fist[n]); continue; } // hit-stop: hold the pose
        const bool was_held = f.held;
        V3 ahead{-sinf(p.yaw), 0, -cosf(p.yaw)}, side{cosf(p.yaw), 0, -sinf(p.yaw)};
        float sp = hypotf(p.v.x, p.v.z), fwd = dot(p.v, ahead), across = dot(p.v, side);
        f.idle += dt;
        float run = smooth(2.5f, 7, sp), back = fwd < -0.5f && fabsf(across) < -fwd * 1.5f ? -1.f : 1.f;
        f.phase += dt * sp / (lerpf(1.6f, 3.7f, run) + std::max(0.f, sp - RUN) * 0.22f) * back; // one whole cycle every so many metres, so feet never skate
        f.phase -= floorf(f.phase);
        // The whole body
        Choice c = whole_body(p, f.idle, f.phase);
        Rig pose = sample(*c.clip, c.t);
        if (c.clip == &clip("run")) { if (run < 1) pose = crossfade(sample(clip("walk"), f.phase), pose, run); if (sp < 2.5f) pose = crossfade(sample(clip("idle"), f.idle), pose, smooth(0.4f, 2.5f, sp)); }
        if (c.clip != f.base || f.held) {
            f.base = c.clip;
            f.body.start(pose, f.held ? 0.08f : c.melt);
            f.held = false;
        }
        f.body.go(pose, dt);
        // Hips turn towards where you are going, shoulders stay on the target
        float go = p.ground && sp > 1 && c.clip == &clip("run") ? clampf(atan2f(across * back, fwd * back), -1.1f, 1.1f) : 0;
        f.twist.go(go, 180, 24, dt);
        pose.q[HIPS] = about(Y, -f.twist.x) * pose.q[HIPS]; pose.q[BELLY] = about(Y, f.twist.x * 0.45f) * pose.q[BELLY]; pose.q[CHEST] = about(Y, f.twist.x * 0.5f) * pose.q[CHEST];
        // Fists over the top
        const Clip* fists = fist_clip(p);
        bool again = fists && (fists != f.over || p.act_t < f.act_was); // a new punch, even if it's the same kind
        f.act_was = p.act_t;
        if (fists) { f.over = fists; f.over_t = p.act == JABBING || p.act == HOOKING || p.act == SMASHING ? p.act_t / std::max(p.swing(), 0.01f) * fists->secs : f.idle; }
        const bool fresh = (again && f.fists < 0.999f) || (was_held && fists); // a blow starting while the arms are elsewhere: start it from where they are on screen
        f.fists = fresh ? 1.f : fists ? std::min(1.f, f.fists + dt / 0.04f) : std::max(0.f, f.fists - dt / 0.2f);
        if (f.over && f.fists > 0) {
            if (!fists) f.over_t += dt;
            Rig o = sample(*f.over, f.over_t);
            if (fresh) { f.hands.last = f.rig; f.hands.start(o, 0.04f); }
            else if (again) f.hands.start(o, 0.07f);
            f.hands.go(o, dt);
            const bool spinning = k.roll_t < 0.46f || p.act >= RUSHING; // the body is flipping or flying: the fists may move the arms, never the hips or legs
            float w = f.fists * f.fists * (3 - 2 * f.fists), legs = spinning ? 0.f : w * (1 - smooth(0.5f, 3, sp)) * (p.ground ? 1 : 0);
            for (int b = 0; b < BONES; b++) pose.q[b] = slerp(pose.q[b], o.q[b], b == HIPS ? (spinning ? 0.f : std::max(legs, w * 0.4f)) : is_leg(b) || (spinning && (b == BELLY || b == CHEST)) ? legs : w);
            pose.loc = mix(pose.loc, o.loc, legs);
        }
        f.rig = pose;
        // Weight: lean into speeding up, tip into corners, flinch when hit, look where you are aiming
        V3 push = (p.v - f.v) * (1 / std::max(dt, 0.001f)); f.v = p.v;
        f.lean.go(clampf(-dot(push, ahead) * 0.004f - fwd * 0.006f, -0.4f, 0.4f), 120, 17, dt);
        f.tip.go(clampf(-dot(push, side) * 0.005f, -0.35f, 0.35f) - 0.45f * dot(k.wall, side) + (p.slide > 0 ? -across * 0.02f : 0), 120, 15, dt);
        f.nod.go(p.stun > 0 || p.act == DIVING ? 0 : p.pitch, 200, 26, dt);
        f.rig.q[HIPS] = about(Z, f.tip.x) * about(X, f.lean.x) * f.rig.q[HIPS];
        for (int b : {BELLY, CHEST, NECK, SKULL}) f.rig.q[b] = about(X, f.nod.x * 0.2f) * f.rig.q[b];
        for (int b : {ARM_L, ARM_R}) f.rig.q[b] = about(X, f.nod.x * 0.4f * f.fists) * f.rig.q[b];
        f.flinch.go(p.hurt_t < 0.09f ? 1.f : 0.f, 420, 30, dt);
        if (fabsf(f.flinch.x) > 0.01f) { static const Rig hurt = sample(clip("hit"), 0); for (int b : {BELLY, CHEST, NECK, SKULL, ARM_L, ARM_R}) f.rig.q[b] = f.rig.q[b] * slerp(Quat{}, hurt.q[b], clampf(f.flinch.x * 1.6f, -0.3f, 1.2f)); }
        // The body behind the blow: wind the hips back, drive through, let it carry past, settle. Springs give the overshoot.
        const bool hand_blow = p.act == JABBING || p.act == HOOKING || p.act == SMASHING || p.act == KICKING;
        const float u = hand_blow && p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 1, hit_at = hand_blow ? p.impact() / p.swing() : 0.3f;
        const float side_ = p.act == KICKING ? -1.f : p.act == HOOKING || p.act == SMASHING || p.combo % 2 ? 1.f : -1.f;
        const float amp = p.act == SMASHING ? 0.45f : p.act == HOOKING ? 0.32f : p.act == KICKING ? 0.22f : 0.16f;
        float coil = 0, lunge = 0, dip = 0;
        if (hand_blow && u < 1) {
            if (u < hit_at * 0.65f) { coil = -0.55f * amp; dip = 0.05f; } // anticipation
            else if (u < hit_at + 0.12f) { coil = 1.0f * amp; lunge = amp * 0.3f; dip = -0.02f; } // the drive
            else coil = 0.25f * amp; // follow-through
        }
        if (p.act == CHARGING) { coil = -0.5f * std::min(1.f, p.charge + 0.3f); dip = 0.08f; } // loading up, coiled
        f.coil.go(coil * side_, 320, 30, dt); f.lunge.go(lunge, 360, 34, dt); f.dip.go(dip, 260, 30, dt); // stiff and well damped: it lands and stops, no wobble
        f.rig.q[HIPS] = about(Y, f.coil.x * 0.45f) * f.rig.q[HIPS];
        f.rig.q[CHEST] = about(Y, f.coil.x * 0.7f) * about(X, -f.lunge.x * 0.5f) * f.rig.q[CHEST];
        f.rig.q[NECK] = about(Y, -f.coil.x * 0.55f) * f.rig.q[NECK]; // eyes stay on the target while the body turns under them
        f.rig.loc += V3{0, -f.dip.x - std::max(0.f, 1 - f.squash) * 0.55f, -f.lunge.x * 0.5f}; // landing sinks the hips instead of squashing the body
        // Getting hit: bent away from the blow, a stagger, and the head whipping a moment later
        f.kx.go(0, 180, 22, dt); f.kz.go(0, 180, 22, dt); f.whip.go(f.kz.x, 140, 20, dt);
        f.rig.q[BELLY] = about(Z, -f.kx.x * 0.35f) * about(X, f.kz.x * 0.3f) * f.rig.q[BELLY];
        f.rig.q[CHEST] = about(Z, -f.kx.x * 0.45f) * about(X, f.kz.x * 0.45f) * f.rig.q[CHEST];
        f.rig.q[SKULL] = about(X, (f.whip.x - f.kz.x) * 0.8f + f.kz.x * 0.3f) * f.rig.q[SKULL];
        f.rig.loc += V3{f.kx.x, 0, f.kz.x} * 0.22f;
        // The head turns into a turn before the body does; hips roll as they run; the chest breathes
        float turn = wrap(p.yaw - f.yaw_was) / std::max(dt, 0.001f); f.yaw_was = p.yaw;
        f.look.go(clampf(turn * 0.07f, -0.5f, 0.5f), 140, 18, dt);
        f.rig.q[NECK] = about(Y, f.look.x * 0.5f) * f.rig.q[NECK]; f.rig.q[SKULL] = about(Y, f.look.x * 0.5f) * f.rig.q[SKULL];
        f.rig.q[HIPS] = about(Z, f.look.x * -0.12f * smooth(1, 6, sp)) * f.rig.q[HIPS];
        float ph = f.phase * TAU;
        f.rig.q[HIPS] = about(Z, sinf(ph) * 0.07f * run * (p.ground ? 1.f : 0.f)) * about(Y, cosf(ph) * 0.06f * run) * f.rig.q[HIPS];
        f.rig.q[CHEST] = about(Z, -sinf(ph) * 0.05f * run) * about(X, sinf(f.idle * 1.7f) * 0.025f * (1 - run)) * f.rig.q[CHEST];
        // Cloth trails behind, each length a little later than the one before
        float want = clampf(0.10f + std::max(0.f, fwd) * 0.075f + std::max(0.f, -p.v.y) * 0.07f - f.lean.x, 0.05f, 1.5f) + sinf(f.idle * (4 + sp)) * std::min(0.16f, sp * 0.014f);
        for (int n = 0; n < 3; n++) { f.tail[n].go(n ? f.tail[n - 1].x : want, 130 - n * 30.f, 13, dt); f.rig.q[TAIL_A + n] = about(X, -f.tail[n].x * (n ? 0.3f : 0.5f)); }
        f.sway.go(clampf(across * 0.05f, -0.5f, 0.5f), 70, 9, dt);
        for (int n = 0; n < 3; n++) f.rig.q[TAIL_A + n] = about(Z, -f.sway.x * 0.4f) * f.rig.q[TAIL_A + n];
        // The piston that fires out of a fist
        float t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0, out = smooth(0.1f, 0.33f, t) * (1 - smooth(0.42f, 0.8f, t));
        if (p.glove) out = 0;
        f.left = (p.act == JABBING && p.combo % 2 == 0 ? 0.22f : p.act == HOOKING ? 0.16f : 0) * out;
        f.right = (p.act == SMASHING ? 4.5f : p.act == JABBING && p.combo % 2 ? 0.22f : p.act == RUSHING ? 0.4f : 0) * out;
        f.squash_v += ((1 - f.squash) * 260 - f.squash_v * 15) * dt;
        f.squash = clampf(f.squash + f.squash_v * dt, 0.6f, 1.35f);
        for (int n = 0; n < 2; n++) { f.trail[n].add(f.fist[n]); f.trail[n].heat = lerpf(f.trail[n].heat, striking(p) && t > 0.1f && t < 0.6f && (n || p.act != KICKING) ? 1.f : 0.f, ease(26, dt)); }
        // A speed limit on every joint: no bone turns more than 80 degrees in a frame, whatever the clips and layers ask for
        if (f.seen && p.age > 0.1f) for (int b = 0; b < BONES; b++) {
            const float d = fabsf(f.shown.q[b].x * f.rig.q[b].x + f.shown.q[b].y * f.rig.q[b].y + f.shown.q[b].z * f.rig.q[b].z + f.shown.q[b].w * f.rig.q[b].w), ang = 2 * acosf(std::min(1.f, d));
            const float most = 80 * PI / 180 * std::min(1.f, dt * 60);
            if (ang > most) f.rig.q[b] = slerp(f.shown.q[b], f.rig.q[b], most / ang);
        }
        f.shown = f.rig; f.seen = true;
    }
}

// Works out where every bone is, ready for the skin to follow.
static void pose_bones(const Rig& rig, float left, float right, M4* at) {
    for (int b = 0; b < BONES; b++) {
        int up = BONE_PARENT[b];
        V3 off = up < 0 ? BONE_AT[b] + rig.loc : BONE_AT[b] - BONE_AT[up];
        if (b == BLOCK_L) off.y -= left;
        if (b == BLOCK_R) off.y -= right;
        at[b] = up < 0 ? matrix(rig.q[b], off) : at[up] * matrix(rig.q[b], off);
    }
}
static void to_skin(M4* at) { for (int b = 0; b < BONES; b++) at[b] = at[b] * move(-BONE_AT[b]); }
// Draws a fighter in a pose. f(batch, matrix, look) does the drawing.
template <class F> static void draw_figure(int style, const M4& at, Figure& fig, int glove, const Look& l, bool legs_only, F f, int skin_k = 0) {
    static M4 bone[BONES];
    float sq = 1 + (fig.squash - 1) * 0.08f, fat = 1 / sqrtf(sq); // only a hint: the hips do the real sinking
    M4 root = at * scale({fat, sq, fat});
    pose_bones(fig.rig, fig.left, fig.right, bone);
    for (int n = 0; n < 2; n++) fig.fist[n] = apply(root * bone[n ? BLOCK_R : BLOCK_L], {0, 0, 0});
    to_skin(bone);
    skin = bone;
    if (legs_only) f(art.legs[style], root, l);
    else { f(art.body[style], root, l); if (glove >= 0) f(art.gear[glove], root, gear_look(skin_k, l, float(style))); }
    skin = nullptr;
}
template <class F> static void fighter(int i, V3 at, float yaw, const Look& l, F f, bool legs_only = false) {
    const Player& p = g.w.pl[i];
    Look k = l;
    if (p.streak >= 3) { k.glow = {1, 0.3f, 0.08f}; k.power = p.streak >= 8 ? 1.6f : p.streak >= 5 ? 1.0f : 0.6f; }
    draw_figure(p.style, move(at) * rotY(yaw), figures[i], p.glove, k, legs_only, f, k.ghost > 0 ? 0 : p.skin);
}

// --- your hands -------------------------------------------------------------------
// Your fists follow curves drawn in art/fight.py. The elbows work themselves out.
static struct Hands {
    Fists now_, gap; float t = 1, secs = 0.1f; const Clip* clip_ = nullptr; bool flip = false; float act_was = 9, idle = 0;
    float sway_x = 0, sway_y = 0, air = 0, grip = 1, left = 0, right = 0, stop = 0; bool held = false;
    Spring1 sx, sy, drive, push, kick, drop; // springs, so the arms overshoot and settle instead of sliding into place
    V3 fist[2]; Swoosh trail[2];
} hand_state;
static Fists mirrored(const Fists& a) { Fists r; for (int i = 0; i < 6; i++) { r.v[i] = a.v[i + 6]; r.v[i + 6] = a.v[i]; } r.v[0] = -r.v[0]; r.v[6] = -r.v[6]; r.v[12] = a.v[12]; r.v[13] = -a.v[13]; r.v[14] = -a.v[14]; return r; }
static void animate_hands(float dt) {
    const Player& p = g.w.pl[ME];
    const Parkour& k = p.k;
    Hands& h = hand_state;
    V3 right{cosf(p.yaw), 0, -sinf(p.yaw)};
    auto to = [&](float& x, float goal, float rate = 12) { x = lerpf(x, goal, ease(rate, dt)); };
    if (h.stop > 0) { h.stop -= dt; h.held = true; return; } // hit-stop
    float sp = hypotf(p.v.x, p.v.z), wall = dot(k.wall, right), t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0;
    h.sx.go(clampf(g.turn_x * 0.02f, -0.06f, 0.06f), 150, 13, dt); h.sy.go(clampf(g.turn_y * 0.018f, -0.05f, 0.05f), 150, 13, dt); h.sway_x = h.sx.x; h.sway_y = h.sy.x;
    to(h.air, p.ground ? 0.f : clampf(-p.v.y * 0.1f, -1, 1), 9);
    // Throw the shoulder into every blow, then let it come back past where it started
    const bool blow_ = p.act == JABBING || p.act == HOOKING || p.act == SMASHING;
    const float hit_at = blow_ ? p.impact() / p.swing() : 0.3f, side_ = p.act == JABBING && p.combo % 2 == 0 ? -1.f : 1.f, amp = p.act == SMASHING ? 0.75f : p.act == HOOKING ? 0.5f : 0.32f;
    float drive = 0, push = 0;
    if (blow_ && t < 1) { if (t < hit_at * 0.65f) { drive = -0.5f * amp; push = -0.3f * amp; } else if (t < hit_at + 0.12f) { drive = amp; push = amp; } else drive = 0.2f * amp; }
    if (p.act == CHARGING) { drive = -0.6f * std::min(1.f, p.charge + 0.3f); push = -0.5f; }
    h.drive.go(drive * side_, 320, 28, dt); h.push.go(push, 340, 30, dt); h.kick.go(0, 260, 26, dt); h.drop.go(g.dip, 140, 18, dt);
    h.idle += dt;
    // Which animation
    std::string n = "idle"; float at = h.idle, melt = 0.16f; bool flip = false, hit_ = false, open = false;
    auto blow = [&](const char* name, bool by_weapon) { n = by_weapon ? name + std::to_string(p.glove) : name; at = t; melt = 0.06f; hit_ = true; };
    if (p.rewinding >= 0) { n = "rewind"; melt = 0.08f; open = true; }
    else if (p.stun > 0) { n = "stun"; melt = 0.12f; }
    else if (p.act == JABBING) blow(p.combo % 2 ? "jabR" : "jabL", true);
    else if (p.act == HOOKING) blow("hook", true);
    else if (p.act == SMASHING) blow("smash", true);
    else if (p.act == CHARGING) { n = "charge" + std::to_string(p.glove); melt = 0.14f; }
    else if (p.act == RUSHING) blow("rush", false);
    else if (p.act == DIVING) blow("dive", false);
    else if (p.act == RISING) blow("riser", false);
    else if (p.act == REBOUNDING) blow("ricochet", false);
    else if (p.act == PHASING) blow("phase", false);
    else if (p.act == KICKING) { n = "kick"; at = p.act_t; melt = 0.06f; }
    else if (p.guard >= 0) { n = "block"; melt = 0.07f; }
    else if (k.move == VAULT) { n = "vault"; at = k.t / k.secs * 0.36f; melt = 0.06f; open = true; }
    else if (k.move == MANTLE) { n = "mantle"; at = k.t / k.secs * 0.42f; melt = 0.08f; open = true; }
    else if (k.move == ZIPPING) { n = "zip"; open = true; }
    else if (k.climbing) { n = "climb"; melt = 0.1f; open = true; }
    else if (fabsf(wall) > 0.2f) { n = "wall"; flip = wall < 0; melt = 0.12f; open = true; }
    else if (k.dash_t < 0.3f) { n = "dash"; at = k.dash_t; melt = 0.06f; }
    else if (p.slide > 0) n = "slide";
    else if (!p.ground) { n = "air"; melt = 0.22f; }
    else if (sp > RUN * 0.75f && p.since > 0.5f) { n = "run"; at = figures[ME].phase; melt = 0.22f; }
    const Clip* c = &fist_clip_(n);
    Fists want = sample_fists(*c, at);
    if (flip) want = mirrored(want);
    if (c != h.clip_ || flip != h.flip || (hit_ && p.act_t < h.act_was) || h.held) { if (h.held) melt = 0.03f; h.held = false; for (int i = 0; i < FISTS; i++) h.gap.v[i] = h.now_.v[i] - want.v[i]; h.t = 0; h.secs = melt; }
    h.clip_ = c; h.flip = flip; h.act_was = p.act_t;
    h.t = std::min(1.f, h.t + dt / h.secs);
    float left = 1 - h.t * h.t * (3 - 2 * h.t);
    for (int i = 0; i < FISTS; i++) h.now_.v[i] = want.v[i] + h.gap.v[i] * left;
    to(h.grip, open ? 0.2f : 1.f, 16);
    float out = p.glove ? 0 : smooth(0.1f, 0.31f, t) * (1 - smooth(0.46f, 0.8f, t));
    h.left = (p.act == JABBING && p.combo % 2 == 0 ? 0.14f : p.act == HOOKING ? 0.1f : 0) * out;
    h.right = (p.act == SMASHING ? 1.1f : p.act == JABBING && p.combo % 2 ? 0.14f : p.act == RUSHING ? 0.3f : 0) * out;
    for (int s = 0; s < 2; s++) { h.trail[s].add(h.fist[s]); h.trail[s].heat = lerpf(h.trail[s].heat, hit_ && t > 0.12f && t < 0.55f ? 1.f : 0.f, ease(30, dt)); }
}
// Hit-stop: both fighters freeze for a few frames, then the one hit is knocked the way the blow went.
static void feel_hit(int victim, int by, bool big, float power, bool by_me) {
    const float stop = big ? 0.06f : power < 0.6f ? 0.03f : 0.045f;
    figures[victim].stop = stop;
    if (by >= 0) {
        figures[by].stop = stop;
        const Player &a = g.w.pl[victim], &b = g.w.pl[by];
        V3 d = norm(a.p - b.p + V3{0.001f, 0, 0});
        const float k = big ? 4.f : 1 + 2.2f * power;
        figures[victim].kx.v += dot(d, V3{cosf(a.yaw), 0, -sinf(a.yaw)}) * k;
        figures[victim].kz.v -= dot(d, V3{-sinf(a.yaw), 0, -cosf(a.yaw)}) * k;
    }
    if (by_me) { hand_state.stop = stop * 0.5f; hand_state.kick.v += 5 * power; } // your own fists barely pause, so the blow never feels late
}
static M4 eyes() { M4 m = g.cam_b; m.m[12] = g.cam.x; m.m[13] = g.cam.y; m.m[14] = g.cam.z; return m; }
template <class F> static void hands(F f) {
    const Player& p = g.w.pl[ME];
    Hands& h = hand_state;
    Look l{tint(ME)}; l.hands = 1;
    float run = p.ground && p.slide <= 0 ? std::min(1.2f, hypotf(p.v.x, p.v.z) / RUN) : 0, ph = figures[ME].phase * TAU;
    V3 off = V3{sinf(ph) * 0.012f, -fabsf(cosf(ph)) * 0.018f, 0} * run + V3{h.sway_x, -h.sway_y + h.air * 0.03f + g.dip * 0.15f, 0} + (p.glove == 2 ? V3{0, -0.07f, -0.13f} : V3{0, -0.02f, -0.07f}); // anvils are huge, so hold them further away
    if (p.act == CHARGING) off += V3{sinf(g.time * 60), cosf(g.time * 53), 0} * (0.005f * p.charge);
    static M4 bone[BONES];
    for (auto& b : bone) b = scale({0, 0, 0});
    const float UP = 0.29f, DOWN = 0.36f; // shoulder to elbow, elbow to fist
    for (int n = 0; n < 2; n++) {
        const float s = n ? 1.f : -1.f; const float* v = h.now_.v + n * 6;
        V3 fist = V3{v[0], v[1], v[2]} + off, from{s * 0.21f, -0.31f, 0.10f}, d = fist - from;
        float l_ = len(d), roll = v[3] * PI / 180, pole = v[4] * PI / 180;
        if (l_ > UP + DOWN - 0.02f) { from += d * ((l_ - (UP + DOWN - 0.02f)) / l_); d = fist - from; l_ = UP + DOWN - 0.02f; } // the shoulder goes with it
        l_ = std::max(l_, 0.12f); d = norm(d);
        V3 want{s * sinf(pole), -cosf(pole), 0.3f}; want = norm(want - d * dot(want, d));
        float a = acosf(clampf((UP * UP + l_ * l_ - DOWN * DOWN) / (2 * UP * l_), -1, 1));
        V3 elbow = from + d * (cosf(a) * UP) + want * (sinf(a) * UP), u = norm(elbow - from), w = norm(fist - elbow);
        V3 x = norm(cross(u, w)) * -1.f; if (dot(cross(u, w), cross(u, w)) < 1e-6f) x = {1, 0, 0}; // the elbow's hinge
        x = norm(cross(w, u)); if (!std::isfinite(x.x)) x = {1, 0, 0};
        auto along = [&](V3 dir, V3 p_) { V3 y = dir * -1.f; return frame(x, y, cross(x, y), p_); };
        int o = n ? ARM_R - ARM_L : 0;
        bone[CLAV_L + o] = bone[ARM_L + o] = along(u, from);
        bone[FORE_L + o] = along(w, elbow) * rotY(s * roll * 0.5f);
        M4 hand_ = along(w, elbow) * rotY(s * roll) * move(BONE_AT[HAND_L] - BONE_AT[FORE_L]) * rotX(v[5] * PI / 180);
        bone[HAND_L + o] = hand_;
        bone[KNUC_L + o] = hand_ * move(BONE_AT[KNUC_L] - BONE_AT[HAND_L]) * rotZ(-s * h.grip * 1.4f);
        bone[TIP_L + o] = bone[KNUC_L + o] * move(BONE_AT[TIP_L] - BONE_AT[KNUC_L]) * rotZ(-s * h.grip * 1.6f);
        bone[n ? BLOCK_R : BLOCK_L] = hand_ * move(V3{0, -0.09f, 0});
        bone[n ? BLOCK_R : BLOCK_L] = move(V3{0, 0, -(n ? h.right : h.left)}) * bone[n ? BLOCK_R : BLOCK_L]; // pistons fire straight ahead
        h.fist[n] = apply(bone[n ? BLOCK_R : BLOCK_L], {0, 0, 0});
    }
    bone[CHEST] = bone[ARM_L];
    to_skin(bone);
    skin = bone;
    const V3 chest{0, -0.45f, 0.18f}; // the blows turn the arms round your chest, not round your eyes
    M4 space = eyes() * rotZ(h.sway_x * 0.5f) * move(chest) * rotY(h.drive.x * 0.3f) * rotX(h.kick.x * 0.18f) * move(-chest) * move({0, (h.drop.x - g.dip) * 0.12f, -h.push.x * 0.1f + h.kick.x * 0.06f});
    f(art.arms[p.style], space, l);
    f(art.gear[p.glove], space, gear_look(p.skin, l, 0));
    skin = nullptr;
}

// --- your fighter on show in the menus --------------------------------------------------
static struct Stage { V3 at; Figure fig; Melt melt; const Clip* clip = nullptr; float t = 0, turn = 0, side = 0, dist = 4.6f; } stage;
static void animate_stage(float dt) {
    Stage& s = stage;
    if (g.state != MENU && g.state != OVER) { s.dist = 5.6f; return; }
    s.at = arena.stage; // where the light is good, set by each map
    g.show_off += dt; s.t += dt;
    const bool look = false, gloves = g.page == "Loadout", play = g.page == "Home" || g.page.empty(), styles = g.page == "Styles";
    static const char* SHOW[4][3] = {{"jabL0", "jabR0", "hook0"}, {"jabL1", "jabR1", "hook1"}, {"jabL2", "jabR2", "hook2"}, {"jabL3", "jabR3", "hook3"}};
    int blow = int(g.show_off / 0.42f);
    const Clip& mine = clip("win" + std::to_string(save.victory)); // your victory animation, from the shop
    const Clip* want = g.state == OVER ? (g.w.winner == ME ? &mine : &clip("win0")) : (gloves || look) && blow < 3 ? &clip(SHOW[save.glove][blow]) : styles ? &mine : &clip("idle");
    if (want != s.clip) { s.clip = want; s.t = 0; Rig first = sample(*want, 0); s.melt.start(first, g.show_off < 2 ? 0.08f : 0.3f); }
    Rig pose = sample(*s.clip, s.t);
    s.melt.go(pose, dt);
    s.fig.rig = pose;
    for (int n = 0; n < 3; n++) s.fig.rig.q[TAIL_A + n] = about({1, 0, 0}, -0.06f - 0.04f * sinf(g.time * 1.3f - n * 0.8f)) * about({0, 0, 1}, 0.05f * sinf(g.time * 0.9f - n * 0.7f));
    float turn_ = g.state == OVER ? 0 : look ? 0.35f + 0.7f * sinf(g.time * 0.45f) : gloves ? 0.25f : 0.12f;
    s.turn = lerpf(s.turn, turn_, ease(4, dt));
    s.side = lerpf(s.side, g.state == OVER || play || look || gloves || styles ? 0.f : -1.15f, ease(5, dt));
    s.dist = lerpf(s.dist, g.state == OVER ? (g.over_page ? 4.1f : 7.2f) : look || gloves ? 3.5f : 3.9f, ease(4.5f, dt));
}

#include "shop.h"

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
            const float* kick = hand_state.now_.v + 12; // each blow turns your head a little
            pitch += kick[0] * PI / 180 * lean; yaw += kick[1] * PI / 180 * lean; roll += kick[2] * PI / 180 * lean;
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
        } else if (me.out || (g.watch >= 0 && w.pl[g.watch].alive)) { // watching someone: over their shoulder, gliding after them
            if (me.out && (g.watch < 0 || !w.pl[g.watch].alive || hit[VK_LBUTTON])) { // out for good: watch whoever's left; click for the next
                for (int k = 1; k <= PLAYERS; k++) { const int j = (std::max(g.watch, 0) + k) % PLAYERS; if (j != ME && w.pl[j].alive) { g.watch = j; g.watch_snap = true; break; } }
            }
            if (g.watch >= 0 && w.pl[g.watch].alive) {
                const Player& q = w.pl[g.watch]; const V3 at = where(g.watch), fwd{-sinf(q.yaw), 0, -cosf(q.yaw)}, side{cosf(q.yaw), 0, -sinf(q.yaw)};
                const V3 head = at + V3{0, 1.6f, 0}, wantc = head - fwd * 3.0f + side * 0.7f + V3{0, 0.5f, 0};
                const V3 d = norm(wantc - head); const float room = wall_ray(head, d, len(wantc - head)) - 0.25f;
                const V3 goal = head + d * std::max(0.6f, room);
                g.watch_cam = g.watch_snap ? goal : mix(g.watch_cam, goal, ease(8, dt)); g.watch_snap = false;
                c = g.watch_cam; const V3 look = head + fwd * 2.f - c;
                yaw = atan2f(-look.x, -look.z); pitch = atan2f(look.y, hypotf(look.x, look.z));
            } else c = g.cam;
            g.lean = g.lean_v = g.dip = g.dip_v = 0;
        } else {
            M4 m = euler(pitch, yaw, 0);
            float back = clampf(me.dead_t * 6, 0, 4);
            V3 from = p + V3{0, 1.4f, 0}, dir = norm(V3{col(m, 2).x, 0.8f, col(m, 2).z});
            c = from + dir * std::max(0.f, std::min(back, wall_ray(from, dir, 4.2f) - 0.2f));
            pitch = lerpf(pitch, -0.35f, clampf(me.dead_t * 2, 0, 1));
            g.lean = g.lean_v = g.dip = g.dip_v = 0;
        }
    } else if (in_shop()) {
        c = SHOP_AT + V3{shop.cam_x + 0.04f * sinf(g.time * 0.4f), 1.5f + 0.02f * sinf(g.time * 0.5f), shop.cam_z};
        yaw = 0.01f * sinf(g.time * 0.31f); pitch = -0.06f; want = 0.66f;
    } else { // the menu: your fighter on show, with a camera that glides between pages
        const float way = arena.drop ? -1.f : 1.f; // on the rooftops the sun is behind you, so look the other way
        c = stage.at + V3{stage.side * way, 1.35f + 0.02f * sinf(g.time * 0.5f), stage.dist * way};
        yaw = (arena.drop ? PI : 0) + 0.012f * sinf(g.time * 0.31f); pitch = g.state == OVER && !g.over_page ? -0.02f : -0.10f; want = 0.62f; // the podium sits lower, under the title
        static float lx = 0, ly = 0; // in the menus the camera leans after the mouse a little, slow and heavy, so the station feels like a place
        const bool follow = g.state == MENU && W > 0 && H > 0;
        lx = lerpf(lx, follow ? clampf(mx / W - 0.5f, -0.5f, 0.5f) : 0.f, ease(2.2f, dt)); ly = lerpf(ly, follow ? clampf(my / H - 0.5f, -0.5f, 0.5f) : 0.f, ease(2.2f, dt));
        c.x += way * lx * 0.5f; c.y -= ly * 0.25f;
        yaw += lx * 0.07f; pitch += ly * 0.04f; // and turns back toward the fighter, so it's a parallax, not a pan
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
    const V3 sun = sky_now().sun;
    V3 lx = norm(cross(V3{0, 1, 0}, sun)), ly = cross(sun, lx);
    float s = 1 / SHADOW_HALF, k = 1 / 60.f;
    light_proj = M4{{lx.x * s, ly.x * s, -sun.x * k, 0, lx.y * s, ly.y * s, -sun.y * k, 0, lx.z * s, ly.z * s, -sun.z * k, 0, 0, 0, 0, 1}};
    if (in_shop()) light_proj = light_proj * move(-SHOP_AT);
}
