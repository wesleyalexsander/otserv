// Play Rough: briga de desenho animado no alvo: nuvem de poeira rosada girando, punhos e pés saltando dela e estrelinhas rosas
void fxMv_play_rough(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(sc.halfB, 12.f * k);
    const float dur = (float)fx.duration;
    const Color pink = mix(fx.color, rgb(255, 110, 185), 0.5f);
    const float life = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    auto star = [&](const PointF& p, float r, float rot, float a) {
        for (int j = 0; j < 2; ++j) {
            float an = rot + j * PI * 0.5f;
            PointF o(std::cos(an) * r, std::sin(an) * r);
            cv.line(PointF(p.x - o.x, p.y - o.y), PointF(p.x + o.x, p.y + o.y), 2.6f * k, pink, a);
        }
        cv.glow(p, r * 0.6f, rgb(255, 220, 240), a);
    };
    groundMark(cv, Mat::Ground, PointF(feetB.x, feetB.y - 1.f * k), R * 0.9f, 0.5f * life, fx.seed);
    // nuvem de briga girando em volta do alvo
    for (int i = 0; i < 10; ++i) {
        float ang = i / 10.f * 2.f * PI + t * 0.006f;
        float rr = R * (0.45f + 0.3f * rnd(fx.seed, i, 1));
        PointF p(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.7f + 2.f * k);
        Color c = (i % 2) ? rgb(236, 200, 214) : rgb(200, 168, 184);
        cv.cloud(p, (8.f + 4.f * rnd(fx.seed, i, 2)) * k, ang + t * 0.004f, i, c, 0.75f * life, false);
    }
    cv.cloud(B, R * 0.75f, t * 0.005f, 1, rgb(222, 186, 202), 0.55f * life, false);
    // punhos e pés saltando para fora da nuvem, cada um com um estalo rosa
    for (int i = 0; i < 8; ++i) {
        float a = t - (60.f + i * 100.f);
        if (a < 0.f || a > 220.f) continue;
        float u = a / 220.f;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        PointF dp(std::cos(ang), std::sin(ang) * 0.8f);
        float reach = R * (0.45f + 0.7f * bump(u));
        PointF tip(B.x + dp.x * reach, B.y + dp.y * reach);
        PointF base(B.x + dp.x * R * 0.25f, B.y + dp.y * R * 0.25f);
        cv.line(base, tip, 4.5f * k, rgb(150, 100, 120), 0.8f * bump(u), false);
        cv.disc(tip, 5.f * k, 4.5f * k, ang, rgb(120, 70, 95), bump(u), false);
        cv.disc(tip, 3.8f * k, 3.4f * k, ang, rgb(250, 222, 232), bump(u), false);
        if (u > 0.35f && u < 0.7f) {
            cv.glow(tip, 9.f * k, pink, 0.7f);
            cv.ring(tip, (4.f + 10.f * (u - 0.35f)) * k, 2.5f * k, pink, 0.8f * (0.7f - u) / 0.35f);
        }
    }
    // estrelinhas rosas pulando
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 520.f + i / 6.f, 1.f);
        float ang = rnd(fx.seed, i, 5) * 2.f * PI;
        PointF p(B.x + std::cos(ang) * R * (0.6f + 0.6f * u), B.y - R * 0.3f + std::sin(ang) * R * 0.5f - u * 10.f * k);
        star(p, 4.5f * k, t * 0.01f + i, bump(u) * life);
    }
    cv.light(B, pink, (int)(3 * life));
}

// Spirit Break: punho envolto em luz rosa-violeta avança, estilhaça o espírito do alvo em cacos de cristal e a aura dele murcha
void fxMv_spirit_break(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float dur = (float)fx.duration;
    const Color pk = mix(fx.color, rgb(240, 120, 220), 0.4f);
    const Color vi = rgb(170, 110, 240);
    const float dash = 220.f;
    PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    // investida do punho
    if (t < dash + 80.f) {
        auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / dash))); };
        float fade = clamp01(1.f - (t - dash) / 80.f);
        PointF p = at(std::min(t, dash));
        comet(cv, trailPath(at, std::min(t, dash), 16.f, 8), 16.f * k, vi, pk, WHITE, 0.9f * fade);
        cv.disc(p, 6.f * k, 6.f * k, 0.f, rgb(110, 50, 120), fade, false);
        cv.disc(p, 4.6f * k, 4.6f * k, 0.f, rgb(255, 220, 245), fade, false);
        cv.glow(p, 12.f * k, pk, 0.6f * fade);
        cv.light(p, pk, 2);
    }
    float a = t - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    if (a < 70.f) {
        cv.glow(hit, 26.f * k, pk, 0.8f * (1.f - a / 70.f));
        cv.glow(hit, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    // rachaduras de luz no ponto do golpe
    float crack = clamp01(1.f - a / 380.f);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.4f;
        PointF e(hit.x + std::cos(ang) * 14.f * k, hit.y + std::sin(ang) * 11.f * k);
        cv.polyline(jagged(hit, e, fx.seed + i, 3.f * k, 4), 2.6f * k, pk, crack);
    }
    // cacos de cristal saindo girando
    for (int i = 0; i < 14; ++i) {
        float u = clamp01(a / (420.f + 160.f * rnd(fx.seed, i, 2)));
        if (u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float sp = (16.f + 22.f * rnd(fx.seed, i, 4)) * k;
        PointF p(hit.x + std::cos(ang) * sp * easeOut(u), hit.y + std::sin(ang) * sp * 0.8f * easeOut(u) + u * u * 14.f * k);
        float rot = ang + u * 8.f * srnd(fx.seed, i, 5);
        cv.disc(p, 4.f * k, 1.6f * k, rot, rgb(120, 60, 150), (1.f - u), false);
        cv.disc(p, 3.f * k, 1.f * k, rot, mix(pk, WHITE, 0.5f), (1.f - u), true);
    }
    // a aura do alvo encolhe e murcha (espírito quebrado)
    float sag = clamp01((a - 120.f) / 500.f) * clamp01((dur - t) / 250.f);
    float R = std::max(sc.halfB, 12.f * k) * (1.3f - 0.6f * easeOut(clamp01((a - 120.f) / 600.f)));
    cv.ring(B, R, 3.f * k, vi, 0.7f * sag, 0.85f, 0.06f, t * 0.01f);
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(a / 700.f + i / 4.f, 1.f);
        PointF p(B.x + srnd(fx.seed, i, 6) * R * 0.7f, B.y - sc.halfB * 0.5f + u * sc.halfB * 1.2f);
        cv.cloud(p, (4.f + 3.f * u) * k, u * 2.f + i, i, rgb(90, 60, 110), 0.45f * bump(u) * sag, false);
    }
    cv.light(hit, pk, (int)(4 * (1.f - v)));
}

// Sweet Kiss: um coração rosa brilhante flutua ondulando até o alvo, estoura em brilhos e deixa uma espiral sonolenta na cabeça dele
void fxMv_sweet_kiss(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    const float dur = (float)fx.duration;
    const Color pk = mix(fx.color, rgb(255, 110, 170), 0.5f);
    const float travel = std::max(380.f, L / k * 3.f);
    auto heart = [&](const PointF& p, float s, float rot, float a) {
        float cs = std::cos(rot), sn = std::sin(rot);
        auto at = [&](float x, float y) { return PointF(p.x + x * cs - y * sn, p.y + x * sn + y * cs); };
        Color edge = rgb(170, 40, 100);
        cv.disc(at(-0.45f * s, -0.25f * s), 0.62f * s, 0.62f * s, rot, edge, a, false);
        cv.disc(at(0.45f * s, -0.25f * s), 0.62f * s, 0.62f * s, rot, edge, a, false);
        cv.disc(at(0.f, 0.3f * s), 0.75f * s, 0.6f * s, rot, edge, a, false);
        cv.disc(at(0.f, 0.75f * s), 0.32f * s, 0.32f * s, rot, edge, a, false);
        cv.disc(at(-0.45f * s, -0.25f * s), 0.5f * s, 0.5f * s, rot, pk, a, false);
        cv.disc(at(0.45f * s, -0.25f * s), 0.5f * s, 0.5f * s, rot, pk, a, false);
        cv.disc(at(0.f, 0.28f * s), 0.62f * s, 0.48f * s, rot, pk, a, false);
        cv.disc(at(0.f, 0.68f * s), 0.22f * s, 0.22f * s, rot, pk, a, false);
        cv.glow(at(-0.4f * s, -0.35f * s), 0.25f * s, WHITE, 0.8f * a);
    };
    // beijinho soprado: brilho na boca de quem usa
    if (t < 160.f) cv.glow(sc.Atop, 10.f * k, pk, 0.7f * bump(t / 160.f));
    if (t < travel) {
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            float w = std::sin(u * PI * 3.f) * 6.f * k * (1.f - u * 0.5f);
            PointF p = lerp(A, B, u);
            return PointF(p.x + perp.x * w, p.y + perp.y * w - std::sin(u * PI) * 10.f * k);
        };
        PointF p = at(t);
        cv.taper(trailPath(at, t, 18.f, 8), 6.f * k, 1.f * k, pk, 0.5f);
        for (int i = 0; i < 4; ++i) {
            PointF q = at(std::max(0.f, t - 40.f - i * 45.f));
            cv.glow(PointF(q.x + srnd(fx.seed, i, 1) * 4.f * k, q.y + srnd(fx.seed, i, 2) * 4.f * k), 2.2f * k, rgb(255, 200, 225), 0.8f);
        }
        cv.glow(p, 14.f * k, pk, 0.45f);
        heart(p, 9.f * k, std::sin(t * 0.012f) * 0.3f, 1.f);
        cv.light(p, pk, 2);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 450.f);
    if (a < 80.f) cv.glow(B, 22.f * k, pk, 0.8f * (1.f - a / 80.f));
    cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 2.8f * k, pk, 0.8f * (1.f - v), 0.8f);
    // coraçõezinhos subindo
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((a - i * 50.f) / 700.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF p(B.x + srnd(fx.seed, i, 3) * 14.f * k + std::sin(u * 6.f + i) * 3.f * k, B.y - u * 26.f * k);
        heart(p, 4.f * k, srnd(fx.seed, i, 4) * 0.4f, bump(u));
    }
    cv.sparks(B, fx.seed + 3u, 8, a, 420.f, 0.1f, pk, 0.4f);
    // espiral sonolenta girando acima da cabeça (lentidão)
    float slow = clamp01((a - 150.f) / 200.f) * clamp01((dur - t) / 300.f);
    if (slow > 0.f) {
        PointF top(B.x, B.y - sc.halfB - 6.f * k);
        std::vector<PointF> sp;
        for (int i = 0; i <= 16; ++i) {
            float u = i / 16.f;
            float ang = u * 4.f * PI + t * 0.008f;
            float rr = (1.f + 8.f * u) * k;
            sp.emplace_back(top.x + std::cos(ang) * rr, top.y + std::sin(ang) * rr * 0.5f);
        }
        cv.polyline(sp, 2.5f * k, pk, 0.85f * slow);
    }
}

