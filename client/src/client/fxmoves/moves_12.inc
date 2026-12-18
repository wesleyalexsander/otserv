// Ice Shard: três lascas de gelo afiadas disparadas em rajada rápida; estilhaçam no alvo com clarão frio e geada no chão
void fxMv_ice_shard(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = std::max(90.f, L / k * 1.2f);
    const Color ice = rgb(150, 215, 255), deep = rgb(45, 120, 205);
    const float endFade = clamp01(((float)fx.duration - t) / 250.f);
    groundMark(cv, Mat::Ice, PointF(feetB.x, feetB.y - 1.f * k), 11.f * k, clamp01((t - travel) / 150.f) * endFade, fx.seed);
    // frio se juntando antes de lançar
    if (t < 160.f) {
        cv.glow(A, 10.f * k, ice, 0.6f * bump(t / 160.f));
        cv.ring(A, (10.f - 6.f * (t / 160.f)) * k, 2.5f * k, ice, 0.5f * bump(t / 160.f), 0.8f);
    }
    for (int s = 0; s < 3; ++s) {
        float a = t - 60.f - s * 70.f;
        if (a < 0.f) continue;
        PointF target(B.x + perp.x * srnd(fx.seed, s, 1) * sc.halfB * 0.45f, B.y + srnd(fx.seed, s, 2) * sc.halfB * 0.3f);
        PointF start(A.x + perp.x * (s - 1) * 4.f * k, A.y + perp.y * (s - 1) * 4.f * k);
        auto at = [&](float ms) { return lerp(start, target, clamp01(ms / travel)); };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 10.f, 5), 5.f * k, 0.5f * k, ice, 0.55f);
            cv.disc(p, 7.5f * k, 2.4f * k, ang, deep, 0.95f);
            cv.disc(PointF(p.x + dir.x * 0.8f * k, p.y + dir.y * 0.8f * k), 6.f * k, 1.5f * k, ang, ice, 1.f);
            cv.disc(PointF(p.x + dir.x * 2.f * k, p.y + dir.y * 2.f * k - 0.6f * k), 2.8f * k, 0.6f * k, ang, WHITE, 0.9f, true);
            cv.glow(p, 7.f * k, ice, 0.4f);
            cv.light(p, ice, 1);
            continue;
        }
        float h = a - travel;
        if (h > 520.f) continue;
        if (h < 70.f) {
            cv.glow(target, 15.f * k, ice, 0.7f * (1.f - h / 70.f));
            cv.glow(target, 5.f * k, WHITE, 1.f - h / 70.f);
        }
        float v = clamp01(h / 300.f);
        cv.ring(target, (3.f + 12.f * easeOut(v)) * k, 2.5f * k, deep, 0.6f * (1.f - v), 0.7f, 0.f, 0.f, false);
        cv.ring(target, (3.f + 12.f * easeOut(v)) * k, 1.6f * k, ice, 0.8f * (1.f - v), 0.7f);
        burst(cv, Mat::Ice, fx.color, target, fx.seed + s * 17u, h, 6, 460.f, 0.09f, 1.8f, 0.4f, feetB.y);
        cv.light(target, ice, (int)(3 * (1.f - v)));
    }
}

