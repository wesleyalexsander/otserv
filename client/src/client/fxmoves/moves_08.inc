// Lava Plume: o chão racha em brasa em volta de quem usa e explode num anel de chamas; bolhas de magma voam e caem queimando
void fxMv_lava_plume(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.95f;
    const float fade = clamp01((dur - t) / 380.f);
    const float charge = 280.f;
    float cu = easeOut(clamp01(t / charge));
    // rachaduras de magma abrindo no chão
    for (int i = 0; i < 7; ++i) {
        float ang = (i + 0.35f * srnd(fx.seed, i, 1)) / 7.f * 2.f * PI;
        float len = R * (0.35f + 0.45f * rnd(fx.seed, i, 2)) * cu;
        PointF mid(feetA.x + std::cos(ang + 0.15f) * len * 0.5f, feetA.y + std::sin(ang + 0.15f) * len * 0.25f);
        PointF tip(feetA.x + std::cos(ang) * len, feetA.y + std::sin(ang) * len * 0.5f);
        cv.polyline({ feetA, mid, tip }, 4.f * k, rgb(55, 18, 8), 0.75f * fade, false);
        cv.polyline({ feetA, mid, tip }, 2.5f * k, flameColor(0.75f), 0.9f * fade);
    }
    cv.groundLight(feetA, std::max(2.f, R * 0.7f * cu), rgb(255, 110, 30), 0.55f * fade);
    cv.light(feetA, rgb(255, 120, 40), (int)(6.f * fade));
    float a = t - charge;
    if (a < 0.f) {
        cv.glow(sc.A, sc.halfA * 1.3f, rgb(255, 120, 40), 0.45f * cu);
        return;
    }
    scorch(cv, feetA, R * 0.55f, clamp01(a / 200.f) * fade, fx.seed);
    // anel de chamas correndo pelo chão
    float v = clamp01(a / 620.f);
    float rr = R * easeOut(v);
    cv.ring(feetA, rr, 4.f * k * (1.f - v) + 1.2f * k, flameColor(0.9f), 0.8f * (1.f - v), 0.5f, 0.06f, a * 0.01f);
    for (int i = 0; i < 12; ++i) {
        float ang = i / 12.f * 2.f * PI;
        PointF p(feetA.x + std::cos(ang) * rr, feetA.y + std::sin(ang) * rr * 0.5f);
        float h = (10.f + 6.f * rnd(fx.seed, i, 3)) * k * (1.f - v * 0.5f);
        cv.flame(PointF(p.x, p.y - h * 0.6f), h * 0.45f, h, srnd(fx.seed, i, 4) * 0.3f, flameColor(0.95f - v * 0.5f), (1.f - v) * fade);
    }
    // coluna central de lava jorrando
    if (a < 500.f) {
        float u = a / 500.f;
        for (int j = 0; j < 4; ++j) {
            float hh = (14.f + 10.f * j) * k * bump(u);
            cv.flame(PointF(feetA.x + srnd(fx.seed, j, 10) * 4.f * k, feetA.y - hh * 0.7f), (8.f - j) * k, hh, srnd(fx.seed, j, 11) * 0.2f,
                     flameColor(0.95f - j * 0.12f), 0.9f * (1.f - u * 0.6f));
        }
    }
    // bolhas de magma em arco caindo em volta
    for (int i = 0; i < 9; ++i) {
        float st = rnd(fx.seed, i, 5) * 220.f;
        float fl = 420.f + 160.f * rnd(fx.seed, i, 6);
        float u = (a - st) / fl;
        if (u < 0.f) continue;
        float ang = rnd(fx.seed, i, 7) * 2.f * PI;
        float dist = R * (0.45f + 0.55f * rnd(fx.seed, i, 8));
        PointF land(feetA.x + std::cos(ang) * dist, feetA.y + std::sin(ang) * dist * 0.5f);
        float hgt = (30.f + 22.f * rnd(fx.seed, i, 9)) * k;
        if (u < 1.f) {
            auto at = [&](float ms) {
                float uu = clamp01((ms - st) / fl);
                PointF p = lerp(feetA, land, uu);
                p.y -= std::sin(uu * PI) * hgt;
                return p;
            };
            PointF p = at(a);
            cv.taper(trailPath(at, a, 16.f, 5), 6.f * k, 1.f * k, flameColor(0.55f), 0.8f);
            cv.disc(p, 3.2f * k, 3.2f * k, 0.f, rgb(140, 35, 10), 1.f);
            cv.glow(p, 4.5f * k, flameColor(0.85f), 0.9f);
        } else {
            float h = (u - 1.f) * fl;
            float w = clamp01(1.f - h / 800.f) * fade;
            cv.shade(land, 6.f * k, 3.f * k, rgb(40, 20, 15), 0.6f * w);
            cv.disc(land, 4.f * k, 2.f * k, 0.f, mix(rgb(255, 140, 40), rgb(90, 25, 10), clamp01(h / 500.f)), w);
            if (h < 320.f)
                cv.flame(PointF(land.x, land.y - 5.f * k), 3.5f * k, 7.f * k, 0.f, flameColor(0.85f - h / 640.f), 1.f - h / 320.f);
        }
    }
    // fumaça escura subindo
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((a - 120.f - i * 50.f) / 900.f);
        if (u <= 0.f) continue;
        float ang = i / 6.f * 2.f * PI;
        PointF p(feetA.x + std::cos(ang) * R * 0.5f, feetA.y + std::sin(ang) * R * 0.25f - u * 30.f * k);
        cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(60, 52, 50), 0.4f * bump(u) * fade, false);
    }
}

// Mystical Fire: chamas rosa-violeta giram na frente de quem usa, voam em espiral até o alvo e o envolvem em fogo lilás
void fxMv_mystical_fire(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.25f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color pink = rgb(255, 105, 200), violet = rgb(150, 70, 255), core = rgb(255, 225, 250);
    const float charge = 300.f;
    const float travel = std::max(260.f, L / k * 1.4f);
    const PointF orb(sc.A.x + dir.x * sc.halfA * 0.6f, sc.A.y - sc.halfA * 0.3f);
    // carga: cinco chamas pequenas girando e se juntando
    if (t < charge + 80.f) {
        float u = clamp01(t / charge);
        float out = 1.f - clamp01((t - charge) / 80.f);
        for (int i = 0; i < 5; ++i) {
            float ang = t * 0.014f + i * 2.f * PI / 5.f;
            float rr = (16.f - 11.f * easeIn(u)) * k;
            PointF p(orb.x + std::cos(ang) * rr, orb.y + std::sin(ang) * rr * 0.6f);
            cv.flame(p, 3.f * k, 6.f * k, 0.f, mix(pink, violet, i / 4.f), 0.9f * out);
        }
        cv.glow(orb, (6.f + 8.f * u) * k, violet, 0.6f * u * out);
        cv.light(orb, violet, 2);
    }
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(orb, sc.B, u);
            float w = std::sin(u * PI * 3.f) * 9.f * k * (1.f - u);
            p.x += perp.x * w;
            p.y += perp.y * w - std::sin(u * PI) * 10.f * k;
            return p;
        };
        PointF p = at(a);
        PointF q = at(std::max(0.f, a - 10.f));
        float sway = std::atan2(p.y - q.y, p.x - q.x) - PI * 0.5f;
        cv.taper(trailPath(at, a, 16.f, 8), 13.f * k, 1.f * k, violet, 0.7f);
        cv.taper(trailPath(at, a, 11.f, 6), 7.f * k, 0.5f * k, pink, 0.9f);
        cv.flame(p, 6.f * k, 11.f * k, sway, pink, 0.95f);
        cv.flame(p, 3.f * k, 6.f * k, sway, core, 0.9f);
        cv.glow(p, 15.f * k, violet, 0.5f);
        cv.light(p, violet, 3);
    }
    float h = a - travel;
    if (h < 0.f) return;
    float v = clamp01(h / 750.f);
    float fade = clamp01((dur - t) / 300.f);
    if (h < 80.f) {
        cv.glow(sc.B, 26.f * k, pink, 0.6f * (1.f - h / 80.f));
        cv.glow(sc.B, 9.f * k, core, 1.f - h / 80.f);
    }
    groundMark(cv, Mat::Fire, feetB, 11.f * k, clamp01(h / 150.f) * fade, fx.seed);
    // chamas lilás subindo em espiral em volta do alvo
    for (int i = 0; i < 9; ++i) {
        float u = clamp01((h - i * 25.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = i / 9.f * 2.f * PI + h * 0.006f;
        float rr = sc.halfB * (0.75f - 0.35f * u);
        PointF p(sc.B.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.4f - u * sc.halfB * 1.8f);
        Color c = mix(pink, violet, rnd(fx.seed, i, 3));
        cv.flame(p, 4.5f * k * (1.f - u * 0.5f), 9.f * k, srnd(fx.seed, i, 4) * 0.3f, c, bump(u) * 0.95f);
        cv.flame(p, 2.f * k, 4.5f * k, 0.f, core, bump(u) * 0.7f);
    }
    for (int j = 0; j < 2; ++j) {
        float u = clamp01((h - j * 180.f) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(PointF(sc.B.x, feetB.y - u * sc.halfB * 1.6f), sc.halfB * (0.9f - 0.4f * u), 2.6f * k, violet, 0.7f * (1.f - u), 0.4f);
    }
    cv.sparks(sc.B, fx.seed + 7u, 8, h, 520.f, 0.1f, pink, 0.7f, 0.0002f);
    cv.light(sc.B, violet, (int)(4.f * (1.f - v)));
}

// Overheat: quem usa fica em brasa branca, solta um rio de fogo grosso que explode no alvo e depois solta vapor (perde força)
void fxMv_overheat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float charge = 450.f;
    const float travel = std::max(180.f, L / k * 0.9f);
    // carga: corpo em brasa, chamas subindo pelo corpo e anel de calor no chão
    float cu = clamp01(t / charge);
    float cfade = clamp01(1.f - (t - charge) / 220.f);
    if (cfade > 0.f) {
        cv.glow(A, sc.halfA * (1.f + 0.5f * cu), mix(rgb(255, 120, 40), rgb(255, 240, 210), cu), 0.5f * cu * cfade);
        for (int i = 0; i < 8; ++i) {
            float u = std::fmod(t * 0.0025f + rnd(fx.seed, i, 1), 1.f);
            PointF p(A.x + srnd(fx.seed, i, 2) * sc.halfA * 0.8f, feetA.y - u * sc.halfA * 2.4f);
            cv.flame(p, 4.f * k * (1.f - u * 0.5f), 8.f * k, srnd(fx.seed, i, 3) * 0.2f, flameColor(0.6f + 0.4f * cu - u * 0.3f), bump(u) * cu * cfade);
        }
        cv.ring(feetA, sc.halfA * (0.8f + 0.5f * cu), 2.6f * k, flameColor(0.8f), 0.5f * cu * cfade, 0.45f, 0.05f, t * 0.02f);
        cv.groundLight(feetA, sc.halfA * 1.4f, rgb(255, 130, 40), 0.5f * cu * cfade);
        cv.light(A, rgb(255, 140, 50), (int)(5.f * cu * cfade));
    }
    float a = t - charge;
    // rio de fogo
    if (a >= 0.f && a < travel + 160.f) {
        float head = clamp01(a / travel);
        float tailU = clamp01((a - 160.f) / travel);
        PointF front = lerp(A, B, head), back = lerp(A, B, tailU);
        std::vector<PointF> pts;
        for (int j = 0; j <= 6; ++j) {
            PointF p = lerp(front, back, j / 6.f);
            float w = std::sin(j * 1.3f + a * 0.03f) * 3.f * k;
            pts.emplace_back(p.x + perp.x * w, p.y + perp.y * w);
        }
        cv.taper(pts, 32.f * k, 12.f * k, flameColor(0.45f), 0.8f);
        cv.taper(pts, 19.f * k, 6.f * k, flameColor(0.75f), 0.9f);
        cv.taper(pts, 8.f * k, 2.f * k, flameColor(1.f), 1.f);
        for (int j = 0; j < 5; ++j) {
            PointF p = lerp(front, back, (j + 0.5f) / 5.f);
            cv.flame(PointF(p.x, p.y - 4.f * k), (7.f - j) * k, (12.f - j) * k, srnd(fx.seed, j, 4) * 0.3f, flameColor(0.8f - j * 0.08f), 0.8f);
        }
        cv.glow(front, 24.f * k, rgb(255, 160, 60), 0.6f);
        cv.glow(front, 8.f * k, rgb(255, 245, 220), 0.9f);
        cv.light(front, rgb(255, 140, 50), 5);
    }
    // explosão no alvo
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 900.f);
        float fade = clamp01((dur - t) / 350.f);
        scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 20.f * k, clamp01(h / 120.f) * fade, fx.seed);
        if (h < 90.f) {
            cv.glow(B, 44.f * k, rgb(255, 200, 120), 0.7f * (1.f - h / 90.f));
            cv.glow(B, 14.f * k, rgb(255, 250, 235), 1.f - h / 90.f);
        }
        cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 0.8f * k, flameColor(0.85f), 0.8f * (1.f - v), 0.5f);
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((h - (i % 3) * 30.f) / 650.f);
            if (u <= 0.f || u >= 1.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(B.x + std::cos(ang) * (6.f + 14.f * u) * k, feetB.y + std::sin(ang) * (3.f + 6.f * u) * k - u * 26.f * k);
            cv.flame(p, (9.f - 4.f * u) * k, (16.f - 4.f * u) * k, srnd(fx.seed, i, 5) * 0.35f, flameColor(0.95f - u * 0.6f), 1.f - u);
        }
        burst(cv, Mat::Fire, fx.color, B, fx.seed + 3u, h, 10, 620.f, 0.15f, 2.3f, 0.5f, feetB.y);
        for (int i = 0; i < 5; ++i) {
            float u = clamp01((h - 150.f - i * 40.f) / 800.f);
            if (u <= 0.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 6) * 12.f * k, B.y - 8.f * k - u * 34.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(55, 50, 48), 0.45f * bump(u) * fade, false);
        }
        cv.light(B, rgb(255, 130, 40), (int)(7.f * (1.f - v)));
    }
    // recuo: vapor cinza saindo de quem usa (o calor se esgotou)
    float s = t - (charge + travel + 150.f);
    if (s > 0.f) {
        for (int i = 0; i < 5; ++i) {
            float u = clamp01((s - i * 70.f) / 700.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(A.x + srnd(fx.seed, i, 8) * sc.halfA * 0.7f, A.y - u * sc.halfA * 1.8f);
            cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(150, 145, 140), 0.45f * bump(u), false);
        }
    }
}

