// How everything moves: fighter poses, your hands, and the camera.
#pragma once

// --- fighters ------------------------------------------------------------------
// A pose is a list of joint angles. Positive hip and shoulder angles swing a limb forward.
enum { HIP_UP, LEAN, SIDE, TWIST, LH, LK, RH, RK, SPREAD, LA, LY, LO, LE, RA, RO, RE, JOINTS };
struct Pose { float v[JOINTS] = {}; };
static struct Figure { Pose now; float squash = 1, squash_v = 0, spin = 0; } figures[PLAYERS];
static void squish(int i, float push) { figures[i].squash_v += push; }

static Pose pose_for(const Player& p) {
    Pose q;
    float* v = q.v;
    const Parkour& k = p.k;
    V3 fwd{-sinf(p.yaw), 0, -cosf(p.yaw)}, right{cosf(p.yaw), 0, -sinf(p.yaw)};
    float f = dot(p.v, fwd) / RUN, s = dot(p.v, right) / RUN, sp = hypotf(p.v.x, p.v.z) / RUN, run = clampf(sp, 0, 1.25f), ph = p.stride * 2.5f;
    float back = f < -0.2f ? -1.f : 1.f;
    // Arms hold the weapon out front unless something better is happening
    v[RA] = PI / 2 + p.pitch; v[LA] = PI / 2 + p.pitch - 0.15f; v[LY] = -0.6f;
    v[LK] = v[RK] = 0.06f;
    auto run_cycle = [&](float big) {
        v[LH] = sinf(ph) * 1.0f * big * back; v[RH] = -sinf(ph) * 1.0f * big * back;
        v[LK] = (0.25f + 1.1f * std::max(0.f, cosf(ph))) * big; v[RK] = (0.25f + 1.1f * std::max(0.f, -cosf(ph))) * big;
        v[HIP_UP] = -0.07f * big + fabsf(sinf(ph)) * 0.08f * big;
        v[TWIST] = sinf(ph) * 0.16f * big;
    };
    bool pump = p.shot_t > 0.6f && p.reload <= 0;
    if (p.ground || k.climbing) {
        run_cycle(run);
        v[LEAN] = -0.28f * f; v[SIDE] = -0.14f * s; v[SPREAD] = fabsf(s) * 0.1f;
        if (run > 0.6f && pump) { v[LA] = -sinf(ph) * 1.2f; v[LE] = 1.3f; v[LY] = 0; } // swings an arm when sprinting
        if (run < 0.1f) { float b = sinf(g.time * 2.4f) * 0.02f; v[HIP_UP] = b - 0.02f; v[SPREAD] = 0.12f; v[LEAN] = b; }
    } else { // in the air
        float up = smooth(-3, 5, p.v.y);
        v[LH] = lerpf(0.7f, 1.3f, up); v[LK] = lerpf(0.5f, 1.6f, up);
        v[RH] = lerpf(-0.5f, -0.2f, up); v[RK] = lerpf(0.5f, 0.9f, up);
        v[LEAN] = lerpf(-0.05f, -0.25f, up); v[SIDE] = -0.2f * s;
        if (pump) { v[LA] = lerpf(2.3f, 0.6f, up); v[LO] = lerpf(0.9f, 0.4f, up); v[LY] = 0; v[LE] = 0.3f; }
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
        else { v[LA] = 0.3f; v[LO] = 0.9f; v[LY] = 0; v[LE] = 0.4f; }
    }
    if (k.kick_t < 0.3f) { v[LH] = -0.9f; v[LK] = 0.1f; v[RH] = 1.2f; v[RK] = 1.5f; v[LEAN] = -0.35f; v[LA] = 2.2f; v[LO] = 1.0f; v[LY] = 0; }
    if (k.climbing) { float c = sinf(g.time * 16); v[LH] = 1.0f + c * 0.7f; v[RH] = 1.0f - c * 0.7f; v[LK] = v[RK] = 1.3f; v[LA] = 2.6f + c * 0.5f; v[RA] = 2.6f - c * 0.5f; v[LY] = 0; v[LEAN] = -0.1f; }
    if (k.move == VAULT) { v[SIDE] = 0.55f; v[LEAN] = -0.55f; v[HIP_UP] = 0.1f; v[LH] = 1.5f; v[LK] = 0.4f; v[RH] = 1.1f; v[RK] = 0.5f; v[SPREAD] = -0.25f; v[LA] = 0.35f; v[LO] = 0.35f; v[LY] = 0; v[LE] = 0; }
    if (k.move == MANTLE) { float m = k.t / k.secs; v[LA] = v[RA] = lerpf(2.9f, 0.2f, smooth(0.2f, 0.9f, m)); v[LY] = 0; v[LH] = 0.4f + 1.1f * m; v[LK] = 1.7f * m; v[RH] = 0.1f; v[RK] = 0.9f; v[LEAN] = -0.45f * m; }
    if (k.move == ZIPPING) { v[LA] = 3.05f; v[LY] = 0; v[LO] = -0.15f; v[LH] = 0.5f + 0.15f * sinf(g.time * 5); v[RH] = -0.1f; v[LK] = 0.7f; v[RK] = 0.9f; v[LEAN] = 0.2f; }
    if (k.roll_t < 0.42f) { v[HIP_UP] = -0.3f; v[LH] = v[RH] = 2.1f; v[LK] = v[RK] = 2.3f; v[LA] = v[RA] = 1.2f; v[LE] = v[RE] = 1.2f; v[LEAN] = -0.7f; v[LY] = 0; }
    if (k.hard_t < 0.28f) { v[HIP_UP] = -0.34f; v[LH] = v[RH] = 1.0f; v[LK] = v[RK] = 1.7f; v[LEAN] = -0.6f; v[LA] = 0.6f; v[LO] = 0.9f; v[LY] = 0; }
    if (p.reload > 0) { v[RA] = 1.1f; v[RE] = 0.9f; v[LA] = 1.2f + 0.25f * sinf(g.time * 22); v[LE] = 0.9f; v[LY] = -0.5f; }
    if (p.melee > 0) { float m = 1 - p.melee / 0.25f; v[RA] = lerpf(2.9f, 0.6f, m); v[TWIST] = lerpf(0.6f, -0.5f, m); }
    if (p.rewinding >= 0) { v[LA] = v[RA] = 1.5f; v[LO] = v[RO] = 1.3f; v[LY] = 0; v[LEAN] = 0.35f; v[LH] = -0.5f; v[RH] = 0.4f; v[HIP_UP] = 0.1f; }
    v[RA] += 0.35f * expf(-p.shot_t * 12); // recoil
    v[RA] -= k.roll_t < 0.42f ? 0 : v[LEAN];
    return q;
}
static void animate(float dt) {
    for (int i = 0; i < PLAYERS; i++) {
        const Player& p = g.w.pl[i];
        Figure& f = figures[i];
        Pose to = pose_for(p);
        float e = ease(p.k.move != ON_FEET || p.slide > 0 ? 24.f : 16.f, dt);
        for (int k = 0; k < JOINTS; k++) f.now.v[k] += (to.v[k] - f.now.v[k]) * e;
        f.spin = p.k.roll_t < 0.42f ? -TAU * smooth(0, 0.42f, p.k.roll_t) : 0;
        f.squash_v += ((1 - f.squash) * 260 - f.squash_v * 15) * dt;
        f.squash = clampf(f.squash + f.squash_v * dt, 0.6f, 1.35f);
    }
}
// Draws one fighter from a pose. f(batch, matrix, look) does the drawing.
template <class F> static void draw_figure(int style, const M4& at, const Figure& fig, int gun, float key, const Look& l, const Look& key_look, bool legs_only, F f) {
    const FighterModel& m = models.fighter[style];
    const float* v = fig.now.v;
    float sq = fig.squash, fat = 1 / sqrtf(sq);
    M4 mid = at * move({0, (0.74f + v[HIP_UP]) * lerpf(1, sq, 0.6f), 0}) * rotX(fig.spin) * rotZ(v[SIDE]);
    for (float s : {-1.f, 1.f}) {
        bool left = s < 0;
        M4 thigh = mid * move({s * 0.13f, 0, 0}) * rotZ(s * v[SPREAD]) * rotX(left ? v[LH] : v[RH]);
        f(m.thigh, thigh, l);
        f(m.shin, thigh * move({0, -0.35f, 0}) * rotX(-(left ? v[LK] : v[RK])), l);
    }
    if (legs_only) return;
    M4 chest = mid * rotX(v[LEAN]) * rotY(v[TWIST]);
    f(m.body, chest * scale({fat, sq, fat}) * move({0, -0.74f, 0}), l);
    f(models.key, chest * move({0, 0.41f * sq, 0.34f * fat}) * rotZ(key), key_look);
    M4 arm = chest * move({-0.31f * fat, 0.56f * sq, 0}) * rotY(v[LY]) * rotZ(-v[LO]) * rotX(v[LA]);
    f(m.upper, arm, l);
    f(m.fore, arm * move({0, -0.26f, 0}) * rotX(v[LE]), l);
    arm = chest * move({0.31f * fat, 0.56f * sq, 0}) * rotZ(v[RO]) * rotX(v[RA]);
    M4 fore = arm * move({0, -0.26f, 0}) * rotX(v[RE]);
    f(m.upper, arm, l);
    f(m.fore, fore, l);
    if (gun >= 0) f(models.guns[gun], fore * move({0, -0.27f, 0}) * rotX(-PI / 2) * move({0, 0.08f, 0}), l);
}
template <class F> static void fighter(int i, V3 at, float yaw, const Look& l, F f, bool legs_only = false) {
    const Player& p = g.w.pl[i];
    Look k = l;
    if (p.streak >= 3) { k.glow = {1, 0.45f, 0.1f}; k.power = p.streak >= 8 ? 1.2f : p.streak >= 5 ? 0.7f : 0.35f; }
    draw_figure(p.style, move(at) * rotY(yaw), figures[i], p.melee > 0 ? CRANK : p.weapon(), g.key[i], l, k, legs_only, f);
}

