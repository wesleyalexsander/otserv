// Synchronoise: quem usa vibra e solta anéis de som roxos, todos no mesmo compasso, que se abrem pelo chão em volta
// tremendo; notinhas de luz pulam nos anéis
void fxMv_synchronoise(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const Color c1 = rgb(190, 80, 230), c2 = rgb(255, 160, 245), dk = rgb(70, 25, 100);
    const float fade = clamp01((dur - t) / 300.f);
    const float rise = clamp01(t / 150.f);

    float pulse = 0.5f + 0.5f * std::sin(t * 0.045f);
    cv.glow(sc.A, (14.f + 5.f * pulse) * k, c1, 0.5f * fade * rise);
    cv.glow(sc.A, 5.f * k, c2, 0.6f * fade * rise * pulse);
    cv.groundLight(feet, R * 0.85f, c1, 0.3f * fade * rise);
    cv.light(sc.A, c1, (int)(4.f * fade));

    for (int w = 0; w < 5; ++w) {
        float a = t - w * 170.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 720.f);
        if (u >= 1.f) continue;
        float r = 6.f * k + (R - 6.f * k) * easeOut(u);
        float al = (1.f - u) * 0.9f * fade;
        cv.ring(feet, r, 4.f * k, dk, al * 0.35f, 0.55f, 0.035f, a * 0.02f + w, false);
        cv.ring(feet, r, 3.f * k * (1.f - u * 0.4f), c1, al, 0.55f, 0.035f, a * 0.02f + w);
        cv.ring(feet, r * 0.9f, 1.6f * k, c2, al * 0.6f, 0.55f, 0.06f, -a * 0.03f);
        if (u < 0.5f)
            cv.ring(sc.A, sc.halfA * (0.7f + 1.6f * u), 2.5f * k, c2, al * 0.6f, 1.f, 0.07f, a * 0.05f);
    }

    for (int i = 0; i < 14; ++i) {
        float ang = i / 14.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
        float u = std::fmod(t / 640.f + rnd(fx.seed, i, 2), 1.f);
        float r = 10.f * k + (R - 10.f * k) * u;
        float hop = std::fabs(std::sin(t * 0.03f + i)) * 6.f * k;
        PointF p(feet.x + std::cos(ang) * r, feet.y + std::sin(ang) * r * 0.55f - 5.f * k - hop);
        float al = bump(u) * fade * rise;
        cv.disc(p, 2.4f * k, 2.4f * k, 0.f, dk, al * 0.7f, false);
        cv.disc(p, 1.7f * k, 1.7f * k, 0.f, c2, al, false);
        cv.glow(p, 4.f * k, c1, al * 0.7f);
    }
}

