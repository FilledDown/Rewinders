// Drawing what speed looks like. Comes after the animations, because fists leave trails.
#pragma once
static void effects_draw() { // between the solid world and your hands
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
        if (t.heat < 0.03f) return;
        for (int k = 0; k + 1 < t.n; k++) {
            float a = t.heat * (1 - float(k) / SWOOSH) * 0.5f, b = t.heat * (1 - float(k + 1) / SWOOSH) * 0.5f, far_ = len(t.p[k] - t.p[k + 1]);
            if (far_ < 0.004f || far_ > 1.5f) continue;
            V3 p = t.p[k], q = t.p[k + 1]; if (m) { p = apply(*m, p); q = apply(*m, q); }
            V3 s = norm(cross(q - p, p - g.cam)) * w;
            fx_tri(p - s * (1 - k / 9.f), p + s * (1 - k / 9.f), q + s * (0.9f - k / 9.f), c, a); fx_tri(p - s * (1 - k / 9.f), q + s * (0.9f - k / 9.f), q - s * (0.9f - k / 9.f), c, b);
        }
    };
    for (int i = 0; i < PLAYERS; i++) if (g.w.pl[i].alive && !g.w.pl[i].cloaked()) for (auto& t : figures[i].trail) if (i == ME && me_alive()) { M4 m = eyes(); swoosh(hand_state.trail[&t - figures[i].trail], bright(i) * 1.2f, 0.05f, &m); } else swoosh(t, bright(i) * 1.6f, 0.09f, nullptr);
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
