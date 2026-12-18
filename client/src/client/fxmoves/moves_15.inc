// Rapid Spin: quem usa gira envolto em espirais de vento, avança até o alvo, acerta e volta; poeira rodando nos pés do alvo
void fxMv_rapid_spin(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float hitT = 340.f;
    float go = easeIn(clamp01((t - 150.f) / (hitT - 150.f)));
    float back = easeOut(clamp01((t - hitT - 40.f) / 280.f));
    float reach = go * (1.f - back);
    PointF c(sc.A.x + d.x * 0.65f * reach, sc.A.y + d.y * 0.65f * reach);
    float spin = clamp01(t / 100.f) * clamp01(1.f - (t - 560.f) / 180.f);
    float r = std::max(sc.halfA * 0.9f, 11.f * k);
    if (spin > 0.f) {
        cv.shade(PointF(c.x, c.y + sc.halfA * 0.9f), r * 1.1f, r * 0.38f, rgb(40, 40, 45), 0.3f * spin);
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> pts;
            float base = t * 0.03f + s * 2.f * PI / 3.f;
            float h = (s - 1) * r * 0.35f;
            for (int i = 0; i < 9; ++i) {
                float ang = base - i * 0.24f;
                pts.emplace_back(c.x + std::cos(ang) * r, c.y + h + std::sin(ang) * r * 0.45f);
            }
            cv.taper(pts, 4.f * k, 1.f * k, rgb(90, 100, 120), 0.5f * spin, false);
            cv.taper(pts, 2.8f * k, 0.6f * k, rgb(225, 235, 250), 0.85f * spin);
        }
        for (int i = 0; i < 6; ++i) {
            float ang = t * 0.02f + i * PI / 3.f;
            PointF p(c.x + std::cos(ang) * r * 1.1f, c.y + sc.halfA * 0.8f + std::sin(ang) * r * 0.35f);
            cv.cloud(p, (4.f + 2.f * rnd(fx.seed, i, 3)) * k, ang, i, rgb(190, 178, 160), 0.35f * spin, false);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 380.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
        if (a < 70.f) {
            cv.glow(hit, 18.f * k, rgb(230, 235, 255), 0.6f * (1.f - a / 70.f));
            cv.glow(hit, 6.f * k, WHITE, 1.f - a / 70.f);
        }
        cv.ring(hit, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(150, 170, 210), 0.8f * (1.f - v), 0.6f);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + a * 0.012f;
            float rr = (6.f + 14.f * easeOut(v)) * k;
            PointF p(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.45f - v * 6.f * k);
            cv.cloud(p, (4.f + 6.f * v) * k, ang, i, rgb(196, 184, 164), 0.5f * bump(v), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7, a, 6, 480.f, 0.09f, 1.5f, 0.55f, feetB.y);
    }
}

// Razor Wind: vento girando e se concentrando na frente de quem usa; depois várias lâminas de ar em meia-lua saem em leque e cortam
void fxMv_razor_wind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float charge = 300.f;
    if (t < charge + 100.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 100.f);
        for (int s = 0; s < 4; ++s) {
            std::vector<PointF> pts;
            float base = t * 0.022f + s * PI * 0.5f;
            float rr = (18.f - 9.f * u) * k;
            for (int i = 0; i < 7; ++i) {
                float ang = base - i * 0.26f;
                pts.emplace_back(sc.from.x + std::cos(ang) * rr, sc.from.y + std::sin(ang) * rr * 0.65f);
            }
            cv.taper(pts, 3.4f * k, 0.6f * k, rgb(70, 120, 150), 0.45f * fade * u, false);
            cv.taper(pts, 2.6f * k, 0.5f * k, rgb(190, 235, 255), 0.8f * fade * u);
        }
        cv.glow(sc.from, (6.f + 9.f * u) * k, rgb(170, 225, 255), 0.45f * u * fade);
    }
    const float travel = std::max(240.f, L / k * 2.f);
    for (int i = 0; i < 7; ++i) {
        float a = t - charge - i * 50.f;
        if (a < 0.f || a > travel + 140.f) continue;
        float u = easeOut(clamp01(a / travel));
        float fade = clamp01(1.f - (a - travel) / 140.f);
        float lane = srnd(fx.seed, i, 1) * 0.36f;
        PointF hd(dir.x + perp.x * lane, dir.y + perp.y * lane);
        float hl = std::max(0.001f, length(hd));
        hd = PointF(hd.x / hl, hd.y / hl);
        PointF hp(-hd.y, hd.x);
        PointF p(sc.from.x + hd.x * L * u, sc.from.y + hd.y * L * u);
        float rc = (7.f + 7.f * u) * k;
        for (int side = -1; side <= 1; side += 2) {
            std::vector<PointF> pts;
            for (int j = 0; j <= 6; ++j) {
                float ang = side * j / 6.f * 1.15f;
                pts.emplace_back(p.x - hd.x * rc + (hd.x * std::cos(ang) + hp.x * std::sin(ang)) * rc,
                                 p.y - hd.y * rc + (hd.y * std::cos(ang) + hp.y * std::sin(ang)) * rc);
            }
            cv.taper(pts, 5.f * k, 0.8f * k, rgb(40, 80, 110), 0.5f * fade, false);
            cv.taper(pts, 3.6f * k, 0.5f * k, rgb(175, 230, 255), 0.95f * fade);
            cv.taper(pts, 1.4f * k, 0.3f * k, WHITE, 0.9f * fade);
        }
        PointF back(p.x - hd.x * rc, p.y - hd.y * rc);
        PointF tail(p.x - hd.x * rc * 2.8f, p.y - hd.y * rc * 2.8f);
        cv.taper({ back, tail }, 2.6f * k, 0.3f * k, rgb(150, 205, 235), 0.55f * fade);
        if (a > travel * 0.9f)
            cv.sparks(p, fx.seed + i * 17u, 4, a - travel * 0.9f, 240.f, 0.12f, rgb(150, 215, 250), 0.4f);
    }
    float e = t - charge - travel;
    if (e > 0.f && e < 500.f) {
        float v = e / 500.f;
        for (int i = 0; i < 5; ++i) {
            PointF p(sc.end.x + perp.x * srnd(fx.seed, i, 5) * L * 0.3f, sc.end.y + perp.y * srnd(fx.seed, i, 5) * L * 0.3f + 6.f * k);
            cv.cloud(PointF(p.x, p.y - v * 8.f * k), (4.f + 6.f * v) * k, i + v, i, rgb(200, 205, 210), 0.35f * bump(v), false);
        }
    }
}

// Recover: luz verde subindo do chão pelo corpo de quem usa, anéis verdes abrindo nos pés e cruzinhas de cura brilhando
void fxMv_recover(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k();
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    float env = clamp01(t / 200.f) * clamp01((1300.f - t) / 350.f);
    const Color g1 = rgb(80, 215, 105), g2 = rgb(200, 255, 200), gd = rgb(25, 105, 45);
    sv.groundLight(feet, (20.f + 4.f * std::sin(t * 0.01f)) * k, g1, 0.6f * env);
    for (int i = 0; i < 2; ++i) {
        float u = std::fmod(t / 700.f + i * 0.5f, 1.f);
        sv.ring(feet, (6.f + 22.f * easeOut(u)) * k, 2.6f * k, g1, 0.75f * (1.f - u) * env, 0.42f);
    }
    sv.glow(sc.A, std::max(sc.halfA * 1.3f, 14.f * k), g1, 0.3f * env);
    for (int i = 0; i < 14; ++i) {
        float period = 600.f + 300.f * rnd(fx.seed, i, 1);
        float u = std::fmod((t + rnd(fx.seed, i, 2) * period) / period, 1.f);
        float x = sc.A.x + srnd(fx.seed, i, 3) * std::max(sc.halfA, 10.f * k) * 0.9f;
        float y = feet.y - u * (sc.halfA * 2.f + 16.f * k);
        float a = bump(u) * env;
        PointF p(x + std::sin(u * 6.f + i) * 2.f * k, y);
        sv.taper({ p, PointF(p.x, p.y + 9.f * k) }, 3.f * k, 0.5f * k, gd, 0.35f * a, false);
        sv.taper({ p, PointF(p.x, p.y + 8.f * k) }, 2.6f * k, 0.4f * k, g1, 0.9f * a);
        sv.glow(p, 2.2f * k, g2, a);
    }
    for (int i = 0; i < 3; ++i) {
        float u = std::fmod(t / 900.f + i / 3.f, 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 7) * sc.halfA * 0.7f, sc.A.y - u * sc.halfA * 1.4f);
        float a = bump(u) * env;
        float r = 4.f * k;
        sv.line(PointF(p.x - r, p.y), PointF(p.x + r, p.y), 2.6f * k, gd, 0.5f * a, false);
        sv.line(PointF(p.x, p.y - r), PointF(p.x, p.y + r), 2.6f * k, gd, 0.5f * a, false);
        sv.line(PointF(p.x - r, p.y), PointF(p.x + r, p.y), 2.2f * k, g2, a);
        sv.line(PointF(p.x, p.y - r), PointF(p.x, p.y + r), 2.2f * k, g2, a);
    }
    sv.light(sc.A, g1, (int)(4 * env));
}

