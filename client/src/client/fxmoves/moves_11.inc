// Bonemerang: um osso girando voa em arco até o alvo, acerta com poeira e volta pelo outro lado até quem lançou
void fxMv_bonemerang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float outT = 380.f, backT = 420.f;
    const float bow = std::max(12.f * k, L * 0.35f);
    auto at = [&](float ms) {
        if (ms <= outT) {
            float u = clamp01(ms / outT);
            PointF p = lerp(A, B, easeOut(u));
            float s = std::sin(u * PI) * bow;
            return PointF(p.x + perp.x * s, p.y + perp.y * s - std::sin(u * PI) * 6.f * k);
        }
        float u = clamp01((ms - outT) / backT);
        PointF p = lerp(B, A, easeIn(u));
        float s = -std::sin(u * PI) * bow;
        return PointF(p.x + perp.x * s, p.y + perp.y * s - std::sin(u * PI) * 6.f * k);
    };
    auto bone = [&](const PointF& p, float ang, float al) {
        const float hl = 9.f * k;
        PointF ax(std::cos(ang), std::sin(ang)), nx(-ax.y, ax.x);
        PointF e1(p.x - ax.x * hl, p.y - ax.y * hl), e2(p.x + ax.x * hl, p.y + ax.y * hl);
        cv.line(e1, e2, 5.2f * k, rgb(95, 80, 60), 0.85f * al, false);
        cv.line(e1, e2, 3.4f * k, rgb(236, 226, 200), al, false);
        for (int e = 0; e < 2; ++e) {
            PointF c = e ? e2 : e1;
            for (int s = -1; s <= 1; s += 2) {
                PointF q(c.x + nx.x * s * 2.f * k, c.y + nx.y * s * 2.f * k);
                cv.disc(q, 3.1f * k, 3.1f * k, 0.f, rgb(95, 80, 60), 0.85f * al);
                cv.disc(q, 2.3f * k, 2.3f * k, 0.f, rgb(242, 234, 212), al);
            }
        }
    };

    const float flight = outT + backT;
    if (t < flight) {
        PointF p = at(t);
        float spin = t * 0.035f;
        // sombra do osso no chão
        float gy = feetA.y + (feetB.y - feetA.y) * clamp01((p.x - A.x) * dir.x / L + (p.y - A.y) * dir.y / L);
        cv.shade(PointF(p.x, gy), 8.f * k, 2.6f * k, rgb(30, 25, 20), 0.3f);
        // assobio do giro: rastro e vultos
        cv.taper(trailPath(at, t, 14.f, 8), 9.f * k, 1.f * k, rgb(220, 205, 170), 0.35f, false);
        for (int g = 3; g >= 1; --g)
            bone(at(std::max(0.f, t - g * 22.f)), spin - g * 0.8f, 0.22f / g);
        bone(p, spin, 1.f);
    } else if (t < flight + 120.f) {
        // quem lançou pega o osso de volta
        float u = (t - flight) / 120.f;
        cv.glow(A, 8.f * k, rgb(255, 235, 190), 0.5f * (1.f - u));
    }

    // impacto no alvo
    float h = t - outT + 30.f;
    if (h >= 0.f && h < 700.f) {
        float v = clamp01(h / 420.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (h < 70.f) {
            cv.glow(hit, 18.f * k, rgb(255, 230, 180), 0.6f * (1.f - h / 70.f));
            cv.glow(hit, 6.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(hit, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, rgb(240, 220, 170), 0.8f * (1.f - v), 0.6f);
        for (int i = 0; i < 7; ++i) {
            float u = clamp01((h - (i % 2) * 30.f) / 600.f);
            if (u <= 0.f) continue;
            float ang = i / 7.f * 2.f * PI;
            PointF q(feetB.x + std::cos(ang) * (4.f + 14.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 6.f * easeOut(u)) * k - u * 7.f * k);
            cv.cloud(q, (4.f + 7.f * u) * k, i + u, i, rgb(190, 165, 125), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, h, 7, 520.f, 0.09f, 1.6f, 0.6f, feetB.y);
    }
    (void)dur;
}

// Dig: quem usa cava e some na terra, um montinho corre por baixo do chão e a terra explode embaixo do alvo
void fxMv_dig(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color dirt = rgb(122, 92, 62), dirtL = rgb(178, 144, 106), hole = rgb(38, 27, 18);
    const float dive = 420.f, tunnel = 480.f;
    const float fadeEnd = clamp01((dur - t) / 400.f);

    // buraco onde quem usa entrou
    float hA = clamp01(t / 200.f) * fadeEnd;
    cv.shade(feetA, 12.f * k, 5.f * k, hole, 0.75f * hA);
    cv.ring(feetA, 11.f * k, 3.f * k, dirt, 0.65f * hA, 0.42f, 0.12f, 1.f, false);
    if (t < dive + 300.f) {
        for (int i = 0; i < 3; ++i) {
            float a = t - i * 120.f;
            if (a >= 0.f)
                burst(cv, Mat::Ground, fx.color, PointF(feetA.x, feetA.y - 2.f * k), fx.seed + i * 13u, a, 6, 480.f, 0.11f, 1.8f, 0.8f, feetA.y + 2.f * k);
        }
        float u = clamp01(t / (dive + 300.f));
        for (int i = 0; i < 4; ++i) {
            PointF p(feetA.x + srnd(fx.seed, i, 1) * 10.f * k, feetA.y - 3.f * k - u * 10.f * k);
            cv.cloud(p, (5.f + 6.f * u) * k, i + u, i, dirtL, 0.5f * bump(u), false);
        }
    }

    // montinho de terra correndo por baixo do chão até o alvo
    float ta = t - dive;
    if (ta >= 0.f) {
        float u = clamp01(ta / tunnel);
        for (int i = 0; i < 9; ++i) {
            float v = (i + 0.5f) / 9.f;
            if (v > u) break;
            PointF p = lerp(feetA, feetB, v);
            p.x += srnd(fx.seed, i, 2) * 2.f * k;
            cv.disc(p, 4.5f * k, 2.2f * k, srnd(fx.seed, i, 3) * 0.4f, dirt, 0.75f * fadeEnd, false);
            cv.disc(PointF(p.x, p.y - 1.f * k), 3.f * k, 1.4f * k, 0.f, dirtL, 0.65f * fadeEnd, false);
        }
        if (u < 1.f) {
            PointF head = lerp(feetA, feetB, u);
            float wob = std::sin(ta * 0.05f) * 1.5f * k;
            cv.disc(PointF(head.x, head.y - 2.f * k + wob), 8.f * k, 4.5f * k, 0.f, dirt, 0.95f);
            cv.disc(PointF(head.x - 1.f * k, head.y - 4.f * k + wob), 5.f * k, 2.2f * k, 0.f, dirtL, 0.9f);
            cv.cloud(PointF(head.x, head.y - 6.f * k), 6.f * k, ta * 0.01f, 0, dirtL, 0.4f, false);
            burst(cv, Mat::Ground, fx.color, PointF(head.x, head.y - 3.f * k), fx.seed + 31u + (uint32_t)(ta / 90.f), std::fmod(ta, 90.f) * 3.f, 3, 260.f, 0.07f, 1.2f, 0.9f, head.y + 1.f * k);
        }
    }

    // a terra estoura embaixo do alvo
    float ea = t - dive - tunnel;
    if (ea >= 0.f) {
        float v = clamp01(ea / 500.f);
        if (ea < 80.f) cv.glow(feetB, 22.f * k, rgb(255, 225, 180), 0.5f * (1.f - ea / 80.f));
        groundMark(cv, Mat::Ground, feetB, 15.f * k, clamp01(ea / 100.f) * fadeEnd, fx.seed);
        cv.shade(feetB, 13.f * k, 5.5f * k, hole, 0.7f * clamp01(ea / 80.f) * fadeEnd);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((ea - i * 25.f) / 560.f);
            if (u <= 0.f) continue;
            PointF p(feetB.x + srnd(fx.seed, i, 5) * 8.f * k * (0.4f + u), feetB.y - (4.f + 36.f * easeOut(u)) * k + 26.f * k * u * u);
            cv.cloud(p, (5.f + 7.f * u) * k, i + u * 2.f, i, i % 2 ? dirt : dirtL, 0.8f * bump(std::min(1.f, u * 1.2f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 77u, ea, 14, 700.f, 0.16f, 2.4f, 0.85f, feetB.y + 3.f * k);
        cv.ring(feetB, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, dirtL, 0.85f * (1.f - v), 0.45f, 0.f, 0.f, false);
        // quem cavou sai do chão: vulto subindo
        if (ea < 260.f) {
            float u = ea / 260.f;
            PointF top(B.x, feetB.y - (10.f + 40.f * easeOut(u)) * k);
            cv.taper({ top, feetB }, 14.f * k, 4.f * k, dirtL, 0.6f * (1.f - u), false);
        }
    }
}

// Drill Run: um cone de broca girando avança contra o alvo e perfura com faíscas e terra voando
void fxMv_drill_run(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dash = 220.f, grind = 300.f;
    const float R = 9.f * k, len = 20.f * k;

    float u = clamp01(t / dash);
    PointF hitP(B.x - dir.x * sc.halfB * 0.45f, B.y - dir.y * sc.halfB * 0.35f);
    PointF tip = lerp(PointF(A.x + dir.x * len, A.y + dir.y * len), hitP, easeIn(u));
    float shake = (t > dash && t < dash + grind) ? srnd(fx.seed, (uint32_t)(t / 30.f), 9) * 1.5f * k : 0.f;
    tip.x += perp.x * shake;
    tip.y += perp.y * shake;
    PointF base(tip.x - dir.x * len, tip.y - dir.y * len);
    float vis = clamp01(t / 80.f) * clamp01((dash + grind + 160.f - t) / 160.f);

    if (vis > 0.f) {
        // vento em espiral atrás da broca
        for (int i = 0; i < 3; ++i) {
            float off = (i + 1) * 7.f * k;
            PointF c(base.x - dir.x * off, base.y - dir.y * off);
            float r = R * (1.1f + i * 0.25f);
            std::vector<PointF> arc;
            float ph = t * 0.03f + i * 1.7f;
            for (int j = 0; j <= 8; ++j) {
                float a = ph + j / 8.f * PI * 1.3f;
                float cs = std::cos(a);
                arc.emplace_back(c.x + perp.x * cs * r - dir.x * std::sin(a) * 2.f * k, c.y + perp.y * cs * r - dir.y * std::sin(a) * 2.f * k);
            }
            cv.polyline(arc, 2.5f * k, rgb(215, 190, 150), 0.45f * vis * (1.f - i * 0.25f), false);
        }
        // corpo do cone: discos que afinam até a ponta
        for (int i = 0; i < 9; ++i) {
            float f = i / 8.f;
            PointF c = lerp(base, tip, f);
            float r = R * (1.f - f) + 1.f * k;
            cv.disc(c, r * 0.55f + 0.8f * k, r + 0.8f * k, std::atan2(dir.y, dir.x), rgb(70, 55, 40), 0.9f * vis);
            cv.disc(c, r * 0.5f, r, std::atan2(dir.y, dir.x), mix(rgb(150, 120, 90), rgb(205, 175, 130), f), vis);
        }
        // sulcos da espiral girando
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> sp;
            for (int j = 0; j <= 10; ++j) {
                float f = j / 10.f;
                float a = t * 0.05f + s * 2.094f + f * 4.f * PI;
                PointF c = lerp(base, tip, f);
                float r = R * (1.f - f) * std::cos(a);
                sp.emplace_back(c.x + perp.x * r, c.y + perp.y * r);
            }
            cv.polyline(sp, 2.5f * k, rgb(85, 62, 40), 0.8f * vis, false);
        }
        cv.glow(tip, 4.f * k, rgb(255, 230, 180), 0.6f * vis);
    }

    // perfurando o alvo: faíscas e terra
    float a = t - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        if (a < grind) {
            for (int i = 0; i < 4; ++i)
                cv.sparks(hitP, fx.seed + 11u + (uint32_t)(a / 70.f) * 7u + i, 3, std::fmod(a, 70.f) * 3.f, 260.f, 0.14f, rgb(255, 200, 120), 0.4f);
            cv.glow(hitP, 10.f * k, rgb(255, 210, 150), 0.4f + 0.2f * std::sin(a * 0.2f));
            cv.light(hitP, rgb(255, 190, 120), 2);
        }
        if (a < 70.f) cv.glow(hitP, 20.f * k, WHITE, 0.6f * (1.f - a / 70.f));
        cv.ring(hitP, (4.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(220, 190, 140), 0.7f * (1.f - v), 0.7f, 0.15f, a * 0.02f);
        burst(cv, Mat::Ground, fx.color, hitP, fx.seed + 50u, a, 10, 600.f, 0.13f, 1.7f, 0.45f, feetB.y);
        for (int i = 0; i < 5; ++i) {
            float u2 = clamp01((a - i * 40.f) / 600.f);
            if (u2 <= 0.f) continue;
            PointF p(feetB.x + srnd(fx.seed, i, 3) * 12.f * k, feetB.y - 3.f * k - u2 * 10.f * k);
            cv.cloud(p, (4.f + 7.f * u2) * k, i + u2, i, rgb(190, 165, 125), 0.5f * bump(u2), false);
        }
    }
}

// Earth Power: o chão embaixo do alvo trinca com fendas brilhando e explode numa coluna de energia e pedras
void fxMv_earth_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color hot = rgb(255, 150, 60), crack = rgb(62, 38, 22);
    const float fade = clamp01((dur - t) / 400.f);
    const float c = clamp01(t / 420.f);

    // fendas abrindo no chão com brilho quente dentro
    float heat = c * clamp01(1.f - (t - 900.f) / 350.f);
    cv.groundLight(feetB, 26.f * k, hot, 0.45f * heat);
    for (int i = 0; i < 7; ++i) {
        float ang = (i + srnd(fx.seed, i, 1) * 0.3f) / 7.f * 2.f * PI;
        float len = (14.f + 10.f * rnd(fx.seed, i, 2)) * k * easeOut(c);
        PointF tip(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
        std::vector<PointF> path = jagged(feetB, tip, fx.seed + i * 7u, 2.5f * k, 5);
        cv.polyline(path, 3.6f * k, crack, 0.85f * fade, false);
        cv.polyline(path, 2.f * k, hot, 0.9f * heat, true);
    }
    // tremor: pedrinhas pulando antes da erupção
    if (t < 450.f) {
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(t + rnd(fx.seed, i, 4) * 150.f, 150.f) / 150.f;
            PointF p(feetB.x + srnd(fx.seed, i, 5) * 16.f * k, feetB.y + srnd(fx.seed, i, 6) * 5.f * k - bump(ph) * 4.f * k);
            cv.disc(p, 1.8f * k, 1.4f * k, 0.f, rgb(120, 95, 70), 0.9f);
        }
    }
    cv.light(feetB, hot, (int)(3.f * heat + 0.5f));

    // erupção
    float e = t - 450.f;
    if (e >= 0.f) {
        float v = clamp01(e / 650.f);
        if (e < 90.f) {
            cv.glow(feetB, 34.f * k, rgb(255, 200, 120), 0.7f * (1.f - e / 90.f));
            cv.glow(feetB, 12.f * k, WHITE, 1.f - e / 90.f);
        }
        float H = (34.f + 30.f * easeOut(clamp01(e / 240.f))) * k;
        float pa = bump(clamp01(e / 700.f));
        PointF top(feetB.x, feetB.y - H);
        cv.taper({ feetB, PointF(feetB.x, feetB.y - H * 0.5f), top }, 26.f * k, 8.f * k, hot, 0.65f * pa);
        cv.taper({ feetB, PointF(feetB.x, feetB.y - H * 0.4f), PointF(feetB.x, feetB.y - H * 0.8f) }, 11.f * k, 3.f * k, rgb(255, 235, 190), 0.85f * pa);
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 21u, e, 12, 800.f, 0.17f, 2.4f, 0.95f, feetB.y + 3.f * k);
        for (int i = 0; i < 7; ++i) {
            float u = clamp01((e - i * 30.f) / 750.f);
            if (u <= 0.f) continue;
            PointF p(feetB.x + srnd(fx.seed, i, 8) * 10.f * k * (0.5f + u), feetB.y - (6.f + 36.f * easeOut(u)) * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, i % 3 ? rgb(150, 120, 92) : rgb(95, 75, 60), 0.6f * bump(u), false);
        }
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(230, 170, 100), 0.8f * (1.f - v), 0.45f);
        groundMark(cv, Mat::Ground, feetB, 18.f * k, clamp01(e / 120.f) * fade, fx.seed);
        cv.light(top, hot, (int)(5.f * pa));
    }
}

// Fissure: uma fenda enorme rasga o chão de quem usa até além do alvo, abre um abismo com brilho no fundo e se fecha
void fxMv_fissure(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF s0(feetA.x + dir.x * 6.f * k, feetA.y + dir.y * 6.f * k);
    const PointF s1(feetB.x + dir.x * sc.S * 0.8f, feetB.y + dir.y * sc.S * 0.8f);

    float grow = easeOut(clamp01(t / 450.f));
    float open = easeOut(clamp01((t - 300.f) / 400.f)) * (1.f - easeIn(clamp01((t - 1150.f) / 450.f)));
    float fade = clamp01((dur - t) / 250.f);

    std::vector<PointF> full = jagged(s0, s1, fx.seed, 3.5f * k, 12);
    const size_t n = full.size();
    std::vector<PointF> vis;
    float fl = grow * (float)(n - 1);
    for (size_t i = 0; i < n; ++i) {
        if ((float)i <= fl) {
            vis.push_back(full[i]);
        } else {
            vis.push_back(lerp(full[i - 1], full[i], fl - (float)(i - 1)));
            break;
        }
    }
    float w = 2.5f * k + 10.f * k * open;
    cv.polyline(vis, w + 4.f * k, rgb(118, 90, 64), 0.85f * fade, false);
    cv.polyline(vis, w, rgb(24, 15, 10), 0.95f * fade, false);
    cv.polyline(vis, w * 0.4f, rgb(255, 90, 30), 0.6f * open, true);
    // rachaduras laterais
    for (int i = 1; i + 1 < (int)vis.size(); i += 2) {
        float side = (i / 2) % 2 ? 1.f : -1.f;
        PointF p = vis[i];
        PointF q(p.x - dir.y * side * (6.f + 5.f * rnd(fx.seed, i, 3)) * k + dir.x * 3.f * k, p.y + dir.x * side * (4.f + 3.f * rnd(fx.seed, i, 3)) * k);
        cv.line(p, q, 2.6f * k, rgb(60, 40, 28), 0.8f * fade, false);
    }
    // poeira subindo da borda e pedras caindo no abismo
    for (int i = 0; i < 8; ++i) {
        float v = (i + 0.5f) / 8.f;
        if (v > grow) break;
        PointF p = lerp(s0, s1, v);
        float u = clamp01((t - v * 450.f) / 900.f);
        cv.cloud(PointF(p.x + srnd(fx.seed, i, 4) * 6.f * k, p.y - 4.f * k - u * 14.f * k), (5.f + 8.f * u) * k, i + u, i, rgb(175, 150, 118), 0.5f * bump(u), false);
        float fallU = clamp01((t - 350.f - i * 60.f) / 420.f);
        if (fallU > 0.f && fallU < 1.f) {
            float side = i % 2 ? 1.f : -1.f;
            PointF r0(p.x - dir.y * side * w, p.y + dir.x * side * w * 0.5f - 2.f * k);
            PointF rp(lerp(r0, p, easeOut(fallU)).x, lerp(r0, p, fallU).y + fallU * fallU * 10.f * k);
            cv.disc(rp, 2.4f * k, 2.f * k, fallU * 4.f, rgb(110, 88, 66), 1.f - fallU * 0.7f);
        }
    }
    // o alvo afunda: abismo embaixo, choque e pedras
    float a = t - 380.f;
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        if (a < 90.f) cv.glow(feetB, 28.f * k, rgb(255, 160, 90), 0.6f * (1.f - a / 90.f));
        cv.shade(feetB, 16.f * k * open + 2.f * k, 6.f * k * open + 1.f * k, rgb(20, 12, 8), 0.8f * fade);
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(200, 170, 130), 0.8f * (1.f - v), 0.42f, 0.f, 0.f, false);
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 90u, a, 12, 760.f, 0.15f, 2.4f, 0.8f, feetB.y + 4.f * k);
        cv.groundLight(feetB, 24.f * k, rgb(255, 100, 40), 0.5f * open);
        cv.light(feetB, rgb(255, 110, 40), (int)(4.f * open));
    }
}

