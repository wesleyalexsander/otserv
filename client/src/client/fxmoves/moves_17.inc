// Acid: gotas de ácido verde-amarelado cuspidas em leque, fazem arco, caem no chão e chiam com bolhas e vapor
void fxMv_acid(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = std::min(L * 0.45f, (float)sc.S * 1.1f);
    const Color acidC = rgb(160, 225, 60);
    const float dur = (float)fx.duration;
    const float fade = clamp01((dur - t) / 300.f);
    if (t < 500.f) {
        cv.glow(sc.from, 10.f * k, acidC, 0.55f * bump(clamp01(t / 500.f)));
        cv.light(sc.from, acidC, 2);
    }
    for (int i = 0; i < 11; ++i) {
        float a = t - i * 35.f;
        if (a < 0.f) continue;
        float travel = 360.f + 90.f * rnd(fx.seed, i, 1);
        float reach = 0.45f + 0.55f * rnd(fx.seed, i, 2);
        float lane = srnd(fx.seed, i, 3) * spreadW * reach;
        PointF target(sc.from.x + dir.x * L * reach + perp.x * lane, sc.from.y + dir.y * L * reach + perp.y * lane + 6.f * k);
        float arc = (8.f + 10.f * rnd(fx.seed, i, 4)) * k;
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.from, target, u);
            p.y -= std::sin(u * PI) * arc;
            return p;
        };
        if (a < travel) {
            PointF p = at(a), q = at(std::max(0.f, a - 30.f));
            float ang = std::atan2(p.y - q.y, p.x - q.x);
            cv.taper(trailPath(at, a, 14.f, 5), 4.f * k, 0.8f * k, acidC, 0.55f, true);
            piece(cv, Mat::Poison, p, 3.f * k, ang, 1.f, 1.f, fx.color, fx.seed, i, 1.8f);
            continue;
        }
        float h = a - travel;
        float v = clamp01(h / 700.f);
        float pr = (4.f + 3.f * rnd(fx.seed, i, 5)) * k * easeOut(clamp01(h / 120.f));
        cv.shade(target, pr, pr * 0.45f, rgb(90, 120, 30), 0.55f * fade);
        cv.groundLight(target, pr * 1.3f, acidC, 0.35f * fade);
        if (h < 80.f) cv.glow(target, 8.f * k, acidC, 0.6f * (1.f - h / 80.f));
        // bolhas que estouram na poça
        for (int b = 0; b < 2; ++b) {
            float bu = clamp01((h - b * 150.f) / 320.f);
            if (bu <= 0.f || bu >= 1.f) continue;
            PointF bp(target.x + srnd(fx.seed, i * 3 + b, 6) * 3.f * k, target.y - bu * 3.f * k);
            cv.disc(bp, (1.2f + 1.6f * bu) * k, (1.2f + 1.6f * bu) * k, 0.f, acidC, 0.7f * (1.f - bu), false);
            cv.glow(PointF(bp.x - 0.5f * k, bp.y - 0.6f * k), 0.9f * k, WHITE, 0.6f * (1.f - bu));
        }
        // vapor que sobe
        cv.cloud(PointF(target.x, target.y - 4.f * k - v * 14.f * k), (3.f + 6.f * v) * k, v + i, i, rgb(190, 215, 150), 0.32f * bump(v), false);
    }
}

// Acid Armor: o corpo de quem usa vira líquido roxo brilhante, com reflexo escorrendo, gotas pingando e poça ondulando nos pés
void fxMv_acid_armor(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const float fadeIn = clamp01(t / 300.f), fadeOut = clamp01((dur - t) / 400.f);
    const float env = fadeIn * fadeOut;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color liq = rgb(165, 80, 210), acidC = rgb(170, 230, 80);
    // poça na base
    float pr = (sc.halfA * 0.9f + 6.f * k) * easeOut(clamp01(t / 600.f));
    sv.shade(feet, pr, pr * 0.42f, rgb(80, 30, 110), 0.55f * fadeOut);
    sv.groundLight(feet, pr * 1.1f, liq, 0.35f * env);
    for (int r = 0; r < 2; ++r) {
        float u = std::fmod(t / 700.f + r * 0.5f, 1.f);
        sv.ring(feet, pr * (0.3f + 0.8f * u), 2.f * k, acidC, 0.5f * (1.f - u) * env, 0.42f);
    }
    // casca líquida que ondula
    float wob = std::sin(t * 0.012f) * 0.06f;
    sv.disc(sc.A, sc.halfA * (0.75f + wob), sc.halfA * (1.0f - wob), 0.f, liq, 0.38f * env, false);
    sv.glow(sc.A, sc.halfA * 1.2f, liq, 0.35f * env);
    // reflexo que desce pelo corpo
    for (int s = 0; s < 2; ++s) {
        float u = std::fmod(t / 650.f + s * 0.5f, 1.f);
        PointF hp(sc.A.x - sc.halfA * 0.25f, sc.Atop.y + (feet.y - sc.Atop.y) * u);
        sv.disc(hp, 2.5f * k, sc.halfA * 0.18f, 0.25f, WHITE, 0.55f * bump(u) * env, true);
        sv.glow(hp, 5.f * k, acidC, 0.3f * bump(u) * env);
    }
    // gotas escorrendo e pingando na poça
    for (int i = 0; i < 7; ++i) {
        float period = 520.f + 200.f * rnd(fx.seed, i, 1);
        float u = std::fmod((t + rnd(fx.seed, i, 2) * period) / period, 1.f);
        float side = srnd(fx.seed, i, 3) * sc.halfA * 0.7f;
        float y0 = sc.A.y - sc.halfA * 0.5f * rnd(fx.seed, i, 4);
        PointF p(sc.A.x + side, y0 + (feet.y - y0) * easeIn(u));
        float len = 1.f + 1.4f * u;
        sv.disc(p, 2.f * k, 2.f * k * len, 0.f, liq, 0.9f * env, false);
        sv.glow(PointF(p.x - 0.6f * k, p.y - 0.8f * k), 1.f * k, WHITE, 0.7f * env);
    }
    sv.light(sc.A, liq, (int)(3 * env));
}