// Retaliate: raiva vermelha pulsando em volta de quem usa, avanço e soco com estrela de impacto e onda de choque
void fxMv_retaliate(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float hitT = 360.f;
    const Color red = rgb(230, 50, 40), orange = rgb(255, 150, 60);
    if (t < hitT + 80.f) {
        float u = clamp01(t / hitT);
        float fade = clamp01(1.f - (t - hitT) / 80.f);
        float pulse = 0.6f + 0.4f * std::sin(t * 0.045f);
        cv.glow(sc.A, std::max(sc.halfA * 1.2f, 14.f * k), red, 0.35f * pulse * fade * u);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
            float ph = std::fmod(t / 180.f + rnd(fx.seed, i, 2), 1.f);
            float r0 = std::max(sc.halfA, 10.f * k) * (0.8f + 0.5f * ph);
            PointF a(sc.A.x + std::cos(ang) * r0, sc.A.y + std::sin(ang) * r0 * 0.8f);
            PointF b(sc.A.x + std::cos(ang) * (r0 + 7.f * k), sc.A.y + std::sin(ang) * (r0 + 7.f * k) * 0.8f);
            cv.taper({ b, a }, 3.f * k, 0.6f * k, red, bump(ph) * fade * u);
        }
    }
    if (t > hitT - 110.f && t < hitT + 120.f) {
        float head = clamp01((t - hitT + 110.f) / 110.f);
        float fade = clamp01(1.f - (t - hitT) / 120.f);
        PointF front = lerp(sc.A, sc.B, head * 0.85f);
        for (int i = 0; i < 5; ++i) {
            float lane = srnd(fx.seed, i, 4) * 8.f * k;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * L * 0.5f * head, a.y - dir.y * L * 0.5f * head);
            cv.taper({ a, b }, 3.f * k, 0.4f * k, orange, 0.8f * fade);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
        if (a < 80.f) {
            cv.glow(hit, 24.f * k, orange, 0.7f * (1.f - a / 80.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - a / 80.f);
        }
        for (int i = 0; i < 10; ++i) {
            float ang = i / 10.f * 2.f * PI + srnd(fx.seed, i, 6) * 0.2f;
            float r0 = (4.f + 10.f * easeOut(v)) * k;
            float r1 = r0 + (10.f + 8.f * rnd(fx.seed, i, 7)) * k * (1.f - v);
            PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0);
            PointF p1(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1);
            cv.taper({ p0, p1 }, 4.f * k, 0.8f * k, darker(red, 0.4f), 0.6f * (1.f - v), false);
            cv.taper({ p0, p1 }, 3.f * k, 0.5f * k, rgb(255, 220, 150), 0.95f * (1.f - v));
        }
        cv.ring(hit, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, red, 0.8f * (1.f - v), 0.6f);
        cv.sparks(hit, fx.seed + 11, 8, a, 380.f, 0.14f, orange, 0.5f);
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 3, a, 5, 450.f, 0.08f, 1.5f, 0.6f, feetB.y);
        cv.light(hit, orange, (int)(4 * (1.f - v)));
    }
}

// Return: brilho dourado e rosado de carinho envolvendo quem usa, investida suave e explosão de estrelinhas cintilantes no alvo
void fxMv_return(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color gold = rgb(255, 205, 90), pink = rgb(255, 140, 180), deep = rgb(170, 70, 100);
    auto star = [&](const PointF& p, float r, float rot, const Color& col, float al) {
        for (int q = 0; q < 2; ++q) {
            float ang = rot + q * PI * 0.5f;
            PointF a(p.x + std::cos(ang) * r, p.y + std::sin(ang) * r);
            PointF b(p.x - std::cos(ang) * r, p.y - std::sin(ang) * r);
            cv.taper({ p, a }, 2.8f * k, 0.3f * k, col, al);
            cv.taper({ p, b }, 2.8f * k, 0.3f * k, col, al);
        }
        cv.glow(p, r * 0.45f, WHITE, al);
    };
    const float hitT = 380.f;
    if (t < hitT + 60.f) {
        float u = clamp01(t / 250.f);
        float fade = clamp01(1.f - (t - hitT) / 60.f);
        float r = std::max(sc.halfA, 11.f * k);
        cv.glow(sc.A, r * 1.3f, pink, 0.3f * u * fade);
        for (int i = 0; i < 6; ++i) {
            float ang = t * 0.012f + i * PI / 3.f;
            float hgt = std::fmod(t / 500.f + i / 6.f, 1.f);
            PointF p(sc.A.x + std::cos(ang) * r, sc.A.y + sc.halfA * 0.6f - hgt * r * 1.6f + std::sin(ang) * r * 0.3f);
            cv.glow(p, 3.f * k, i % 2 ? gold : pink, 0.9f * bump(hgt) * fade);
        }
    }
    if (t > hitT - 120.f && t < hitT + 100.f) {
        float head = clamp01((t - hitT + 120.f) / 120.f);
        float fade = clamp01(1.f - (t - hitT) / 100.f);
        PointF front = lerp(sc.A, sc.B, head * 0.85f);
        comet(cv, { front, lerp(sc.A, front, 0.6f), lerp(sc.A, front, 0.2f) }, 14.f * k, pink, gold, WHITE, 0.6f * fade);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
        if (a < 90.f) {
            cv.glow(hit, 22.f * k, pink, 0.6f * (1.f - a / 90.f));
            cv.glow(hit, 8.f * k, rgb(255, 245, 220), 1.f - a / 90.f);
        }
        cv.ring(hit, (6.f + 20.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, deep, 0.5f * (1.f - v), 0.7f, 0.f, 0.f, false);
        cv.ring(hit, (6.f + 20.f * easeOut(v)) * k, 2.2f * k * (1.f - v) + 0.4f * k, gold, 0.8f * (1.f - v), 0.7f);
        for (int i = 0; i < 8; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float dist = (8.f + 18.f * rnd(fx.seed, i, 2)) * k * easeOut(v);
            PointF p(hit.x + std::cos(ang) * dist, hit.y + std::sin(ang) * dist * 0.8f - v * 10.f * k);
            float tw = 0.6f + 0.4f * std::sin(a * 0.03f + i);
            star(p, (5.f + 2.f * rnd(fx.seed, i, 3)) * k * (1.f - v * 0.5f), a * 0.004f + i, i % 2 ? gold : pink, bump(v) * tw);
        }
        cv.light(hit, pink, (int)(3 * (1.f - v)));
    }
}

// Rock Climb: pedras brotam do chão formando uma rampa até o alvo, quem usa sobe e despenca; pedregulhos e poeira pesada ficam no alvo
void fxMv_rock_climb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color stone = rgb(140, 118, 95), stoneD = rgb(70, 55, 42), dust = rgb(170, 150, 125);
    const float D = 1100.f;
    float out = clamp01((D - t) / 300.f);
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 55.f;
        if (a < 0.f) continue;
        float u = easeOut(clamp01(a / 160.f));
        float sink = clamp01((t - 700.f - i * 30.f) / 300.f);
        PointF g = lerp(feetA, feetB, 0.15f + 0.8f * i / 4.f);
        g = PointF(g.x + perp.x * srnd(fx.seed, i, 1) * 4.f * k, g.y + perp.y * srnd(fx.seed, i, 1) * 2.f * k);
        float hgt = (5.f + i * 2.5f) * k * u * (1.f - sink);
        float rx = (6.f + 1.5f * i) * k;
        cv.shade(PointF(g.x, g.y + 1.f * k), rx * 1.2f, rx * 0.4f, rgb(30, 25, 20), 0.4f * u * (1.f - sink));
        PointF top(g.x, g.y - hgt);
        cv.disc(PointF(top.x, top.y + 1.f * k), rx + 1.2f * k, hgt * 0.6f + 3.f * k, srnd(fx.seed, i, 2) * 0.3f, stoneD, 0.9f * (1.f - sink));
        cv.disc(top, rx, hgt * 0.6f + 2.f * k, srnd(fx.seed, i, 2) * 0.3f, stone, 0.95f * (1.f - sink));
        cv.disc(PointF(top.x - rx * 0.3f, top.y - hgt * 0.25f), rx * 0.4f, 1.8f * k, 0.f, rgb(200, 185, 165), 0.6f * (1.f - sink));
        if (a < 260.f)
            cv.cloud(PointF(g.x, g.y - 3.f * k), (4.f + 6.f * a / 260.f) * k, i, i, dust, 0.45f * (1.f - a / 260.f), false);
    }
    const float hitT = 450.f;
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 80.f) {
            cv.glow(sc.B, 20.f * k, rgb(255, 235, 200), 0.6f * (1.f - a / 80.f));
            cv.glow(sc.B, 7.f * k, WHITE, 1.f - a / 80.f);
        }
        groundMark(cv, Mat::Rock, feetB, 16.f * k, clamp01(a / 100.f) * out, fx.seed);
        cv.ring(PointF(feetB.x, feetB.y - 2.f * k), (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, stoneD, 0.6f * (1.f - v), 0.45f, 0.f, 0.f, false);
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 6.f * k), fx.seed + 9, a, 9, 650.f, 0.11f, 2.2f, 0.6f, feetB.y);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((a - (i % 3) * 30.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (5.f + 18.f * easeOut(u)) * k,
                     feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 7.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, dust, 0.55f * bump(std::min(1.f, u * 1.3f)) * out, false);
        }
        // lentidão: poeira grossa baixa que fica rodando devagar nos pés do alvo
        float slow = clamp01((a - 200.f) / 200.f) * out;
        for (int i = 0; i < 4; ++i) {
            float ang = a * 0.003f + i * PI * 0.5f;
            PointF p(feetB.x + std::cos(ang) * 12.f * k, feetB.y + std::sin(ang) * 4.f * k - 2.f * k);
            cv.cloud(p, 7.f * k, ang, i, rgb(120, 100, 80), 0.35f * slow, false);
        }
    }
}

