// Overdrive: acorde distorcido elétrico; frentes de onda em arco tremendo saem em cone, com raios estalando no meio
void fxMv_overdrive(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const float spreadA = 0.46f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 222, 60);
    const Color hot = rgb(255, 250, 200);
    const Color violet = rgb(160, 110, 255);
    const uint32_t frame = (uint32_t)(t / 45.f);

    // carga: brilho pulsando na saída, com faíscas
    if (t < 300.f) {
        float u = t / 300.f;
        cv.glow(sc.from, (8.f + 12.f * u) * k, yel, 0.45f + 0.3f * std::sin(t * 0.09f));
        cv.glow(sc.from, 4.f * k, hot, 0.9f);
        cv.sparks(sc.from, fx.seed + 3u, 5, t, 300.f, 0.1f, yel, 0.3f, 0.f);
    }
    // frentes de onda em arco, alternando amarelo e violeta (distorção)
    for (int w = 0; w < 4; ++w) {
        float a = t - 150.f - w * 120.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 560.f);
        if (u >= 1.f) continue;
        float r = L * easeOut(u);
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float ang = base - spreadA + 2.f * spreadA * i / 8.f;
            float jit = srnd(fx.seed + frame, w * 13 + i, 1) * 3.f * k;
            arc.emplace_back(sc.from.x + std::cos(ang) * (r + jit), sc.from.y + std::sin(ang) * (r + jit));
        }
        float al = (1.f - u) * 0.95f;
        cv.polyline(arc, 9.f * k, w % 2 ? violet : yel, al * 0.35f);
        cv.polyline(arc, 3.f * k, hot, al);
    }
    // raios piscando dentro do cone
    if (t > 150.f && t < 800.f) {
        float env = clamp01((t - 150.f) / 80.f) * clamp01((800.f - t) / 200.f);
        for (int i = 0; i < 3; ++i) {
            float reach = L * (0.55f + 0.45f * rnd(fx.seed + frame, i, 2));
            float side = srnd(fx.seed + frame, i, 3) * reach * 0.42f;
            PointF e(sc.from.x + dir.x * reach + perp.x * side, sc.from.y + dir.y * reach + perp.y * side);
            drawLightning(cv, jagged(sc.from, e, fx.seed + frame * 31u + i, 5.f * k, 6), i == 1 ? violet : yel, env * 0.85f, 0.35f);
        }
        cv.light(lerp(sc.from, sc.end, 0.5f), yel, (int)(4 * env));
    }
    // estalo no fim do alcance
    float h = t - 560.f;
    if (h > 0.f) {
        if (h < 80.f) cv.glow(sc.end, 22.f * k, yel, 0.6f * (1.f - h / 80.f));
        cv.sparks(sc.end, fx.seed + 9u, 10, h, 420.f, 0.14f, yel, 0.5f);
        groundMark(cv, Mat::Electric, PointF(sc.end.x, sc.end.y + 6.f * k), 12.f * k, 0.6f * clamp01((dur - t) / 300.f), fx.seed);
    }
}

// Parabolic Charge: uma antena em parábola acende sobre quem usa, um pulso elétrico corre pelo chão em volta e a energia volta em orbes até ele
void fxMv_parabolic_charge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color yel = rgb(255, 228, 70);
    const Color hot = rgb(255, 252, 215);
    const Color mint = rgb(140, 255, 170);
    const uint32_t frame = (uint32_t)(t / 50.f);
    const float fade = clamp01((dur - t) / 300.f);

    // parábola (prato) brilhando acima da cabeça
    float dish = clamp01(t / 250.f) * clamp01((900.f - t) / 200.f);
    if (dish > 0.f) {
        std::vector<PointF> pb;
        for (int i = 0; i <= 8; ++i) {
            float x = (i / 8.f * 2.f - 1.f);
            pb.emplace_back(sc.Atop.x + x * 12.f * k, sc.Atop.y - 10.f * k + x * x * 8.f * k);
        }
        cv.polyline(pb, 7.f * k, yel, 0.35f * dish);
        cv.polyline(pb, 2.6f * k, hot, 0.95f * dish);
        PointF focus(sc.Atop.x, sc.Atop.y - 6.f * k);
        cv.glow(focus, (5.f + 2.f * std::sin(t * 0.05f)) * k, yel, 0.9f * dish);
        cv.glow(focus, 2.f * k, WHITE, dish);
        cv.light(focus, yel, (int)(3 * dish));
    }
    // pulso: anel no chão que abre até o raio, com raios de quem usa até o anel
    float a = t - 280.f;
    if (a > 0.f && a < 520.f) {
        float u = clamp01(a / 480.f);
        float r = R * easeOut(u);
        cv.groundLight(feet, r, yel, 0.35f * (1.f - u));
        cv.ring(feet, r, 9.f * k, yel, 0.35f * (1.f - u), 0.5f, 0.04f, t * 0.02f);
        cv.ring(feet, r, 3.f * k, hot, 0.9f * (1.f - u), 0.5f, 0.04f, t * 0.02f);
        for (int i = 0; i < 5; ++i) {
            float ang = (i + rnd(fx.seed, i, 1) * 0.6f) / 5.f * 2.f * PI;
            PointF e(feet.x + std::cos(ang) * r, feet.y + std::sin(ang) * r * 0.5f);
            drawLightning(cv, jagged(sc.A, e, fx.seed + frame * 17u + i, 5.f * k, 6), yel, (1.f - u) * 0.8f, 0.35f);
        }
    }
    // dreno: orbes verdes-amarelos saem do anel e voltam em espiral até quem usa
    for (int i = 0; i < 12; ++i) {
        float start = 620.f + i * 40.f;
        float u = clamp01((t - start) / 460.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 4) * 2.f * PI;
        PointF p0(feet.x + std::cos(ang) * R, feet.y + std::sin(ang) * R * 0.5f - 6.f * k);
        float e = easeIn(u);
        PointF p = lerp(p0, sc.A, e);
        float sw = std::sin(u * PI) * 10.f * k * srnd(fx.seed, i, 5);
        p = PointF(p.x + sw, p.y - std::sin(u * PI) * 6.f * k);
        PointF back = lerp(p0, sc.A, easeIn(std::max(0.f, u - 0.12f)));
        cv.taper({ p, back }, 4.f * k, 0.6f * k, mint, 0.7f);
        cv.glow(p, 4.5f * k, mint, 0.85f);
        cv.glow(p, 1.8f * k, hot, 1.f);
    }
    // quem usa absorve: brilho e faíscas subindo
    float absorb = clamp01((t - 900.f) / 200.f) * fade;
    if (absorb > 0.f) {
        cv.glow(sc.A, 20.f * k, mint, 0.35f * absorb);
        cv.glow(sc.A, 9.f * k, yel, 0.4f * absorb);
        for (int i = 0; i < 5; ++i) {
            float u = std::fmod(t / 500.f + i / 5.f, 1.f);
            cv.glow(PointF(sc.A.x + srnd(fx.seed, i, 6) * 10.f * k, sc.A.y + 6.f * k - u * 22.f * k), 2.2f * k, mint, bump(u) * absorb);
        }
        cv.light(sc.A, mint, (int)(3 * absorb));
    }
}