// Pyro Ball: uma pedrinha pega fogo no pé de quem usa, vira uma bola em chamas e é chutada em arco até explodir no alvo
void fxMv_pyro_ball(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF ball0(feetA.x + dir.x * 8.f * k, feetA.y - 4.f * k + dir.y * 4.f * k);
    const float ignite = 340.f, travel = 230.f;
    auto fireBall = [&](const PointF& p, float r, float spin, float al) {
        cv.glow(p, r * 2.2f, rgb(255, 130, 40), 0.5f * al);
        cv.disc(p, r, r, 0.f, rgb(150, 40, 10), al);
        cv.disc(p, r * 0.8f, r * 0.8f, 0.f, flameColor(0.8f), al, true);
        for (int j = 0; j < 4; ++j) {
            float ang = spin + j * PI * 0.5f;
            cv.line(PointF(p.x + std::cos(ang) * r * 0.2f, p.y + std::sin(ang) * r * 0.2f),
                    PointF(p.x + std::cos(ang) * r * 0.85f, p.y + std::sin(ang) * r * 0.85f), 2.5f * k, flameColor(1.f), 0.8f * al);
        }
        cv.flame(PointF(p.x, p.y - r * 0.8f), r * 0.9f, r * 1.6f, 0.f, flameColor(0.85f), 0.85f * al);
    };
    // pedrinha acendendo e quicando no pé
    if (t < ignite) {
        float u = t / ignite;
        float hop = std::fabs(std::sin(u * PI * 2.f)) * 6.f * k * (1.f - u);
        PointF p(ball0.x, ball0.y - hop);
        cv.shade(PointF(ball0.x, ball0.y + 3.f * k), 5.f * k, 2.f * k, rgb(30, 25, 20), 0.4f);
        cv.disc(p, 3.5f * k, 3.5f * k, 0.f, mix(rgb(110, 100, 90), rgb(220, 90, 30), u), 1.f);
        cv.glow(p, (2.f + 6.f * u) * k, flameColor(0.6f + 0.4f * u), u);
        if (u > 0.4f) fireBall(p, 4.f * k, t * 0.03f, (u - 0.4f) / 0.6f);
        cv.light(p, rgb(255, 130, 40), (int)(3.f * u));
        return;
    }
    float a = t - ignite;
    if (a < travel) {
        // chute: poeira e clarão no pé
        if (a < 80.f) cv.glow(ball0, 12.f * k, rgb(255, 200, 140), 0.6f * (1.f - a / 80.f));
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(ball0, sc.B, u);
            p.y -= std::sin(u * PI) * std::min(L * 0.35f, 22.f * k);
            return p;
        };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 14.f, 7), 14.f * k, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 0.9f);
        fireBall(p, 5.f * k, a * 0.04f, 1.f);
        cv.light(p, rgb(255, 130, 40), 4);
        return;
    }
    float h = a - travel;
    float v = clamp01(h / 600.f);
    float fade = clamp01((dur - t) / 300.f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 11.f * k, clamp01(h / 100.f) * fade, fx.seed);
    if (h < 70.f) {
        cv.glow(sc.B, 28.f * k, rgb(255, 190, 110), 0.7f * (1.f - h / 70.f));
        cv.glow(sc.B, 8.f * k, rgb(255, 250, 230), 1.f - h / 70.f);
    }
    cv.ring(sc.B, (5.f + 20.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, flameColor(0.9f), 0.8f * (1.f - v), 0.7f);
    for (int i = 0; i < 7; ++i) {
        float u = clamp01((h - (i % 2) * 40.f) / 500.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF p(sc.B.x + srnd(fx.seed, i, 2) * 10.f * k, sc.B.y + 4.f * k - u * 18.f * k);
        cv.flame(p, (7.f - 3.f * u) * k, (12.f - 2.f * u) * k, srnd(fx.seed, i, 3) * 0.3f, flameColor(0.9f - 0.6f * u), 1.f - u);
    }
    burst(cv, Mat::Fire, fx.color, sc.B, fx.seed + 9u, h, 8, 500.f, 0.12f, 1.8f, 0.55f, feetB.y);
    cv.sparks(sc.B, fx.seed + 4u, 7, h, 420.f, 0.13f, rgb(255, 170, 70), 0.55f);
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((h - 100.f - i * 60.f) / 600.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(sc.B.x + srnd(fx.seed, i, 7) * 8.f * k, sc.B.y - 6.f * k - u * 20.f * k), (4.f + 7.f * u) * k, i + u, i,
                 rgb(60, 55, 52), 0.4f * bump(u), false);
    }
    cv.light(sc.B, rgb(255, 130, 40), (int)(5.f * (1.f - v)));
}

// Raging Fury: quem usa é tomado por labaredas vermelhas e golpeia o alvo três vezes seguidas com cortes de fogo
void fxMv_raging_fury(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float fade = clamp01((dur - t) / 300.f);
    // fúria: labaredas vermelhas cobrindo quem usa
    float aura = clamp01(t / 150.f) * fade;
    cv.glow(sc.A, sc.halfA * 1.4f, rgb(230, 50, 20), 0.4f * aura);
    for (int i = 0; i < 7; ++i) {
        float u = std::fmod(t * 0.003f + rnd(fx.seed, i, 1), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 0.7f, feetA.y - u * sc.halfA * 2.2f);
        cv.flame(p, 5.f * k * (1.f - u * 0.5f), 10.f * k, std::sin(t * 0.02f + i) * 0.25f,
                 mix(rgb(200, 30, 10), flameColor(0.8f), 1.f - u), bump(u) * aura);
    }
    cv.light(sc.A, rgb(230, 60, 20), (int)(4.f * aura));
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 12.f * k, clamp01((t - 200.f) / 200.f) * fade, fx.seed);
    // três cortes de fogo, alternando a diagonal
    for (int s = 0; s < 3; ++s) {
        float a = t - (180.f + s * 230.f);
        if (a < 0.f || a > 520.f) continue;
        float sgn = (s % 2) ? -1.f : 1.f;
        float span = sc.halfB * 1.1f + 8.f * k;
        PointF c(sc.B.x + srnd(fx.seed, s, 3) * 4.f * k, sc.B.y + srnd(fx.seed, s, 4) * 4.f * k);
        PointF p0(c.x - span * sgn, c.y - span * 0.8f), p1(c.x + span * sgn, c.y + span * 0.8f);
        float sweep = easeOut(clamp01(a / 90.f));
        float out = clamp01(1.f - (a - 90.f) / 260.f);
        PointF tip = lerp(p0, p1, sweep);
        if (out > 0.f) {
            cv.taper({ tip, lerp(p0, tip, 0.5f), p0 }, 9.f * k, 1.f * k, rgb(120, 20, 10), 0.6f * out, false);
            cv.taper({ tip, lerp(p0, tip, 0.5f), p0 }, 6.f * k, 1.f * k, flameColor(0.7f), out);
            cv.taper({ tip, lerp(p0, tip, 0.6f), p0 }, 2.6f * k, 0.5f * k, flameColor(1.f), out);
            for (int j = 0; j < 3; ++j) {
                PointF fp = lerp(p0, tip, 0.3f + 0.3f * j);
                cv.flame(PointF(fp.x, fp.y - 4.f * k), 4.f * k, 8.f * k, 0.f, flameColor(0.8f), 0.8f * out);
            }
        }
        if (a < 70.f) {
            cv.glow(c, 22.f * k, rgb(255, 120, 50), 0.6f * (1.f - a / 70.f));
            cv.glow(c, 7.f * k, rgb(255, 240, 210), 1.f - a / 70.f);
        }
        cv.sparks(c, fx.seed + 13u * s, 6, a, 380.f, 0.13f, rgb(255, 120, 40), 0.5f);
        cv.light(c, rgb(255, 90, 30), (int)(4.f * out));
    }
    // brasa final subindo do alvo
    float e = t - 700.f;
    if (e > 0.f) {
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((e - i * 50.f) / 500.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(sc.B.x + srnd(fx.seed, i, 9) * 9.f * k, sc.B.y + 6.f * k - u * 20.f * k);
            cv.flame(p, 5.f * k * (1.f - u * 0.4f), 10.f * k, 0.f, flameColor(0.8f - 0.5f * u), 1.f - u);
        }
        burst(cv, Mat::Fire, fx.color, sc.B, fx.seed + 21u, e, 6, 450.f, 0.1f, 1.6f, 0.5f, feetB.y);
    }
    (void)dir;
}

