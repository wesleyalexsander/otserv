// lote 03: golpes dragão e elétricos (Throat Chop .. Nuzzle)

// Throat Chop: sombra se junta na mão, que vira lâmina escura e corta na horizontal a garganta do alvo; um anel sombrio
// aperta o pescoço e fiapos de sombra escapam
void fxMv_throat_chop(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color dark = rgb(38, 20, 50), edge = rgb(150, 80, 215), hot = rgb(232, 205, 255);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF neck(sc.B.x, sc.B.y - sc.halfB * 0.45f);
    const float wind = 220.f, swing = 110.f;

    // sombra se juntando na mão de quem ataca
    if (t < wind + 80.f) {
        float u = clamp01(t / wind);
        float out = clamp01(1.f - (t - wind) / 80.f);
        PointF hand(sc.A.x + dir.x * 8.f * k, sc.A.y + dir.y * 6.f * k - 4.f * k);
        for (int i = 0; i < 7; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI + t * 0.004f;
            float r = (16.f - 12.f * u) * k * (0.7f + 0.3f * rnd(fx.seed, i, 2));
            PointF p(hand.x + std::cos(ang) * r, hand.y + std::sin(ang) * r * 0.7f);
            cv.cloud(p, (3.f + 2.f * u) * k, ang, i, dark, 0.55f * u * out, false);
        }
        cv.glow(hand, 7.f * k * (0.3f + 0.7f * u), edge, 0.6f * u * out);
    }

    // lâmina da mão varrendo a garganta
    float a = t - wind;
    if (a >= 0.f && a < swing + 200.f) {
        float u = easeOut(clamp01(a / swing));
        float fade = clamp01(1.f - (a - swing) / 200.f);
        float side = dir.x >= 0.f ? 1.f : -1.f;
        float w = std::max(sc.halfB * 1.3f, 18.f * k);
        PointF s0(neck.x - side * w, neck.y - 4.f * k);
        PointF s1(neck.x + side * w, neck.y + 3.f * k);
        PointF head = lerp(s0, s1, u);
        std::vector<PointF> pts;
        for (int i = 0; i < 8; ++i) pts.push_back(lerp(s0, head, 1.f - i / 7.f));
        cv.taper(pts, 8.f * k, 1.f * k, dark, 0.85f * fade, false);
        cv.taper(pts, 4.5f * k, 0.6f * k, edge, 0.9f * fade);
        cv.taper(pts, 2.f * k, 0.3f * k, hot, 0.9f * fade);
    }

    // impacto na garganta
    float h = t - wind - swing * 0.6f;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        if (h < 70.f) {
            cv.glow(neck, 18.f * k, edge, 0.7f * (1.f - h / 70.f));
            cv.glow(neck, 6.f * k, hot, 1.f - h / 70.f);
        }
        // anel que se fecha em volta do pescoço
        float rr = (22.f - 14.f * easeOut(v)) * k;
        cv.ring(neck, rr, 4.f * k, dark, 0.7f * (1.f - v), 0.45f, 0.f, 0.f, false);
        cv.ring(neck, rr, 2.5f * k, edge, 0.8f * (1.f - v), 0.45f);
        // fiapos de sombra escapando para os lados e subindo
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((h - i * 25.f) / 450.f);
            if (u <= 0.f) continue;
            float side = i % 2 ? 1.f : -1.f;
            PointF p(neck.x + side * (6.f + 16.f * easeOut(u)) * k, neck.y - u * 14.f * k + srnd(fx.seed, i, 3) * 4.f * k);
            cv.cloud(p, (3.f + 5.f * u) * k, i + u, i, dark, 0.5f * bump(u), false);
        }
        cv.sparks(neck, fx.seed + 7u, 8, h, 380.f, 0.11f, edge, 0.3f);
        cv.light(neck, edge, (int)(3 * (1.f - v)));
    }
}

// Breaking Swipe: uma cauda de energia dracônica varre o cone de um lado ao outro, rachando o chão e levantando lascas
// de pedra por onde passa
void fxMv_breaking_swipe(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color core = rgb(150, 245, 235), outer = fx.color, deep = rgb(70, 40, 150);
    const PointF F = sc.from;
    const PointF d(sc.end.x - F.x, sc.end.y - F.y);
    const float Lw = std::max(sc.S, length(d));
    const float base = std::atan2(d.y, d.x);
    const float start = 140.f, sweep = 380.f;
    const float spanA = 0.75f;
    auto polar = [&](float ang, float r) { return PointF(F.x + std::cos(ang) * r, F.y + std::sin(ang) * r * 0.75f); };

    // carga: brilho na boca de saída
    if (t < start + 80.f) {
        float u = clamp01(t / start);
        cv.glow(F, (6.f + 8.f * u) * k, outer, 0.6f * u);
        cv.glow(F, 3.f * k, core, 0.8f * u);
    }

    float u = clamp01((t - start) / sweep);
    float cur = base - spanA + 2.f * spanA * easeOut(u);
    float fade = clamp01(1.f - (t - start - sweep) / 220.f);
    if (t >= start && fade > 0.f) {
        // crescente: arco com rastro atrás da ponta, em três raios
        for (int layer = 0; layer < 3; ++layer) {
            float r = Lw * (0.45f + 0.25f * layer);
            std::vector<PointF> pts;
            for (int i = 0; i < 9; ++i) {
                float ang = cur - (float)i / 8.f * 0.9f;
                if (ang < base - spanA) ang = base - spanA;
                pts.push_back(polar(ang, r));
            }
            float w = (10.f - 2.f * layer) * k;
            cv.taper(pts, w * 1.6f, 1.f * k, deep, 0.45f * fade, false);
            cv.taper(pts, w, 1.f * k, outer, 0.8f * fade);
            cv.taper(pts, w * 0.35f, 0.4f * k, core, 0.9f * fade);
        }
        cv.light(polar(cur, Lw * 0.7f), outer, (int)(4 * fade));
    }

    // rachaduras e lascas onde a varredura passou
    for (int c = 0; c < 5; ++c) {
        float ca = base - spanA * 0.8f + 1.6f * spanA * (c + 0.5f) / 5.f;
        float passed = (ca - (base - spanA)) / (2.f * spanA);
        float hitT = start + sweep * (1.f - std::sqrt(std::max(0.f, 1.f - passed)));
        float age = t - hitT;
        if (age < 0.f) continue;
        float vis = clamp01(age / 120.f) * clamp01((fx.duration - t) / 300.f);
        PointF p0 = polar(ca, Lw * 0.4f), p1 = polar(ca + srnd(fx.seed, c, 1) * 0.12f, Lw * (0.85f + 0.15f * rnd(fx.seed, c, 2)));
        std::vector<PointF> crack = jagged(p0, p1, fx.seed + c * 11u, 3.f * k, 6);
        cv.polyline(crack, 3.f * k, rgb(45, 32, 40), 0.7f * vis, false);
        cv.polyline(crack, 1.2f * k, outer, 0.6f * vis * clamp01(1.f - age / 500.f));
        burst(cv, Mat::Rock, fx.color, polar(ca, Lw * 0.7f), fx.seed + 40u + c, age, 4, 560.f, 0.09f, 1.5f, 0.65f, polar(ca, Lw * 0.7f).y + 4.f * k);
    }
}

// Dragon Breath: sopro de fogo dracônico verde-azulado que sai da boca e abre em cone, com névoa roxa e estalos de
// energia que ficam no chão (prende o alvo)
void fxMv_dragon_breath(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color core = rgb(170, 255, 215), mid = rgb(70, 210, 190), outer = fx.color;
    const PointF F = sc.from;
    const PointF d(sc.end.x - F.x, sc.end.y - F.y);
    const float Lw = std::max(sc.S, length(d));
    const PointF dir(d.x / Lw, d.y / Lw), perp(-dir.y, dir.x);
    const float spread = sc.S * 1.1f;
    const float emitEnd = 760.f, life = 520.f;

    // boca acesa
    if (t < emitEnd + 100.f) {
        float a = clamp01(t / 80.f) * clamp01(1.f - (t - emitEnd) / 100.f);
        cv.glow(F, 12.f * k, mid, 0.6f * a);
        cv.glow(F, 4.f * k, core, 0.9f * a);
        cv.light(F, mid, 3);
    }
    // nuvens de chama soprada
    for (int i = 0; i < 28; ++i) {
        float birth = rnd(fx.seed, i, 1) * emitEnd;
        float a = t - birth;
        if (a < 0.f || a > life) continue;
        float u = a / life;
        float e = easeOut(u);
        float lane = srnd(fx.seed, i, 2);
        PointF p(F.x + dir.x * Lw * e + perp.x * lane * spread * e, F.y + dir.y * Lw * e + perp.y * lane * spread * e * 0.8f - u * 6.f * k);
        float r = (4.f + 10.f * e) * k;
        Color c = mix(core, outer, u * 1.2f);
        cv.cloud(p, r, i + u * 2.f, i, c, 0.65f * bump(std::min(1.f, u * 1.4f + 0.05f)), true);
        if (i % 3 == 0) cv.glow(p, r * 0.4f, core, 0.5f * (1.f - u));
    }
    // fumaça roxa escura que fica pairando
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((t - 300.f - i * 60.f) / 900.f);
        if (u <= 0.f || u >= 1.f) continue;
        float s = (0.35f + 0.6f * rnd(fx.seed, i, 4));
        PointF p(F.x + dir.x * Lw * s + perp.x * srnd(fx.seed, i, 5) * spread * s, F.y + dir.y * Lw * s - u * 10.f * k);
        cv.cloud(p, (6.f + 8.f * u) * k, i + u, i, rgb(60, 35, 85), 0.35f * bump(u), false);
    }
    // estalos de energia no chão (paralisa)
    for (int i = 0; i < 7; ++i) {
        float s = 0.4f + 0.6f * rnd(fx.seed, i, 6);
        float at = 250.f + s * 500.f;
        float a = t - at;
        if (a < 0.f || a > 700.f) continue;
        PointF g(F.x + dir.x * Lw * s + perp.x * srnd(fx.seed, i, 7) * spread * s, F.y + dir.y * Lw * s + perp.y * srnd(fx.seed, i, 7) * spread * s + 10.f * k);
        float flick = (std::sin(a * 0.06f + i * 2.f) > 0.f) ? 1.f : 0.35f;
        float v = 1.f - a / 700.f;
        cv.groundLight(g, 10.f * k, mid, 0.4f * v);
        uint32_t sd = fx.seed + i * 17u + (uint32_t)(a / 60.f) * 7u;
        std::vector<PointF> zz = jagged(PointF(g.x - 6.f * k, g.y), PointF(g.x + 6.f * k, g.y - 3.f * k), sd, 2.5f * k, 4);
        cv.polyline(zz, 2.5f * k, rgb(200, 120, 255), 0.8f * v * flick);
    }
}

