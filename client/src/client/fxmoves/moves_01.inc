// Bug Bite: duas mandíbulas de quitina se abrem diante do alvo e fecham com estalo, espirrando seiva verde
void fxMv_bug_bite(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF hit(B.x - dir.x * sc.halfB * 0.3f, B.y - dir.y * sc.halfB * 0.3f);
    const Color outline = rgb(30, 42, 12), shellC = rgb(92, 128, 34), edge = rgb(200, 235, 90);
    const float snap = 330.f;
    const float R = 16.f * k;

    float opening;
    if (t < 200.f) opening = easeOut(t / 200.f);
    else if (t < snap) opening = 1.f - easeIn((t - 200.f) / (snap - 200.f));
    else opening = 0.f;
    const float vis = clamp01(t / 80.f) * clamp01((snap + 300.f - t) / 220.f);

    auto bez = [](const PointF& p0, const PointF& p1, const PointF& p2, float u) {
        float a = 1.f - u;
        return PointF(p0.x * a * a + p1.x * 2.f * a * u + p2.x * u * u, p0.y * a * a + p1.y * 2.f * a * u + p2.y * u * u);
    };
    const PointF pivot(hit.x - dir.x * R, hit.y - dir.y * R);
    if (vis > 0.f) {
        for (int s = -1; s <= 1; s += 2) {
            PointF root(pivot.x + perp.x * s * 4.f * k, pivot.y + perp.y * s * 4.f * k);
            PointF tipClosed(hit.x + dir.x * R * 0.25f + perp.x * s * 1.f * k, hit.y + dir.y * R * 0.25f + perp.y * s * 1.f * k);
            PointF tipOpen(pivot.x + dir.x * R * 0.9f + perp.x * s * R * 1.3f, pivot.y + dir.y * R * 0.9f + perp.y * s * R * 1.3f);
            PointF tip = lerp(tipClosed, tipOpen, opening);
            PointF ctrl(lerp(root, tip, 0.5f).x + perp.x * s * R * 0.7f, lerp(root, tip, 0.5f).y + perp.y * s * R * 0.7f);
            PointF prev = root;
            for (int i = 1; i <= 7; ++i) {
                float u = i / 7.f;
                PointF p = bez(root, ctrl, tip, u);
                float w = (7.f - 5.5f * u) * k;
                cv.line(prev, p, w + 2.f * k, outline, 0.85f * vis, false);
                cv.line(prev, p, w, shellC, 0.95f * vis, false);
                cv.line(prev, p, w * 0.3f, edge, 0.6f * vis, true);
                prev = p;
            }
            cv.glow(tip, 3.f * k, edge, 0.7f * vis);
        }
    }

    float a = t - snap;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 70.f) {
            cv.glow(hit, 22.f * k, edge, 0.6f * (1.f - a / 70.f));
            cv.glow(hit, 8.f * k, rgb(250, 255, 210), 1.f - a / 70.f);
        }
        cv.ring(hit, (6.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, shellC, 0.8f * (1.f - v), 0.6f);
        for (int s = -1; s <= 1; s += 2) {
            PointF mk(hit.x + perp.x * s * 5.f * k, hit.y + perp.y * s * 5.f * k);
            cv.shade(mk, 3.5f * k, 2.f * k, outline, 0.6f * clamp01((dur - t) / 250.f));
        }
        burst(cv, Mat::Bug, fx.color, hit, fx.seed + 3u, a, 9, 520.f, 0.11f, 1.8f, 0.5f, feetB.y);
        cv.sparks(hit, fx.seed + 7u, 5, a, 300.f, 0.1f, edge, 0.5f);
        cv.light(hit, edge, (int)(4 * (1.f - v)));
    }
    groundMark(cv, Mat::Bug, feetB, 9.f * k, clamp01((t - snap) / 120.f) * clamp01((dur - t) / 300.f), fx.seed);
}

// Bug Buzz: asas vibram em quem usa e soltam arcos sonoros ondulados que zumbem até o alvo e fazem ele tremer
void fxMv_bug_buzz(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const Color buzz = mix(fx.color, rgb(230, 255, 120), 0.35f), deep = rgb(50, 80, 18);
    const float travel = std::max(260.f, L / k * 3.5f);

    // asas vibrando
    float wingA = clamp01(t / 80.f) * clamp01((700.f - t) / 200.f);
    for (int s = -1; s <= 1; s += 2) {
        float flap = std::sin(t * 0.8f + s) * 0.35f;
        PointF wc(A.x + s * 10.f * k, A.y - sc.halfA * 0.35f);
        cv.disc(wc, 10.f * k, 4.6f * k, -s * (0.5f + flap), deep, 0.3f * wingA, false);
        cv.disc(wc, 9.f * k, 4.f * k, -s * (0.5f + flap), rgb(205, 240, 150), 0.4f * wingA, true);
    }
    if (t < 650.f) cv.glow(A, 14.f * k, buzz, 0.25f * wingA * (0.6f + 0.4f * std::sin(t * 0.9f)));

    // arcos sonoros
    for (int w = 0; w < 6; ++w) {
        float a = t - w * 90.f;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        PointF c = lerp(A, B, u);
        float r = (6.f + 12.f * u) * k;
        float fade = clamp01(u * 6.f) * (0.5f + 0.5f * (1.f - u));
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float ang = -0.85f + 1.7f * i / 8.f;
            float rr = r * (1.f + 0.08f * std::sin(i * 2.4f + t * 0.07f));
            arc.emplace_back(c.x + std::cos(base + ang) * rr - dir.x * r, c.y + std::sin(base + ang) * rr - dir.y * r);
        }
        cv.polyline(arc, 4.6f * k, deep, 0.4f * fade, false);
        cv.polyline(arc, 2.8f * k, buzz, 0.9f * fade);
    }

    // alvo tremendo
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / (dur - travel));
        float env = 1.f - v;
        if (h < 60.f) cv.glow(B, 22.f * k, buzz, 0.6f * (1.f - h / 60.f));
        for (int r = 0; r < 3; ++r) {
            float rv = clamp01((h - r * 110.f) / 380.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            cv.ring(B, (6.f + 22.f * rv) * k, 2.6f * k, buzz, 0.7f * (1.f - rv), 0.75f, 0.06f, t * 0.05f);
        }
        for (int s = -1; s <= 1; s += 2) {
            std::vector<PointF> zz;
            for (int i = 0; i < 5; ++i) {
                float yy = B.y - sc.halfB * 0.6f + i * sc.halfB * 0.3f;
                float xx = B.x + s * (sc.halfB * 0.9f + ((i + (int)(t / 40.f)) % 2 ? 3.f : -3.f) * k);
                zz.emplace_back(xx, yy);
            }
            cv.polyline(zz, 2.6f * k, buzz, 0.8f * env);
        }
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 11u, h, 6, 420.f, 0.08f, 1.4f, 0.5f);
        cv.light(B, buzz, (int)(3 * env));
    }
}

// Fell Stinger: um ferrão escuro de ponta avermelhada recua e crava no alvo, com brilho de golpe fatal na ponta
void fxMv_fell_stinger(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF hit(B.x - dir.x * sc.halfB * 0.2f, B.y - dir.y * sc.halfB * 0.2f);
    const float Ls = 26.f * k;
    const float strike = 280.f;
    const PointF back(A.x + dir.x * 4.f * k, A.y + dir.y * 4.f * k);

    float pos;
    if (t < 180.f) pos = -0.15f * easeOut(t / 180.f);
    else if (t < strike) pos = -0.15f + 1.15f * easeIn((t - 180.f) / (strike - 180.f));
    else if (t < 480.f) pos = 1.f;
    else pos = 1.f - 0.5f * easeOut((t - 480.f) / 200.f);
    const float vis = clamp01(t / 90.f) * clamp01((700.f - t) / 160.f);
    PointF tip = lerp(back, hit, pos);
    PointF tail(tip.x - dir.x * Ls, tip.y - dir.y * Ls);
    if (vis > 0.f) {
        if (t > 180.f && t < strike + 60.f) {
            float f = clamp01(1.f - (t - strike) / 60.f);
            cv.taper({ tail, PointF(tail.x - dir.x * 18.f * k, tail.y - dir.y * 18.f * k) }, 6.f * k, 1.f * k, rgb(160, 60, 70), 0.35f * f, true);
        }
        for (int i = 0; i < 6; ++i) {
            float u0 = i / 6.f, u1 = (i + 1) / 6.f;
            PointF p0 = lerp(tail, tip, u0), p1 = lerp(tail, tip, u1);
            float w = (7.5f - 6.5f * u0) * k;
            Color body = mix(rgb(110, 70, 40), rgb(190, 40, 60), u1);
            cv.line(p0, p1, w + 2.4f * k, rgb(35, 20, 15), 0.9f * vis, false);
            cv.line(p0, p1, w, body, vis, false);
        }
        cv.line(PointF(tail.x + perp.x * 1.5f * k, tail.y + perp.y * 1.5f * k),
                PointF(tip.x + perp.x * 0.4f * k - dir.x * 3.f * k, tip.y + perp.y * 0.4f * k - dir.y * 3.f * k),
                1.4f * k, rgb(255, 220, 200), 0.55f * vis, true);
        cv.disc(tail, 5.f * k, 4.f * k, std::atan2(dir.y, dir.x), rgb(70, 45, 25), vis, false);
    }

    float a = t - strike;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        if (a < 70.f) {
            cv.glow(hit, 20.f * k, rgb(255, 90, 90), 0.55f * (1.f - a / 70.f));
            cv.glow(hit, 6.f * k, WHITE, 1.f - a / 70.f);
        }
        // brilho em cruz de golpe fatal
        float g = bump(clamp01(a / 320.f));
        for (int r = 0; r < 4; ++r) {
            float ang = r * PI * 0.5f + PI * 0.25f * (r % 2) + 0.3f;
            float len = (r % 2 ? 9.f : 16.f) * k * g;
            PointF e(hit.x + std::cos(ang) * len, hit.y + std::sin(ang) * len);
            cv.taper({ hit, e }, 3.f * k, 0.3f * k, rgb(255, 80, 100), 0.9f * g);
        }
        cv.ring(hit, (5.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, rgb(200, 50, 70), 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Bug, fx.color, hit, fx.seed + 5u, a, 7, 480.f, 0.1f, 1.6f, 0.5f, feetB.y);
        cv.light(hit, rgb(255, 80, 90), (int)(4 * (1.f - v)));
    }
    groundMark(cv, Mat::Bug, feetB, 7.f * k, clamp01((t - strike) / 120.f) * clamp01((dur - t) / 250.f), fx.seed);
}