// Sacred Fire: um pilar de fogo dourado e branco sobe do chão sob o alvo, com faíscas de brilho furta-cor
void fxMv_sacred_fire(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color gold = rgb(255, 200, 70), pale = rgb(255, 245, 205);
    const float fade = clamp01((dur - t) / 380.f);
    // sinal: clarão dourado em quem usa
    if (t < 220.f) {
        float u = t / 220.f;
        cv.glow(sc.A, (8.f + 10.f * u) * k, gold, 0.6f * bump(u));
        cv.ring(PointF(sc.A.x, sc.A.y + sc.halfA), (6.f + 10.f * u) * k, 2.5f * k, gold, 0.7f * (1.f - u), 0.45f);
    }
    float a = t - 150.f;
    if (a < 0.f) return;
    float rise = easeOut(clamp01(a / 260.f));
    float height = sc.halfB * 2.6f + 26.f * k;
    // círculo dourado no chão e chão queimado
    groundMark(cv, Mat::Fire, feetB, 14.f * k, clamp01(a / 200.f) * fade, fx.seed);
    cv.ring(feetB, 15.f * k, 3.f * k, gold, 0.85f * fade * rise, 0.45f, 0.f, 0.f);
    cv.ring(feetB, 11.f * k, 2.5f * k, rgb(255, 150, 40), 0.6f * fade * rise, 0.45f, 0.04f, a * 0.02f);
    cv.groundLight(feetB, 22.f * k, gold, 0.6f * fade);
    // pilar: chamas empilhadas que tremulam
    for (int j = 0; j < 6; ++j) {
        float u = (j + 0.5f) / 6.f;
        if (u > rise) continue;
        float y = feetB.y - u * height;
        float w = (12.f - 6.f * u) * k * (0.9f + 0.1f * std::sin(a * 0.03f + j));
        for (int s = -1; s <= 1; s += 2) {
            PointF p(sc.B.x + s * w * 0.35f + std::sin(a * 0.02f + j * 1.7f) * 2.f * k, y);
            cv.flame(p, w * 0.6f, height / 6.f * 0.9f, s * 0.15f, mix(rgb(255, 140, 40), gold, u), 0.85f * fade);
        }
        cv.flame(PointF(sc.B.x, y), w * 0.35f, height / 6.f * 0.8f, 0.f, pale, 0.9f * fade);
    }
    cv.glow(PointF(sc.B.x, feetB.y - height * 0.4f * rise), height * 0.45f, gold, 0.45f * fade);
    // brilhos furta-cor subindo
    for (int i = 0; i < 10; ++i) {
        float u = std::fmod(a * 0.0014f + rnd(fx.seed, i, 1), 1.f);
        float ang = rnd(fx.seed, i, 2) * 2.f * PI + a * 0.004f;
        PointF p(sc.B.x + std::cos(ang) * 14.f * k, feetB.y + std::sin(ang) * 5.f * k - u * height);
        Color c = mix(hue(rnd(fx.seed, i, 3)), pale, 0.4f);
        cv.glow(p, 3.f * k, c, bump(u) * fade);
        cv.glow(p, 1.2f * k, WHITE, bump(u) * fade);
    }
    if (a < 90.f) cv.glow(sc.B, 30.f * k, pale, 0.6f * (1.f - a / 90.f));
    cv.light(sc.B, rgb(255, 190, 80), (int)(7.f * fade * rise));
}

// Temper Flare: quem usa estoura num anel de fogo de raiva, avança deixando um rastro em chamas e acerta com uma estrela de labaredas
void fxMv_temper_flare(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float flare = 190.f, dash = 130.f;
    // estouro de raiva: anel vermelho e veias de fogo
    if (t < flare + 120.f) {
        float u = clamp01(t / flare);
        float out = clamp01(1.f - (t - flare) / 120.f);
        cv.glow(sc.A, sc.halfA * (0.8f + 0.6f * u), rgb(255, 70, 20), 0.55f * out);
        cv.ring(sc.A, sc.halfA * (0.5f + 0.9f * easeOut(u)), 3.f * k, rgb(255, 80, 30), 0.85f * out, 0.8f, 0.12f, t * 0.04f);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + 0.3f;
            PointF p(sc.A.x + std::cos(ang) * sc.halfA * 0.9f * u, sc.A.y + std::sin(ang) * sc.halfA * 0.7f * u);
            cv.flame(p, 3.5f * k, 8.f * k, ang + PI * 0.5f, flameColor(0.85f), 0.8f * out);
        }
        cv.light(sc.A, rgb(255, 80, 30), (int)(4.f * out));
    }
    float a = t - flare;
    if (a < 0.f) return;
    // rastro de fogo da investida
    if (a < dash + 220.f) {
        float head = clamp01(a / dash);
        float out = clamp01(1.f - (a - dash) / 220.f);
        PointF front = lerp(sc.A, sc.B, head * 0.85f);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, sc.halfA * 1.2f, 4.f * k, flameColor(0.55f), 0.6f * out);
        cv.taper({ front, lerp(sc.A, front, 0.6f), sc.A }, sc.halfA * 0.6f, 2.f * k, flameColor(0.9f), 0.8f * out);
        for (int i = 0; i < 4; ++i) {
            PointF g = lerp(feetA, feetB, (i + 0.5f) / 4.f * head * 0.85f);
            cv.flame(PointF(g.x, g.y - 5.f * k), 4.f * k, 8.f * k * out, 0.f, flameColor(0.7f), 0.8f * out);
        }
    }
    float h = a - dash;
    if (h < 0.f) return;
    float v = clamp01(h / 520.f);
    float fade = clamp01((dur - t) / 260.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 10.f * k, clamp01(h / 100.f) * fade, fx.seed);
    if (h < 70.f) {
        cv.glow(hit, 26.f * k, rgb(255, 140, 60), 0.7f * (1.f - h / 70.f));
        cv.glow(hit, 8.f * k, rgb(255, 245, 220), 1.f - h / 70.f);
    }
    // estrela de labaredas apontando para fora
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
        float r = (6.f + 16.f * easeOut(v)) * k;
        PointF p(hit.x + std::cos(ang) * r, hit.y + std::sin(ang) * r * 0.8f);
        cv.flame(p, 4.5f * k * (1.f - v), 10.f * k * (1.f - v * 0.5f), ang + PI * 0.5f, flameColor(0.95f - 0.6f * v), 1.f - v);
    }
    cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.5f * k, rgb(255, 110, 40), 0.8f * (1.f - v), 0.6f);
    cv.sparks(hit, fx.seed + 5u, 8, h, 400.f, 0.14f, rgb(255, 150, 60), 0.5f);
    cv.light(hit, rgb(255, 110, 40), (int)(5.f * (1.f - v)));
    (void)perp;
}

// Will-O-Wisp: três fogos-fátuos azul-violeta flutuam ondulando até o alvo, rodeiam o corpo e afundam nele queimando
void fxMv_will_o_wisp(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color blue = rgb(90, 130, 255), cyan = rgb(120, 230, 255), deep = rgb(70, 40, 160);
    const float travel = std::max(450.f, L / k * 2.2f);
    for (int w = 0; w < 3; ++w) {
        float st = w * 140.f;
        float a = t - st;
        if (a < 0.f) continue;
        float ph0 = w * 2.f * PI / 3.f;
        PointF start(sc.A.x + std::cos(ph0) * 12.f * k, sc.A.y - sc.halfA * 0.4f + std::sin(ph0) * 6.f * k);
        auto at = [&](float ms) {
            if (ms < travel) {
                float u = clamp01(ms / travel);
                PointF p = lerp(start, sc.B, easeOut(u) * 0.85f + u * 0.15f);
                float wv = std::sin(u * PI * 4.f + ph0) * 8.f * k * (1.f - u * 0.6f);
                p.x += perp.x * wv;
                p.y += perp.y * wv - std::sin(u * PI) * 12.f * k;
                return p;
            }
            float o = ms - travel;
            float ang = ph0 + o * 0.012f;
            float rr = std::max(0.f, sc.halfB * 0.9f * (1.f - o / 500.f));
            return PointF(sc.B.x + std::cos(ang) * rr, sc.B.y + std::sin(ang) * rr * 0.45f);
        };
        float life = travel + 500.f;
        if (a > life + 300.f) continue;
        if (a < life) {
            PointF p = at(a);
            float flick = 0.85f + 0.15f * std::sin(a * 0.05f + w * 2.f);
            cv.taper(trailPath(at, a, 22.f, 8), 9.f * k, 1.f * k, blue, 0.45f);
            cv.glow(p, 13.f * k, blue, 0.4f * flick);
            cv.flame(p, 5.f * k * flick, 9.f * k, std::sin(a * 0.01f + w) * 0.3f, blue, 0.9f);
            cv.flame(PointF(p.x, p.y + 1.f * k), 3.f * k, 5.5f * k, 0.f, cyan, 0.85f);
            cv.disc(PointF(p.x, p.y + 2.f * k), 1.6f * k, 2.f * k, 0.f, deep, 0.7f);
            cv.light(p, blue, 2);
        } else {
            // afunda no alvo: clarão frio
            float u = (a - life) / 300.f;
            cv.glow(sc.B, (14.f - 6.f * u) * k, blue, 0.6f * (1.f - u));
            cv.sparks(sc.B, fx.seed + 17u * w, 5, a - life, 300.f, 0.07f, cyan, 0.8f, 0.f);
        }
    }
    // queimadura fria: chamas azuladas lambendo o corpo do alvo no fim
    float e = t - (travel + 600.f);
    if (e > 0.f) {
        float fade = clamp01((dur - t) / 300.f);
        for (int i = 0; i < 5; ++i) {
            float u = std::fmod(e * 0.002f + rnd(fx.seed, i, 3), 1.f);
            PointF p(sc.B.x + srnd(fx.seed, i, 4) * sc.halfB * 0.6f, feetB.y - u * sc.halfB * 1.8f);
            cv.flame(p, 3.5f * k, 7.f * k, 0.f, mix(blue, cyan, u), bump(u) * fade);
        }
        cv.groundLight(feetB, 14.f * k, blue, 0.4f * fade);
    }
}

