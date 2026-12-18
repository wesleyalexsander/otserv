// Armor Cannon: placas de metal se juntam na boca, o calor carrega e sai um canhão de fogo grosso e reto com estilhaços de
// armadura voando dentro; o fim da linha explode e a boca solta fumaça
void fxMv_armor_cannon(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF o = sc.from, e = sc.end;
    const PointF d(e.x - o.x, e.y - o.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const float charge = 380.f, fire = 560.f;

    // carga: placas girando e fechando na boca
    if (t < charge + 80.f) {
        float u = clamp01(t / charge);
        float vis = clamp01(1.f - (t - charge) / 80.f);
        for (int i = 0; i < 6; ++i) {
            float a0 = i / 6.f * 2.f * PI + u * 2.5f;
            float r = (28.f - 22.f * easeIn(u)) * k;
            PointF p(o.x + std::cos(a0) * r, o.y + std::sin(a0) * r * 0.8f);
            cv.disc(p, 5.5f * k, 3.2f * k, a0 + PI * 0.5f, rgb(70, 68, 78), 0.95f * vis);
            cv.disc(p, 4.f * k, 1.8f * k, a0 + PI * 0.5f, rgb(190, 188, 200), 0.8f * vis);
            cv.glow(p, 3.f * k, rgb(255, 150, 60), 0.6f * u * vis);
        }
        cv.glow(o, (6.f + 16.f * u) * k, rgb(255, 130, 40), (0.35f + 0.5f * u) * vis);
        cv.glow(o, (3.f + 5.f * u) * k, rgb(255, 240, 200), u * vis);
        cv.light(o, rgb(255, 140, 50), (int)(2 + 3 * u));
    }

    // disparo
    float a = t - charge;
    if (a >= 0.f && a < fire + 300.f) {
        float grow = easeOut(clamp01(a / 120.f));
        float fade = clamp01(1.f - (a - fire) / 300.f);
        PointF tip(o.x + d.x * grow, o.y + d.y * grow);
        float w = 20.f * k * (0.92f + 0.08f * std::sin(a * 0.06f)) * (0.6f + 0.4f * fade);
        cv.line(o, tip, w * 1.9f, rgb(190, 45, 10), 0.45f * fade);
        cv.line(o, tip, w, rgb(255, 115, 25), 0.9f * fade);
        cv.line(o, tip, w * 0.5f, rgb(255, 205, 110), 0.95f * fade);
        cv.line(o, tip, w * 0.2f, rgb(255, 250, 230), fade);
        // anéis de pressão correndo pelo cano
        for (int i = 0; i < 7; ++i) {
            float u = std::fmod(a * 0.0025f + i / 7.f, 1.f) * grow;
            PointF p(o.x + d.x * u, o.y + d.y * u);
            cv.disc(p, 2.5f * k, w * 0.62f, ang, rgb(255, 190, 90), 0.45f * fade * (1.f - u), true);
        }
        // estilhaços da armadura dentro do jato
        for (int i = 0; i < 7; ++i) {
            float u = std::fmod(a * 0.0019f + rnd(fx.seed, i, 1), 1.f) * grow;
            float side = srnd(fx.seed, i, 2) * w * 0.8f;
            PointF p(o.x + d.x * u + perp.x * side, o.y + d.y * u + perp.y * side);
            piece(cv, Mat::Steel, p, 2.4f * k, ang, fade, 1.f - u, fx.color, fx.seed, i, 2.5f);
        }
        cv.glow(o, 20.f * k, rgb(255, 160, 60), 0.75f * fade);
        cv.light(lerp(o, tip, 0.5f), rgb(255, 130, 40), (int)(6 * fade));
        cv.light(tip, rgb(255, 130, 40), (int)(5 * fade));
        // explosão contínua no fim da linha
        if (a > 110.f) {
            float h = a - 110.f;
            cv.glow(e, 28.f * k, rgb(255, 140, 50), 0.6f * fade);
            for (int j = 0; j < 5; ++j) {
                float u = std::fmod(h * 0.004f + j / 5.f, 1.f);
                PointF fp(e.x + srnd(fx.seed, j, 3) * 10.f * k, e.y + 4.f * k - u * 20.f * k);
                cv.flame(fp, (9.f - 4.f * u) * k, (14.f - 4.f * u) * k, srnd(fx.seed, j, 4) * 0.3f, flameColor(0.95f - u * 0.6f), fade * (1.f - u));
            }
            cv.sparks(e, fx.seed + 7u, 9, std::fmod(h, 320.f), 320.f, 0.15f, rgb(255, 170, 70), 0.5f);
        }
    }

    // marca e fumaça depois do tiro
    float after = clamp01((t - charge - 150.f) / 200.f) * clamp01((dur - t) / 350.f);
    scorch(cv, PointF(e.x, e.y + 6.f * k), 14.f * k, after, fx.seed);
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((t - charge - fire + i * 40.f) / 600.f);
        if (u <= 0.f) continue;
        PointF p(o.x + dir.x * (4.f + 10.f * u) * k + srnd(fx.seed, i, 5) * 4.f * k, o.y - u * 16.f * k);
        cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(70, 66, 64), 0.45f * bump(u), false);
    }
}

