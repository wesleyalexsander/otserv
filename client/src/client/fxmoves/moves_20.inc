// Gyro Ball: quem usa vira uma esfera de aço girando rápido (raios e reflexos rodando, ar em espiral), dispara rolando
// até o alvo e o choque solta faíscas, lascas de metal e um anel de pressão
void fxMv_gyro_ball(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float spinT = 330.f, travel = 190.f, hitT = spinT + travel;
    const Color steel = rgb(168, 180, 198), dark = rgb(58, 66, 82), shine = rgb(236, 244, 255), blue = rgb(120, 175, 255);
    const float r = 9.f * k;

    auto ball = [&](const PointF& c, float rr, float rot, float a) {
        cv.disc(c, rr, rr, 0.f, dark, a);
        cv.disc(c, rr * 0.88f, rr * 0.88f, 0.f, steel, a);
        for (int i = 0; i < 4; ++i) {
            float ang = rot + i * PI * 0.5f;
            PointF p0(c.x + std::cos(ang) * rr * 0.22f, c.y + std::sin(ang) * rr * 0.22f);
            PointF p1(c.x + std::cos(ang) * rr * 0.82f, c.y + std::sin(ang) * rr * 0.82f);
            cv.line(p0, p1, 2.6f * k, dark, 0.85f * a, false);
        }
        cv.ring(c, rr * 0.9f, 2.5f * k, dark, 0.75f * a, 1.f, 0.f, 0.f, false);
        cv.disc(PointF(c.x - rr * 0.35f, c.y - rr * 0.42f), rr * 0.3f, rr * 0.15f, -0.6f, shine, 0.85f * a, true);
        cv.disc(c, rr * 0.18f, rr * 0.18f, 0.f, shine, a);
    };
    auto swirl = [&](const PointF& c, float rr, float rot, float a) {
        for (int j = 0; j < 3; ++j) {
            std::vector<PointF> pts;
            for (int i = 0; i <= 7; ++i) {
                float ang = rot + j * 2.f * PI / 3.f - 1.3f * i / 7.f;
                pts.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * 0.75f);
            }
            cv.taper(pts, 3.f * k, 0.6f * k, blue, a, true);
        }
    };

    if (t < hitT + 140.f) {
        float grow = clamp01(t / 140.f);
        float rot = t * 0.045f;
        PointF c = A;
        float fade = clamp01(1.f - (t - hitT) / 140.f);
        if (t > spinT) {
            float u = clamp01((t - spinT) / travel);
            PointF hit(B.x - dir.x * sc.halfB * 0.6f, B.y - dir.y * sc.halfB * 0.5f);
            c = lerp(A, hit, easeIn(u));
            if (t > hitT) c = PointF(hit.x - dir.x * (t - hitT) * 0.08f * k, hit.y - dir.y * (t - hitT) * 0.08f * k);
            auto at = [&](float ms) {
                float uu = clamp01((ms - spinT) / travel);
                return lerp(A, hit, easeIn(uu));
            };
            if (t < hitT + 60.f)
                cv.taper(trailPath(at, std::min(t, hitT), 14.f, 8), r * 1.8f, 2.f * k, rgb(150, 170, 200), 0.45f * fade, false);
        }
        float feetY = lerp(feetA, feetB, clamp01((t - spinT) / travel)).y;
        cv.shade(PointF(c.x, feetY), r * 1.1f * grow, r * 0.4f * grow, rgb(15, 15, 20), 0.35f * fade);
        swirl(c, r * 1.45f * grow, rot * 1.3f, 0.7f * grow * fade);
        ball(c, r * grow, rot, fade);
        cv.glow(c, r * 1.6f, blue, 0.25f * grow * fade);
        cv.light(c, rgb(170, 200, 255), 2);
    }

    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.4f);
        if (a < 80.f) {
            cv.glow(hit, 24.f * k, rgb(255, 235, 190), 0.6f * (1.f - a / 80.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - a / 80.f);
        }
        cv.ring(hit, (6.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, rgb(200, 215, 240), 0.8f * (1.f - v), 0.6f);
        cv.ring(hit, (3.f + 14.f * easeOut(v)) * k, 2.5f * k, dark, 0.5f * (1.f - v), 0.6f, 0.f, 0.f, false);
        cv.sparks(hit, fx.seed + 3u, 12, a, 420.f, 0.16f, rgb(255, 200, 110), 0.45f);
        burst(cv, Mat::Steel, fx.color, hit, fx.seed + 9u, a, 7, 520.f, 0.11f, 1.8f, 0.5f, feetB.y);
        groundMark(cv, Mat::Ground, PointF(feetB.x, feetB.y), 10.f * bk, 0.5f * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
        cv.light(hit, rgb(255, 220, 160), (int)(5 * (1.f - v)));
    }
}

// Hard Press: uma placa de aço pesada se forma no alto, desce sobre o alvo e o espreme contra o chão; o chão racha em
// volta dos pés e a poeira sai espremida pelas bordas
void fxMv_hard_press(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(160, 172, 190), dark = rgb(55, 62, 76), shine = rgb(235, 242, 255);
    const float formT = 320.f, dropT = 140.f, hitT = formT + dropT;
    const float plateW = std::max(16.f * k, sc.halfB * 1.4f);
    const float topY = B.y - sc.halfB - 26.f * k;
    const float pressY = B.y - sc.halfB * 0.55f;
    float out = clamp01((D - t) / 260.f);

    float y = topY;
    if (t > formT) y = topY + (pressY - topY) * easeIn(clamp01((t - formT) / dropT));
    float squeeze = t > hitT ? 4.f * k * bump(clamp01((t - hitT) / 380.f)) : 0.f;
    y += squeeze;
    float appear = clamp01(t / formT);

    // sombra da placa no chão cresce conforme ela desce
    float closeness = clamp01((y - topY) / std::max(1.f, pressY - topY));
    cv.shade(feetB, plateW * (0.7f + 0.4f * closeness), plateW * 0.3f, rgb(10, 10, 15), 0.45f * appear * out);

    // placa: chapa grossa com borda escura, faixa de brilho em cima e rebites
    float pa = appear * out;
    for (int i = 0; i < 3; ++i)
        cv.line(PointF(B.x - plateW, y + i * 3.f * k), PointF(B.x + plateW, y + i * 3.f * k), 5.f * k, i == 1 ? steel : dark, pa, false);
    cv.line(PointF(B.x - plateW * 0.95f, y - 1.f * k), PointF(B.x + plateW * 0.95f, y - 1.f * k), 2.5f * k, shine, 0.8f * pa, true);
    for (int i = -1; i <= 1; i += 2)
        cv.disc(PointF(B.x + i * plateW * 0.75f, y + 3.f * k), 1.8f * k, 1.8f * k, 0.f, dark, pa);
    // brilho correndo pela chapa enquanto se forma
    if (t < formT + 100.f) {
        float sx = B.x - plateW + 2.f * plateW * clamp01(t / (formT + 100.f));
        cv.glow(PointF(sx, y), 7.f * k, shine, 0.7f * pa);
    }
    // linhas de força em cima da placa enquanto empurra
    if (t > formT) {
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(t * 0.004f + i * 0.25f, 1.f);
            float x = B.x + (i - 1.5f) * plateW * 0.5f;
            cv.taper({ PointF(x, y - 4.f * k - ph * 4.f * k), PointF(x, y - 18.f * k - ph * 10.f * k) }, 3.f * k, 0.5f * k,
                     rgb(140, 165, 210), 0.6f * (1.f - ph) * out, true);
        }
    }

    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        if (a < 90.f) cv.glow(PointF(B.x, pressY), 22.f * k, rgb(220, 230, 255), 0.6f * (1.f - a / 90.f));
        // rachaduras saindo dos pés
        float crack = clamp01(a / 160.f) * out;
        for (int i = 0; i < 7; ++i) {
            float ang = i / 7.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
            float len = (12.f + 10.f * rnd(fx.seed, i, 2)) * k * easeOut(clamp01(a / 160.f));
            PointF e(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
            cv.polyline(jagged(feetB, e, fx.seed + i, 2.f * k, 4), 2.5f * k, rgb(45, 38, 32), 0.75f * crack, false);
        }
        groundMark(cv, Mat::Ground, feetB, 14.f * bk, 0.6f * out, fx.seed);
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(190, 205, 235), 0.7f * (1.f - v), 0.45f);
        // poeira espremida para os lados
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((a - (i % 3) * 25.f) / 650.f);
            if (u <= 0.f) continue;
            float side = (i % 2) ? 1.f : -1.f;
            float spread = (6.f + 26.f * easeOut(u)) * k * (0.6f + 0.5f * rnd(fx.seed, i, 3));
            PointF p(feetB.x + side * spread, feetB.y - 2.f * k - u * 6.f * k + srnd(fx.seed, i, 4) * 3.f * k);
            cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(190, 178, 160), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Rock, fx.color, feetB, fx.seed + 5u, a, 6, 520.f, 0.09f, 1.5f, 0.7f, feetB.y);
        cv.sparks(PointF(B.x, pressY), fx.seed + 7u, 6, a, 350.f, 0.13f, rgb(255, 210, 130), 0.3f);
    }
}

