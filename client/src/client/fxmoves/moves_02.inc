// ---------------------------------------------------------------- golpes do tipo Sombrio (lote 02)

// Brutal Swing: quem usa gira com dois arcos de sombra de borda violeta em volta de si; no fim do giro a onda de choque
// abre no chão levantando poeira e lascas escuras
void fxMv_brutal_swing(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const Color dark = rgb(38, 20, 56), edge = rgb(175, 110, 235), deep = rgb(12, 6, 18);
    const float out = clamp01((D - t) / 300.f);

    cv.shade(feetA, R * 1.05f, R * 0.5f, deep, 0.32f * clamp01(t / 150.f) * out);

    // dois arcos girando (o segundo do lado oposto, um pouco mais aberto)
    const float spin = 620.f;
    for (int s = 0; s < 2; ++s) {
        float u = clamp01((t - s * 120.f) / spin);
        if (u <= 0.f || u >= 1.f) continue;
        float head = (s ? PI : 0.f) + easeOut(u) * 2.6f * PI;
        float rr = R * (0.5f + 0.32f * s);
        std::vector<PointF> pts;
        for (int i = 0; i < 12; ++i) {
            float ang = head - i * 0.16f;
            pts.emplace_back(A.x + std::cos(ang) * rr, A.y + std::sin(ang) * rr * 0.55f);
        }
        float a = bump(u);
        cv.taper(pts, 16.f * k, 2.f * k, dark, 0.85f * a, false);
        cv.taper(pts, 6.f * k, 1.f * k, edge, 0.9f * a);
        cv.glow(pts[0], 9.f * k, edge, 0.6f * a);
        cv.light(pts[0], edge, 2);
    }

    // onda de choque no chão
    float h = t - 480.f;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        if (h < 70.f) cv.glow(A, 30.f * k, edge, 0.45f * (1.f - h / 70.f));
        cv.ring(feetA, R * (0.3f + 0.75f * easeOut(v)), 3.5f * k * (1.f - v) + 0.6f * k, dark, 0.8f * (1.f - v), 0.5f, 0.f, 0.f, false);
        cv.ring(feetA, R * (0.3f + 0.75f * easeOut(v)), 1.6f * k, edge, 0.7f * (1.f - v), 0.5f);
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((h - (i % 3) * 25.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
            float rr = R * (0.4f + 0.6f * easeOut(u));
            PointF p(feetA.x + std::cos(ang) * rr, feetA.y + std::sin(ang) * rr * 0.5f - u * 8.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, rgb(90, 78, 92), 0.5f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Dark, fx.color, PointF(feetA.x, feetA.y - 4.f * k), fx.seed + 7u, h, 10, 600.f, 0.11f, 1.6f, 0.55f, feetA.y);
        groundMark(cv, Mat::Ground, feetA, R * 0.7f, 0.5f * out, fx.seed);
    }
}

// Comeuppance: faíscas carmesim são sugadas para dentro de quem usa (o dano guardado) e saem de volta num disparo
// vermelho-escuro que estoura no alvo
void fxMv_comeuppance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const Color crimson = rgb(205, 30, 60), black = rgb(26, 8, 16), hot = rgb(255, 120, 130);
    const PointF feetB(B.x, B.y + sc.halfB);

    // absorção
    const float charge = 320.f;
    if (t < charge + 60.f) {
        float cu = clamp01(t / charge);
        cv.glow(A, (8.f + 12.f * cu) * k, crimson, 0.55f * cu);
        cv.shade(A, (6.f + 8.f * cu) * k, (6.f + 8.f * cu) * k, black, 0.35f * cu);
        for (int i = 0; i < 12; ++i) {
            float st = rnd(fx.seed, i, 1) * 140.f;
            float u = clamp01((t - st) / 180.f);
            if (u <= 0.f || u >= 1.f) continue;
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float rr = (34.f - 30.f * easeIn(u)) * k;
            PointF p(A.x + std::cos(ang) * rr, A.y + std::sin(ang) * rr * 0.8f);
            PointF q(A.x + std::cos(ang) * (rr + 7.f * k), A.y + std::sin(ang) * (rr + 7.f * k) * 0.8f);
            cv.taper({ p, q }, 3.f * k, 0.5f * k, crimson, 0.9f * bump(u));
            cv.glow(p, 2.5f * k, hot, 0.8f * bump(u));
        }
        cv.light(A, crimson, (int)(3 * cu));
    }

    // disparo de volta
    const float travel = std::max(110.f, L / k * 0.9f);
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, B, clamp01(ms / travel)); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 10.f, 8), 16.f * k, black, crimson, hot, 1.f, false);
        comet(cv, trailPath(at, a, 10.f, 6), 8.f * k, crimson, hot, WHITE, 0.9f);
        cv.glow(p, 10.f * k, crimson, 0.7f);
        cv.light(p, crimson, 3);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        if (h < 70.f) {
            cv.glow(B, 26.f * k, crimson, 0.7f * (1.f - h / 70.f));
            cv.glow(B, 9.f * k, rgb(255, 220, 225), 1.f - h / 70.f);
        }
        cv.ring(B, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, crimson, 0.8f * (1.f - v), 0.7f);
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((h - i * 15.f) / 500.f);
            if (u <= 0.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 5) * 12.f * k, B.y + srnd(fx.seed, i, 6) * 8.f * k - u * 12.f * k);
            cv.cloud(p, (5.f + 7.f * u) * k, i + u, i, black, 0.5f * bump(u), false);
        }
        cv.sparks(B, fx.seed + 11u, 9, h, 420.f, 0.14f, crimson, 0.4f);
        groundMark(cv, Mat::Dark, feetB, 10.f * k, 0.5f * (1.f - v), fx.seed);
        cv.light(B, crimson, (int)(4 * (1.f - v)));
    }
}

// Crunch: duas arcadas de presas marfim aparecem em volta do alvo, fecham com força e racham o ar com trincas escuras e
// lascas de sombra
void fxMv_crunch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const float hb = std::max(sc.halfB, 12.f * k);
    const Color ivory = rgb(238, 230, 214), outline = rgb(30, 18, 34), gum = rgb(70, 25, 45), purple = rgb(150, 90, 210);
    const float shut = 260.f;
    const float D = (float)fx.duration;

    float appear = clamp01(t / 90.f);
    float fade = clamp01((D - t) / 260.f);
    float close = easeIn(clamp01(t / shut));
    float gap = hb * (1.1f - 1.0f * close);
    float shake = t > shut && t < shut + 120.f ? srnd(fx.seed, (uint32_t)(t / 30.f), 9) * 2.f * k : 0.f;
    float alpha = appear * fade;

    // as duas arcadas (gengiva escura + presas com contorno)
    for (int jaw = 0; jaw < 2; ++jaw) {
        float sgn = jaw ? 1.f : -1.f;
        float cy = B.y + sgn * gap;
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float x = (i / 8.f - 0.5f) * 2.2f * hb;
            float bow = (x * x) / (hb * hb) * 0.35f * hb;
            arc.emplace_back(B.x + x + shake, cy + sgn * (6.f * k - bow * 0.3f) - sgn * bow);
        }
        cv.polyline(arc, 7.f * k, gum, 0.8f * alpha, false);
        for (int i = 0; i < 5; ++i) {
            float x = ((i + 0.5f) / 5.f - 0.5f) * 2.f * hb;
            float bow = (x * x) / (hb * hb) * 0.35f * hb;
            float len = (i == 0 || i == 4 ? 9.f : 6.5f) * k;
            PointF base(B.x + x + shake, cy + sgn * 5.f * k - sgn * bow);
            PointF mid(base.x, base.y - sgn * len * 0.5f);
            cv.disc(mid, 3.6f * k, len * 0.62f, 0.f, outline, 0.9f * alpha);
            cv.disc(mid, 2.6f * k, len * 0.5f, 0.f, ivory, alpha);
            cv.disc(PointF(mid.x - 0.8f * k, mid.y), 0.9f * k, len * 0.3f, 0.f, WHITE, 0.6f * alpha);
        }
    }

    // mordida
    float h = t - shut;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        if (h < 60.f) {
            cv.glow(B, 24.f * k, purple, 0.6f * (1.f - h / 60.f));
            cv.glow(B, 8.f * k, WHITE, 0.9f * (1.f - h / 60.f));
        }
        for (int i = 0; i < 5; ++i) {
            float ang = i / 5.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.4f;
            float len = (12.f + 10.f * rnd(fx.seed, i, 4)) * k * easeOut(clamp01(h / 90.f));
            PointF e(B.x + std::cos(ang) * len, B.y + std::sin(ang) * len * 0.7f);
            drawLightning(cv, jagged(B, e, fx.seed + i, 3.f * k, 4), outline, 0.85f * (1.f - v), k * 0.8f);
        }
        burst(cv, Mat::Dark, fx.color, B, fx.seed + 3u, h, 9, 520.f, 0.12f, 1.5f, 0.45f, B.y + sc.halfB);
        cv.sparks(B, fx.seed + 21u, 5, h, 300.f, 0.12f, purple, 0.5f);
    }
}