// Round: arcos sonoros dourados saem em compasso de quem usa até o alvo, com notas musicais dançando junto; o alvo vibra com anéis
void fxMv_round(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color gold = rgb(255, 200, 70), brown = rgb(130, 75, 15);
    const float travel = std::max(320.f, L / k * 2.2f);
    const float base = std::atan2(dir.y, dir.x);
    auto note = [&](const PointF& p, float s, const Color& col, float al) {
        cv.disc(PointF(p.x, p.y), 3.4f * s, 2.6f * s, -0.4f, brown, al);
        cv.disc(PointF(p.x, p.y), 2.7f * s, 2.0f * s, -0.4f, col, al, true);
        PointF top(p.x + 2.8f * s, p.y - 10.f * s);
        cv.line(PointF(p.x + 2.8f * s, p.y), top, 1.6f * s, brown, al, false);
        cv.taper({ top, PointF(top.x + 4.f * s, top.y + 4.f * s) }, 2.4f * s, 0.6f * s, brown, al, false);
    };
    for (int w = 0; w < 4; ++w) {
        float a = t - w * 170.f;
        if (a < 0.f || a > travel + 100.f) continue;
        float u = clamp01(a / travel);
        float fade = clamp01(1.f - (a - travel) / 100.f) * clamp01(a / 60.f);
        PointF c(sc.A.x + d.x * u, sc.A.y + d.y * u);
        float r = (8.f + 6.f * u) * k;
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float ang = base - 0.9f + 1.8f * i / 8.f;
            arc.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
        }
        cv.polyline(arc, 3.6f * k, brown, 0.45f * fade, false);
        cv.polyline(arc, 2.6f * k, gold, 0.9f * fade);
    }
    for (int i = 0; i < 5; ++i) {
        float a = t - 60.f - i * 140.f;
        if (a < 0.f || a > travel + 80.f) continue;
        float u = clamp01(a / travel);
        float fade = clamp01(1.f - (a - travel) / 80.f);
        float wob = std::sin(u * 3.f * PI + i) * 9.f * k;
        PointF p(sc.A.x + d.x * u + perp.x * wob, sc.A.y + d.y * u + perp.y * wob - 6.f * k);
        note(p, k, i % 2 ? gold : rgb(255, 170, 90), fade);
    }
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 700.f);
        for (int i = 0; i < 3; ++i) {
            float u = clamp01((h - i * 120.f) / 400.f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(sc.B, (6.f + 22.f * u) * k, 2.6f * k, gold, 0.8f * (1.f - u), 0.75f);
        }
        for (int i = 0; i < 4; ++i) {
            float ang = i / 4.f * 2.f * PI + 0.4f;
            float dist = (6.f + 16.f * easeOut(v)) * k;
            PointF p(sc.B.x + std::cos(ang) * dist, sc.B.y - sc.halfB * 0.4f + std::sin(ang) * dist * 0.6f - v * 10.f * k);
            note(p, k * 0.9f, gold, bump(v));
        }
        cv.light(sc.B, gold, (int)(3 * (1.f - v)));
    }
}

// Secret Power: energia misteriosa de cores cambiantes gira na mão de quem usa e estoura no alvo em estilhaços de arco-íris e um hexágono girando
void fxMv_secret_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float hitT = 380.f;
    float hh = std::fmod(t * 0.0012f, 1.f);
    if (t < hitT + 40.f) {
        float u = clamp01(t / 300.f);
        float fade = clamp01(1.f - (t - hitT) / 40.f);
        float go = easeIn(clamp01((t - 260.f) / 120.f));
        PointF o = lerp(PointF(sc.A.x + dir.x * sc.halfA * 0.6f, sc.A.y + dir.y * sc.halfA * 0.5f), sc.B, go * 0.85f);
        for (int i = 0; i < 6; ++i) {
            float ang = t * 0.025f + i * PI / 3.f;
            float r = (12.f - 6.f * u) * k;
            PointF p(o.x + std::cos(ang) * r, o.y + std::sin(ang) * r * 0.7f);
            cv.taper({ p, PointF(o.x + std::cos(ang - 0.6f) * r, o.y + std::sin(ang - 0.6f) * r * 0.7f) }, 2.8f * k, 0.5f * k,
                     hue(std::fmod(hh + i / 6.f, 1.f)), 0.85f * u * fade);
        }
        cv.glow(o, (5.f + 6.f * u) * k, hue(hh), 0.7f * u * fade);
        cv.glow(o, 3.f * k, WHITE, 0.9f * u * fade);
        cv.light(o, hue(hh), 2);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 480.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
        if (a < 80.f) {
            cv.glow(hit, 24.f * k, hue(hh), 0.7f * (1.f - a / 80.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - a / 80.f);
        }
        for (int i = 0; i < 12; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float r0 = (4.f + 22.f * easeOut(v) * (0.6f + 0.4f * rnd(fx.seed, i, 2))) * k;
            PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0 * 0.85f);
            PointF p1(hit.x + std::cos(ang) * (r0 - 7.f * k), hit.y + std::sin(ang) * (r0 - 7.f * k) * 0.85f);
            cv.taper({ p0, p1 }, 3.f * k, 0.5f * k, hue(std::fmod(hh + i / 12.f, 1.f)), 0.95f * (1.f - v));
        }
        std::vector<PointF> hex;
        float rr = (8.f + 14.f * easeOut(v)) * k;
        for (int i = 0; i <= 6; ++i) {
            float ang = a * 0.004f + i / 6.f * 2.f * PI;
            hex.emplace_back(hit.x + std::cos(ang) * rr, hit.y + std::sin(ang) * rr * 0.75f);
        }
        cv.polyline(hex, 3.4f * k, rgb(60, 40, 90), 0.4f * (1.f - v), false);
        cv.polyline(hex, 2.6f * k, hue(std::fmod(hh + 0.5f, 1.f)), 0.85f * (1.f - v));
        cv.light(hit, hue(hh), (int)(4 * (1.f - v)));
    }
}

// Self-Destruct: quem usa incha de luz vermelha piscando cada vez mais rápido, então explode numa bola de fogo enorme com onda de choque, fumaça e chão queimado
void fxMv_self_destruct(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * (float)sc.S * 0.9f;
    const float boomT = 650.f;
    const float D = 1600.f;
    if (t < boomT + 30.f) {
        float u = clamp01(t / boomT);
        float freq = 0.01f + 0.05f * u * u;
        float pulse = 0.5f + 0.5f * std::sin(t * freq * 6.f);
        float rr = std::max(sc.halfA, 12.f * k) * (1.f + 0.4f * u);
        cv.glow(sc.A, rr * 1.4f, rgb(255, 60, 30), (0.25f + 0.45f * u) * pulse);
        cv.glow(sc.A, rr * 0.6f, rgb(255, 230, 190), 0.6f * u * pulse);
        for (int i = 0; i < 7; ++i) {
            if (rnd(fx.seed + (uint32_t)(t / 60.f), i, 1) > 0.3f + 0.6f * u) continue;
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            PointF b(sc.A.x + std::cos(ang) * rr * 1.2f, sc.A.y + std::sin(ang) * rr * 1.1f);
            cv.taper({ sc.A, b }, 3.f * k, 0.5f * k, rgb(255, 200, 120), 0.8f * u);
        }
        cv.light(sc.A, rgb(255, 80, 40), (int)(2 + 4 * u * pulse));
    }
    float a = t - boomT;
    if (a < 0.f) return;
    float v = clamp01(a / (D - boomT));
    float fade = clamp01((D - t) / 400.f);
    scorch(cv, feet, R * 0.6f, clamp01(a / 150.f) * fade, fx.seed);
    if (a < 120.f) {
        cv.glow(sc.A, R * 1.3f, rgb(255, 240, 210), 0.9f * (1.f - a / 120.f));
        cv.glow(sc.A, R * 0.5f, WHITE, 1.f - a / 120.f);
    }
    float ex = easeOut(clamp01(a / 420.f));
    cv.ring(feet, R * (0.15f + 0.9f * ex), 5.f * k * (1.f - ex) + 0.6f * k, rgb(255, 180, 110), 0.85f * (1.f - ex), 0.45f);
    cv.ring(feet, R * (0.1f + 0.7f * ex), 3.f * k * (1.f - ex) + 0.5f * k, rgb(90, 60, 40), 0.5f * (1.f - ex), 0.45f, 0.f, 0.f, false);
    for (int i = 0; i < 14; ++i) {
        float ang = i / 14.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.2f;
        float u = clamp01((a - (i % 3) * 25.f) / 600.f);
        if (u <= 0.f) continue;
        float dist = R * 0.75f * easeOut(u) * (0.6f + 0.4f * rnd(fx.seed, i, 4));
        PointF p(sc.A.x + std::cos(ang) * dist, sc.A.y + std::sin(ang) * dist * 0.6f - u * 10.f * k);
        cv.cloud(p, (10.f + 14.f * u) * k, ang + u, i, flameColor(1.f - u * 0.9f), 0.85f * (1.f - u), true);
    }
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((a - 200.f - i * 30.f) / 800.f);
        if (u <= 0.f) continue;
        float ang = rnd(fx.seed, i, 5) * 2.f * PI;
        float dist = R * 0.45f * rnd(fx.seed, i, 6);
        PointF p(sc.A.x + std::cos(ang) * dist, sc.A.y + std::sin(ang) * dist * 0.5f - u * 34.f * k);
        cv.cloud(p, (12.f + 16.f * u) * k, i + u, i, rgb(60, 52, 48), 0.55f * bump(u) * fade, false);
    }
    burst(cv, Mat::Fire, fx.color, sc.A, fx.seed + 13, a, 12, 800.f, 0.2f, 2.f, 0.5f, feet.y);
    burst(cv, Mat::Rock, fx.color, feet, fx.seed + 21, a, 8, 700.f, 0.14f, 1.8f, 0.7f, feet.y);
    cv.sparks(sc.A, fx.seed + 31, 12, a, 650.f, 0.22f, rgb(255, 190, 90), 0.5f);
    cv.groundLight(feet, R, rgb(255, 130, 50), 0.6f * (1.f - v));
    cv.light(sc.A, rgb(255, 120, 40), (int)(9 * (1.f - v)));
}