// Bitter Blade: uma lâmina de fogo verde-amarelada corta o alvo em arco duplo; brasas espirram e um fio de vida volta para quem cortou
void fxMv_bitter_blade(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF d(B.x - sc.A.x, B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float base = std::atan2(dir.y, dir.x);
    const Color edge = rgb(255, 120, 30), bitter = rgb(170, 220, 60);

    for (int s = 0; s < 2; ++s) {
        float st = 80.f + s * 200.f;
        float a = t - st;
        if (a < 0.f) continue;
        float sweep = easeOut(clamp01(a / 140.f));
        float fade = clamp01(1.f - (a - 140.f) / 260.f);
        if (fade <= 0.f) continue;
        float tilt = s == 0 ? 0.6f : -0.6f;
        float r = 22.f * k;
        std::vector<PointF> arc;
        for (int i = 0; i <= 10; ++i) {
            float u = 1.f - (float)i / 10.f;
            float ab = base - PI * 0.5f - 1.2f + 2.4f * sweep * u;
            arc.emplace_back(B.x + std::cos(ab) * r, B.y + std::sin(ab) * r * 0.55f + std::cos(ab) * tilt * 8.f * k);
        }
        cv.taper(arc, 7.f * k, 1.f * k, darker(edge, 0.4f), 0.55f * fade, false);
        cv.taper(arc, 5.f * k, 0.8f * k, edge, 0.95f * fade);
        cv.taper(arc, 2.2f * k, 0.4f * k, bitter, fade);
        cv.glow(arc[0], 6.f * k, rgb(255, 230, 150), 0.8f * fade);
        if (a > 120.f && a < 200.f) cv.glow(B, 18.f * k, rgb(255, 170, 70), 0.6f * (1.f - (a - 120.f) / 80.f));
        cv.sparks(B, fx.seed + s * 17u, 7, a - 120.f, 380.f, 0.12f, rgb(255, 160, 60), 0.45f);
        cv.light(B, rgb(255, 140, 40), (int)(4 * fade));
    }
    // chamas residuais no corte
    for (int j = 0; j < 4; ++j) {
        float u = clamp01((t - 300.f - j * 50.f) / 420.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF fp(B.x + srnd(fx.seed, j, 2) * 9.f * k, B.y + 3.f * k - u * 12.f * k);
        cv.flame(fp, 4.f * k, 7.f * k, srnd(fx.seed, j, 3) * 0.3f, mix(flameColor(0.8f - u * 0.5f), bitter, 0.25f), 1.f - u);
    }
    // vida drenada de volta
    if (sc.hasTarget) drainFlow(cv, fx, t, sc.A, B, rgb(150, 230, 90), 380.f, std::max(200.f, dur - 480.f));
}

// Blast Burn: o chão racha de quem usa até o alvo com a fenda em brasa, e o alvo explode numa bola de fogo enorme
// com anel de choque, colunas de chama, fumaça subindo e chão queimado na área
void fxMv_blast_burn(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.85f;
    const float crackT = 420.f;

    // fenda em brasa
    float cu = easeIn(clamp01(t / crackT));
    float cfade = clamp01((dur - t) / 500.f);
    if (cu > 0.f) {
        PointF tip = lerp(feetA, feetB, cu);
        std::vector<PointF> path = jagged(feetA, tip, fx.seed, 5.f * k, 10);
        cv.polyline(path, 6.f * k, rgb(40, 22, 16), 0.8f * cfade, false);
        cv.polyline(path, 3.5f * k, rgb(255, 110, 20), 0.95f * cfade);
        cv.polyline(path, 1.4f * k, rgb(255, 230, 150), cfade);
        cv.glow(tip, 10.f * k, rgb(255, 150, 50), 0.7f * (t < crackT ? 1.f : 0.f));
        for (int i = 0; i < 5; ++i) {
            PointF p = path[std::min(path.size() - 1, (size_t)(i * 2))];
            float fl = 0.6f + 0.4f * std::sin(t * 0.02f + i);
            cv.flame(PointF(p.x, p.y - 4.f * k), 3.f * k, 6.f * k * fl, 0.f, flameColor(0.8f), 0.7f * cfade);
        }
        cv.light(tip, rgb(255, 120, 30), 3);
    }

    // explosão
    float a = t - crackT;
    if (a < 0.f) return;
    float v = clamp01(a / 700.f);
    float vis = clamp01((dur - t) / 450.f);
    groundMark(cv, Mat::Fire, feetB, R * 0.75f, clamp01(a / 150.f) * vis, fx.seed);
    if (a < 90.f) {
        cv.glow(sc.B, R * 0.9f, rgb(255, 200, 120), 0.8f * (1.f - a / 90.f));
        cv.glow(sc.B, R * 0.35f, WHITE, 1.f - a / 90.f);
    }
    // bola de fogo que cresce e esfria
    float ball = R * (0.25f + 0.45f * easeOut(v));
    cv.glow(sc.B, ball * 1.4f, flameColor(0.6f - 0.4f * v), 0.7f * (1.f - v));
    for (int i = 0; i < 9; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float rr = ball * (0.3f + 0.5f * rnd(fx.seed, i, 2)) * easeOut(v);
        PointF p(sc.B.x + std::cos(ang) * rr, sc.B.y + std::sin(ang) * rr * 0.7f - v * 14.f * k);
        cv.cloud(p, ball * (0.45f + 0.2f * rnd(fx.seed, i, 3)), ang + v, i, flameColor(0.95f - 0.8f * v), 0.85f * (1.f - v), true);
    }
    // anel de choque no chão
    float rr = R * easeOut(clamp01(a / 450.f));
    cv.ring(feetB, rr, 4.f * k * (1.f - v) + 1.f * k, rgb(255, 150, 60), 0.85f * (1.f - clamp01(a / 450.f)), 0.5f);
    // colunas de chama em volta
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 4) * 0.3f;
        float u = clamp01((a - 60.f - i * 25.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF fp(feetB.x + std::cos(ang) * R * 0.6f, feetB.y + std::sin(ang) * R * 0.3f - 10.f * k);
        cv.flame(fp, 7.f * k, 18.f * k * bump(u), srnd(fx.seed, i, 5) * 0.2f, flameColor(0.9f - 0.5f * u), bump(u));
    }
    // fumaça
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((a - 250.f - i * 40.f) / 800.f);
        if (u <= 0.f) continue;
        PointF p(sc.B.x + srnd(fx.seed, i, 6) * R * 0.4f, sc.B.y - u * 36.f * k);
        cv.cloud(p, (8.f + 14.f * u) * k, i + u, i, rgb(52, 46, 44), 0.5f * bump(u) * vis, false);
    }
    burst(cv, Mat::Fire, fx.color, sc.B, fx.seed + 3u, a, 10, 700.f, 0.16f, 2.f, 0.5f, feetB.y);
    cv.light(sc.B, rgb(255, 120, 30), (int)(8 * (1.f - v)));
}

// Blaze Kick: o pé em chamas sobe num arco de baixo para cima, acerta com estalo de fogo e deixa chamas queimando no alvo
void fxMv_blaze_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - sc.A.x, B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float swing = 260.f;
    // arco do chute: começa embaixo de quem chuta e sobe no alvo
    auto at = [&](float ms) {
        float u = easeIn(clamp01(ms / swing));
        PointF p = lerp(PointF(sc.A.x + dir.x * 6.f * k, sc.A.y + sc.halfA * 0.8f), PointF(B.x - dir.x * 6.f * k, B.y - 4.f * k), u);
        p.y += std::sin(u * PI) * 10.f * k;
        return p;
    };
    if (t < swing + 120.f) {
        float fade = clamp01(1.f - (t - swing) / 120.f);
        float tt = std::min(t, swing);
        std::vector<PointF> trail = trailPath(at, tt, 18.f, 9);
        comet(cv, trail, 16.f * k, flameColor(0.45f), flameColor(0.75f), flameColor(0.98f), fade);
        PointF p = at(tt);
        float ang = std::atan2(dir.y, dir.x);
        // pé (bota escura com brilho de calor)
        cv.disc(p, 7.f * k, 4.f * k, ang - 0.4f, rgb(90, 40, 20), fade);
        cv.disc(p, 5.f * k, 2.6f * k, ang - 0.4f, rgb(255, 150, 50), 0.8f * fade, true);
        cv.flame(PointF(p.x, p.y - 3.f * k), 6.f * k, 11.f * k, -ang * 0.2f, flameColor(0.85f), 0.9f * fade);
        cv.light(p, rgb(255, 140, 40), 3);
    }
    float a = t - swing;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    float vis = clamp01((dur - t) / 300.f);
    PointF hit(B.x - dir.x * 5.f * k, B.y - 4.f * k);
    if (a < 70.f) {
        cv.glow(hit, 22.f * k, rgb(255, 190, 100), 0.8f * (1.f - a / 70.f));
        cv.glow(hit, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    // estrela de chama do impacto
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + rnd(fx.seed, i, 1);
        float len = (10.f + 12.f * easeOut(v)) * k;
        PointF tp(hit.x + std::cos(ang) * len, hit.y + std::sin(ang) * len * 0.8f);
        cv.taper({ tp, hit }, 5.f * k * (1.f - v), 1.5f * k, flameColor(0.8f), 0.9f * (1.f - v));
    }
    cv.ring(hit, (6.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(255, 160, 60), 0.8f * (1.f - v), 0.6f);
    // queimadura: chamas lambendo o alvo
    for (int j = 0; j < 4; ++j) {
        float u = std::fmod(a * 0.003f + j / 4.f, 1.f);
        PointF fp(B.x + srnd(fx.seed, j, 2) * 8.f * k, B.y + 6.f * k - u * 14.f * k);
        cv.flame(fp, 4.f * k, 7.f * k, srnd(fx.seed, j, 3) * 0.3f, flameColor(0.85f - u * 0.5f), (1.f - u) * vis * clamp01(a / 60.f));
    }
    cv.sparks(hit, fx.seed + 9u, 8, a, 400.f, 0.13f, rgb(255, 170, 70), 0.55f);
    scorch(cv, feetB, 8.f * k, clamp01(a / 100.f) * vis, fx.seed);
    cv.light(hit, rgb(255, 130, 40), (int)(5 * (1.f - v)));
}

// Blue Flare: uma chama azul-clara se acende sobre o alvo e desce como uma coluna de fogo azul com miolo branco,
// com anéis azuis subindo e brasas azuis; fica marca queimada
void fxMv_blue_flare(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color deep = rgb(40, 90, 230), blue = rgb(80, 160, 255), pale = rgb(190, 230, 255);
    auto blueFlame = [&](float heat) { return heat > 0.75f ? mix(blue, pale, (heat - 0.75f) * 4.f) : mix(deep, blue, heat / 0.75f); };

    // carga em quem usa
    if (t < 400.f) {
        float u = t / 400.f;
        cv.glow(sc.A, (6.f + 10.f * u) * k, blue, 0.6f * u);
        for (int i = 0; i < 4; ++i) {
            float ang = i / 4.f * 2.f * PI + t * 0.01f;
            PointF p(sc.A.x + std::cos(ang) * 14.f * k * (1.f - u), sc.A.y + std::sin(ang) * 8.f * k * (1.f - u));
            cv.flame(p, 3.f * k, 6.f * k, 0.f, blueFlame(0.8f), u);
        }
        cv.light(sc.A, blue, (int)(3 * u));
        // semente de chama sobre o alvo
        cv.glow(PointF(B.x, B.y - 30.f * k), 6.f * k * u, pale, u);
    }
    float a = t - 400.f;
    if (a < 0.f) return;
    float v = clamp01(a / 900.f);
    float vis = clamp01((dur - t) / 400.f);
    float drop = easeIn(clamp01(a / 120.f));
    groundMark(cv, Mat::Fire, feetB, 16.f * k, clamp01(a / 150.f) * vis, fx.seed);
    cv.groundLight(feetB, 30.f * k, blue, 0.6f * vis);
    // coluna
    float colH = (30.f + 20.f * drop) * k;
    PointF top(B.x, feetB.y - colH * 1.9f);
    cv.line(top, feetB, 30.f * k * vis, deep, 0.5f * vis);
    cv.line(top, feetB, 18.f * k * vis, blue, 0.8f * vis);
    cv.line(PointF(top.x, top.y + 10.f * k), feetB, 7.f * k * vis, pale, 0.9f * vis);
    for (int i = 0; i < 9; ++i) {
        float u = std::fmod(a * 0.0028f + rnd(fx.seed, i, 1), 1.f);
        PointF fp(B.x + srnd(fx.seed, i, 2) * 12.f * k, feetB.y - 4.f * k - u * colH * 1.6f);
        cv.flame(fp, (9.f - 5.f * u) * k, (15.f - 5.f * u) * k, srnd(fx.seed, i, 3) * 0.25f, blueFlame(1.f - u * 0.8f), (1.f - u) * vis);
    }
    // anéis subindo
    for (int i = 0; i < 3; ++i) {
        float u = std::fmod(a * 0.0016f + i / 3.f, 1.f);
        cv.ring(PointF(B.x, feetB.y - u * colH * 1.6f), (16.f + 8.f * u) * k, 2.6f * k, blue, 0.7f * (1.f - u) * vis, 0.4f);
    }
    if (a < 90.f) cv.glow(B, 34.f * k, pale, 0.8f * (1.f - a / 90.f));
    // brasas azuis
    cv.sparks(PointF(B.x, feetB.y - 6.f * k), fx.seed + 5u, 8, std::fmod(a, 420.f), 420.f, 0.11f, blue, 0.8f, 0.0002f);
    cv.light(B, blue, (int)(7 * vis));
}

// Burn Up: quem usa pega fogo inteiro, solta tudo num jorro de chamas até o alvo e depois fica apagado, soltando fumaça cinza
void fxMv_burn_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float ang = std::atan2(d.y, d.x);
    const float ignite = 380.f, stream = 450.f;

    // quem usa em chamas (cresce e depois se apaga)
    float aflame = clamp01(t / ignite) * clamp01(1.f - (t - ignite - stream) / 200.f);
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t * 0.003f + i / 8.f, 1.f);
        PointF fp(A.x + srnd(fx.seed, i, 1) * sc.halfA * 0.7f, feetA.y - u * sc.halfA * 2.2f);
        cv.flame(fp, (9.f - 4.f * u) * k, (16.f - 5.f * u) * k, srnd(fx.seed, i, 2) * 0.3f, flameColor(0.95f - 0.6f * u), (1.f - u) * aflame);
    }
    cv.glow(A, sc.halfA * 1.6f, rgb(255, 130, 40), 0.5f * aflame);
    cv.groundLight(feetA, 26.f * k, rgb(255, 120, 30), 0.6f * aflame);
    cv.light(A, rgb(255, 130, 40), (int)(6 * aflame));

    // jorro até o alvo
    float a = t - ignite;
    if (a >= 0.f && a < stream + 200.f) {
        float fade = clamp01(1.f - (a - stream) / 200.f);
        float reach = easeOut(clamp01(a / 160.f));
        for (int i = 0; i < 12; ++i) {
            float u = std::fmod(a * 0.004f + i / 12.f, 1.f) * reach;
            PointF p = lerp(A, B, u);
            p.y -= std::sin(u * PI) * L * 0.08f;
            float wob = std::sin(a * 0.03f + i) * 4.f * k;
            p.x += -std::sin(ang) * wob;
            p.y += std::cos(ang) * wob;
            cv.flame(p, (7.f + 5.f * u) * k, (12.f + 4.f * u) * k, ang + PI * 0.5f, flameColor(0.95f - 0.4f * u), 0.9f * fade);
        }
        if (reach >= 1.f) {
            cv.glow(B, 22.f * k, rgb(255, 160, 60), 0.7f * fade);
            cv.sparks(B, fx.seed + 3u, 7, std::fmod(a, 300.f), 300.f, 0.14f, rgb(255, 170, 70), 0.5f);
            cv.light(B, rgb(255, 130, 40), (int)(5 * fade));
        }
    }
    float after = clamp01((t - ignite - 120.f) / 200.f) * clamp01((dur - t) / 350.f);
    scorch(cv, feetB, 12.f * k, after, fx.seed);
    // apagado: fumaça saindo de quem usa
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((t - ignite - stream + 80.f - i * 70.f) / 600.f);
        if (u <= 0.f) continue;
        PointF p(A.x + srnd(fx.seed, i, 3) * 6.f * k, sc.Atop.y - u * 18.f * k);
        cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(85, 82, 80), 0.55f * bump(u), false);
    }
}