// Arm Thrust: rajada de tapas de palma aberta, um atrás do outro em pontos diferentes do alvo, cada um com estalo e onda curta
void fxMv_arm_thrust(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 150, 70), 0.45f);
    const float H = std::max(sc.halfB, 10.f * k);
    for (int i = 0; i < 6; ++i) {
        float a = t - i * 110.f;
        if (a < 0.f || a > 380.f) continue;
        float side = (i % 2 ? 1.f : -1.f) * (0.2f + 0.4f * rnd(fx.seed, i, 1));
        PointF hit(B.x - dir.x * H * 0.4f + perp.x * side * H, B.y - dir.y * H * 0.3f + perp.y * side * H * 0.6f + srnd(fx.seed, i, 2) * H * 0.3f);
        float strike = 60.f;
        float ang = std::atan2(dir.y, dir.x);
        if (a < strike + 90.f) {
            float u = easeOut(clamp01(a / strike));
            float fade = clamp01(1.f - (a - strike) / 90.f);
            PointF p(hit.x - dir.x * (1.f - u) * 18.f * k, hit.y - dir.y * (1.f - u) * 18.f * k);
            PointF back(p.x - dir.x * 20.f * k, p.y - dir.y * 20.f * k);
            cv.taper({ p, back }, 9.f * k, 2.f * k, fc, 0.5f * fade, false);
            // palma: borda escura, miolo claro e dedos
            cv.disc(p, 5.5f * k, 7.f * k, ang, rgb(110, 60, 30), fade, false);
            cv.disc(p, 4.4f * k, 5.8f * k, ang, rgb(255, 205, 160), fade, false);
            for (int f = -1; f <= 1; ++f)
                cv.disc(PointF(p.x + dir.x * 5.f * k + perp.x * f * 2.6f * k, p.y + dir.y * 5.f * k + perp.y * f * 2.6f * k), 2.f * k, 1.2f * k, ang, rgb(240, 180, 135), fade, false);
        }
        float h = a - strike;
        if (h >= 0.f) {
            float v = clamp01(h / 320.f);
            if (h < 50.f) {
                cv.glow(hit, 14.f * k, fc, 0.8f * (1.f - h / 50.f));
                cv.glow(hit, 5.f * k, WHITE, 1.f - h / 50.f);
            }
            cv.ring(hit, (4.f + 14.f * easeOut(v)) * k, 2.6f * k, fc, 0.85f * (1.f - v), 0.7f);
            for (int j = 0; j < 4; ++j) {
                float an = std::atan2(-dir.y, -dir.x) + (j - 1.5f) * 0.5f;
                PointF s0(hit.x + std::cos(an) * (5.f + 4.f * v) * k, hit.y + std::sin(an) * (5.f + 4.f * v) * k);
                PointF s1(hit.x + std::cos(an) * (10.f + 6.f * v) * k, hit.y + std::sin(an) * (10.f + 6.f * v) * k);
                cv.line(s0, s1, 2.5f * k, rgb(255, 230, 170), 1.f - v);
            }
        }
    }
    float dust = clamp01(t / 200.f) * clamp01((dur - t) / 300.f);
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(t / 600.f + i / 4.f, 1.f);
        PointF p(feetB.x + srnd(fx.seed, i, 4) * 14.f * k, feetB.y - 3.f * k - u * 8.f * k);
        cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(190, 175, 155), 0.4f * bump(u) * dust, false);
    }
    cv.light(B, fc, (int)(2 * dust));
}

// Axe Kick: a perna sobe bem alto e o calcanhar desce como machado no topo do alvo, rachando o chão e levantando poeira
void fxMv_axe_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const float H = std::max(sc.halfB, 10.f * k);
    const PointF top(B.x, B.y - H);
    // o arco do calcanhar: começa atrás de quem chuta, sobe bem alto e desce no topo do alvo
    const float rise = 220.f, fall = 140.f;
    auto heel = [&](float ms) {
        if (ms < rise) {
            float u = easeOut(ms / rise);
            return PointF(A.x - dir.x * 6.f * k + dir.x * u * L * 0.4f, A.y - u * (H + 34.f * k));
        }
        float u = easeIn(clamp01((ms - rise) / fall));
        PointF apex(A.x + dir.x * L * 0.4f - dir.x * 6.f * k, A.y - (H + 34.f * k));
        PointF p = lerp(apex, top, u);
        p.y -= std::sin(u * PI) * 8.f * k;
        return p;
    };
    if (t < rise) {
        cv.glow(heel(t), 8.f * k, fc, 0.5f * t / rise);
        cv.taper(trailPath(heel, t, 18.f, 8), 6.f * k, 1.f * k, fc, 0.4f, false);
    } else if (t < rise + fall + 60.f) {
        float m = std::min(t, rise + fall);
        float fade = clamp01(1.f - (t - rise - fall) / 60.f);
        PointF p = heel(m);
        comet(cv, trailPath(heel, m, 14.f, 10), 14.f * k, fc, rgb(255, 200, 120), WHITE, 0.95f * fade);
        cv.disc(p, 6.f * k, 4.5f * k, 0.f, rgb(90, 50, 25), fade, false);
        cv.disc(p, 4.6f * k, 3.4f * k, 0.f, rgb(255, 215, 170), fade, false);
        cv.light(p, fc, 2);
    }
    float a = t - rise - fall;
    if (a < 0.f) return;
    float v = clamp01(a / 520.f);
    float stay = clamp01((dur - t) / 320.f);
    if (a < 70.f) {
        cv.glow(top, 26.f * k, fc, 0.8f * (1.f - a / 70.f));
        cv.glow(top, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    // linhas de esmagamento caindo pelo corpo
    for (int i = 0; i < 5; ++i) {
        float x = (i - 2.f) * 5.f * k;
        float u = clamp01(a / 220.f);
        PointF p0(top.x + x, top.y - 10.f * k + u * 6.f * k), p1(top.x + x, top.y + (8.f + 16.f * u) * k);
        cv.taper({ p1, p0 }, 3.f * k, 0.6f * k, rgb(255, 235, 200), 0.8f * (1.f - u), false);
    }
    cv.ring(top, (6.f + 18.f * easeOut(v)) * k, 3.f * k, fc, 0.8f * (1.f - v), 0.45f);
    // rachaduras no chão saindo dos pés
    for (int i = 0; i < 7; ++i) {
        float ang = i / 7.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
        float len = (14.f + 12.f * rnd(fx.seed, i, 2)) * k * easeOut(clamp01(a / 120.f));
        PointF e(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
        cv.polyline(jagged(feetB, e, fx.seed + i * 3u, 2.f * k, 4), 2.8f * k, rgb(55, 40, 30), 0.75f * stay, false);
    }
    groundMark(cv, Mat::Ground, feetB, 16.f * k, 0.6f * stay, fx.seed);
    cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k, rgb(210, 190, 160), 0.7f * (1.f - v), 0.45f, 0.f, 0.f, false);
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - (i % 3) * 25.f) / 650.f);
        if (u <= 0.f) continue;
        float ang = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (5.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 9.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(196, 182, 160), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7u, a, 7, 560.f, 0.09f, 2.f, 0.7f, feetB.y);
    cv.light(top, fc, (int)(4 * (1.f - v)));
}