// Darkest Lariat: quem usa gira com os dois braços abertos feito um pião de sombra, avança até o alvo e acerta um
// golpe pesado que abre um redemoinho escuro
void fxMv_darkest_lariat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color dark = rgb(34, 18, 48), edge = rgb(160, 95, 225), hot = rgb(230, 200, 255);
    const float dash = 430.f;
    const float armLen = std::max(sc.halfA * 1.1f, 16.f * k);

    if (t < dash + 120.f) {
        float u = clamp01(t / dash);
        float fade = clamp01(1.f - (t - dash) / 120.f);
        PointF c = lerp(A, B, easeIn(u) * 0.75f);
        float rot = t * 0.03f;
        // rastro do giro
        for (int g = 3; g >= 0; --g) {
            float r2 = rot - g * 0.35f;
            float a = (1.f - g * 0.22f) * fade;
            for (int s = 0; s < 2; ++s) {
                float ang = r2 + s * PI;
                PointF tip(c.x + std::cos(ang) * armLen, c.y + std::sin(ang) * armLen * 0.45f);
                if (g == 0) {
                    cv.line(c, tip, 6.f * k, dark, 0.9f * a, false);
                    cv.line(c, tip, 2.5f * k, edge, 0.9f * a);
                    cv.glow(tip, 6.f * k, edge, 0.7f * a);
                } else {
                    cv.taper({ tip, c }, 5.f * k, 2.f * k, edge, 0.35f * a);
                }
            }
        }
        cv.ring(c, armLen, 2.5f * k, dark, 0.4f * fade, 0.45f, 0.f, 0.f, false);
        cv.shade(PointF(c.x, c.y + sc.halfA), armLen, armLen * 0.4f, rgb(10, 5, 15), 0.3f * fade);
        cv.light(c, edge, 2);
    }

    float h = t - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) {
            cv.glow(B, 30.f * k, edge, 0.6f * (1.f - h / 70.f));
            cv.glow(B, 10.f * k, hot, 1.f - h / 70.f);
        }
        // redemoinho escuro horizontal
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> pts;
            float base = h * 0.02f + s * 2.1f;
            float rr = (10.f + 22.f * easeOut(v)) * k;
            for (int i = 0; i < 9; ++i) {
                float ang = base - i * 0.22f;
                pts.emplace_back(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.4f);
            }
            cv.taper(pts, 7.f * k, 1.f * k, dark, 0.75f * (1.f - v), false);
            cv.taper(pts, 3.f * k, 0.6f * k, edge, 0.8f * (1.f - v));
        }
        burst(cv, Mat::Dark, fx.color, B, fx.seed + 4u, h, 10, 560.f, 0.13f, 1.6f, 0.5f, feetB.y);
        for (int i = 0; i < 6; ++i) {
            float u = clamp01(h / 600.f);
            float ang = i / 6.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 16.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 8.f * easeOut(u)) * k - u * 6.f * k);
            cv.cloud(p, (5.f + 7.f * u) * k, i + u, i, rgb(110, 98, 110), 0.5f * bump(u), false);
        }
        cv.light(B, edge, (int)(4 * (1.f - v)));
    }
}

// False Surrender: quem usa abaixa a guarda com uma luz pálida e calma caindo devagar; de repente uma lâmina de sombra
// desce na diagonal sobre o alvo com um brilho vermelho de traição
void fxMv_false_surrender(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const Color pale = rgb(215, 205, 240), dark = rgb(30, 14, 40), edge = rgb(185, 120, 240), red = rgb(220, 40, 70);
    const float strike = 380.f;

    // reverência: brilho pálido que desce e partículas calmas caindo
    if (t < strike + 150.f) {
        float u = clamp01(t / strike);
        float fade = clamp01(1.f - (t - strike) / 150.f);
        PointF head(sc.Atop.x, sc.Atop.y + easeOut(u) * sc.halfA * 0.5f);
        cv.glow(head, 14.f * k, pale, 0.45f * bump(std::min(1.f, u * 1.2f)) * fade);
        for (int i = 0; i < 7; ++i) {
            float st = rnd(fx.seed, i, 1) * 200.f;
            float pu = clamp01((t - st) / 300.f);
            if (pu <= 0.f || pu >= 1.f) continue;
            PointF p(A.x + srnd(fx.seed, i, 2) * sc.halfA, sc.Atop.y + pu * sc.halfA * 1.6f);
            p.x += std::sin(pu * 6.f + i) * 3.f * k;
            cv.disc(p, 1.8f * k, 1.2f * k, pu * 3.f, rgb(150, 135, 190), 0.8f * bump(pu) * fade);
            cv.glow(p, 3.f * k, pale, 0.5f * bump(pu) * fade);
        }
    }

    // lâmina que desce
    const float swipe = 90.f;
    float a = t - strike;
    if (a >= 0.f) {
        const float r = std::max(sc.halfB * 1.5f, 22.f * k);
        PointF s0(B.x - r * 0.9f, B.y - r * 1.1f), s1(B.x + r * 0.8f, B.y + r * 0.7f);
        float u = clamp01(a / swipe);
        float v = clamp01((a - swipe) / 380.f);
        PointF headP = lerp(s0, s1, easeOut(u));
        std::vector<PointF> pts;
        for (int i = 0; i < 8; ++i) {
            float w = std::max(0.f, easeOut(u) - i * 0.09f);
            PointF p = lerp(s0, s1, w);
            float bow = std::sin(w * PI) * r * 0.18f;
            pts.emplace_back(p.x + bow, p.y - bow * 0.5f);
        }
        pts[0] = headP;
        float al = 1.f - v;
        cv.taper(pts, 11.f * k, 2.f * k, dark, 0.9f * al, false);
        cv.taper(pts, 4.5f * k, 1.f * k, edge, 0.95f * al);
        cv.taper(pts, 1.6f * k, 0.4f * k, rgb(250, 235, 255), 0.9f * al);
        if (a >= swipe) {
            float h = a - swipe;
            if (h < 80.f) {
                cv.glow(B, 22.f * k, red, 0.6f * (1.f - h / 80.f));
                cv.glow(B, 7.f * k, WHITE, 0.9f * (1.f - h / 80.f));
            }
            cv.sparks(B, fx.seed + 5u, 8, h, 380.f, 0.13f, red, 0.45f);
            for (int i = 0; i < 4; ++i) {
                float cu = clamp01(h / 520.f);
                PointF p(B.x + srnd(fx.seed, i, 8) * 10.f * k, B.y + srnd(fx.seed, i, 9) * 6.f * k - cu * 12.f * k);
                cv.cloud(p, (5.f + 6.f * cu) * k, i + cu, i, dark, 0.5f * bump(cu), false);
            }
            cv.light(B, red, (int)(3 * (1.f - v)));
        }
    }
}

