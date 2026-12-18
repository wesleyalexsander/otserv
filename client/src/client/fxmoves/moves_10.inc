// Horn Leech: um chifre de madeira avança e se crava no alvo; depois esferas verdes de vida voltam para quem usou
void fxMv_horn_leech(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float stab = 220.f;
    const Color horn = rgb(226, 206, 156), hornEdge = rgb(96, 70, 40), sap = rgb(110, 225, 90);
    const PointF feetB(B.x, B.y + sc.halfB);

    // chifre: avança, crava, recua
    if (t < stab + 300.f) {
        float u = t < stab ? easeIn(clamp01(t / stab)) : 1.f - easeOut(clamp01((t - stab - 140.f) / 160.f));
        float fade = clamp01((stab + 300.f - t) / 90.f);
        PointF base = lerp(A, B, 0.1f + 0.5f * u);
        for (int i = 0; i < 7; ++i) {
            float s = (float)i / 6.f;
            PointF p(base.x + dir.x * 24.f * k * s, base.y + dir.y * 24.f * k * s);
            float r = (6.f * (1.f - s) + 1.2f) * k;
            cv.disc(p, r + 1.f * k, r + 1.f * k, 0.f, hornEdge, 0.9f * fade);
        }
        for (int i = 0; i < 7; ++i) {
            float s = (float)i / 6.f;
            PointF p(base.x + dir.x * 24.f * k * s, base.y + dir.y * 24.f * k * s);
            float r = (6.f * (1.f - s) + 1.2f) * k;
            cv.disc(p, r, r, 0.f, mix(horn, sap, 0.25f * s), 0.95f * fade);
        }
        PointF tip(base.x + dir.x * 24.f * k, base.y + dir.y * 24.f * k);
        cv.glow(tip, 6.f * k, sap, 0.5f * fade);
        // linhas de avanço
        for (int i = 0; i < 4 && t < stab; ++i) {
            float lane = srnd(fx.seed, i, 1) * 8.f * k;
            PointF a(base.x + perp.x * lane, base.y + perp.y * lane);
            cv.taper({ a, PointF(a.x - dir.x * 22.f * k, a.y - dir.y * 22.f * k) }, 2.6f * k, 0.4f * k, rgb(200, 240, 180), 0.7f, false);
        }
    }
    // impacto
    float a = t - stab;
    if (a >= 0.f && a < 520.f) {
        float v = clamp01(a / 420.f);
        if (a < 70.f) {
            cv.glow(B, 22.f * k, sap, 0.6f * (1.f - a / 70.f));
            cv.glow(B, 7.f * k, WHITE, 1.f - a / 70.f);
        }
        cv.ring(B, (5.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(150, 235, 120), 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Grass, fx.color, B, fx.seed + 3, a, 7, 520.f, 0.1f, 2.2f, 0.5f, feetB.y);
    }
    // vida drenada do alvo para quem usou
    drainFlow(cv, fx, t, A, B, sap, stab + 80.f, 820.f);
    float h = t - (stab + 600.f);
    if (h > 0.f) {
        float v = clamp01(h / 520.f);
        FxCanvas& sf = *sc.self;
        sf.glow(A, 18.f * sf.k(), sap, 0.45f * bump(v));
        sf.ring(PointF(A.x, A.y + sc.halfA * 0.8f), (6.f + 14.f * easeOut(v)) * sf.k(), 2.6f * sf.k(), sap, 0.6f * (1.f - v), 0.45f);
        cv.light(A, sap, (int)(3 * (1.f - v)));
    }
}

// Jungle Healing: cipós e folhas sobem em espiral em volta de quem usa, com pólen verde subindo e luz de mata
void fxMv_jungle_healing(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float k = sf.k() * 1.2f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float H = sc.halfA * 2.2f + 10.f * k;
    const float fadeOut = clamp01((fx.duration - t) / 420.f);
    const Color vine = rgb(46, 128, 44), vineHi = rgb(120, 210, 80), leafDark = rgb(28, 80, 26);
    auto leaf = [&](const PointF& p, float s, float ang, const Color& c, float al) {
        sf.disc(p, s, s * 0.45f, ang, leafDark, al);
        sf.disc(p, s * 0.8f, s * 0.32f, ang, c, al);
    };
    // grama/musgo no chão
    sf.shade(feetA, 26.f * k, 10.f * k, rgb(40, 110, 40), 0.35f * clamp01(t / 300.f) * fadeOut);
    sf.ring(feetA, 20.f * k * (0.6f + 0.4f * easeOut(clamp01(t / 500.f))), 2.6f * k, vineHi, 0.5f * fadeOut, 0.4f, 0.08f, t * 0.004f);
    // três cipós em espiral
    float grow = easeOut(clamp01(t / 700.f));
    for (int v = 0; v < 3; ++v) {
        std::vector<PointF> pts;
        float ph = v * 2.f * PI / 3.f + t * 0.0025f;
        for (int i = 0; i <= 10; ++i) {
            float s = (float)i / 10.f * grow;
            float ang = ph + s * 2.6f * PI;
            float r = (16.f - 5.f * s) * k;
            pts.emplace_back(A.x + std::cos(ang) * r, feetA.y - s * H + std::sin(ang) * r * 0.35f);
        }
        sf.polyline(pts, 3.f * k, vine, 0.85f * fadeOut, false);
        sf.polyline(pts, 1.2f * k, vineHi, 0.7f * fadeOut, false);
        for (int i = 2; i <= 10; i += 3) {
            float ang = std::atan2(pts[i].y - pts[i - 1].y, pts[i].x - pts[i - 1].x) + 0.9f;
            leaf(pts[i], 4.5f * k, ang, vineHi, 0.9f * fadeOut);
        }
        sf.glow(pts.back(), 5.f * k, rgb(170, 255, 140), 0.7f * fadeOut);
    }
    // pólen verde subindo
    for (int i = 0; i < 16; ++i) {
        float start = rnd(fx.seed, i, 2) * (fx.duration - 700.f);
        float u = (t - start) / 700.f;
        if (u < 0.f || u > 1.f) continue;
        PointF p(A.x + srnd(fx.seed, i, 3) * 18.f * k + std::sin(u * 6.f + i) * 3.f * k, feetA.y - u * H * 1.1f);
        sf.glow(p, 3.f * k, rgb(150, 255, 120), 0.8f * bump(u));
        sf.glow(p, 1.2f * k, WHITE, 0.8f * bump(u));
    }
    sf.glow(A, 26.f * k, rgb(90, 220, 90), 0.3f * bump(clamp01(t / (float)fx.duration)));
    cv.light(A, rgb(100, 230, 100), (int)(4 * fadeOut));
}

// Leaf Blade: uma lâmina-folha comprida corta o alvo em arco, deixando rastro verde e um risco de corte
void fxMv_leaf_blade(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF d(B.x - sc.A.x, B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float base = std::atan2(dir.y, dir.x);
    const float wind = 120.f, swing = 170.f;
    const float R = std::max(sc.halfB * 1.3f, 20.f * k);
    const PointF piv(B.x - dir.x * R * 0.55f, B.y - dir.y * R * 0.55f);
    const Color blade = rgb(80, 200, 70), edge = rgb(200, 255, 170), dark = rgb(24, 90, 30);
    auto at = [&](float ms) {
        float u = clamp01(ms / swing);
        float ang = base - 1.5f + 3.f * easeOut(u);
        return PointF(piv.x + std::cos(ang) * R, piv.y + std::sin(ang) * R * 0.8f);
    };
    // preparação: brilho na lâmina erguida
    if (t < wind) {
        float u = t / wind;
        PointF p = at(0.f);
        cv.glow(p, 10.f * k * u, blade, 0.6f * u);
    }
    float s = t - wind;
    if (s >= 0.f && s < swing + 200.f) {
        float fade = clamp01((swing + 200.f - s) / 200.f);
        float sc2 = std::min(s, swing);
        std::vector<PointF> tr = trailPath(at, sc2, 14.f, 10);
        comet(cv, tr, 14.f * k, rgb(40, 150, 50), blade, edge, 0.9f * fade);
        if (s < swing) {
            PointF p = at(s);
            float ang = std::atan2(p.y - piv.y, p.x - piv.x);
            PointF q(piv.x + (p.x - piv.x) * 0.35f, piv.y + (p.y - piv.y) * 0.35f);
            PointF m = lerp(q, p, 0.5f);
            cv.disc(m, length(PointF(p.x - q.x, p.y - q.y)) * 0.55f, 4.5f * k, ang, dark, 1.f);
            cv.disc(m, length(PointF(p.x - q.x, p.y - q.y)) * 0.5f, 3.2f * k, ang, blade, 1.f);
            cv.line(q, p, 1.f * k, edge, 0.9f, true);
        }
    }
    // corte e folhas soltas
    float h = t - wind - swing * 0.6f;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        PointF c1 = at(0.f), c2 = at(swing);
        PointF m1 = lerp(c1, B, 0.6f), m2 = lerp(c2, B, 0.6f);
        cv.line(m1, m2, 3.5f * k * (1.f - v), dark, 0.8f * (1.f - v), false);
        cv.line(m1, m2, 2.5f * k * (1.f - v), edge, 1.f - v);
        if (h < 70.f) cv.glow(B, 20.f * k, edge, 0.6f * (1.f - h / 70.f));
        burst(cv, Mat::Grass, fx.color, B, fx.seed + 7, h, 9, 600.f, 0.12f, 2.4f, 0.4f, B.y + sc.halfB);
        cv.light(B, blade, (int)(3 * (1.f - v)));
    }
}

// Leaf Storm: rajada de vento leva centenas de folhas que giram num redemoinho enorme sobre a área do alvo
void fxMv_leaf_storm(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.85f;
    const float travel = 320.f;
    const float fadeOut = clamp01((fx.duration - t) / 450.f);
    const Color greens[3] = { rgb(60, 170, 50), rgb(110, 200, 60), rgb(40, 130, 40) };
    const Color dark = rgb(22, 70, 22);
    auto leaf = [&](const PointF& p, float s, float ang, const Color& c, float al) {
        cv.disc(p, s, s * 0.45f, ang, dark, al);
        cv.disc(p, s * 0.82f, s * 0.32f, ang, c, al);
    };
    // folhas sendo sopradas de quem usa até a área
    for (int i = 0; i < 10; ++i) {
        float st = rnd(fx.seed, i, 1) * 200.f;
        float u = (t - st) / travel;
        if (u < 0.f || u > 1.f) continue;
        PointF p = lerp(A, B, easeIn(u));
        p.x += srnd(fx.seed, i, 2) * 14.f * k;
        p.y += srnd(fx.seed, i, 3) * 10.f * k - std::sin(u * PI) * 12.f * k;
        leaf(p, 5.f * k, t * 0.02f + i, greens[i % 3], 0.9f);
    }
    float a = t - travel;
    if (a < 0.f) return;
    float grow = easeOut(clamp01(a / 450.f));
    // sombra e vento rasteiro
    cv.shade(feetB, R * grow, R * 0.45f * grow, rgb(30, 50, 25), 0.25f * fadeOut);
    for (int w = 0; w < 3; ++w) {
        std::vector<PointF> arc;
        float ph = a * 0.006f + w * 2.1f;
        float rr = R * (0.45f + 0.25f * w) * grow;
        for (int i = 0; i <= 9; ++i) {
            float ang = ph + i * 0.2f;
            arc.emplace_back(feetB.x + std::cos(ang) * rr, feetB.y - (8.f + 10.f * w) * k + std::sin(ang) * rr * 0.45f);
        }
        cv.polyline(arc, 2.6f * k, rgb(200, 235, 190), 0.4f * fadeOut, false);
    }
    // redemoinho de folhas
    for (int i = 0; i < 40; ++i) {
        float r0 = (0.2f + 0.8f * rnd(fx.seed, i, 4)) * R * grow;
        float sp = (0.004f + 0.003f * rnd(fx.seed, i, 5)) * (i % 5 == 0 ? -1.f : 1.f);
        float ang = rnd(fx.seed, i, 6) * 2.f * PI + a * sp;
        float hgt = (6.f + 40.f * rnd(fx.seed, i, 7)) * k + std::sin(a * 0.005f + i) * 6.f * k;
        PointF p(feetB.x + std::cos(ang) * r0, feetB.y + std::sin(ang) * r0 * 0.45f - hgt);
        float al = clamp01(a / 200.f - rnd(fx.seed, i, 8)) * fadeOut;
        leaf(p, (4.f + 2.5f * rnd(fx.seed, i, 9)) * k, ang * 2.f + a * 0.01f, greens[i % 3], al);
    }
    // acertos no alvo
    for (int i = 0; i < 4; ++i) {
        float h = a - 150.f - i * 180.f;
        if (h < 0.f || h > 120.f) continue;
        PointF hp(B.x + srnd(fx.seed, i, 10) * sc.halfB * 0.6f, B.y + srnd(fx.seed, i, 11) * sc.halfB * 0.6f);
        cv.glow(hp, 12.f * k, rgb(180, 255, 150), 0.6f * (1.f - h / 120.f));
    }
    groundMark(cv, Mat::Grass, feetB, R * 0.6f, 0.5f * grow * fadeOut, fx.seed);
    cv.light(B, rgb(120, 220, 90), (int)(3 * fadeOut));
}

// Leaf Tornado: um funil de vento com folhas girando sobe em volta do alvo e se desfaz no alto
void fxMv_leaf_tornado(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.4f;
    const float H = std::max(sc.halfB * 3.f, 70.f * k);
    const float grow = easeOut(clamp01(t / 400.f));
    const float fadeOut = clamp01((fx.duration - t) / 400.f);
    const Color green = rgb(80, 185, 60), dark = rgb(22, 75, 24), windC = rgb(190, 230, 180);
    // poeira e sombra na base
    cv.shade(feetB, R * 1.1f, R * 0.45f, rgb(40, 55, 30), 0.3f * grow * fadeOut);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + t * 0.008f;
        PointF p(feetB.x + std::cos(ang) * R * 0.9f, feetB.y + std::sin(ang) * R * 0.4f - 3.f * k);
        cv.cloud(p, 7.f * k, ang, i, rgb(180, 170, 140), 0.3f * grow * fadeOut, false);
    }
    // faixas de vento do funil
    for (int b = 0; b < 5; ++b) {
        float hy = (float)b / 4.f;
        float rr = (R * 0.35f + R * 0.75f * hy) * grow;
        std::vector<PointF> arc;
        float ph = t * (0.012f - 0.0015f * b) + b * 1.3f;
        for (int i = 0; i <= 10; ++i) {
            float ang = ph + i * 0.32f;
            arc.emplace_back(feetB.x + std::cos(ang) * rr, feetB.y - hy * H * grow + std::sin(ang) * rr * 0.3f);
        }
        cv.polyline(arc, 2.6f * k, windC, 0.45f * fadeOut, false);
    }
    // folhas na hélice
    for (int i = 0; i < 26; ++i) {
        float cyc = 900.f + 300.f * rnd(fx.seed, i, 1);
        float u = std::fmod(t + rnd(fx.seed, i, 2) * cyc, cyc) / cyc;
        float rr = (R * 0.35f + R * 0.8f * u) * grow;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI + t * 0.013f;
        PointF p(feetB.x + std::cos(ang) * rr, feetB.y - u * H * grow + std::sin(ang) * rr * 0.3f);
        bool front = std::sin(ang) > 0.f;
        float al = bump(u) * fadeOut * (front ? 1.f : 0.6f);
        float s = 4.f * k;
        cv.disc(p, s, s * 0.45f, ang * 1.7f, dark, al);
        cv.disc(p, s * 0.8f, s * 0.3f, ang * 1.7f, green, al);
    }
    if (t < 120.f) cv.glow(B, 18.f * k, rgb(170, 255, 140), 0.5f * (1.f - t / 120.f));
    groundMark(cv, Mat::Grass, feetB, R * 0.5f, 0.4f * grow * fadeOut, fx.seed);
}