// Rising Voltage: uma faísca corre pelo chão até o alvo, o chão dele vira um campo elétrico e raios sobem do solo atravessando o corpo
void fxMv_rising_voltage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color yel = rgb(255, 225, 60);
    const Color hot = rgb(255, 250, 205);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);

    // faísca rastejando pelo chão
    const float crawl = 320.f;
    if (t < crawl + 60.f) {
        auto at = [&](float ms) {
            float u = clamp01(ms / crawl);
            float wig = std::sin(u * 18.f) * 3.f * k;
            return PointF(feetA.x + d.x * u + perp.x * wig, feetA.y + d.y * u + perp.y * wig);
        };
        float tt = std::min(t, crawl);
        float fade = clamp01(1.f - (t - crawl) / 60.f);
        cv.taper(trailPath(at, tt, 14.f, 8), 6.f * k, 1.f * k, yel, 0.8f * fade);
        PointF p = at(tt);
        cv.glow(p, 6.f * k, yel, 0.8f * fade);
        cv.glow(p, 2.4f * k, hot, fade);
        cv.light(p, yel, 2);
    }
    // campo elétrico no chão do alvo
    float field = clamp01((t - crawl + 40.f) / 150.f) * clamp01((dur - t) / 300.f);
    if (field > 0.f) {
        float rr = 20.f * k;
        cv.groundLight(feetB, rr * 1.2f, yel, 0.4f * field);
        cv.ring(feetB, rr, 2.6f * k, yel, 0.8f * field, 0.42f, 0.06f, t * 0.03f);
        cv.ring(feetB, rr * 0.6f, 2.f * k, hot, 0.5f * field, 0.42f, 0.08f, -t * 0.03f);
        for (int i = 0; i < 4; ++i) {
            float a1 = rnd(fx.seed + frame, i, 2) * 2.f * PI, a2 = a1 + 0.8f + rnd(fx.seed + frame, i, 3);
            PointF p1(feetB.x + std::cos(a1) * rr, feetB.y + std::sin(a1) * rr * 0.42f);
            PointF p2(feetB.x + std::cos(a2) * rr * 0.5f, feetB.y + std::sin(a2) * rr * 0.21f);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame * 7u + i, 2.5f * k, 4), yel, 0.7f * field, 0.25f);
        }
    }
    // raios subindo do chão através do corpo
    float rise = t - crawl - 140.f;
    if (rise > 0.f && rise < 520.f) {
        float env = clamp01(rise / 60.f) * clamp01((520.f - rise) / 220.f);
        float topY = sc.B.y - sc.halfB - 18.f * k;
        float reach = easeOut(clamp01(rise / 140.f));
        for (int i = 0; i < 3; ++i) {
            float x0 = feetB.x + (i - 1) * 9.f * k + srnd(fx.seed + frame, i, 4) * 3.f * k;
            PointF g(x0, feetB.y);
            PointF top(x0 + srnd(fx.seed, i, 5) * 6.f * k, feetB.y + (topY - feetB.y) * reach);
            drawLightning(cv, jagged(g, top, fx.seed + frame * 23u + i, 4.f * k, 7), yel, env, 0.5f);
        }
        cv.glow(sc.B, 26.f * k, yel, 0.4f * env);
        if (rise < 70.f) cv.glow(sc.B, 16.f * k, hot, 0.8f * (1.f - rise / 70.f));
        cv.light(sc.B, yel, (int)(6 * env));
        cv.sparks(PointF(sc.B.x, topY + 10.f * k), fx.seed + 11u, 10, rise, 450.f, 0.13f, yel, 0.8f);
    }
    if (rise > 0.f) groundMark(cv, Mat::Electric, feetB, 14.f * k, 0.7f * clamp01((dur - t) / 300.f), fx.seed);
}

// Shock Wave: pulso elétrico rapidíssimo em linha, com anéis de choque viajando por ele até o fim
void fxMv_shock_wave(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color yel = rgb(255, 228, 70);
    const Color hot = rgb(255, 250, 205);
    const uint32_t frame = (uint32_t)(t / 40.f);

    float head = easeOut(clamp01(t / 200.f));
    float env = clamp01((dur - 200.f - t) / 300.f);
    PointF tip = lerp(sc.from, sc.end, head);
    if (env > 0.f) {
        drawLightning(cv, jagged(sc.from, tip, fx.seed + frame * 13u, 6.f * k, 10), yel, env, 0.6f);
        drawLightning(cv, jagged(sc.from, tip, fx.seed + frame * 13u + 5u, 9.f * k, 8), yel, env * 0.5f, 0.3f);
        cv.glow(sc.from, 10.f * k, yel, 0.6f * env);
        cv.light(lerp(sc.from, tip, 0.5f), yel, (int)(5 * env));
    }
    // anéis de choque perpendiculares à linha
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((t - 60.f - i * 100.f) / 330.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF c = lerp(sc.from, sc.end, easeOut(u));
        float r = (7.f + 7.f * u) * k;
        std::vector<PointF> el;
        for (int j = 0; j <= 10; ++j) {
            float a = j / 10.f * 2.f * PI;
            el.emplace_back(c.x + perp.x * std::cos(a) * r + dir.x * std::sin(a) * r * 0.35f,
                            c.y + perp.y * std::cos(a) * r + dir.y * std::sin(a) * r * 0.35f);
        }
        cv.polyline(el, 6.f * k, yel, 0.35f * (1.f - u));
        cv.polyline(el, 2.6f * k, hot, 0.9f * (1.f - u));
    }
    // choque no fim
    float h = t - 200.f;
    if (h > 0.f) {
        if (h < 70.f) cv.glow(sc.end, 20.f * k, hot, 0.7f * (1.f - h / 70.f));
        cv.ring(sc.end, (6.f + 20.f * easeOut(clamp01(h / 350.f))) * k, 2.6f * k, yel, 0.8f * (1.f - clamp01(h / 350.f)), 0.6f);
        cv.sparks(sc.end, fx.seed + 4u, 9, h, 400.f, 0.13f, yel, 0.5f);
    }
}

// Spark: quem usa estala de eletricidade e dá um tranco rápido; no alvo, clarão, faíscas e pequenos arcos que ficam presos ao corpo
void fxMv_spark(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 222, 55);
    const Color hot = rgb(255, 250, 205);
    const uint32_t frame = (uint32_t)(t / 50.f);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);

    // carga em quem usa
    if (t < 260.f) {
        float env = clamp01(t / 80.f);
        cv.glow(sc.A, 12.f * k, yel, 0.35f * env);
        for (int i = 0; i < 3; ++i) {
            float a1 = rnd(fx.seed + frame, i, 1) * 2.f * PI;
            PointF p1(sc.A.x + std::cos(a1) * 9.f * k, sc.A.y + std::sin(a1) * 9.f * k);
            PointF p2(sc.A.x + std::cos(a1 + 1.2f) * 9.f * k, sc.A.y + std::sin(a1 + 1.2f) * 9.f * k);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame * 5u + i, 3.f * k, 4), yel, env * 0.8f, 0.3f);
        }
    }
    // tranco: risco elétrico até o alvo
    if (t > 180.f && t < 420.f) {
        float u = clamp01((t - 180.f) / 120.f);
        float fade = clamp01((420.f - t) / 120.f);
        PointF front = lerp(sc.A, sc.B, 0.85f * u);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, 10.f * k, 2.f * k, yel, 0.6f * fade);
        drawLightning(cv, jagged(sc.A, front, fx.seed + frame * 3u, 3.f * k, 5), yel, 0.8f * fade, 0.35f);
    }
    // impacto
    float h = t - 300.f;
    if (h > 0.f) {
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
        if (h < 70.f) {
            cv.glow(hit, 18.f * k, yel, 0.7f * (1.f - h / 70.f));
            cv.glow(hit, 7.f * k, hot, 1.f - h / 70.f);
        }
        cv.sparks(hit, fx.seed + 7u, 10, h, 380.f, 0.12f, yel, 0.45f);
        cv.light(hit, yel, (int)(4 * clamp01(1.f - h / 300.f)));
        // arcos presos ao corpo (lentidão)
        FxCanvas& bd = *sc.body;
        float bk = bd.k();
        float stick = clamp01((h - 60.f) / 100.f) * clamp01((dur - t) / 250.f);
        if (stick > 0.f && (frame % 3u) != 0u) {
            for (int i = 0; i < 2; ++i) {
                float a1 = rnd(fx.seed + frame, i, 8) * 2.f * PI;
                PointF p1(sc.B.x + std::cos(a1) * 9.f * bk, sc.B.y + std::sin(a1) * 11.f * bk);
                PointF p2(sc.B.x + std::cos(a1 + 1.4f) * 8.f * bk, sc.B.y + std::sin(a1 + 1.4f) * 10.f * bk);
                drawLightning(bd, jagged(p1, p2, fx.seed + frame * 9u + i, 2.5f * bk, 4), yel, 0.75f * stick, 0.25f);
            }
        }
    }
}