// Heavy Slam: quem usa salta alto (a sombra encolhe), a massa de aço despenca sobre o alvo com a sombra crescendo, e o
// tranco levanta uma onda de choque no chão, cratera, pedras e uma parede de poeira
void fxMv_heavy_slam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(150, 162, 182), dark = rgb(50, 56, 70), shine = rgb(230, 238, 255);
    const float riseT = 420.f, fallT = 120.f, hitT = riseT + fallT;
    const float R = std::max(10.f * k, sc.halfA * 0.9f);
    const float peak = 48.f * k;

    PointF top(lerp(A, B, 0.6f).x, std::min(A.y, B.y) - peak);
    if (t < hitT) {
        PointF c;
        if (t < riseT) {
            float u = clamp01(t / riseT);
            PointF g = lerp(A, B, 0.6f * easeOut(u));
            c = PointF(g.x, lerp(A, top, easeOut(u)).y);
        } else {
            float u = easeIn(clamp01((t - riseT) / fallT));
            c = lerp(top, B, u);
        }
        float hA = clamp01(1.f - (feetA.y - c.y) / (peak * 1.5f));
        float hB = clamp01((c.y - top.y) / std::max(1.f, B.y - top.y));
        if (t < riseT) cv.shade(feetA, R * (0.4f + 0.6f * hA), R * 0.35f * (0.4f + 0.6f * hA), rgb(10, 10, 15), 0.4f * hA);
        cv.shade(feetB, R * (0.4f + 0.8f * hB), R * 0.38f * (0.4f + 0.8f * hB), rgb(10, 10, 15), 0.25f + 0.35f * hB);
        // massa de aço
        cv.disc(c, R, R * 0.9f, 0.f, dark, 0.95f);
        cv.disc(c, R * 0.86f, R * 0.76f, 0.f, steel, 0.95f);
        cv.disc(PointF(c.x - R * 0.35f, c.y - R * 0.35f), R * 0.32f, R * 0.14f, -0.5f, shine, 0.8f, true);
        // linhas de queda
        if (t > riseT) {
            for (int i = 0; i < 6; ++i) {
                float x = c.x + (i - 2.5f) * R * 0.35f;
                float len = (14.f + 10.f * rnd(fx.seed, i, 1)) * k;
                cv.taper({ PointF(x, c.y - R * 0.6f), PointF(x, c.y - R * 0.6f - len) }, 2.6f * k, 0.4f * k, rgb(200, 215, 240), 0.7f, false);
            }
        } else if (t < 90.f) {
            burst(cv, Mat::Ground, fx.color, feetA, fx.seed + 2u, t, 5, 400.f, 0.07f, 1.4f, 0.7f, feetA.y);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float out = clamp01((D - t) / 300.f);
        if (a < 100.f) {
            cv.glow(B, 34.f * k, rgb(235, 240, 255), 0.6f * (1.f - a / 100.f));
            cv.glow(feetB, 14.f * k, WHITE, 0.9f * (1.f - a / 100.f));
        }
        groundMark(cv, Mat::Ground, feetB, 20.f * bk, 0.75f * out, fx.seed);
        cv.shade(feetB, 16.f * k, 6.f * k, rgb(35, 28, 22), 0.5f * out);
        for (int w = 0; w < 2; ++w) {
            float vw = clamp01((a - w * 90.f) / 600.f);
            if (vw <= 0.f) continue;
            cv.ring(feetB, (10.f + 44.f * easeOut(vw)) * k, 4.f * k * (1.f - vw) + 0.8f * k, rgb(205, 190, 165), 0.75f * (1.f - vw), 0.42f, 0.04f, a * 0.01f, false);
        }
        for (int i = 0; i < 14; ++i) {
            float u = clamp01((a - (i % 3) * 30.f) / 800.f);
            if (u <= 0.f) continue;
            float ang = i / 14.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (8.f + 34.f * easeOut(u)) * k,
                     feetB.y + std::sin(ang) * (3.f + 14.f * easeOut(u)) * k - u * 10.f * k);
            cv.cloud(p, (6.f + 12.f * u) * k, i + u, i, rgb(192, 180, 160), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Rock, fx.color, feetB, fx.seed + 5u, a, 10, 700.f, 0.14f, 2.f, 0.8f, feetB.y);
        cv.sparks(PointF(B.x, B.y - sc.halfB * 0.5f), fx.seed + 8u, 8, a, 380.f, 0.15f, rgb(255, 205, 120), 0.4f);
        // a massa quica de leve e some
        if (a < 260.f) {
            float u = a / 260.f;
            PointF c(B.x, B.y - bump(u) * 8.f * k);
            cv.disc(c, R, R * 0.9f, 0.f, dark, 0.95f * (1.f - u));
            cv.disc(c, R * 0.86f, R * 0.76f, 0.f, steel, 0.95f * (1.f - u));
        }
    }
}

// Iron Defense: placas hexagonais de aço vêm voando e se encaixam numa carapaça em volta de quem usa; um reflexo
// metálico desce pelo corpo, a carapaça some e o corpo fica com brilho de metal polido
void fxMv_iron_defense(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const float hA = std::max(10.f * k, sc.halfA);
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color steel = rgb(150, 165, 190), dark = rgb(55, 64, 82), shine = rgb(230, 240, 255), tint = rgb(140, 180, 255);
    float out = clamp01((D - t) / 350.f);

    auto hexagon = [&](const PointF& c, float r, float rot, float a) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 6; ++i) {
            float ang = rot + i * PI / 3.f;
            pts.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
        }
        sv.disc(c, r * 0.85f, r * 0.85f, rot, steel, 0.35f * a, false);
        sv.polyline(pts, 2.5f * k, dark, 0.85f * a, false);
        sv.polyline(pts, 1.4f * k, shine, 0.6f * a, true);
    };

    sv.groundLight(feetA, hA * 1.2f, tint, 0.35f * clamp01(t / 300.f) * out);
    // carapaça: 7 placas (uma no meio, seis em volta), cada uma chega voando em espiral
    float shellOut = clamp01(1.f - (t - 900.f) / 300.f) * out;
    const float pr = hA * 0.38f;
    for (int i = 0; i < 7; ++i) {
        float arrive = 120.f + i * 55.f;
        float u = clamp01((t - arrive + 260.f) / 260.f);
        if (u <= 0.f) continue;
        PointF slot = A;
        if (i > 0) {
            float ang = (i - 1) * PI / 3.f + PI / 6.f;
            slot = PointF(A.x + std::cos(ang) * pr * 1.73f, A.y + std::sin(ang) * pr * 1.73f);
        }
        float ang0 = rnd(fx.seed, i, 1) * 2.f * PI;
        float dist = (1.f - easeOut(u)) * hA * 2.2f;
        PointF p(slot.x + std::cos(ang0) * dist, slot.y + std::sin(ang0) * dist * 0.7f);
        hexagon(p, pr, (1.f - u) * 3.f + PI / 6.f, std::min(1.f, u * 1.5f) * shellOut);
        if (u >= 1.f && t - arrive < 90.f) sv.glow(slot, pr * 1.2f, shine, 0.8f * (1.f - (t - arrive) / 90.f));
    }
    // reflexo descendo pela carapaça
    if (t > 520.f && t < 1000.f) {
        float u = (t - 520.f) / 480.f;
        float y = A.y - hA + 2.f * hA * u;
        sv.line(PointF(A.x - hA * 0.9f, y - 4.f * k), PointF(A.x + hA * 0.9f, y + 4.f * k), 5.f * k, shine, 0.7f * bump(u), true);
        sv.light(A, rgb(190, 210, 255), 3);
    }
    // brilho metálico que fica no corpo
    if (t > 900.f) {
        float u = clamp01((t - 900.f) / 250.f);
        sv.glow(A, hA * 1.1f, tint, 0.3f * u * out);
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(t * 0.0015f + rnd(fx.seed, i, 3), 1.f);
            PointF p(A.x + srnd(fx.seed, i, 4) * hA * 0.8f, A.y + srnd(fx.seed, i, 5) * hA * 0.8f);
            float a = bump(ph) * u * out;
            sv.line(PointF(p.x - 5.f * k * a, p.y), PointF(p.x + 5.f * k * a, p.y), 2.5f * k, shine, a, true);
            sv.line(PointF(p.x, p.y - 5.f * k * a), PointF(p.x, p.y + 5.f * k * a), 2.5f * k, shine, a, true);
        }
    }
}

// Iron Head: a cabeça de quem usa fica coberta de aço reluzente (brilho em cruz girando), investe e acerta com um
// estalo metálico: anéis de pressão em sequência, faíscas e lascas
void fxMv_iron_head(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(165, 178, 200), shine = rgb(240, 246, 255), blue = rgb(110, 160, 245);
    const float chargeT = 260.f, dashT = 140.f, hitT = chargeT + dashT;
    const PointF hit(B.x - dir.x * sc.halfB * 0.55f, B.y - dir.y * sc.halfB * 0.45f);

    auto gleam = [&](const PointF& c, float r, float rot, float a) {
        for (int i = 0; i < 2; ++i) {
            float ang = rot + i * PI * 0.5f;
            PointF e(std::cos(ang) * r, std::sin(ang) * r);
            cv.taper({ c, PointF(c.x + e.x, c.y + e.y) }, 3.f * k, 0.3f * k, shine, a, true);
            cv.taper({ c, PointF(c.x - e.x, c.y - e.y) }, 3.f * k, 0.3f * k, shine, a, true);
        }
        cv.glow(c, r * 0.5f, blue, 0.6f * a);
    };

    if (t < hitT + 60.f) {
        float u = clamp01((t - chargeT) / dashT);
        PointF startH(A.x + dir.x * sc.halfA * 0.4f, sc.Atop.y + sc.halfA * 0.4f);
        PointF c = t < chargeT ? startH : lerp(startH, hit, easeIn(u));
        float ch = clamp01(t / chargeT);
        cv.disc(c, 8.f * k * ch, 6.f * k * ch, 0.f, steel, 0.55f * ch, false);
        cv.glow(c, 10.f * k * ch, blue, 0.4f * ch);
        gleam(c, 12.f * k * ch, t * 0.01f, ch * (t < chargeT ? 1.f : 0.6f));
        cv.light(c, rgb(180, 205, 255), 2);
        if (t > chargeT) {
            float fade = clamp01(1.f - (t - hitT) / 60.f);
            cv.taper({ c, lerp(startH, c, 0.5f), startH }, 14.f * k, 3.f * k, rgb(150, 175, 215), 0.45f * fade, false);
            for (int i = 0; i < 6; ++i) {
                float lane = srnd(fx.seed, i, 2) * 10.f * k;
                PointF a0(c.x + perp.x * lane, c.y + perp.y * lane);
                PointF b0(a0.x - dir.x * (16.f + 14.f * rnd(fx.seed, i, 3)) * k, a0.y - dir.y * (16.f + 14.f * rnd(fx.seed, i, 3)) * k);
                cv.taper({ a0, b0 }, 2.6f * k, 0.4f * k, rgb(220, 230, 250), 0.8f * fade, false);
            }
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        if (a < 70.f) {
            cv.glow(hit, 26.f * k, rgb(230, 238, 255), 0.65f * (1.f - a / 70.f));
            gleam(hit, 22.f * k * (1.f - a / 140.f), 0.4f, 1.f - a / 70.f);
        }
        for (int w = 0; w < 3; ++w) {
            float vw = clamp01((a - w * 60.f) / 360.f);
            if (vw <= 0.f) continue;
            cv.ring(hit, (5.f + 20.f * easeOut(vw)) * k, 2.8f * k * (1.f - vw) + 0.6f * k, w == 1 ? blue : rgb(200, 212, 235), 0.8f * (1.f - vw), 0.7f);
        }
        cv.sparks(hit, fx.seed + 4u, 12, a, 400.f, 0.17f, rgb(255, 215, 130), 0.35f);
        burst(cv, Mat::Steel, fx.color, hit, fx.seed + 6u, a, 5, 480.f, 0.1f, 1.6f, 0.45f, feetB.y);
        cv.light(hit, rgb(220, 230, 255), (int)(5 * (1.f - v)));
    }
}

// Iron Tail: a cauda vira uma lâmina de aço que gira num arco largo por cima e desce no alvo; o rastro brilhante do
// arco fica no ar, o choque solta faíscas e um corte metálico atravessado
void fxMv_iron_tail(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(165, 178, 200), dark = rgb(60, 68, 86), shine = rgb(240, 246, 255);
    const float R = std::max(L, 26.f * k);
    const float base = std::atan2(d.y, d.x);
    const float a0 = base - 2.1f, a1 = base + 0.35f;
    const float windT = 300.f, swingT = 170.f, hitT = windT + swingT * 0.85f;

    auto arcPts = [&](float head, float span) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 10; ++i) {
            float ang = head - span * i / 10.f;
            pts.emplace_back(A.x + std::cos(ang) * R, A.y + std::sin(ang) * R * 0.8f);
        }
        return pts;
    };
    // preparo: a ponta da cauda brilha atrás de quem usa
    if (t < windT) {
        float u = t / windT;
        PointF p(A.x + std::cos(a0) * R * 0.5f, A.y + std::sin(a0) * R * 0.4f);
        cv.glow(p, 8.f * k * u, rgb(170, 200, 255), 0.6f * u);
        cv.disc(p, 4.f * k * u, 4.f * k * u, 0.f, steel, u);
        if (std::fmod(t, 120.f) < 30.f) cv.glow(p, 5.f * k, WHITE, 0.8f);
    }
    // golpe: lâmina varrendo o arco
    if (t >= windT && t < windT + swingT + 260.f) {
        float u = clamp01((t - windT) / swingT);
        float head = a0 + (a1 - a0) * easeIn(u);
        float span = std::min(head - a0, 1.4f);
        float fade = clamp01(1.f - (t - windT - swingT) / 260.f);
        if (span > 0.05f) {
            auto pts = arcPts(head, span);
            cv.taper(pts, 14.f * k, 2.f * k, dark, 0.55f * fade, false);
            cv.taper(pts, 10.f * k, 1.5f * k, steel, 0.9f * fade, false);
            cv.taper(pts, 3.f * k, 0.5f * k, shine, fade, true);
            cv.light(pts[0], rgb(190, 210, 255), 2);
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 460.f);
        if (a < 80.f) cv.glow(B, 28.f * k, rgb(225, 235, 255), 0.6f * (1.f - a / 80.f));
        // corte atravessado no alvo
        PointF c1(B.x - 14.f * k, B.y - 10.f * k), c2(B.x + 14.f * k, B.y + 10.f * k);
        float cut = clamp01(a / 70.f) * (1.f - v);
        cv.taper({ lerp(c1, c2, clamp01(a / 70.f)), c1 }, 5.f * k, 1.f * k, rgb(120, 150, 210), cut, false);
        cv.taper({ lerp(c1, c2, clamp01(a / 70.f)), c1 }, 2.5f * k, 0.5f * k, shine, cut, true);
        cv.ring(B, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(200, 215, 240), 0.75f * (1.f - v), 0.6f);
        cv.sparks(B, fx.seed + 2u, 12, a, 420.f, 0.17f, rgb(255, 210, 120), 0.4f);
        burst(cv, Mat::Steel, fx.color, B, fx.seed + 3u, a, 6, 500.f, 0.1f, 1.7f, 0.5f, feetB.y);
        groundMark(cv, Mat::Ground, feetB, 9.f * cv.k(), 0.5f * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
        cv.light(B, rgb(220, 230, 255), (int)(4 * (1.f - v)));
    }
}

