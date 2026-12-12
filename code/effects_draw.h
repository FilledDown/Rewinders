// Drawing what speed looks like. Comes after the animations, because fists leave trails.
#pragma once
// The shapes of the auras, drawn every frame round wherever someone stands.
static void aura_draw(V3 base, float yaw, float tall, int kind, V3 own, float seed) {
    const float t = g.time + seed;
    const V3 r = col(g.cam_b, 0), u = col(g.cam_b, 1), back{sinf(yaw), 0, cosf(yaw)}, side{cosf(yaw), 0, -sinf(yaw)};
    const V3 head = base + V3{0, tall + 0.05f, 0};
    auto blob = [&](V3 p, float s, V3 c, float a) { fx_quad(p, r * s, u * s, c, a); };
    if (kind) for (int k = 0; k < 20; k++) { // everyone with drip stands in a glow
        const float a0 = TAU * k / 20, a1 = TAU * (k + 1) / 20; const V3 c = kind == 1 ? V3{1.6f, 0.6f, 0.1f} : kind == 2 ? V3{0.6f, 0.9f, 1.4f} : kind == 7 ? V3{0.2f, 0.2f, 0.25f} : kind == 9 ? V3{0.9f, 0.3f, 1.6f} : V3{1.6f, 1.2f, 0.4f};
        const V3 i0 = base + V3{cosf(a0) * 0.55f, 0.03f, sinf(a0) * 0.55f}, i1 = base + V3{cosf(a1) * 0.55f, 0.03f, sinf(a1) * 0.55f}, o0 = base + V3{cosf(a0) * 0.7f, 0.03f, sinf(a0) * 0.7f}, o1 = base + V3{cosf(a1) * 0.7f, 0.03f, sinf(a1) * 0.7f};
        fx_tri(i0, i1, o1, c, 0.35f); fx_tri(i0, o1, o0, c, 0.35f);
    }
    switch (kind) {
    case 2: for (int k = 0; k < 6; k++) { const float a = TAU * k / 6 + t * 0.4f; streak(base + V3{cosf(a) * 0.5f, 0.05f, sinf(a) * 0.5f}, base + V3{cosf(a) * 0.62f, 0.45f, sinf(a) * 0.62f}, 0.03f, {0.8f, 1.1f, 1.7f}, 0.7f); } break; // ice spikes round your feet
    case 3: for (int k = 0; k < 18; k++) { const float a = TAU * k / 18, b = TAU * (k + 1) / 18, y = 0.32f + 0.03f * sinf(t * 2); streak(head + V3{cosf(a) * 0.22f, y, sinf(a) * 0.22f}, head + V3{cosf(b) * 0.22f, y, sinf(b) * 0.22f}, 0.025f, {2.8f, 2.2f, 0.8f}, 0.95f); } break; // halo
    case 4: for (int k = 0; k < 5; k++) { const float a = TAU * k / 5 + t * 0.8f; const V3 p = head + V3{cosf(a) * 0.17f, 0.26f + 0.02f * sinf(t * 3 + k), sinf(a) * 0.17f}; blob(p, 0.055f, {2.4f, 1.7f, 0.4f}, 1); blob(p + u * 0.03f, 0.025f, {3, 3, 2.4f}, 0.8f); } break; // a crown of gold blocks
    case 5: for (int k = 0; k < 3; k++) { // three of your colour's blocks circling you
        const float a = t * 2.2f + TAU * k / 3; const V3 p = base + V3{cosf(a) * 0.75f, 0.9f + 0.25f * sinf(t * 1.7f + k * 2), sinf(a) * 0.75f}, q = base + V3{cosf(a - 0.5f) * 0.75f, 0.9f + 0.25f * sinf(t * 1.7f + k * 2 - 0.4f), sinf(a - 0.5f) * 0.75f};
        blob(p, 0.07f, bright_of(own) * 2, 1); streak(q, p, 0.03f, bright_of(own) * 1.5f, 0.5f); } break;
    case 6: if (fmodf(t * 7, 1) < 0.35f) { V3 p = base + V3{0, tall + 0.3f, 0}; for (int k = 0; k < 5; k++) { const V3 q = p + V3{sinf(t * 31 + k * 7) * 0.35f, -tall * 0.22f, cosf(t * 23 + k * 5) * 0.35f}; streak(p, q, 0.02f, {1.4f, 1.9f, 3.4f}, 0.9f); p = q; } } break; // lightning crawling down you
    case 9: for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 7; k++) { // wings: feathers of light that beat slowly
        const float flap = 0.35f * sinf(t * 2.6f), a = 0.25f + k * 0.2f + flap, len_ = 0.9f - k * 0.07f;
        const V3 root = base + V3{0, tall * 0.78f, 0} + back * 0.18f + side * (s * 0.1f), dir = norm(side * (s * cosf(a)) + V3{0, sinf(a) * 0.9f + 0.25f, 0} + back * 0.35f);
        streak(root, root + dir * len_, 0.045f - k * 0.004f, {1.2f, 0.4f, 2.6f}, 0.75f); } break;
    }
}
static void auras_draw() {
    if ((g.state == MENU || g.state == OVER) && !in_shop() && save.aura && (g.state == MENU || g.w.winner == ME)) { static float acc = 0; aura_emit(stage.at, TALL, save.aura, PAINTS[save.paint], g.frame_dt, acc); aura_draw(stage.at, (arena.drop ? 0 : PI) + stage.turn, TALL, save.aura, PAINTS[save.paint], 0); } // yours, in the menus
    for (int i = 0; i < PLAYERS; i++) { const Player& p = g.w.pl[i]; if (p.alive && p.aura && !p.cloaked() && !(i == ME && me_alive())) aura_draw(where(i), p.yaw, p.tall(), p.aura, tint(i), i * 1.7f); } }