// Supercell Slam: nuvem de tempestade se forma sobre o alvo, quem usa salta num arco elétrico e desce com um raio gigante e onda de choque no chão
void fxMv_supercell_slam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color yel = rgb(255, 225, 60);
    const Color hot = rgb(255, 250, 210);
    const Color storm = rgb(70, 72, 92);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const PointF cloudC(sc.B.x, sc.B.y - sc.halfB - 34.f * k);
    const float slam = 560.f;

    // nuvem de tempestade
    float cl = clamp01(t / 300.f) * clamp01((dur - t) / 400.f);
    for (int i = 0; i < 6; ++i) {
        PointF p(cloudC.x + srnd(fx.seed, i, 1) * 18.f * k, cloudC.y + srnd(fx.seed, i, 2) * 5.f * k);
        cv.cloud(p, (10.f + 4.f * rnd(fx.seed, i, 3)) * k * (0.6f + 0.4f * cl), i + t * 0.0008f, i, storm, 0.75f * cl, false);
    }
    // relâmpagos dentro da nuvem
    if (cl > 0.f && (frame % 4u) == 1u) cv.glow(cloudC, 20.f * k, yel, 0.35f * cl);

    // salto: arco elétrico de quem usa até o alto e descendo no alvo
    if (t < slam + 40.f) {
        PointF peak(lerp(sc.A, sc.B, 0.5f).x, std::min(sc.A.y, cloudC.y) - 4.f * k);
        auto at = [&](float ms) {
            float u = clamp01(ms / slam);
            float e = u * u * (3.f - 2.f * u);
            PointF ab = lerp(sc.A, peak, e), bc = lerp(peak, sc.B, e);
            return lerp(ab, bc, e);
        };
        float tt = std::min(t, slam);
        PointF p = at(tt);
        comet(cv, trailPath(at, tt, 18.f, 9), 14.f * k, yel, mix(yel, WHITE, 0.4f), hot, 0.9f);
        cv.glow(p, 12.f * k, yel, 0.6f);
        cv.glow(p, 5.f * k, hot, 1.f);
        cv.light(p, yel, 3);
    }
    // choque: raio gigante da nuvem até o chão, anel de choque e terra voando
    float h = t - slam;
    if (h > 0.f) {
        float env = clamp01(1.f - h / 380.f);
        if (env > 0.f) {
            drawLightning(cv, jagged(cloudC, feetB, fx.seed + frame * 29u, 8.f * k, 10), yel, env, 1.f);
            drawLightning(cv, jagged(cloudC, PointF(feetB.x + 14.f * k, feetB.y), fx.seed + frame * 29u + 3u, 6.f * k, 8), yel, env * 0.5f, 0.4f);
        }
        if (h < 90.f) {
            cv.glow(sc.B, 40.f * k, hot, 0.7f * (1.f - h / 90.f));
            cv.glow(sc.B, 16.f * k, WHITE, 1.f - h / 90.f);
        }
        float v = clamp01(h / 520.f);
        cv.ring(feetB, (8.f + 44.f * easeOut(v)) * k, 3.4f * k * (1.f - v) + 0.8f * k, yel, 0.9f * (1.f - v), 0.45f);
        cv.ring(feetB, (6.f + 30.f * easeOut(v)) * k, 2.5f * k, hot, 0.7f * (1.f - v), 0.45f);
        cv.groundLight(feetB, 40.f * k, yel, 0.5f * env);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - (i % 2) * 40.f) / 700.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 26.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 12.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (6.f + 9.f * u) * k, i + u, i, rgb(150, 140, 125), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, h, 8, 600.f, 0.11f, 2.f, 0.7f, feetB.y);
        cv.sparks(sc.B, fx.seed + 8u, 12, h, 500.f, 0.16f, yel, 0.6f);
        scorch(cv, feetB, 18.f * k, clamp01(h / 80.f) * clamp01((dur - t) / 350.f), fx.seed);
        cv.light(sc.B, yel, (int)(9 * env));
    }
}

// Thunder Fang: arcadas de presas elétricas (de cima e de baixo) fecham no alvo numa mordida que estala
void fxMv_thunder_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 222, 55);
    const Color edge = rgb(150, 105, 20);
    const Color hot = rgb(255, 250, 210);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const float bite = 260.f;

    float open = t < bite ? 1.f - easeIn(t / bite) : clamp01((t - bite - 180.f) / 250.f);
    float vis = clamp01(t / 90.f) * clamp01((bite + 450.f - t) / 200.f);
    float gap = 4.f * k + open * 14.f * k;
    // presas: elipses alongadas com contorno escuro e brilho elétrico
    auto fang = [&](float x, float y, float dirY, float sz) {
        PointF c(x, y + dirY * 5.f * k * sz);
        cv.disc(c, 3.4f * k * sz, 8.f * k * sz, 0.f, edge, 0.85f * vis);
        cv.disc(c, 2.5f * k * sz, 7.f * k * sz, 0.f, hot, vis);
        cv.glow(PointF(c.x, c.y + dirY * 5.f * k * sz), 4.f * k * sz, yel, 0.7f * vis);
    };
    if (vis > 0.f) {
        for (int i = 0; i < 3; ++i) {
            float x = sc.B.x + (i - 1) * 9.f * k;
            float curve = (i == 1 ? 0.f : 2.5f * k);
            float sz = i == 1 ? 0.8f : 1.f;
            fang(x, sc.B.y - gap - 10.f * k + curve, 1.f, sz);
            fang(x + 4.5f * k, sc.B.y + gap + 10.f * k - curve, -1.f, sz * 0.9f);
        }
        // arcos ligando as presas
        for (int i = 0; i < 2; ++i) {
            PointF p1(sc.B.x + (i * 2 - 1) * 9.f * k, sc.B.y - gap);
            PointF p2(sc.B.x + (i * 2 - 1) * 9.f * k + 4.f * k, sc.B.y + gap);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame * 11u + i, 3.f * k, 4), yel, 0.8f * vis, 0.3f);
        }
    }
    // mordida
    float h = t - bite;
    if (h > 0.f) {
        if (h < 70.f) {
            cv.glow(sc.B, 22.f * k, yel, 0.7f * (1.f - h / 70.f));
            cv.glow(sc.B, 8.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.sparks(sc.B, fx.seed + 3u, 12, h, 400.f, 0.12f, yel, 0.4f);
        float stick = clamp01((dur - t) / 250.f);
        if ((frame % 3u) != 0u) {
            for (int i = 0; i < 2; ++i) {
                float a1 = rnd(fx.seed + frame, i, 5) * 2.f * PI;
                PointF p1(sc.B.x + std::cos(a1) * 12.f * k, sc.B.y + std::sin(a1) * 12.f * k);
                drawLightning(cv, jagged(sc.B, p1, fx.seed + frame * 7u + i, 3.f * k, 4), yel, 0.6f * stick, 0.28f);
            }
        }
        cv.light(sc.B, yel, (int)(5 * clamp01(1.f - h / 350.f)));
    }
}

// Thunder Punch: punho amarelo envolto em raios voa até o alvo, soco com clarão, raios para todo lado e anel de choque
void fxMv_thunder_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 215, 60);
    const Color edge = rgb(140, 95, 15);
    const Color hot = rgb(255, 250, 210);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const float hitT = 300.f;
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.45f, sc.B.y - dir.y * sc.halfB * 0.35f);

    // punho: carrega perto de quem usa e dispara até o alvo
    float fv = clamp01(t / 80.f) * clamp01((hitT + 120.f - t) / 120.f);
    if (fv > 0.f) {
        float u = easeIn(clamp01((t - 100.f) / (hitT - 100.f)));
        PointF start(sc.A.x + dir.x * 10.f * k, sc.A.y + dir.y * 10.f * k);
        PointF c = lerp(start, hit, u);
        if (u > 0.f) cv.taper({ c, lerp(start, c, 0.4f), start }, 12.f * k, 2.f * k, yel, 0.45f * fv);
        cv.glow(c, 16.f * k, yel, 0.45f * fv);
        cv.disc(c, 8.f * k, 7.f * k, ang, edge, 0.9f * fv);
        cv.disc(c, 7.f * k, 6.f * k, ang, yel, fv);
        for (int i = 0; i < 4; ++i) {
            float s = (i - 1.5f) * 3.2f * k;
            PointF kn(c.x + dir.x * 5.5f * k + perp.x * s, c.y + dir.y * 5.5f * k + perp.y * s);
            cv.disc(kn, 2.2f * k, 1.9f * k, ang, hot, fv);
        }
        for (int i = 0; i < 2; ++i) {
            float a1 = rnd(fx.seed + frame, i, 1) * 2.f * PI;
            PointF p2(c.x + std::cos(a1) * 13.f * k, c.y + std::sin(a1) * 13.f * k);
            drawLightning(cv, jagged(c, p2, fx.seed + frame * 3u + i, 2.5f * k, 4), yel, 0.8f * fv, 0.3f);
        }
        cv.light(c, yel, 3);
    }
    // soco
    float h = t - hitT;
    if (h > 0.f) {
        float v = clamp01(h / 420.f);
        if (h < 80.f) {
            cv.glow(hit, 26.f * k, yel, 0.7f * (1.f - h / 80.f));
            cv.glow(hit, 9.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(hit, (6.f + 24.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.6f * k, yel, 0.85f * (1.f - v), 0.6f);
        float env = clamp01(1.f - h / 300.f);
        if (env > 0.f) {
            for (int i = 0; i < 5; ++i) {
                float a = i / 5.f * 2.f * PI + rnd(fx.seed, i, 4);
                float r = (14.f + 12.f * rnd(fx.seed + frame, i, 5)) * k;
                PointF e(hit.x + std::cos(a) * r, hit.y + std::sin(a) * r);
                drawLightning(cv, jagged(hit, e, fx.seed + frame * 13u + i, 3.f * k, 5), yel, env, 0.4f);
            }
        }
        cv.sparks(hit, fx.seed + 6u, 10, h, 420.f, 0.13f, yel, 0.4f);
        cv.light(hit, yel, (int)(6 * env));
        // estalos residuais (lentidão)
        float stick = clamp01((h - 250.f) / 100.f) * clamp01((dur - t) / 250.f);
        if (stick > 0.f && (frame % 3u) == 0u) {
            float a1 = rnd(fx.seed + frame, 0, 9) * 2.f * PI;
            PointF p1(sc.B.x + std::cos(a1) * 10.f * k, sc.B.y + std::sin(a1) * 10.f * k);
            PointF p2(sc.B.x + std::cos(a1 + 1.5f) * 10.f * k, sc.B.y + std::sin(a1 + 1.5f) * 10.f * k);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame, 2.5f * k, 4), yel, 0.7f * stick, 0.25f);
        }
    }
}