// Headlong Rush: investida de corpo inteiro coberta de terra, levanta um rastro de poeira e afunda o chão no choque
void fxMv_headlong_rush(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dash = 170.f;
    const Color dust = rgb(184, 156, 118), earth = rgb(130, 98, 66);

    // largada: terra chutada para trás
    for (int i = 0; i < 6; ++i) {
        float u = clamp01(t / 560.f);
        float side = srnd(fx.seed, i, 1);
        PointF p(feetA.x - dir.x * (4.f + 18.f * easeOut(u)) * k + perp.x * side * 10.f * k,
                 feetA.y - dir.y * (4.f + 18.f * easeOut(u)) * k + perp.y * side * 5.f * k - u * 8.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, dust, 0.5f * bump(u), false);
    }
    // corpo avançando envolto em terra, com rastro
    if (t < dash + 180.f) {
        float head = easeIn(clamp01(t / dash));
        float fadeD = clamp01(1.f - (t - dash) / 180.f);
        PointF front = lerp(A, B, head * 0.9f);
        float wb = std::max(sc.halfA, 10.f * k) * 1.7f;
        cv.taper({ front, lerp(A, front, 0.5f), A }, wb, 5.f * k, earth, 0.45f * fadeD, false);
        cv.taper({ front, lerp(A, front, 0.6f) }, wb * 0.7f, 3.f * k, rgb(240, 200, 140), 0.35f * fadeD);
        for (int i = 0; i < 6; ++i) {
            float u = (i + 0.5f) / 6.f * head;
            PointF g = lerp(feetA, feetB, u);
            cv.cloud(PointF(g.x, g.y - 4.f * k), (6.f + 3.f * i) * k, i + t * 0.01f, i, dust, 0.45f * fadeD, false);
        }
        for (int i = 0; i < 8; ++i) {
            float lane = srnd(fx.seed, i, 2) * std::max(sc.halfA, 12.f * k);
            float ln = (0.35f + 0.4f * rnd(fx.seed, i, 3)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * ln, a.y - dir.y * ln);
            cv.taper({ a, b }, 3.f * k, 0.4f * k, rgb(110, 80, 50), 0.7f * fadeD, false);
        }
        // pedras arrancadas pelo caminho
        burst(cv, Mat::Rock, fx.color, lerp(feetA, feetB, head * 0.6f), fx.seed + 3u, t, 6, 420.f, 0.1f, 1.6f, 0.8f, feetB.y);
    }
    // choque: cratera, trincas, ondas de terra
    float a = t - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        float fade = clamp01((dur - t) / 350.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.4f);
        if (a < 80.f) {
            cv.glow(hit, 26.f * k, rgb(255, 220, 160), 0.65f * (1.f - a / 80.f));
            cv.glow(hit, 9.f * k, WHITE, 1.f - a / 80.f);
        }
        groundMark(cv, Mat::Ground, feetB, 16.f * k, clamp01(a / 100.f) * fade, fx.seed + 1u);
        for (int i = 0; i < 6; ++i) {
            float ang = (i + srnd(fx.seed, i, 6) * 0.3f) / 6.f * 2.f * PI;
            float ln = (12.f + 10.f * rnd(fx.seed, i, 7)) * k * easeOut(clamp01(a / 150.f));
            PointF tp(feetB.x + std::cos(ang) * ln, feetB.y + std::sin(ang) * ln * 0.45f);
            cv.polyline(jagged(feetB, tp, fx.seed + i * 5u, 2.f * k, 4), 3.f * k, rgb(70, 48, 30), 0.85f * fade, false);
        }
        for (int r = 0; r < 2; ++r) {
            float vr = clamp01((a - r * 90.f) / 480.f);
            if (vr <= 0.f) continue;
            cv.ring(feetB, (8.f + 32.f * easeOut(vr)) * k, 3.4f * k * (1.f - vr) + 0.6f * k, dust, 0.85f * (1.f - vr), 0.42f, 0.06f, r * 2.f, false);
        }
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((a - (i % 3) * 25.f) / 720.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            float push = 0.6f + 0.7f * std::max(0.f, std::cos(ang) * dir.x + std::sin(ang) * dir.y);
            PointF p(feetB.x + std::cos(ang) * (5.f + 20.f * easeOut(u)) * k * push,
                     feetB.y + std::sin(ang) * (2.f + 9.f * easeOut(u)) * k * push - u * 10.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u * 1.5f, i, dust, 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 40u, a, 12, 700.f, 0.16f, 2.2f, 0.75f, feetB.y + 3.f * k);
        (void)v;
    }
}