// First Impression: quem usa surge num relance e o alvo leva um estouro em estrela verde-amarela de susto com onda de choque
void fxMv_first_impression(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float hitT = 100.f;
    const Color hot = rgb(235, 255, 90), deep = rgb(45, 90, 15);

    // relance: linhas de velocidade brutais
    if (t < hitT + 140.f) {
        float head = clamp01(t / hitT);
        float fade = clamp01(1.f - (t - hitT) / 140.f);
        PointF front = lerp(A, B, head);
        for (int i = 0; i < 9; ++i) {
            float lane = srnd(fx.seed, i, 2) * std::max(sc.halfA, 10.f * k);
            float len = (0.5f + 0.4f * rnd(fx.seed, i, 3)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 3.4f * k, 0.3f * k, deep, 0.5f * fade, false);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, hot, 0.9f * fade);
        }
    }

    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        float env = clamp01((dur - t) / 250.f);
        if (a < 90.f) {
            cv.glow(B, 40.f * k, hot, 0.6f * (1.f - a / 90.f));
            cv.glow(B, 14.f * k, WHITE, 1.f - a / 90.f);
        }
        // estrela de pontas alternadas
        float grow = easeOut(clamp01(a / 120.f));
        float starA = clamp01(1.f - (a - 120.f) / 300.f);
        for (int i = 0; i < 12; ++i) {
            float ang = i / 12.f * 2.f * PI + 0.2f;
            float len = (i % 2 ? 14.f : 26.f) * k * grow * (0.85f + 0.3f * rnd(fx.seed, i, 6));
            PointF e(B.x + std::cos(ang) * len, B.y + std::sin(ang) * len * 0.85f);
            cv.taper({ B, e }, 8.f * k, 0.5f * k, deep, 0.6f * starA, false);
            cv.taper({ B, e }, 5.5f * k, 0.4f * k, hot, starA);
        }
        cv.ring(B, (8.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, hot, 0.8f * (1.f - v), 0.7f);
        cv.ring(feetB, (6.f + 30.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, deep, 0.6f * (1.f - v), 0.45f, 0.f, 0.f, false);
        // tracinhos de espanto pulsando em volta
        if (a > 150.f) {
            float p = clamp01((a - 150.f) / 450.f);
            for (int i = 0; i < 6; ++i) {
                float ang = i / 6.f * 2.f * PI + 0.5f;
                float r0 = (sc.halfB + 8.f * k) * (1.f + 0.1f * std::sin(t * 0.04f));
                PointF p0(B.x + std::cos(ang) * r0, B.y + std::sin(ang) * r0 * 0.8f);
                PointF p1(B.x + std::cos(ang) * (r0 + 7.f * k), B.y + std::sin(ang) * (r0 + 7.f * k) * 0.8f);
                cv.line(p0, p1, 2.6f * k, hot, 0.8f * bump(p) * env);
            }
        }
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((a - (i % 2) * 30.f) / 600.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (5.f + 18.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 6.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, rgb(190, 180, 150), 0.5f * bump(u), false);
        }
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 9u, a, 10, 520.f, 0.13f, 1.8f, 0.45f, feetB.y);
        cv.light(B, hot, (int)(6 * (1.f - v)));
    }
}

// Fury Cutter: três cortes em foice sobre o alvo, cada um maior e mais brilhante que o anterior
void fxMv_fury_cutter(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color deep = rgb(40, 70, 15);
    for (int s = 0; s < 3; ++s) {
        float a = t - s * 220.f;
        if (a < 0.f || a > 420.f) continue;
        float scale = 1.f + 0.28f * s;
        Color fill = mix(fx.color, rgb(240, 255, 140), 0.25f * s);
        float R = (14.f + 3.f * s) * k * scale;
        float tilt = srnd(fx.seed, s, 1) * 0.8f + (s % 2 ? 2.4f : 0.f);
        float a0 = tilt - 1.1f, a1 = tilt + 1.1f;
        float sweep = easeOut(clamp01(a / 90.f));
        float fade = clamp01(1.f - (a - 90.f) / 280.f);
        auto at = [&](float u) {
            float ang = a0 + (a1 - a0) * u;
            return PointF(B.x + std::cos(ang) * R, B.y + std::sin(ang) * R * 0.7f);
        };
        std::vector<PointF> pts;
        for (int i = 0; i <= 9; ++i)
            pts.push_back(at(sweep * (1.f - i / 9.f)));
        cv.taper(pts, 8.f * k * scale, 1.f * k, deep, 0.6f * fade, false);
        cv.taper(pts, 6.f * k * scale, 0.8f * k, fill, fade);
        cv.taper(pts, 2.4f * k * scale, 0.3f * k, rgb(250, 255, 220), 0.9f * fade);
        if (a > 90.f) {
            PointF tip = at(1.f);
            float h = a - 90.f;
            if (h < 60.f) cv.glow(B, (14.f + 6.f * s) * k, fill, 0.5f * (1.f - h / 60.f));
            cv.sparks(tip, fx.seed + s * 17u, 4 + s, h, 260.f, 0.12f, fill, 0.4f);
        }
        cv.light(B, fill, (int)((2 + s) * fade));
    }
    float last = t - 530.f;
    if (last >= 0.f) {
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 31u, last, 8, 480.f, 0.11f, 1.6f, 0.5f, feetB.y);
        cv.ring(B, (8.f + 26.f * easeOut(clamp01(last / 400.f))) * k, 2.6f * k, fx.color, 0.7f * (1.f - clamp01(last / 400.f)), 0.6f);
    }
}