// Acid Spray: jato contínuo de ácido saindo da boca em linha reta, respingos para os lados e chiado de vapor onde bate
void fxMv_acid_spray(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float dur = (float)fx.duration;
    const float shoot = 220.f, stop = dur - 380.f;
    const Color acidC = rgb(165, 225, 55), deep = rgb(110, 160, 30);
    float head = easeOut(clamp01(t / shoot));
    float tail = clamp01((t - stop) / 260.f);
    float env = clamp01((dur - t) / 250.f);
    if (tail < 1.f) {
        std::vector<PointF> pts;
        std::vector<float> ws;
        for (int i = 0; i <= 12; ++i) {
            float u = tail + (head - tail) * i / 12.f;
            float wav = std::sin(u * 14.f - t * 0.03f) * 1.6f * k;
            pts.emplace_back(sc.from.x + dir.x * L * u + perp.x * wav, sc.from.y + dir.y * L * u + perp.y * wav);
            ws.push_back((5.f + 5.f * u) * k);
        }
        softStrip(cv, pts, ws, deep, 0.55f);
        for (float& w : ws) w *= 0.5f;
        softStrip(cv, pts, ws, acidC, 0.85f);
        cv.polyline(pts, 1.6f * k, rgb(235, 255, 190), 0.6f, true);
        cv.glow(sc.from, 9.f * k, acidC, 0.6f);
        cv.light(lerp(sc.from, sc.end, head * 0.5f), acidC, 3);
    }
    // respingos para os lados
    for (int i = 0; i < 14; ++i) {
        float born = 60.f + i * 40.f;
        float a = t - born;
        if (a < 0.f || a > 380.f || born > stop) continue;
        float u0 = 0.2f + 0.8f * rnd(fx.seed, i, 1);
        if (u0 > head) continue;
        PointF o = lerp(sc.from, sc.end, u0);
        float s = srnd(fx.seed, i, 2) > 0.f ? 1.f : -1.f;
        float v = clamp01(a / 380.f);
        PointF p(o.x + perp.x * s * 14.f * k * v + dir.x * 6.f * k * v, o.y + perp.y * s * 14.f * k * v + dir.y * 6.f * k * v + 0.0003f * k * a * a);
        piece(cv, Mat::Poison, p, 2.f * k, std::atan2(perp.y * s, perp.x * s), 1.f - v, 1.f - v, fx.color, fx.seed, i, 1.5f);
    }
    // impacto no fim
    if (head > 0.98f) {
        float a = t - shoot;
        PointF hit = sc.end;
        PointF ground(hit.x, hit.y + 8.f * k);
        groundMark(cv, Mat::Poison, ground, 14.f * k * easeOut(clamp01(a / 300.f)), 0.65f * env, fx.seed);
        cv.glow(hit, 14.f * k, acidC, 0.45f * (1.f - tail));
        for (int j = 0; j < 4; ++j) {
            float u = std::fmod(a / 520.f + j * 0.25f, 1.f);
            PointF sp(hit.x + srnd(fx.seed, j, 7) * 8.f * k, hit.y - u * 18.f * k);
            cv.cloud(sp, (4.f + 6.f * u) * k, u + j, j, rgb(200, 225, 160), 0.35f * bump(u) * env, false);
        }
        burst(cv, Mat::Poison, fx.color, hit, fx.seed + 3, std::fmod(a, 260.f), 4, 260.f, 0.09f, 1.6f, 0.5f, ground.y);
    }
}

// Barb Barrage: rajada de farpas venenosas lançadas ao alto que chovem em volta do alvo, cravam no chão e soltam fumaça roxa
void fxMv_barb_barrage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const float R = std::max(1.f, (float)fx.size) * (float)sc.S;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color barb = rgb(150, 60, 190), tip = rgb(230, 150, 255);
    const float fade = clamp01((dur - t) / 350.f);
    // lançamento para o alto
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 50.f;
        if (a < 0.f || a > 260.f) continue;
        float u = a / 260.f;
        PointF p(sc.A.x + srnd(fx.seed, i, 9) * 8.f * k, sc.Atop.y - easeOut(u) * 50.f * k);
        cv.taper({ p, PointF(p.x, p.y + 14.f * k) }, 3.f * k, 0.6f * k, barb, 0.9f * (1.f - u), true);
    }
    groundMark(cv, Mat::Poison, feetB, R * 0.7f * clamp01((t - 400.f) / 500.f), 0.5f * fade, fx.seed);
    for (int i = 0; i < 14; ++i) {
        float start = 280.f + i * 45.f + 40.f * rnd(fx.seed, i, 1);
        float a = t - start;
        if (a < 0.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float rr = std::sqrt(rnd(fx.seed, i, 3)) * R;
        PointF land(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.55f);
        float fall = 240.f;
        float drift = srnd(fx.seed, i, 4) * 0.35f;
        PointF sky(land.x - drift * 60.f * k, land.y - 90.f * k);
        float tilt = std::atan2(land.y - sky.y, land.x - sky.x);
        if (a < fall) {
            float u = easeIn(a / fall);
            PointF p = lerp(sky, land, u);
            PointF back(p.x - std::cos(tilt) * 16.f * k, p.y - std::sin(tilt) * 16.f * k);
            cv.taper({ p, back }, 3.f * k, 0.5f * k, tip, 0.6f, true);
            cv.disc(p, 5.f * k, 1.4f * k, tilt, barb, 1.f, false);
            cv.disc(PointF(p.x + std::cos(tilt) * 4.f * k, p.y + std::sin(tilt) * 4.f * k), 2.f * k, 1.f * k, tilt, tip, 1.f, true);
            if (i < 8) cv.shade(land, 3.f * k * u, 1.3f * k * u, rgb(30, 20, 30), 0.35f * u);
            continue;
        }
        float h = a - fall;
        float v = clamp01(h / 600.f);
        // farpa cravada, metade enterrada
        PointF stuck(land.x - std::cos(tilt) * 2.f * k, land.y - std::sin(tilt) * 3.f * k);
        cv.disc(stuck, 4.f * k, 1.4f * k, tilt, barb, fade, false);
        cv.disc(land, 2.6f * k, 1.f * k, 0.f, rgb(50, 25, 60), 0.6f * fade, false);
        if (h < 70.f) cv.glow(land, 9.f * k, tip, 0.6f * (1.f - h / 70.f));
        cv.cloud(PointF(land.x, land.y - 3.f * k - v * 10.f * k), (3.f + 5.f * v) * k, v + i, i, rgb(150, 90, 180), 0.4f * bump(v), false);
    }
    if (t > 300.f) cv.light(sc.B, barb, (int)(3 * fade));
}

// Belch: um arroto pesado; uma bolha de gás esverdeado-roxo estoura da boca, rola em nuvens até o alvo e o envolve
void fxMv_belch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF mouth(sc.A.x + dir.x * sc.halfA * 0.6f, sc.A.y + dir.y * sc.halfA * 0.4f - sc.halfA * 0.3f);
    const Color gasA = rgb(150, 175, 70), gasB = rgb(140, 80, 170);
    const float charge = 200.f, travel = std::max(260.f, L / k * 2.2f);
    // inchaço antes do arroto
    if (t < charge) {
        float u = t / charge;
        cv.glow(mouth, (4.f + 6.f * u) * k, gasA, 0.4f * u);
    }
    float a = t - charge;
    if (a < 0.f) return;
    // onda de choque na boca
    if (a < 300.f) {
        float v = a / 300.f;
        cv.ring(mouth, (4.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, gasA, 0.7f * (1.f - v), 0.8f);
    }
    // nuvens que rolam até o alvo
    for (int i = 0; i < 14; ++i) {
        float born = i * 20.f;
        float b = a - born;
        if (b < 0.f) continue;
        float u = clamp01(b / travel);
        float life = clamp01((b - travel) / 600.f);
        if (life >= 1.f) continue;
        float spread = (2.f + 10.f * u) * k * srnd(fx.seed, i, 1);
        PointF p(mouth.x + (sc.B.x - mouth.x) * easeOut(u) + perp.x * spread,
                 mouth.y + (sc.B.y - mouth.y) * easeOut(u) + perp.y * spread - std::sin(u * PI) * 6.f * k);
        p.x += srnd(fx.seed, i, 2) * life * 18.f * k;
        p.y += srnd(fx.seed, i, 3) * life * 10.f * k - life * 8.f * k;
        float r = (5.f + 7.f * u + 8.f * life) * k;
        Color c = mix(gasA, gasB, rnd(fx.seed, i, 4));
        cv.cloud(p, r, b * 0.002f + i, i, darker(c, 0.25f), 0.45f * (1.f - life), false);
        cv.cloud(p, r * 0.7f, -b * 0.003f + i, i + 1, c, 0.35f * (1.f - life), true);
    }
    // bolhas soltas
    for (int i = 0; i < 6; ++i) {
        float b = a - i * 50.f;
        float u = clamp01(b / (travel + 200.f));
        if (b < 0.f || u >= 1.f) continue;
        PointF p = lerp(mouth, sc.B, u);
        p.x += perp.x * srnd(fx.seed, i, 6) * 12.f * k;
        p.y += perp.y * srnd(fx.seed, i, 6) * 12.f * k - std::sin(u * PI) * 10.f * k;
        cv.disc(p, 2.5f * k, 2.5f * k, 0.f, gasB, 0.35f * (1.f - u), false);
        cv.glow(PointF(p.x - 0.8f * k, p.y - 0.8f * k), 1.f * k, WHITE, 0.8f * (1.f - u));
    }
    // impacto
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 80.f) cv.glow(sc.B, 20.f * k, gasA, 0.5f * (1.f - h / 80.f));
        cv.ring(sc.B, (6.f + 26.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, gasB, 0.6f * (1.f - v), 0.6f);
        groundMark(cv, Mat::Poison, PointF(sc.B.x, sc.B.y + sc.halfB), 12.f * k, 0.5f * clamp01((dur - t) / 300.f), fx.seed);
    }
}