static void effects_draw() { // between the solid world and your hands
    auras_draw();
    for (int i = 0; i < PLAYERS; i++) {
        const Trail& t = trails[i];
        if (i == ME && me_alive()) continue; // you would only ever see it as a flash in your eyes
        for (int k = 0; k + 1 < t.n; k++) {
            float f = 1 - float(k) / TRAIL, a = t.heat[k] * f * f * save.fx;
            if (a < 0.02f) continue;
            streak(t.a[k], t.a[k + 1], 0.045f * f + 0.01f, bright(i) * 1.5f, a); streak(t.b[k], t.b[k + 1], 0.045f * f + 0.01f, bright(i) * 1.5f, a);
        }
    }
    // Fists leave a blade of light
    auto swoosh = [](const Swoosh& t, V3 c, float w, const M4* m) {
        if (t.heat < 0.03f || t.n < 4) return;
        V3 p[SWOOSH]; for (int k = 0; k < t.n; k++) p[k] = m ? apply(*m, t.p[k]) : t.p[k];
        // A curve through where the fist has been, thinning to nothing
        V3 was, side_was; float a_was = 0;
        const int FINE = 4, total = (t.n - 1) * FINE;
        for (int i = 0; i <= total; i++) {
            int k = std::min(i / FINE, t.n - 2); float u = float(i) / FINE - k;
            V3 q0 = p[std::max(k - 1, 0)], q1 = p[k], q2 = p[k + 1], q3 = p[std::min(k + 2, t.n - 1)];
            if (len(q1 - q2) > 1.5f) return;
            V3 at = (q1 * 2.f + (q2 - q0) * u + (q0 * 2.f - q1 * 5.f + q2 * 4.f - q3) * (u * u) + (q1 * 3.f - q0 - q2 * 3.f + q3) * (u * u * u)) * 0.5f;
            V3 dir = (q2 - q0) + (q3 - q1) * u; float f = 1 - float(i) / total;
            V3 s = cross(dir, at - g.cam); s = dot(s, s) < 1e-8f ? side_was : norm(s) * (w * f);
            float alpha = t.heat * f * f * 0.55f * smooth(0.01f, 0.06f, len(q1 - q2));
            if (i) { fx.push_back({was - side_was, c.x, c.y, c.z, 0, 2, 2}); fx.push_back({was, c.x, c.y, c.z, a_was, 2, 2}); fx.push_back({at, c.x, c.y, c.z, alpha, 2, 2}); fx.push_back({was - side_was, c.x, c.y, c.z, 0, 2, 2}); fx.push_back({at, c.x, c.y, c.z, alpha, 2, 2}); fx.push_back({at - s, c.x, c.y, c.z, 0, 2, 2});
                fx.push_back({was + side_was, c.x, c.y, c.z, 0, 2, 2}); fx.push_back({was, c.x, c.y, c.z, a_was, 2, 2}); fx.push_back({at, c.x, c.y, c.z, alpha, 2, 2}); fx.push_back({was + side_was, c.x, c.y, c.z, 0, 2, 2}); fx.push_back({at, c.x, c.y, c.z, alpha, 2, 2}); fx.push_back({at + s, c.x, c.y, c.z, 0, 2, 2}); }
            was = at; side_was = s; a_was = alpha;
        }
    };
    for (int i = 0; i < PLAYERS; i++) if (g.w.pl[i].alive && !g.w.pl[i].cloaked()) for (auto& t : figures[i].trail) if (i == ME && me_alive()) { M4 m = eyes(); swoosh(hand_state.trail[&t - figures[i].trail], bright(i) * 1.3f, 0.06f, &m); } else swoosh(t, bright(i) * 1.8f, 0.11f, nullptr);
    for (auto& r : rings) {
        float f = 1 - r.t / r.life, R = r.to * (1 - powf(1 - f, 3)), a = (1 - f) * (0.3f + 0.7f * save.fx);
        for (int k = 0; k < 12; k++) {
            float th = TAU * k / 12, in = R * (k % 3 ? 0.86f : 0.72f), w = k % 3 ? 0.012f : 0.026f;
            V3 d = r.x * cosf(th) + r.y * sinf(th), s = (r.y * cosf(th) - r.x * sinf(th)) * (w * r.to);
            fx_tri(r.p + d * in - s, r.p + d * in + s, r.p + d * R + s, r.c, a); fx_tri(r.p + d * in - s, r.p + d * R + s, r.p + d * R - s, r.c, a);
        }
    }
    for (auto& s : shards) { float f = s.t / s.life, z = s.size * f; fx_tri(s.p + s.x * z, s.p + s.y * z, s.p - (s.x + s.y) * (z * 0.7f), s.c * 1.1f, 0.65f * f * save.fx); }
}