// Magnet Bomb: uma esfera de aço com dois polos (vermelho e azul) e laços de campo magnético girando persegue o alvo
// numa curva e gruda nele; explode com estalos elétricos, faíscas e estilhaços
void fxMv_magnet_bomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(160, 170, 188), dark = rgb(52, 58, 72), red = rgb(235, 70, 70), blue = rgb(70, 130, 255);
    const float formT = 180.f, travel = std::max(320.f, L / k * 6.f), stickT = 160.f;
    const float hitT = formT + travel, boomT = hitT + stickT;
    const float r = 6.f * k;
    const float side = rnd(fx.seed, 0, 1) > 0.5f ? 1.f : -1.f;

    auto at = [&](float ms) {
        float u = clamp01((ms - formT) / travel);
        PointF p = lerp(A, B, easeOut(u) * 0.95f + u * 0.05f);
        float bend = std::sin(u * PI) * std::min(L * 0.35f, 24.f * k) * side;
        return PointF(p.x + perp.x * bend, p.y + perp.y * bend - std::sin(u * PI) * 8.f * k);
    };
    auto bomb = [&](const PointF& c, float s, float a) {
        float rot = t * 0.008f;
        for (int j = 0; j < 3; ++j) {
            float tilt = rot + j * PI / 3.f;
            std::vector<PointF> pts;
            for (int i = 0; i <= 14; ++i) {
                float ang = i / 14.f * 2.f * PI;
                float x = std::cos(ang) * r * 2.f * s, y = std::sin(ang) * r * 0.8f * s;
                pts.emplace_back(c.x + x * std::cos(tilt) - y * std::sin(tilt), c.y + x * std::sin(tilt) + y * std::cos(tilt));
            }
            cv.polyline(pts, 2.5f * k * s, j == 1 ? rgb(170, 140, 255) : rgb(130, 180, 255), 0.45f * a, true);
        }
        cv.disc(c, r * s, r * s, 0.f, dark, a);
        cv.disc(c, r * 0.85f * s, r * 0.85f * s, 0.f, steel, a);
        PointF pa(c.x + std::cos(rot * 2.f) * r * 0.55f * s, c.y + std::sin(rot * 2.f) * r * 0.55f * s);
        PointF pb(c.x - std::cos(rot * 2.f) * r * 0.55f * s, c.y - std::sin(rot * 2.f) * r * 0.55f * s);
        cv.disc(pa, r * 0.3f * s, r * 0.3f * s, 0.f, red, a, true);
        cv.disc(pb, r * 0.3f * s, r * 0.3f * s, 0.f, blue, a, true);
        cv.disc(PointF(c.x - r * 0.3f * s, c.y - r * 0.35f * s), r * 0.25f * s, r * 0.12f * s, -0.5f, WHITE, 0.8f * a, true);
    };

    if (t < boomT) {
        PointF c = t < formT ? PointF(A.x + dir.x * sc.halfA * 0.5f, A.y + dir.y * sc.halfA * 0.5f) : at(t);
        if (t >= hitT) c = PointF(B.x - dir.x * sc.halfB * 0.4f + srnd(fx.seed, (int)(t / 30.f), 4) * 1.5f * k, B.y - dir.y * sc.halfB * 0.3f);
        float s = clamp01(t / formT);
        if (t > formT && t < hitT)
            cv.taper(trailPath(at, t, 14.f, 8), r * 1.4f, 1.f * k, rgb(130, 160, 230), 0.4f, true);
        bomb(c, s, 1.f);
        // bip piscando enquanto grudada
        if (t >= hitT && std::fmod(t - hitT, 60.f) < 30.f) cv.glow(c, r * 1.6f, red, 0.6f);
        cv.light(c, rgb(150, 170, 255), 2);
    }
    float a = t - boomT;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        PointF c(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (a < 90.f) {
            cv.glow(c, 30.f * k, rgb(255, 220, 170), 0.7f * (1.f - a / 90.f));
            cv.glow(c, 10.f * k, WHITE, 1.f - a / 90.f);
        }
        cv.ring(c, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(150, 180, 255), 0.75f * (1.f - v), 0.65f);
        if (a < 260.f) {
            for (int i = 0; i < 4; ++i) {
                float ang = rnd(fx.seed + (uint32_t)(a / 50.f), i, 7) * 2.f * PI;
                PointF e(c.x + std::cos(ang) * 20.f * k, c.y + std::sin(ang) * 14.f * k);
                drawLightning(cv, jagged(c, e, fx.seed + (uint32_t)(a / 50.f) * 13u + i, 4.f * k, 5), rgb(140, 180, 255), 1.f - a / 260.f, k);
            }
        }
        cv.sparks(c, fx.seed + 5u, 14, a, 460.f, 0.18f, rgb(255, 200, 110), 0.4f);
        burst(cv, Mat::Steel, fx.color, c, fx.seed + 6u, a, 8, 560.f, 0.13f, 1.6f, 0.5f, feetB.y);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((a - 60.f) / 520.f);
            if (u <= 0.f) continue;
            PointF p(c.x + srnd(fx.seed, i, 8) * 8.f * k, c.y - 4.f * k - u * 14.f * k);
            cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(80, 80, 88), 0.4f * bump(u), false);
        }
        scorch(cv, feetB, 10.f * cv.k(), 0.5f * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
        cv.light(c, rgb(255, 210, 150), (int)(6 * (1.f - v)));
    }
}

// Metal Burst: quem usa absorve energia numa casca metálica que se fecha e esquenta, depois devolve tudo de uma vez num
// leque de estilhaços de aço que cruzam até o alvo e estouram num clarão prateado
void fxMv_metal_burst(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(170, 182, 205), shine = rgb(240, 246, 255), hot = rgb(255, 190, 120);
    const float chargeT = 480.f, flyT = 220.f, hitT = chargeT + flyT;
    const float hA = std::max(10.f * k, sc.halfA);

    // carga: partículas entrando e casca encolhendo
    if (t < chargeT + 80.f) {
        float u = clamp01(t / chargeT);
        float fade = clamp01(1.f - (t - chargeT) / 80.f);
        cv.ring(A, hA * (1.6f - 0.7f * easeIn(u)), 3.f * k, mix(steel, hot, u), 0.7f * fade, 0.9f);
        cv.ring(A, hA * (1.2f - 0.4f * easeIn(u)), 2.5f * k, shine, 0.5f * u * fade, 0.9f, 0.05f, t * 0.02f);
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(t / 260.f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float rr = hA * 1.8f * (1.f - easeIn(ph));
            PointF p(A.x + std::cos(ang) * rr, A.y + std::sin(ang) * rr * 0.8f);
            PointF q(A.x + std::cos(ang) * (rr + 8.f * k), A.y + std::sin(ang) * (rr + 8.f * k) * 0.8f);
            cv.taper({ p, q }, 2.6f * k, 0.4f * k, mix(steel, hot, u), ph * fade, true);
        }
        cv.glow(A, hA * (0.6f + 0.5f * u), mix(rgb(140, 170, 230), hot, u), 0.5f * u * fade);
        cv.groundLight(feetA, hA * 1.3f, hot, 0.4f * u * fade);
        cv.light(A, rgb(255, 210, 160), (int)(1 + 4 * u));
    }
    // liberação: estilhaços em leque
    float a = t - chargeT;
    if (a >= 0.f) {
        if (a < 90.f) {
            cv.glow(A, hA * 1.6f, shine, 0.7f * (1.f - a / 90.f));
            cv.ring(A, hA * (0.8f + 1.2f * a / 90.f), 3.f * k, hot, 1.f - a / 90.f, 0.8f);
        }
        for (int i = 0; i < 9; ++i) {
            float delay = rnd(fx.seed, i, 3) * 60.f;
            float u = clamp01((a - delay) / flyT);
            if (u <= 0.f || u >= 1.f) continue;
            float spread = (i - 4.f) / 4.f;
            PointF tgt(B.x + perp.x * spread * sc.halfB * 0.8f, B.y + perp.y * spread * sc.halfB * 0.6f);
            PointF mid(lerp(A, tgt, 0.5f).x + perp.x * spread * 18.f * k, lerp(A, tgt, 0.5f).y + perp.y * spread * 18.f * k);
            auto at = [&](float ms) {
                float uu = clamp01((ms - delay) / flyT);
                PointF p1 = lerp(A, mid, uu), p2 = lerp(mid, tgt, uu);
                return lerp(p1, p2, uu);
            };
            PointF p = at(a), q = at(std::max(0.f, a - 16.f));
            float ang = std::atan2(p.y - q.y, p.x - q.x);
            cv.taper(trailPath(at, a, 14.f, 6), 4.f * k, 0.6f * k, hot, 0.6f, true);
            piece(cv, Mat::Steel, p, 3.5f * k, ang, 1.f, 1.f, fx.color, fx.seed, i, 2.2f);
        }
    }
    float h = t - hitT;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        if (h < 100.f) {
            cv.glow(B, 32.f * k, rgb(235, 240, 255), 0.7f * (1.f - h / 100.f));
            cv.glow(B, 12.f * k, hot, 0.8f * (1.f - h / 100.f));
        }
        cv.ring(B, (8.f + 28.f * easeOut(v)) * k, 3.2f * k * (1.f - v) + 0.6f * k, rgb(205, 215, 240), 0.8f * (1.f - v), 0.6f);
        cv.ring(B, (4.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, hot, 0.6f * (1.f - v), 0.6f);
        cv.sparks(B, fx.seed + 7u, 14, h, 450.f, 0.18f, hot, 0.4f);
        burst(cv, Mat::Steel, fx.color, B, fx.seed + 8u, h, 8, 520.f, 0.12f, 1.5f, 0.5f, feetB.y);
        scorch(cv, feetB, 9.f * cv.k(), 0.45f * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
        cv.light(B, rgb(255, 225, 180), (int)(6 * (1.f - v)));
    }
}

// Metal Claw: três garras de aço riscam o alvo na diagonal uma após a outra, cada corte com borda azulada e fio branco,
// faíscas saindo da ponta e arranhões que ficam um instante
void fxMv_metal_claw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color edge = rgb(90, 120, 185), steel = rgb(190, 205, 230), shine = rgb(245, 250, 255);
    const float reach = std::max(14.f * k, sc.halfB * 1.1f);
    const PointF sdir(-0.62f, 0.78f), sperp(0.78f, 0.62f);
    const float slashT = 90.f;

    // brilho das garras antes
    if (t < 140.f) {
        float u = t / 140.f;
        for (int c = 0; c < 3; ++c) {
            PointF p(B.x - sdir.x * reach + sperp.x * (c - 1) * 7.f * k, B.y - sdir.y * reach + sperp.y * (c - 1) * 7.f * k);
            cv.glow(p, 5.f * k * u, shine, 0.8f * u);
        }
    }
    for (int c = 0; c < 3; ++c) {
        float st = 120.f + c * 70.f;
        float a = t - st;
        if (a < 0.f) continue;
        float off = (c - 1) * 7.f * k;
        PointF s(B.x - sdir.x * reach + sperp.x * off, B.y - sdir.y * reach + sperp.y * off);
        PointF e(B.x + sdir.x * reach + sperp.x * off, B.y + sdir.y * reach + sperp.y * off);
        float u = clamp01(a / slashT);
        PointF head = lerp(s, e, easeOut(u));
        float fade = clamp01(1.f - (a - slashT) / 380.f);
        if (fade <= 0.f) continue;
        PointF tail = lerp(s, head, a < slashT ? 0.f : clamp01((a - slashT) / 380.f));
        cv.taper({ head, lerp(tail, head, 0.5f), tail }, 6.f * k, 1.2f * k, edge, 0.75f * fade, false);
        cv.taper({ head, lerp(tail, head, 0.5f), tail }, 3.f * k, 0.6f * k, steel, fade, true);
        cv.taper({ head, tail }, 1.4f * k, 0.3f * k, shine, fade, true);
        if (a < slashT) cv.glow(head, 6.f * k, shine, 0.9f);
        if (a >= slashT * 0.5f) cv.sparks(lerp(s, e, 0.5f), fx.seed + c * 11u, 5, a - slashT * 0.5f, 320.f, 0.15f, rgb(255, 215, 130), 0.3f);
    }
    float h = t - 120.f;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h > 60.f && h < 140.f) cv.glow(B, 22.f * k, rgb(210, 225, 255), 0.5f * (1.f - (h - 60.f) / 80.f));
        burst(cv, Mat::Steel, fx.color, B, fx.seed + 3u, h - 100.f, 5, 450.f, 0.1f, 1.3f, 0.4f, feetB.y);
        cv.light(B, rgb(200, 220, 255), (int)(3 * (1.f - v)));
    }
}

