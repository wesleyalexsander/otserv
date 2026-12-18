// Clamp: duas metades de concha surgem dos lados do alvo e fecham com força prendendo-o; esguicho d'água no choque e
// anéis azuis apertando o corpo (lentidão)
void fxMv_clamp(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float closeAt = 260.f;
    const float dur = (float)fx.duration;
    const float fadeOut = clamp01((dur - t) / 260.f);
    const Color shell = rgb(186, 156, 206), shellDark = rgb(84, 52, 112), water = rgb(60, 150, 235);
    const float a = t - closeAt;

    groundMark(cv, Mat::Water_, feetB, 13.f * k, clamp01(a / 150.f) * fadeOut * 0.7f, fx.seed);

    // metades da concha
    float u = clamp01(t / closeAt);
    float gap = (1.f - easeIn(u)) * 20.f * k + 7.f * k;
    if (a > 0.f) gap = 7.f * k + std::sin(clamp01(a / 220.f) * PI) * 1.5f * k;
    float shake = (a > 0.f && a < 220.f) ? std::sin(a * 0.25f) * 1.6f * k * (1.f - a / 220.f) : 0.f;
    float appear = clamp01(t / 110.f) * fadeOut;
    for (int s = -1; s <= 1; s += 2) {
        PointF c(B.x + s * gap + shake, B.y);
        float tilt = s * (0.35f - 0.3f * easeIn(u));
        cv.shade(PointF(c.x, feetB.y), 9.f * k, 3.f * k, rgb(20, 20, 30), 0.35f * appear);
        cv.disc(c, 6.5f * k, 13.5f * k, tilt, shellDark, 0.95f * appear);
        cv.disc(PointF(c.x - s * 0.8f * k, c.y), 5.4f * k, 12.2f * k, tilt, shell, 0.95f * appear);
        // nervuras da concha abrindo em leque a partir da dobradiça
        for (int r = 0; r < 4; ++r) {
            PointF hinge(c.x + s * 2.f * k, c.y + 11.f * k);
            PointF tip(c.x + (r - 1.5f) * 2.6f * k - s * 1.f * k, c.y - 10.f * k);
            cv.line(hinge, tip, 1.4f * k, shellDark, 0.6f * appear, false);
        }
        cv.glow(PointF(c.x - s * 2.f * k, c.y - 6.f * k), 3.f * k, WHITE, 0.6f * appear);
    }

    if (a >= 0.f) {
        if (a < 70.f) {
            cv.glow(B, 22.f * k, water, 0.6f * (1.f - a / 70.f));
            cv.glow(B, 7.f * k, rgb(220, 245, 255), 1.f - a / 70.f);
        }
        // esguicho para cima pela fresta da concha
        cv.sparks(PointF(B.x, B.y - 10.f * k), fx.seed + 3u, 10, a, 420.f, 0.13f, water, 0.85f);
        burst(cv, Mat::Water_, fx.color, PointF(B.x, B.y - 8.f * k), fx.seed + 7u, a, 8, 560.f, 0.09f, 2.2f, 0.8f, feetB.y);
        // anéis apertando (lentidão)
        for (int i = 0; i < 3; ++i) {
            float ph = std::fmod((a + i * 160.f) / 480.f, 1.f);
            float rr = (22.f - 13.f * easeOut(ph)) * k;
            cv.ring(PointF(B.x, B.y + (i - 1) * 6.f * k), rr, 2.6f * k, water, 0.65f * bump(ph) * fadeOut, 0.45f);
        }
        cv.light(B, water, (int)(3.f * fadeOut));
    }
}

// Crabhammer: uma garra enorme coberta de água ergue-se sobre o alvo e desce como martelo; coroa de água no choque
void fxMv_crabhammer(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float fadeOut = clamp01((dur - t) / 260.f);
    const float raise = 280.f, slam = 90.f;
    const Color claw = rgb(222, 92, 58), clawDark = rgb(110, 34, 24), water = rgb(70, 160, 240);

    // posição e giro da garra
    float hy, rot;
    if (t < raise) {
        float u = easeOut(t / raise);
        hy = -14.f * k - 14.f * k * u;
        rot = -0.2f - 0.5f * u;
    } else {
        float u = clamp01((t - raise) / slam);
        hy = -28.f * k + 30.f * k * easeIn(u);
        rot = -0.7f + 1.0f * easeIn(u);
    }
    const float a = t - raise - slam;
    float clawAlpha = clamp01(t / 120.f) * (a > 0.f ? clamp01(1.f - (a - 120.f) / 220.f) : 1.f);
    PointF c(B.x - 4.f * k, B.y + hy);
    auto rotP = [&](float x, float y) {
        float cs = std::cos(rot), sn = std::sin(rot);
        return PointF(c.x + x * cs - y * sn, c.y + x * sn + y * cs);
    };
    auto finger = [&](float a0, float a1, float R, float w0, const Color& col, float al) {
        PointF prevP;
        for (int j = 0; j <= 6; ++j) {
            float uu = j / 6.f;
            float ang = a0 + (a1 - a0) * uu;
            PointF p = rotP(std::cos(ang) * R, std::sin(ang) * R * 0.9f);
            float w = w0 * (1.f - 0.8f * uu);
            if (j > 0) cv.line(prevP, p, w, col, al, false);
            cv.disc(p, w * 0.45f, w * 0.45f, 0.f, col, al);
            prevP = p;
        }
    };
    if (clawAlpha > 0.01f) {
        // sombra crescendo no chão enquanto desce
        cv.shade(feetB, (8.f + 6.f * clamp01(1.f + hy / (28.f * k))) * k, 3.5f * k, rgb(20, 20, 30), 0.35f * clawAlpha);
        // véu de água em volta da garra
        cv.glow(c, 20.f * k, water, 0.35f * clawAlpha);
        cv.disc(rotP(-11.f * k, 0.f), 6.f * k, 7.5f * k, rot, clawDark, clawAlpha);
        cv.disc(rotP(-11.f * k, 0.f), 4.8f * k, 6.3f * k, rot, claw, clawAlpha);
        finger(-PI * 0.95f, -PI * 0.12f, 11.f * k, 7.f * k, clawDark, clawAlpha);
        finger(-PI * 0.95f, -PI * 0.12f, 11.f * k, 5.2f * k, claw, clawAlpha);
        finger(PI * 0.95f, PI * 0.3f, 8.f * k, 5.6f * k, clawDark, clawAlpha);
        finger(PI * 0.95f, PI * 0.3f, 8.f * k, 4.f * k, claw, clawAlpha);
        cv.glow(rotP(-2.f * k, -9.f * k), 2.5f * k, WHITE, 0.7f * clawAlpha);
        // gotas escorrendo da garra
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(t / 300.f + rnd(fx.seed, i, 1), 1.f);
            PointF p = rotP(srnd(fx.seed, i, 2) * 9.f * k, 8.f * k + ph * 10.f * k);
            piece(cv, Mat::Water_, p, 1.6f * k, PI * 0.5f, clawAlpha * (1.f - ph), 1.f, fx.color, fx.seed, i, 1.6f);
        }
    }
    if (a >= 0.f) {
        float v = clamp01(a / 500.f);
        if (a < 80.f) {
            cv.glow(B, 26.f * k, water, 0.7f * (1.f - a / 80.f));
            cv.glow(B, 9.f * k, rgb(230, 248, 255), 1.f - a / 80.f);
        }
        groundMark(cv, Mat::Water_, feetB, 18.f * k, clamp01(a / 80.f) * fadeOut * 0.8f, fx.seed);
        cv.ring(feetB, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, water, 0.8f * (1.f - v), 0.45f);
        // coroa de água: jatos subindo e abrindo
        for (int i = 0; i < 9; ++i) {
            float ang = -PI * 0.5f + (i - 4) * 0.28f;
            float h = (14.f + 10.f * rnd(fx.seed, i, 5)) * k * easeOut(clamp01(a / 220.f));
            float fall = clamp01((a - 220.f) / 300.f);
            PointF base(feetB.x + (i - 4) * 2.f * k, feetB.y - 2.f * k);
            PointF tip(base.x + std::cos(ang) * h, base.y + std::sin(ang) * h + fall * fall * 16.f * k);
            cv.taper({ tip, base }, 4.f * k, 1.f * k, water, 0.85f * (1.f - fall), false);
            cv.glow(tip, 2.f * k, rgb(220, 245, 255), 0.8f * (1.f - fall));
        }
        burst(cv, Mat::Water_, fx.color, PointF(B.x, feetB.y - 4.f * k), fx.seed + 9u, a, 12, 620.f, 0.12f, 2.4f, 0.7f, feetB.y);
        cv.light(B, water, (int)(4.f * (1.f - v)));
    }
}