// High Horsepower: galope pesado deixando marcas de casco até o alvo e um pisão duplo que racha o chão
void fxMv_high_horsepower(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float fade = clamp01((dur - t) / 400.f);
    const Color print = rgb(70, 50, 34), dust = rgb(188, 160, 122);

    // marcas de casco aparecendo uma a uma (pé esquerdo, pé direito)
    const int steps = 4;
    for (int i = 0; i < steps; ++i) {
        float ts = i * 85.f;
        float a = t - ts;
        if (a < 0.f) continue;
        float side = i % 2 ? 1.f : -1.f;
        PointF p = lerp(feetA, feetB, (i + 0.6f) / (steps + 0.6f));
        p.x += perp.x * side * 5.f * k;
        p.y += perp.y * side * 3.f * k;
        float ang = std::atan2(dir.y, dir.x);
        cv.disc(p, 4.2f * k, 2.6f * k, ang, print, 0.75f * fade, false);
        cv.disc(PointF(p.x - dir.x * 1.4f * k, p.y - dir.y * 1.f * k), 2.6f * k, 1.6f * k, ang, rgb(150, 120, 90), 0.7f * fade, false);
        float u = clamp01(a / 450.f);
        for (int j = 0; j < 3; ++j) {
            PointF q(p.x + srnd(fx.seed, i * 3 + j, 1) * 7.f * k, p.y - 2.f * k - u * 8.f * k);
            cv.cloud(q, (3.f + 6.f * u) * k, j + u, j, dust, 0.5f * bump(u), false);
        }
        if (a < 60.f) cv.ring(p, (3.f + 8.f * a / 60.f) * k, 2.5f * k, dust, 0.6f * (1.f - a / 60.f), 0.45f, 0.f, 0.f, false);
    }
    // vulto do galope
    if (t < 380.f) {
        float head = clamp01(t / 340.f);
        PointF front = lerp(A, B, head * 0.85f);
        cv.taper({ front, A }, std::max(sc.halfA, 10.f * k) * 1.3f, 4.f * k, rgb(150, 115, 80), 0.3f * (1.f - clamp01((t - 300.f) / 80.f)), false);
    }
    // pisão duplo no alvo
    for (int h = 0; h < 2; ++h) {
        float a = t - 400.f - h * 110.f;
        if (a < 0.f) continue;
        float v = clamp01(a / 520.f);
        PointF hp(feetB.x + (h ? 5.f : -5.f) * k, feetB.y);
        if (a < 70.f) {
            cv.glow(hp, 22.f * k, rgb(255, 225, 170), 0.6f * (1.f - a / 70.f));
            cv.glow(hp, 7.f * k, WHITE, 0.9f * (1.f - a / 70.f));
        }
        cv.disc(hp, 6.f * k, 3.4f * k, 0.f, print, 0.8f * fade, false);
        cv.ring(hp, (6.f + 30.f * easeOut(v)) * k, 3.4f * k * (1.f - v) + 0.6f * k, dust, 0.85f * (1.f - v), 0.42f, 0.05f, h * 2.f, false);
        for (int i = 0; i < 5; ++i) {
            float ang = (i + 0.5f + h * 0.4f) / 5.f * 2.f * PI;
            float ln = (10.f + 12.f * rnd(fx.seed, i + h * 7, 2)) * k * easeOut(clamp01(a / 140.f));
            PointF tp(hp.x + std::cos(ang) * ln, hp.y + std::sin(ang) * ln * 0.45f);
            cv.polyline(jagged(hp, tp, fx.seed + i * 3u + h * 17u, 1.8f * k, 4), 2.8f * k, rgb(68, 46, 30), 0.85f * fade, false);
        }
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((a - (i % 2) * 30.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 6.f * 2.f * PI + h;
            PointF p(hp.x + std::cos(ang) * (4.f + 18.f * easeOut(u)) * k, hp.y + std::sin(ang) * (2.f + 7.f * easeOut(u)) * k - u * 9.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, dust, 0.55f * bump(u), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(hp.x, hp.y - 3.f * k), fx.seed + 60u + h * 9u, a, 7, 620.f, 0.13f, 2.f, 0.8f, feetB.y + 3.f * k);
    }
}

// Mud Bomb: uma bola de lama brilhante é lançada em arco e explode no alvo espirrando lama e deixando uma poça
void fxMv_mud_bomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(280.f, L / k * 1.5f);
    const float arcH = L * 0.35f + 18.f * k;
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.55f;
    const Color mud = rgb(104, 72, 42), mudD = rgb(58, 38, 22), mudL = rgb(176, 140, 98);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arcH;
        return p;
    };

    if (t < travel) {
        float u = t / travel;
        PointF p = at(t);
        PointF g = lerp(feetA, feetB, u);
        cv.shade(g, (5.f + 4.f * u) * k, (2.f + 1.5f * u) * k, rgb(30, 22, 15), 0.25f + 0.25f * u);
        // gotas pingando atrás
        for (int i = 0; i < 4; ++i) {
            float dt = 40.f + i * 45.f;
            if (t < dt) continue;
            PointF q = at(t - dt);
            q.y += dt * dt * 0.00025f * k;
            cv.disc(q, 1.8f * k, 2.2f * k, 0.f, mud, 0.8f - i * 0.15f);
        }
        float wob = std::sin(t * 0.04f) * 0.12f;
        cv.disc(p, 8.4f * k * (1.f + wob), 8.4f * k * (1.f - wob), t * 0.004f, mudD, 1.f);
        cv.disc(p, 7.2f * k * (1.f + wob), 7.2f * k * (1.f - wob), t * 0.004f, mud, 1.f);
        cv.disc(PointF(p.x - 2.6f * k, p.y - 2.8f * k), 2.6f * k, 1.6f * k, -0.6f, mudL, 0.9f);
        cv.glow(PointF(p.x - 3.f * k, p.y - 3.2f * k), 1.4f * k, rgb(255, 245, 225), 0.8f);
    }

    float a = t - travel;
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        float fade = clamp01((dur - t) / 380.f);
        // poça de lama crescendo no chão
        float pr = R * (0.4f + 0.6f * easeOut(clamp01(a / 250.f)));
        cv.shade(feetB, pr, pr * 0.42f, mudD, 0.7f * fade);
        cv.shade(PointF(feetB.x, feetB.y - 0.5f * k), pr * 0.75f, pr * 0.3f, mud, 0.65f * fade);
        cv.disc(PointF(feetB.x - pr * 0.3f, feetB.y - pr * 0.1f), pr * 0.18f, pr * 0.06f, 0.f, mudL, 0.5f * fade);
        if (a < 70.f) cv.glow(B, 20.f * k, rgb(220, 190, 150), 0.5f * (1.f - a / 70.f));
        // estouro: lama achatando e espirrando
        if (a < 160.f) {
            float u = a / 160.f;
            cv.disc(B, (8.f + 14.f * u) * k, (8.f - 3.f * u) * k, 0.f, mud, 0.9f * (1.f - u));
        }
        for (int i = 0; i < 14; ++i) {
            float myL = 380.f + 160.f * rnd(fx.seed, i, 1);
            float u = clamp01(a / myL);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float dist = R * (0.3f + 0.7f * rnd(fx.seed, i, 3));
            PointF land(feetB.x + std::cos(ang) * dist, feetB.y + std::sin(ang) * dist * 0.42f);
            if (u < 1.f) {
                PointF p = lerp(B, land, u);
                p.y -= std::sin(u * PI) * (10.f + 12.f * rnd(fx.seed, i, 4)) * k;
                float sz = (1.6f + 1.6f * rnd(fx.seed, i, 5)) * k;
                cv.disc(p, sz, sz * 1.25f, 0.f, i % 3 ? mud : mudD, 0.95f);
            } else {
                float sz = (2.2f + 2.f * rnd(fx.seed, i, 5)) * k;
                cv.disc(land, sz * 1.4f, sz * 0.6f, 0.f, mudD, 0.8f * fade, false);
            }
        }
        // respingos no corpo do alvo
        for (int i = 0; i < 4; ++i) {
            PointF p(B.x + srnd(fx.seed, i, 6) * sc.halfB * 0.6f, B.y + srnd(fx.seed, i, 7) * sc.halfB * 0.5f + clamp01(a / 900.f) * 4.f * k);
            cv.disc(p, 3.f * k, 2.4f * k, 0.f, mud, 0.8f * clamp01(a / 60.f) * clamp01(1.f - (a - 400.f) / 300.f));
        }
        cv.ring(feetB, (6.f + 22.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, mudL, 0.6f * (1.f - v), 0.45f, 0.1f, 1.f, false);
    }
}

