// Headbutt: quem usa avança de cabeça (vulto até o alto do alvo), choque com onda, rachaduras de impacto, poeira e
// estrelinhas de tontura girando sobre a cabeça do alvo
void fxMv_headbutt(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dash = 150.f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF headA(sc.A.x, (sc.A.y + sc.Atop.y) * 0.5f);
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - sc.halfB * 0.45f);
    auto star = [&](const PointF& p, float r, float rot, const Color& c, float al) {
        cv.glow(p, r * 1.2f, c, al * 0.5f);
        for (int j = 0; j < 5; ++j) {
            float ang = rot + j * 2.f * PI / 5.f;
            PointF tip(p.x + std::cos(ang) * r, p.y + std::sin(ang) * r);
            cv.taper({ p, tip }, r * 0.75f, 0.3f * k, darker(c, 0.55f), al * 0.6f, false);
            cv.taper({ p, tip }, r * 0.5f, 0.2f * k, c, al, true);
        }
        cv.glow(p, r * 0.35f, WHITE, al);
    };
    if (t < dash + 140.f) {
        float head = easeIn(clamp01(t / dash));
        float fade = clamp01(1.f - (t - dash) / 140.f);
        PointF front = lerp(headA, hit, head);
        cv.taper({ front, lerp(headA, front, 0.5f), headA }, 16.f * k, 3.f * k, rgb(170, 150, 130), 0.45f * fade, false);
        cv.glow(front, 9.f * k, rgb(255, 235, 200), 0.5f * fade);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 1) * 9.f * k;
            float len = (20.f + 16.f * rnd(fx.seed, i, 2)) * k * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 2.8f * k, 0.4f * k, rgb(235, 225, 210), 0.8f * fade, false);
            cv.taper({ PointF(a.x, a.y + 1.f * k), PointF(b.x, b.y + 1.f * k) }, 3.2f * k, 0.4f * k, rgb(90, 85, 80), 0.25f * fade, false);
        }
    }
    float a = t - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(hit, 22.f * k, rgb(255, 240, 200), 0.6f * (1.f - a / 70.f));
        cv.glow(hit, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(hit, (6.f + 24.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, rgb(255, 225, 170), 0.8f * (1.f - v), 0.6f);
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.3f;
        float r0 = 5.f * k, r1 = (10.f + 12.f * easeOut(v) + 5.f * rnd(fx.seed, i, 4)) * k;
        PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0 * 0.8f);
        PointF p1(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1 * 0.8f);
        cv.line(p0, p1, 3.f * k, rgb(110, 85, 60), 0.5f * (1.f - v), false);
        cv.line(p0, p1, 2.f * k, rgb(255, 235, 190), 0.9f * (1.f - v));
    }
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((a - (i % 2) * 30.f) / 650.f);
        if (u <= 0.f) continue;
        float ang = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (5.f + 16.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 7.f * easeOut(u)) * k - u * 6.f * k);
        cv.cloud(p, (4.f + 8.f * u) * k, i + u, i, rgb(196, 184, 164), 0.5f * bump(u), false);
    }
    float s = clamp01((a - 80.f) / 600.f);
    if (s > 0.f && s < 1.f) {
        PointF top(sc.B.x, sc.B.y - sc.halfB * 1.05f);
        for (int i = 0; i < 3; ++i) {
            float ang = t * 0.008f + i * 2.f * PI / 3.f;
            PointF p(top.x + std::cos(ang) * 14.f * k, top.y + std::sin(ang) * 5.f * k);
            star(p, 5.f * k, t * 0.01f + i, rgb(255, 210, 60), bump(s));
        }
    }
    cv.light(hit, rgb(255, 220, 160), (int)(3.f * (1.f - v)));
}

// Hidden Power: esferas de energia de uma cor oculta (sorteada por golpe) orbitam quem usa, se juntam e disparam em fila
// até o alvo, estourando em anéis e faíscas da mesma cor
void fxMv_hidden_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const Color c = hue(rnd(fx.seed, 0, 77));
    const Color cDark = darker(c, 0.5f);
    const int N = 6;
    const float orbit = 500.f, travel = 260.f, gap = 70.f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    if (t < orbit + 200.f) {
        float g = clamp01(t / 300.f) * clamp01((orbit + 200.f - t) / 200.f);
        cv.groundLight(feetA, 22.f * k, c, 0.5f * g);
        cv.ring(feetA, 16.f * k, 2.5f * k, c, 0.5f * g, 0.45f, 0.05f, t * 0.01f);
        cv.glow(sc.A, 18.f * k, c, 0.25f * g);
    }
    for (int i = 0; i < N; ++i) {
        float launch = orbit + i * gap;
        float base = i * 2.f * PI / N;
        float spin = t * 0.006f;
        float rr = (18.f - 6.f * clamp01(t / orbit)) * k;
        PointF orb(sc.A.x + std::cos(base + spin) * rr, sc.A.y + std::sin(base + spin) * rr * 0.55f - 2.f * k);
        float appear = clamp01((t - i * 40.f) / 150.f);
        if (t < launch) {
            if (appear <= 0.f) continue;
            cv.glow(orb, 9.f * k, c, 0.5f * appear);
            cv.disc(orb, 4.f * k, 4.f * k, 0.f, cDark, 0.6f * appear);
            cv.disc(orb, 3.f * k, 3.f * k, 0.f, c, 0.9f * appear, true);
            cv.glow(orb, 1.6f * k, WHITE, appear);
            continue;
        }
        PointF target(sc.B.x + srnd(fx.seed, i, 2) * sc.halfB * 0.35f, sc.B.y + srnd(fx.seed, i, 3) * sc.halfB * 0.3f);
        float arc = (8.f + 6.f * rnd(fx.seed, i, 4)) * k * (i % 2 ? 1.f : -1.f);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(orb, target, easeIn(u) * 0.4f + u * 0.6f);
            p.y -= std::sin(u * PI) * arc;
            return p;
        };
        float a = t - launch;
        if (a < travel) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 14.f, 7), 10.f * k, cDark, c, WHITE, 0.9f);
            cv.glow(p, 8.f * k, c, 0.6f);
            cv.glow(p, 2.5f * k, WHITE, 1.f);
            cv.light(p, c, 2);
            continue;
        }
        float h = a - travel;
        if (h > 500.f) continue;
        float v = clamp01(h / 400.f);
        if (h < 60.f) cv.glow(target, 18.f * k, c, 0.8f * (1.f - h / 60.f));
        cv.ring(target, (3.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, c, 0.8f * (1.f - v));
        cv.sparks(target, fx.seed + 13u * (uint32_t)i, 5, h, 380.f, 0.1f, c, 0.4f);
        cv.light(target, c, (int)(3.f * (1.f - v)));
    }
}

// Horn Attack: um chifre cor de osso (com contorno escuro) estoca o alvo e volta; furo de impacto com clarão, faíscas e onda
void fxMv_horn_attack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float strike = 170.f;
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.35f, sc.B.y - dir.y * sc.halfB * 0.3f);
    // recua (carga) e estoca
    float reach;
    if (t < 120.f) reach = -0.15f * easeOut(t / 120.f);
    else if (t < strike) reach = -0.15f + 1.15f * easeIn((t - 120.f) / (strike - 120.f));
    else reach = 1.f - 0.9f * easeOut(clamp01((t - strike - 120.f) / 260.f));
    float vis = clamp01((620.f - t) / 160.f);
    const float hornLen = 24.f * k;
    // ponta do chifre: parada perto de quem usa, recua um pouco e depois vai até o ponto de impacto
    const PointF rest(sc.A.x + dir.x * hornLen * 0.6f, sc.A.y + dir.y * hornLen * 0.6f);
    PointF tip = reach < 0.f ? PointF(rest.x + dir.x * reach * 30.f * k, rest.y + dir.y * reach * 30.f * k) : lerp(rest, hit, reach);
    PointF base(tip.x - dir.x * hornLen, tip.y - dir.y * hornLen);
    PointF bend(lerp(base, tip, 0.55f).x - perp.x * 2.5f * k, lerp(base, tip, 0.55f).y - perp.y * 2.5f * k);
    if (vis > 0.f) {
        if (t > 120.f && t < strike + 80.f) {
            float f = clamp01(1.f - (t - strike) / 80.f);
            for (int i = 0; i < 5; ++i) {
                float lane = srnd(fx.seed, i, 1) * 8.f * k;
                PointF a(base.x + perp.x * lane, base.y + perp.y * lane);
                PointF b(a.x - dir.x * (16.f + 10.f * rnd(fx.seed, i, 2)) * k, a.y - dir.y * (16.f + 10.f * rnd(fx.seed, i, 2)) * k);
                cv.taper({ a, b }, 2.6f * k, 0.3f * k, rgb(230, 220, 200), 0.7f * f, false);
            }
        }
        cv.taper({ base, bend, tip }, 10.5f * k, 1.6f * k, rgb(70, 55, 40), 0.75f * vis, false);
        cv.taper({ base, bend, tip }, 8.f * k, 1.f * k, rgb(232, 218, 188), 1.f * vis, false);
        cv.taper({ PointF(base.x - perp.x * 1.5f * k, base.y - perp.y * 1.5f * k), PointF(bend.x - perp.x * 1.5f * k, bend.y - perp.y * 1.5f * k), tip },
                 2.5f * k, 0.6f * k, rgb(255, 250, 235), 0.8f * vis, false);
        cv.glow(tip, 3.f * k, WHITE, 0.6f * vis);
    }
    float a = t - strike;
    if (a < 0.f) return;
    float v = clamp01(a / 420.f);
    if (a < 60.f) {
        cv.glow(hit, 18.f * k, rgb(255, 245, 220), 0.6f * (1.f - a / 60.f));
        cv.glow(hit, 6.f * k, WHITE, 1.f - a / 60.f);
    }
    cv.ring(hit, (4.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 225, 160), 0.8f * (1.f - v), 0.55f);
    for (int i = 0; i < 6; ++i) {
        float ang = std::atan2(dir.y, dir.x) + srnd(fx.seed, i, 5) * 1.1f;
        float r = (6.f + 16.f * easeOut(v)) * k;
        PointF p1(hit.x + std::cos(ang) * r, hit.y + std::sin(ang) * r);
        cv.taper({ p1, hit }, 2.8f * k, 0.4f * k, rgb(255, 230, 170), 0.9f * (1.f - v));
    }
    cv.sparks(hit, fx.seed + 9u, 7, a, 360.f, 0.13f, rgb(255, 220, 150), 0.45f);
    cv.light(hit, rgb(255, 230, 180), (int)(3.f * (1.f - v)));
}

