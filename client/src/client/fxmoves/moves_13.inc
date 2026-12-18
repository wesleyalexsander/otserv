// Double-Edge: quem usa se carrega de energia dourada, dispara num rastro de cometa e se choca com força no alvo;
// faíscas vermelhas de recuo voltam em quem usou
void fxMv_double_edge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color aura = rgb(255, 205, 110), hot = rgb(255, 150, 60);
    const float charge = 240.f, dash = 130.f, hitT = charge + dash;

    if (t < hitT) {
        float u = clamp01(t / charge);
        float pulse = 0.5f + 0.5f * std::sin(t * 0.05f);
        cv.glow(sc.A, sc.halfA * 1.2f + 5.f * k * pulse, aura, 0.4f * u);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + t * 0.006f;
            float r = sc.halfA * 1.1f + (14.f - 10.f * u) * k;
            PointF p(sc.A.x + std::cos(ang) * r, sc.A.y + std::sin(ang) * r * 0.8f);
            PointF q(sc.A.x + std::cos(ang) * (r - 6.f * k), sc.A.y + std::sin(ang) * (r - 6.f * k) * 0.8f);
            cv.line(p, q, 2.6f * k, hot, 0.75f * u);
        }
        cv.light(sc.A, aura, 2);
    }
    if (t >= charge && t < hitT + 160.f) {
        float head = clamp01((t - charge) / dash);
        float fade = clamp01(1.f - (t - hitT) / 160.f);
        PointF front = lerp(sc.A, sc.B, head * 0.88f);
        float w = std::max(sc.halfA, 10.f * k) * 1.5f;
        comet(cv, { front, lerp(sc.A, front, 0.7f), lerp(sc.A, front, 0.4f), sc.A }, w, hot, aura, WHITE, 0.85f * fade);
        for (int i = 0; i < 8; ++i) {
            float lane = srnd(fx.seed, i, 2) * w * 0.7f;
            float len = (0.3f + 0.4f * rnd(fx.seed, i, 3)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 2.6f * k, 0.4f * k, aura, 0.8f * fade);
        }
        cv.light(front, aura, 3);
    }
    float a = t - hitT;
    if (a >= 0.f) {
        float v = clamp01(a / 520.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
        groundMark(cv, Mat::Ground, feetB, 14.f * k, 0.6f * clamp01((fx.duration - t) / 300.f), fx.seed);
        if (a < 90.f) {
            cv.glow(hit, 32.f * k, aura, 0.7f * (1.f - a / 90.f));
            cv.glow(hit, 10.f * k, WHITE, 1.f - a / 90.f);
        }
        for (int i = 0; i < 10; ++i) {
            float ang = i / 10.f * 2.f * PI + srnd(fx.seed, i, 7) * 0.2f;
            float r0 = (4.f + 10.f * easeOut(v)) * k;
            float r1 = r0 + (10.f + 8.f * rnd(fx.seed, i, 8)) * k * (1.f - v);
            cv.line(PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0),
                    PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), 2.8f * k, hot, 0.9f * (1.f - v));
        }
        cv.ring(hit, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, aura, 0.8f * (1.f - v), 0.6f);
        cv.ring(feetB, (8.f + 36.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, rgb(150, 130, 100), 0.6f * (1.f - v), 0.45f,
                0.f, 0.f, false);
        burst(cv, Mat::Normal, fx.color, hit, fx.seed + 3, a, 10, 520.f, 0.12f, 1.8f, 0.5f, feetB.y);
        cv.light(hit, aura, (int)(5 * (1.f - v)));
        float r = a - 60.f;
        if (r >= 0.f) {
            if (r < 90.f)
                cv.glow(sc.A, sc.halfA * 0.9f, rgb(255, 100, 70), 0.55f * (1.f - r / 90.f));
            cv.sparks(sc.A, fx.seed + 9, 8, r, 420.f, 0.1f, rgb(255, 110, 70), 0.6f);
        }
    }
}

// Double Hit: duas chicotadas em arco (cauda/corpo) varrem de lados opostos e acertam o alvo em sequência, cada uma com
// estrela de impacto; a segunda é mais forte
void fxMv_double_hit(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float back = std::atan2(-dir.y, -dir.x);
    const Color edge = rgb(255, 236, 190), outline = rgb(110, 90, 70);
    for (int h = 0; h < 2; ++h) {
        float a = t - h * 300.f;
        if (a < 0.f) continue;
        float side = h == 0 ? 1.f : -1.f;
        float power = h == 0 ? 1.f : 1.3f;
        float R = sc.halfB * 1.2f + 6.f * k;
        float sw = clamp01(a / 150.f);
        float fade = clamp01(1.f - (a - 150.f) / 160.f);
        if (fade > 0.f) {
            float cur = back + side * (2.2f - 2.2f * easeIn(sw));
            std::vector<PointF> pts;
            for (int j = 0; j < 9; ++j) {
                float ang = cur + side * 0.2f * j;
                float rr = R * (1.f - 0.04f * j);
                pts.emplace_back(sc.B.x + std::cos(ang) * rr, sc.B.y + std::sin(ang) * rr * 0.75f);
            }
            cv.taper(pts, 9.f * k * power, 1.f * k, outline, 0.5f * fade, false);
            cv.taper(pts, 6.f * k * power, 0.6f * k, edge, 0.95f * fade);
        }
        float hA = a - 150.f;
        if (hA < 0.f || hA > 480.f) continue;
        float v = clamp01(hA / 480.f);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f, sc.B.y - dir.y * sc.halfB * 0.35f);
        if (hA < 70.f) {
            cv.glow(hit, 22.f * k * power, rgb(255, 220, 150), 0.65f * (1.f - hA / 70.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - hA / 70.f);
        }
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + h * 0.4f;
            float r0 = (3.f + 6.f * easeOut(v)) * k, r1 = r0 + (i % 2 ? 7.f : 12.f) * k * power * (1.f - v);
            PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0);
            PointF p1(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1);
            cv.line(p0, p1, 3.4f * k, outline, 0.4f * (1.f - v), false);
            cv.line(p0, p1, 2.5f * k, edge, 0.9f * (1.f - v));
        }
        cv.ring(hit, (5.f + 20.f * easeOut(v)) * k * power, 2.6f * k * (1.f - v) + 0.6f * k, edge, 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Normal, fx.color, hit, fx.seed + 11 * h, hA, 6, 420.f, 0.09f, 1.4f, 0.5f, feetB.y);
        cv.light(hit, edge, (int)(3 * (1.f - v)));
    }
}

// Double Slap: duas mãos abertas entram de lados opostos e estapeiam o alvo, deixando marca avermelhada e linhas de
// movimento
void fxMv_double_slap(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color skin = rgb(250, 200, 180), outline = rgb(140, 80, 70), sting = rgb(235, 70, 80);
    auto hand = [&](const PointF& c, float ang, float a) {
        float cs = std::cos(ang), sn = std::sin(ang);
        cv.disc(c, 7.5f * k, 9.f * k, ang, outline, a);
        cv.disc(c, 6.3f * k, 7.8f * k, ang, skin, a);
        for (int f = 0; f < 4; ++f) {
            float lx = (-4.5f + 3.f * f) * k, ly = (-10.f + (f == 0 || f == 3 ? 1.5f : 0.f)) * k;
            PointF p(c.x + lx * cs - ly * sn, c.y + lx * sn + ly * cs);
            cv.disc(p, 1.9f * k, 4.2f * k, ang, outline, a);
            cv.disc(p, 1.3f * k, 3.6f * k, ang, skin, a);
        }
        float lx = 7.f * k, ly = 1.f * k;
        PointF th(c.x + lx * cs - ly * sn, c.y + lx * sn + ly * cs);
        cv.disc(th, 2.f * k, 4.f * k, ang + 0.9f, outline, a);
        cv.disc(th, 1.4f * k, 3.4f * k, ang + 0.9f, skin, a);
    };
    for (int h = 0; h < 2; ++h) {
        float a = t - h * 300.f;
        if (a < 0.f) continue;
        float side = h == 0 ? -1.f : 1.f;
        float sw = clamp01(a / 130.f);
        float off = sc.halfB * 1.8f * (1.f - easeIn(sw)) + sc.halfB * 0.35f;
        float handA = clamp01(1.f - (a - 200.f) / 120.f);
        PointF c(sc.B.x + side * off, sc.B.y - sc.halfB * 0.25f);
        float tilt = side * (0.35f + 0.6f * (1.f - sw)) + (side > 0.f ? -PI * 0.5f : PI * 0.5f);
        if (handA > 0.f) {
            for (int i = 0; i < 4; ++i) {
                float y = c.y + (i - 1.5f) * 4.f * k;
                cv.taper({ PointF(c.x + side * 6.f * k, y), PointF(c.x + side * (16.f + 6.f * (1.f - sw)) * k, y) }, 2.6f * k, 0.4f * k,
                         outline, 0.6f * handA * (1.f - sw * 0.6f), false);
            }
            hand(c, tilt, handA);
        }
        float hA = a - 130.f;
        if (hA < 0.f) continue;
        float v = clamp01(hA / 420.f);
        PointF hit(sc.B.x + side * sc.halfB * 0.35f, sc.B.y - sc.halfB * 0.25f);
        cv.shade(hit, 7.f * k, 5.f * k, sting, 0.45f * clamp01((fx.duration - t) / 250.f));
        if (hA < 60.f)
            cv.glow(hit, 18.f * k, rgb(255, 210, 200), 0.7f * (1.f - hA / 60.f));
        for (int i = 0; i < 5; ++i) {
            float ang = (side > 0.f ? 0.f : PI) + (i - 2.f) * 0.45f;
            float r0 = (6.f + 6.f * easeOut(v)) * k, r1 = r0 + 8.f * k * (1.f - v);
            cv.line(PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0),
                    PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), 2.6f * k, sting, 0.85f * (1.f - v));
        }
        cv.ring(hit, (4.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 150, 150), 0.6f * (1.f - v), 0.7f);
    }
}