// Mud Shot: três jatos rápidos de lama em linha reta, cada um estoura no alvo e suja o chão
void fxMv_mud_shot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(130.f, L / k * 0.9f);
    const float ang = std::atan2(dir.y, dir.x);
    const Color mud = rgb(110, 76, 44), mudD = rgb(60, 40, 24), mudL = rgb(182, 146, 104);
    const float fade = clamp01((dur - t) / 350.f);

    // poça que cresce a cada acerto
    float hits = 0.f;
    for (int e = 0; e < 3; ++e) hits += clamp01((t - e * 120.f - travel) / 120.f);
    if (hits > 0.f) {
        float pr = (6.f + 5.f * hits) * k;
        cv.shade(feetB, pr, pr * 0.42f, mudD, 0.7f * fade);
        cv.shade(PointF(feetB.x, feetB.y - 0.5f * k), pr * 0.7f, pr * 0.28f, mud, 0.6f * fade);
    }
    for (int e = 0; e < 3; ++e) {
        float a = t - e * 120.f;
        if (a < 0.f) continue;
        float lat = srnd(fx.seed, e, 1) * sc.halfB * 0.35f;
        PointF target(B.x + perp.x * lat, B.y + perp.y * lat);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(A, target, u);
            p.y += std::sin(u * PI * 2.f + e) * 1.5f * k;
            return p;
        };
        if (a < 50.f) cv.disc(A, 5.f * k * (1.f - a / 50.f) + 1.f * k, 4.f * k, 0.f, mud, 0.7f * (1.f - a / 50.f));
        if (a < travel) {
            PointF p = at(a);
            std::vector<PointF> tr = trailPath(at, a, 14.f, 5);
            cv.taper(tr, 7.f * k, 1.5f * k, mudD, 0.8f, false);
            cv.taper(tr, 4.5f * k, 1.f * k, mud, 0.9f, false);
            cv.disc(p, 6.f * k, 4.2f * k, ang, mudD, 1.f);
            cv.disc(p, 5.f * k, 3.4f * k, ang, mud, 1.f);
            cv.disc(PointF(p.x - 1.f * k, p.y - 1.6f * k), 2.f * k, 1.f * k, ang, mudL, 0.85f);
            continue;
        }
        float h = a - travel;
        if (h > 650.f) continue;
        // estouro: gotas de lama espirrando com gravidade
        if (h < 120.f) {
            float u = h / 120.f;
            cv.disc(target, (5.f + 9.f * u) * k, (4.f + 3.f * u) * k, ang + PI * 0.5f, mud, 0.9f * (1.f - u));
        }
        for (int i = 0; i < 7; ++i) {
            float myL = 300.f + 150.f * rnd(fx.seed, e * 9 + i, 2);
            float u = h / myL;
            if (u > 1.f) continue;
            float da = rnd(fx.seed, e * 9 + i, 3) * 2.f * PI;
            float vx = std::cos(da) - dir.x * 0.6f, vy = std::sin(da) * 0.6f - 0.8f;
            float sp = (14.f + 10.f * rnd(fx.seed, e * 9 + i, 4)) * k;
            PointF p(target.x + vx * sp * u, target.y + vy * sp * u + u * u * 22.f * k);
            cv.disc(p, 1.8f * k, 2.2f * k, 0.f, i % 2 ? mud : mudD, 1.f - u * 0.5f);
        }
        // mancha no corpo
        cv.disc(target, 3.6f * k, 3.f * k, 0.f, mudD, 0.7f * clamp01(1.f - (h - 300.f) / 350.f));
    }
}

// Precipice Blades: lâminas de pedra com veios incandescentes rompem do chão em fileiras, abrindo em cone à frente
void fxMv_precipice_blades(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF F0 = sc.from, F1 = sc.end;
    const PointF d(F1.x - F0.x, F1.y - F0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float gy = sc.halfA * 0.8f;
    const Color rockD = rgb(70, 50, 40), rock = rgb(132, 100, 80), rockL = rgb(196, 162, 130), lava = rgb(255, 80, 30);
    const int rows = 5;

    for (int r = 0; r < rows; ++r) {
        float u = (r + 0.6f) / rows;
        int cnt = r == 0 ? 1 : (r == 1 ? 2 : 3);
        float halfW = std::max(0.4f * sc.S, 1.5f * sc.S * u);
        float tb = r * 110.f;
        float a = t - tb;
        if (a < 0.f) continue;
        PointF rowC(F0.x + d.x * u, F0.y + d.y * u + gy);
        // estouro do chão na fileira
        if (a < 700.f) {
            burst(cv, Mat::Rock, fx.color, rowC, fx.seed + r * 19u, a, 5, 600.f, 0.13f, 2.f, 0.9f, rowC.y + 3.f * k);
            float vv = clamp01(a / 450.f);
            cv.ring(rowC, (6.f + halfW / k * 0.6f * easeOut(vv)) * k, 3.f * k * (1.f - vv) + 0.5f * k, rgb(200, 160, 120), 0.6f * (1.f - vv), 0.4f, 0.f, 0.f, false);
        }
        for (int j = 0; j < cnt; ++j) {
            int id = r * 3 + j;
            float lat = cnt == 1 ? 0.f : (-1.f + 2.f * j / (float)(cnt - 1)) * halfW * 0.7f;
            lat += srnd(fx.seed, id, 1) * 4.f * k;
            float fwd = srnd(fx.seed, id, 2) * 5.f * k;
            PointF base(rowC.x + perp.x * lat + dir.x * fwd, rowC.y + perp.y * lat + dir.y * fwd);
            float ab = a - rnd(fx.seed, id, 3) * 40.f;
            if (ab < 0.f) continue;
            float rise = easeOut(clamp01(ab / 150.f));
            float sink = easeIn(clamp01((t - (dur - 380.f)) / 340.f));
            float H = (26.f + 16.f * rnd(fx.seed, id, 4)) * k * rise * (1.f - sink);
            float W = (6.5f + 2.f * rnd(fx.seed, id, 5)) * k;
            float lean = srnd(fx.seed, id, 6) * 0.3f + dir.x * 0.2f;
            float al = 1.f - sink * 0.6f;
            cv.groundLight(base, 14.f * k, lava, 0.5f * rise * (1.f - sink));
            cv.shade(base, W * 1.6f, W * 0.6f, rgb(30, 20, 15), 0.5f * al);
            if (H < 1.f * k) continue;
            PointF tip(base.x + lean * H, base.y - H);
            for (int s = 0; s < 6; ++s) {
                float f = s / 5.f;
                PointF c = lerp(base, tip, f * 0.85f);
                float rx = W * (1.f - f * 0.85f);
                float ry = H / 6.f * 0.8f;
                cv.disc(c, rx + 1.f * k, ry + 1.f * k, lean * 0.5f, rockD, al);
                cv.disc(c, rx, ry, lean * 0.5f, mix(rock, rockL, f * 0.6f), al);
            }
            cv.line(PointF(base.x - W * 0.6f, base.y - 1.f * k), tip, 3.f * k, rockD, 0.9f * al, false);
            cv.line(PointF(base.x - W * 0.2f, base.y - 2.f * k), tip, 2.5f * k, rockL, 0.8f * al, false);
            float pulse = 0.7f + 0.3f * std::sin(t * 0.02f + id);
            cv.line(PointF(base.x + W * 0.2f, base.y - 1.f * k), lerp(base, tip, 0.7f), 2.6f * k, lava, 0.85f * pulse * al);
            if (ab < 80.f) cv.glow(lerp(base, tip, 0.5f), 14.f * k, rgb(255, 170, 90), 0.6f * (1.f - ab / 80.f));
        }
        groundMark(cv, Mat::Ground, rowC, (8.f + halfW / k * 0.4f) * k, clamp01(a / 120.f) * clamp01((dur - t) / 400.f), fx.seed + r);
        cv.light(rowC, rgb(255, 100, 40), (int)(3.f * clamp01(a / 150.f) * clamp01((dur - t) / 400.f)));
    }
}

// Rototiller: o chão em volta de quem usa é arado em sulcos, torrões voam, brotos nascem e uma aura de terra fértil sobe
void fxMv_rototiller(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = sc.self ? *sc.self : cv;
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float R = 26.f * k;
    const float fade = clamp01((dur - t) / 400.f);
    const Color furrow = rgb(78, 54, 34), ridge = rgb(150, 112, 76), green = rgb(90, 190, 70);

    cv.shade(feetA, R * 1.05f, R * 0.45f, rgb(110, 80, 52), 0.45f * clamp01(t / 200.f) * fade);
    // quatro sulcos arados um de cada vez, com o arado correndo e jogando torrões
    for (int i = 0; i < 4; ++i) {
        float a = t - i * 130.f;
        if (a < 0.f) continue;
        float u = easeOut(clamp01(a / 260.f));
        float yo = (-1.5f + i) * 5.f * k;
        float hw = R * std::sqrt(std::max(0.05f, 1.f - (yo / (R * 0.45f)) * (yo / (R * 0.45f))));
        PointF s0(feetA.x - hw, feetA.y + yo), s1(feetA.x - hw + 2.f * hw * u, feetA.y + yo);
        cv.line(s0, s1, 3.6f * k, furrow, 0.85f * fade, false);
        cv.line(PointF(s0.x, s0.y - 1.6f * k), PointF(s1.x, s1.y - 1.6f * k), 2.5f * k, ridge, 0.85f * fade, false);
        if (a < 420.f) {
            burst(cv, Mat::Ground, fx.color, PointF(s1.x, s1.y - 1.f * k), fx.seed + i * 11u + (uint32_t)(a / 80.f), std::fmod(a, 80.f) * 4.f, 3, 300.f, 0.08f, 1.4f, 0.9f, s1.y + 1.f * k);
            cv.cloud(PointF(s1.x, s1.y - 4.f * k), 5.f * k, a * 0.01f, i, rgb(180, 150, 110), 0.4f * (1.f - a / 420.f), false);
        }
    }
    // brotos nascendo nas leiras
    for (int i = 0; i < 7; ++i) {
        float a = t - 600.f - i * 45.f;
        if (a < 0.f) continue;
        float g = easeOut(clamp01(a / 300.f)) * fade;
        int row = i % 4;
        float yo = (-1.5f + row) * 5.f * k - 1.6f * k;
        float xo = srnd(fx.seed, i, 1) * R * 0.7f;
        PointF p(feetA.x + xo, feetA.y + yo);
        PointF top(p.x + srnd(fx.seed, i, 2) * 1.5f * k, p.y - 7.f * k * g);
        cv.line(p, top, 2.5f * k, rgb(60, 130, 50), 0.95f * fade, false);
        cv.disc(PointF(top.x - 2.f * k * g, top.y), 2.4f * k * g, 1.2f * k * g, -0.5f, green, 0.95f * fade);
        cv.disc(PointF(top.x + 2.f * k * g, top.y - 0.5f * k), 2.4f * k * g, 1.2f * k * g, 0.5f, green, 0.95f * fade);
    }
    // aura de terra fértil subindo em quem usa
    float au = clamp01((t - 500.f) / 300.f) * fade;
    if (au > 0.f) {
        const float ks = sv.k();
        sv.glow(A, 22.f * ks, rgb(170, 200, 90), 0.35f * au * (0.8f + 0.2f * std::sin(t * 0.01f)));
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(t * 0.0012f + rnd(fx.seed, i, 3), 1.f);
            PointF p(A.x + srnd(fx.seed, i, 4) * 12.f * ks, feetA.y - ph * (sc.halfA * 2.2f));
            sv.glow(p, 2.6f * ks, i % 2 ? rgb(150, 230, 90) : rgb(220, 180, 110), au * bump(ph) * 0.9f);
        }
        cv.light(A, rgb(160, 210, 100), (int)(2.f * au));
    }
}