// Dive: quem usa mergulha num redemoinho de água no próprio chão, uma trilha de bolhas corre por baixo até o alvo e
// um gêiser explode embaixo dele
void fxMv_dive(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float fadeOut = clamp01((dur - t) / 280.f);
    const float plunge = 320.f, travel = 300.f;
    const Color deep = rgb(25, 95, 200), water = rgb(70, 160, 240), foam = rgb(210, 238, 255);

    // mergulho: poça abrindo nos pés, véu de água subindo e cobrindo quem usa
    {
        float u = clamp01(t / plunge);
        float pool = clamp01(1.f - (t - plunge - 200.f) / 300.f);
        cv.shade(feetA, (8.f + 10.f * easeOut(u)) * k, (3.5f + 4.f * easeOut(u)) * k, deep, 0.55f * pool);
        cv.ring(feetA, (6.f + 12.f * easeOut(u)) * k, 2.6f * k, water, 0.7f * pool, 0.4f);
        if (t < plunge + 120.f) {
            float cover = easeIn(u);
            cv.disc(PointF(A.x, feetA.y - sc.halfA * cover), 11.f * k, sc.halfA * cover + 2.f * k, 0.f, water,
                    0.55f * bump(clamp01(t / (plunge + 120.f))));
        }
        burst(cv, Mat::Water_, fx.color, PointF(feetA.x, feetA.y - 2.f * k), fx.seed + 1u, t - plunge * 0.6f, 8, 480.f, 0.1f, 2.f, 0.9f, feetA.y);
    }
    // trilha de bolhas por baixo do chão
    float b0 = t - plunge;
    if (b0 >= 0.f) {
        float head = clamp01(b0 / travel);
        for (int i = 0; i < 9; ++i) {
            float ui = (i + 0.5f) / 9.f;
            if (ui > head) continue;
            float age = (head - ui) * travel;
            float al = clamp01(1.f - age / 380.f);
            PointF g = lerp(feetA, feetB, ui);
            PointF p(g.x + srnd(fx.seed, i, 3) * 3.f * k, g.y - age * 0.02f * k);
            cv.ring(p, (1.6f + 1.4f * rnd(fx.seed, i, 4)) * k, 1.f * k, water, 0.8f * al, 1.f, 0.f, 0.f, false);
            cv.glow(PointF(p.x - 0.6f * k, p.y - 0.6f * k), 0.8f * k, WHITE, al);
            cv.shade(g, 4.f * k, 1.6f * k, deep, 0.3f * al);
        }
    }
    // gêiser sob o alvo
    float a = t - plunge - travel;
    if (a >= 0.f) {
        float rise = easeOut(clamp01(a / 160.f));
        float hold = clamp01(1.f - (a - 300.f) / 260.f);
        float topY = feetB.y - (sc.halfB * 2.f + 26.f * k) * rise;
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 6; ++j) {
            float u = j / 6.f;
            float wob = std::sin(a * 0.03f + u * 5.f) * 1.5f * k;
            pts.emplace_back(feetB.x + wob, feetB.y + (topY - feetB.y) * u);
            ws.push_back((15.f - 6.f * u) * k * hold);
        }
        if (hold > 0.f) {
            softStrip(cv, pts, ws, deep, 0.55f * hold);
            for (auto& w : ws) w *= 0.55f;
            softStrip(cv, pts, ws, water, 0.75f * hold);
            for (int i = 0; i < 6; ++i) {
                float ph = std::fmod(a / 220.f + i / 6.f, 1.f);
                PointF p(feetB.x + srnd(fx.seed, i, 6) * 4.f * k, feetB.y + (topY - feetB.y) * ph);
                cv.line(PointF(p.x, p.y + 4.f * k), p, 1.8f * k, foam, 0.7f * hold * bump(ph));
            }
            cv.cloud(PointF(feetB.x, topY), 9.f * k * rise, a * 0.004f, 0, foam, 0.7f * hold, false);
            cv.cloud(PointF(feetB.x, topY + 2.f * k), 6.f * k * rise, -a * 0.005f, 1, water, 0.6f * hold, false);
        }
        if (a < 80.f) cv.glow(feetB, 24.f * k, water, 0.6f * (1.f - a / 80.f));
        groundMark(cv, Mat::Water_, feetB, 16.f * k, clamp01(a / 100.f) * fadeOut, fx.seed);
        cv.ring(feetB, (8.f + 22.f * easeOut(clamp01(a / 450.f))) * k, 2.6f * k, water, 0.7f * (1.f - clamp01(a / 450.f)), 0.45f);
        burst(cv, Mat::Water_, fx.color, PointF(feetB.x, topY), fx.seed + 11u, a - 200.f, 12, 650.f, 0.1f, 2.4f, 0.5f, feetB.y);
        cv.light(B, water, (int)(3.f * hold));
    }
}

// Flip Turn: quem usa avança girando dentro de um laço de água, bate no alvo e volta em arco deixando um rastro de
// espuma
void fxMv_flip_turn(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float go = 230.f, back = 280.f;
    const Color deep = rgb(30, 105, 210), water = rgb(80, 170, 245), foam = rgb(215, 240, 255);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);

    // ida: o centro anda até o alvo enquanto a cabeça do rastro gira em laço
    auto goAt = [&](float ms) {
        float u = clamp01(ms / go);
        PointF c = lerp(A, B, easeIn(u) * 0.9f);
        float ang = u * 2.f * PI * 1.25f - PI * 0.5f;
        return PointF(c.x + std::cos(ang) * 10.f * k, c.y + std::sin(ang) * 9.f * k);
    };
    // volta: arco por cima até quem usa
    auto backAt = [&](float ms) {
        float u = clamp01(ms / back);
        PointF c = lerp(B, A, easeOut(u));
        c.y -= std::sin(u * PI) * std::min(L * 0.35f, 26.f * k);
        return c;
    };
    if (t < go + 120.f) {
        float fade = clamp01(1.f - (t - go) / 120.f);
        float tt = std::min(t, go);
        auto pts = trailPath(goAt, tt, 10.f, 12);
        comet(cv, pts, 9.f * k, deep, water, foam, 0.95f * fade, false);
        cv.glow(goAt(tt), 6.f * k, water, 0.6f * fade);
        // círculo de água em volta de quem gira
        PointF c = lerp(A, B, easeIn(clamp01(tt / go)) * 0.9f);
        cv.ring(c, 11.f * k, 2.5f * k, water, 0.45f * fade, 0.95f, 0.06f, t * 0.03f);
    }
    float a = t - go;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.4f);
        if (a < 70.f) {
            cv.glow(hit, 20.f * k, water, 0.65f * (1.f - a / 70.f));
            cv.glow(hit, 7.f * k, foam, 1.f - a / 70.f);
        }
        cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.6f * k, water, 0.8f * (1.f - v), 0.6f);
        burst(cv, Mat::Water_, fx.color, hit, fx.seed + 4u, a, 10, 520.f, 0.11f, 2.f, 0.5f, feetB.y);
        groundMark(cv, Mat::Water_, feetB, 12.f * k, clamp01(a / 90.f) * clamp01((dur - t) / 250.f) * 0.7f, fx.seed);
        if (a < back + 160.f) {
            float fade = clamp01(1.f - (a - back) / 160.f);
            float aa = std::min(a, back);
            comet(cv, trailPath(backAt, aa, 12.f, 10), 7.f * k, deep, water, foam, 0.85f * fade, false);
            // espuma soltando do arco
            for (int i = 0; i < 5; ++i) {
                float ms = aa - i * 30.f;
                if (ms < 0.f) continue;
                PointF p = backAt(ms);
                piece(cv, Mat::Water_, PointF(p.x, p.y + i * 2.f * k), 1.5f * k, PI * 0.5f, fade * (1.f - i / 5.f), 1.f, fx.color, fx.seed, i);
            }
        }
        cv.light(hit, water, (int)(3.f * (1.f - v)));
    }
}