// Double Team: cópias translúcidas de quem usa se espalham em volta, piscando, e ficam girando antes de sumir
void fxMv_double_team(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color ghost = rgb(150, 190, 255), edge = rgb(70, 110, 200);
    const int N = 6;
    float spread = easeOut(clamp01(t / 300.f));
    float fade = clamp01((fx.duration - t) / 300.f);
    if (t < 120.f)
        cv.glow(sc.A, sc.halfA * 1.4f, WHITE, 0.6f * (1.f - t / 120.f));
    for (int i = 0; i < N; ++i) {
        float ang = i / (float)N * 2.f * PI + t * 0.0016f;
        float R = (sc.halfA * 1.3f + 12.f * k) * spread;
        PointF c(sc.A.x + std::cos(ang) * R, sc.A.y + std::sin(ang) * R * 0.5f);
        PointF f(c.x, c.y + sc.halfA);
        float flick = 0.55f + 0.45f * std::sin(t * 0.045f + i * 1.7f);
        float al = fade * flick * spread;
        if (t < 300.f)
            cv.taper({ c, lerp(c, sc.A, 0.5f), sc.A }, sc.halfA * 0.8f, 2.f * k, ghost, 0.35f * (1.f - t / 300.f), false);
        cv.shade(f, sc.halfA * 0.55f, sc.halfA * 0.18f, rgb(20, 25, 40), 0.25f * al);
        cv.shade(c, sc.halfA * 0.55f, sc.halfA * 0.9f, ghost, 0.3f * al);
        cv.ring(c, sc.halfA * 0.55f, 2.5f * k, edge, 0.55f * al, 1.65f, 0.f, 0.f, false);
        cv.ring(c, sc.halfA * 0.5f, 1.6f * k, ghost, 0.5f * al, 1.7f);
        cv.glow(PointF(c.x, c.y - sc.halfA * 0.5f), sc.halfA * 0.3f, ghost, 0.3f * al);
    }
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t / 500.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 1.6f, feetA.y - u * sc.halfA * 2.2f);
        cv.glow(p, 2.6f * k, ghost, 0.7f * bump(u) * fade);
    }
    cv.light(sc.A, ghost, 2);
}

// Echoed Voice: grito em ondas de som (arcos em cone) que saem de quem usa; cada grito volta em eco mais fraco e mais
// largo, e o ar vibra no fim do alcance
void fxMv_echoed_voice(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const float base = std::atan2(d.y, d.x);
    const Color core = rgb(255, 230, 170), outline = rgb(120, 90, 150);
    const float travel = 520.f;
    for (int s = 0; s < 3; ++s) {
        float st = s * 300.f;
        float a = t - st;
        if (a < 0.f) continue;
        float strength = 1.f - s * 0.25f;
        if (a < 90.f) {
            cv.glow(sc.from, 12.f * k, core, 0.6f * strength * (1.f - a / 90.f));
            cv.light(sc.from, core, 2);
        }
        for (int e = 0; e < 2; ++e) {
            float ea = a - e * 90.f;
            if (ea < 0.f || ea > travel) continue;
            float u = ea / travel;
            float r = 6.f * k + u * L;
            float span = 0.35f + 0.25f * u + 0.1f * s;
            float al = strength * (e == 0 ? 1.f : 0.55f) * (1.f - u * u);
            std::vector<PointF> pts;
            for (int j = 0; j <= 8; ++j) {
                float ang = base - span + 2.f * span * j / 8.f;
                pts.emplace_back(sc.from.x + std::cos(ang) * r, sc.from.y + std::sin(ang) * r);
            }
            float w = (4.5f - u * 1.5f) * k;
            cv.polyline(pts, w + 1.6f * k, outline, 0.4f * al, false);
            cv.polyline(pts, w, core, 0.9f * al);
        }
    }
    float ea = t - travel;
    if (ea > 0.f) {
        float v = clamp01(ea / 700.f);
        for (int i = 0; i < 3; ++i) {
            float u = clamp01(v * 1.4f - i * 0.2f);
            if (u <= 0.f || u >= 1.f) continue;
            cv.ring(sc.end, (6.f + 22.f * u) * k, 2.5f * k, core, 0.5f * (1.f - u), 0.6f, 0.05f, t * 0.02f);
        }
        for (int i = 0; i < 6; ++i) {
            float u = std::fmod(ea / 400.f + rnd(fx.seed, i, 3), 1.f);
            PointF p(sc.end.x + srnd(fx.seed, i, 4) * 18.f * k, sc.end.y + srnd(fx.seed, i, 5) * 10.f * k - u * 10.f * k);
            cv.glow(p, 2.5f * k, core, 0.8f * bump(u) * (1.f - v));
        }
    }
}

// Egg Bomb: um ovo grande e pintado é arremessado em arco girando e explode no alvo, espalhando cascas, fogo e fumaça
void fxMv_egg_bomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float travel = std::max(320.f, L / k * 4.f);
    const float arcH = L * 0.35f + 20.f * k;
    const Color shell = rgb(250, 240, 214), shellEdge = rgb(140, 115, 80), spot = rgb(205, 140, 80);
    if (t < travel) {
        float u = t / travel;
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * arcH;
        PointF g = lerp(feetA, feetB, u);
        cv.shade(g, 7.f * k, 2.5f * k, rgb(20, 20, 20), 0.35f);
        float spin = t * 0.02f;
        cv.disc(p, 7.2f * k, 9.2f * k, spin, shellEdge, 1.f);
        cv.disc(p, 6.f * k, 8.f * k, spin, shell, 1.f);
        float cs = std::cos(spin), sn = std::sin(spin);
        for (int i = 0; i < 4; ++i) {
            float lx = srnd(fx.seed, i, 1) * 3.5f * k, ly = srnd(fx.seed, i, 2) * 5.f * k;
            cv.disc(PointF(p.x + lx * cs - ly * sn, p.y + lx * sn + ly * cs), 1.4f * k, 1.2f * k, spin, spot, 0.9f);
        }
        cv.disc(PointF(p.x - 2.f * k, p.y - 3.f * k), 1.6f * k, 2.6f * k, spin, WHITE, 0.7f);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 700.f);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 14.f * k, clamp01(a / 100.f) * clamp01((fx.duration - t) / 300.f), fx.seed);
    if (a < 100.f) {
        cv.glow(sc.B, 34.f * k, rgb(255, 200, 120), 0.8f * (1.f - a / 100.f));
        cv.glow(sc.B, 12.f * k, WHITE, 1.f - a / 100.f);
    }
    for (int i = 0; i < 7; ++i) {
        float u = clamp01(a / (300.f + 40.f * i));
        if (u >= 1.f) continue;
        float ang = i / 7.f * 2.f * PI;
        PointF p(sc.B.x + std::cos(ang) * 10.f * k * easeOut(u), sc.B.y + std::sin(ang) * 6.f * k * easeOut(u) - u * 8.f * k);
        cv.cloud(p, (7.f + 8.f * u) * k, ang + u, i, flameColor(0.95f - u * 0.7f), 0.9f * (1.f - u), true);
    }
    for (int i = 0; i < 4; ++i) {
        float u = clamp01((a - 80.f) / 620.f);
        if (u <= 0.f) continue;
        PointF p(sc.B.x + srnd(fx.seed, i, 3) * 8.f * k, sc.B.y - 6.f * k - u * 20.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(70, 64, 60), 0.45f * bump(u), false);
    }
    for (int i = 0; i < 10; ++i) {
        float ang = rnd(fx.seed, i, 5) * 2.f * PI;
        float sp = (0.08f + 0.07f * rnd(fx.seed, i, 6)) * k;
        float vx = std::cos(ang) * sp, vy = std::sin(ang) * sp * 0.6f - 0.12f * k;
        float ms = std::min(a, 650.f);
        PointF p(sc.B.x + vx * ms, sc.B.y + vy * ms + 0.0005f * k * ms * ms);
        if (p.y > feetB.y) p.y = feetB.y;
        float rot = a * 0.02f * srnd(fx.seed, i, 7);
        float al = clamp01((fx.duration - t) / 250.f);
        cv.disc(p, 3.2f * k, 2.f * k, rot, shellEdge, al);
        cv.disc(p, 2.5f * k, 1.4f * k, rot, shell, al);
    }
    cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 180, 100), 0.7f * (1.f - v), 0.5f);
    cv.sparks(sc.B, fx.seed + 13, 8, a, 450.f, 0.13f, rgb(255, 180, 80), 0.6f);
    cv.light(sc.B, rgb(255, 150, 60), (int)(5 * (1.f - v)));
}