// Leafage: algumas folhas afiadas são arremessadas em arco curto e batem no alvo soltando pedacinhos
void fxMv_leafage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const float travel = 180.f;
    const Color green = rgb(100, 200, 70), dark = rgb(30, 90, 30);
    for (int e = 0; e < 3; ++e) {
        float a = t - e * 90.f;
        if (a < 0.f) continue;
        PointF target(B.x + srnd(fx.seed, e, 1) * sc.halfB * 0.5f, B.y + srnd(fx.seed, e, 2) * sc.halfB * 0.4f);
        float arc = (8.f + 6.f * rnd(fx.seed, e, 3)) * k * (e == 1 ? -1.f : 1.f);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(A, target, u);
            p.y -= std::sin(u * PI) * arc;
            return p;
        };
        if (a < travel) {
            PointF p = at(a);
            std::vector<PointF> tr = trailPath(at, a, 14.f, 6);
            cv.taper(tr, 4.f * k, 0.5f * k, rgb(170, 240, 140), 0.6f, false);
            float spin = a * 0.04f + e;
            cv.disc(p, 6.f * k, 2.8f * k, spin, dark, 1.f);
            cv.disc(p, 5.f * k, 2.f * k, spin, green, 1.f);
            continue;
        }
        float h = a - travel;
        if (h > 450.f) continue;
        float v = clamp01(h / 350.f);
        if (h < 60.f) cv.glow(target, 12.f * k, rgb(180, 255, 140), 0.6f * (1.f - h / 60.f));
        cv.ring(target, (3.f + 10.f * easeOut(v)) * k, 2.5f * k * (1.f - v), green, 0.7f * (1.f - v), 0.7f);
        burst(cv, Mat::Grass, fx.color, target, fx.seed + e * 13u, h, 4, 420.f, 0.09f, 1.8f, 0.5f, B.y + sc.halfB);
    }
}