// Sand Tomb: um redemoinho de areia se ergue em volta do alvo, gira prendendo-o e desaba num monte de areia
void fxMv_sand_tomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.55f;
    const float H = std::max(sc.halfB * 2.4f, 40.f * k);
    const Color sand = rgb(214, 180, 118), sandD = rgb(150, 116, 66), sandL = rgb(240, 214, 160);
    float rise = easeOut(clamp01(t / 350.f));
    float fall = easeIn(clamp01((t - (dur - 500.f)) / 450.f));
    float squeeze = 1.f - 0.35f * clamp01((t - 300.f) / 900.f);

    // monte de areia crescendo nos pés
    float pile = clamp01(t / 900.f);
    cv.shade(feetB, R * (0.6f + 0.4f * pile), R * 0.4f * (0.6f + 0.4f * pile), sandD, 0.55f * clamp01((dur - t) / 300.f));
    cv.disc(PointF(feetB.x, feetB.y - 2.f * k * pile), R * 0.55f * pile, R * 0.2f * pile, 0.f, sand, 0.85f * clamp01((dur - t) / 300.f), false);
    // faixas de areia (nuvens) girando
    for (int i = 0; i < 8; ++i) {
        float hf = (i + 0.5f) / 8.f;
        float ang = rnd(fx.seed, i, 1) * 2.f * PI + t * 0.006f * (1.5f - hf);
        float r = R * (1.f - 0.5f * hf) * squeeze;
        float y = feetB.y - hf * H * rise * (1.f - fall);
        PointF p(feetB.x + std::cos(ang) * r, y + std::sin(ang) * r * 0.4f);
        cv.cloud(p, (7.f + 4.f * hf) * k, ang, i, i % 2 ? sand : sandD, 0.35f * rise * (1.f - fall * 0.7f), false);
    }
    // grãos girando em espiral (atrás mais apagados), com rastro de movimento
    for (int i = 0; i < 40; ++i) {
        float hf = rnd(fx.seed, i, 2);
        float spd = 0.009f * (1.6f - hf) * (0.8f + 0.4f * rnd(fx.seed, i, 3));
        float ang = rnd(fx.seed, i, 4) * 2.f * PI + t * spd;
        float r = R * (1.f - 0.55f * hf) * squeeze;
        float y = feetB.y - hf * H * rise;
        y += fall * hf * H * (0.8f + 0.4f * rnd(fx.seed, i, 5));
        y = std::min(y, feetB.y + std::sin(ang) * r * 0.4f);
        PointF p(feetB.x + std::cos(ang) * r, y + std::sin(ang) * r * 0.4f);
        float back = std::sin(ang) < 0.f ? 0.5f : 1.f;
        PointF prev(feetB.x + std::cos(ang - 0.25f) * r, y + std::sin(ang - 0.25f) * r * 0.4f);
        cv.line(prev, p, 2.6f * k, sandD, 0.55f * back * rise, false);
        cv.disc(p, 1.6f * k, 1.4f * k, 0.f, i % 3 ? sand : sandL, 0.95f * back * rise);
    }
    // poeira fina no topo
    for (int i = 0; i < 3; ++i) {
        float ph = std::fmod(t * 0.001f + i * 0.33f, 1.f);
        PointF p(feetB.x + srnd(fx.seed, i, 6) * R * 0.4f, feetB.y - H * rise - ph * 12.f * k);
        cv.cloud(p, (6.f + 6.f * ph) * k, ph * 2.f, i, sandL, 0.3f * bump(ph) * (1.f - fall), false);
    }
    groundMark(cv, Mat::Ground, feetB, R * 0.9f, 0.6f * clamp01(t / 300.f) * clamp01((dur - t) / 300.f), fx.seed);
}

// Scorching Sands: um jato de areia em brasa é arremessado no alvo, incendeia em chamas pequenas e deixa o chão queimado
void fxMv_scorching_sands(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(200.f, L / k * 1.2f);
    const Color sand = rgb(222, 170, 96);

    // ar quente na boca de quem joga
    if (t < 420.f) cv.glow(A, 10.f * k, rgb(255, 150, 60), 0.45f * bump(t / 420.f));
    // grãos em brasa voando em leque
    for (int i = 0; i < 26; ++i) {
        float s = i * 14.f;
        float a = t - s;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        float lat = srnd(fx.seed, i, 1) * (3.f + 10.f * u) * k;
        PointF p = lerp(A, B, u);
        p.x += perp.x * lat;
        p.y += perp.y * lat - std::sin(u * PI) * (6.f + 6.f * rnd(fx.seed, i, 2)) * k;
        float pu = clamp01((a - 22.f) / travel);
        PointF q = lerp(A, B, pu);
        q.x += perp.x * srnd(fx.seed, i, 1) * (3.f + 10.f * pu) * k;
        q.y += perp.y * srnd(fx.seed, i, 1) * (3.f + 10.f * pu) * k - std::sin(pu * PI) * (6.f + 6.f * rnd(fx.seed, i, 2)) * k;
        float heat = 0.55f + 0.4f * rnd(fx.seed, i, 3);
        Color c = mix(sand, flameColor(heat), 0.65f);
        cv.line(q, p, 2.6f * k, c, 0.85f);
        cv.disc(p, 1.6f * k, 1.6f * k, 0.f, mix(sand, rgb(255, 230, 170), 0.5f), 1.f, true);
        if (i % 4 == 0) cv.light(p, rgb(255, 140, 50), 1);
    }
    // impacto: areia quente cobre o alvo, chamas pequenas, brasas e fumaça
    float h = t - travel;
    if (h >= 0.f) {
        float fade = clamp01((dur - t) / 380.f);
        float v = clamp01(h / 600.f);
        if (h < 70.f) cv.glow(B, 22.f * k, rgb(255, 170, 80), 0.6f * (1.f - h / 70.f));
        scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 13.f * k, clamp01(h / 150.f) * fade, fx.seed);
        cv.shade(feetB, 12.f * k, 4.5f * k, sand, 0.6f * clamp01(h / 200.f) * fade);
        for (int j = 0; j < 5; ++j) {
            float u = clamp01((h - j * 40.f) / 520.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF fp(B.x + srnd(fx.seed, j, 4) * sc.halfB * 0.6f, B.y + sc.halfB * 0.5f - u * 14.f * k);
            cv.flame(fp, (5.f - j * 0.4f) * k * (1.f - u * 0.4f), (10.f - j * 0.6f) * k, srnd(fx.seed, j, 5) * 0.3f, flameColor(0.85f - u * 0.6f), 1.f - u);
        }
        for (int j = 0; j < 3; ++j) {
            float u = clamp01((h - 120.f - j * 60.f) / 600.f);
            if (u <= 0.f) continue;
            PointF sp(B.x + srnd(fx.seed, j, 6) * 6.f * k, B.y - 4.f * k - u * 18.f * k);
            cv.cloud(sp, (4.f + 7.f * u) * k, j + u, j, rgb(70, 60, 52), 0.35f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, B, fx.seed + 13u, h, 8, 500.f, 0.1f, 1.3f, 0.5f, feetB.y);
        cv.sparks(B, fx.seed + 7u, 8, h, 420.f, 0.12f, rgb(255, 160, 60), 0.55f);
        cv.light(B, rgb(255, 130, 40), (int)(4.f * (1.f - v)));
    }
}

// Stomping Tantrum: quem usa bate os pés com raiva três vezes, ondas de tremor correm pelo chão e explodem no alvo
void fxMv_stomping_tantrum(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color dust = rgb(186, 158, 120), crackC = rgb(66, 44, 28);
    const float fade = clamp01((dur - t) / 400.f);

    for (int s = 0; s < 3; ++s) {
        float a = t - s * 200.f;
        if (a < 0.f) continue;
        float side = s % 2 ? 1.f : -1.f;
        PointF sp(feetA.x + side * 5.f * k, feetA.y);
        float v = clamp01(a / 460.f);
        // pulso vermelho de raiva em quem pisa
        if (a < 140.f) cv.glow(A, (14.f + s * 3.f) * k, rgb(255, 70, 50), 0.35f * (1.f - a / 140.f));
        if (a < 60.f) cv.glow(sp, 14.f * k, rgb(255, 220, 170), 0.5f * (1.f - a / 60.f));
        cv.disc(sp, 5.f * k, 2.6f * k, 0.f, crackC, 0.6f * fade, false);
        cv.ring(sp, (5.f + 20.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, dust, 0.8f * (1.f - v), 0.42f, 0.04f, (float)s, false);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((a - (i % 2) * 20.f) / 520.f);
            float ang = i / 4.f * 2.f * PI + s;
            PointF p(sp.x + std::cos(ang) * (3.f + 12.f * easeOut(u)) * k, sp.y + std::sin(ang) * (1.f + 5.f * easeOut(u)) * k - u * 7.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, dust, 0.5f * bump(u), false);
        }
        // tremor correndo até o alvo: trinca que avança
        float run = clamp01(a / 260.f);
        float base0 = clamp01(0.15f);
        PointF c0 = lerp(feetA, feetB, base0);
        PointF c1 = lerp(feetA, feetB, base0 + (0.95f - base0) * easeOut(run));
        PointF off(perp.x * (s - 1) * 4.f * k, perp.y * (s - 1) * 2.f * k);
        c0 = PointF(c0.x + off.x, c0.y + off.y);
        c1 = PointF(c1.x + off.x, c1.y + off.y);
        cv.polyline(jagged(c0, c1, fx.seed + s * 13u, 2.f * k, 7), 2.8f * k, crackC, 0.8f * fade, false);
        if (run < 1.f) {
            cv.cloud(PointF(c1.x, c1.y - 3.f * k), 5.f * k, a * 0.01f, s, dust, 0.5f, false);
            burst(cv, Mat::Ground, fx.color, c1, fx.seed + s * 7u + (uint32_t)(a / 60.f), std::fmod(a, 60.f) * 4.f, 2, 220.f, 0.06f, 1.2f, 0.9f, c1.y + 1.f * k);
        }
        // tremor chega ao alvo
        float h = a - 260.f;
        if (h >= 0.f && h < 700.f) {
            float vv = clamp01(h / 480.f);
            float pw = 0.6f + 0.2f * s;
            if (h < 70.f) cv.glow(feetB, 20.f * k * pw, rgb(255, 210, 150), 0.6f * (1.f - h / 70.f));
            cv.ring(feetB, (6.f + 26.f * pw * easeOut(vv)) * k, 3.2f * k * (1.f - vv) + 0.5f * k, dust, 0.85f * (1.f - vv), 0.42f, 0.06f, (float)s, false);
            burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 40u + s * 5u, h, 4 + s * 2, 600.f, 0.11f + 0.02f * s, 1.8f + 0.3f * s, 0.85f, feetB.y + 3.f * k);
            for (int i = 0; i < 3; ++i) {
                float u = clamp01(h / 600.f);
                PointF p(feetB.x + srnd(fx.seed, s * 5 + i, 3) * 14.f * k, feetB.y - 2.f * k - u * 10.f * k);
                cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, dust, 0.5f * bump(u), false);
            }
        }
    }
    groundMark(cv, Mat::Ground, feetB, 15.f * k, clamp01((t - 260.f) / 150.f) * fade, fx.seed);
}