// Acrobatics: quem usa vira um vulto azul-claro que quica em zigue-zague em volta do alvo e acerta de três ângulos
void fxMv_acrobatics(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(130, 210, 255), edge = rgb(40, 100, 170);
    const float R = sc.halfB + 14.f * k;
    // pontos de pulo: sai de quem usa, passa por cima/lados do alvo e volta
    const PointF P[5] = {
        sc.A,
        PointF(sc.B.x - R, sc.B.y - R * 0.9f),
        PointF(sc.B.x + R, sc.B.y - R * 0.3f),
        PointF(sc.B.x - R * 0.6f, sc.B.y + R * 0.5f),
        PointF(sc.B.x + R * 0.3f, sc.B.y - R * 1.1f),
    };
    const float seg = 140.f;
    auto at = [&](float ms) {
        float s = clamp01(ms / (seg * 4.f)) * 4.f;
        int i = std::min(3, (int)s);
        float u = s - i;
        PointF p = lerp(P[i], P[i + 1], u);
        p.y -= std::sin(u * PI) * 10.f * k;
        return p;
    };
    float tm = std::min(t, seg * 4.f);
    if (t < seg * 4.f + 250.f) {
        float out = clamp01(1.f - (t - seg * 4.f) / 250.f);
        std::vector<PointF> trail = trailPath(at, tm, 18.f, 10);
        cv.taper(trail, 12.f * k, 1.f * k, edge, 0.45f * out, false);
        cv.taper(trail, 8.f * k, 0.8f * k, sky, 0.85f * out);
        PointF p = at(tm);
        cv.glow(p, 10.f * k, sky, 0.6f * out);
        cv.glow(p, 3.5f * k, WHITE, 0.9f * out);
        // fantasmas do vulto atrás
        for (int g = 1; g <= 3; ++g) {
            PointF q = at(std::max(0.f, tm - g * 40.f));
            cv.disc(q, 6.f * k, 6.f * k, 0.f, sky, 0.25f * out / g, true);
        }
    }
    // três toques ao passar pelo alvo
    for (int s = 1; s <= 3; ++s) {
        float a = t - s * seg - seg * 0.5f;
        if (a < 0.f || a > 380.f) continue;
        float v = a / 380.f;
        PointF mid = lerp(P[s], P[s + 1], 0.5f);
        PointF hit = lerp(sc.B, mid, 0.35f);
        if (a < 60.f) {
            cv.glow(hit, 16.f * k, sky, 0.6f * (1.f - a / 60.f));
            cv.glow(hit, 5.f * k, WHITE, 1.f - a / 60.f);
        }
        cv.ring(hit, (4.f + 14.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.4f * k, edge, 0.7f * (1.f - v), 0.7f);
        for (int j = 0; j < 4; ++j) {
            float ang = j / 4.f * 2.f * PI + s;
            float r0 = (4.f + 6.f * v) * k, r1 = (10.f + 12.f * v) * k;
            cv.line(PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0),
                    PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), 2.5f * k, sky, 0.9f * (1.f - v));
        }
    }
    // poeira leve nos pés do alvo
    float e = t - seg * 2.f;
    if (e > 0.f) {
        float fade = clamp01((dur - t) / 300.f);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((e - i * 40.f) / 600.f);
            if (u <= 0.f) continue;
            float ang = i / 4.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 12.f * u) * k, feetB.y + std::sin(ang) * 4.f * k - u * 6.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(196, 186, 168), 0.45f * bump(u) * fade, false);
        }
    }
}

// Aerial Ace: avanço tão rápido que só deixa riscos de vento e um único corte em lua crescente que cruza o alvo
void fxMv_aerial_ace(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color sky = rgb(170, 225, 255), edge = rgb(40, 90, 160);
    const float dash = 110.f;
    // riscos de velocidade
    if (t < dash + 200.f) {
        float head = clamp01(t / dash);
        float out = clamp01(1.f - (t - dash) / 200.f);
        PointF front = lerp(sc.A, sc.B, head);
        for (int i = 0; i < 7; ++i) {
            float lane = srnd(fx.seed, i, 1) * std::max(sc.halfA, 10.f * k);
            float len = (0.4f + 0.4f * rnd(fx.seed, i, 2)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ PointF(a.x, a.y + 1.f * k), PointF(b.x, b.y + 1.f * k) }, 3.4f * k, 0.4f * k, edge, 0.35f * out, false);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, sky, 0.9f * out);
        }
    }
    float a = t - dash;
    if (a < 0.f) return;
    float fade = clamp01((dur - t) / 250.f);
    // o corte: arco que se revela de um lado ao outro do alvo
    float sweep = easeOut(clamp01(a / 110.f));
    float out = clamp01(1.f - (a - 110.f) / 380.f) * fade;
    float r = sc.halfB + 12.f * k;
    float base = std::atan2(dir.y, dir.x) + PI;
    PointF c(sc.B.x - std::cos(base) * r * 0.55f, sc.B.y - std::sin(base) * r * 0.55f);
    std::vector<PointF> arc;
    const int N = 9;
    for (int j = N; j >= 0; --j) {
        float u = j / (float)N * sweep;
        float ang = base - 1.3f + 2.6f * u;
        arc.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r * 0.75f);
    }
    if (out > 0.f) {
        cv.taper(arc, 10.f * k, 1.f * k, edge, 0.55f * out, false);
        cv.taper(arc, 6.5f * k, 0.8f * k, sky, out);
        cv.taper(arc, 2.6f * k, 0.4f * k, WHITE, out);
    }
    if (a > 60.f && a < 260.f) {
        float g = (a - 60.f) / 200.f;
        // brilho de lâmina na ponta: estrela de quatro pontas
        PointF tip = arc.front();
        float s = 12.f * k * bump(g);
        cv.line(PointF(tip.x - s, tip.y), PointF(tip.x + s, tip.y), 2.5f * k, sky, bump(g));
        cv.line(PointF(tip.x, tip.y - s), PointF(tip.x, tip.y + s), 2.5f * k, sky, bump(g));
        cv.glow(tip, 4.f * k, WHITE, bump(g));
    }
    if (a < 70.f) cv.glow(sc.B, 20.f * k, sky, 0.6f * (1.f - a / 70.f));
    // rajada que passa pelo alvo
    float v = clamp01(a / 450.f);
    cv.ring(sc.B, (6.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, edge, 0.6f * (1.f - v), 0.6f);
    burst(cv, Mat::Flying, fx.color, sc.B, fx.seed + 2u, a, 6, 420.f, 0.1f, 1.4f, 0.4f);
}

// Aeroblast: um vórtice de ar se forma na frente de quem usa e dispara como broca de vento em hélice, estourando num ciclone no alvo
void fxMv_aeroblast(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(160, 220, 255), deep = rgb(50, 110, 200), pale = rgb(230, 245, 255);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float charge = 320.f;
    const float travel = std::max(200.f, L / k * 1.0f);
    const PointF mouth(sc.A.x + dir.x * sc.halfA * 0.7f, sc.A.y + dir.y * sc.halfA * 0.5f);
    // carga: ar sendo sugado em espiral
    if (t < charge + 60.f) {
        float u = clamp01(t / charge);
        float out = clamp01(1.f - (t - charge) / 60.f);
        for (int i = 0; i < 6; ++i) {
            std::vector<PointF> sp;
            for (int j = 0; j < 5; ++j) {
                float rr = (22.f - 16.f * u) * k * (1.f - j * 0.15f);
                float ang = i / 6.f * 2.f * PI + t * 0.012f + j * 0.45f;
                sp.emplace_back(mouth.x + std::cos(ang) * rr, mouth.y + std::sin(ang) * rr * 0.6f);
            }
            cv.taper(sp, 3.f * k, 0.6f * k, sky, 0.75f * u * out);
        }
        cv.glow(mouth, (5.f + 9.f * u) * k, pale, 0.6f * u * out);
        cv.light(mouth, sky, 2);
    }
    float a = t - charge;
    if (a >= 0.f && a < travel + 140.f) {
        float head = clamp01(a / travel);
        float out = clamp01(1.f - (a - travel) / 140.f);
        PointF front = lerp(mouth, sc.B, head);
        // núcleo do jato
        cv.taper({ front, lerp(mouth, front, 0.5f), mouth }, 14.f * k, 6.f * k, deep, 0.35f * out, false);
        cv.taper({ front, lerp(mouth, front, 0.5f), mouth }, 9.f * k, 3.f * k, sky, 0.7f * out);
        // três fios em hélice girando em volta do núcleo
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> hx;
            for (int j = 0; j <= 10; ++j) {
                float u = j / 10.f;
                PointF p = lerp(front, mouth, u);
                float ang = s * 2.f * PI / 3.f - a * 0.03f + u * L / (10.f * k);
                float rr = 8.f * k * (0.5f + 0.5f * (1.f - u));
                p.x += perp.x * std::cos(ang) * rr;
                p.y += perp.y * std::cos(ang) * rr + std::sin(ang) * rr * 0.3f;
                hx.push_back(p);
            }
            cv.taper(hx, 3.f * k, 1.f * k, pale, 0.9f * out);
        }
        cv.glow(front, 12.f * k, sky, 0.6f * out);
        cv.light(front, sky, 3);
    }
    float h = a - travel;
    if (h < 0.f) return;
    float v = clamp01(h / 800.f);
    float fade = clamp01((dur - t) / 300.f);
    if (h < 80.f) {
        cv.glow(sc.B, 30.f * k, sky, 0.7f * (1.f - h / 80.f));
        cv.glow(sc.B, 10.f * k, pale, 1.f - h / 80.f);
    }
    // ciclone abrindo no chão (raio do golpe)
    for (int j = 0; j < 2; ++j) {
        float u = clamp01((h - j * 120.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetB, R * easeOut(u), 3.f * k * (1.f - u) + 0.6f * k, deep, 0.6f * (1.f - u), 0.5f, 0.05f, h * 0.01f, false);
        cv.ring(feetB, R * easeOut(u) * 0.97f, 2.f * k, sky, 0.7f * (1.f - u), 0.5f, 0.05f, h * 0.01f);
    }
    // arcos de vento girando em volta do alvo
    for (int i = 0; i < 5; ++i) {
        std::vector<PointF> sp;
        float rr = R * (0.3f + 0.12f * i) * (0.5f + 0.5f * easeOut(v));
        for (int j = 0; j < 5; ++j) {
            float ang = i * 1.3f + h * 0.012f - j * 0.3f;
            sp.emplace_back(sc.B.x + std::cos(ang) * rr, feetB.y - i * 3.f * k + std::sin(ang) * rr * 0.45f);
        }
        cv.taper(sp, 3.2f * k, 0.6f * k, sky, 0.8f * (1.f - v) * fade);
    }
    // poeira arrastada pelo vento
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((h - (i % 3) * 30.f) / 700.f);
        if (u <= 0.f) continue;
        float ang = i / 8.f * 2.f * PI + u * 1.2f;
        PointF p(feetB.x + std::cos(ang) * R * 0.8f * easeOut(u), feetB.y + std::sin(ang) * R * 0.4f * easeOut(u) - u * 8.f * k);
        cv.cloud(p, (5.f + 8.f * u) * k, i + u * 2.f, i, rgb(200, 192, 178), 0.45f * bump(u) * fade, false);
    }
    burst(cv, Mat::Flying, fx.color, sc.B, fx.seed + 6u, h, 8, 500.f, 0.14f, 1.6f, 0.4f, feetB.y);
    cv.light(sc.B, sky, (int)(4.f * (1.f - v)));
}