// Magical Leaf: folhas que brilham em cores do arco-íris fazem curvas no ar e perseguem o alvo, estourando em brilho
void fxMv_magical_leaf(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(320.f, L / k * 3.f);
    for (int e = 0; e < 5; ++e) {
        float a = t - e * 70.f;
        if (a < 0.f) continue;
        float side = (e % 2 ? 1.f : -1.f) * (14.f + 8.f * rnd(fx.seed, e, 1)) * k;
        Color hc = hue(std::fmod(e * 0.2f + t * 0.0006f, 1.f));
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            float curl = std::sin(u * PI * 1.5f) * side * (1.f - u);
            PointF p = lerp(A, B, easeIn(u) * 0.3f + u * 0.7f);
            return PointF(p.x + perp.x * curl, p.y + perp.y * curl - std::sin(u * PI) * 8.f * k);
        };
        if (a < travel) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 16.f, 8), 7.f * k, hc, mix(hc, WHITE, 0.4f), WHITE, 0.7f);
            float spin = a * 0.03f + e;
            cv.disc(p, 6.f * k, 2.8f * k, spin, rgb(30, 100, 40), 1.f);
            cv.disc(p, 5.f * k, 2.f * k, spin, mix(rgb(110, 220, 90), hc, 0.35f), 1.f);
            cv.glow(p, 9.f * k, hc, 0.5f);
            cv.light(p, hc, 1);
            continue;
        }
        float h = a - travel;
        if (h > 420.f) continue;
        float v = clamp01(h / 380.f);
        PointF hp(B.x + srnd(fx.seed, e, 2) * sc.halfB * 0.4f, B.y + srnd(fx.seed, e, 3) * sc.halfB * 0.4f);
        if (h < 60.f) cv.glow(hp, 16.f * k, hc, 0.7f * (1.f - h / 60.f));
        cv.ring(hp, (3.f + 12.f * easeOut(v)) * k, 2.5f * k * (1.f - v), hc, 0.8f * (1.f - v), 0.8f);
        for (int j = 0; j < 4; ++j) {
            float ang = j * PI * 0.5f + e;
            PointF sp(hp.x + std::cos(ang) * 10.f * k * easeOut(v), hp.y + std::sin(ang) * 10.f * k * easeOut(v));
            cv.glow(sp, 2.5f * k, hue(std::fmod(j * 0.25f + e * 0.2f, 1.f)), 0.9f * (1.f - v));
        }
    }
}

// Mega Drain: o alvo é envolvido por brilho verde e a energia dele sobe em fios e esferas até quem usou
void fxMv_mega_drain(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color g = rgb(90, 230, 90), gDeep = rgb(30, 140, 50);
    const float fadeOut = clamp01((fx.duration - t) / 400.f);
    // alvo envolvido: anel verde no chão e brilho pulsando
    float on = clamp01(t / 250.f) * clamp01((fx.duration - 300.f - t) / 300.f);
    cv.ring(feetB, (14.f + 2.f * std::sin(t * 0.02f)) * k, 2.8f * k, g, 0.7f * on, 0.45f);
    cv.shade(feetB, 16.f * k, 6.f * k, gDeep, 0.3f * on);
    FxCanvas& bc = *sc.body;
    bc.glow(B, 20.f * bc.k(), g, 0.35f * on * (0.7f + 0.3f * std::sin(t * 0.03f)));
    // partículas saindo do corpo do alvo
    for (int i = 0; i < 10; ++i) {
        float cyc = 500.f;
        float u = std::fmod(t + rnd(fx.seed, i, 1) * cyc, cyc) / cyc;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float rr = (16.f * (1.f - u)) * k;
        PointF p(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.8f);
        cv.glow(p, 2.6f * k, g, 0.9f * bump(u) * on);
    }
    drainFlow(cv, fx, t, A, B, g, 150.f, 900.f);
    drainFlow(cv, fx, t, A, B, rgb(170, 255, 150), 350.f, 800.f);
    // quem usou recebe
    float h = t - 600.f;
    if (h > 0.f) {
        FxCanvas& sf = *sc.self;
        float v = clamp01(h / 600.f);
        sf.glow(A, 22.f * sf.k(), g, 0.45f * bump(v));
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((h - i * 60.f) / 500.f);
            PointF p(A.x + srnd(fx.seed, i, 3) * 12.f * sf.k(), A.y + sc.halfA * 0.6f - u * sc.halfA * 1.8f);
            sf.glow(p, 2.5f * sf.k(), rgb(170, 255, 150), bump(u) * 0.9f);
        }
    }
    cv.light(B, g, (int)(3 * fadeOut));
}