// Sharpen: o corpo de quem usa ganha arestas angulosas de aço que se encaixam, com reflexos correndo pelos fios e lascas afiadas brilhando
void fxMv_sharpen(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.2f;
    float env = clamp01(t / 180.f) * clamp01((1000.f - t) / 300.f);
    const Color steel = rgb(170, 190, 215), dark = rgb(40, 55, 80);
    float r = std::max(sc.halfA * 1.1f, 13.f * k);
    float snap = easeOut(clamp01(t / 320.f));
    float sc2 = 1.6f - 0.6f * snap;
    const int N = 6;
    std::vector<PointF> poly;
    for (int i = 0; i <= N; ++i) {
        float ang = -PI * 0.5f + i / (float)N * 2.f * PI;
        float rr = r * sc2 * (i % 2 ? 0.78f : 1.f);
        poly.emplace_back(sc.A.x + std::cos(ang) * rr * 0.8f, sc.A.y + std::sin(ang) * rr);
    }
    sv.polyline(poly, 3.6f * k, dark, 0.5f * env, false);
    sv.polyline(poly, 2.6f * k, steel, 0.85f * env);
    for (int i = 0; i < N; ++i) {
        float u = std::fmod(t / 400.f + i * 0.37f, 1.f);
        PointF p = lerp(poly[i], poly[i + 1], u);
        sv.glow(p, 4.f * k, WHITE, 0.9f * bump(u) * env);
        sv.glow(p, 1.6f * k, rgb(220, 240, 255), env);
    }
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 500.f + rnd(fx.seed, i, 1), 1.f);
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float dist = r * (1.5f - u);
        PointF p(sc.A.x + std::cos(ang) * dist, sc.A.y + std::sin(ang) * dist);
        PointF q(p.x + std::cos(ang) * 6.f * k, p.y + std::sin(ang) * 6.f * k);
        sv.taper({ p, q }, 3.f * k, 0.4f * k, dark, 0.4f * bump(u) * env, false);
        sv.taper({ p, q }, 2.5f * k, 0.3f * k, steel, 0.9f * bump(u) * env);
    }
    float flash = clamp01(1.f - std::fabs(t - 320.f) / 80.f);
    if (flash > 0.f) {
        PointF g(sc.A.x + r * 0.4f, sc.A.y - r * 0.5f);
        sv.taper({ g, PointF(g.x + 10.f * k, g.y) }, 3.f * k, 0.3f * k, WHITE, flash);
        sv.taper({ g, PointF(g.x - 10.f * k, g.y) }, 3.f * k, 0.3f * k, WHITE, flash);
        sv.taper({ g, PointF(g.x, g.y - 10.f * k) }, 3.f * k, 0.3f * k, WHITE, flash);
        sv.taper({ g, PointF(g.x, g.y + 10.f * k) }, 3.f * k, 0.3f * k, WHITE, flash);
    }
    sv.light(sc.A, steel, (int)(2 * env));
}

// Sing: uma fita de melodia ondulante leva notas em tons pastel de quem usa até o alvo; as notas rodam sobre a cabeça do alvo e ondas lentas o envolvem
void fxMv_sing(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    const float D = 1800.f;
    float out = clamp01((D - t) / 350.f);
    const Color pastel[3] = { rgb(255, 150, 200), rgb(180, 150, 255), rgb(120, 210, 255) };
    const Color ink = rgb(90, 50, 110);
    auto note = [&](const PointF& p, float s, const Color& col, float al) {
        cv.disc(p, 3.4f * s, 2.6f * s, -0.4f, ink, al * 0.8f);
        cv.disc(p, 2.7f * s, 2.0f * s, -0.4f, col, al, true);
        PointF top(p.x + 2.8f * s, p.y - 10.f * s);
        cv.line(PointF(p.x + 2.8f * s, p.y), top, 1.7f * s, ink, al, false);
        cv.taper({ top, PointF(top.x + 4.f * s, top.y + 5.f * s) }, 2.4f * s, 0.6f * s, ink, al, false);
    };
    float rib = clamp01(t / 500.f);
    std::vector<PointF> wave;
    for (int i = 0; i <= 14; ++i) {
        float u = i / 14.f * rib;
        float off = std::sin(u * 4.f * PI - t * 0.008f) * 7.f * k;
        wave.emplace_back(sc.A.x + d.x * u + perp.x * off, sc.A.y + d.y * u + perp.y * off - 8.f * k);
    }
    cv.polyline(wave, 2.6f * k, rgb(220, 170, 240), 0.5f * out * clamp01(1.f - (t - 1100.f) / 300.f));
    const float travel = std::max(500.f, L / k * 3.f);
    for (int i = 0; i < 6; ++i) {
        float a = t - i * 110.f;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        float off = std::sin(u * 4.f * PI - t * 0.008f) * 7.f * k;
        PointF p(sc.A.x + d.x * u + perp.x * off, sc.A.y + d.y * u + perp.y * off - 8.f * k);
        note(p, k, pastel[i % 3], clamp01(a / 80.f) * clamp01((travel - a) / 80.f));
    }
    float h = t - travel;
    if (h > -60.f) {
        float vis = clamp01((h + 60.f) / 200.f) * out;
        PointF head(sc.B.x, sc.B.y - sc.halfB * 1.1f);
        for (int i = 0; i < 4; ++i) {
            float ang = t * 0.004f + i * PI * 0.5f;
            PointF p(head.x + std::cos(ang) * 14.f * k, head.y + std::sin(ang) * 5.f * k + std::sin(t * 0.01f + i) * 2.f * k);
            note(p, k * 0.85f, pastel[i % 3], vis);
        }
        const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
        for (int i = 0; i < 2; ++i) {
            float u = std::fmod(std::max(0.f, h) / 900.f + i * 0.5f, 1.f);
            cv.ring(feetB, (6.f + 18.f * u) * k, 2.6f * k, rgb(150, 160, 240), 0.6f * (1.f - u) * vis, 0.45f, 0.08f, t * 0.005f);
        }
        cv.glow(sc.B, std::max(sc.halfB, 12.f * k), rgb(200, 170, 255), 0.25f * vis);
        cv.light(head, rgb(200, 160, 255), (int)(2 * vis));
    }
}