// Feint Attack: quem usa se desfaz em fumaça escura, a fumaça junta-se atrás do alvo e de lá sai um corte rápido pelas
// costas
void fxMv_feint_attack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color smoke = rgb(42, 30, 54), edge = rgb(170, 110, 230);
    const PointF behind(B.x + dir.x * sc.halfB * 1.0f, B.y + dir.y * sc.halfB * 0.8f);

    // some no próprio lugar
    for (int i = 0; i < 7; ++i) {
        float u = clamp01(t / 380.f);
        if (u >= 1.f) break;
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        PointF p(A.x + std::cos(ang) * (3.f + 14.f * easeOut(u)) * k, A.y + std::sin(ang) * (3.f + 10.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (6.f + 6.f * u) * k, i + u, i, smoke, 0.7f * (1.f - u), false);
    }

    // reaparece atrás do alvo
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((t - 180.f) / 260.f);
        if (u <= 0.f) break;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float rr = (16.f - 13.f * easeOut(u)) * k;
        PointF p(behind.x + std::cos(ang) * rr, behind.y + std::sin(ang) * rr * 0.7f);
        cv.cloud(p, 6.f * k, i + u, i, smoke, 0.65f * bump(u * 0.5f + 0.25f) * clamp01(1.f - (t - 500.f) / 200.f), false);
    }

    // corte pelas costas
    const float strike = 380.f;
    float a = t - strike;
    if (a >= 0.f) {
        float u = clamp01(a / 80.f);
        float v = clamp01((a - 80.f) / 330.f);
        const float r = std::max(sc.halfB, 14.f * k) * 1.3f;
        PointF s0(behind.x + perp.x * r, behind.y + perp.y * r - r * 0.4f);
        PointF s1(B.x - perp.x * r * 0.7f - dir.x * r * 0.4f, B.y - perp.y * r * 0.7f + r * 0.3f);
        std::vector<PointF> pts;
        for (int i = 0; i < 7; ++i) {
            float w = std::max(0.f, easeOut(u) - i * 0.1f);
            PointF p = lerp(s0, s1, w);
            float bow = std::sin(w * PI) * r * 0.3f;
            pts.emplace_back(p.x - dir.x * bow, p.y - dir.y * bow);
        }
        cv.taper(pts, 9.f * k, 1.5f * k, smoke, 0.9f * (1.f - v), false);
        cv.taper(pts, 3.5f * k, 0.6f * k, edge, 1.f - v);
        if (a >= 80.f) {
            float h = a - 80.f;
            if (h < 60.f) cv.glow(B, 20.f * k, edge, 0.6f * (1.f - h / 60.f));
            cv.ring(B, (5.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, edge, 0.7f * (1.f - v), 0.6f);
            burst(cv, Mat::Dark, fx.color, B, fx.seed + 6u, h, 7, 460.f, 0.11f, 1.4f, 0.45f, B.y + sc.halfB);
            cv.light(B, edge, (int)(3 * (1.f - v)));
        }
    }
}

// Fling: quem usa arremessa uma pedra pesada que gira num arco alto (com sombra correndo no chão), bate no alvo,
// estilhaça e o resto quica para longe
void fxMv_fling(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color stone = rgb(120, 104, 92), stoneDark = rgb(62, 52, 46), whoosh = rgb(130, 90, 180);
    const float travel = std::max(300.f, L / k * 2.2f);
    const float arc = std::max(L * 0.45f, 22.f * k);

    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };

    if (t < 70.f) cv.glow(A, 12.f * k, whoosh, 0.5f * (1.f - t / 70.f));
    if (t < travel) {
        float u = clamp01(t / travel);
        PointF p = at(t);
        PointF g = lerp(feetA, feetB, u);
        cv.shade(g, 7.f * k, 3.f * k, rgb(15, 10, 10), 0.35f);
        cv.taper(trailPath(at, t, 14.f, 7), 10.f * k, 1.f * k, whoosh, 0.35f, false);
        float rot = t * 0.025f;
        cv.disc(p, 8.f * k, 6.5f * k, rot, stoneDark, 1.f);
        cv.disc(PointF(p.x - 0.8f * k, p.y - 0.8f * k), 6.8f * k, 5.3f * k, rot, stone, 1.f);
        cv.disc(PointF(p.x - 2.f * k + std::cos(rot) * 1.5f * k, p.y - 2.f * k), 2.f * k, 1.4f * k, rot, rgb(190, 178, 165), 0.8f);
        return;
    }

    float h = t - travel;
    float v = clamp01(h / 500.f);
    if (h < 60.f) {
        cv.glow(B, 20.f * k, rgb(255, 235, 200), 0.6f * (1.f - h / 60.f));
        cv.glow(B, 7.f * k, WHITE, 0.9f * (1.f - h / 60.f));
    }
    cv.ring(B, (6.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(200, 190, 180), 0.7f * (1.f - v), 0.6f);
    burst(cv, Mat::Rock, fx.color, B, fx.seed + 2u, h, 9, 520.f, 0.11f, 1.6f, 0.5f, feetB.y);
    // o miolo da pedra quica para trás e para fora
    {
        float bt = h;
        float bx = dir.x * 0.05f * k * bt;
        float vy = -0.18f * k;
        float y = vy * bt + 0.0007f * k * bt * bt;
        PointF bp(B.x + bx, std::min(feetB.y - 3.f * k, B.y + y));
        float al = 1.f - clamp01((h - 300.f) / 200.f);
        cv.disc(bp, 4.5f * k, 3.6f * k, bt * 0.02f, stoneDark, al);
        cv.disc(PointF(bp.x - 0.5f * k, bp.y - 0.5f * k), 3.6f * k, 2.8f * k, bt * 0.02f, stone, al);
    }
    for (int i = 0; i < 5; ++i) {
        float u = clamp01(h / 560.f);
        float ang = i / 5.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (4.f + 14.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 6.f * easeOut(u)) * k - u * 7.f * k);
        cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(180, 168, 150), 0.5f * bump(u), false);
    }
    groundMark(cv, Mat::Ground, feetB, 9.f * k, 0.5f * (1.f - v), fx.seed);
}

// Foul Play: a sombra do próprio alvo se alarga no chão, sobe em mãos escuras pelo corpo dele e o esmaga com a força
// dele mesmo
void fxMv_foul_play(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float hb = std::max(sc.halfB, 12.f * k);
    const float D = (float)fx.duration;
    const Color shadow = rgb(18, 8, 26), edge = rgb(165, 95, 230), glowC = rgb(120, 60, 190);
    const float out = clamp01((D - t) / 280.f);

    // poça de sombra
    float pu = easeOut(clamp01(t / 250.f));
    cv.shade(feetB, (6.f + 16.f * pu) * k, (3.f + 7.f * pu) * k, shadow, 0.75f * out);
    cv.ring(feetB, (6.f + 16.f * pu) * k, 1.8f * k, edge, 0.5f * out, 0.42f, 0.08f, t * 0.01f);

    // mãos de sombra subindo
    const int hands = 4;
    for (int i = 0; i < hands; ++i) {
        float st = 200.f + i * 50.f;
        float u = clamp01((t - st) / 280.f);
        if (u <= 0.f) continue;
        float side = (i / (hands - 1.f) - 0.5f) * 2.f;
        PointF root(feetB.x + side * 14.f * k, feetB.y);
        std::vector<PointF> pts;
        float reach = easeOut(u) * hb * 1.7f;
        for (int j = 0; j < 7; ++j) {
            float w = 1.f - j / 6.f;
            float y = root.y - reach * w;
            float x = root.x - side * 6.f * k * w + std::sin(w * 4.f + t * 0.012f + i) * 3.f * k;
            pts.emplace_back(x, y);
        }
        float al = out;
        cv.taper(pts, 8.f * k, 4.f * k, shadow, 0.9f * al, false);
        cv.taper(pts, 3.f * k, 1.f * k, edge, 0.6f * al);
        // dedos curvados na ponta
        for (int f = -1; f <= 1; ++f) {
            PointF tip(pts[0].x + f * 2.5f * k, pts[0].y - 5.f * k + std::abs((float)f) * 1.5f * k);
            cv.line(pts[0], tip, 2.6f * k, shadow, 0.9f * al, false);
        }
    }

    // aperto
    float h = t - 560.f;
    if (h >= 0.f) {
        float v = clamp01(h / 380.f);
        if (h < 70.f) {
            cv.glow(B, 24.f * k, glowC, 0.7f * (1.f - h / 70.f));
            cv.glow(B, 8.f * k, rgb(235, 215, 255), 0.9f * (1.f - h / 70.f));
        }
        cv.ring(B, (hb * 0.9f) * (1.f - 0.5f * easeOut(v)), 2.8f * k, edge, 0.7f * (1.f - v), 0.6f);
        cv.sparks(B, fx.seed + 8u, 8, h, 360.f, 0.12f, edge, 0.4f);
        for (int i = 0; i < 4; ++i) {
            PointF p(B.x + srnd(fx.seed, i, 2) * 10.f * k, B.y + srnd(fx.seed, i, 3) * 8.f * k - v * 10.f * k);
            cv.cloud(p, (5.f + 6.f * v) * k, i + v, i, shadow, 0.5f * bump(v), false);
        }
        cv.light(B, glowC, (int)(3 * (1.f - v)));
    }
}