// Horn Drill: chifre em cone com espirais girando rápido avança e perfura o alvo, cuspindo faíscas e detritos em
// espiral; ao fim um clarão dourado de golpe fatal
void fxMv_horn_drill(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.3f, sc.B.y - dir.y * sc.halfB * 0.25f);
    const float arrive = 220.f, grind = 650.f;
    const float len = 26.f * k, R = 9.f * k;
    float vis = clamp01((grind + 200.f - t) / 150.f);
    float push = easeOut(clamp01(t / arrive));
    float shake = (t > arrive && t < grind) ? std::sin(t * 0.25f) * 1.2f * k : 0.f;
    PointF tip(lerp(PointF(sc.A.x + dir.x * len, sc.A.y + dir.y * len), hit, push).x + perp.x * shake,
               lerp(PointF(sc.A.x + dir.x * len, sc.A.y + dir.y * len), hit, push).y + perp.y * shake);
    if (t > arrive && t < grind) tip = PointF(tip.x + dir.x * 4.f * k * clamp01((t - arrive) / 300.f), tip.y + dir.y * 4.f * k * clamp01((t - arrive) / 300.f));
    PointF base(tip.x - dir.x * len, tip.y - dir.y * len);
    if (vis > 0.f) {
        // corpo do cone
        cv.taper({ tip, lerp(tip, base, 0.5f), base }, 1.5f * k, R * 2.4f, rgb(60, 50, 40), 0.7f * vis, false);
        cv.taper({ tip, lerp(tip, base, 0.5f), base }, 1.f * k, R * 2.f, rgb(220, 205, 175), 0.95f * vis, false);
        // espirais girando
        float spin = t * 0.045f;
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> pts;
            for (int j = 0; j <= 12; ++j) {
                float u = j / 12.f;
                float rr = R * (1.f - u) * 0.95f;
                float ang = u * 4.f * PI + spin + s * 2.f * PI / 3.f;
                PointF ax = lerp(base, tip, u);
                pts.emplace_back(ax.x + perp.x * std::sin(ang) * rr, ax.y + perp.y * std::sin(ang) * rr);
            }
            cv.polyline(pts, 2.5f * k, rgb(120, 95, 65), 0.75f * vis, false);
        }
        cv.glow(tip, 5.f * k, rgb(255, 240, 200), 0.7f * vis);
        cv.light(tip, rgb(255, 220, 160), 2);
    }
    float a = t - arrive;
    if (a < 0.f) return;
    if (a < grind - arrive) {
        float w = 0.6f + 0.4f * std::sin(t * 0.05f);
        cv.glow(hit, 14.f * k, rgb(255, 210, 130), 0.4f * w);
        for (int i = 0; i < 10; ++i) {
            float life = 260.f;
            float ph = std::fmod(a + rnd(fx.seed, i, 1) * life, life) / life;
            float ang = rnd(fx.seed, i, 2) * 2.f * PI + t * 0.02f;
            float r = (4.f + 22.f * ph) * k;
            PointF p(hit.x + std::cos(ang) * r, hit.y + std::sin(ang) * r * 0.7f + ph * ph * 10.f * k);
            PointF q(hit.x + std::cos(ang - 0.3f) * r * 0.7f, hit.y + std::sin(ang - 0.3f) * r * 0.5f + ph * ph * 7.f * k);
            cv.line(q, p, 2.5f * k, rgb(255, 200, 110), 1.f - ph);
        }
        for (int i = 0; i < 4; ++i) {
            float u = std::fmod(a / 400.f + i * 0.25f, 1.f);
            PointF p(feetB.x + srnd(fx.seed, i, 3) * 12.f * k, feetB.y - u * 10.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k, u + i, i, rgb(190, 178, 158), 0.4f * bump(u), false);
        }
        burst(cv, Mat::Rock, fx.color, hit, fx.seed + 3u, std::fmod(a, 320.f), 3, 320.f, 0.1f, 1.4f, 0.5f, feetB.y);
    }
    float f = t - grind;
    if (f >= 0.f) {
        float v = clamp01(f / 500.f);
        if (f < 90.f) {
            cv.glow(hit, 34.f * k, rgb(255, 220, 120), 0.7f * (1.f - f / 90.f));
            cv.glow(hit, 10.f * k, WHITE, 1.f - f / 90.f);
        }
        cv.ring(hit, (6.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(255, 210, 110), 0.9f * (1.f - v), 0.6f);
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 2.5f * k * (1.f - v), rgb(200, 170, 120), 0.6f * (1.f - v), 0.45f);
        burst(cv, Mat::Rock, fx.color, hit, fx.seed + 21u, f, 8, 520.f, 0.13f, 1.8f, 0.5f, feetB.y);
        cv.light(hit, rgb(255, 210, 120), (int)(5.f * (1.f - v)));
    }
    groundMark(cv, Mat::Ground, feetB, 12.f * k, clamp01(a / 200.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
}

// Howl: uivo de quem usa — arcos sonoros alaranjados saem da cabeça para cima e para os lados enquanto uma aura
// vermelha de fúria sobe do chão em línguas de energia (aumenta o ataque)
void fxMv_howl(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& s = *sc.self;
    const float k = s.k() * 1.4f;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const PointF mouth(sc.A.x, sc.Atop.y + 4.f * k);
    const float dur = (float)fx.duration;
    float env = clamp01(t / 200.f) * clamp01((dur - t) / 300.f);
    s.groundLight(feet, 24.f * k, rgb(255, 110, 50), 0.55f * env);
    s.ring(feet, (14.f + 2.f * std::sin(t * 0.02f)) * k, 2.5f * k, rgb(255, 90, 40), 0.6f * env, 0.45f);
    // línguas de energia subindo
    for (int i = 0; i < 8; ++i) {
        float life = 520.f;
        float u = std::fmod(t + rnd(fx.seed, i, 1) * life, life) / life;
        float ang = i / 8.f * 2.f * PI;
        PointF p(feet.x + std::cos(ang) * 12.f * k, feet.y + std::sin(ang) * 4.f * k - u * sc.halfA * 1.9f);
        s.taper({ p, PointF(p.x, p.y + 12.f * k) }, 4.f * k, 0.5f * k, rgb(255, 80, 40), 0.75f * bump(u) * env);
        s.glow(p, 2.5f * k, rgb(255, 200, 140), 0.8f * bump(u) * env);
    }
    s.glow(sc.A, sc.halfA * 1.2f, rgb(255, 80, 40), 0.25f * env);
    // arcos do uivo
    for (int w = 0; w < 4; ++w) {
        float a = t - 80.f - w * 170.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 650.f);
        if (u >= 1.f) continue;
        float r = (6.f + 34.f * easeOut(u)) * k;
        for (int side = 0; side < 3; ++side) {
            float center = -PI * 0.5f + (side - 1) * 0.95f;
            std::vector<PointF> arc;
            for (int j = 0; j <= 7; ++j) {
                float ang = center - 0.38f + 0.76f * j / 7.f;
                arc.emplace_back(mouth.x + std::cos(ang) * r, mouth.y + std::sin(ang) * r * 0.85f);
            }
            s.polyline(arc, 4.f * k, rgb(120, 40, 20), 0.35f * (1.f - u), false);
            s.polyline(arc, 2.6f * k, rgb(255, 150, 80), 0.9f * (1.f - u));
        }
    }
    s.light(sc.A, rgb(255, 100, 50), (int)(3.f * env));
}