// Jet Punch: um soco envolto num jato d'água dispara em linha reta, rápido como um projétil, e atravessa o alvo em
// respingos
void fxMv_jet_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float fly = 120.f;
    const Color deep = rgb(25, 100, 215), water = rgb(80, 175, 250), foam = rgb(215, 242, 255);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);

    auto at = [&](float ms) { return lerp(A, B, easeOut(clamp01(ms / fly)) * 0.85f); };
    if (t < fly + 140.f) {
        float fade = clamp01(1.f - (t - fly) / 140.f);
        float tt = std::min(t, fly);
        PointF p = at(tt);
        // jato saindo de trás do punho
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 6; ++j) {
            float u = j / 6.f;
            pts.push_back(lerp(p, A, u));
            ws.push_back((11.f - 7.f * u) * k);
        }
        softStrip(cv, pts, ws, deep, 0.45f * fade);
        for (auto& w : ws) w *= 0.5f;
        softStrip(cv, pts, ws, water, 0.7f * fade);
        // linhas de velocidade
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 1) * 9.f * k;
            PointF a0(p.x + perp.x * lane - dir.x * 4.f * k, p.y + perp.y * lane - dir.y * 4.f * k);
            PointF b0(a0.x - dir.x * (14.f + 14.f * rnd(fx.seed, i, 2)) * k, a0.y - dir.y * (14.f + 14.f * rnd(fx.seed, i, 2)) * k);
            cv.taper({ a0, b0 }, 2.6f * k, 0.4f * k, foam, 0.8f * fade, false);
        }
        // punho: bola de água achatada na frente com brilho
        cv.disc(p, 7.5f * k, 6.f * k, ang, deep, 0.9f * fade);
        cv.disc(p, 6.f * k, 4.8f * k, ang, water, 0.9f * fade);
        cv.glow(PointF(p.x + dir.x * 2.f * k, p.y + dir.y * 2.f * k - 2.f * k), 2.5f * k, WHITE, 0.9f * fade);
        cv.light(p, water, 2);
    }
    float a = t - fly;
    if (a >= 0.f) {
        float v = clamp01(a / 380.f);
        PointF hit = at(fly);
        if (a < 60.f) {
            cv.glow(hit, 22.f * k, water, 0.7f * (1.f - a / 60.f));
            cv.glow(hit, 7.f * k, foam, 1.f - a / 60.f);
        }
        // anel de choque deitado na direção do soco
        cv.ring(hit, (4.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, foam, 0.8f * (1.f - v), 0.5f);
        cv.ring(hit, (3.f + 14.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, deep, 0.6f * (1.f - v), 0.5f);
        // respingos atravessando o alvo para a frente
        for (int i = 0; i < 9; ++i) {
            float spread = srnd(fx.seed, i, 3) * 0.6f;
            float cs = std::cos(spread), sn = std::sin(spread);
            PointF dd(dir.x * cs - dir.y * sn, dir.x * sn + dir.y * cs);
            float dist = (8.f + 26.f * easeOut(v)) * k * (0.6f + 0.4f * rnd(fx.seed, i, 4));
            PointF p(hit.x + dd.x * dist, hit.y + dd.y * dist + v * v * 10.f * k);
            piece(cv, Mat::Water_, p, 1.7f * k, std::atan2(dd.y, dd.x), 1.f - v, 1.f - v, fx.color, fx.seed, i, 2.2f);
        }
        groundMark(cv, Mat::Water_, feetB, 11.f * k, clamp01(a / 90.f) * clamp01((dur - t) / 220.f) * 0.7f, fx.seed);
        cv.light(hit, water, (int)(3.f * (1.f - v)));
    }
}

// Life Dew: gotas de orvalho caem do alto sobre quem usa, cintilam ao tocar e uma névoa verde-azulada de cura sobe
// pelo corpo
void fxMv_life_dew(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 200.f) * clamp01((dur - t) / 350.f);
    const Color dew = rgb(110, 215, 235), heal = rgb(110, 230, 170), deep = rgb(30, 130, 170);

    sv.groundLight(feetA, 20.f * k, heal, 0.5f * env);
    sv.ring(feetA, (12.f + 2.f * std::sin(t * 0.008f)) * k, 2.5f * k, dew, 0.55f * env, 0.45f);
    sv.glow(A, (sc.halfA + 10.f * k), heal, 0.25f * env);
    // gotas caindo de cima e cintilando ao tocar
    for (int i = 0; i < 8; ++i) {
        float start = i * 90.f + rnd(fx.seed, i, 1) * 60.f;
        float a = t - start;
        if (a < 0.f || a > 600.f) continue;
        float fallT = 320.f;
        PointF land(A.x + srnd(fx.seed, i, 2) * 10.f * k, A.y + srnd(fx.seed, i, 3) * sc.halfA * 0.6f);
        if (a < fallT) {
            float u = easeIn(a / fallT);
            PointF p(land.x, land.y - (1.f - u) * (sc.halfA + 30.f * k));
            sv.disc(p, 2.4f * k, 3.4f * k, 0.f, deep, 0.9f);
            sv.disc(PointF(p.x, p.y + 0.4f * k), 1.9f * k, 2.8f * k, 0.f, dew, 0.95f);
            sv.glow(PointF(p.x - 0.7f * k, p.y - 0.5f * k), 1.f * k, WHITE, 0.9f);
            sv.line(PointF(p.x, p.y - 6.f * k * u), p, 1.4f * k, dew, 0.4f * u);
        } else {
            float h = (a - fallT) / (600.f - fallT);
            sv.glow(land, (3.f + 7.f * h) * k, heal, 0.8f * (1.f - h));
            sv.ring(land, (2.f + 7.f * easeOut(h)) * k, 1.4f * k, dew, 0.7f * (1.f - h), 0.6f);
            // brilho em cruz
            float s = 6.f * k * bump(h);
            sv.line(PointF(land.x - s, land.y), PointF(land.x + s, land.y), 1.4f * k, WHITE, 0.8f * (1.f - h));
            sv.line(PointF(land.x, land.y - s), PointF(land.x, land.y + s), 1.4f * k, heal, 0.8f * (1.f - h));
        }
    }
    // névoa e pontinhos de cura subindo
    for (int i = 0; i < 10; ++i) {
        float ph = std::fmod(t / 900.f + rnd(fx.seed, i, 5), 1.f);
        PointF p(A.x + srnd(fx.seed, i, 6) * 11.f * k + std::sin(t * 0.006f + i) * 2.f * k,
                 feetA.y - ph * (sc.halfA * 2.f + 12.f * k));
        sv.glow(p, 2.2f * k, i % 2 ? heal : dew, 0.85f * bump(ph) * env);
        if (i < 4) sv.cloud(p, 6.f * k, ph * 2.f + i, i, heal, 0.18f * bump(ph) * env, true);
    }
    sv.light(A, heal, (int)(3.f * env));
}

// Liquidation: quem usa avança envolto numa lâmina de água e explode contra o alvo num leque de estilhaços líquidos
void fxMv_liquidation(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float dash = 170.f;
    const Color deep = rgb(20, 85, 195), water = rgb(70, 165, 245), foam = rgb(210, 240, 255);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);

    if (t < dash + 120.f) {
        float fade = clamp01(1.f - (t - dash) / 120.f);
        float u = easeIn(clamp01(t / dash));
        PointF front = lerp(A, B, u * 0.8f);
        // casulo d'água alongado na direção do avanço
        cv.disc(front, 14.f * k, 10.f * k, ang, deep, 0.45f * fade);
        cv.disc(front, 11.f * k, 8.f * k, ang, water, 0.4f * fade);
        // lâmina na frente: arco de borda afiada
        std::vector<PointF> arc;
        for (int j = 0; j <= 8; ++j) {
            float aa = ang - 1.1f + 2.2f * j / 8.f;
            arc.emplace_back(front.x + std::cos(aa) * 13.f * k, front.y + std::sin(aa) * 11.f * k);
        }
        cv.polyline(arc, 3.f * k, deep, 0.8f * fade, false);
        cv.polyline(arc, 1.6f * k, foam, 0.9f * fade);
        // água escorrendo para trás
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 5; ++j) {
            pts.push_back(lerp(front, A, j / 5.f));
            ws.push_back((14.f - 9.f * j / 5.f) * k);
        }
        softStrip(cv, pts, ws, water, 0.35f * fade);
    }
    float a = t - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.35f);
        if (a < 70.f) {
            cv.glow(hit, 28.f * k, water, 0.7f * (1.f - a / 70.f));
            cv.glow(hit, 9.f * k, foam, 1.f - a / 70.f);
        }
        // leque de estilhaços d'água saindo do choque (mais para a frente)
        for (int i = 0; i < 14; ++i) {
            float off = srnd(fx.seed, i, 1) * 1.4f;
            float aa = ang + off;
            float spd = (0.7f + 0.5f * rnd(fx.seed, i, 2)) * (1.f - std::fabs(off) * 0.3f);
            float dist = (6.f + 34.f * easeOut(v)) * k * spd;
            PointF p(hit.x + std::cos(aa) * dist, hit.y + std::sin(aa) * dist * 0.8f - 10.f * k * bump(v) + v * v * 14.f * k);
            PointF tail(p.x - std::cos(aa) * 7.f * k * (1.f - v), p.y - std::sin(aa) * 6.f * k * (1.f - v));
            cv.taper({ p, tail }, 3.2f * k, 0.6f * k, deep, 0.9f * (1.f - v), false);
            cv.taper({ p, tail }, 1.8f * k, 0.3f * k, foam, 0.9f * (1.f - v));
        }
        // parede de respingo em pé no ponto do choque
        for (int i = 0; i < 6; ++i) {
            float lane = (i - 2.5f) * 3.f * k;
            PointF base(hit.x + perp.x * lane, feetB.y - 1.f * k);
            float h = (12.f + 8.f * rnd(fx.seed, i, 3)) * k * bump(clamp01(a / 420.f));
            cv.taper({ PointF(base.x + dir.x * 4.f * k, base.y - h), base }, 4.5f * k, 1.5f * k, water, 0.75f, false);
        }
        cv.ring(hit, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, foam, 0.75f * (1.f - v), 0.55f);
        burst(cv, Mat::Water_, fx.color, hit, fx.seed + 6u, a, 10, 600.f, 0.11f, 2.2f, 0.55f, feetB.y);
        groundMark(cv, Mat::Water_, feetB, 16.f * k, clamp01(a / 100.f) * clamp01((dur - t) / 250.f) * 0.8f, fx.seed);
        cv.light(hit, water, (int)(4.f * (1.f - v)));
    }
}