// Meteor Mash: punhos-meteoro de aço caem do céu em volta do alvo, cada um com cauda prateada e azul e sombra crescendo
// no chão; batem abrindo cratera, faíscas, pedras e poeira
void fxMv_meteor_mash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.75f;
    const Color steel = rgb(170, 182, 205), dark = rgb(55, 62, 80), shine = rgb(240, 246, 255), blue = rgb(110, 165, 255);
    const int count = 5;
    const float fallT = 300.f;
    float out = clamp01((D - t) / 300.f);

    for (int i = 0; i < count; ++i) {
        float st = i * 170.f + rnd(fx.seed, i, 1) * 50.f;
        PointF land = feetB;
        if (i > 0) {
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float rr = R * (0.35f + 0.65f * rnd(fx.seed, i, 3));
            land = PointF(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.6f);
        }
        PointF sky(land.x + sc.S * 0.9f, land.y - sc.S * 2.6f);
        float a = t - st;
        if (a < 0.f) continue;
        if (a < fallT) {
            float u = a / fallT;
            auto at = [&](float ms) { return lerp(sky, PointF(land.x, land.y - 5.f * k), easeIn(clamp01((ms - st) / fallT))); };
            PointF p = at(t);
            cv.shade(land, (3.f + 9.f * u) * k, (1.5f + 4.f * u) * k, rgb(10, 10, 15), 0.45f * u);
            comet(cv, trailPath(at, t, 16.f, 9), 16.f * k, rgb(90, 130, 220), rgb(170, 200, 255), shine, 0.95f);
            cv.disc(p, 6.f * k, 6.f * k, 0.f, dark, 1.f);
            cv.disc(p, 5.f * k, 5.f * k, 0.f, steel, 1.f);
            cv.disc(PointF(p.x - 1.5f * k, p.y - 2.f * k), 2.f * k, 1.f * k, -0.5f, WHITE, 0.9f, true);
            cv.glow(p, 12.f * k, blue, 0.5f);
            cv.light(p, rgb(160, 190, 255), 2);
            continue;
        }
        float h = a - fallT;
        if (h > 800.f) {
            groundMark(cv, Mat::Ground, land, 11.f * bk, 0.6f * out, fx.seed + i);
            continue;
        }
        float v = clamp01(h / 600.f);
        groundMark(cv, Mat::Ground, land, 11.f * bk, 0.6f * out, fx.seed + i);
        cv.shade(land, 7.f * k, 3.f * k, rgb(35, 28, 22), 0.5f * out);
        if (h < 80.f) {
            cv.glow(PointF(land.x, land.y - 4.f * k), 22.f * k, rgb(220, 232, 255), 0.7f * (1.f - h / 80.f));
            cv.glow(PointF(land.x, land.y - 4.f * k), 8.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(land, (5.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(170, 200, 255), 0.7f * (1.f - v), 0.45f);
        cv.sparks(PointF(land.x, land.y - 3.f * k), fx.seed + i * 17u, 6, h, 380.f, 0.15f, rgb(255, 215, 140), 0.6f);
        burst(cv, Mat::Rock, fx.color, PointF(land.x, land.y - 2.f * k), fx.seed + i * 23u, h, 4, 520.f, 0.1f, 1.4f, 0.7f, land.y);
        for (int j = 0; j < 3; ++j) {
            float u = clamp01((h - j * 40.f) / 650.f);
            if (u <= 0.f) continue;
            PointF p(land.x + srnd(fx.seed, i * 7 + j, 4) * 12.f * k, land.y - 2.f * k - u * 9.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, j + u, j, rgb(190, 178, 160), 0.5f * bump(u), false);
        }
        cv.light(land, rgb(190, 210, 255), (int)(4 * (1.f - v)));
    }
}

// Mirror Shot: um espelho polido se forma na frente de quem usa, cintila e rebate um feixe de luz ofuscante até o alvo,
// que explode num clarão de lente com raios em cruz, anéis coloridos e cacos de vidro brilhando
void fxMv_mirror_shot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color frame = rgb(70, 80, 105), glass = rgb(175, 205, 240), shine = rgb(245, 250, 255), beamC = rgb(150, 200, 255);
    const float formT = 260.f, shotT = 150.f, hitT = formT + shotT;
    const PointF M(A.x + dir.x * (sc.halfA + 6.f * k), A.y + dir.y * (sc.halfA + 6.f * k) - 4.f * k);
    float mirrorOut = clamp01((D - 250.f - t) / 200.f);
    float ang = std::atan2(perp.y, perp.x);

    // espelho
    float g = easeOut(clamp01(t / formT)) * mirrorOut;
    if (g > 0.01f) {
        cv.disc(M, 12.f * k * g, 5.f * k * g, ang, frame, 0.95f * g);
        cv.disc(M, 10.5f * k * g, 4.f * k * g, ang, glass, 0.95f * g);
        float sweep = std::fmod(t / 300.f, 1.f) * 2.f - 1.f;
        PointF sp(M.x + perp.x * sweep * 8.f * k * g, M.y + perp.y * sweep * 8.f * k * g);
        cv.disc(sp, 2.5f * k * g, 3.5f * k * g, ang, shine, 0.8f * g * bump(clamp01((sweep + 1.f) * 0.5f)), true);
        cv.glow(M, 14.f * k * g, beamC, 0.3f * g);
    }
    // feixe
    if (t >= formT) {
        float u = clamp01((t - formT) / shotT);
        float fade = clamp01(1.f - (t - hitT - 220.f) / 200.f);
        PointF head = lerp(M, B, easeOut(u));
        float flick = 0.85f + 0.15f * std::sin(t * 0.08f);
        cv.line(M, head, 14.f * k, beamC, 0.45f * fade * flick, true);
        cv.line(M, head, 6.f * k, rgb(210, 235, 255), 0.8f * fade, true);
        cv.line(M, head, 2.5f * k, shine, fade, true);
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(t * 0.003f + i * 0.2f, 1.f) * u;
            PointF p = lerp(M, B, ph);
            cv.glow(PointF(p.x + perp.x * srnd(fx.seed, i, 1) * 4.f * k, p.y + perp.y * srnd(fx.seed, i, 1) * 4.f * k), 2.5f * k, shine, 0.8f * fade);
        }
        cv.glow(M, 16.f * k, shine, 0.6f * fade);
        cv.light(lerp(M, head, 0.5f), rgb(200, 225, 255), 3);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        float fl = 1.f - v;
        // clarão de lente: raios em cruz e na diagonal
        for (int i = 0; i < 4; ++i) {
            float ra = i * PI * 0.25f;
            float len = (i % 2 ? 14.f : 30.f) * k * (0.5f + 0.5f * easeOut(clamp01(a / 120.f)));
            PointF e(std::cos(ra) * len, std::sin(ra) * len);
            cv.taper({ B, PointF(B.x + e.x, B.y + e.y) }, 4.f * k, 0.3f * k, shine, fl, true);
            cv.taper({ B, PointF(B.x - e.x, B.y - e.y) }, 4.f * k, 0.3f * k, shine, fl, true);
        }
        cv.glow(B, 26.f * k, beamC, 0.6f * fl);
        if (a < 100.f) cv.glow(B, 14.f * k, WHITE, 1.f - a / 100.f);
        for (int j = 0; j < 3; ++j) {
            PointF rc = lerp(B, M, 0.12f + j * 0.1f);
            cv.ring(rc, (3.f + j * 2.5f) * k * (1.f + v), 2.5f * k, hue(0.15f + j * 0.25f), 0.35f * fl, 1.f);
        }
        // cacos de vidro girando e brilhando
        for (int i = 0; i < 8; ++i) {
            float u = clamp01(a / 650.f);
            float an = rnd(fx.seed, i, 3) * 2.f * PI;
            float dist = (6.f + 20.f * easeOut(u)) * k * (0.6f + 0.4f * rnd(fx.seed, i, 4));
            PointF p(B.x + std::cos(an) * dist, B.y + std::sin(an) * dist * 0.8f + u * u * 10.f * k);
            float tw = 0.5f + 0.5f * std::sin(t * 0.04f + i * 1.3f);
            cv.disc(p, 2.5f * k, 1.2f * k, an + t * 0.01f, glass, (1.f - u), false);
            cv.glow(p, 2.5f * k, shine, (1.f - u) * tw);
        }
        cv.light(B, rgb(220, 235, 255), (int)(6 * fl));
    }
}