// Needle Arm: um braço coberto de espinhos golpeia o alvo e espalha agulhas verdes para todo lado
void fxMv_needle_arm(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float punch = 170.f;
    const Color arm = rgb(70, 150, 60), armDark = rgb(25, 70, 25), spike = rgb(235, 230, 170);
    if (t < punch + 140.f) {
        float u = t < punch ? easeIn(clamp01(t / punch)) : 1.f;
        float fade = clamp01((punch + 140.f - t) / 140.f);
        PointF fist = lerp(A, B, 0.2f + 0.65f * u);
        PointF elbow = lerp(A, fist, 0.35f);
        cv.line(elbow, fist, 9.f * k, armDark, 0.9f * fade, false);
        cv.line(elbow, fist, 6.5f * k, arm, 0.95f * fade, false);
        cv.disc(fist, 8.f * k, 8.f * k, 0.f, armDark, fade);
        cv.disc(fist, 6.5f * k, 6.5f * k, 0.f, arm, fade);
        // espinhos no punho e no braço
        for (int i = 0; i < 9; ++i) {
            float ang = i / 9.f * 2.f * PI + 0.3f;
            PointF r0(fist.x + std::cos(ang) * 6.f * k, fist.y + std::sin(ang) * 6.f * k);
            PointF r1(fist.x + std::cos(ang) * 12.f * k, fist.y + std::sin(ang) * 12.f * k);
            cv.taper({ r1, r0 }, 0.6f * k, 2.8f * k, armDark, fade, false);
            cv.line(r0, r1, 1.2f * k, spike, 0.8f * fade, false);
        }
        if (t < punch) {
            for (int i = 0; i < 3; ++i) {
                PointF p = lerp(elbow, fist, 0.3f + 0.3f * i);
                cv.taper({ PointF(p.x - dir.x * 16.f * k, p.y - dir.y * 16.f * k), p }, 2.6f * k, 0.4f * k, rgb(200, 240, 170), 0.6f, false);
            }
        }
    }
    float h = t - punch;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        if (h < 70.f) {
            cv.glow(B, 24.f * k, rgb(200, 255, 160), 0.6f * (1.f - h / 70.f));
            cv.glow(B, 8.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.4f * k, arm, 0.8f * (1.f - v), 0.6f);
        // agulhas voando
        for (int i = 0; i < 14; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float sp = (30.f + 20.f * rnd(fx.seed, i, 2)) * k;
            float u = clamp01(h / (380.f + 120.f * rnd(fx.seed, i, 3)));
            if (u >= 1.f) continue;
            PointF p(B.x + std::cos(ang) * sp * easeOut(u), B.y + std::sin(ang) * sp * easeOut(u) * 0.8f + u * u * 10.f * k);
            PointF q(p.x - std::cos(ang) * 6.f * k, p.y - std::sin(ang) * 6.f * k * 0.8f);
            cv.line(q, p, 2.6f * k, armDark, 1.f - u, false);
            cv.line(q, p, 1.2f * k, spike, 1.f - u, false);
        }
    }
}

// Petal Blizzard: uma nevasca de pétalas rosa gira em volta de quem usa e se abre pela área com o vento
void fxMv_petal_blizzard(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float grow = easeOut(clamp01(t / 700.f));
    const float fadeOut = clamp01((fx.duration - t) / 450.f);
    const Color pinks[3] = { rgb(255, 150, 190), rgb(250, 110, 160), rgb(255, 200, 220) };
    const Color edge = rgb(190, 60, 110);
    // vento no chão
    for (int w = 0; w < 2; ++w) {
        float rr = R * (0.4f + 0.45f * w) * grow;
        cv.ring(feetA, rr, 2.6f * k, rgb(255, 190, 215), 0.35f * fadeOut, 0.45f, 0.06f, t * 0.01f + w);
    }
    // pétalas girando em espiral para fora
    for (int i = 0; i < 36; ++i) {
        float cyc = 1100.f + 400.f * rnd(fx.seed, i, 1);
        float u = std::fmod(t + rnd(fx.seed, i, 2) * cyc, cyc) / cyc;
        float rr = (0.15f + 0.85f * u) * R * grow;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI + t * 0.006f + u * 2.f;
        float hgt = (4.f + 26.f * rnd(fx.seed, i, 4)) * k * (1.f - 0.5f * u);
        PointF p(feetA.x + std::cos(ang) * rr, feetA.y + std::sin(ang) * rr * 0.5f - hgt);
        float al = bump(u) * fadeOut * clamp01(t / 200.f);
        float s = (3.f + 1.5f * rnd(fx.seed, i, 5)) * k;
        float rot = ang * 2.f + t * 0.012f;
        float flip = 0.35f + 0.25f * std::sin(t * 0.02f + i);
        cv.disc(p, s, s * flip + 0.3f * k, rot, edge, al * 0.9f);
        cv.disc(p, s * 0.8f, s * flip, rot, pinks[i % 3], al);
    }
    cv.glow(A, 30.f * k, rgb(255, 170, 210), 0.25f * grow * fadeOut);
    cv.light(A, rgb(255, 150, 200), (int)(3 * fadeOut));
}

// Petal Dance: pétalas dançam em círculos em volta de quem usa e depois saem em fita ondulada até o alvo
void fxMv_petal_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dance = 550.f, travel = std::max(350.f, L / k * 2.2f);
    const Color pink = rgb(255, 130, 180), pinkHi = rgb(255, 205, 225), edge = rgb(185, 50, 105);
    auto petal = [&](const PointF& p, float s, float rot, float al) {
        cv.disc(p, s, s * 0.5f, rot, edge, al * 0.9f);
        cv.disc(p, s * 0.8f, s * 0.38f, rot, pink, al);
        cv.glow(p, s * 0.4f, pinkHi, al * 0.6f);
    };
    for (int i = 0; i < 20; ++i) {
        float delay = i * 18.f;
        float orbitAng = i / 20.f * 2.f * PI + t * 0.012f;
        float orbitR = (14.f + 6.f * std::sin(t * 0.01f + i)) * k;
        PointF orb(A.x + std::cos(orbitAng) * orbitR, A.y + std::sin(orbitAng) * orbitR * 0.55f - 4.f * k);
        float a = t - dance - delay;
        PointF p;
        float al = clamp01(t / 150.f);
        if (a < 0.f) {
            p = orb;
        } else if (a < travel) {
            float u = a / travel;
            PointF m = lerp(orb, B, easeIn(u));
            float wave = std::sin(u * PI * 3.f + i * 0.5f) * 12.f * k * (1.f - u);
            p = PointF(m.x + perp.x * wave, m.y + perp.y * wave);
        } else {
            float h = a - travel;
            float u = clamp01(h / 450.f);
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            p = PointF(B.x + std::cos(ang) * 24.f * k * easeOut(u), B.y + std::sin(ang) * 16.f * k * easeOut(u) + u * 10.f * k);
            al *= 1.f - u;
        }
        petal(p, 4.f * k, t * 0.015f + i, al);
    }
    float h = t - dance - travel;
    if (h >= 0.f && h < 500.f) {
        float v = clamp01(h / 450.f);
        if (h < 80.f) cv.glow(B, 24.f * k, pinkHi, 0.6f * (1.f - h / 80.f));
        cv.ring(B, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v), pink, 0.8f * (1.f - v), 0.6f);
        cv.light(B, pink, (int)(3 * (1.f - v)));
    }
    if (t < dance) cv.glow(A, 22.f * k, pink, 0.25f * bump(t / dance));
}