// Endeavor: quem usa range os dentes numa aura vermelho-escura que pulsa e sobe, depois acerta o alvo com uma pressão
// que fecha em volta dele e racha o ar em veios vermelhos
void fxMv_endeavor(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color blood = rgb(200, 30, 40), deep = rgb(90, 10, 20), bright = rgb(255, 110, 90);
    const float charge = 380.f;
    float af = clamp01(1.f - (t - charge) / 250.f);
    if (af > 0.f) {
        float u = clamp01(t / charge);
        float pulse = 0.5f + 0.5f * std::sin(t * 0.03f);
        cv.shade(feetA, sc.halfA * 0.9f, sc.halfA * 0.3f, deep, 0.4f * u * af);
        cv.glow(sc.A, sc.halfA * (1.1f + 0.2f * pulse), blood, 0.45f * u * af);
        for (int i = 0; i < 7; ++i) {
            float ph = std::fmod(t / 420.f + rnd(fx.seed, i, 1), 1.f);
            float x = sc.A.x + srnd(fx.seed, i, 2) * sc.halfA * 0.9f;
            PointF p0(x, feetA.y - ph * sc.halfA * 2.2f);
            PointF p1(x + std::sin(ph * 6.f + i) * 2.f * k, p0.y + 10.f * k);
            cv.taper({ p0, p1 }, 3.f * k, 0.6f * k, bright, 0.8f * bump(ph) * u * af);
        }
        cv.light(sc.A, blood, 2);
    }
    if (t >= charge - 100.f && t < charge) {
        float u = (t - (charge - 100.f)) / 100.f;
        PointF front = lerp(sc.A, sc.B, u * 0.8f);
        cv.taper({ front, sc.A }, sc.halfA, 3.f * k, blood, 0.6f, true);
    }
    float a = t - charge;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.3f, sc.B.y - dir.y * sc.halfB * 0.3f);
    if (a < 80.f) {
        cv.glow(hit, 26.f * k, bright, 0.7f * (1.f - a / 80.f));
        cv.glow(hit, 8.f * k, WHITE, 1.f - a / 80.f);
    }
    float press = clamp01(a / 300.f);
    cv.ring(sc.B, sc.halfB * 1.6f * (1.f - easeOut(press)) + 4.f * k, 3.2f * k, deep, 0.6f * (1.f - press), 0.8f, 0.f, 0.f, false);
    cv.ring(sc.B, sc.halfB * 1.6f * (1.f - easeOut(press)) + 4.f * k, 2.f * k, bright, 0.8f * (1.f - press), 0.8f);
    float cf = clamp01((fx.duration - t) / 250.f);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.4f;
        float len = (10.f + 10.f * rnd(fx.seed, i, 4)) * k * easeOut(clamp01(a / 150.f));
        PointF e(hit.x + std::cos(ang) * len, hit.y + std::sin(ang) * len * 0.8f);
        std::vector<PointF> path = jagged(hit, e, fx.seed + i, 2.5f * k, 4);
        cv.polyline(path, 3.4f * k, deep, 0.6f * cf, false);
        cv.polyline(path, 2.f * k, bright, 0.9f * cf);
    }
    burst(cv, Mat::Normal, blood, hit, fx.seed + 7, a, 6, 460.f, 0.09f, 1.4f, 0.5f, feetB.y);
    cv.light(hit, blood, (int)(4 * (1.f - v)));
}