// Air Cutter: várias lâminas de vento em lua crescente giram para a frente abrindo em leque
void fxMv_air_cutter(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color sky = rgb(175, 230, 255), edge = rgb(45, 110, 170);
    const float spread = L * 0.32f;
    const float fly = dur * 0.6f;
    auto crescent = [&](const PointF& c, float r, float ang, float w, float al) {
        std::vector<PointF> h1, h2;
        for (int j = 0; j <= 5; ++j) {
            float s = 1.2f * j / 5.f;
            h1.emplace_back(c.x + std::cos(ang + s) * r, c.y + std::sin(ang + s) * r * 0.8f);
            h2.emplace_back(c.x + std::cos(ang - s) * r, c.y + std::sin(ang - s) * r * 0.8f);
        }
        cv.taper(h1, w * 1.5f, 0.4f * k, edge, al * 0.5f, false);
        cv.taper(h2, w * 1.5f, 0.4f * k, edge, al * 0.5f, false);
        cv.taper(h1, w, 0.3f * k, sky, al);
        cv.taper(h2, w, 0.3f * k, sky, al);
    };
    // golpe de asa na saída
    if (t < 160.f) {
        float u = t / 160.f;
        cv.glow(sc.from, (8.f + 8.f * u) * k, sky, 0.5f * (1.f - u));
    }
    for (int i = 0; i < 5; ++i) {
        float st = i * 70.f;
        float a = t - st;
        if (a < 0.f || a > fly) continue;
        float u = a / fly;
        float lane = (i - 2) / 2.f * spread * easeOut(u);
        PointF c(sc.from.x + dir.x * L * u + perp.x * lane, sc.from.y + dir.y * L * u + perp.y * lane);
        float spin = a * 0.03f * ((i % 2) ? 1.f : -1.f);
        float al = clamp01(a / 60.f) * clamp01((1.f - u) / 0.2f);
        float r = (8.f + 4.f * u) * k;
        cv.taper({ c, PointF(c.x - dir.x * 22.f * k, c.y - dir.y * 22.f * k) }, 5.f * k, 0.5f * k, sky, 0.35f * al);
        crescent(c, r, spin, 4.f * k, al);
        // folhas e poeira arrancadas no caminho
        if (i % 2 == 0) {
            float g = std::fmod(a * 0.004f, 1.f);
            PointF lp(c.x + srnd(fx.seed, i, 3) * 8.f * k, c.y + 10.f * k - g * 10.f * k);
            cv.disc(lp, 2.f * k, 3.5f * k, a * 0.02f, rgb(90, 150, 60), 0.7f * al);
        }
    }
    // cortes onde as lâminas terminam
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 70.f - fly * 0.85f;
        if (a < 0.f || a > 300.f) continue;
        float v = a / 300.f;
        float lane = (i - 2) / 2.f * spread;
        PointF c(sc.from.x + dir.x * L * 0.85f + perp.x * lane, sc.from.y + dir.y * L * 0.85f + perp.y * lane);
        float s = 9.f * k;
        cv.line(PointF(c.x - perp.x * s, c.y - perp.y * s - s * 0.4f), PointF(c.x + perp.x * s, c.y + perp.y * s + s * 0.4f),
                2.6f * k, edge, 0.8f * (1.f - v), false);
        cv.line(PointF(c.x - perp.x * s, c.y - perp.y * s - s * 0.4f), PointF(c.x + perp.x * s, c.y + perp.y * s + s * 0.4f),
                1.6f * k, sky, 1.f - v);
    }
}

// Air Slash: duas grandes lâminas de ar em pé voam até o alvo e o cortam em X, soltando lascas de vento
void fxMv_air_slash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.35f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color sky = rgb(165, 225, 255), edge = rgb(35, 95, 165);
    const float travel = std::max(220.f, L / k * 1.1f);
    const float base = std::atan2(dir.y, dir.x);
    for (int s = 0; s < 2; ++s) {
        float a = t - s * 150.f;
        if (a < 0.f) continue;
        float tilt = (s == 0) ? 0.5f : -0.5f;
        if (a < travel) {
            float u = a / travel;
            PointF c = lerp(sc.A, sc.B, u);
            float r = (12.f + 4.f * u) * k;
            // lâmina: arco grande de frente para o alvo
            std::vector<PointF> h1, h2;
            for (int j = 0; j <= 6; ++j) {
                float sp = 1.25f * j / 6.f;
                h1.emplace_back(c.x + std::cos(base + tilt + sp) * r * 0.55f, c.y + std::sin(base + tilt + sp) * r);
                h2.emplace_back(c.x + std::cos(base + tilt - sp) * r * 0.55f, c.y + std::sin(base + tilt - sp) * r);
            }
            float al = clamp01(a / 60.f);
            cv.taper(h1, 8.f * k, 0.5f * k, edge, 0.55f * al, false);
            cv.taper(h2, 8.f * k, 0.5f * k, edge, 0.55f * al, false);
            cv.taper(h1, 5.f * k, 0.4f * k, sky, al);
            cv.taper(h2, 5.f * k, 0.4f * k, sky, al);
            cv.glow(h1.front(), 4.f * k, WHITE, 0.8f * al);
            // ar deslocado atrás
            for (int j = -1; j <= 1; ++j) {
                PointF q(c.x + perp.x * j * 7.f * k, c.y + perp.y * j * 7.f * k);
                cv.taper({ q, PointF(q.x - dir.x * 24.f * k, q.y - dir.y * 24.f * k) }, 2.5f * k, 0.3f * k, sky, 0.6f * al);
            }
            continue;
        }
        float h = a - travel;
        if (h > 450.f) continue;
        float v = h / 450.f;
        float fade = clamp01((dur - t) / 250.f);
        float span = sc.halfB + 6.f * k;
        float sg = (s == 0) ? 1.f : -1.f;
        PointF p0(sc.B.x - span * 0.8f, sc.B.y - span * sg), p1(sc.B.x + span * 0.8f, sc.B.y + span * sg);
        float sweep = easeOut(clamp01(h / 80.f));
        PointF tip = lerp(p0, p1, sweep);
        float out = (1.f - v) * fade;
        cv.taper({ tip, lerp(p0, tip, 0.5f), p0 }, 7.f * k, 0.6f * k, edge, 0.6f * out, false);
        cv.taper({ tip, lerp(p0, tip, 0.5f), p0 }, 4.f * k, 0.4f * k, sky, out);
        if (h < 60.f) cv.glow(sc.B, 18.f * k, sky, 0.6f * (1.f - h / 60.f));
        // lascas de ar voando
        for (int j = 0; j < 5; ++j) {
            float ang = rnd(fx.seed, j + s * 7, 1) * 2.f * PI;
            float r0 = (3.f + 20.f * easeOut(v)) * k;
            PointF q(sc.B.x + std::cos(ang) * r0, sc.B.y + std::sin(ang) * r0 * 0.8f);
            cv.taper({ q, PointF(q.x - std::cos(ang) * 6.f * k, q.y - std::sin(ang) * 5.f * k) }, 2.6f * k, 0.4f * k, sky, out);
        }
    }
}

// Bounce: quem usa toma impulso e salta alto (sombra encolhe), despenca sobre o alvo e o chão ondula, prendendo-o (lentidão)
void fxMv_bounce(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(150, 210, 255), edge = rgb(50, 100, 160);
    const float jump = 380.f, fall = 170.f;
    const float apex = 90.f * k;
    // impulso: poeira e linhas para cima
    if (t < jump) {
        float u = t / jump;
        cv.shade(feetA, sc.halfA * 0.7f * (1.f - u * 0.6f), sc.halfA * 0.25f * (1.f - u * 0.6f), rgb(30, 30, 35), 0.45f * (1.f - u));
        for (int i = 0; i < 5; ++i) {
            float ang = i / 5.f * PI;
            PointF p(feetA.x + std::cos(ang) * (6.f + 16.f * u) * k, feetA.y - std::sin(ang) * 2.f * k - u * 5.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(196, 186, 168), 0.5f * bump(u), false);
        }
        PointF up(sc.A.x, sc.A.y - easeIn(u) * apex);
        cv.taper({ up, sc.A }, sc.halfA * 0.9f, 2.f * k, sky, 0.5f * bump(u));
        for (int i = 0; i < 4; ++i) {
            float x = sc.A.x + (i - 1.5f) * 6.f * k;
            cv.taper({ PointF(x, up.y), PointF(x, up.y + 22.f * k) }, 2.6f * k, 0.4f * k, edge, 0.6f * bump(u), false);
        }
        if (u < 0.2f) cv.ring(feetA, (6.f + 30.f * u) * k, 2.5f * k, edge, 0.6f * (1.f - u * 5.f), 0.45f, 0.f, 0.f, false);
    }
    // sombra crescendo sob o alvo antes da queda
    if (t > jump * 0.5f && t < jump + fall) {
        float u = clamp01((t - jump * 0.5f) / (jump * 0.5f + fall));
        cv.shade(feetB, sc.halfB * (0.3f + 0.6f * u), sc.halfB * (0.12f + 0.25f * u), rgb(25, 25, 30), 0.55f * u);
    }
    float a = t - jump;
    if (a >= 0.f && a < fall) {
        float u = easeIn(a / fall);
        PointF p(sc.B.x, sc.B.y - apex * (1.f - u));
        cv.taper({ p, PointF(p.x, p.y - 40.f * k) }, sc.halfA * 1.1f, 3.f * k, sky, 0.6f);
        cv.taper({ p, PointF(p.x, p.y - 30.f * k) }, sc.halfA * 0.5f, 1.f * k, WHITE, 0.6f);
        for (int i = 0; i < 4; ++i) {
            float x = p.x + (i - 1.5f) * 7.f * k;
            cv.taper({ PointF(x, p.y - 6.f * k), PointF(x, p.y - 36.f * k) }, 2.6f * k, 0.4f * k, edge, 0.6f, false);
        }
    }
    float h = a - fall;
    if (h < 0.f) return;
    float v = clamp01(h / 700.f);
    float fade = clamp01((dur - t) / 300.f);
    groundMark(cv, Mat::Ground, feetB, 14.f * k, clamp01(h / 100.f) * fade, fx.seed);
    if (h < 70.f) {
        cv.glow(sc.B, 24.f * k, sky, 0.6f * (1.f - h / 70.f));
        cv.glow(sc.B, 8.f * k, WHITE, 1.f - h / 70.f);
    }
    // chão ondulando em anéis
    for (int j = 0; j < 3; ++j) {
        float u = clamp01((h - j * 90.f) / 500.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetB, (6.f + 34.f * easeOut(u)) * k, 3.f * k * (1.f - u) + 0.6f * k, rgb(120, 100, 80), 0.6f * (1.f - u), 0.45f, 0.f, 0.f, false);
    }
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((h - (i % 3) * 25.f) / 650.f);
        if (u <= 0.f) continue;
        float ang = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (5.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 9.f * easeOut(u)) * k - u * 7.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(196, 184, 164), 0.55f * bump(std::min(1.f, u * 1.3f)) * fade, false);
    }
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, h, 7, 520.f, 0.09f, 1.6f, 0.65f, feetB.y);
    // lentidão: anel pesado apertando os pés do alvo
    if (h > 200.f) {
        float u = clamp01((h - 200.f) / 500.f);
        float rr = sc.halfB * (0.9f - 0.3f * std::fabs(std::sin(u * PI * 2.f)));
        cv.ring(PointF(feetB.x, feetB.y - 2.f * k), rr, 2.6f * k, rgb(110, 140, 200), 0.7f * bump(u) * fade, 0.4f);
    }
}