// Infestation: um enxame de insetos voa até o alvo e fica girando em volta dele, deixando visgo nos pés (lentidão)
void fxMv_infestation(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = std::max(300.f, L / k * 3.f);
    const float env = clamp01((dur - t) / 300.f);

    // visgo e névoa escura do enxame
    float stick = clamp01((t - travel) / 200.f) * env;
    groundMark(cv, Mat::Bug, feetB, 14.f * k, stick, fx.seed);
    for (int i = 0; i < 5; ++i) {
        float ang = i / 5.f * 2.f * PI + 0.4f;
        PointF g(feetB.x + std::cos(ang) * 11.f * k, feetB.y + std::sin(ang) * 4.f * k);
        cv.line(g, PointF(B.x + std::cos(ang) * 5.f * k, B.y + sc.halfB * 0.4f), 1.6f * k, rgb(170, 190, 120), 0.5f * stick, false);
    }
    cv.cloud(B, (sc.halfB + 10.f * k), t * 0.002f, 0, rgb(40, 50, 25), 0.25f * stick, false);

    const int n = 14;
    auto posAt = [&](int i, float ms) {
        float s = i * 25.f;
        float a = ms - s;
        float orbR = (10.f + 10.f * rnd(fx.seed, i, 2)) * k;
        float spd = (0.006f + 0.004f * rnd(fx.seed, i, 3)) * (i % 2 ? 1.f : -1.f);
        float ph = rnd(fx.seed, i, 4) * 2.f * PI;
        if (a < travel) {
            float u = clamp01(a / travel);
            PointF p = lerp(PointF(A.x + srnd(fx.seed, i, 5) * 6.f * k, A.y + srnd(fx.seed, i, 6) * 6.f * k), B, easeOut(u));
            float wob = std::sin(u * 9.f + i) * 6.f * k * (1.f - u);
            // entra já na órbita
            float ang = ph;
            PointF o(std::cos(ang) * orbR * u, std::sin(ang) * orbR * 0.6f * u);
            return PointF(p.x + perp.x * wob + o.x, p.y + perp.y * wob + o.y);
        }
        float ang = ph + (a - travel) * spd;
        float bob = std::sin((a - travel) * 0.02f + i) * 3.f * k;
        return PointF(B.x + std::cos(ang) * orbR, B.y + std::sin(ang) * orbR * 0.6f + bob - sc.halfB * 0.1f);
    };
    for (int i = 0; i < n; ++i) {
        float a = t - i * 25.f;
        if (a < 0.f) continue;
        float al = clamp01(a / 60.f) * env;
        PointF p = posAt(i, t), q = posAt(i, t - 18.f);
        float head = std::atan2(p.y - q.y, p.x - q.x);
        float flap = std::fabs(std::sin(t * 0.9f + i * 1.7f));
        cv.shade(PointF(p.x, p.y + 1.f * k), 3.f * k, 2.f * k, rgb(20, 25, 10), 0.4f * al);
        cv.disc(p, 2.6f * k, 1.6f * k, head, rgb(45, 60, 18), al, false);
        for (int s = -1; s <= 1; s += 2) {
            PointF wp(p.x + std::cos(head + s * 1.6f) * 2.f * k, p.y + std::sin(head + s * 1.6f) * 2.f * k - 1.f * k);
            cv.disc(wp, 2.4f * k * flap + 0.3f * k, 1.2f * k, head + s * 1.3f, rgb(220, 240, 190), 0.55f * al, true);
        }
    }
    cv.light(B, fx.color, (int)(2 * stick));
}

// Lunge: quem usa avança num bote verde, o choque empurra o alvo e partículas apagadas caem dele (ataque reduzido)
void fxMv_lunge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float charge = 160.f, dash = 110.f, hitT = charge + dash;
    const Color green = mix(fx.color, rgb(160, 230, 60), 0.3f), deep = rgb(40, 80, 15);

    if (t < charge + 40.f) {
        float u = clamp01(t / charge);
        cv.glow(A, (10.f + 8.f * u) * k, green, 0.45f * u);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + t * 0.01f;
            float r = (20.f - 14.f * u) * k;
            cv.glow(PointF(A.x + std::cos(ang) * r, A.y + std::sin(ang) * r * 0.7f), 2.5f * k, green, 0.8f * (1.f - u * 0.5f));
        }
    }
    if (t > charge && t < hitT + 180.f) {
        float head = clamp01((t - charge) / dash);
        float fade = clamp01(1.f - (t - hitT) / 180.f);
        auto at = [&](float ms) { return lerp(A, B, clamp01((ms - charge) / dash) * 0.85f); };
        comet(cv, trailPath(at, t, 14.f, 8), 18.f * k, deep, green, rgb(230, 255, 170), 0.85f * fade);
        PointF p = at(t);
        cv.disc(p, 10.f * k, 7.f * k, std::atan2(dir.y, dir.x), green, 0.35f * fade, true);
        (void)head;
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.4f);
        if (a < 70.f) {
            cv.glow(hit, 24.f * k, green, 0.6f * (1.f - a / 70.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - a / 70.f);
        }
        // arcos de pressão empurrando para a frente
        for (int r = 0; r < 3; ++r) {
            float rv = clamp01((a - r * 50.f) / 350.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            std::vector<PointF> arc;
            float base = std::atan2(dir.y, dir.x);
            float rr = (8.f + 16.f * easeOut(rv)) * k;
            PointF c(hit.x + dir.x * rv * 10.f * k, hit.y + dir.y * rv * 10.f * k);
            for (int i = 0; i <= 8; ++i) {
                float ang = base - 1.f + 2.f * i / 8.f;
                arc.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * 0.8f);
            }
            cv.polyline(arc, 4.f * k, deep, 0.4f * (1.f - rv), false);
            cv.polyline(arc, 2.6f * k, green, 0.85f * (1.f - rv));
        }
        burst(cv, Mat::Bug, fx.color, hit, fx.seed + 4u, a, 8, 500.f, 0.11f, 1.7f, 0.5f, feetB.y);
        // partículas apagadas descendo do alvo
        float env = clamp01((dur - t) / 250.f);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((a - 100.f - i * 40.f) / 450.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 8) * sc.halfB * 0.8f, B.y - sc.halfB * 0.7f + u * sc.halfB * 1.5f);
            cv.line(PointF(p.x, p.y - 5.f * k), p, 2.6f * k, rgb(110, 120, 90), 0.7f * bump(u) * env, false);
            cv.glow(p, 2.5f * k, rgb(150, 170, 100), 0.6f * bump(u) * env);
        }
        cv.shade(B, sc.halfB * 0.9f, sc.halfB, rgb(30, 35, 25), 0.2f * bump(clamp01(a / 600.f)));
        cv.light(hit, green, (int)(4 * (1.f - v)));
    }
}

// Megahorn: um chifre enorme cor de marfim se forma, avança com tudo e estoura no alvo rachando o chão
void fxMv_megahorn(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.7f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    const float wind = 260.f, rush = 120.f, hitT = wind + rush;
    const float Lh = 34.f * k;
    const float ang = std::atan2(dir.y, dir.x);
    const Color ivory = rgb(232, 220, 170), outline = rgb(70, 60, 30), aura = mix(fx.color, rgb(200, 255, 80), 0.3f);

    float pos;
    if (t < wind) pos = -0.2f * easeOut(t / wind);
    else if (t < hitT) pos = -0.2f + 1.2f * easeIn((t - wind) / rush);
    else pos = 1.f + 0.05f * std::sin((t - hitT) * 0.05f) * clamp01(1.f - (t - hitT) / 200.f);
    const float vis = clamp01(t / 120.f) * clamp01((hitT + 300.f - t) / 200.f);
    const PointF start(A.x + dir.x * 6.f * k, A.y + dir.y * 6.f * k);
    PointF tip = lerp(start, hit, pos);
    PointF baseP(tip.x - dir.x * Lh, tip.y - dir.y * Lh);
    if (vis > 0.f) {
        cv.glow(lerp(baseP, tip, 0.5f), 22.f * k, aura, 0.35f * vis * (t < wind ? t / wind : 1.f));
        if (t > wind && t < hitT + 60.f) {
            for (int i = 0; i < 8; ++i) {
                float lane = srnd(fx.seed, i, 2) * 12.f * k;
                PointF a(baseP.x + perp.x * lane, baseP.y + perp.y * lane);
                PointF b(a.x - dir.x * (20.f + 20.f * rnd(fx.seed, i, 3)) * k, a.y - dir.y * (20.f + 20.f * rnd(fx.seed, i, 3)) * k);
                cv.taper({ a, b }, 2.8f * k, 0.3f * k, aura, 0.8f * vis);
            }
        }
        for (int pass = 0; pass < 2; ++pass) {
            for (int i = 0; i < 7; ++i) {
                float u = i / 6.f;
                PointF c = lerp(baseP, tip, u);
                float r = (7.5f - 6.5f * u) * k;
                if (pass == 0) cv.disc(c, r * 0.9f + 1.6f * k, r + 1.6f * k, ang, outline, 0.9f * vis, false);
                else cv.disc(c, r * 0.9f, r, ang, mix(ivory, rgb(255, 250, 230), u), vis, false);
            }
        }
        for (int i = 1; i < 5; ++i) {
            PointF c = lerp(baseP, tip, i / 6.f);
            float r = (7.5f - 6.5f * i / 6.f) * k;
            cv.line(PointF(c.x + perp.x * r * 0.8f, c.y + perp.y * r * 0.8f), PointF(c.x - perp.x * r * 0.8f, c.y - perp.y * r * 0.8f),
                    1.3f * k, rgb(150, 130, 80), 0.6f * vis, false);
        }
        cv.line(lerp(baseP, tip, 0.1f), lerp(baseP, tip, 0.9f), 1.6f * k, WHITE, 0.6f * vis);
        cv.glow(tip, 4.f * k, rgb(255, 255, 210), 0.8f * vis);
    }

    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        float env = clamp01((dur - t) / 300.f);
        if (a < 90.f) {
            cv.glow(hit, 38.f * k, aura, 0.65f * (1.f - a / 90.f));
            cv.glow(hit, 12.f * k, WHITE, 1.f - a / 90.f);
        }
        cv.ring(hit, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, ivory, 0.8f * (1.f - v), 0.65f);
        cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, outline, 0.6f * (1.f - v), 0.45f, 0.f, 0.f, false);
        // rachaduras no chão
        float crack = clamp01(a / 120.f) * env;
        for (int i = 0; i < 6; ++i) {
            float ca = i / 6.f * 2.f * PI + srnd(fx.seed, i, 7) * 0.3f;
            float len = (14.f + 8.f * rnd(fx.seed, i, 8)) * k;
            PointF m(feetB.x + std::cos(ca) * len * 0.5f + srnd(fx.seed, i, 9) * 3.f * k, feetB.y + std::sin(ca) * len * 0.25f);
            PointF e(feetB.x + std::cos(ca) * len, feetB.y + std::sin(ca) * len * 0.45f);
            cv.polyline({ feetB, m, e }, 2.6f * k, rgb(45, 35, 25), 0.7f * crack, false);
        }
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((a - (i % 2) * 30.f) / 700.f);
            if (u <= 0.f) continue;
            float ca = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ca) * (5.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ca) * (2.f + 9.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (5.f + 10.f * u) * k, i + u, i, rgb(190, 178, 155), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, a, 7, 560.f, 0.1f, 2.f, 0.6f, feetB.y);
        burst(cv, Mat::Bug, fx.color, hit, fx.seed + 6u, a, 7, 500.f, 0.12f, 1.8f, 0.45f, feetB.y);
        cv.light(hit, aura, (int)(6 * (1.f - v)));
    }
}