// Ice Spinner: quem usa gira envolto em lâminas de gelo curvas, avança como um pião e se choca estilhaçando gelo no alvo
void fxMv_ice_spinner(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float spin = 360.f, dash = 150.f;
    const Color ice = rgb(150, 215, 255), deep = rgb(40, 110, 195);
    const PointF hit(B.x - dir.x * sc.halfB * 0.6f, B.y - dir.y * sc.halfB * 0.5f);
    const PointF feetB(B.x, B.y + sc.halfB);
    PointF c = A;
    if (t > spin) c = lerp(A, hit, easeIn(clamp01((t - spin) / dash)));
    const float a = t - spin - dash;
    const float fade = a < 0.f ? clamp01(t / 120.f) : clamp01(1.f - a / 260.f);
    const float R = std::max(sc.halfA * 0.9f, 12.f * k);
    const float rot = t * 0.03f;
    if (fade > 0.f) {
        // geada girando no chão sob o pião
        PointF feet(c.x, c.y + sc.halfA * 0.9f);
        cv.shade(feet, R, R * 0.4f, rgb(30, 60, 90), 0.25f * fade);
        cv.ring(feet, R * 0.9f, 2.5f * k, ice, 0.45f * fade, 0.4f, 0.05f, rot);
        for (int i = 0; i < 6; ++i) {
            float b0 = rot + i * PI / 3.f;
            std::vector<PointF> blade;
            for (int j = 0; j < 5; ++j) {
                float an = b0 - j * 0.17f;
                float rr = R * (1.f - j * 0.07f);
                blade.emplace_back(c.x + std::cos(an) * rr, c.y + std::sin(an) * rr * 0.55f);
            }
            cv.taper(blade, 6.5f * k, 1.f * k, deep, 0.7f * fade, false);
            cv.taper(blade, 4.f * k, 0.6f * k, ice, 0.95f * fade);
            cv.glow(blade[0], 2.5f * k, WHITE, 0.8f * fade);
        }
        // vento frio rodando junto
        cv.ring(c, R * 1.08f, 2.5f * k, ice, 0.35f * fade, 0.55f, 0.08f, -rot * 1.3f);
        cv.glow(c, R * 0.7f, ice, 0.25f * fade);
        cv.light(c, ice, 2);
        // cristais soltos pelo caminho da investida
        if (t > spin && a < 0.f) {
            for (int i = 0; i < 5; ++i) {
                PointF p = lerp(A, c, (i + 0.5f) / 5.f);
                cv.disc(PointF(p.x, p.y + sc.halfA * 0.7f), 2.5f * k, 1.2f * k, rnd(fx.seed, i, 3) * PI, ice, 0.7f);
            }
        }
    }
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        if (a < 70.f) {
            cv.glow(hit, 22.f * k, ice, 0.7f * (1.f - a / 70.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - a / 70.f);
        }
        cv.ring(hit, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, ice, 0.8f * (1.f - v), 0.55f);
        burst(cv, Mat::Ice, fx.color, hit, fx.seed + 9u, a, 10, 520.f, 0.11f, 2.f, 0.45f, feetB.y);
        groundMark(cv, Mat::Ice, feetB, 14.f * k, clamp01(a / 120.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
        cv.light(hit, ice, (int)(4 * (1.f - v)));
    }
}

// Icicle Crash: sombras crescem no chão e três pingentes de gelo enormes despencam do alto sobre o alvo, rachando o chão
void fxMv_icicle_crash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color ice = rgb(160, 220, 255), deep = rgb(40, 105, 185), crack = rgb(60, 80, 110);
    const float endFade = clamp01(((float)fx.duration - t) / 300.f);
    const float fall = 260.f;
    // geada que fica depois do primeiro impacto
    groundMark(cv, Mat::Ice, feetB, 20.f * k, clamp01((t - 200.f - fall) / 200.f) * endFade, fx.seed);
    for (int s = 0; s < 3; ++s) {
        float start = 120.f + s * 150.f;
        float a = t - start;
        PointF land(feetB.x + (s - 1) * 7.f * k + srnd(fx.seed, s, 1) * 3.f * k, feetB.y + srnd(fx.seed, s, 2) * 3.f * k);
        float size = (s == 1 ? 1.25f : 1.f);
        // sombra que avisa onde cai
        if (a > -150.f && a < fall) {
            float u = clamp01((a + 150.f) / (fall + 150.f));
            cv.shade(land, 9.f * k * size * u, 3.5f * k * size * u, rgb(20, 30, 50), 0.45f * u);
        }
        if (a < 0.f) continue;
        if (a < fall) {
            float u = easeIn(a / fall);
            PointF tip(land.x, land.y - (110.f * (1.f - u) + 3.f) * k);
            PointF top(tip.x, tip.y - 30.f * k * size);
            cv.taper({ top, tip }, 13.f * k * size, 1.5f * k, deep, 0.8f, false);
            cv.taper({ top, tip }, 10.f * k * size, 1.f * k, ice, 1.f);
            cv.line(PointF(top.x - 2.f * k, top.y + 3.f * k), PointF(tip.x - 0.5f * k, tip.y - 6.f * k), 2.5f * k, WHITE, 0.7f);
            // rastro de ar frio da queda
            cv.taper({ top, PointF(top.x, top.y - 20.f * k) }, 8.f * k, 1.f * k, ice, 0.35f);
            cv.light(tip, ice, 2);
            continue;
        }
        float h = a - fall;
        if (h > 700.f) continue;
        float v = clamp01(h / 500.f);
        // o pingente fica cravado por um instante e racha
        if (h < 180.f) {
            float st = 1.f - h / 180.f;
            PointF top(land.x, land.y - 30.f * k * size);
            cv.taper({ top, land }, 13.f * k * size, 2.f * k, deep, 0.8f * st, false);
            cv.taper({ top, land }, 10.f * k * size, 1.5f * k, ice, st);
        }
        if (h < 80.f) {
            cv.glow(land, 26.f * k * size, ice, 0.7f * (1.f - h / 80.f));
            cv.glow(PointF(land.x, land.y - 6.f * k), 8.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(land, (6.f + 26.f * easeOut(v)) * k * size, 3.f * k * (1.f - v) + 0.6f * k, ice, 0.75f * (1.f - v), 0.45f);
        // rachaduras no chão
        for (int c = 0; c < 6; ++c) {
            float an = c / 6.f * 2.f * PI + srnd(fx.seed, s * 7 + c, 3) * 0.4f;
            float len = (8.f + 8.f * rnd(fx.seed, s * 7 + c, 4)) * k * size * easeOut(clamp01(h / 90.f));
            PointF e(land.x + std::cos(an) * len, land.y + std::sin(an) * len * 0.45f);
            cv.taper({ land, e }, 3.f * k, 0.6f * k, crack, 0.7f * endFade, false);
        }
        burst(cv, Mat::Ice, fx.color, PointF(land.x, land.y - 4.f * k), fx.seed + s * 23u, h, 9, 560.f, 0.12f, 2.2f, 0.65f, land.y);
        for (int m = 0; m < 3; ++m) {
            float u = clamp01(h / 650.f);
            PointF p(land.x + srnd(fx.seed, s * 5 + m, 6) * 10.f * k, land.y - 4.f * k - u * 12.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, m + u, m, rgb(215, 235, 250), 0.45f * bump(u), false);
        }
        cv.light(land, ice, (int)(5 * (1.f - v)));
    }
}

// Icicle Spear: cinco lanças de gelo pontudas disparadas em sequência que se cravam no alvo e se partem em lascas
void fxMv_icicle_spear(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = std::max(80.f, L / k * 1.f);
    const Color ice = rgb(165, 222, 255), deep = rgb(35, 100, 190);
    groundMark(cv, Mat::Ice, feetB, 12.f * k, clamp01((t - 150.f) / 200.f) * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
    for (int s = 0; s < 5; ++s) {
        float a = t - s * 95.f;
        if (a < 0.f) continue;
        float lane = srnd(fx.seed, s, 1) * sc.halfB * 0.5f;
        PointF target(B.x + perp.x * lane - dir.x * sc.halfB * 0.3f, B.y + perp.y * lane - dir.y * sc.halfB * 0.2f + srnd(fx.seed, s, 2) * 3.f * k);
        PointF start(A.x + perp.x * lane * 0.4f, A.y + perp.y * lane * 0.4f);
        auto at = [&](float ms) { return lerp(start, target, clamp01(ms / travel)); };
        // lança: cone afilado de três elipses com ponta para a frente
        auto spear = [&](const PointF& p, float alpha) {
            PointF back(p.x - dir.x * 10.f * k, p.y - dir.y * 10.f * k);
            cv.disc(back, 9.f * k, 3.f * k, ang, deep, 0.9f * alpha);
            cv.disc(back, 8.f * k, 2.2f * k, ang, ice, alpha);
            cv.disc(PointF(p.x - dir.x * 2.f * k, p.y - dir.y * 2.f * k), 5.f * k, 1.6f * k, ang, ice, alpha);
            cv.disc(PointF(p.x + dir.x * 1.f * k, p.y + dir.y * 1.f * k), 2.5f * k, 0.8f * k, ang, deep, alpha);
            cv.line(PointF(back.x - dir.x * 5.f * k, back.y - dir.y * 5.f * k - 0.8f * k), PointF(p.x, p.y - 0.6f * k), 1.f * k, WHITE, 0.8f * alpha);
        };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 9.f, 5), 4.f * k, 0.4f * k, ice, 0.5f);
            spear(p, 1.f);
            cv.glow(p, 6.f * k, ice, 0.35f);
            cv.light(p, ice, 1);
            continue;
        }
        float h = a - travel;
        if (h > 480.f) continue;
        // fica cravada um instante e se parte
        if (h < 150.f) spear(target, 1.f - h / 150.f);
        if (h < 60.f) cv.glow(target, 12.f * k, ice, 0.7f * (1.f - h / 60.f));
        if (h > 120.f) burst(cv, Mat::Ice, fx.color, target, fx.seed + s * 13u, h - 120.f, 5, 360.f, 0.08f, 1.6f, 0.3f, feetB.y);
        cv.sparks(target, fx.seed + s * 7u, 3, h, 260.f, 0.1f, ice, 0.4f);
    }
}

// Icy Wind: rajada de vento congelante em cone, com riscos de ar frio curvos, flocos levados e geada ficando no chão
void fxMv_icy_wind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = sc.S * 1.1f;
    const float ground = sc.halfA * 0.8f;
    const Color pale = rgb(205, 238, 255), blue = rgb(80, 150, 215);
    const float endFade = clamp01(((float)fx.duration - t) / 350.f);
    auto conePt = [&](float u, float lane) {
        PointF p = lerp(F, E, u);
        float w = (0.12f + 0.88f * u) * spreadW * lane;
        return PointF(p.x + perp.x * w, p.y + perp.y * w);
    };
    // geada se espalhando pelo chão atrás da rajada
    for (int g = 0; g < 4; ++g) {
        float u = 0.2f + g * 0.25f;
        float on = clamp01((t - 150.f - u * 500.f) / 200.f) * endFade;
        PointF p = conePt(u, srnd(fx.seed, g, 9) * 0.3f);
        groundMark(cv, Mat::Ice, PointF(p.x, p.y + ground), (6.f + 10.f * u) * k, on, fx.seed + g);
    }
    // sopro na boca
    if (t < 220.f) cv.cloud(F, (5.f + 8.f * t / 220.f) * k, t * 0.01f, 0, pale, 0.5f * bump(t / 220.f), false);
    // névoa fria
    for (int i = 0; i < 6; ++i) {
        float delay = i * 90.f;
        float u = (t - delay) / 750.f;
        if (u < 0.f || u > 1.f) continue;
        PointF p = conePt(easeOut(u), srnd(fx.seed, i, 3) * 0.6f);
        cv.cloud(p, (6.f + 14.f * u) * k, u * 2.f + i, i, pale, 0.35f * bump(u), false);
    }
    // riscos de vento curvos
    for (int i = 0; i < 12; ++i) {
        float delay = rnd(fx.seed, i, 1) * 520.f;
        float u = (t - delay) / 600.f;
        if (u < 0.f || u > 1.25f) continue;
        float lane = srnd(fx.seed, i, 2);
        auto at = [&](float uu) {
            float uc = clamp01(uu);
            return conePt(uc, lane + 0.12f * std::sin(uc * 7.f + i));
        };
        std::vector<PointF> pts;
        for (int j = 0; j < 7; ++j) pts.push_back(at(u - j * 0.05f));
        float al = clamp01(u * 4.f) * clamp01((1.25f - u) / 0.35f);
        cv.taper(pts, 4.f * k, 0.5f * k, blue, 0.35f * al, false);
        cv.taper(pts, 2.8f * k, 0.3f * k, pale, 0.9f * al);
    }
    // flocos levados pelo vento
    for (int i = 0; i < 9; ++i) {
        float delay = rnd(fx.seed, i, 4) * 500.f;
        float u = (t - delay) / 650.f;
        if (u < 0.f || u > 1.f) continue;
        PointF p = conePt(u, srnd(fx.seed, i, 5) * 0.9f);
        p.y += std::sin(u * 9.f + i) * 3.f * k;
        cv.glow(p, 4.f * k, blue, 0.3f * bump(u));
        snowflake(cv, p, 3.5f * k, u * 6.f + i, bump(u));
    }
    PointF front = conePt(clamp01(t / 600.f), 0.f);
    cv.light(front, pale, (int)(3 * endFade));
}

// Powder Snow: nuvem de neve fina soprada em cone; os grãos caem e deixam o chão coberto de neve
void fxMv_powder_snow(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = sc.S * 1.0f;
    const float ground = sc.halfA * 0.85f;
    const Color snow = rgb(235, 245, 255), shadow = rgb(120, 160, 200);
    const float endFade = clamp01(((float)fx.duration - t) / 400.f);
    auto conePt = [&](float u, float lane) {
        PointF p = lerp(F, E, u);
        float w = (0.1f + 0.9f * u) * spreadW * lane;
        return PointF(p.x + perp.x * w, p.y + perp.y * w);
    };
    // neve acumulada no chão (manchas brancas com borda azulada)
    for (int g = 0; g < 6; ++g) {
        float u = 0.15f + g * 0.16f;
        float on = clamp01((t - 250.f - u * 450.f) / 250.f) * endFade;
        PointF p = conePt(u, srnd(fx.seed, g, 7) * 0.7f);
        p.y += ground;
        float r = (5.f + 7.f * u) * k;
        cv.shade(p, r * 1.15f, r * 0.5f, shadow, 0.35f * on);
        cv.shade(p, r, r * 0.42f, snow, 0.7f * on);
    }
    // nuvens de pó de neve ondulando
    for (int i = 0; i < 8; ++i) {
        float delay = i * 70.f;
        float u = (t - delay) / 800.f;
        if (u < 0.f || u > 1.f) continue;
        PointF p = conePt(easeOut(u), srnd(fx.seed, i, 1) * 0.65f);
        float r = (5.f + 12.f * u) * k;
        cv.cloud(PointF(p.x, p.y + 1.5f * k), r, i + u, i, shadow, 0.25f * bump(u), false);
        cv.cloud(p, r, i + u * 1.5f, i + 1, snow, 0.6f * bump(u), false);
    }
    // grãos de neve: voam na rajada e depois descem até o chão
    for (int i = 0; i < 34; ++i) {
        float delay = rnd(fx.seed, i, 2) * 600.f;
        float u = (t - delay) / 700.f;
        if (u < 0.f || u > 1.f) continue;
        float reach = 0.35f + 0.65f * rnd(fx.seed, i, 3);
        PointF p = conePt(easeOut(u) * reach, srnd(fx.seed, i, 4));
        p.y += easeIn(u) * ground + std::sin(u * 10.f + i) * 1.5f * k;
        float r = (1.2f + 1.2f * rnd(fx.seed, i, 5)) * k;
        float al = clamp01(u * 5.f) * clamp01((1.f - u) * 4.f);
        cv.disc(PointF(p.x, p.y + 0.6f * k), r * 1.3f, r * 1.3f, 0.f, shadow, 0.5f * al);
        cv.disc(p, r, r, 0.f, snow, al);
    }
    if (t < 200.f) cv.glow(F, 8.f * k, rgb(190, 230, 255), 0.5f * bump(t / 200.f));
    cv.light(conePt(clamp01(t / 700.f), 0.f), snow, (int)(2 * endFade));
}