// Hone Claws: três lâminas de garra curvas surgem ao lado de quem usa e são afiadas: um brilho corre pelo fio de cada
// uma soltando faíscas metálicas, e uma aura violeta pulsa no chão
void fxMv_hone_claws(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float D = (float)fx.duration;
    const float ha = std::max(sc.halfA, 12.f * k);
    const Color steel = rgb(200, 205, 220), steelDark = rgb(55, 50, 70), edge = rgb(175, 115, 240);
    const float in = clamp01(t / 160.f), out = clamp01((D - t) / 250.f);
    const float al = in * out;

    cv.shade(feetA, ha * 1.1f, ha * 0.45f, rgb(25, 10, 35), 0.3f * al);
    cv.ring(feetA, ha * (0.9f + 0.1f * std::sin(t * 0.012f)), 2.f * k, edge, 0.5f * al, 0.45f);

    for (int side = 0; side < 2; ++side) {
        float sx = side ? 1.f : -1.f;
        for (int c = 0; c < 3; ++c) {
            std::vector<PointF> pts;
            float ox = A.x + sx * (ha * 0.75f + c * 4.5f * k);
            float oy = A.y - ha * 0.2f + c * 3.f * k;
            for (int i = 0; i < 7; ++i) {
                float w = i / 6.f;
                pts.emplace_back(ox + sx * w * 7.f * k, oy - ha * 0.7f * (1.f - w) + w * w * 4.f * k);
            }
            // pts[0] é a ponta (cabeça)
            cv.taper(pts, 4.5f * k, 6.f * k, steelDark, 0.95f * al, false);
            cv.taper(pts, 2.6f * k, 3.6f * k, steel, al, false);
            // brilho correndo pelo fio
            for (int pass = 0; pass < 3; ++pass) {
                float st = 180.f + pass * 230.f + c * 40.f + side * 20.f;
                float u = clamp01((t - st) / 160.f);
                if (u <= 0.f || u >= 1.f) continue;
                PointF g = pts[6 - (int)(u * 6.f)];
                cv.glow(g, 5.f * k, WHITE, 0.9f * bump(u));
                cv.glow(g, 9.f * k, edge, 0.4f * bump(u));
                if (u > 0.85f) cv.sparks(pts[0], fx.seed + pass * 7u + c, 3, (u - 0.85f) * 160.f, 220.f, 0.12f, rgb(255, 230, 190), 0.6f);
            }
        }
    }
    cv.light(A, edge, (int)(2 * al));
}

// Jaw Lock: uma boca de presas em anel fecha sobre o alvo e não solta: elos de corrente escura ligam quem morde ao
// alvo e pulsam enquanto prendem
void fxMv_jaw_lock(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const float hb = std::max(sc.halfB, 12.f * k);
    const float D = (float)fx.duration;
    const Color ivory = rgb(236, 228, 210), outline = rgb(28, 16, 32), chain = rgb(70, 55, 90), edge = rgb(175, 110, 235);
    const float shut = 240.f;
    const float out = clamp01((D - t) / 280.f);

    // presas em anel fechando para o centro
    float close = easeIn(clamp01(t / shut));
    float rr = hb * (1.3f - 0.75f * close);
    float al = clamp01(t / 80.f) * out;
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + 0.2f;
        PointF base(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.75f);
        PointF tip(B.x + std::cos(ang) * (rr - 8.f * k), B.y + std::sin(ang) * (rr - 8.f * k) * 0.75f);
        PointF mid = lerp(base, tip, 0.5f);
        float rot = std::atan2(tip.y - base.y, tip.x - base.x) + PI * 0.5f;
        cv.disc(mid, 3.4f * k, 5.5f * k, rot, outline, 0.9f * al);
        cv.disc(mid, 2.4f * k, 4.5f * k, rot, ivory, al);
    }
    cv.ring(B, rr + 3.f * k, 4.f * k, rgb(70, 25, 45), 0.6f * al, 0.75f, 0.f, 0.f, false);

    float h = t - shut;
    if (h >= 0.f) {
        if (h < 60.f) cv.glow(B, 22.f * k, edge, 0.6f * (1.f - h / 60.f));
        cv.sparks(B, fx.seed + 3u, 6, h, 300.f, 0.11f, edge, 0.5f);
        // corrente
        float grow = easeOut(clamp01(h / 200.f));
        const PointF d(B.x - A.x, B.y - A.y);
        const float L = std::max(1.f, length(d));
        int links = std::max(3, std::min(12, (int)(L / (7.f * k))));
        float pulse = 0.75f + 0.25f * std::sin(h * 0.02f);
        for (int i = 0; i < links; ++i) {
            float u = (i + 0.5f) / links;
            if (u > grow) break;
            PointF p = lerp(A, B, u);
            p.y += std::sin(u * PI) * 6.f * k;
            float sq = (i % 2) ? 0.45f : 1.f;
            cv.ring(p, 3.4f * k, 2.5f * k, chain, 0.9f * out, sq, 0.f, 0.f, false);
            cv.ring(p, 3.4f * k, 1.f * k, edge, 0.6f * pulse * out, sq);
        }
        cv.ring(PointF(A.x, A.y + sc.halfA), sc.halfA * 0.8f, 2.f * k, edge, 0.45f * pulse * out, 0.4f);
        cv.ring(PointF(B.x, B.y + sc.halfB), hb * 0.8f, 2.f * k, edge, 0.45f * pulse * out, 0.4f);
        cv.light(B, edge, 2);
    }
}