// Shift Gear: duas engrenagens de aço surgem atrás de quem usa, se encaixam e giram cada vez mais rápido soltando
// faíscas no dente; depois viram um fluxo de energia azul-metálica subindo pelo corpo
void fxMv_shift_gear(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const float hA = std::max(10.f * k, sc.halfA);
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color steel = rgb(160, 172, 195), dark = rgb(55, 62, 80), shine = rgb(240, 246, 255), blue = rgb(100, 165, 255);
    float out = clamp01((D - t) / 350.f);

    auto gear = [&](const PointF& c, float r, int teeth, float rot, float a) {
        sv.disc(c, r, r, 0.f, dark, 0.5f * a, false);
        sv.ring(c, r * 0.85f, 3.f * k, steel, a, 1.f, 0.f, 0.f, false);
        for (int i = 0; i < teeth; ++i) {
            float ang = rot + i * 2.f * PI / teeth;
            PointF p0(c.x + std::cos(ang) * r * 0.85f, c.y + std::sin(ang) * r * 0.85f);
            PointF p1(c.x + std::cos(ang) * r * 1.15f, c.y + std::sin(ang) * r * 1.15f);
            sv.line(p0, p1, 3.5f * k, steel, a, false);
        }
        for (int i = 0; i < 3; ++i) {
            float ang = rot + i * 2.f * PI / 3.f;
            sv.line(c, PointF(c.x + std::cos(ang) * r * 0.8f, c.y + std::sin(ang) * r * 0.8f), 2.5f * k, steel, 0.85f * a, false);
        }
        sv.disc(c, r * 0.22f, r * 0.22f, 0.f, shine, a, false);
        sv.ring(c, r * 0.85f, 1.2f * k, shine, 0.4f * a, 1.f, 0.f, 0.f, true);
    };

    float appear = easeOut(clamp01(t / 300.f));
    float gearOut = clamp01(1.f - (t - 950.f) / 250.f) * out;
    // velocidade cresce: ângulo é a integral de uma rotação acelerando
    float rot = 0.0000045f * t * t + 0.002f * t;
    const float r1 = hA * 0.75f, r2 = hA * 0.5f;
    PointF c1(A.x - hA * 0.45f, A.y - hA * 0.35f);
    PointF c2(c1.x + (r1 + r2) * 0.98f * 0.8f, c1.y + (r1 + r2) * 0.98f * 0.6f);
    float ga = appear * gearOut;
    if (ga > 0.01f) {
        sv.glow(lerp(c1, c2, 0.5f), hA * 1.3f, blue, 0.25f * ga);
        gear(c1, r1 * appear, 10, rot, ga);
        gear(c2, r2 * appear, 7, -rot * (r1 / r2) + 0.2f, ga);
        PointF mesh = lerp(c1, c2, r1 / (r1 + r2));
        if (t > 350.f) sv.sparks(mesh, fx.seed + (uint32_t)(t / 200.f), 3, std::fmod(t, 200.f), 220.f, 0.12f, rgb(255, 210, 130), 0.5f);
        sv.light(mesh, rgb(170, 200, 255), 2);
    }
    // energia subindo pelo corpo
    if (t > 700.f) {
        float u = clamp01((t - 700.f) / 250.f) * out;
        sv.groundLight(feetA, hA * 1.2f, blue, 0.45f * u);
        for (int i = 0; i < 8; ++i) {
            float ph = std::fmod(t * 0.0022f + rnd(fx.seed, i, 1), 1.f);
            float x = A.x + srnd(fx.seed, i, 2) * hA * 0.85f;
            float y = feetA.y - ph * hA * 2.2f;
            sv.taper({ PointF(x, y), PointF(x, y + 12.f * k) }, 3.f * k, 0.5f * k, i % 2 ? blue : shine, bump(ph) * u, true);
        }
        sv.glow(A, hA, blue, 0.25f * u);
    }
}

// Smart Strike: uma mira prateada se fecha sobre o alvo, uma ponta de aço fina e afiada parte reta e certeira e o
// atravessa num estalo preciso, com uma linha de corte que vaza pelo outro lado
void fxMv_smart_strike(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(185, 198, 222), edge = rgb(80, 110, 175), shine = rgb(245, 250, 255);
    const float aimT = 280.f, flyT = 120.f, hitT = aimT + flyT;
    const float ang = std::atan2(d.y, d.x);

    // mira fechando
    if (t < hitT + 80.f) {
        float u = easeOut(clamp01(t / aimT));
        float fade = clamp01(1.f - (t - hitT) / 80.f);
        float rr = (26.f - 14.f * u) * k;
        cv.ring(B, rr, 2.5f * k, edge, 0.75f * fade, 0.8f, 0.f, 0.f, false);
        cv.ring(B, rr, 1.2f * k, shine, 0.6f * fade, 0.8f);
        for (int i = 0; i < 4; ++i) {
            float a2 = i * PI * 0.5f + (1.f - u) * 1.2f;
            PointF p0(B.x + std::cos(a2) * rr * 0.7f, B.y + std::sin(a2) * rr * 0.56f);
            PointF p1(B.x + std::cos(a2) * rr * 1.25f, B.y + std::sin(a2) * rr * 1.f);
            cv.line(p0, p1, 2.5f * k, edge, 0.8f * fade, false);
        }
    }
    // ponta de aço
    if (t < aimT) {
        float u = t / aimT;
        PointF p(A.x + dir.x * sc.halfA * 0.5f, A.y + dir.y * sc.halfA * 0.5f);
        cv.disc(p, 10.f * k * u, 1.6f * k * u, ang, steel, u);
        if (u > 0.7f) cv.glow(PointF(p.x + dir.x * 10.f * k, p.y + dir.y * 10.f * k), 5.f * k, shine, (u - 0.7f) / 0.3f);
    } else if (t < hitT) {
        float u = (t - aimT) / flyT;
        PointF s(A.x + dir.x * sc.halfA * 0.5f, A.y + dir.y * sc.halfA * 0.5f);
        PointF p = lerp(s, B, u);
        cv.taper({ p, s }, 4.f * k, 0.4f * k, rgb(150, 180, 230), 0.6f, true);
        cv.disc(p, 12.f * k, 2.f * k, ang, edge, 1.f);
        cv.disc(p, 10.f * k, 1.3f * k, ang, steel, 1.f);
        cv.glow(PointF(p.x + dir.x * 10.f * k, p.y + dir.y * 10.f * k), 4.f * k, shine, 1.f);
        cv.light(p, rgb(200, 220, 255), 2);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        PointF through(B.x + dir.x * 30.f * k, B.y + dir.y * 30.f * k);
        PointF back(B.x - dir.x * 16.f * k, B.y - dir.y * 16.f * k);
        float ext = easeOut(clamp01(a / 90.f));
        cv.taper({ lerp(back, through, ext), back }, 4.f * k, 1.f * k, edge, 1.f - v, false);
        cv.taper({ lerp(back, through, ext), back }, 2.f * k, 0.5f * k, shine, 1.f - v, true);
        if (a < 70.f) {
            cv.glow(B, 18.f * k, rgb(220, 232, 255), 0.7f * (1.f - a / 70.f));
            cv.glow(B, 6.f * k, WHITE, 1.f - a / 70.f);
        }
        cv.ring(B, (4.f + 16.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(190, 210, 245), 0.8f * (1.f - v), 0.7f);
        cv.sparks(B, fx.seed + 2u, 8, a, 360.f, 0.16f, rgb(255, 220, 140), 0.3f);
        burst(cv, Mat::Steel, fx.color, B, fx.seed + 4u, a, 4, 420.f, 0.1f, 1.2f, 0.4f, feetB.y);
        cv.light(B, rgb(210, 225, 255), (int)(4 * (1.f - v)));
    }
}

// Steel Beam: quem usa junta estilhaços e luz metálica na frente do corpo e dispara um feixe grosso de aço prateado,
// com anéis correndo pelo feixe e lascas faiscando nas bordas; o esforço arranca lascas de quem usa
void fxMv_steel_beam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF P0 = sc.from, P1 = sc.end;
    const PointF d(P1.x - P0.x, P1.y - P0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color outer = rgb(110, 135, 185), silver = rgb(195, 208, 230), shine = rgb(248, 251, 255), hot = rgb(255, 215, 150);
    const float chargeT = 380.f, growT = 150.f, endT = D - 320.f;

    // carga
    if (t < chargeT + 60.f) {
        float u = clamp01(t / chargeT);
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(t / 280.f + rnd(fx.seed, i, 1), 1.f);
            float an = rnd(fx.seed, i, 2) * 2.f * PI;
            float rr = (34.f * (1.f - easeIn(ph)) + 4.f) * k;
            PointF p(P0.x + std::cos(an) * rr, P0.y + std::sin(an) * rr * 0.8f);
            piece(cv, Mat::Steel, p, 2.5f * k, an + PI, ph * u, 1.f, fx.color, fx.seed, i, 1.8f);
        }
        cv.glow(P0, (8.f + 14.f * u) * k, outer, 0.6f * u);
        cv.glow(P0, (3.f + 6.f * u) * k, shine, u);
        sc.self->glow(sc.A, sc.halfA * 1.1f, silver, 0.3f * u);
        cv.light(P0, rgb(190, 210, 255), (int)(1 + 3 * u));
    }
    // feixe
    if (t >= chargeT) {
        float g = easeOut(clamp01((t - chargeT) / growT));
        float fade = clamp01((D - t) / 320.f);
        float thin = t > endT ? 0.4f + 0.6f * fade : 1.f;
        PointF head(P0.x + d.x * g, P0.y + d.y * g);
        float flick = 0.9f + 0.1f * std::sin(t * 0.09f);
        cv.line(P0, head, 26.f * k * thin * flick, outer, 0.55f * fade, true);
        cv.line(P0, head, 15.f * k * thin, silver, 0.85f * fade, true);
        cv.line(P0, head, 6.f * k * thin, shine, fade, true);
        // anéis correndo pelo feixe (vistos de lado: elipses finas atravessadas)
        float bang = std::atan2(perp.y, perp.x);
        for (int i = 0; i < 6; ++i) {
            float ph = std::fmod(t * 0.0025f + i / 6.f, 1.f);
            if (ph > g) continue;
            PointF p = lerp(P0, P1, ph);
            cv.disc(p, 15.f * k * thin, 3.f * k, bang, silver, 0.45f * fade * bump(ph), true);
        }
        // lascas nas bordas
        for (int i = 0; i < 12; ++i) {
            float ph = std::fmod(t * 0.0035f + rnd(fx.seed, i, 3), 1.f);
            if (ph > g) continue;
            float side = srnd(fx.seed, i, 4);
            PointF p(P0.x + d.x * ph + perp.x * side * 14.f * k, P0.y + d.y * ph + perp.y * side * 14.f * k);
            piece(cv, Mat::Steel, p, 2.f * k, std::atan2(dir.y, dir.x), 0.8f * fade, 1.f, fx.color, fx.seed, i + 20, 2.4f);
        }
        for (int i = 0; i < 4; ++i)
            cv.groundLight(PointF(lerp(P0, head, (i + 0.5f) / 4.f).x, lerp(P0, head, (i + 0.5f) / 4.f).y + 14.f * k), 16.f * k, outer, 0.35f * fade);
        // ponta: choque
        cv.glow(head, 22.f * k * thin, silver, 0.6f * fade);
        cv.glow(head, 9.f * k, shine, 0.9f * fade);
        cv.sparks(head, fx.seed + (uint32_t)(t / 160.f), 5, std::fmod(t, 160.f), 300.f, 0.16f, hot, 0.4f);
        cv.glow(P0, 16.f * k * thin, shine, 0.7f * fade);
        cv.light(head, rgb(200, 220, 255), (int)(5 * fade));
        cv.light(lerp(P0, head, 0.5f), rgb(190, 210, 255), (int)(4 * fade));
        // recuo: lascas saindo de quem usa
        burst(cv, Mat::Steel, fx.color, sc.A, fx.seed + 31u, t - chargeT, 6, 600.f, 0.07f, 1.3f, 0.5f, feetA.y);
    }
}