// Dragon Claw: três garras de energia descem em curva e rasgam o alvo na diagonal, deixando talhos brilhantes
// azul-esverdeados que esfriam para o roxo
void fxMv_dragon_claw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color core = rgb(160, 255, 235), outer = fx.color, deep = rgb(55, 30, 110);
    const PointF B = sc.B;
    const float R = std::max(sc.halfB * 1.1f, 16.f * k);
    const float reach = 160.f;

    // garras chegando por cima (três pontas curvas)
    if (t < reach + 40.f) {
        float u = easeIn(clamp01(t / reach));
        for (int j = 0; j < 3; ++j) {
            float off = (j - 1) * 7.f * k;
            PointF tip(B.x + R * 0.9f - u * R * 0.4f + off, B.y - R * 1.6f + u * R * 0.7f);
            std::vector<PointF> pts;
            for (int i = 0; i < 6; ++i) {
                float s = i / 5.f;
                pts.emplace_back(tip.x + s * 10.f * k, tip.y - s * 14.f * k + s * s * 6.f * k);
            }
            cv.taper(pts, 4.f * k, 1.f * k, outer, 0.8f * u);
            cv.glow(tip, 3.f * k, core, 0.9f * u);
        }
    }
    // talhos: cada um cresce de cima-direita para baixo-esquerda
    for (int j = 0; j < 3; ++j) {
        float a = t - reach - j * 45.f;
        if (a < 0.f) continue;
        float grow = easeOut(clamp01(a / 90.f));
        float v = clamp01((a - 90.f) / 520.f);
        float off = (j - 1) * 9.f * k;
        PointF s0(B.x + R * 0.8f + off, B.y - R * 0.9f + off * 0.3f);
        PointF s1(B.x - R * 0.8f + off, B.y + R * 0.8f + off * 0.3f);
        PointF head = lerp(s0, s1, grow);
        std::vector<PointF> pts;
        for (int i = 0; i < 7; ++i) {
            float s = 1.f - i / 6.f;
            PointF p = lerp(s0, head, s);
            float bow = std::sin(s * grow * PI) * 4.f * k;
            pts.emplace_back(p.x + bow, p.y + bow * 0.4f);
        }
        Color c = mix(core, outer, v);
        cv.taper(pts, 9.f * k, 2.f * k, deep, 0.5f * (1.f - v), false);
        cv.taper(pts, 5.5f * k, 1.f * k, c, 0.95f * (1.f - v));
        cv.taper(pts, 2.2f * k, 0.5f * k, WHITE, 0.8f * (1.f - v) * (1.f - v));
        if (a < 60.f) cv.glow(head, 10.f * k, core, 0.8f * (1.f - a / 60.f));
    }
    float h = t - reach;
    if (h >= 0.f) {
        float v = clamp01(h / 480.f);
        if (h < 80.f) cv.glow(B, 22.f * k, outer, 0.5f * (1.f - h / 80.f));
        cv.sparks(B, fx.seed + 3u, 10, h, 420.f, 0.13f, core, 0.35f);
        cv.light(B, outer, (int)(4 * (1.f - v)));
    }
}

// Dragon Dance: duas fitas de energia (uma rubra, uma azul) sobem em espiral em volta de quem dança, com anéis no
// chão e brasas subindo; termina num lampejo de força
void fxMv_dragon_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.2f;
    const PointF A = sc.A;
    const float half = std::max(sc.halfA, 12.f * k);
    const PointF feet(A.x, A.y + half);
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 250.f) * clamp01((dur - t) / 350.f);
    const Color ribbon[2] = { rgb(255, 90, 70), rgb(90, 130, 255) };

    // anéis pulsando no chão
    for (int r = 0; r < 3; ++r) {
        float u = std::fmod(t / 700.f + r / 3.f, 1.f);
        sv.ring(feet, (8.f + 22.f * u) * k, 2.5f * k, fx.color, 0.6f * env * (1.f - u), 0.4f);
    }
    sv.groundLight(feet, 26.f * k, fx.color, 0.45f * env);

    // fitas em espiral subindo
    float grow = easeOut(clamp01(t / 500.f));
    for (int j = 0; j < 2; ++j) {
        std::vector<PointF> pts;
        for (int i = 0; i < 16; ++i) {
            float s = 1.f - i / 15.f;
            float ang = t * 0.009f + s * 7.f + j * PI;
            float rr = (14.f + 3.f * std::sin(t * 0.006f + s * 4.f)) * k;
            pts.emplace_back(A.x + std::cos(ang) * rr, feet.y - s * half * 2.6f * grow + std::sin(ang) * rr * 0.35f);
        }
        sv.taper(pts, 7.f * k, 1.5f * k, ribbon[j], 0.85f * env);
        sv.taper(pts, 2.5f * k, 0.5f * k, mix(ribbon[j], WHITE, 0.6f), 0.8f * env);
        sv.glow(pts[0], 6.f * k, ribbon[j], 0.8f * env);
    }
    // brasas subindo
    for (int i = 0; i < 12; ++i) {
        float cyc = 650.f + 300.f * rnd(fx.seed, i, 1);
        float u = std::fmod(t + rnd(fx.seed, i, 2) * cyc, cyc) / cyc;
        PointF p(A.x + srnd(fx.seed, i, 3) * 16.f * k + std::sin(u * 6.f + i) * 3.f * k, feet.y - u * half * 2.8f);
        sv.glow(p, 2.5f * k, i % 2 ? ribbon[0] : ribbon[1], 0.9f * env * bump(u));
    }
    sv.glow(A, half * 1.3f, fx.color, 0.25f * env * (0.8f + 0.2f * std::sin(t * 0.02f)));
    sv.light(A, fx.color, (int)(4 * env));

    // lampejo final: três riscos subindo rápido
    float f = t - (dur - 520.f);
    if (f >= 0.f && f < 400.f) {
        float u = f / 400.f;
        for (int i = -1; i <= 1; ++i) {
            PointF top(A.x + i * 9.f * k, sc.Atop.y - easeOut(u) * 26.f * k);
            PointF bot(top.x, top.y + 22.f * k);
            sv.taper({ top, bot }, 4.f * k, 0.5f * k, ribbon[(i + 2) % 2], 0.9f * (1.f - u));
        }
        if (f < 90.f) sv.glow(A, half * 1.6f, WHITE, 0.35f * (1.f - f / 90.f));
    }
}

// Dragon Darts: dois dardos escuros com cauda verde-água saem em sequência, ziguezagueando, e espetam o alvo com
// pequenos estouros
void fxMv_dragon_darts(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color tail = rgb(90, 230, 210), body = rgb(60, 40, 120), glint = rgb(200, 255, 245);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(140.f, L / k * 1.4f);
    const float ang = std::atan2(d.y, d.x);

    for (int e = 0; e < 2; ++e) {
        float a = t - e * 190.f;
        if (a < 0.f) continue;
        float side = e == 0 ? 1.f : -1.f;
        PointF target(sc.B.x + perp.x * side * sc.halfB * 0.3f, sc.B.y + perp.y * side * sc.halfB * 0.3f);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.A, target, u);
            float wv = std::sin(u * PI * 2.f) * side * 7.f * k * (1.f - u);
            return PointF(p.x + perp.x * wv, p.y + perp.y * wv);
        };
        if (a < 50.f) cv.glow(sc.A, 9.f * k, tail, 0.7f * (1.f - a / 50.f));
        if (a < travel) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 14.f, 8), 9.f * k, fx.color, tail, glint, 1.f);
            cv.disc(p, 7.f * k, 2.8f * k, ang, darker(body, 0.6f), 0.95f);
            cv.disc(p, 5.5f * k, 1.8f * k, ang, body, 1.f);
            cv.glow(PointF(p.x + dir.x * 4.f * k, p.y + dir.y * 4.f * k), 2.5f * k, glint, 0.9f);
            cv.light(p, tail, 2);
            continue;
        }
        float h = a - travel;
        if (h > 520.f) continue;
        float v = h / 520.f;
        if (h < 60.f) {
            cv.glow(target, 16.f * k, tail, 0.7f * (1.f - h / 60.f));
            cv.glow(target, 5.f * k, glint, 1.f - h / 60.f);
        }
        cv.ring(target, (4.f + 14.f * easeOut(v)) * k, 2.5f * k, tail, 0.7f * (1.f - v), 0.6f);
        cv.sparks(target, fx.seed + e * 13u, 7, h, 360.f, 0.12f, tail, 0.4f);
        // dardo cravado, apagando
        PointF stuck(target.x - dir.x * 3.f * k, target.y - dir.y * 3.f * k);
        cv.disc(stuck, 6.f * k, 2.2f * k, ang, body, 0.9f * clamp01(1.f - v * 1.6f));
    }
}