// Knock Off: um tapa de costas varre o alvo de lado e arranca um objeto dourado, que voa, quica no chão e some
void fxMv_knock_off(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float hb = std::max(sc.halfB, 12.f * k);
    const Color dark = rgb(36, 20, 50), edge = rgb(170, 110, 230), gold = rgb(230, 180, 60), goldDark = rgb(130, 90, 25);
    const float hitT = 170.f;

    // varrida em arco
    if (t < hitT + 280.f) {
        float u = clamp01(t / 220.f);
        float fade = clamp01(1.f - (t - hitT) / 280.f);
        float base = std::atan2(dir.y, dir.x);
        std::vector<PointF> pts;
        float head = base - 1.4f + easeOut(u) * 2.8f;
        for (int i = 0; i < 9; ++i) {
            float ang = head - i * 0.18f;
            pts.emplace_back(B.x - dir.x * hb * 0.3f + std::cos(ang) * hb * 1.2f, B.y + std::sin(ang) * hb * 0.8f);
        }
        cv.taper(pts, 12.f * k, 2.f * k, dark, 0.85f * fade, false);
        cv.taper(pts, 4.f * k, 1.f * k, edge, 0.9f * fade);
    }

    float h = t - hitT;
    if (h < 0.f) return;
    float v = clamp01(h / 400.f);
    if (h < 60.f) {
        cv.glow(B, 20.f * k, edge, 0.6f * (1.f - h / 60.f));
        cv.glow(B, 7.f * k, WHITE, 0.9f * (1.f - h / 60.f));
    }
    cv.ring(B, (5.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, edge, 0.7f * (1.f - v), 0.6f);

    // objeto arrancado: voa para fora, cai e quica uma vez
    float vx = (dir.x >= 0.f ? 1.f : -1.f) * 0.09f * k;
    float g = 0.0012f * k;
    float vy = -0.3f * k;
    float ox = B.x + vx * h;
    float y0 = B.y - hb * 0.3f;
    float y = y0 + vy * h + g * h * h;
    float land = feetB.y - 3.f * k;
    if (y > land) {
        // tempo do primeiro toque e quique menor
        float tl = (-vy + std::sqrt(std::max(0.f, vy * vy + 4.f * g * (land - y0)))) / (2.f * g);
        float hb2 = h - tl;
        y = land + (vy * 0.45f) * hb2 + g * hb2 * hb2;
        if (y > land) y = land;
        if (hb2 < 220.f) {
            float du = clamp01(hb2 / 220.f);
            cv.cloud(PointF(B.x + vx * tl, land - du * 5.f * k), (3.f + 5.f * du) * k, du, 0, rgb(180, 168, 150), 0.5f * (1.f - du), false);
        }
    }
    float al = 1.f - clamp01((h - 520.f) / 180.f);
    PointF op(ox, y);
    cv.shade(PointF(ox, land + 2.f * k), 4.f * k, 1.8f * k, rgb(15, 10, 10), 0.3f * al);
    cv.disc(op, 4.6f * k, 4.f * k, h * 0.02f, goldDark, al);
    cv.disc(op, 3.6f * k, 3.1f * k, h * 0.02f, gold, al);
    cv.glow(PointF(op.x - 1.f * k, op.y - 1.f * k), 2.f * k, rgb(255, 245, 200), 0.8f * al);
    burst(cv, Mat::Dark, fx.color, B, fx.seed + 9u, h, 5, 400.f, 0.1f, 1.3f, 0.5f, feetB.y);
}

// Lash Out: em fúria, quem usa solta quatro chicotadas rápidas de sombra com borda vermelha, cada uma estalando no
// alvo com faíscas de raiva
void fxMv_lash_out(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color dark = rgb(40, 12, 22), red = rgb(225, 45, 55), hot = rgb(255, 150, 120);

    // aura de raiva tremendo em quem usa
    float rage = clamp01(t / 120.f) * clamp01((560.f - t) / 200.f);
    cv.glow(A, (12.f + 2.f * std::sin(t * 0.05f)) * k, red, 0.35f * rage);
    cv.light(A, red, (int)(2 * rage));

    for (int w = 0; w < 4; ++w) {
        float st = w * 95.f;
        float a = t - st;
        if (a < 0.f) continue;
        float bend = (w % 2 ? 1.f : -1.f) * (10.f + 8.f * rnd(fx.seed, w, 1)) * k;
        PointF tgt(B.x + srnd(fx.seed, w, 2) * sc.halfB * 0.4f, B.y + srnd(fx.seed, w, 3) * sc.halfB * 0.4f);
        const float crack = 110.f;
        float u = clamp01(a / crack);
        float fade = clamp01(1.f - (a - crack) / 150.f);
        if (fade > 0.f) {
            std::vector<PointF> pts;
            for (int i = 0; i < 9; ++i) {
                float s = easeOut(u) * (1.f - i / 8.f);
                PointF p = lerp(A, tgt, s);
                float b = std::sin(s * PI) * bend * (1.f - 0.4f * u) + std::sin(s * 9.f + a * 0.03f) * 1.5f * k;
                pts.emplace_back(p.x + perp.x * b, p.y + perp.y * b);
            }
            cv.taper(pts, 6.f * k, 2.f * k, dark, 0.9f * fade, false);
            cv.taper(pts, 2.8f * k, 0.8f * k, red, 0.95f * fade);
            cv.glow(pts[0], 5.f * k, hot, 0.7f * fade);
        }
        float h = a - crack;
        if (h >= 0.f && h < 400.f) {
            if (h < 50.f) cv.glow(tgt, 16.f * k, red, 0.7f * (1.f - h / 50.f));
            cv.sparks(tgt, fx.seed + w * 13u, 5, h, 300.f, 0.14f, hot, 0.45f);
            cv.ring(tgt, (4.f + 12.f * easeOut(clamp01(h / 220.f))) * k, 2.5f * k, red, 0.6f * (1.f - clamp01(h / 220.f)), 0.65f);
        }
    }
    float h = t - 3.f * 95.f - 110.f;
    if (h >= 0.f) burst(cv, Mat::Dark, fx.color, B, fx.seed + 30u, h, 8, 480.f, 0.12f, 1.4f, 0.45f, B.y + sc.halfB);
}

// Nasty Plot: um redemoinho de pensamentos escuros gira sobre a cabeça de quem usa, apertando com brilhos violeta,
// enquanto uma névoa sombria sobe do corpo; no fim um clarão violeta de ideia maligna
void fxMv_nasty_plot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A;
    const PointF top(sc.Atop.x, sc.Atop.y - 6.f * k);
    const float D = (float)fx.duration;
    const Color mist = rgb(40, 20, 55), violet = rgb(180, 100, 245), deep = rgb(90, 30, 140);
    const float in = clamp01(t / 200.f), out = clamp01((D - t) / 300.f);
    const float al = in * out;

    // névoa subindo do corpo
    for (int i = 0; i < 7; ++i) {
        float cyc = 600.f;
        float u = std::fmod(t + rnd(fx.seed, i, 1) * cyc, cyc) / cyc;
        PointF p(A.x + srnd(fx.seed, i, 2) * sc.halfA * 0.8f, A.y + sc.halfA * 0.6f - u * sc.halfA * 1.6f);
        cv.cloud(p, (5.f + 5.f * u) * k, u * 2.f + i, i, mist, 0.45f * bump(u) * al, false);
    }

    // redemoinho sobre a cabeça (espiral que aperta)
    float tight = clamp01(t / (D * 0.7f));
    for (int arm = 0; arm < 3; ++arm) {
        std::vector<PointF> pts;
        for (int i = 0; i < 10; ++i) {
            float ang = t * 0.012f + arm * 2.094f - i * 0.35f;
            float rr = (16.f - 8.f * tight) * k * (1.f - i * 0.06f);
            pts.emplace_back(top.x + std::cos(ang) * rr, top.y + std::sin(ang) * rr * 0.45f);
        }
        cv.taper(pts, 5.f * k, 1.f * k, deep, 0.8f * al, false);
        cv.taper(pts, 2.5f * k, 0.6f * k, violet, 0.9f * al);
        cv.glow(pts[0], 3.f * k, rgb(240, 220, 255), 0.7f * al);
    }
    cv.glow(top, (6.f + 4.f * tight) * k, deep, 0.5f * al);

    // clarão final
    float h = t - D * 0.7f;
    if (h >= 0.f) {
        float v = clamp01(h / 300.f);
        if (h < 80.f) {
            cv.glow(top, 16.f * k, violet, 0.8f * (1.f - h / 80.f));
            cv.glow(top, 5.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(top, (5.f + 18.f * easeOut(v)) * k, 2.5f * k, violet, 0.7f * (1.f - v), 0.5f);
        cv.ring(PointF(A.x, A.y + sc.halfA), sc.halfA * (0.6f + 0.5f * easeOut(v)), 2.5f * k, violet, 0.5f * (1.f - v), 0.4f);
    }
    cv.light(top, violet, (int)(2 * al));
}

// Night Daze: quem usa concentra escuridão vermelho-negra e solta uma esfera de breu de borda carmesim que voa até o
// alvo e explode num anel negro largo, com névoa e faíscas rubras
void fxMv_night_daze(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float D = (float)fx.duration;
    const Color black = rgb(10, 4, 12), crimson = rgb(200, 25, 55), dim = rgb(90, 10, 35);
    const float charge = 260.f;
    const float travel = std::max(200.f, L / k * 1.1f);

    // carga
    if (t < charge + 40.f) {
        float u = clamp01(t / charge);
        cv.shade(A, (10.f + 10.f * u) * k, (10.f + 10.f * u) * k, black, 0.5f * u);
        cv.ring(A, (24.f - 14.f * u) * k, 2.5f * k, crimson, 0.7f * u, 0.8f, 0.1f, t * 0.02f);
        cv.light(A, crimson, (int)(2 * u));
    }

    // esfera de breu
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, B, easeIn(clamp01(ms / travel)) * 0.4f + clamp01(ms / travel) * 0.6f); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 14.f, 8), 20.f * k, dim, crimson, rgb(255, 120, 140), 0.7f);
        cv.shade(p, 11.f * k, 11.f * k, black, 0.95f);
        cv.ring(p, 11.f * k, 2.6f * k, crimson, 0.9f, 1.f, 0.12f, a * 0.03f);
        cv.light(p, crimson, 3);
    }

    // explosão
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 600.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 80.f) cv.glow(B, 34.f * k, crimson, 0.6f * (1.f - h / 80.f));
        cv.shade(B, (14.f + 26.f * easeOut(v)) * k, (12.f + 18.f * easeOut(v)) * k, black, 0.6f * (1.f - v));
        for (int r = 0; r < 2; ++r) {
            float rv = clamp01((h - r * 90.f) / 500.f);
            if (rv <= 0.f) continue;
            float rad = (8.f + 36.f * easeOut(rv)) * k;
            cv.ring(B, rad, 7.f * k * (1.f - rv) + 1.f * k, black, 0.8f * (1.f - rv), 0.65f, 0.f, 0.f, false);
            cv.ring(B, rad, 2.2f * k, crimson, 0.85f * (1.f - rv), 0.65f, 0.06f, h * 0.01f);
        }
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - (i % 3) * 30.f) / 700.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI + u * 1.5f;
            float rr = (8.f + 24.f * easeOut(u)) * k;
            PointF p(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.6f - u * 8.f * k);
            cv.cloud(p, (6.f + 8.f * u) * k, ang, i, rgb(30, 10, 22), 0.55f * bump(u), false);
        }
        cv.sparks(B, fx.seed + 14u, 10, h, 480.f, 0.15f, crimson, 0.4f);
        groundMark(cv, Mat::Dark, feetB, 16.f * k, 0.6f * out, fx.seed);
        cv.light(B, crimson, (int)(5 * (1.f - v)));
    }
}