// Steel Roller: quem usa vira um rolo de aço listrado que roda pelo chão até o alvo, amassando tudo: deixa rastro
// achatado, joga pedrinhas para a frente e esmaga o alvo com poeira e um tranco
void fxMv_steel_roller(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color steel = rgb(160, 172, 195), dark = rgb(50, 56, 72), shine = rgb(238, 244, 255);
    const float formT = 200.f, rollT = 380.f, hitT = formT + rollT * 0.85f;
    const float rad = 8.f * k, halfLen = std::max(12.f * k, sc.halfB * 0.9f);
    float out = clamp01((D - t) / 300.f);

    auto centerAt = [&](float u) {
        PointF g = lerp(feetA, PointF(feetB.x + dir.x * 10.f * k, feetB.y + dir.y * 10.f * k), u);
        return PointF(g.x, g.y - rad);
    };
    float u = clamp01((t - formT) / rollT);
    float ue = easeIn(u);
    // rastro achatado
    if (t > formT) {
        PointF g0 = feetA, g1 = lerp(feetA, PointF(feetB.x + dir.x * 10.f * k, feetB.y + dir.y * 10.f * k), ue);
        for (int s = -1; s <= 1; s += 2) {
            PointF off(perp.x * s * halfLen * 0.85f, perp.y * s * halfLen * 0.45f);
            cv.taper({ PointF(g1.x + off.x, g1.y + off.y), PointF(g0.x + off.x, g0.y + off.y) }, 3.f * k, 1.f * k, rgb(50, 42, 34), 0.6f * out, false);
        }
        cv.line(g0, g1, halfLen * 1.4f, rgb(70, 62, 52), 0.25f * out, false);
    }
    // rolo
    if (t < hitT + 260.f) {
        float a = clamp01(t / formT) * clamp01(1.f - (t - hitT) / 260.f);
        PointF c = centerAt(ue);
        PointF ax(perp.x * halfLen, perp.y * halfLen * 0.55f);
        PointF e0(c.x - ax.x, c.y - ax.y), e1(c.x + ax.x, c.y + ax.y);
        cv.shade(PointF(c.x, c.y + rad), halfLen * 1.1f, rad * 0.5f, rgb(10, 10, 15), 0.4f * a);
        cv.line(e0, e1, rad * 2.2f, dark, a, false);
        cv.line(e0, e1, rad * 1.8f, steel, a, false);
        // listras girando: posição vertical das listras anda com a rolagem
        float roll = (t - formT) * 0.02f;
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(roll + i * 0.25f, 1.f);
            float yoff = std::cos(ph * PI) * rad * 0.85f;
            float vis = std::sin(ph * PI);
            cv.line(PointF(e0.x, e0.y + yoff), PointF(e1.x, e1.y + yoff), 2.5f * k, dark, 0.7f * a * vis, false);
        }
        cv.line(PointF(e0.x, e0.y - rad * 0.55f), PointF(e1.x, e1.y - rad * 0.55f), 2.5f * k, shine, 0.7f * a, true);
        cv.disc(e0, rad * 0.45f, rad * 1.05f, 0.f, dark, a);
        cv.disc(e1, rad * 0.45f, rad * 1.05f, 0.f, steel, a);
        cv.disc(e1, rad * 0.15f, rad * 0.3f, 0.f, shine, a);
        // pedrinhas chutadas à frente
        if (t > formT) {
            for (int i = 0; i < 4; ++i) {
                float ph = std::fmod(t * 0.006f + i * 0.25f, 1.f);
                PointF p(c.x + dir.x * (rad + ph * 12.f * k) + perp.x * srnd(fx.seed, i, 1) * halfLen * 0.6f,
                         c.y + rad - std::sin(ph * PI) * 8.f * k);
                piece(cv, Mat::Rock, p, 1.6f * k, ph * 6.f, a * (1.f - ph), 1.f, fx.color, fx.seed, i);
            }
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        if (a < 90.f) cv.glow(B, 26.f * k, rgb(225, 232, 250), 0.55f * (1.f - a / 90.f));
        groundMark(cv, Mat::Ground, feetB, 14.f * bk, 0.6f * out, fx.seed);
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(200, 188, 165), 0.7f * (1.f - v), 0.45f, 0.f, 0.f, false);
        for (int i = 0; i < 8; ++i) {
            float uu = clamp01((a - (i % 2) * 40.f) / 650.f);
            if (uu <= 0.f) continue;
            float an = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(an) * (6.f + 22.f * easeOut(uu)) * k, feetB.y + std::sin(an) * (3.f + 9.f * easeOut(uu)) * k - uu * 8.f * k);
            cv.cloud(p, (5.f + 9.f * uu) * k, i + uu, i, rgb(192, 180, 160), 0.55f * bump(uu), false);
        }
        burst(cv, Mat::Rock, fx.color, feetB, fx.seed + 6u, a, 7, 560.f, 0.11f, 1.5f, 0.7f, feetB.y);
        cv.sparks(PointF(B.x, feetB.y - 4.f * k), fx.seed + 8u, 7, a, 340.f, 0.14f, rgb(255, 210, 130), 0.5f);
    }
}

// Steel Wing: as asas viram lâminas de aço em meia-lua que cortam o alvo em X, uma de cada lado, com fio brilhante;
// penas metálicas se soltam e caem balançando
void fxMv_steel_wing(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color edge = rgb(85, 110, 170), steel = rgb(185, 198, 222), shine = rgb(245, 250, 255);
    const float reach = std::max(16.f * k, sc.halfB * 1.2f);
    const float swingT = 130.f;

    for (int w = 0; w < 2; ++w) {
        float st = 100.f + w * 110.f;
        float a = t - st;
        if (a < 0.f) continue;
        float s = w == 0 ? 1.f : -1.f;
        // centro do arco do lado de fora: a lâmina passa curva sobre o alvo
        PointF pc(B.x - s * reach * 0.9f, B.y - reach * 0.6f);
        float a0 = w == 0 ? -0.2f : PI + 0.2f;
        float sweep = 1.6f * s;
        float u = easeOut(clamp01(a / swingT));
        float fade = clamp01(1.f - (a - swingT) / 300.f);
        if (fade <= 0.f) continue;
        float headA = a0 + sweep * u;
        float span = std::min(std::fabs(sweep * u), 1.1f);
        std::vector<PointF> pts;
        for (int i = 0; i <= 9; ++i) {
            float an = headA - s * span * i / 9.f;
            pts.emplace_back(pc.x + std::cos(an) * reach * 1.3f, pc.y + std::sin(an) * reach * 1.3f);
        }
        cv.taper(pts, 12.f * k, 2.f * k, edge, 0.6f * fade, false);
        cv.taper(pts, 8.f * k, 1.4f * k, steel, 0.9f * fade, false);
        cv.taper(pts, 2.6f * k, 0.5f * k, shine, fade, true);
        // ponta das penas na borda de fora
        for (int i = 1; i < 9; i += 2) {
            float an = headA - s * span * i / 9.f;
            PointF p(pc.x + std::cos(an) * reach * 1.45f, pc.y + std::sin(an) * reach * 1.45f);
            cv.disc(p, 4.f * k, 1.4f * k, an, steel, 0.8f * fade * (1.f - i / 10.f));
        }
        if (a < swingT) cv.light(pts[0], rgb(200, 220, 255), 2);
        if (a > swingT * 0.6f) cv.sparks(B, fx.seed + w * 13u, 6, a - swingT * 0.6f, 340.f, 0.15f, rgb(255, 215, 130), 0.35f);
    }
    float h = t - 180.f;
    if (h >= 0.f) {
        float v = clamp01(h / 550.f);
        if (h < 80.f) cv.glow(B, 24.f * k, rgb(215, 228, 255), 0.6f * (1.f - h / 80.f));
        cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.5f * k, rgb(195, 210, 240), 0.7f * (1.f - v), 0.6f);
        // penas de aço caindo balançando
        for (int i = 0; i < 7; ++i) {
            float u = clamp01((h - i * 25.f) / 650.f);
            if (u <= 0.f) continue;
            float sx = srnd(fx.seed, i, 1);
            PointF p(B.x + sx * 18.f * k + std::sin(u * 9.f + i) * 5.f * k, B.y - 6.f * k + u * (sc.halfB + 8.f * k) + srnd(fx.seed, i, 2) * 6.f * k);
            float an = std::sin(u * 9.f + i) * 0.7f + 0.3f;
            cv.disc(p, 5.f * k, 1.6f * k, an, edge, 0.9f * (1.f - u));
            cv.disc(p, 4.f * k, 1.f * k, an, steel, 0.9f * (1.f - u));
            cv.glow(p, 2.f * k, shine, 0.6f * (1.f - u) * (0.5f + 0.5f * std::sin(t * 0.03f + i)));
        }
        burst(cv, Mat::Steel, fx.color, B, fx.seed + 5u, h, 4, 420.f, 0.1f, 1.2f, 0.4f, feetB.y);
    }
}