// Burning Jealousy: um leque de chamas roxas e alaranjadas se espalha em cone, as línguas de fogo se torcem como ciúme
// e deixam brasas violetas no chão
void fxMv_burning_jealousy(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF o = sc.from, e = sc.end;
    const PointF d(e.x - o.x, e.y - o.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float halfW = std::max(1.f, (float)fx.size) * sc.S * 0.5f;
    const Color violet = rgb(170, 60, 220), hot = rgb(255, 120, 60);
    float vis = clamp01((dur - t) / 350.f);
    float spread = easeOut(clamp01(t / 500.f));

    cv.glow(o, 14.f * k, violet, 0.6f * vis);
    // raios do leque
    for (int r = 0; r < 7; ++r) {
        float side = (r - 3) / 3.f;
        for (int i = 0; i < 6; ++i) {
            float u = std::fmod(t * 0.0022f + i / 6.f + rnd(fx.seed, r, 1) * 0.3f, 1.f) * spread;
            float lat = side * halfW * u + std::sin(t * 0.012f + i + r) * 4.f * k;
            PointF p(o.x + d.x * u + perp.x * lat, o.y + d.y * u + perp.y * lat);
            float heat = 0.95f - 0.7f * u;
            Color c = mix(hot, violet, 0.35f + 0.5f * u);
            float sway = srnd(fx.seed, r * 7 + i, 2) * 0.4f + std::sin(t * 0.01f + i) * 0.25f;
            cv.flame(p, (5.f + 5.f * u) * k, (9.f + 7.f * u) * k, sway, mix(flameColor(heat), c, 0.6f), (1.f - u * 0.7f) * vis);
            cv.glow(p, (6.f + 6.f * u) * k, violet, 0.25f * vis);
        }
    }
    // marcas no chão
    for (int i = 0; i < 4; ++i) {
        float u = 0.3f + 0.6f * rnd(fx.seed, i, 3);
        float lat = srnd(fx.seed, i, 4) * halfW * u;
        PointF g(o.x + d.x * u + perp.x * lat, o.y + d.y * u + perp.y * lat + 8.f * k);
        scorch(cv, g, 8.f * k, clamp01((t - 300.f) / 200.f) * vis, fx.seed + i);
        cv.glow(g, 5.f * k, violet, 0.4f * clamp01((t - 300.f) / 200.f) * vis * (0.6f + 0.4f * std::sin(t * 0.02f + i)));
    }
    cv.light(lerp(o, e, 0.5f), violet, (int)(5 * vis));
}

// Eruption: o chão em volta de quem usa incandesce, sobe uma coluna de lava e bombas de lava caem pela área, espirrando e
// deixando poças queimadas
void fxMv_eruption(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    float vis = clamp01((dur - t) / 450.f);
    float rumble = clamp01(t / 300.f);

    // chão incandescente e rachado
    cv.groundLight(feetA, R * 0.7f * rumble, rgb(255, 90, 20), 0.45f * vis);
    for (int c = 0; c < 6; ++c) {
        float ang = c / 6.f * 2.f * PI + srnd(fx.seed, c, 1) * 0.4f;
        PointF tip(feetA.x + std::cos(ang) * R * 0.55f * rumble, feetA.y + std::sin(ang) * R * 0.28f * rumble);
        std::vector<PointF> crack = jagged(feetA, tip, fx.seed + c, 3.f * k, 6);
        cv.polyline(crack, 4.f * k, rgb(50, 25, 15), 0.7f * vis, false);
        cv.polyline(crack, 2.2f * k, rgb(255, 120, 30), 0.9f * vis);
    }
    // coluna de lava saindo de quem usa
    float col = clamp01((t - 200.f) / 200.f) * clamp01(1.f - (t - 900.f) / 300.f);
    if (col > 0.f) {
        PointF top(A.x, sc.Atop.y - 40.f * k * col);
        cv.line(feetA, top, 16.f * k, rgb(200, 50, 10), 0.8f * col);
        cv.line(feetA, top, 8.f * k, rgb(255, 170, 50), 0.9f * col);
        for (int i = 0; i < 4; ++i) {
            float u = std::fmod(t * 0.004f + i / 4.f, 1.f);
            cv.flame(lerp(feetA, top, u), 8.f * k, 12.f * k, 0.f, flameColor(1.f - 0.5f * u), col * (1.f - u * 0.5f));
        }
        cv.glow(top, 14.f * k, rgb(255, 150, 50), 0.7f * col);
    }
    // bombas de lava
    const int N = 12;
    for (int i = 0; i < N; ++i) {
        float st = 250.f + i * 55.f;
        float flight = 520.f + 120.f * rnd(fx.seed, i, 2);
        float a = t - st;
        if (a < 0.f) continue;
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float dist = R * (0.35f + 0.6f * rnd(fx.seed, i, 4));
        PointF land(feetA.x + std::cos(ang) * dist, feetA.y + std::sin(ang) * dist * 0.5f);
        PointF start(A.x, sc.Atop.y - 20.f * k);
        float peak = (50.f + 30.f * rnd(fx.seed, i, 5)) * k;
        auto at = [&](float ms) {
            float u = clamp01(ms / flight);
            PointF p = lerp(start, land, u);
            p.y -= std::sin(u * PI) * peak;
            return p;
        };
        if (a < flight) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 14.f, 7), 10.f * k, rgb(120, 30, 10), rgb(255, 90, 20), rgb(255, 200, 90), 0.9f);
            cv.disc(p, 5.f * k, 5.f * k, 0.f, rgb(70, 25, 15), 1.f);
            cv.disc(p, 3.5f * k, 3.5f * k, 0.f, rgb(255, 120, 30), 0.9f, true);
            cv.shade(PointF(land.x, land.y), 5.f * k * (a / flight), 2.5f * k * (a / flight), rgb(0, 0, 0), 0.3f);
            continue;
        }
        float h = a - flight;
        float v = clamp01(h / 500.f);
        groundMark(cv, Mat::Fire, land, 9.f * k, vis, fx.seed + i);
        cv.disc(land, 7.f * k * (1.f - 0.3f * v), 3.f * k, 0.f, mix(rgb(255, 140, 40), rgb(90, 30, 15), v), 0.9f * vis);
        if (h < 60.f) cv.glow(land, 16.f * k, rgb(255, 170, 80), 0.7f * (1.f - h / 60.f));
        if (v < 1.f) cv.flame(PointF(land.x, land.y - 6.f * k), 5.f * k, 10.f * k * (1.f - v), 0.f, flameColor(0.9f - v * 0.6f), 1.f - v);
        burst(cv, Mat::Fire, fx.color, land, fx.seed + i * 13u, h, 4, 380.f, 0.09f, 1.2f, 0.7f, land.y);
    }
    // fumaça alta
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((t - 500.f - i * 120.f) / 900.f);
        if (u <= 0.f) continue;
        PointF p(A.x + srnd(fx.seed, i, 6) * 14.f * k, sc.Atop.y - 20.f * k - u * 40.f * k);
        cv.cloud(p, (10.f + 14.f * u) * k, i + u, i, rgb(55, 48, 46), 0.5f * bump(u) * vis, false);
    }
    cv.light(A, rgb(255, 110, 30), (int)(8 * vis * rumble));
}