// Pin Missile: uma rajada de cinco agulhas claras disparadas em sequência que se cravam no alvo
void fxMv_pin_missile(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = 110.f;
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 110.f;
        if (a < 0.f) continue;
        PointF from(A.x + srnd(fx.seed, i, 1) * 5.f * k, A.y + srnd(fx.seed, i, 2) * 5.f * k);
        PointF to(B.x + srnd(fx.seed, i, 3) * sc.halfB * 0.5f, B.y + srnd(fx.seed, i, 4) * sc.halfB * 0.5f);
        PointF dd(to.x - from.x, to.y - from.y);
        float l = std::max(1.f, length(dd));
        PointF dir(dd.x / l, dd.y / l);
        float pinL = 12.f * k;
        float stuck = a - travel;
        float al = stuck < 0.f ? 1.f : clamp01(1.f - stuck / 260.f);
        if (al <= 0.f) continue;
        PointF tip = stuck < 0.f ? lerp(from, to, easeIn(a / travel) * 0.6f + 0.4f * (a / travel)) : PointF(to.x + dir.x * 3.f * k, to.y + dir.y * 3.f * k);
        PointF tail(tip.x - dir.x * pinL, tip.y - dir.y * pinL);
        if (stuck < 0.f) {
            cv.taper({ tail, PointF(tail.x - dir.x * 16.f * k, tail.y - dir.y * 16.f * k) }, 4.f * k, 0.4f * k, fx.color, 0.6f);
        }
        cv.line(tail, tip, 4.4f * k, rgb(40, 50, 20), 0.9f * al, false);
        cv.line(tail, tip, 2.6f * k, rgb(215, 230, 160), al, false);
        cv.disc(tail, 2.6f * k, 2.6f * k, 0.f, rgb(110, 140, 40), al, false);
        cv.glow(tip, 2.6f * k, rgb(255, 255, 200), 0.9f * al);
        if (stuck >= 0.f) {
            if (stuck < 50.f) cv.glow(to, 12.f * k, fx.color, 0.6f * (1.f - stuck / 50.f));
            cv.sparks(to, fx.seed + i * 13u, 4, stuck, 240.f, 0.1f, rgb(220, 240, 120), 0.4f);
            cv.light(to, fx.color, (int)(3 * al));
        }
    }
    float last = t - 4 * 110.f - travel;
    if (last >= 0.f)
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 20u, last, 7, 450.f, 0.1f, 1.5f, 0.5f, feetB.y);
}