// Avalanche: blocos de neve e gelo despencam do alto sobre a área do alvo, estouram em pó de neve e cobrem o chão
void fxMv_avalanche(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.5f;
    const float fallT = 300.f, fallH = 80.f * k;
    const Color snow = rgb(232, 242, 252), iceC = rgb(160, 205, 240), edge = rgb(96, 134, 178);
    const float fade = clamp01((dur - t) / 400.f);

    // nuvem de neve rolando no alto
    for (int i = 0; i < 5; ++i) {
        float u = clamp01(t / 900.f);
        PointF p(feetB.x + srnd(fx.seed, i, 1) * R, feetB.y - fallH - 8.f * k + srnd(fx.seed, i, 2) * 6.f * k + u * 10.f * k);
        cv.cloud(p, (10.f + 6.f * u) * k, i + u, i, snow, 0.45f * bump(u), false);
        cv.cloud(PointF(p.x, p.y + 2.f * k), (9.f + 6.f * u) * k, i + u + 1.f, i + 1, edge, 0.15f * bump(u), false);
    }
    groundMark(cv, Mat::Ice, feetB, R * clamp01((t - 300.f) / 600.f) + 2.f * k, 0.8f * fade, fx.seed);
    for (int i = 0; i < 7; ++i) {
        float ti = 160.f + i * 110.f;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float dist = i == 0 ? 0.f : R * (0.25f + 0.7f * rnd(fx.seed, i, 4));
        PointF land(feetB.x + std::cos(ang) * dist, feetB.y + std::sin(ang) * dist * 0.42f);
        float sz = (6.f + 4.f * rnd(fx.seed, i, 5)) * k;
        float a = t - (ti - fallT);
        if (a < 0.f) continue;
        if (a < fallT) {
            float u = a / fallT;
            PointF p(land.x - 8.f * k * (1.f - u), land.y - sz - fallH * (1.f - u * u));
            cv.shade(land, sz * (0.5f + 0.6f * u), sz * 0.4f * (0.5f + 0.6f * u), rgb(40, 50, 70), 0.35f * u);
            cv.taper({ p, PointF(p.x - 8.f * k, p.y - 20.f * k) }, sz * 1.6f, 2.f * k, snow, 0.5f, false);
            float rot = u * 3.f + i;
            cv.disc(p, sz + 1.2f * k, sz * 0.85f + 1.2f * k, rot, edge, 1.f);
            cv.disc(p, sz, sz * 0.85f, rot, i % 2 ? snow : iceC, 1.f);
            cv.disc(PointF(p.x - sz * 0.3f, p.y - sz * 0.3f), sz * 0.4f, sz * 0.25f, rot, WHITE, 0.8f, true);
            continue;
        }
        float h = a - fallT;
        if (h > 800.f) continue;
        float v = clamp01(h / 500.f);
        if (h < 60.f) cv.glow(land, sz * 2.5f, rgb(220, 240, 255), 0.6f * (1.f - h / 60.f));
        burst(cv, Mat::Ice, fx.color, PointF(land.x, land.y - 3.f * k), fx.seed + i * 17u, h, 6, 600.f, 0.12f, 1.8f, 0.7f, land.y + 2.f * k);
        for (int j = 0; j < 4; ++j) {
            float u = clamp01((h - j * 20.f) / 700.f);
            float aj = j / 4.f * 2.f * PI + i;
            PointF p(land.x + std::cos(aj) * (4.f + 14.f * easeOut(u)) * k, land.y + std::sin(aj) * (2.f + 5.f * easeOut(u)) * k - u * 9.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, aj + u, j, snow, 0.65f * bump(u), false);
        }
        cv.ring(land, (4.f + 16.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, edge, 0.5f * (1.f - v), 0.45f, 0.f, 0.f, false);
        // neve acumulada
        cv.disc(PointF(land.x, land.y - 1.f * k), sz * 1.2f, sz * 0.45f, 0.f, snow, 0.85f * fade, false);
    }
    cv.light(feetB, rgb(170, 210, 255), (int)(2.f * fade * clamp01(t / 300.f)));
}

// Blizzard: tempestade de neve varre a área do alvo com rajadas de vento, flocos girando, névoa gelada e geada no chão
void fxMv_blizzard(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.55f;
    const float H = std::max(sc.halfB * 2.5f, 50.f * k);
    const float env = clamp01(t / 300.f) * clamp01((dur - t) / 500.f);
    const PointF wind(1.f, 0.38f);

    // geada se espalhando no chão
    groundMark(cv, Mat::Ice, feetB, R * (0.5f + 0.5f * clamp01(t / 900.f)), 0.85f * env, fx.seed);
    cv.shade(feetB, R, R * 0.42f, rgb(200, 225, 250), 0.25f * env);
    // névoa gelada passando
    for (int i = 0; i < 8; ++i) {
        float ph = std::fmod(rnd(fx.seed, i, 1) + t * 0.0004f, 1.f);
        PointF p(feetB.x - R + 2.f * R * ph, feetB.y - H * (0.1f + 0.7f * rnd(fx.seed, i, 2)) + ph * 10.f * k);
        cv.cloud(p, (12.f + 6.f * rnd(fx.seed, i, 3)) * k, ph * 2.f + i, i, rgb(210, 230, 248), 0.35f * env * bump(ph), false);
    }
    // rajadas: riscos de neve levados pelo vento
    for (int i = 0; i < 48; ++i) {
        float spd = (0.16f + 0.1f * rnd(fx.seed, i, 4)) * k;
        float span = 2.f * R + 20.f * k;
        float x = std::fmod(rnd(fx.seed, i, 5) * span + t * spd, span) - span * 0.5f;
        float y0 = -H + (H + R * 0.4f) * rnd(fx.seed, i, 6);
        PointF p(feetB.x + x, feetB.y + y0 + x * wind.y * 0.5f + std::sin(t * 0.008f + i) * 2.f * k);
        float edgeF = clamp01(1.f - std::fabs(x) / (span * 0.5f));
        float al = env * std::min(1.f, edgeF * 3.f);
        float ln = (5.f + 4.f * rnd(fx.seed, i, 7)) * k;
        PointF q(p.x - wind.x * ln, p.y - wind.y * ln);
        cv.line(q, p, 3.4f * k, rgb(110, 150, 200), 0.3f * al, false);
        cv.line(q, p, 2.5f * k, rgb(240, 248, 255), 0.85f * al, false);
    }
    // flocos grandes girando no vento
    for (int i = 0; i < 9; ++i) {
        float spd = (0.1f + 0.05f * rnd(fx.seed, i, 8)) * k;
        float span = 2.f * R;
        float x = std::fmod(rnd(fx.seed, i, 9) * span + t * spd, span) - span * 0.5f;
        float y = feetB.y - H * rnd(fx.seed, i, 10) + std::sin(t * 0.005f + i * 1.7f) * 5.f * k;
        float edgeF = clamp01(1.f - std::fabs(x) / (span * 0.5f));
        snowflake(cv, PointF(feetB.x + x, y), (3.f + 1.5f * rnd(fx.seed, i, 11)) * k, t * 0.004f + i, env * std::min(1.f, edgeF * 3.f));
    }
    // gelo grudando no alvo
    if (sc.hasTarget) {
        float fr = clamp01((t - 400.f) / 800.f) * env;
        cv.glow(B, sc.halfB * 1.1f, rgb(170, 215, 255), 0.3f * fr);
        cv.disc(PointF(B.x, B.y + sc.halfB * 0.6f), sc.halfB * 0.7f, sc.halfB * 0.3f, 0.f, rgb(210, 235, 255), 0.5f * fr);
    }
    cv.light(feetB, rgb(180, 215, 255), (int)(3.f * env));
}

// Freeze-Dry: um orbe de frio intenso voa com névoa e congela o alvo, cristais de gelo brotam do corpo e o vapor escapa
void fxMv_freeze_dry(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& bc = sc.body ? *sc.body : cv;
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(170.f, L / k * 1.1f);
    const Color ice = rgb(160, 222, 250), iceD = rgb(70, 130, 190);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * 6.f * k;
        return p;
    };

    if (t < travel) {
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 8), 14.f * k, rgb(120, 190, 240), rgb(190, 235, 255), WHITE, 0.9f);
        cv.glow(p, 12.f * k, rgb(140, 210, 255), 0.6f);
        cv.disc(p, 5.f * k, 5.f * k, 0.f, rgb(200, 240, 255), 0.95f, true);
        cv.glow(p, 3.f * k, WHITE, 1.f);
        for (int i = 0; i < 4; ++i) {
            float ang = t * 0.015f + i * PI * 0.5f;
            PointF q(p.x + std::cos(ang) * 8.f * k, p.y + std::sin(ang) * 4.f * k);
            cv.disc(q, 2.4f * k, 1.f * k, ang, ice, 0.95f);
        }
        cv.cloud(PointF(p.x, p.y + 2.f * k), 7.f * k, t * 0.01f, 0, rgb(220, 240, 255), 0.35f, false);
        cv.light(p, rgb(150, 210, 255), 2);
        return;
    }
    float h = t - travel;
    float fade = clamp01((dur - t) / 300.f);
    float v = clamp01(h / 500.f);
    if (h < 80.f) {
        cv.glow(B, 26.f * k, rgb(180, 230, 255), 0.7f * (1.f - h / 80.f));
        cv.glow(B, 8.f * k, WHITE, 1.f - h / 80.f);
    }
    // casca de gelo sobre o corpo
    const float kb = bc.k();
    bc.disc(B, sc.halfB * 0.9f, sc.halfB * 1.05f, 0.f, rgb(170, 225, 255), 0.3f * clamp01(h / 150.f) * fade, true);
    // cristais brotando para fora
    float grow = easeOut(clamp01(h / 260.f));
    float shatter = clamp01((t - (dur - 320.f)) / 220.f);
    for (int i = 0; i < 8; ++i) {
        float ang = (i + srnd(fx.seed, i, 1) * 0.3f) / 8.f * 2.f * PI;
        float r0 = sc.halfB * 0.35f;
        float ln = (8.f + 7.f * rnd(fx.seed, i, 2)) * kb * grow * (1.f - shatter);
        PointF base(B.x + std::cos(ang) * r0, B.y + std::sin(ang) * r0);
        PointF tip(base.x + std::cos(ang) * ln, base.y + std::sin(ang) * ln);
        if (ln > 1.f) {
            bc.line(base, tip, 4.2f * kb, iceD, 0.7f * fade, false);
            bc.taper({ base, tip }, 3.6f * kb, 1.f * kb, ice, 0.95f * fade, false);
            bc.glow(tip, 1.8f * kb, WHITE, 0.7f * fade);
        }
    }
    if (shatter > 0.f)
        burst(cv, Mat::Ice, fx.color, B, fx.seed + 33u, t - (dur - 320.f), 10, 320.f, 0.14f, 1.6f, 0.4f, feetB.y);
    cv.ring(B, (6.f + 24.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(150, 210, 250), 0.7f * (1.f - v), 0.7f);
    // vapor escapando (a água do alvo sendo tirada)
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((h - 100.f - i * 60.f) / 650.f);
        if (u <= 0.f) continue;
        PointF p(B.x + srnd(fx.seed, i, 3) * sc.halfB * 0.6f, B.y - sc.halfB * 0.4f - u * 18.f * k);
        cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(225, 240, 252), 0.45f * bump(u), false);
    }
    for (int i = 0; i < 3; ++i) {
        float ph = std::fmod(h * 0.0015f + i * 0.33f, 1.f);
        snowflake(cv, PointF(B.x + srnd(fx.seed, i, 4) * sc.halfB, B.y - sc.halfB * 0.5f + ph * sc.halfB * 1.2f), 3.f * k, h * 0.003f + i, fade * bump(ph));
    }
    groundMark(cv, Mat::Ice, feetB, 13.f * k, clamp01(h / 150.f) * fade, fx.seed);
    cv.light(B, rgb(150, 210, 255), (int)(3.f * fade));
}