// Dragon Hammer: uma massa de energia dracônica se forma acima do alvo e desce como martelo, afundando o chão com
// rachaduras, poeira e lascas de pedra
void fxMv_dragon_hammer(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color core = rgb(185, 235, 255), outer = fx.color, deep = rgb(45, 25, 95);
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    const float form = 300.f, fall = 150.f;
    const PointF high(sc.B.x, sc.B.y - sc.halfB - 46.f * k);
    const PointF hitP(sc.B.x, sc.B.y - sc.halfB * 0.6f);

    // sombra do martelo crescendo no chão
    if (t < form + fall) {
        float u = clamp01(t / (form + fall));
        cv.shade(feet, (6.f + 14.f * u) * k, (3.f + 6.f * u) * k, rgb(20, 10, 30), 0.45f * u);
    }
    // forma e queda
    if (t < form + fall + 30.f) {
        float g = easeOut(clamp01(t / form));
        float u = easeIn(clamp01((t - form) / fall));
        PointF p = lerp(high, hitP, u);
        // energia se juntando em volta
        if (t < form) {
            for (int i = 0; i < 6; ++i) {
                float ang = i / 6.f * 2.f * PI + t * 0.01f;
                float r = (26.f - 18.f * g) * k;
                cv.glow(PointF(p.x + std::cos(ang) * r, p.y + std::sin(ang) * r * 0.6f), 3.f * k, outer, 0.8f * g);
            }
        }
        // rastro de queda
        if (u > 0.f) {
            for (int i = -2; i <= 2; ++i) {
                PointF a(p.x + i * 6.f * k, p.y - 10.f * k), b(p.x + i * 6.f * k, p.y - (16.f + 30.f * u) * k);
                cv.taper({ a, b }, 3.f * k, 0.5f * k, outer, 0.6f * u);
            }
        }
        float rx = 17.f * k * g, ry = 11.f * k * g;
        cv.glow(p, rx * 1.6f, outer, 0.45f * g);
        cv.disc(p, rx, ry, 0.f, deep, 0.9f * g);
        cv.disc(p, rx * 0.82f, ry * 0.75f, 0.f, outer, 0.85f * g, true);
        cv.disc(PointF(p.x - rx * 0.25f, p.y - ry * 0.3f), rx * 0.35f, ry * 0.25f, 0.f, core, 0.8f * g, true);
        cv.light(p, outer, 3);
    }
    // impacto
    float h = t - form - fall;
    if (h >= 0.f) {
        float v = clamp01(h / 700.f);
        float mark = clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 350.f);
        groundMark(cv, Mat::Ground, feet, 18.f * k, 0.8f * mark, fx.seed);
        for (int c = 0; c < 6; ++c) {
            float ang = c / 6.f * 2.f * PI + srnd(fx.seed, c, 1) * 0.3f;
            float len = (16.f + 12.f * rnd(fx.seed, c, 2)) * k * easeOut(clamp01(h / 120.f));
            PointF e(feet.x + std::cos(ang) * len, feet.y + std::sin(ang) * len * 0.45f);
            cv.polyline(jagged(feet, e, fx.seed + c * 5u, 2.5f * k, 5), 3.f * k, rgb(40, 28, 30), 0.75f * mark, false);
        }
        if (h < 80.f) {
            cv.glow(hitP, 34.f * k, outer, 0.7f * (1.f - h / 80.f));
            cv.glow(hitP, 12.f * k, core, 1.f - h / 80.f);
        }
        cv.ring(feet, (8.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 1.f * k, outer, 0.8f * (1.f - v), 0.42f);
        cv.ring(feet, (4.f + 26.f * easeOut(v)) * k, 2.5f * k, core, 0.6f * (1.f - v), 0.42f);
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((h - (i % 3) * 25.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(feet.x + std::cos(ang) * (6.f + 26.f * easeOut(u)) * k, feet.y + std::sin(ang) * (3.f + 11.f * easeOut(u)) * k - u * 10.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(170, 155, 140), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(feet.x, feet.y - 3.f * k), fx.seed + 9u, h, 8, 620.f, 0.1f, 1.8f, 0.7f, feet.y);
        cv.light(hitP, outer, (int)(6 * (1.f - v)));
    }
}

// Dragon Rage: bola de fogo dracônico (roxo por fora, rosa e branco no miolo) voa até o alvo e vira uma coluna de
// chamas que gira em volta dele, deixando o chão queimado
void fxMv_dragon_rage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color outer = rgb(120, 60, 235), mid = rgb(255, 95, 170), core = rgb(255, 225, 245);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(200.f, L / k * 1.3f);
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    const float ang = std::atan2(d.y, d.x);
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * std::min(L * 0.15f, 14.f * k);
        return p;
    };

    if (t < travel) {
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 10), 20.f * k, outer, mid, core, 1.f);
        for (int i = 0; i < 4; ++i) {
            float sw = ang + PI * 0.5f + std::sin(t * 0.03f + i * 1.7f) * 0.4f;
            cv.flame(PointF(p.x + srnd(fx.seed, i, 1) * 3.f * k, p.y), (7.f - i) * k, (12.f - i * 1.5f) * k, sw, i < 2 ? outer : mid, 0.85f);
        }
        cv.glow(p, 14.f * k, outer, 0.55f);
        cv.glow(p, 4.f * k, core, 1.f);
        cv.light(p, outer, 3);
        return;
    }
    float h = t - travel;
    float dur = (float)fx.duration - travel;
    float v = clamp01(h / dur);
    float env = clamp01(1.f - (h - dur * 0.55f) / (dur * 0.45f));
    scorch(cv, PointF(feet.x, feet.y - 1.f * k), 16.f * k, clamp01(h / 120.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    if (h < 80.f) {
        cv.glow(sc.B, 30.f * k, outer, 0.7f * (1.f - h / 80.f));
        cv.glow(sc.B, 10.f * k, core, 1.f - h / 80.f);
    }
    cv.groundLight(feet, 28.f * k, outer, 0.5f * env);
    // coluna de chamas girando em volta do alvo
    for (int i = 0; i < 12; ++i) {
        float a = i / 12.f * 2.f * PI + h * 0.008f;
        float r = (12.f + 4.f * std::sin(h * 0.01f + i)) * k;
        float lift = std::fmod(h * 0.06f + i * 7.f, 30.f);
        PointF p(feet.x + std::cos(a) * r, feet.y - 4.f * k - lift * k + std::sin(a) * r * 0.4f);
        float heat = 1.f - lift / 30.f;
        Color c = mix(outer, mid, heat);
        bool front = std::sin(a) > 0.f;
        cv.flame(p, (5.f + 3.f * heat) * k, (10.f + 6.f * heat) * k, std::cos(a) * 0.3f, c, env * (front ? 0.95f : 0.55f));
    }
    cv.flame(PointF(feet.x, feet.y - 18.f * k), 9.f * k, 26.f * k * (0.6f + 0.4f * env), 0.f, mid, 0.5f * env);
    cv.glow(PointF(feet.x, feet.y - 16.f * k), 10.f * k, core, 0.5f * env);
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((h - 200.f - i * 90.f) / 700.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.cloud(PointF(feet.x + srnd(fx.seed, i, 4) * 8.f * k, feet.y - 30.f * k - u * 20.f * k), (5.f + 8.f * u) * k, u + i, i, rgb(50, 35, 60), 0.4f * bump(u), false);
    }
    cv.sparks(sc.B, fx.seed + 21u, 8, h, 500.f, 0.1f, mid, 0.6f);
    cv.light(sc.B, outer, (int)(5 * env * (1.f - v * 0.5f)));
}

// Dragon Rush: quem usa se envolve numa aura dracônica e investe como um cometa em cunha; o choque abre ondas,
// racha o chão e lança pedras
void fxMv_dragon_rush(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color outer = fx.color, core = rgb(175, 245, 255), deep = rgb(50, 25, 105);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float charge = 220.f, dash = 130.f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float halfA = std::max(sc.halfA, 12.f * k);

    // aura de carga em volta de quem usa
    if (t < charge + dash) {
        float u = clamp01(t / charge);
        for (int i = 0; i < 6; ++i) {
            float a = i / 6.f * 2.f * PI + t * 0.012f;
            PointF p(sc.A.x + std::cos(a) * halfA * 0.9f, sc.A.y + std::sin(a) * halfA * 0.7f);
            cv.cloud(p, (5.f + 3.f * u) * k, a, i, outer, 0.5f * u, true);
        }
        cv.glow(sc.A, halfA * 1.4f, outer, 0.4f * u);
        cv.light(sc.A, outer, 3);
    }
    // investida
    float a = t - charge;
    if (a >= 0.f && a < dash + 180.f) {
        float head = easeIn(clamp01(a / dash));
        float fade = clamp01(1.f - (a - dash) / 180.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        auto at = [&](float ms) { return lerp(sc.A, sc.B, easeIn(clamp01(ms / dash)) * 0.9f); };
        comet(cv, trailPath(at, std::min(a, dash), 12.f, 10), halfA * 1.8f, deep, outer, core, fade);
        // cunha: dois arcos na frente
        for (int s = -1; s <= 1; s += 2) {
            PointF tip(front.x + dir.x * 12.f * k, front.y + dir.y * 12.f * k);
            PointF back(front.x - dir.x * 6.f * k + perp.x * s * 14.f * k, front.y - dir.y * 6.f * k + perp.y * s * 12.f * k);
            cv.taper({ tip, lerp(tip, back, 0.5f), back }, 5.f * k, 1.f * k, core, 0.9f * fade);
        }
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 2) * halfA * 1.1f;
            PointF p0(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF p1(p0.x - dir.x * L * 0.5f * head, p0.y - dir.y * L * 0.5f * head);
            cv.taper({ p0, p1 }, 2.5f * k, 0.3f * k, outer, 0.7f * fade);
        }
    }
    // choque
    float h = t - charge - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 600.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
        if (h < 80.f) {
            cv.glow(hit, 34.f * k, outer, 0.75f * (1.f - h / 80.f));
            cv.glow(hit, 12.f * k, core, 1.f - h / 80.f);
        }
        cv.ring(hit, (8.f + 36.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 1.f * k, outer, 0.85f * (1.f - v), 0.6f);
        cv.ring(feetB, (6.f + 30.f * easeOut(v)) * k, 3.f * k, core, 0.5f * (1.f - v), 0.42f);
        float mark = clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 300.f);
        for (int c = 0; c < 4; ++c) {
            float ang = std::atan2(dir.y, dir.x) + srnd(fx.seed, c, 4) * 0.9f;
            PointF e(feetB.x + std::cos(ang) * 20.f * k, feetB.y + std::sin(ang) * 9.f * k);
            cv.polyline(jagged(feetB, e, fx.seed + c * 3u, 2.5f * k, 4), 3.f * k, rgb(40, 28, 32), 0.7f * mark, false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 11u, h, 7, 600.f, 0.11f, 1.7f, 0.6f, feetB.y);
        cv.sparks(hit, fx.seed + 12u, 8, h, 400.f, 0.14f, core, 0.3f);
        cv.light(hit, outer, (int)(6 * (1.f - v)));
    }
}

// Dragon Tail: uma cauda grossa de energia gira por trás de quem usa e chicoteia o alvo de lado, que é jogado para
// trás num rastro de vento
void fxMv_dragon_tail(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color outer = fx.color, core = rgb(170, 245, 240), deep = rgb(50, 30, 100);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(18.f * k, length(d));
    const PointF dir(d.x / std::max(1.f, length(d)), d.y / std::max(1.f, length(d)));
    const PointF perp(-dir.y, dir.x);
    const float base = std::atan2(d.y, d.x);
    const float swing = 300.f;

    float u = easeIn(clamp01(t / swing));
    float cur = base + PI * 1.1f * (1.f - u);
    float fade = clamp01(1.f - (t - swing) / 220.f);
    auto tailAt = [&](float ang, float s) {
        float bend = (1.f - u) * 0.6f;
        float aa = ang - bend * s;
        return PointF(sc.A.x + std::cos(aa) * L * s, sc.A.y + std::sin(aa) * L * s * 0.8f);
    };
    if (fade > 0.f) {
        // rastro do giro (leque que some)
        for (int g = 1; g <= 3; ++g) {
            float ga = cur + g * 0.28f * (1.f - u * 0.4f);
            std::vector<PointF> pts;
            for (int i = 0; i < 6; ++i) pts.push_back(tailAt(ga, 1.f - i / 5.f * 0.7f));
            cv.taper(pts, 5.f * k, 1.f * k, outer, 0.3f * fade / g);
        }
        std::vector<PointF> body;
        for (int i = 0; i < 10; ++i) body.push_back(tailAt(cur, 0.12f + 0.88f * i / 9.f));
        cv.taper(body, 13.f * k, 2.f * k, deep, 0.8f * fade, false);
        cv.taper(body, 9.f * k, 1.5f * k, outer, 0.85f * fade);
        cv.taper(body, 3.f * k, 0.5f * k, core, 0.8f * fade);
        cv.glow(body.back(), 5.f * k, core, 0.8f * fade);
    }
    // golpe: alvo empurrado para trás
    float h = t - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        if (h < 70.f) {
            cv.glow(sc.B, 26.f * k, outer, 0.65f * (1.f - h / 70.f));
            cv.glow(sc.B, 8.f * k, core, 1.f - h / 70.f);
        }
        std::vector<PointF> arc;
        float side = std::atan2(-perp.y, -perp.x);
        for (int i = 0; i <= 8; ++i) {
            float ang = side - 0.9f + 1.8f * i / 8.f;
            float rr = (10.f + 12.f * easeOut(v)) * k;
            arc.emplace_back(sc.B.x + std::cos(ang) * rr, sc.B.y + std::sin(ang) * rr * 0.8f);
        }
        cv.polyline(arc, 3.f * k, outer, 0.8f * (1.f - v));
        for (int i = 0; i < 7; ++i) {
            float lane = srnd(fx.seed, i, 1) * sc.halfB;
            float len = (14.f + 18.f * rnd(fx.seed, i, 2)) * k * easeOut(v);
            PointF p0(sc.B.x + perp.x * lane + dir.x * 6.f * k, sc.B.y + perp.y * lane + dir.y * 6.f * k);
            PointF p1(p0.x + dir.x * len, p0.y + dir.y * len);
            cv.taper({ p1, p0 }, 3.f * k, 0.4f * k, core, 0.7f * (1.f - v));
            cv.taper({ PointF(p1.x, p1.y + 1.f * k), PointF(p0.x, p0.y + 1.f * k) }, 3.5f * k, 0.4f * k, deep, 0.35f * (1.f - v), false);
        }
        PointF feetB(sc.B.x, sc.B.y + sc.halfB);
        for (int i = 0; i < 5; ++i) {
            float w = clamp01((h - i * 30.f) / 600.f);
            if (w <= 0.f) continue;
            PointF p(feetB.x + dir.x * (4.f + 20.f * easeOut(w)) * k + perp.x * srnd(fx.seed, i, 3) * 8.f * k,
                     feetB.y + dir.y * (4.f + 20.f * easeOut(w)) * k - w * 6.f * k);
            cv.cloud(p, (5.f + 7.f * w) * k, i + w, i, rgb(190, 178, 160), 0.5f * bump(w), false);
        }
        cv.light(sc.B, outer, (int)(4 * (1.f - v)));
    }
}