// Muddy Water: uma onda de lama marrom avança em cone, com crista espumosa bege, torrões voando e o chão ficando
// enlameado por onde passa
void fxMv_muddy_water(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF from = sc.from, to = sc.end;
    const float dur = (float)fx.duration;
    PointF d(to.x - from.x, to.y - from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = dur - 450.f;
    const float u = clamp01(t / travel);
    const float fadeOut = clamp01((dur - t) / 350.f);
    const Color mud = rgb(120, 84, 48), mudDark = rgb(72, 48, 26), crest = rgb(196, 170, 128);
    const float headD = L * easeOut(u);
    const PointF head(from.x + dir.x * headD, from.y + dir.y * headD);
    const float halfW = (0.18f + 0.32f * easeOut(u)) * L;

    // chão enlameado atrás da onda
    for (int i = 0; i < 6; ++i) {
        float ui = (i + 0.5f) / 6.f;
        if (ui * L > headD) continue;
        PointF g(from.x + dir.x * ui * L, from.y + dir.y * ui * L + 6.f * k);
        float w = (0.18f + 0.32f * ui) * L;
        cv.shade(g, w * 0.9f, w * 0.45f, mudDark, 0.3f * fadeOut);
    }
    // corpo da onda: nuvens de lama na frente, em arco
    for (int i = 0; i < 11; ++i) {
        float s = (i / 10.f) * 2.f - 1.f;
        float back = s * s * 0.25f * halfW;
        PointF p(head.x + perp.x * s * halfW - dir.x * back, head.y + perp.y * s * halfW - dir.y * back);
        float rr = (10.f + 4.f * rnd(fx.seed, i, 1)) * k;
        float rise = std::sin(t * 0.02f + i) * 2.f * k;
        cv.cloud(PointF(p.x, p.y - 4.f * k + rise), rr, t * 0.002f + i, i, mudDark, 0.75f * fadeOut, false);
        cv.cloud(PointF(p.x, p.y - 7.f * k + rise), rr * 0.8f, -t * 0.002f + i, i + 1, mud, 0.8f * fadeOut, false);
        // crista espumosa
        cv.disc(PointF(p.x, p.y - 12.f * k + rise), 4.f * k, 2.2f * k, 0.f, crest, 0.85f * fadeOut);
        cv.glow(PointF(p.x - 1.f * k, p.y - 13.f * k + rise), 1.5f * k, rgb(240, 225, 190), 0.6f * fadeOut);
    }
    // torrões de lama voando para a frente e caindo
    for (int i = 0; i < 10; ++i) {
        float ph = std::fmod(t / 380.f + rnd(fx.seed, i, 2), 1.f);
        float s = srnd(fx.seed, i, 3);
        PointF base(head.x + perp.x * s * halfW, head.y + perp.y * s * halfW);
        PointF p(base.x + dir.x * ph * 10.f * k, base.y + dir.y * ph * 10.f * k - std::sin(ph * PI) * 14.f * k);
        cv.disc(p, 2.6f * k, 2.2f * k, ph * 4.f, mudDark, fadeOut * (1.f - ph));
        cv.disc(PointF(p.x - 0.5f * k, p.y - 0.5f * k), 1.6f * k, 1.4f * k, 0.f, mud, fadeOut * (1.f - ph));
    }
    // respingos marrons ao bater no fim
    if (u >= 1.f) {
        float a = t - travel;
        for (int i = 0; i < 5; ++i) {
            float s = (i / 4.f) * 2.f - 1.f;
            PointF c(head.x + perp.x * s * halfW, head.y + perp.y * s * halfW);
            cv.sparks(c, fx.seed + 30u + i, 4, a, 380.f, 0.1f, mud, 0.8f);
        }
    }
}

// Octazooka: uma bola de tinta escura é disparada em arco, estoura no alvo numa nuvem negra que cega e respinga
// manchas no chão
void fxMv_octazooka(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(200.f, L / k * 2.f);
    const float arcH = std::min(L * 0.18f, 24.f * k);
    const Color ink = rgb(32, 26, 48), inkSheen = rgb(95, 75, 140), water = rgb(70, 150, 230);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arcH;
        return p;
    };
    // tiro: recuo com bolha d'água na boca
    if (t < 120.f) cv.glow(A, 10.f * k, water, 0.6f * (1.f - t / 120.f));
    if (t < travel) {
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 8), 7.f * k, ink, inkSheen, rgb(60, 50, 90), 0.75f, false);
        cv.disc(p, 6.f * k, 5.5f * k, t * 0.01f, ink, 1.f);
        cv.disc(PointF(p.x - 1.f * k, p.y - 1.f * k), 4.f * k, 3.5f * k, 0.f, inkSheen, 0.5f);
        cv.glow(PointF(p.x - 2.f * k, p.y - 2.f * k), 1.6f * k, WHITE, 0.9f);
        // gotinhas de tinta escorrendo do trajeto
        for (int i = 0; i < 4; ++i) {
            float ms = t - i * 40.f - 20.f;
            if (ms < 0.f) continue;
            PointF q = at(ms);
            q.y += (t - ms) * 0.03f * k;
            cv.disc(q, 1.4f * k, 1.8f * k, 0.f, ink, 0.8f * (1.f - i / 4.f));
        }
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 650.f);
    float fadeOut = clamp01((dur - t) / 300.f);
    if (a < 60.f) cv.glow(B, 18.f * k, inkSheen, 0.6f * (1.f - a / 60.f));
    // manchas de tinta no chão
    for (int i = 0; i < 6; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float dist = (5.f + 14.f * rnd(fx.seed, i, 2)) * k;
        PointF p(feetB.x + std::cos(ang) * dist, feetB.y + std::sin(ang) * dist * 0.45f);
        float s = (2.5f + 3.f * rnd(fx.seed, i, 3)) * k * easeOut(clamp01(a / 160.f));
        cv.disc(p, s, s * 0.5f, 0.f, ink, 0.75f * fadeOut);
    }
    // nuvem de tinta abrindo em volta do alvo
    for (int i = 0; i < 9; ++i) {
        float ang = i / 9.f * 2.f * PI + rnd(fx.seed, i, 4);
        float dist = (3.f + 14.f * easeOut(v)) * k * (0.6f + 0.4f * rnd(fx.seed, i, 5));
        PointF p(B.x + std::cos(ang) * dist, B.y + std::sin(ang) * dist * 0.75f - v * 4.f * k);
        cv.cloud(p, (6.f + 9.f * easeOut(v)) * k, ang + v, i, ink, 0.8f * (1.f - easeIn(v)), false);
    }
    cv.cloud(B, (8.f + 6.f * v) * k, v * 2.f, 1, inkSheen, 0.3f * (1.f - v), false);
    burst(cv, Mat::Dark, fx.color, B, fx.seed + 8u, a, 10, 520.f, 0.12f, 1.8f, 0.5f, feetB.y);
}

// Origin Pulse: uma esfera azul-cobalto se condensa em quem usa e libera pulsos de luz concêntricos com feixes
// radiais que varrem toda a área
void fxMv_origin_pulse(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float charge = 450.f;
    const Color cobalt = rgb(30, 80, 230), bright = rgb(110, 190, 255), core = rgb(220, 240, 255);
    const float fadeOut = clamp01((dur - t) / 400.f);

    // carga: partículas convergindo para a esfera
    if (t < charge + 100.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 100.f);
        for (int i = 0; i < 12; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI + u;
            float ph = std::fmod(u * 2.f + rnd(fx.seed, i, 2), 1.f);
            float dist = (1.f - ph) * 34.f * k;
            PointF p(A.x + std::cos(ang) * dist, A.y + std::sin(ang) * dist * 0.8f);
            PointF q(A.x + std::cos(ang) * (dist + 7.f * k), A.y + std::sin(ang) * (dist + 7.f * k) * 0.8f);
            cv.taper({ p, q }, 2.6f * k, 0.4f * k, bright, 0.8f * ph * fade);
        }
        cv.glow(A, (6.f + 14.f * u) * k, cobalt, 0.7f * fade);
        cv.glow(A, (3.f + 6.f * u) * k, core, 0.9f * fade);
        cv.ring(A, (4.f + 8.f * u) * k, 2.5f * k, bright, 0.6f * fade, 1.f, 0.08f, t * 0.02f);
        cv.light(A, cobalt, (int)(2.f + 3.f * u));
    }
    float a = t - charge;
    if (a < 0.f) return;
    cv.groundLight(feetA, R * 0.9f, cobalt, 0.35f * fadeOut);
    // pulsos concêntricos deitados no chão
    for (int p = 0; p < 3; ++p) {
        float ap = a - p * 160.f;
        if (ap < 0.f) continue;
        float v = clamp01(ap / 600.f);
        float rr = (8.f * k) + (R - 8.f * k) * easeOut(v);
        cv.ring(feetA, rr, (5.f - 3.f * v) * k, cobalt, 0.75f * (1.f - v), 0.5f);
        cv.ring(feetA, rr, (2.5f - 1.5f * v) * k, core, 0.9f * (1.f - v), 0.5f);
        cv.ring(A, rr * 0.6f, 2.5f * k, bright, 0.5f * (1.f - v), 0.85f, 0.04f, ap * 0.01f);
    }
    // feixes radiais girando devagar
    float beamA = bump(clamp01(a / 700.f));
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + a * 0.0008f;
        float len = R * (0.4f + 0.6f * easeOut(clamp01(a / 300.f)));
        PointF tip(A.x + std::cos(ang) * len, A.y + std::sin(ang) * len * 0.55f);
        cv.taper({ A, tip }, 7.f * k, 1.f * k, cobalt, 0.7f * beamA);
        cv.taper({ A, tip }, 3.f * k, 0.5f * k, core, 0.85f * beamA);
    }
    // esfera central estourando
    if (a < 90.f) cv.glow(A, R * 0.6f, bright, 0.55f * (1.f - a / 90.f));
    cv.glow(A, 10.f * k * fadeOut, cobalt, 0.7f * fadeOut);
    cv.glow(A, 4.f * k * fadeOut, core, 0.9f * fadeOut);
    // gotas de energia espalhadas pela área
    for (int i = 0; i < 10; ++i) {
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float dist = R * (0.3f + 0.7f * rnd(fx.seed, i, 4));
        float ph = clamp01((a - dist / R * 400.f) / 500.f);
        if (ph <= 0.f) continue;
        PointF p(feetA.x + std::cos(ang) * dist, feetA.y + std::sin(ang) * dist * 0.5f - ph * 14.f * k);
        cv.glow(p, 3.f * k, bright, 0.9f * bump(ph));
        cv.glow(p, 1.2f * k, core, bump(ph));
    }
    cv.light(A, cobalt, (int)(7.f * fadeOut));
}