// Frost Breath: um sopro gelado sai da boca em cone, névoa branca-azulada com cristais cortantes que congela o chão
void fxMv_frost_breath(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF F0 = sc.from, F1 = sc.end;
    const PointF d(F1.x - F0.x, F1.y - F0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float flow = 480.f, emit = 680.f;
    const float maxHalf = std::max(0.5f * sc.S, 1.f * sc.S);
    const float gy = sc.halfA * 0.8f;
    const float fade = clamp01((dur - t) / 400.f);

    // brilho frio na boca enquanto sopra
    if (t < emit + 100.f) {
        float m = clamp01(t / 80.f) * clamp01((emit + 100.f - t) / 100.f);
        cv.glow(F0, 10.f * k, rgb(160, 220, 255), 0.55f * m);
        cv.glow(F0, 4.f * k, WHITE, 0.8f * m);
        cv.light(F0, rgb(160, 215, 255), 2);
    }
    // geada no chão ao longo do cone
    for (int i = 0; i < 4; ++i) {
        float u = (i + 0.7f) / 4.f;
        float a = t - u * flow;
        if (a < 0.f) continue;
        PointF p(F0.x + d.x * u, F0.y + d.y * u + gy);
        groundMark(cv, Mat::Ice, p, (6.f + 10.f * u) * k, clamp01(a / 200.f) * fade * 0.85f, fx.seed + i);
    }
    // baforadas de névoa
    for (int i = 0; i < 22; ++i) {
        float s = i / 22.f * emit;
        float a = t - s;
        if (a < 0.f || a > flow) continue;
        float u = a / flow;
        float lat = srnd(fx.seed, i, 1) * maxHalf * easeOut(u) * 0.8f;
        PointF p(F0.x + d.x * easeOut(u) + perp.x * lat, F0.y + d.y * easeOut(u) + perp.y * lat - u * 4.f * k);
        float r = (4.f + 12.f * u) * k;
        cv.cloud(p, r, u * 2.f + i, i, rgb(206, 232, 250), 0.55f * bump(std::min(1.f, u * 1.4f)), false);
        cv.cloud(p, r * 0.6f, u * 3.f + i, i + 1, rgb(140, 200, 245), 0.25f * (1.f - u), true);
    }
    // cristais de gelo cortando o ar
    for (int i = 0; i < 14; ++i) {
        float s = rnd(fx.seed, i, 2) * emit;
        float a = t - s;
        float tr = flow * 0.7f;
        if (a < 0.f || a > tr) continue;
        float u = a / tr;
        float lat = srnd(fx.seed, i, 3) * maxHalf * u * 0.7f;
        PointF p(F0.x + d.x * u + perp.x * lat, F0.y + d.y * u + perp.y * lat);
        float ang = std::atan2(d.y + perp.y * lat / std::max(0.01f, u), d.x + perp.x * lat / std::max(0.01f, u));
        piece(cv, Mat::Ice, p, 2.2f * k, ang, 1.f - u * 0.5f, 1.f - u, fx.color, fx.seed, i, 2.5f);
    }
    // borda do sopro batendo no fim: estalo de gelo
    float hEnd = t - flow;
    if (hEnd >= 0.f && hEnd < 700.f) {
        PointF pe(F1.x, F1.y);
        float v = clamp01(hEnd / 500.f);
        cv.ring(PointF(pe.x, pe.y + gy), (6.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(150, 205, 250), 0.6f * (1.f - v), 0.5f);
        burst(cv, Mat::Ice, fx.color, pe, fx.seed + 70u, hEnd, 8, 500.f, 0.1f, 1.5f, 0.5f, pe.y + gy);
        if (sc.hasTarget) snowflake(cv, sc.B, 5.f * k, hEnd * 0.004f, 0.9f * (1.f - v));
    }
}

// Ice Ball: uma bola de gelo facetada rola pelo chão deixando rastro de geada e se espatifa no alvo
void fxMv_ice_ball(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float roll = 300.f;
    const float r = 8.f * k;
    const Color ice = rgb(170, 220, 246), iceD = rgb(80, 130, 186);
    const float fade = clamp01((dur - t) / 350.f);

    float u = clamp01(t / roll);
    PointF g = lerp(feetA, PointF(feetB.x - dir.x * r, feetB.y - dir.y * r * 0.5f), easeIn(u) * 0.6f + u * 0.4f);
    // rastro de geada
    cv.taper({ g, feetA }, 9.f * k, 4.f * k, rgb(200, 230, 252), 0.55f * fade, false);
    cv.taper({ g, feetA }, 4.f * k, 2.f * k, rgb(120, 175, 225), 0.35f * fade, false);
    if (t < roll) {
        PointF c(g.x, g.y - r);
        float spin = length(PointF(g.x - feetA.x, g.y - feetA.y)) / r * (dir.x >= 0.f ? 1.f : -1.f);
        cv.shade(g, r * 1.1f, r * 0.4f, rgb(30, 40, 60), 0.35f);
        cv.disc(c, r + 1.4f * k, r + 1.4f * k, 0.f, iceD, 1.f);
        cv.disc(c, r, r, 0.f, ice, 1.f);
        for (int i = 0; i < 3; ++i) {
            float a = spin + i * PI / 3.f;
            cv.line(PointF(c.x + std::cos(a) * r * 0.85f, c.y + std::sin(a) * r * 0.85f),
                    PointF(c.x - std::cos(a) * r * 0.85f, c.y - std::sin(a) * r * 0.85f), 2.5f * k, iceD, 0.55f, false);
        }
        cv.disc(PointF(c.x - r * 0.35f, c.y - r * 0.4f), r * 0.35f, r * 0.22f, -0.6f, WHITE, 0.85f, true);
        cv.cloud(PointF(g.x - dir.x * 6.f * k, g.y - 3.f * k), 6.f * k, t * 0.01f, 0, rgb(225, 240, 252), 0.45f, false);
        cv.light(c, rgb(170, 215, 255), 1);
    }
    float h = t - roll;
    if (h >= 0.f) {
        float v = clamp01(h / 480.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.2f + sc.halfB * 0.3f);
        if (h < 70.f) {
            cv.glow(hit, 22.f * k, rgb(200, 235, 255), 0.65f * (1.f - h / 70.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - h / 70.f);
        }
        burst(cv, Mat::Ice, fx.color, hit, fx.seed + 9u, h, 14, 620.f, 0.15f, 2.2f, 0.55f, feetB.y + 2.f * k);
        cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.5f * k, rgb(140, 200, 245), 0.75f * (1.f - v), 0.6f);
        for (int i = 0; i < 5; ++i) {
            float uu = clamp01((h - i * 25.f) / 600.f);
            float ang = i / 5.f * 2.f * PI;
            PointF p(hit.x + std::cos(ang) * (3.f + 12.f * easeOut(uu)) * k, hit.y + std::sin(ang) * (2.f + 6.f * easeOut(uu)) * k - uu * 6.f * k);
            cv.cloud(p, (4.f + 7.f * uu) * k, ang + uu, i, rgb(225, 240, 252), 0.55f * bump(uu), false);
        }
        groundMark(cv, Mat::Ice, feetB, 13.f * k, clamp01(h / 120.f) * fade, fx.seed);
    }
}

// Ice Fang: duas fileiras de presas de gelo se fecham sobre o alvo numa mordida que estala em estilhaços e geada
void fxMv_ice_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float bite = 260.f;
    const Color ice = rgb(176, 228, 252), iceD = rgb(64, 118, 182);
    float open = 1.f - easeIn(clamp01((t - 170.f) / (bite - 170.f)));
    float gap = (3.f + 18.f * open) * k;
    float vis = clamp01(t / 120.f) * clamp01((dur - 200.f - t) / 200.f);

    auto fang = [&](const PointF& base, float lenF, float sgn, float al) {
        PointF tip(base.x, base.y + sgn * lenF);
        PointF bl(base.x - 2.6f * k, base.y), br(base.x + 2.6f * k, base.y);
        cv.line(bl, tip, 2.5f * k, iceD, 0.85f * al, false);
        cv.line(br, tip, 2.5f * k, iceD, 0.85f * al, false);
        cv.taper({ base, tip }, 5.4f * k, 1.4f * k, ice, al, false);
        cv.glow(PointF(base.x - 0.8f * k, base.y + sgn * lenF * 0.35f), 1.4f * k, WHITE, 0.8f * al);
    };
    if (vis > 0.f && t < bite + 260.f) {
        float shakeX = t > bite ? srnd(fx.seed, (uint32_t)(t / 25.f), 2) * 1.2f * k : 0.f;
        for (int row = 0; row < 2; ++row) {
            float sgn = row == 0 ? 1.f : -1.f;
            float by = B.y - sgn * (gap + 9.f * k);
            // gengiva de gelo (arco da mandíbula)
            std::vector<PointF> arc;
            for (int j = 0; j <= 8; ++j) {
                float f = -1.f + 2.f * j / 8.f;
                arc.emplace_back(B.x + shakeX + f * 14.f * k, by - sgn * (1.f - f * f) * 3.f * k);
            }
            cv.polyline(arc, 4.f * k, iceD, 0.8f * vis, false);
            cv.polyline(arc, 2.6f * k, rgb(210, 240, 255), 0.9f * vis, false);
            for (int j = 0; j < 4; ++j) {
                float xo = (-10.5f + j * 7.f) * k;
                float f = xo / (14.f * k);
                float lenF = ((j == 0 || j == 3) ? 12.f : 9.f) * k;
                fang(PointF(B.x + shakeX + xo, by - sgn * (1.f - f * f) * 3.f * k), lenF, sgn, vis);
            }
        }
        cv.glow(B, 18.f * k, rgb(150, 210, 255), 0.25f * vis);
    }
    float h = t - bite;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        float fade = clamp01((dur - t) / 300.f);
        if (h < 70.f) {
            cv.glow(B, 22.f * k, rgb(200, 235, 255), 0.7f * (1.f - h / 70.f));
            cv.glow(B, 7.f * k, WHITE, 1.f - h / 70.f);
        }
        burst(cv, Mat::Ice, fx.color, B, fx.seed + 4u, h, 12, 520.f, 0.14f, 1.8f, 0.4f, feetB.y);
        cv.ring(B, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(140, 200, 245), 0.75f * (1.f - v), 0.8f);
        cv.disc(B, sc.halfB * 0.7f, sc.halfB * 0.8f, 0.f, rgb(170, 220, 255), 0.3f * fade * clamp01(h / 80.f), true);
        for (int i = 0; i < 3; ++i) {
            float ph = clamp01((h - i * 60.f) / 450.f);
            if (ph <= 0.f) continue;
            snowflake(cv, PointF(B.x + srnd(fx.seed, i, 5) * sc.halfB, B.y + srnd(fx.seed, i, 6) * sc.halfB * 0.6f + ph * 6.f * k), 3.4f * k, h * 0.004f + i, bump(ph));
        }
        groundMark(cv, Mat::Ice, feetB, 11.f * k, clamp01(h / 120.f) * fade, fx.seed);
        cv.light(B, rgb(160, 215, 255), (int)(3.f * (1.f - v)));
    }
}