// Power Whip: um cipó grosso estala no ar em onda e chicoteia o alvo com um estalo de ar e folhas
void fxMv_power_whip(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float lash = 300.f;
    const Color vine = rgb(50, 130, 45), vineHi = rgb(130, 210, 90), dark = rgb(20, 60, 20);
    if (t < lash + 260.f) {
        float u = clamp01(t / lash);
        float fade = clamp01((lash + 260.f - t) / 200.f);
        float reach = easeOut(u);
        std::vector<PointF> pts;
        std::vector<PointF> hi;
        for (int i = 0; i <= 14; ++i) {
            float s = (float)i / 14.f;
            float along = s * L * (0.25f + 0.75f * reach);
            float wave = std::sin(s * PI * 2.f - u * PI * 4.f) * 14.f * k * (1.f - reach * 0.8f) * s;
            float lift = -std::sin(s * PI) * 18.f * k * (1.f - reach);
            PointF p(A.x + dir.x * along + perp.x * wave, A.y + dir.y * along + perp.y * wave + lift);
            pts.push_back(p);
            hi.emplace_back(p.x, p.y - 1.f * k);
        }
        cv.polyline(pts, 6.5f * k, dark, 0.9f * fade, false);
        cv.polyline(pts, 4.5f * k, vine, fade, false);
        cv.polyline(hi, 1.5f * k, vineHi, 0.8f * fade, false);
        for (int i = 3; i < 14; i += 3) {
            float ang = std::atan2(pts[i + 1].y - pts[i].y, pts[i + 1].x - pts[i].x) - 0.8f;
            cv.disc(pts[i], 4.f * k, 1.8f * k, ang, vineHi, fade);
        }
        if (t < lash) {
            std::vector<PointF> tipTrail;
            tipTrail.push_back(pts.back());
            tipTrail.push_back(pts[12]);
            tipTrail.push_back(pts[9]);
            cv.taper(tipTrail, 5.f * k, 1.f * k, rgb(210, 255, 180), 0.6f, false);
        }
    }
    float h = t - lash;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 60.f) {
            cv.glow(B, 26.f * k, rgb(220, 255, 190), 0.7f * (1.f - h / 60.f));
            cv.glow(B, 8.f * k, WHITE, 1.f - h / 60.f);
        }
        // estalo: linhas radiais curtas
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + 0.2f;
            float r0 = (8.f + 10.f * easeOut(v)) * k, r1 = r0 + 10.f * k * (1.f - v);
            cv.line(PointF(B.x + std::cos(ang) * r0, B.y + std::sin(ang) * r0 * 0.8f),
                    PointF(B.x + std::cos(ang) * r1, B.y + std::sin(ang) * r1 * 0.8f), 2.8f * k, rgb(150, 230, 110), 0.9f * (1.f - v));
        }
        cv.ring(B, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v), rgb(210, 255, 190), 0.7f * (1.f - v), 0.55f);
        burst(cv, Mat::Grass, fx.color, B, fx.seed + 9, h, 8, 600.f, 0.12f, 2.2f, 0.45f, B.y + sc.halfB);
        cv.light(B, vineHi, (int)(3 * (1.f - v)));
    }
}

// Seed Bomb: uma semente grande e dura é lançada em arco e explode no alvo, jogando terra e sementes
void fxMv_seed_bomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = 300.f;
    const Color shell = rgb(150, 105, 55), shellDark = rgb(70, 45, 20), shellHi = rgb(220, 180, 110);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * 26.f * k;
        return p;
    };
    if (t < travel) {
        PointF p = at(t);
        float u = t / travel;
        cv.shade(lerp(PointF(A.x, A.y + sc.halfA), feetB, u), 7.f * k, 3.f * k, rgb(0, 0, 0), 0.3f);
        cv.taper(trailPath(at, t, 15.f, 6), 6.f * k, 1.f * k, rgb(200, 230, 150), 0.4f, false);
        float rot = t * 0.02f;
        cv.disc(p, 8.f * k, 6.f * k, rot, shellDark, 1.f);
        cv.disc(p, 6.8f * k, 4.9f * k, rot, shell, 1.f);
        cv.disc(PointF(p.x - 2.f * k, p.y - 2.f * k), 2.6f * k, 1.6f * k, rot, shellHi, 0.9f);
        cv.line(PointF(p.x + std::cos(rot) * 6.f * k, p.y + std::sin(rot) * 6.f * k),
                PointF(p.x - std::cos(rot) * 6.f * k, p.y - std::sin(rot) * 6.f * k), 1.2f * k, shellDark, 0.8f, false);
        return;
    }
    float h = t - travel;
    float v = clamp01(h / 600.f);
    float fadeOut = clamp01((fx.duration - t) / 300.f);
    if (h < 90.f) {
        cv.glow(B, 30.f * k, rgb(255, 230, 150), 0.8f * (1.f - h / 90.f));
        cv.glow(B, 10.f * k, WHITE, 1.f - h / 90.f);
    }
    groundMark(cv, Mat::Ground, feetB, 16.f * k, 0.7f * fadeOut, fx.seed);
    cv.ring(feetB, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v), rgb(200, 170, 110), 0.7f * (1.f - v), 0.45f);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((h - (i % 2) * 40.f) / 650.f);
        float ang = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * 18.f * k * easeOut(u), feetB.y + std::sin(ang) * 8.f * k * easeOut(u) - u * 14.f * k);
        cv.cloud(p, (6.f + 8.f * u) * k, ang + u, i, rgb(150, 125, 90), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Ground, fx.color, B, fx.seed + 2, h, 8, 600.f, 0.13f, 2.2f, 0.6f, feetB.y);
    // sementes espalhadas
    for (int i = 0; i < 7; ++i) {
        float ang = srnd(fx.seed, i, 4) * 1.4f - PI * 0.5f;
        float sp = (0.12f + 0.06f * rnd(fx.seed, i, 5)) * k;
        float ms = std::min(h, 500.f);
        PointF p(B.x + std::cos(ang) * sp * ms, B.y + std::sin(ang) * sp * ms + 0.0008f * k * ms * ms);
        p.y = std::min(p.y, feetB.y + srnd(fx.seed, i, 6) * 6.f * k);
        cv.disc(p, 2.6f * k, 1.8f * k, ang + h * 0.02f, shellDark, fadeOut);
        cv.disc(p, 2.f * k, 1.3f * k, ang + h * 0.02f, shell, fadeOut);
    }
    cv.light(B, rgb(255, 200, 120), (int)(4 * (1.f - v)));
}