// Hyper Drill: lança de energia magenta em espiral giratória fura o alvo de lado a lado; o furo atravessa e sai pelo
// outro lado em um jato, com faíscas em hélice
void fxMv_hyper_drill(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color hot = rgb(255, 90, 200), deep = rgb(120, 20, 110);
    const float form = 220.f, thrust = 130.f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    // forma a broca na frente de quem usa
    float g = easeOut(clamp01(t / form));
    float push = easeIn(clamp01((t - form) / thrust));
    float out = clamp01((t - form - thrust) / 260.f);
    float vis = clamp01((900.f - t) / 200.f);
    const float len = 28.f * k * g;
    PointF startTip(sc.A.x + dir.x * (len + 6.f * k), sc.A.y + dir.y * (len + 6.f * k));
    PointF endTip(sc.B.x + dir.x * (sc.halfB * 0.6f + 10.f * k * out), sc.B.y + dir.y * (sc.halfB * 0.6f + 10.f * k * out));
    PointF tip = lerp(startTip, endTip, push);
    PointF base(tip.x - dir.x * len, tip.y - dir.y * len);
    if (vis > 0.f && len > 1.f) {
        cv.taper({ tip, base }, 1.f * k, 18.f * k * g, deep, 0.5f * vis, false);
        cv.taper({ tip, base }, 1.f * k, 14.f * k * g, hot, 0.8f * vis);
        float spin = t * 0.06f;
        for (int r = 0; r < 5; ++r) {
            float u = (r + std::fmod(spin * 0.5f, 1.f)) / 5.f;
            PointF c = lerp(tip, base, u);
            float rr = 7.f * k * g * u;
            cv.line(PointF(c.x - perp.x * rr, c.y - perp.y * rr), PointF(c.x + perp.x * rr, c.y + perp.y * rr), 2.5f * k, rgb(255, 210, 245), 0.8f * vis);
        }
        cv.glow(tip, 6.f * k, WHITE, 0.9f * vis);
        cv.glow(lerp(tip, base, 0.5f), 14.f * k, hot, 0.35f * vis);
        cv.light(tip, hot, 3);
    }
    float a = t - form - thrust * 0.6f;
    if (a < 0.f) return;
    float v = clamp01(a / 550.f);
    PointF hit(sc.B.x, sc.B.y);
    if (a < 80.f) {
        cv.glow(hit, 26.f * k, hot, 0.7f * (1.f - a / 80.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 80.f);
    }
    // jato que sai pelas costas do alvo
    PointF back(hit.x + dir.x * (20.f + 40.f * easeOut(v)) * k, hit.y + dir.y * (20.f + 40.f * easeOut(v)) * k);
    comet(cv, { back, lerp(back, hit, 0.5f), hit }, 12.f * k * (1.f - v), deep, hot, WHITE, 0.9f * (1.f - v));
    // faíscas em hélice em volta do furo
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - i * 15.f) / 380.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = i * 1.3f + u * 6.f;
        float along = (u * 26.f - 6.f) * k;
        float rr = (5.f + 7.f * u) * k;
        PointF p(hit.x + dir.x * along + perp.x * std::cos(ang) * rr, hit.y + dir.y * along + perp.y * std::cos(ang) * rr - std::sin(ang) * rr * 0.4f);
        cv.glow(p, 3.f * k, hot, 0.8f * (1.f - u));
        cv.glow(p, 1.4f * k, WHITE, 1.f - u);
    }
    cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, hot, 0.8f * (1.f - v), 0.6f);
    cv.sparks(hit, fx.seed + 17u, 8, a, 420.f, 0.14f, rgb(255, 150, 230), 0.4f);
    groundMark(cv, Mat::Ground, feetB, 10.f * k, clamp01(a / 150.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    cv.light(hit, hot, (int)(4.f * (1.f - v)));
}

// Hyper Fang: duas presas enormes cor de marfim (com contorno escuro) surgem acima e abaixo do alvo e fecham com força;
// clarão da mordida, marcas de dente e lascas voando
void fxMv_hyper_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float bite = 260.f;
    const PointF c(sc.B.x, sc.B.y - sc.halfB * 0.1f);
    const float span = std::max(sc.halfB * 1.1f, 18.f * k);
    float open = t < bite ? 1.f - easeIn(clamp01((t - 80.f) / (bite - 80.f))) : 0.f;
    float appear = clamp01(t / 90.f);
    float vis = appear * clamp01((620.f - t) / 180.f);
    auto fang = [&](float side, float dx) {
        // side = -1 presa de cima (aponta para baixo), +1 de baixo (aponta para cima)
        float gapY = span * (0.15f + 0.85f * open);
        PointF root(c.x + dx, c.y + side * (gapY + 18.f * k));
        PointF tip(c.x + dx * 0.9f, c.y + side * (gapY - 2.f * k));
        PointF mid(lerp(root, tip, 0.5f).x + dx * 0.12f, lerp(root, tip, 0.5f).y);
        cv.taper({ root, mid, tip }, 13.f * k, 1.6f * k, rgb(60, 40, 40), 0.8f * vis, false);
        cv.taper({ root, mid, tip }, 10.f * k, 1.f * k, rgb(245, 238, 220), vis, false);
        cv.taper({ PointF(root.x - 2.f * k, root.y), PointF(mid.x - 1.5f * k, mid.y), tip }, 3.f * k, 0.6f * k, WHITE, 0.7f * vis, false);
    };
    if (vis > 0.f) {
        // sombra da boca
        cv.shade(c, span * 1.1f, span * (0.4f + 0.8f * open), rgb(40, 10, 20), 0.25f * vis);
        fang(-1.f, -9.f * k);
        fang(-1.f, 9.f * k);
        fang(1.f, -6.f * k);
        fang(1.f, 6.f * k);
    }
    float a = t - bite;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(c, 26.f * k, rgb(255, 240, 230), 0.6f * (1.f - a / 70.f));
        cv.glow(c, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    // traços de força horizontais da mordida
    for (int i = 0; i < 6; ++i) {
        float side = i < 3 ? -1.f : 1.f;
        float y = c.y + (i % 3 - 1) * 5.f * k;
        float r0 = (10.f + 6.f * easeOut(v)) * k, r1 = (22.f + 16.f * easeOut(v)) * k;
        cv.line(PointF(c.x + side * r0, y), PointF(c.x + side * r1, y + (i % 3 - 1) * 4.f * k), 3.f * k, rgb(90, 30, 30), 0.4f * (1.f - v), false);
        cv.line(PointF(c.x + side * r0, y), PointF(c.x + side * r1, y + (i % 3 - 1) * 4.f * k), 2.f * k, rgb(255, 235, 220), 0.9f * (1.f - v));
    }
    cv.ring(c, (6.f + 22.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 200, 190), 0.7f * (1.f - v), 0.6f);
    burst(cv, Mat::Normal, fx.color, c, fx.seed + 4u, a, 7, 480.f, 0.1f, 1.4f, 0.45f, sc.B.y + sc.halfB);
    cv.light(c, rgb(255, 230, 220), (int)(3.f * (1.f - v)));
}

// Hyper Voice: grito poderoso — arcos de onda sonora lilás com contorno escuro saem em pulsos da boca e abrem em cone até
// o fim do alcance, com o ar tremendo e poeira levantando no chão
void fxMv_hyper_voice(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const float halfAng = 0.55f;
    const Color c = rgb(205, 150, 255), outline = rgb(80, 30, 110);
    const float dur = (float)fx.duration;
    float env = clamp01(t / 100.f) * clamp01((dur - t) / 250.f);
    cv.glow(sc.from, 12.f * k, c, 0.5f * env);
    cv.glow(sc.from, 4.f * k, WHITE, 0.6f * env);
    for (int w = 0; w < 6; ++w) {
        float a = t - w * 110.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 520.f);
        if (u >= 1.f) continue;
        float r = 8.f * k + (L - 8.f * k) * easeOut(u);
        float spread = 0.25f + (halfAng - 0.25f) * u;
        std::vector<PointF> arc;
        for (int j = 0; j <= 10; ++j) {
            float ang = base - spread + 2.f * spread * j / 10.f;
            float rr = r * (1.f + 0.03f * std::sin(j * 1.7f + t * 0.03f));
            arc.emplace_back(sc.from.x + std::cos(ang) * rr, sc.from.y + std::sin(ang) * rr);
        }
        float al = (1.f - u) * (0.7f + 0.3f * (w % 2));
        float wd = (5.f - 2.f * u) * k;
        cv.polyline(arc, wd + 2.f * k, outline, 0.4f * al, false);
        cv.polyline(arc, wd, c, 0.9f * al);
        cv.polyline(arc, wd * 0.35f, WHITE, 0.6f * al);
    }
    // ar tremendo: manchas claras ao longo do cone
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 600.f + rnd(fx.seed, i, 1), 1.f);
        float lane = srnd(fx.seed, i, 2) * halfAng * u * L * 0.8f;
        PointF p(sc.from.x + dir.x * u * L + perp.x * lane, sc.from.y + dir.y * u * L + perp.y * lane);
        cv.glow(p, 7.f * k, c, 0.25f * bump(u) * env);
        PointF g(p.x, p.y + 10.f * k);
        cv.cloud(g, (4.f + 4.f * u) * k, u + i, i, rgb(200, 188, 170), 0.3f * bump(u) * env, false);
    }
    cv.light(sc.from, c, (int)(3.f * env));
}