// Aqua Cutter: água se condensa num fio de alta pressão em forma de lâmina curva que voa até o alvo e corta na
// horizontal, deixando o rastro do corte, borrifo de gotas para a frente e névoa
void fxMv_aqua_cutter(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color deep = rgb(30, 100, 200), water = rgb(80, 165, 240), foam = rgb(215, 240, 255);
    const float formT = 160.f, flyT = 130.f, hitT = formT + flyT;
    const float W = std::max(14.f * k, sc.halfB);

    auto blade = [&](const PointF& c, float s, float a) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 8; ++i) {
            float v = -1.f + 2.f * i / 8.f;
            float bow = (1.f - v * v) * 6.f * k * s;
            pts.emplace_back(c.x + perp.x * v * W * s + dir.x * bow, c.y + perp.y * v * W * s * 0.8f + dir.y * bow);
        }
        cv.polyline(pts, 5.f * k, deep, 0.6f * a, false);
        cv.polyline(pts, 3.f * k, water, 0.9f * a, true);
        cv.polyline(pts, 1.3f * k, foam, a, true);
    };
    // condensação: gotas girando para dentro na frente de quem usa
    PointF F(A.x + dir.x * sc.halfA * 0.6f, A.y + dir.y * sc.halfA * 0.6f);
    if (t < formT) {
        float u = t / formT;
        for (int i = 0; i < 6; ++i) {
            float an = i / 6.f * 2.f * PI + u * 4.f;
            float rr = (14.f * (1.f - u) + 3.f) * k;
            piece(cv, Mat::Water_, PointF(F.x + std::cos(an) * rr, F.y + std::sin(an) * rr * 0.7f), 2.f * k, an + PI * 0.5f, 0.9f, 1.f, fx.color, fx.seed, i, 1.5f);
        }
        cv.glow(F, 8.f * k * u, water, 0.5f * u);
    } else if (t < hitT) {
        float u = (t - formT) / flyT;
        PointF c = lerp(F, B, u);
        blade(c, 0.6f + 0.4f * u, 1.f);
        cv.taper({ c, F }, 8.f * k, 1.f * k, water, 0.35f, false);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        float fade = 1.f - v;
        // corte: fio horizontal que abre e some
        float ext = easeOut(clamp01(a / 80.f));
        PointF c0(B.x - W * 1.3f * ext, B.y - 2.f * k), c1(B.x + W * 1.3f * ext, B.y + 2.f * k);
        cv.line(c0, c1, 6.f * k * fade, deep, 0.6f * fade, false);
        cv.line(c0, c1, 3.f * k, water, 0.9f * fade, true);
        cv.line(c0, c1, 1.4f * k, foam, fade, true);
        if (a < 70.f) cv.glow(B, 18.f * k, foam, 0.6f * (1.f - a / 70.f));
        burst(cv, Mat::Water_, fx.color, B, fx.seed + 3u, a, 10, 500.f, 0.14f, 1.4f, 0.3f, feetB.y);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(a / 600.f);
            PointF p(B.x + dir.x * u * 14.f * k + srnd(fx.seed, i, 1) * 10.f * k, B.y + srnd(fx.seed, i, 2) * 5.f * k - u * 5.f * k);
            cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(190, 225, 250), 0.4f * bump(u), false);
        }
        groundMark(cv, Mat::Water_, feetB, 11.f * bk, 0.55f * clamp01((D - t) / 250.f), fx.seed);
    }
}

// Aqua Jet: quem usa se cobre de um redemoinho de água e dispara como um jato até o alvo, deixando um rastro de água
// translúcida com espuma; no choque sobe uma coroa de respingos e fica uma poça
void fxMv_aqua_jet(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color deep = rgb(30, 100, 200), water = rgb(80, 165, 240), foam = rgb(215, 240, 255);
    const float swirlT = 170.f, dashT = 160.f, hitT = swirlT + dashT;
    const float hA = std::max(10.f * k, sc.halfA);
    const PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.4f);

    auto sheath = [&](const PointF& c, float a) {
        for (int j = 0; j < 2; ++j) {
            std::vector<PointF> pts;
            for (int i = 0; i <= 10; ++i) {
                float an = t * 0.02f + j * PI - 2.4f * i / 10.f;
                pts.emplace_back(c.x + std::cos(an) * hA * 0.85f, c.y + std::sin(an) * hA * 0.55f + (i - 5) * 0.8f * k);
            }
            cv.taper(pts, 6.f * k, 1.f * k, water, 0.75f * a, false);
            cv.taper(pts, 2.5f * k, 0.5f * k, foam, 0.8f * a, true);
        }
        cv.disc(c, hA * 0.95f, hA * 0.8f, 0.f, water, 0.22f * a, false);
    };
    if (t < hitT + 80.f) {
        float u = clamp01((t - swirlT) / dashT);
        PointF c = t < swirlT ? A : lerp(A, hit, easeIn(u));
        float a = clamp01(t / 100.f) * clamp01(1.f - (t - hitT) / 80.f);
        if (t > swirlT) {
            std::vector<PointF> pts;
            std::vector<float> ws;
            for (int i = 0; i <= 8; ++i) {
                float f = i / 8.f;
                pts.push_back(lerp(c, A, f));
                ws.push_back(hA * 1.4f * (1.f - f * 0.75f));
            }
            softStrip(cv, pts, ws, water, 0.35f * a);
            for (int i = 0; i < 6; ++i) {
                float f = std::fmod(rnd(fx.seed, i, 1) + t * 0.004f, 1.f);
                PointF p = lerp(c, A, f);
                float side = srnd(fx.seed, i, 2) * hA * 0.5f * (1.f - f);
                cv.disc(PointF(p.x + perp.x * side, p.y + perp.y * side), 2.5f * k, 1.4f * k, std::atan2(dir.y, dir.x), foam, 0.8f * a * (1.f - f), false);
            }
        }
        sheath(c, a);
        if (t < swirlT) cv.ring(feetA, hA * (0.6f + 0.6f * t / swirlT), 2.5f * k, water, 0.6f * (1.f - t / swirlT), 0.45f);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        if (a < 70.f) cv.glow(hit, 20.f * k, foam, 0.6f * (1.f - a / 70.f));
        burst(cv, Mat::Water_, fx.color, hit, fx.seed + 4u, a, 14, 560.f, 0.13f, 1.5f, 0.75f, feetB.y);
        cv.ring(feetB, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, water, 0.7f * (1.f - v), 0.42f, 0.04f, a * 0.02f, false);
        cv.ring(feetB, (4.f + 18.f * easeOut(v)) * k, 1.5f * k, foam, 0.7f * (1.f - v), 0.42f);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(a / 600.f);
            PointF p(hit.x + srnd(fx.seed, i, 3) * 10.f * k, hit.y - u * 10.f * k);
            cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(190, 225, 250), 0.35f * bump(u), false);
        }
        groundMark(cv, Mat::Water_, feetB, 13.f * bk, 0.6f * clamp01((D - t) / 250.f), fx.seed);
    }
}

// Aqua Tail: uma cauda de água gira num arco largo por cima e desaba no alvo como uma onda, soltando gotas pelo
// caminho; o tranco levanta uma coluna de respingos, anéis de água no chão e uma poça grande
void fxMv_aqua_tail(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color deep = rgb(25, 90, 190), water = rgb(70, 160, 240), foam = rgb(215, 240, 255);
    const float R = std::max(L, 26.f * k);
    const float base = std::atan2(d.y, d.x);
    const float a0 = base - 2.3f, a1 = base + 0.2f;
    const float windT = 260.f, swingT = 200.f, hitT = windT + swingT * 0.9f;

    if (t < windT) {
        float u = t / windT;
        PointF p(A.x + std::cos(a0) * R * 0.45f, A.y + std::sin(a0) * R * 0.4f);
        for (int i = 0; i < 5; ++i) {
            float an = i / 5.f * 2.f * PI + t * 0.012f;
            piece(cv, Mat::Water_, PointF(p.x + std::cos(an) * 8.f * k * u, p.y + std::sin(an) * 6.f * k * u), 2.2f * k, an + PI * 0.5f, u, 1.f, fx.color, fx.seed, i, 1.4f);
        }
        cv.glow(p, 9.f * k * u, water, 0.45f * u);
    }
    if (t >= windT && t < windT + swingT + 240.f) {
        float u = clamp01((t - windT) / swingT);
        float head = a0 + (a1 - a0) * easeIn(u);
        float span = std::min(head - a0, 1.6f);
        float fade = clamp01(1.f - (t - windT - swingT) / 240.f);
        if (span > 0.05f) {
            std::vector<PointF> pts, foamPts;
            std::vector<float> ws;
            for (int i = 0; i <= 10; ++i) {
                float an = head - span * i / 10.f;
                float wob = std::sin(i * 1.3f + t * 0.03f) * 1.5f * k;
                pts.emplace_back(A.x + std::cos(an) * (R + wob), A.y + std::sin(an) * (R + wob) * 0.8f);
                foamPts.emplace_back(A.x + std::cos(an) * (R + 5.f * k), A.y + std::sin(an) * (R + 5.f * k) * 0.8f);
                ws.push_back((18.f - 12.f * i / 10.f) * k);
            }
            softStrip(cv, pts, ws, deep, 0.45f * fade);
            cv.taper(pts, 13.f * k, 3.f * k, water, 0.85f * fade, false);
            cv.taper(foamPts, 4.f * k, 0.8f * k, foam, 0.9f * fade, true);
            // gotas soltando do arco
            for (int i = 0; i < 6; ++i) {
                float an = head - span * rnd(fx.seed, i, 1);
                float fl = std::fmod(t * 0.004f + rnd(fx.seed, i, 2), 1.f);
                PointF p(A.x + std::cos(an) * (R + 10.f * k * fl), A.y + std::sin(an) * R * 0.8f + fl * 10.f * k);
                piece(cv, Mat::Water_, p, 2.f * k, PI * 0.5f, fade * (1.f - fl), 1.f, fx.color, fx.seed, i + 10, 1.5f);
            }
        }
    }
    float a = t - hitT;
    if (a >= 0.f) {
        if (a < 80.f) cv.glow(B, 26.f * k, foam, 0.6f * (1.f - a / 80.f));
        burst(cv, Mat::Water_, fx.color, PointF(B.x, B.y - sc.halfB * 0.3f), fx.seed + 5u, a, 18, 650.f, 0.15f, 1.7f, 0.85f, feetB.y);
        for (int w = 0; w < 2; ++w) {
            float vw = clamp01((a - w * 100.f) / 550.f);
            if (vw <= 0.f) continue;
            cv.ring(feetB, (8.f + 30.f * easeOut(vw)) * k, 3.5f * k * (1.f - vw) + 0.6f * k, water, 0.7f * (1.f - vw), 0.42f, 0.05f, a * 0.015f, false);
            cv.ring(feetB, (8.f + 30.f * easeOut(vw)) * k, 1.4f * k, foam, 0.7f * (1.f - vw), 0.42f, 0.05f, a * 0.015f);
        }
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((a - (i % 2) * 40.f) / 700.f);
            if (u <= 0.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 3) * 14.f * k, B.y - u * 16.f * k + srnd(fx.seed, i, 4) * 6.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(185, 222, 250), 0.4f * bump(u), false);
        }
        groundMark(cv, Mat::Water_, feetB, 17.f * bk, 0.65f * clamp01((D - t) / 280.f), fx.seed);
    }
}