// Body Press: o corpo de quem usa salta num arco e cai de peso sobre o alvo; sombra crescendo, onda de choque e poeira no chão
void fxMv_body_press(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(230, 130, 60), 0.4f);
    const float RA = std::max(sc.halfA, 12.f * k);
    const float jump = 380.f;
    auto body = [&](float ms) {
        float u = clamp01(ms / jump);
        PointF p = lerp(A, B, easeIn(u));
        p.y -= std::sin(u * PI) * (24.f * k + RA);
        return p;
    };
    // sombra crescendo no chão do alvo
    float sh = clamp01(t / jump);
    if (t < jump + 120.f) cv.shade(feetB, (6.f + 14.f * sh) * k, (3.f + 6.f * sh) * k, rgb(20, 15, 10), 0.5f * sh);
    if (t < jump + 60.f) {
        float m = std::min(t, jump);
        float fade = clamp01(1.f - (t - jump) / 60.f);
        PointF p = body(m);
        cv.taper(trailPath(body, m, 20.f, 8), RA * 1.4f, 4.f * k, fc, 0.3f * fade, false);
        // silhueta de quem cai: casca escura com borda brilhante (defesa endurecida)
        cv.disc(p, RA * 0.95f, RA * 0.8f, 0.f, rgb(70, 45, 30), 0.55f * fade, false);
        cv.ring(p, RA * 0.9f, 3.f * k, fc, 0.9f * fade, 0.85f);
        cv.glow(p, RA * 0.5f, rgb(255, 200, 140), 0.4f * fade);
    }
    float a = t - jump;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 80.f) {
        cv.glow(B, 30.f * k, fc, 0.7f * (1.f - a / 80.f));
        cv.glow(B, 12.f * k, WHITE, 0.9f * (1.f - a / 80.f));
    }
    // corpo do alvo esmagado: placas de pressão achatadas em cima
    float pr = clamp01(1.f - a / 260.f);
    cv.disc(PointF(B.x, B.y - sc.halfB * 0.3f), RA * 1.1f, RA * 0.35f, 0.f, fc, 0.5f * pr, true);
    groundMark(cv, Mat::Ground, feetB, 20.f * k, 0.65f * stay, fx.seed);
    for (int r = 0; r < 3; ++r) {
        float u = clamp01((a - r * 70.f) / 480.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetB, (10.f + 40.f * easeOut(u)) * k, 3.5f * k * (1.f - u) + 1.f * k, r == 0 ? fc : rgb(210, 190, 160), 0.8f * (1.f - u), 0.45f, 0.f, 0.f, r == 0);
    }
    for (int i = 0; i < 12; ++i) {
        float u = clamp01((a - (i % 3) * 20.f) / 700.f);
        if (u <= 0.f) continue;
        float ang = i / 12.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (8.f + 24.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 10.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(196, 182, 160), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, a, 8, 560.f, 0.09f, 2.f, 0.6f, feetB.y);
    cv.light(B, fc, (int)(4 * (1.f - v)));
}

// Brick Break: uma parede de luz aparece na frente do alvo, o golpe de mão desce de cima e a parede racha e se despedaça em cacos
void fxMv_brick_break(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const Color wall = rgb(140, 200, 255);
    const float H = std::max(sc.halfB, 12.f * k);
    const PointF wc(B.x - dir.x * H * 0.7f, B.y - dir.y * H * 0.5f);
    const float hw = 16.f * k, hh = H * 1.1f;
    const float chop = 300.f;
    // a parede (painel translúcido com borda) antes de quebrar
    if (t < chop + 40.f) {
        float on = clamp01(t / 140.f);
        PointF c0(wc.x - perp.x * hw, wc.y - hh), c1(wc.x + perp.x * hw, wc.y - hh);
        PointF c2(wc.x + perp.x * hw, wc.y + hh * 0.8f), c3(wc.x - perp.x * hw, wc.y + hh * 0.8f);
        cv.shade(wc, hw * 1.1f, hh, wall, 0.35f * on);
        cv.polyline({ c0, c1, c2, c3, c0 }, 3.f * k, wall, 0.9f * on);
        for (int j = 1; j < 3; ++j) {
            float y = wc.y - hh + j * hh * 0.6f;
            cv.line(PointF(wc.x - perp.x * hw, y), PointF(wc.x + perp.x * hw, y), 2.5f * k, rgb(90, 150, 220), 0.6f * on);
        }
    }
    // a mão desce de cima em corte vertical
    if (t > 120.f && t < chop + 60.f) {
        auto at = [&](float ms) {
            float u = easeIn(clamp01((ms - 120.f) / (chop - 120.f)));
            return PointF(wc.x + perp.x * 4.f * k, wc.y - hh - 26.f * k + u * (hh + 26.f * k + 4.f * k));
        };
        float m = std::min(t, chop);
        float fade = clamp01(1.f - (t - chop) / 60.f);
        comet(cv, trailPath(at, m, 12.f, 8), 12.f * k, fc, rgb(255, 205, 140), WHITE, fade);
        PointF p = at(m);
        cv.disc(p, 3.f * k, 7.f * k, 0.f, rgb(110, 60, 30), fade, false);
        cv.disc(p, 2.f * k, 5.8f * k, 0.f, rgb(255, 210, 170), fade, false);
    }
    float a = t - chop;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    if (a < 70.f) {
        cv.glow(wc, 28.f * k, wall, 0.8f * (1.f - a / 70.f));
        cv.glow(wc, 10.f * k, WHITE, 1.f - a / 70.f);
    }
    // rachaduras saindo do centro
    float cr = clamp01(1.f - a / 200.f);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + 0.3f;
        PointF e(wc.x + std::cos(ang) * hw, wc.y + std::sin(ang) * hh * 0.8f);
        cv.polyline(jagged(wc, e, fx.seed + i, 2.f * k, 4), 2.6f * k, WHITE, cr);
    }
    // cacos do painel voando e caindo
    for (int i = 0; i < 14; ++i) {
        float life = 520.f + 180.f * rnd(fx.seed, i, 1);
        float u = a / life;
        if (u >= 1.f) continue;
        PointF o(wc.x + perp.x * srnd(fx.seed, i, 2) * hw, wc.y + srnd(fx.seed, i, 3) * hh * 0.8f);
        float vx = (dir.x * 0.08f + srnd(fx.seed, i, 4) * 0.06f) * k, vy = (dir.y * 0.06f - 0.05f - 0.04f * rnd(fx.seed, i, 5)) * k;
        PointF p(o.x + vx * a, o.y + vy * a + 0.0006f * k * a * a);
        float rot = srnd(fx.seed, i, 6) * a * 0.02f;
        float s = (2.5f + 2.5f * rnd(fx.seed, i, 7)) * k;
        cv.disc(p, s, s * 0.6f, rot, rgb(60, 110, 170), 1.f - u, false);
        cv.disc(p, s * 0.75f, s * 0.42f, rot, wall, 1.f - u, true);
    }
    // o golpe passa e acerta o alvo
    float h = a - 40.f;
    if (h >= 0.f) {
        cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 3.f * k, fc, 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Fighting, fx.color, B, fx.seed + 9u, h, 6, 420.f, 0.08f, 2.f, 0.4f);
    }
    (void)dur;
    cv.light(wc, wall, (int)(4 * (1.f - v)));
}

// Bulk Up: quem usa infla os músculos: pulsos de força vermelho-alaranjados, brilho nos braços, vapor de calor subindo
void fxMv_bulk_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.5f;
    const PointF A = sc.A;
    const float H = std::max(sc.halfA, 12.f * k);
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 110, 50), 0.5f);
    const float life = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    cv.groundLight(feetA, 22.f * k, fc, 0.45f * life);
    // aura de força pulsando junto com as flexões
    float flex = 0.5f + 0.5f * std::sin(t * 0.016f);
    sv.glow(A, H * (1.2f + 0.2f * flex), fc, 0.35f * life);
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((t - i * 280.f) / 420.f);
        if (u <= 0.f || u >= 1.f) continue;
        sv.ring(A, H * (0.7f + 0.8f * easeOut(u)), 3.5f * k * (1.f - u) + 1.f * k, fc, 0.85f * (1.f - u), 0.9f, 0.05f, t * 0.02f);
        if (u < 0.15f) sv.glow(A, H * 0.9f, rgb(255, 200, 150), 0.6f * (1.f - u / 0.15f));
    }
    // braços inchando: dois volumes brilhantes nos lados
    for (int s = -1; s <= 1; s += 2) {
        PointF arm(A.x + s * H * 0.75f, A.y - H * 0.15f);
        float r = (5.f + 3.f * flex) * k;
        sv.disc(arm, r, r * 0.8f, 0.f, rgb(150, 50, 25), 0.55f * life, false);
        sv.glow(arm, r * 1.4f, fc, 0.7f * life);
        sv.glow(arm, r * 0.5f, rgb(255, 230, 190), 0.8f * life);
        // veias de energia subindo pelo braço
        for (int j = 0; j < 2; ++j) {
            PointF a0(arm.x + s * 2.f * k, arm.y + (6.f + j * 3.f) * k), a1(arm.x - s * 1.f * k, arm.y - (5.f - j * 2.f) * k);
            sv.polyline(jagged(a0, a1, fx.seed + (uint32_t)(t / 90.f) + j + (s > 0 ? 10u : 0u), 1.5f * k, 3), 2.5f * k, rgb(255, 170, 90), 0.6f * life * flex);
        }
    }
    // vapor de calor subindo do corpo
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 900.f + i / 6.f, 1.f);
        PointF p(A.x + srnd(fx.seed, i, 1) * H * 0.7f + std::sin(u * 5.f + i) * 3.f * k, A.y - u * H * 1.8f);
        sv.cloud(p, (4.f + 6.f * u) * k, u * 2.f + i, i, rgb(235, 220, 210), 0.35f * bump(u) * life, false);
    }
    cv.light(A, fc, (int)(3 * life));
}