// Brave Bird: quem usa se cobre de chamas azuis com duas asas de fogo para trás, mergulha no alvo e explode; leva o tranco de volta
void fxMv_brave_bird(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color blue = rgb(70, 150, 255), pale = rgb(200, 235, 255), deep = rgb(20, 60, 170);
    const float charge = 320.f, dash = 140.f;
    auto body = [&](const PointF& c, float al, float flap) {
        cv.glow(c, sc.halfA * 1.3f, blue, 0.45f * al);
        // asas de fogo: duas faixas varridas para trás
        for (int s = -1; s <= 1; s += 2) {
            float wing = 1.f + 0.25f * flap * s;
            PointF root(c.x + perp.x * s * 4.f * k, c.y + perp.y * s * 4.f * k);
            PointF mid(root.x + perp.x * s * 14.f * k * wing - dir.x * 8.f * k, root.y + perp.y * s * 14.f * k * wing - dir.y * 8.f * k - 4.f * k);
            PointF tip(mid.x + perp.x * s * 8.f * k - dir.x * 18.f * k, mid.y + perp.y * s * 8.f * k - dir.y * 18.f * k - 2.f * k);
            cv.taper({ root, mid, tip }, 12.f * k, 2.f * k, deep, 0.5f * al, false);
            cv.taper({ root, mid, tip }, 9.f * k, 1.5f * k, blue, 0.9f * al);
            cv.taper({ root, mid, tip }, 3.5f * k, 0.5f * k, pale, al);
        }
        cv.flame(PointF(c.x, c.y - 4.f * k), 8.f * k, 14.f * k, 0.f, blue, 0.85f * al);
        cv.flame(PointF(c.x, c.y - 2.f * k), 4.f * k, 8.f * k, 0.f, pale, 0.9f * al);
        cv.light(c, blue, (int)(4.f * al));
    };
    if (t < charge) {
        float u = t / charge;
        body(sc.A, easeOut(u), std::sin(t * 0.03f));
        for (int i = 0; i < 5; ++i) {
            float g = std::fmod(t * 0.003f + rnd(fx.seed, i, 1), 1.f);
            PointF p(sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 0.8f, sc.A.y + sc.halfA - g * sc.halfA * 2.f);
            cv.flame(p, 3.f * k, 7.f * k, 0.f, blue, bump(g) * u);
        }
        return;
    }
    float a = t - charge;
    if (a < dash) {
        float u = easeIn(a / dash);
        PointF c = lerp(sc.A, sc.B, u * 0.85f);
        cv.taper({ c, lerp(sc.A, c, 0.5f), sc.A }, sc.halfA * 1.6f, 4.f * k, blue, 0.55f);
        body(c, 1.f, 0.f);
        return;
    }
    float h = a - dash;
    float v = clamp01(h / 700.f);
    float fade = clamp01((dur - t) / 300.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 12.f * k, clamp01(h / 100.f) * fade, fx.seed);
    if (h < 90.f) {
        cv.glow(hit, 36.f * k, blue, 0.7f * (1.f - h / 90.f));
        cv.glow(hit, 12.f * k, WHITE, 1.f - h / 90.f);
    }
    cv.ring(hit, (6.f + 30.f * easeOut(v)) * k, 3.5f * k * (1.f - v) + 0.6f * k, blue, 0.8f * (1.f - v), 0.6f);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((h - (i % 2) * 40.f) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = i / 8.f * 2.f * PI;
        PointF p(hit.x + std::cos(ang) * (4.f + 14.f * u) * k, hit.y + std::sin(ang) * (3.f + 8.f * u) * k - u * 12.f * k);
        cv.flame(p, (6.f - 3.f * u) * k, (11.f - 3.f * u) * k, ang * 0.1f, mix(pale, blue, u), 1.f - u);
    }
    // penas soltas caindo
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((h - 40.f) / 900.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 4) * 2.f * PI;
        PointF p(hit.x + std::cos(ang) * 22.f * k * easeOut(u) + std::sin(u * 8.f + i) * 3.f * k,
                 hit.y + std::sin(ang) * 10.f * k * easeOut(u) + u * 14.f * k);
        float rot = std::sin(u * 6.f + i) * 0.8f;
        cv.disc(p, 2.4f * k, 5.f * k, rot, deep, 0.7f * (1.f - u));
        cv.disc(p, 1.8f * k, 4.4f * k, rot, pale, 0.9f * (1.f - u));
    }
    cv.sparks(hit, fx.seed + 8u, 7, h, 420.f, 0.14f, blue, 0.5f);
    cv.light(hit, blue, (int)(6.f * (1.f - v)));
    // tranco: clarão vermelho em quem usa
    if (h > 120.f && h < 400.f) {
        float u = (h - 120.f) / 280.f;
        PointF me = lerp(sc.A, sc.B, 0.15f);
        cv.glow(me, sc.halfA * 0.9f, rgb(255, 70, 60), 0.5f * bump(u));
        for (int j = 0; j < 4; ++j) {
            float ang = j / 4.f * 2.f * PI + 0.4f;
            cv.line(PointF(me.x + std::cos(ang) * 5.f * k, me.y + std::sin(ang) * 5.f * k),
                    PointF(me.x + std::cos(ang) * 11.f * k, me.y + std::sin(ang) * 11.f * k), 2.5f * k, rgb(255, 90, 70), bump(u));
        }
    }
}

// Dragon Ascent: quem usa sobe como uma coluna de luz verde ao céu e desce em mergulho de cometa sobre o alvo, rachando o chão
void fxMv_dragon_ascent(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color green = rgb(70, 230, 150), teal = rgb(40, 170, 160), pale = rgb(220, 255, 235);
    const float rise = 330.f, dive = 200.f;
    const float sky = 130.f * k;
    // subida: coluna de luz e redemoinho
    if (t < rise + 200.f) {
        float u = clamp01(t / rise);
        float out = clamp01(1.f - (t - rise) / 200.f);
        PointF top(sc.A.x, sc.A.y - sky * easeIn(u));
        cv.taper({ top, lerp(top, feetA, 0.5f), feetA }, sc.halfA * 1.2f, sc.halfA * 0.8f, teal, 0.45f * out);
        cv.taper({ top, feetA }, sc.halfA * 0.5f, 3.f * k, pale, 0.7f * out);
        cv.ring(feetA, (8.f + 24.f * u) * k, 3.f * k, green, 0.7f * out * (1.f - u * 0.5f), 0.45f, 0.08f, t * 0.03f);
        for (int i = 0; i < 6; ++i) {
            float g = std::fmod(t * 0.004f + i / 6.f, 1.f);
            float ang = i * 1.7f + t * 0.02f;
            PointF p(sc.A.x + std::cos(ang) * sc.halfA * 0.8f, feetA.y - g * (sc.halfA * 2.f + sky * u));
            cv.glow(p, 3.f * k, green, bump(g) * out);
        }
        cv.groundLight(feetA, 20.f * k, green, 0.5f * out);
        cv.light(feetA, green, (int)(4.f * out));
    }
    float a = t - rise;
    if (a >= 0.f && a < dive) {
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / dive));
            return PointF(sc.B.x + (1.f - u) * 30.f * k, sc.B.y - sky * (1.f - u));
        };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 14.f, 8), 18.f * k, teal, green, pale, 0.95f);
        cv.glow(p, 14.f * k, green, 0.7f);
        cv.glow(p, 5.f * k, WHITE, 0.9f);
        cv.light(p, green, 4);
        // sombra do mergulho chegando
        float u = a / dive;
        cv.shade(feetB, sc.halfB * (0.3f + 0.6f * u), sc.halfB * 0.3f * (0.3f + 0.6f * u), rgb(20, 40, 30), 0.5f * u);
    }
    float h = a - dive;
    if (h < 0.f) return;
    float v = clamp01(h / 800.f);
    float fade = clamp01((dur - t) / 320.f);
    groundMark(cv, Mat::Rock, feetB, 16.f * k, clamp01(h / 100.f) * fade, fx.seed);
    // rachaduras com luz verde
    for (int i = 0; i < 6; ++i) {
        float ang = (i + 0.4f * srnd(fx.seed, i, 1)) / 6.f * 2.f * PI;
        float len = (14.f + 8.f * rnd(fx.seed, i, 2)) * k * easeOut(clamp01(h / 150.f));
        PointF tip(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.5f);
        cv.line(feetB, tip, 3.f * k, rgb(40, 35, 30), 0.7f * fade, false);
        cv.line(feetB, tip, 1.6f * k, green, 0.8f * fade * (1.f - v));
    }
    if (h < 90.f) {
        cv.glow(sc.B, 38.f * k, green, 0.7f * (1.f - h / 90.f));
        cv.glow(sc.B, 12.f * k, pale, 1.f - h / 90.f);
    }
    for (int j = 0; j < 2; ++j) {
        float u = clamp01((h - j * 110.f) / 560.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetB, (8.f + 36.f * easeOut(u)) * k, 3.5f * k * (1.f - u) + 0.6f * k, green, 0.75f * (1.f - u), 0.45f);
    }
    // pilar de luz que sobe do impacto
    if (h < 400.f) {
        float u = h / 400.f;
        cv.taper({ PointF(sc.B.x, feetB.y - 70.f * k * easeOut(u)), feetB }, 10.f * k * (1.f - u), 14.f * k, green, 0.6f * (1.f - u));
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 3u, h, 8, 600.f, 0.12f, 2.f, 0.6f, feetB.y);
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((h - (i % 2) * 40.f) / 700.f);
        if (u <= 0.f) continue;
        float ang = i / 6.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (6.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 9.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(190, 180, 165), 0.5f * bump(u) * fade, false);
    }
    cv.light(sc.B, green, (int)(6.f * (1.f - v)));
}