// --- your hands -------------------------------------------------------------------
static struct Hands { float sway_x = 0, sway_y = 0, sprint = 0, wall = 0, vault = 0, mantle = 0, zip = 0, climb = 0, slide = 0, air = 0; } hand_state;
static void animate_hands(float dt) {
    const Player& p = g.w.pl[ME];
    const Parkour& k = p.k;
    Hands& h = hand_state;
    V3 right{cosf(p.yaw), 0, -sinf(p.yaw)};
    auto to = [&](float& x, float goal, float rate = 12) { x = lerpf(x, goal, ease(rate, dt)); };
    float sp = hypotf(p.v.x, p.v.z);
    to(h.sway_x, clampf(g.turn_x * 0.035f, -0.09f, 0.09f), 10); to(h.sway_y, clampf(g.turn_y * 0.03f, -0.07f, 0.07f), 10);
    to(h.sprint, p.ground && p.slide <= 0 && sp > RUN * 0.85f && p.shot_t > 0.7f && p.reload <= 0 && g.zoom < 0.1f ? 1.f : 0.f, 8);
    to(h.wall, dot(k.wall, right), 14); to(h.vault, k.move == VAULT ? 1.f : 0.f, 26); to(h.mantle, k.move == MANTLE ? 1.f : 0.f, 22);
    to(h.zip, k.move == ZIPPING ? 1.f : 0.f); to(h.climb, k.climbing ? 1.f : 0.f, 16); to(h.slide, p.slide > 0 ? 1.f : 0.f);
    to(h.air, p.ground ? 0.f : clampf(-p.v.y * 0.1f, -1, 1), 9);
}
template <class F> static void hands(F f) {
    const Player& p = g.w.pl[ME];
    const FighterModel& fm = models.fighter[p.style];
    const Hands& h = hand_state;
    const float K = 0.64f;
    int w = p.melee > 0 ? CRANK : p.weapon();
    Look l{COLOURS[ME]}; l.hands = 1;
    float kick = expf(-p.shot_t * 13) * (w == KNOCKER || w == MAINSPRING ? 2.f : w == LONGHAND ? 1.4f : 0.7f), z = w == LONGHAND ? g.zoom : g.zoom * 0.6f;
    float run = p.ground && p.slide <= 0 ? std::min(1.2f, hypotf(p.v.x, p.v.z) / RUN) : 0, ph = p.stride * 2.5f, calm = 1 - z * 0.85f;
    V3 off = mix(V3{0.17f, -0.155f, -0.4f}, V3{0, -0.079f, -0.34f}, z);
    off += V3{sinf(ph) * 0.02f, -fabsf(cosf(ph)) * 0.022f, 0} * (run * calm);
    off += V3{h.sway_x * 0.5f, -h.sway_y * 0.5f + h.air * 0.035f, 0} * calm;
    off += V3{-0.02f * h.sprint, -0.045f * h.sprint - 0.05f * h.vault - 0.16f * h.mantle - 0.06f * h.climb, 0};
    off += V3{0, -0.3f * clampf(p.swap / 0.35f, 0, 1) + g.dip * 0.25f, 0.05f * kick};
    float tip = 0.09f * kick - 0.18f * h.sprint + 0.35f * h.vault + 0.3f * h.mantle + h.air * 0.05f, roll = 0.3f * h.slide + 0.3f * h.sprint - 0.25f * h.wall + 0.35f * h.vault + h.sway_x * 1.5f, swing = 0.5f * h.sprint + h.sway_x * 2;
    if (p.reload > 0) { float r = 1 - p.reload / WEAPONS[p.weapon()].reload, s = sinf(r * PI); off.y -= 0.07f * s; tip += 0.55f * s; roll += TAU * smooth(0.25f, 0.75f, r); }
    if (p.melee > 0) { float r = 1 - p.melee / 0.25f; off = {0.28f - r * 0.5f, -0.05f - 0.15f * r, -0.45f}; tip = 0.9f - r * 1.9f; roll = 0.5f; swing = 0; }
    if (p.rewinding >= 0) { off.y -= 0.1f; roll = -0.5f; }
    M4 cam = g.cam_b; cam.m[12] = g.cam.x; cam.m[13] = g.cam.y; cam.m[14] = g.cam.z;
    M4 m = cam * move(off) * rotZ(roll) * rotY(swing * calm) * rotX(tip) * scale({K, K, K});
    f(models.guns[w], m, l);
    // An arm from a hand position, with the elbow trailing off in direction e
    auto arm = [&](const M4& space, V3 hand, V3 e) {
        e = norm(e);
        V3 x = norm(cross(e, {0, 0, 1}));
        M4 a = space * frame(x, e, cross(x, e), hand + e * 0.53f);
        f(fm.upper, a, l);
        f(fm.fore, a * move({0, -0.26f, 0}), l);
    };
    arm(m, {0.005f, -0.1f, 0.05f}, {0.3f, -0.45f, 0.85f});
    // The left hand: on the weapon, or wherever you are grabbing. Positions are in front of the camera.
    M4 near_ = cam * scale({K, K, K});
    float busy = std::max({h.vault, h.mantle, h.zip, h.climb, std::max(0.f, h.wall), h.slide * 0.8f});
    if (busy > 0.06f) {
        V3 low{-0.45f, -0.75f, -0.5f}, at = low, e{-0.4f, -0.8f, 0.6f};
        float climb = sinf(g.time * 15) * 0.12f;
        struct { float w; V3 p, e; } spots[] = {{h.vault, {-0.3f, -0.42f, -0.75f}, {-0.35f, 0.5f, 0.8f}}, {h.mantle, {-0.3f, -0.15f - 0.25f * p.k.t, -0.7f}, {-0.3f, -0.7f, 0.5f}}, {h.zip, {-0.16f, 0.44f, -0.6f}, {-0.45f, -0.5f, 1.2f}},
            {h.climb, {-0.28f, 0.1f + climb, -0.65f}, {-0.3f, -0.85f, 0.5f}}, {std::max(0.f, h.wall), {-0.62f, -0.05f, -0.62f}, {0.5f, -0.7f, 0.55f}}, {h.slide * 0.8f, {-0.5f, -0.4f, -0.62f}, {-0.2f, 0.2f, 0.9f}}};
        float best = 0;
        for (auto& s : spots) if (s.w > best) { best = s.w; at = s.p; e = s.e; }
        arm(near_, mix(low, at, smooth(0.05f, 0.7f, busy)), e);
        if (h.mantle > 0.2f) arm(near_, mix(V3{0.4f, -0.8f, -0.5f}, V3{0.3f, -0.15f - 0.25f * p.k.t, -0.7f}, h.mantle), {0.3f, -0.7f, 0.5f});
    } else if (w != WINDER && w != CRANK) arm(m, {-0.01f, -0.05f, w == LONGHAND ? -0.42f : -0.27f}, {-0.45f, -0.6f, 0.6f});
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
        yaw = g.yaw; pitch = g.pitch + me.punch;
        if (me.alive) {
            V3 right{cosf(yaw), 0, -sinf(yaw)};
            float sp = hypotf(me.v.x, me.v.z), run = me.ground && me.slide <= 0 ? std::min(1.2f, sp / RUN) : 0, ph = me.stride * 2.5f, lean = save.tilt;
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
            want += clampf(sp - RUN, -2, 9) * 0.022f;
            if (g.zoom > 0) want = lerpf(want, me.weapon() == LONGHAND ? wide * 0.5f : wide * 0.78f, g.zoom);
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
    float q = g.shake * g.shake * 0.12f;
    M4 m = euler(pitch + q * noise({g.time * 24, 0, 0}), yaw + q * noise({0, g.time * 24, 9}), roll);
    g.cam = c; g.cam_b = m;
    V3 r = col(m, 0), u = col(m, 1), z = col(m, 2);
    M4 view{{r.x, u.x, z.x, 0, r.y, u.y, z.y, 0, r.z, u.z, z.z, 0, -dot(r, c), -dot(u, c), -dot(z, c), 1}};
    const float n = 0.05f, f = 300;
    M4 proj{{1 / g.tanx, 0, 0, 0, 0, 1 / g.tany, 0, 0, 0, 0, (f + n) / (n - f), -1, 0, 0, 2 * f * n / (n - f), 0}};
    view_proj = proj * view;
    V3 lx = norm(cross(V3{0, 1, 0}, SUN)), ly = cross(SUN, lx);
    float s = 1 / SHADOW_HALF, k = 1 / 60.f;
    light_proj = M4{{lx.x * s, ly.x * s, -SUN.x * k, 0, lx.y * s, ly.y * s, -SUN.y * k, 0, lx.z * s, ly.z * s, -SUN.z * k, 0, 0, 0, 0, 1}};
}