// Night Slash: um único corte em meia-lua, rapidíssimo, roxo-escuro com fio claro, atravessa o alvo na diagonal e
// deixa uma fenda brilhando antes de sumir em lascas de sombra
void fxMv_night_slash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const float r = std::max(sc.halfB * 1.4f, 20.f * k);
    const Color dark = rgb(34, 14, 52), edge = rgb(190, 120, 255), core = rgb(245, 225, 255);
    const float swipe = 110.f;
    const float flip = rnd(fx.seed, 0, 1) < 0.5f ? 1.f : -1.f;

    // meia-lua: pontos de um arco centrado ao lado do alvo
    PointF c(B.x - flip * r * 0.6f, B.y + r * 0.5f);
    float a0 = flip > 0.f ? -1.9f : PI + 1.9f;
    float span = flip * 1.9f;
    float u = clamp01(t / swipe);
    float v = clamp01((t - swipe) / 400.f);
    std::vector<PointF> pts;
    for (int i = 0; i < 11; ++i) {
        float w = std::max(0.f, easeOut(u) - i * 0.08f);
        float ang = a0 + span * w;
        pts.emplace_back(c.x + std::cos(ang) * r * 1.3f, c.y + std::sin(ang) * r * 1.3f);
    }
    float al = 1.f - v;
    cv.taper(pts, 18.f * k, 3.f * k, dark, 0.85f * al, false);
    cv.taper(pts, 7.f * k, 1.5f * k, edge, 0.95f * al);
    cv.taper(pts, 2.5f * k, 0.5f * k, core, al);
    cv.light(pts[0], edge, 3);

    float h = t - swipe;
    if (h >= 0.f) {
        if (h < 60.f) {
            cv.glow(B, 22.f * k, edge, 0.6f * (1.f - h / 60.f));
            cv.glow(B, 7.f * k, WHITE, 0.9f * (1.f - h / 60.f));
        }
        // fenda que fica brilhando sobre o alvo
        PointF f0(B.x - flip * r * 0.7f, B.y - r * 0.5f), f1(B.x + flip * r * 0.7f, B.y + r * 0.5f);
        float fu = clamp01(h / 300.f);
        cv.taper({ lerp(f0, f1, 0.5f + 0.5f * easeOut(std::min(1.f, h / 60.f))), lerp(f0, f1, 0.5f), f0 }, 4.f * k, 1.f * k, edge, 0.9f * (1.f - fu));
        burst(cv, Mat::Dark, fx.color, B, fx.seed + 12u, h, 8, 440.f, 0.12f, 1.4f, 0.4f, B.y + sc.halfB);
    }
}

// Payback: quem usa encolhe atrás de um escudo de sombra azul-escuro, guardando o golpe, e devolve um soco que acerta
// duas vezes: um estalo pequeno e logo depois uma onda maior
void fxMv_payback(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color navy = rgb(45, 40, 110), dark = rgb(20, 16, 40), edge = rgb(130, 120, 240);
    const float hold = 300.f;

    // escudo que se fecha
    if (t < hold + 100.f) {
        float u = clamp01(t / hold);
        float fade = clamp01(1.f - (t - hold) / 100.f);
        float rr = std::max(sc.halfA, 12.f * k) * (1.2f - 0.3f * easeOut(u));
        cv.shade(A, rr, rr, dark, 0.35f * fade);
        cv.ring(A, rr, 3.f * k, navy, 0.7f * fade, 0.9f, 0.f, 0.f, false);
        cv.ring(A, rr, 1.4f * k, edge, 0.8f * fade * (0.6f + 0.4f * std::sin(t * 0.04f)), 0.9f);
        cv.light(A, edge, 1);
    }

    // soco
    const float travel = std::max(90.f, L / k * 0.7f);
    float a = t - hold;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, B, easeIn(clamp01(ms / travel))); };
        PointF p = at(a);
        cv.taper(trailPath(at, a, 10.f, 6), 12.f * k, 2.f * k, navy, 0.6f, false);
        cv.disc(p, 7.f * k, 6.f * k, std::atan2(dir.y, dir.x), dark, 1.f);
        cv.disc(PointF(p.x - perp.x * 1.f * k, p.y - perp.y * 1.f * k), 5.5f * k, 4.6f * k, std::atan2(dir.y, dir.x), navy, 1.f);
        cv.glow(p, 9.f * k, edge, 0.6f);
    }

    // dois impactos
    float h = a - travel;
    if (h >= 0.f) {
        for (int s = 0; s < 2; ++s) {
            float hs = h - s * 130.f;
            if (hs < 0.f) continue;
            float v = clamp01(hs / (300.f + s * 150.f));
            float big = s ? 1.7f : 1.f;
            if (hs < 60.f) {
                cv.glow(B, 18.f * k * big, edge, 0.6f * (1.f - hs / 60.f));
                cv.glow(B, 6.f * k * big, WHITE, 0.9f * (1.f - hs / 60.f));
            }
            cv.ring(B, (5.f + 16.f * big * easeOut(v)) * k, (3.f * (1.f - v) + 0.6f) * k, s ? edge : navy, 0.8f * (1.f - v), 0.6f);
        }
        if (h >= 130.f) burst(cv, Mat::Dark, fx.color, B, fx.seed + 10u, h - 130.f, 9, 480.f, 0.12f, 1.5f, 0.45f, feetB.y);
        cv.light(B, edge, (int)(3 * (1.f - clamp01(h / 450.f))));
    }
}