// Skull Bash: quem usa abaixa a cabeça e a testa acumula energia branca pulsante; investida violenta e choque pesado com rachaduras e poeira
void fxMv_skull_bash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float chargeT = 520.f, hitT = 640.f;
    const Color energy = rgb(255, 225, 150), edge = rgb(200, 120, 40);
    if (t < hitT) {
        float u = clamp01(t / chargeT);
        float go = easeIn(clamp01((t - chargeT) / (hitT - chargeT)));
        PointF head(sc.Atop.x + dir.x * sc.halfA * 0.4f, sc.Atop.y + sc.halfA * 0.3f);
        head = lerp(head, sc.B, go * 0.8f);
        float pulse = 0.7f + 0.3f * std::sin(t * 0.04f);
        cv.glow(head, (6.f + 8.f * u) * k, edge, 0.5f * u * pulse);
        cv.glow(head, (3.f + 4.f * u) * k, energy, 0.9f * u);
        for (int i = 0; i < 8; ++i) {
            float ph = std::fmod(t / 300.f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float r0 = (18.f * (1.f - ph) + 3.f) * k;
            PointF p(head.x + std::cos(ang) * r0, head.y + std::sin(ang) * r0);
            PointF q(head.x + std::cos(ang) * (r0 + 6.f * k), head.y + std::sin(ang) * (r0 + 6.f * k));
            cv.taper({ p, q }, 2.6f * k, 0.4f * k, energy, bump(ph) * u * (1.f - go));
        }
        if (go > 0.f) {
            cv.taper({ head, lerp(sc.A, head, 0.4f) }, std::max(sc.halfA, 12.f * k) * 1.2f, 3.f * k, rgb(255, 235, 200), 0.45f * go, true);
            for (int i = 0; i < 4; ++i) {
                PointF g = lerp(feetA, feetB, go * 0.8f * (i + 1) / 4.f);
                cv.cloud(PointF(g.x, g.y - 3.f * k), (5.f + i) * k, i, i, rgb(190, 175, 155), 0.4f, false);
            }
        }
        cv.light(head, energy, (int)(3 * u));
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
        if (a < 100.f) {
            cv.glow(hit, 30.f * k, energy, 0.8f * (1.f - a / 100.f));
            cv.glow(hit, 10.f * k, WHITE, 1.f - a / 100.f);
        }
        for (int j = 0; j < 2; ++j) {
            float u = clamp01((a - j * 90.f) / 420.f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(hit, (6.f + 30.f * easeOut(u)) * k, 3.4f * k * (1.f - u) + 0.5f * k, edge, 0.8f * (1.f - u), 0.6f);
        }
        float cr = clamp01((560.f - a) / 300.f);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.3f;
            float len = (12.f + 8.f * rnd(fx.seed, i, 4)) * k * easeOut(clamp01(a / 80.f));
            PointF c0(feetB.x, feetB.y);
            PointF c1(feetB.x + std::cos(ang) * len * 0.5f + perp.x * 2.f * k, feetB.y + std::sin(ang) * len * 0.25f);
            PointF c2(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
            cv.polyline({ c0, c1, c2 }, 2.6f * k, rgb(50, 40, 32), 0.8f * cr, false);
        }
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((a - (i % 3) * 25.f) / 700.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (5.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 9.f * easeOut(u)) * k - u * 9.f * k);
            cv.cloud(p, (5.f + 11.f * u) * k, i + u, i, rgb(196, 182, 160), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5, a, 8, 560.f, 0.1f, 1.8f, 0.6f, feetB.y);
        cv.sparks(hit, fx.seed + 17, 8, a, 400.f, 0.15f, energy, 0.45f);
        cv.light(hit, energy, (int)(5 * (1.f - v)));
    }
}

// Slack Off: quem usa relaxa num halo morno; nuvenzinhas fofas sobem devagar balançando, um suspiro de ar morno e brilhinhos de cura lentos
void fxMv_slack_off(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k();
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    float env = clamp01(t / 300.f) * clamp01((1500.f - t) / 400.f);
    const Color warm = rgb(255, 205, 175), cream = rgb(255, 240, 215), heal = rgb(150, 230, 140), outline = rgb(160, 110, 90);
    float breath = 0.5f + 0.5f * std::sin(t * 0.005f);
    sv.groundLight(feet, (18.f + 4.f * breath) * k, warm, 0.5f * env);
    sv.glow(sc.A, std::max(sc.halfA * 1.2f, 13.f * k) * (0.95f + 0.1f * breath), warm, 0.3f * env);
    sv.ring(feet, (14.f + 3.f * breath) * k, 2.6f * k, warm, 0.55f * env, 0.42f, 0.06f, t * 0.003f);
    for (int i = 0; i < 6; ++i) {
        float period = 1100.f + 300.f * rnd(fx.seed, i, 1);
        float u = std::fmod((t + rnd(fx.seed, i, 2) * period) / period, 1.f);
        float x = sc.A.x + srnd(fx.seed, i, 3) * std::max(sc.halfA, 10.f * k) + std::sin(u * 2.f * PI + i) * 4.f * k;
        float y = feet.y - u * (sc.halfA * 2.f + 12.f * k);
        float r = (3.5f + 3.f * u) * k;
        float a = bump(u) * env;
        sv.cloud(PointF(x, y), r + 1.f * k, i + u, i, outline, 0.25f * a, false);
        sv.cloud(PointF(x, y), r, i + u, i, cream, 0.8f * a, false);
    }
    float sigh = std::fmod(t / 750.f, 1.f);
    PointF m(sc.Atop.x + 6.f * k, sc.Atop.y + 4.f * k);
    sv.cloud(PointF(m.x + sigh * 10.f * k, m.y - sigh * 6.f * k), (3.f + 5.f * sigh) * k, sigh, 1, cream, 0.5f * bump(sigh) * env, false);
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(t / 1300.f + i / 4.f, 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 6) * sc.halfA * 0.8f, sc.A.y + sc.halfA * 0.4f - u * sc.halfA * 1.6f);
        float a = bump(u) * env;
        sv.glow(p, 4.f * k, heal, 0.6f * a);
        sv.glow(p, 1.8f * k, WHITE, a);
    }
    sv.light(sc.A, warm, (int)(2 * env));
}

// Slam: um golpe pesado desce em arco por cima e esmaga o alvo contra o chão: ondas no chão, rachaduras, cratera e poeira
void fxMv_slam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float hitT = 260.f;
    const float D = 850.f;
    float out = clamp01((D - t) / 300.f);
    float side = dir.x >= 0.f ? -1.f : 1.f;
    float R = std::max(sc.halfB * 1.5f, 22.f * k);
    PointF piv(sc.B.x + side * R * 0.3f, sc.B.y + R * 0.4f);
    auto armAt = [&](float ms) {
        float u = easeIn(clamp01(ms / hitT));
        float ang = -PI * 0.5f - side * (1.3f - 1.3f * u) + side * 0.25f;
        return PointF(piv.x + std::cos(ang) * R, piv.y + std::sin(ang) * R);
    };
    if (t < hitT + 120.f) {
        float fade = clamp01(1.f - (t - hitT) / 120.f);
        float tt = std::min(t, hitT);
        std::vector<PointF> trail = trailPath(armAt, tt, 18.f, 9);
        cv.taper(trail, 12.f * k, 2.f * k, rgb(70, 70, 80), 0.35f * fade, false);
        cv.taper(trail, 8.f * k, 1.f * k, rgb(240, 238, 230), 0.8f * fade);
        cv.glow(armAt(tt), 7.f * k, WHITE, 0.6f * fade);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        if (a < 80.f) {
            cv.glow(sc.B, 26.f * k, rgb(255, 240, 210), 0.7f * (1.f - a / 80.f));
            cv.glow(sc.B, 9.f * k, WHITE, 1.f - a / 80.f);
        }
        groundMark(cv, Mat::Ground, feetB, 18.f * k, clamp01(a / 80.f) * out, fx.seed);
        cv.shade(feetB, 12.f * k, 5.f * k, rgb(40, 32, 26), 0.5f * out);
        for (int j = 0; j < 2; ++j) {
            float u = clamp01((a - j * 100.f) / 450.f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(PointF(feetB.x, feetB.y - 1.f * k), (8.f + 32.f * easeOut(u)) * k, 3.4f * k * (1.f - u) + 0.5f * k, rgb(110, 90, 70), 0.7f * (1.f - u), 0.42f, 0.f, 0.f, false);
        }
        for (int i = 0; i < 7; ++i) {
            float ang = i / 7.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.3f;
            float len = (14.f + 10.f * rnd(fx.seed, i, 3)) * k * easeOut(clamp01(a / 70.f));
            PointF c1(feetB.x + std::cos(ang + 0.15f) * len * 0.5f, feetB.y + std::sin(ang + 0.15f) * len * 0.22f);
            PointF c2(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
            cv.polyline({ feetB, c1, c2 }, 2.6f * k, rgb(45, 36, 28), 0.85f * out, false);
        }
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((a - (i % 3) * 20.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 22.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 9.f * easeOut(u)) * k - u * 7.f * k);
            cv.cloud(p, (5.f + 10.f * u) * k, i + u, i, rgb(196, 184, 164), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 4, a, 8, 520.f, 0.1f, 1.8f, 0.7f, feetB.y);
        cv.light(sc.B, rgb(255, 230, 190), (int)(3 * (1.f - v)));
    }
}

// Slash: três cortes de garra em diagonal riscam o alvo um após o outro, fio branco-azulado com borda escura e faíscas
void fxMv_slash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float s = std::max(sc.halfB * 1.1f, 16.f * k);
    const PointF dA(0.70f, -0.72f);
    const PointF dp(0.72f, 0.70f);
    for (int i = 0; i < 3; ++i) {
        float a = t - i * 70.f;
        if (a < 0.f) continue;
        float grow = easeOut(clamp01(a / 110.f));
        float fade = clamp01(1.f - (a - 150.f) / 300.f);
        if (fade <= 0.f) continue;
        float off = (i - 1) * 7.f * k;
        PointF c(sc.B.x + dp.x * off, sc.B.y + dp.y * off);
        PointF p0(c.x - dA.x * s, c.y - dA.y * s);
        PointF p1(c.x + dA.x * s, c.y + dA.y * s);
        PointF head = lerp(p0, p1, grow);
        std::vector<PointF> pts;
        for (int j = 0; j <= 6; ++j) {
            float u = j / 6.f;
            PointF q = lerp(head, p0, u);
            float bow = std::sin((1.f - u) * grow * PI) * 3.f * k;
            pts.emplace_back(q.x + dp.x * bow, q.y + dp.y * bow);
        }
        cv.taper(pts, 6.f * k, 1.f * k, rgb(25, 35, 60), 0.5f * fade, false);
        cv.taper(pts, 4.5f * k, 0.8f * k, rgb(120, 190, 255), 0.95f * fade);
        cv.taper(pts, 1.8f * k, 0.4f * k, WHITE, fade);
        if (a < 80.f)
            cv.glow(head, 6.f * k, rgb(200, 230, 255), 0.9f * (1.f - a / 80.f));
        if (a > 100.f)
            cv.sparks(p1, fx.seed + i * 13u, 4, a - 100.f, 300.f, 0.12f, rgb(170, 215, 255), 0.4f);
    }
    if (t < 280.f)
        cv.light(sc.B, rgb(170, 210, 255), 2);
}