// Razor Shell: duas lâminas de concha nacarada cortam o alvo em X, deixando rastros afiados e respingos d'água pelo
// corte
void fxMv_razor_shell(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float cut = 150.f;
    const Color pearl = rgb(214, 196, 232), edge = rgb(40, 120, 220), dark = rgb(70, 45, 100);
    const float fadeOut = clamp01((dur - t) / 250.f);

    for (int s = 0; s < 2; ++s) {
        float st = s * 150.f;
        float a = t - st;
        if (a < 0.f) continue;
        float u = easeOut(clamp01(a / cut));
        float fade = clamp01(1.f - (a - cut - 120.f) / 260.f);
        float sign = s == 0 ? 1.f : -1.f;
        // arco do corte: de cima de um lado até embaixo do outro
        auto arcPt = [&](float w) {
            float ang = -2.3f + w * 1.6f;
            float R = 18.f * k;
            PointF p(std::cos(ang) * R + 6.f * k, std::sin(ang) * R + 8.f * k);
            return PointF(B.x + p.x * sign, B.y + p.y);
        };
        std::vector<PointF> trail;
        for (int j = 0; j <= 9; ++j) {
            float w = u - j * 0.07f;
            if (w < 0.f) break;
            trail.push_back(arcPt(w));
        }
        if (trail.size() >= 2) {
            cv.taper(trail, 6.5f * k, 1.f * k, dark, 0.7f * fade, false);
            cv.taper(trail, 4.5f * k, 0.6f * k, edge, 0.9f * fade);
            cv.taper(trail, 2.f * k, 0.3f * k, pearl, 1.f * fade);
        }
        // a concha-lâmina na cabeça do corte
        if (a < cut + 60.f) {
            PointF h = arcPt(u);
            PointF h2 = arcPt(std::max(0.f, u - 0.03f));
            float ang = std::atan2(h.y - h2.y, h.x - h2.x);
            float al = clamp01(1.f - (a - cut) / 60.f);
            cv.disc(h, 7.f * k, 3.5f * k, ang, dark, al);
            cv.disc(h, 6.f * k, 2.6f * k, ang, pearl, al);
            cv.line(PointF(h.x - std::cos(ang) * 5.f * k, h.y - std::sin(ang) * 5.f * k),
                    PointF(h.x + std::cos(ang) * 5.f * k, h.y + std::sin(ang) * 5.f * k), 1.4f * k, edge, al);
        }
        // respingos voando pelo corte
        if (a > cut * 0.5f) {
            float h = a - cut * 0.5f;
            burst(cv, Mat::Water_, fx.color, arcPt(0.5f), fx.seed + 13u * s, h, 6, 450.f, 0.1f, 1.8f, 0.4f, feetB.y);
            if (h < 60.f) cv.glow(arcPt(0.5f), 14.f * k, edge, 0.5f * (1.f - h / 60.f));
        }
    }
    if (t > cut) {
        groundMark(cv, Mat::Water_, feetB, 10.f * k, clamp01((t - cut) / 120.f) * fadeOut * 0.6f, fx.seed);
        cv.light(B, edge, (int)(2.f * fadeOut));
    }
}

// Scald: jato de água fervente sai fumegando de quem usa até o alvo, com brilho alaranjado de calor e uma nuvem de
// vapor quente subindo (queimadura)
void fxMv_scald(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float reach = 160.f, stop = dur - 450.f;
    const float head = easeOut(clamp01(t / reach));
    const float tailU = clamp01((t - stop) / 200.f);
    const Color hot = rgb(255, 140, 70), water = rgb(110, 195, 250), deep = rgb(40, 120, 215), steam = rgb(226, 230, 236);
    const float fadeOut = clamp01((dur - t) / 300.f);

    // corpo do jato, ondulando
    if (tailU < 1.f) {
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 10; ++j) {
            float u = tailU + (head - tailU) * (j / 10.f);
            float wob = std::sin(u * 14.f - t * 0.03f) * 2.f * k * u;
            pts.emplace_back(A.x + d.x * u + perp.x * wob, A.y + d.y * u + perp.y * wob);
            ws.push_back((5.f + 5.f * u) * k);
        }
        softStrip(cv, pts, ws, hot, 0.3f);
        for (auto& w : ws) w *= 0.75f;
        softStrip(cv, pts, ws, deep, 0.55f);
        for (auto& w : ws) w *= 0.5f;
        softStrip(cv, pts, ws, water, 0.85f);
        // vapor saindo ao longo do jato
        for (int i = 0; i < 7; ++i) {
            float ph = std::fmod(t / 500.f + rnd(fx.seed, i, 1), 1.f);
            float u = tailU + (head - tailU) * rnd(fx.seed, i, 2);
            PointF p(A.x + d.x * u, A.y + d.y * u - ph * 14.f * k);
            cv.cloud(p, (3.f + 5.f * ph) * k, ph * 3.f + i, i, steam, 0.45f * bump(ph), false);
        }
        cv.light(lerp(A, B, head), hot, 2);
    }
    // alvo: chiado de vapor e brasa de queimadura
    float a = t - reach;
    if (a >= 0.f) {
        float on = clamp01(1.f - (t - stop) / 400.f);
        cv.glow(B, 14.f * k, hot, 0.45f * on);
        cv.glow(B, 6.f * k, rgb(255, 220, 170), 0.5f * on);
        burst(cv, Mat::Water_, fx.color, B, fx.seed + 5u, std::fmod(a, 400.f), 6, 400.f, 0.09f, 1.6f, 0.6f, feetB.y);
        for (int i = 0; i < 8; ++i) {
            float ph = std::fmod(a / 700.f + i / 8.f, 1.f);
            PointF p(B.x + srnd(fx.seed, i, 3) * 10.f * k + std::sin(ph * 6.f + i) * 3.f * k, B.y - ph * (sc.halfB + 20.f * k));
            cv.cloud(p, (4.f + 9.f * ph) * k, ph * 2.f + i, i, steam, 0.6f * bump(ph) * fadeOut, false);
            cv.cloud(PointF(p.x, p.y + 1.f * k), (3.f + 6.f * ph) * k, ph + i, i + 1, rgb(150, 155, 165), 0.2f * bump(ph) * fadeOut, false);
        }
        groundMark(cv, Mat::Water_, feetB, 13.f * k, clamp01(a / 150.f) * fadeOut * 0.7f, fx.seed);
        cv.light(B, hot, (int)(3.f * on));
    }
}

// Sparkling Aria: bolhas grandes e cintilantes brotam de quem usa, sobem em espiral pela área balançando ao som do
// canto e estouram em brilhos; ondas sonoras suaves saem do centro
void fxMv_sparkling_aria(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float fadeOut = clamp01((dur - t) / 300.f);
    const Color bubble = rgb(110, 200, 250), rim = rgb(40, 120, 210), pink = rgb(255, 170, 220);

    // ondas do canto
    for (int w = 0; w < 4; ++w) {
        float ph = std::fmod(t / 700.f + w / 4.f, 1.f);
        if (t < w * 175.f) continue;
        cv.ring(A, (6.f + R * 0.7f * ph), 2.5f * k, w % 2 ? bubble : pink, 0.4f * (1.f - ph) * fadeOut, 0.7f, 0.05f, t * 0.01f);
    }
    // bolhas em espiral
    for (int i = 0; i < 14; ++i) {
        float start = i * 70.f;
        float life = 700.f + 300.f * rnd(fx.seed, i, 1);
        float a = t - start;
        if (a < 0.f || a > life + 160.f) continue;
        float u = clamp01(a / life);
        float ang = rnd(fx.seed, i, 2) * 2.f * PI + u * 2.f;
        float dist = R * (0.15f + 0.8f * easeOut(u)) * (0.6f + 0.4f * rnd(fx.seed, i, 3));
        PointF p(feetA.x + std::cos(ang) * dist + std::sin(a * 0.01f + i) * 2.f * k,
                 feetA.y + std::sin(ang) * dist * 0.5f - 6.f * k - u * 22.f * k);
        float r = (3.5f + 3.f * rnd(fx.seed, i, 4)) * k * (0.5f + 0.5f * easeOut(clamp01(a / 200.f)));
        if (a <= life) {
            cv.disc(p, r, r * (1.f + 0.06f * std::sin(a * 0.02f)), 0.f, bubble, 0.25f);
            cv.ring(p, r, 1.4f * k, rim, 0.75f, 1.f, 0.f, 0.f, false);
            cv.ring(p, r * 0.92f, 1.f * k, hue(u + i * 0.13f), 0.35f, 1.f);
            cv.glow(PointF(p.x - r * 0.35f, p.y - r * 0.4f), r * 0.3f, WHITE, 0.95f);
        } else {
            // estouro: brilho em cruz e gotinhas
            float h = (a - life) / 160.f;
            float s = r * (1.f + 1.5f * h);
            cv.line(PointF(p.x - s, p.y), PointF(p.x + s, p.y), 1.6f * k, pink, 0.9f * (1.f - h));
            cv.line(PointF(p.x, p.y - s), PointF(p.x, p.y + s), 1.6f * k, bubble, 0.9f * (1.f - h));
            cv.glow(p, r, WHITE, 0.7f * (1.f - h));
        }
    }
    cv.groundLight(feetA, R * 0.7f, bubble, 0.3f * fadeOut * clamp01(t / 200.f));
    cv.light(A, bubble, (int)(3.f * fadeOut));
}

// Surf: uma parede de água se ergue em anel em volta de quem usa e corre para fora, com crista de espuma quebrando e
// o chão encharcado
void fxMv_surf(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float fadeOut = clamp01((dur - t) / 350.f);
    const float u = clamp01(t / (dur - 300.f));
    const float r = 10.f * k + (R - 10.f * k) * easeOut(u);
    const float wallH = (6.f + 22.f * bump(std::min(1.f, u * 1.3f))) * k;
    const Color deep = rgb(25, 95, 200), water = rgb(65, 160, 240), foam = rgb(220, 242, 255);
    const float squash = 0.5f;

    groundMark(cv, Mat::Water_, feetA, r * 0.95f, 0.6f * fadeOut, fx.seed);
    // parede: faixas verticais em volta do anel (as de trás mais apagadas)
    const int N = 26;
    for (int i = 0; i < N; ++i) {
        float ang = i / (float)N * 2.f * PI;
        float sn = std::sin(ang);
        PointF base(feetA.x + std::cos(ang) * r, feetA.y + sn * r * squash);
        float h = wallH * (0.85f + 0.3f * std::sin(ang * 3.f + t * 0.01f));
        PointF top(base.x, base.y - h);
        float wseg = 2.f * PI * r / N * 1.5f;
        float frontness = 0.55f + 0.45f * sn;
        cv.line(base, top, wseg, deep, 0.55f * frontness * fadeOut, false);
        cv.line(PointF(base.x, base.y - h * 0.15f), top, wseg * 0.6f, water, 0.5f * frontness * fadeOut, false);
    }
    // crista de espuma ondulada
    std::vector<PointF> crest;
    for (int i = 0; i <= 32; ++i) {
        float ang = i / 32.f * 2.f * PI;
        float h = wallH * (0.85f + 0.3f * std::sin(ang * 3.f + t * 0.01f));
        crest.emplace_back(feetA.x + std::cos(ang) * r, feetA.y + std::sin(ang) * r * squash - h);
    }
    cv.polyline(crest, 4.5f * k, deep, 0.5f * fadeOut, false);
    cv.polyline(crest, 2.8f * k, foam, 0.85f * fadeOut, false);
    // borrifo saindo da crista
    for (int i = 0; i < 10; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float ph = std::fmod(t / 300.f + rnd(fx.seed, i, 2), 1.f);
        PointF p(feetA.x + std::cos(ang) * (r + ph * 8.f * k), feetA.y + std::sin(ang) * (r + ph * 8.f * k) * squash - wallH - std::sin(ph * PI) * 8.f * k);
        piece(cv, Mat::Water_, p, 1.6f * k, 0.f, (1.f - ph) * fadeOut, 1.f, fx.color, fx.seed, i);
    }
    cv.light(feetA, water, (int)(3.f * fadeOut));
}