// Explosion: quem usa incha de luz branca, tremendo, e explode numa bola de fogo enorme; onda de choque no chão,
// poeira em anel, destroços e um cogumelo de fumaça subindo
void fxMv_explosion(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const float R = std::max(1.f, (float)fx.size) * sc.S;
    const float charge = 260.f;
    if (t < charge) {
        float u = t / charge;
        PointF c(sc.A.x + std::sin(t * 0.9f) * 1.5f * k * u, sc.A.y + std::cos(t * 1.3f) * 1.5f * k * u);
        cv.glow(c, sc.halfA * (0.8f + 1.2f * u), rgb(255, 240, 200), 0.4f + 0.5f * u);
        cv.glow(c, sc.halfA * 0.6f, WHITE, u);
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(u * 2.f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float r = (1.f - ph) * R * 0.5f;
            PointF p(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r * 0.7f);
            PointF q(c.x + std::cos(ang) * (r + 8.f * k), c.y + std::sin(ang) * (r + 8.f * k) * 0.7f);
            cv.line(p, q, 2.5f * k, rgb(255, 220, 150), 0.8f * ph);
        }
        cv.light(c, rgb(255, 230, 180), 3 + (int)(3 * u));
        return;
    }
    float a = t - charge;
    float v = clamp01(a / 1100.f);
    scorch(cv, feetA, R * 0.55f, clamp01(a / 150.f) * clamp01((fx.duration - t) / 400.f), fx.seed);
    groundMark(cv, Mat::Ground, feetA, R * 0.7f, 0.5f * clamp01((fx.duration - t) / 400.f), fx.seed + 1);
    if (a < 140.f) {
        cv.glow(sc.A, R * 1.1f, rgb(255, 245, 220), 0.9f * (1.f - a / 140.f));
        cv.glow(sc.A, R * 0.4f, WHITE, 1.f - a / 140.f);
    }
    float sh = clamp01(a / 500.f);
    if (sh < 1.f) {
        cv.ring(feetA, R * (0.1f + 0.95f * easeOut(sh)), 5.f * k * (1.f - sh) + 1.f * k, rgb(255, 220, 160), 0.8f * (1.f - sh), 0.5f);
        cv.ring(feetA, R * (0.05f + 0.8f * easeOut(sh)), 3.f * k * (1.f - sh) + 1.f * k, rgb(255, 150, 70), 0.6f * (1.f - sh), 0.5f);
    }
    for (int i = 0; i < 12; ++i) {
        float u = clamp01(a / (420.f + 30.f * (i % 4)));
        if (u >= 1.f) continue;
        float ang = i / 12.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.3f;
        float r = R * 0.45f * easeOut(u) * (0.6f + 0.4f * rnd(fx.seed, i, 4));
        PointF p(sc.A.x + std::cos(ang) * r, sc.A.y + std::sin(ang) * r * 0.65f - u * 10.f * k);
        cv.cloud(p, (12.f + 14.f * u) * k, ang + u, i, flameColor(1.f - u * 0.85f), 0.95f * (1.f - u), true);
    }
    for (int i = 0; i < 12; ++i) {
        float u = clamp01((a - 60.f) / 900.f);
        if (u <= 0.f) continue;
        float ang = i / 12.f * 2.f * PI;
        PointF p(feetA.x + std::cos(ang) * R * (0.3f + 0.65f * easeOut(u)), feetA.y + std::sin(ang) * R * 0.45f * (0.3f + 0.65f * easeOut(u)) - u * 8.f * k);
        cv.cloud(p, (10.f + 12.f * u) * k, i + u, i, rgb(190, 175, 155), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    for (int i = 0; i < 6; ++i) {
        float u = clamp01((a - 200.f) / 1000.f);
        if (u <= 0.f) continue;
        float stem = i < 3 ? (float)i / 3.f : 1.f;
        float spreadX = i < 3 ? 0.f : (i - 4.f) * 14.f * k * easeOut(u);
        PointF p(sc.A.x + spreadX + srnd(fx.seed, i, 5) * 4.f * k, sc.A.y - (10.f + 40.f * stem) * k * easeOut(u) - u * 10.f * k);
        cv.cloud(p, (10.f + 12.f * u) * k, i * 0.7f + u, i, rgb(60, 52, 48), 0.55f * bump(u), false);
    }
    burst(cv, Mat::Rock, fx.color, sc.A, fx.seed + 9, a, 14, 800.f, 0.2f, 2.2f, 0.6f, feetA.y);
    cv.sparks(sc.A, fx.seed + 17, 12, a, 600.f, 0.22f, rgb(255, 190, 90), 0.5f);
    cv.groundLight(feetA, R * 0.9f, rgb(255, 150, 60), 0.6f * (1.f - v));
    cv.light(sc.A, rgb(255, 160, 70), (int)(9 * (1.f - v)));
}

// Extreme Speed: quem usa some num clarão e vira riscos de luz que cortam o alvo em zigue-zague, de vários lados, em
// golpes quase instantâneos
void fxMv_extreme_speed(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color streak = rgb(220, 240, 255), edge = rgb(70, 110, 190);
    if (t < 90.f) {
        cv.glow(sc.A, sc.halfA * 1.3f, streak, 0.8f * (1.f - t / 90.f));
        cv.ring(sc.A, (6.f + 20.f * t / 90.f) * k, 2.5f * k, streak, 0.7f * (1.f - t / 90.f), 0.6f);
    }
    for (int i = 0; i < 4; ++i) {
        float u = clamp01(t / 260.f);
        PointF p(feetA.x + srnd(fx.seed, i, 1) * 8.f * k, feetA.y - u * 6.f * k);
        cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(200, 190, 170), 0.4f * bump(u), false);
    }
    const int N = 4;
    for (int s = 0; s < N; ++s) {
        float st = 40.f + s * 70.f;
        float a = t - st;
        float ang = rnd(fx.seed, s, 2) * 2.f * PI;
        float R = sc.halfB * 1.6f + 10.f * k;
        PointF from = s == 0 ? sc.A : PointF(sc.B.x + std::cos(ang) * R, sc.B.y + std::sin(ang) * R * 0.7f);
        PointF to(sc.B.x - std::cos(ang + 0.6f) * R, sc.B.y - std::sin(ang + 0.6f) * R * 0.7f);
        if (a < 0.f || a > 220.f) continue;
        float head = clamp01(a / 60.f);
        float fade = clamp01(1.f - (a - 60.f) / 160.f);
        PointF h = lerp(from, to, head);
        cv.taper({ h, lerp(from, h, 0.5f), from }, 7.f * k, 1.5f * k, edge, 0.5f * fade, false);
        cv.taper({ h, lerp(from, h, 0.5f), from }, 4.5f * k, 0.8f * k, streak, 0.95f * fade);
        if (a >= 30.f && a < 110.f) {
            float hv = (a - 30.f) / 80.f;
            cv.glow(sc.B, 16.f * k, streak, 0.6f * (1.f - hv));
            for (int j = 0; j < 6; ++j) {
                float ra = j / 6.f * 2.f * PI + s;
                float r0 = (4.f + 6.f * hv) * k, r1 = r0 + 9.f * k * (1.f - hv);
                cv.line(PointF(sc.B.x + std::cos(ra) * r0, sc.B.y + std::sin(ra) * r0),
                        PointF(sc.B.x + std::cos(ra) * r1, sc.B.y + std::sin(ra) * r1), 2.5f * k, streak, 0.9f * (1.f - hv));
            }
        }
        cv.light(h, streak, 2);
    }
    float a = t - 320.f;
    if (a >= 0.f) {
        float v = clamp01(a / 380.f);
        cv.ring(sc.B, (6.f + 26.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, streak, 0.7f * (1.f - v), 0.6f);
        burst(cv, Mat::Normal, fx.color, sc.B, fx.seed + 5, a, 8, 380.f, 0.12f, 1.4f, 0.5f, feetB.y);
    }
}

// Facade: quem usa explode numa aura laranja de raiva e solta um punho brilhante que esmaga o alvo com estrela de
// choque e onda
void fxMv_facade(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color rage = rgb(255, 120, 40), glowC = rgb(255, 200, 90), outline = rgb(120, 40, 20);
    const float charge = 260.f, fly = 140.f, hitT = charge + fly;
    float af = clamp01(1.f - (t - charge) / 200.f);
    if (af > 0.f) {
        float u = clamp01(t / charge);
        cv.glow(sc.A, sc.halfA * 1.3f, rage, 0.45f * u * af);
        for (int i = 0; i < 6; ++i) {
            float ph = std::fmod(t / 300.f + rnd(fx.seed, i, 1), 1.f);
            float ang = i / 6.f * 2.f * PI;
            PointF p(sc.A.x + std::cos(ang) * sc.halfA * (0.8f + 0.4f * ph), sc.A.y + std::sin(ang) * sc.halfA * 0.7f - ph * 8.f * k);
            cv.cloud(p, (4.f + 4.f * ph) * k, ang + ph, i, rage, 0.7f * bump(ph) * u * af, true);
        }
        cv.light(sc.A, rage, 3);
    }
    if (t >= charge && t < hitT) {
        float u = (t - charge) / fly;
        PointF p = lerp(sc.A, sc.B, easeIn(u) * 0.85f);
        float ang = std::atan2(dir.y, dir.x);
        cv.taper({ p, lerp(sc.A, p, 0.5f), sc.A }, 12.f * k, 2.f * k, rage, 0.6f);
        cv.disc(p, 8.5f * k, 7.5f * k, ang, outline, 1.f);
        cv.disc(p, 7.2f * k, 6.3f * k, ang, glowC, 1.f);
        float cs = std::cos(ang), sn = std::sin(ang);
        for (int j = 0; j < 4; ++j) {
            float lx = 5.5f * k, ly = (-4.5f + 3.f * j) * k;
            PointF q(p.x + lx * cs - ly * sn, p.y + lx * sn + ly * cs);
            cv.disc(q, 2.f * k, 1.7f * k, ang, outline, 1.f);
            cv.disc(q, 1.4f * k, 1.2f * k, ang, rgb(255, 230, 160), 1.f);
        }
        cv.glow(p, 14.f * k, rage, 0.5f);
        cv.light(p, rage, 3);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.45f, sc.B.y - dir.y * sc.halfB * 0.4f);
    if (a < 80.f) {
        cv.glow(hit, 28.f * k, glowC, 0.75f * (1.f - a / 80.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 80.f);
    }
    for (int i = 0; i < 12; ++i) {
        float ang = i / 12.f * 2.f * PI;
        float r0 = (4.f + 8.f * easeOut(v)) * k, r1 = r0 + (i % 2 ? 8.f : 16.f) * k * (1.f - v);
        PointF p0(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0), p1(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1);
        cv.line(p0, p1, 3.8f * k, outline, 0.4f * (1.f - v), false);
        cv.line(p0, p1, 2.7f * k, rage, 0.95f * (1.f - v));
    }
    cv.ring(hit, (6.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, glowC, 0.75f * (1.f - v), 0.6f);
    burst(cv, Mat::Normal, rage, hit, fx.seed + 4, a, 8, 460.f, 0.1f, 1.5f, 0.5f, feetB.y);
    cv.light(hit, rage, (int)(4 * (1.f - v)));
}

// Fake Out: duas mãos surgem dos lados do rosto do alvo e batem palma bem na frente dele; ondas de susto, riscos de
// espanto em cima da cabeça e estrelinhas girando de atordoado
void fxMv_fake_out(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color skin = rgb(250, 205, 180), outline = rgb(130, 80, 60), clap = rgb(255, 235, 150);
    const PointF face(sc.B.x, sc.B.y - sc.halfB * 0.35f);
    const float clapT = 200.f;
    auto palm = [&](const PointF& c, float side, float a) {
        cv.disc(c, 5.f * k, 8.f * k, 0.f, outline, a);
        cv.disc(c, 4.f * k, 7.f * k, 0.f, skin, a);
        for (int f = 0; f < 3; ++f) {
            PointF q(c.x + (f - 1.f) * 2.6f * k - side * 0.6f * k, c.y - 9.5f * k);
            cv.disc(q, 1.6f * k, 3.6f * k, 0.f, outline, a);
            cv.disc(q, 1.1f * k, 3.f * k, 0.f, skin, a);
        }
    };
    float ha = clamp01(1.f - (t - clapT - 120.f) / 120.f);
    if (ha > 0.f) {
        float u = easeIn(clamp01(t / clapT));
        float gap = (sc.halfB * 1.4f + 10.f * k) * (1.f - u) + 4.5f * k;
        palm(PointF(face.x - gap, face.y), -1.f, ha * clamp01(t / 60.f));
        palm(PointF(face.x + gap, face.y), 1.f, ha * clamp01(t / 60.f));
    }
    float a = t - clapT;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(face, 22.f * k, clap, 0.8f * (1.f - a / 70.f));
        cv.glow(face, 7.f * k, WHITE, 1.f - a / 70.f);
    }
    for (int i = 0; i < 2; ++i) {
        float u = clamp01(v * 1.3f - i * 0.25f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(face, (5.f + 26.f * easeOut(u)) * k, 2.8f * k * (1.f - u) + 0.5f * k, clap, 0.8f * (1.f - u), 0.75f);
    }
    PointF top(sc.B.x, sc.B.y - sc.halfB - 4.f * k);
    float sf = clamp01(1.f - (a - 250.f) / 200.f);
    for (int i = 0; i < 3; ++i) {
        float ang = -PI * 0.5f + (i - 1.f) * 0.6f;
        float r0 = 3.f * k, r1 = (8.f + 4.f * easeOut(clamp01(a / 120.f))) * k;
        PointF p0(top.x + std::cos(ang) * r0, top.y + std::sin(ang) * r0), p1(top.x + std::cos(ang) * r1, top.y + std::sin(ang) * r1);
        cv.line(p0, p1, 3.6f * k, outline, 0.5f * sf, false);
        cv.line(p0, p1, 2.5f * k, clap, 0.95f * sf);
    }
    float df = clamp01((fx.duration - t) / 200.f) * clamp01((a - 120.f) / 100.f);
    for (int i = 0; i < 3; ++i) {
        float ang = t * 0.008f + i / 3.f * 2.f * PI;
        PointF p(top.x + std::cos(ang) * 10.f * k, top.y + 2.f * k + std::sin(ang) * 3.5f * k);
        float rot = t * 0.01f + i;
        for (int j = 0; j < 2; ++j) {
            float ra = rot + j * PI * 0.5f;
            PointF e0(p.x + std::cos(ra) * 3.5f * k, p.y + std::sin(ra) * 3.5f * k), e1(p.x - std::cos(ra) * 3.5f * k, p.y - std::sin(ra) * 3.5f * k);
            cv.line(e0, e1, 3.2f * k, outline, 0.5f * df, false);
            cv.line(e0, e1, 2.5f * k, clap, df);
        }
    }
    cv.light(face, clap, (int)(3 * (1.f - v)));
}

// False Swipe: um único corte limpo e prateado atravessa o alvo em diagonal, com brilho correndo na ponta da lâmina,
// e fica um fio de luz fino que some sem estrago
void fxMv_false_swipe(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const Color steel = rgb(205, 225, 255), outline = rgb(60, 75, 115);
    const float R = sc.halfB * 1.25f + 6.f * k;
    const float a0 = -2.4f, a1 = 0.7f;
    float sw = easeOut(clamp01((t - 80.f) / 160.f));
    if (t < 80.f) {
        PointF p(sc.B.x + std::cos(a0) * R, sc.B.y + std::sin(a0) * R * 0.75f);
        cv.glow(p, 6.f * k, steel, t / 80.f);
        cv.line(PointF(p.x - 5.f * k, p.y), PointF(p.x + 5.f * k, p.y), 2.5f * k, steel, t / 80.f);
        cv.line(PointF(p.x, p.y - 5.f * k), PointF(p.x, p.y + 5.f * k), 2.5f * k, steel, t / 80.f);
        return;
    }
    float fade = clamp01(1.f - (t - 240.f) / 200.f);
    if (fade > 0.f) {
        float cur = a0 + (a1 - a0) * sw;
        std::vector<PointF> pts;
        for (int j = 0; j < 10; ++j) {
            float ang = cur - j * 0.22f * (0.3f + 0.7f * sw);
            if (ang < a0) ang = a0;
            float rr = R * (1.f - 0.5f * bump((ang - a0) / (a1 - a0)) * 0.6f);
            pts.emplace_back(sc.B.x + std::cos(ang) * rr, sc.B.y + std::sin(ang) * rr * 0.75f);
        }
        cv.taper(pts, 7.f * k, 1.f * k, outline, 0.55f * fade, false);
        cv.taper(pts, 4.5f * k, 0.5f * k, steel, fade);
        cv.glow(pts[0], 6.f * k, WHITE, fade);
        cv.glow(pts[0], 3.f * k, steel, fade);
        cv.light(pts[0], steel, 2);
    }
    float c = t - 200.f;
    if (c >= 0.f) {
        float v = clamp01(c / 420.f);
        PointF p0(sc.B.x + std::cos(a0) * R * 0.75f, sc.B.y + std::sin(a0) * R * 0.55f);
        PointF p1(sc.B.x + std::cos(a1) * R * 0.75f, sc.B.y + std::sin(a1) * R * 0.55f);
        cv.line(p0, p1, 3.4f * k * (1.f - v * 0.5f), outline, 0.4f * (1.f - v), false);
        cv.line(p0, p1, 2.5f * k * (1.f - v * 0.5f), steel, 0.95f * (1.f - v));
        PointF g = lerp(p0, p1, clamp01(c / 260.f));
        cv.glow(g, 5.f * k, WHITE, 0.9f * (1.f - v));
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((c - i * 30.f) / 360.f);
            if (u <= 0.f || u >= 1.f) continue;
            PointF s = lerp(p0, p1, rnd(fx.seed, i, 1));
            s.y -= u * 8.f * k;
            s.x += srnd(fx.seed, i, 2) * 4.f * k;
            cv.glow(s, 2.6f * k, steel, 0.9f * bump(u));
        }
    }
}

// Feint: um vulto falso avança por um lado e se desfaz em poeira enquanto o alvo olha, e o golpe de verdade entra
// rápido pelo lado oposto com uma estocada certeira
void fxMv_feint(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color ghost = rgb(170, 160, 200), hitC = rgb(255, 225, 160), outline = rgb(90, 70, 60);
    float side = 1.f;
    PointF fakeEnd(sc.B.x + perp.x * side * sc.halfB * 1.3f - dir.x * sc.halfB * 0.8f,
                   sc.B.y + perp.y * side * sc.halfB * 1.3f - dir.y * sc.halfB * 0.6f);
    if (t < 380.f) {
        float u = clamp01(t / 220.f);
        float dis = clamp01((t - 220.f) / 160.f);
        PointF p = lerp(sc.A, fakeEnd, easeOut(u));
        float al = (1.f - dis) * 0.55f;
        for (int j = 0; j < 4; ++j) {
            PointF q = lerp(sc.A, p, 1.f - j * 0.12f);
            cv.shade(q, sc.halfA * 0.45f, sc.halfA * 0.75f, ghost, al * (1.f - j * 0.25f));
        }
        cv.ring(p, sc.halfA * 0.45f, 2.5f * k, rgb(100, 90, 150), al, 1.6f, 0.f, 0.f, false);
        for (int i = 0; i < 6; ++i) {
            if (dis <= 0.f) break;
            PointF c(p.x + srnd(fx.seed, i, 1) * 8.f * k * (0.5f + dis), p.y + srnd(fx.seed, i, 2) * 10.f * k - dis * 8.f * k);
            cv.cloud(c, (3.f + 5.f * dis) * k, i + dis, i, ghost, 0.5f * bump(dis), false);
        }
    }
    PointF realStart(sc.B.x - perp.x * side * sc.halfB * 1.8f - dir.x * sc.halfB, sc.B.y - perp.y * side * sc.halfB * 1.8f - dir.y * sc.halfB * 0.8f);
    float r = t - 300.f;
    if (r >= 0.f && r < 260.f) {
        float head = clamp01(r / 80.f);
        float fade = clamp01(1.f - (r - 80.f) / 180.f);
        PointF h = lerp(realStart, sc.B, head * 0.85f);
        cv.taper({ h, lerp(realStart, h, 0.5f), realStart }, 7.f * k, 1.f * k, outline, 0.45f * fade, false);
        cv.taper({ h, lerp(realStart, h, 0.5f), realStart }, 4.5f * k, 0.6f * k, hitC, fade);
    }
    float a = t - 380.f;
    if (a < 0.f) return;
    float v = clamp01(a / 380.f);
    PointF hit = lerp(realStart, sc.B, 0.85f);
    if (a < 70.f) {
        cv.glow(hit, 20.f * k, hitC, 0.7f * (1.f - a / 70.f));
        cv.glow(hit, 6.f * k, WHITE, 1.f - a / 70.f);
    }
    float ang0 = std::atan2(sc.B.y - realStart.y, sc.B.x - realStart.x);
    for (int i = 0; i < 5; ++i) {
        float ang = ang0 + (i - 2.f) * 0.4f;
        float r0 = (3.f + 5.f * v) * k, r1 = r0 + 10.f * k * (1.f - v);
        cv.line(PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0),
                PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), 2.6f * k, hitC, 0.9f * (1.f - v));
    }
    cv.ring(hit, (4.f + 16.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, hitC, 0.7f * (1.f - v), 0.6f);
    burst(cv, Mat::Normal, fx.color, hit, fx.seed + 3, a, 5, 360.f, 0.08f, 1.3f, 0.5f, feetB.y);
    cv.light(hit, hitC, (int)(3 * (1.f - v)));
}

// Flail: golpes desesperados e desordenados — arcos rápidos em ângulos aleatórios em volta do alvo, cada um com um
// estalo, e gotas de suor voando de quem usa
void fxMv_flail(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color swing = rgb(255, 230, 180), outline = rgb(120, 80, 50), sweat = rgb(120, 190, 255);
    for (int i = 0; i < 6; ++i) {
        float ph = std::fmod(t / 380.f + rnd(fx.seed, i, 1), 1.f);
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float sp = (0.08f + 0.05f * rnd(fx.seed, i, 3)) * k * 60.f;
        PointF p(sc.A.x + std::cos(ang) * (sc.halfA * 0.6f + sp * ph), sc.A.y - sc.halfA * 0.5f - std::sin(ph * PI) * 10.f * k + ph * 6.f * k);
        float al = bump(ph) * clamp01((fx.duration - t) / 300.f);
        cv.disc(p, 2.2f * k, 3.f * k, 0.f, rgb(40, 90, 160), al * 0.6f);
        cv.disc(p, 1.6f * k, 2.4f * k, 0.f, sweat, al);
    }
    const int N = 6;
    for (int s = 0; s < N; ++s) {
        float st = 40.f + s * 110.f + rnd(fx.seed, s, 4) * 40.f;
        float a = t - st;
        if (a < 0.f || a > 420.f) continue;
        float base = rnd(fx.seed, s, 5) * 2.f * PI;
        float dirS = rnd(fx.seed, s, 6) < 0.5f ? -1.f : 1.f;
        float R = sc.halfB * (0.8f + 0.5f * rnd(fx.seed, s, 7)) + 4.f * k;
        PointF c(sc.B.x + srnd(fx.seed, s, 8) * sc.halfB * 0.4f, sc.B.y + srnd(fx.seed, s, 9) * sc.halfB * 0.3f);
        float sw = clamp01(a / 110.f);
        float fade = clamp01(1.f - (a - 110.f) / 130.f);
        if (fade > 0.f) {
            float cur = base + dirS * 2.f * easeOut(sw);
            std::vector<PointF> pts;
            for (int j = 0; j < 7; ++j) {
                float an = cur - dirS * 0.22f * j;
                pts.emplace_back(c.x + std::cos(an) * R, c.y + std::sin(an) * R * 0.75f);
            }
            cv.taper(pts, 7.f * k, 1.f * k, outline, 0.45f * fade, false);
            cv.taper(pts, 4.5f * k, 0.5f * k, swing, 0.95f * fade);
        }
        float h = a - 100.f;
        if (h >= 0.f && h < 260.f) {
            float v = h / 260.f;
            float end = base + dirS * 2.f;
            PointF hp(c.x + std::cos(end) * R * 0.6f, c.y + std::sin(end) * R * 0.45f);
            if (h < 50.f) cv.glow(hp, 14.f * k, swing, 0.7f * (1.f - h / 50.f));
            for (int j = 0; j < 4; ++j) {
                float ra = j / 4.f * 2.f * PI + s;
                float r0 = (2.f + 5.f * v) * k, r1 = r0 + 7.f * k * (1.f - v);
                cv.line(PointF(hp.x + std::cos(ra) * r0, hp.y + std::sin(ra) * r0),
                        PointF(hp.x + std::cos(ra) * r1, hp.y + std::sin(ra) * r1), 2.5f * k, swing, 0.9f * (1.f - v));
            }
            for (int j = 0; j < 2; ++j) {
                PointF dp(feetB.x + srnd(fx.seed, s * 3 + j, 10) * 12.f * k, feetB.y - v * 6.f * k);
                cv.cloud(dp, (3.f + 6.f * v) * k, j + v, j, rgb(195, 182, 160), 0.45f * bump(v), false);
            }
        }
    }
}

// Frustration: nuvens de vapor de raiva saem da cabeça de quem usa e punhos escuros vermelho-arroxeados socam o alvo
// várias vezes, com rachaduras de energia sombria
void fxMv_frustration(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color dark = rgb(110, 25, 55), angry = rgb(220, 50, 70), steam = rgb(230, 225, 235);
    float sf = clamp01((fx.duration - t) / 300.f);
    for (int i = 0; i < 4; ++i) {
        float ph = std::fmod(t / 500.f + i * 0.25f, 1.f);
        float side = i % 2 ? 1.f : -1.f;
        PointF p(sc.Atop.x + side * (4.f + 6.f * ph) * k, sc.Atop.y - ph * 14.f * k);
        cv.cloud(p, (3.f + 5.f * ph) * k, ph + i, i, rgb(90, 80, 90), 0.3f * bump(ph) * sf, false);
        cv.cloud(p, (2.4f + 4.f * ph) * k, ph + i, i + 1, steam, 0.55f * bump(ph) * sf, false);
    }
    cv.glow(sc.A, sc.halfA * 1.1f, dark, 0.35f * clamp01(t / 150.f) * sf);
    for (int p = 0; p < 4; ++p) {
        float st = 150.f + p * 130.f;
        float a = t - st;
        if (a < 0.f) continue;
        float lane = (p % 2 ? 1.f : -1.f) * sc.halfB * 0.4f;
        PointF start(sc.A.x + perp.x * lane, sc.A.y + perp.y * lane);
        PointF hit(sc.B.x - dir.x * sc.halfB * 0.4f + perp.x * lane * 0.5f, sc.B.y - dir.y * sc.halfB * 0.35f + perp.y * lane * 0.5f);
        if (a < 90.f) {
            float u = easeIn(a / 90.f);
            PointF f = lerp(start, hit, u);
            cv.taper({ f, lerp(start, f, 0.6f), start }, 10.f * k, 2.f * k, angry, 0.5f);
            cv.disc(f, 7.f * k, 6.f * k, std::atan2(dir.y, dir.x), rgb(50, 10, 25), 1.f);
            cv.disc(f, 5.8f * k, 4.9f * k, std::atan2(dir.y, dir.x), dark, 1.f);
            cv.glow(f, 10.f * k, angry, 0.5f);
            continue;
        }
        float h = a - 90.f;
        if (h > 420.f) continue;
        float v = h / 420.f;
        if (h < 60.f) {
            cv.glow(hit, 22.f * k, angry, 0.7f * (1.f - h / 60.f));
            cv.glow(hit, 6.f * k, rgb(255, 200, 210), 1.f - h / 60.f);
        }
        cv.ring(hit, (4.f + 18.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.5f * k, angry, 0.7f * (1.f - v), 0.6f);
        for (int j = 0; j < 3; ++j) {
            float ang = srnd(fx.seed, p * 7 + j, 1) * PI;
            PointF e(hit.x + std::cos(ang) * 14.f * k, hit.y + std::sin(ang) * 11.f * k);
            std::vector<PointF> path = jagged(hit, e, fx.seed + p * 7 + j, 2.f * k, 3);
            cv.polyline(path, 3.4f * k, rgb(40, 5, 20), 0.5f * (1.f - v), false);
            cv.polyline(path, 2.2f * k, angry, 0.9f * (1.f - v));
        }
        burst(cv, Mat::Dark, dark, hit, fx.seed + p * 13, h, 4, 380.f, 0.08f, 1.3f, 0.5f, feetB.y);
        cv.light(hit, angry, (int)(3 * (1.f - v)));
    }
}

// Fury Attack: estocadas rápidas de chifre/bico — pontas afiadas entram no alvo cinco vezes em ângulos diferentes,
// cada uma com uma estrela de acerto
void fxMv_fury_attack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float base = std::atan2(d.y, d.x);
    const Color horn = rgb(240, 225, 190), outline = rgb(100, 75, 50), spark = rgb(255, 230, 150);
    for (int s = 0; s < 5; ++s) {
        float a = t - s * 120.f;
        if (a < 0.f || a > 380.f) continue;
        float ang = base + srnd(fx.seed, s, 1) * 0.6f;
        PointF tip(sc.B.x + srnd(fx.seed, s, 2) * sc.halfB * 0.35f, sc.B.y + srnd(fx.seed, s, 3) * sc.halfB * 0.35f);
        PointF dv(std::cos(ang), std::sin(ang));
        float thrust = a < 70.f ? easeIn(a / 70.f) : 1.f - 0.6f * clamp01((a - 70.f) / 100.f);
        float al = clamp01(1.f - (a - 150.f) / 80.f);
        if (al > 0.f) {
            float reach = 26.f * k;
            PointF head(tip.x - dv.x * reach * (1.f - thrust), tip.y - dv.y * reach * (1.f - thrust));
            PointF tail(head.x - dv.x * 18.f * k, head.y - dv.y * 18.f * k);
            cv.taper({ tail, PointF(tail.x - dv.x * 18.f * k, tail.y - dv.y * 18.f * k) }, 6.f * k, 1.f * k, horn, 0.5f * al, false);
            cv.line(tail, head, 5.f * k, outline, al, false);
            cv.line(tail, head, 3.4f * k, horn, al, false);
            PointF tipC(head.x - dv.x * 2.f * k, head.y - dv.y * 2.f * k);
            cv.disc(tipC, 5.f * k, 2.2f * k, ang, outline, al);
            cv.disc(tipC, 4.f * k, 1.4f * k, ang, horn, al);
        }
        float h = a - 70.f;
        if (h < 0.f) continue;
        float v = clamp01(h / 300.f);
        if (h < 50.f) {
            cv.glow(tip, 14.f * k, spark, 0.7f * (1.f - h / 50.f));
            cv.glow(tip, 4.f * k, WHITE, 1.f - h / 50.f);
        }
        for (int j = 0; j < 4; ++j) {
            float ra = ang + PI + (j - 1.5f) * 0.5f;
            float r0 = (2.f + 4.f * v) * k, r1 = r0 + 7.f * k * (1.f - v);
            cv.line(PointF(tip.x + std::cos(ra) * r0, tip.y + std::sin(ra) * r0),
                    PointF(tip.x + std::cos(ra) * r1, tip.y + std::sin(ra) * r1), 2.5f * k, spark, 0.9f * (1.f - v));
        }
        burst(cv, Mat::Normal, fx.color, tip, fx.seed + s * 7, h, 3, 300.f, 0.07f, 1.1f, 0.5f, feetB.y);
        cv.light(tip, spark, 1);
    }
}

// Fury Swipes: garras arranham o alvo quatro vezes seguidas — trios de riscos paralelos que se desenham rápido em
// diagonais alternadas e deixam marcas vermelhas que somem
void fxMv_fury_swipes(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color claw = rgb(255, 245, 235), outline = rgb(150, 30, 40), mark = rgb(210, 40, 50);
    for (int s = 0; s < 4; ++s) {
        float a = t - s * 150.f;
        if (a < 0.f) continue;
        float ang = (s % 2 ? 0.75f : -0.75f) + srnd(fx.seed, s, 1) * 0.2f + PI * 0.5f;
        PointF c(sc.B.x + srnd(fx.seed, s, 2) * sc.halfB * 0.25f, sc.B.y + srnd(fx.seed, s, 3) * sc.halfB * 0.2f);
        PointF dv(std::cos(ang), std::sin(ang)), pv(-dv.y, dv.x);
        float len = sc.halfB * 0.9f + 8.f * k;
        float draw = easeOut(clamp01(a / 80.f));
        float markA = clamp01((fx.duration - t) / 300.f);
        float shine = clamp01(1.f - (a - 80.f) / 140.f);
        for (int j = -1; j <= 1; ++j) {
            PointF o(c.x + pv.x * j * 5.f * k, c.y + pv.y * j * 5.f * k);
            float l = len * (j == 0 ? 1.f : 0.85f);
            PointF p0(o.x - dv.x * l, o.y - dv.y * l);
            PointF p1(lerp(p0, PointF(o.x + dv.x * l, o.y + dv.y * l), draw));
            cv.taper({ p1, lerp(p0, p1, 0.5f), p0 }, 4.f * k, 1.2f * k, mark, 0.7f * markA, false);
            if (shine > 0.f) {
                cv.taper({ p1, lerp(p0, p1, 0.5f), p0 }, 5.f * k, 1.f * k, outline, 0.5f * shine, false);
                cv.taper({ p1, lerp(p0, p1, 0.5f), p0 }, 3.f * k, 0.5f * k, claw, shine);
            }
        }
        if (a >= 60.f && a < 400.f) {
            if (a < 120.f) cv.glow(c, 16.f * k, rgb(255, 180, 170), 0.5f * (1.f - (a - 60.f) / 60.f));
            burst(cv, Mat::Normal, mark, c, fx.seed + s * 5, a - 60.f, 3, 320.f, 0.07f, 1.f, 0.5f, feetB.y);
        }
    }
}

// Giga Impact: quem usa acumula energia violeta e dourada que gira e racha o chão, dispara como um meteoro e explode
// no alvo com cratera, ondas de choque e destroços
void fxMv_giga_impact(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color violet = rgb(150, 70, 230), gold = rgb(255, 210, 90), deep = rgb(50, 20, 80);
    const float charge = 450.f, dash = 150.f, hitT = charge + dash;
    if (t < charge + 50.f) {
        float u = clamp01(t / charge);
        float f = clamp01(1.f - (t - charge) / 50.f);
        cv.shade(feetA, sc.halfA * 1.1f, sc.halfA * 0.4f, deep, 0.45f * u * f);
        for (int i = 0; i < 5; ++i) {
            float ang = i / 5.f * 2.f * PI + 0.3f;
            PointF e(feetA.x + std::cos(ang) * (sc.halfA * 0.6f + 14.f * k * u), feetA.y + std::sin(ang) * (sc.halfA * 0.25f + 6.f * k * u));
            std::vector<PointF> path = jagged(feetA, e, fx.seed + i, 2.f * k, 3);
            cv.polyline(path, 2.6f * k, violet, 0.8f * u * f);
        }
        for (int i = 0; i < 10; ++i) {
            float ang = i / 10.f * 2.f * PI + t * 0.008f;
            float r = sc.halfA * (1.5f - 0.6f * u) + 4.f * k;
            float hgt = std::fmod(t / 350.f + i * 0.1f, 1.f);
            PointF p(sc.A.x + std::cos(ang) * r, sc.A.y + sc.halfA * 0.6f - hgt * sc.halfA * 1.8f + std::sin(ang) * r * 0.3f);
            cv.glow(p, 3.f * k, i % 2 ? gold : violet, 0.9f * u * f * bump(hgt));
        }
        cv.glow(sc.A, sc.halfA * (1.2f + 0.3f * u), violet, 0.5f * u * f);
        cv.glow(sc.A, sc.halfA * 0.6f, gold, 0.4f * u * f);
        cv.light(sc.A, violet, 2 + (int)(3 * u));
    }
    if (t >= charge && t < hitT + 180.f) {
        float head = easeIn(clamp01((t - charge) / dash));
        float fade = clamp01(1.f - (t - hitT) / 180.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        float w = std::max(sc.halfA, 12.f * k) * 1.9f;
        comet(cv, { front, lerp(sc.A, front, 0.75f), lerp(sc.A, front, 0.45f), sc.A }, w, deep, violet, gold, 0.9f * fade);
        for (int i = 0; i < 8; ++i) {
            float lane = srnd(fx.seed, i, 4) * w * 0.8f;
            float len = (0.3f + 0.4f * rnd(fx.seed, i, 5)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            cv.taper({ a, PointF(a.x - dir.x * len, a.y - dir.y * len) }, 3.f * k, 0.5f * k, gold, 0.8f * fade);
        }
        cv.light(front, violet, 4);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 750.f);
    float mf = clamp01((fx.duration - t) / 350.f);
    groundMark(cv, Mat::Ground, feetB, 22.f * k, 0.7f * mf, fx.seed + 2);
    cv.shade(feetB, 16.f * k, 6.f * k, rgb(40, 30, 25), 0.5f * mf * clamp01(a / 80.f));
    if (a < 120.f) {
        cv.glow(sc.B, 46.f * k, violet, 0.8f * (1.f - a / 120.f));
        cv.glow(sc.B, 20.f * k, gold, 0.9f * (1.f - a / 120.f));
        cv.glow(sc.B, 8.f * k, WHITE, 1.f - a / 120.f);
    }
    for (int i = 0; i < 3; ++i) {
        float u = clamp01(v * 1.5f - i * 0.2f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(feetB, (10.f + 50.f * easeOut(u)) * k, 4.f * k * (1.f - u) + 0.8f * k, i == 1 ? gold : violet, 0.8f * (1.f - u), 0.45f);
    }
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - (i % 3) * 25.f) / 800.f);
        if (u <= 0.f) continue;
        float ang = i / 10.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (8.f + 26.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (4.f + 12.f * easeOut(u)) * k - u * 10.f * k);
        cv.cloud(p, (7.f + 12.f * u) * k, i + u, i, rgb(180, 165, 150), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 6, a, 12, 700.f, 0.16f, 2.f, 0.65f, feetB.y);
    cv.sparks(sc.B, fx.seed + 8, 10, a, 500.f, 0.16f, gold, 0.5f);
    cv.light(sc.B, violet, (int)(7 * (1.f - v)));
}

// Glare: dois olhos amarelos de pupila em fenda se acendem acima de quem usa, um olhar fixo corre até o alvo e anéis
// pesados se fecham em volta dele, travando seus movimentos (lentidão)
void fxMv_glare(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color eye = rgb(255, 225, 60), outline = rgb(90, 60, 10), pupil = rgb(30, 20, 10), bindC = rgb(210, 200, 60);
    float open = easeOut(clamp01(t / 180.f)) * clamp01((fx.duration - t) / 250.f);
    float stare = clamp01((t - 420.f) / 120.f);
    PointF ec(sc.Atop.x, sc.Atop.y - 10.f * k);
    PointF eyes[2] = { PointF(ec.x - 7.f * k, ec.y), PointF(ec.x + 7.f * k, ec.y) };
    for (int i = 0; i < 2; ++i) {
        float tilt = i == 0 ? 0.25f : -0.25f;
        if (open <= 0.f) break;
        cv.glow(eyes[i], 9.f * k, eye, 0.4f * open);
        cv.disc(eyes[i], 6.f * k, 3.2f * k * open, tilt, outline, open);
        cv.disc(eyes[i], 5.f * k, 2.4f * k * open, tilt, eye, open);
        cv.disc(eyes[i], 0.9f * k, 2.2f * k * open, 0.f, pupil, open);
    }
    cv.light(ec, eye, 2);
    float g = t - 220.f;
    if (g >= 0.f && g < 360.f) {
        float head = clamp01(g / 140.f);
        float fade = clamp01(1.f - (g - 200.f) / 160.f);
        for (int i = 0; i < 2; ++i) {
            PointF e = lerp(eyes[i], sc.B, head);
            cv.line(eyes[i], e, 3.6f * k, outline, 0.3f * fade, false);
            cv.line(eyes[i], e, 2.5f * k, eye, 0.8f * fade * (0.7f + 0.3f * std::sin(t * 0.08f)));
            cv.glow(e, 5.f * k, eye, 0.8f * fade);
        }
    }
    float a = t - 360.f;
    if (a < 0.f) return;
    float bf = clamp01((fx.duration - t) / 250.f);
    if (a < 80.f) cv.glow(sc.B, 22.f * k, eye, 0.6f * (1.f - a / 80.f));
    cv.shade(sc.B, sc.halfB * 0.9f, sc.halfB * 1.1f, rgb(40, 40, 20), 0.2f * bf * stare);
    for (int i = 0; i < 3; ++i) {
        float u = std::fmod(a / 700.f + i / 3.f, 1.f);
        float r = (sc.halfB * 1.4f + 10.f * k) * (1.f - easeOut(u)) + sc.halfB * 0.5f;
        float y = feetB.y - u * sc.halfB * 0.4f;
        cv.ring(PointF(sc.B.x, y), r, 3.f * k, outline, 0.35f * bump(u) * bf, 0.4f, 0.f, 0.f, false);
        cv.ring(PointF(sc.B.x, y), r, 2.f * k, bindC, 0.8f * bump(u) * bf, 0.4f);
    }
    for (int i = 0; i < 4; ++i) {
        float ph = std::fmod(a / 260.f + rnd(fx.seed, i, 1), 1.f);
        if (ph > 0.4f) continue;
        PointF s(sc.B.x + srnd(fx.seed, i, 2) * sc.halfB * 0.8f, sc.B.y + srnd(fx.seed, i, 3) * sc.halfB * 0.8f);
        PointF e(s.x + srnd(fx.seed, i, 4) * 8.f * k, s.y + 6.f * k);
        drawLightning(cv, jagged(s, e, fx.seed + i + (uint32_t)(a / 80.f), 2.f * k, 3), bindC, 0.8f * bf, k * 0.8f);
    }
}

// Growth: brotos verdes sobem do chão em volta de quem usa e se enrolam, enquanto pulsos de aura verde-dourada fazem o
// corpo parecer crescer, com faíscas de vida subindo
void fxMv_growth(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color leaf = rgb(90, 200, 70), stemC = rgb(40, 120, 40), gold = rgb(240, 230, 110);
    float fade = clamp01((fx.duration - t) / 350.f);
    float grow = easeOut(clamp01(t / 600.f));
    cv.groundLight(feetA, sc.halfA * 1.4f, leaf, 0.4f * grow * fade);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + 0.3f;
        PointF base(feetA.x + std::cos(ang) * (sc.halfA * 0.9f + 4.f * k), feetA.y + std::sin(ang) * (sc.halfA * 0.35f + 2.f * k));
        float hgt = (14.f + 8.f * rnd(fx.seed, i, 1)) * k * grow;
        float curl = srnd(fx.seed, i, 2) < 0.f ? -1.f : 1.f;
        std::vector<PointF> pts;
        for (int j = 4; j >= 0; --j) {
            float u = j / 4.f;
            pts.emplace_back(base.x + curl * std::sin(u * 2.4f) * 4.f * k * u, base.y - hgt * u);
        }
        cv.taper(pts, 3.2f * k, 2.5f * k, stemC, 0.95f * fade, false);
        PointF tip = pts[0];
        float la = curl * 0.8f;
        cv.disc(PointF(tip.x + curl * 3.f * k, tip.y + 2.f * k), 4.f * k * grow, 2.f * k * grow, la, stemC, fade);
        cv.disc(PointF(tip.x + curl * 3.f * k, tip.y + 2.f * k), 3.2f * k * grow, 1.4f * k * grow, la, leaf, fade);
        cv.disc(PointF(tip.x - curl * 3.f * k, tip.y + 5.f * k), 3.4f * k * grow, 1.7f * k * grow, -la, stemC, fade);
        cv.disc(PointF(tip.x - curl * 3.f * k, tip.y + 5.f * k), 2.7f * k * grow, 1.2f * k * grow, -la, leaf, fade);
    }
    for (int i = 0; i < 3; ++i) {
        float u = std::fmod(t / 600.f + i / 3.f, 1.f);
        if (t < i * 200.f) continue;
        float r = sc.halfA * (0.7f + 0.8f * u);
        cv.ring(sc.A, r, 2.8f * k * (1.f - u) + 0.6f * k, i % 2 ? gold : leaf, 0.6f * (1.f - u) * fade, 1.2f);
    }
    float pulse = 0.5f + 0.5f * std::sin(t * 0.02f);
    cv.glow(sc.A, sc.halfA * (1.f + 0.3f * pulse * grow), leaf, 0.35f * fade);
    for (int i = 0; i < 10; ++i) {
        float u = std::fmod(t / 700.f + rnd(fx.seed, i, 3), 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 4) * sc.halfA * 1.1f, feetA.y - u * sc.halfA * 2.4f);
        cv.glow(p, 2.6f * k, i % 2 ? gold : leaf, 0.9f * bump(u) * fade);
    }
    cv.light(sc.A, leaf, 3);
}

// Guillotine: duas lâminas de pinça curvas e enormes se abrem acima e abaixo do alvo e fecham de uma vez como
// tesoura; clarão no corte, fio de luz atravessando e faíscas de aço
void fxMv_guillotine(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color steel = rgb(210, 216, 228), outline = rgb(45, 45, 60), edgeC = rgb(255, 255, 255), cut = rgb(255, 80, 70);
    const float closeT = 520.f;
    const float tilt = -0.25f;
    const float cs = std::cos(tilt), sn = std::sin(tilt);
    const float W = sc.halfB * 1.4f + 10.f * k;
    auto rot = [&](float x, float y) { return PointF(sc.B.x + x * cs - y * sn, sc.B.y + x * sn + y * cs); };
    float appear = clamp01(t / 150.f);
    float shut = t < 300.f ? 0.f : easeIn(clamp01((t - 300.f) / (closeT - 300.f)));
    float bf = clamp01(1.f - (t - closeT - 200.f) / 200.f);
    if (bf > 0.f) {
        for (int s = -1; s <= 1; s += 2) {
            float gap = (sc.halfB * 1.1f + 8.f * k) * (1.f - shut) * (0.7f + 0.3f * appear);
            float bow = 8.f * k;
            std::vector<PointF> back, edge;
            for (int j = 0; j <= 8; ++j) {
                float x = -W + 2.f * W * j / 8.f;
                float n = x / W;
                float shape = 1.f - n * n;
                float ye = s * (gap + 1.f * k + bow * 0.3f * shape);
                float yb = s * (gap + bow * shape + 4.f * k);
                edge.push_back(rot(x, ye));
                back.push_back(rot(x, yb));
            }
            float al = appear * bf;
            for (int j = 0; j <= 8; j += 2) {
                cv.line(back[j], edge[j], 5.f * k, outline, 0.6f * al, false);
                cv.line(back[j], edge[j], 3.5f * k, steel, al, false);
            }
            cv.polyline(back, 5.f * k, outline, 0.8f * al, false);
            cv.polyline(back, 3.f * k, steel, al, false);
            cv.polyline(edge, 4.f * k, outline, 0.7f * al, false);
            cv.polyline(edge, 2.5f * k, edgeC, al);
            float gl = std::fmod(t / 300.f, 1.f);
            cv.glow(edge[(int)(gl * 8.f)], 4.f * k, edgeC, 0.8f * al);
        }
    }
    float a = t - closeT;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    float cf = clamp01((fx.duration - t) / 300.f);
    if (a < 90.f) {
        cv.glow(sc.B, 30.f * k, edgeC, 0.8f * (1.f - a / 90.f));
        cv.glow(sc.B, 14.f * k, cut, 0.6f * (1.f - a / 90.f));
    }
    float sweep = easeOut(clamp01(a / 120.f));
    PointF c0 = rot(-W * 1.3f * sweep, 0.f), c1 = rot(W * 1.3f * sweep, 0.f);
    cv.line(c0, c1, 4.5f * k, cut, 0.6f * cf, false);
    cv.line(c0, c1, 2.5f * k, edgeC, 0.95f * cf);
    cv.sparks(rot(-W * 0.6f, 0.f), fx.seed + 1, 6, a, 400.f, 0.12f, rgb(255, 230, 170), 0.5f);
    cv.sparks(rot(W * 0.6f, 0.f), fx.seed + 2, 6, a, 400.f, 0.12f, rgb(255, 230, 170), 0.5f);
    cv.ring(sc.B, (8.f + 30.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, edgeC, 0.6f * (1.f - v), 0.35f);
    burst(cv, Mat::Steel, fx.color, sc.B, fx.seed + 5, a, 6, 420.f, 0.1f, 1.4f, 0.4f, feetB.y);
    cv.light(sc.B, edgeC, (int)(4 * (1.f - v)));
}

// Harden: a pele de quem usa vira metal — placas hexagonais cinza aparecem no corpo, uma faixa de brilho metálico
// passa em diagonal e estrelinhas de reflexo piscam no fim
void fxMv_harden(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color metal = rgb(170, 180, 195), dark = rgb(70, 78, 92), shine = rgb(240, 248, 255);
    float fade = clamp01((fx.duration - t) / 300.f);
    float on = easeOut(clamp01(t / 250.f));
    float rx = sc.halfA * 0.75f, ry = sc.halfA * 1.f;
    float shrink = 1.f + 0.6f * (1.f - on);
    cv.ring(sc.A, rx * shrink, 3.2f * k, dark, 0.5f * on * fade, ry / rx, 0.f, 0.f, false);
    cv.ring(sc.A, rx * shrink, 2.f * k, metal, 0.85f * on * fade, ry / rx);
    cv.shade(sc.A, rx, ry, metal, 0.22f * on * fade);
    for (int i = 0; i < 7; ++i) {
        float delay = i * 50.f;
        float u = clamp01((t - delay) / 160.f);
        if (u <= 0.f) continue;
        float hx = i == 0 ? 0.f : std::cos(i / 6.f * 2.f * PI) * rx * 0.55f;
        float hy = i == 0 ? 0.f : std::sin(i / 6.f * 2.f * PI) * ry * 0.55f;
        PointF c(sc.A.x + hx, sc.A.y + hy);
        float r = 5.5f * k * easeOut(u);
        std::vector<PointF> hex;
        for (int j = 0; j <= 6; ++j) {
            float ang = j / 6.f * 2.f * PI + PI / 6.f;
            hex.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
        }
        float al = fade * (0.5f + 0.5f * (1.f - u * 0.3f));
        cv.polyline(hex, 3.f * k, dark, 0.55f * al, false);
        cv.polyline(hex, 1.8f * k, shine, 0.7f * al);
    }
    float s = clamp01((t - 280.f) / 380.f);
    if (s > 0.f && s < 1.f) {
        float off = (-1.2f + 2.4f * s) * rx;
        PointF c(sc.A.x + off, sc.A.y + off * 0.3f);
        float half = std::sqrt(std::max(0.f, 1.f - (off / (rx * 1.25f)) * (off / (rx * 1.25f)))) * ry;
        PointF p0(c.x + half * 0.45f, c.y - half), p1(c.x - half * 0.45f, c.y + half);
        cv.line(p0, p1, 6.f * k, shine, 0.55f * bump(s));
        cv.line(p0, p1, 2.5f * k, WHITE, 0.8f * bump(s));
    }
    for (int i = 0; i < 4; ++i) {
        float st = 600.f + i * 90.f;
        float u = clamp01((t - st) / 260.f);
        if (u <= 0.f || u >= 1.f) continue;
        PointF p(sc.A.x + srnd(fx.seed, i, 1) * rx * 0.8f, sc.A.y + srnd(fx.seed, i, 2) * ry * 0.8f);
        float r = 7.f * k * bump(u);
        float rr = u * 0.8f;
        for (int j = 0; j < 2; ++j) {
            float an = rr + j * PI * 0.5f;
            PointF e0(p.x + std::cos(an) * r, p.y + std::sin(an) * r), e1(p.x - std::cos(an) * r, p.y - std::sin(an) * r);
            cv.line(e0, e1, 3.2f * k, dark, 0.35f * bump(u), false);
            cv.line(e0, e1, 2.5f * k, shine, bump(u));
        }
        cv.glow(p, 3.5f * k, WHITE, bump(u));
    }
    cv.shade(feetA, rx, rx * 0.3f, rgb(30, 34, 42), 0.2f * on * fade);
    cv.light(sc.A, metal, 2);
}