// Sheer Cold: frio absoluto: geada se alastra sob o alvo, um bloco de cristal de gelo o aprisiona e depois explode em lascas
void fxMv_sheer_cold(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    FxCanvas& bc = *sc.body;
    const float kb = bc.k() * 1.2f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color ice = rgb(170, 225, 255), deep = rgb(30, 95, 180), pale = rgb(225, 245, 255);
    const float endFade = clamp01(((float)fx.duration - t) / 400.f);
    const float grow0 = 350.f, grow1 = 900.f, shatter = 1150.f;
    // brilho gelado em quem usa e um fio de névoa até o alvo
    if (t < 500.f) {
        float u = t / 500.f;
        cv.glow(A, 14.f * k, ice, 0.5f * bump(u));
        for (int i = 0; i < 5; ++i) {
            float v = clamp01(u * 1.6f - i * 0.12f);
            if (v <= 0.f || v >= 1.f) continue;
            PointF p = lerp(A, B, v);
            cv.cloud(p, (4.f + 3.f * i) * k, v * 3.f + i, i, pale, 0.4f * bump(v), false);
        }
    }
    // geada se alastrando sob o alvo: mancha, anel e veios de gelo
    {
        float u = clamp01((t - 200.f) / 600.f);
        float r = (8.f + 24.f * easeOut(u)) * k;
        groundMark(cv, Mat::Ice, feetB, r, u * endFade, fx.seed);
        cv.ring(feetB, r, 2.5f * k, deep, 0.4f * u * endFade, 0.45f, 0.06f, (fx.seed % 97u) * 0.1f, false);
        cv.ring(feetB, r, 1.5f * k, pale, 0.6f * u * endFade, 0.45f, 0.06f, (fx.seed % 97u) * 0.1f);
        for (int i = 0; i < 8; ++i) {
            float an = i / 8.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
            PointF e(feetB.x + std::cos(an) * r * 0.95f, feetB.y + std::sin(an) * r * 0.43f);
            cv.taper({ feetB, e }, 2.5f * k, 0.5f * k, ice, 0.7f * u * endFade);
        }
    }
    // bloco de cristal crescendo em volta do alvo
    if (t > grow0 && t < shatter) {
        float g = easeOut(clamp01((t - grow0) / (grow1 - grow0)));
        float hold = clamp01((shatter - t) / 60.f);
        for (int i = 0; i < 7; ++i) {
            float off = (i - 3) / 3.f;
            float hgt = (sc.halfB * (1.1f + 0.5f * (1.f - std::abs(off))) + 4.f * kb * rnd(fx.seed, i, 2)) * g;
            float w = (5.f + 2.f * rnd(fx.seed, i, 3)) * kb;
            PointF base(feetB.x + off * sc.halfB * 0.85f, feetB.y - 1.f * kb);
            PointF top(base.x + off * 2.f * kb, base.y - hgt);
            PointF mid = lerp(base, top, 0.5f);
            float ang = std::atan2(top.y - base.y, top.x - base.x);
            float len = length(PointF(top.x - base.x, top.y - base.y)) * 0.5f;
            bc.disc(mid, len + 1.5f * kb, w + 1.2f * kb, ang, deep, 0.55f * hold);
            bc.disc(mid, len, w, ang, ice, 0.6f * hold);
            bc.line(PointF(base.x - w * 0.3f, base.y), PointF(top.x - w * 0.3f, top.y + 2.f * kb), 1.4f * kb, WHITE, 0.6f * hold);
        }
        // brilho passando na face do cristal
        float sweep = clamp01((t - grow1 + 150.f) / 250.f);
        if (sweep > 0.f && sweep < 1.f) {
            PointF p(feetB.x - sc.halfB + sweep * sc.halfB * 2.f, feetB.y - sc.halfB * (0.4f + sweep));
            bc.glow(p, 9.f * kb, WHITE, 0.8f * bump(sweep));
        }
        bc.glow(B, sc.halfB * 1.4f, ice, 0.3f * g * hold);
        cv.light(B, ice, (int)(4 * g));
    }
    // estilhaço
    float a = t - shatter;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 90.f) {
            cv.glow(B, 34.f * k, ice, 0.8f * (1.f - a / 90.f));
            cv.glow(B, 12.f * k, WHITE, 1.f - a / 90.f);
        }
        cv.ring(B, (10.f + 36.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.7f * k, ice, 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Ice, fx.color, B, fx.seed + 31u, a, 16, 520.f, 0.15f, 2.6f, 0.45f, feetB.y);
        cv.sparks(B, fx.seed + 5u, 8, a, 400.f, 0.13f, ice, 0.5f);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(a / 500.f);
            PointF p(B.x + srnd(fx.seed, i, 8) * 12.f * k, B.y - u * 14.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, pale, 0.45f * bump(u), false);
        }
        cv.light(B, ice, (int)(6 * (1.f - v)));
    }
}

// Triple Axel: três chutes giratórios em sequência, cada um um arco de gelo cintilante maior que o anterior
void fxMv_triple_axel(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color ice = rgb(160, 222, 255), deep = rgb(40, 110, 200);
    const float endFade = clamp01(((float)fx.duration - t) / 300.f);
    groundMark(cv, Mat::Ice, feetB, 16.f * k, clamp01((t - 800.f) / 200.f) * endFade, fx.seed);
    for (int s = 0; s < 3; ++s) {
        float a = t - 80.f - s * 280.f;
        if (a < 0.f || a > 600.f) continue;
        float grow = 1.f + 0.3f * s;
        float swing = clamp01(a / 160.f);
        float fade = clamp01(1.f - (a - 160.f) / 260.f);
        PointF c(B.x - dir.x * sc.halfB * 0.3f, B.y - sc.halfB * 0.1f);
        float R = (13.f * grow) * k;
        float base = (s % 2 ? PI : 0.f) + srnd(fx.seed, s, 1) * 0.4f;
        float sgn = (s % 2 ? -1.f : 1.f);
        // arco do chute: faixa que gira em volta do alvo
        std::vector<PointF> arc;
        float headAng = base + sgn * swing * 1.6f * PI;
        for (int j = 0; j < 12; ++j) {
            float an = headAng - sgn * j * 0.14f * PI * std::min(1.f, swing * 2.f);
            arc.emplace_back(c.x + std::cos(an) * R, c.y + std::sin(an) * R * 0.5f);
        }
        cv.taper(arc, 7.f * k, 0.8f * k, deep, 0.6f * fade, false);
        cv.taper(arc, 5.f * k, 0.5f * k, ice, 0.95f * fade);
        cv.glow(arc[0], 4.f * k, WHITE, 0.9f * fade);
        // cintilas soltas atrás do pé
        for (int j = 0; j < 5; ++j) {
            PointF p = arc[std::min((size_t)(2 + j * 2), arc.size() - 1)];
            p.y += srnd(fx.seed, s * 9 + j, 2) * 3.f * k - (a * 0.01f) * k;
            cv.glow(p, 2.5f * k, ice, 0.8f * fade * rnd(fx.seed, s * 9 + j, 3));
        }
        // impacto quando o arco fecha
        float h = a - 160.f;
        if (h >= 0.f) {
            float v = clamp01(h / 380.f);
            PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y);
            if (h < 60.f) {
                cv.glow(hit, (14.f + 6.f * s) * k, ice, 0.75f * (1.f - h / 60.f));
                cv.glow(hit, 5.f * k, WHITE, 1.f - h / 60.f);
            }
            cv.ring(hit, (4.f + 16.f * grow * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, ice, 0.75f * (1.f - v), 0.6f);
            burst(cv, Mat::Ice, fx.color, hit, fx.seed + s * 19u, h, 4 + s * 3, 420.f, 0.09f + 0.02f * s, 1.6f, 0.45f, feetB.y);
            cv.light(hit, ice, (int)((2 + s) * (1.f - v)));
        }
    }
}