// Pollen Puff: uma bola fofa de pólen amarelo é lançada em arco e estoura numa nuvem que espalha pólen flutuando
void fxMv_pollen_puff(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = std::max(380.f, L / k * 3.8f);
    const float arc = std::min(L * 0.35f, 34.f * k);
    const Color pollen = rgb(255, 215, 80), dusk = rgb(200, 130, 30), pale = rgb(255, 240, 160);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    if (t < travel) {
        PointF p = at(t);
        auto tr = trailPath(at, t, 20.f, 8);
        for (size_t i = 1; i < tr.size(); ++i)
            cv.disc(tr[i], (2.2f - 0.2f * i) * k, (2.2f - 0.2f * i) * k, 0.f, pollen, 0.7f * (1.f - i / 8.f), false);
        cv.shade(PointF(lerp(A, B, t / travel).x, lerp(A, B, t / travel).y + sc.halfB), 7.f * k, 3.f * k, rgb(30, 25, 10), 0.3f);
        cv.cloud(PointF(p.x, p.y + 1.f * k), 10.f * k, t * 0.01f, 0, dusk, 0.6f, false);
        cv.cloud(p, 9.f * k, t * 0.012f, 1, pollen, 0.95f, false);
        cv.cloud(PointF(p.x - 2.f * k, p.y - 2.f * k), 5.f * k, t * 0.015f, 0, pale, 0.8f, false);
        for (int i = 0; i < 5; ++i) {
            float ang = i / 5.f * 2.f * PI + t * 0.008f;
            cv.disc(PointF(p.x + std::cos(ang) * 5.f * k, p.y + std::sin(ang) * 5.f * k), 1.4f * k, 1.4f * k, 0.f, dusk, 0.9f, false);
        }
        cv.glow(p, 12.f * k, pollen, 0.3f);
        cv.light(p, pollen, 2);
    }
    float a = t - travel;
    if (a >= 0.f) {
        float v = clamp01(a / (dur - travel));
        float env = clamp01((dur - t) / 300.f);
        if (a < 80.f) cv.glow(B, 26.f * k, pollen, 0.6f * (1.f - a / 80.f));
        for (int i = 0; i < 8; ++i) {
            float u = clamp01(a / (500.f + 60.f * i));
            float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
            PointF p(B.x + std::cos(ang) * (4.f + 18.f * easeOut(u)) * k, B.y + std::sin(ang) * (3.f + 12.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (6.f + 9.f * u) * k, i + u, i, pollen, 0.7f * (1.f - u) * env, false);
        }
        for (int i = 0; i < 16; ++i) {
            float u = clamp01((a - i * 15.f) / 900.f);
            if (u <= 0.f || u >= 1.f) continue;
            float ang = rnd(fx.seed, i, 3) * 2.f * PI;
            float r = (8.f + 22.f * rnd(fx.seed, i, 4)) * k * easeOut(std::min(1.f, u * 2.f));
            PointF p(B.x + std::cos(ang) * r + std::sin(u * 8.f + i) * 3.f * k, B.y + std::sin(ang) * r * 0.6f - 10.f * k * easeOut(u * 2.f) + u * 22.f * k);
            cv.disc(p, 1.6f * k, 1.6f * k, 0.f, dusk, 0.6f * bump(u) * env, false);
            cv.glow(p, 2.2f * k, pale, 0.7f * bump(u) * env);
        }
        cv.shade(PointF(feetB.x, feetB.y), 16.f * k, 6.f * k, pollen, 0.35f * clamp01(a / 200.f) * env);
        cv.light(B, pollen, (int)(4 * (1.f - v)));
    }
}

// Pounce: quem usa salta em arco com sombra correndo no chão e cai sobre o alvo com riscos para baixo e poeira
void fxMv_pounce(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float leap = 300.f;
    const float height = std::max(26.f * k, L * 0.4f);
    const Color green = mix(fx.color, rgb(170, 230, 70), 0.3f), deep = rgb(40, 70, 15);
    auto at = [&](float ms) {
        float u = clamp01(ms / leap);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * height;
        return p;
    };
    if (t < leap + 120.f) {
        float fade = clamp01(1.f - (t - leap) / 120.f);
        float u = clamp01(t / leap);
        PointF g = lerp(feetA, feetB, u);
        cv.shade(g, (8.f - 3.f * bump(u)) * k, (3.f - 1.f * bump(u)) * k, rgb(20, 20, 15), 0.45f * fade);
        auto tr = trailPath(at, std::min(t, leap), 18.f, 10);
        cv.taper(tr, 12.f * k, 1.f * k, deep, 0.45f * fade, false);
        cv.taper(tr, 9.f * k, 0.8f * k, green, 0.85f * fade);
        if (t < leap) cv.disc(at(t), 8.f * k, 6.f * k, 0.f, green, 0.4f, true);
    }
    float a = t - leap;
    if (a >= 0.f) {
        float v = clamp01(a / 550.f);
        float env = clamp01((dur - t) / 250.f);
        if (a < 70.f) {
            cv.glow(PointF(B.x, B.y - sc.halfB * 0.4f), 24.f * k, green, 0.6f * (1.f - a / 70.f));
            cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
        }
        float sl = clamp01(1.f - a / 260.f);
        for (int i = 0; i < 3; ++i) {
            float x = B.x + (i - 1) * 6.f * k;
            PointF top(x - 2.f * k, B.y - sc.halfB - 6.f * k), bot(x + 2.f * k, B.y + sc.halfB * 0.4f);
            cv.taper({ bot, top }, 5.f * k, 0.6f * k, deep, 0.5f * sl, false);
            cv.taper({ bot, top }, 3.4f * k, 0.4f * k, green, 0.95f * sl);
        }
        cv.ring(feetB, (6.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, green, 0.75f * (1.f - v), 0.45f);
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((a - (i % 2) * 25.f) / 600.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (4.f + 18.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 7.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(196, 184, 160), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, a, 6, 500.f, 0.09f, 1.7f, 0.6f, feetB.y);
        groundMark(cv, Mat::Ground, feetB, 12.f * k, clamp01(a / 100.f) * env, fx.seed);
        cv.light(B, green, (int)(3 * (1.f - v)));
    }
}

// Quiver Dance: asas de luz iridescentes batem atrás de quem usa enquanto escamas brilhantes sobem em espiral
void fxMv_quiver_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float env = clamp01(t / 220.f) * clamp01((dur - t) / 350.f);
    (void)cv;

    sv.groundLight(feetA, 20.f * k, mix(fx.color, hue(t * 0.0004f), 0.5f), 0.4f * env);
    float flap = 0.55f + 0.45f * std::fabs(std::cos(t * 0.012f));
    for (int s = -1; s <= 1; s += 2) {
        for (int w = 0; w < 2; ++w) {
            float big = w == 0 ? 1.f : 0.65f;
            float ang = s * (w == 0 ? -0.6f : 0.55f);
            PointF c(A.x + s * (9.f + 3.f * w) * k * flap, A.y - sc.halfA * (w == 0 ? 0.35f : -0.05f));
            float rx = 12.f * k * big * flap, ry = 7.f * k * big;
            Color col = mix(hue(rnd(fx.seed, w, 1) * 0.3f + t * 0.0005f + 0.3f * w), fx.color, 0.35f);
            sv.disc(c, rx + 1.6f * k, ry + 1.6f * k, ang, rgb(40, 35, 60), 0.35f * env, false);
            sv.disc(c, rx, ry, ang, col, 0.45f * env, true);
            sv.disc(PointF(c.x + s * rx * 0.25f, c.y), rx * 0.35f, ry * 0.35f, ang, rgb(255, 250, 230), 0.5f * env, true);
        }
    }
    for (int i = 0; i < 18; ++i) {
        float period = 900.f + 300.f * rnd(fx.seed, i, 2);
        float ph = (t + rnd(fx.seed, i, 3) * period) / period;
        float u = ph - std::floor(ph);
        float ang = u * 4.f * PI + rnd(fx.seed, i, 4) * 2.f * PI;
        float r = (8.f + 8.f * rnd(fx.seed, i, 5)) * k;
        PointF p(A.x + std::cos(ang) * r, feetA.y - u * (sc.halfA * 2.f + 16.f * k) + std::sin(ang) * r * 0.3f);
        Color col = hue(rnd(fx.seed, i, 6) + t * 0.0003f);
        float tw = 0.6f + 0.4f * std::sin(t * 0.03f + i);
        sv.disc(p, 1.6f * k, 1.6f * k, ang, darker(col, 0.5f), 0.6f * bump(u) * env, false);
        sv.glow(p, 2.4f * k, col, tw * bump(u) * env);
    }
    sv.light(A, mix(fx.color, hue(t * 0.0004f), 0.5f), (int)(3 * env));
}

// Silver Wind: rajada de vento prateado em cone, com faixas de ar e escamas cintilantes rodopiando
void fxMv_silver_wind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color silver = rgb(205, 215, 232), steel = rgb(85, 95, 120), sheen = mix(fx.color, rgb(230, 240, 255), 0.7f);
    const float life = 650.f;
    const float emitEnd = std::max(100.f, dur - life);
    auto halfW = [&](float u) { return (0.25f + 0.85f * u) * sc.S; };
    auto place = [&](float u, float lane) {
        PointF c = lerp(F, E, u);
        return PointF(c.x + perp.x * lane * halfW(u), c.y + perp.y * lane * halfW(u));
    };
    for (int i = 0; i < 16; ++i) {
        float s = rnd(fx.seed, i, 1) * emitEnd;
        float a = t - s;
        if (a < 0.f || a > life) continue;
        float u = a / life;
        float lane = srnd(fx.seed, i, 2) * 0.9f;
        float curl = srnd(fx.seed, i, 3) * 0.15f;
        std::vector<PointF> pts;
        for (int j = 0; j < 6; ++j) {
            float uu = std::max(0.f, u - j * 0.045f);
            pts.push_back(place(uu, lane + curl * std::sin(uu * 8.f + i)));
        }
        float al = bump(u);
        cv.taper(pts, 4.4f * k, 0.6f * k, steel, 0.4f * al, false);
        cv.taper(pts, 3.f * k, 0.4f * k, silver, 0.85f * al);
    }
    for (int i = 0; i < 26; ++i) {
        float s = rnd(fx.seed, i, 11) * emitEnd;
        float a = t - s;
        if (a < 0.f || a > life) continue;
        float u = a / life;
        float lane = srnd(fx.seed, i, 12);
        PointF p = place(u, lane + 0.15f * std::sin(u * 10.f + i));
        p.y += std::sin(u * 12.f + i) * 3.f * k;
        float spin = t * 0.02f + i;
        float tw = 0.5f + 0.5f * std::sin(t * 0.05f + i * 2.f);
        cv.disc(p, 2.4f * k, 1.f * k * (0.3f + std::fabs(std::cos(spin))), spin, steel, 0.6f * bump(u), false);
        cv.disc(p, 1.8f * k, 0.7f * k * (0.3f + std::fabs(std::cos(spin))), spin, sheen, bump(u), true);
        cv.glow(p, 3.f * k, WHITE, 0.5f * tw * bump(u));
    }
    float env = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    cv.glow(F, 12.f * k, silver, 0.35f * env);
    for (int i = 0; i < 3; ++i)
        cv.groundLight(lerp(F, E, 0.3f + 0.3f * i), halfW(0.3f + 0.3f * i), sheen, 0.15f * env);
    cv.light(lerp(F, E, 0.5f), sheen, (int)(3 * env));
}

// Skitter Smack: quem usa corre em zigue-zague deixando arranhões de patas no chão e dá um tapa lateral no alvo
void fxMv_skitter_smack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float run = 260.f;
    const Color green = mix(fx.color, rgb(180, 230, 80), 0.3f), deep = rgb(35, 60, 12);
    PointF zig[5];
    for (int i = 0; i < 5; ++i) {
        float u = i / 4.f;
        float side = (i == 0 || i == 4) ? 0.f : (i % 2 ? 1.f : -1.f);
        PointF c = lerp(A, B, u * 0.9f);
        zig[i] = PointF(c.x + perp.x * side * 12.f * k, c.y + perp.y * side * 12.f * k);
    }
    auto at = [&](float ms) {
        float s = clamp01(ms / run) * 4.f;
        int seg = std::min(3, (int)s);
        return lerp(zig[seg], zig[seg + 1], s - seg);
    };
    // arranhões das patas em cada quina
    for (int i = 1; i < 5; ++i) {
        float pass = t - run * i / 4.f;
        if (pass < 0.f) continue;
        float al = clamp01(pass / 60.f) * clamp01((dur - t) / 300.f);
        PointF g(zig[i].x, zig[i].y + sc.halfA * 0.9f);
        for (int s = -1; s <= 1; s += 2) {
            PointF c(g.x + perp.x * s * 3.f * k, g.y + perp.y * s * 1.5f * k);
            cv.line(PointF(c.x - dir.x * 3.f * k, c.y - dir.y * 3.f * k), PointF(c.x + dir.x * 3.f * k, c.y + dir.y * 3.f * k), 2.5f * k, rgb(60, 50, 35), 0.6f * al, false);
        }
    }
    if (t < run + 150.f) {
        float fade = clamp01(1.f - (t - run) / 150.f);
        auto tr = trailPath(at, std::min(t, run), 16.f, 10);
        cv.taper(tr, 12.f * k, 1.f * k, deep, 0.4f * fade, false);
        cv.taper(tr, 9.f * k, 0.8f * k, green, 0.8f * fade);
        for (int g = 1; g <= 2; ++g) {
            float back = std::max(0.f, std::min(t, run) - g * 40.f);
            cv.disc(at(back), 8.f * k, 6.f * k, 0.f, green, 0.25f * fade / g, true);
        }
    }
    float a = t - run;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (a < 70.f) {
            cv.glow(hit, 22.f * k, green, 0.6f * (1.f - a / 70.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - a / 70.f);
        }
        // tapa lateral: arco largo varrendo o alvo
        float sw = easeOut(clamp01(a / 110.f));
        float fade = clamp01(1.f - (a - 110.f) / 250.f);
        float base = std::atan2(perp.y, perp.x);
        std::vector<PointF> pts;
        for (int i = 0; i <= 8; ++i) {
            float ang = base - 1.3f + 2.6f * sw * (1.f - i / 8.f);
            pts.emplace_back(B.x + std::cos(ang) * 16.f * k, B.y + std::sin(ang) * 11.f * k);
        }
        cv.taper(pts, 9.f * k, 1.f * k, deep, 0.5f * fade, false);
        cv.taper(pts, 6.5f * k, 0.8f * k, green, fade);
        cv.ring(hit, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.4f * k, green, 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Bug, fx.color, hit, fx.seed + 3u, a, 8, 480.f, 0.11f, 1.6f, 0.5f, feetB.y);
        cv.sparks(hit, fx.seed + 8u, 5, a, 300.f, 0.12f, green, 0.45f);
        cv.light(hit, green, (int)(4 * (1.f - v)));
    }
}