// Smelling Salts: um tapa acerta o alvo com estalo, grãos de sal cristalino espirram e vapores amarelados de cheiro forte sobem ondulando
void fxMv_smelling_salts(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float hitT = 200.f;
    const Color fume = rgb(215, 220, 90), fumeD = rgb(110, 120, 30);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f - sc.halfB * 0.2f);
    if (t < hitT) {
        float u = easeIn(t / hitT);
        PointF p = lerp(sc.A, hit, u);
        cv.taper({ p, lerp(sc.A, p, 0.5f) }, 8.f * k, 2.f * k, rgb(240, 230, 215), 0.5f * u);
        cv.glow(p, 5.f * k, rgb(255, 245, 220), 0.6f * u);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    if (a < 70.f) {
        cv.glow(hit, 18.f * k, rgb(255, 250, 220), 0.7f * (1.f - a / 70.f));
        cv.glow(hit, 6.f * k, WHITE, 1.f - a / 70.f);
    }
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + 0.3f;
        float r0 = (8.f + 8.f * easeOut(clamp01(a / 200.f))) * k;
        PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0);
        PointF p1(hit.x + std::cos(ang) * (r0 + 6.f * k), hit.y + std::sin(ang) * (r0 + 6.f * k));
        cv.line(p0, p1, 2.6f * k, rgb(150, 110, 40), clamp01(1.f - a / 250.f), false);
    }
    for (int i = 0; i < 12; ++i) {
        float life = 450.f + 150.f * rnd(fx.seed, i, 1);
        float u = a / life;
        if (u > 1.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float sp = (0.06f + 0.06f * rnd(fx.seed, i, 3)) * k;
        PointF p(hit.x + std::cos(ang) * sp * a, hit.y + std::sin(ang) * sp * a * 0.8f - 0.05f * k * a + 0.00025f * k * a * a);
        float rr = (1.6f + 1.f * rnd(fx.seed, i, 4)) * k;
        cv.disc(p, rr + 0.7f * k, rr + 0.7f * k, ang, rgb(120, 125, 140), 0.7f * (1.f - u));
        cv.disc(p, rr, rr, ang, rgb(245, 248, 255), 0.95f * (1.f - u), true);
    }
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((a - 120.f - i * 90.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        std::vector<PointF> wv;
        float x0 = sc.B.x + (i - 1) * 8.f * k;
        float y0 = sc.B.y - sc.halfB * 0.6f - u * 16.f * k;
        for (int j = 0; j <= 6; ++j) {
            float h = j / 6.f;
            wv.emplace_back(x0 + std::sin(h * 2.f * PI + a * 0.012f + i) * 3.f * k, y0 - h * 14.f * k);
        }
        cv.polyline(wv, 3.4f * k, fumeD, 0.3f * bump(u), false);
        cv.polyline(wv, 2.6f * k, fume, 0.8f * bump(u));
    }
    cv.glow(sc.B, std::max(sc.halfB, 12.f * k), fume, 0.18f * bump(v));
}

// Snore: ondas de ronco tremidas e acinzentadas saem em pulsos da boca de quem usa e sacodem o alvo, com bolhinhas de sono
void fxMv_snore(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const PointF mouth(sc.A.x + dir.x * sc.halfA * 0.5f, sc.A.y - sc.halfA * 0.3f + dir.y * sc.halfA * 0.3f);
    const Color wave = rgb(160, 150, 200), waveD = rgb(70, 60, 100);
    const float travel = std::max(380.f, L / k * 2.6f);
    for (int w = 0; w < 4; ++w) {
        float a = t - w * 190.f;
        if (a < 0.f || a > travel + 80.f) continue;
        float u = clamp01(a / travel);
        float fade = clamp01(1.f - (a - travel) / 80.f) * clamp01(a / 60.f);
        PointF c(mouth.x + (sc.B.x - mouth.x) * u, mouth.y + (sc.B.y - mouth.y) * u);
        float r = (6.f + 10.f * u) * k;
        std::vector<PointF> arc;
        for (int i = 0; i <= 10; ++i) {
            float ang = base - 1.f + 2.f * i / 10.f;
            float rr = r * (1.f + 0.12f * std::sin(i * 2.4f + a * 0.05f));
            arc.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr);
        }
        cv.polyline(arc, 3.8f * k, waveD, 0.4f * fade, false);
        cv.polyline(arc, 2.8f * k, wave, 0.85f * fade);
    }
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(t / 800.f + i / 4.f, 1.f);
        float env = clamp01((1000.f - t) / 200.f);
        PointF p(sc.Atop.x + (6.f + u * 10.f) * k + std::sin(u * 6.f + i) * 2.f * k, sc.Atop.y - u * 18.f * k);
        float r = (2.f + 3.f * u) * k;
        cv.ring(p, r, 1.6f * k, waveD, 0.6f * bump(u) * env, 1.f, 0.f, 0.f, false);
        cv.glow(PointF(p.x - r * 0.3f, p.y - r * 0.3f), 1.2f * k, WHITE, 0.8f * bump(u) * env);
    }
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 700.f);
        float shake = std::sin(h * 0.09f) * 3.f * k * (1.f - v);
        PointF c(sc.B.x + perp.x * shake, sc.B.y + perp.y * shake);
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j < 2; ++j) {
                float x = c.x + s * (sc.halfB * 0.9f + (4.f + j * 4.f) * k);
                cv.line(PointF(x, c.y - (5.f - j) * k), PointF(x, c.y + (5.f - j) * k), 2.6f * k, waveD, 0.8f * (1.f - v), false);
            }
        }
        cv.glow(c, std::max(sc.halfB, 12.f * k), wave, 0.3f * (1.f - v));
        const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(h / 500.f);
            PointF p(feetB.x + srnd(fx.seed, i, 1) * 10.f * k, feetB.y - u * 5.f * k);
            cv.cloud(p, (4.f + 4.f * u) * k, i, i, rgb(190, 180, 165), 0.4f * bump(u), false);
        }
    }
}