// Clear Smog: névoa clara lilás que varre em leque; brilhinhos de limpeza piscam dentro dela enquanto se dissolve
void fxMv_clear_smog(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = std::min(L * 0.45f, (float)sc.S * 1.1f);
    const Color mist = rgb(215, 195, 235), edge = rgb(150, 120, 190);
    const float fade = clamp01((dur - t) / 450.f);
    for (int i = 0; i < 16; ++i) {
        float b = t - i * 25.f;
        if (b < 0.f) continue;
        float u = easeOut(clamp01(b / 650.f));
        float reach = (0.35f + 0.65f * rnd(fx.seed, i, 1)) * u;
        float lane = srnd(fx.seed, i, 2) * spreadW * reach;
        PointF p(sc.from.x + dir.x * L * reach + perp.x * lane, sc.from.y + dir.y * L * reach + perp.y * lane - b * 0.006f * k);
        float r = (6.f + 12.f * reach) * k;
        cv.cloud(p, r, b * 0.0015f + i, i, edge, 0.25f * fade * clamp01(b / 120.f), false);
        cv.cloud(p, r * 0.8f, -b * 0.002f + i, i + 1, mist, 0.35f * fade * clamp01(b / 120.f), false);
    }
    // brilhos de limpeza
    for (int i = 0; i < 12; ++i) {
        float period = 380.f + 160.f * rnd(fx.seed, i, 5);
        float ph = std::fmod(t + rnd(fx.seed, i, 6) * period, period) / period;
        float reach = 0.2f + 0.8f * rnd(fx.seed, i, 7);
        if (reach > easeOut(clamp01(t / 650.f))) continue;
        PointF p(sc.from.x + dir.x * L * reach + perp.x * srnd(fx.seed, i, 8) * spreadW * reach,
                 sc.from.y + dir.y * L * reach + perp.y * srnd(fx.seed, i, 8) * spreadW * reach - 6.f * k);
        float a = bump(ph) * fade;
        cv.line(PointF(p.x - 3.f * k, p.y), PointF(p.x + 3.f * k, p.y), 1.4f * k, rgb(200, 170, 255), a);
        cv.line(PointF(p.x, p.y - 3.f * k), PointF(p.x, p.y + 3.f * k), 1.4f * k, rgb(200, 170, 255), a);
        cv.glow(p, 2.f * k, WHITE, a);
    }
    if (t < 400.f) cv.glow(sc.from, 10.f * k, mist, 0.5f * bump(t / 400.f));
}

// Coil: um corpo de serpente imaginário se enrola em espiral em volta de quem usa, aperta e solta um pulso de força
void fxMv_coil(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 250.f) * clamp01((dur - t) / 350.f);
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color scale = rgb(150, 70, 200), belly = rgb(220, 180, 120);
    float tighten = easeOut(clamp01(t / 800.f));
    float baseR = sc.halfA * (1.15f - 0.35f * tighten) + 4.f * k;
    float grow = easeOut(clamp01(t / 600.f));
    const int N = 36;
    PointF prev;
    for (int i = 0; i <= N; ++i) {
        float u = (float)i / N;
        if (u > grow) break;
        float ang = u * 3.2f * 2.f * PI + t * 0.004f;
        float y = feet.y - u * (feet.y - sc.Atop.y) * 0.95f;
        PointF p(sc.A.x + std::cos(ang) * baseR, y + std::sin(ang) * baseR * 0.3f);
        if (i > 0) {
            float front = std::sin(ang);
            float a = (front > 0.f ? 1.f : 0.45f) * env;
            float w = (4.5f - 1.5f * u) * k;
            sv.line(prev, p, w, darker(scale, 0.3f), a, false);
            sv.line(prev, p, w * 0.55f, front > 0.f ? belly : scale, a * 0.9f, false);
        }
        prev = p;
    }
    // pontas da serpente na ponta da espiral
    if (grow < 1.f || t < 900.f) sv.glow(prev, 4.f * k, scale, 0.6f * env);
    // pulso de força quando aperta
    float pa = t - 800.f;
    if (pa >= 0.f && pa < 400.f) {
        float v = pa / 400.f;
        sv.ring(feet, (sc.halfA * 0.6f + 22.f * k * easeOut(v)), 3.f * k * (1.f - v) + 0.6f * k, scale, 0.7f * (1.f - v), 0.45f);
        sv.glow(sc.A, sc.halfA * 1.3f, scale, 0.35f * (1.f - v));
    }
    sv.groundLight(feet, baseR * 1.2f, scale, 0.25f * env);
    sv.light(sc.A, scale, (int)(2 * env));
}

// Cross Poison: duas lâminas roxas cortam o alvo em X; o cruzamento brilha e pinga veneno
void fxMv_cross_poison(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const float R = std::max(sc.halfB * 1.1f, 16.f * k);
    const Color blade = rgb(190, 90, 240), core = rgb(250, 220, 255);
    for (int s = 0; s < 2; ++s) {
        float start = s * 110.f;
        float a = t - start;
        if (a < 0.f) continue;
        float sweep = clamp01(a / 140.f);
        float fadeS = clamp01(1.f - (a - 140.f) / 320.f);
        if (fadeS <= 0.f) continue;
        float base = s == 0 ? -2.35f : -0.79f;
        PointF c0(sc.B.x + std::cos(base) * R, sc.B.y + std::sin(base) * R);
        PointF c1(sc.B.x - std::cos(base) * R, sc.B.y - std::sin(base) * R);
        std::vector<PointF> pts;
        for (int i = 0; i <= 8; ++i) {
            float u = sweep * (1.f - (float)i / 8.f);
            PointF p = lerp(c0, c1, u);
            float bow = std::sin(u * PI) * 5.f * k;
            pts.emplace_back(p.x + std::sin(base) * bow, p.y - std::cos(base) * bow);
        }
        cv.taper(pts, 9.f * k, 1.f * k, blade, 0.75f * fadeS, true);
        cv.taper(pts, 3.2f * k, 0.6f * k, core, 0.95f * fadeS, true);
        cv.taper(pts, 11.f * k, 2.f * k, rgb(60, 20, 80), 0.3f * fadeS, false);
    }
    float h = t - 250.f;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 90.f) {
            cv.glow(sc.B, 18.f * k, blade, 0.7f * (1.f - h / 90.f));
            cv.glow(sc.B, 6.f * k, WHITE, 1.f - h / 90.f);
        }
        cv.ring(sc.B, (5.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, blade, 0.6f * (1.f - v), 0.7f);
        burst(cv, Mat::Poison, fx.color, sc.B, fx.seed + 7, h, 7, 500.f, 0.09f, 1.6f, 0.3f, sc.B.y + sc.halfB);
        // gotas de veneno pingando do corte
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((h - i * 70.f) / 380.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(sc.B.x + srnd(fx.seed, i, 3) * 6.f * k, sc.B.y + easeIn(u) * sc.halfB);
            cv.disc(p, 1.8f * k, 1.8f * k * (1.f + u), 0.f, blade, 0.9f * (1.f - u * 0.5f), false);
        }
        groundMark(cv, Mat::Poison, PointF(sc.B.x, sc.B.y + sc.halfB), 9.f * k, 0.5f * clamp01((dur - t) / 250.f), fx.seed);
        cv.light(sc.B, blade, (int)(3 * (1.f - v)));
    }
}