// Last Resort: faíscas de todas as cores se juntam em quem usa (tudo o que restava), viram uma aura dourada, e ele
// avança num cometa dourado que explode no alvo em anéis multicoloridos
void fxMv_last_resort(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float charge = 550.f, dash = 170.f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    (void)L;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color gold = rgb(255, 200, 70);
    if (t < charge + 80.f) {
        float g = clamp01(t / charge);
        for (int i = 0; i < 12; ++i) {
            float st = rnd(fx.seed, i, 1) * charge * 0.5f;
            float u = clamp01((t - st) / 280.f);
            if (u <= 0.f || u >= 1.f) continue;
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float r = (40.f * (1.f - easeIn(u)) + 4.f) * k;
            PointF p(sc.A.x + std::cos(ang) * r, sc.A.y + std::sin(ang) * r * 0.7f);
            Color hc = hue(i / 12.f);
            cv.glow(p, 4.f * k, hc, 0.8f * bump(u));
            cv.glow(p, 1.6f * k, WHITE, bump(u));
        }
        float f = clamp01((charge + 80.f - t) / 80.f);
        cv.glow(sc.A, (10.f + 16.f * g) * k, gold, 0.45f * g * f);
        cv.ring(feetA, (10.f + 8.f * g) * k, 2.5f * k, gold, 0.7f * g * f, 0.45f, 0.06f, t * 0.02f);
        cv.groundLight(feetA, 24.f * k, gold, 0.6f * g * f);
        cv.light(sc.A, gold, (int)(4.f * g));
    }
    float m = t - charge;
    if (m < 0.f) return;
    auto at = [&](float ms) { return lerp(sc.A, sc.B, easeIn(clamp01(ms / dash)) * 0.95f); };
    if (m < dash + 150.f) {
        float fade = clamp01(1.f - (m - dash) / 150.f);
        float mm = std::min(m, dash);
        PointF p = at(mm);
        comet(cv, trailPath(at, mm, 18.f, 9), 22.f * k, rgb(200, 120, 30), gold, rgb(255, 250, 220), 0.9f * fade);
        cv.glow(p, 16.f * k, gold, 0.5f * fade);
        cv.light(p, gold, 3);
        for (int i = 0; i < 4; ++i) {
            float u = (i + 0.5f) / 4.f * clamp01(m / dash);
            PointF g = lerp(feetA, feetB, u);
            cv.cloud(PointF(g.x, g.y - 3.f * k), (5.f + 2.f * i) * k, i + t * 0.01f, i, rgb(200, 186, 160), 0.35f * fade, false);
        }
    }
    float a = m - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 650.f);
    if (a < 100.f) {
        cv.glow(sc.B, 40.f * k, gold, 0.7f * (1.f - a / 100.f));
        cv.glow(sc.B, 14.f * k, WHITE, 1.f - a / 100.f);
    }
    for (int r = 0; r < 4; ++r) {
        float u = clamp01((a - r * 60.f) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(sc.B, (6.f + (30.f + r * 6.f) * easeOut(u)) * k, 3.f * k * (1.f - u) + 0.5f * k, hue(rnd(fx.seed, r, 5) + r * 0.25f), 0.85f * (1.f - u), 0.65f);
    }
    for (int i = 0; i < 10; ++i) {
        float u = clamp01(a / 700.f);
        float ang = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (6.f + 24.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 10.f * easeOut(u)) * k - u * 8.f * k);
        cv.cloud(p, (5.f + 10.f * u) * k, i + u, i, rgb(196, 184, 164), 0.55f * bump(u), false);
    }
    cv.sparks(sc.B, fx.seed + 23u, 10, a, 520.f, 0.15f, gold, 0.5f);
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 8u, a, 7, 560.f, 0.1f, 1.7f, 0.6f, feetB.y);
    groundMark(cv, Mat::Ground, feetB, 16.f * k, clamp01(a / 120.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    cv.light(sc.B, gold, (int)(5.f * (1.f - v)));
}

// Lovely Kiss: quem usa sopra um beijo — um coração rosa com contorno voa balançando até o alvo e estoura em
// coraçõezinhos, deixando uma névoa rosada sonolenta girando em volta dele (lentidão)
void fxMv_lovely_kiss(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const Color pink = rgb(255, 110, 170), deep = rgb(150, 30, 80);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(320.f, L / k * 4.f);
    const float lead = 160.f;
    auto heart = [&](const PointF& p, float r, float rot, const Color& col, float al) {
        float cs = std::cos(rot), sn = std::sin(rot);
        auto rp = [&](float x, float y) { return PointF(p.x + x * cs - y * sn, p.y + x * sn + y * cs); };
        // contorno
        cv.disc(rp(-0.48f * r, -0.2f * r), 0.66f * r, 0.66f * r, 0.f, deep, 0.75f * al);
        cv.disc(rp(0.48f * r, -0.2f * r), 0.66f * r, 0.66f * r, 0.f, deep, 0.75f * al);
        cv.taper({ rp(0.f, 0.f), rp(0.f, 1.15f * r) }, 2.3f * r, 0.4f * r, deep, 0.75f * al, false);
        // miolo
        cv.disc(rp(-0.48f * r, -0.2f * r), 0.52f * r, 0.52f * r, 0.f, col, al);
        cv.disc(rp(0.48f * r, -0.2f * r), 0.52f * r, 0.52f * r, 0.f, col, al);
        cv.taper({ rp(0.f, -0.05f * r), rp(0.f, 0.95f * r) }, 1.95f * r, 0.3f * r, col, al, false);
        cv.glow(rp(-0.45f * r, -0.35f * r), 0.22f * r, WHITE, 0.8f * al);
    };
    // brilho no rosto de quem sopra
    if (t < lead + 80.f) {
        float u = clamp01(t / lead);
        cv.glow(PointF(sc.A.x, sc.Atop.y + 6.f * k), 10.f * k, pink, 0.5f * bump(u));
    }
    float m = t - lead;
    if (m < 0.f) return;
    if (m < travel) {
        float u = m / travel;
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * 12.f * k;
        p.x += std::sin(m * 0.02f) * 3.f * k;
        float pulse = 1.f + 0.12f * std::sin(m * 0.03f);
        cv.glow(p, 12.f * k, pink, 0.45f);
        heart(p, 6.f * k * pulse, std::sin(m * 0.015f) * 0.3f, pink, 1.f);
        for (int i = 0; i < 4; ++i) {
            float b = clamp01(u - (i + 1) * 0.07f);
            PointF q = lerp(sc.A, sc.B, b);
            q.y -= std::sin(b * PI) * 12.f * k;
            cv.glow(q, (2.5f - i * 0.4f) * k, rgb(255, 180, 215), 0.7f - i * 0.15f);
        }
        cv.light(p, pink, 2);
        return;
    }
    float a = m - travel;
    float v = clamp01(a / 700.f);
    if (a < 70.f) cv.glow(sc.B, 22.f * k, pink, 0.7f * (1.f - a / 70.f));
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((a - i * 20.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = i / 6.f * 2.f * PI + 0.3f;
        PointF p(sc.B.x + std::cos(ang) * 22.f * k * easeOut(u), sc.B.y + std::sin(ang) * 14.f * k * easeOut(u) - u * 14.f * k);
        heart(p, 3.f * k, srnd(fx.seed, i, 1) * 0.4f, i % 2 ? pink : rgb(255, 160, 200), 1.f - u);
    }
    // névoa sonolenta
    float mist = clamp01(a / 200.f) * clamp01(((float)fx.duration - t) / 350.f);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + t * 0.002f;
        PointF p(sc.B.x + std::cos(ang) * sc.halfB * 0.9f, sc.B.y + std::sin(ang) * sc.halfB * 0.35f + sc.halfB * 0.3f);
        cv.cloud(p, 9.f * k, ang, i, rgb(250, 170, 210), 0.3f * mist, false);
    }
    cv.ring(PointF(sc.B.x, sc.B.y + sc.halfB), (12.f + 4.f * std::sin(t * 0.01f)) * k, 2.5f * k, pink, 0.5f * mist, 0.45f);
    cv.light(sc.B, pink, (int)(2.f * mist));
}

// Mega Kick: quem usa gira e solta um chute enorme — meia-lua de vento cortando o alvo com o pé brilhando na ponta,
// choque forte com onda dupla, poeira e pedras saltando do chão
void fxMv_mega_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float swing = 260.f;
    const float R = std::max(22.f * k, sc.halfB * 1.4f);
    const float base = std::atan2(dir.y, dir.x);
    const PointF pivot(sc.B.x - dir.x * R * 0.55f, sc.B.y - dir.y * R * 0.55f);
    // arco do chute: vai de trás para a frente passando pelo alvo
    float u = easeIn(clamp01(t / swing));
    float fade = clamp01(1.f - (t - swing) / 180.f);
    if (fade > 0.f) {
        float a0 = base + PI * 0.55f, a1 = base - PI * 0.45f;
        float head = a0 + (a1 - a0) * u;
        std::vector<PointF> pts;
        for (int j = 0; j < 10; ++j) {
            float ang = head - (a1 - a0) * 0.06f * j * (u > 0.05f ? 1.f : 0.f);
            pts.emplace_back(pivot.x + std::cos(ang) * R, pivot.y + std::sin(ang) * R * 0.8f);
        }
        cv.taper(pts, 12.f * k, 2.f * k, rgb(90, 70, 50), 0.35f * fade, false);
        cv.taper(pts, 9.f * k, 1.f * k, rgb(255, 230, 190), 0.85f * fade);
        cv.glow(pts[0], 9.f * k, rgb(255, 210, 140), 0.7f * fade);
        cv.disc(pts[0], 5.f * k, 4.f * k, head, rgb(255, 240, 210), 0.9f * fade, true);
        cv.light(pts[0], rgb(255, 210, 150), 2);
    }
    float a = t - swing * 0.75f;
    if (a < 0.f) return;
    float v = clamp01(a / 550.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.3f, sc.B.y - sc.halfB * 0.2f);
    if (a < 80.f) {
        cv.glow(hit, 30.f * k, rgb(255, 230, 180), 0.65f * (1.f - a / 80.f));
        cv.glow(hit, 10.f * k, WHITE, 1.f - a / 80.f);
    }
    for (int r = 0; r < 2; ++r) {
        float q = clamp01((a - r * 70.f) / 450.f);
        if (q <= 0.f || q >= 1.f) continue;
        cv.ring(hit, (6.f + 32.f * easeOut(q)) * k, 3.f * k * (1.f - q) + 0.6f * k, rgb(255, 215, 150), 0.85f * (1.f - q), 0.55f);
    }
    for (int i = 0; i < 8; ++i) {
        float ang = base + srnd(fx.seed, i, 3) * 0.9f;
        float r0 = (8.f + 10.f * easeOut(v)) * k, r1 = r0 + (10.f + 8.f * rnd(fx.seed, i, 4)) * k;
        cv.taper({ PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0) },
                 3.f * k, 0.5f * k, rgb(255, 240, 210), 0.9f * (1.f - v));
    }
    for (int i = 0; i < 10; ++i) {
        float q = clamp01((a - (i % 3) * 20.f) / 700.f);
        if (q <= 0.f) continue;
        float ang = i / 10.f * 2.f * PI;
        float pushF = 0.6f + 0.6f * std::max(0.f, std::cos(ang) * dir.x + std::sin(ang) * dir.y);
        PointF p(feetB.x + std::cos(ang) * (5.f + 20.f * easeOut(q)) * k * pushF, feetB.y + std::sin(ang) * (2.f + 9.f * easeOut(q)) * k * pushF - q * 8.f * k);
        cv.cloud(p, (5.f + 10.f * q) * k, i + q, i, rgb(196, 184, 164), 0.55f * bump(std::min(1.f, q * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 2.f * k), fx.seed + 6u, a, 7, 560.f, 0.1f, 1.7f, 0.65f, feetB.y);
    groundMark(cv, Mat::Ground, feetB, 13.f * k, clamp01(a / 120.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    cv.light(hit, rgb(255, 220, 160), (int)(4.f * (1.f - v)));
}

// Mega Punch: punho de energia alaranjada se forma ao lado de quem usa, recua e dispara com linhas de velocidade;
// soco pesado com clarão, onda achatada, raios de impacto e poeira
void fxMv_mega_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float windup = 200.f, fly = 110.f;
    const Color skin = rgb(255, 170, 90), rim = rgb(120, 55, 20);
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.45f, sc.B.y - dir.y * sc.halfB * 0.35f);
    const float ang = std::atan2(dir.y, dir.x);
    auto fist = [&](const PointF& p, float r, float al) {
        cv.glow(p, r * 2.f, skin, 0.4f * al);
        cv.disc(p, r * 1.15f, r * 0.95f, ang, rim, 0.8f * al);
        cv.disc(p, r, r * 0.82f, ang, skin, al, false);
        for (int j = 0; j < 4; ++j) {
            float off = (j - 1.5f) * r * 0.42f;
            PointF kn(p.x + dir.x * r * 0.7f + perp.x * off, p.y + dir.y * r * 0.7f + perp.y * off);
            cv.disc(kn, r * 0.26f, r * 0.26f, 0.f, rim, 0.7f * al);
            cv.disc(kn, r * 0.2f, r * 0.2f, 0.f, rgb(255, 215, 160), al, false);
        }
        cv.glow(PointF(p.x - perp.x * r * 0.3f, p.y - perp.y * r * 0.3f), r * 0.4f, WHITE, 0.5f * al);
    };
    PointF side(sc.A.x + perp.x * 10.f * k, sc.A.y + perp.y * 10.f * k - 4.f * k);
    if (t < windup) {
        float u = clamp01(t / windup);
        PointF p(side.x - dir.x * 6.f * k * easeOut(u), side.y - dir.y * 6.f * k * easeOut(u));
        fist(p, 7.f * k * easeOut(clamp01(t / 120.f)), 1.f);
        cv.ring(p, (16.f - 10.f * u) * k, 2.5f * k, skin, 0.6f * u);
        cv.light(p, skin, 2);
    } else if (t < windup + fly + 60.f) {
        float u = easeIn(clamp01((t - windup) / fly));
        PointF back(side.x - dir.x * 6.f * k, side.y - dir.y * 6.f * k);
        PointF p = lerp(back, hit, u);
        float f = clamp01(1.f - (t - windup - fly) / 60.f);
        for (int i = 0; i < 7; ++i) {
            float lane = srnd(fx.seed, i, 1) * 10.f * k;
            PointF a(p.x + perp.x * lane, p.y + perp.y * lane);
            float len = (14.f + 18.f * rnd(fx.seed, i, 2)) * k * u;
            cv.taper({ a, PointF(a.x - dir.x * len, a.y - dir.y * len) }, 2.6f * k, 0.3f * k, rgb(255, 235, 200), 0.8f * f, false);
        }
        fist(p, 8.f * k, f);
        cv.light(p, skin, 2);
    }
    float a = t - windup - fly;
    if (a < 0.f) return;
    float v = clamp01(a / 480.f);
    if (a < 80.f) {
        cv.glow(hit, 28.f * k, rgb(255, 210, 150), 0.65f * (1.f - a / 80.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 80.f);
    }
    cv.ring(hit, (6.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, skin, 0.85f * (1.f - v), 0.55f);
    for (int i = 0; i < 10; ++i) {
        float ra = i / 10.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.2f;
        float r0 = (7.f + 12.f * easeOut(v)) * k, r1 = r0 + (6.f + 10.f * rnd(fx.seed, i, 4)) * k;
        PointF p0(hit.x + std::cos(ra) * r0, hit.y + std::sin(ra) * r0 * 0.8f);
        PointF p1(hit.x + std::cos(ra) * r1, hit.y + std::sin(ra) * r1 * 0.8f);
        cv.line(p0, p1, 3.4f * k, rim, 0.45f * (1.f - v), false);
        cv.line(p0, p1, 2.4f * k, rgb(255, 240, 210), 0.9f * (1.f - v));
    }
    for (int i = 0; i < 8; ++i) {
        float q = clamp01((a - (i % 2) * 30.f) / 650.f);
        if (q <= 0.f) continue;
        float ca = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ca) * (5.f + 18.f * easeOut(q)) * k, feetB.y + std::sin(ca) * (2.f + 8.f * easeOut(q)) * k - q * 7.f * k);
        cv.cloud(p, (5.f + 8.f * q) * k, i + q, i, rgb(196, 184, 164), 0.5f * bump(q), false);
    }
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 2.f * k), fx.seed + 5u, a, 5, 500.f, 0.08f, 1.5f, 0.6f, feetB.y);
    cv.light(hit, skin, (int)(4.f * (1.f - v)));
}