// Soft-Boiled: um ovo de luz creme surge sobre quem usa, balança, racha e abre; uma luz dourada morna escorre e envolve o corpo curando
void fxMv_soft_boiled(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.2f;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    float env = clamp01((1400.f - t) / 400.f);
    const Color shell = rgb(255, 245, 225), shellD = rgb(170, 140, 100), yolk = rgb(255, 200, 70);
    PointF egg(sc.Atop.x, sc.Atop.y - 14.f * k);
    const float crackT = 480.f;
    if (t < crackT + 250.f) {
        float appear = easeOut(clamp01(t / 220.f));
        float wob = t > 250.f ? std::sin(t * 0.06f) * 0.25f * clamp01((t - 250.f) / 100.f) : 0.f;
        float open = clamp01((t - crackT) / 250.f);
        float rx = 7.f * k * appear, ry = 9.f * k * appear;
        sv.glow(egg, 16.f * k * appear, yolk, 0.4f * appear * (1.f - open));
        if (open <= 0.f) {
            sv.disc(egg, rx + 1.2f * k, ry + 1.2f * k, wob, shellD, 0.9f * appear);
            sv.disc(egg, rx, ry, wob, shell, appear);
            sv.disc(PointF(egg.x - rx * 0.35f, egg.y - ry * 0.35f), rx * 0.25f, ry * 0.3f, wob, WHITE, 0.8f * appear, true);
            if (t > crackT - 120.f) {
                std::vector<PointF> cr = jagged(PointF(egg.x - rx, egg.y), PointF(egg.x + rx, egg.y), fx.seed, 2.f * k, 6);
                sv.polyline(cr, 1.8f * k, rgb(110, 80, 50), clamp01((t - crackT + 120.f) / 80.f), false);
            }
        } else {
            for (int s = -1; s <= 1; s += 2) {
                PointF h(egg.x + s * open * 8.f * k, egg.y - (s < 0 ? 2.f : 0.f) * k + open * open * 14.f * k);
                float rot = s * open * 0.8f;
                sv.disc(h, rx * 0.9f + 1.f * k, ry * 0.55f + 1.f * k, rot, shellD, 0.85f * (1.f - open));
                sv.disc(h, rx * 0.9f, ry * 0.55f, rot, shell, 1.f - open);
            }
            sv.glow(egg, (5.f + 10.f * open) * k, yolk, 0.9f * (1.f - open * 0.5f));
            sv.glow(egg, 4.f * k, WHITE, 1.f - open);
        }
    }
    float a = t - crackT;
    if (a >= 0.f) {
        float v = clamp01(a / 900.f);
        float pour = clamp01(a / 250.f) * env;
        sv.glow(sc.A, std::max(sc.halfA * 1.3f, 14.f * k), yolk, 0.35f * pour);
        sv.groundLight(feet, 20.f * k, yolk, 0.5f * pour);
        for (int i = 0; i < 10; ++i) {
            float period = 550.f + 200.f * rnd(fx.seed, i, 1);
            float u = std::fmod((a + rnd(fx.seed, i, 2) * period) / period, 1.f);
            PointF p(egg.x + srnd(fx.seed, i, 3) * std::max(sc.halfA, 10.f * k) * u, egg.y + u * (feet.y - egg.y));
            sv.taper({ p, PointF(p.x, p.y - 7.f * k) }, 3.f * k, 0.6f * k, rgb(200, 130, 30), 0.35f * bump(u) * pour, false);
            sv.taper({ p, PointF(p.x, p.y - 7.f * k) }, 2.6f * k, 0.4f * k, yolk, 0.9f * bump(u) * pour);
        }
        sv.ring(feet, (8.f + 16.f * easeOut(v)) * k, 2.6f * k, yolk, 0.7f * (1.f - v) * env, 0.42f);
        for (int i = 0; i < 4; ++i) {
            float u = std::fmod(a / 900.f + i / 4.f, 1.f);
            PointF p(sc.A.x + srnd(fx.seed, i, 8) * sc.halfA * 0.8f, sc.A.y + sc.halfA * 0.5f - u * sc.halfA * 1.6f);
            sv.glow(p, 3.f * k, rgb(255, 235, 170), bump(u) * pour);
        }
        sv.light(sc.A, yolk, (int)(4 * pour));
    }
}

// Sonic Boom: uma meia-lua de ar comprimido dispara em alta velocidade com um cone de choque atrás e estoura no alvo num anel duplo seco
void fxMv_sonic_boom(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(140.f, L / k * 0.9f);
    const Color air = rgb(190, 225, 245), airD = rgb(50, 80, 110);
    if (t < 90.f) {
        cv.glow(sc.A, 14.f * k, air, 0.6f * (1.f - t / 90.f));
        cv.ring(sc.A, (6.f + 12.f * t / 90.f) * k, 2.6f * k, air, 0.7f * (1.f - t / 90.f), 0.8f);
    }
    if (t < travel + 60.f) {
        float u = clamp01(t / travel);
        float fade = clamp01(1.f - (t - travel) / 60.f);
        PointF p(sc.A.x + d.x * u, sc.A.y + d.y * u);
        float rc = 10.f * k;
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float ang = -1.2f + 2.4f * i / 8.f;
            float c = std::cos(ang), s = std::sin(ang);
            arc.emplace_back(p.x - dir.x * rc + (dir.x * c + perp.x * s) * rc, p.y - dir.y * rc + (dir.y * c + perp.y * s) * rc);
        }
        cv.polyline(arc, 5.f * k, airD, 0.45f * fade, false);
        cv.polyline(arc, 3.6f * k, air, 0.95f * fade);
        cv.polyline(arc, 1.4f * k, WHITE, fade);
        for (int s = -1; s <= 1; s += 2) {
            PointF tip(p.x + perp.x * s * rc * 0.93f - dir.x * rc * 0.6f, p.y + perp.y * s * rc * 0.93f - dir.y * rc * 0.6f);
            float back = std::min(L * u, 40.f * k);
            PointF end(tip.x - dir.x * back + perp.x * s * back * 0.35f, tip.y - dir.y * back + perp.y * s * back * 0.35f);
            cv.taper({ tip, end }, 2.8f * k, 0.4f * k, air, 0.7f * fade);
        }
        for (int i = 1; i <= 3; ++i) {
            float uu = u - i * 0.12f;
            if (uu <= 0.f) continue;
            PointF q(sc.A.x + d.x * uu, sc.A.y + d.y * uu);
            cv.ring(q, (4.f + i * 3.f) * k, 2.f * k, air, 0.35f * fade / i, 0.8f);
        }
        cv.light(p, air, 2);
    }
    float a = t - travel;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        if (a < 60.f) {
            cv.glow(sc.B, 20.f * k, air, 0.7f * (1.f - a / 60.f));
            cv.glow(sc.B, 7.f * k, WHITE, 1.f - a / 60.f);
        }
        for (int j = 0; j < 2; ++j) {
            float u = clamp01((a - j * 70.f) / 330.f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(sc.B, (6.f + 26.f * easeOut(u)) * k, 3.2f * k * (1.f - u) + 0.5f * k, airD, 0.45f * (1.f - u), 0.75f, 0.f, 0.f, false);
            cv.ring(sc.B, (6.f + 26.f * easeOut(u)) * k, 2.6f * k * (1.f - u) + 0.4f * k, air, 0.9f * (1.f - u), 0.75f);
        }
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + 0.2f;
            float r0 = (8.f + 14.f * easeOut(v)) * k;
            PointF p0(sc.B.x + std::cos(ang) * r0, sc.B.y + std::sin(ang) * r0 * 0.8f);
            PointF p1(sc.B.x + std::cos(ang) * (r0 + 7.f * k), sc.B.y + std::sin(ang) * (r0 + 7.f * k) * 0.8f);
            cv.taper({ p1, p0 }, 2.8f * k, 0.4f * k, air, 0.85f * (1.f - v));
        }
        const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
        for (int i = 0; i < 4; ++i) {
            PointF p(feetB.x + srnd(fx.seed, i, 2) * 12.f * k, feetB.y - v * 6.f * k);
            cv.cloud(p, (4.f + 6.f * v) * k, i, i, rgb(195, 185, 170), 0.4f * bump(v), false);
        }
    }
}

// Spike Cannon: quem usa dispara espinhos para o alto e eles caem como chuva em volta do alvo, cravando no chão com poeira
void fxMv_spike_cannon(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * (float)sc.S * 0.8f;
    const Color bone = rgb(230, 218, 190), boneD = rgb(85, 72, 55);
    const float D = 1400.f;
    float out = clamp01((D - t) / 300.f);
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 55.f;
        if (a < 0.f || a > 220.f) continue;
        float u = a / 220.f;
        PointF p(sc.A.x + srnd(fx.seed, i, 1) * 6.f * k, sc.A.y - sc.halfA * 0.5f - easeIn(u) * 90.f * k);
        if (a < 50.f) cv.glow(PointF(sc.A.x, sc.A.y - sc.halfA * 0.4f), 8.f * k, rgb(255, 240, 210), 0.7f * (1.f - a / 50.f));
        cv.taper({ p, PointF(p.x, p.y + 14.f * k) }, 4.f * k, 0.6f * k, boneD, 0.6f * (1.f - u), false);
        cv.taper({ p, PointF(p.x, p.y + 12.f * k) }, 3.f * k, 0.4f * k, bone, 1.f - u);
    }
    const int N = 10;
    for (int i = 0; i < N; ++i) {
        float start = 300.f + i * 60.f + rnd(fx.seed, i, 2) * 40.f;
        float fall = 200.f;
        float a = t - start;
        if (a < -40.f) continue;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float dist = R * std::sqrt(rnd(fx.seed, i, 4));
        PointF g(feetB.x + std::cos(ang) * dist, feetB.y + std::sin(ang) * dist * 0.5f);
        float tilt = srnd(fx.seed, i, 5) * 0.25f;
        if (a < fall) {
            float u = clamp01(a / fall);
            cv.shade(g, (2.f + 4.f * u) * k, (1.f + 1.6f * u) * k, rgb(30, 25, 20), 0.35f * u);
            if (a < 0.f) continue;
            float hgt = (1.f - easeIn(u)) * 110.f * k;
            PointF tip(g.x - std::sin(tilt) * hgt, g.y - hgt);
            PointF tail(tip.x + std::sin(tilt) * -14.f * k, tip.y - 14.f * k);
            cv.taper({ tip, PointF(tip.x - std::sin(tilt) * 26.f * k, tip.y - 26.f * k) }, 2.6f * k, 0.3f * k, rgb(240, 230, 210), 0.4f, true);
            cv.taper({ tail, tip }, 4.6f * k, 0.8f * k, boneD, 0.8f, false);
            cv.taper({ tail, tip }, 3.6f * k, 0.6f * k, bone, 1.f, false);
            continue;
        }
        float h = a - fall;
        float stay = clamp01(1.f - (h - 500.f) / 250.f) * out;
        if (stay <= 0.f) continue;
        groundMark(cv, Mat::Ground, g, 5.f * k, 0.6f * stay, fx.seed + i);
        PointF base(g.x, g.y - 1.f * k);
        PointF top(g.x - std::sin(tilt) * 12.f * k, g.y - 12.f * k);
        cv.taper({ top, base }, 1.f * k, 5.f * k, boneD, 0.85f * stay, false);
        cv.taper({ top, base }, 0.8f * k, 3.8f * k, bone, stay, false);
        if (h < 60.f) cv.glow(base, 8.f * k, rgb(255, 240, 210), 0.6f * (1.f - h / 60.f));
        if (h < 400.f) {
            float u = h / 400.f;
            cv.cloud(PointF(g.x + srnd(fx.seed, i, 6) * 3.f * k, g.y - u * 6.f * k), (3.f + 6.f * u) * k, i + u, i, rgb(195, 182, 160), 0.5f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, base, fx.seed + i * 7u, h, 3, 350.f, 0.06f, 1.2f, 0.6f, g.y);
    }
}