// Fiery Dance: fitas de fogo giram em espiral em volta de quem dança, se soltam e voam serpenteando até o alvo, que pega fogo;
// quem usa fica com brilho quente (bônus)
void fxMv_fiery_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dance = 520.f, travel = 380.f;

    // fitas girando em volta de quem usa
    for (int f = 0; f < 3; ++f) {
        float release = dance + f * 60.f;
        float a = t - release;
        float ph = f / 3.f * 2.f * PI;
        if (a < 0.f) {
            std::vector<PointF> rib;
            for (int i = 0; i < 9; ++i) {
                float tt = t - i * 22.f;
                float ang = ph + tt * 0.012f;
                float hgt = std::sin(tt * 0.006f + ph) * sc.halfA * 0.7f;
                rib.emplace_back(A.x + std::cos(ang) * 22.f * k, A.y + std::sin(ang) * 8.f * k + hgt);
            }
            float in = clamp01(t / 150.f);
            comet(cv, rib, 9.f * k, flameColor(0.45f), flameColor(0.75f), flameColor(1.f), in);
            continue;
        }
        if (a > travel + 600.f) continue;
        // voo serpenteando
        PointF start(A.x + std::cos(ph + release * 0.012f) * 22.f * k, A.y);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(start, B, easeIn(u));
            float w = std::sin(u * PI * 3.f + ph) * 10.f * k * (1.f - u);
            p.y += w - std::sin(u * PI) * 14.f * k;
            return p;
        };
        if (a < travel) {
            comet(cv, trailPath(at, a, 16.f, 10), 11.f * k, flameColor(0.45f), flameColor(0.75f), flameColor(1.f), 1.f);
            cv.light(at(a), rgb(255, 140, 40), 2);
        } else {
            float h = a - travel;
            float v = clamp01(h / 600.f);
            if (h < 60.f) cv.glow(B, 20.f * k, rgb(255, 180, 90), 0.7f * (1.f - h / 60.f));
            for (int j = 0; j < 3; ++j) {
                float u = clamp01((h - j * 40.f) / 500.f);
                PointF fp(B.x + srnd(fx.seed, f * 5 + j, 1) * 10.f * k, B.y + 5.f * k - u * 16.f * k);
                cv.flame(fp, 6.f * k, 11.f * k, srnd(fx.seed, f * 5 + j, 2) * 0.3f, flameColor(0.9f - 0.6f * u), bump(u));
            }
            cv.sparks(B, fx.seed + f * 11u, 5, h, 360.f, 0.12f, rgb(255, 170, 70), 0.5f);
            cv.light(B, rgb(255, 130, 40), (int)(4 * (1.f - v)));
        }
    }
    // bônus: calor dourado em quem usa
    FxCanvas& me = *sc.self;
    float km = me.k();
    float buff = clamp01((t - dance) / 200.f) * clamp01((dur - t) / 400.f);
    me.glow(A, sc.halfA * 1.2f, rgb(255, 150, 60), 0.35f * buff);
    for (int i = 0; i < 4; ++i) {
        float u = std::fmod(t * 0.0018f + i / 4.f, 1.f);
        PointF p(A.x + srnd(fx.seed, i, 4) * 10.f * km, A.y + sc.halfA * 0.7f - u * sc.halfA * 1.8f);
        me.glow(p, 3.f * km, rgb(255, 200, 100), buff * bump(u));
    }
    scorch(cv, feetB, 10.f * k, clamp01((t - dance - travel) / 200.f) * clamp01((dur - t) / 300.f), fx.seed);
}

// Fire Fang: duas fileiras de presas de fogo aparecem sobre o alvo e se fecham numa mordida, com clarão e brasas
void fxMv_fire_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float closeT = 240.f;
    float open = 1.f - easeIn(clamp01((t - 60.f) / (closeT - 60.f)));
    float appear = clamp01(t / 80.f);
    float fade = clamp01(1.f - (t - closeT - 120.f) / 200.f);
    float gap = (4.f + 16.f * open) * k;
    // presas: de cima apontam para baixo, de baixo apontam para cima
    for (int row = 0; row < 2; ++row) {
        float sgn = row == 0 ? -1.f : 1.f;
        float baseY = B.y + sgn * gap;
        std::vector<PointF> gum;
        for (int i = 0; i < 5; ++i) {
            float x = (i - 2) * 6.f * k;
            float curve = (i - 2) * (i - 2) * 1.2f * k * sgn;
            gum.emplace_back(B.x + x, baseY + curve + sgn * 3.f * k);
        }
        cv.polyline(gum, 4.f * k, rgb(200, 60, 15), 0.8f * appear * fade);
        for (int i = 0; i < 5; ++i) {
            float len = (i == 0 || i == 4) ? 7.f * k : 5.f * k;
            PointF root = gum[(size_t)i];
            PointF c(root.x, root.y - sgn * len * 0.6f);
            float ang = PI * 0.5f;
            cv.disc(c, len * 0.75f, 2.2f * k, ang, rgb(150, 40, 10), 0.9f * appear * fade);
            cv.disc(c, len * 0.6f, 1.4f * k, ang, rgb(255, 210, 120), appear * fade, true);
            cv.flame(PointF(root.x, root.y + sgn * 2.f * k), 2.5f * k, 5.f * k, 0.f, flameColor(0.85f), 0.7f * appear * fade);
        }
    }
    cv.light(B, rgb(255, 130, 40), (int)(3 * appear * fade));
    float a = t - closeT;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(B, 22.f * k, rgb(255, 180, 90), 0.8f * (1.f - a / 70.f));
        cv.glow(B, 7.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(B, (8.f + 16.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 150, 50), 0.8f * (1.f - v), 0.5f);
    float vis = clamp01((dur - t) / 250.f);
    for (int j = 0; j < 3; ++j) {
        float u = std::fmod(a * 0.0035f + j / 3.f, 1.f);
        PointF fp(B.x + srnd(fx.seed, j, 1) * 7.f * k, B.y + 4.f * k - u * 12.f * k);
        cv.flame(fp, 3.5f * k, 6.f * k, 0.f, flameColor(0.85f - 0.5f * u), (1.f - u) * vis);
    }
    cv.sparks(B, fx.seed + 4u, 8, a, 380.f, 0.12f, rgb(255, 170, 70), 0.5f);
    scorch(cv, feetB, 7.f * k, clamp01(a / 100.f) * vis, fx.seed);
}

// Fire Lash: um chicote de fogo sai de quem usa, ondula no ar e estala na ponta sobre o alvo com um risco de brasa
void fxMv_fire_lash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float snap = 320.f;
    float fade = clamp01(1.f - (t - snap - 150.f) / 200.f);
    if (fade > 0.f) {
        // chicote: arco que primeiro vai para trás/cima e depois chicoteia até o alvo
        float u = clamp01(t / snap);
        float reach = easeIn(u);
        float lift = std::sin(u * PI) * 22.f * k + (1.f - u) * 6.f * k;
        std::vector<PointF> pts;
        const int n = 14;
        for (int i = 0; i <= n; ++i) {
            float s = (float)i / n;
            float along = s * (L * (0.4f + 0.62f * reach));
            float wave = std::sin(s * PI * 2.5f - t * 0.03f) * 6.f * k * s * (1.f - reach * 0.6f);
            PointF p(A.x + dir.x * along + perp.x * wave, A.y + dir.y * along + perp.y * wave - std::sin(s * PI) * lift);
            pts.push_back(p);
        }
        std::vector<PointF> rev(pts.rbegin(), pts.rend());
        cv.taper(rev, 3.5f * k, 6.f * k, rgb(160, 40, 10), 0.6f * fade, false);
        cv.taper(rev, 3.f * k, 5.f * k, rgb(255, 120, 30), fade);
        cv.taper(rev, 1.4f * k, 2.f * k, rgb(255, 220, 140), fade);
        for (int i = 2; i <= n; i += 3)
            cv.flame(PointF(pts[(size_t)i].x, pts[(size_t)i].y - 2.f * k), 2.5f * k, 5.f * k, 0.f, flameColor(0.8f), 0.7f * fade);
        cv.light(pts[(size_t)n], rgb(255, 140, 40), 2);
    }
    float a = t - snap;
    if (a < 0.f) return;
    float v = clamp01(a / 400.f);
    PointF tip(B.x - dir.x * 4.f * k, B.y - 4.f * k);
    if (a < 60.f) {
        cv.glow(tip, 18.f * k, rgb(255, 200, 110), 0.8f * (1.f - a / 60.f));
        cv.glow(tip, 6.f * k, WHITE, 1.f - a / 60.f);
    }
    // estalo: risco diagonal em brasa
    PointF s0(B.x - perp.x * 14.f * k - 6.f * k, B.y - perp.y * 14.f * k - 8.f * k);
    PointF s1(B.x + perp.x * 14.f * k + 6.f * k, B.y + perp.y * 14.f * k + 8.f * k);
    float vis = clamp01((dur - t) / 250.f);
    cv.line(s0, lerp(s0, s1, easeOut(clamp01(a / 80.f))), 4.f * k, rgb(255, 130, 40), (1.f - v) * vis);
    cv.line(s0, lerp(s0, s1, easeOut(clamp01(a / 80.f))), 1.6f * k, rgb(255, 235, 170), (1.f - v) * vis);
    for (int i = 0; i < 3; ++i)
        cv.ring(tip, (4.f + 10.f * easeOut(v) + i * 4.f) * k, 1.8f * k, rgb(255, 160, 60), 0.6f * (1.f - v), 0.6f);
    cv.sparks(tip, fx.seed + 2u, 9, a, 380.f, 0.15f, rgb(255, 170, 70), 0.4f);
    cv.light(tip, rgb(255, 130, 40), (int)(4 * (1.f - v)));
}