// Attract: corações cor-de-rosa flutuam ondulando até o alvo, rodeiam sua cabeça e estouram em brilhos
void fxMv_attract(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color pink = rgb(255, 110, 170), rim = rgb(170, 30, 90), soft = rgb(255, 180, 210);
    const float travel = std::max(300.f, L / k * 2.2f);
    // coração: dois lóbulos inclinados que se encontram em ponta embaixo, com contorno e reflexo
    auto heart = [&](const PointF& p, float s, float alpha, float tilt) {
        float ca = std::cos(tilt), sa = std::sin(tilt);
        auto rot = [&](float x, float y) { return PointF(p.x + x * ca - y * sa, p.y + x * sa + y * ca); };
        cv.disc(rot(-0.32f * s, 0.f), 0.98f * s, 0.6f * s, 0.85f + tilt, rim, alpha);
        cv.disc(rot(0.32f * s, 0.f), 0.98f * s, 0.6f * s, PI - 0.85f + tilt, rim, alpha);
        cv.disc(rot(-0.32f * s, 0.f), 0.82f * s, 0.46f * s, 0.85f + tilt, pink, alpha);
        cv.disc(rot(0.32f * s, 0.f), 0.82f * s, 0.46f * s, PI - 0.85f + tilt, pink, alpha);
        cv.disc(rot(-0.4f * s, -0.25f * s), 0.22f * s, 0.15f * s, 0.f, WHITE, 0.8f * alpha, true);
    };
    if (t < 200.f) cv.glow(A, 12.f * k, soft, 0.5f * bump(t / 200.f));
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 90.f;
        if (a < 0.f) continue;
        float s = (4.f + 1.5f * rnd(fx.seed, i, 1)) * k;
        float wav = srnd(fx.seed, i, 2) * 10.f * k;
        if (a < travel) {
            float u = a / travel;
            PointF p = lerp(A, PointF(B.x, B.y - sc.halfB * 0.6f), easeOut(u));
            float w = std::sin(u * PI * 2.f + i) * wav;
            p = PointF(p.x + perp.x * w, p.y + perp.y * w - bump(u) * 8.f * k);
            cv.glow(p, s * 1.8f, soft, 0.35f);
            heart(p, s, clamp01(u * 5.f), std::sin(a * 0.01f + i) * 0.3f);
            continue;
        }
        // rodeia a cabeça do alvo e estoura
        float h = a - travel;
        float orbit = 420.f;
        PointF head(B.x, B.y - sc.halfB * 0.9f);
        if (h < orbit) {
            float an = i / 5.f * 2.f * PI + h * 0.008f;
            float r = (12.f + 4.f * std::sin(h * 0.01f)) * k;
            PointF p(head.x + std::cos(an) * r, head.y + std::sin(an) * r * 0.45f - bump(h / orbit) * 3.f * k);
            cv.glow(p, s * 1.6f, soft, 0.3f);
            heart(p, s * (1.f - 0.25f * h / orbit), 1.f, std::sin(h * 0.012f + i) * 0.25f);
            cv.light(p, pink, 1);
            continue;
        }
        float e = h - orbit;
        if (e > 400.f) continue;
        float an = i / 5.f * 2.f * PI + orbit * 0.008f;
        PointF p(head.x + std::cos(an) * 12.f * k, head.y + std::sin(an) * 12.f * k * 0.45f);
        float v = clamp01(e / 300.f);
        if (e < 60.f) cv.glow(p, 10.f * k, pink, 0.7f * (1.f - e / 60.f));
        cv.ring(p, (2.f + 8.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, pink, 0.8f * (1.f - v));
        cv.sparks(p, fx.seed + i * 11u, 5, e, 380.f, 0.07f, pink, 0.6f, 0.0003f);
    }
    // brilho rosado no alvo encantado
    float charm = clamp01((t - travel) / 200.f) * clamp01(((float)fx.duration - t) / 300.f);
    cv.glow(B, sc.halfB * 1.3f, soft, 0.25f * charm);
}

// Barrage: bolas arredondadas arremessadas em arco caem sobre a área do alvo, quicam e levantam poeira
void fxMv_barrage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = (float)std::max(1, fx.size) * sc.S * 0.75f;
    const Color shell = rgb(240, 225, 195), rim = rgb(140, 105, 70), dust = rgb(200, 185, 160);
    for (int i = 0; i < 9; ++i) {
        float a = t - i * 85.f;
        if (a < 0.f) continue;
        float an = rnd(fx.seed, i, 1) * 2.f * PI;
        float rr = (i == 0 ? 0.f : std::sqrt(rnd(fx.seed, i, 2))) * R;
        PointF land(feetB.x + std::cos(an) * rr, feetB.y + std::sin(an) * rr * 0.55f);
        PointF start(A.x, A.y - sc.halfA * 0.4f);
        float dist = length(PointF(land.x - start.x, land.y - start.y));
        float travel = std::max(320.f, dist / k * 2.f);
        float arcH = std::max(30.f * k, dist * 0.45f);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(start, PointF(land.x, land.y - 5.f * k), u);
            p.y -= bump(u) * arcH;
            return p;
        };
        float sz = (5.f + 1.5f * rnd(fx.seed, i, 3)) * k;
        if (a < travel) {
            float u = a / travel;
            PointF p = at(a);
            // sombra no chão crescendo
            cv.shade(land, sz * (0.5f + 0.7f * u), sz * 0.35f * (0.5f + 0.7f * u), rgb(30, 25, 20), 0.35f * u);
            cv.taper(trailPath(at, a, 14.f, 5), sz * 1.2f, 0.5f * k, WHITE, 0.3f, false);
            cv.disc(p, sz + 1.2f * k, sz * 1.1f + 1.2f * k, 0.f, rim, 0.95f);
            cv.disc(p, sz, sz * 1.1f, 0.f, shell, 1.f);
            cv.disc(PointF(p.x - sz * 0.35f, p.y - sz * 0.4f), sz * 0.35f, sz * 0.28f, -0.5f, WHITE, 0.85f, true);
            continue;
        }
        float h = a - travel;
        if (h > 650.f) continue;
        // pequeno quique e some
        float bq = clamp01(h / 260.f);
        if (bq < 1.f) {
            PointF p(land.x + std::cos(an) * 4.f * k * bq, land.y - 5.f * k - bump(bq) * 9.f * k);
            float al = 1.f - bq;
            cv.disc(p, sz + 1.2f * k, sz * 1.1f + 1.2f * k, 0.f, rim, 0.95f * al);
            cv.disc(p, sz, sz * 1.1f, 0.f, shell, al);
        }
        float v = clamp01(h / 400.f);
        if (h < 50.f) cv.glow(PointF(land.x, land.y - 4.f * k), 12.f * k, rgb(255, 240, 210), 0.6f * (1.f - h / 50.f));
        cv.ring(land, (4.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rim, 0.5f * (1.f - v), 0.45f, 0.f, 0.f, false);
        for (int j = 0; j < 3; ++j) {
            float u = clamp01(h / 600.f);
            PointF p(land.x + srnd(fx.seed, i * 5 + j, 4) * 7.f * k, land.y - 2.f * k - u * 8.f * k);
            cv.cloud(p, (4.f + 7.f * u) * k, j + u, j, dust, 0.5f * bump(u), false);
        }
        burst(cv, Mat::Normal, fx.color, PointF(land.x, land.y - 3.f * k), fx.seed + i * 7u, h, 4, 420.f, 0.07f, 1.4f, 0.6f, land.y);
        groundMark(cv, Mat::Normal, land, 7.f * k, clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed + i);
    }
}