// Ice Hammer: um punho gigante de gelo se forma acima do alvo, sobe e desce com tudo, estilhaçando e congelando o chão
void fxMv_ice_hammer(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float form = 320.f, slam = 110.f;
    const float hitT = form + slam;
    const Color ice = rgb(168, 220, 248), iceD = rgb(66, 112, 170), iceL = rgb(225, 245, 255);
    const PointF topP(B.x - 10.f * k, B.y - sc.halfB - 42.f * k);
    const PointF hitP(B.x, B.y - sc.halfB * 0.6f);

    auto block = [&](const PointF& c, float rot, float sc1, float al) {
        float hl = 9.f * k * sc1, W = 14.f * k * sc1;
        PointF ax(std::cos(rot), std::sin(rot)), ny(-ax.y, ax.x);
        PointF e1(c.x - ax.x * hl, c.y - ax.y * hl), e2(c.x + ax.x * hl, c.y + ax.y * hl);
        cv.line(e1, e2, W + 3.f * k, iceD, 0.95f * al, false);
        cv.line(e1, e2, W, ice, al, false);
        cv.line(PointF(e1.x - ny.x * W * 0.3f, e1.y - ny.y * W * 0.3f), PointF(e2.x - ny.x * W * 0.3f, e2.y - ny.y * W * 0.3f), 2.6f * k, iceL, 0.85f * al, false);
        for (int j = 0; j < 3; ++j) {
            float f = -0.6f + 0.6f * j;
            PointF kn(c.x + ax.x * hl * f + ny.x * W * 0.45f, c.y + ax.y * hl * f + ny.y * W * 0.45f);
            cv.disc(kn, 3.4f * k * sc1, 2.8f * k * sc1, rot, iceD, 0.8f * al);
            cv.disc(kn, 2.6f * k * sc1, 2.f * k * sc1, rot, ice, al);
        }
        cv.line(PointF(c.x - ny.x * W * 0.1f, c.y - ny.y * W * 0.1f), PointF(c.x + ax.x * hl * 0.6f + ny.x * W * 0.3f, c.y + ax.y * hl * 0.6f + ny.y * W * 0.3f), 2.5f * k, iceD, 0.45f * al, false);
    };

    if (t < hitT + 80.f) {
        float al = clamp01(t / 160.f) * clamp01((hitT + 80.f - t) / 80.f);
        if (t < form) {
            float u = t / form;
            // cristalizando: brilho frio e o punho crescendo
            cv.glow(topP, (14.f + 6.f * u) * k, rgb(150, 210, 255), 0.45f * u);
            for (int i = 0; i < 6; ++i) {
                float ang = i / 6.f * 2.f * PI + u * 2.f;
                float rr = (22.f * (1.f - u) + 4.f) * k;
                PointF p(topP.x + std::cos(ang) * rr, topP.y + std::sin(ang) * rr * 0.7f);
                piece(cv, Mat::Ice, p, 1.8f * k, ang, 0.9f * (1.f - u * 0.5f), 1.f, fx.color, fx.seed, i);
            }
            block(PointF(topP.x, topP.y - u * 6.f * k), -0.5f * easeOut(u), 0.4f + 0.6f * easeOut(u), al);
            cv.light(topP, rgb(150, 210, 255), 2);
        } else {
            float u = clamp01((t - form) / slam);
            PointF p = lerp(PointF(topP.x, topP.y - 6.f * k), hitP, easeIn(u));
            cv.taper({ p, PointF(topP.x, topP.y - 6.f * k) }, 22.f * k, 6.f * k, rgb(200, 235, 255), 0.45f * al, false);
            block(p, -0.5f + 0.5f * easeIn(u), 1.f, al);
        }
    }
    float h = t - hitT;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        float fade = clamp01((dur - t) / 350.f);
        if (h < 90.f) {
            cv.glow(hitP, 32.f * k, rgb(200, 235, 255), 0.75f * (1.f - h / 90.f));
            cv.glow(hitP, 10.f * k, WHITE, 1.f - h / 90.f);
        }
        burst(cv, Mat::Ice, fx.color, hitP, fx.seed + 15u, h, 16, 700.f, 0.17f, 2.4f, 0.7f, feetB.y + 3.f * k);
        cv.ring(feetB, (8.f + 32.f * easeOut(v)) * k, 3.4f * k * (1.f - v) + 0.6f * k, rgb(150, 205, 250), 0.85f * (1.f - v), 0.42f);
        for (int i = 0; i < 6; ++i) {
            float ang = (i + srnd(fx.seed, i, 1) * 0.3f) / 6.f * 2.f * PI;
            float ln = (12.f + 10.f * rnd(fx.seed, i, 2)) * k * easeOut(clamp01(h / 140.f));
            PointF tp(feetB.x + std::cos(ang) * ln, feetB.y + std::sin(ang) * ln * 0.45f);
            std::vector<PointF> path = jagged(feetB, tp, fx.seed + i * 3u, 1.8f * k, 4);
            cv.polyline(path, 3.f * k, iceD, 0.8f * fade, false);
            cv.polyline(path, 1.6f * k, iceL, 0.8f * fade, true);
        }
        for (int i = 0; i < 6; ++i) {
            float uu = clamp01((h - (i % 2) * 30.f) / 650.f);
            float ang = i / 6.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (4.f + 18.f * easeOut(uu)) * k, feetB.y + std::sin(ang) * (2.f + 7.f * easeOut(uu)) * k - uu * 8.f * k);
            cv.cloud(p, (5.f + 9.f * uu) * k, ang + uu, i, rgb(225, 240, 252), 0.6f * bump(uu), false);
        }
        groundMark(cv, Mat::Ice, feetB, 18.f * k, clamp01(h / 100.f) * fade, fx.seed);
        cv.light(feetB, rgb(170, 215, 255), (int)(4.f * (1.f - v)));
    }
}

// Ice Punch: um punho envolto em cristais de gelo avança com rastro gelado e explode em espinhos de gelo no alvo
void fxMv_ice_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float punch = 180.f;
    const Color ice = rgb(172, 224, 250), iceD = rgb(66, 116, 178);
    const PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.4f);
    const float ang = std::atan2(dir.y, dir.x);
    auto at = [&](float ms) {
        float u = clamp01(ms / punch);
        return lerp(PointF(A.x + dir.x * 6.f * k, A.y + dir.y * 6.f * k), hit, easeIn(u));
    };

    if (t < punch + 60.f) {
        float al = clamp01(t / 50.f) * clamp01((punch + 60.f - t) / 60.f);
        PointF p = at(t);
        comet(cv, trailPath(at, t, 16.f, 6), 13.f * k, rgb(120, 185, 240), rgb(190, 232, 255), WHITE, 0.7f * al);
        // punho: palma e nós dos dedos com gelo
        cv.disc(p, 8.f * k, 7.f * k, ang, iceD, al);
        cv.disc(p, 6.8f * k, 5.8f * k, ang, ice, al);
        for (int j = 0; j < 3; ++j) {
            float f = -1.f + j;
            PointF kn(p.x + dir.x * 5.f * k + perp.x * f * 3.6f * k, p.y + dir.y * 5.f * k + perp.y * f * 3.6f * k);
            cv.disc(kn, 2.8f * k, 2.4f * k, ang, iceD, al);
            cv.disc(kn, 2.1f * k, 1.7f * k, ang, rgb(215, 242, 255), al);
        }
        // cristais espetados no punho
        for (int j = 0; j < 4; ++j) {
            float a2 = ang + PI * 0.5f + srnd(fx.seed, j, 1) * 1.4f + (j % 2 ? PI : 0.f);
            PointF b0(p.x + std::cos(a2) * 4.f * k, p.y + std::sin(a2) * 4.f * k);
            PointF b1(p.x + std::cos(a2) * 10.f * k, p.y + std::sin(a2) * 10.f * k);
            cv.taper({ b0, b1 }, 3.4f * k, 0.8f * k, ice, al, false);
            cv.line(b0, b1, 1.6f * k, iceD, 0.5f * al, false);
        }
        cv.glow(p, 12.f * k, rgb(150, 210, 255), 0.4f * al);
        cv.light(p, rgb(160, 215, 255), 2);
    }
    float h = t - punch;
    if (h >= 0.f) {
        float v = clamp01(h / 480.f);
        float fade = clamp01((dur - t) / 300.f);
        if (h < 70.f) {
            cv.glow(hit, 24.f * k, rgb(200, 235, 255), 0.7f * (1.f - h / 70.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - h / 70.f);
        }
        // espinhos de gelo brotando do ponto do soco
        float grow = easeOut(clamp01(h / 140.f)) * (1.f - clamp01((h - 380.f) / 200.f));
        for (int i = 0; i < 7; ++i) {
            float a2 = (i + 0.5f) / 7.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.2f;
            float ln = (9.f + 7.f * rnd(fx.seed, i, 3)) * k * grow;
            if (ln < 1.f) continue;
            PointF tip(hit.x + std::cos(a2) * ln, hit.y + std::sin(a2) * ln);
            cv.line(hit, tip, 4.4f * k, iceD, 0.7f, false);
            cv.taper({ hit, tip }, 4.f * k, 1.f * k, ice, 0.95f, false);
        }
        if (h > 380.f) burst(cv, Mat::Ice, fx.color, hit, fx.seed + 21u, h - 380.f, 10, 420.f, 0.13f, 1.6f, 0.4f, feetB.y);
        burst(cv, Mat::Ice, fx.color, hit, fx.seed + 8u, h, 7, 420.f, 0.12f, 1.5f, 0.4f, feetB.y);
        cv.ring(hit, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(140, 200, 245), 0.75f * (1.f - v), 0.7f);
        for (int i = 0; i < 4; ++i) {
            float uu = clamp01((h - i * 40.f) / 550.f);
            PointF p(hit.x + srnd(fx.seed, i, 4) * 8.f * k, hit.y - uu * 12.f * k);
            cv.cloud(p, (4.f + 7.f * uu) * k, i + uu, i, rgb(225, 240, 252), 0.5f * bump(uu), false);
        }
        snowflake(cv, PointF(hit.x + perp.x * 10.f * k, hit.y - 8.f * k), 3.4f * k, h * 0.004f, fade * bump(clamp01(h / 500.f)));
        groundMark(cv, Mat::Ice, feetB, 11.f * k, clamp01(h / 120.f) * fade, fx.seed);
        cv.light(hit, rgb(160, 215, 255), (int)(3.f * (1.f - v)));
    }
}