// Water Pledge: um círculo de luz azul se acende no chão do alvo e três colunas de água irrompem em sequência em volta
// dele, deixando um leve arco-íris na névoa
void fxMv_water_pledge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float charge = 380.f;
    const float fadeOut = clamp01((dur - t) / 320.f);
    const Color deep = rgb(25, 95, 205), water = rgb(70, 165, 245), foam = rgb(215, 240, 255);

    // círculo no chão carregando
    float cu = clamp01(t / charge);
    cv.groundLight(feetB, 22.f * k, water, 0.5f * cu * fadeOut);
    cv.ring(feetB, 20.f * k, 2.6f * k, deep, 0.7f * cu * fadeOut, 0.45f, 0.f, 0.f, false);
    cv.ring(feetB, 20.f * k * (1.f - 0.15f * cu), 1.6f * k, foam, 0.8f * cu * fadeOut, 0.45f);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + t * 0.002f;
        PointF p(feetB.x + std::cos(ang) * 20.f * k, feetB.y + std::sin(ang) * 9.f * k);
        cv.glow(p, 2.5f * k, water, 0.8f * cu * fadeOut);
    }
    // colunas
    for (int c = 0; c < 3; ++c) {
        float a = t - charge - c * 140.f;
        if (a < 0.f) continue;
        float ang = c / 3.f * 2.f * PI + rnd(fx.seed, c, 1);
        PointF base(feetB.x + std::cos(ang) * (c == 0 ? 0.f : 12.f * k), feetB.y + std::sin(ang) * (c == 0 ? 0.f : 5.f * k));
        float rise = easeOut(clamp01(a / 150.f));
        float hold = clamp01(1.f - (a - 350.f) / 250.f);
        if (hold <= 0.f) continue;
        float H = (c == 0 ? sc.halfB * 2.f + 30.f * k : 30.f * k) * rise;
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 5; ++j) {
            float u = j / 5.f;
            pts.emplace_back(base.x + std::sin(a * 0.04f + u * 4.f + c) * 1.2f * k, base.y - H * u);
            ws.push_back((c == 0 ? 13.f : 9.f) * k * (1.f - 0.35f * u) * hold);
        }
        softStrip(cv, pts, ws, deep, 0.6f * hold);
        for (auto& w : ws) w *= 0.5f;
        softStrip(cv, pts, ws, water, 0.8f * hold);
        cv.cloud(PointF(base.x, base.y - H), (c == 0 ? 8.f : 6.f) * k * rise, a * 0.005f, c, foam, 0.75f * hold, false);
        cv.cloud(PointF(base.x, base.y - 2.f * k), 7.f * k, -a * 0.004f, c + 1, foam, 0.5f * hold, false);
        if (a < 70.f) cv.glow(base, 18.f * k, water, 0.6f * (1.f - a / 70.f));
        burst(cv, Mat::Water_, fx.color, PointF(base.x, base.y - H), fx.seed + 20u * c, a - 150.f, 6, 550.f, 0.08f, 2.f, 0.3f, feetB.y);
    }
    float a0 = t - charge;
    if (a0 > 0.f) {
        groundMark(cv, Mat::Water_, feetB, 18.f * k, clamp01(a0 / 120.f) * fadeOut, fx.seed);
        // arco-íris fraco na névoa
        float rb = clamp01((a0 - 300.f) / 300.f) * fadeOut;
        for (int b = 0; b < 3; ++b) {
            std::vector<PointF> arc;
            float rr = (24.f - b * 2.5f) * k;
            for (int j = 0; j <= 10; ++j) {
                float aa = PI + PI * j / 10.f;
                arc.emplace_back(B.x + std::cos(aa) * rr, B.y + std::sin(aa) * rr * 0.8f);
            }
            cv.polyline(arc, 2.2f * k, hue(b * 0.18f), 0.3f * rb);
        }
        cv.light(B, water, (int)(4.f * fadeOut));
    }
}

// Water Pulse: uma esfera d'água vibra na frente de quem usa e dispara anéis de pressão em sequência pela linha,
// que estouram no fim em respingos e ondulações (lentidão)
void fxMv_water_pulse(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF from = sc.from, to = sc.end;
    const float dur = (float)fx.duration;
    PointF d(to.x - from.x, to.y - from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float fadeOut = clamp01((dur - t) / 250.f);
    const float travel = 380.f;
    const Color deep = rgb(25, 100, 215), water = rgb(80, 175, 250), foam = rgb(215, 242, 255);

    // anel oval de frente para a direção do golpe
    auto oval = [&](const PointF& c, float rx, float ry, float w, const Color& col, float al) {
        std::vector<PointF> pts;
        for (int j = 0; j <= 18; ++j) {
            float aa = j / 18.f * 2.f * PI;
            float x = std::cos(aa) * rx, y = std::sin(aa) * ry;
            pts.emplace_back(c.x + dir.x * x + perp.x * y, c.y + dir.y * x + perp.y * y);
        }
        cv.polyline(pts, w, col, al, false);
    };
    // esfera vibrando na saída
    float orb = clamp01(t / 120.f) * clamp01(1.f - (t - 500.f) / 200.f);
    float vib = 1.f + 0.12f * std::sin(t * 0.08f);
    cv.disc(from, 7.f * k * vib, 7.f * k / vib, 0.f, deep, 0.8f * orb);
    cv.disc(from, 5.5f * k * vib, 5.5f * k / vib, 0.f, water, 0.85f * orb);
    cv.glow(PointF(from.x - 2.f * k, from.y - 2.f * k), 2.f * k, WHITE, orb);
    cv.light(from, water, (int)(2.f * orb));
    // anéis viajando
    for (int i = 0; i < 4; ++i) {
        float a = t - 80.f - i * 110.f;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        PointF c(from.x + dir.x * L * easeOut(u), from.y + dir.y * L * easeOut(u));
        float ry = (6.f + 8.f * u) * k;
        float al = clamp01(1.f - (u - 0.8f) / 0.2f);
        oval(c, ry * 0.35f, ry, 4.f * k, deep, 0.7f * al);
        oval(c, ry * 0.35f, ry, 2.4f * k, foam, 0.9f * al);
        cv.glow(c, ry * 0.6f, water, 0.3f * al);
        // gotinhas soltando do anel
        for (int j = 0; j < 2; ++j) {
            float off = srnd(fx.seed, i * 3 + j, 1) * ry;
            PointF p(c.x + perp.x * off, c.y + perp.y * off + u * 4.f * k);
            piece(cv, Mat::Water_, p, 1.3f * k, 0.f, 0.8f * al, 1.f, fx.color, fx.seed, i * 3 + j);
        }
    }
    // estouro no fim: ondulações no chão e respingos
    float a = t - 80.f - travel;
    if (a >= 0.f) {
        PointF g(to.x, to.y + 8.f * k);
        for (int i = 0; i < 3; ++i) {
            float ph = clamp01((a - i * 90.f) / 450.f);
            if (ph <= 0.f) continue;
            cv.ring(g, (4.f + 18.f * easeOut(ph)) * k, 2.5f * k, water, 0.7f * (1.f - ph) * fadeOut, 0.45f);
        }
        if (a < 60.f) cv.glow(to, 18.f * k, water, 0.6f * (1.f - a / 60.f));
        burst(cv, Mat::Water_, fx.color, to, fx.seed + 3u, a, 10, 500.f, 0.1f, 2.f, 0.6f, g.y);
        groundMark(cv, Mat::Water_, g, 12.f * k, clamp01(a / 100.f) * fadeOut * 0.7f, fx.seed);
    }
}

// Water Shuriken: três estrelas d'água de quatro pontas giram rápido e são lançadas uma atrás da outra, cortando o
// alvo com respingos
void fxMv_water_shuriken(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float fly = std::max(160.f, L / k * 1.1f);
    const float dur = (float)fx.duration;
    const Color deep = rgb(20, 90, 200), water = rgb(90, 185, 255), foam = rgb(220, 245, 255);

    for (int s = 0; s < 3; ++s) {
        float a = t - s * 120.f;
        if (a < 0.f) continue;
        float curve = (s - 1) * 10.f * k;
        PointF target(B.x + perp.x * (s - 1) * 4.f * k, B.y + perp.y * (s - 1) * 4.f * k);
        auto at = [&](float ms) {
            float u = clamp01(ms / fly);
            PointF p = lerp(A, target, u);
            float bend = std::sin(u * PI) * curve;
            return PointF(p.x + perp.x * bend, p.y + perp.y * bend);
        };
        if (a < fly) {
            PointF p = at(a);
            float spin = a * 0.045f + s;
            cv.taper(trailPath(at, a, 12.f, 5), 5.f * k, 0.5f * k, water, 0.4f, false);
            for (int b = 0; b < 4; ++b) {
                float ang = spin + b * PI * 0.5f;
                PointF tip(p.x + std::cos(ang) * 8.f * k, p.y + std::sin(ang) * 8.f * k);
                // lâmina curva: o meio deslocado para trás do giro
                PointF mid(p.x + std::cos(ang - 0.35f) * 4.f * k, p.y + std::sin(ang - 0.35f) * 4.f * k);
                cv.taper({ p, mid, tip }, 4.6f * k, 0.6f * k, deep, 0.95f, false);
                cv.taper({ p, mid, tip }, 3.f * k, 0.4f * k, water, 0.95f);
            }
            cv.disc(p, 2.6f * k, 2.6f * k, 0.f, deep, 1.f);
            cv.glow(p, 1.6f * k, foam, 1.f);
            cv.light(p, water, 1);
            continue;
        }
        float h = a - fly;
        if (h > 520.f) continue;
        float v = h / 520.f;
        PointF hit = at(fly);
        if (h < 60.f) {
            cv.glow(hit, 16.f * k, water, 0.6f * (1.f - h / 60.f));
            // corte em X rápido
            float ss = 9.f * k;
            cv.line(PointF(hit.x - ss, hit.y - ss), PointF(hit.x + ss, hit.y + ss), 2.6f * k, foam, 1.f - h / 60.f);
            cv.line(PointF(hit.x + ss, hit.y - ss), PointF(hit.x - ss, hit.y + ss), 2.6f * k, water, 1.f - h / 60.f);
        }
        cv.ring(hit, (3.f + 12.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.3f * k, water, 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Water_, fx.color, hit, fx.seed + 7u * s, h, 6, 450.f, 0.1f, 1.6f, 0.5f, feetB.y);
    }
    if (t > fly) groundMark(cv, Mat::Water_, feetB, 11.f * k, clamp01((t - fly) / 150.f) * clamp01((dur - t) / 250.f) * 0.6f, fx.seed);
}

// Water Spout: um jorro d'água sobe de quem usa como um chafariz e despenca em arcos pesados sobre o cone à frente,
// cada um estourando em respingos no chão
void fxMv_water_spout(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF from = sc.from, to = sc.end;
    const float dur = (float)fx.duration;
    PointF d(to.x - from.x, to.y - from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float fadeOut = clamp01((dur - t) / 350.f);
    const Color deep = rgb(25, 95, 205), water = rgb(75, 170, 245), foam = rgb(215, 240, 255);
    const PointF topA(sc.Atop.x, sc.Atop.y);

    // chafariz subindo do topo de quem usa
    float spoutOn = clamp01(t / 150.f) * clamp01(1.f - (t - 900.f) / 250.f);
    const float H = 34.f * k;
    if (spoutOn > 0.f) {
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int j = 0; j <= 6; ++j) {
            float u = j / 6.f;
            pts.emplace_back(topA.x + std::sin(t * 0.02f + u * 4.f) * 1.5f * k, topA.y - H * u * spoutOn);
            ws.push_back((9.f + 5.f * u) * k);
        }
        softStrip(cv, pts, ws, deep, 0.55f * spoutOn);
        for (auto& w : ws) w *= 0.5f;
        softStrip(cv, pts, ws, water, 0.8f * spoutOn);
        cv.cloud(PointF(topA.x, topA.y - H * spoutOn), 10.f * k, t * 0.004f, 0, foam, 0.7f * spoutOn, false);
        cv.light(topA, water, 2);
    }
    // arcos caindo no cone
    const int N = 10;
    for (int i = 0; i < N; ++i) {
        float start = 200.f + i * 70.f;
        float fall = 380.f;
        float a = t - start;
        if (a < 0.f) continue;
        float ui = 0.25f + 0.75f * rnd(fx.seed, i, 1);
        float side = srnd(fx.seed, i, 2) * (0.15f + 0.4f * ui) * L;
        PointF land(from.x + dir.x * ui * L + perp.x * side, from.y + dir.y * ui * L + perp.y * side + 8.f * k);
        PointF src(topA.x, topA.y - H);
        auto at = [&](float ms) {
            float u = clamp01(ms / fall);
            PointF p = lerp(src, land, u);
            p.y -= std::sin(u * PI) * 18.f * k;
            return p;
        };
        if (a < fall) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 14.f, 6), 6.f * k, deep, water, foam, 0.8f, false);
            piece(cv, Mat::Water_, p, 3.f * k, 0.f, 1.f, 1.f, fx.color, fx.seed, i);
            continue;
        }
        float h = a - fall;
        if (h > 600.f) continue;
        float v = h / 600.f;
        if (h < 60.f) cv.glow(land, 14.f * k, water, 0.5f * (1.f - h / 60.f));
        cv.ring(land, (3.f + 14.f * easeOut(v)) * k, 2.5f * k, water, 0.7f * (1.f - v), 0.45f);
        // coroa de respingo
        for (int j = 0; j < 5; ++j) {
            float aa = -PI * 0.5f + (j - 2) * 0.45f;
            float hh = 10.f * k * bump(clamp01(h / 380.f));
            PointF tip(land.x + std::cos(aa) * hh, land.y + std::sin(aa) * hh);
            cv.taper({ tip, land }, 3.f * k, 1.f * k, water, 0.75f * (1.f - v), false);
        }
        groundMark(cv, Mat::Water_, land, 9.f * k, clamp01(h / 100.f) * fadeOut * 0.7f, fx.seed + i);
    }
}