// Thunder Wave: ondulações elétricas fracas viajam até o alvo e prendem anéis tremendo em volta dele (paralisia)
void fxMv_thunder_wave(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 228, 80);
    const Color hot = rgb(255, 250, 215);
    const uint32_t frame = (uint32_t)(t / 50.f);
    const float travel = 420.f;

    // ondas que saem de quem usa e vão crescendo rumo ao alvo
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((t - i * 90.f) / travel);
        if (u <= 0.f || u >= 1.f) continue;
        PointF c = lerp(sc.A, sc.B, u);
        float r = (5.f + 8.f * u) * k;
        cv.ring(c, r, 2.6f * k, yel, 0.8f * bump(u), 0.8f, 0.12f, t * 0.04f + i);
        cv.glow(c, r * 0.6f, yel, 0.2f * bump(u));
    }
    // paralisia: anéis em volta do corpo do alvo, em alturas diferentes, tremendo
    float h = t - travel;
    if (h > 0.f) {
        FxCanvas& bd = *sc.body;
        float bk = bd.k() * 1.2f;
        float env = clamp01(h / 120.f) * clamp01((dur - t) / 300.f);
        if (h < 70.f) cv.glow(sc.B, 18.f * k, yel, 0.6f * (1.f - h / 70.f));
        for (int i = 0; i < 3; ++i) {
            float y = sc.B.y + (i - 1) * sc.halfB * 0.55f;
            float flick = (frame + i) % 4u == 0u ? 0.4f : 1.f;
            bd.ring(PointF(sc.B.x, y), (i == 1 ? 12.f : 10.f) * bk, 2.6f * bk, yel, 0.8f * env * flick, 0.35f, 0.15f, t * 0.05f + i * 2.f);
            bd.ring(PointF(sc.B.x, y), (i == 1 ? 12.f : 10.f) * bk, 1.f * bk, hot, 0.7f * env * flick, 0.35f, 0.15f, t * 0.05f + i * 2.f);
        }
        if ((frame % 2u) == 0u) {
            float a1 = rnd(fx.seed + frame, 0, 3) * 2.f * PI;
            PointF p1(sc.B.x + std::cos(a1) * 11.f * bk, sc.B.y + std::sin(a1) * 12.f * bk);
            drawLightning(bd, jagged(sc.B, p1, fx.seed + frame * 7u, 2.5f * bk, 4), yel, 0.6f * env, 0.25f);
        }
        cv.light(sc.B, yel, (int)(3 * env));
    }
}

// Volt Switch: bola elétrica voa até o alvo, estoura e um risco de energia volta correndo até quem usa (troca)
void fxMv_volt_switch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const Color yel = rgb(255, 225, 60);
    const Color hot = rgb(255, 250, 210);
    const Color cyan = rgb(120, 220, 255);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const float go = 320.f, back0 = 420.f, back = 260.f;

    // ida: esfera com arcos girando
    if (t < go) {
        auto at = [&](float ms) {
            float u = clamp01(ms / go);
            PointF p = lerp(sc.A, sc.B, u);
            p.y -= std::sin(u * PI) * 10.f * k;
            return p;
        };
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 8), 12.f * k, yel, mix(yel, WHITE, 0.4f), hot, 0.9f);
        cv.glow(p, 13.f * k, yel, 0.5f);
        cv.disc(p, 6.f * k, 6.f * k, 0.f, yel, 0.9f, true);
        cv.glow(p, 3.f * k, WHITE, 1.f);
        for (int i = 0; i < 3; ++i) {
            float a1 = t * 0.02f + i * 2.1f;
            PointF p1(p.x + std::cos(a1) * 9.f * k, p.y + std::sin(a1) * 9.f * k);
            PointF p2(p.x + std::cos(a1 + 1.3f) * 9.f * k, p.y + std::sin(a1 + 1.3f) * 9.f * k);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame * 3u + i, 2.5f * k, 3), yel, 0.8f, 0.25f);
        }
        cv.light(p, yel, 3);
    }
    // estouro no alvo
    float h = t - go;
    if (h > 0.f) {
        float v = clamp01(h / 380.f);
        if (h < 70.f) cv.glow(sc.B, 24.f * k, hot, 0.8f * (1.f - h / 70.f));
        cv.ring(sc.B, (6.f + 22.f * easeOut(v)) * k, 2.6f * k, yel, 0.85f * (1.f - v), 0.7f);
        cv.sparks(sc.B, fx.seed + 2u, 10, h, 400.f, 0.13f, yel, 0.4f);
        cv.light(sc.B, yel, (int)(5 * (1.f - v)));
    }
    // volta: risco azul-amarelo correndo do alvo até quem usa
    float b = t - back0;
    if (b > 0.f && b < back + 160.f) {
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / back));
            PointF p = lerp(sc.B, sc.A, u);
            p.y += std::sin(u * PI) * 8.f * k;
            return p;
        };
        float bb = std::min(b, back);
        float fade = clamp01(1.f - (b - back) / 160.f);
        PointF p = at(bb);
        comet(cv, trailPath(at, bb, 12.f, 9), 9.f * k, cyan, yel, hot, 0.85f * fade);
        cv.glow(p, 6.f * k, hot, fade);
    }
    // chegada: quem usa pisca (troca)
    float r = t - back0 - back;
    if (r > 0.f) {
        float v = clamp01(r / 350.f) ;
        cv.glow(sc.A, 22.f * k, cyan, 0.5f * (1.f - v) * clamp01((dur - t) / 200.f));
        cv.ring(sc.A, (6.f + 18.f * easeOut(v)) * k, 2.6f * k, yel, 0.8f * (1.f - v), 0.9f);
        cv.light(sc.A, cyan, (int)(4 * (1.f - v)));
    }
}