// Circle Throw: agarra o alvo e o gira num círculo completo em volta de quem usa, com rastro de vento, e o arremessa no chão
void fxMv_circle_throw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 150, 70), 0.45f);
    const float R = std::max(L, 18.f * k);
    const float ang0 = std::atan2(d.y, d.x);
    const float grab = 120.f, swing = 480.f;
    const float H = std::max(sc.halfB, 10.f * k);
    // agarrão
    if (t < grab + 60.f) {
        float u = clamp01(t / grab);
        cv.glow(B, 14.f * k, fc, 0.6f * u);
        cv.ring(B, H * (1.2f - 0.4f * u), 3.f * k, fc, 0.8f * u, 0.8f);
    }
    auto at = [&](float ms) {
        float u = clamp01((ms - grab) / swing);
        float an = ang0 + easeIn(u) * 2.f * PI * (0.8f + 0.2f * u);
        float rr = R * (1.f - 0.15f * std::sin(u * PI));
        return PointF(A.x + std::cos(an) * rr, A.y + std::sin(an) * rr * 0.6f - std::sin(u * PI) * 16.f * k);
    };
    if (t >= grab && t < grab + swing + 80.f) {
        float m = std::min(t, grab + swing);
        float fade = clamp01(1.f - (t - grab - swing) / 80.f);
        // linha de vento do giro e o alvo arrastado como vulto
        cv.taper(trailPath(at, m, 22.f, 14), H * 1.2f, 3.f * k, rgb(235, 225, 210), 0.45f * fade, false);
        cv.taper(trailPath(at, m, 22.f, 10), 4.f * k, 0.6f * k, fc, 0.9f * fade);
        PointF p = at(m);
        cv.glow(p, H * 0.9f, fc, 0.35f * fade);
        cv.ring(p, H * 0.7f, 2.6f * k, fc, 0.7f * fade, 0.85f);
        cv.line(A, p, 3.f * k, rgb(160, 90, 50), 0.5f * fade, false);
        cv.groundLight(PointF(A.x, A.y + sc.halfA), R * 0.9f, fc, 0.2f * fade);
    }
    float a = t - grab - swing;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 70.f) {
        cv.glow(feetB, 26.f * k, fc, 0.75f * (1.f - a / 70.f));
        cv.glow(B, 10.f * k, WHITE, 1.f - a / 70.f);
    }
    groundMark(cv, Mat::Ground, feetB, 16.f * k, 0.6f * stay, fx.seed);
    cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 1.f * k, fc, 0.85f * (1.f - v), 0.45f);
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - (i % 3) * 25.f) / 650.f);
        if (u <= 0.f) continue;
        float an = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(an) * (6.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(an) * (2.f + 8.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, an + u, i, rgb(196, 182, 160), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 4u, a, 6, 520.f, 0.08f, 1.8f, 0.6f, feetB.y);
    cv.light(B, fc, (int)(3 * (1.f - v)));
}

// Close Combat: tempestade de socos e chutes vindos de todos os lados no alvo, estalos seguidos, poeira e um golpe final forte
void fxMv_close_combat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const float H = std::max(sc.halfB, 11.f * k);
    const int hits = 10;
    for (int i = 0; i < hits; ++i) {
        bool last = i == hits - 1;
        float st = i * 70.f + (last ? 60.f : 0.f);
        float a = t - st;
        if (a < 0.f || a > 330.f) continue;
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        PointF dp(std::cos(ang), std::sin(ang));
        PointF hit(B.x + srnd(fx.seed, i, 2) * H * 0.5f, B.y + srnd(fx.seed, i, 3) * H * 0.6f);
        float in = 50.f;
        if (a < in + 50.f) {
            float u = easeOut(clamp01(a / in));
            float fade = clamp01(1.f - (a - in) / 50.f);
            PointF p(hit.x + dp.x * (1.f - u) * 22.f * k, hit.y + dp.y * (1.f - u) * 22.f * k);
            PointF back(p.x + dp.x * 18.f * k, p.y + dp.y * 18.f * k);
            cv.taper({ p, back }, 7.f * k, 1.f * k, rgb(255, 225, 180), 0.8f * fade, false);
            cv.disc(p, 4.f * k, 4.f * k, 0.f, rgb(100, 55, 30), fade, false);
            cv.disc(p, 3.f * k, 3.f * k, 0.f, rgb(255, 205, 160), fade, false);
        }
        float h = a - in;
        if (h >= 0.f) {
            float big = last ? 1.8f : 1.f;
            float v = clamp01(h / 280.f);
            if (h < 45.f) {
                cv.glow(hit, 14.f * k * big, fc, 0.85f * (1.f - h / 45.f));
                cv.glow(hit, 5.f * k * big, WHITE, 1.f - h / 45.f);
            }
            cv.ring(hit, (3.f + 12.f * easeOut(v)) * k * big, 2.6f * k, last ? fc : rgb(255, 210, 150), 0.85f * (1.f - v), 0.75f);
        }
    }
    // poeira da briga cada vez maior
    float dust = clamp01(t / 300.f) * clamp01((dur - t) / 300.f);
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t / 700.f + i / 8.f, 1.f);
        float an = i / 8.f * 2.f * PI + t * 0.002f;
        PointF p(feetB.x + std::cos(an) * (8.f + 12.f * u) * k, feetB.y - 2.f * k + std::sin(an) * 5.f * k - u * 10.f * k);
        cv.cloud(p, (5.f + 7.f * u) * k, an + u, i, rgb(196, 182, 160), 0.5f * bump(u) * dust, false);
    }
    float fin = t - (hits - 1) * 70.f - 110.f;
    if (fin >= 0.f) {
        cv.sparks(B, fx.seed + 11u, 10, fin, 420.f, 0.14f, fc, 0.4f);
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, fin, 6, 520.f, 0.08f, 1.8f, 0.6f, feetB.y);
    }
    groundMark(cv, Mat::Ground, feetB, 14.f * k, 0.5f * dust, fx.seed);
    cv.light(B, fc, (int)(3 * dust));
}

// Coaching: quem usa dá instruções e anima o time: setas laranja subindo em volta, ondas de incentivo abrindo no chão
void fxMv_coaching(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.5f;
    const PointF A = sc.A;
    const float H = std::max(sc.halfA, 12.f * k);
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 165, 60), 0.5f);
    const float life = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    const float kc = cv.k() * 1.5f;
    // ondas de incentivo abrindo no chão (alcançam os aliados em volta)
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((t - i * 260.f) / 700.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetA, (8.f + 50.f * easeOut(u)) * kc, 3.f * kc * (1.f - u) + 1.f * kc, fc, 0.75f * (1.f - u), 0.45f);
    }
    cv.groundLight(feetA, 20.f * kc, fc, 0.4f * life);
    // brado: arcos curtos saindo da cabeça
    for (int i = 0; i < 2; ++i) {
        float u = std::fmod(t / 500.f + i * 0.5f, 1.f);
        for (int s = -1; s <= 1; s += 2) {
            std::vector<PointF> arc;
            float rr = (5.f + 10.f * u) * k;
            for (int j = 0; j <= 5; ++j) {
                float an = (s < 0 ? PI : 0.f) + (j / 5.f - 0.5f) * 1.1f;
                arc.emplace_back(sc.Atop.x + std::cos(an) * rr, sc.Atop.y + std::sin(an) * rr);
            }
            sv.polyline(arc, 2.5f * k, fc, 0.8f * (1.f - u) * life);
        }
    }
    // setas (divisas) subindo em volta do corpo
    for (int i = 0; i < 5; ++i) {
        float u = std::fmod(t / 800.f + i / 5.f, 1.f);
        float an = i / 5.f * 2.f * PI + 0.4f;
        PointF c(A.x + std::cos(an) * H * 0.95f, A.y + H * 0.6f - u * H * 2.f + std::sin(an) * 3.f * k);
        float w = 5.f * k, hgt = 4.f * k;
        float a = bump(u) * life;
        sv.polyline({ PointF(c.x - w, c.y + hgt), c, PointF(c.x + w, c.y + hgt) }, 3.2f * k, rgb(150, 70, 20), a, false);
        sv.polyline({ PointF(c.x - w, c.y + hgt), c, PointF(c.x + w, c.y + hgt) }, 2.5f * k, fc, a);
        sv.glow(c, 2.f * k, rgb(255, 235, 190), a);
    }
    sv.glow(A, H * 1.1f, fc, 0.2f * life);
    cv.light(A, fc, (int)(2 * life));
}