// Power Trip: anéis coloridos de poder sobem em sequência dos pés à cabeça de quem usa, o corpo carrega de energia
// dourada e escura e dispara num cometa que explode no alvo
void fxMv_power_trip(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const Color gold = rgb(240, 190, 70), dark = rgb(50, 25, 70), edge = rgb(185, 120, 245);
    const float charge = 420.f;
    const float ha = std::max(sc.halfA, 12.f * k);

    // anéis subindo
    const Color tints[4] = { rgb(235, 70, 70), rgb(80, 140, 240), rgb(90, 210, 110), rgb(240, 200, 70) };
    for (int r = 0; r < 4; ++r) {
        float u = clamp01((t - r * 80.f) / 260.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF c(A.x, feetA.y - u * ha * 2.f);
        cv.ring(c, ha * (0.9f - 0.2f * u), 2.8f * k, tints[r], 0.9f * bump(u), 0.4f);
        cv.glow(c, ha * 0.6f, tints[r], 0.2f * bump(u));
    }
    if (t < charge + 60.f) {
        float u = clamp01(t / charge);
        cv.glow(A, (10.f + 10.f * u) * k, gold, 0.45f * u);
        cv.light(A, gold, (int)(3 * u));
    }

    const float travel = std::max(110.f, L / k * 0.8f);
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, B, clamp01(ms / travel)); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 10.f, 8), 16.f * k, dark, edge, gold, 1.f);
        cv.glow(p, 6.f * k, rgb(255, 245, 210), 1.f);
        cv.light(p, gold, 3);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 480.f);
        if (h < 70.f) {
            cv.glow(B, 28.f * k, gold, 0.6f * (1.f - h / 70.f));
            cv.glow(B, 9.f * k, WHITE, 0.9f * (1.f - h / 70.f));
        }
        cv.ring(B, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, edge, 0.8f * (1.f - v), 0.6f);
        cv.ring(B, (4.f + 18.f * easeOut(v)) * k, 2.f * k, gold, 0.7f * (1.f - v), 0.6f);
        cv.sparks(B, fx.seed + 17u, 10, h, 420.f, 0.15f, gold, 0.45f);
        burst(cv, Mat::Dark, fx.color, B, fx.seed + 18u, h, 6, 440.f, 0.11f, 1.3f, 0.4f, feetB.y);
        cv.light(B, gold, (int)(4 * (1.f - v)));
    }
}

// Punishment: uma coluna maciça de sombra desce do alto sobre o alvo (a sombra dela cresce no chão antes), esmaga com
// trincas no chão, poeira e lascas escuras
void fxMv_punishment(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float hb = std::max(sc.halfB, 12.f * k);
    const float D = (float)fx.duration;
    const Color dark = rgb(28, 16, 40), side = rgb(60, 40, 80), edge = rgb(170, 105, 235);
    const float slam = 360.f;
    const float out = clamp01((D - t) / 260.f);
    const float halfW = 10.f * k;

    // sombra crescendo no chão
    float su = clamp01(t / slam);
    cv.shade(feetB, (6.f + 10.f * su) * k, (3.f + 4.f * su) * k, rgb(10, 5, 12), 0.6f * su * out);

    // coluna
    float colA = clamp01(t / 80.f) * clamp01(1.f - (t - slam - 200.f) / 200.f);
    if (colA > 0.f) {
        float drop = easeIn(su);
        float bottom = feetB.y - 4.f * k - (1.f - drop) * hb * 3.f;
        float top = bottom - hb * 3.2f;
        PointF b0(B.x, bottom), t0(B.x, top);
        cv.line(t0, b0, halfW * 2.4f, dark, 0.95f * colA, false);
        cv.line(PointF(B.x + halfW * 0.6f, top), PointF(B.x + halfW * 0.6f, bottom), halfW * 0.8f, side, 0.6f * colA, false);
        cv.line(PointF(B.x - halfW * 0.9f, top), PointF(B.x - halfW * 0.9f, bottom), 2.6f * k, edge, 0.7f * colA);
        cv.disc(b0, halfW * 1.2f, 3.f * k, 0.f, side, 0.9f * colA);
        if (t < slam) {
            for (int i = 0; i < 3; ++i) {
                float lx = B.x + (i - 1) * halfW * 1.4f;
                cv.taper({ PointF(lx, top), PointF(lx, top - 18.f * k) }, 2.6f * k, 0.5f * k, edge, 0.5f * colA);
            }
        }
    }

    float h = t - slam;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) {
            cv.glow(feetB, 30.f * k, edge, 0.55f * (1.f - h / 70.f));
            cv.glow(B, 8.f * k, WHITE, 0.8f * (1.f - h / 70.f));
        }
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.3f;
            float len = (14.f + 10.f * rnd(fx.seed, i, 3)) * k * easeOut(clamp01(h / 100.f));
            PointF e(feetB.x + std::cos(ang) * len, feetB.y + std::sin(ang) * len * 0.45f);
            cv.polyline(jagged(feetB, e, fx.seed + i, 2.f * k, 4), 2.6f * k, rgb(25, 15, 20), 0.8f * out, false);
        }
        cv.ring(feetB, (8.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(150, 138, 125), 0.7f * (1.f - v), 0.45f, 0.f, 0.f, false);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - (i % 2) * 30.f) / 620.f);
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 22.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 9.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, rgb(160, 148, 135), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 19u, h, 8, 540.f, 0.12f, 1.4f, 0.6f, feetB.y);
        groundMark(cv, Mat::Ground, feetB, 14.f * k, 0.6f * out, fx.seed);
        cv.light(B, edge, (int)(3 * (1.f - v)));
    }
}

// Pursuit: quem usa vira um vulto de sombra que dispara rente ao chão deixando imagens fantasmas pelo caminho e golpeia
// o alvo com um estalo roxo
void fxMv_pursuit(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color ghost = rgb(50, 32, 70), edge = rgb(175, 110, 240);
    const float dash = 200.f;
    const float ha = std::max(sc.halfA, 12.f * k);

    if (t < dash + 150.f) {
        float u = clamp01(t / dash);
        float fade = clamp01(1.f - (t - dash) / 150.f);
        PointF front = lerp(A, B, easeIn(u) * 0.9f);
        // imagens fantasma
        for (int g = 1; g <= 4; ++g) {
            float gu = std::max(0.f, easeIn(u) * 0.9f - g * 0.15f);
            PointF p = lerp(A, B, gu);
            cv.disc(p, ha * 0.6f, ha * 0.8f, 0.f, ghost, (0.45f - g * 0.09f) * fade);
        }
        cv.taper({ front, lerp(A, front, 0.5f), A }, ha * 1.2f, 3.f * k, ghost, 0.5f * fade, false);
        cv.disc(front, ha * 0.62f, ha * 0.82f, 0.f, rgb(25, 14, 36), 0.85f * fade);
        cv.glow(front, ha * 0.7f, edge, 0.35f * fade);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 1) * ha;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * L * 0.4f * u, a.y - dir.y * L * 0.4f * u);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, edge, 0.7f * fade);
        }
        PointF g0 = lerp(feetA, feetB, easeIn(u) * 0.9f);
        cv.shade(g0, ha * 0.7f, ha * 0.25f, rgb(10, 5, 12), 0.4f * fade);
    }

    float h = t - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        if (h < 60.f) {
            cv.glow(B, 22.f * k, edge, 0.65f * (1.f - h / 60.f));
            cv.glow(B, 7.f * k, WHITE, 0.9f * (1.f - h / 60.f));
        }
        cv.ring(B, (5.f + 20.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, edge, 0.75f * (1.f - v), 0.6f);
        for (int i = 0; i < 5; ++i) {
            float u = clamp01((h - i * 20.f) / 460.f);
            if (u <= 0.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 4) * 10.f * k, B.y + srnd(fx.seed, i, 5) * 6.f * k - u * 10.f * k);
            cv.cloud(p, (5.f + 6.f * u) * k, i + u, i, ghost, 0.55f * bump(u), false);
        }
        cv.sparks(B, fx.seed + 22u, 7, h, 340.f, 0.13f, edge, 0.45f);
        cv.light(B, edge, (int)(3 * (1.f - v)));
    }
}