// Volt Tackle: quem usa acumula raios e dispara num cometa elétrico enorme; explosão de raios no alvo e um estalo de volta em quem usa (recuo)
void fxMv_volt_tackle(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color yel = rgb(255, 222, 50);
    const Color hot = rgb(255, 250, 210);
    const uint32_t frame = (uint32_t)(t / 40.f);
    const float charge = 300.f, dash = 130.f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);

    // carga: raios em volta de quem usa
    if (t < charge + 60.f) {
        float env = clamp01(t / 120.f) * clamp01((charge + 60.f - t) / 60.f);
        cv.glow(sc.A, (12.f + 6.f * (t / charge)) * k, yel, 0.45f * env);
        for (int i = 0; i < 4; ++i) {
            float a1 = rnd(fx.seed + frame, i, 1) * 2.f * PI;
            PointF e(sc.A.x + std::cos(a1) * 16.f * k, sc.A.y + std::sin(a1) * 16.f * k);
            drawLightning(cv, jagged(sc.A, e, fx.seed + frame * 7u + i, 3.f * k, 4), yel, env * 0.9f, 0.35f);
        }
        cv.light(sc.A, yel, (int)(4 * env));
    }
    // investida: cometa gordo de quem usa até o alvo
    float a = t - charge;
    if (a > 0.f && a < dash + 180.f) {
        float head = clamp01(a / dash);
        float fade = clamp01(1.f - (a - dash) / 180.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        std::vector<PointF> trail = { front, lerp(sc.A, front, 0.66f), lerp(sc.A, front, 0.33f), sc.A };
        comet(cv, trail, 26.f * k, yel, mix(yel, WHITE, 0.4f), hot, fade);
        drawLightning(cv, jagged(sc.A, front, fx.seed + frame * 19u, 6.f * k, 7), yel, fade, 0.5f);
        cv.light(front, yel, (int)(5 * fade));
    }
    // choque
    float h = t - charge - dash;
    if (h > 0.f) {
        float v = clamp01(h / 500.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
        if (h < 90.f) {
            cv.glow(hit, 36.f * k, yel, 0.7f * (1.f - h / 90.f));
            cv.glow(hit, 12.f * k, WHITE, 1.f - h / 90.f);
        }
        cv.ring(hit, (8.f + 34.f * easeOut(v)) * k, 3.2f * k * (1.f - v) + 0.6f * k, yel, 0.9f * (1.f - v), 0.6f);
        float env = clamp01(1.f - h / 360.f);
        if (env > 0.f) {
            for (int i = 0; i < 6; ++i) {
                float an = i / 6.f * 2.f * PI + rnd(fx.seed, i, 2);
                float r = (18.f + 14.f * rnd(fx.seed + frame, i, 3)) * k;
                PointF e(hit.x + std::cos(an) * r, hit.y + std::sin(an) * r * 0.8f);
                drawLightning(cv, jagged(hit, e, fx.seed + frame * 23u + i, 4.f * k, 5), yel, env, 0.45f);
            }
        }
        cv.sparks(hit, fx.seed + 4u, 14, h, 500.f, 0.16f, yel, 0.5f);
        groundMark(cv, Mat::Electric, feetB, 16.f * k, clamp01(h / 80.f) * clamp01((dur - t) / 300.f), fx.seed);
        cv.light(hit, yel, (int)(8 * env));
        // recuo: estalo em quem usa
        float rc = h - 120.f;
        if (rc > 0.f && rc < 260.f && (frame % 2u) == 0u) {
            float a1 = rnd(fx.seed + frame, 0, 6) * 2.f * PI;
            PointF e(sc.A.x + std::cos(a1) * 12.f * k, sc.A.y + std::sin(a1) * 12.f * k);
            drawLightning(cv, jagged(sc.A, e, fx.seed + frame * 3u, 3.f * k, 4), yel, 0.7f * (1.f - rc / 260.f), 0.3f);
        }
    }
}

// Wild Charge: quem usa fica dentro de uma bolha de eletricidade crepitante, avança rolando e a bolha arrebenta no alvo em arcos
void fxMv_wild_charge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color yel = rgb(255, 225, 60);
    const Color blue = rgb(110, 170, 255);
    const Color hot = rgb(255, 250, 210);
    const uint32_t frame = (uint32_t)(t / 45.f);
    const float wrap = 280.f, dash = 160.f;
    const float R = std::max(sc.halfA, 12.f * k) * 1.15f;

    // bolha: aparece em quem usa, depois vai junto até o alvo
    float bv = clamp01(t / 150.f) * clamp01((wrap + dash + 60.f - t) / 60.f);
    if (bv > 0.f) {
        float u = easeIn(clamp01((t - wrap) / dash));
        PointF c = lerp(sc.A, sc.B, u * 0.8f);
        cv.glow(c, R * 1.2f, yel, 0.25f * bv);
        cv.ring(c, R, 7.f * k, yel, 0.3f * bv, 1.f, 0.07f, t * 0.05f);
        cv.ring(c, R, 2.6f * k, hot, 0.85f * bv, 1.f, 0.07f, t * 0.05f);
        cv.ring(c, R * 0.85f, 2.f * k, blue, 0.6f * bv, 1.f, 0.1f, -t * 0.04f);
        for (int i = 0; i < 3; ++i) {
            float a1 = rnd(fx.seed + frame, i, 1) * 2.f * PI, a2 = a1 + PI * (0.6f + 0.5f * rnd(fx.seed + frame, i, 2));
            PointF p1(c.x + std::cos(a1) * R, c.y + std::sin(a1) * R), p2(c.x + std::cos(a2) * R, c.y + std::sin(a2) * R);
            drawLightning(cv, jagged(p1, p2, fx.seed + frame * 11u + i, 4.f * k, 5), i == 0 ? blue : yel, 0.85f * bv, 0.35f);
        }
        if (u > 0.f) {
            for (int i = 0; i < 3; ++i) {
                PointF g = lerp(feetA, feetB, u * 0.8f * (i + 1) / 3.f);
                cv.cloud(PointF(g.x, g.y - 3.f * k), (5.f + 2.f * i) * k, i + t * 0.01f, i, rgb(196, 186, 166), 0.35f * bv, false);
            }
        }
        cv.light(c, yel, (int)(4 * bv));
    }
    // bolha arrebenta no alvo
    float h = t - wrap - dash;
    if (h > 0.f) {
        float v = clamp01(h / 450.f);
        if (h < 80.f) {
            cv.glow(sc.B, 30.f * k, yel, 0.7f * (1.f - h / 80.f));
            cv.glow(sc.B, 10.f * k, WHITE, 1.f - h / 80.f);
        }
        float rr = R + 26.f * k * easeOut(v);
        cv.ring(sc.B, rr, 2.8f * k, yel, 0.8f * (1.f - v), 0.8f, 0.1f, t * 0.06f);
        cv.ring(sc.B, rr * 0.8f, 2.f * k, blue, 0.6f * (1.f - v), 0.8f, 0.12f, -t * 0.05f);
        float env = clamp01(1.f - h / 300.f);
        if (env > 0.f) {
            for (int i = 0; i < 4; ++i) {
                float a1 = i / 4.f * 2.f * PI + rnd(fx.seed + frame, i, 4);
                PointF e(sc.B.x + std::cos(a1) * rr, sc.B.y + std::sin(a1) * rr * 0.8f);
                drawLightning(cv, jagged(sc.B, e, fx.seed + frame * 5u + i, 4.f * k, 5), yel, env, 0.4f);
            }
        }
        cv.sparks(sc.B, fx.seed + 6u, 12, h, 450.f, 0.14f, yel, 0.45f);
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, h, 5, 500.f, 0.08f, 1.5f, 0.6f, feetB.y);
        groundMark(cv, Mat::Electric, feetB, 13.f * k, clamp01((dur - t) / 300.f), fx.seed);
        cv.light(sc.B, yel, (int)(6 * env));
    }
}

// Alluring Voice: canto encantador; fitas rosadas em ondas senoidais escorrem pelo cone com ecos em arco e brilhos piscando
void fxMv_alluring_voice(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const Color pink = rgb(255, 120, 190);
    const Color lilac = rgb(200, 140, 255);
    const Color cream = rgb(255, 225, 240);
    const float env = clamp01(t / 150.f) * clamp01((dur - t) / 350.f);

    // boca de quem canta brilha
    cv.glow(sc.from, (7.f + 2.f * std::sin(t * 0.03f)) * k, pink, 0.55f * env);
    // três fitas senoidais (uma para o centro, duas abrindo)
    for (int r = 0; r < 3; ++r) {
        float off = (r - 1) * 0.32f;
        float reach = L * easeOut(clamp01(t / 500.f));
        std::vector<PointF> pts;
        for (int i = 0; i <= 10; ++i) {
            float s = i / 10.f * reach;
            float a = base + off * (s / L);
            float wave = std::sin(s / (9.f * k) - t * 0.012f + r * 1.7f) * (2.f + 6.f * s / L) * k;
            pts.emplace_back(sc.from.x + std::cos(a) * s - std::sin(a) * wave, sc.from.y + std::sin(a) * s + std::cos(a) * wave);
        }
        std::vector<PointF> rev(pts.rbegin(), pts.rend());
        cv.taper(rev, 7.f * k, 2.5f * k, r == 1 ? pink : lilac, 0.75f * env);
        cv.polyline(pts, 2.5f * k, cream, 0.45f * env);
    }
    // ecos em arco que vão abrindo
    for (int w = 0; w < 3; ++w) {
        float u = std::fmod(t / 520.f + w / 3.f, 1.f);
        if (t < w * 170.f) continue;
        std::vector<PointF> arc;
        float rr = L * u;
        for (int i = 0; i <= 6; ++i) {
            float a = base - 0.46f + 0.92f * i / 6.f;
            arc.emplace_back(sc.from.x + std::cos(a) * rr, sc.from.y + std::sin(a) * rr);
        }
        cv.polyline(arc, 3.f * k, pink, 0.5f * bump(u) * env);
    }
    // brilhos piscando no caminho
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t / 700.f + rnd(fx.seed, i, 1), 1.f);
        float s = L * (0.2f + 0.8f * rnd(fx.seed, i, 2));
        float side = srnd(fx.seed, i, 3) * s * 0.4f;
        PointF p(sc.from.x + dir.x * s + perp.x * side, sc.from.y + dir.y * s + perp.y * side - u * 6.f * k);
        float a = bump(u) * env;
        cv.line(PointF(p.x - 4.f * k, p.y), PointF(p.x + 4.f * k, p.y), 2.5f * k, pink, a);
        cv.line(PointF(p.x, p.y - 4.f * k), PointF(p.x, p.y + 4.f * k), 2.5f * k, pink, a);
        cv.glow(p, 2.f * k, cream, a);
    }
    cv.light(lerp(sc.from, sc.end, 0.5f), pink, (int)(3 * env));
}