// Waterfall: uma cachoeira despenca do alto sobre a área do alvo em vários jorros, com espuma batendo no chão,
// névoa subindo e água se espalhando
void fxMv_waterfall(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.8f;
    const float fadeOut = clamp01((dur - t) / 400.f);
    const float dropT = 220.f;
    const float topY = feetB.y - 4.f * sc.S;
    const Color deep = rgb(25, 95, 205), water = rgb(80, 175, 250), foam = rgb(220, 242, 255);
    const float flowEnd = dur - 450.f;

    float reach = easeIn(clamp01(t / dropT));
    float tailU = easeIn(clamp01((t - flowEnd) / 250.f));
    // jorros verticais
    const int N = 7;
    for (int i = 0; i < N; ++i) {
        float s = (i / (float)(N - 1)) * 2.f - 1.f;
        float x = feetB.x + s * R * 0.75f + srnd(fx.seed, i, 1) * 4.f * k;
        float gy = feetB.y + srnd(fx.seed, i, 2) * R * 0.25f;
        float y0 = topY + (gy - topY) * tailU;
        float y1 = topY + (gy - topY) * reach;
        if (y1 <= y0 + 1.f) continue;
        float w = (10.f + 5.f * rnd(fx.seed, i, 3)) * k;
        cv.line(PointF(x, y0), PointF(x, y1), w, deep, 0.55f, false);
        cv.line(PointF(x, y0), PointF(x, y1), w * 0.55f, water, 0.7f, false);
        // riscos claros correndo para baixo
        for (int j = 0; j < 3; ++j) {
            float ph = std::fmod(t / 260.f + j / 3.f + rnd(fx.seed, i, 4), 1.f);
            float yy = y0 + (y1 - y0) * ph;
            cv.line(PointF(x + srnd(fx.seed, i * 3 + j, 5) * w * 0.25f, yy - 8.f * k), PointF(x, yy), 2.5f * k, foam, 0.7f);
        }
        // espuma no pé do jorro
        if (reach >= 1.f && tailU < 1.f) {
            cv.cloud(PointF(x, gy - 3.f * k), (7.f + 2.f * std::sin(t * 0.02f + i)) * k, t * 0.003f + i, i, foam, 0.7f * (1.f - tailU), false);
            piece(cv, Mat::Water_, PointF(x + std::sin(t * 0.03f + i) * 6.f * k, gy - 6.f * k - std::fabs(std::sin(t * 0.02f + i)) * 10.f * k),
                  1.8f * k, 0.f, 0.8f * (1.f - tailU), 1.f, fx.color, fx.seed, i);
        }
    }
    float a = t - dropT;
    if (a >= 0.f) {
        if (a < 80.f) cv.glow(feetB, R, water, 0.5f * (1.f - a / 80.f));
        groundMark(cv, Mat::Water_, feetB, R, clamp01(a / 150.f) * fadeOut, fx.seed);
        for (int i = 0; i < 3; ++i) {
            float ph = std::fmod(a / 600.f + i / 3.f, 1.f);
            cv.ring(feetB, R * (0.4f + 0.7f * ph), 2.6f * k, water, 0.55f * (1.f - ph) * fadeOut, 0.45f);
        }
        // névoa
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(a / 900.f + i / 5.f, 1.f);
            PointF p(feetB.x + srnd(fx.seed, i, 7) * R, feetB.y - ph * 22.f * k);
            cv.cloud(p, (8.f + 8.f * ph) * k, ph + i, i, foam, 0.3f * bump(ph) * fadeOut, false);
        }
        cv.light(feetB, water, (int)(3.f * fadeOut));
    }
}