// Dual Chop: duas lâminas de mão endurecida descem em sequência (uma de cada lado, formando um X), com rastro em leque
// e lascas brilhantes a cada golpe
void fxMv_dual_chop(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color outer = fx.color, core = rgb(205, 240, 255), deep = rgb(45, 30, 95);
    const PointF B = sc.B;
    const float R = std::max(sc.halfB * 1.2f, 18.f * k);
    auto chop = [&](float start, float side, uint32_t salt) {
        float a = t - start;
        if (a < 0.f) return;
        float u = easeOut(clamp01(a / 110.f));
        float fade = clamp01(1.f - (a - 110.f) / 360.f);
        // pivô acima e para o lado; a lâmina gira de cima para baixo
        PointF piv(B.x + side * R * 0.9f, B.y - R * 1.1f);
        float a0 = side > 0.f ? PI * 0.95f : PI * 0.05f;
        float a1 = side > 0.f ? PI * 0.55f : PI * 0.45f;
        float cur = a0 + (a1 - a0) * u;
        for (int g = 0; g < 4; ++g) {
            float ga = cur - (a1 - a0) * 0.12f * g;
            PointF tip(piv.x + std::cos(ga) * R * 2.f, piv.y + std::sin(ga) * R * 2.f);
            PointF mid(piv.x + std::cos(ga) * R * 0.9f, piv.y + std::sin(ga) * R * 0.9f);
            float ga2 = g == 0 ? 1.f : 0.35f / g;
            cv.taper({ tip, mid }, (g == 0 ? 10.f : 6.f) * k, 3.f * k, g == 0 ? deep : outer, 0.75f * fade * ga2, g != 0);
            if (g == 0) {
                cv.taper({ tip, mid }, 5.f * k, 1.5f * k, outer, 0.9f * fade);
                cv.taper({ tip, mid }, 2.f * k, 0.6f * k, core, 0.9f * fade);
            }
        }
        float h = a - 90.f;
        if (h >= 0.f) {
            if (h < 60.f) {
                cv.glow(B, 22.f * k, outer, 0.6f * (1.f - h / 60.f));
                cv.glow(B, 7.f * k, core, 1.f - h / 60.f);
            }
            cv.sparks(B, fx.seed + salt, 7, h, 360.f, 0.13f, core, 0.4f);
        }
    };
    chop(80.f, 1.f, 3u);
    chop(300.f, -1.f, 17u);
    // marca em X que fica e some
    float x = t - 420.f;
    if (x >= 0.f) {
        float v = clamp01(x / 380.f);
        for (int s = -1; s <= 1; s += 2) {
            PointF p0(B.x + s * R * 0.6f, B.y - R * 0.6f), p1(B.x - s * R * 0.6f, B.y + R * 0.6f);
            cv.line(p0, p1, 4.f * k, outer, 0.7f * (1.f - v));
            cv.line(p0, p1, 1.6f * k, core, 0.8f * (1.f - v));
        }
        cv.light(B, outer, (int)(3 * (1.f - v)));
    }
}