// Gunk Shot: uma bola pesada de lixo e lodo escuro é arremessada, espirra no alvo com pedaços e deixa fedor subindo
void fxMv_gunk_shot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color gunk = rgb(70, 45, 75), ooze = rgb(140, 75, 170), slime = rgb(130, 170, 60);
    const float travel = std::max(220.f, L / k * 2.f);
    const float arc = std::min(L * 0.4f, 22.f * k);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    if (t < travel) {
        PointF p = at(t);
        cv.shade(PointF(lerp(sc.A, sc.B, t / travel).x, lerp(PointF(sc.A.x, sc.A.y + sc.halfA), feetB, t / travel).y), 7.f * k, 3.f * k, rgb(20, 15, 20), 0.35f);
        cv.taper(trailPath(at, t, 16.f, 6), 8.f * k, 1.f * k, ooze, 0.5f, false);
        float wob = std::sin(t * 0.04f) * 0.12f;
        cv.disc(p, 8.f * k * (1.f + wob), 8.f * k * (1.f - wob), t * 0.01f, gunk, 1.f, false);
        for (int i = 0; i < 4; ++i) {
            float ang = i * 1.57f + t * 0.012f;
            PointF q(p.x + std::cos(ang) * 6.f * k, p.y + std::sin(ang) * 5.f * k);
            cv.disc(q, 3.f * k, 2.4f * k, ang, i % 2 ? ooze : slime, 0.95f, false);
        }
        cv.glow(PointF(p.x - 2.5f * k, p.y - 3.f * k), 2.f * k, WHITE, 0.6f);
        return;
    }
    float h = t - travel;
    float v = clamp01(h / 600.f);
    float fade = clamp01((dur - t) / 300.f);
    groundMark(cv, Mat::Poison, feetB, 18.f * k * easeOut(clamp01(h / 150.f)), 0.7f * fade, fx.seed);
    // respingos achatados no chão
    for (int i = 0; i < 6; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float rr = (10.f + 10.f * rnd(fx.seed, i, 2)) * k * easeOut(clamp01(h / 180.f));
        PointF p(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.45f);
        cv.disc(p, 3.5f * k, 1.8f * k, 0.f, i % 2 ? gunk : ooze, 0.85f * fade, false);
    }
    if (h < 90.f) {
        cv.glow(sc.B, 22.f * k, ooze, 0.6f * (1.f - h / 90.f));
        cv.disc(sc.B, 12.f * k * (1.f + h / 90.f), 9.f * k, 0.f, gunk, 0.9f * (1.f - h / 90.f), false);
    }
    burst(cv, Mat::Poison, fx.color, sc.B, fx.seed + 11, h, 10, 650.f, 0.13f, 2.2f, 0.55f, feetB.y);
    // fedor subindo
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((h - 120.f - i * 80.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF p(sc.B.x + srnd(fx.seed, i, 5) * 10.f * k + std::sin(u * 6.f + i) * 3.f * k, sc.B.y - u * 26.f * k);
        cv.cloud(p, (4.f + 6.f * u) * k, u + i, i, mix(slime, ooze, 0.5f), 0.35f * bump(u), false);
    }
    cv.light(sc.B, ooze, (int)(3 * (1.f - v)));
}

// Mortal Spin: quem usa gira e o giro vira um redemoinho roxo que arremessa fios de veneno em leque para a frente
void fxMv_mortal_spin(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = std::min(L * 0.45f, (float)sc.S * 1.1f);
    const Color venom = rgb(175, 80, 220), pale = rgb(235, 200, 255);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    // giro em volta de quem usa
    float spinEnv = clamp01(t / 150.f) * clamp01((600.f - t) / 200.f);
    if (spinEnv > 0.f) {
        float R = sc.halfA + 8.f * k;
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> arcPts;
            float base = t * 0.018f + s * 2.09f;
            for (int i = 0; i <= 6; ++i) {
                float ang = base - i * 0.22f;
                arcPts.emplace_back(sc.A.x + std::cos(ang) * R, sc.A.y + sc.halfA * 0.3f + std::sin(ang) * R * 0.4f);
            }
            cv.taper(arcPts, 5.f * k, 0.8f * k, venom, 0.85f * spinEnv, true);
            cv.taper(arcPts, 2.f * k, 0.4f * k, pale, 0.8f * spinEnv, true);
        }
        cv.groundLight(feetA, R * 1.2f, venom, 0.35f * spinEnv);
        cv.light(sc.A, venom, 3);
    }
    // fios de veneno arremessados em leque
    for (int i = 0; i < 10; ++i) {
        float a = t - 200.f - i * 30.f;
        if (a < 0.f) continue;
        float travel = 420.f;
        float reach = 0.5f + 0.5f * rnd(fx.seed, i, 1);
        float lane = srnd(fx.seed, i, 2) * spreadW * reach;
        PointF target(sc.from.x + dir.x * L * reach + perp.x * lane, sc.from.y + dir.y * L * reach + perp.y * lane);
        float curl = srnd(fx.seed, i, 3) * 14.f * k;
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.from, target, easeOut(u));
            float c = std::sin(u * PI) * curl;
            return PointF(p.x + perp.x * c, p.y + perp.y * c);
        };
        if (a < travel + 120.f) {
            float al = clamp01(1.f - (a - travel) / 120.f);
            std::vector<PointF> tr = trailPath(at, std::min(a, travel), 18.f, 7);
            cv.taper(tr, 4.f * k, 0.6f * k, venom, 0.85f * al, true);
            piece(cv, Mat::Poison, tr[0], 2.4f * k, std::atan2(dir.y, dir.x), al, 1.f, fx.color, fx.seed, i, 1.6f);
        }
        if (a >= travel) {
            float h = a - travel;
            float v = clamp01(h / 450.f);
            if (h < 60.f) cv.glow(target, 8.f * k, venom, 0.6f * (1.f - h / 60.f));
            cv.shade(PointF(target.x, target.y + 6.f * k), 5.f * k, 2.2f * k, rgb(80, 30, 100), 0.5f * clamp01((dur - t) / 300.f));
            cv.cloud(PointF(target.x, target.y - v * 10.f * k), (3.f + 4.f * v) * k, v + i, i, rgb(150, 100, 180), 0.35f * bump(v), false);
        }
    }
}