// Drill Peck: o bico vira uma broca giratória em espiral que avança e perfura o alvo, soltando faíscas e lascas
void fxMv_drill_peck(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(170, 220, 255), steel = rgb(70, 110, 160), pale = rgb(235, 245, 255);
    const float reach = 150.f, drill = 520.f;
    float fade = clamp01((dur - t) / 280.f);
    float head = easeOut(clamp01(t / reach));
    float jit = (t > reach && t < reach + drill) ? std::sin(t * 0.25f) * 1.2f * k : 0.f;
    PointF apex(lerp(sc.A, sc.B, 0.15f + 0.6f * head).x + perp.x * jit, lerp(sc.A, sc.B, 0.15f + 0.6f * head).y + perp.y * jit);
    const float len = 30.f * k, rad = 11.f * k;
    PointF baseC(apex.x - dir.x * len, apex.y - dir.y * len);
    float on = (t < reach + drill) ? 1.f : clamp01(1.f - (t - reach - drill) / 160.f);
    if (on > 0.f) {
        // cone: corpo translúcido
        cv.taper({ baseC, lerp(baseC, apex, 0.5f), apex }, rad * 2.f, 1.f * k, steel, 0.35f * on, false);
        cv.taper({ baseC, apex }, rad * 1.4f, 1.f * k, sky, 0.4f * on);
        // espirais girando
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> sp;
            for (int j = 0; j <= 6; ++j) {
                float u = j / 6.f;
                PointF p = lerp(baseC, apex, u);
                float ang = s * 2.f * PI / 3.f + t * 0.06f + u * 5.f;
                float rr = rad * (1.f - u);
                sp.emplace_back(p.x + perp.x * std::cos(ang) * rr, p.y + perp.y * std::cos(ang) * rr + std::sin(ang) * rr * 0.25f);
            }
            cv.polyline(sp, 2.5f * k, s == 0 ? pale : sky, 0.9f * on);
        }
        cv.glow(apex, 5.f * k, pale, 0.9f * on);
        // ar girando na base
        cv.ring(baseC, rad * 1.2f, 2.5f * k, sky, 0.5f * on, 0.5f, 0.08f, t * 0.05f);
    }
    // perfuração: faíscas e lascas contínuas
    float a = t - reach;
    if (a < 0.f) return;
    PointF hit = apex;
    if (a < drill) {
        cv.glow(hit, (10.f + 3.f * std::sin(a * 0.1f)) * k, sky, 0.5f);
        cv.light(hit, sky, 3);
        for (int i = 0; i < 6; ++i) {
            float ph = std::fmod(a * 0.006f + rnd(fx.seed, i, 1), 1.f);
            float ang = std::atan2(-dir.y, -dir.x) + srnd(fx.seed, i, 2) * 1.3f;
            PointF p(hit.x + std::cos(ang) * ph * 20.f * k, hit.y + std::sin(ang) * ph * 16.f * k + ph * ph * 10.f * k);
            PointF q(p.x - std::cos(ang) * 5.f * k, p.y - std::sin(ang) * 4.f * k);
            cv.line(q, p, 2.5f * k, rgb(255, 230, 160), 1.f - ph);
        }
    }
    burst(cv, Mat::Normal, fx.color, hit, fx.seed + 4u, a, 6, 500.f, 0.1f, 1.4f, 0.5f, feetB.y);
    float h = a - drill;
    if (h >= 0.f) {
        float v = clamp01(h / 400.f);
        if (h < 70.f) cv.glow(hit, 20.f * k, pale, 0.6f * (1.f - h / 70.f));
        cv.ring(hit, (5.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.4f * k, steel, 0.7f * (1.f - v) * fade, 0.7f);
    }
}

// Dual Wingbeat: duas batidas de asa, uma de cada lado, varrem o alvo em leque de penas e rajada
void fxMv_dual_wingbeat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color sky = rgb(160, 215, 255), feather = rgb(245, 245, 238), shadow = rgb(90, 105, 125);
    const float fade = clamp01((dur - t) / 280.f);
    for (int s = 0; s < 2; ++s) {
        float a = t - (80.f + s * 300.f);
        if (a < 0.f || a > 520.f) continue;
        float sg = (s == 0) ? -1.f : 1.f;
        float sweep = easeOut(clamp01(a / 160.f));
        float out = clamp01(1.f - (a - 160.f) / 300.f) * fade;
        // asa: leque de penas longas varrendo de cima para o lado
        float r = sc.halfB + 18.f * k;
        PointF pivot(sc.B.x - sg * r * 0.9f, sc.B.y - r * 0.2f);
        float a0 = sg < 0.f ? -1.4f : PI + 1.4f;
        float ang = a0 + sg * -1.f * sweep * 1.9f;
        if (out > 0.f) {
            for (int f = 0; f < 6; ++f) {
                float fa = ang + sg * (f - 2.5f) * 0.12f;
                float fl = r * (1.f - std::fabs(f - 2.5f) * 0.08f);
                PointF tip(pivot.x + std::cos(fa) * fl, pivot.y + std::sin(fa) * fl * 0.8f);
                PointF mid = lerp(pivot, tip, 0.55f);
                cv.taper({ tip, mid, pivot }, 7.f * k, 2.f * k, shadow, 0.6f * out, false);
                cv.taper({ tip, mid, pivot }, 5.f * k, 1.5f * k, feather, 0.95f * out, false);
            }
            // rastro de ar da asa
            std::vector<PointF> arc;
            for (int j = 0; j <= 6; ++j) {
                float aa = ang - sg * -1.f * j * 0.18f;
                arc.emplace_back(pivot.x + std::cos(aa) * r * 1.05f, pivot.y + std::sin(aa) * r * 0.85f);
            }
            cv.taper(arc, 6.f * k, 0.6f * k, sky, 0.8f * out);
        }
        // impacto da batida
        float h = a - 120.f;
        if (h >= 0.f) {
            float v = clamp01(h / 400.f);
            PointF hit(sc.B.x - sg * sc.halfB * 0.4f, sc.B.y);
            if (h < 60.f) cv.glow(hit, 20.f * k, sky, 0.6f * (1.f - h / 60.f));
            cv.ring(hit, (5.f + 18.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, rgb(60, 120, 190), 0.7f * (1.f - v), 0.7f);
            for (int j = 0; j < 3; ++j) {
                float u = clamp01(h / 700.f);
                float fa = rnd(fx.seed, j + s * 5, 1) * PI + PI;
                PointF p(hit.x + std::cos(fa) * 18.f * k * easeOut(u) + sg * u * 10.f * k,
                         hit.y + std::sin(fa) * 8.f * k * easeOut(u) + u * 18.f * k);
                float rot = std::sin(u * 7.f + j) * 0.9f;
                cv.disc(p, 2.4f * k, 5.f * k, rot, shadow, 0.6f * (1.f - u));
                cv.disc(p, 1.8f * k, 4.4f * k, rot, feather, 0.9f * (1.f - u));
            }
        }
    }
    (void)dir;
}

// Fly: quem usa some no céu num redemoinho de vento e penas, depois desce num mergulho curvo e acerta o alvo com uma rajada
void fxMv_fly(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(160, 215, 255), edge = rgb(50, 105, 165), feather = rgb(245, 243, 235), shadowC = rgb(100, 110, 125);
    const float rise = 480.f, swoop = 260.f;
    const float high = 110.f * k;
    // decolagem: redemoinho de vento e penas subindo
    if (t < rise + 300.f) {
        float u = clamp01(t / rise);
        float out = clamp01(1.f - (t - rise) / 300.f);
        for (int i = 0; i < 4; ++i) {
            std::vector<PointF> sp;
            for (int j = 0; j < 6; ++j) {
                float hh = (j / 5.f) * (sc.halfA * 2.f + high * 0.4f * u);
                float ang = t * 0.015f + i * PI * 0.5f + j * 0.6f;
                float rr = sc.halfA * (0.6f + 0.15f * j);
                sp.emplace_back(sc.A.x + std::cos(ang) * rr, feetA.y - hh + std::sin(ang) * rr * 0.3f);
            }
            cv.taper(sp, 4.f * k, 0.8f * k, edge, 0.3f * out, false);
            cv.taper(sp, 2.8f * k, 0.6f * k, sky, 0.75f * out);
        }
        for (int i = 0; i < 4; ++i) {
            float g = std::fmod(t * 0.002f + rnd(fx.seed, i, 1), 1.f);
            PointF p(sc.A.x + srnd(fx.seed, i, 2) * sc.halfA + std::sin(g * 6.f + i) * 4.f * k, feetA.y - g * sc.halfA * 2.5f);
            float rot = std::sin(g * 5.f + i) * 0.8f;
            cv.disc(p, 2.4f * k, 5.f * k, rot, shadowC, 0.6f * bump(g) * out);
            cv.disc(p, 1.8f * k, 4.4f * k, rot, feather, 0.9f * bump(g) * out);
        }
        cv.shade(feetA, sc.halfA * (0.8f - 0.5f * u), sc.halfA * (0.3f - 0.2f * u), rgb(25, 25, 30), 0.4f * out);
        PointF up(sc.A.x, sc.A.y - high * easeIn(u));
        cv.taper({ up, sc.A }, sc.halfA * 0.8f, 2.f * k, sky, 0.5f * bump(u));
    }
    float a = t - rise;
    if (a >= 0.f && a < swoop) {
        // mergulho curvo saindo do alto, por trás de quem usa
        PointF p0(sc.A.x - dir.x * 30.f * k + perp.x * 40.f * k, sc.A.y - high);
        PointF ctrl(sc.B.x + perp.x * 50.f * k, sc.B.y - high * 0.9f);
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / swoop));
            PointF q0 = lerp(p0, ctrl, u), q1 = lerp(ctrl, sc.B, u);
            return lerp(q0, q1, u);
        };
        PointF p = at(a);
        std::vector<PointF> tr = trailPath(at, a, 18.f, 9);
        cv.taper(tr, 18.f * k, 2.f * k, edge, 0.35f, false);
        cv.taper(tr, 11.f * k, 1.f * k, sky, 0.8f);
        cv.glow(p, 10.f * k, sky, 0.6f);
        cv.glow(p, 4.f * k, WHITE, 0.9f);
        float u = a / swoop;
        cv.shade(feetB, sc.halfB * (0.2f + 0.6f * u), sc.halfB * 0.3f * (0.2f + 0.6f * u), rgb(25, 25, 30), 0.5f * u);
    }
    float h = a - swoop;
    if (h < 0.f) return;
    float v = clamp01(h / 700.f);
    float fade = clamp01((dur - t) / 300.f);
    if (h < 80.f) {
        cv.glow(sc.B, 26.f * k, sky, 0.6f * (1.f - h / 80.f));
        cv.glow(sc.B, 8.f * k, WHITE, 1.f - h / 80.f);
    }
    cv.ring(sc.B, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, edge, 0.7f * (1.f - v), 0.65f);
    cv.ring(feetB, (6.f + 30.f * easeOut(v)) * k, 2.6f * k, sky, 0.6f * (1.f - v), 0.45f);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((h - (i % 3) * 25.f) / 600.f);
        if (u <= 0.f) continue;
        float ang = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (5.f + 18.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 6.f * k);
        cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(198, 188, 170), 0.5f * bump(u) * fade, false);
    }
    for (int i = 0; i < 5; ++i) {
        float u = clamp01(h / 1000.f);
        float ang = rnd(fx.seed, i, 7) * 2.f * PI;
        PointF p(sc.B.x + std::cos(ang) * 20.f * k * easeOut(u) + std::sin(u * 8.f + i) * 3.f * k,
                 sc.B.y + std::sin(ang) * 8.f * k * easeOut(u) - 6.f * k + u * 20.f * k);
        float rot = std::sin(u * 6.f + i * 1.3f) * 0.9f;
        cv.disc(p, 2.4f * k, 5.f * k, rot, shadowC, 0.6f * (1.f - u) * fade);
        cv.disc(p, 1.8f * k, 4.4f * k, rot, feather, 0.9f * (1.f - u) * fade);
    }
}