// Aromatic Mist: névoa perfumada rosa gira em volta de quem usa, com pétalas subindo em espiral e brilhinhos
void fxMv_aromatic_mist(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float k = sf.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color pink = rgb(255, 150, 205);
    const Color rose = rgb(235, 90, 150);
    const Color cream = rgb(255, 230, 240);
    const float env = clamp01(t / 300.f) * clamp01((dur - t) / 450.f);

    // névoa em anel girando
    for (int i = 0; i < 8; ++i) {
        float a = i / 8.f * 2.f * PI + t * 0.0018f;
        float r = (16.f + 3.f * std::sin(t * 0.004f + i)) * k;
        PointF p(sc.A.x + std::cos(a) * r, sc.A.y + 4.f * k + std::sin(a) * r * 0.45f - std::fmod(t * 0.01f + i * 3.f, 8.f) * k * 0.5f);
        sf.cloud(p, (8.f + 2.f * rnd(fx.seed, i, 1)) * k, a, i, pink, 0.4f * env, false);
    }
    sf.glow(sc.A, 22.f * k, pink, 0.2f * env);
    sf.groundLight(feet, 20.f * k, pink, 0.3f * env);
    // pétalas subindo em espiral
    for (int i = 0; i < 9; ++i) {
        float u = std::fmod(t / 1100.f + rnd(fx.seed, i, 2), 1.f);
        float a = rnd(fx.seed, i, 3) * 2.f * PI + u * 5.f;
        float r = (8.f + 10.f * u) * k;
        PointF p(sc.A.x + std::cos(a) * r, feet.y - u * (sc.halfA * 2.f + 14.f * k) + std::sin(a) * r * 0.35f);
        float al = bump(u) * env;
        float rot = t * 0.006f + i;
        sf.disc(p, 3.2f * k, 1.8f * k, rot, rose, 0.9f * al);
        sf.disc(p, 2.2f * k, 1.1f * k, rot, pink, al);
    }
    // brilhinhos
    for (int i = 0; i < 5; ++i) {
        float u = std::fmod(t / 600.f + i / 5.f, 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 4) * 16.f * k, sc.A.y + srnd(fx.seed, i, 5) * 12.f * k - u * 8.f * k);
        sf.glow(p, 2.2f * k, cream, bump(u) * env);
    }
    cv.light(sc.A, pink, (int)(3 * env));
}

// Dazzling Gleam: clarão súbito e feixes de luz em leque com reflexos de prisma; estrelinhas de brilho onde a luz bate
void fxMv_dazzling_gleam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float base = std::atan2(dir.y, dir.x);
    const Color pink = rgb(255, 140, 210);
    const Color cream = rgb(255, 240, 250);

    // clarão de saída
    if (t < 200.f) {
        float u = t / 200.f;
        cv.glow(sc.from, (10.f + 22.f * u) * k, pink, 0.8f * (1.f - u));
        cv.glow(sc.from, 8.f * k, WHITE, 1.f - u);
    }
    // feixes em leque
    float env = clamp01((t - 60.f) / 120.f) * clamp01((dur - 150.f - t) / 350.f);
    float reach = L * easeOut(clamp01((t - 60.f) / 220.f));
    if (env > 0.f) {
        for (int i = 0; i < 7; ++i) {
            float a = base - 0.46f + 0.92f * i / 6.f + srnd(fx.seed, i, 1) * 0.04f;
            float rl = reach * (0.8f + 0.2f * rnd(fx.seed, i, 2));
            PointF e(sc.from.x + std::cos(a) * rl, sc.from.y + std::sin(a) * rl);
            Color c = mix(pink, hue(i / 7.f), 0.35f);
            float flick = 0.75f + 0.25f * std::sin(t * 0.05f + i * 1.3f);
            cv.taper({ sc.from, lerp(sc.from, e, 0.5f), e }, 12.f * k, 4.f * k, c, 0.6f * env * flick);
            cv.line(sc.from, e, 2.5f * k, cream, 0.6f * env * flick);
        }
        cv.light(lerp(sc.from, sc.end, 0.5f), pink, (int)(6 * env));
    }
    // estrelinhas de brilho onde a luz bate
    for (int i = 0; i < 7; ++i) {
        float st = 220.f + rnd(fx.seed, i, 3) * 300.f;
        float u = clamp01((t - st) / 300.f);
        if (u <= 0.f || u >= 1.f) continue;
        float a = base + srnd(fx.seed, i, 4) * 0.42f;
        float rl = L * (0.4f + 0.6f * rnd(fx.seed, i, 5));
        PointF p(sc.from.x + std::cos(a) * rl, sc.from.y + std::sin(a) * rl);
        float s = (4.f + 6.f * bump(u)) * k;
        float al = bump(u);
        cv.line(PointF(p.x - s, p.y), PointF(p.x + s, p.y), 2.5f * k, pink, al);
        cv.line(PointF(p.x, p.y - s * 1.3f), PointF(p.x, p.y + s * 1.3f), 2.5f * k, pink, al);
        cv.glow(p, 3.f * k, WHITE, al);
    }
}

// Decorate: fitas coloridas sobem em espiral em volta de quem usa, confete cai e um laço de brilho fecha no topo
void fxMv_decorate(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float k = sf.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float env = clamp01(t / 250.f) * clamp01((dur - t) / 400.f);
    const Color cols[3] = { rgb(255, 110, 180), rgb(255, 210, 80), rgb(110, 220, 200) };
    const float H = sc.halfA * 2.f + 10.f * k;

    // três fitas em hélice subindo
    float grow = easeOut(clamp01(t / 700.f));
    for (int r = 0; r < 3; ++r) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 12; ++i) {
            float u = i / 12.f * grow;
            float a = u * 2.f * PI * 1.5f + r * 2.094f + t * 0.004f;
            float rad = (17.f - 6.f * u) * k;
            pts.emplace_back(sc.A.x + std::cos(a) * rad, feet.y - u * H + std::sin(a) * rad * 0.35f);
        }
        std::vector<PointF> rev(pts.rbegin(), pts.rend());
        sf.taper(rev, 5.f * k, 2.5f * k, cols[r], 0.9f * env, false);
        sf.polyline(pts, 1.f * k, WHITE, 0.4f * env);
    }
    // laço de brilho no topo
    float top = clamp01((t - 600.f) / 200.f) * env;
    if (top > 0.f) {
        PointF tp(sc.A.x, feet.y - H - 4.f * k);
        sf.disc(PointF(tp.x - 4.f * k, tp.y), 4.f * k, 2.6f * k, -0.4f, cols[0], top);
        sf.disc(PointF(tp.x + 4.f * k, tp.y), 4.f * k, 2.6f * k, 0.4f, cols[0], top);
        sf.disc(tp, 1.8f * k, 1.8f * k, 0.f, cols[1], top);
        sf.glow(tp, 8.f * k, cols[0], 0.5f * top);
    }
    // confete caindo
    for (int i = 0; i < 14; ++i) {
        float u = std::fmod(t / 900.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * 22.f * k + std::sin(t * 0.006f + i) * 2.f * k,
                 feet.y - H - 6.f * k + u * (H + 6.f * k));
        sf.disc(p, 1.8f * k, 1.f * k, t * 0.01f + i, cols[i % 3], bump(u) * env * 0.95f);
    }
    cv.light(sc.A, cols[0], (int)(2 * env));
}