// Poison Fang: duas presas claras de ponta roxa fecham no alvo, perfuram com clarão e o veneno escorre e borbulha
void fxMv_poison_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const Color tooth = rgb(245, 235, 225), outline = rgb(70, 40, 80), venom = rgb(180, 70, 230);
    const float closeT = 220.f;
    float c = easeIn(clamp01(t / closeT));
    float gap = (18.f - 12.f * c) * k;
    float env = clamp01(t / 80.f) * clamp01(1.f - (t - closeT - 200.f) / 200.f);
    if (env > 0.f) {
        for (int j = 0; j < 2; ++j) {
            float sx = j == 0 ? -1.f : 1.f;
            for (int s = 0; s < 2; ++s) {
                float sy = s == 0 ? -1.f : 1.f;
                PointF root(sc.B.x + sx * 6.f * k, sc.B.y + sy * gap);
                PointF mid(root.x + sx * 1.5f * k, root.y - sy * 5.f * k);
                PointF tipP(root.x - sx * 1.f * k, root.y - sy * 10.f * k);
                cv.taper({ root, mid, tipP }, 7.5f * k, 1.8f * k, outline, 0.8f * env, false);
                cv.taper({ root, mid, tipP }, 5.5f * k, 1.2f * k, tooth, env, false);
                cv.glow(tipP, 2.4f * k, venom, 0.9f * env);
            }
        }
    }
    float h = t - closeT;
    if (h < 0.f) return;
    float v = clamp01(h / 500.f);
    if (h < 80.f) {
        cv.glow(sc.B, 18.f * k, venom, 0.7f * (1.f - h / 80.f));
        cv.glow(sc.B, 6.f * k, WHITE, 1.f - h / 80.f);
    }
    // furos com veneno
    for (int j = 0; j < 2; ++j) {
        PointF hole(sc.B.x + (j == 0 ? -6.f : 6.f) * k, sc.B.y);
        cv.disc(hole, 2.2f * k, 2.2f * k, 0.f, rgb(90, 30, 110), 0.9f * clamp01((dur - t) / 250.f), false);
        for (int i = 0; i < 3; ++i) {
            float u = clamp01((h - i * 100.f) / 400.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF p(hole.x, hole.y + easeIn(u) * sc.halfB * 0.9f);
            cv.disc(p, 1.6f * k, 1.6f * k * (1.f + u), 0.f, venom, 0.9f * (1.f - u * 0.5f), false);
        }
        float bu = std::fmod(h / 300.f + j * 0.5f, 1.f);
        cv.disc(PointF(hole.x + 2.f * k, hole.y - bu * 6.f * k), 1.4f * k, 1.4f * k, 0.f, venom, 0.7f * (1.f - bu) * clamp01((dur - t) / 250.f), false);
    }
    cv.sparks(sc.B, fx.seed, 6, h, 380.f, 0.1f, venom, 0.4f);
    cv.light(sc.B, venom, (int)(3 * (1.f - v)));
}

// Poison Gas: corrente de gás roxo que flutua de quem usa até o alvo e o envolve em um redemoinho que demora a sumir
void fxMv_poison_gas(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color gas = rgb(160, 90, 200), dark = rgb(90, 50, 110);
    const float travel = std::max(450.f, L / k * 3.f);
    const float fade = clamp01((dur - t) / 450.f);
    for (int i = 0; i < 12; ++i) {
        float b = t - i * 40.f;
        if (b < 0.f) continue;
        float u = clamp01(b / travel);
        float wave = std::sin(u * 8.f + i) * 6.f * k;
        PointF p(sc.A.x + d.x * easeOut(u) + perp.x * wave, sc.A.y + d.y * easeOut(u) + perp.y * wave - std::sin(u * PI) * 8.f * k);
        if (u >= 1.f) {
            // redemoinho envolvendo o alvo
            float s = (b - travel) * 0.004f + i * 0.52f;
            float rr = sc.halfB * (0.6f + 0.3f * rnd(fx.seed, i, 1));
            p = PointF(sc.B.x + std::cos(s) * rr, sc.B.y + std::sin(s) * rr * 0.6f);
        }
        float r = (5.f + 5.f * u) * k;
        cv.cloud(p, r, b * 0.002f + i, i, dark, 0.35f * fade, false);
        cv.cloud(p, r * 0.75f, -b * 0.002f + i, i + 1, gas, 0.4f * fade, true);
    }
    float h = t - travel;
    if (h >= 0.f) {
        cv.glow(sc.B, sc.halfB * 1.3f, gas, 0.3f * fade * clamp01(h / 200.f));
        cv.shade(PointF(sc.B.x, sc.B.y + sc.halfB), sc.halfB * 1.1f, sc.halfB * 0.45f, dark, 0.35f * fade);
        cv.light(sc.B, gas, (int)(2 * fade));
    }
}