// Steamroller: quem usa vira uma roda giratória com raios que rola até o alvo e o esmaga, levantando poeira e rachando o chão
void fxMv_steamroller(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float roll = 450.f;
    const float R = 14.f * k;
    const Color shellC = rgb(95, 120, 40), outline = rgb(35, 45, 15), rim = mix(fx.color, rgb(220, 240, 120), 0.3f);
    float u = easeIn(clamp01(t / roll)) * 0.7f + 0.3f * clamp01(t / roll);
    float over = clamp01((t - roll) / 200.f);
    PointF ground = lerp(feetA, feetB, u + 0.12f * over);
    PointF c(ground.x, ground.y - R);
    float vis = clamp01(t / 100.f) * clamp01((roll + 280.f - t) / 200.f);
    if (vis > 0.f) {
        float spin = (u + 0.12f * over) * L / R * (dir.x >= 0.f ? 1.f : -1.f);
        cv.shade(PointF(ground.x, ground.y + 1.f * k), R * 1.1f, R * 0.35f, rgb(20, 20, 10), 0.5f * vis);
        for (int i = 0; i < 4; ++i) {
            float du = clamp01(u - i * 0.08f);
            PointF g = lerp(feetA, feetB, du);
            cv.cloud(PointF(g.x, g.y - 3.f * k - i * 2.f * k), (5.f + 2.f * i) * k, t * 0.01f + i, i, rgb(196, 184, 160), 0.4f * vis * (1.f - i * 0.2f), false);
        }
        cv.disc(c, R + 2.f * k, R + 2.f * k, 0.f, outline, 0.9f * vis, false);
        cv.disc(c, R, R, 0.f, shellC, 0.95f * vis, false);
        for (int i = 0; i < 6; ++i) {
            float ang = spin + i / 6.f * 2.f * PI;
            PointF e(c.x + std::cos(ang) * R * 0.92f, c.y + std::sin(ang) * R * 0.92f);
            cv.line(c, e, 2.6f * k, outline, 0.8f * vis, false);
        }
        for (int i = 0; i < 8; ++i) {
            float ang = spin + i / 8.f * 2.f * PI;
            cv.disc(PointF(c.x + std::cos(ang) * R, c.y + std::sin(ang) * R), 2.f * k, 2.f * k, 0.f, rim, 0.9f * vis, false);
        }
        cv.disc(c, 4.f * k, 4.f * k, 0.f, rim, vis, false);
        cv.ring(c, R * 0.75f, 1.4f * k, WHITE, 0.35f * vis, 1.f, 0.f, 0.f, true);
    }
    float a = t - roll;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        float env = clamp01((dur - t) / 300.f);
        if (a < 80.f) cv.glow(B, 24.f * k, rim, 0.55f * (1.f - a / 80.f));
        cv.shade(PointF(B.x, B.y + sc.halfB * 0.3f), sc.halfB * 1.1f, sc.halfB * 0.5f, outline, 0.35f * bump(clamp01(a / 500.f)));
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, outline, 0.6f * (1.f - v), 0.45f, 0.f, 0.f, false);
        float crack = clamp01(a / 120.f) * env;
        for (int i = 0; i < 5; ++i) {
            float ca = i / 5.f * 2.f * PI + 0.3f;
            float len = (12.f + 8.f * rnd(fx.seed, i, 2)) * k;
            PointF m(feetB.x + std::cos(ca) * len * 0.5f + srnd(fx.seed, i, 3) * 3.f * k, feetB.y + std::sin(ca) * len * 0.22f);
            PointF e(feetB.x + std::cos(ca) * len, feetB.y + std::sin(ca) * len * 0.45f);
            cv.polyline({ feetB, m, e }, 2.6f * k, rgb(45, 35, 25), 0.7f * crack, false);
        }
        for (int i = 0; i < 8; ++i) {
            float uu = clamp01((a - (i % 2) * 30.f) / 650.f);
            if (uu <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (5.f + 18.f * easeOut(uu)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(uu)) * k - uu * 7.f * k);
            cv.cloud(p, (5.f + 9.f * uu) * k, i + uu, i, rgb(196, 184, 160), 0.55f * bump(uu), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, a, 7, 520.f, 0.09f, 1.8f, 0.6f, feetB.y);
        groundMark(cv, Mat::Ground, feetB, 14.f * k, clamp01(a / 100.f) * env, fx.seed);
    }
}

// Struggle Bug: uma saraivada fraca e trêmula de bolinhas verdes que sai em cone, algumas falhando e estourando no caminho
void fxMv_struggle_bug(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color muted = rgb(150, 185, 60), deep = rgb(45, 65, 15);
    const float travel = 420.f;
    float env = clamp01(t / 100.f) * clamp01((dur - t) / 250.f);
    cv.glow(F, (8.f + 2.f * std::sin(t * 0.08f)) * k, muted, 0.35f * env);
    for (int i = 0; i < 16; ++i) {
        float s = i * 38.f;
        float a = t - s;
        if (a < 0.f) continue;
        float reach = 0.55f + 0.45f * rnd(fx.seed, i, 1);
        float lane = srnd(fx.seed, i, 2);
        float fq = 0.02f + 0.02f * rnd(fx.seed, i, 3);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel) * reach;
            PointF c = lerp(F, E, u);
            float w = (0.2f + 0.8f * u) * sc.S * 0.9f * lane + std::sin(ms * fq + i) * 4.f * k;
            return PointF(c.x + perp.x * w, c.y + perp.y * w + std::cos(ms * fq * 1.3f + i) * 2.f * k);
        };
        float fly = travel;
        if (a < fly) {
            PointF p = at(a);
            float flick = 0.6f + 0.4f * std::sin(a * 0.09f + i * 3.f);
            auto tr = trailPath(at, a, 14.f, 5);
            cv.taper(tr, 4.f * k, 0.5f * k, deep, 0.4f * flick, false);
            cv.taper(tr, 2.8f * k, 0.4f * k, muted, 0.8f * flick);
            cv.disc(p, 2.6f * k, 2.6f * k, 0.f, deep, 0.8f, false);
            cv.disc(p, 1.8f * k, 1.8f * k, 0.f, muted, flick, true);
        } else {
            float h = a - fly;
            if (h > 300.f) continue;
            PointF p = at(fly);
            float u = h / 300.f;
            cv.cloud(PointF(p.x, p.y - u * 4.f * k), (3.f + 5.f * u) * k, i + u, i, rgb(170, 190, 110), 0.5f * (1.f - u), false);
            if (h < 50.f) cv.glow(p, 6.f * k, muted, 0.6f * (1.f - h / 50.f));
        }
    }
    cv.light(lerp(F, E, 0.4f), muted, (int)(2 * env));
}