// Milk Drink: gotas de leite cremoso (com contorno) caem em espiral sobre quem usa e se desfazem num brilho morno,
// enquanto bolhas e partículas verdes de cura sobem do corpo
void fxMv_milk_drink(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& s = *sc.self;
    const float k = s.k() * 1.4f;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float dur = (float)fx.duration;
    float env = clamp01(t / 200.f) * clamp01((dur - t) / 350.f);
    const Color cream = rgb(255, 248, 225), rim = rgb(170, 150, 120), heal = rgb(110, 235, 120);
    s.groundLight(feet, 22.f * k, rgb(255, 235, 200), 0.5f * env);
    s.glow(sc.A, sc.halfA * 1.1f, rgb(255, 225, 190), 0.3f * env);
    for (int i = 0; i < 8; ++i) {
        float st = i * 70.f;
        float u = clamp01((t - st) / 520.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = i * 1.9f + u * 3.f;
        float r = (16.f * (1.f - u) + 3.f) * k;
        PointF p(sc.A.x + std::cos(ang) * r, sc.Atop.y - 16.f * k + (sc.A.y - sc.Atop.y + 16.f * k) * easeIn(u) + std::sin(ang) * r * 0.35f);
        float sz = 3.f * k;
        s.disc(p, sz * 1.25f, sz * 1.55f, 0.f, rim, 0.7f * (1.f - u * 0.5f));
        s.disc(p, sz, sz * 1.3f, 0.f, cream, 1.f - u * 0.4f);
        s.glow(PointF(p.x - sz * 0.35f, p.y - sz * 0.4f), sz * 0.35f, WHITE, 0.9f);
        if (u > 0.85f) s.glow(p, 8.f * k, cream, 0.5f * (1.f - u) / 0.15f);
    }
    for (int i = 0; i < 9; ++i) {
        float life = 650.f;
        float u = std::fmod(t + rnd(fx.seed, i, 1) * life, life) / life;
        float xo = srnd(fx.seed, i, 2) * 14.f * k;
        PointF p(sc.A.x + xo + std::sin(u * 6.f + i) * 2.f * k, feet.y - u * sc.halfA * 2.2f);
        float al = bump(u) * env * clamp01((t - 200.f) / 200.f);
        if (i % 3 == 0) {
            s.ring(p, 2.6f * k, 1.f * k, rgb(220, 200, 170), 0.6f * al, 1.f, 0.f, 0.f, false);
            s.glow(PointF(p.x - 0.8f * k, p.y - 0.8f * k), 0.9f * k, WHITE, al);
        } else {
            s.glow(p, 3.5f * k, heal, 0.7f * al);
            s.glow(p, 1.3f * k, rgb(230, 255, 230), al);
        }
    }
    s.light(sc.A, rgb(220, 255, 210), (int)(3.f * env));
}

// Minimize: anéis e contorno da silhueta se fecham sobre quem usa como se o corpo encolhesse, deixando cópias
// fantasma menores, e um puff com brilhos no fim
void fxMv_minimize(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& s = *sc.self;
    const float k = s.k() * 1.4f;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const Color c = rgb(150, 200, 255), deep = rgb(40, 70, 130);
    const float shrink = 600.f;
    for (int r = 0; r < 4; ++r) {
        float u = clamp01((t - r * 110.f) / 380.f);
        if (u <= 0.f || u >= 1.f) continue;
        float rr = (34.f * (1.f - easeIn(u)) + 3.f) * k;
        s.ring(feet, rr, 3.4f * k, deep, 0.35f * bump(u), 0.45f, 0.f, 0.f, false);
        s.ring(feet, rr, 2.4f * k, c, 0.9f * bump(u), 0.45f);
    }
    // contorno da silhueta encolhendo
    float g = clamp01(t / shrink);
    if (t < shrink + 120.f) {
        float f = clamp01((shrink + 120.f - t) / 120.f);
        for (int j = 0; j < 3; ++j) {
            float sc2 = 1.f - 0.65f * clamp01(g - j * 0.15f);
            float h = sc.halfA * 1.05f * sc2, w = sc.halfA * 0.7f * sc2;
            PointF cen(feet.x, feet.y - h);
            s.ring(cen, w, 2.5f * k, j == 0 ? c : rgb(200, 225, 255), (0.8f - j * 0.22f) * f, h / std::max(1.f, w));
        }
    }
    float a = t - shrink;
    if (a >= 0.f) {
        float v = clamp01(a / 400.f);
        PointF p(feet.x, feet.y - 6.f * k);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI;
            PointF q(p.x + std::cos(ang) * 10.f * k * easeOut(v), p.y + std::sin(ang) * 5.f * k * easeOut(v) - v * 4.f * k);
            s.cloud(q, (3.f + 5.f * v) * k, ang, i, rgb(225, 235, 250), 0.5f * bump(v), false);
        }
        for (int i = 0; i < 5; ++i) {
            PointF q(p.x + srnd(fx.seed, i, 1) * 14.f * k, p.y + srnd(fx.seed, i, 2) * 10.f * k - v * 6.f * k);
            float al = bump(clamp01(v * 1.4f - i * 0.08f));
            s.line(PointF(q.x - 3.f * k, q.y), PointF(q.x + 3.f * k, q.y), 2.5f * k, c, al);
            s.line(PointF(q.x, q.y - 3.f * k), PointF(q.x, q.y + 3.f * k), 2.5f * k, c, al);
            s.glow(q, 1.2f * k, WHITE, al);
        }
    }
    s.light(sc.A, c, (int)(2.f * clamp01(((float)fx.duration - t) / 300.f)));
}

