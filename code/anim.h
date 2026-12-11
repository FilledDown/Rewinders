// How everything moves: fighter poses, your hands, and the camera.
#pragma once

// --- fighters ------------------------------------------------------------------
// A pose is a list of joint angles. Positive hip and shoulder angles swing a limb forward.
enum { HIP_UP, LEAN, SIDE, TWIST, LH, LK, RH, RK, SPREAD, LA, LY, LO, LE, RA, RO, RE, HIPS, JOINTS };
struct Pose { float v[JOINTS] = {}; };
static struct Figure { Pose now; float squash = 1, squash_v = 0, spin = 0, left = 0, right = 0, phase = 0; } figures[PLAYERS]; // left, right: how far each glove has sprung out. phase: where in a stride the legs are
static void squish(int i, float push) { figures[i].squash_v += push; }

static Pose pose_for(const Player& p, float ph) {
    Pose q;
    float* v = q.v;
    const Parkour& k = p.k;
    V3 fwd{-sinf(p.yaw), 0, -cosf(p.yaw)}, right{cosf(p.yaw), 0, -sinf(p.yaw)};
    float f = dot(p.v, fwd) / RUN, s = dot(p.v, right) / RUN, sp = hypotf(p.v.x, p.v.z) / RUN, run = clampf(sp, 0, 1.25f);
    float back = f < -0.2f ? -1.f : 1.f;
    // Fists up, unless something better is happening
    v[LA] = v[RA] = 0.35f + p.pitch * 0.3f; v[LE] = v[RE] = 1.45f; v[LY] = -0.2f;
    v[LK] = v[RK] = 0.06f;
    auto run_cycle = [&](float big) {
        v[LH] = sinf(ph) * 1.0f * big * back; v[RH] = -sinf(ph) * 1.0f * big * back;
        v[LK] = (0.25f + 1.1f * std::max(0.f, cosf(ph))) * big; v[RK] = (0.25f + 1.1f * std::max(0.f, -cosf(ph))) * big;
        v[HIP_UP] = -0.07f * big + fabsf(sinf(ph)) * 0.08f * big;
        v[TWIST] = sinf(ph) * 0.16f * big;
    };
    bool pump = p.act == IDLE && p.guard < 0 && p.since > 0.6f && p.stun <= 0;
    if (p.ground || k.climbing) {
        run_cycle(run);
        if (sp > 0.15f) v[HIPS] = -clampf(atan2f(s * back, f * back), -0.9f, 0.9f); // hips point where you are going
        v[LEAN] = -0.28f * f; v[SIDE] = -0.14f * s; v[SPREAD] = fabsf(s) * 0.1f;
        if (run > 0.6f && pump) { v[LA] = -sinf(ph) * 1.2f; v[RA] = -v[LA]; v[LE] = v[RE] = 1.35f; v[LY] = 0; } // pumps both arms when sprinting
        if (run < 0.1f) { float b = sinf(g.time * 2.4f) * 0.02f; v[HIP_UP] = b - 0.02f; v[SPREAD] = 0.12f; v[LEAN] = b; }
    } else { // in the air
        float up = smooth(-3, 5, p.v.y);
        v[LH] = lerpf(0.7f, 1.3f, up); v[LK] = lerpf(0.5f, 1.6f, up);
        v[RH] = lerpf(-0.5f, -0.2f, up); v[RK] = lerpf(0.5f, 0.9f, up);
        v[LEAN] = lerpf(-0.05f, -0.25f, up); v[SIDE] = -0.2f * s;
        if (pump) { v[LA] = v[RA] = lerpf(2.3f, 0.6f, up); v[LO] = v[RO] = lerpf(0.9f, 0.4f, up); v[LY] = 0; v[LE] = v[RE] = 0.3f; }
    }
    if (p.slide > 0) {
        v[HIP_UP] = -0.46f; v[LEAN] = 0.65f; v[SIDE] = 0.12f;
        v[LH] = 1.55f; v[LK] = 0.1f; v[RH] = 1.25f; v[RK] = 1.1f;
        v[LA] = -0.9f; v[LO] = 0.5f; v[LY] = 0; v[LE] = 0.2f;
    }
    if (dot(k.wall, k.wall) > 0) {
        float w = dot(k.wall, right); // above zero: the wall is on the left
        run_cycle(1.2f);
        v[SIDE] = -0.42f * w; v[LEAN] = -0.2f; v[SPREAD] = 0.15f;
        if (w > 0) { v[LA] = 0.4f; v[LO] = 1.5f; v[LY] = 0; v[LE] = 0; }
        else { v[RA] = 0.4f; v[RO] = 1.5f; v[RE] = 0; }
    }
    if (k.kick_t < 0.3f) { v[LH] = -0.9f; v[LK] = 0.1f; v[RH] = 1.2f; v[RK] = 1.5f; v[LEAN] = -0.35f; v[LA] = 2.2f; v[LO] = 1.0f; v[LY] = 0; }
    if (k.climbing) { float c = sinf(g.time * 16); v[LH] = 1.0f + c * 0.7f; v[RH] = 1.0f - c * 0.7f; v[LK] = v[RK] = 1.3f; v[LA] = 2.6f + c * 0.5f; v[RA] = 2.6f - c * 0.5f; v[LY] = 0; v[LE] = v[RE] = 0.4f; v[LEAN] = -0.1f; }
    if (k.move == VAULT) { v[SIDE] = 0.55f; v[LEAN] = -0.55f; v[HIP_UP] = 0.1f; v[LH] = 1.5f; v[LK] = 0.4f; v[RH] = 1.1f; v[RK] = 0.5f; v[SPREAD] = -0.25f; v[LA] = 0.35f; v[LO] = 0.35f; v[LY] = 0; v[LE] = 0; v[RO] = 0.8f; }
    if (k.move == MANTLE) { float m = k.t / k.secs; v[LA] = v[RA] = lerpf(2.9f, 0.2f, smooth(0.2f, 0.9f, m)); v[LY] = 0; v[LE] = v[RE] = 0.2f; v[LH] = 0.4f + 1.1f * m; v[LK] = 1.7f * m; v[RH] = 0.1f; v[RK] = 0.9f; v[LEAN] = -0.45f * m; }
    if (k.move == ZIPPING) { v[LA] = 3.05f; v[LY] = 0; v[LO] = -0.15f; v[LE] = 0; v[RA] = 0.5f; v[RE] = 0.6f; v[RO] = 0.5f; v[LH] = 0.5f + 0.15f * sinf(g.time * 5); v[RH] = -0.1f; v[LK] = 0.7f; v[RK] = 0.9f; v[LEAN] = 0.2f; }
    if (k.dash_t < 0.24f) { v[LEAN] = -0.95f; v[HIP_UP] = -0.12f; v[LH] = -0.7f; v[LK] = 0.4f; v[RH] = -1.15f; v[RK] = 0.3f; v[LA] = v[RA] = -1.0f; v[LE] = v[RE] = 0.2f; v[LO] = v[RO] = 0.45f; v[LY] = 0; }
    if (k.roll_t < 0.42f) { v[HIP_UP] = -0.3f; v[LH] = v[RH] = 2.1f; v[LK] = v[RK] = 2.3f; v[LA] = v[RA] = 1.2f; v[LE] = v[RE] = 1.2f; v[LEAN] = -0.7f; v[LY] = 0; }
    if (k.hard_t < 0.28f) { v[HIP_UP] = -0.34f; v[LH] = v[RH] = 1.0f; v[LK] = v[RK] = 1.7f; v[LEAN] = -0.6f; v[LA] = 0.6f; v[LO] = 0.9f; v[LY] = 0; }
    // Fighting goes on top of whatever the legs are doing
    float t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0, out = smooth(0, 0.3f, t) * (1 - smooth(0.5f, 1, t)), aim = PI / 2 + p.pitch - v[LEAN];
    if (p.act == JABBING) {
        bool left = p.combo % 2 == 0;
        int A = left ? LA : RA, E = left ? LE : RE;
        v[A] = lerpf(v[A], aim, out); v[E] = lerpf(1.75f, 0, out); v[LY] = 0; v[TWIST] = (left ? -0.6f : 0.6f) * out;
    } else if (p.act == HOOKING) {
        float s = smooth(0.08f, 0.45f, t);
        v[RA] = 1.45f + p.pitch; v[RO] = lerpf(1.5f, -0.7f, s); v[RE] = 0.8f; v[TWIST] = lerpf(-0.8f, 0.8f, s) * (1 - smooth(0.7f, 1, t)); v[LEAN] -= 0.15f;
    } else if (p.act == CHARGING) {
        v[RA] = -0.9f - 0.2f * p.charge; v[RE] = 1.5f; v[TWIST] = -0.8f * p.charge + 0.05f * sinf(g.time * 45) * p.charge; v[HIP_UP] -= 0.08f * p.charge; v[LA] = 1.2f;
    } else if (p.act == SMASHING) {
        float o = smooth(0, 0.16f, t) * (1 - smooth(0.55f, 1, t));
        v[RA] = lerpf(v[RA], aim + 0.4f * o, o); v[RE] = lerpf(1.6f, 0, o); v[TWIST] = 0.8f * o; v[LEAN] -= 0.4f * o; v[LA] = -0.6f * o + 0.75f * (1 - o);
    } else if (p.act == KICKING) {
        float o = smooth(0, 0.28f, t) * (1 - smooth(0.5f, 1, t));
        v[RH] = 1.75f * smooth(0, 0.2f, t) * (1 - smooth(0.6f, 1, t)); v[RK] = 1.7f * (1 - o); v[LEAN] = 0.55f * o; v[LO] = v[RO] = 0.8f * o; v[LK] = 0.3f;
    }
    if (p.guard >= 0) { v[LA] = v[RA] = 1.3f; v[LE] = v[RE] = 2.15f; v[LY] = -0.35f; v[LO] = v[RO] = -0.2f; v[LEAN] -= 0.12f; v[HIP_UP] -= 0.05f; }
    if (p.stun > 0) { float s = sinf(g.time * 17); v[SIDE] = 0.28f * s; v[LEAN] = 0.3f; v[LA] = 0.4f + 0.4f * s; v[RA] = 0.4f - 0.4f * s; v[LE] = v[RE] = 0.4f; v[LO] = v[RO] = 0.6f; v[LY] = 0; v[LK] = v[RK] = 0.6f; v[LH] = v[RH] = 0.35f; }
    if (p.rewinding >= 0) { v[LA] = v[RA] = 1.5f; v[LO] = v[RO] = 1.3f; v[LY] = 0; v[LEAN] = 0.35f; v[LH] = -0.5f; v[RH] = 0.4f; v[HIP_UP] = 0.1f; }
    return q;
}
static void animate(float dt) {
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        Figure& f = figures[i];
        float sp = hypotf(p.v.x, p.v.z);
        if (p.ground || dot(p.k.wall, p.k.wall) > 0) f.phase += dt * sp * TAU / lerpf(1.1f, 2.9f, clampf(sp / RUN, 0, 1.1f)); // feet keep up with the floor
        Pose to = pose_for(p, f.phase);
        float e = ease(p.k.move != ON_FEET || p.slide > 0 || p.k.dash_t < 0.24f ? 26.f : 16.f, dt);
        for (int k = 0; k < JOINTS; k++) f.now.v[k] += (to.v[k] - f.now.v[k]) * e;
        float t = p.swing() > 0 ? clampf(p.act_t / p.swing(), 0, 1) : 0, out = smooth(0.05f, 0.33f, t) * (1 - smooth(0.4f, 0.9f, t)), far_ = p.glove == 0 ? 1.f : 0.45f;
        f.left = p.act == JABBING && p.combo % 2 == 0 ? 0.5f * out * far_ : 0;
        f.right = (p.act == JABBING && p.combo % 2 ? 0.5f * out : p.act == HOOKING ? 0.35f * out : p.act == SMASHING ? 1.3f * out : 0) * far_;
        f.spin = p.k.roll_t < 0.42f ? -TAU * smooth(0, 0.42f, p.k.roll_t) : 0;
        f.squash_v += ((1 - f.squash) * 260 - f.squash_v * 15) * dt;
        f.squash = clampf(f.squash + f.squash_v * dt, 0.6f, 1.35f);
    }
}
// Draws one fighter from a pose. f(batch, matrix, look) does the drawing.
template <class F> static void draw_figure(int style, const M4& at, const Figure& fig, int glove, float key, const Look& l, const Look& key_look, bool legs_only, F f) {
    const FighterModel& m = models.fighter[style];
    const float* v = fig.now.v;
    float sq = fig.squash, fat = 1 / sqrtf(sq);
    M4 mid = at * move({0, (0.74f + v[HIP_UP]) * lerpf(1, sq, 0.6f), 0}) * rotX(fig.spin) * rotZ(v[SIDE]);
    for (float s : {-1.f, 1.f}) {
        bool left = s < 0;
        M4 thigh = mid * rotY(v[HIPS]) * move({s * 0.13f, 0, 0}) * rotZ(s * v[SPREAD]) * rotX(left ? v[LH] : v[RH]);
        f(m.thigh, thigh, l);
        f(m.shin, thigh * move({0, -0.35f, 0}) * rotX(-(left ? v[LK] : v[RK])), l);
    }
    if (legs_only) return;
    M4 chest = mid * rotX(v[LEAN]) * rotY(v[TWIST]);
    f(m.body, chest * scale({fat, sq, fat}) * move({0, -0.74f, 0}), l);
    f(models.key, chest * move({0, 0.41f * sq, 0.34f * fat}) * rotZ(key), key_look);
    M4 arm = chest * move({-0.31f * fat, 0.56f * sq, 0}) * rotY(v[LY]) * rotZ(-v[LO]) * rotX(v[LA]);
    auto hand = [&](const M4& upper, float bend, float reach) {
        M4 fore = upper * move({0, -0.26f, 0}) * rotX(bend);
        f(m.upper, upper, l);
        f(m.fore, fore, l);
        if (glove < 0) return;
        if (reach > 0.03f) f(models.coil, fore * move({0, -0.25f, 0}) * scale({1, reach, 1}), l);
        f(models.gloves[glove], fore * move({0, -0.24f - reach, 0}), l);
    };
    hand(arm, v[LE], fig.left);
    hand(chest * move({0.31f * fat, 0.56f * sq, 0}) * rotZ(v[RO]) * rotX(v[RA]), v[RE], fig.right);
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
    const FighterModel& fm = models.fighter[p.style];
    const Hands& h = hand_state;
    const float K = 0.7f;
    Look l{tint(ME)}; l.hands = 1;
    float run = p.ground && p.slide <= 0 ? std::min(1.2f, hypotf(p.v.x, p.v.z) / RUN) : 0, ph = figures[ME].phase;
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
    M4 cam = g.cam_b; cam.m[12] = g.cam.x; cam.m[13] = g.cam.y; cam.m[14] = g.cam.z;
    M4 space = cam * rotZ(h.sway_x * 0.6f) * scale({K, K, K});
    for (Arm* a : {&L, &R}) {
        V3 e = norm(a->e), x = norm(cross(e, {0, 0, 1})), at = a->at + off;
        M4 m = space * frame(x, e, cross(x, e), at + e * 0.53f);
        f(fm.upper, m * move({0, 1.1f, 0}) * scale({1, 5.2f, 1}), l); // long enough to leave the screen
        f(fm.fore, m * move({0, -0.26f, 0}), l);
        if (a->reach > 0.03f) f(models.coil, m * move({0, -0.51f, 0}) * scale({1, a->reach, 1}), l);
        f(models.gloves[p.glove], m * move({0, -0.5f - a->reach, 0}), l);
    }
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
            float sp = hypotf(me.v.x, me.v.z), run = me.ground && me.slide <= 0 ? std::min(1.2f, sp / RUN) : 0, ph = figures[ME].phase, lean = save.tilt;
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
    } else { // the menu drifts round the station
        float a = sinf(g.time * 0.12f);
        c = {-14.4f + a, 6.5f, 17.6f};
        yaw = -0.62f + a * 0.1f; pitch = -0.1f; roll = sinf(g.time * 0.2f) * 0.02f; want = 1.1f;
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