// Sleep Powder: nuvem de pó lilás-azulado com brilhinhos flutua até o alvo e desce em espiral sobre ele
void fxMv_sleep_powder(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(450.f, L / k * 3.5f);
    const Color dust = rgb(170, 160, 235), dustDeep = rgb(110, 100, 190), spark = rgb(220, 215, 255);
    const float fadeOut = clamp01((fx.duration - t) / 450.f);
    float u = clamp01(t / travel);
    PointF c = lerp(A, B, easeOut(u));
    c.y -= std::sin(u * PI) * 14.f * k + (1.f - u) * 6.f * k;
    // nuvem viajando e depois envolvendo o alvo
    for (int i = 0; i < 7; ++i) {
        float ang = i / 7.f * 2.f * PI + t * 0.003f;
        float rr = (6.f + 8.f * u) * k;
        PointF p(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * 0.6f);
        cv.cloud(p, (8.f + 6.f * u) * k, ang, i, i % 2 ? dust : dustDeep, 0.4f * fadeOut * clamp01(t / 150.f), false);
    }
    // pó cintilante descendo em espiral sobre o alvo
    for (int i = 0; i < 22; ++i) {
        float cyc = 800.f;
        float w = std::fmod(t + rnd(fx.seed, i, 1) * cyc, cyc) / cyc;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI + w * 3.f;
        float rr = (8.f + 14.f * rnd(fx.seed, i, 3)) * k * (1.f - 0.4f * w);
        PointF p(c.x + std::cos(ang) * rr, c.y - 14.f * k + w * 26.f * k * u + std::sin(ang) * rr * 0.4f);
        float al = bump(w) * fadeOut;
        cv.glow(p, 2.6f * k, dustDeep, al * 0.8f);
        cv.glow(p, 1.3f * k, spark, al);
    }
    float h = t - travel;
    if (h > 0.f) {
        float v = clamp01(h / 600.f);
        cv.shade(feetB, 18.f * k, 7.f * k, dustDeep, 0.35f * v * fadeOut);
        FxCanvas& bc = *sc.body;
        bc.glow(B, 18.f * bc.k(), dust, 0.3f * (0.6f + 0.4f * std::sin(h * 0.008f)) * fadeOut);
        cv.light(B, dust, (int)(2 * fadeOut));
    }
}

// Solar Blade: luz do sol desce em quem usa e forma uma lâmina dourada, que corta o alvo com um clarão
void fxMv_solar_blade(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float charge = 650.f, swing = 180.f;
    const Color sun = rgb(255, 220, 90), sunHot = rgb(255, 250, 200), leafG = rgb(120, 210, 70);
    // carga: raios descendo do céu
    if (t < charge + 100.f) {
        float u = clamp01(t / charge);
        float fade = clamp01((charge + 100.f - t) / 100.f);
        for (int i = 0; i < 6; ++i) {
            float x = A.x + srnd(fx.seed, i, 1) * 22.f * k;
            float phase = std::fmod(t * 0.004f + rnd(fx.seed, i, 2), 1.f);
            PointF top(x - 20.f * k, A.y - 90.f * k), bot(x, feetA.y);
            PointF head = lerp(top, bot, phase);
            cv.taper({ head, lerp(top, head, 0.4f) }, 3.f * k, 0.5f * k, sun, 0.7f * fade * u, true);
        }
        cv.groundLight(feetA, 26.f * k * u, sun, 0.5f * fade);
        // lâmina se formando acima
        PointF bc(A.x, A.y - sc.halfA - 10.f * k);
        float len = 26.f * k * easeOut(u);
        cv.disc(bc, len, 4.f * k, -PI * 0.5f + 0.25f, rgb(190, 140, 20), 0.9f * u * fade);
        cv.disc(bc, len * 0.92f, 2.8f * k, -PI * 0.5f + 0.25f, sunHot, u * fade, true);
        cv.glow(bc, len * 1.1f, sun, 0.45f * u * fade);
        cv.light(A, sun, (int)(5 * u * fade));
    }
    // corte
    float s = t - charge;
    if (s >= 0.f) {
        float base = std::atan2(dir.y, dir.x);
        float R = std::max(sc.halfB * 1.4f, 24.f * k);
        PointF piv(B.x - dir.x * R * 0.5f, B.y - dir.y * R * 0.5f);
        auto at = [&](float ms) {
            float u = clamp01(ms / swing);
            float ang = base - 1.7f + 3.4f * easeOut(u);
            return PointF(piv.x + std::cos(ang) * R, piv.y + std::sin(ang) * R * 0.75f);
        };
        if (s < swing + 260.f) {
            float fade = clamp01((swing + 260.f - s) / 260.f);
            comet(cv, trailPath(at, std::min(s, swing), 12.f, 12), 18.f * k, rgb(230, 160, 30), sun, sunHot, fade);
            if (s < swing) {
                PointF p = at(s);
                cv.line(lerp(piv, p, 0.3f), p, 5.f * k, sunHot, 1.f);
                cv.glow(p, 10.f * k, sun, 0.8f);
            }
        }
        float h = s - swing * 0.5f;
        if (h >= 0.f) {
            float v = clamp01(h / 550.f);
            if (h < 100.f) {
                cv.glow(B, 40.f * k, sun, 0.7f * (1.f - h / 100.f));
                cv.glow(B, 12.f * k, WHITE, 1.f - h / 100.f);
            }
            cv.groundLight(feetB, 30.f * k * (1.f - v * 0.5f), sun, 0.6f * (1.f - v));
            cv.sparks(B, fx.seed + 4, 10, h, 500.f, 0.14f, sun, 0.5f);
            for (int i = 0; i < 6; ++i) {
                float u = clamp01((h - i * 30.f) / 500.f);
                PointF p(B.x + srnd(fx.seed, i, 5) * 20.f * k * u, B.y - u * 20.f * k);
                cv.disc(p, 3.5f * k, 1.6f * k, h * 0.01f + i, leafG, 0.9f * bump(u));
            }
            cv.light(B, sun, (int)(6 * (1.f - v)));
        }
    }
}

// Spore: puffs de esporos cor de cogumelo saem de quem usa, viajam e estouram numa nuvem que paira sobre o alvo
void fxMv_spore(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(380.f, L / k * 2.8f);
    const Color sporeC = rgb(196, 160, 110), sporeDeep = rgb(130, 95, 60), sporeHi = rgb(245, 225, 180);
    const float fadeOut = clamp01((fx.duration - t) / 400.f);
    // puff na saída
    if (t < 250.f) {
        float u = t / 250.f;
        for (int i = 0; i < 4; ++i) {
            PointF p(A.x + srnd(fx.seed, i, 1) * 8.f * k, A.y - 6.f * k - u * 10.f * k);
            cv.cloud(p, (5.f + 7.f * u) * k, i + u, i, sporeC, 0.5f * (1.f - u), false);
        }
    }
    // bolinhas de esporo em fluxo
    for (int i = 0; i < 18; ++i) {
        float st = rnd(fx.seed, i, 2) * 300.f;
        float u = (t - st) / travel;
        if (u < 0.f || u > 1.f) continue;
        PointF p = lerp(A, B, u);
        p.x += srnd(fx.seed, i, 3) * 10.f * k + std::sin(u * 7.f + i) * 3.f * k;
        p.y += srnd(fx.seed, i, 4) * 8.f * k - std::sin(u * PI) * 10.f * k;
        cv.disc(p, 2.6f * k, 2.6f * k, 0.f, sporeDeep, 0.9f);
        cv.disc(p, 1.8f * k, 1.8f * k, 0.f, sporeHi, 0.9f);
    }
    float h = t - travel;
    if (h > 0.f) {
        float v = clamp01(h / 500.f);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + h * 0.001f;
            float rr = (6.f + 14.f * easeOut(v)) * k;
            PointF p(B.x + std::cos(ang) * rr, B.y - 4.f * k + std::sin(ang) * rr * 0.6f - v * 4.f * k);
            cv.cloud(p, (8.f + 6.f * v) * k, ang, i, i % 2 ? sporeC : sporeDeep, 0.45f * fadeOut, false);
        }
        for (int i = 0; i < 12; ++i) {
            float w = std::fmod(h * 0.0012f + rnd(fx.seed, i, 5), 1.f);
            PointF p(B.x + srnd(fx.seed, i, 6) * 22.f * k, B.y + sc.halfB * 0.5f - w * 30.f * k);
            cv.disc(p, 1.8f * k, 1.8f * k, 0.f, sporeDeep, bump(w) * fadeOut);
            cv.glow(p, 1.2f * k, sporeHi, 0.6f * bump(w) * fadeOut);
        }
        groundMark(cv, Mat::Ground, PointF(B.x, B.y + sc.halfB), 14.f * k, 0.35f * v * fadeOut, fx.seed);
    }
}