// Counter: quem usa se fecha atrás de um escudo de força, segura o golpe e devolve num contra-ataque vermelho que dispara até o alvo
void fxMv_counter(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color fc = mix(fx.color, rgb(255, 90, 50), 0.5f);
    const float RA = std::max(sc.halfA, 12.f * k);
    const float brace = 380.f, fly = 120.f;
    const PointF guard(A.x + dir.x * RA * 0.8f, A.y + dir.y * RA * 0.6f);
    // escudo em arco na frente de quem usa
    if (t < brace + 80.f) {
        float on = clamp01(t / 120.f) * clamp01(1.f - (t - brace) / 80.f);
        float base = std::atan2(dir.y, dir.x);
        std::vector<PointF> arc;
        for (int j = 0; j <= 10; ++j) {
            float an = base - 1.f + 2.f * j / 10.f;
            arc.emplace_back(A.x + std::cos(an) * RA * 1.1f, A.y + std::sin(an) * RA * 0.9f);
        }
        cv.polyline(arc, 4.f * k, fc, 0.9f * on);
        cv.polyline(arc, 2.f * k, rgb(255, 230, 200), 0.8f * on);
        // golpe recebido e segurado
        float hold = t - 180.f;
        if (hold > 0.f && hold < 120.f) {
            cv.glow(guard, 16.f * k, rgb(255, 230, 200), 0.8f * (1.f - hold / 120.f));
            cv.ring(guard, (4.f + 12.f * hold / 120.f) * k, 2.6f * k, fc, 1.f - hold / 120.f, 0.7f);
        }
        // energia se juntando para o troco
        float ch = clamp01((t - 200.f) / (brace - 200.f));
        cv.glow(guard, (6.f + 8.f * ch) * k, fc, 0.6f * ch * on);
        cv.light(guard, fc, (int)(3 * on));
    }
    // contra-ataque disparando
    float f = t - brace;
    if (f >= 0.f && f < fly + 60.f) {
        auto at = [&](float ms) { return lerp(guard, B, easeIn(clamp01(ms / fly))); };
        float m = std::min(f, fly);
        float fade = clamp01(1.f - (f - fly) / 60.f);
        comet(cv, trailPath(at, m, 10.f, 9), 18.f * k, fc, rgb(255, 160, 90), WHITE, fade);
        for (int s = -1; s <= 1; s += 2) {
            PointF p = at(m);
            cv.taper({ PointF(p.x + perp.x * s * 6.f * k, p.y + perp.y * s * 6.f * k), PointF(p.x + perp.x * s * 6.f * k - dir.x * 26.f * k, p.y + perp.y * s * 6.f * k - dir.y * 26.f * k) }, 2.6f * k, 0.4f * k, WHITE, 0.8f * fade, false);
        }
    }
    float a = t - brace - fly;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(B, 30.f * k, fc, 0.85f * (1.f - a / 70.f));
        cv.glow(B, 10.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(B, (6.f + 26.f * easeOut(v)) * k, 3.5f * k * (1.f - v) + 1.f * k, fc, 0.85f * (1.f - v), 0.6f);
    cv.ring(B, (4.f + 16.f * easeOut(v)) * k, 2.5f * k, rgb(255, 220, 180), 0.7f * (1.f - v), 0.6f);
    cv.sparks(B, fx.seed + 2u, 10, a, 420.f, 0.13f, fc, 0.4f);
    burst(cv, Mat::Fighting, fx.color, B, fx.seed + 6u, a, 6, 420.f, 0.08f, 2.f, 0.4f);
    cv.light(B, fc, (int)(4 * (1.f - v)));
}

// Cross Chop: duas mãos em lâmina cortam em X sobre o alvo, uma depois da outra, deixando o X brilhando e faíscas no cruzamento
void fxMv_cross_chop(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const float H = std::max(sc.halfB, 12.f * k);
    const float S = H * 1.3f;
    const float sw = 110.f;
    for (int c = 0; c < 2; ++c) {
        float s = c == 0 ? -1.f : 1.f;
        PointF p0(B.x + s * S, B.y - S), p1(B.x - s * S, B.y + S * 0.8f);
        float a = t - 80.f - c * 120.f;
        if (a < 0.f) continue;
        auto at = [&](float ms) { return lerp(p0, p1, easeIn(clamp01(ms / sw))); };
        if (a < sw + 60.f) {
            float m = std::min(a, sw);
            float fade = clamp01(1.f - (a - sw) / 60.f);
            comet(cv, trailPath(at, m, 10.f, 10), 13.f * k, fc, rgb(255, 205, 140), WHITE, fade);
            PointF p = at(m);
            float ang = std::atan2(p1.y - p0.y, p1.x - p0.x);
            cv.disc(p, 7.f * k, 2.6f * k, ang, rgb(100, 55, 30), fade, false);
            cv.disc(p, 5.8f * k, 1.8f * k, ang, rgb(255, 210, 170), fade, false);
        }
        // o corte fica marcado
        float mark = clamp01((a - sw * 0.5f) / 60.f) * clamp01((dur - t) / 300.f);
        if (mark > 0.f) {
            cv.line(p0, p1, 5.f * k, fc, 0.6f * mark);
            cv.line(lerp(p0, p1, 0.15f), lerp(p0, p1, 0.85f), 2.5f * k, rgb(255, 240, 210), 0.9f * mark);
        }
    }
    float a = t - 80.f - 120.f - sw * 0.6f;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(B, 26.f * k, fc, 0.85f * (1.f - a / 70.f));
        cv.glow(B, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(B, (5.f + 22.f * easeOut(v)) * k, 3.f * k, fc, 0.8f * (1.f - v), 0.7f);
    cv.sparks(B, fx.seed + 3u, 12, a, 450.f, 0.14f, fc, 0.4f);
    burst(cv, Mat::Fighting, fx.color, B, fx.seed + 8u, a, 6, 420.f, 0.08f, 2.f, 0.4f);
    cv.light(B, fc, (int)(4 * (1.f - v)));
}

// Double Kick: dois chutes seguidos, um por cada lado, com o pé desenhando um arco e acertando com estalo e poeira
void fxMv_double_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const float H = std::max(sc.halfB, 11.f * k);
    const float sw = 140.f;
    for (int kk = 0; kk < 2; ++kk) {
        float s = kk == 0 ? -1.f : 1.f;
        float a = t - 40.f - kk * 260.f;
        if (a < 0.f) continue;
        PointF hit(B.x - dir.x * H * 0.4f + perp.x * s * H * 0.35f, B.y - dir.y * H * 0.3f + perp.y * s * H * 0.35f + (kk == 0 ? 2.f : -4.f) * k);
        PointF start(B.x - dir.x * H * 1.6f + perp.x * s * H * 1.4f, B.y - dir.y * H * 1.2f + perp.y * s * H * 1.4f + 10.f * k);
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / sw));
            PointF p = lerp(start, hit, u);
            p.y -= std::sin(u * PI) * 10.f * k;
            return p;
        };
        if (a < sw + 60.f) {
            float m = std::min(a, sw);
            float fade = clamp01(1.f - (a - sw) / 60.f);
            comet(cv, trailPath(at, m, 12.f, 9), 11.f * k, fc, rgb(255, 210, 150), WHITE, 0.9f * fade);
            PointF p = at(m);
            cv.disc(p, 6.f * k, 3.8f * k, std::atan2(dir.y, dir.x), rgb(95, 50, 25), fade, false);
            cv.disc(p, 4.8f * k, 2.8f * k, std::atan2(dir.y, dir.x), rgb(255, 215, 175), fade, false);
        }
        float h = a - sw;
        if (h >= 0.f && h < 450.f) {
            float v = clamp01(h / 400.f);
            if (h < 60.f) {
                cv.glow(hit, 18.f * k, fc, 0.85f * (1.f - h / 60.f));
                cv.glow(hit, 6.f * k, WHITE, 1.f - h / 60.f);
            }
            cv.ring(hit, (4.f + 18.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, fc, 0.85f * (1.f - v), 0.6f);
            cv.sparks(hit, fx.seed + kk * 13u, 6, h, 360.f, 0.12f, rgb(255, 200, 120), 0.4f);
            burst(cv, Mat::Ground, fx.color, PointF(feetB.x + s * 6.f * k, feetB.y - 3.f * k), fx.seed + kk * 7u, h, 4, 480.f, 0.07f, 1.6f, 0.6f, feetB.y);
        }
    }
    float dust = clamp01((t - 180.f) / 200.f) * clamp01((dur - t) / 300.f);
    groundMark(cv, Mat::Ground, feetB, 12.f * k, 0.45f * dust, fx.seed);
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(t / 650.f + i / 4.f, 1.f);
        PointF p(feetB.x + srnd(fx.seed, i, 2) * 14.f * k, feetB.y - 2.f * k - u * 8.f * k);
        cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(196, 182, 160), 0.45f * bump(u) * dust, false);
    }
    cv.light(B, fc, (int)(2 * dust));
}