// Poison Jab: braço envolto em brilho roxo dispara uma estocada pontuda que perfura o alvo e espirra veneno para trás
void fxMv_poison_jab(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color venom = rgb(185, 75, 235), core = rgb(245, 215, 255), dark = rgb(70, 25, 90);
    const float wind = 120.f, thrust = 90.f;
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
    if (t < wind) cv.glow(sc.A, (5.f + 8.f * t / wind) * k, venom, 0.5f * t / wind);
    float a = t - wind;
    if (a >= 0.f && a < thrust + 180.f) {
        float u = easeIn(clamp01(a / thrust));
        float fadeJ = clamp01(1.f - (a - thrust) / 180.f);
        PointF tipP = lerp(sc.A, hit, 0.3f + 0.7f * u);
        PointF back(tipP.x - dir.x * 26.f * k, tipP.y - dir.y * 26.f * k);
        cv.taper({ tipP, back }, 9.f * k, 3.f * k, dark, 0.5f * fadeJ, false);
        cv.taper({ tipP, back }, 7.f * k, 2.f * k, venom, 0.9f * fadeJ, true);
        cv.taper({ tipP, back }, 2.6f * k, 0.8f * k, core, fadeJ, true);
        for (int i = 0; i < 4; ++i) {
            float lane = srnd(fx.seed, i, 1) * 8.f * k;
            PointF s0(tipP.x - dir.x * 8.f * k + perp.x * lane, tipP.y - dir.y * 8.f * k + perp.y * lane);
            PointF s1(s0.x - dir.x * (14.f + 10.f * rnd(fx.seed, i, 2)) * k, s0.y - dir.y * (14.f + 10.f * rnd(fx.seed, i, 2)) * k);
            cv.taper({ s0, s1 }, 2.6f * k, 0.4f * k, venom, 0.7f * fadeJ, true);
        }
        cv.light(tipP, venom, 3);
    }
    float h = t - wind - thrust;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        if (h < 70.f) {
            cv.glow(hit, 16.f * k, venom, 0.8f * (1.f - h / 70.f));
            cv.glow(hit, 5.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(hit, (4.f + 16.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, venom, 0.6f * (1.f - v), 0.6f);
        // espirro de veneno saindo pelo outro lado
        PointF exitP(sc.B.x + dir.x * sc.halfB * 0.5f, sc.B.y + dir.y * sc.halfB * 0.4f);
        for (int i = 0; i < 7; ++i) {
            float u = clamp01(h / (320.f + 40.f * i));
            if (u >= 1.f) continue;
            float ang = std::atan2(dir.y, dir.x) + srnd(fx.seed, i, 4) * 0.6f;
            float sp = (18.f + 14.f * rnd(fx.seed, i, 5)) * k * easeOut(u);
            PointF p(exitP.x + std::cos(ang) * sp, exitP.y + std::sin(ang) * sp + u * u * 10.f * k);
            piece(cv, Mat::Poison, p, 2.2f * k, ang, 1.f - u, 1.f - u, fx.color, fx.seed, i, 1.8f);
        }
        groundMark(cv, Mat::Poison, PointF(sc.B.x, sc.B.y + sc.halfB), 9.f * k, 0.5f * clamp01((dur - t) / 250.f), fx.seed);
    }
}

// Poison Powder: pó roxo cintilante espalhado sobre o alvo, cai flutuando como poeira e assenta no chão em volta dele
void fxMv_poison_powder(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color powder = rgb(175, 90, 225), glint = rgb(240, 200, 255), dark = rgb(90, 40, 120);
    const float fade = clamp01((dur - t) / 400.f);
    const float travel = 300.f;
    // nuvem que sai de quem usa e chega por cima do alvo
    PointF over(sc.B.x, sc.B.y - sc.halfB - 18.f * k);
    if (t < travel + 200.f) {
        float u = easeOut(clamp01(t / travel));
        float fadeC = clamp01(1.f - (t - travel) / 200.f);
        PointF p = lerp(sc.Atop, over, u);
        p.y -= std::sin(u * PI) * 12.f * k;
        cv.cloud(p, (6.f + 6.f * u) * k, t * 0.003f, 0, powder, 0.4f * fadeC, true);
        cv.cloud(p, (5.f + 5.f * u) * k, -t * 0.003f, 1, dark, 0.25f * fadeC, false);
    }
    // grãos caindo e oscilando
    for (int i = 0; i < 26; ++i) {
        float start = travel * 0.7f + rnd(fx.seed, i, 1) * 350.f;
        float a = t - start;
        if (a < 0.f) continue;
        float fallT = 650.f + 300.f * rnd(fx.seed, i, 2);
        float u = clamp01(a / fallT);
        float x0 = srnd(fx.seed, i, 3) * (sc.halfB + 10.f * k);
        float groundY = feetB.y + srnd(fx.seed, i, 4) * 4.f * k;
        PointF p(over.x + x0 * (0.6f + 0.6f * u) + std::sin(a * 0.01f + i) * 3.f * k, over.y + (groundY - over.y) * u);
        float tw = 0.6f + 0.4f * std::sin(a * 0.03f + i * 1.7f);
        if (u < 1.f) {
            cv.disc(p, 1.4f * k, 1.4f * k, 0.f, dark, 0.7f * fade, false);
            cv.glow(p, 1.8f * k, i % 3 ? powder : glint, tw * fade);
        } else {
            cv.disc(p, 1.3f * k, 0.7f * k, 0.f, powder, 0.7f * fade, false);
        }
    }
    float s = clamp01((t - travel - 300.f) / 600.f);
    cv.shade(feetB, (sc.halfB + 6.f * k) * s, (sc.halfB + 6.f * k) * 0.42f * s, dark, 0.35f * fade);
    cv.glow(sc.B, sc.halfB * 1.1f, powder, 0.2f * s * fade);
    if (t > travel) cv.light(sc.B, powder, (int)(2 * fade));
}

// Poison Tail: a cauda brilhando em roxo varre em arco de lado e chicoteia o alvo, deixando rastro e respingos de veneno
void fxMv_poison_tail(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color venom = rgb(180, 75, 230), core = rgb(240, 210, 255), dark = rgb(60, 25, 80);
    const float swing = 260.f;
    const float R = std::max(L * 0.75f, 20.f * k);
    const float baseAng = std::atan2(dir.y, dir.x);
    auto tipAt = [&](float ms) {
        float u = easeIn(clamp01(ms / swing));
        float ang = baseAng - 1.6f + 1.9f * u;
        return PointF(sc.A.x + std::cos(ang) * R, sc.A.y + std::sin(ang) * R * 0.75f);
    };
    float env = clamp01(1.f - (t - swing) / 300.f);
    if (env > 0.f) {
        std::vector<PointF> tr = trailPath(tipAt, std::min(t, swing), 22.f, 10);
        cv.taper(tr, 12.f * k, 1.f * k, dark, 0.35f * env, false);
        cv.taper(tr, 9.f * k, 1.f * k, venom, 0.85f * env, true);
        cv.taper(tr, 3.f * k, 0.5f * k, core, env, true);
        // a cauda em si: do corpo até a ponta
        if (t < swing + 80.f) {
            PointF tipP = tipAt(std::min(t, swing));
            PointF mid = lerp(sc.A, tipP, 0.55f);
            mid.y -= 6.f * k;
            cv.taper({ tipP, mid, sc.A }, 4.f * k, 8.f * k, venom, 0.9f * env, false);
            cv.glow(tipP, 5.f * k, venom, 0.8f * env);
            cv.light(tipP, venom, 3);
        }
    }
    float h = t - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 480.f);
        PointF hit = tipAt(swing);
        if (h < 80.f) {
            cv.glow(hit, 18.f * k, venom, 0.7f * (1.f - h / 80.f));
            cv.glow(hit, 6.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(hit, (5.f + 18.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, venom, 0.6f * (1.f - v), 0.55f);
        burst(cv, Mat::Poison, fx.color, hit, fx.seed + 13, h, 8, 520.f, 0.11f, 1.7f, 0.45f, sc.B.y + sc.halfB);
        groundMark(cv, Mat::Poison, PointF(sc.B.x, sc.B.y + sc.halfB), 10.f * k, 0.5f * clamp01((dur - t) / 250.f), fx.seed);
    }
}

// Sludge: bolota de lodo roxo que treme e pinga voando em arco até o alvo e estoura em espirro grosso com poça borbulhante
void fxMv_sludge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float R = std::max(1.f, (float)fx.size) * (float)sc.S;
    const Color sludge = rgb(120, 55, 150), shine = rgb(200, 140, 235), dark = rgb(55, 25, 70);
    const float travel = std::max(280.f, L / k * 1.6f);
    const float arc = std::min(L * 0.25f, 26.f * k);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    if (t < travel) {
        PointF p = at(t);
        cv.taper(trailPath(at, t, 14.f, 7), 9.f * k, 1.f * k, sludge, 0.5f, false);
        float wob = std::sin(t * 0.035f) * 0.15f;
        cv.disc(p, 7.f * k * (1.f + wob), 7.f * k * (1.f - wob), 0.f, dark, 1.f, false);
        cv.disc(p, 5.5f * k * (1.f + wob), 5.5f * k * (1.f - wob), 0.f, sludge, 1.f, false);
        cv.glow(PointF(p.x - 2.f * k, p.y - 2.5f * k), 2.f * k, shine, 0.9f);
        // pingos caindo da bola
        for (int i = 0; i < 4; ++i) {
            float dt = std::fmod(t + i * 60.f, 240.f);
            PointF o = at(t - dt);
            PointF q(o.x + srnd(fx.seed, i, 1) * 3.f * k, o.y + 0.0006f * k * dt * dt + 4.f * k);
            cv.disc(q, 1.8f * k, 2.4f * k, 0.f, sludge, 1.f - dt / 240.f, false);
        }
        cv.light(p, sludge, 2);
        return;
    }
    float h = t - travel;
    float v = clamp01(h / 600.f);
    float fade = clamp01((dur - t) / 350.f);
    groundMark(cv, Mat::Poison, feetB, R * 0.8f * easeOut(clamp01(h / 200.f)), 0.7f * fade, fx.seed);
    if (h < 90.f) {
        cv.glow(sc.B, R * 0.8f, shine, 0.6f * (1.f - h / 90.f));
        cv.disc(sc.B, 10.f * k * (1.f + h / 60.f), 8.f * k, 0.f, sludge, 0.9f * (1.f - h / 90.f), false);
    }
    cv.ring(feetB, R * 0.2f + R * 0.7f * easeOut(v), 3.f * k * (1.f - v) + 0.8f * k, sludge, 0.6f * (1.f - v), 0.45f);
    burst(cv, Mat::Poison, fx.color, sc.B, fx.seed + 17, h, 12, 650.f, 0.14f, 2.f, 0.55f, feetB.y);
    // bolhas na poça
    for (int i = 0; i < 5; ++i) {
        float u = std::fmod(h / 380.f + rnd(fx.seed, i, 3), 1.f);
        PointF p(feetB.x + srnd(fx.seed, i, 4) * R * 0.5f, feetB.y + srnd(fx.seed, i, 5) * R * 0.2f - u * 2.f * k);
        float r = (1.5f + 2.5f * u) * k;
        cv.disc(p, r, r, 0.f, sludge, 0.75f * (1.f - u) * fade * clamp01(h / 200.f), false);
        cv.glow(PointF(p.x - r * 0.3f, p.y - r * 0.3f), r * 0.4f, WHITE, 0.6f * (1.f - u) * fade);
    }
    cv.light(sc.B, sludge, (int)(4 * (1.f - v)));
}

// Sludge Wave: uma onda grossa de lodo roxo sobe em volta de quem usa e se espalha em anel com crista espumando
void fxMv_sludge_wave(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * (float)sc.S + sc.S * 0.5f;
    const Color sludge = rgb(125, 55, 160), crest = rgb(205, 150, 240), dark = rgb(55, 25, 70);
    const float rise = 250.f, spread = 800.f;
    const float fade = clamp01((dur - t) / 400.f);
    // poça que fica
    float pu = easeOut(clamp01((t - rise) / spread));
    groundMark(cv, Mat::Poison, feetA, R * pu, 0.55f * fade, fx.seed);
    // levante inicial em volta de quem usa
    if (t < rise + 150.f) {
        float u = clamp01(t / rise);
        float f = clamp01(1.f - (t - rise) / 150.f);
        cv.disc(PointF(feetA.x, feetA.y - 6.f * k * u), sc.halfA * 0.9f + 6.f * k, (6.f + 10.f * u) * k, 0.f, sludge, 0.75f * f, false);
        cv.glow(feetA, sc.halfA + 10.f * k, crest, 0.35f * f);
    }
    float a = t - rise;
    if (a < 0.f) return;
    float v = clamp01(a / spread);
    float rr = (sc.halfA * 0.6f) + (R - sc.halfA * 0.6f) * easeOut(v);
    float wa = 1.f - v * 0.7f;
    // corpo da onda: anel grosso escuro + crista clara um pouco acima
    cv.ring(feetA, rr, 9.f * k * wa, dark, 0.55f * wa * fade, 0.5f, 0.05f, t * 0.01f, false);
    cv.ring(PointF(feetA.x, feetA.y - 4.f * k * wa), rr, 5.f * k * wa, sludge, 0.8f * wa * fade, 0.5f, 0.05f, t * 0.01f, false);
    cv.ring(PointF(feetA.x, feetA.y - 7.f * k * wa), rr, 2.6f * k, crest, 0.7f * wa * fade, 0.5f, 0.05f, t * 0.01f, true);
    // bolotas jogadas para cima na crista
    for (int i = 0; i < 14; ++i) {
        float ang = (i + rnd(fx.seed, i, 1) * 0.6f) / 14.f * 2.f * PI;
        float ph = std::fmod(a / 260.f + rnd(fx.seed, i, 2), 1.f);
        PointF base(feetA.x + std::cos(ang) * rr, feetA.y + std::sin(ang) * rr * 0.5f);
        PointF p(base.x, base.y - (4.f + 12.f * bump(ph)) * k * wa);
        cv.disc(p, 2.6f * k * wa, 2.8f * k * wa, 0.f, sludge, 0.9f * fade * wa, false);
        cv.glow(PointF(p.x - 0.7f * k, p.y - 0.9f * k), 1.f * k, crest, 0.8f * fade * wa);
    }
    cv.groundLight(feetA, rr, sludge, 0.3f * wa * fade);
    cv.light(sc.A, sludge, (int)(4 * wa * fade));
}

// Smog: fumaça escura e grossa de escapamento, cinza-arroxeada, sai em leque devagar, cobre a área e demora a se desfazer
void fxMv_smog(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spreadW = std::min(L * 0.45f, (float)sc.S * 1.1f);
    const Color smoke = rgb(70, 60, 75), tint = rgb(115, 75, 135), soot = rgb(35, 30, 38);
    const float fade = clamp01((dur - t) / 500.f);
    // baforada na saída
    if (t < 600.f) {
        float u = t / 600.f;
        cv.cloud(sc.from, (6.f + 4.f * u) * k, t * 0.004f, 0, soot, 0.5f * bump(u), false);
    }
    for (int i = 0; i < 16; ++i) {
        float b = t - i * 35.f;
        if (b < 0.f) continue;
        float u = easeOut(clamp01(b / 800.f));
        float reach = (0.3f + 0.7f * rnd(fx.seed, i, 1)) * u;
        float lane = srnd(fx.seed, i, 2) * spreadW * reach;
        PointF p(sc.from.x + dir.x * L * reach + perp.x * lane,
                 sc.from.y + dir.y * L * reach + perp.y * lane - b * 0.008f * k);
        float r = (6.f + 12.f * reach + b * 0.004f) * k;
        float al = fade * clamp01(b / 150.f);
        cv.cloud(p, r, b * 0.001f + i, i, soot, 0.35f * al, false);
        cv.cloud(PointF(p.x, p.y - 2.f * k), r * 0.8f, -b * 0.0012f + i, i + 1, i % 3 ? smoke : tint, 0.4f * al, false);
    }
    // fuligem caindo no chão
    for (int i = 0; i < 6; ++i) {
        float reach = 0.3f + 0.7f * rnd(fx.seed, i, 6);
        PointF g(sc.from.x + dir.x * L * reach + perp.x * srnd(fx.seed, i, 7) * spreadW * reach,
                 sc.from.y + dir.y * L * reach + perp.y * srnd(fx.seed, i, 7) * spreadW * reach + 8.f * k);
        cv.shade(g, 7.f * k, 3.f * k, soot, 0.3f * fade * clamp01((t - 400.f) / 400.f));
    }
}

// Toxic: uma chuva fina de veneno escuro cai sobre o alvo, que fica envolto por brilho doente e bolhas roxas subindo do corpo
void fxMv_toxic(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& bv = *sc.body;
    const float k = bv.k() * 1.3f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color toxic = rgb(150, 40, 190), glowC = rgb(200, 90, 240), dark = rgb(50, 15, 65);
    const float fade = clamp01((dur - t) / 400.f);
    // jorro lançado por quem usa
    const float travel = 260.f;
    if (t < travel) {
        float u = t / travel;
        PointF p = lerp(sc.A, PointF(sc.B.x, sc.B.y - sc.halfB - 30.f * k), easeOut(u));
        cv.glow(p, 6.f * k, toxic, 0.8f);
        cv.disc(p, 3.f * k, 3.f * k, 0.f, dark, 0.9f, false);
    }
    // gotas pesadas caindo
    for (int i = 0; i < 10; ++i) {
        float a = t - travel - i * 45.f;
        if (a < 0.f) continue;
        float fallT = 220.f;
        float x = sc.B.x + srnd(fx.seed, i, 1) * (sc.halfB + 6.f * k);
        float y0 = sc.B.y - sc.halfB - 30.f * k;
        float yEnd = sc.B.y + srnd(fx.seed, i, 2) * sc.halfB * 0.8f;
        if (a < fallT) {
            float u = easeIn(a / fallT);
            PointF p(x, y0 + (yEnd - y0) * u);
            bv.taper({ p, PointF(p.x, p.y - 8.f * k) }, 3.4f * k, 0.8f * k, toxic, 0.8f, false);
            bv.disc(p, 2.f * k, 2.6f * k, 0.f, dark, 0.95f, false);
            continue;
        }
        float h = a - fallT;
        if (h < 200.f) {
            float v = h / 200.f;
            bv.disc(PointF(x, yEnd), (2.f + 4.f * v) * k, (1.f + 2.f * v) * k, 0.f, toxic, 0.8f * (1.f - v), false);
        }
    }
    float s = clamp01((t - travel - 150.f) / 300.f) * fade;
    if (s > 0.f) {
        // brilho doente pulsando no corpo
        float pulse = 0.7f + 0.3f * std::sin(t * 0.015f);
        bv.glow(sc.B, sc.halfB * 1.3f, glowC, 0.35f * s * pulse);
        bv.shade(sc.B, sc.halfB * 0.8f, sc.halfB, dark, 0.25f * s);
        // bolhas subindo
        for (int i = 0; i < 8; ++i) {
            float u = std::fmod(t / 600.f + rnd(fx.seed, i, 4), 1.f);
            PointF p(sc.B.x + srnd(fx.seed, i, 5) * sc.halfB * 0.7f + std::sin(u * 7.f + i) * 2.f * k,
                     sc.B.y + sc.halfB * 0.6f - u * sc.halfB * 1.8f);
            float r = (1.5f + 2.f * u) * k;
            bv.disc(p, r, r, 0.f, toxic, 0.8f * bump(u) * s, false);
            bv.glow(PointF(p.x - r * 0.3f, p.y - r * 0.35f), r * 0.45f, WHITE, 0.6f * bump(u) * s);
        }
        groundMark(cv, Mat::Poison, feetB, sc.halfB + 6.f * k, 0.5f * s, fx.seed);
        cv.light(sc.B, toxic, (int)(3 * s));
    }
}

// Venoshock: feixe de veneno roxo disparado em linha reta com descargas verde-ácidas correndo por ele e choque na ponta
void fxMv_venoshock(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color venom = rgb(170, 60, 220), core = rgb(240, 200, 255), zap = rgb(170, 240, 80);
    const float shoot = 200.f;
    float head = easeOut(clamp01(t / shoot));
    float env = clamp01((dur - t) / 300.f);
    PointF tipP = lerp(sc.from, sc.end, head);
    // corpo do feixe
    std::vector<PointF> pts;
    std::vector<float> ws;
    for (int i = 0; i <= 10; ++i) {
        float u = (float)i / 10.f;
        float wav = std::sin(u * 18.f - t * 0.04f) * 1.4f * k;
        PointF p = lerp(sc.from, tipP, u);
        pts.emplace_back(p.x + perp.x * wav, p.y + perp.y * wav);
        ws.push_back((7.f + 3.f * std::sin(u * 9.f + t * 0.02f)) * k);
    }
    softStrip(cv, pts, ws, venom, 0.7f * env);
    cv.polyline(pts, 2.6f * k, core, 0.85f * env, true);
    cv.glow(sc.from, 10.f * k, venom, 0.6f * env);
    // descargas correndo pelo feixe
    for (int j = 0; j < 3; ++j) {
        float u = std::fmod(t / 260.f + j / 3.f, 1.f) * head;
        PointF a = lerp(sc.from, sc.end, std::max(0.f, u - 0.12f));
        PointF b = lerp(sc.from, sc.end, u);
        drawLightning(cv, jagged(a, b, fx.seed + (uint32_t)(t / 40.f) + j * 7u, 5.f * k, 5), zap, 0.85f * env, k);
    }
    // choque na ponta
    if (head > 0.98f) {
        float a = t - shoot;
        float pulse = std::fmod(a, 220.f) / 220.f;
        cv.glow(sc.end, 14.f * k, venom, 0.6f * env);
        cv.ring(sc.end, (4.f + 14.f * pulse) * k, 2.5f * k * (1.f - pulse) + 0.5f * k, zap, 0.7f * (1.f - pulse) * env, 0.6f);
        drawLightning(cv, jagged(sc.end, PointF(sc.end.x + srnd(fx.seed, (uint32_t)(t / 60.f), 3) * 14.f * k, sc.end.y + 10.f * k), fx.seed + (uint32_t)(t / 60.f), 4.f * k, 4), zap, 0.7f * env, k);
        groundMark(cv, Mat::Poison, PointF(sc.end.x, sc.end.y + 8.f * k), 12.f * k, 0.55f * env, fx.seed);
        cv.light(sc.end, venom, (int)(4 * env));
    }
    cv.light(lerp(sc.from, tipP, 0.5f), venom, (int)(3 * env));
}

// Agility: quem usa fica veloz; vultos rosados dele aparecem dos lados e linhas de velocidade giram em volta rente ao chão
void fxMv_agility(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color pink = rgb(240, 120, 190), pale = rgb(255, 210, 235);
    // vultos (pós-imagens) para os lados
    for (int i = 0; i < 4; ++i) {
        float ph = std::fmod(t / 380.f + i * 0.25f, 1.f);
        float side = (i % 2 ? 1.f : -1.f);
        PointF g(sc.A.x + side * (6.f + 14.f * ph) * k, sc.A.y);
        sv.disc(g, sc.halfA * 0.6f, sc.halfA * 0.95f, 0.f, pink, 0.25f * (1.f - ph) * env, false);
        sv.glow(g, sc.halfA * 0.8f, pink, 0.2f * (1.f - ph) * env);
    }
    // linhas de velocidade girando em volta
    float R = sc.halfA + 10.f * k;
    for (int s = 0; s < 5; ++s) {
        float base = t * 0.02f + s * 1.256f;
        float yOff = (srnd(fx.seed, s, 1) * 0.6f) * sc.halfA;
        std::vector<PointF> arcPts;
        for (int i = 0; i <= 6; ++i) {
            float ang = base - i * 0.18f;
            arcPts.emplace_back(sc.A.x + std::cos(ang) * R, sc.A.y + yOff + std::sin(ang) * R * 0.35f);
        }
        float front = std::sin(base) > 0.f ? 1.f : 0.5f;
        sv.taper(arcPts, 3.f * k, 0.4f * k, pink, 0.9f * env * front, true);
        sv.taper(arcPts, 1.4f * k, 0.3f * k, pale, 0.8f * env * front, true);
    }
    // traços retos riscando para trás
    for (int i = 0; i < 6; ++i) {
        float ph = std::fmod(t / 260.f + rnd(fx.seed, i, 2), 1.f);
        float y = sc.A.y + srnd(fx.seed, i, 3) * sc.halfA;
        float x0 = sc.A.x + (srnd(fx.seed, i, 4) * 0.5f + 1.2f * (ph - 0.5f)) * sc.halfA * 2.f;
        sv.taper({ PointF(x0, y), PointF(x0 - 16.f * k, y) }, 2.6f * k, 0.3f * k, pink, bump(ph) * env, true);
    }
    sv.groundLight(feet, R * 1.1f, pink, 0.3f * env);
    sv.light(sc.A, pink, (int)(2 * env));
}

// Amnesia: uma névoa rosada gira em espiral sobre a cabeça e se dissolve, como se a mente se esvaziasse; brilhinhos escapam
void fxMv_amnesia(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 250.f) * clamp01((dur - t) / 400.f);
    const Color pink = rgb(235, 110, 190), haze = rgb(250, 200, 230), deep = rgb(150, 60, 140);
    const PointF over(sc.Atop.x, sc.Atop.y - 10.f * k);
    float dissolve = clamp01((t - 500.f) / 600.f);
    // espiral de névoa
    std::vector<PointF> spiral;
    for (int i = 0; i <= 24; ++i) {
        float u = (float)i / 24.f;
        float ang = u * 3.f * 2.f * PI + t * 0.008f;
        float r = (2.f + 13.f * u) * k * (1.f + 0.4f * dissolve);
        spiral.emplace_back(over.x + std::cos(ang) * r, over.y + std::sin(ang) * r * 0.5f - dissolve * 6.f * k);
    }
    sv.polyline(spiral, 3.f * k, deep, 0.45f * env * (1.f - dissolve), false);
    sv.polyline(spiral, 1.8f * k, pink, 0.8f * env * (1.f - dissolve), true);
    for (int i = 0; i < 5; ++i) {
        float ang = i * 1.256f + t * 0.004f;
        PointF p(over.x + std::cos(ang) * 10.f * k, over.y + std::sin(ang) * 4.f * k);
        sv.cloud(p, (6.f + 4.f * dissolve) * k, ang, i, haze, 0.3f * env * (1.f - dissolve * 0.7f), false);
    }
    sv.glow(over, 14.f * k, pink, 0.35f * env);
    // brilhos escapando quando a névoa se desfaz
    for (int i = 0; i < 8; ++i) {
        float a = t - 500.f - i * 50.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 650.f);
        if (u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        PointF p(over.x + std::cos(ang) * (4.f + 22.f * easeOut(u)) * k, over.y + std::sin(ang) * (2.f + 10.f * easeOut(u)) * k - u * 10.f * k);
        sv.glow(p, 2.6f * k, pink, (1.f - u) * env);
        sv.glow(p, 1.f * k, WHITE, (1.f - u) * env);
    }
    sv.light(sc.A, pink, (int)(2 * env));
}