// Wave Crash: quem usa avança dentro de uma onda gigante que se curva por cima e quebra sobre o alvo numa explosão
// de espuma
void fxMv_wave_crash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float dur = (float)fx.duration;
    const float ride = 300.f;
    const Color deep = rgb(20, 85, 195), water = rgb(65, 160, 240), foam = rgb(220, 242, 255);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float sx = dir.x >= 0.f ? 1.f : -1.f;

    if (t < ride + 120.f) {
        float fade = clamp01(1.f - (t - ride) / 120.f);
        float u = easeIn(clamp01(t / ride));
        PointF g = lerp(feetA, feetB, u * 0.85f);
        float H = (18.f + 12.f * u) * k;
        // corpo da onda: massa d'água subindo atrás
        cv.disc(PointF(g.x - sx * 6.f * k, g.y - H * 0.4f), 14.f * k, H * 0.55f, 0.f, deep, 0.6f * fade);
        // crista curvando para a frente (curl[0] = ponta que quebra)
        std::vector<PointF> curl;
        std::vector<float> ws;
        for (int j = 10; j >= 0; --j) {
            float w = j / 10.f;
            float ang = PI * 0.5f + w * PI * 1.4f;
            float rr = H * (0.55f - 0.35f * w);
            curl.emplace_back(g.x + sx * (-std::cos(ang) * rr - 4.f * k), g.y - H * 0.55f - std::sin(ang) * rr * 0.9f);
            ws.push_back((12.f - 8.f * w) * k);
        }
        softStrip(cv, curl, ws, deep, 0.75f * fade);
        for (auto& w : ws) w *= 0.6f;
        softStrip(cv, curl, ws, water, 0.8f * fade);
        cv.polyline(curl, 2.5f * k, foam, 0.8f * fade, false);
        // espuma voando da crista
        for (int i = 0; i < 6; ++i) {
            float ph = std::fmod(t / 220.f + rnd(fx.seed, i, 1), 1.f);
            PointF p(curl[0].x + sx * ph * 10.f * k, curl[0].y - std::sin(ph * PI) * 8.f * k + ph * 8.f * k);
            piece(cv, Mat::Water_, p, 1.6f * k, 0.f, fade * (1.f - ph), 1.f, fx.color, fx.seed, i);
        }
        cv.shade(g, 16.f * k, 5.f * k, deep, 0.4f * fade);
    }
    float a = t - ride;
    if (a >= 0.f) {
        float v = clamp01(a / 650.f);
        if (a < 90.f) {
            cv.glow(B, 34.f * k, water, 0.7f * (1.f - a / 90.f));
            cv.glow(B, 12.f * k, foam, 1.f - a / 90.f);
        }
        // explosão de espuma
        for (int i = 0; i < 12; ++i) {
            float ang = i / 12.f * 2.f * PI;
            float dist = (6.f + 24.f * easeOut(v)) * k;
            PointF p(B.x + std::cos(ang) * dist, B.y + std::sin(ang) * dist * 0.7f - v * 6.f * k);
            cv.cloud(p, (7.f + 8.f * v) * k, ang + v, i, foam, 0.75f * (1.f - easeIn(v)), false);
            cv.cloud(PointF(p.x, p.y + 2.f * k), (5.f + 6.f * v) * k, ang - v, i + 1, water, 0.35f * (1.f - easeIn(v)), false);
        }
        cv.ring(feetB, (8.f + 32.f * easeOut(v)) * k, 3.2f * k * (1.f - v) + 0.6f * k, water, 0.8f * (1.f - v), 0.45f);
        cv.ring(feetB, (5.f + 22.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, deep, 0.6f * (1.f - v), 0.45f);
        burst(cv, Mat::Water_, fx.color, B, fx.seed + 2u, a, 16, 700.f, 0.13f, 2.6f, 0.7f, feetB.y);
        groundMark(cv, Mat::Water_, feetB, 22.f * k, clamp01(a / 100.f) * clamp01((dur - t) / 300.f), fx.seed);
        cv.light(B, water, (int)(5.f * (1.f - v)));
    }
}

// Whirlpool: um redemoinho se abre na área à frente, com braços d'água em espiral girando, centro escuro afundando e
// espuma rodando na borda (lentidão)
void fxMv_whirlpool(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF from = sc.from, to = sc.end;
    const float dur = (float)fx.duration;
    PointF d(to.x - from.x, to.y - from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF c(from.x + dir.x * L * 0.6f, from.y + dir.y * L * 0.6f + 8.f * k);
    const float grow = easeOut(clamp01(t / 350.f));
    const float fadeOut = clamp01((dur - t) / 400.f);
    const float R = std::max(L * 0.45f, 20.f * k) * grow;
    const float squash = 0.5f;
    const float spin = t * 0.006f;
    const Color deep = rgb(15, 70, 170), water = rgb(70, 165, 245), foam = rgb(215, 240, 255);

    // água de fora puxada para o redemoinho
    for (int i = 0; i < 6; ++i) {
        float ph = std::fmod(t / 600.f + i / 6.f, 1.f);
        float ang = i / 6.f * 2.f * PI + ph * 2.f;
        PointF p0 = lerp(from, c, 0.2f);
        PointF p(p0.x + (c.x - p0.x) * ph + std::cos(ang) * 4.f * k, p0.y + (c.y - p0.y) * ph + std::sin(ang) * 2.f * k);
        cv.glow(p, 2.5f * k, water, 0.5f * bump(ph) * fadeOut);
    }
    cv.shade(c, R, R * squash, deep, 0.5f * fadeOut);
    cv.shade(c, R * 0.35f, R * 0.35f * squash, rgb(5, 25, 70), 0.75f * fadeOut);
    // braços em espiral (água da borda fina, espuma grossa por dentro)
    for (int arm = 0; arm < 3; ++arm) {
        std::vector<PointF> pts;
        for (int j = 0; j <= 14; ++j) {
            float u = j / 14.f;
            float ang = spin * (1.f + 1.5f * (1.f - u)) + arm * 2.f * PI / 3.f + u * 3.2f;
            float rr = R * (0.12f + 0.88f * u);
            pts.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * squash);
        }
        std::vector<PointF> rev(pts.rbegin(), pts.rend());
        cv.taper(rev, 6.f * k, 2.f * k, water, 0.8f * fadeOut, false);
        cv.taper(pts, 5.f * k, 1.f * k, foam, 0.75f * fadeOut, false);
    }
    // anel de espuma na borda
    cv.ring(c, R, 3.f * k, deep, 0.5f * fadeOut, squash, 0.04f, spin * 3.f, false);
    cv.ring(c, R * 0.97f, 2.5f * k, foam, 0.7f * fadeOut, squash, 0.05f, spin * 3.f, false);
    // gotas girando
    for (int i = 0; i < 8; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI + spin * (2.f + rnd(fx.seed, i, 2));
        float rr = R * (0.4f + 0.55f * rnd(fx.seed, i, 3));
        PointF p(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * squash - 2.f * k);
        piece(cv, Mat::Water_, p, 1.8f * k, ang + PI * 0.5f, fadeOut, 1.f, fx.color, fx.seed, i, 1.8f);
    }
    cv.light(c, water, (int)(3.f * fadeOut));
}

// Withdraw: quem usa se recolhe numa carapaça; placas de casco se fecham em cúpula à sua volta com brilho úmido
// escorrendo e um pulso de firmeza no fim
void fxMv_withdraw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.4f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float dur = (float)fx.duration;
    const float closeT = 380.f;
    const float fadeOut = clamp01((dur - t) / 300.f);
    const Color shell = rgb(176, 132, 82), shellDark = rgb(92, 62, 32), water = rgb(80, 175, 250), foam = rgb(215, 240, 255);
    const float Rx = std::max(sc.halfA * 1.1f, 14.f * k);
    const float Ry = sc.halfA * 1.25f + 4.f * k;
    const PointF base(feetA.x, feetA.y - 2.f * k);

    sv.shade(feetA, Rx * 1.1f, Rx * 0.4f, rgb(20, 20, 30), 0.3f * fadeOut);
    // placas: arcos da base ao topo, subindo uma após a outra
    const int N = 7;
    for (int i = 0; i < N; ++i) {
        float st = i * 35.f;
        float u = easeOut(clamp01((t - st) / (closeT - st)));
        if (u <= 0.f) continue;
        float lon = -0.9f + 1.8f * i / (N - 1);
        std::vector<PointF> pts;
        for (int j = 0; j <= 8; ++j) {
            float lat = (j / 8.f) * u * PI * 0.5f;
            float x = std::sin(lon) * std::cos(lat) * Rx;
            float y = -std::sin(lat) * Ry;
            pts.emplace_back(base.x + x, base.y + y + std::cos(lon) * std::cos(lat) * Rx * 0.25f);
        }
        sv.polyline(pts, 4.2f * k, shellDark, 0.8f * fadeOut, false);
        sv.polyline(pts, 2.6f * k, shell, 0.85f * fadeOut, false);
    }
    // anéis de latitude (junção das placas)
    float closeU = easeOut(clamp01(t / closeT));
    for (int l = 1; l <= 2; ++l) {
        float lat = l / 3.f * PI * 0.5f;
        if (lat > closeU * PI * 0.5f) continue;
        float rr = std::cos(lat) * Rx;
        sv.ring(PointF(base.x, base.y - std::sin(lat) * Ry), rr, 2.6f * k, shellDark, 0.6f * fadeOut, 0.3f, 0.f, 0.f, false);
    }
    // casco translúcido preenchendo
    sv.disc(PointF(base.x, base.y - Ry * 0.5f), Rx, Ry * 0.55f, 0.f, shell, 0.18f * closeU * fadeOut);
    // brilho úmido escorrendo pela cúpula
    if (t > closeT) {
        float a = t - closeT;
        float ph = clamp01(a / 450.f);
        float ang = -PI * 0.85f + ph * PI * 0.7f;
        PointF g(base.x + std::cos(ang) * Rx * 0.85f, base.y + std::sin(ang) * Ry * 0.9f);
        sv.glow(g, 4.f * k, foam, 0.8f * bump(ph));
        sv.glow(g, 8.f * k, water, 0.4f * bump(ph));
        for (int i = 0; i < 4; ++i) {
            float dp = std::fmod(a / 500.f + rnd(fx.seed, i, 1), 1.f);
            float x = srnd(fx.seed, i, 2) * Rx * 0.8f;
            PointF p(base.x + x, base.y - Ry * 0.8f * (1.f - dp) * (1.f - std::fabs(x) / Rx));
            piece(sv, Mat::Water_, p, 1.4f * k, PI * 0.5f, 0.8f * fadeOut * bump(dp), 1.f, fx.color, fx.seed, i, 1.4f);
        }
        // pulso de firmeza
        if (a < 300.f) {
            float v = a / 300.f;
            sv.ring(base, Rx * (1.f + 0.5f * v), 2.6f * k, water, 0.6f * (1.f - v), 0.4f);
        }
    }
    sv.light(A, water, (int)(2.f * fadeOut));
}