// Bide: quem usa treme guardando energia (aura que pulsa e anéis que se fecham nele), depois solta tudo num disparo no alvo
void fxMv_bide(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    FxCanvas& sf = *sc.self;
    const float ks = sf.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color hot = rgb(255, 120, 70), core = rgb(255, 230, 180), deep = rgb(170, 40, 30);
    const float charge = 950.f;
    if (t < charge + 120.f) {
        float u = clamp01(t / charge);
        float shake = std::sin(t * 0.25f) * 1.2f * ks * u;
        PointF c(A.x + shake, A.y);
        float rel = t > charge ? clamp01(1.f - (t - charge) / 120.f) : 1.f;
        // aura vermelha pulsando cada vez mais rápido
        float pulse = 0.5f + 0.5f * std::sin(t * (0.01f + 0.03f * u));
        sf.glow(c, sc.halfA * (1.2f + 0.3f * pulse), hot, (0.25f + 0.35f * u) * rel);
        sf.glow(c, sc.halfA * 0.6f, core, (0.2f + 0.4f * u * pulse) * rel);
        // anéis se fechando (energia sendo guardada)
        for (int r = 0; r < 3; ++r) {
            float v = std::fmod(t / 330.f + r / 3.f, 1.f);
            float rad = sc.halfA * (1.8f - 1.4f * easeIn(v));
            sf.ring(c, rad, 2.5f * ks, deep, 0.35f * bump(v) * rel, 0.6f, 0.f, 0.f, false);
            sf.ring(c, rad, 1.6f * ks, hot, 0.7f * bump(v) * rel, 0.6f);
        }
        // pó vibrando no chão
        cv.shade(feetA, sc.halfA * 0.9f, sc.halfA * 0.35f, rgb(90, 30, 20), 0.25f * u * rel);
        cv.light(c, hot, (int)(1 + 3 * u));
    }
    // descarga
    float a = t - charge;
    if (a >= 0.f) {
        float go = 140.f;
        if (a < go + 200.f) {
            float head = clamp01(a / go);
            float fade = clamp01(1.f - (a - go) / 200.f);
            PointF front = lerp(A, B, head);
            cv.taper({ front, lerp(A, front, 0.5f), A }, 16.f * k, 6.f * k, deep, 0.45f * fade, false);
            cv.taper({ front, lerp(A, front, 0.5f), A }, 12.f * k, 4.f * k, hot, 0.9f * fade);
            cv.taper({ front, A }, 5.f * k, 2.f * k, core, fade);
            cv.light(front, hot, 4);
        }
        float h = a - go;
        if (h >= 0.f) {
            float v = clamp01(h / 500.f);
            if (h < 90.f) {
                cv.glow(B, 30.f * k, hot, 0.8f * (1.f - h / 90.f));
                cv.glow(B, 10.f * k, core, 1.f - h / 90.f);
            }
            cv.ring(B, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, hot, 0.85f * (1.f - v), 0.6f);
            cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, deep, 0.5f * (1.f - v), 0.4f, 0.f, 0.f, false);
            cv.sparks(B, fx.seed + 3u, 10, h, 420.f, 0.13f, hot, 0.5f);
            burst(cv, Mat::Normal, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7u, h, 6, 500.f, 0.09f, 1.6f, 0.6f, feetB.y);
            scorch(cv, feetB, 12.f * k, clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
            cv.light(B, hot, (int)(6 * (1.f - v)));
        }
    }
}

// Bind: uma faixa grossa sobe em espiral enrolando o corpo do alvo e aperta em pulsos
void fxMv_bind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& bc = *sc.body;
    const float kb = bc.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color band = rgb(215, 170, 110), rim = rgb(100, 70, 40), shine = rgb(255, 235, 200);
    const float wrap = 380.f;
    const float fade = clamp01(((float)fx.duration - t) / 280.f);
    const float grow = easeOut(clamp01(t / wrap));
    // aperto: o raio encolhe e pulsa
    float squeeze = clamp01((t - wrap) / 250.f);
    float pulse = t > wrap ? 0.08f * std::max(0.f, std::sin((t - wrap) * 0.02f)) : 0.f;
    float R = sc.halfB * (1.05f - 0.3f * squeeze - pulse);
    const int N = 26;
    const float turns = 2.6f;
    std::vector<PointF> back, front;
    int shown = (int)(N * grow);
    for (int i = 0; i <= shown; ++i) {
        float u = (float)i / N;
        float an = u * turns * 2.f * PI + 0.5f;
        PointF p(B.x + std::cos(an) * R, feetB.y - 2.f * kb - u * sc.halfB * 1.7f + std::sin(an) * R * 0.3f);
        if (std::sin(an) < 0.f) back.push_back(p); else front.push_back(p);
    }
    cv.shade(feetB, sc.halfB * 1.f, sc.halfB * 0.35f, rgb(40, 30, 20), 0.3f * grow * fade);
    // trechos atrás do corpo, mais escuros; depois os da frente
    for (size_t i = 0; i < back.size(); ++i)
        bc.disc(back[i], 3.5f * kb, 2.8f * kb, 0.f, darker(band, 0.6f), 0.8f * fade);
    for (int i = 0; i + 1 <= shown; ++i) {
        float u0 = (float)i / N, u1 = (float)(i + 1) / N;
        float a0 = u0 * turns * 2.f * PI + 0.5f, a1 = u1 * turns * 2.f * PI + 0.5f;
        if (std::sin(a0) < 0.f && std::sin(a1) < 0.f) continue;
        PointF p0(B.x + std::cos(a0) * R, feetB.y - 2.f * kb - u0 * sc.halfB * 1.7f + std::sin(a0) * R * 0.3f);
        PointF p1(B.x + std::cos(a1) * R, feetB.y - 2.f * kb - u1 * sc.halfB * 1.7f + std::sin(a1) * R * 0.3f);
        bc.line(p0, p1, 6.f * kb, rim, 0.9f * fade, false);
        bc.line(p0, p1, 4.2f * kb, band, fade, false);
        bc.line(PointF(p0.x, p0.y - 1.f * kb), PointF(p1.x, p1.y - 1.f * kb), 1.2f * kb, shine, 0.6f * fade);
    }
    // marcas de pressão a cada aperto
    if (t > wrap) {
        float ph = std::fmod((t - wrap) / 314.f, 1.f);
        for (int i = 0; i < 4; ++i) {
            float an = i / 4.f * 2.f * PI + 0.4f;
            PointF o(B.x + std::cos(an) * sc.halfB * 1.5f, B.y + std::sin(an) * sc.halfB * 0.9f);
            PointF inner(lerp(o, B, 0.35f + 0.2f * ph));
            bc.taper({ inner, o }, 3.f * kb, 0.6f * kb, rim, 0.7f * bump(ph) * fade, false);
        }
    }
}