// Glaive Rush: quem usa recua, junta energia e dispara numa estocada de lança longa e fina que atravessa o alvo;
// depois fica um contorno vermelho piscando nele (guarda aberta)
void fxMv_glaive_rush(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color outer = fx.color, core = rgb(220, 250, 255), edge = rgb(110, 230, 255);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(d.y, d.x);
    const float wind = 260.f, thrust = 90.f;
    const float halfA = std::max(sc.halfA, 12.f * k);

    // carga: linhas convergindo para quem usa
    if (t < wind + 40.f) {
        float u = clamp01(t / wind);
        for (int i = 0; i < 8; ++i) {
            float a = i / 8.f * 2.f * PI + rnd(fx.seed, i, 1);
            float r0 = (34.f - 22.f * u) * k, r1 = r0 + 10.f * k;
            PointF p0(sc.A.x + std::cos(a) * r0, sc.A.y + std::sin(a) * r0 * 0.7f);
            PointF p1(sc.A.x + std::cos(a) * r1, sc.A.y + std::sin(a) * r1 * 0.7f);
            cv.taper({ p0, p1 }, 2.5f * k, 0.5f * k, edge, 0.8f * u);
        }
        PointF tipA(sc.A.x + dir.x * halfA, sc.A.y + dir.y * halfA * 0.8f);
        cv.glow(tipA, (4.f + 8.f * u) * k, edge, 0.8f * u);
        cv.light(sc.A, edge, 2);
    }
    // estocada: lança atravessa o alvo e passa dele
    float a = t - wind;
    if (a >= 0.f && a < thrust + 260.f) {
        float head = easeOut(clamp01(a / thrust));
        float fade = clamp01(1.f - (a - thrust) / 260.f);
        PointF beyond(sc.B.x + dir.x * (sc.halfB * 1.6f + 10.f * k), sc.B.y + dir.y * (sc.halfB * 1.6f + 10.f * k));
        PointF tip = lerp(sc.A, beyond, head);
        PointF tailP(sc.A.x - dir.x * 8.f * k, sc.A.y - dir.y * 8.f * k);
        cv.taper({ tip, lerp(tip, tailP, 0.5f), tailP }, 9.f * k, 2.f * k, outer, 0.7f * fade);
        cv.taper({ tip, lerp(tip, tailP, 0.5f), tailP }, 3.f * k, 0.8f * k, core, 0.95f * fade);
        cv.disc(tip, 11.f * k, 3.2f * k, ang, edge, 0.9f * fade, true);
        cv.disc(tip, 6.f * k, 1.6f * k, ang, core, fade, true);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 2) * 10.f * k;
            PointF p0(tip.x - dir.x * 10.f * k + perp.x * lane, tip.y - dir.y * 10.f * k + perp.y * lane);
            PointF p1(p0.x - dir.x * L * 0.6f * head, p0.y - dir.y * L * 0.6f * head);
            cv.taper({ p0, p1 }, 2.5f * k, 0.3f * k, edge, 0.6f * fade);
        }
        cv.light(tip, edge, 4);
    }
    // perfuração no alvo
    float h = t - wind - thrust * 0.6f;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) {
            cv.glow(sc.B, 26.f * k, edge, 0.7f * (1.f - h / 70.f));
            cv.glow(sc.B, 9.f * k, core, 1.f - h / 70.f);
        }
        for (int r = 0; r < 2; ++r) {
            float rv = clamp01((h - r * 70.f) / 400.f);
            PointF c(sc.B.x + dir.x * (r * 10.f + 16.f * rv) * k, sc.B.y + dir.y * (r * 10.f + 16.f * rv) * k);
            cv.ring(c, (5.f + 14.f * easeOut(rv)) * k, 2.5f * k, edge, 0.75f * (1.f - rv), 0.5f);
        }
        cv.sparks(sc.B, fx.seed + 5u, 9, h, 380.f, 0.15f, edge, 0.25f);
    }
    // guarda aberta: contorno vermelho piscando em quem usou
    float g = t - wind - thrust - 200.f;
    if (g >= 0.f) {
        float v = clamp01(g / std::max(100.f, (float)fx.duration - wind - thrust - 200.f));
        float blink = 0.5f + 0.5f * std::sin(g * 0.03f);
        cv.ring(PointF(sc.A.x, sc.A.y + halfA * 0.9f), 16.f * k, 2.5f * k, rgb(230, 60, 60), 0.6f * blink * (1.f - v), 0.42f, 0.08f, g * 0.01f);
        cv.glow(sc.A, halfA * 1.2f, rgb(200, 40, 40), 0.18f * blink * (1.f - v));
    }
}

// Outrage: quem usa entra em fúria com labaredas rubro-roxas em volta e acerta o alvo três vezes seguidas com golpes
// pesados; no fim fica tonto, com pontinhos girando sobre a cabeça
void fxMv_outrage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color rage = rgb(230, 50, 80), outer = fx.color, core = rgb(255, 220, 235);
    const float dur = (float)fx.duration;
    const float halfA = std::max(sc.halfA, 12.f * k);
    const PointF feetA(sc.A.x, sc.A.y + halfA);
    const float env = clamp01(t / 200.f) * clamp01((1150.f - t) / 250.f);

    // labaredas de fúria em volta de quem usa
    cv.groundLight(feetA, 24.f * k, rage, 0.45f * env);
    for (int i = 0; i < 10; ++i) {
        float a = i / 10.f * 2.f * PI;
        float flick = 0.75f + 0.25f * std::sin(t * 0.03f + i * 1.9f);
        PointF p(sc.A.x + std::cos(a) * 14.f * k, feetA.y - 6.f * k + std::sin(a) * 5.f * k);
        cv.flame(p, 5.f * k, 13.f * k * flick, std::cos(a) * 0.35f, i % 2 ? rage : outer, 0.8f * env);
    }
    cv.glow(sc.A, halfA * 1.5f, rage, 0.3f * env);
    if (env > 0.f) cv.light(sc.A, rage, (int)(4 * env));

    // três golpes pesados
    for (int hI = 0; hI < 3; ++hI) {
        float a = t - (240.f + hI * 320.f);
        if (a < 0.f || a > 520.f) continue;
        float v = a / 520.f;
        PointF hp(sc.B.x + srnd(fx.seed, hI, 1) * sc.halfB * 0.5f, sc.B.y + srnd(fx.seed, hI, 2) * sc.halfB * 0.4f);
        if (a < 70.f) {
            cv.glow(hp, 30.f * k, rage, 0.7f * (1.f - a / 70.f));
            cv.glow(hp, 10.f * k, core, 1.f - a / 70.f);
        }
        // crescente de impacto com ângulo aleatório
        float ca = rnd(fx.seed, hI, 3) * 2.f * PI;
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float an = ca - 1.f + 2.f * i / 8.f;
            float rr = (12.f + 16.f * easeOut(v)) * k;
            arc.emplace_back(hp.x + std::cos(an) * rr, hp.y + std::sin(an) * rr * 0.8f);
        }
        cv.polyline(arc, 4.f * k * (1.f - v) + 1.f * k, rage, 0.85f * (1.f - v));
        cv.ring(hp, (6.f + 24.f * easeOut(v)) * k, 2.5f * k, outer, 0.6f * (1.f - v), 0.6f);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01(a / 450.f);
            float an = rnd(fx.seed, hI * 7 + i, 4) * 2.f * PI;
            PointF p(hp.x + std::cos(an) * 14.f * k * u, hp.y + std::sin(an) * 10.f * k * u - u * 6.f * k);
            cv.cloud(p, (4.f + 7.f * u) * k, an + u, i, rgb(90, 30, 50), 0.45f * bump(u), false);
        }
        cv.sparks(hp, fx.seed + hI * 19u, 8, a, 380.f, 0.15f, rgb(255, 120, 140), 0.4f);
        cv.light(hp, rage, (int)(5 * (1.f - v)));
    }

    // tontura no fim
    float z = t - 1100.f;
    if (z >= 0.f) {
        float v = clamp01(z / std::max(100.f, dur - 1100.f));
        float al = clamp01(z / 120.f) * (1.f - v);
        PointF c(sc.Atop.x, sc.Atop.y - 4.f * k);
        for (int i = 0; i < 4; ++i) {
            float a = z * 0.012f + i / 4.f * 2.f * PI;
            PointF p(c.x + std::cos(a) * 11.f * k, c.y + std::sin(a) * 4.f * k);
            cv.glow(p, 3.5f * k, rgb(255, 210, 90), 0.9f * al);
            cv.disc(p, 1.6f * k, 1.6f * k, 0.f, rgb(255, 240, 180), al, true);
        }
    }
}