// Twin Beam: duas esferas giram na frente de quem usa e disparam dois raios rosa e lilás trançados que acertam juntos
void fxMv_twin_beam(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float dur = (float)fx.duration;
    const PointF a0 = sc.from, b0 = sc.end;
    const PointF d(b0.x - a0.x, b0.y - a0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color cs[2] = { rgb(255, 100, 200), rgb(150, 110, 255) };
    const float fade = clamp01((dur - t) / 260.f);
    const float grow = easeOut(clamp01((t - 220.f) / 260.f));

    // carga: duas esferas orbitando
    float charge = clamp01(t / 200.f) * fade;
    for (int s = 0; s < 2; ++s) {
        float ang = t * 0.025f + s * PI;
        PointF p(a0.x + perp.x * std::cos(ang) * 7.f * k, a0.y + perp.y * std::cos(ang) * 7.f * k - std::sin(ang) * 3.f * k);
        cv.glow(p, 9.f * k, cs[s], 0.6f * charge);
        cv.disc(p, 3.f * k, 3.f * k, 0.f, mix(cs[s], WHITE, 0.5f), 0.9f * charge, true);
    }
    if (grow <= 0.f) return;

    const int N = 16;
    for (int s = 0; s < 2; ++s) {
        std::vector<PointF> pts;
        pts.reserve(N + 1);
        for (int i = 0; i <= N; ++i) {
            float u = (float)i / N * grow;
            float off = std::sin(u * L / (14.f * k) - t * 0.02f + s * PI) * 6.f * k * std::min(1.f, u * L / (12.f * k));
            pts.emplace_back(a0.x + dir.x * L * u + perp.x * off, a0.y + dir.y * L * u + perp.y * off);
        }
        cv.polyline(pts, 8.f * k, cs[s], 0.4f * fade);
        cv.polyline(pts, 3.f * k, mix(cs[s], WHITE, 0.6f), 0.95f * fade);
        cv.light(pts[N / 2], cs[s], (int)(3.f * fade));
    }
    PointF tip = lerp(a0, b0, grow);
    cv.glow(tip, 10.f * k, rgb(230, 140, 255), 0.7f * fade);
    cv.glow(a0, 8.f * k, WHITE, 0.6f * fade);

    float h = t - 480.f;
    if (h >= 0.f) {
        float v = clamp01(h / 400.f);
        if (h < 80.f) cv.glow(b0, 22.f * k, rgb(255, 180, 255), 0.8f * (1.f - h / 80.f));
        cv.ring(b0, (5.f + 18.f * easeOut(v)) * k, 2.6f * k, cs[0], 0.8f * (1.f - v));
        cv.ring(b0, (3.f + 14.f * easeOut(v)) * k, 2.6f * k, cs[1], 0.8f * (1.f - v), 0.6f);
        cv.sparks(b0, fx.seed + 7u, 8, std::fmod(h, 300.f), 300.f, 0.1f, rgb(255, 150, 230), 0.3f, 0.0002f);
        cv.light(b0, rgb(230, 130, 255), (int)(4.f * fade));
    }
}

// Zen Headbutt: quem usa medita com halo azul na cabeça, avança de cabeça brilhando e acerta com estouro psíquico;
// estrelinhas ficam girando na cabeça do alvo
void fxMv_zen_headbutt(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color c1 = rgb(90, 140, 255), c2 = rgb(190, 120, 255);
    const float dashAt = 320.f, hitAt = 440.f;

    if (t < hitAt) {
        float ch = clamp01(t / dashAt);
        float off = t > dashAt ? clamp01((t - dashAt) / (hitAt - dashAt)) : 0.f;
        PointF head = lerp(sc.Atop, PointF(sc.B.x, sc.B.y - sc.halfB * 0.4f), easeIn(off) * 0.9f);
        cv.glow(head, (8.f + 5.f * ch) * k, c1, 0.7f * ch);
        cv.glow(head, 3.f * k, WHITE, 0.8f * ch);
        for (int i = 0; i < 3; ++i) {
            float ang = t * 0.012f + i * 2.f * PI / 3.f;
            PointF p(head.x + std::cos(ang) * 9.f * k, head.y + std::sin(ang) * 3.5f * k);
            cv.disc(p, 2.f * k, 2.f * k, 0.f, c2, 0.9f * ch, true);
        }
        cv.ring(head, (6.f + 2.f * std::sin(t * 0.02f)) * k, 2.5f * k, c1, 0.55f * ch, 0.4f);
        cv.light(head, c1, 3);
        if (off > 0.f) {
            cv.taper({ head, lerp(sc.A, head, 0.5f), sc.A }, sc.halfA * 1.2f, 3.f * k, c1, 0.45f, true);
            for (int i = 0; i < 6; ++i) {
                float lane = srnd(fx.seed, i, 2) * sc.halfA * 0.8f;
                PointF a(head.x + perp.x * lane, head.y + perp.y * lane);
                PointF b(a.x - dir.x * L * 0.4f, a.y - dir.y * L * 0.4f);
                cv.taper({ a, b }, 2.8f * k, 0.4f * k, c2, 0.8f, true);
            }
        }
        return;
    }

    float a = t - hitAt;
    float v = clamp01(a / 450.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - sc.halfB * 0.4f);
    if (a < 80.f) {
        cv.glow(hit, 26.f * k, c1, 0.8f * (1.f - a / 80.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 80.f);
    }
    cv.ring(hit, (6.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, c1, 0.85f * (1.f - v), 0.6f);
    cv.ring(hit, (4.f + 15.f * easeOut(v)) * k, 2.5f * k, c2, 0.7f * (1.f - v), 1.f, 0.08f, a * 0.02f);
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.3f;
        float r = (5.f + 20.f * easeOut(v)) * k;
        PointF p(hit.x + std::cos(ang) * r, hit.y + std::sin(ang) * r * 0.8f);
        cv.disc(p, 3.f * k * (1.f - v), 1.4f * k, ang, c2, 0.9f * (1.f - v), true);
    }
    cv.light(hit, c1, (int)(5.f * (1.f - v)));
    // estrelinhas de tontura
    float fade = clamp01((dur - t) / 200.f);
    PointF crown(sc.B.x, sc.B.y - sc.halfB * 1.05f);
    for (int i = 0; i < 4; ++i) {
        float ang = a * 0.012f + i * PI * 0.5f;
        PointF p(crown.x + std::cos(ang) * 9.f * k, crown.y + std::sin(ang) * 3.f * k);
        float al = clamp01((a - 60.f) / 100.f) * fade;
        cv.disc(p, 2.4f * k, 2.4f * k, 0.f, rgb(120, 90, 20), al * 0.6f, false);
        cv.disc(p, 2.6f * k, 0.9f * k, ang * 2.f, rgb(255, 225, 90), al, true);
        cv.disc(p, 0.9f * k, 2.6f * k, ang * 2.f, rgb(255, 225, 90), al, true);
    }
}














// Anchor Shot: uma âncora de aço é lançada presa a uma corrente, crava no alvo e a corrente fica esticada prendendo-o
void fxMv_anchor_shot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float travel = 220.f;
    const float fade = clamp01((dur - t) / 300.f);
    const Color steelD = rgb(55, 62, 72), steel = rgb(150, 160, 175), steelL = rgb(220, 230, 240);

    auto anchor = [&](const PointF& p, float rot, float al) {
        PointF u(std::cos(rot), std::sin(rot)), v(-u.y, u.x);
        PointF top(p.x - u.x * 10.f * k, p.y - u.y * 10.f * k), crown(p.x + u.x * 8.f * k, p.y + u.y * 8.f * k);
        cv.line(top, crown, 4.f * k, steelD, al, false);
        cv.line(top, crown, 2.f * k, steel, al, false);
        PointF sc0(p.x - u.x * 6.f * k, p.y - u.y * 6.f * k);
        cv.line(PointF(sc0.x - v.x * 6.f * k, sc0.y - v.y * 6.f * k), PointF(sc0.x + v.x * 6.f * k, sc0.y + v.y * 6.f * k), 3.f * k, steelD, al, false);
        std::vector<PointF> arc;
        PointF cen(p.x + u.x * 1.f * k, p.y + u.y * 1.f * k);
        for (int i = 0; i <= 8; ++i) {
            float aa = -2.f + 4.f * i / 8.f;
            float cx = std::cos(aa), sx = std::sin(aa);
            arc.emplace_back(cen.x + (u.x * cx + v.x * sx) * 7.f * k, cen.y + (u.y * cx + v.y * sx) * 7.f * k);
        }
        cv.polyline(arc, 3.6f * k, steelD, al, false);
        cv.polyline(arc, 1.8f * k, steel, al, false);
        cv.disc(arc.front(), 2.2f * k, 1.4f * k, rot, steelD, al);
        cv.disc(arc.back(), 2.2f * k, 1.4f * k, rot, steelD, al);
        cv.ring(top, 2.4f * k, 1.6f * k, steelD, al, 1.f, 0.f, 0.f, false);
        cv.glow(PointF(p.x - v.x * 1.f * k, p.y - v.y * 1.f * k), 2.f * k, steelL, 0.6f * al);
    };

    float u = clamp01(t / travel);
    PointF from(sc.A.x + dir.x * sc.halfA * 0.4f, sc.A.y);
    PointF hitP(sc.B.x - dir.x * sc.halfB * 0.3f, sc.B.y);
    PointF head = lerp(from, hitP, easeOut(u));
    float rot = std::atan2(dir.y, dir.x);
    float tension = t < travel ? 0.f : clamp01((t - travel) / 150.f);
    // corrente
    PointF ringPos(head.x - dir.x * 10.f * k, head.y - dir.y * 10.f * k);
    float cl = length(PointF(ringPos.x - from.x, ringPos.y - from.y));
    int links = std::max(2, std::min(16, (int)(cl / (5.f * k))));
    for (int i = 0; i <= links; ++i) {
        float s = (float)i / links;
        PointF p = lerp(from, ringPos, s);
        p.y += std::sin(s * PI) * (6.f * k * (1.f - tension) + 2.f * k * tension);
        float la = rot + (i % 2 ? PI * 0.5f : 0.f);
        cv.disc(p, 2.8f * k, 1.6f * k, la, steelD, fade);
        cv.disc(p, 1.8f * k, 0.9f * k, la, steel, fade);
    }
    anchor(head, rot, fade);
    if (t < travel) {
        cv.taper(trailPath([&](float ms) { return lerp(from, hitP, easeOut(clamp01(ms / travel))); }, t, 12.f, 5), 6.f * k, 1.f * k, steelL, 0.4f, false);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(hitP, 20.f * k, rgb(200, 215, 235), 0.7f * (1.f - a / 70.f));
        cv.glow(hitP, 6.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(hitP, (5.f + 18.f * easeOut(v)) * k, 2.6f * k, rgb(160, 175, 195), 0.8f * (1.f - v), 0.6f);
    cv.sparks(hitP, fx.seed + 3u, 8, a, 300.f, 0.13f, rgb(255, 230, 170), 0.4f);
    // brilho de amarração pulsando no alvo
    float pulse = 0.5f + 0.5f * std::sin(a * 0.02f);
    cv.ring(feetB, sc.halfB * 0.9f, 2.6f * k, rgb(130, 145, 170), 0.5f * pulse * fade * clamp01(a / 150.f), 0.5f);
    cv.light(hitP, rgb(190, 205, 230), (int)(3.f * (1.f - v)));
}

// Autotomize: placas de metal soltam do corpo de quem usa e caem tilintando no chão; o corpo fica reluzente e mais
// leve, com riscos de velocidade e um vulto de pós-imagem
void fxMv_autotomize(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float fade = clamp01((dur - t) / 250.f);

    for (int i = 0; i < 7; ++i) {
        float st = i * 55.f;
        float a = t - st;
        if (a < 0.f) continue;
        PointF p0(sc.A.x + srnd(fx.seed, i, 1) * sc.halfA * 0.8f, sc.A.y + srnd(fx.seed, i, 2) * sc.halfA * 0.6f);
        float vx = srnd(fx.seed, i, 3) * 0.05f * k;
        float groundY = feet.y + srnd(fx.seed, i, 4) * 4.f * k;
        float tFall = 260.f;
        PointF p;
        float rot;
        float al = clamp01((dur - 250.f - a) / 200.f);
        if (a < tFall) {
            float u = a / tFall;
            p = PointF(p0.x + vx * a, p0.y + (groundY - p0.y) * u * u);
            rot = a * 0.02f * (i % 2 ? 1.f : -1.f);
        } else {
            float b = a - tFall;
            float hop = clamp01(b / 160.f);
            p = PointF(p0.x + vx * tFall + vx * 0.5f * b * (1.f - hop * 0.5f), groundY - std::sin(hop * PI) * 4.f * k);
            rot = tFall * 0.02f * (i % 2 ? 1.f : -1.f) + hop;
            if (b < 120.f) {
                cv.glow(PointF(p.x, groundY), 5.f * k, rgb(220, 235, 255), 0.8f * (1.f - b / 120.f));
                cv.sparks(PointF(p.x, groundY), fx.seed + i * 7u, 3, b, 160.f, 0.08f, rgb(255, 240, 200), 0.7f);
            }
        }
        cv.shade(PointF(p.x, groundY), 4.f * k, 1.5f * k, rgb(30, 30, 35), 0.3f * al);
        cv.disc(p, 4.4f * k, 2.4f * k, rot, rgb(50, 56, 66), al);
        cv.disc(p, 3.8f * k, 1.9f * k, rot, rgb(160, 170, 185), al);
        cv.disc(PointF(p.x - 1.f * k, p.y - 0.6f * k), 1.6f * k, 0.6f * k, rot, rgb(240, 245, 255), al, true);
    }
    float shine = clamp01((t - 450.f) / 200.f) * fade;
    if (shine > 0.f) {
        float sw = clamp01((t - 450.f) / 300.f);
        float off = (sw * 2.f - 1.f) * sc.halfA;
        PointF a(sc.A.x + off - sc.halfA * 0.4f, sc.A.y - sc.halfA * 0.9f), b(sc.A.x + off + sc.halfA * 0.4f, sc.A.y + sc.halfA * 0.9f);
        cv.line(a, b, 5.f * k, rgb(170, 200, 240), 0.6f * bump(sw));
        cv.line(a, b, 2.f * k, WHITE, 0.9f * bump(sw));
        // pós-imagem e riscos de velocidade para trás
        for (int g = 1; g <= 2; ++g) {
            float off2 = std::sin(t * 0.02f) * 3.f * k + g * 7.f * k;
            cv.disc(PointF(sc.A.x - off2, sc.A.y), sc.halfA * 0.55f, sc.halfA * 0.85f, 0.f, rgb(150, 175, 215), 0.18f * shine / g, true);
        }
        for (int i = 0; i < 7; ++i) {
            float u = std::fmod(t / 280.f + rnd(fx.seed, i, 6), 1.f);
            float y = sc.A.y + srnd(fx.seed, i, 7) * sc.halfA;
            float x = sc.A.x - sc.halfA * 0.6f - u * sc.halfA * 1.5f;
            cv.taper({ PointF(x, y), PointF(x - 12.f * k, y) }, 2.6f * k, 0.4f * k, rgb(140, 175, 230), 0.85f * bump(u) * shine, true);
        }
        cv.glow(sc.A, sc.halfA * 1.2f, rgb(170, 195, 235), 0.25f * shine);
        cv.light(sc.A, rgb(180, 200, 240), (int)(3.f * shine));
    }
}

// Bullet Punch: três socos de aço em sequência relâmpago, cada punho brilhante deixa rastro como bala e estala no
// alvo com clarão metálico e faíscas
void fxMv_bullet_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float go = 70.f;

    for (int e = 0; e < 3; ++e) {
        float a = t - e * 130.f;
        if (a < 0.f) continue;
        float lane = (e - 1) * 5.f * k;
        PointF from(sc.A.x + dir.x * sc.halfA * 0.5f + perp.x * lane, sc.A.y + dir.y * sc.halfA * 0.4f + perp.y * lane);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f + perp.x * lane * 0.6f, sc.B.y - dir.y * sc.halfB * 0.4f + perp.y * lane * 0.6f - (e % 2) * 3.f * k);
        if (a < go + 60.f) {
            float u = a < go ? easeIn(a / go) : 1.f - (a - go) / 60.f * 0.3f;
            float al = a < go ? 1.f : 1.f - (a - go) / 60.f;
            PointF p = lerp(from, hit, u);
            float rot = std::atan2(dir.y, dir.x);
            cv.taper({ p, lerp(from, p, 0.2f) }, 7.f * k, 1.f * k, rgb(150, 180, 230), 0.5f * al, true);
            cv.disc(p, 5.4f * k, 4.6f * k, rot, rgb(45, 52, 64), al);
            cv.disc(p, 4.6f * k, 3.9f * k, rot, rgb(165, 175, 195), al);
            for (int j = -1; j <= 1; ++j) {
                PointF kn(p.x + dir.x * 3.2f * k + perp.x * j * 2.2f * k, p.y + dir.y * 3.2f * k + perp.y * j * 2.2f * k);
                cv.disc(kn, 1.3f * k, 1.3f * k, 0.f, rgb(220, 228, 240), al);
            }
            cv.glow(PointF(p.x - 1.f * k, p.y - 1.5f * k), 2.f * k, WHITE, 0.8f * al);
        }
        float h = a - go;
        if (h < 0.f || h > 400.f) continue;
        float v = clamp01(h / 300.f);
        if (h < 60.f) {
            cv.glow(hit, 16.f * k, rgb(170, 200, 255), 0.8f * (1.f - h / 60.f));
            float s = 12.f * k * (1.f - h / 60.f);
            cv.line(PointF(hit.x - s, hit.y), PointF(hit.x + s, hit.y), 2.6f * k, rgb(200, 220, 255), 1.f - h / 60.f);
            cv.line(PointF(hit.x, hit.y - s), PointF(hit.x, hit.y + s), 2.6f * k, rgb(200, 220, 255), 1.f - h / 60.f);
        }
        cv.ring(hit, (4.f + 12.f * easeOut(v)) * k, 2.5f * k, rgb(150, 175, 220), 0.8f * (1.f - v), 0.7f);
        cv.sparks(hit, fx.seed + e * 11u, 6, h, 260.f, 0.14f, rgb(255, 235, 180), 0.3f);
        cv.light(hit, rgb(190, 210, 255), (int)(3.f * (1.f - v)));
    }
}

// Doom Desire: luz se condensa acima de quem usa e sobe ao céu; um tempo depois uma estrela cintila sobre o alvo e
// uma coluna de luz cai do alto, explodindo em clarão prateado e dourado
void fxMv_doom_desire(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float dur = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color gold = rgb(255, 215, 120), silver = rgb(200, 215, 240);
    const PointF orb(sc.Atop.x, sc.Atop.y - 14.f * k);

    // 1: condensação
    if (t < 900.f) {
        float g = easeOut(clamp01(t / 600.f));
        float upU = clamp01((t - 600.f) / 300.f);
        PointF p(orb.x, orb.y - easeIn(upU) * 180.f * k);
        for (int i = 0; i < 10; ++i) {
            float u = std::fmod(t / 400.f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float rr = (30.f * (1.f - u)) * k;
            PointF q(orb.x + std::cos(ang) * rr, orb.y + std::sin(ang) * rr);
            cv.glow(q, 2.5f * k, gold, bump(u) * (1.f - upU) * 0.9f);
        }
        if (upU > 0.f)
            cv.taper({ p, PointF(p.x, p.y + 40.f * k * upU) }, 10.f * k, 1.f * k, silver, 0.6f * (1.f - upU * 0.5f), true);
        cv.glow(p, (6.f + 10.f * g) * k, gold, 0.7f * g);
        cv.glow(p, (2.f + 4.f * g) * k, WHITE, 0.9f * g);
        cv.ring(p, (5.f + 4.f * g) * k, 2.5f * k, silver, 0.6f * g, 1.f, 0.05f, t * 0.01f);
        cv.light(p, gold, (int)(4.f * g));
    }
    // 2: estrela cintilando acima do alvo e marca de aviso no chão
    const PointF star(sc.B.x, sc.B.y - 110.f * k);
    float warn = clamp01((t - 950.f) / 400.f) * (1.f - clamp01((t - 1450.f) / 150.f));
    if (warn > 0.f) {
        float tw = 0.6f + 0.4f * std::sin(t * 0.05f);
        float s = (3.f + 6.f * warn) * k * tw;
        cv.disc(star, s, 0.9f * k, 0.f, gold, warn, true);
        cv.disc(star, 0.9f * k, s, 0.f, gold, warn, true);
        cv.glow(star, s * 1.6f, silver, 0.6f * warn);
        cv.ring(feetB, sc.halfB * (1.4f - 0.4f * warn), 2.6f * k, gold, 0.6f * warn, 0.5f);
        cv.groundLight(feetB, sc.halfB * 1.4f, gold, 0.3f * warn);
        cv.light(star, gold, 2);
    }
    // 3: coluna de luz caindo
    float c = t - 1450.f;
    if (c >= 0.f && c < 450.f) {
        float drop = easeIn(clamp01(c / 120.f));
        float al = 1.f - clamp01((c - 250.f) / 200.f);
        PointF bottom(sc.B.x, star.y + (feetB.y - star.y) * drop);
        PointF topP(sc.B.x, star.y - 60.f * k);
        cv.line(topP, bottom, 26.f * k, gold, 0.4f * al);
        cv.line(topP, bottom, 14.f * k, silver, 0.6f * al);
        cv.line(topP, bottom, 5.f * k, WHITE, 0.95f * al);
        cv.glow(bottom, 14.f * k, WHITE, 0.8f * al);
        cv.light(bottom, gold, (int)(6.f * al));
    }
    // 4: explosão
    float a = t - 1570.f;
    if (a >= 0.f) {
        float v = clamp01(a / 650.f);
        float fade = clamp01((dur - t) / 300.f);
        if (a < 120.f) {
            cv.glow(sc.B, 44.f * k, gold, 0.85f * (1.f - a / 120.f));
            cv.glow(sc.B, 16.f * k, WHITE, 1.f - a / 120.f);
        }
        cv.ring(feetB, (8.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + 0.8f * k, gold, 0.85f * (1.f - v), 0.5f);
        cv.ring(sc.B, (6.f + 26.f * easeOut(v)) * k, 3.f * k, silver, 0.7f * (1.f - v), 0.85f);
        cv.sparks(sc.B, fx.seed + 31u, 12, a, 500.f, 0.16f, gold, 0.55f);
        for (int i = 0; i < 5; ++i) {
            float u = clamp01((a - 80.f - i * 20.f) / 600.f);
            if (u <= 0.f) continue;
            PointF p(sc.B.x + srnd(fx.seed, i, 3) * 14.f * k, sc.B.y - u * 22.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(80, 75, 85), 0.4f * bump(u) * fade, false);
        }
        scorch(cv, feetB, 18.f * k, 0.7f * fade, fx.seed);
        cv.light(sc.B, gold, (int)(7.f * (1.f - v)));
    }
}

// Gear Grind: duas engrenagens de aço voam girando, prendem o alvo pelos dois lados e moem soltando faíscas antes
// de cair
void fxMv_gear_grind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float dur = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float travel = 230.f, grindEnd = 720.f;

    auto gear = [&](const PointF& c, float r, float rot, float al) {
        const int teeth = 8;
        for (int i = 0; i < teeth; ++i) {
            float a = rot + i * 2.f * PI / teeth;
            PointF p(c.x + std::cos(a) * r * 1.02f, c.y + std::sin(a) * r * 1.02f);
            cv.disc(p, r * 0.3f, r * 0.2f, a, rgb(45, 50, 60), al);
            cv.disc(p, r * 0.24f, r * 0.14f, a, rgb(150, 158, 172), al);
        }
        cv.disc(c, r * 1.02f, r * 1.02f, 0.f, rgb(45, 50, 60), al);
        cv.disc(c, r * 0.9f, r * 0.9f, 0.f, rgb(160, 168, 182), al);
        cv.ring(c, r * 0.62f, 2.f * k, rgb(95, 102, 115), al, 1.f, 0.f, 0.f, false);
        cv.disc(c, r * 0.28f, r * 0.28f, 0.f, rgb(40, 44, 52), al);
        cv.disc(PointF(c.x - r * 0.35f, c.y - r * 0.4f), r * 0.28f, r * 0.14f, -0.6f, rgb(235, 240, 250), 0.8f * al, true);
    };

    const float r = 6.5f * k;
    for (int s = -1; s <= 1; s += 2) {
        PointF from(sc.A.x + perp.x * s * 6.f * k, sc.A.y + perp.y * s * 6.f * k);
        PointF hold(sc.B.x + perp.x * s * (sc.halfB * 0.55f + r * 0.5f), sc.B.y + perp.y * s * (sc.halfB * 0.55f + r * 0.5f));
        if (std::fabs(perp.y) < 0.3f) hold.y = sc.B.y + s * (sc.halfB * 0.45f);
        float rot = t * 0.03f * s;
        PointF p;
        float al = 1.f;
        if (t < travel) {
            float u = t / travel;
            p = lerp(from, hold, easeOut(u));
            p.y -= std::sin(u * PI) * 10.f * k;
        } else if (t < grindEnd) {
            float jit = std::sin(t * 0.3f + s) * 0.8f * k;
            p = PointF(hold.x + jit, hold.y + jit * 0.5f);
            float g = t - travel;
            PointF contact(lerp(hold, sc.B, 0.45f));
            for (int b = 0; b < 4; ++b) {
                float age = std::fmod(g + b * 60.f, 240.f);
                cv.sparks(contact, fx.seed + (uint32_t)(b * 13 + s + 20) + (uint32_t)((g + b * 60.f) / 240.f) * 101u, 3, age, 240.f, 0.14f, rgb(255, 210, 120), 0.6f);
            }
            cv.glow(contact, 6.f * k, rgb(255, 200, 120), 0.6f + 0.3f * std::sin(t * 0.1f));
            cv.light(contact, rgb(255, 190, 110), 3);
        } else {
            float u = clamp01((t - grindEnd) / (dur - grindEnd));
            p = PointF(hold.x + perp.x * s * u * 10.f * k, hold.y + u * u * (feetB.y - hold.y));
            rot = grindEnd * 0.03f * s + u * 2.f * s;
            al = 1.f - u;
        }
        cv.shade(PointF(p.x, feetB.y), r * 0.9f, r * 0.3f, rgb(25, 25, 30), 0.3f * al);
        gear(p, r, rot, al);
    }
    if (t > travel && t < travel + 80.f)
        cv.glow(sc.B, 18.f * k, rgb(210, 220, 240), 0.6f * (1.f - (t - travel) / 80.f));
}

// Gear Up: três engrenagens douradas e de aço se encaixam girando em volta de quem usa, com brilho que sobe
void fxMv_gear_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float dur = (float)fx.duration;
    const PointF feet(sc.A.x, sc.A.y + sc.halfA);
    const float show = easeOut(clamp01(t / 260.f)) * clamp01((dur - t) / 300.f);

    auto gear = [&](const PointF& c, float r, float rot, int teeth, const Color& body, const Color& rim, float al) {
        for (int i = 0; i < teeth; ++i) {
            float a = rot + i * 2.f * PI / teeth;
            PointF p(c.x + std::cos(a) * r * 1.02f, c.y + std::sin(a) * r * 1.02f);
            cv.disc(p, r * 0.28f, r * 0.19f, a, rim, al);
            cv.disc(p, r * 0.22f, r * 0.13f, a, body, al);
        }
        cv.disc(c, r * 1.02f, r * 1.02f, 0.f, rim, al);
        cv.disc(c, r * 0.9f, r * 0.9f, 0.f, body, al);
        cv.disc(c, r * 0.32f, r * 0.32f, 0.f, rim, al);
        cv.disc(PointF(c.x - r * 0.35f, c.y - r * 0.4f), r * 0.3f, r * 0.15f, -0.6f, rgb(255, 250, 230), 0.8f * al, true);
    };

    float r1 = 8.f * k, r2 = 6.f * k;
    float spin = t * 0.004f;
    PointF c1(sc.A.x - sc.halfA * 0.95f, sc.A.y - sc.halfA * 0.5f);
    PointF c2(c1.x + (r1 + r2) * 0.92f, c1.y - (r1 + r2) * 0.45f);
    PointF c3(sc.A.x + sc.halfA * 0.95f, sc.A.y + sc.halfA * 0.1f);
    float bob = std::sin(t * 0.006f) * 2.f * k;
    c1.y += bob; c2.y += bob; c3.y -= bob;
    gear(c1, r1 * show, spin, 10, rgb(225, 180, 70), rgb(95, 65, 20), show);
    gear(c2, r2 * show, -spin * r1 / r2 + 0.3f, 8, rgb(170, 178, 192), rgb(50, 55, 65), show);
    gear(c3, r1 * 0.85f * show, -spin * 1.2f, 9, rgb(170, 178, 192), rgb(50, 55, 65), show);

    float pulse = 0.5f + 0.5f * std::sin(t * 0.012f);
    cv.glow(sc.A, sc.halfA * 1.3f, rgb(255, 210, 120), 0.25f * show * pulse);
    cv.groundLight(feet, sc.halfA * 1.3f, rgb(255, 200, 100), 0.35f * show);
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 500.f + rnd(fx.seed, i, 1), 1.f);
        float x = sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 1.1f;
        float y = feet.y - u * sc.halfA * 2.4f;
        float al = bump(u) * show;
        cv.taper({ PointF(x, y - 6.f * k), PointF(x, y + 6.f * k) }, 2.8f * k, 0.5f * k, rgb(255, 200, 90), 0.9f * al, true);
        cv.disc(PointF(x, y - 6.f * k), 1.4f * k, 1.4f * k, 0.f, rgb(140, 95, 25), 0.6f * al);
    }
    if (t > 300.f && t < 420.f) {
        float f = 1.f - (t - 300.f) / 120.f;
        cv.glow(c2, 8.f * k, WHITE, 0.6f * f);
        cv.sparks(c2, fx.seed + 5u, 4, t - 300.f, 200.f, 0.1f, rgb(255, 220, 140), 0.6f);
    }
    cv.light(sc.A, rgb(255, 200, 110), (int)(3.f * show));
}