// Body Slam: quem usa salta, a sombra cresce sobre o alvo e o corpo despenca: estrondo, onda de choque, poeira e rachaduras
void fxMv_body_slam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float drop = 360.f;
    const Color dust = rgb(195, 180, 155), crack = rgb(70, 55, 40);
    const float endFade = clamp01(((float)fx.duration - t) / 350.f);
    const float bodyR = std::max(sc.halfA, 12.f * k);
    if (t < drop) {
        float u = t / drop;
        // poeira do impulso
        if (u < 0.5f) {
            for (int i = 0; i < 4; ++i) {
                float v = u * 2.f;
                PointF p(feetA.x + srnd(fx.seed, i, 1) * 10.f * k, feetA.y - v * 6.f * k);
                cv.cloud(p, (4.f + 5.f * v) * k, i + v, i, dust, 0.45f * bump(v), false);
            }
        }
        // sombra de quem cai crescendo sobre o alvo
        cv.shade(feetB, bodyR * (0.4f + 0.9f * u), bodyR * 0.4f * (0.4f + 0.9f * u), rgb(20, 15, 10), 0.5f * u);
        // vulto do corpo no ar: arco que sobe e mergulha
        float arcH = 50.f * k;
        PointF p = lerp(A, PointF(B.x, B.y - sc.halfB * 0.4f), easeIn(u));
        p.y -= bump(std::min(1.f, u * 1.3f)) * arcH;
        cv.taper(trailPath([&](float ms) {
            float uu = clamp01(ms / drop);
            PointF q = lerp(A, PointF(B.x, B.y - sc.halfB * 0.4f), easeIn(uu));
            q.y -= bump(std::min(1.f, uu * 1.3f)) * arcH;
            return q;
        }, t, 18.f, 6), bodyR * 1.3f, 4.f * k, WHITE, 0.35f * u, false);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 2) * bodyR;
            cv.taper({ PointF(p.x + lane, p.y - 2.f * k), PointF(p.x + lane * 0.8f, p.y - (12.f + 10.f * rnd(fx.seed, i, 3)) * k) },
                     2.5f * k, 0.3f * k, rgb(110, 110, 120), 0.6f * u);
        }
    }
    float a = t - drop;
    if (a < 0.f) return;
    float v = clamp01(a / 550.f);
    if (a < 80.f) {
        cv.glow(B, 32.f * k, WHITE, 0.55f * (1.f - a / 80.f));
        cv.glow(B, 10.f * k, rgb(255, 245, 220), 1.f - a / 80.f);
    }
    // rachaduras no chão
    for (int c = 0; c < 8; ++c) {
        float an = c / 8.f * 2.f * PI + srnd(fx.seed, c, 4) * 0.3f;
        float len = (14.f + 10.f * rnd(fx.seed, c, 5)) * k * easeOut(clamp01(a / 100.f));
        PointF m(feetB.x + std::cos(an + 0.15f) * len * 0.5f, feetB.y + std::sin(an + 0.15f) * len * 0.22f);
        PointF e(feetB.x + std::cos(an) * len, feetB.y + std::sin(an) * len * 0.45f);
        cv.polyline({ feetB, m, e }, 2.5f * k, crack, 0.75f * endFade, false);
    }
    groundMark(cv, Mat::Ground, feetB, 18.f * k, clamp01(a / 100.f) * endFade, fx.seed);
    // ondas de choque no chão
    cv.ring(feetB, (8.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 0.6f * k, crack, 0.45f * (1.f - v), 0.42f, 0.f, 0.f, false);
    cv.ring(feetB, (6.f + 34.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, WHITE, 0.6f * (1.f - v), 0.42f);
    // poeira em anel
    for (int i = 0; i < 12; ++i) {
        float u = clamp01((a - (i % 3) * 25.f) / 750.f);
        if (u <= 0.f) continue;
        float an = i / 12.f * 2.f * PI;
        PointF p(feetB.x + std::cos(an) * (6.f + 26.f * easeOut(u)) * k, feetB.y + std::sin(an) * (3.f + 12.f * easeOut(u)) * k - u * 10.f * k);
        cv.cloud(p, (6.f + 11.f * u) * k, i + u, i, dust, 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 11u, a, 10, 600.f, 0.11f, 1.8f, 0.7f, feetB.y);
}

// Boomburst: estrondo sonoro gigante em volta de quem usa: anéis grossos de som se abrem em sequência levantando poeira
void fxMv_boomburst(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float R = (float)std::max(1, fx.size) * sc.S;
    const Color wave = rgb(235, 225, 255), rim = rgb(120, 90, 170), dust = rgb(190, 178, 160);
    // carga curta: ar sendo puxado
    if (t < 220.f) {
        float u = t / 220.f;
        cv.ring(A, (30.f - 22.f * u) * k, 2.5f * k, rim, 0.6f * u, 0.8f);
        cv.glow(A, 12.f * k, wave, 0.6f * u);
    }
    float a = t - 220.f;
    if (a < 0.f) return;
    if (a < 100.f) {
        cv.glow(A, 40.f * k, wave, 0.7f * (1.f - a / 100.f));
        cv.glow(A, 14.f * k, WHITE, 1.f - a / 100.f);
    }
    // anéis de som (contorno escuro + faixa clara), alguns em pé (no ar), outros deitados (no chão)
    for (int r = 0; r < 5; ++r) {
        float h = a - r * 110.f;
        if (h < 0.f) continue;
        float v = clamp01(h / 650.f);
        if (v >= 1.f) continue;
        float rad = (10.f * k) + (R - 10.f * k) * easeOut(v);
        float w = (6.f - 3.f * v) * k;
        float al = 1.f - v;
        cv.ring(A, rad, w + 2.f * k, rim, 0.45f * al, 0.75f, 0.03f, r + a * 0.01f, false);
        cv.ring(A, rad, w, wave, 0.85f * al, 0.75f, 0.03f, r + a * 0.01f);
        cv.ring(feetA, rad * 0.95f, w * 0.7f, rim, 0.35f * al, 0.42f, 0.f, 0.f, false);
    }
    // arcos de som saindo em leque (oito direções)
    for (int i = 0; i < 8; ++i) {
        float v = clamp01((a - (i % 2) * 60.f) / 500.f);
        if (v <= 0.f || v >= 1.f) continue;
        float base = i / 8.f * 2.f * PI;
        float rad = (14.f * k) + R * 0.85f * easeOut(v);
        std::vector<PointF> arc;
        for (int j = 0; j <= 5; ++j) {
            float an = base - 0.25f + 0.5f * j / 5.f;
            arc.emplace_back(A.x + std::cos(an) * rad, A.y + std::sin(an) * rad * 0.75f);
        }
        cv.polyline(arc, 3.f * k, rim, 0.6f * (1.f - v), false);
        cv.polyline(arc, 2.f * k, WHITE, 0.8f * (1.f - v));
    }
    // poeira levantada pelo chão
    for (int i = 0; i < 14; ++i) {
        float u = clamp01((a - 60.f) / 900.f);
        if (u <= 0.f) continue;
        float an = i / 14.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
        float rr = (0.3f + 0.7f * easeOut(u)) * R;
        PointF p(feetA.x + std::cos(an) * rr, feetA.y + std::sin(an) * rr * 0.45f - u * 8.f * k);
        cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, dust, 0.45f * bump(u), false);
    }
    groundMark(cv, Mat::Normal, feetA, R * 0.6f, clamp01(a / 150.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    cv.light(A, wave, (int)(5 * clamp01(1.f - a / 600.f)));
}

// Chip Away: sequência de golpes curtos e precisos em pontos diferentes do alvo, cada um lascando fragmentos
void fxMv_chip_away(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color edge = rgb(255, 235, 170), rim = rgb(120, 90, 50);
    for (int s = 0; s < 5; ++s) {
        float a = t - s * 120.f;
        if (a < 0.f || a > 450.f) continue;
        PointF hit(B.x + srnd(fx.seed, s, 1) * sc.halfB * 0.6f - dir.x * sc.halfB * 0.3f, B.y + srnd(fx.seed, s, 2) * sc.halfB * 0.6f);
        // golpe rápido chegando: risco curto
        if (a < 70.f) {
            float u = a / 70.f;
            PointF from(hit.x - dir.x * 22.f * k + perp.x * srnd(fx.seed, s, 3) * 8.f * k, hit.y - dir.y * 22.f * k + perp.y * srnd(fx.seed, s, 3) * 8.f * k);
            PointF p = lerp(from, hit, u);
            cv.taper({ p, from }, 4.f * k, 0.5f * k, rim, 0.5f, false);
            cv.taper({ p, from }, 2.6f * k, 0.3f * k, edge, 0.9f);
            continue;
        }
        float h = a - 70.f;
        float v = clamp01(h / 300.f);
        // estalo em X
        float rot = rnd(fx.seed, s, 4) * PI;
        float len = (7.f + 4.f * (1.f - v)) * k;
        for (int c = 0; c < 2; ++c) {
            float an = rot + c * PI * 0.5f;
            PointF o(std::cos(an) * len, std::sin(an) * len);
            cv.line(PointF(hit.x - o.x, hit.y - o.y), PointF(hit.x + o.x, hit.y + o.y), 3.5f * k, rim, 0.5f * (1.f - v), false);
            cv.line(PointF(hit.x - o.x, hit.y - o.y), PointF(hit.x + o.x, hit.y + o.y), 2.5f * k, edge, 1.f - v);
        }
        if (h < 50.f) cv.glow(hit, 10.f * k, edge, 0.7f * (1.f - h / 50.f));
        // lascas
        burst(cv, Mat::Rock, fx.color, hit, fx.seed + s * 29u, h, 5, 380.f, 0.09f, 1.2f, 0.5f, feetB.y);
        cv.light(hit, edge, (int)(2 * (1.f - v)));
    }
    groundMark(cv, Mat::Normal, feetB, 9.f * k, clamp01((t - 300.f) / 200.f) * clamp01(((float)fx.duration - t) / 250.f), fx.seed);
}

// Comet Punch: rajada de socos: cada punho voa com cauda de cometa luminosa e estoura em estrela de impacto no alvo
void fxMv_comet_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = std::max(70.f, L / k * 0.9f);
    const Color skin = rgb(245, 215, 170), rim = rgb(130, 80, 40);
    for (int s = 0; s < 5; ++s) {
        float a = t - s * 140.f;
        if (a < 0.f) continue;
        float lane = srnd(fx.seed, s, 1) * sc.halfB * 0.5f;
        PointF target(B.x + perp.x * lane - dir.x * sc.halfB * 0.4f, B.y + perp.y * lane - dir.y * sc.halfB * 0.3f + srnd(fx.seed, s, 2) * 3.f * k);
        PointF start(A.x + perp.x * lane * 0.3f, A.y + perp.y * lane * 0.3f);
        auto at = [&](float ms) { return lerp(start, target, easeOut(clamp01(ms / travel))); };
        if (a < travel) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 9.f, 7), 14.f * k, rgb(255, 170, 80), rgb(255, 220, 140), WHITE, 0.9f);
            // punho: bloco arredondado com nós dos dedos
            cv.disc(p, 6.f * k, 5.f * k, ang, rim, 1.f);
            cv.disc(p, 5.f * k, 4.f * k, ang, skin, 1.f);
            for (int j = -1; j <= 1; ++j) {
                PointF kn(p.x + dir.x * 3.f * k + perp.x * j * 2.6f * k, p.y + dir.y * 3.f * k + perp.y * j * 2.6f * k);
                cv.disc(kn, 1.3f * k, 1.3f * k, 0.f, darker(skin, 0.75f), 0.9f);
            }
            cv.light(p, rgb(255, 190, 100), 1);
            continue;
        }
        float h = a - travel;
        if (h > 420.f) continue;
        float v = clamp01(h / 320.f);
        if (h < 60.f) {
            cv.glow(target, 16.f * k, rgb(255, 210, 120), 0.75f * (1.f - h / 60.f));
            cv.glow(target, 5.f * k, WHITE, 1.f - h / 60.f);
        }
        // estrela de impacto (raios curtos)
        for (int r = 0; r < 6; ++r) {
            float an = r / 6.f * 2.f * PI + rnd(fx.seed, s, 3);
            float r0 = (3.f + 6.f * easeOut(v)) * k, r1 = r0 + 7.f * k * (1.f - v);
            PointF p0(target.x + std::cos(an) * r0, target.y + std::sin(an) * r0);
            PointF p1(target.x + std::cos(an) * r1, target.y + std::sin(an) * r1);
            cv.line(p0, p1, 3.5f * k, rim, 0.45f * (1.f - v), false);
            cv.line(p0, p1, 2.5f * k, rgb(255, 225, 150), 1.f - v);
        }
        burst(cv, Mat::Normal, fx.color, target, fx.seed + s * 7u, h, 3, 320.f, 0.07f, 1.2f, 0.4f, feetB.y);
        cv.light(target, rgb(255, 190, 100), (int)(3 * (1.f - v)));
    }
}