// Scale Shot: uma rajada de escamas iridescentes (verde-água a violeta) gira no ar, uma atrás da outra, e se estilhaça
// no alvo com brilhos
void fxMv_scale_shot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color c0 = rgb(90, 225, 210), c1 = rgb(165, 110, 255);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(120.f, L / k * 1.1f);

    for (int e = 0; e < 5; ++e) {
        float a = t - e * 85.f;
        if (a < 0.f) continue;
        Color sc0 = mix(c0, c1, rnd(fx.seed, e, 1));
        float lane = srnd(fx.seed, e, 2) * 8.f * k;
        PointF src(sc.A.x + perp.x * lane * 0.4f, sc.A.y + perp.y * lane * 0.4f);
        PointF dst(sc.B.x + perp.x * lane, sc.B.y + perp.y * lane * 0.8f + srnd(fx.seed, e, 3) * sc.halfB * 0.3f);
        auto at = [&](float ms) { return lerp(src, dst, clamp01(ms / travel)); };
        if (a < 40.f) cv.glow(sc.A, 8.f * k, sc0, 0.6f * (1.f - a / 40.f));
        if (a < travel) {
            PointF p = at(a);
            float spin = a * 0.04f + e;
            float flat = 0.35f + 0.65f * std::fabs(std::sin(spin));
            cv.taper(trailPath(at, a, 12.f, 5), 5.f * k, 0.5f * k, sc0, 0.5f);
            cv.disc(p, 5.f * k, 4.f * k * flat, spin * 0.5f, darker(sc0, 0.45f), 0.95f);
            cv.disc(p, 4.f * k, 3.2f * k * flat, spin * 0.5f, sc0, 1.f);
            // brilho de luz batendo na escama
            float glint = std::max(0.f, std::sin(spin * 2.f));
            cv.glow(PointF(p.x - 1.f * k, p.y - 1.f * k), 3.f * k, WHITE, 0.8f * glint);
            cv.light(p, sc0, 1);
            continue;
        }
        float h = a - travel;
        if (h > 420.f) continue;
        float v = h / 420.f;
        if (h < 50.f) cv.glow(dst, 12.f * k, sc0, 0.7f * (1.f - h / 50.f));
        // estilhaços da escama
        for (int i = 0; i < 4; ++i) {
            float an = rnd(fx.seed, e * 5 + i, 4) * 2.f * PI;
            float sp = (10.f + 10.f * rnd(fx.seed, e * 5 + i, 5)) * k * easeOut(v);
            PointF p(dst.x + std::cos(an) * sp, dst.y + std::sin(an) * sp * 0.8f + v * v * 8.f * k);
            cv.disc(p, 2.f * k, 1.4f * k, an + h * 0.02f, sc0, 0.9f * (1.f - v));
        }
        cv.ring(dst, (3.f + 10.f * easeOut(v)) * k, 2.5f * k, sc0, 0.6f * (1.f - v), 0.6f);
    }
}

// Twister: três redemoinhos de vento dracônico (o do meio maior) avançam pelo cone girando, levantando poeira e
// pedrinhas que orbitam o funil
void fxMv_twister(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color outer = fx.color, core = rgb(170, 240, 250);
    const PointF F = sc.from;
    const PointF d(sc.end.x - F.x, sc.end.y - F.y);
    const float Lw = std::max(sc.S, length(d));
    const PointF dir(d.x / Lw, d.y / Lw), perp(-dir.y, dir.x);
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 200.f) * clamp01((dur - t) / 300.f);
    const float go = easeOut(clamp01(t / (dur - 250.f)));

    for (int w = 0; w < 3; ++w) {
        float side = (float)(w - 1);
        float scale = w == 1 ? 1.f : 0.7f;
        float s = go * (w == 1 ? 1.f : 0.85f);
        PointF base(F.x + dir.x * Lw * s + perp.x * side * sc.S * 0.8f * s,
                    F.y + dir.y * Lw * s + perp.y * side * sc.S * 0.8f * s + 10.f * k);
        float H = 46.f * k * scale;
        cv.groundLight(base, 14.f * k * scale, outer, 0.35f * env);
        cv.shade(base, 12.f * k * scale, 5.f * k * scale, rgb(40, 30, 50), 0.3f * env);
        // poeira na base
        for (int i = 0; i < 3; ++i) {
            float a = t * 0.012f + i * 2.1f + w;
            PointF p(base.x + std::cos(a) * 9.f * k * scale, base.y - 2.f * k + std::sin(a) * 3.f * k);
            cv.cloud(p, 6.f * k * scale, a, i, rgb(175, 160, 150), 0.4f * env, false);
        }
        // dois fios em hélice formando o funil (largo em cima)
        for (int st = 0; st < 2; ++st) {
            std::vector<PointF> pts;
            for (int i = 0; i < 18; ++i) {
                float u = 1.f - i / 17.f;
                float r = (3.f + 15.f * u) * k * scale;
                float a = t * 0.022f - u * 9.f + st * PI + w;
                pts.emplace_back(base.x + std::cos(a) * r + std::sin(u * 3.f + t * 0.005f) * 3.f * k * u,
                                 base.y - u * H + std::sin(a) * r * 0.3f);
            }
            cv.taper(pts, 6.f * k * scale, 1.5f * k, outer, 0.75f * env);
            cv.taper(pts, 2.2f * k * scale, 0.5f * k, core, 0.7f * env);
        }
        // pedrinhas orbitando
        for (int i = 0; i < 3; ++i) {
            float u = 0.2f + 0.25f * i;
            float a = t * 0.03f + i * 2.f + w;
            float r = (5.f + 13.f * u) * k * scale;
            PointF p(base.x + std::cos(a) * r, base.y - u * H + std::sin(a) * r * 0.3f);
            cv.disc(p, 1.8f * k, 1.4f * k, a, rgb(110, 95, 85), 0.9f * env);
        }
        cv.light(PointF(base.x, base.y - H * 0.5f), outer, (int)(3 * env));
    }
}

// Bolt Strike: quem usa fica coberto de raios dourados, investe como um clarão e, no choque, um raio enorme cai do céu
// no alvo, abrindo raios para os lados e queimando o chão
void fxMv_bolt_strike(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color gold = rgb(255, 215, 60), hot = rgb(255, 250, 220);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float charge = 300.f, dash = 110.f;
    const float halfA = std::max(sc.halfA, 12.f * k);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    auto bolt = [&](const PointF& a, const PointF& b, uint32_t sd, float amp, float w, float al) {
        std::vector<PointF> p = jagged(a, b, sd, amp, 6);
        cv.polyline(p, w * 2.5f, gold, 0.35f * al);
        cv.polyline(p, w, hot, al);
    };

    // carga: raios em volta do corpo
    if (t < charge + dash) {
        float u = clamp01(t / charge);
        uint32_t fr = (uint32_t)(t / 50.f);
        for (int i = 0; i < 4; ++i) {
            float a0 = rnd(fx.seed + fr, i, 1) * 2.f * PI, a1 = a0 + 1.2f + rnd(fx.seed + fr, i, 2);
            PointF p0(sc.A.x + std::cos(a0) * halfA, sc.A.y + std::sin(a0) * halfA);
            PointF p1(sc.A.x + std::cos(a1) * halfA * 0.9f, sc.A.y + std::sin(a1) * halfA * 0.9f);
            bolt(p0, p1, fx.seed + fr * 7u + i, 3.f * k, 1.6f * k, 0.9f * u);
        }
        cv.glow(sc.A, halfA * 1.6f, gold, 0.4f * u);
        cv.light(sc.A, gold, (int)(2 + 3 * u));
    }
    // investida
    float a = t - charge;
    if (a >= 0.f && a < dash + 150.f) {
        float head = easeIn(clamp01(a / dash));
        float fade = clamp01(1.f - (a - dash) / 150.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, halfA * 1.6f, 4.f * k, gold, 0.6f * fade);
        cv.taper({ front, sc.A }, halfA * 0.6f, 2.f * k, hot, 0.8f * fade);
        bolt(sc.A, front, fx.seed + (uint32_t)(a / 40.f) * 3u, 5.f * k, 2.f * k, fade);
    }
    // choque: raio do céu e raios para os lados
    float h = t - charge - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 650.f);
        scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 18.f * k, clamp01(h / 80.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
        if (h < 260.f) {
            float al = h < 120.f ? 1.f : 1.f - (h - 120.f) / 140.f;
            PointF sky(sc.B.x + srnd(fx.seed, 1, 9) * 10.f * k, sc.B.y - 130.f * k);
            uint32_t fr = (uint32_t)(h / 45.f);
            std::vector<PointF> p = jagged(sky, sc.B, fx.seed + fr * 5u, 7.f * k, 10);
            cv.polyline(p, 14.f * k, gold, 0.3f * al);
            cv.polyline(p, 5.f * k, mix(gold, WHITE, 0.5f), 0.8f * al);
            cv.polyline(p, 2.5f * k, WHITE, al);
            for (int i = 0; i < 5; ++i) {
                float an = rnd(fx.seed + fr, i, 3) * 2.f * PI;
                float r = (18.f + 14.f * rnd(fx.seed + fr, i, 4)) * k;
                bolt(sc.B, PointF(sc.B.x + std::cos(an) * r, sc.B.y + std::sin(an) * r * 0.7f), fx.seed + fr * 11u + i, 3.f * k, 1.6f * k, al);
            }
        }
        if (h < 90.f) {
            cv.glow(sc.B, 44.f * k, gold, 0.7f * (1.f - h / 90.f));
            cv.glow(sc.B, 14.f * k, WHITE, 1.f - h / 90.f);
        }
        cv.ring(feetB, (8.f + 40.f * easeOut(v)) * k, 3.f * k, gold, 0.8f * (1.f - v), 0.42f);
        cv.ring(sc.B, (10.f + 28.f * easeOut(v)) * k, 2.5f * k, hot, 0.6f * (1.f - v), 0.8f, 0.06f, h * 0.05f);
        cv.sparks(sc.B, fx.seed + 31u, 12, h, 450.f, 0.17f, gold, 0.45f);
        cv.light(sc.B, gold, (int)(7 * (1.f - v)));
    }
}