// Drain Punch: soco carregado de energia acerta o alvo e a força vital dele volta em correntes douradas para quem socou
void fxMv_drain_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const Color life = rgb(255, 200, 90);
    const float H = std::max(sc.halfB, 10.f * k);
    const float punch = 170.f;
    PointF hit(B.x - dir.x * H * 0.4f, B.y - dir.y * H * 0.3f);
    if (t < punch + 60.f) {
        auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / punch))); };
        float m = std::min(t, punch);
        float fade = clamp01(1.f - (t - punch) / 60.f);
        PointF p = at(m);
        comet(cv, trailPath(at, m, 14.f, 8), 12.f * k, fc, life, WHITE, 0.9f * fade);
        cv.disc(p, 6.f * k, 6.f * k, 0.f, rgb(95, 50, 25), fade, false);
        cv.disc(p, 4.8f * k, 4.8f * k, 0.f, rgb(255, 215, 170), fade, false);
        cv.glow(p, 10.f * k, life, 0.5f * fade);
    }
    float a = t - punch;
    if (a < 0.f) return;
    float v = clamp01(a / 420.f);
    if (a < 70.f) {
        cv.glow(hit, 22.f * k, fc, 0.85f * (1.f - a / 70.f));
        cv.glow(hit, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(hit, (5.f + 20.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, fc, 0.85f * (1.f - v), 0.65f);
    burst(cv, Mat::Fighting, fx.color, hit, fx.seed + 2u, a, 6, 400.f, 0.08f, 2.f, 0.4f);
    // o alvo fica envolto em brilho dourado enquanto perde energia
    float hold = clamp01(a / 120.f) * clamp01((dur - t) / 300.f);
    cv.glow(B, H * 1.3f, life, 0.25f * hold);
    drainFlow(cv, fx, t, A, B, life, punch + 80.f, 520.f);
}

// Dynamic Punch: soco carregado que explode no alvo como uma bomba de fogo e fumaça; depois o alvo fica tonto com estrelas girando
void fxMv_dynamic_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 120, 40), 0.5f);
    const float H = std::max(sc.halfB, 11.f * k);
    const float charge = 260.f, punch = 120.f;
    const PointF fist0(A.x + dir.x * 8.f * k, A.y + dir.y * 6.f * k);
    PointF hit(B.x - dir.x * H * 0.4f, B.y - dir.y * H * 0.3f);
    if (t < charge) {
        float u = t / charge;
        cv.glow(fist0, (6.f + 8.f * u) * k, fc, 0.7f * u);
        cv.ring(fist0, (16.f - 12.f * u) * k, 2.6f * k, rgb(255, 200, 120), 0.8f * u, 1.f, 0.1f, t * 0.03f);
        cv.light(fist0, fc, 2);
    }
    if (t >= charge && t < charge + punch + 50.f) {
        auto at = [&](float ms) { return lerp(fist0, hit, easeIn(clamp01((ms - charge) / punch))); };
        float m = std::min(t, charge + punch);
        float fade = clamp01(1.f - (t - charge - punch) / 50.f);
        PointF p = at(m);
        comet(cv, trailPath(at, m, 12.f, 8), 16.f * k, fc, flameColor(0.8f), WHITE, fade);
        cv.disc(p, 7.f * k, 7.f * k, 0.f, rgb(110, 45, 20), fade, false);
        cv.disc(p, 5.6f * k, 5.6f * k, 0.f, rgb(255, 220, 170), fade, false);
        cv.glow(p, 14.f * k, fc, 0.6f * fade);
    }
    float a = t - charge - punch;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float stay = clamp01((dur - t) / 300.f);
    // explosão: clarão, bola de fogo subindo e virando fumaça
    if (a < 90.f) {
        cv.glow(hit, 40.f * k, rgb(255, 200, 120), 0.85f * (1.f - a / 90.f));
        cv.glow(hit, 14.f * k, WHITE, 1.f - a / 90.f);
    }
    cv.ring(hit, (8.f + 34.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 1.f * k, rgb(255, 190, 110), 0.85f * (1.f - v), 0.7f);
    for (int i = 0; i < 9; ++i) {
        float u = clamp01((a - (i % 3) * 30.f) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        float an = rnd(fx.seed, i, 1) * 2.f * PI;
        PointF p(hit.x + std::cos(an) * 12.f * k * easeOut(u), hit.y + std::sin(an) * 9.f * k * easeOut(u) - u * 14.f * k);
        cv.cloud(p, (7.f + 8.f * u) * k, an + u, i, flameColor(0.95f - u * 0.8f), (1.f - u), true);
    }
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((a - 120.f - i * 30.f) / 700.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF p(hit.x + srnd(fx.seed, i, 2) * 12.f * k, hit.y - 6.f * k - u * 24.f * k);
        cv.cloud(p, (6.f + 9.f * u) * k, u * 2.f + i, i, rgb(70, 62, 58), 0.5f * bump(u), false);
    }
    cv.sparks(hit, fx.seed + 4u, 12, a, 500.f, 0.15f, rgb(255, 170, 70), 0.5f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 13.f * k, 0.7f * stay * clamp01(a / 100.f), fx.seed);
    cv.light(hit, fc, (int)(6 * (1.f - v)));
    // tontura: estrelinhas girando acima da cabeça
    float dz = clamp01((a - 300.f) / 200.f) * stay;
    if (dz > 0.f) {
        PointF top(B.x, B.y - H - 5.f * k);
        for (int i = 0; i < 3; ++i) {
            float an = t * 0.008f + i / 3.f * 2.f * PI;
            PointF p(top.x + std::cos(an) * 10.f * k, top.y + std::sin(an) * 3.5f * k);
            for (int j = 0; j < 2; ++j) {
                float r = 3.5f * k, rr = an * 2.f + j * PI * 0.5f;
                cv.line(PointF(p.x - std::cos(rr) * r, p.y - std::sin(rr) * r), PointF(p.x + std::cos(rr) * r, p.y + std::sin(rr) * r), 2.5f * k, rgb(255, 200, 60), dz);
            }
            cv.glow(p, 2.f * k, WHITE, dz);
        }
        cv.ring(top, 10.f * k, 1.5f * k, rgb(255, 210, 120), 0.35f * dz, 0.35f);
    }
}

// Final Gambit: quem usa queima a própria vida: aura vermelha sai do corpo, se junta num cometa e explode no alvo com tudo
void fxMv_final_gambit(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color red = mix(fx.color, rgb(255, 60, 50), 0.6f);
    const float RA = std::max(sc.halfA, 12.f * k);
    const float charge = 520.f;
    const float fly = std::max(160.f, L / k * 1.2f);
    // carga: a vida sai de quem usa em fios vermelhos subindo e se junta acima da cabeça
    PointF orb(A.x, sc.Atop.y - 10.f * k);
    if (t < charge + 60.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 60.f);
        cv.groundLight(feetA, 22.f * k, red, 0.5f * u * fade);
        cv.glow(A, RA * (1.4f - 0.3f * u), red, 0.4f * fade);
        // quem usa pisca (perdendo vida)
        cv.glow(A, RA * 0.7f, WHITE, 0.25f * (0.5f + 0.5f * std::sin(t * 0.05f)) * u * fade);
        for (int i = 0; i < 8; ++i) {
            float w = std::fmod(t / 420.f + i / 8.f, 1.f);
            float an = i / 8.f * 2.f * PI;
            PointF s(A.x + std::cos(an) * RA * 0.9f, A.y + std::sin(an) * RA * 0.6f);
            PointF p = lerp(s, orb, easeIn(w));
            cv.taper({ p, lerp(s, orb, easeIn(std::max(0.f, w - 0.2f))) }, 4.f * k, 0.5f * k, red, 0.8f * fade * u);
            cv.glow(p, 2.f * k, rgb(255, 200, 190), fade * u);
        }
        cv.glow(orb, (4.f + 10.f * u) * k, red, 0.8f * fade);
        cv.glow(orb, (2.f + 4.f * u) * k, WHITE, fade);
        cv.light(orb, red, 3);
    }
    float f = t - charge;
    if (f >= 0.f && f < fly + 60.f) {
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / fly));
            PointF p = lerp(orb, B, u);
            p.y -= std::sin(u * PI) * 10.f * k;
            return p;
        };
        float m = std::min(f, fly);
        float fade = clamp01(1.f - (f - fly) / 60.f);
        PointF p = at(m);
        comet(cv, trailPath(at, m, 14.f, 10), 24.f * k, red, rgb(255, 150, 120), WHITE, fade);
        cv.glow(p, 18.f * k, red, 0.6f * fade);
        cv.light(p, red, 4);
    }
    float a = t - charge - fly;
    if (a < 0.f) return;
    float v = clamp01(a / 700.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 110.f) {
        cv.glow(B, 50.f * k, red, 0.8f * (1.f - a / 110.f));
        cv.glow(B, 20.f * k, WHITE, 1.f - a / 110.f);
    }
    for (int r = 0; r < 3; ++r) {
        float u = clamp01((a - r * 80.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(B, (8.f + 44.f * easeOut(u)) * k, 4.f * k * (1.f - u) + 1.f * k, r == 1 ? WHITE : red, 0.85f * (1.f - u), 0.65f);
    }
    for (int i = 0; i < 8; ++i) {
        float an = i / 8.f * 2.f * PI + 0.2f;
        float u = clamp01(a / 260.f);
        PointF p0(B.x + std::cos(an) * 8.f * k, B.y + std::sin(an) * 6.f * k);
        PointF p1(B.x + std::cos(an) * (14.f + 26.f * u) * k, B.y + std::sin(an) * (10.f + 18.f * u) * k);
        cv.taper({ p1, p0 }, 4.f * k, 0.6f * k, rgb(255, 180, 160), 0.9f * (1.f - u));
    }
    cv.sparks(B, fx.seed + 5u, 14, a, 600.f, 0.16f, red, 0.45f);
    scorch(cv, feetB, 16.f * k, 0.6f * stay * clamp01(a / 100.f), fx.seed);
    // quem usou fica exausto: brilho apagado e fumacinha
    float ex = clamp01((a - 100.f) / 200.f) * stay;
    for (int i = 0; i < 3; ++i) {
        float u = std::fmod(t / 800.f + i / 3.f, 1.f);
        cv.cloud(PointF(A.x + srnd(fx.seed, i, 3) * RA * 0.5f, sc.Atop.y - u * 14.f * k), (3.f + 4.f * u) * k, u + i, i, rgb(90, 80, 80), 0.4f * bump(u) * ex, false);
    }
    cv.light(B, red, (int)(6 * (1.f - v)));
}

// Flying Press: quem usa salta alto e mergulha de corpo aberto sobre o alvo com vento cortando; impacto com redemoinho de ar e poeira
void fxMv_flying_press(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 60), 0.45f);
    const Color sky = rgb(150, 210, 255);
    const float RA = std::max(sc.halfA, 11.f * k);
    const float up = 220.f, dive = 200.f;
    const PointF apex(lerp(A, B, 0.35f).x, std::min(A.y, B.y) - 46.f * k);
    auto at = [&](float ms) {
        if (ms < up) {
            float u = easeOut(ms / up);
            PointF p = lerp(A, apex, u);
            return p;
        }
        return lerp(apex, B, easeIn(clamp01((ms - up) / dive)));
    };
    // poeira do pulo
    if (t < 500.f) {
        float u = clamp01(t / 500.f);
        for (int i = 0; i < 5; ++i) {
            float an = i / 5.f * 2.f * PI;
            PointF p(feetA.x + std::cos(an) * (4.f + 12.f * u) * k, feetA.y + std::sin(an) * 4.f * k - u * 5.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k, an + u, i, rgb(200, 188, 168), 0.45f * bump(u), false);
        }
    }
    float tot = up + dive;
    if (t < tot + 60.f) {
        float m = std::min(t, tot);
        float fade = clamp01(1.f - (t - tot) / 60.f);
        PointF p = at(m);
        float diving = m > up ? 1.f : 0.f;
        cv.taper(trailPath(at, m, 18.f, 12), RA * 1.2f, 3.f * k, sky, 0.35f * fade, false);
        cv.taper(trailPath(at, m, 18.f, 10), 4.f * k, 0.5f * k, WHITE, 0.8f * fade, true);
        // corpo aberto mergulhando (silhueta em cruz)
        float sp = 1.f + 0.4f * diving;
        cv.disc(p, RA * 0.9f * sp, RA * 0.35f, 0.f, rgb(60, 80, 120), 0.6f * fade, false);
        cv.disc(p, RA * 0.35f, RA * 0.7f, 0.f, rgb(60, 80, 120), 0.6f * fade, false);
        cv.glow(p, RA * 0.8f, fc, 0.45f * fade);
        // linhas de vento cortando na descida
        if (diving > 0.f) {
            for (int i = 0; i < 6; ++i) {
                float off = srnd(fx.seed, i, 1) * RA * 1.2f;
                PointF q(p.x + off, p.y - 4.f * k);
                cv.taper({ q, PointF(q.x - (B.x - apex.x) * 0.25f, q.y - (B.y - apex.y) * 0.25f - 10.f * k) }, 2.6f * k, 0.4f * k, sky, 0.85f * fade, false);
            }
        }
        float sh = clamp01((m - up) / dive);
        cv.shade(feetB, (5.f + 12.f * sh) * k, (2.5f + 5.f * sh) * k, rgb(20, 20, 30), 0.5f * sh * fade);
    }
    float a = t - tot;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 80.f) {
        cv.glow(B, 30.f * k, fc, 0.8f * (1.f - a / 80.f));
        cv.glow(B, 11.f * k, WHITE, 1.f - a / 80.f);
    }
    cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 3.5f * k * (1.f - v) + 1.f * k, fc, 0.85f * (1.f - v), 0.45f);
    // redemoinho de ar espiralando para fora
    for (int s = 0; s < 3; ++s) {
        std::vector<PointF> sp;
        float base = s / 3.f * 2.f * PI + a * 0.008f;
        for (int j = 0; j <= 8; ++j) {
            float u = j / 8.f;
            float an = base + u * 2.2f;
            float rr = (6.f + 26.f * easeOut(v) * u) * k;
            sp.emplace_back(B.x + std::cos(an) * rr, B.y + std::sin(an) * rr * 0.55f);
        }
        cv.polyline(sp, 2.6f * k, sky, 0.75f * (1.f - v));
    }
    burst(cv, Mat::Flying, fx.color, B, fx.seed + 3u, a, 6, 600.f, 0.08f, 2.f, 0.5f);
    groundMark(cv, Mat::Ground, feetB, 15.f * k, 0.55f * stay, fx.seed);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((a - (i % 2) * 30.f) / 650.f);
        if (u <= 0.f) continue;
        float an = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(an) * (6.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(an) * (2.f + 8.f * easeOut(u)) * k - u * 7.f * k);
        cv.cloud(p, (5.f + 8.f * u) * k, an + u, i, rgb(200, 188, 168), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    cv.light(B, fc, (int)(4 * (1.f - v)));
}