// Stun Spore: pó amarelo de pólen cai sobre o alvo e dá estalinhos elétricos de paralisia
void fxMv_stun_spore(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(350.f, L / k * 2.6f);
    const Color pollen = rgb(250, 215, 50), pollenDeep = rgb(190, 140, 20), zap = rgb(255, 250, 150);
    const float fadeOut = clamp01((fx.duration - t) / 400.f);
    // pó viajando em fluxo
    for (int i = 0; i < 16; ++i) {
        float st = rnd(fx.seed, i, 1) * 260.f;
        float u = (t - st) / travel;
        if (u < 0.f || u > 1.f) continue;
        PointF p = lerp(A, B, easeOut(u));
        p.x += srnd(fx.seed, i, 2) * 10.f * k;
        p.y += srnd(fx.seed, i, 3) * 8.f * k - std::sin(u * PI) * 16.f * k;
        cv.disc(p, 2.2f * k, 2.2f * k, 0.f, pollenDeep, 0.9f);
        cv.glow(p, 2.f * k, pollen, 0.9f);
    }
    float h = t - travel;
    if (h <= 0.f) return;
    float v = clamp01(h / 400.f);
    // nuvem de pólen
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI;
        PointF p(B.x + std::cos(ang) * 14.f * k * easeOut(v), B.y - 6.f * k + std::sin(ang) * 8.f * k * easeOut(v));
        cv.cloud(p, 10.f * k, ang + h * 0.002f, i, pollen, 0.35f * fadeOut, false);
    }
    // pó caindo
    for (int i = 0; i < 14; ++i) {
        float w = std::fmod(h * 0.0015f + rnd(fx.seed, i, 4), 1.f);
        PointF p(B.x + srnd(fx.seed, i, 5) * 20.f * k, B.y - 22.f * k + w * (sc.halfB + 22.f * k));
        cv.glow(p, 2.2f * k, pollen, bump(w) * fadeOut);
    }
    // estalos elétricos no corpo
    for (int i = 0; i < 3; ++i) {
        float cyc = 220.f;
        float ph = std::fmod(h + i * 73.f, cyc);
        if (ph > 70.f) continue;
        int n = (int)((h + i * 73.f) / cyc);
        uint32_t s = fx.seed + (uint32_t)(n * 7 + i * 131);
        PointF a(B.x + srnd(s, 0, 6) * sc.halfB * 0.8f, B.y + srnd(s, 1, 6) * sc.halfB * 0.8f);
        PointF b(a.x + srnd(s, 2, 6) * 16.f * k, a.y + srnd(s, 3, 6) * 12.f * k);
        drawLightning(cv, jagged(a, b, s, 4.f * k, 5), zap, fadeOut * (1.f - ph / 70.f), k);
    }
    cv.shade(PointF(B.x, B.y + sc.halfB), 16.f * k, 6.f * k, pollenDeep, 0.3f * v * fadeOut);
    cv.light(B, pollen, (int)(2 * fadeOut));
}

// Synthesis: raios de sol descem sobre quem usa, folhinhas douradas brilham em volta e a luz é absorvida no corpo
void fxMv_synthesis(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sf = *sc.self;
    const float k = sf.k() * 1.2f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float fadeIn = clamp01(t / 350.f), fadeOut = clamp01((fx.duration - t) / 450.f);
    const float on = fadeIn * fadeOut;
    const Color sun = rgb(255, 225, 110), sunHot = rgb(255, 248, 210), leafG = rgb(140, 220, 80);
    // feixe largo de luz do alto
    for (int i = 0; i < 5; ++i) {
        float x = A.x + (i - 2) * 7.f * k;
        float flick = 0.7f + 0.3f * std::sin(t * 0.01f + i * 1.7f);
        sf.line(PointF(x - 26.f * k, A.y - 100.f * k), PointF(x, feetA.y), (4.f + 2.f * (i % 2)) * k, sun, 0.3f * on * flick, true);
    }
    sf.groundLight(feetA, 26.f * k, sun, 0.6f * on);
    // partículas de luz descendo e entrando no corpo
    for (int i = 0; i < 14; ++i) {
        float cyc = 650.f;
        float w = std::fmod(t + rnd(fx.seed, i, 1) * cyc, cyc) / cyc;
        PointF top(A.x + srnd(fx.seed, i, 2) * 24.f * k - 20.f * k, A.y - 80.f * k);
        PointF p = lerp(top, PointF(A.x + srnd(fx.seed, i, 3) * 8.f * k, A.y), easeIn(w));
        sf.glow(p, 2.8f * k, sun, bump(w) * on);
        sf.glow(p, 1.2f * k, sunHot, bump(w) * on);
    }
    // folhas douradas girando
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + t * 0.004f;
        PointF p(A.x + std::cos(ang) * 18.f * k, A.y + std::sin(ang) * 7.f * k);
        float rot = ang + PI * 0.5f;
        sf.disc(p, 5.f * k, 2.4f * k, rot, rgb(40, 110, 30), on);
        sf.disc(p, 4.f * k, 1.7f * k, rot, mix(leafG, sun, 0.4f + 0.3f * std::sin(t * 0.01f + i)), on);
    }
    sf.glow(A, 24.f * k, sun, 0.35f * on * (0.8f + 0.2f * std::sin(t * 0.012f)));
    cv.light(A, sun, (int)(5 * on));
}

// Trailblaze: avanço rápido que abre uma trilha de grama brotando no chão e termina com um choque de folhas
void fxMv_trailblaze(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dash = 160.f;
    const float fadeOut = clamp01((fx.duration - t) / 350.f);
    const Color grass = rgb(80, 175, 55), grassDark = rgb(30, 90, 30), grassHi = rgb(170, 235, 110);
    // trilha: tufos de grama brotando atrás do avanço
    for (int i = 0; i < 10; ++i) {
        float s = (i + 0.5f) / 10.f;
        float born = s * dash;
        float u = clamp01((t - born) / 200.f);
        if (u <= 0.f) continue;
        PointF g = lerp(feetA, feetB, s * 0.9f);
        g.x += perp.x * srnd(fx.seed, i, 1) * 5.f * k;
        g.y += perp.y * srnd(fx.seed, i, 1) * 3.f * k;
        cv.shade(g, 6.f * k, 2.5f * k, grassDark, 0.35f * fadeOut);
        for (int b = -1; b <= 1; ++b) {
            float hgt = (7.f + 3.f * rnd(fx.seed, i * 3 + b + 1, 2)) * k * easeOut(u);
            PointF tip(g.x + b * 3.f * k + std::sin(t * 0.01f + i) * 1.f * k, g.y - hgt);
            cv.taper({ tip, PointF(g.x + b * 1.5f * k, g.y) }, 0.8f * k, 2.8f * k, b == 0 ? grassHi : grass, fadeOut, false);
        }
    }
    // vulto do avanço
    if (t < dash + 150.f) {
        float head = clamp01(t / dash);
        float fade = clamp01(1.f - (t - dash) / 150.f);
        PointF front = lerp(A, B, head * 0.9f);
        cv.taper({ front, lerp(A, front, 0.5f), A }, std::max(sc.halfA, 12.f * k), 3.f * k, grassHi, 0.35f * fade, false);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 3) * 12.f * k;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            cv.taper({ a, PointF(a.x - dir.x * 30.f * k, a.y - dir.y * 30.f * k) }, 2.6f * k, 0.3f * k, grass, 0.8f * fade, false);
        }
    }
    float h = t - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        if (h < 60.f) cv.glow(B, 22.f * k, grassHi, 0.6f * (1.f - h / 60.f));
        cv.ring(B, (5.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v), grass, 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Grass, fx.color, B, fx.seed + 5, h, 8, 500.f, 0.11f, 2.f, 0.55f, feetB.y);
    }
}