// Tail Glow: a traseira de quem usa acende numa luz amarelo-esverdeada pulsante, com raios girando e vaga-lumes subindo
void fxMv_tail_glow(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A;
    const PointF P(A.x, A.y + sc.halfA * 0.35f);
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color core = rgb(255, 255, 205), mid = rgb(215, 255, 90), outer = mix(fx.color, rgb(180, 230, 40), 0.4f);
    (void)cv;
    float grow = easeOut(clamp01(t / 500.f));
    float env = clamp01((dur - t) / 400.f);
    float pulse = t > 500.f ? 0.75f + 0.25f * std::sin((t - 500.f) * 0.025f) : 1.f;
    float inten = grow * env * pulse;
    sv.groundLight(feetA, 26.f * k * grow, mid, 0.55f * inten);
    sv.glow(P, 26.f * k * (0.7f + 0.3f * pulse), outer, 0.4f * inten);
    sv.glow(P, 14.f * k, mid, 0.7f * inten);
    sv.glow(P, 6.f * k, core, inten);
    for (int i = 0; i < 10; ++i) {
        float ang = i / 10.f * 2.f * PI + t * 0.0025f;
        float len = (14.f + (i % 2 ? 6.f : 14.f) * pulse) * k * grow;
        PointF e(P.x + std::cos(ang) * len, P.y + std::sin(ang) * len * 0.85f);
        sv.taper({ P, e }, 4.f * k, 0.4f * k, mid, 0.6f * inten);
    }
    for (int r = 0; r < 4; ++r) {
        float rv = std::fmod(t + r * 250.f, 1000.f) / 1000.f;
        if (t < r * 250.f) continue;
        sv.ring(P, (6.f + 24.f * rv) * k, 2.5f * k, outer, 0.6f * (1.f - rv) * env * grow, 0.8f);
    }
    for (int i = 0; i < 10; ++i) {
        float period = 800.f + 400.f * rnd(fx.seed, i, 1);
        float st = rnd(fx.seed, i, 2) * 400.f;
        if (t < st) continue;
        float ph = (t - st) / period;
        float u = ph - std::floor(ph);
        PointF p(A.x + srnd(fx.seed, i, 3) * 14.f * k + std::sin(u * 6.f + i) * 4.f * k, P.y - u * (sc.halfA * 2.f + 14.f * k));
        float blink = 0.5f + 0.5f * std::sin(t * 0.03f + i * 2.f);
        sv.disc(p, 1.4f * k, 1.4f * k, 0.f, rgb(70, 90, 20), 0.5f * bump(u) * env, false);
        sv.glow(p, 3.f * k, mid, blink * bump(u) * env);
    }
    sv.light(P, mid, (int)(7 * inten));
}

// Twineedle: duas agulhas finas cravam no alvo uma depois da outra e bolhas roxas de veneno sobem do corpo dele
void fxMv_twineedle(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color venom = rgb(170, 70, 200), venomDark = rgb(70, 25, 90);
    const float travel = 100.f;
    for (int n = 0; n < 2; ++n) {
        float s = n == 0 ? 1.f : -1.f;
        float a = t - n * 180.f;
        if (a < 0.f) continue;
        PointF from(A.x + perp.x * s * 8.f * k, A.y + perp.y * s * 8.f * k);
        PointF to(B.x + perp.x * s * 5.f * k - dir.x * sc.halfB * 0.2f, B.y + perp.y * s * 5.f * k - dir.y * sc.halfB * 0.2f);
        PointF dd(to.x - from.x, to.y - from.y);
        float l = std::max(1.f, length(dd));
        PointF nd(dd.x / l, dd.y / l);
        float stuck = a - travel;
        float al = stuck < 0.f ? clamp01(a / 40.f) : clamp01(1.f - (stuck - 150.f) / 200.f);
        if (al <= 0.f) continue;
        PointF tip = stuck < 0.f ? lerp(from, to, easeIn(a / travel)) : to;
        PointF tail(tip.x - nd.x * 22.f * k, tip.y - nd.y * 22.f * k);
        if (stuck < 0.f)
            cv.taper({ tail, PointF(tail.x - nd.x * 14.f * k, tail.y - nd.y * 14.f * k) }, 4.f * k, 0.4f * k, venom, 0.5f);
        cv.line(tail, tip, 5.f * k, rgb(40, 35, 45), 0.9f * al, false);
        cv.line(tail, tip, 3.f * k, rgb(190, 195, 205), al, false);
        cv.line(lerp(tail, tip, 0.6f), tip, 2.f * k, venom, 0.9f * al, true);
        cv.glow(tip, 2.6f * k, rgb(240, 200, 255), al);
        if (stuck >= 0.f) {
            if (stuck < 60.f) {
                cv.glow(to, 16.f * k, venom, 0.6f * (1.f - stuck / 60.f));
                cv.glow(to, 5.f * k, WHITE, 1.f - stuck / 60.f);
            }
            burst(cv, Mat::Poison, venom, to, fx.seed + n * 7u, stuck, 6, 420.f, 0.09f, 1.6f, 0.5f, feetB.y);
            cv.light(to, venom, (int)(3 * clamp01(1.f - stuck / 300.f)));
        }
    }
    float p = t - 380.f;
    if (p >= 0.f) {
        float env = clamp01((dur - t) / 250.f);
        cv.shade(B, sc.halfB * 0.8f, sc.halfB, venomDark, 0.2f * env * clamp01(p / 150.f));
        for (int i = 0; i < 8; ++i) {
            float period = 420.f + 160.f * rnd(fx.seed, i, 1);
            float st = i * 50.f;
            if (p < st) continue;
            float ph = (p - st) / period;
            float u = ph - std::floor(ph);
            PointF b(B.x + srnd(fx.seed, i, 2) * sc.halfB * 0.6f + std::sin(u * 7.f + i) * 2.f * k, B.y + sc.halfB * 0.3f - u * sc.halfB * 1.4f);
            float r = (1.6f + 1.8f * rnd(fx.seed, i, 3)) * k * (0.6f + 0.4f * u);
            cv.disc(b, r, r, 0.f, venom, 0.5f * bump(u) * env, false);
            cv.ring(b, r, 1.f * k, venomDark, 0.8f * bump(u) * env, 1.f, 0.f, 0.f, false);
            cv.glow(PointF(b.x - r * 0.35f, b.y - r * 0.35f), r * 0.35f, WHITE, 0.8f * bump(u) * env);
        }
        groundMark(cv, Mat::Poison, feetB, 10.f * k, clamp01(p / 200.f) * env, fx.seed);
    }
}

// U-turn: quem usa sai num cometa verde, acerta o alvo e faz a curva em U voltando ao ponto de partida
void fxMv_u_turn(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF C = lerp(A, B, 0.5f);
    const float half = L * 0.5f;
    const float w = std::max(16.f * k, L * 0.3f);
    const float loop = 720.f, hitT = loop * 0.5f;
    const Color green = mix(fx.color, rgb(150, 230, 60), 0.3f), deep = rgb(35, 70, 15);
    auto at = [&](float ms) {
        float u = clamp01(ms / loop);
        float th = 2.f * PI * u;
        float cs = std::cos(th), sn = std::sin(th);
        return PointF(C.x - dir.x * half * cs + perp.x * w * sn, C.y - dir.y * half * cs + perp.y * w * sn);
    };
    if (t < loop + 160.f) {
        float fade = clamp01(1.f - (t - loop) / 160.f) * clamp01(t / 60.f);
        float tt = std::min(t, loop);
        comet(cv, trailPath(at, tt, 18.f, 12), 16.f * k, deep, green, rgb(230, 255, 180), 0.9f * fade);
        if (t < loop) {
            PointF p = at(t);
            cv.glow(p, 10.f * k, green, 0.5f);
            cv.light(p, green, 2);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 70.f) {
            cv.glow(B, 24.f * k, green, 0.6f * (1.f - a / 70.f));
            cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
        }
        cv.ring(B, (6.f + 24.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, green, 0.75f * (1.f - v), 0.6f);
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 3u, a, 8, 480.f, 0.11f, 1.7f, 0.5f, feetB.y);
        cv.sparks(B, fx.seed + 9u, 5, a, 300.f, 0.12f, green, 0.45f);
        cv.light(B, green, (int)(4 * (1.f - v)));
    }
    float b = t - loop;
    if (b >= 0.f) {
        float v = clamp01(b / 300.f);
        float env = clamp01((dur - t) / 200.f);
        cv.ring(PointF(A.x, A.y + sc.halfA), (5.f + 18.f * easeOut(v)) * k, 2.6f * k, green, 0.6f * (1.f - v) * env, 0.45f);
        if (b < 60.f) cv.glow(A, 14.f * k, green, 0.4f * (1.f - b / 60.f));
    }
}