// Focus Punch: quem usa concentra (anéis se fechando no punho, aura pulsando), depois um soco gigante parte e explode no alvo
void fxMv_focus_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 140, 50), 0.45f);
    const float RA = std::max(sc.halfA, 12.f * k);
    const float focus = 750.f, punch = 130.f;
    const PointF fist0(A.x + dir.x * RA * 0.6f, A.y + dir.y * RA * 0.5f);
    PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    if (t < focus) {
        float u = t / focus;
        cv.groundLight(feetA, (14.f + 8.f * u) * k, fc, 0.5f * u);
        cv.glow(A, RA * (1.2f + 0.1f * std::sin(t * 0.03f)), fc, 0.25f + 0.2f * u);
        // anéis de concentração se fechando sobre o punho
        for (int i = 0; i < 4; ++i) {
            float w = std::fmod(t / 320.f + i / 4.f, 1.f);
            cv.ring(fist0, (30.f * (1.f - easeIn(w)) + 3.f) * k, 2.6f * k, fc, 0.8f * w * (0.4f + 0.6f * u), 0.9f);
        }
        // poeira e pedrinhas flutuando com a pressão
        for (int i = 0; i < 5; ++i) {
            float w = std::fmod(t / 700.f + i / 5.f, 1.f);
            PointF p(feetA.x + srnd(fx.seed, i, 1) * 16.f * k, feetA.y - w * 14.f * k);
            cv.disc(p, 1.4f * k, 1.2f * k, 0.f, rgb(120, 105, 90), bump(w) * u, false);
        }
        cv.glow(fist0, (4.f + 8.f * u) * k, rgb(255, 220, 160), 0.9f * u);
        cv.light(fist0, fc, (int)(1 + 3 * u));
    }
    if (t >= focus && t < focus + punch + 70.f) {
        auto at = [&](float ms) { return lerp(fist0, hit, easeIn(clamp01((ms - focus) / punch))); };
        float m = std::min(t, focus + punch);
        float fade = clamp01(1.f - (t - focus - punch) / 70.f);
        PointF p = at(m);
        comet(cv, trailPath(at, m, 12.f, 10), 26.f * k, fc, rgb(255, 205, 130), WHITE, fade);
        cv.disc(p, 10.f * k, 10.f * k, 0.f, rgb(110, 50, 20), fade, false);
        cv.disc(p, 8.4f * k, 8.4f * k, 0.f, rgb(255, 220, 175), fade, false);
        cv.glow(p, 20.f * k, fc, 0.6f * fade);
        cv.light(p, fc, 4);
    }
    float a = t - focus - punch;
    if (a < 0.f) return;
    float v = clamp01(a / 650.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 100.f) {
        cv.glow(hit, 46.f * k, fc, 0.85f * (1.f - a / 100.f));
        cv.glow(hit, 16.f * k, WHITE, 1.f - a / 100.f);
    }
    for (int r = 0; r < 3; ++r) {
        float u = clamp01((a - r * 70.f) / 550.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(hit, (8.f + 40.f * easeOut(u)) * k, 4.f * k * (1.f - u) + 1.f * k, r == 1 ? rgb(255, 230, 190) : fc, 0.85f * (1.f - u), 0.65f);
    }
    // linhas de impacto radiais
    for (int i = 0; i < 10; ++i) {
        float an = i / 10.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.2f;
        float u = clamp01(a / 240.f);
        PointF p0(hit.x + std::cos(an) * (10.f + 10.f * u) * k, hit.y + std::sin(an) * (8.f + 8.f * u) * k);
        PointF p1(hit.x + std::cos(an) * (22.f + 22.f * u) * k, hit.y + std::sin(an) * (16.f + 16.f * u) * k);
        cv.taper({ p1, p0 }, 3.5f * k, 0.6f * k, rgb(255, 225, 170), 0.9f * (1.f - u));
    }
    for (int i = 0; i < 6; ++i) {
        float an = i / 6.f * 2.f * PI + 0.4f;
        float len = (16.f + 10.f * rnd(fx.seed, i, 3)) * k * easeOut(clamp01(a / 120.f));
        PointF e(feetB.x + std::cos(an) * len, feetB.y + std::sin(an) * len * 0.45f);
        cv.polyline(jagged(feetB, e, fx.seed + i * 5u, 2.f * k, 4), 2.8f * k, rgb(55, 40, 30), 0.7f * stay, false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7u, a, 8, 600.f, 0.1f, 2.f, 0.7f, feetB.y);
    cv.sparks(hit, fx.seed + 8u, 10, a, 450.f, 0.15f, fc, 0.4f);
    cv.light(hit, fc, (int)(6 * (1.f - v)));
}

// Force Palm: palma aberta encosta no alvo e uma onda de choque atravessa o corpo e sai pelas costas; faíscas de paralisia ficam
void fxMv_force_palm(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 150, 70), 0.45f);
    const Color zap = rgb(255, 230, 90);
    const float H = std::max(sc.halfB, 11.f * k);
    const float push = 150.f;
    const float ang = std::atan2(dir.y, dir.x);
    PointF hit(B.x - dir.x * H * 0.5f, B.y - dir.y * H * 0.4f);
    if (t < push + 220.f) {
        float u = easeOut(clamp01(t / push));
        float fade = clamp01(1.f - (t - push) / 220.f);
        PointF p(hit.x - dir.x * (1.f - u) * 20.f * k, hit.y - dir.y * (1.f - u) * 20.f * k);
        cv.disc(p, 6.f * k, 8.f * k, ang, rgb(110, 60, 30), fade, false);
        cv.disc(p, 4.8f * k, 6.8f * k, ang, rgb(255, 210, 165), fade, false);
        for (int f = -2; f <= 1; ++f)
            cv.disc(PointF(p.x + dir.x * 6.f * k + perp.x * (f + 0.5f) * 2.8f * k, p.y + dir.y * 6.f * k + perp.y * (f + 0.5f) * 2.8f * k), 2.3f * k, 1.2f * k, ang, rgb(240, 185, 140), fade, false);
        cv.disc(PointF(p.x + perp.x * 6.f * k, p.y + perp.y * 6.f * k), 1.4f * k, 2.6f * k, ang + 0.6f, rgb(240, 185, 140), fade, false);
        cv.glow(p, 10.f * k, fc, 0.5f * u * fade);
    }
    float a = t - push;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    if (a < 60.f) {
        cv.glow(hit, 20.f * k, fc, 0.85f * (1.f - a / 60.f));
        cv.glow(hit, 7.f * k, WHITE, 1.f - a / 60.f);
    }
    // ondas atravessando o corpo e saindo pelas costas (anéis em pé, de lado para o golpe)
    for (int r = 0; r < 4; ++r) {
        float u = clamp01((a - r * 50.f) / 380.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF c(hit.x + dir.x * (u * H * 2.6f), hit.y + dir.y * (u * H * 2.f));
        float rr = (5.f + 10.f * u) * k;
        std::vector<PointF> arc;
        for (int j = 0; j <= 10; ++j) {
            float an = ang - 1.3f + 2.6f * j / 10.f;
            arc.emplace_back(c.x + std::cos(an) * rr * 0.45f, c.y + std::sin(an) * rr);
        }
        cv.polyline(arc, 3.f * k * (1.f - u) + 1.f * k, fc, 0.85f * (1.f - u));
    }
    cv.ring(B, (6.f + 16.f * easeOut(v)) * k, 2.5f * k, rgb(255, 220, 170), 0.6f * (1.f - v), 0.7f);
    // faíscas de paralisia correndo pelo corpo (lentidão)
    float slow = clamp01((a - 120.f) / 150.f) * clamp01((dur - t) / 250.f);
    if (slow > 0.f) {
        uint32_t s = fx.seed + (uint32_t)(t / 70.f) * 7u;
        for (int i = 0; i < 3; ++i) {
            PointF p0(B.x + srnd(s, i, 1) * H * 0.8f, B.y + srnd(s, i, 2) * H * 0.8f);
            PointF p1(p0.x + srnd(s, i, 3) * 10.f * k, p0.y + srnd(s, i, 4) * 10.f * k);
            drawLightning(cv, jagged(p0, p1, s + i, 2.5f * k, 4), zap, slow, 0.8f);
        }
        cv.glow(B, H * 1.1f, zap, 0.15f * slow);
    }
    cv.light(B, fc, (int)(3 * (1.f - v)));
}