// Disarming Voice: grito fofo; bolhas sonoras rosadas quicam para frente em rajadas curtas com arcos de eco
void fxMv_disarming_voice(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const float base = std::atan2(d.y, d.x);
    const Color pink = rgb(255, 120, 185);
    const Color soft = rgb(255, 190, 225);
    const Color deep = rgb(200, 60, 130);

    // três rajadas: em cada uma, um arco curto de eco e bolhas quicando
    for (int b = 0; b < 3; ++b) {
        float a = t - b * 150.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 450.f);
        if (u >= 1.f) continue;
        if (a < 60.f) cv.glow(sc.from, 10.f * k, pink, 0.6f * (1.f - a / 60.f));
        float rr = L * easeOut(u);
        std::vector<PointF> arc;
        for (int i = 0; i <= 6; ++i) {
            float an = base - 0.4f + 0.8f * i / 6.f;
            arc.emplace_back(sc.from.x + std::cos(an) * rr, sc.from.y + std::sin(an) * rr);
        }
        cv.polyline(arc, 5.f * k, pink, 0.35f * (1.f - u));
        cv.polyline(arc, 2.5f * k, deep, 0.8f * (1.f - u), false);
        for (int i = 0; i < 4; ++i) {
            float an = base + srnd(fx.seed, b * 7 + i, 1) * 0.4f;
            float dist = rr * (0.7f + 0.3f * rnd(fx.seed, b * 7 + i, 2));
            float hop = std::abs(std::sin(u * PI * 3.f + i)) * 6.f * k;
            PointF p(sc.from.x + std::cos(an) * dist, sc.from.y + std::sin(an) * dist - hop);
            float s = (3.f + 1.5f * rnd(fx.seed, b * 7 + i, 3)) * k;
            cv.disc(p, s + 0.8f * k, s + 0.8f * k, 0.f, deep, 0.7f * (1.f - u));
            cv.disc(p, s, s, 0.f, soft, 0.9f * (1.f - u));
            cv.glow(PointF(p.x - s * 0.35f, p.y - s * 0.35f), s * 0.4f, WHITE, 0.9f * (1.f - u));
        }
    }
    float h = t - 380.f;
    if (h > 0.f) {
        cv.sparks(sc.end, fx.seed + 3u, 8, h, 350.f, 0.1f, pink, 0.5f);
        cv.light(sc.end, pink, (int)(3 * clamp01((dur - t) / 300.f)));
    }
}

// Draining Kiss: uma bolha rosa soprada flutua até o alvo, estoura em pétalas e a energia vital rosa volta para quem usa
void fxMv_draining_kiss(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const Color pink = rgb(255, 110, 180);
    const Color soft = rgb(255, 200, 230);
    const Color rose = rgb(220, 60, 130);
    const float travel = 520.f;

    // bolha soprada, flutuando em zigue-zague suave
    if (t < travel) {
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.A, sc.B, easeOut(u));
            p.y -= std::sin(u * PI) * 12.f * k + std::sin(u * 12.f) * 2.f * k;
            return p;
        };
        PointF p = at(t);
        cv.taper(trailPath(at, t, 20.f, 6), 5.f * k, 1.f * k, pink, 0.5f);
        cv.glow(p, 11.f * k, pink, 0.4f);
        cv.disc(p, 7.f * k, 6.5f * k, 0.f, rose, 0.5f);
        cv.disc(p, 6.f * k, 5.5f * k, 0.f, soft, 0.65f);
        cv.glow(PointF(p.x - 2.f * k, p.y - 2.f * k), 2.f * k, WHITE, 0.9f);
        cv.light(p, pink, 2);
    }
    // estouro em pétalas
    float h = t - travel;
    if (h > 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) cv.glow(sc.B, 20.f * k, pink, 0.7f * (1.f - h / 70.f));
        cv.ring(sc.B, (5.f + 16.f * easeOut(v)) * k, 2.5f * k, pink, 0.7f * (1.f - v), 0.8f);
        for (int i = 0; i < 8; ++i) {
            float an = i / 8.f * 2.f * PI + rnd(fx.seed, i, 1);
            float dist = (4.f + 18.f * easeOut(v)) * k;
            PointF p(sc.B.x + std::cos(an) * dist, sc.B.y + std::sin(an) * dist * 0.8f + v * 6.f * k);
            cv.disc(p, 3.f * k, 1.7f * k, an + t * 0.008f, rose, 0.9f * (1.f - v));
            cv.disc(p, 2.f * k, 1.1f * k, an + t * 0.008f, soft, 1.f - v);
        }
    }
    // energia vital rosa voltando
    drainFlow(cv, fx, t, sc.A, sc.B, pink, travel + 120.f, std::max(200.f, dur - travel - 650.f));
}

// Fairy Wind: rajada pastel; riscos de vento encaracolados atravessam o cone levando purpurina que rodopia
void fxMv_fairy_wind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color pastel[3] = { rgb(255, 160, 215), rgb(190, 160, 255), rgb(150, 225, 240) };
    const float env = clamp01(t / 120.f) * clamp01((dur - t) / 300.f);

    // riscos de vento com um caracol no fim
    for (int i = 0; i < 7; ++i) {
        float st = rnd(fx.seed, i, 1) * 450.f;
        float u = clamp01((t - st) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        float lane = srnd(fx.seed, i, 2) * 0.8f;
        auto at = [&](float ms) {
            float uu = clamp01(ms / 520.f);
            float s = L * uu;
            float w = lane * s * 0.45f + std::sin(uu * 7.f + i) * 4.f * k;
            PointF p(sc.from.x + dir.x * s + perp.x * w, sc.from.y + dir.y * s + perp.y * w);
            if (uu > 0.7f) {
                float c = (uu - 0.7f) / 0.3f * 2.f * PI;
                float rr = 6.f * k * (1.f - (uu - 0.7f));
                p = PointF(p.x + std::sin(c) * rr - dir.x * (1.f - std::cos(c)) * rr * 0.5f, p.y - std::cos(c) * rr + rr);
            }
            return p;
        };
        float a = t - st;
        std::vector<PointF> tr = trailPath(at, a, 18.f, 8);
        cv.taper(tr, 4.f * k, 1.f * k, pastel[i % 3], 0.85f * bump(u) * env, false);
        cv.taper(tr, 2.5f * k, 0.5f * k, WHITE, 0.6f * bump(u) * env);
    }
    // purpurina rodopiando
    for (int i = 0; i < 14; ++i) {
        float u = std::fmod(t / 800.f + rnd(fx.seed, i, 3), 1.f);
        if (t < u * 800.f * 0.2f) continue;
        float s = L * u;
        float w = srnd(fx.seed, i, 4) * s * 0.45f;
        float sp = t * 0.012f + i;
        PointF p(sc.from.x + dir.x * s + perp.x * w + std::cos(sp) * 3.f * k, sc.from.y + dir.y * s + perp.y * w + std::sin(sp) * 3.f * k);
        cv.glow(p, 2.5f * k, pastel[i % 3], bump(u) * env);
        cv.glow(p, 1.f * k, WHITE, bump(u) * env);
    }
    cv.light(lerp(sc.from, sc.end, 0.5f), pastel[0], (int)(2 * env));
}

// Misty Explosion: névoa rosa é sugada até quem usa, que incha de luz e explode numa grande nuvem rosa que se espalha pela área
void fxMv_misty_explosion(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color pink = rgb(255, 140, 200);
    const Color mist = rgb(250, 190, 225);
    const Color deep = rgb(210, 70, 150);
    const float boom = 560.f;

    // névoa convergindo
    if (t < boom) {
        float u = t / boom;
        for (int i = 0; i < 9; ++i) {
            float an = i / 9.f * 2.f * PI + u * 1.5f;
            float r = R * 0.8f * (1.f - easeIn(u));
            PointF p(sc.A.x + std::cos(an) * r, sc.A.y + std::sin(an) * r * 0.55f);
            cv.cloud(p, (10.f - 4.f * u) * k, an, i, mist, 0.45f * clamp01(t / 150.f), false);
        }
        cv.glow(sc.A, (8.f + 18.f * u) * k, pink, 0.3f + 0.5f * u);
        cv.glow(sc.A, (4.f + 6.f * u) * k, WHITE, 0.6f * u);
        cv.light(sc.A, pink, (int)(5 * u));
    }
    // explosão
    float h = t - boom;
    if (h > 0.f) {
        float v = clamp01(h / 700.f);
        float linger = clamp01((dur - t) / 450.f);
        if (h < 110.f) {
            cv.glow(sc.A, R * 0.8f, pink, 0.75f * (1.f - h / 110.f));
            cv.glow(sc.A, 18.f * k, WHITE, 1.f - h / 110.f);
        }
        cv.ring(feet, R * easeOut(v), 10.f * k, pink, 0.35f * (1.f - v), 0.5f);
        cv.ring(feet, R * easeOut(v), 3.f * k, deep, 0.8f * (1.f - v), 0.5f, 0.f, 0.f, false);
        cv.groundLight(feet, R * easeOut(v), pink, 0.35f * (1.f - v));
        for (int i = 0; i < 14; ++i) {
            float an = i / 14.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
            float dist = R * (0.3f + 0.7f * rnd(fx.seed, i, 2)) * easeOut(v);
            PointF p(feet.x + std::cos(an) * dist, feet.y + std::sin(an) * dist * 0.5f - (6.f + 10.f * v) * k);
            float al = 0.55f * std::min(1.f, h / 80.f) * linger;
            cv.cloud(p, (10.f + 12.f * v) * k, an + v, i, i % 3 == 0 ? pink : mist, al, false);
        }
        for (int i = 0; i < 10; ++i) {
            float u = std::fmod(h / 700.f + rnd(fx.seed, i, 3), 1.f);
            float an = rnd(fx.seed, i, 4) * 2.f * PI;
            float dist = R * 0.8f * rnd(fx.seed, i, 5);
            PointF p(feet.x + std::cos(an) * dist, feet.y + std::sin(an) * dist * 0.5f - u * 20.f * k);
            cv.glow(p, 2.5f * k, WHITE, bump(u) * linger);
            cv.glow(p, 4.f * k, pink, 0.5f * bump(u) * linger);
        }
        groundMark(cv, Mat::Fairy, feet, R * 0.6f, 0.6f * linger, fx.seed);
        cv.light(sc.A, pink, (int)(8 * (1.f - v)));
    }
}