// Morning Sun: um sol pálido surge acima de quem usa e desce raios dourados de luz da manhã sobre ele; coluna de luz
// morna, poeira de luz subindo e o chão iluminado (cura)
void fxMv_morning_sun(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& s = *sc.self;
    const float k = s.k() * 1.4f;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float dur = (float)fx.duration;
    float env = clamp01(t / 350.f) * clamp01((dur - t) / 400.f);
    const Color sun = rgb(255, 215, 110), warm = rgb(255, 170, 70);
    PointF sp(sc.A.x + 6.f * k, sc.Atop.y - 30.f * k + 6.f * k * (1.f - clamp01(t / 500.f)));
    s.glow(sp, 22.f * k, warm, 0.4f * env);
    s.glow(sp, 12.f * k, sun, 0.7f * env);
    s.disc(sp, 6.5f * k, 6.5f * k, 0.f, rgb(255, 240, 190), 0.9f * env, true);
    s.ring(sp, (10.f + 1.5f * std::sin(t * 0.008f)) * k, 2.5f * k, sun, 0.6f * env);
    // raios descendo
    for (int i = 0; i < 7; ++i) {
        float off = (i - 3) * 6.f * k;
        float flick = 0.7f + 0.3f * std::sin(t * 0.006f + i * 1.7f);
        PointF top(sp.x + off * 0.3f, sp.y + 6.f * k);
        PointF bot(feet.x + off * 1.3f, feet.y);
        s.taper({ top, lerp(top, bot, 0.5f), bot }, 5.f * k, 2.5f * k, sun, 0.35f * flick * env);
    }
    s.glow(sc.A, sc.halfA * 1.2f, sun, 0.3f * env);
    s.groundLight(feet, 26.f * k, sun, 0.7f * env);
    for (int i = 0; i < 10; ++i) {
        float life = 800.f;
        float u = std::fmod(t + rnd(fx.seed, i, 1) * life, life) / life;
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * 16.f * k, feet.y - u * sc.halfA * 2.3f);
        float al = bump(u) * env;
        s.glow(p, 2.8f * k, warm, 0.7f * al);
        s.glow(p, 1.1f * k, rgb(255, 250, 220), al);
    }
    s.light(sc.A, sun, (int)(4.f * env));
}