// Snarl: quem usa rosna e solta ondas sonoras serrilhadas vermelho-escuras em leque, que se abrem até o fim do alcance
// tremendo o ar com bafo escuro
void fxMv_snarl(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const float base = std::atan2(d.y, d.x);
    const float D = (float)fx.duration;
    const Color dark = rgb(45, 10, 25), red = rgb(210, 50, 70), hot = rgb(255, 140, 140);
    const float halfAng = 0.42f;

    // boca rosnando
    float m = clamp01(t / 100.f) * clamp01((D - 250.f - t) / 200.f);
    cv.glow(F, (8.f + 2.f * std::sin(t * 0.06f)) * k, red, 0.5f * m);
    cv.light(F, red, (int)(2 * m));

    for (int w = 0; w < 5; ++w) {
        float st = w * 110.f;
        float u = clamp01((t - st) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        float rr = 6.f * k + easeOut(u) * L;
        float al = (1.f - u) * clamp01(u * 6.f);
        std::vector<PointF> pts;
        for (int i = 0; i <= 10; ++i) {
            float ang = base - halfAng + 2.f * halfAng * i / 10.f;
            float jag = (i % 2 ? 1.f : -1.f) * 3.5f * k * (1.f - u * 0.5f) + srnd(fx.seed + w, i, (uint32_t)(t / 40.f)) * 1.5f * k;
            float r2 = rr + jag;
            pts.emplace_back(F.x + std::cos(ang) * r2, F.y + std::sin(ang) * r2);
        }
        cv.polyline(pts, 5.f * k, dark, 0.7f * al, false);
        cv.polyline(pts, 2.5f * k, red, 0.9f * al);
        cv.glow(pts[5], 4.f * k, hot, 0.5f * al);
    }

    // bafo escuro saindo em leque
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((t - i * 60.f) / 700.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = base + srnd(fx.seed, i, 3) * halfAng * 0.8f;
        float rr = easeOut(u) * L * 0.8f;
        PointF p(F.x + std::cos(ang) * rr, F.y + std::sin(ang) * rr);
        cv.cloud(p, (4.f + 9.f * u) * k, u + i, i, rgb(55, 25, 40), 0.4f * bump(u), false);
    }
}

// Sucker Punch: num piscar, um punho de sombra sai por baixo, rápido demais, acerta o alvo antes de tudo com um clarão
// em estrela e linhas de velocidade
void fxMv_sucker_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color fist = rgb(35, 20, 50), edge = rgb(185, 120, 250), star = rgb(240, 225, 255);
    const float launch = 60.f, hitT = 140.f;

    if (t < launch + 40.f) cv.glow(A, 10.f * k, edge, 0.5f * bump(clamp01(t / (launch + 40.f))));

    // punho vindo de baixo em curva
    PointF low(A.x + dir.x * 6.f * k, A.y + sc.halfA * 0.6f);
    auto at = [&](float ms) {
        float u = clamp01((ms - launch) / (hitT - launch));
        PointF p = lerp(low, B, u);
        p.y += std::sin(u * PI) * 8.f * k;
        return p;
    };
    if (t >= launch && t < hitT + 80.f) {
        float fade = clamp01(1.f - (t - hitT) / 80.f);
        float tt = std::min(t, hitT);
        PointF p = at(tt);
        cv.taper(trailPath(at, tt, 8.f, 7), 12.f * k, 2.f * k, edge, 0.5f * fade);
        cv.disc(p, 6.5f * k, 5.5f * k, std::atan2(dir.y, dir.x), fist, fade);
        cv.ring(p, 5.5f * k, 1.6f * k, edge, 0.8f * fade, 0.85f);
    }

    float h = t - hitT;
    if (h >= 0.f) {
        float v = clamp01(h / 360.f);
        float s = (1.f - v);
        // estrela de impacto
        for (int i = 0; i < 4; ++i) {
            float ang = i * PI * 0.25f + 0.2f;
            float len = (i % 2 ? 10.f : 18.f) * k * (0.6f + 0.4f * easeOut(clamp01(h / 60.f)));
            PointF a(B.x + std::cos(ang) * len, B.y + std::sin(ang) * len);
            PointF b(B.x - std::cos(ang) * len, B.y - std::sin(ang) * len);
            cv.line(a, b, 3.f * k, edge, 0.8f * s * s);
            cv.line(a, b, 1.2f * k, star, 0.9f * s * s);
        }
        if (h < 60.f) cv.glow(B, 20.f * k, edge, 0.6f * (1.f - h / 60.f));
        cv.ring(B, (4.f + 18.f * easeOut(v)) * k, 2.5f * k * s + 0.5f * k, edge, 0.7f * s, 0.6f);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 1) * 10.f * k;
            PointF a(B.x - dir.x * 8.f * k + perp.x * lane, B.y - dir.y * 8.f * k + perp.y * lane);
            PointF b(a.x - dir.x * 22.f * k, a.y - dir.y * 22.f * k);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, edge, 0.6f * s);
        }
        burst(cv, Mat::Dark, fx.color, B, fx.seed + 23u, h, 6, 380.f, 0.12f, 1.2f, 0.4f, B.y + sc.halfB);
        cv.light(B, edge, (int)(3 * s));
    }
}

// Thief: uma mão de sombra com dedos compridos se estica até o alvo, agarra um brilho dourado e puxa de volta até quem
// usa, que absorve o tesouro roubado num lampejo
void fxMv_thief(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color shadow = rgb(26, 14, 36), edge = rgb(165, 105, 230), gold = rgb(255, 205, 80);
    const float reach = 320.f, grab = 420.f, back = 780.f;

    // quanto a mão está esticada (0..1)
    float ext;
    if (t < reach) ext = easeOut(t / reach);
    else if (t < grab) ext = 1.f;
    else ext = 1.f - easeIn(clamp01((t - grab) / (back - grab)));
    float al = clamp01(t / 60.f) * clamp01((back + 60.f - t) / 80.f);

    PointF hand = lerp(A, B, ext * 0.92f);
    if (al > 0.f && ext > 0.02f) {
        std::vector<PointF> arm;
        for (int i = 0; i < 8; ++i) {
            float u = 1.f - i / 7.f;
            PointF p = lerp(A, hand, u);
            float wv = std::sin(u * PI * 2.f + t * 0.015f) * 3.f * k * std::sin(u * PI);
            arm.emplace_back(p.x + perp.x * wv, p.y + perp.y * wv);
        }
        cv.taper(arm, 9.f * k, 4.f * k, shadow, 0.85f * al, false);
        cv.taper(arm, 3.f * k, 1.f * k, edge, 0.6f * al);
        // dedos: abertos indo, fechados voltando
        float open = t < grab ? 1.f : 0.35f;
        for (int f = -2; f <= 2; ++f) {
            float ang = std::atan2(dir.y, dir.x) + f * 0.32f * open;
            float len = (f == -2 ? 5.f : 8.f) * k;
            PointF tip(hand.x + std::cos(ang) * len, hand.y + std::sin(ang) * len);
            cv.taper({ tip, hand }, 2.6f * k, 3.4f * k, shadow, 0.9f * al, false);
            cv.glow(tip, 1.8f * k, edge, 0.6f * al);
        }
    }

    // brilho dourado: parado no alvo, depois preso na mão
    if (t < back) {
        PointF g = t < grab ? PointF(B.x + srnd(fx.seed, 0, 1) * 4.f * k, B.y) : hand;
        float tw = 0.75f + 0.25f * std::sin(t * 0.04f);
        float ga = clamp01(t / 150.f);
        cv.glow(g, 8.f * k, gold, 0.55f * ga * tw);
        cv.disc(g, 2.8f * k, 2.8f * k, 0.f, rgb(200, 140, 30), ga);
        cv.glow(g, 2.2f * k, rgb(255, 250, 220), ga);
        cv.line(PointF(g.x - 6.f * k * tw, g.y), PointF(g.x + 6.f * k * tw, g.y), 1.6f * k, gold, 0.8f * ga);
        cv.line(PointF(g.x, g.y - 6.f * k * tw), PointF(g.x, g.y + 6.f * k * tw), 1.6f * k, gold, 0.8f * ga);
        cv.light(g, gold, 2);
    }
    // agarrão no alvo
    float h = t - reach;
    if (h >= 0.f && h < 300.f) {
        float v = h / 300.f;
        if (h < 60.f) cv.glow(B, 16.f * k, edge, 0.5f * (1.f - h / 60.f));
        cv.ring(B, (4.f + 12.f * easeOut(v)) * k, 2.5f * k, edge, 0.6f * (1.f - v), 0.6f);
        cv.sparks(B, fx.seed + 24u, 5, h, 260.f, 0.1f, gold, 0.5f);
    }
    // absorvido por quem usa
    float e = t - back;
    if (e >= 0.f) {
        float v = clamp01(e / 300.f);
        if (e < 80.f) cv.glow(A, 16.f * k, gold, 0.6f * (1.f - e / 80.f));
        cv.ring(A, (4.f + 16.f * easeOut(v)) * k, 2.5f * k, gold, 0.7f * (1.f - v), 0.7f);
        cv.light(A, gold, (int)(3 * (1.f - v)));
    }
}
