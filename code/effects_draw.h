// Drawing what speed looks like. Comes after the animations, because fists leave trails.
#pragma once
// A repeatable random number for particle i, so effects can move without remembering anything.
static float t_noise(int i, float age) { return float(i) * 1.7f + age * 9; }
static float hsh(int i, int k) { uint32_t h = uint32_t(i) * 374761393u + uint32_t(k) * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return float((h ^ (h >> 16)) & 0xFFFFFF) / 16777216.f; }
// The auras, drawn every frame round wherever someone stands. Everything here is worked out from the time, so the same
// code draws them in the world and on the shop's cards.
static void aura_draw(V3 base, float yaw, float tall, int kind, V3 own, float seed, bool card) {
    const float t = g.time + seed;
    const V3 r = col(g.cam_b, 0), u = col(g.cam_b, 1), back{sinf(yaw), 0, cosf(yaw)}, side{cosf(yaw), 0, -sinf(yaw)};
    const V3 head = base + V3{0, tall + 0.05f, 0};
    auto blob = [&](V3 p, float s, V3 c, float a) { fx_quad(p, r * s, u * s, c, a); };
    auto ring_at = [&](V3 c, float rad, float w, V3 col_, float a, int n = 24) { for (int k = 0; k < n; k++) { const float a0 = TAU * k / n, a1 = TAU * (k + 1) / n; streak(c + V3{cosf(a0) * rad, 0, sinf(a0) * rad}, c + V3{cosf(a1) * rad, 0, sinf(a1) * rad}, w, col_, a); } };
    if (kind) for (int k = 0; k < 20; k++) { // everyone with drip stands in a glow
        const float a0 = TAU * k / 20, a1 = TAU * (k + 1) / 20; const V3 c = kind == 1 ? V3{1.6f, 0.6f, 0.1f} : kind == 2 ? V3{0.6f, 0.9f, 1.4f} : kind == 7 ? V3{0.5f, 0.2f, 0.6f} : kind == 9 ? V3{0.9f, 0.3f, 1.6f} : kind == 6 ? V3{0.6f, 0.8f, 1.6f} : V3{1.6f, 1.2f, 0.4f};
        const V3 i0 = base + V3{cosf(a0) * 0.55f, 0.03f, sinf(a0) * 0.55f}, i1 = base + V3{cosf(a1) * 0.55f, 0.03f, sinf(a1) * 0.55f}, o0 = base + V3{cosf(a0) * 0.75f, 0.03f, sinf(a0) * 0.75f}, o1 = base + V3{cosf(a1) * 0.75f, 0.03f, sinf(a1) * 0.75f};
        fx_tri(i0, i1, o1, c, 0.35f); fx_tri(i0, o1, o0, c, 0.35f);
    }
    const int dense = card ? 2 : 1; // the cards are small, so they get a little more of everything
    switch (kind) {
    case 1: for (int i = 0; i < 48 * dense; i++) { // a column of fire: tongues rise, narrow and redden as they go
        const float ph = fmodf(t * (0.9f + hsh(i, 1) * 0.6f) + hsh(i, 2), 1), a = hsh(i, 3) * TAU + t * 0.6f, rad = (0.32f + 0.12f * hsh(i, 4)) * (1 - ph * 0.6f);
        const V3 p = base + V3{cosf(a) * rad, ph * tall * 1.15f, sinf(a) * rad};
        blob(p, (0.11f - ph * 0.07f) * (1 + 0.3f * hsh(i, 5)), mix(V3{3, 2.2f, 0.6f}, V3{2.4f, 0.4f, 0.08f}, ph), (1 - ph) * 0.8f); } break;
    case 2: // frost: crystals turning round you, snow drifting, spikes at your feet
        for (int k = 0; k < 6; k++) { const float a = TAU * k / 6 + t * 0.4f; streak(base + V3{cosf(a) * 0.5f, 0.05f, sinf(a) * 0.5f}, base + V3{cosf(a) * 0.62f, 0.5f, sinf(a) * 0.62f}, 0.035f, {0.8f, 1.1f, 1.7f}, 0.8f); }
        for (int k = 0; k < 5; k++) { const float a = TAU * k / 5 - t * 0.7f; const V3 c = base + V3{cosf(a) * 0.62f, tall * 0.6f + 0.15f * sinf(t * 1.3f + k), sinf(a) * 0.62f}; fx_tri(c + u * 0.12f, c + r * 0.05f, c - u * 0.12f, {0.9f, 1.3f, 1.9f}, 0.8f); fx_tri(c + u * 0.12f, c - r * 0.05f, c - u * 0.12f, {0.7f, 1.0f, 1.6f}, 0.8f); }
        for (int i = 0; i < 30 * dense; i++) { const float ph = fmodf(t * 0.25f + hsh(i, 1), 1), a = hsh(i, 2) * TAU + ph * 2; blob(base + V3{cosf(a) * (0.3f + hsh(i, 3) * 0.5f), tall + 0.4f - ph * (tall + 0.4f), sinf(a) * (0.3f + hsh(i, 3) * 0.5f)}, 0.025f, {1.2f, 1.5f, 2}, 0.9f * sinf(ph * PI)); }
        break;
    case 3: // a halo, with motes running round it
        ring_at(head + V3{0, 0.32f + 0.03f * sinf(t * 2), 0}, 0.22f, 0.028f, {2.8f, 2.2f, 0.8f}, 0.95f, 20);
        for (int k = 0; k < 8; k++) { const float a = t * 2 + TAU * k / 8; blob(head + V3{cosf(a) * 0.22f, 0.32f + 0.03f * sinf(t * 2), sinf(a) * 0.22f}, 0.03f, {3, 2.8f, 2}, 0.9f); }
        for (int i = 0; i < 10 * dense; i++) { const float ph = fmodf(t * 0.4f + hsh(i, 1), 1); blob(head + V3{(hsh(i, 2) - 0.5f) * 0.6f, 0.3f - ph * 1.4f, (hsh(i, 3) - 0.5f) * 0.6f}, 0.02f, {2.6f, 2, 0.8f}, sinf(ph * PI)); }
        break;
    case 4: // a crown of gold blocks, twinkling
        for (int k = 0; k < 5; k++) { const float a = TAU * k / 5 + t * 0.8f; const V3 p = head + V3{cosf(a) * 0.17f, 0.26f + 0.02f * sinf(t * 3 + k), sinf(a) * 0.17f}; blob(p, 0.055f, {2.4f, 1.7f, 0.4f}, 1); blob(p + u * 0.03f, 0.025f, {3, 3, 2.4f}, 0.8f); }
        for (int i = 0; i < 12 * dense; i++) { const float tw = sinf(t * 5 + hsh(i, 1) * 9); if (tw > 0.5f) blob(head + V3{(hsh(i, 2) - 0.5f) * 0.7f, 0.1f + hsh(i, 3) * 0.5f, (hsh(i, 4) - 0.5f) * 0.7f}, 0.035f * tw, {3, 2.6f, 1.4f}, tw); }
        break;
    case 5: for (int k = 0; k < 3; k++) for (int q = 0; q < 10; q++) { // three of your colour's blocks circling you, with long tails
        const float a = t * 2.2f + TAU * k / 3 - q * 0.09f, y = 0.9f + 0.25f * sinf(t * 1.7f + k * 2 - q * 0.06f); const V3 p = base + V3{cosf(a) * 0.75f, y, sinf(a) * 0.75f};
        if (q == 0) blob(p, 0.08f, bright_of(own) * 2.2f, 1); else blob(p, 0.05f * (1 - q / 10.f), bright_of(own) * 1.6f, 0.6f * (1 - q / 10.f)); } break;
    case 6: // storm: a crackling ring at your feet and bolts crawling down you
        ring_at(base + V3{0, 0.05f, 0}, 0.6f + 0.05f * sinf(t * 30), 0.02f, {1.4f, 1.9f, 3.4f}, 0.7f);
        for (int b = 0; b < 2; b++) if (fmodf(t * 7 + b * 0.5f, 1) < 0.4f) { V3 p = base + V3{0, tall + 0.3f, 0}; for (int k = 0; k < 6; k++) { const V3 q = p + V3{sinf(t * 31 + k * 7 + b * 3) * 0.35f, -tall * 0.2f, cosf(t * 23 + k * 5 + b) * 0.35f}; streak(p, q, 0.022f, {1.4f, 1.9f, 3.4f}, 0.95f); p = q; } }
        for (int i = 0; i < 16 * dense; i++) { const float a = t * 3 + hsh(i, 1) * TAU; blob(base + V3{cosf(a) * 0.5f, hsh(i, 2) * tall, sinf(a) * 0.5f}, 0.02f, {1.6f, 2.2f, 3.4f}, hsh(i, 3) > 0.5f ? 1.f : 0.3f); }
        break;
    case 7: for (int i = 0; i < 14 * dense; i++) { const float ph = fmodf(t * 0.5f + hsh(i, 1), 1); blob(base + V3{(hsh(i, 2) - 0.5f) * 0.6f, ph * tall, (hsh(i, 3) - 0.5f) * 0.6f}, 0.03f, {2.2f, 0.8f, 2.4f}, sinf(ph * PI) * 0.7f); } break; // embers through the smoke
    case 8: for (int i = 0; i < 70 * dense; i++) { // a little galaxy round your waist: two arms, turning, twinkling
        const float arm = float(i % 2) * PI, d = hsh(i, 1), a = arm + d * 5 + t * 0.9f, rad = 0.15f + d * 0.65f;
        const V3 p = base + V3{0, tall * 0.55f, 0} + side * (cosf(a) * rad) + back * (sinf(a) * rad * 0.5f) + V3{0, sinf(a) * rad * 0.3f, 0};
        const float tw = 0.5f + 0.5f * sinf(t * 6 + i);
        blob(p, 0.018f + 0.02f * tw, i % 5 == 0 ? V3{2.6f, 2.0f, 0.8f} : V3{2.2f, 2.3f, 2.8f}, 0.4f + 0.6f * tw); } break;
    case 9: for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 7; k++) { // wings: feathers of light that beat slowly, with light running out along them
        const float flap = 0.35f * sinf(t * 2.6f), a = 0.25f + k * 0.2f + flap, len_ = 0.95f - k * 0.07f;
        const V3 root = base + V3{0, tall * 0.78f, 0} + back * 0.18f + side * (s * 0.1f), dir = norm(side * (s * cosf(a)) + V3{0, sinf(a) * 0.9f + 0.25f, 0} + back * 0.35f);
        streak(root, root + dir * len_, 0.05f - k * 0.004f, {1.2f, 0.4f, 2.6f}, 0.75f);
        const float run = fmodf(t * 1.4f + k * 0.13f + (s > 0 ? 0.5f : 0), 1); blob(root + dir * (len_ * run), 0.04f, {2.4f, 1.4f, 3}, sinf(run * PI)); } break;
    }
}
// Finishers: what's left of someone for a moment, shaped by whoever beat them. age goes 0 to 1.
static void finisher_burst(int k, V3 at, float age, V3 own) {
    const V3 r = col(g.cam_b, 0), u = col(g.cam_b, 1), c = bright_of(own) * 2;
    const float e = 1 - powf(1 - clampf(age, 0, 1), 3), fade_ = 1 - clampf(age, 0, 1);
    auto blob = [&](V3 p, float s, V3 col_, float a) { fx_quad(p, r * s, u * s, col_, a); };
    blob(at, 0.5f * (1 - age) + 0.05f, {3, 3, 3}, fade_ * fade_); // the flash it starts with
    switch (k) {
    case 0: for (int i = 0; i < 26; i++) { const V3 d = norm(V3{hsh(i, 1) - 0.5f, hsh(i, 2) - 0.3f, hsh(i, 3) - 0.5f}); const V3 p = at + d * (e * 1.4f), x = norm(cross(d, u)) * 0.09f; fx_tri(p + d * 0.16f, p + x, p - x, i % 3 ? c : V3{3, 3, 3}, fade_); } break; // shards
    case 1: for (int ring_ = 0; ring_ < 3; ring_++) for (int q = 0; q < 28; q++) { const float a0 = TAU * q / 28, a1 = TAU * (q + 1) / 28, rad = e * (0.6f + ring_ * 0.45f); const V3 col_ = bright_of(PAINTS[(q + ring_ * 4) % PAINT_COUNT]) * 2; streak(at + (r * cosf(a0) + u * sinf(a0)) * rad, at + (r * cosf(a1) + u * sinf(a1)) * rad, 0.04f, col_, fade_); } break; // burst
    case 2: { const V3 gold{2.8f, 2.0f, 0.6f}; for (int q = 0; q < 32; q++) { const float a0 = TAU * q / 32, a1 = TAU * (q + 1) / 32; streak(at + (r * cosf(a0) + u * sinf(a0)) * 0.9f * e, at + (r * cosf(a1) + u * sinf(a1)) * 0.9f * e, 0.045f, gold, fade_); }
        for (int q = 0; q < 12; q++) { const float a = TAU * q / 12; streak(at + (r * cosf(a) + u * sinf(a)) * 0.72f * e, at + (r * cosf(a) + u * sinf(a)) * 0.86f * e, q % 3 ? 0.02f : 0.04f, gold, fade_); }
        const float h1 = -age * 9, h2 = -age * 2.2f; streak(at, at + (r * sinf(h1) + u * cosf(h1)) * 0.75f * e, 0.035f, {3, 3, 3}, fade_); streak(at, at + (r * sinf(h2) + u * cosf(h2)) * 0.5f * e, 0.05f, gold, fade_); break; } // stopwatch, hands running backwards
    case 3: for (int i = 0; i < 24; i++) { const float a = i * 0.5f - age * 8, rad = (1 - e) * 1.2f + 0.1f; blob(at + (r * cosf(a) + u * sinf(a)) * rad, 0.05f, i % 2 ? c : V3{3, 2.4f, 1}, fade_); } break; // rewound: spiralling back in
    case 4: for (int i = 0; i < 44; i++) { const V3 p = at + V3{(hsh(i, 1) - 0.5f) * 2.4f * e, (hsh(i, 2) * 1.6f - age * age * 1.8f) * e, (hsh(i, 3) - 0.5f) * 2.4f * e}; const float a = t_noise(i, age); const V3 x = (r * cosf(a) + u * sinf(a)) * 0.05f, y = (u * cosf(a) - r * sinf(a)) * 0.025f; const V3 col_ = bright_of(PAINTS[i % PAINT_COUNT]) * 2; fx_tri(p - x - y, p + x - y, p + x + y, col_, fade_); fx_tri(p - x - y, p + x + y, p - x + y, col_, fade_); } break; // confetti
    case 5: for (int b = 0; b < 3; b++) { V3 p = at + V3{(hsh(b, 1) - 0.5f) * 1.2f, 3.2f, (hsh(b, 2) - 0.5f) * 1.2f}; for (int s = 1; s <= 7; s++) { const V3 q = mix(p, at, 1.f / (8 - s)) + V3{(hsh(b * 9 + s, 3) - 0.5f) * 0.5f, 0, (hsh(b * 9 + s, 4) - 0.5f) * 0.5f} * (s < 7 ? 1.f : 0.f); streak(p, q, 0.05f, {1.6f, 2.0f, 3.4f}, fade_); p = q; } } break; // lightning
    case 6: for (int i = 0; i < 22; i++) { const V3 d = norm(V3{hsh(i, 1) - 0.5f, hsh(i, 2) - 0.5f, hsh(i, 3) - 0.5f}); streak(at + d * (1.6f * (1 - e) + 0.15f), at + d * (1.6f * (1 - e) + 0.5f), 0.03f, c, fade_); } blob(at, 0.3f * e, c, fade_); break; // implode
    case 7: for (int i = 0; i < 18; i++) { const V3 d = norm(V3{hsh(i, 1) - 0.5f, hsh(i, 2) * 0.6f - 0.3f, hsh(i, 3) - 0.5f}); blob(at + d * (e * 1.1f * (0.4f + hsh(i, 4))), 0.06f + 0.12f * hsh(i, 5), {0.25f, 0.12f, 0.6f}, fade_); } break; // ink
    case 8: for (int i = 0; i < 40; i++) { const float a = i * 0.45f + age * 6, y = i * 0.05f * e - 0.9f; for (int s = 0; s < 2; s++) blob(at + V3{cosf(a + s * PI) * 0.5f, y, sinf(a + s * PI) * 0.5f}, 0.04f, s ? c : V3{3, 3, 3}, fade_); } break; // spiral
    case 9: for (int i = 0; i < 20; i++) { const V3 p = at + V3{(hsh(i, 1) - 0.5f) * 1.4f * e, (hsh(i, 2) * 1.8f - age * age * 2.4f) * e + 0.2f, (hsh(i, 3) - 0.5f) * 1.4f * e}; blob(p, 0.07f, {3, 2.2f, 0.5f}, fade_); blob(p + u * 0.02f, 0.03f, {3, 3, 2.6f}, fade_); } break; // jackpot
    }
}
static void auras_draw() {
    if ((g.state == MENU || g.state == OVER) && !in_shop() && save.aura && (g.state == MENU || g.w.winner == ME)) { static float acc = 0; aura_emit(stage.at, TALL, save.aura, PAINTS[save.paint], g.frame_dt, acc); aura_draw(stage.at, (arena.drop ? 0 : PI) + stage.turn, TALL, save.aura, PAINTS[save.paint], 0); } // yours, in the menus
    for (int i = 0; i < PLAYERS; i++) { const Player& p = g.w.pl[i]; if (p.alive && p.aura && !p.cloaked() && !(i == ME && me_alive())) aura_draw(where(i), p.yaw, p.tall(), p.aura, tint(i), i * 1.7f); } }
static void effects_draw() { // between the solid world and your hands
    auras_draw();
    for (auto& b : bursts) finisher_burst(b.k, b.at, b.t / BURST, b.own);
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