// Charge: faíscas amarelas vêm de fora e convergem para quem usa, o corpo pulsa cada vez mais forte e termina
// estalando com pequenos raios e um anel de luz
void fxMv_charge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.4f;
    const Color yel = rgb(255, 220, 60), hot = rgb(255, 250, 210);
    const PointF A = sc.A;
    const float half = std::max(sc.halfA, 12.f * k);
    const float dur = (float)fx.duration;
    const float gather = dur - 450.f;

    // faíscas convergindo
    for (int i = 0; i < 16; ++i) {
        float birth = rnd(fx.seed, i, 1) * (gather - 280.f);
        float a = t - birth;
        if (a < 0.f || a > 280.f) continue;
        float u = easeIn(a / 280.f);
        float an = rnd(fx.seed, i, 2) * 2.f * PI;
        float r0 = (40.f + 10.f * rnd(fx.seed, i, 3)) * k;
        float r = r0 * (1.f - u) + half * 0.3f;
        float r1 = r + 8.f * k * (1.f - u);
        PointF p(A.x + std::cos(an) * r, A.y + std::sin(an) * r * 0.75f);
        PointF q(A.x + std::cos(an) * r1, A.y + std::sin(an) * r1 * 0.75f);
        sv.taper({ p, q }, 2.8f * k, 0.5f * k, yel, 0.9f);
        sv.glow(p, 2.5f * k, hot, 0.9f * (0.5f + 0.5f * u));
    }
    // corpo pulsando
    float p = clamp01(t / gather);
    float pulse = 0.6f + 0.4f * std::sin(t * (0.01f + 0.03f * p));
    float env = clamp01((dur - t) / 300.f);
    sv.glow(A, half * (1.1f + 0.4f * p), yel, (0.2f + 0.35f * p) * pulse * env);
    sv.groundLight(PointF(A.x, A.y + half), 22.f * k, yel, 0.35f * p * env);
    sv.light(A, yel, (int)(1 + 4 * p * env));

    // estalos finais
    float f = t - gather;
    if (f >= 0.f) {
        float v = clamp01(f / 450.f);
        uint32_t fr = (uint32_t)(f / 45.f);
        for (int i = 0; i < 4; ++i) {
            float a0 = rnd(fx.seed + fr, i, 5) * 2.f * PI;
            PointF p0(A.x + std::cos(a0) * half * 0.8f, A.y + std::sin(a0) * half * 0.8f);
            PointF p1(A.x + std::cos(a0 + 1.4f) * half * 1.1f, A.y + std::sin(a0 + 1.4f) * half * 1.1f);
            std::vector<PointF> zz = jagged(p0, p1, fx.seed + fr * 9u + i, 3.f * k, 5);
            sv.polyline(zz, 5.f * k, yel, 0.4f * (1.f - v));
            sv.polyline(zz, 2.f * k, hot, 1.f - v);
        }
        if (f < 80.f) sv.glow(A, half * 2.f, hot, 0.5f * (1.f - f / 80.f));
        sv.ring(A, (half * 0.8f + 26.f * k * easeOut(v)), 2.5f * k, yel, 0.8f * (1.f - v), 0.7f);
    }
}

// Discharge: quem usa acumula carga e solta raios para todos os lados até o limite da área, com clarão, anel no chão
// e marquinhas queimadas onde os raios tocam
void fxMv_discharge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color yel = rgb(255, 220, 60), hot = rgb(255, 250, 215);
    const PointF A = sc.A;
    const float half = std::max(sc.halfA, 12.f * k);
    const PointF feet(A.x, A.y + half);
    const float R = std::max(1, fx.size) * sc.S;
    const float charge = 220.f, endB = 900.f;

    if (t < charge + 60.f) {
        float u = clamp01(t / charge);
        cv.glow(A, half * (0.8f + 0.8f * u), yel, 0.5f * u);
        cv.glow(A, 5.f * k, hot, u);
    }
    float a = t - charge;
    if (a >= 0.f) {
        float v = clamp01(a / (endB - charge));
        float env = clamp01(1.f - (t - endB) / 200.f);
        if (a < 90.f) cv.glow(A, R * 0.8f, yel, 0.45f * (1.f - a / 90.f));
        // raios em leque, refeitos a cada quadro do raio
        if (t < endB + 100.f) {
            uint32_t fr = (uint32_t)(a / 55.f);
            for (int i = 0; i < 7; ++i) {
                float an = (i + rnd(fx.seed + fr, i, 1)) / 7.f * 2.f * PI;
                float r = R * (0.55f + 0.45f * rnd(fx.seed + fr, i, 2));
                PointF e(A.x + std::cos(an) * r, feet.y + std::sin(an) * r * 0.55f);
                std::vector<PointF> zz = jagged(A, e, fx.seed + fr * 13u + i, 5.f * k, 6);
                cv.polyline(zz, 6.f * k, yel, 0.4f * env);
                cv.polyline(zz, 2.5f * k, hot, 0.95f * env);
                cv.glow(e, 6.f * k, yel, 0.7f * env);
            }
        }
        cv.ring(feet, (half + (R - half) * easeOut(v)), 3.f * k, yel, 0.7f * (1.f - v), 0.5f);
        cv.groundLight(feet, R * 0.9f, yel, 0.35f * env);
        for (int i = 0; i < 6; ++i) {
            float an = rnd(fx.seed, i, 4) * 2.f * PI;
            float r = R * (0.5f + 0.45f * rnd(fx.seed, i, 5));
            PointF g(A.x + std::cos(an) * r, feet.y + std::sin(an) * r * 0.55f);
            scorch(cv, g, 6.f * k, clamp01((a - i * 60.f) / 100.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed + i);
        }
        cv.sparks(A, fx.seed + 3u, 12, a, 500.f, 0.18f, yel, 0.4f);
        cv.light(A, yel, (int)(7 * env));
    }
}

// Electroweb: uma rede de fios elétricos é lançada, abre no ar enquanto avança e cai no chão à frente, estalando
// antes de apagar
void fxMv_electroweb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color yel = rgb(255, 225, 70), hot = rgb(255, 252, 225), cyan = rgb(120, 220, 255);
    const PointF F = sc.from;
    const PointF d(sc.end.x - F.x, sc.end.y - F.y);
    const float Lw = std::max(sc.S, length(d));
    const PointF dir(d.x / Lw, d.y / Lw);
    const float fly = 520.f;
    const float dur = (float)fx.duration;
    const int spokes = 6;

    float u = easeOut(clamp01(t / fly));
    float land = clamp01((t - fly) / 120.f);
    float fade = clamp01((dur - t) / 350.f);
    PointF c(F.x + dir.x * Lw * 0.7f * u, F.y + dir.y * Lw * 0.7f * u - std::sin(u * PI) * 14.f * k + land * 8.f * k);
    float rw = (6.f + sc.S * 1.1f / k * u) * k;
    float squash = 0.85f - 0.4f * land;
    float rot = t * 0.004f * (1.f - land);
    auto node = [&](int s, float frac) {
        float an = rot + s / (float)spokes * 2.f * PI;
        return PointF(c.x + std::cos(an) * rw * frac, c.y + std::sin(an) * rw * frac * squash);
    };
    float flick = 0.75f + 0.25f * std::sin(t * 0.08f);
    float al = fade * flick * clamp01(t / 60.f);

    if (t < 100.f) cv.glow(F, 10.f * k, yel, 0.7f * (1.f - t / 100.f));
    if (land > 0.f) {
        cv.groundLight(c, rw * 1.1f, yel, 0.35f * fade);
        cv.shade(c, rw, rw * squash, rgb(30, 25, 10), 0.2f * fade);
    }
    // raios (fios do centro) e anéis da rede
    for (int s = 0; s < spokes; ++s) {
        PointF e = node(s, 1.f);
        cv.line(c, e, 4.f * k, yel, 0.45f * al);
        cv.line(c, e, 1.6f * k, hot, al);
    }
    for (int r = 1; r <= 3; ++r) {
        float frac = r / 3.f;
        for (int s = 0; s < spokes; ++s) {
            PointF p0 = node(s, frac), p1 = node((s + 1) % spokes, frac);
            PointF mid = lerp(p0, p1, 0.5f);
            PointF sag(mid.x + (c.x - mid.x) * 0.12f, mid.y + (c.y - mid.y) * 0.12f);
            cv.polyline({ p0, sag, p1 }, 3.5f * k, yel, 0.4f * al);
            cv.polyline({ p0, sag, p1 }, 1.4f * k, hot, 0.9f * al);
            if (r == 3) cv.glow(p0, 3.f * k, cyan, 0.8f * al);
        }
    }
    cv.glow(c, 6.f * k, hot, 0.8f * al);
    cv.light(c, yel, (int)(4 * fade));
    // estalos pela rede depois de cair
    if (land > 0.f) {
        uint32_t fr = (uint32_t)(t / 60.f);
        for (int i = 0; i < 4; ++i) {
            int s = (int)(rnd(fx.seed + fr, i, 1) * spokes) % spokes;
            float frac = 0.3f + 0.7f * rnd(fx.seed + fr, i, 2);
            PointF p0 = node(s, frac), p1 = node((s + 1) % spokes, frac);
            std::vector<PointF> zz = jagged(p0, p1, fx.seed + fr * 7u + i, 3.f * k, 4);
            cv.polyline(zz, 2.5f * k, cyan, 0.9f * fade * land);
        }
    }
}