// Bone Club: um osso é erguido por trás e desce como porrete na cabeça do alvo, com estalo e poeira
void fxMv_bone_club(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float wind = 180.f, swing = 140.f;
    const Color ivory = rgb(240, 232, 205), outline = rgb(110, 95, 70);
    auto bone = [&](const PointF& c, float ang, float al) {
        const float hl = 13.f * k;
        PointF e(std::cos(ang) * hl, std::sin(ang) * hl), n(-std::sin(ang) * 3.f * k, std::cos(ang) * 3.f * k);
        PointF e1(c.x - e.x, c.y - e.y), e2(c.x + e.x, c.y + e.y);
        cv.line(e1, e2, 6.f * k, outline, al, false);
        PointF knobs[4] = { PointF(e1.x + n.x, e1.y + n.y), PointF(e1.x - n.x, e1.y - n.y), PointF(e2.x + n.x, e2.y + n.y), PointF(e2.x - n.x, e2.y - n.y) };
        for (int i = 0; i < 4; ++i) cv.disc(knobs[i], 4.f * k, 4.f * k, 0.f, outline, al);
        cv.line(e1, e2, 4.f * k, ivory, al, false);
        for (int i = 0; i < 4; ++i) cv.disc(knobs[i], 2.9f * k, 2.9f * k, 0.f, ivory, al);
    };
    const PointF hit(B.x - dir.x * sc.halfB * 0.3f, B.y - sc.halfB * 0.5f);
    const PointF piv(hit.x - dir.x * 14.f * k, hit.y + 10.f * k);
    const float baseAng = std::atan2(dir.y, dir.x);
    auto pose = [&](float u) { return baseAng - 2.2f + 2.2f * u; };
    if (t < wind + swing + 160.f) {
        float al = clamp01((wind + swing + 160.f - t) / 120.f);
        float u = t < wind ? 0.f : easeIn(clamp01((t - wind) / swing));
        float ang = pose(u) - (t < wind ? 0.4f * easeOut(t / wind) : 0.f);
        PointF c(piv.x + std::cos(ang) * 16.f * k, piv.y + std::sin(ang) * 16.f * k);
        if (t >= wind && u < 1.f) {
            std::vector<PointF> tr;
            for (int i = 0; i < 6; ++i) {
                float a2 = pose(std::max(0.f, u - i * 0.08f));
                tr.emplace_back(piv.x + std::cos(a2) * 28.f * k, piv.y + std::sin(a2) * 28.f * k);
            }
            cv.taper(tr, 8.f * k, 1.f * k, rgb(230, 220, 190), 0.5f, false);
        }
        bone(c, ang, al);
    }
    float h = t - wind - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) {
            cv.glow(hit, 22.f * k, rgb(255, 230, 180), 0.65f * (1.f - h / 70.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - h / 70.f);
        }
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + 0.5f;
            float r0 = (6.f + 8.f * easeOut(v)) * k, r1 = r0 + 9.f * k * (1.f - v);
            cv.line(PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0), PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1),
                    2.8f * k, rgb(255, 200, 110), 0.9f * (1.f - v));
        }
        for (int i = 0; i < 6; ++i) {
            float u = clamp01(h / 600.f);
            float ang = i / 6.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * 16.f * k * easeOut(u), feetB.y + std::sin(ang) * 7.f * k * easeOut(u) - u * 8.f * k);
            cv.cloud(p, (5.f + 7.f * u) * k, ang, i, rgb(190, 170, 130), 0.45f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, hit, fx.seed + 3, h, 5, 450.f, 0.09f, 1.6f, 0.6f, feetB.y);
    }
}

// Bone Rush: um osso girando como hélice é arremessado e volta várias vezes, acertando o alvo em sequência
void fxMv_bone_rush(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float trip = 160.f;
    const Color ivory = rgb(240, 232, 205), outline = rgb(110, 95, 70);
    auto bone = [&](const PointF& c, float ang, float al) {
        const float hl = 11.f * k;
        PointF e(std::cos(ang) * hl, std::sin(ang) * hl), n(-std::sin(ang) * 2.6f * k, std::cos(ang) * 2.6f * k);
        PointF e1(c.x - e.x, c.y - e.y), e2(c.x + e.x, c.y + e.y);
        cv.line(e1, e2, 5.5f * k, outline, al, false);
        PointF knobs[4] = { PointF(e1.x + n.x, e1.y + n.y), PointF(e1.x - n.x, e1.y - n.y), PointF(e2.x + n.x, e2.y + n.y), PointF(e2.x - n.x, e2.y - n.y) };
        for (int i = 0; i < 4; ++i) cv.disc(knobs[i], 3.6f * k, 3.6f * k, 0.f, outline, al);
        cv.line(e1, e2, 3.6f * k, ivory, al, false);
        for (int i = 0; i < 4; ++i) cv.disc(knobs[i], 2.6f * k, 2.6f * k, 0.f, ivory, al);
    };
    const int hits = 3;
    const float total = hits * trip * 2.f;
    if (t < total) {
        int leg = (int)(t / trip);
        float u = std::fmod(t, trip) / trip;
        bool out = leg % 2 == 0;
        float s = out ? easeIn(u) : 1.f - easeOut(u);
        float side = (leg / 2 % 2 ? 1.f : -1.f) * 10.f * k;
        PointF p = lerp(A, B, 0.1f + 0.85f * s);
        p.y -= std::sin(s * PI) * 10.f * k;
        p.x += std::sin(s * PI) * side * 0.5f;
        float ang = t * 0.045f;
        // borrão de giro
        cv.ring(p, 13.f * k, 2.6f * k, rgb(220, 205, 170), 0.35f, 0.85f);
        bone(p, ang, 1.f);
        cv.shade(lerp(PointF(A.x, A.y + sc.halfA), feetB, s), 8.f * k, 3.f * k, rgb(0, 0, 0), 0.25f);
    }
    for (int i = 0; i < hits; ++i) {
        float h = t - (i * 2 + 1) * trip;
        if (h < 0.f || h > 420.f) continue;
        float v = clamp01(h / 380.f);
        PointF hp(B.x + srnd(fx.seed, i, 1) * sc.halfB * 0.3f, B.y + srnd(fx.seed, i, 2) * sc.halfB * 0.3f);
        if (h < 60.f) {
            cv.glow(hp, 18.f * k, rgb(255, 225, 170), 0.6f * (1.f - h / 60.f));
            cv.glow(hp, 6.f * k, WHITE, 1.f - h / 60.f);
        }
        cv.ring(hp, (4.f + 16.f * easeOut(v)) * k, 2.6f * k * (1.f - v), rgb(230, 190, 120), 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Ground, fx.color, hp, fx.seed + i * 17u, h, 4, 400.f, 0.08f, 1.5f, 0.6f, feetB.y);
    }
    float end = t - total;
    if (end > 0.f) groundMark(cv, Mat::Ground, feetB, 12.f * k, 0.5f * clamp01((fx.duration - t) / 300.f), fx.seed);
}