// Fire Pledge: colunas de fogo brotam do chão uma depois da outra numa linha até o alvo e terminam numa coluna alta nele
void fxMv_fire_pledge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const int N = 6;
    float vis = clamp01((dur - t) / 400.f);
    for (int i = 1; i <= N; ++i) {
        float st = 100.f + i * 90.f;
        float a = t - st;
        if (a < 0.f) continue;
        bool last = i == N;
        PointF g = lerp(feetA, feetB, (float)i / N);
        g.x += last ? 0.f : srnd(fx.seed, i, 1) * 4.f * k;
        float life = last ? 900.f : 520.f;
        float u = clamp01(a / life);
        float h = (last ? 34.f : 18.f) * k;
        float w = (last ? 12.f : 7.f) * k;
        float rise = easeOut(clamp01(a / 120.f)) * (1.f - easeIn(u));
        scorch(cv, g, w * 1.2f, clamp01(a / 100.f) * vis, fx.seed + i);
        // racha que abre antes da chama
        cv.disc(g, w * 0.9f, w * 0.3f, 0.f, rgb(255, 120, 30), 0.7f * (1.f - u), true);
        if (rise <= 0.01f) continue;
        for (int j = 0; j < 3; ++j) {
            float lw = w * (1.f - j * 0.25f);
            float lh = h * rise * (1.f - j * 0.15f);
            cv.flame(PointF(g.x + srnd(fx.seed, i * 3 + j, 2) * w * 0.3f, g.y - lh * 0.9f), lw, lh,
                     std::sin(t * 0.012f + i + j) * 0.12f, flameColor(0.7f + j * 0.12f), 0.9f * rise);
        }
        if (a < 60.f) cv.glow(g, w * 2.f, rgb(255, 180, 90), 0.6f * (1.f - a / 60.f));
        cv.groundLight(g, w * 2.2f, rgb(255, 120, 30), 0.5f * rise);
        if (last) {
            cv.sparks(PointF(g.x, g.y - h), fx.seed + 9u, 10, a, 600.f, 0.1f, rgb(255, 170, 70), 0.85f, 0.0003f);
            cv.light(PointF(g.x, g.y - h * 0.5f), rgb(255, 130, 40), (int)(7 * rise));
            for (int s = 0; s < 3; ++s) {
                float su = clamp01((a - 300.f - s * 80.f) / 700.f);
                if (su <= 0.f) continue;
                cv.cloud(PointF(g.x + srnd(fx.seed, s, 3) * 8.f * k, g.y - h * 1.6f - su * 20.f * k), (6.f + 10.f * su) * k, su + s, s,
                         rgb(60, 54, 52), 0.45f * bump(su) * vis, false);
            }
        } else {
            cv.light(g, rgb(255, 130, 40), (int)(3 * rise));
        }
    }
}