// Natural Gift: uma fruta silvestre (cor sorteada) com folha brota na frente de quem usa, cresce brilhando e é
// arremessada no alvo, estourando em suco, sementes e folhas
void fxMv_natural_gift(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color berry = hue(0.75f + rnd(fx.seed, 0, 9) * 0.4f);
    const Color rim = darker(berry, 0.45f), leaf = rgb(70, 170, 60);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float grow = 320.f, travel = 200.f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    PointF start(sc.A.x + dir.x * 10.f * k, sc.A.y + dir.y * 10.f * k - 4.f * k);
    auto fruit = [&](const PointF& p, float r, float rot, float al) {
        cv.glow(p, r * 2.f, berry, 0.35f * al);
        cv.disc(p, r * 1.18f, r * 1.12f, 0.f, rim, 0.8f * al);
        cv.disc(p, r, r * 0.95f, 0.f, berry, al);
        cv.glow(PointF(p.x - r * 0.35f, p.y - r * 0.35f), r * 0.35f, WHITE, 0.8f * al);
        PointF stem(p.x + std::sin(rot) * r, p.y - std::cos(rot) * r);
        PointF lt(stem.x + std::cos(rot) * r * 1.1f, stem.y + std::sin(rot) * r * 1.1f - r * 0.3f);
        cv.taper({ lt, stem }, r * 0.2f, r * 0.75f, darker(leaf, 0.5f), 0.8f * al, false);
        cv.taper({ lt, stem }, r * 0.14f, r * 0.6f, leaf, al, false);
    };
    if (t < grow) {
        float u = easeOut(clamp01(t / grow));
        for (int i = 0; i < 5; ++i) {
            float q = std::fmod(t / 300.f + i * 0.2f, 1.f);
            float ang = i * 1.256f;
            PointF p(start.x + std::cos(ang) * 14.f * k * (1.f - q), start.y + std::sin(ang) * 10.f * k * (1.f - q));
            cv.glow(p, 2.5f * k, rgb(150, 240, 120), 0.8f * bump(q));
        }
        fruit(start, 5.5f * k * u, std::sin(t * 0.02f) * 0.3f, 1.f);
        cv.light(start, berry, 2);
        return;
    }
    float m = t - grow;
    if (m < travel) {
        float u = m / travel;
        PointF p = lerp(start, sc.B, u);
        p.y -= std::sin(u * PI) * 10.f * k;
        fruit(p, 5.5f * k, m * 0.03f, 1.f);
        cv.light(p, berry, 2);
        return;
    }
    float a = m - travel;
    float v = clamp01(a / 500.f);
    if (a < 70.f) {
        cv.glow(sc.B, 24.f * k, berry, 0.75f * (1.f - a / 70.f));
        cv.glow(sc.B, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(sc.B, (4.f + 22.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, berry, 0.8f * (1.f - v), 0.6f);
    for (int i = 0; i < 9; ++i) {
        float life = 420.f + 120.f * rnd(fx.seed, i, 1);
        float u = clamp01(a / life);
        if (u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float sp = (10.f + 18.f * rnd(fx.seed, i, 3)) * k;
        PointF p(sc.B.x + std::cos(ang) * sp * easeOut(u), sc.B.y + std::sin(ang) * sp * 0.7f * easeOut(u) - 8.f * k * u + 22.f * k * u * u);
        p.y = std::min(p.y, feetB.y);
        if (i % 3 == 0) {
            cv.taper({ p, PointF(p.x + std::cos(ang + u * 5.f) * 4.f * k, p.y + std::sin(ang + u * 5.f) * 4.f * k) }, 3.f * k, 1.f * k, leaf, 1.f - u, false);
        } else {
            cv.disc(p, 2.2f * k, 2.2f * k, 0.f, rim, 0.7f * (1.f - u));
            cv.disc(p, 1.7f * k, 1.7f * k, 0.f, berry, 1.f - u);
        }
    }
    cv.shade(feetB, 12.f * k, 5.f * k, rim, 0.35f * clamp01(a / 150.f) * clamp01(((float)fx.duration - t) / 300.f));
    cv.light(sc.B, berry, (int)(3.f * (1.f - v)));
}

// Pay Day: moedas douradas giram para fora de quem usa, voam em arco, batem no alvo com tilintar de brilho e quicam
// até o chão, onde ficam reluzindo antes de sumir
void fxMv_pay_day(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const Color gold = rgb(255, 205, 60), rim = rgb(150, 95, 20);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const int N = 6;
    const float travel = 220.f, gap = 55.f;
    auto coin = [&](const PointF& p, float r, float spin, float al) {
        float w = r * (0.25f + 0.75f * std::fabs(std::cos(spin)));
        cv.disc(p, w * 1.2f + 0.6f * k, r * 1.2f, 0.f, rim, 0.85f * al);
        cv.disc(p, w, r, 0.f, gold, al);
        cv.disc(p, w * 0.55f, r * 0.55f, 0.f, rgb(230, 170, 40), 0.7f * al);
        cv.glow(PointF(p.x - w * 0.3f, p.y - r * 0.35f), r * 0.35f, WHITE, 0.8f * al);
    };
    auto twinkle = [&](const PointF& p, float r, float al) {
        cv.line(PointF(p.x - r, p.y), PointF(p.x + r, p.y), 2.5f * k, rgb(255, 230, 120), al);
        cv.line(PointF(p.x, p.y - r), PointF(p.x, p.y + r), 2.5f * k, rgb(255, 230, 120), al);
        cv.glow(p, r * 0.4f, WHITE, al);
    };
    if (t < 200.f) cv.glow(sc.A, 14.f * k, gold, 0.5f * bump(t / 200.f));
    for (int i = 0; i < N; ++i) {
        float st = i * gap;
        float a = t - st;
        if (a < 0.f) continue;
        PointF target(sc.B.x + srnd(fx.seed, i, 1) * sc.halfB * 0.4f, sc.B.y + srnd(fx.seed, i, 2) * sc.halfB * 0.3f);
        float arc = (14.f + 8.f * rnd(fx.seed, i, 3)) * k;
        float spin = t * 0.03f + i;
        if (a < travel) {
            float u = a / travel;
            PointF p = lerp(sc.A, target, u);
            p.y -= std::sin(u * PI) * arc;
            coin(p, 4.f * k, spin, 1.f);
            cv.light(p, gold, 1);
            continue;
        }
        float h = a - travel;
        if (h < 60.f) twinkle(target, 7.f * k, 1.f - h / 60.f);
        // quica até o chão
        float side = srnd(fx.seed, i, 4);
        float bounceT = 380.f;
        float u = clamp01(h / bounceT);
        PointF land(target.x + side * 18.f * k, feetB.y + srnd(fx.seed, i, 5) * 4.f * k);
        PointF p = lerp(target, land, u);
        p.y -= std::sin(u * PI) * 10.f * k * (1.f - u * 0.3f);
        float rest = clamp01(((float)fx.duration - t) / 250.f);
        if (u < 1.f) coin(p, 4.f * k, spin, 1.f);
        else {
            cv.shade(PointF(land.x, land.y + 1.f * k), 4.f * k, 1.6f * k, rgb(40, 30, 10), 0.35f * rest);
            coin(land, 3.6f * k, 1.3f, rest);
            float tw = std::sin(t * 0.012f + i * 2.f);
            if (tw > 0.7f) twinkle(PointF(land.x + 1.5f * k, land.y - 2.f * k), 4.f * k, (tw - 0.7f) / 0.3f * rest);
        }
    }
    float a0 = t - travel;
    if (a0 >= 0.f && a0 < 450.f) {
        float v = a0 / 450.f;
        cv.ring(sc.B, (5.f + 18.f * easeOut(v)) * k, 2.5f * k * (1.f - v), gold, 0.6f * (1.f - v), 0.6f);
        cv.light(sc.B, gold, 2);
    }
}

// Perish Song: notas sombrias roxas flutuam de quem usa até o alvo e giram em volta dele; três badaladas soam em
// anéis escuros que se fecham, com uma névoa fúnebre descendo
void fxMv_perish_song(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const Color c = rgb(170, 90, 230), deep = rgb(45, 10, 70);
    const float dur = (float)fx.duration;
    auto note = [&](const PointF& p, float r, float al, bool twin) {
        PointF h1(p.x, p.y);
        PointF top1(p.x + r * 0.9f, p.y - r * 3.f);
        cv.disc(h1, r * 1.2f, r * 0.95f, -0.4f, deep, 0.8f * al);
        cv.disc(h1, r, r * 0.75f, -0.4f, c, al);
        cv.line(PointF(p.x + r * 0.85f, p.y), top1, 2.5f * k, deep, 0.7f * al, false);
        cv.line(PointF(p.x + r * 0.85f, p.y), top1, 1.6f * k, c, al);
        if (twin) {
            PointF h2(p.x + r * 2.4f, p.y - r * 0.5f), top2(h2.x + r * 0.9f, h2.y - r * 3.f);
            cv.disc(h2, r * 1.2f, r * 0.95f, -0.4f, deep, 0.8f * al);
            cv.disc(h2, r, r * 0.75f, -0.4f, c, al);
            cv.line(PointF(h2.x + r * 0.85f, h2.y), top2, 2.5f * k, deep, 0.7f * al, false);
            cv.line(top1, top2, 3.f * k, deep, al, false);
        } else {
            cv.taper({ top1, PointF(top1.x + r * 1.2f, top1.y + r * 1.4f) }, 2.8f * k, 0.8f * k, c, al, false);
        }
        cv.glow(p, r * 2.f, c, 0.3f * al);
    };
    // notas viajando
    for (int i = 0; i < 6; ++i) {
        float st = i * 120.f;
        float u = clamp01((t - st) / 700.f);
        if (u <= 0.f) continue;
        float orbitT = t - st - 700.f;
        PointF p;
        float al;
        if (u < 1.f) {
            p = lerp(sc.A, sc.B, easeOut(u));
            p.y += std::sin(u * 9.f + i) * 6.f * k - std::sin(u * PI) * 14.f * k;
            al = clamp01(u * 5.f);
        } else {
            float ang = orbitT * 0.004f + i * 2.f * PI / 6.f;
            p = PointF(sc.B.x + std::cos(ang) * (sc.halfB + 8.f * k), sc.B.y - 4.f * k + std::sin(ang) * sc.halfB * 0.4f);
            al = clamp01((dur - t) / 350.f);
        }
        note(p, 2.6f * k, al, i % 2 == 1);
    }
    // três badaladas
    for (int b = 0; b < 3; ++b) {
        float a = t - 750.f - b * 260.f;
        if (a < 0.f) continue;
        float v = clamp01(a / 420.f);
        if (v >= 1.f) continue;
        float r = (34.f - 24.f * easeOut(v)) * k;
        cv.ring(sc.B, r, 4.f * k, deep, 0.5f * bump(v), 0.75f, 0.f, 0.f, false);
        cv.ring(sc.B, r, 2.5f * k, c, 0.9f * bump(v), 0.75f);
        if (a < 60.f) cv.glow(sc.B, 18.f * k, c, 0.5f * (1.f - a / 60.f));
    }
    float mist = clamp01((t - 700.f) / 300.f) * clamp01((dur - t) / 350.f);
    for (int i = 0; i < 5; ++i) {
        float u = std::fmod(t / 900.f + i * 0.2f, 1.f);
        PointF p(sc.B.x + srnd(fx.seed, i, 1) * sc.halfB * 0.9f, sc.B.y - sc.halfB * 1.2f + u * sc.halfB * 2.2f);
        cv.cloud(p, 8.f * k, u * 2.f + i, i, rgb(60, 25, 80), 0.3f * bump(u) * mist, false);
    }
    cv.groundLight(PointF(sc.B.x, sc.B.y + sc.halfB), 18.f * k, c, 0.4f * mist);
    cv.light(sc.B, c, (int)(2.f * mist));
}

// Pound: pancada com a mão aberta — palma achatada estala no alvo, estrela de traços de impacto com contorno, onda
// curta e poeirinha
void fxMv_pound(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float hitT = 130.f;
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f - 3.f * k);
    const float ang = std::atan2(dir.y, dir.x);
    // palma: vem de cima/lado e achata no impacto
    if (t < hitT + 120.f) {
        float u = easeIn(clamp01(t / hitT));
        float f = clamp01(1.f - (t - hitT) / 120.f);
        PointF from(hit.x - dir.x * 22.f * k + perp.x * 10.f * k, hit.y - dir.y * 22.f * k + perp.y * 10.f * k - 8.f * k);
        PointF p = lerp(from, hit, u);
        float squash = t > hitT ? 0.6f : 1.f;
        cv.taper({ p, from }, 9.f * k, 1.f * k, rgb(255, 240, 220), 0.4f * u * f, false);
        cv.disc(p, 7.f * k * squash, 8.5f * k, ang, rgb(140, 90, 60), 0.75f * f);
        cv.disc(p, 6.f * k * squash, 7.5f * k, ang, rgb(255, 215, 175), f);
        cv.glow(PointF(p.x - 1.5f * k, p.y - 2.f * k), 2.5f * k, WHITE, 0.6f * f);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 360.f);
    if (a < 50.f) cv.glow(hit, 16.f * k, rgb(255, 245, 225), 0.7f * (1.f - a / 50.f));
    for (int i = 0; i < 7; ++i) {
        float ra = i / 7.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.25f;
        float r0 = (5.f + 5.f * easeOut(v)) * k, r1 = r0 + (6.f + 5.f * rnd(fx.seed, i, 2)) * k;
        PointF p0(hit.x + std::cos(ra) * r0, hit.y + std::sin(ra) * r0);
        PointF p1(hit.x + std::cos(ra) * r1, hit.y + std::sin(ra) * r1);
        cv.line(p0, p1, 3.6f * k, rgb(70, 50, 40), 0.55f * (1.f - v), false);
        cv.line(p0, p1, 2.5f * k, rgb(255, 240, 200), 1.f - v);
    }
    cv.ring(hit, (4.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, rgb(255, 225, 170), 0.7f * (1.f - v), 0.6f);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    for (int i = 0; i < 4; ++i) {
        float q = clamp01(a / 450.f);
        PointF p(feetB.x + srnd(fx.seed, i, 3) * 12.f * k * easeOut(q), feetB.y - q * 5.f * k);
        cv.cloud(p, (3.f + 5.f * q) * k, i + q, i, rgb(196, 184, 164), 0.4f * bump(q), false);
    }
    cv.light(hit, rgb(255, 230, 190), (int)(2.f * (1.f - v)));
}

// Present: uma caixa de presente vermelha com fita dourada é jogada em arco, cai no alvo, treme e explode em clarão,
// fumaça, confete colorido e faíscas
void fxMv_present(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const float travel = 300.f, wobble = 200.f;
    const PointF land(sc.B.x, sc.B.y + sc.halfB * 0.3f);
    const Color red = rgb(225, 50, 60), ribbon = rgb(255, 210, 60), outline = rgb(80, 15, 20);
    auto box = [&](const PointF& p, float r, float rot, float al) {
        float cs = std::cos(rot), sn = std::sin(rot);
        auto rp = [&](float x, float y) { return PointF(p.x + x * cs - y * sn, p.y + x * sn + y * cs); };
        cv.line(rp(-r * 1.1f, 0.f), rp(r * 1.1f, 0.f), r * 2.25f, outline, 0.85f * al, false);
        cv.line(rp(-r * 0.95f, 0.f), rp(r * 0.95f, 0.f), r * 1.95f, red, al, false);
        cv.line(rp(-r * 1.f, -r * 0.35f), rp(r * 1.f, -r * 0.35f), r * 0.35f, rgb(255, 120, 120), 0.5f * al, false);
        cv.line(rp(0.f, -r * 0.95f), rp(0.f, r * 0.95f), r * 0.45f, ribbon, al, false);
        cv.line(rp(-r * 0.95f, 0.f), rp(r * 0.95f, 0.f), r * 0.45f, ribbon, al, false);
        cv.disc(rp(-r * 0.4f, -r * 1.15f), r * 0.42f, r * 0.28f, rot - 0.5f, ribbon, al);
        cv.disc(rp(r * 0.4f, -r * 1.15f), r * 0.42f, r * 0.28f, rot + 0.5f, ribbon, al);
        cv.disc(rp(0.f, -r * 1.05f), r * 0.2f, r * 0.2f, 0.f, rgb(200, 140, 20), al);
    };
    if (t < travel) {
        float u = t / travel;
        PointF p = lerp(sc.A, land, u);
        p.y -= std::sin(u * PI) * 22.f * k;
        cv.shade(lerp(PointF(sc.A.x, sc.A.y + sc.halfA), PointF(land.x, sc.B.y + sc.halfB), u), 6.f * k, 2.f * k, rgb(30, 20, 10), 0.3f);
        box(p, 6.f * k, u * PI * 1.5f, 1.f);
        return;
    }
    float w = t - travel;
    if (w < wobble) {
        float shake = std::sin(w * 0.12f) * 0.25f * (w / wobble);
        float sq = w < 60.f ? 1.f - 0.2f * bump(w / 60.f) : 1.f;
        cv.shade(PointF(land.x, sc.B.y + sc.halfB), 8.f * k, 2.5f * k, rgb(30, 20, 10), 0.35f);
        box(PointF(land.x, land.y + (1.f - sq) * 6.f * k), 6.f * k, shake, 1.f);
        cv.glow(land, 10.f * k, rgb(255, 200, 120), 0.3f * w / wobble);
        return;
    }
    float a = w - wobble;
    float v = clamp01(a / 600.f);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    if (a < 90.f) {
        cv.glow(land, 34.f * k, rgb(255, 200, 100), 0.8f * (1.f - a / 90.f));
        cv.glow(land, 12.f * k, WHITE, 1.f - a / 90.f);
    }
    cv.ring(land, (6.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, rgb(255, 170, 80), 0.85f * (1.f - v), 0.6f);
    for (int i = 0; i < 12; ++i) {
        float life = 500.f + 200.f * rnd(fx.seed, i, 1);
        float u = clamp01(a / life);
        if (u >= 1.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float sp = (14.f + 20.f * rnd(fx.seed, i, 3)) * k;
        PointF p(land.x + std::cos(ang) * sp * easeOut(u), land.y + std::sin(ang) * sp * 0.6f * easeOut(u) - 18.f * k * u + 26.f * k * u * u);
        p.y = std::min(p.y, feetB.y);
        cv.disc(p, 2.6f * k, 1.4f * k, ang + u * 12.f, hue(rnd(fx.seed, i, 4)), 1.f - u);
    }
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((a - 40.f) / 650.f);
        if (u <= 0.f) continue;
        PointF p(land.x + srnd(fx.seed, i, 5) * 10.f * k, land.y - u * 18.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(70, 65, 62), 0.45f * bump(u), false);
    }
    cv.sparks(land, fx.seed + 29u, 8, a, 400.f, 0.14f, rgb(255, 190, 90), 0.5f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 10.f * k, clamp01(a / 100.f) * clamp01(((float)fx.duration - t) / 300.f), fx.seed);
    cv.light(land, rgb(255, 170, 80), (int)(5.f * (1.f - v)));
}

// Rage: quem usa ferve de raiva — aura vermelha pulsando com sinais de veia saltando, depois investe com rastro
// vermelho e o choque explode em onda rubra e faíscas
void fxMv_rage(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color red = rgb(235, 40, 30), deep = rgb(90, 10, 10);
    const float boil = 300.f, dash = 120.f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    auto vein = [&](const PointF& p, float r, float al) {
        for (int j = 0; j < 4; ++j) {
            float ang = j * PI * 0.5f + PI * 0.25f;
            PointF o(p.x + std::cos(ang) * r * 0.45f, p.y + std::sin(ang) * r * 0.45f);
            PointF a1(o.x + std::cos(ang + PI * 0.75f) * r * 0.5f, o.y + std::sin(ang + PI * 0.75f) * r * 0.5f);
            PointF a2(o.x + std::cos(ang - PI * 0.75f) * r * 0.5f, o.y + std::sin(ang - PI * 0.75f) * r * 0.5f);
            cv.polyline({ a1, o, a2 }, 3.6f * k, deep, 0.6f * al, false);
            cv.polyline({ a1, o, a2 }, 2.5f * k, red, al);
        }
    };
    if (t < boil + dash) {
        float g = clamp01(t / boil);
        float pulse = 0.7f + 0.3f * std::sin(t * 0.04f);
        cv.glow(sc.A, sc.halfA * 1.3f, red, 0.35f * g * pulse);
        cv.groundLight(feetA, 20.f * k, red, 0.5f * g);
        for (int i = 0; i < 6; ++i) {
            float life = 300.f;
            float u = std::fmod(t + rnd(fx.seed, i, 1) * life, life) / life;
            PointF p(sc.A.x + srnd(fx.seed, i, 2) * 12.f * k, feetA.y - u * sc.halfA * 2.f);
            cv.flame(p, 3.f * k, 7.f * k, srnd(fx.seed, i, 3) * 0.2f, red, 0.6f * bump(u) * g);
        }
        float vb = clamp01((t - 80.f) / 120.f);
        vein(PointF(sc.A.x + 8.f * k, sc.Atop.y - 2.f * k), 8.f * k * (0.9f + 0.15f * std::sin(t * 0.05f)), vb);
        cv.light(sc.A, red, 3);
    }
    float m = t - boil;
    if (m < 0.f) return;
    if (m < dash + 140.f) {
        float head = easeIn(clamp01(m / dash));
        float fade = clamp01(1.f - (m - dash) / 140.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, std::max(sc.halfA, sc.halfB) * 1.3f, 4.f * k, red, 0.45f * fade);
        for (int i = 0; i < 7; ++i) {
            float lane = srnd(fx.seed, i, 4) * sc.halfA;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            float len = (0.3f + 0.4f * rnd(fx.seed, i, 5)) * L * head;
            cv.taper({ a, PointF(a.x - dir.x * len, a.y - dir.y * len) }, 2.8f * k, 0.3f * k, rgb(255, 130, 110), 0.85f * fade, false);
        }
    }
    float a = m - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 480.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.3f);
    if (a < 70.f) {
        cv.glow(hit, 26.f * k, red, 0.7f * (1.f - a / 70.f));
        cv.glow(hit, 8.f * k, rgb(255, 220, 200), 1.f - a / 70.f);
    }
    cv.ring(hit, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.5f * k, red, 0.85f * (1.f - v), 0.55f);
    cv.ring(feetB, (8.f + 22.f * easeOut(v)) * k, 2.5f * k * (1.f - v), deep, 0.5f * (1.f - v), 0.45f, 0.f, 0.f, false);
    cv.sparks(hit, fx.seed + 31u, 9, a, 400.f, 0.14f, rgb(255, 90, 60), 0.45f);
    for (int i = 0; i < 6; ++i) {
        float q = clamp01(a / 600.f);
        float ca = i / 6.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ca) * (5.f + 16.f * easeOut(q)) * k, feetB.y + std::sin(ca) * (2.f + 7.f * easeOut(q)) * k - q * 6.f * k);
        cv.cloud(p, (4.f + 8.f * q) * k, i + q, i, rgb(196, 184, 164), 0.45f * bump(q), false);
    }
    cv.light(hit, red, (int)(4.f * (1.f - v)));
}

// Raging Bull: dois chifres de energia se acendem na frente de quem usa, que dispara como um touro levantando muita
// poeira e rachando o chão; o choque estilhaça uma barreira em cacos de vidro e sacode o chão
void fxMv_raging_bull(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float ready = 260.f, dash = 160.f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color horn = rgb(255, 190, 90), hornDeep = rgb(130, 60, 20);
    auto horns = [&](const PointF& c, float al) {
        for (int s = -1; s <= 1; s += 2) {
            PointF root(c.x + perp.x * s * 7.f * k, c.y + perp.y * s * 7.f * k - 3.f * k);
            PointF mid(root.x + dir.x * 6.f * k + perp.x * s * 6.f * k, root.y + dir.y * 6.f * k + perp.y * s * 6.f * k - 4.f * k);
            PointF tip(mid.x + dir.x * 9.f * k - perp.x * s * 1.f * k, mid.y + dir.y * 9.f * k - perp.y * s * 1.f * k - 4.f * k);
            cv.taper({ root, mid, tip }, 7.5f * k, 1.4f * k, hornDeep, 0.75f * al, false);
            cv.taper({ root, mid, tip }, 5.5f * k, 1.f * k, horn, al);
            cv.glow(tip, 3.f * k, WHITE, 0.8f * al);
        }
    };
    // patada no chão e chifres acendendo
    if (t < ready) {
        float u = clamp01(t / ready);
        horns(PointF(sc.A.x + dir.x * 8.f * k, sc.A.y + dir.y * 8.f * k), easeOut(u));
        for (int i = 0; i < 4; ++i) {
            float q = std::fmod(t / 220.f + i * 0.25f, 1.f);
            PointF p(feetA.x - dir.x * (6.f + 10.f * q) * k + srnd(fx.seed, i, 1) * 6.f * k, feetA.y - q * 6.f * k);
            cv.cloud(p, (3.f + 5.f * q) * k, q + i, i, rgb(190, 175, 150), 0.45f * bump(q), false);
        }
        cv.light(sc.A, horn, 2);
    }
    float m = t - ready;
    if (m < 0.f) return;
    float head = easeIn(clamp01(m / dash));
    // rachadura no chão pelo caminho
    float crackA = clamp01(((float)fx.duration - t) / 350.f);
    {
        std::vector<PointF> path = jagged(feetA, lerp(feetA, feetB, 0.9f * head), fx.seed, 4.f * k, 8);
        cv.polyline(path, 3.f * k, rgb(70, 55, 40), 0.6f * crackA, false);
    }
    if (m < dash + 160.f) {
        float fade = clamp01(1.f - (m - dash) / 160.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, std::max(sc.halfA, sc.halfB) * 1.4f, 5.f * k, rgb(255, 170, 90), 0.35f * fade);
        horns(front, fade);
        for (int i = 0; i < 6; ++i) {
            float u = (i + 0.5f) / 6.f * head;
            PointF g = lerp(feetA, feetB, u);
            cv.cloud(PointF(g.x + srnd(fx.seed, i, 2) * 6.f * k, g.y - 4.f * k), (6.f + 2.f * i) * k, i + t * 0.01f, i, rgb(200, 185, 160), 0.45f * fade, false);
        }
        cv.light(front, horn, 3);
    }
    float a = m - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
    if (a < 90.f) {
        cv.glow(hit, 32.f * k, horn, 0.7f * (1.f - a / 90.f));
        cv.glow(hit, 10.f * k, WHITE, 1.f - a / 90.f);
    }
    // cacos da barreira estilhaçada
    for (int i = 0; i < 10; ++i) {
        float life = 450.f + 150.f * rnd(fx.seed, i, 3);
        float u = clamp01(a / life);
        if (u >= 1.f) continue;
        float ang = std::atan2(dir.y, dir.x) + srnd(fx.seed, i, 4) * 1.3f;
        float sp = (16.f + 22.f * rnd(fx.seed, i, 5)) * k;
        PointF p(hit.x + std::cos(ang) * sp * easeOut(u), hit.y + std::sin(ang) * sp * 0.7f * easeOut(u) + 20.f * k * u * u);
        p.y = std::min(p.y, feetB.y);
        float rot = srnd(fx.seed, i, 6) * 3.f + u * 10.f;
        float sz = (2.f + 2.f * rnd(fx.seed, i, 7)) * k;
        cv.disc(p, sz * 1.3f, sz * 0.5f, rot, rgb(60, 110, 150), 0.6f * (1.f - u));
        cv.disc(p, sz, sz * 0.35f, rot, rgb(190, 235, 255), 0.9f * (1.f - u), true);
    }
    cv.ring(hit, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, horn, 0.85f * (1.f - v), 0.55f);
    cv.ring(feetB, (10.f + 34.f * easeOut(v)) * k, 2.6f * k * (1.f - v), rgb(150, 120, 80), 0.55f * (1.f - v), 0.45f, 0.f, 0.f, false);
    for (int i = 0; i < 10; ++i) {
        float q = clamp01((a - (i % 3) * 20.f) / 700.f);
        if (q <= 0.f) continue;
        float ca = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ca) * (6.f + 22.f * easeOut(q)) * k, feetB.y + std::sin(ca) * (3.f + 9.f * easeOut(q)) * k - q * 8.f * k);
        cv.cloud(p, (5.f + 10.f * q) * k, i + q, i, rgb(196, 184, 164), 0.55f * bump(q), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 2.f * k), fx.seed + 12u, a, 6, 560.f, 0.1f, 1.7f, 0.65f, feetB.y);
    groundMark(cv, Mat::Ground, feetB, 14.f * k, clamp01(a / 120.f) * crackA, fx.seed);
    cv.light(hit, horn, (int)(5.f * (1.f - v)));
}