// Hurricane: um furacão escuro gira e anda para a frente arrastando folhas, poeira e chuva de vento (deixa lento)
void fxMv_hurricane(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color wind = rgb(150, 190, 225), dark = rgb(60, 80, 110), pale = rgb(225, 240, 255);
    const float grow = clamp01(t / 300.f), fade = clamp01((dur - t) / 400.f);
    const float u = easeOut(clamp01(t / (dur * 0.85f)));
    const PointF base(sc.from.x + dir.x * L * u, sc.from.y + dir.y * L * u + sc.halfA * 0.8f);
    const float H = 70.f * k * grow;
    // sombra e poeira na base
    cv.shade(base, 22.f * k * grow, 8.f * k * grow, rgb(40, 45, 55), 0.45f * fade);
    for (int i = 0; i < 5; ++i) {
        float g = std::fmod(t * 0.002f + i / 5.f, 1.f);
        float ang = i * 1.25f + t * 0.01f;
        PointF p(base.x + std::cos(ang) * (14.f + 10.f * g) * k, base.y + std::sin(ang) * 5.f * k - g * 6.f * k);
        cv.cloud(p, (5.f + 6.f * g) * k, ang, i, rgb(180, 172, 160), 0.45f * bump(g) * fade, false);
    }
    // funil: faixas girando, mais largas em cima
    for (int lv = 0; lv < 7; ++lv) {
        float y = base.y - lv / 6.f * H;
        float r = (5.f + lv * 4.f) * k * grow;
        float cx = base.x + std::sin(t * 0.006f + lv * 0.5f) * lv * 1.2f * k;
        for (int s = 0; s < 2; ++s) {
            std::vector<PointF> sp;
            float ph = t * (0.02f - lv * 0.0015f) + s * PI + lv * 0.7f;
            for (int j = 0; j < 6; ++j) {
                float ang = ph - j * 0.4f;
                sp.emplace_back(cx + std::cos(ang) * r, y + std::sin(ang) * r * 0.32f);
            }
            cv.taper(sp, 5.f * k, 1.f * k, dark, 0.5f * fade, false);
            cv.taper(sp, 3.2f * k, 0.6f * k, s == 0 ? pale : wind, 0.8f * fade);
        }
    }
    // folhas e pedrinhas girando em volta
    for (int i = 0; i < 8; ++i) {
        float lvl = rnd(fx.seed, i, 1);
        float ang = t * (0.012f + 0.006f * rnd(fx.seed, i, 2)) + i * 0.8f;
        float r = (8.f + lvl * 26.f) * k * grow;
        PointF p(base.x + std::cos(ang) * r, base.y - lvl * H + std::sin(ang) * r * 0.32f);
        if (i % 2)
            cv.disc(p, 2.f * k, 3.5f * k, ang * 2.f, rgb(80, 140, 60), 0.85f * fade);
        else
            cv.disc(p, 2.2f * k, 2.f * k, ang, rgb(120, 110, 100), 0.85f * fade);
    }
    // chuva de vento soprada pelo caminho (o que deixa lento)
    for (int i = 0; i < 10; ++i) {
        float g = std::fmod(t * 0.003f + rnd(fx.seed, i, 3), 1.f);
        float lane = srnd(fx.seed, i, 4) * L * 0.35f;
        float along = L * u * rnd(fx.seed, i, 5);
        PointF p(sc.from.x + dir.x * along + perp.x * lane + dir.x * g * 14.f * k,
                 sc.from.y + dir.y * along + perp.y * lane - 20.f * k + g * 30.f * k);
        cv.line(p, PointF(p.x - dir.x * 6.f * k - 1.f * k, p.y - 7.f * k), 2.5f * k, wind, 0.6f * bump(g) * fade * grow);
    }
    cv.light(PointF(base.x, base.y - H * 0.5f), wind, 2);
}

// Pluck: três bicadas rápidas em cunha acertam o alvo em pontos diferentes, arrancando pedacinhos que voam para trás
void fxMv_pluck(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color beak = rgb(255, 200, 80), edge = rgb(140, 90, 20), sky = rgb(170, 220, 255);
    const float fade = clamp01((dur - t) / 220.f);
    for (int s = 0; s < 3; ++s) {
        float a = t - s * 150.f;
        if (a < 0.f || a > 450.f) continue;
        PointF spot(sc.B.x + srnd(fx.seed, s, 1) * sc.halfB * 0.5f, sc.B.y + srnd(fx.seed, s, 2) * sc.halfB * 0.4f);
        PointF back(spot.x - dir.x * 18.f * k, spot.y - dir.y * 18.f * k);
        // bicada: vai e volta em 120ms
        float jab = a < 60.f ? easeIn(a / 60.f) : clamp01(1.f - (a - 60.f) / 80.f);
        if (a < 140.f) {
            PointF tip = lerp(back, spot, jab);
            PointF root(tip.x - dir.x * 14.f * k, tip.y - dir.y * 14.f * k);
            cv.taper({ root, tip }, 9.f * k, 1.f * k, edge, 0.9f, false);
            cv.taper({ root, tip }, 6.5f * k, 0.6f * k, beak, 1.f, false);
            cv.line(root, tip, 1.f * k, rgb(120, 70, 15), 0.6f, false);
            for (int j = -1; j <= 1; j += 2) {
                PointF q(root.x + perp.x * j * 6.f * k, root.y + perp.y * j * 6.f * k);
                cv.taper({ q, PointF(q.x - dir.x * 12.f * k, q.y - dir.y * 12.f * k) }, 2.5f * k, 0.3f * k, sky, 0.7f * jab);
            }
        }
        float h = a - 60.f;
        if (h < 0.f) continue;
        float v = clamp01(h / 380.f);
        if (h < 50.f) {
            cv.glow(spot, 13.f * k, rgb(255, 230, 170), 0.6f * (1.f - h / 50.f));
            cv.glow(spot, 4.f * k, WHITE, 1.f - h / 50.f);
        }
        for (int j = 0; j < 4; ++j) {
            float ang = std::atan2(-dir.y, -dir.x) + srnd(fx.seed, s * 7 + j, 3) * 0.9f;
            float r0 = (3.f + 8.f * v) * k, r1 = (7.f + 12.f * v) * k;
            cv.line(PointF(spot.x + std::cos(ang) * r0, spot.y + std::sin(ang) * r0),
                    PointF(spot.x + std::cos(ang) * r1, spot.y + std::sin(ang) * r1), 2.5f * k, edge, (1.f - v) * fade, false);
        }
        // pedacinho arrancado voando para trás
        for (int j = 0; j < 2; ++j) {
            float ang = std::atan2(-dir.y, -dir.x) + srnd(fx.seed, s * 5 + j, 4) * 0.7f;
            float sp = (18.f + 8.f * rnd(fx.seed, s * 5 + j, 5)) * k;
            PointF p(spot.x + std::cos(ang) * sp * v, spot.y + std::sin(ang) * sp * v - std::sin(v * PI) * 10.f * k + v * v * 6.f * k);
            cv.disc(p, 2.6f * k, 2.6f * k, 0.f, rgb(110, 40, 60), (1.f - v) * fade);
            cv.disc(PointF(p.x - 0.6f * k, p.y - 0.6f * k), 1.6f * k, 1.6f * k, 0.f, rgb(220, 90, 120), (1.f - v) * fade);
        }
    }
}

// Roost: quem usa pousa para descansar: penas caem flutuando em volta, um ninho de luz verde no chão e brilhos de cura subindo
void fxMv_roost(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color green = rgb(110, 230, 130), pale = rgb(225, 255, 230), feather = rgb(248, 245, 235), shadowC = rgb(120, 125, 135);
    const float appear = clamp01(t / 250.f), fade = clamp01((dur - t) / 400.f);
    const float al = appear * fade;
    // ninho de luz no chão
    sv.groundLight(feetA, sc.halfA * 1.4f, green, 0.55f * al);
    sv.ring(feetA, sc.halfA * 1.1f, 3.f * k, green, 0.7f * al, 0.4f, 0.04f, t * 0.01f);
    sv.ring(feetA, sc.halfA * 0.8f, 2.5f * k, pale, 0.5f * al, 0.4f, 0.06f, -t * 0.012f);
    // pouso: rajada suave para os lados no começo
    if (t < 300.f) {
        float u = t / 300.f;
        for (int s = -1; s <= 1; s += 2) {
            PointF a(sc.A.x + s * sc.halfA * 0.4f, feetA.y - 2.f * k);
            PointF b(a.x + s * (10.f + 18.f * u) * k, a.y - 4.f * k * u);
            sv.taper({ b, a }, 3.f * k, 0.6f * k, rgb(150, 205, 245), 0.7f * (1.f - u));
        }
    }
    // penas caindo devagar em zigue-zague
    for (int i = 0; i < 7; ++i) {
        float g = std::fmod(t * 0.0009f + rnd(fx.seed, i, 1), 1.f);
        float x = sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 1.3f + std::sin(g * 9.f + i) * 5.f * k;
        float y = sc.Atop.y - 14.f * k + g * (feetA.y - sc.Atop.y + 14.f * k);
        float rot = std::sin(g * 9.f + i) * 0.7f;
        sv.disc(PointF(x, y), 2.4f * k, 5.f * k, rot, shadowC, 0.6f * bump(g) * al);
        sv.disc(PointF(x, y), 1.8f * k, 4.4f * k, rot, feather, 0.95f * bump(g) * al);
        sv.line(PointF(x + std::sin(rot) * 4.f * k, y - std::cos(rot) * 4.f * k),
                PointF(x - std::sin(rot) * 4.f * k, y + std::cos(rot) * 4.f * k), 1.f * k, shadowC, 0.5f * bump(g) * al, false);
    }
    // cura: brilhos verdes subindo pelo corpo
    for (int i = 0; i < 9; ++i) {
        float g = std::fmod(t * 0.0012f + rnd(fx.seed, i, 3), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 4) * sc.halfA * 0.8f, feetA.y - g * sc.halfA * 2.4f);
        sv.glow(p, 3.5f * k, green, 0.8f * bump(g) * al);
        sv.glow(p, 1.4f * k, pale, bump(g) * al);
        if (i % 3 == 0) {
            float c = 3.f * k * bump(g);
            sv.line(PointF(p.x - c, p.y), PointF(p.x + c, p.y), 2.5f * k, green, 0.8f * bump(g) * al);
            sv.line(PointF(p.x, p.y - c), PointF(p.x, p.y + c), 2.5f * k, green, 0.8f * bump(g) * al);
        }
    }
    sv.glow(sc.A, sc.halfA * 1.1f, green, 0.3f * al * (0.8f + 0.2f * std::sin(t * 0.008f)));
    cv.light(sc.A, green, (int)(3.f * al));
}
