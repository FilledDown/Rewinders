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