// Constrict: faixas de pressão se fecham em três alturas do corpo do alvo, espremendo em pulsos com marcas de tensão
void fxMv_constrict(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& bc = *sc.body;
    const float kb = bc.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color band = rgb(190, 140, 90), rim = rgb(85, 55, 30), strain = rgb(230, 70, 60);
    const float fade = clamp01(((float)fx.duration - t) / 260.f);
    cv.shade(feetB, sc.halfB * 0.9f, sc.halfB * 0.3f, rgb(30, 20, 10), 0.3f * clamp01(t / 200.f) * fade);
    for (int r = 0; r < 3; ++r) {
        float a = t - r * 80.f;
        if (a < 0.f) continue;
        float close = easeOut(clamp01(a / 280.f));
        float pulse = a > 280.f ? 0.12f * std::max(0.f, std::sin((a - 280.f) * 0.022f)) : 0.f;
        float rad = sc.halfB * (1.9f - 1.0f * close - pulse);
        PointF c(B.x, B.y + (r - 1) * sc.halfB * 0.55f);
        bc.ring(c, rad, 6.f * kb, rim, 0.85f * fade, 0.32f, 0.f, 0.f, false);
        bc.ring(c, rad, 4.f * kb, band, fade, 0.32f, 0.f, 0.f, false);
        bc.ring(PointF(c.x, c.y - 1.f * kb), rad, 1.2f * kb, rgb(255, 225, 190), 0.6f * fade, 0.32f);
        // marcas de tensão saindo da faixa em cada aperto
        if (pulse > 0.04f) {
            for (int s = 0; s < 2; ++s) {
                float sx = (s ? 1.f : -1.f);
                PointF o(c.x + sx * rad, c.y);
                bc.taper({ PointF(o.x + sx * 2.f * kb, o.y), PointF(o.x + sx * 8.f * kb, o.y - 3.f * kb) }, 2.5f * kb, 0.5f * kb, strain, pulse * 6.f * fade);
                bc.taper({ PointF(o.x + sx * 2.f * kb, o.y), PointF(o.x + sx * 8.f * kb, o.y + 3.f * kb) }, 2.5f * kb, 0.5f * kb, strain, pulse * 6.f * fade);
            }
        }
    }
    // dano do aperto: clarão avermelhado no corpo
    float hurt = t > 400.f ? 0.5f + 0.5f * std::sin((t - 400.f) * 0.022f) : 0.f;
    bc.glow(B, sc.halfB * 0.8f, strain, 0.2f * hurt * fade);
}