// Moonblast: uma lua pálida se forma sobre a cabeça, dispara até o alvo e explode em luz rosa-prateada
void fxMv_moonblast(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color moon = rgb(250, 240, 250);
    const Color crater = rgb(205, 180, 215);
    const Color pink = rgb(255, 130, 200);
    const float form = 520.f, travel = 360.f;
    const PointF orbC(sc.Atop.x, sc.Atop.y - 18.f * k);

    // a lua desenhada: halo, disco claro, crateras sombreadas e brilho
    auto drawMoon = [&](const PointF& c, float r, float al) {
        cv.glow(c, r * 2.4f, pink, 0.4f * al);
        cv.disc(c, r + 1.2f * k, r + 1.2f * k, 0.f, pink, 0.8f * al);
        cv.disc(c, r, r, 0.f, moon, al);
        cv.disc(PointF(c.x - r * 0.3f, c.y + r * 0.2f), r * 0.25f, r * 0.22f, 0.f, crater, 0.8f * al);
        cv.disc(PointF(c.x + r * 0.35f, c.y - r * 0.25f), r * 0.17f, r * 0.15f, 0.f, crater, 0.8f * al);
        cv.disc(PointF(c.x + r * 0.15f, c.y + r * 0.45f), r * 0.12f, r * 0.1f, 0.f, crater, 0.7f * al);
        cv.glow(PointF(c.x - r * 0.35f, c.y - r * 0.4f), r * 0.35f, WHITE, 0.7f * al);
    };
    // formação: partículas de luz convergindo
    if (t < form) {
        float u = t / form;
        for (int i = 0; i < 8; ++i) {
            float an = i / 8.f * 2.f * PI + u * 3.f;
            float r = (26.f * (1.f - easeIn(u))) * k;
            cv.glow(PointF(orbC.x + std::cos(an) * r, orbC.y + std::sin(an) * r), 2.5f * k, pink, 0.8f * clamp01(t / 100.f));
        }
        drawMoon(orbC, (2.f + 7.f * easeOut(u)) * k, clamp01(t / 150.f));
        cv.light(orbC, pink, (int)(4 * u));
    }
    // disparo
    float a = t - form;
    if (a > 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(orbC, sc.B, easeIn(clamp01(ms / travel))); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 14.f, 9), 16.f * k, pink, mix(pink, WHITE, 0.5f), moon, 0.9f);
        drawMoon(p, 9.f * k, 1.f);
        cv.light(p, pink, 4);
    }
    // explosão
    float h = t - form - travel;
    if (h > 0.f) {
        float v = clamp01(h / 600.f);
        float linger = clamp01((dur - t) / 350.f);
        if (h < 100.f) {
            cv.glow(sc.B, R * 0.9f, pink, 0.8f * (1.f - h / 100.f));
            cv.glow(sc.B, 16.f * k, WHITE, 1.f - h / 100.f);
        }
        cv.ring(sc.B, (8.f * k + R * easeOut(v)), 3.f * k * (1.f - v) + 0.8f * k, pink, 0.85f * (1.f - v), 0.75f);
        cv.ring(feetB, R * 0.9f * easeOut(v), 2.6f * k, moon, 0.6f * (1.f - v), 0.5f);
        for (int i = 0; i < 10; ++i) {
            float an = i / 10.f * 2.f * PI + rnd(fx.seed, i, 1) * 0.4f;
            float dist = R * 0.8f * easeOut(v) * (0.6f + 0.4f * rnd(fx.seed, i, 2));
            PointF p(sc.B.x + std::cos(an) * dist, sc.B.y + std::sin(an) * dist * 0.75f);
            float s = (3.f + 4.f * bump(v)) * k;
            cv.line(PointF(p.x - s, p.y), PointF(p.x + s, p.y), 2.5f * k, pink, 1.f - v);
            cv.line(PointF(p.x, p.y - s), PointF(p.x, p.y + s), 2.5f * k, pink, 1.f - v);
        }
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(h / 900.f);
            PointF p(sc.B.x + srnd(fx.seed, i, 3) * 12.f * k, sc.B.y - u * 16.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(250, 205, 230), 0.4f * bump(u) * linger, false);
        }
        groundMark(cv, Mat::Fairy, feetB, R * 0.5f, 0.7f * linger, fx.seed);
        cv.light(sc.B, pink, (int)(7 * (1.f - v)));
    }
}

// Moonlight: luar prateado desce do alto sobre quem usa, uma lua crescente brilha acima e partículas de cura sobem
void fxMv_moonlight(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float k = sf.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color silver = rgb(200, 215, 255);
    const Color pale = rgb(235, 240, 255);
    const Color lav = rgb(190, 160, 255);
    const Color heal = rgb(150, 255, 190);
    const float env = clamp01(t / 300.f) * clamp01((dur - t) / 450.f);
    const PointF moonC(sc.A.x, sc.Atop.y - 26.f * k);

    // lua crescente: arco grosso no centro e fino nas pontas
    float mv = clamp01(t / 400.f) * env;
    if (mv > 0.f) {
        sf.glow(moonC, 18.f * k, lav, 0.35f * mv);
        for (int i = 0; i <= 10; ++i) {
            float u = i / 10.f;
            float an = -2.1f + 4.2f * u;
            float r = 9.f * k;
            PointF p(moonC.x + std::cos(an + PI) * r * 0.9f, moonC.y + std::sin(an + PI) * r);
            float w = (1.f + 3.2f * std::sin(u * PI)) * k;
            sf.disc(p, w, w, 0.f, pale, mv, true);
        }
        sf.light(moonC, silver, (int)(3 * mv));
    }
    // coluna de luar descendo até quem usa
    float beam = easeOut(clamp01((t - 150.f) / 400.f)) * env;
    if (beam > 0.f) {
        PointF top(sc.A.x, moonC.y + 6.f * k);
        PointF bot(sc.A.x, top.y + (feet.y - top.y) * beam);
        sf.line(top, bot, 26.f * k, silver, 0.25f * env);
        sf.line(top, bot, 10.f * k, pale, 0.35f * env);
        sf.groundLight(feet, 18.f * k, silver, 0.5f * beam);
        sf.ring(feet, (14.f + 2.f * std::sin(t * 0.006f)) * k, 2.5f * k, lav, 0.6f * beam, 0.45f);
    }
    // partículas de cura subindo, prateadas e verdes
    for (int i = 0; i < 10; ++i) {
        float u = std::fmod(t / 900.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * 14.f * k + std::sin(t * 0.004f + i) * 2.f * k, feet.y - u * (sc.halfA * 2.f + 12.f * k));
        float al = bump(u) * clamp01((t - 300.f) / 300.f) * env;
        sf.glow(p, 3.f * k, i % 2 ? heal : silver, 0.8f * al);
        sf.glow(p, 1.2f * k, WHITE, al);
    }
    sf.glow(sc.A, 16.f * k, heal, 0.2f * env * clamp01((t - 500.f) / 300.f));
    cv.light(sc.A, silver, (int)(3 * env));
}