// Brine: uma bola de água do mar esverdeada, com cristais de sal girando dentro, é lançada em arco até o alvo; estoura
// encharcando-o, os cristais de sal brilham espalhados e a água salgada escorre deixando resíduo branco no chão
void fxMv_brine(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color sea = rgb(30, 130, 160), seaLight = rgb(90, 190, 210), foam = rgb(220, 245, 245), salt = rgb(235, 240, 245), saltEdge = rgb(110, 140, 160);
    const float formT = 200.f, travel = std::max(300.f, L / k * 4.f), hitT = formT + travel;
    const float r = 8.f * k;
    const PointF S(A.x, A.y - sc.halfA * 0.4f);

    auto at = [&](float ms) {
        float u = clamp01((ms - formT) / travel);
        PointF p = lerp(S, B, u);
        p.y -= std::sin(u * PI) * std::min(L * 0.3f, 26.f * k);
        return p;
    };
    auto crystal = [&](const PointF& p, float s, float rot, float a) {
        cv.disc(p, s * 1.2f, s * 1.2f, rot + PI * 0.25f, saltEdge, 0.8f * a);
        cv.disc(p, s, s, rot + PI * 0.25f, salt, a);
    };
    if (t < hitT) {
        PointF c = t < formT ? S : at(t);
        float g = clamp01(t / formT);
        if (t > formT) {
            cv.taper(trailPath(at, t, 14.f, 8), r * 1.4f, 1.5f * k, seaLight, 0.4f, false);
            for (int i = 0; i < 3; ++i) {
                float ph = std::fmod(t * 0.006f + i / 3.f, 1.f);
                PointF p = at(t - ph * 120.f);
                piece(cv, Mat::Water_, PointF(p.x, p.y + ph * 8.f * k), 1.8f * k, PI * 0.5f, 1.f - ph, 1.f, fx.color, fx.seed, i, 1.5f);
            }
        }
        cv.disc(c, r * g, r * g, 0.f, darker(sea, 0.3f), 0.75f * g, false);
        cv.disc(c, r * 0.85f * g, r * 0.85f * g, 0.f, sea, 0.7f * g, false);
        for (int i = 0; i < 4; ++i) {
            float an = t * 0.008f + i * PI * 0.5f;
            crystal(PointF(c.x + std::cos(an) * r * 0.45f * g, c.y + std::sin(an) * r * 0.35f * g), 1.3f * k * g, an, g);
        }
        cv.ring(c, r * 0.95f * g, 2.5f * k, seaLight, 0.6f * g, 1.f);
        cv.disc(PointF(c.x - r * 0.35f, c.y - r * 0.4f), r * 0.28f * g, r * 0.14f * g, -0.5f, foam, 0.8f * g, true);
        cv.light(c, rgb(90, 190, 210), 1);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        float out = clamp01((D - t) / 280.f);
        if (a < 70.f) cv.glow(B, 22.f * k, foam, 0.55f * (1.f - a / 70.f));
        burst(cv, Mat::Water_, fx.color, B, fx.seed + 3u, a, 14, 560.f, 0.14f, 1.5f, 0.55f, feetB.y);
        cv.ring(B, (6.f + 20.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, seaLight, 0.7f * (1.f - v), 0.65f, 0.05f, a * 0.02f, false);
        // cristais de sal voando e cintilando
        for (int i = 0; i < 8; ++i) {
            float u = clamp01(a / 700.f);
            float an = rnd(fx.seed, i, 5) * 2.f * PI;
            float dist = (5.f + 22.f * easeOut(u)) * k * (0.5f + 0.5f * rnd(fx.seed, i, 6));
            PointF p(B.x + std::cos(an) * dist, B.y + std::sin(an) * dist * 0.7f + u * u * 14.f * k);
            crystal(p, 1.6f * k, an + u * 4.f, 1.f - u);
            cv.glow(p, 2.f * k, WHITE, (1.f - u) * (0.5f + 0.5f * std::sin(t * 0.05f + i)));
        }
        // água salgada escorrendo pelo alvo
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(a * 0.0018f + rnd(fx.seed, i, 7), 1.f);
            PointF p(B.x + srnd(fx.seed, i, 8) * sc.halfB * 0.7f, B.y - sc.halfB * 0.5f + ph * sc.halfB * 1.4f);
            cv.disc(p, 1.6f * k, 2.4f * k, 0.f, seaLight, 0.8f * (1.f - ph) * out * clamp01(a / 150.f), false);
        }
        groundMark(cv, Mat::Water_, feetB, 13.f * bk, 0.6f * out, fx.seed);
        cv.shade(feetB, 9.f * k, 3.5f * k, salt, 0.35f * clamp01((a - 200.f) / 300.f) * out);
    }
}

// Bubble Beam: uma rajada de bolhas de tamanhos variados sai em fila, ondulando pelo caminho, com contorno azul e
// reflexo branco; elas estouram ao longo do trajeto e no fim em respingos e anéis
void fxMv_bubble_beam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF P0 = sc.from, P1 = sc.end;
    const PointF d(P1.x - P0.x, P1.y - P0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color rim = rgb(40, 115, 210), water = rgb(120, 195, 250), shine = rgb(240, 250, 255);
    const float spawnEnd = D - 600.f;
    const float travel = 520.f;
    const int count = 30;

    if (t < spawnEnd) cv.glow(P0, 10.f * k, water, 0.45f);
    for (int i = 0; i < count; ++i) {
        float st = (float)i / count * spawnEnd;
        float a = t - st;
        if (a < 0.f) continue;
        float popAt = travel * (0.55f + 0.45f * rnd(fx.seed, i, 1));
        float r = (3.f + 4.f * rnd(fx.seed, i, 2)) * k;
        float lane = srnd(fx.seed, i, 3) * 9.f * k;
        auto posAt = [&](float ms) {
            float u = clamp01(ms / travel);
            float wob = std::sin(ms * 0.02f + i * 1.7f) * 4.f * k * u;
            float dist = L * (u * 0.85f + 0.15f * easeOut(u));
            return PointF(P0.x + dir.x * dist + perp.x * (lane * u + wob), P0.y + dir.y * dist + perp.y * (lane * u + wob));
        };
        if (a < popAt) {
            float u = a / travel;
            PointF p = posAt(a);
            float rr = r * (0.5f + 0.5f * clamp01(u * 4.f));
            float squish = 1.f + 0.08f * std::sin(a * 0.05f + i);
            cv.disc(p, rr * squish, rr / squish, 0.f, water, 0.22f, false);
            cv.ring(p, rr, 2.5f * k, rim, 0.75f, 1.f, 0.f, 0.f, false);
            cv.ring(p, rr * 0.92f, 1.2f * k, shine, 0.5f, 1.f);
            cv.disc(PointF(p.x - rr * 0.38f, p.y - rr * 0.4f), rr * 0.28f, rr * 0.16f, -0.6f, shine, 0.9f, true);
        } else {
            float h = a - popAt;
            if (h > 220.f) continue;
            float v = h / 220.f;
            PointF p = posAt(popAt);
            cv.ring(p, r * (1.f + 0.8f * v), 2.5f * k * (1.f - v) + 0.4f * k, water, 0.8f * (1.f - v), 1.f);
            for (int j = 0; j < 4; ++j) {
                float an = j * PI * 0.5f + rnd(fx.seed, i, 4);
                PointF q(p.x + std::cos(an) * r * (1.f + 1.4f * v), p.y + std::sin(an) * r * (1.f + 1.4f * v) + v * v * 4.f * k);
                cv.disc(q, 1.3f * k, 1.3f * k, 0.f, rim, 0.9f * (1.f - v), false);
            }
        }
    }
    // impacto no fim do alcance (respingos e luz azulada no chão)
    float h = t - travel * 0.6f;
    if (h >= 0.f && t < D) {
        float on = clamp01((spawnEnd + travel - t) / 300.f);
        cv.groundLight(PointF(P1.x, P1.y + 10.f * k), 18.f * k, water, 0.35f * on);
        cv.glow(P1, 12.f * k, water, 0.3f * on);
        burst(cv, Mat::Water_, fx.color, P1, fx.seed + (uint32_t)(h / 300.f), std::fmod(h, 300.f), 6, 300.f, 0.1f, 1.1f, 0.6f);
        cv.light(P1, rgb(120, 190, 255), (int)(2 * on));
    }
}

// Chilling Water: um jato de água gelada sai em leque de gotas com névoa fria, encharca o alvo e congela de leve:
// cristais de gelo se formam no corpo, névoa azulada escorre e o alvo treme de frio
void fxMv_chilling_water(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float bk = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color water = rgb(90, 175, 240), icy = rgb(170, 225, 255), mist = rgb(200, 235, 250), deep = rgb(40, 110, 200);
    const float sprayEnd = 520.f, travel = std::max(220.f, L / k * 3.f);
    const PointF S(A.x + dir.x * sc.halfA * 0.6f, A.y + dir.y * sc.halfA * 0.6f);

    // jato de gotas
    for (int i = 0; i < 22; ++i) {
        float st = i / 22.f * sprayEnd;
        float a = t - st;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        float lane = srnd(fx.seed, i, 1) * sc.halfB * 0.7f;
        PointF tgt(B.x + perp.x * lane, B.y + perp.y * lane);
        PointF p = lerp(S, tgt, u);
        p.y -= std::sin(u * PI) * 6.f * k;
        piece(cv, Mat::Water_, p, (1.8f + 1.2f * rnd(fx.seed, i, 2)) * k, std::atan2(dir.y, dir.x), 0.95f, 1.f, fx.color, fx.seed, i, 2.f);
        if (i % 3 == 0) cv.cloud(p, (3.f + 4.f * u) * k, i + u, i, mist, 0.3f * (1.f - u), false);
    }
    if (t < sprayEnd) {
        cv.glow(S, 8.f * k, icy, 0.5f);
        cv.light(S, rgb(170, 220, 255), 1);
    }
    float a = t - travel;
    if (a >= 0.f) {
        float out = clamp01((D - t) / 300.f);
        float wet = clamp01(a / 200.f) * out;
        // corpo encharcado e frio
        sc.body->glow(B, sc.halfB * 1.1f, icy, 0.35f * wet);
        if (a < sprayEnd) burst(cv, Mat::Water_, fx.color, B, fx.seed + (uint32_t)(a / 130.f), std::fmod(a, 130.f) * 3.f, 5, 380.f, 0.1f, 1.2f, 0.4f, feetB.y);
        // cristais de gelo surgindo no corpo
        for (int i = 0; i < 5; ++i) {
            float g = clamp01((a - 150.f - i * 60.f) / 200.f) * out;
            if (g <= 0.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 3) * sc.halfB * 0.7f, B.y + srnd(fx.seed, i, 4) * sc.halfB * 0.7f);
            snowflake(cv, p, 4.f * k * easeOut(g), rnd(fx.seed, i, 5) * PI, g);
        }
        // tremor: linhas curtas dos lados
        float shiver = std::sin(t * 0.09f);
        for (int s = -1; s <= 1; s += 2) {
            float x = B.x + s * (sc.halfB * 0.9f + 3.f * k + shiver * 1.5f * k);
            for (int j = 0; j < 2; ++j) {
                float y = B.y - 4.f * k + j * 8.f * k;
                cv.line(PointF(x, y - 3.f * k), PointF(x + s * 2.f * k, y + 3.f * k), 2.5f * k, deep, 0.7f * wet * clamp01((a - 250.f) / 150.f), false);
            }
        }
        // névoa fria escorrendo para o chão
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(a * 0.0012f + i * 0.25f, 1.f);
            PointF p(B.x + srnd(fx.seed, i, 6) * 12.f * k, B.y + ph * sc.halfB * 1.1f);
            cv.cloud(p, (5.f + 6.f * ph) * k, i + ph, i, mist, 0.35f * bump(ph) * wet, false);
        }
        groundMark(cv, Mat::Water_, feetB, 12.f * bk, 0.55f * out, fx.seed);
        groundMark(cv, Mat::Ice, feetB, 8.f * bk, 0.45f * clamp01((a - 250.f) / 300.f) * out, fx.seed + 1u);
        cv.light(B, rgb(170, 220, 255), (int)(2 * wet));
    }
}