// Fusion Bolt: quem usa vira uma esfera de plasma azul-branco cercada de arcos, dispara contra o alvo e explode numa
// bolha de luz azul com raios curtos
void fxMv_fusion_bolt(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color blue = rgb(80, 160, 255), pale = rgb(190, 225, 255);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const float gather = 260.f, fly = 140.f;
    const float halfA = std::max(sc.halfA, 12.f * k);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    auto orb = [&](const PointF& p, float r, float al, float tt) {
        cv.glow(p, r * 2.f, blue, 0.5f * al);
        cv.disc(p, r, r, 0.f, blue, 0.8f * al, true);
        cv.disc(p, r * 0.6f, r * 0.6f, 0.f, pale, 0.9f * al, true);
        cv.glow(p, r * 0.35f, WHITE, al);
        uint32_t fr = (uint32_t)(tt / 50.f);
        for (int i = 0; i < 3; ++i) {
            float a0 = rnd(fx.seed + fr, i, 1) * 2.f * PI;
            PointF p0(p.x + std::cos(a0) * r * 0.8f, p.y + std::sin(a0) * r * 0.8f);
            PointF p1(p.x + std::cos(a0 + 0.8f) * r * 1.7f, p.y + std::sin(a0 + 0.8f) * r * 1.7f);
            std::vector<PointF> zz = jagged(p0, p1, fx.seed + fr * 5u + i, 2.5f * k, 4);
            cv.polyline(zz, 2.5f * k, pale, 0.9f * al);
        }
    };

    if (t < gather) {
        float u = easeOut(clamp01(t / gather));
        for (int i = 0; i < 6; ++i) {
            float an = i / 6.f * 2.f * PI + t * 0.006f;
            float r = (36.f - 26.f * u) * k;
            PointF p(sc.A.x + std::cos(an) * r, sc.A.y + std::sin(an) * r * 0.75f);
            cv.taper({ p, PointF(p.x + std::cos(an) * 8.f * k, p.y + std::sin(an) * 6.f * k) }, 3.f * k, 0.5f * k, blue, 0.8f * u);
        }
        orb(sc.A, halfA * 0.6f * u + 2.f * k, u, t);
        cv.light(sc.A, blue, (int)(2 + 3 * u));
    }
    float a = t - gather;
    if (a >= 0.f && a < fly) {
        auto at = [&](float ms) { return lerp(sc.A, sc.B, easeIn(clamp01(ms / fly))); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 12.f, 9), halfA * 1.4f, blue, pale, WHITE, 1.f);
        orb(p, halfA * 0.6f + 2.f * k, 1.f, t);
        cv.light(p, blue, 5);
    }
    float h = t - gather - fly;
    if (h >= 0.f) {
        float v = clamp01(h / 650.f);
        scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 14.f * k, clamp01(h / 100.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
        float bub = (10.f + 30.f * easeOut(clamp01(h / 260.f))) * k;
        float ba = clamp01(1.f - h / 450.f);
        cv.glow(sc.B, bub * 1.4f, blue, 0.6f * ba);
        cv.disc(sc.B, bub, bub, 0.f, blue, 0.35f * ba, true);
        cv.ring(sc.B, bub, 3.f * k, pale, 0.8f * ba, 1.f, 0.05f, h * 0.04f);
        if (h < 80.f) cv.glow(sc.B, 16.f * k, WHITE, 1.f - h / 80.f);
        if (h < 300.f) {
            uint32_t fr = (uint32_t)(h / 50.f);
            for (int i = 0; i < 4; ++i) {
                float an = rnd(fx.seed + fr, i, 2) * 2.f * PI;
                PointF e(sc.B.x + std::cos(an) * bub * 1.3f, sc.B.y + std::sin(an) * bub * 1.1f);
                std::vector<PointF> zz = jagged(sc.B, e, fx.seed + fr * 3u + i, 4.f * k, 5);
                cv.polyline(zz, 5.f * k, blue, 0.5f * (1.f - h / 300.f));
                cv.polyline(zz, 2.f * k, WHITE, 1.f - h / 300.f);
            }
        }
        cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 3.f * k, blue, 0.7f * (1.f - v), 0.42f);
        cv.sparks(sc.B, fx.seed + 8u, 10, h, 450.f, 0.15f, pale, 0.4f);
        cv.light(sc.B, blue, (int)(7 * (1.f - v)));
    }
    (void)L;
}

// Magnetic Flux: linhas de campo magnético (laços azul-ciano dos dois lados de quem usa) crescem e pulsam, com
// partículas correndo por elas entre um polo azul em cima e um vermelho embaixo
void fxMv_magnetic_flux(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& sv = *sc.self;
    const float k = sv.k() * 1.3f;
    const Color fieldC = rgb(90, 190, 255), pale = rgb(200, 240, 255);
    const Color poleN = rgb(90, 140, 255), poleS = rgb(255, 90, 90);
    const PointF A = sc.A;
    const float half = std::max(sc.halfA, 12.f * k);
    const float dur = (float)fx.duration;
    const float env = clamp01(t / 300.f) * clamp01((dur - t) / 350.f);
    const float grow = easeOut(clamp01(t / 500.f));

    PointF top(A.x, A.y - half * 1.05f), bot(A.x, A.y + half * 1.05f);
    sv.glow(top, 7.f * k, poleN, 0.8f * env);
    sv.glow(bot, 7.f * k, poleS, 0.8f * env);
    sv.groundLight(bot, 24.f * k, fieldC, 0.3f * env);

    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 2; ++j) {
            float rx = (8.f + 9.f * j) * k * grow;
            float ry = half * 1.05f;
            PointF c(A.x + side * rx, A.y);
            float pulse = 0.65f + 0.35f * std::sin(t * 0.008f + j * 1.5f + side);
            sv.ring(c, rx, 2.5f * k, fieldC, 0.7f * env * pulse, ry / std::max(1.f, rx));
            // partículas correndo pelo laço (de cima para baixo por fora)
            for (int p = 0; p < 3; ++p) {
                float ph = std::fmod(t * 0.0025f + p / 3.f + j * 0.17f, 1.f);
                float an = -PI * 0.5f + side * ph * 2.f * PI;
                PointF q(c.x + std::cos(an) * rx, c.y + std::sin(an) * ry);
                sv.glow(q, 3.f * k, pale, 0.9f * env);
            }
        }
    }
    // halo metálico girando no corpo
    sv.ring(A, half * 0.8f, 2.5f * k, pale, 0.35f * env, 0.35f, 0.05f, t * 0.01f);
    sv.light(A, fieldC, (int)(4 * env));
}

// Nuzzle: quem usa encosta a bochecha no alvo; no ponto de contato surgem brilhos rosados e faíscas amarelas pulando,
// e o alvo fica com zigue-zagues elétricos piscando (paralisia)
void fxMv_nuzzle(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color yel = rgb(255, 215, 50), pink = rgb(255, 120, 150), hot = rgb(255, 250, 220);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF touch(sc.B.x - dir.x * sc.halfB * 0.6f, sc.B.y - dir.y * sc.halfB * 0.5f - 2.f * k);
    const float rub = 420.f;
    const float dur = (float)fx.duration;

    // esfregando: brilho rosado indo e voltando + faíscas pulando
    if (t < rub + 120.f) {
        float al = clamp01(t / 80.f) * clamp01(1.f - (t - rub) / 120.f);
        float sw = std::sin(t * 0.03f) * 5.f * k;
        PointF cheek(touch.x + perp.x * sw, touch.y + perp.y * sw);
        cv.glow(cheek, 10.f * k, pink, 0.55f * al);
        cv.glow(cheek, 4.f * k, yel, 0.9f * al);
        uint32_t fr = (uint32_t)(t / 40.f);
        for (int i = 0; i < 3; ++i) {
            float an = rnd(fx.seed + fr, i, 1) * 2.f * PI;
            float r = (6.f + 7.f * rnd(fx.seed + fr, i, 2)) * k;
            PointF e(cheek.x + std::cos(an) * r, cheek.y + std::sin(an) * r);
            std::vector<PointF> zz = jagged(cheek, e, fx.seed + fr * 3u + i, 2.f * k, 3);
            cv.polyline(zz, 4.f * k, yel, 0.45f * al);
            cv.polyline(zz, 1.6f * k, hot, al);
        }
        cv.light(touch, yel, 2);
    }
    // descarga final no contato
    float h = t - rub;
    if (h >= 0.f) {
        if (h < 70.f) {
            cv.glow(touch, 18.f * k, yel, 0.7f * (1.f - h / 70.f));
            cv.glow(touch, 6.f * k, hot, 1.f - h / 70.f);
        }
        cv.sparks(touch, fx.seed + 4u, 8, h, 340.f, 0.11f, yel, 0.5f);
    }
    // paralisia: zigue-zagues piscando no corpo do alvo
    float p = t - 250.f;
    if (p >= 0.f) {
        float env = clamp01(p / 100.f) * clamp01((dur - t) / 250.f);
        uint32_t fr = (uint32_t)(p / 70.f);
        for (int i = 0; i < 3; ++i) {
            if (rnd(fx.seed + fr, i, 5) < 0.3f) continue;
            float an = rnd(fx.seed + fr, i, 6) * 2.f * PI;
            PointF c(sc.B.x + std::cos(an) * sc.halfB * 0.7f, sc.B.y + std::sin(an) * sc.halfB * 0.7f);
            PointF a0(c.x - 5.f * k, c.y - 3.f * k), a1(c.x + 5.f * k, c.y + 3.f * k);
            std::vector<PointF> zz = jagged(a0, a1, fx.seed + fr * 7u + i, 2.5f * k, 4);
            cv.polyline(zz, 4.f * k, yel, 0.45f * env);
            cv.polyline(zz, 1.8f * k, hot, env);
        }
    }
}