// Fire Punch: punho envolto em chamas avança de quem usa e acerta o alvo; clarão, onda de choque e chamas que sobem
void fxMv_fire_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const float windup = 140.f, jab = 150.f;
    PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);

    // punho
    if (t < windup + jab + 100.f) {
        float fade = clamp01(1.f - (t - windup - jab) / 100.f);
        PointF pull(A.x - dir.x * 4.f * k, A.y - 2.f * k);
        PointF p = t < windup ? lerp(A, pull, easeOut(t / windup)) : lerp(pull, hit, easeIn(clamp01((t - windup) / jab)));
        if (t > windup) {
            std::vector<PointF> trail = { p, lerp(p, pull, 0.4f), lerp(p, pull, 0.8f) };
            comet(cv, trail, 14.f * k, flameColor(0.45f), flameColor(0.75f), flameColor(1.f), fade);
        }
        // chamas atrás do punho
        for (int i = 0; i < 4; ++i) {
            float u = std::fmod(t * 0.006f + i / 4.f, 1.f);
            PointF fp(p.x - dir.x * u * 10.f * k + perp.x * srnd(fx.seed, i, 1) * 4.f * k, p.y - dir.y * u * 10.f * k - u * 4.f * k);
            cv.flame(fp, (6.f - 2.f * u) * k, (10.f - 3.f * u) * k, ang - PI * 0.5f, flameColor(0.95f - 0.5f * u), (1.f - u) * fade);
        }
        // mão fechada com nós dos dedos
        cv.disc(p, 7.f * k, 6.f * k, ang, rgb(120, 45, 20), fade);
        cv.disc(PointF(p.x - dir.x * 1.f * k, p.y - dir.y * 1.f * k), 5.5f * k, 4.5f * k, ang, rgb(255, 140, 50), 0.9f * fade, true);
        for (int j = -1; j <= 1; ++j) {
            PointF kn(p.x + dir.x * 5.f * k + perp.x * j * 3.2f * k, p.y + dir.y * 5.f * k + perp.y * j * 3.2f * k);
            cv.disc(kn, 2.f * k, 1.6f * k, ang, rgb(255, 225, 160), fade, true);
        }
        cv.light(p, rgb(255, 140, 40), 3);
    }
    float a = t - windup - jab;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    float vis = clamp01((dur - t) / 300.f);
    if (a < 70.f) {
        cv.glow(hit, 26.f * k, rgb(255, 190, 100), 0.85f * (1.f - a / 70.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(hit, (6.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(255, 150, 50), 0.85f * (1.f - v), 0.6f);
    for (int j = 0; j < 5; ++j) {
        float u = clamp01((a - j * 30.f) / 450.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF fp(hit.x + srnd(fx.seed, j, 2) * 10.f * k + dir.x * u * 6.f * k, hit.y + 4.f * k - u * 16.f * k);
        cv.flame(fp, (7.f - 2.f * u) * k, (12.f - 2.f * u) * k, srnd(fx.seed, j, 3) * 0.3f, flameColor(0.9f - 0.6f * u), 1.f - u);
    }
    for (int j = 0; j < 2; ++j) {
        float u = clamp01((a - 150.f) / 500.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(hit.x + srnd(fx.seed, j, 4) * 6.f * k, hit.y - 8.f * k - u * 14.f * k), (4.f + 6.f * u) * k, u + j, j,
                 rgb(60, 55, 52), 0.4f * bump(u), false);
    }
    cv.sparks(hit, fx.seed + 6u, 9, a, 400.f, 0.15f, rgb(255, 170, 70), 0.45f);
    scorch(cv, feetB, 8.f * k, clamp01(a / 100.f) * vis, fx.seed);
    cv.light(hit, rgb(255, 130, 40), (int)(5 * (1.f - v)));
}

// Fire Spin: um jato de fogo torcido voa até o alvo e vira um redemoinho de chamas que gira em volta dele e o prende
void fxMv_fire_spin(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    const float travel = std::max(200.f, L / k * 1.3f);

    if (t < travel) {
        for (int s = 0; s < 2; ++s) {
            float ph = s * PI;
            auto at = [&](float ms) {
                float u = clamp01(ms / travel);
                PointF p = lerp(A, B, u);
                float w = std::sin(u * PI * 4.f + ph) * 7.f * k;
                return PointF(p.x + perp.x * w, p.y + perp.y * w - std::sin(u * PI) * 8.f * k);
            };
            comet(cv, trailPath(at, t, 14.f, 10), 10.f * k, flameColor(0.45f), flameColor(0.75f), flameColor(1.f), 1.f);
        }
        cv.light(lerp(A, B, t / travel), rgb(255, 140, 40), 3);
        return;
    }
    float a = t - travel;
    float grow = easeOut(clamp01(a / 250.f));
    float vis = clamp01((dur - t) / 400.f);
    float rx = std::max(sc.halfB * 1.1f, 18.f * k), ry = rx * 0.4f;
    float H = sc.halfB * 2.2f;
    groundMark(cv, Mat::Fire, feetB, rx * 0.9f, grow * vis, fx.seed);
    cv.groundLight(feetB, rx * 1.4f, rgb(255, 120, 30), 0.5f * vis);
    cv.ring(feetB, rx, 4.f * k, rgb(255, 120, 30), 0.7f * grow * vis, 0.4f, 0.08f, t * 0.01f);
    // chamas em espiral: as de trás mais fracas
    const int N = 16;
    for (int i = 0; i < N; ++i) {
        float s = (float)i / N;
        float ang = s * 2.f * PI * 2.f + a * 0.011f;
        float hgt = s * H * grow;
        float r = rx * (1.f - s * 0.25f);
        PointF p(feetB.x + std::cos(ang) * r, feetB.y - hgt + std::sin(ang) * ry);
        float front = 0.55f + 0.45f * std::sin(ang);
        float tang = std::cos(ang) * 0.6f;
        cv.flame(p, (6.f - 2.f * s) * k, (11.f - 3.f * s) * k, -tang, flameColor(0.95f - 0.5f * s), front * vis * grow);
    }
    cv.glow(B, rx * 1.2f, rgb(255, 130, 40), 0.3f * vis * grow);
    cv.sparks(PointF(B.x, feetB.y - H), fx.seed + 8u, 6, std::fmod(a, 500.f), 500.f, 0.08f, rgb(255, 170, 70), 0.9f, 0.0002f);
    cv.light(B, rgb(255, 130, 40), (int)(6 * vis * grow));
}

// Flame Burst: bola de fogo voa até o alvo e estoura em pétalas de chama que se abrem para os lados, chamuscando em volta
void fxMv_flame_burst(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(180.f, L / k * 1.4f);
    const float ang = std::atan2(d.y, d.x);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * std::min(L * 0.15f, 16.f * k);
        return p;
    };
    if (t < travel) {
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 9), 18.f * k, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 1.f);
        cv.glow(p, 12.f * k, rgb(255, 140, 40), 0.6f);
        cv.disc(p, 6.f * k, 6.f * k, 0.f, rgb(255, 170, 60), 0.9f, true);
        cv.glow(p, 3.5f * k, rgb(255, 245, 210), 1.f);
        cv.flame(p, 7.f * k, 11.f * k, ang + PI * 0.5f, flameColor(0.85f), 0.8f);
        cv.light(p, rgb(255, 140, 50), 3);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 600.f);
    float vis = clamp01((dur - t) / 300.f);
    if (a < 80.f) {
        cv.glow(B, 30.f * k, rgb(255, 190, 100), 0.85f * (1.f - a / 80.f));
        cv.glow(B, 10.f * k, WHITE, 1.f - a / 80.f);
    }
    // pétalas de chama abrindo
    for (int i = 0; i < 8; ++i) {
        float pa = i / 8.f * 2.f * PI + rnd(fx.seed, i, 1) * 0.3f;
        float u = easeOut(clamp01(a / 350.f));
        float rr = (6.f + 30.f * u) * k;
        PointF p(B.x + std::cos(pa) * rr, B.y + std::sin(pa) * rr * 0.55f);
        cv.taper({ p, lerp(p, B, 0.5f), B }, 10.f * k * (1.f - v), 2.f * k, flameColor(0.85f - 0.4f * v), 0.9f * (1.f - v));
        cv.flame(PointF(p.x, p.y - 3.f * k), (6.f - 3.f * v) * k, (10.f - 4.f * v) * k, pa * 0.15f, flameColor(0.9f - 0.6f * v), 1.f - v);
        // chamuscado onde a pétala cai
        PointF g(feetB.x + std::cos(pa) * 30.f * k, feetB.y + std::sin(pa) * 14.f * k);
        scorch(cv, g, 5.f * k, clamp01((a - 250.f) / 150.f) * vis * 0.8f, fx.seed + i);
    }
    cv.ring(B, (8.f + 32.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, rgb(255, 150, 50), 0.8f * (1.f - v), 0.55f);
    for (int j = 0; j < 3; ++j) {
        float u = clamp01((a - 120.f - j * 50.f) / 550.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(B.x + srnd(fx.seed, j, 2) * 10.f * k, B.y - 6.f * k - u * 18.f * k), (5.f + 8.f * u) * k, u + j, j,
                 rgb(58, 52, 50), 0.4f * bump(u) * vis, false);
    }
    scorch(cv, feetB, 12.f * k, clamp01(a / 120.f) * vis, fx.seed);
    burst(cv, Mat::Fire, fx.color, B, fx.seed + 2u, a, 8, 520.f, 0.14f, 1.6f, 0.45f, feetB.y);
    cv.light(B, rgb(255, 130, 40), (int)(6 * (1.f - v)));
}

// Flame Charge: quem usa se cobre de chamas e dispara até o alvo deixando rastro de fogo no chão; no fim fica com chamas
// nos pés (ganho de velocidade)
void fxMv_flame_charge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float cloak = 200.f, dash = 140.f;
    float vis = clamp01((dur - t) / 300.f);

    // manto de chamas em quem usa
    float c = clamp01(t / cloak) * clamp01(1.f - (t - cloak - dash) / 150.f);
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t * 0.004f + i / 6.f, 1.f);
        PointF fp(A.x + srnd(fx.seed, i, 1) * sc.halfA * 0.6f, feetA.y - u * sc.halfA * 1.8f);
        cv.flame(fp, (6.f - 2.f * u) * k, (10.f - 3.f * u) * k, -dir.x * 0.4f, flameColor(0.95f - 0.6f * u), (1.f - u) * c);
    }
    cv.glow(A, sc.halfA * 1.3f, rgb(255, 130, 40), 0.4f * c);
    // rastro de fogo no chão
    float run = clamp01((t - cloak) / dash);
    if (run > 0.f) {
        for (int i = 0; i < 6; ++i) {
            float s = (i + 0.5f) / 6.f;
            if (s > run) continue;
            float age = t - cloak - s * dash;
            float u = clamp01(age / 500.f);
            PointF g = lerp(feetA, feetB, s);
            scorch(cv, g, 5.f * k, vis * 0.8f, fx.seed + i);
            cv.flame(PointF(g.x, g.y - 4.f * k), 4.f * k, 8.f * k * (1.f - u), -dir.x * 0.3f, flameColor(0.85f - 0.5f * u), 1.f - u);
        }
        if (run < 1.f || t < cloak + dash + 120.f) {
            float fade = clamp01(1.f - (t - cloak - dash) / 120.f);
            PointF front = lerp(A, B, run * 0.9f);
            cv.taper({ front, lerp(A, front, 0.5f), A }, sc.halfA * 1.3f, 3.f * k, rgb(255, 130, 40), 0.55f * fade);
            cv.glow(front, 12.f * k, rgb(255, 180, 90), 0.7f * fade);
        }
    }
    float a = t - cloak - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 400.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y);
        if (a < 60.f) cv.glow(hit, 22.f * k, rgb(255, 190, 100), 0.8f * (1.f - a / 60.f));
        cv.ring(hit, (6.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(255, 150, 50), 0.8f * (1.f - v), 0.6f);
        cv.sparks(hit, fx.seed + 3u, 8, a, 380.f, 0.13f, rgb(255, 170, 70), 0.5f);
        cv.light(hit, rgb(255, 130, 40), (int)(4 * (1.f - v)));
        // velocidade: chaminhas nos pés de quem usa
        FxCanvas& me = *sc.self;
        float km = me.k();
        float b = clamp01(a / 150.f) * vis;
        for (int s = -1; s <= 1; s += 2) {
            PointF fp(feetA.x + s * 6.f * km, feetA.y - 3.f * km);
            me.flame(fp, 3.f * km, (6.f + std::sin(t * 0.03f + s) * 1.5f) * km, 0.f, flameColor(0.85f), 0.9f * b);
        }
        me.groundLight(feetA, 14.f * km, rgb(255, 140, 40), 0.5f * b);
    }
}