// Spit Up: a barriga de quem usa brilha com a energia guardada, que sobe e é cuspida numa bola gosmenta que tremula e espirra no alvo, deixando uma poça
void fxMv_spit_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color goo = rgb(245, 225, 190), gooD = rgb(150, 115, 80), core = rgb(255, 240, 160);
    const float chargeT = 300.f;
    const float travel = std::max(260.f, L / k * 1.8f);
    const float D = 1100.f;
    float out = clamp01((D - t) / 300.f);
    PointF mouth(sc.A.x + dir.x * sc.halfA * 0.5f, sc.A.y - sc.halfA * 0.2f);
    if (t < chargeT) {
        float u = t / chargeT;
        PointF belly(sc.A.x, sc.A.y + sc.halfA * 0.3f);
        PointF p = lerp(belly, mouth, easeIn(u));
        cv.glow(p, (6.f + 6.f * u) * k, core, 0.5f + 0.3f * std::sin(t * 0.05f));
        cv.glow(p, 3.f * k, WHITE, 0.8f);
        cv.light(p, core, 2);
    }
    float arc = std::min(L * 0.15f, 14.f * k);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(mouth, sc.B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    float a = t - chargeT;
    if (a >= 0.f && a < travel) {
        PointF p = at(a);
        float wob = std::sin(a * 0.05f) * 0.15f;
        float r = 7.f * k;
        std::vector<PointF> tr = trailPath(at, a, 14.f, 7);
        cv.taper(tr, r * 1.6f, 1.f * k, gooD, 0.5f, false);
        cv.taper(tr, r * 1.3f, 0.8f * k, goo, 0.85f, false);
        cv.disc(p, r * (1.f + wob) + 1.2f * k, r * (1.f - wob) + 1.2f * k, a * 0.01f, gooD, 0.9f);
        cv.disc(p, r * (1.f + wob), r * (1.f - wob), a * 0.01f, goo, 1.f);
        cv.glow(p, r * 0.7f, core, 0.7f);
        cv.disc(PointF(p.x - r * 0.35f, p.y - r * 0.4f), r * 0.25f, r * 0.18f, -0.5f, WHITE, 0.9f, true);
        for (int i = 0; i < 3; ++i) {
            float back = 30.f + i * 30.f;
            if (a < back) continue;
            PointF q = at(a - back);
            q.y += (back * back) * 0.0004f * k;
            cv.disc(q, 1.8f * k, 2.2f * k, 0.f, gooD, 0.7f);
            cv.disc(q, 1.4f * k, 1.8f * k, 0.f, goo, 0.9f);
        }
        cv.light(p, core, 2);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 600.f);
        cv.shade(PointF(feetB.x, feetB.y - 1.f * k), 14.f * k * easeOut(clamp01(h / 150.f)), 5.f * k * easeOut(clamp01(h / 150.f)), gooD, 0.45f * out);
        cv.shade(PointF(feetB.x, feetB.y - 1.5f * k), 10.f * k * easeOut(clamp01(h / 150.f)), 3.5f * k * easeOut(clamp01(h / 150.f)), goo, 0.6f * out);
        if (h < 80.f) {
            cv.glow(sc.B, 20.f * k, core, 0.7f * (1.f - h / 80.f));
            cv.glow(sc.B, 7.f * k, WHITE, 1.f - h / 80.f);
        }
        for (int i = 0; i < 10; ++i) {
            float life = 420.f + 150.f * rnd(fx.seed, i, 1);
            float u = h / life;
            if (u > 1.f) continue;
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float sp = (0.08f + 0.06f * rnd(fx.seed, i, 3)) * k;
            PointF p(sc.B.x + std::cos(ang) * sp * h, sc.B.y + std::sin(ang) * sp * h * 0.6f - 0.08f * k * h + 0.0004f * k * h * h);
            p.y = std::min(p.y, feetB.y);
            float rr = (2.f + 1.5f * rnd(fx.seed, i, 4)) * k;
            cv.disc(p, rr + 0.8f * k, rr + 0.8f * k, 0.f, gooD, 0.8f * (1.f - u));
            cv.disc(p, rr, rr, 0.f, goo, 1.f - u);
        }
        cv.ring(sc.B, (6.f + 20.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, core, 0.7f * (1.f - v), 0.7f);
        cv.light(sc.B, core, (int)(3 * (1.f - v)));
    }
}

// Stomp: a sombra de um pé enorme cresce sobre o alvo, linhas de pressão descem e o pisão afunda o chão com rachaduras, ondas e poeira
void fxMv_stomp(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float hitT = 320.f;
    const float D = 900.f;
    float out = clamp01((D - t) / 300.f);
    float footR = std::max(sc.halfB * 1.1f, 16.f * k);
    if (t < hitT + 60.f) {
        float u = easeIn(clamp01(t / hitT));
        float fade = clamp01(1.f - (t - hitT) / 60.f);
        cv.shade(feetB, footR * (1.6f - 0.6f * u), footR * 0.5f * (1.6f - 0.6f * u), rgb(25, 20, 18), (0.2f + 0.45f * u) * fade);
        for (int i = 0; i < 5; ++i) {
            float x = sc.B.x + (i - 2) * footR * 0.4f;
            float top = sc.B.y - sc.halfB - (40.f - 30.f * u) * k;
            float len = (10.f + 10.f * u) * k;
            float ph = std::fmod(t / 160.f + i * 0.3f, 1.f);
            PointF a(x, top + ph * 12.f * k), b(x, top + ph * 12.f * k + len);
            cv.taper({ b, a }, 3.f * k, 0.4f * k, rgb(70, 60, 55), 0.7f * u * fade, false);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        if (a < 80.f) {
            cv.glow(feetB, 26.f * k, rgb(255, 235, 200), 0.7f * (1.f - a / 80.f));
            cv.glow(PointF(feetB.x, feetB.y - 4.f * k), 9.f * k, WHITE, 1.f - a / 80.f);
        }
        groundMark(cv, Mat::Ground, feetB, footR * 1.2f, clamp01(a / 80.f) * out, fx.seed);
        cv.shade(feetB, footR * 0.9f, footR * 0.38f, rgb(45, 35, 28), 0.55f * out);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.25f;
            float len = (footR + (8.f + 10.f * rnd(fx.seed, i, 3)) * k) * easeOut(clamp01(a / 90.f));
            PointF c0(feetB.x + std::cos(ang) * footR * 0.6f, feetB.y + std::sin(ang) * footR * 0.25f);
            PointF c1(feetB.x + std::cos(ang - 0.12f) * len * 0.8f, feetB.y + std::sin(ang - 0.12f) * len * 0.36f);
            PointF c2(feetB.x + std::cos(ang) * len * 1.15f, feetB.y + std::sin(ang) * len * 0.5f);
            cv.polyline({ c0, c1, c2 }, 2.6f * k, rgb(45, 36, 28), 0.85f * out, false);
        }
        for (int j = 0; j < 3; ++j) {
            float u = clamp01((a - j * 90.f) / 450.f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(feetB, footR * 0.7f + 34.f * k * easeOut(u), 3.4f * k * (1.f - u) + 0.5f * k, rgb(120, 98, 75), 0.7f * (1.f - u), 0.4f, 0.f, 0.f, false);
        }
        for (int i = 0; i < 12; ++i) {
            float u = clamp01((a - (i % 3) * 20.f) / 700.f);
            if (u <= 0.f) continue;
            float ang = i / 12.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (footR * 0.6f + 22.f * k * easeOut(u)), feetB.y + std::sin(ang) * (footR * 0.25f + 9.f * k * easeOut(u)) - u * 6.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(196, 184, 164), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 6, a, 9, 540.f, 0.1f, 1.8f, 0.7f, feetB.y);
        cv.light(feetB, rgb(255, 225, 180), (int)(3 * (1.f - v)));
    }
}