// Covet: quem usa chega saltitante deixando brilhos rosados e dourados, puxa um objeto reluzente do alvo e o leva de volta
void fxMv_covet(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color pink = rgb(255, 140, 190), gold = rgb(255, 205, 70), goldRim = rgb(150, 95, 20);
    const float reach = 260.f, back = 450.f;
    // investida brincalhona com rastro de brilhos
    if (t < reach + 100.f) {
        float u = clamp01(t / reach);
        float fade = clamp01(1.f - (t - reach) / 100.f);
        PointF front = lerp(A, B, u * 0.85f);
        front.y -= bump(u) * 8.f * k;
        cv.taper({ front, lerp(A, front, 0.5f), A }, 10.f * k, 2.f * k, pink, 0.4f * fade);
        for (int i = 0; i < 6; ++i) {
            float v = (i + 0.5f) / 6.f * u;
            PointF p = lerp(A, B, v * 0.85f);
            p.x += perp.x * srnd(fx.seed, i, 1) * 8.f * k;
            p.y += perp.y * srnd(fx.seed, i, 1) * 8.f * k - bump(v) * 8.f * k;
            float tw = 0.5f + 0.5f * std::sin(t * 0.03f + i * 1.7f);
            cv.line(PointF(p.x - 3.f * k, p.y), PointF(p.x + 3.f * k, p.y), 2.5f * k, i % 2 ? gold : pink, tw * fade);
            cv.line(PointF(p.x, p.y - 3.f * k), PointF(p.x, p.y + 3.f * k), 2.5f * k, i % 2 ? gold : pink, tw * fade);
        }
    }
    // toque no alvo
    float a = t - reach;
    if (a >= 0.f && a < 300.f) {
        float v = a / 300.f;
        if (a < 60.f) cv.glow(B, 14.f * k, pink, 0.6f * (1.f - a / 60.f));
        cv.ring(B, (4.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, pink, 0.7f * (1.f - v), 0.7f);
    }
    // o objeto reluzente sai do alvo e volta em arco até quem usa
    if (a >= 40.f) {
        float h = a - 40.f;
        float u = clamp01(h / back);
        auto at = [&](float ms) {
            float uu = clamp01(ms / back);
            PointF p = lerp(B, A, easeIn(uu) * 0.6f + uu * 0.4f);
            p.y -= bump(uu) * 22.f * k + 6.f * k;
            return p;
        };
        float fade = clamp01(((float)fx.duration - t) / 200.f);
        PointF p = at(h);
        if (u < 1.f) cv.taper(trailPath(at, h, 14.f, 6), 6.f * k, 0.5f * k, gold, 0.6f);
        else p = PointF(A.x, A.y - sc.halfA * 0.9f - 4.f * k);
        float spin = h * 0.012f;
        cv.glow(p, 10.f * k, gold, 0.45f * fade);
        cv.disc(p, 4.6f * k, 4.6f * k * (0.4f + 0.6f * std::abs(std::cos(spin))), 0.f, goldRim, fade);
        cv.disc(p, 3.6f * k, 3.6f * k * (0.4f + 0.6f * std::abs(std::cos(spin))), 0.f, gold, fade);
        cv.disc(PointF(p.x - 1.2f * k, p.y - 1.2f * k), 1.2f * k, 0.9f * k, 0.f, WHITE, 0.9f * fade, true);
        // cintilada de quatro pontas
        float tw = 0.5f + 0.5f * std::sin(h * 0.04f);
        cv.line(PointF(p.x - 7.f * k * tw, p.y), PointF(p.x + 7.f * k * tw, p.y), 2.5f * k, WHITE, 0.8f * fade);
        cv.line(PointF(p.x, p.y - 7.f * k * tw), PointF(p.x, p.y + 7.f * k * tw), 2.5f * k, WHITE, 0.8f * fade);
        cv.light(p, gold, 2);
        if (u >= 1.f) cv.sparks(p, fx.seed + 3u, 6, h - back, 360.f, 0.06f, gold, 0.6f, 0.0003f);
    }
}

// Crush Claw: três garras grossas rasgam o alvo em diagonal e o esmagam: sulcos escuros, estalo de pressão e lascas
void fxMv_crush_claw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color edge = rgb(255, 240, 220), rim = rgb(90, 40, 30), gouge = rgb(150, 30, 30);
    const float swipe = 150.f;
    const float lead = 120.f;
    const float span = std::max(sc.halfB * 1.3f, 16.f * k);
    // mão se erguendo antes do golpe
    if (t < lead) cv.glow(PointF(A.x, A.y - sc.halfA * 0.3f), 10.f * k, rgb(255, 200, 160), 0.5f * bump(t / lead));
    float a = t - lead;
    if (a < 0.f) return;
    float draw = easeOut(clamp01(a / swipe));
    float fade = clamp01(1.f - (a - swipe - 150.f) / 350.f);
    for (int c = -1; c <= 1; ++c) {
        float off = c * 7.f * k;
        PointF p0(B.x + span * 0.6f + off * 0.7f, B.y - span * 0.8f + off * 0.7f);
        PointF p1(B.x - span * 0.6f + off * 0.7f, B.y + span * 0.7f + off * 0.7f);
        PointF mid = lerp(p0, p1, 0.5f);
        mid = PointF(mid.x - 3.f * k, mid.y - 2.f * k);
        std::vector<PointF> pts;
        for (int j = 0; j <= 6; ++j) {
            float u = draw * (1.f - j / 6.f);
            PointF q = lerp(lerp(p0, mid, u), lerp(mid, p1, u), u);
            pts.push_back(q);
        }
        cv.taper(pts, 9.f * k, 2.f * k, rim, 0.8f * fade, false);
        cv.taper(pts, 6.f * k, 1.2f * k, gouge, 0.9f * fade, false);
        cv.taper(pts, 2.6f * k, 0.5f * k, edge, fade);
    }
    // esmagamento
    float h = a - swipe;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        if (h < 70.f) {
            cv.glow(B, 22.f * k, rgb(255, 190, 160), 0.6f * (1.f - h / 70.f));
            cv.glow(B, 7.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(B, (20.f - 12.f * easeOut(v)) * k, 3.f * k, rim, 0.6f * (1.f - v), 0.7f, 0.f, 0.f, false);
        cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, edge, 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Rock, fx.color, B, fx.seed + 13u, h, 8, 480.f, 0.1f, 1.6f, 0.5f, feetB.y);
        groundMark(cv, Mat::Normal, feetB, 12.f * k, clamp01(h / 120.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
        cv.light(B, rgb(255, 200, 170), (int)(3 * (1.f - v)));
    }
}

// Cut: um único corte limpo em meia-lua, de fio metálico azulado, que fica no ar um instante e se desfaz com faíscas
void fxMv_cut(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color steel = rgb(185, 215, 240), rim = rgb(40, 60, 95);
    const float swing = 130.f;
    const float R = std::max(sc.halfB * 1.2f, 15.f * k);
    PointF c(B.x - dir.x * sc.halfB * 0.4f, B.y);
    float base = -2.3f + srnd(fx.seed, 0, 1) * 0.3f;
    float sweep = 2.2f;
    float u = easeOut(clamp01(t / swing));
    float fade = clamp01(1.f - (t - swing - 120.f) / 300.f);
    if (fade <= 0.f) return;
    std::vector<PointF> arc;
    for (int j = 0; j <= 12; ++j) {
        float an = base + sweep * u * (1.f - j / 12.f);
        arc.emplace_back(c.x + std::cos(an) * R, c.y + std::sin(an) * R * 0.85f);
    }
    // depois de passar, a lâmina vira um traço fino que se separa
    if (t > swing) {
        float sep = clamp01((t - swing) / 300.f) * 3.f * k;
        std::vector<PointF> a1, a2;
        for (size_t j = 0; j < arc.size(); ++j) {
            a1.emplace_back(arc[j].x, arc[j].y - sep);
            a2.emplace_back(arc[j].x, arc[j].y + sep);
        }
        cv.polyline(a1, 2.5f * k, rim, 0.5f * fade, false);
        cv.polyline(a1, 1.4f * k, steel, 0.9f * fade);
        cv.polyline(a2, 2.5f * k, rim, 0.5f * fade, false);
        cv.polyline(a2, 1.4f * k, steel, 0.9f * fade);
    }
    cv.taper(arc, 8.f * k, 0.8f * k, rim, 0.55f * fade, false);
    cv.taper(arc, 5.5f * k, 0.5f * k, steel, 0.95f * fade);
    cv.taper(arc, 2.2f * k, 0.3f * k, WHITE, fade);
    if (t < swing) cv.glow(arc[0], 5.f * k, WHITE, 0.9f);
    float h = t - swing;
    if (h >= 0.f) {
        if (h < 60.f) cv.glow(c, 14.f * k, steel, 0.6f * (1.f - h / 60.f));
        cv.sparks(arc[0], fx.seed + 1u, 6, h, 320.f, 0.1f, rgb(200, 225, 255), 0.4f);
        groundMark(cv, Mat::Normal, feetB, 7.f * k, clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 200.f), fx.seed);
        cv.light(c, steel, (int)(2 * fade));
    }
}

// Defense Curl: quem usa se enrola: arcos se curvam para dentro e formam uma casca arredondada que brilha e endurece
void fxMv_defense_curl(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float ks = sf.k() * 1.5f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color shell = rgb(235, 200, 140), rim = rgb(140, 95, 45), shine = rgb(255, 245, 220);
    const float R = sc.halfA * 1.15f;
    const float fade = clamp01(((float)fx.duration - t) / 300.f);
    // arcos se enrolando em espiral para dentro
    if (t < 520.f) {
        float u = clamp01(t / 450.f);
        float al = clamp01(t / 80.f) * clamp01((520.f - t) / 120.f);
        for (int i = 0; i < 4; ++i) {
            std::vector<PointF> sp;
            float base = i * PI * 0.5f + u * 2.4f;
            for (int j = 0; j <= 8; ++j) {
                float w = j / 8.f;
                float an = base + w * 1.6f;
                float rr = R * (1.6f - 0.6f * u) * (1.f - 0.45f * w);
                sp.emplace_back(A.x + std::cos(an) * rr, A.y + std::sin(an) * rr * 0.9f);
            }
            sf.polyline(sp, 3.5f * ks, rim, 0.5f * al, false);
            sf.polyline(sp, 2.5f * ks, shell, 0.9f * al);
        }
    }
    // casca formando
    float g = easeOut(clamp01((t - 300.f) / 300.f));
    if (g > 0.f) {
        float pulse = 0.04f * std::sin(t * 0.015f);
        float rr = R * (0.85f + 0.15f * g + pulse);
        cv.shade(feetA, rr * 0.9f, rr * 0.3f, rgb(40, 30, 15), 0.3f * g * fade);
        sf.disc(A, rr, rr, 0.f, shell, 0.25f * g * fade);
        sf.ring(A, rr, 3.5f * ks, rim, 0.55f * g * fade, 1.f, 0.f, 0.f, false);
        sf.ring(A, rr, 2.5f * ks, shell, 0.85f * g * fade);
        // faixas curvas da casca (como um tatu enrolado)
        for (int b = -1; b <= 1; ++b) {
            std::vector<PointF> band;
            for (int j = 0; j <= 8; ++j) {
                float an = -PI * 0.5f + (j / 8.f - 0.5f) * 2.4f;
                float bx = std::cos(an) * rr * (0.55f + 0.25f * std::abs((float)b));
                band.emplace_back(A.x + b * rr * 0.35f + bx * 0.3f, A.y + std::sin(an) * rr * 0.9f + rr * 0.9f);
            }
            sf.polyline(band, 2.5f * ks, rim, 0.4f * g * fade, false);
        }
        // reflexo que corre pela casca
        float sweep = std::fmod(t / 600.f, 1.f);
        float an = -2.6f + sweep * 1.6f;
        sf.disc(PointF(A.x + std::cos(an) * rr * 0.7f, A.y + std::sin(an) * rr * 0.7f), 4.f * ks, 2.f * ks, an + PI * 0.5f, shine, 0.8f * g * fade, true);
        if (t < 700.f && t > 450.f) sf.glow(A, rr * 1.1f, shine, 0.5f * bump((t - 450.f) / 250.f));
        cv.light(A, shell, (int)(2 * g * fade));
    }
}

// Dizzy Punch: soco com rastro que acerta e deixa espirais rodando e pontinhos de luz orbitando a cabeça do alvo tonto
void fxMv_dizzy_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color skin = rgb(245, 210, 170), rim = rgb(120, 70, 40), swirl = rgb(190, 120, 255), star = rgb(255, 225, 90);
    const float travel = std::max(110.f, L / k * 1.1f);
    PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - sc.halfB * 0.2f);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, hit, easeIn(u));
        float w = std::sin(u * PI * 2.f) * 5.f * k;
        return PointF(p.x + perp.x * w, p.y + perp.y * w);
    };
    if (t < travel) {
        PointF p = at(t);
        cv.taper(trailPath(at, t, 10.f, 7), 10.f * k, 1.f * k, swirl, 0.5f);
        cv.disc(p, 6.5f * k, 5.5f * k, ang, rim, 1.f);
        cv.disc(p, 5.5f * k, 4.5f * k, ang, skin, 1.f);
        for (int j = -1; j <= 1; ++j) {
            PointF kn(p.x + dir.x * 3.f * k + perp.x * j * 2.7f * k, p.y + dir.y * 3.f * k + perp.y * j * 2.7f * k);
            cv.disc(kn, 1.4f * k, 1.4f * k, 0.f, darker(skin, 0.75f), 0.9f);
        }
        cv.glow(p, 9.f * k, swirl, 0.3f);
        return;
    }
    float h = t - travel;
    float v = clamp01(h / 380.f);
    const float fade = clamp01(((float)fx.duration - t) / 300.f);
    if (h < 70.f) {
        cv.glow(hit, 20.f * k, swirl, 0.7f * (1.f - h / 70.f));
        cv.glow(hit, 6.f * k, WHITE, 1.f - h / 70.f);
    }
    cv.ring(hit, (4.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, swirl, 0.8f * (1.f - v), 0.6f, 0.06f, h * 0.02f);
    burst(cv, Mat::Normal, fx.color, hit, fx.seed + 5u, h, 5, 380.f, 0.08f, 1.3f, 0.45f, feetB.y);
    // tontura em cima da cabeça
    float on = clamp01((h - 80.f) / 150.f) * fade;
    if (on <= 0.f) return;
    PointF head(B.x, B.y - sc.halfB * 1.05f - 4.f * k);
    for (int s = 0; s < 2; ++s) {
        std::vector<PointF> sp;
        float rot = h * 0.012f * (s ? -1.f : 1.f) + s * PI;
        PointF c(head.x + (s ? 7.f : -7.f) * k, head.y);
        for (int j = 0; j <= 14; ++j) {
            float w = j / 14.f;
            float an = rot + w * 3.f * PI;
            float rr = (1.f + 6.f * w) * k;
            sp.emplace_back(c.x + std::cos(an) * rr, c.y + std::sin(an) * rr * 0.55f);
        }
        cv.polyline(sp, 3.5f * k, rgb(70, 30, 110), 0.5f * on, false);
        cv.polyline(sp, 2.5f * k, swirl, 0.9f * on);
    }
    for (int i = 0; i < 4; ++i) {
        float an = i / 4.f * 2.f * PI + h * 0.009f;
        PointF p(head.x + std::cos(an) * 15.f * k, head.y + std::sin(an) * 15.f * k * 0.35f);
        float tw = 0.6f + 0.4f * std::sin(h * 0.03f + i);
        cv.line(PointF(p.x - 3.f * k * tw, p.y), PointF(p.x + 3.f * k * tw, p.y), 2.5f * k, star, on);
        cv.line(PointF(p.x, p.y - 3.f * k * tw), PointF(p.x, p.y + 3.f * k * tw), 2.5f * k, star, on);
        cv.glow(p, 4.f * k, star, 0.6f * on);
    }
    cv.light(head, swirl, (int)(2 * on));
}