// Flame Wheel: uma roda de chamas girando rola de quem usa até o alvo, acerta e se desfaz em fagulhas
void fxMv_flame_wheel(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float form = 200.f, roll = 220.f;
    float R = std::max(sc.halfA * 0.9f, 14.f * k);
    float spin = (dir.x >= 0.f ? 1.f : -1.f) * t * 0.018f;
    float hitT = form + roll;
    float wheel = clamp01(t / form) * clamp01(1.f - (t - hitT) / 120.f);
    if (wheel > 0.f) {
        PointF c = lerp(A, PointF(B.x - dir.x * R * 0.6f, B.y), easeIn(clamp01((t - form) / roll)));
        cv.ring(c, R, 6.f * k, rgb(200, 60, 10), 0.6f * wheel);
        cv.ring(c, R, 3.f * k, rgb(255, 170, 60), 0.9f * wheel);
        const int N = 10;
        for (int i = 0; i < N; ++i) {
            float ang = i / (float)N * 2.f * PI + spin;
            PointF p(c.x + std::cos(ang) * R, c.y + std::sin(ang) * R);
            // chama inclinada no sentido do giro
            cv.flame(p, 4.5f * k, 9.f * k, ang + PI, flameColor(0.75f + 0.2f * rnd(fx.seed, i, 1)), 0.9f * wheel);
        }
        cv.glow(c, R * 1.3f, rgb(255, 130, 40), 0.35f * wheel);
        if (t > form) {
            PointF back(c.x - dir.x * R * 2.f, c.y - dir.y * R * 2.f);
            cv.taper({ PointF(c.x, c.y + R * 0.6f), PointF(back.x, back.y + R * 0.6f) }, 6.f * k, 1.f * k, flameColor(0.7f), 0.6f * wheel);
        }
        cv.light(c, rgb(255, 130, 40), (int)(4 * wheel));
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    float vis = clamp01((dur - t) / 250.f);
    if (a < 70.f) cv.glow(B, 24.f * k, rgb(255, 190, 100), 0.8f * (1.f - a / 70.f));
    // a roda se desfaz: chamas voando em espiral para fora
    for (int i = 0; i < 10; ++i) {
        float ang = i / 10.f * 2.f * PI + spin * 0.3f + v * 2.f;
        float rr = (R * 0.8f + 18.f * k * easeOut(v));
        PointF p(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.7f - v * 6.f * k);
        cv.flame(p, 4.f * k * (1.f - v), 7.f * k * (1.f - v), ang + PI, flameColor(0.85f - 0.5f * v), 1.f - v);
    }
    cv.sparks(B, fx.seed + 5u, 10, a, 420.f, 0.14f, rgb(255, 170, 70), 0.4f);
    scorch(cv, feetB, 8.f * k, clamp01(a / 100.f) * vis, fx.seed);
    cv.light(B, rgb(255, 130, 40), (int)(4 * (1.f - v)));
}

// Flare Blitz: quem usa vira uma bola de fogo enorme, avança e explode no alvo com clarão forte e coluna de fogo; um pouco
// do fogo volta e queima quem usa (recuo)
void fxMv_flare_blitz(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float charge = 300.f, dash = 150.f;
    const float ang = std::atan2(dir.y, dir.x);
    float R = std::max(sc.halfA * 1.1f, 16.f * k);

    float body = clamp01(t / charge) * clamp01(1.f - (t - charge - dash) / 100.f);
    if (body > 0.f) {
        PointF c = lerp(A, PointF(B.x - dir.x * R * 0.5f, B.y), easeIn(clamp01((t - charge) / dash)));
        if (t > charge) {
            std::vector<PointF> trail = { c, lerp(c, A, 0.5f), A };
            comet(cv, trail, R * 2.f, flameColor(0.4f), flameColor(0.7f), flameColor(1.f), body);
        }
        for (int i = 0; i < 10; ++i) {
            float u = std::fmod(t * 0.005f + i / 10.f, 1.f);
            float pa = rnd(fx.seed, i, 1) * 2.f * PI;
            PointF fp(c.x + std::cos(pa) * R * 0.6f - dir.x * u * R, c.y + std::sin(pa) * R * 0.6f - u * R * 0.8f);
            cv.flame(fp, R * 0.4f * (1.f - u * 0.5f), R * 0.7f * (1.f - u * 0.4f), t > charge ? ang - PI * 0.5f : 0.f,
                     flameColor(0.95f - 0.5f * u), (1.f - u) * body);
        }
        cv.glow(c, R * 1.5f, rgb(255, 120, 30), 0.55f * body);
        cv.glow(c, R * 0.5f, rgb(255, 240, 200), 0.8f * body);
        cv.groundLight(PointF(c.x, c.y + sc.halfA), R * 1.6f, rgb(255, 120, 30), 0.6f * body);
        cv.light(c, rgb(255, 130, 40), (int)(7 * body));
    }
    float a = t - charge - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 650.f);
    float vis = clamp01((dur - t) / 350.f);
    if (a < 100.f) {
        cv.glow(B, 48.f * k, rgb(255, 200, 120), 0.9f * (1.f - a / 100.f));
        cv.glow(B, 16.f * k, WHITE, 1.f - a / 100.f);
    }
    cv.ring(feetB, (10.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 0.6f * k, rgb(255, 140, 40), 0.85f * (1.f - v), 0.5f);
    // coluna de fogo no alvo
    for (int j = 0; j < 7; ++j) {
        float u = clamp01((a - j * 25.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF fp(B.x + srnd(fx.seed, j, 2) * 12.f * k, feetB.y - 6.f * k - u * 30.f * k);
        cv.flame(fp, (10.f - 4.f * u) * k, (16.f - 4.f * u) * k, srnd(fx.seed, j, 3) * 0.25f, flameColor(0.95f - 0.6f * u), 1.f - u);
    }
    for (int j = 0; j < 4; ++j) {
        float u = clamp01((a - 200.f - j * 60.f) / 700.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(B.x + srnd(fx.seed, j, 4) * 12.f * k, B.y - 16.f * k - u * 22.f * k), (6.f + 10.f * u) * k, u + j, j,
                 rgb(55, 50, 48), 0.5f * bump(u) * vis, false);
    }
    burst(cv, Mat::Fire, fx.color, B, fx.seed + 4u, a, 10, 600.f, 0.17f, 1.8f, 0.5f, feetB.y);
    groundMark(cv, Mat::Fire, feetB, 18.f * k, clamp01(a / 120.f) * vis, fx.seed);
    cv.light(B, rgb(255, 120, 30), (int)(8 * (1.f - v)));
    // recuo em quem usa
    float rc = clamp01((a - 80.f) / 100.f) * clamp01(1.f - (a - 180.f) / 350.f);
    if (rc > 0.f) {
        cv.glow(A, sc.halfA, rgb(255, 120, 40), 0.5f * rc);
        cv.sparks(A, fx.seed + 12u, 5, a - 80.f, 350.f, 0.09f, rgb(255, 150, 60), 0.6f);
    }
}

// Fusion Flare: uma esfera branco-alaranjada, quente como um sol pequeno, se forma no alto e desce sobre o alvo,
// explodindo num clarão com anel de fogo e chão queimado
void fxMv_fusion_flare(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float form = 450.f, fall = 260.f;
    PointF sky(lerp(A, B, 0.6f).x, std::min(A.y, B.y) - 70.f * k);
    float R = 16.f * k;

    // energia subindo de quem usa até o sol que se forma
    if (t < form + fall) {
        float f = clamp01(t / form);
        float fallU = easeIn(clamp01((t - form) / fall));
        PointF c = lerp(sky, B, fallU);
        if (t < form) {
            for (int i = 0; i < 6; ++i) {
                float u = std::fmod(t * 0.003f + i / 6.f, 1.f);
                PointF p = lerp(sc.Atop, sky, u);
                p.x += std::sin(u * PI * 2.f + i) * 6.f * k;
                cv.glow(p, 3.f * k, rgb(255, 200, 120), bump(u));
            }
        } else {
            std::vector<PointF> trail = { c, lerp(c, sky, 0.5f), sky };
            comet(cv, trail, R * 1.8f, flameColor(0.5f), flameColor(0.8f), rgb(255, 250, 235), 1.f);
        }
        float rr = R * (0.3f + 0.7f * easeOut(f));
        cv.glow(c, rr * 3.f, rgb(255, 130, 40), 0.45f);
        cv.disc(c, rr, rr, 0.f, rgb(255, 160, 60), 0.95f, true);
        cv.disc(c, rr * 0.7f, rr * 0.7f, 0.f, rgb(255, 235, 190), 1.f, true);
        // labaredas na borda do sol
        for (int i = 0; i < 8; ++i) {
            float pa = i / 8.f * 2.f * PI + t * 0.004f;
            PointF p(c.x + std::cos(pa) * rr, c.y + std::sin(pa) * rr);
            cv.flame(p, rr * 0.3f, rr * 0.5f * (0.7f + 0.3f * std::sin(t * 0.02f + i)), pa + PI * 0.5f, flameColor(0.85f), 0.8f);
        }
        cv.shade(feetB, rr * 1.2f * fallU + 2.f * k, rr * 0.5f * fallU + 1.f * k, rgb(0, 0, 0), 0.3f * fallU);
        cv.light(c, rgb(255, 160, 60), (int)(3 + 5 * f));
        return;
    }
    float a = t - form - fall;
    float v = clamp01(a / 800.f);
    float vis = clamp01((dur - t) / 400.f);
    if (a < 120.f) {
        cv.glow(B, 60.f * k, rgb(255, 220, 160), 0.9f * (1.f - a / 120.f));
        cv.glow(B, 22.f * k, WHITE, 1.f - a / 120.f);
    }
    groundMark(cv, Mat::Fire, feetB, 26.f * k, clamp01(a / 150.f) * vis, fx.seed);
    for (int r = 0; r < 2; ++r) {
        float u = clamp01((a - r * 90.f) / 600.f);
        cv.ring(feetB, (12.f + 50.f * easeOut(u)) * k, 4.f * k * (1.f - u) + 0.6f * k, flameColor(0.9f - 0.3f * r), 0.85f * (1.f - u), 0.45f);
    }
    float ball = (14.f + 18.f * easeOut(v)) * k;
    for (int i = 0; i < 7; ++i) {
        float pa = rnd(fx.seed, i, 1) * 2.f * PI;
        float rr = ball * 0.5f * rnd(fx.seed, i, 2);
        PointF p(B.x + std::cos(pa) * rr, B.y + std::sin(pa) * rr * 0.7f - v * 20.f * k);
        cv.cloud(p, ball * 0.6f, pa + v, i, flameColor(1.f - 0.8f * v), 0.85f * (1.f - v), true);
    }
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((a - 300.f - i * 60.f) / 800.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(B.x + srnd(fx.seed, i, 3) * 16.f * k, B.y - 20.f * k - u * 30.f * k), (8.f + 12.f * u) * k, i + u, i,
                 rgb(55, 50, 48), 0.5f * bump(u) * vis, false);
    }
    burst(cv, Mat::Fire, fx.color, B, fx.seed + 6u, a, 10, 650.f, 0.17f, 1.8f, 0.55f, feetB.y);
    cv.light(B, rgb(255, 150, 60), (int)(9 * (1.f - v)));
}

// Heat Crash: quem usa salta, vira um corpo pesado em brasa que cai sobre o alvo; o chão afunda com onda de choque,
// rachaduras incandescentes e poeira
void fxMv_heat_crash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float jump = 260.f, drop = 160.f;
    float R = std::max(sc.halfA * 0.9f, 12.f * k);

    // salto: poeira na decolagem
    for (int i = 0; i < 4; ++i) {
        float u = clamp01(t / 450.f);
        PointF p(feetA.x + srnd(fx.seed, i, 1) * 14.f * k, feetA.y - u * 5.f * k);
        cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(190, 175, 155), 0.4f * bump(u), false);
    }
    if (t < jump + drop) {
        PointF top(lerp(A, B, 0.5f).x, std::min(A.y, B.y) - 55.f * k);
        const PointF c = t < jump ? lerp(A, top, easeOut(t / jump)) : lerp(top, PointF(B.x, B.y - 4.f * k), easeIn((t - jump) / drop));
        if (t >= jump) {
            std::vector<PointF> trail = { c, lerp(c, top, 0.4f) };
            comet(cv, trail, R * 1.6f, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 0.9f);
        }
        float heat = clamp01(t / (jump + drop));
        // sombra crescendo sobre o alvo
        cv.shade(feetB, R * (0.5f + 0.8f * heat), R * 0.4f * (0.5f + 0.8f * heat), rgb(0, 0, 0), 0.35f * heat);
        cv.disc(c, R, R * 0.9f, 0.f, rgb(70, 30, 20), 0.95f);
        cv.disc(c, R * 0.85f, R * 0.75f, 0.f, mix(rgb(120, 40, 20), rgb(255, 120, 30), heat), 0.9f, true);
        cv.glow(c, R * 1.5f, rgb(255, 120, 30), 0.4f + 0.3f * heat);
        for (int i = 0; i < 4; ++i) {
            float pa = i / 4.f * 2.f * PI + t * 0.006f;
            cv.flame(PointF(c.x + std::cos(pa) * R * 0.8f, c.y + std::sin(pa) * R * 0.7f), R * 0.3f, R * 0.5f, 0.f, flameColor(0.8f), 0.8f * heat);
        }
        cv.light(c, rgb(255, 120, 30), (int)(2 + 4 * heat));
        return;
    }
    float a = t - jump - drop;
    float v = clamp01(a / 600.f);
    float vis = clamp01((dur - t) / 350.f);
    if (a < 80.f) {
        cv.glow(B, 36.f * k, rgb(255, 180, 100), 0.85f * (1.f - a / 80.f));
        cv.glow(feetB, 18.f * k, WHITE, 0.8f * (1.f - a / 80.f));
    }
    // cratera e rachaduras em brasa
    cv.shade(feetB, 20.f * k, 8.f * k, rgb(40, 28, 22), 0.55f * vis);
    for (int c = 0; c < 6; ++c) {
        float ca = c / 6.f * 2.f * PI + srnd(fx.seed, c, 2) * 0.4f;
        PointF tip(feetB.x + std::cos(ca) * 26.f * k * easeOut(clamp01(a / 150.f)), feetB.y + std::sin(ca) * 12.f * k * easeOut(clamp01(a / 150.f)));
        std::vector<PointF> crack = jagged(feetB, tip, fx.seed + c, 2.5f * k, 5);
        cv.polyline(crack, 3.f * k, rgb(45, 25, 18), 0.8f * vis, false);
        cv.polyline(crack, 1.6f * k, rgb(255, 130, 40), (1.f - v * 0.7f) * vis);
    }
    for (int r = 0; r < 2; ++r) {
        float u = clamp01((a - r * 80.f) / 450.f);
        cv.ring(feetB, (10.f + 34.f * easeOut(u)) * k, 3.5f * k * (1.f - u) + 0.6f * k, r == 0 ? rgb(255, 140, 40) : rgb(200, 180, 150), 0.8f * (1.f - u), 0.45f);
    }
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - (i % 3) * 25.f) / 650.f);
        if (u <= 0.f) continue;
        float ca = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ca) * (6.f + 22.f * easeOut(u)) * k, feetB.y + std::sin(ca) * (3.f + 10.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, rgb(190, 172, 150), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 3u, a, 6, 520.f, 0.1f, 1.6f, 0.65f, feetB.y);
    cv.sparks(feetB, fx.seed + 8u, 8, a, 400.f, 0.14f, rgb(255, 160, 60), 0.6f);
    cv.light(B, rgb(255, 120, 30), (int)(5 * (1.f - v)));
}