// X-Scissor: duas lâminas de energia cortam o alvo em diagonais cruzadas e um clarão nasce no cruzamento do X
void fxMv_x_scissor(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(18.f * k, sc.halfB * 1.4f);
    const Color fill = mix(fx.color, rgb(220, 255, 110), 0.3f), deep = rgb(35, 65, 12), core = rgb(250, 255, 220);
    const float sweep = 120.f;
    for (int s = 0; s < 2; ++s) {
        float a = t - s * sweep;
        if (a < 0.f) continue;
        float sx = s == 0 ? -1.f : 1.f;
        PointF p0(B.x + sx * R * 0.75f, B.y - R * 0.7f), p1(B.x - sx * R * 0.75f, B.y + R * 0.7f);
        PointF mid = lerp(p0, p1, 0.5f);
        PointF bulge(mid.x + sx * 3.f * k, mid.y - 3.f * k);
        auto at = [&](float u) {
            float q = 1.f - u;
            return PointF(p0.x * q * q + bulge.x * 2.f * q * u + p1.x * u * u, p0.y * q * q + bulge.y * 2.f * q * u + p1.y * u * u);
        };
        float head = easeOut(clamp01(a / sweep));
        float fade = clamp01(1.f - (a - sweep) / 220.f);
        if (fade > 0.f) {
            std::vector<PointF> pts;
            for (int i = 0; i <= 9; ++i)
                pts.push_back(at(head * (1.f - i / 9.f * 0.9f)));
            cv.taper(pts, 10.f * k, 1.f * k, deep, 0.55f * fade, false);
            cv.taper(pts, 7.f * k, 0.8f * k, fill, fade);
            cv.taper(pts, 2.6f * k, 0.3f * k, core, 0.9f * fade);
        }
        // corte que fica marcado
        float cut = clamp01((a - sweep) / 40.f) * clamp01((dur - 150.f - t) / 300.f);
        if (cut > 0.f) {
            cv.line(at(0.12f), at(0.88f), 3.6f * k, deep, 0.4f * cut, false);
            cv.line(at(0.12f), at(0.88f), 2.5f * k, fill, 0.8f * cut);
        }
    }
    float a = t - 2.f * sweep;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        if (a < 90.f) {
            cv.glow(B, 30.f * k, fill, 0.6f * (1.f - a / 90.f));
            cv.glow(B, 10.f * k, core, 1.f - a / 90.f);
        }
        cv.ring(B, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, fill, 0.75f * (1.f - v), 0.7f);
        cv.sparks(B, fx.seed + 4u, 8, a, 360.f, 0.14f, fill, 0.4f);
        burst(cv, Mat::Bug, fx.color, B, fx.seed + 6u, a, 7, 480.f, 0.1f, 1.6f, 0.5f, feetB.y);
        cv.light(B, fill, (int)(5 * (1.f - v)));
    }
}

// Assurance: sombras se juntam no punho de quem usa, o golpe escuro acerta o alvo e um segundo eco carmesim garante o dano
void fxMv_assurance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF fist(A.x + dir.x * 10.f * k, A.y + dir.y * 10.f * k);
    const PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    const Color shadow = rgb(65, 35, 95), black = rgb(25, 12, 35), crimson = rgb(210, 40, 70);
    const float gather = 220.f, strikeT = 300.f, echoT = 540.f;

    if (t < gather + 60.f) {
        float u = clamp01(t / gather);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.4f;
            float r = (24.f * (1.f - u) + 3.f) * k;
            PointF p(fist.x + std::cos(ang) * r, fist.y + std::sin(ang) * r * 0.8f);
            cv.cloud(p, (5.f + 2.f * u) * k, ang + t * 0.01f, i, black, 0.55f * u, false);
        }
        cv.disc(fist, 6.f * k * u, 6.f * k * u, 0.f, black, 0.8f, false);
        cv.glow(fist, 9.f * k * u, crimson, 0.4f * u);
    }
    if (t > gather && t < strikeT + 140.f) {
        float fade = clamp01(1.f - (t - strikeT) / 140.f);
        auto at = [&](float ms) { return lerp(fist, hit, clamp01((ms - gather) / (strikeT - gather))); };
        auto tr = trailPath(at, t, 12.f, 8);
        cv.taper(tr, 16.f * k, 2.f * k, black, 0.75f * fade, false);
        cv.taper(tr, 9.f * k, 1.f * k, shadow, 0.9f * fade);
        cv.taper(tr, 3.f * k, 0.4f * k, crimson, 0.8f * fade);
    }
    float a = t - strikeT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 80.f) {
            cv.shade(hit, 22.f * k * easeOut(a / 80.f), 18.f * k * easeOut(a / 80.f), black, 0.7f * (1.f - a / 80.f));
            cv.glow(hit, 8.f * k, crimson, 1.f - a / 80.f);
        }
        cv.ring(hit, (6.f + 24.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 0.6f * k, black, 0.7f * (1.f - v), 0.65f, 0.f, 0.f, false);
        cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, shadow, 0.9f * (1.f - v), 0.65f);
        burst(cv, Mat::Dark, fx.color, hit, fx.seed + 4u, a, 8, 500.f, 0.11f, 1.7f, 0.4f, feetB.y);
    }
    float e = t - echoT;
    if (e >= 0.f) {
        float v = clamp01(e / 380.f);
        float env = clamp01((dur - t) / 200.f);
        if (e < 70.f) {
            cv.glow(hit, 18.f * k, crimson, 0.6f * (1.f - e / 70.f));
            cv.glow(hit, 5.f * k, WHITE, 0.9f * (1.f - e / 70.f));
        }
        cv.ring(hit, (4.f + 18.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, crimson, 0.9f * (1.f - v), 0.65f);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + 0.3f;
            float len = (8.f + 10.f * easeOut(v)) * k;
            PointF p0(hit.x + std::cos(ang) * 4.f * k, hit.y + std::sin(ang) * 4.f * k);
            PointF p1(hit.x + std::cos(ang) * len, hit.y + std::sin(ang) * len * 0.85f);
            cv.taper({ p0, p1 }, 3.f * k, 0.4f * k, crimson, 0.8f * (1.f - v));
        }
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((e - i * 40.f) / 450.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 5) * sc.halfB * 0.6f, B.y - u * (sc.halfB + 10.f * k));
            cv.cloud(p, (4.f + 5.f * u) * k, i + u, i, black, 0.45f * bump(u) * env, false);
        }
        cv.light(hit, crimson, (int)(3 * (1.f - v)));
    }
}

// Beat Up: vultos escuros vêm de vários lados, um atrás do outro, e golpeiam o alvo com estalos roxos, o último mais forte
void fxMv_beat_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color shadow = rgb(70, 40, 105), black = rgb(25, 14, 38), crimson = rgb(205, 50, 80);
    const float base = std::atan2(-dir.y, -dir.x);
    const float gap = 170.f, travel = 80.f;
    for (int i = 0; i < 5; ++i) {
        float a = t - i * gap;
        if (a < 0.f) continue;
        float power = i == 4 ? 1.5f : 1.f;
        float ang = base + srnd(fx.seed, i, 1) * 1.6f + (i % 2 ? 0.6f : -0.6f);
        PointF hit(B.x + srnd(fx.seed, i, 2) * sc.halfB * 0.4f, B.y + srnd(fx.seed, i, 3) * sc.halfB * 0.4f);
        PointF from(hit.x + std::cos(ang) * 34.f * k, hit.y + std::sin(ang) * 26.f * k);
        if (a < travel + 80.f) {
            float fade = clamp01(1.f - (a - travel) / 80.f);
            auto at = [&](float ms) { return lerp(from, hit, easeIn(clamp01(ms / travel))); };
            auto tr = trailPath(at, std::min(a, travel), 10.f, 7);
            cv.taper(tr, 13.f * k * power, 1.5f * k, black, 0.7f * fade, false);
            cv.taper(tr, 7.f * k * power, 0.8f * k, shadow, 0.9f * fade);
            if (a < travel) cv.cloud(at(a), 7.f * k * power, a * 0.02f, i, black, 0.6f, false);
        }
        float h = a - travel;
        if (h < 0.f || h > 420.f) continue;
        float v = h / 420.f;
        if (h < 60.f) {
            cv.glow(hit, 16.f * k * power, crimson, 0.6f * (1.f - h / 60.f));
            cv.glow(hit, 5.f * k * power, WHITE, 0.9f * (1.f - h / 60.f));
        }
        float sg = clamp01(1.f - h / 200.f);
        for (int r = 0; r < 6; ++r) {
            float ra = r / 6.f * 2.f * PI + rnd(fx.seed, i, 4) * 2.f;
            float len = (10.f + (r % 2 ? 4.f : 9.f)) * k * power * easeOut(clamp01(h / 80.f));
            PointF e(hit.x + std::cos(ra) * len, hit.y + std::sin(ra) * len * 0.85f);
            cv.taper({ hit, e }, 4.6f * k, 0.4f * k, black, 0.5f * sg, false);
            cv.taper({ hit, e }, 3.f * k, 0.3f * k, shadow, 0.95f * sg);
        }
        cv.ring(hit, (4.f + 16.f * power * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.3f * k, crimson, 0.7f * (1.f - v), 0.7f);
        burst(cv, Mat::Dark, fx.color, hit, fx.seed + i * 11u, h, 4, 380.f, 0.09f, 1.4f, 0.4f, feetB.y);
        cv.light(hit, crimson, (int)(3 * (1.f - v)));
    }
    float last = t - 4.f * gap - travel;
    if (last >= 0.f) {
        float env = clamp01((dur - t) / 250.f);
        cv.ring(feetB, (6.f + 26.f * easeOut(clamp01(last / 500.f))) * k, 2.6f * k, black, 0.5f * (1.f - clamp01(last / 500.f)), 0.45f, 0.f, 0.f, false);
        groundMark(cv, Mat::Dark, feetB, 10.f * k, clamp01(last / 120.f) * env, fx.seed);
    }
}