// High Jump Kick: quem usa salta bem alto deixando rastro e desce num chute de joelho em diagonal, com impacto forte e rachaduras
void fxMv_high_jump_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const Color fc = mix(fx.color, rgb(255, 130, 50), 0.5f);
    const float H = std::max(sc.halfB, 11.f * k);
    const float up = 300.f, hang = 80.f, kick = 140.f;
    const PointF apex(A.x - dir.x * 8.f * k, A.y - 54.f * k);
    PointF hit(B.x - dir.x * H * 0.4f, B.y - dir.y * H * 0.3f - 3.f * k);
    auto at = [&](float ms) {
        if (ms < up) return lerp(A, apex, easeOut(ms / up));
        if (ms < up + hang) return PointF(apex.x, apex.y - 2.f * k * std::sin((ms - up) / hang * PI));
        return lerp(apex, hit, easeIn(clamp01((ms - up - hang) / kick)));
    };
    // impulso no chão
    if (t < 450.f) {
        float u = clamp01(t / 450.f);
        cv.ring(feetA, (4.f + 18.f * easeOut(u)) * k, 2.6f * k, rgb(210, 190, 160), 0.7f * (1.f - u), 0.45f, 0.f, 0.f, false);
        for (int i = 0; i < 4; ++i) {
            float an = i / 4.f * 2.f * PI + 0.5f;
            PointF p(feetA.x + std::cos(an) * (4.f + 10.f * u) * k, feetA.y + std::sin(an) * 3.f * k - u * 4.f * k);
            cv.cloud(p, (4.f + 5.f * u) * k, an + u, i, rgb(200, 188, 168), 0.45f * bump(u), false);
        }
    }
    float tot = up + hang + kick;
    if (t < tot + 60.f) {
        float m = std::min(t, tot);
        float fade = clamp01(1.f - (t - tot) / 60.f);
        PointF p = at(m);
        bool kicking = m > up + hang;
        if (!kicking) {
            cv.taper(trailPath(at, m, 20.f, 10), 8.f * k, 1.f * k, rgb(230, 220, 205), 0.5f * fade, false);
            cv.glow(p, 10.f * k, fc, 0.4f * fade);
            cv.disc(p, 5.f * k, 5.f * k, 0.f, rgb(95, 50, 25), 0.6f * fade, false);
        } else {
            comet(cv, trailPath(at, m, 12.f, 10), 18.f * k, fc, flameColor(0.75f), WHITE, fade);
            float an = std::atan2(hit.y - apex.y, hit.x - apex.x);
            cv.disc(p, 7.f * k, 4.f * k, an, rgb(95, 50, 25), fade, false);
            cv.disc(p, 5.6f * k, 3.f * k, an, rgb(255, 215, 175), fade, false);
            cv.glow(p, 14.f * k, fc, 0.6f * fade);
            cv.light(p, fc, 3);
        }
        float sh = kicking ? clamp01((m - up - hang) / kick) : 0.f;
        cv.shade(feetB, (5.f + 8.f * sh) * k, (2.5f + 3.f * sh) * k, rgb(20, 15, 10), 0.4f * sh);
    }
    float a = t - tot;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float stay = clamp01((dur - t) / 300.f);
    if (a < 90.f) {
        cv.glow(hit, 36.f * k, fc, 0.85f * (1.f - a / 90.f));
        cv.glow(hit, 12.f * k, WHITE, 1.f - a / 90.f);
    }
    for (int r = 0; r < 2; ++r) {
        float u = clamp01((a - r * 80.f) / 500.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(hit, (6.f + 30.f * easeOut(u)) * k, 3.5f * k * (1.f - u) + 1.f * k, r == 0 ? fc : rgb(255, 225, 180), 0.85f * (1.f - u), 0.6f);
    }
    for (int i = 0; i < 6; ++i) {
        float an = i / 6.f * 2.f * PI + 0.2f;
        float len = (14.f + 10.f * rnd(fx.seed, i, 1)) * k * easeOut(clamp01(a / 120.f));
        PointF e(feetB.x + std::cos(an) * len, feetB.y + std::sin(an) * len * 0.45f);
        cv.polyline(jagged(feetB, e, fx.seed + i * 3u, 2.f * k, 4), 2.6f * k, rgb(55, 40, 30), 0.7f * stay, false);
    }
    groundMark(cv, Mat::Ground, feetB, 15.f * k, 0.55f * stay, fx.seed);
    cv.sparks(hit, fx.seed + 6u, 12, a, 460.f, 0.15f, rgb(255, 170, 70), 0.45f);
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 4u, a, 7, 560.f, 0.09f, 1.8f, 0.6f, feetB.y);
    cv.light(hit, fc, (int)(5 * (1.f - v)));
}