// Incinerate: um borrifo largo de fogo em cone queima tudo à frente; as brasas viram cinzas cinzentas que caem
void fxMv_incinerate(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF o = sc.from, e = sc.end;
    const PointF d(e.x - o.x, e.y - o.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const float halfW = std::max(1.f, (float)fx.size) * sc.S * 0.5f;
    const float spray = 520.f;
    float vis = clamp01((dur - t) / 300.f);
    float on = clamp01(1.f - (t - spray) / 200.f);

    cv.glow(o, 14.f * k, rgb(255, 160, 60), 0.8f * on);
    cv.light(o, rgb(255, 140, 40), (int)(4 * on));
    // partículas de fogo: cada uma sai num ângulo do cone e vira cinza no fim
    const int N = 28;
    for (int i = 0; i < N; ++i) {
        float born = rnd(fx.seed, i, 1) * spray;
        float life = 380.f + 120.f * rnd(fx.seed, i, 2);
        float a = t - born;
        if (a < 0.f || a > life + 300.f) continue;
        float u = clamp01(a / life);
        float side = srnd(fx.seed, i, 3);
        float dist = L * easeOut(u) * (0.75f + 0.25f * rnd(fx.seed, i, 4));
        float lat = side * halfW * (dist / L);
        PointF p(o.x + dir.x * dist + perp.x * lat, o.y + dir.y * dist + perp.y * lat);
        if (a <= life) {
            float sz = (4.f + 6.f * u) * k;
            cv.cloud(p, sz * 1.3f, ang + i, i, flameColor(0.95f - 0.7f * u), 0.75f * (1.f - u * 0.5f), true);
            cv.flame(p, sz * 0.6f, sz, ang + PI * 0.5f + side * 0.3f, flameColor(1.f - 0.6f * u), 0.9f * (1.f - u * 0.4f));
        } else {
            // cinza caindo
            float h = (a - life) / 300.f;
            PointF ash(p.x + std::sin(h * 6.f + i) * 3.f * k, p.y + h * 10.f * k);
            cv.disc(ash, 1.8f * k, 1.2f * k, h * 4.f + i, rgb(90, 86, 84), 0.8f * (1.f - h));
            cv.glow(ash, 1.4f * k, rgb(255, 120, 40), 0.6f * (1.f - h) * (1.f - h));
        }
    }
    // chão chamuscado ao longo do cone
    for (int i = 0; i < 4; ++i) {
        float u = 0.35f + 0.17f * i;
        PointF g(o.x + d.x * u + perp.x * srnd(fx.seed, i, 5) * halfW * u * 0.6f, o.y + d.y * u + 8.f * k);
        scorch(cv, g, (6.f + 4.f * u) * k, clamp01((t - 200.f) / 200.f) * vis, fx.seed + i);
    }
    cv.light(lerp(o, e, 0.6f), rgb(255, 130, 40), (int)(5 * on));
}

// Inferno: um anel de fogo acende no chão em volta do alvo, as chamas sobem e se fecham numa fogueira alta, com fumaça
// densa e brasas; deixa o chão queimado (queimadura)
void fxMv_inferno(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float travel = 260.f;
    float vis = clamp01((dur - t) / 450.f);

    // brasa lançada até o alvo
    if (t < travel) {
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(A, B, u);
            p.y -= std::sin(u * PI) * 20.f * k;
            return p;
        };
        comet(cv, trailPath(at, t, 12.f, 8), 12.f * k, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 1.f);
        cv.light(at(t), rgb(255, 130, 40), 3);
        return;
    }
    float a = t - travel;
    float shut = easeIn(clamp01((a - 250.f) / 450.f));
    float rx = std::max(sc.halfB * 1.3f, 22.f * k) * (1.f - 0.55f * shut);
    float ry = rx * 0.42f;
    float rise = easeOut(clamp01(a / 250.f));
    groundMark(cv, Mat::Fire, feetB, std::max(sc.halfB * 1.3f, 22.f * k), clamp01(a / 200.f) * vis, fx.seed);
    cv.groundLight(feetB, 40.f * k, rgb(255, 100, 20), 0.6f * vis);
    cv.ring(feetB, rx, 4.f * k, rgb(255, 90, 20), 0.8f * rise * vis, 0.42f, 0.06f, a * 0.01f);
    // chamas do anel: de trás para frente
    const int N = 14;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < N; ++i) {
            float pa = i / (float)N * 2.f * PI;
            bool back = std::sin(pa) < 0.f;
            if ((pass == 0) != back) continue;
            PointF g(feetB.x + std::cos(pa) * rx, feetB.y + std::sin(pa) * ry);
            float fl = 0.8f + 0.2f * std::sin(a * 0.025f + i * 1.7f);
            float hgt = (12.f + 18.f * shut) * k * rise * fl;
            cv.flame(PointF(g.x, g.y - hgt * 0.9f), (6.f + 2.f * shut) * k, hgt, -std::cos(pa) * 0.35f * shut,
                     flameColor(0.8f + 0.15f * rnd(fx.seed, i, 1)), (back ? 0.75f : 1.f) * vis);
        }
    }
    // fogueira central quando o anel fecha
    if (shut > 0.f) {
        for (int j = 0; j < 6; ++j) {
            float u = std::fmod(a * 0.0025f + j / 6.f, 1.f);
            PointF fp(B.x + srnd(fx.seed, j, 2) * 10.f * k, feetB.y - 10.f * k - u * 40.f * k * shut);
            cv.flame(fp, (12.f - 5.f * u) * k, (18.f - 4.f * u) * k, srnd(fx.seed, j, 3) * 0.2f, flameColor(0.98f - 0.6f * u), (1.f - u) * shut * vis);
        }
        cv.glow(B, 34.f * k, rgb(255, 130, 40), 0.5f * shut * vis);
    }
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((a - 400.f - i * 90.f) / 900.f);
        if (u <= 0.f) continue;
        cv.cloud(PointF(B.x + srnd(fx.seed, i, 4) * 14.f * k, feetB.y - 50.f * k - u * 30.f * k), (8.f + 14.f * u) * k, i + u, i,
                 rgb(48, 42, 40), 0.55f * bump(u) * vis, false);
    }
    cv.sparks(PointF(B.x, feetB.y - 20.f * k), fx.seed + 7u, 9, std::fmod(a, 550.f), 550.f, 0.1f, rgb(255, 170, 70), 0.9f, 0.0002f);
    cv.light(B, rgb(255, 120, 30), (int)(8 * vis * rise));
}
