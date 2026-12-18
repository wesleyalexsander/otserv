// Sky Attack: quem usa junta luz dourada e vento em volta, dispara como um cometa de luz com asas de vento e explode no alvo soltando penas
void fxMv_sky_attack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetB(B.x, B.y + sc.halfB);
    const float charge = 420.f, dash = 160.f;
    const Color gold = rgb(255, 210, 110), sky = rgb(120, 180, 255);

    // carga: brilho crescente e correntes de vento sendo puxadas para quem usa
    if (t < charge + 80.f) {
        float u = clamp01(t / charge);
        float f = clamp01(1.f - (t - charge) / 80.f);
        cv.glow(A, (10.f + 16.f * u) * k, gold, (0.3f + 0.45f * u) * f);
        cv.glow(A, (4.f + 5.f * u) * k, WHITE, (0.5f + 0.5f * u) * f);
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(t / 320.f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float r0 = (34.f - 26.f * ph) * k;
            PointF p(A.x + std::cos(ang) * r0, A.y + std::sin(ang) * r0 * 0.7f);
            PointF q(A.x + std::cos(ang) * (r0 + 9.f * k), A.y + std::sin(ang) * (r0 + 9.f * k) * 0.7f);
            cv.taper({ p, q }, 2.8f * k, 0.6f * k, sky, 0.85f * bump(ph) * u * f);
        }
        cv.light(A, gold, (int)(2 + 4 * u));
    }

    // investida de luz
    float a = t - charge;
    if (a >= 0.f && a < dash + 160.f) {
        float head = easeIn(clamp01(a / dash));
        float fade = clamp01(1.f - (a - dash) / 160.f);
        PointF p = lerp(A, B, head);
        comet(cv, { p, lerp(A, p, 0.7f), lerp(A, p, 0.35f), A }, 24.f * k, sky, gold, WHITE, fade);
        for (int s = -1; s <= 1; s += 2) {
            PointF w1(p.x - dir.x * 5.f * k + perp.x * s * 4.f * k, p.y - dir.y * 5.f * k + perp.y * s * 4.f * k);
            PointF w2(p.x - dir.x * 24.f * k + perp.x * s * 18.f * k, p.y - dir.y * 24.f * k + perp.y * s * 18.f * k);
            cv.taper({ w1, w2 }, 7.f * k, 1.f * k, gold, 0.85f * fade);
            cv.taper({ w1, w2 }, 3.f * k, 0.5f * k, WHITE, 0.8f * fade);
        }
        cv.glow(p, 15.f * k, gold, 0.6f * fade);
        cv.glow(p, 5.f * k, WHITE, fade);
        cv.light(p, gold, 4);
    }

    // impacto
    float h = a - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 600.f);
        if (h < 90.f) {
            cv.glow(B, 34.f * k, gold, 0.8f * (1.f - h / 90.f));
            cv.glow(B, 12.f * k, WHITE, 1.f - h / 90.f);
        }
        cv.ring(B, (6.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, gold, 0.85f * (1.f - v), 0.6f);
        cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.6f * k, sky, 0.6f * (1.f - v), 0.45f);
        burst(cv, Mat::Flying, fx.color, B, fx.seed + 3, h, 10, 560.f, 0.13f, 2.f, 0.5f, feetB.y);
        // penas caindo e balançando
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - 30.f) / 720.f);
            if (u <= 0.f) continue;
            float sway = std::sin(h * 0.012f + i * 1.7f);
            PointF p(B.x + srnd(fx.seed, i, 5) * 30.f * k * easeOut(u) + sway * 4.f * k,
                     B.y - 14.f * k * easeOut(std::min(1.f, u * 2.f)) + u * u * 34.f * k + srnd(fx.seed, i, 6) * 6.f * k);
            float alpha = 0.95f * (1.f - u);
            cv.disc(p, 4.6f * k, 1.9f * k, sway * 0.6f + 0.4f, rgb(160, 130, 80), alpha * 0.8f);
            cv.disc(p, 4.f * k, 1.4f * k, sway * 0.6f + 0.4f, rgb(255, 245, 220), alpha);
        }
        cv.light(B, gold, (int)(5 * (1.f - v)));
    }
}

// Sky Drop: um redemoinho de vento ergue o alvo (sombra no chão encolhe), depois um risco de queda despenca e levanta poeira
void fxMv_sky_drop(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float lift = 600.f;
    const float topY = B.y - 46.f * k;
    const Color wind = rgb(170, 205, 245), dust = rgb(196, 182, 160);

    if (t < lift) {
        float u = clamp01(t / lift);
        // sombra que encolhe enquanto o alvo sobe
        cv.shade(feetB, (16.f - 8.f * u) * k, (6.f - 3.f * u) * k, rgb(20, 20, 30), 0.45f);
        // redemoinho subindo
        for (int i = 0; i < 14; ++i) {
            float ph = std::fmod(t / 420.f + i / 14.f, 1.f);
            float ang = t * 0.012f + i * 2.4f;
            float r0 = (14.f - 6.f * ph) * k;
            float y = feetB.y - ph * (feetB.y - topY);
            PointF p(B.x + std::cos(ang) * r0, y + std::sin(ang) * r0 * 0.35f);
            PointF q(B.x + std::cos(ang + 0.7f) * r0, y + std::sin(ang + 0.7f) * r0 * 0.35f);
            cv.taper({ q, p }, 3.f * k, 0.6f * k, rgb(90, 120, 170), 0.35f * bump(ph), false);
            cv.taper({ q, p }, 2.6f * k, 0.5f * k, wind, 0.8f * bump(ph));
        }
        // marca do alvo no alto
        PointF up(B.x, lerp(B, PointF(B.x, topY), easeOut(u)).y);
        cv.glow(up, 10.f * k, wind, 0.4f * u);
    }
    float a = t - lift;
    if (a >= 0.f) {
        float fall = 140.f;
        if (a < fall + 120.f) {
            float u = easeIn(clamp01(a / fall));
            float fade = clamp01(1.f - (a - fall) / 120.f);
            PointF p(B.x, topY + (feetB.y - 4.f * k - topY) * u);
            PointF tail(B.x, std::max(topY - 10.f * k, p.y - 50.f * k));
            cv.taper({ p, tail }, 14.f * k, 3.f * k, rgb(80, 110, 160), 0.4f * fade, false);
            cv.taper({ p, tail }, 9.f * k, 2.f * k, wind, 0.9f * fade);
            for (int s = -1; s <= 1; s += 2)
                cv.line(PointF(B.x + s * 12.f * k, p.y - 6.f * k), PointF(B.x + s * 12.f * k, p.y - 30.f * k), 2.5f * k, WHITE, 0.6f * fade);
        }
        float h = a - fall;
        if (h >= 0.f) {
            float v = clamp01(h / 620.f);
            if (h < 70.f) cv.glow(feetB, 26.f * k, WHITE, 0.7f * (1.f - h / 70.f));
            cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(120, 110, 95), 0.7f * (1.f - v), 0.45f, 0.f, 0.f, false);
            groundMark(cv, Mat::Ground, feetB, 16.f * k, 0.6f * clamp01((fx.duration - t) / 300.f), fx.seed);
            for (int i = 0; i < 10; ++i) {
                float u = clamp01((h - (i % 3) * 25.f) / 640.f);
                if (u <= 0.f) continue;
                float ang = i / 10.f * 2.f * PI;
                PointF p(feetB.x + std::cos(ang) * (6.f + 22.f * easeOut(u)) * k,
                         feetB.y + std::sin(ang) * (3.f + 9.f * easeOut(u)) * k - u * 10.f * k);
                cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, dust, 0.6f * bump(std::min(1.f, u * 1.3f)), false);
            }
            burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7, h, 7, 520.f, 0.1f, 1.8f, 0.65f, feetB.y);
        }
    }
}

// Astonish: um vulto roxo com olhos brancos salta de quem usa e surge na cara do alvo, inflando com espinhos de susto em volta
void fxMv_astonish(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color dark = rgb(45, 20, 70), purple = rgb(160, 95, 230);
    const float lunge = 170.f;

    if (t < lunge) {
        float u = easeIn(clamp01(t / lunge));
        PointF p = lerp(A, B, u * 0.8f);
        for (int i = 0; i < 4; ++i) {
            PointF q = lerp(A, p, 1.f - i * 0.2f);
            cv.cloud(q, (10.f - i * 1.8f) * k, t * 0.02f + i, i, dark, 0.6f - i * 0.12f, false);
        }
        cv.glow(p, 11.f * k, purple, 0.5f);
        for (int s = -1; s <= 1; s += 2)
            cv.disc(PointF(p.x + s * 3.2f * k, p.y - 2.f * k), 1.6f * k, 2.4f * k, 0.f, rgb(235, 225, 255), 0.95f, true);
    }
    float a = t - lunge;
    if (a >= 0.f) {
        float v = clamp01(a / 480.f);
        PointF face(B.x - dir.x * sc.halfB * 0.3f, B.y - sc.halfB * 0.25f);
        cv.cloud(face, (11.f + 12.f * easeOut(v)) * k, a * 0.004f, 0, dark, 0.75f * (1.f - v), false);
        cv.cloud(face, (8.f + 9.f * easeOut(v)) * k, -a * 0.005f, 1, purple, 0.5f * (1.f - v), true);
        float eye = clamp01(1.f - a / 260.f);
        for (int s = -1; s <= 1; s += 2)
            cv.disc(PointF(face.x + s * 4.5f * k, face.y - 2.f * k), 2.f * k, 3.2f * k, 0.f, rgb(240, 230, 255), eye, true);
        if (a < 80.f) {
            cv.glow(face, 28.f * k, purple, 0.8f * (1.f - a / 80.f));
            cv.glow(face, 9.f * k, WHITE, 1.f - a / 80.f);
        }
        for (int i = 0; i < 9; ++i) {
            float ang = -PI * 0.5f + (i - 4) * 0.34f + srnd(fx.seed, i, 3) * 0.08f;
            float r0 = sc.halfB * 0.8f + (5.f + 10.f * easeOut(v)) * k;
            PointF c0(B.x, B.y - sc.halfB * 0.2f);
            PointF p0(c0.x + std::cos(ang) * r0, c0.y + std::sin(ang) * r0);
            PointF p1(c0.x + std::cos(ang) * (r0 + 9.f * k), c0.y + std::sin(ang) * (r0 + 9.f * k));
            float al = 1.f - v;
            cv.line(p0, p1, 4.2f * k, dark, 0.6f * al, false);
            cv.line(p0, p1, 2.8f * k, purple, al);
            cv.line(p0, p1, 1.1f * k, WHITE, 0.8f * al);
        }
        cv.light(face, purple, (int)(3 * (1.f - v)));
    }
}

// Confuse Ray: um orbe que troca de cor entre roxo e amarelo viaja em espiral até o alvo e fica girando em volta da cabeça dele, deixando faíscas
void fxMv_confuse_ray(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = std::max(380.f, L / k * 2.6f);
    const PointF head(B.x, B.y - sc.halfB * 0.8f);
    auto orbColor = [&](float ms) { return mix(rgb(170, 90, 255), rgb(255, 230, 90), 0.5f + 0.5f * std::sin(ms * 0.02f)); };
    auto at = [&](float ms) {
        float u = clamp01(ms / travel);
        PointF p = lerp(A, head, u);
        float w = std::sin(u * 5.f * PI) * 10.f * k * (1.f - u * 0.5f);
        return PointF(p.x + perp.x * w, p.y + perp.y * w - std::sin(u * PI) * 10.f * k);
    };
    if (t < 120.f) cv.glow(A, 14.f * k, rgb(170, 90, 255), 0.6f * (1.f - t / 120.f));
    if (t < travel) {
        PointF p = at(t);
        Color c = orbColor(t);
        cv.taper(trailPath(at, t, 14.f, 10), 9.f * k, 1.f * k, c, 0.7f);
        cv.glow(p, 13.f * k, c, 0.75f);
        cv.disc(p, 5.f * k, 5.f * k, 0.f, c, 0.95f, true);
        cv.glow(p, 3.f * k, WHITE, 1.f);
        cv.light(p, c, 3);
        return;
    }
    float a = t - travel;
    float rem = std::max(1.f, (float)fx.duration - travel);
    float v = clamp01(a / rem);
    float fade = clamp01((rem - a) / 260.f);
    if (a < 80.f) cv.glow(head, 22.f * k, rgb(220, 160, 255), 0.7f * (1.f - a / 80.f));
    // orbes girando em volta da cabeça (tontura)
    for (int i = 0; i < 3; ++i) {
        float ang = a * 0.011f + i * 2.f * PI / 3.f;
        float r0 = (12.f + 3.f * std::sin(a * 0.01f)) * k;
        PointF p(head.x + std::cos(ang) * r0, head.y - 6.f * k + std::sin(ang) * r0 * 0.4f);
        Color c = orbColor(a + i * 90.f);
        std::vector<PointF> tr;
        for (int j = 0; j < 6; ++j) {
            float aa = ang - j * 0.18f;
            tr.emplace_back(head.x + std::cos(aa) * r0, head.y - 6.f * k + std::sin(aa) * r0 * 0.4f);
        }
        cv.taper(tr, 6.f * k, 1.f * k, c, 0.7f * fade);
        cv.glow(p, 8.f * k, c, 0.7f * fade);
        cv.disc(p, 3.4f * k, 3.4f * k, 0.f, c, 0.9f * fade, true);
        cv.glow(p, 2.f * k, WHITE, fade);
    }
    cv.ring(PointF(head.x, head.y - 6.f * k), 12.f * k, 2.5f * k, rgb(180, 120, 255), 0.25f * fade * (0.6f + 0.4f * std::sin(a * 0.02f)), 0.4f);
    cv.sparks(head, fx.seed + 11, 6, std::fmod(a, 500.f), 420.f, 0.06f, rgb(255, 220, 120), 0.6f);
    cv.light(head, rgb(190, 120, 255), (int)(3 * fade * (1.f - v * 0.5f)));
}

// Hex: um círculo de maldição roxo com estrela e runas gira sob o alvo, fumaça escura sobe e pulsos magenta apertam o alvo
void fxMv_hex(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color magenta = rgb(210, 70, 220), dark = rgb(40, 15, 55);
    float in = clamp01(t / 300.f);
    float fade = clamp01(((float)fx.duration - t) / 350.f);
    float al = in * fade;
    float R = 20.f * k * easeOut(in);
    float rot = t * 0.002f;
    // base escura e círculo
    cv.shade(feetB, R * 1.2f, R * 0.55f, dark, 0.45f * al);
    cv.ring(feetB, R, 4.f * k, dark, 0.5f * al, 0.5f, 0.f, 0.f, false);
    cv.ring(feetB, R, 2.5f * k, magenta, 0.9f * al, 0.5f);
    cv.ring(feetB, R * 0.78f, 1.8f * k, rgb(150, 60, 200), 0.7f * al, 0.5f);
    // estrela de 5 pontas
    std::vector<PointF> star;
    for (int i = 0; i <= 5; ++i) {
        float ang = rot + i * 4.f * PI / 5.f - PI * 0.5f;
        star.emplace_back(feetB.x + std::cos(ang) * R * 0.78f, feetB.y + std::sin(ang) * R * 0.78f * 0.5f);
    }
    cv.polyline(star, 2.5f * k, magenta, 0.75f * al);
    // runas na borda
    for (int i = 0; i < 8; ++i) {
        float ang = -rot * 1.5f + i * PI / 4.f;
        PointF c(feetB.x + std::cos(ang) * R * 0.9f, feetB.y + std::sin(ang) * R * 0.9f * 0.5f);
        float s = 2.2f * k;
        cv.line(PointF(c.x - s, c.y - s * 0.6f), PointF(c.x + s, c.y + s * 0.6f), 2.5f * k, rgb(240, 150, 255), 0.8f * al);
        cv.line(PointF(c.x, c.y - s * 0.8f), PointF(c.x, c.y + s * 0.8f), 2.5f * k, rgb(240, 150, 255), 0.8f * al);
    }
    // fumaça escura subindo pelo alvo
    for (int i = 0; i < 8; ++i) {
        float ph = std::fmod(t / 700.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(feetB.x + srnd(fx.seed, i, 2) * R * 0.7f + std::sin(t * 0.006f + i) * 3.f * k,
                 feetB.y - ph * (sc.halfB * 2.2f + 14.f * k));
        cv.cloud(p, (4.f + 6.f * ph) * k, ph * 2.f + i, i, dark, 0.5f * bump(ph) * al, false);
        cv.cloud(p, (3.f + 4.f * ph) * k, ph * 2.f - i, i + 1, magenta, 0.3f * bump(ph) * al, true);
    }
    // pulsos que apertam o alvo
    for (int p = 0; p < 3; ++p) {
        float a = t - 350.f - p * 220.f;
        if (a < 0.f || a > 380.f) continue;
        float u = a / 380.f;
        cv.ring(B, (sc.halfB + 22.f * k) * (1.f - easeOut(u)) + 4.f * k, 3.f * k, magenta, 0.85f * bump(u), 0.8f);
        if (u > 0.85f) cv.glow(B, 16.f * k, magenta, 0.6f);
    }
    cv.groundLight(feetB, R * 1.1f, magenta, 0.35f * al);
    cv.light(feetB, magenta, (int)(4 * al));
}

// Night Shade: os olhos de quem usa brilham vermelhos, uma onda de escuridão vai até o alvo e o envolve numa névoa negra com lampejos vermelhos
void fxMv_night_shade(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color red = rgb(255, 40, 50), black = rgb(15, 8, 22);
    const float glare = 280.f, travel = std::max(220.f, L / k * 1.6f);

    if (t < glare + 120.f) {
        float u = clamp01(t / glare);
        float f = clamp01(1.f - (t - glare) / 120.f);
        PointF eyes(A.x + dir.x * 3.f * k, (A.y + sc.Atop.y) * 0.5f);
        for (int s = -1; s <= 1; s += 2) {
            PointF e(eyes.x + perp.x * s * 3.5f * k, eyes.y + perp.y * s * 1.5f * k);
            cv.glow(e, 6.f * k * u, red, 0.9f * f);
            cv.line(PointF(e.x - 2.5f * k, e.y), PointF(e.x + 2.5f * k, e.y), 2.5f * k, rgb(255, 200, 200), f * u);
        }
        cv.shade(A, (12.f + 8.f * u) * k, (12.f + 8.f * u) * k, black, 0.4f * u * f);
        cv.light(eyes, red, 2);
    }
    float a = t - glare;
    if (a >= 0.f && a < travel + 200.f) {
        float u = clamp01(a / travel);
        float f = clamp01(1.f - (a - travel) / 200.f);
        for (int i = 0; i < 5; ++i) {
            float uu = clamp01(u - i * 0.08f);
            PointF p = lerp(A, B, uu);
            float w = (12.f + 4.f * i) * k;
            std::vector<PointF> arc;
            float base = std::atan2(dir.y, dir.x);
            for (int j = 0; j <= 8; ++j) {
                float ang = base - 1.f + 2.f * j / 8.f;
                arc.emplace_back(p.x + std::cos(ang) * w * 0.5f, p.y + std::sin(ang) * w);
            }
            cv.polyline(arc, 4.f * k, black, (0.7f - i * 0.12f) * f, false);
            cv.polyline(arc, 1.6f * k, red, (0.5f - i * 0.08f) * f);
        }
    }
    float h = a - travel;
    if (h >= 0.f) {
        float rem = std::max(1.f, (float)fx.duration - glare - travel);
        float v = clamp01(h / rem);
        float al = clamp01(h / 120.f) * clamp01((rem - h) / 280.f);
        for (int i = 0; i < 9; ++i) {
            float ang = i / 9.f * 2.f * PI + h * 0.002f;
            float rr = (sc.halfB * 0.6f + 6.f * k) * (1.f - 0.3f * v);
            PointF p(B.x + std::cos(ang) * rr, B.y + std::sin(ang) * rr * 0.8f);
            cv.cloud(p, (9.f + 3.f * rnd(fx.seed, i, 1)) * k, ang + h * 0.003f, i, black, 0.6f * al, false);
        }
        cv.shade(B, sc.halfB + 8.f * k, sc.halfB + 8.f * k, black, 0.55f * al);
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(h / 260.f + rnd(fx.seed, i, 4), 1.f);
            PointF p(B.x + srnd(fx.seed, i, 5) * sc.halfB * 0.7f, B.y + srnd(fx.seed, i, 6) * sc.halfB * 0.6f);
            cv.glow(p, 5.f * k, red, 0.9f * bump(ph) * al);
            cv.line(PointF(p.x - 4.f * k * bump(ph), p.y), PointF(p.x + 4.f * k * bump(ph), p.y), 2.5f * k, rgb(255, 120, 120), bump(ph) * al);
        }
        cv.light(B, red, (int)(2 * al));
    }
}

// Ominous Wind: rajada fantasmagórica roxa em cone, com fiapos curvos e nuvens sombrias girando para frente e folhas escuras levadas
void fxMv_ominous_wind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF O = sc.from, E = sc.end;
    const PointF d(E.x - O.x, E.y - O.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float spread = std::max(1.f, (float)fx.size) * sc.S;
    const Color purple = rgb(150, 90, 220), dark = rgb(50, 25, 75);
    float fade = clamp01(((float)fx.duration - t) / 300.f);
    auto pos = [&](float u, float lane) {
        float w = (0.25f + 0.75f * u) * spread * 0.5f * lane;
        return PointF(O.x + dir.x * L * u + perp.x * w, O.y + dir.y * L * u + perp.y * w);
    };
    // nuvens sombrias
    for (int i = 0; i < 10; ++i) {
        float ph = std::fmod(t / 900.f + rnd(fx.seed, i, 1), 1.f);
        if (t < ph * 900.f) continue;
        float lane = srnd(fx.seed, i, 2);
        PointF p = pos(ph, lane);
        cv.cloud(p, (7.f + 12.f * ph) * k, t * 0.003f + i, i, dark, 0.4f * bump(ph) * fade, false);
        cv.cloud(p, (5.f + 9.f * ph) * k, -t * 0.004f + i, i + 1, purple, 0.35f * bump(ph) * fade, true);
    }
    // fiapos curvos de vento
    for (int i = 0; i < 12; ++i) {
        float ph = std::fmod(t / 620.f + rnd(fx.seed, i, 3), 1.f);
        if (t < ph * 620.f) continue;
        float lane = srnd(fx.seed, i, 4);
        float curl = srnd(fx.seed, i, 5) > 0.f ? 1.f : -1.f;
        std::vector<PointF> pts;
        for (int j = 0; j < 7; ++j) {
            float u = std::max(0.f, ph - j * 0.035f);
            PointF p = pos(u, lane);
            float c = std::sin(j * 0.6f + t * 0.01f) * 5.f * k * curl;
            pts.emplace_back(p.x + perp.x * c, p.y + perp.y * c);
        }
        cv.taper(pts, 4.f * k, 0.6f * k, dark, 0.45f * bump(ph) * fade, false);
        cv.taper(pts, 2.8f * k, 0.4f * k, rgb(200, 150, 255), 0.85f * bump(ph) * fade);
    }
    // folhas escuras levadas pelo vento
    for (int i = 0; i < 6; ++i) {
        float ph = std::fmod(t / 800.f + rnd(fx.seed, i, 6), 1.f);
        if (t < ph * 800.f) continue;
        PointF p = pos(ph, srnd(fx.seed, i, 7));
        float spin = t * 0.015f + i;
        cv.disc(p, 3.f * k, 1.4f * k, spin, rgb(70, 40, 90), 0.85f * bump(ph) * fade);
    }
    cv.groundLight(lerp(O, E, 0.5f), L * 0.45f, purple, 0.2f * fade * clamp01(t / 200.f));
    cv.light(lerp(O, E, 0.5f), purple, (int)(3 * fade));
}

// Phantom Force: quem usa some num portal escuro, um rasgo sombrio se abre atrás do alvo e um golpe roxo sai dele atingindo em cheio
void fxMv_phantom_force(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color purple = rgb(150, 80, 230), dark = rgb(25, 10, 40);
    const float vanish = 420.f, open = 260.f;

    // portal em quem usa: abre e engole
    if (t < vanish + 150.f) {
        float u = clamp01(t / vanish);
        float f = clamp01(1.f - (t - vanish) / 150.f);
        float r0 = 16.f * k * bump(clamp01(u * 0.9f + 0.1f));
        cv.shade(feetA, r0 * 1.2f, r0 * 0.5f, dark, 0.75f * f);
        cv.ring(feetA, r0, 3.f * k, purple, 0.9f * f, 0.45f, 0.08f, t * 0.02f);
        for (int i = 0; i < 6; ++i) {
            float ph = std::fmod(t / 300.f + i / 6.f, 1.f);
            PointF p(feetA.x + srnd(fx.seed, i, 1) * r0 * 0.7f, feetA.y - (1.f - ph) * 26.f * k);
            cv.taper({ p, PointF(p.x, p.y - 8.f * k) }, 2.8f * k, 0.5f * k, purple, 0.8f * bump(ph) * f);
        }
        cv.shade(A, 14.f * k, sc.halfA + 4.f * k, dark, 0.5f * u * f);
    }
    // rasgo atrás do alvo
    PointF behind(B.x + dir.x * (sc.halfB * 0.6f + 8.f * k), B.y + dir.y * (sc.halfB * 0.4f + 4.f * k) - 4.f * k);
    float a = t - vanish;
    if (a >= 0.f) {
        float rem = std::max(1.f, (float)fx.duration - vanish);
        float o = easeOut(clamp01(a / open));
        float f = clamp01((rem - a) / 260.f);
        float hgt = 22.f * k * o;
        cv.disc(behind, 4.f * k * o + 0.2f, hgt, 0.f, dark, 0.9f * f);
        cv.disc(behind, 2.f * k * o + 0.2f, hgt * 0.9f, 0.f, purple, 0.8f * f, true);
        cv.glow(behind, hgt, purple, 0.35f * f);
        float h = a - open;
        if (h >= 0.f) {
            float strike = 110.f;
            float u = easeIn(clamp01(h / strike));
            PointF p = lerp(behind, B, u);
            if (h < strike + 120.f) {
                float ff = clamp01(1.f - (h - strike) / 120.f);
                comet(cv, { p, lerp(behind, p, 0.5f), behind }, 20.f * k, dark, purple, rgb(230, 200, 255), ff, false);
                cv.glow(p, 10.f * k, purple, 0.7f * ff);
            }
            float g = h - strike;
            if (g >= 0.f) {
                float v = clamp01(g / 500.f);
                if (g < 80.f) {
                    cv.glow(B, 30.f * k, purple, 0.8f * (1.f - g / 80.f));
                    cv.glow(B, 10.f * k, WHITE, 1.f - g / 80.f);
                }
                cv.ring(B, (6.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, purple, 0.85f * (1.f - v), 0.6f);
                burst(cv, Mat::Ghost, fx.color, B, fx.seed + 9, g, 9, 520.f, 0.11f, 1.8f, 0.4f, B.y + sc.halfB);
                for (int i = 0; i < 6; ++i) {
                    float uu = clamp01(g / 600.f);
                    PointF c(B.x + srnd(fx.seed, i, 3) * 14.f * k * easeOut(uu), B.y - uu * 18.f * k + srnd(fx.seed, i, 4) * 6.f * k);
                    cv.cloud(c, (5.f + 8.f * uu) * k, uu + i, i, dark, 0.45f * (1.f - uu), false);
                }
                cv.light(B, purple, (int)(4 * (1.f - v)));
            }
        }
    }
}

// Poltergeist: objetos sombrios (pedrinhas, caixas, pratos) giram em volta do alvo envoltos em aura roxa e depois se jogam todos contra ele
void fxMv_poltergeist(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color purple = rgb(160, 90, 240), dark = rgb(30, 15, 45);
    const float orbit = 700.f, slam = 130.f;
    const int N = 7;
    float in = clamp01(t / 250.f);

    for (int i = 0; i < N; ++i) {
        float base = i * 2.f * PI / N + rnd(fx.seed, i, 1);
        float ang = base + t * 0.006f;
        float R = (sc.halfB + 18.f * k) * (1.f + 0.1f * std::sin(t * 0.01f + i));
        float lift = 8.f * k * std::sin(t * 0.008f + i * 1.3f);
        PointF orb(B.x + std::cos(ang) * R, B.y - 4.f * k + std::sin(ang) * R * 0.45f + lift);
        float a = t - orbit - i * 25.f;
        PointF p = orb;
        float al = in;
        if (a >= 0.f) {
            float u = easeIn(clamp01(a / slam));
            p = lerp(orb, B, u);
            al = a < slam ? 1.f : 0.f;
            if (a < slam) cv.taper({ p, lerp(orb, p, 0.3f) }, 8.f * k, 1.f * k, purple, 0.6f);
        }
        if (al <= 0.f) continue;
        float spin = t * 0.01f * (i % 2 ? 1.f : -1.f) + i;
        cv.glow(p, 9.f * k, purple, 0.45f * al);
        int kind = i % 3;
        if (kind == 0) {
            cv.disc(p, 5.f * k, 5.f * k, spin, dark, 0.95f * al);
            cv.disc(p, 3.8f * k, 3.8f * k, spin, rgb(120, 110, 130), 0.95f * al);
        } else if (kind == 1) {
            float s = 4.f * k;
            PointF c1(p.x + std::cos(spin) * s, p.y + std::sin(spin) * s), c2(p.x - std::cos(spin) * s, p.y - std::sin(spin) * s);
            cv.line(c1, c2, 8.5f * k, dark, 0.95f * al, false);
            cv.line(c1, c2, 6.f * k, rgb(150, 110, 80), 0.95f * al, false);
        } else {
            cv.disc(p, 6.f * k, 2.4f * k, spin * 0.3f, dark, 0.95f * al);
            cv.disc(p, 5.f * k, 1.6f * k, spin * 0.3f, rgb(200, 200, 215), 0.95f * al);
        }
    }
    cv.shade(feetB, (sc.halfB + 14.f * k) * in, (sc.halfB * 0.4f + 6.f * k) * in, dark, 0.3f * in * clamp01(((float)fx.duration - t) / 300.f));
    float h = t - orbit - slam;
    if (h >= 0.f) {
        float v = clamp01(h / 550.f);
        if (h < 90.f) {
            cv.glow(B, 34.f * k, purple, 0.85f * (1.f - h / 90.f));
            cv.glow(B, 12.f * k, WHITE, 1.f - h / 90.f);
        }
        cv.ring(B, (8.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, purple, 0.85f * (1.f - v), 0.65f);
        burst(cv, Mat::Rock, fx.color, B, fx.seed + 5, h, 10, 600.f, 0.12f, 1.8f, 0.5f, feetB.y);
        burst(cv, Mat::Ghost, fx.color, B, fx.seed + 6, h, 8, 500.f, 0.09f, 1.6f, 0.4f, feetB.y);
        cv.light(B, purple, (int)(5 * (1.f - v)));
    }
}

// Rage Fist: um punho de energia fantasma com aura vermelho-roxa pulsando de raiva avança e explode no alvo em três ondas de choque
void fxMv_rage_fist(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color rage = rgb(230, 50, 80), purple = rgb(140, 70, 220), dark = rgb(35, 12, 40);
    const float wind = 260.f, punch = 120.f;
    const float ang = std::atan2(dir.y, dir.x);

    auto fist = [&](const PointF& p, float al, float pulse) {
        cv.glow(p, (14.f + 4.f * pulse) * k, rage, 0.5f * al);
        for (int i = 0; i < 5; ++i) {
            PointF f(p.x - dir.x * 2.f * k + perp.x * (i - 2) * 2.4f * k + dir.x * std::cos((i - 2) * 0.5f) * 3.f * k,
                     p.y - dir.y * 2.f * k + perp.y * (i - 2) * 2.4f * k + dir.y * std::cos((i - 2) * 0.5f) * 3.f * k);
            if (i == 0) f = PointF(p.x - dir.x * 3.f * k + perp.x * -5.f * k, p.y - dir.y * 3.f * k + perp.y * -5.f * k);
            cv.disc(f, 2.f * k, 2.f * k, 0.f, dark, 0.9f * al);
        }
        cv.disc(p, 7.f * k, 6.f * k, ang, dark, 0.9f * al);
        cv.disc(p, 6.f * k, 5.f * k, ang, purple, 0.85f * al, true);
        cv.disc(PointF(p.x + dir.x * 2.f * k, p.y + dir.y * 2.f * k), 3.f * k, 4.f * k, ang, rgb(255, 150, 170), 0.7f * al, true);
        for (int i = 0; i < 5; ++i) {
            float ph = std::fmod(t / 260.f + i / 5.f, 1.f);
            PointF b(p.x + srnd(fx.seed, i, 2) * 6.f * k, p.y - ph * 14.f * k);
            cv.flame(b, 3.f * k * (1.f - ph), 6.f * k, srnd(fx.seed, i, 3) * 0.3f, rage, 0.8f * al * (1.f - ph));
        }
    };
    if (t < wind) {
        float u = clamp01(t / wind);
        PointF p(A.x - dir.x * 6.f * k * u + perp.x * 4.f * k, A.y - dir.y * 6.f * k * u + perp.y * 4.f * k);
        fist(p, clamp01(t / 100.f), 0.5f + 0.5f * std::sin(t * 0.04f));
        cv.shade(A, 16.f * k, 16.f * k, rage, 0.15f * u);
        cv.light(p, rage, 2);
    } else if (t < wind + punch) {
        float u = easeIn(clamp01((t - wind) / punch));
        PointF s(A.x - dir.x * 6.f * k + perp.x * 4.f * k, A.y - dir.y * 6.f * k + perp.y * 4.f * k);
        PointF p = lerp(s, B, u * 0.85f);
        cv.taper({ p, lerp(s, p, 0.4f), s }, 14.f * k, 2.f * k, rage, 0.6f);
        fist(p, 1.f, 1.f);
        cv.light(p, rage, 3);
    }
    float h = t - wind - punch;
    if (h >= 0.f) {
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (h < 90.f) {
            cv.glow(hit, 30.f * k, rage, 0.85f * (1.f - h / 90.f));
            cv.glow(hit, 10.f * k, WHITE, 1.f - h / 90.f);
        }
        for (int w = 0; w < 3; ++w) {
            float a = h - w * 90.f;
            if (a < 0.f) continue;
            float v = clamp01(a / 380.f);
            Color c = w % 2 ? purple : rage;
            cv.ring(hit, (5.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, c, 0.9f * (1.f - v), 0.6f);
        }
        burst(cv, Mat::Ghost, fx.color, hit, fx.seed + 4, h, 9, 450.f, 0.12f, 1.8f, 0.4f, B.y + sc.halfB);
        cv.sparks(hit, fx.seed + 8, 7, h, 380.f, 0.13f, rage, 0.5f);
        cv.light(hit, rage, (int)(5 * (1.f - clamp01(h / 500.f))));
    }
}

// Shadow Bone: um osso sombrio envolto em chamas roxas é girado num arco largo e acerta o alvo, soltando lascas e fumaça escura
void fxMv_shadow_bone(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color purple = rgb(150, 80, 230), boneC = rgb(225, 215, 235), dark = rgb(30, 15, 45);
    const float swing = 360.f;
    const float base = std::atan2(dir.y, dir.x);
    const PointF pivot = lerp(A, B, 0.35f);
    const float len = std::max(22.f * k, L * 0.75f);

    auto bone = [&](float ang, float al) {
        PointF c(pivot.x + std::cos(ang) * len * 0.6f, pivot.y + std::sin(ang) * len * 0.6f);
        PointF e(std::cos(ang) * 9.f * k, std::sin(ang) * 9.f * k);
        PointF n(-e.y * 0.35f, e.x * 0.35f);
        PointF a0(c.x - e.x, c.y - e.y), a1(c.x + e.x, c.y + e.y);
        cv.glow(c, 18.f * k, purple, 0.45f * al);
        for (int i = 0; i < 4; ++i) {
            float ph = std::fmod(t / 240.f + i / 4.f, 1.f);
            PointF f = lerp(a0, a1, rnd(fx.seed, i, 2));
            cv.flame(PointF(f.x, f.y - ph * 8.f * k), 3.f * k * (1.f - ph * 0.6f), 7.f * k, 0.f, purple, 0.75f * al * (1.f - ph));
        }
        cv.line(a0, a1, 6.f * k, dark, 0.9f * al, false);
        cv.line(a0, a1, 4.f * k, boneC, 0.95f * al, false);
        for (int s = -1; s <= 1; s += 2) {
            PointF tip = s < 0 ? a0 : a1;
            for (int j = -1; j <= 1; j += 2) {
                PointF kn(tip.x + n.x * j, tip.y + n.y * j);
                cv.disc(kn, 3.4f * k, 3.4f * k, 0.f, dark, 0.9f * al);
                cv.disc(kn, 2.6f * k, 2.6f * k, 0.f, boneC, 0.95f * al);
            }
        }
    };
    float u = clamp01(t / swing);
    float ang = base - 1.6f + 1.6f * easeIn(u);
    if (t < swing + 120.f) {
        float al = clamp01(t / 80.f) * clamp01(1.f - (t - swing) / 120.f);
        std::vector<PointF> arc;
        for (int j = 0; j < 8; ++j) {
            float aa = ang - j * 0.12f;
            arc.emplace_back(pivot.x + std::cos(aa) * len * 0.75f, pivot.y + std::sin(aa) * len * 0.75f);
        }
        cv.taper(arc, 10.f * k, 1.f * k, purple, 0.6f * al * u);
        bone(ang, al);
        cv.light(pivot, purple, 2);
    }
    float h = t - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 550.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (h < 80.f) {
            cv.glow(hit, 28.f * k, purple, 0.85f * (1.f - h / 80.f));
            cv.glow(hit, 9.f * k, WHITE, 1.f - h / 80.f);
        }
        cv.ring(hit, (5.f + 26.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, purple, 0.85f * (1.f - v), 0.6f);
        for (int i = 0; i < 6; ++i) {
            float a = rnd(fx.seed, i, 5) * 2.f * PI;
            float sp = (14.f + 14.f * rnd(fx.seed, i, 6)) * k;
            PointF p(hit.x + std::cos(a) * sp * easeOut(v), hit.y + std::sin(a) * sp * easeOut(v) * 0.7f + v * v * 18.f * k);
            cv.disc(p, 2.4f * k, 1.2f * k, a + h * 0.01f, boneC, 0.9f * (1.f - v));
        }
        for (int i = 0; i < 5; ++i) {
            PointF c(hit.x + srnd(fx.seed, i, 7) * 10.f * k, hit.y - v * 16.f * k);
            cv.cloud(c, (5.f + 8.f * v) * k, i + v, i, dark, 0.45f * (1.f - v), false);
        }
        cv.light(hit, purple, (int)(4 * (1.f - v)));
    }
}

// Shadow Claw: garras escuras crescem na frente de quem usa e rasgam três cortes curvos roxos no alvo, que ficam brilhando e se desfazem em fumaça
void fxMv_shadow_claw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const Color purple = rgb(160, 80, 240), dark = rgb(25, 10, 40);
    const float grow = 200.f;
    if (t < grow + 60.f) {
        float u = clamp01(t / grow);
        float f = clamp01(1.f - (t - grow) / 60.f);
        PointF hand(A.x + dir.x * 8.f * k, A.y + dir.y * 8.f * k);
        cv.glow(hand, 12.f * k, purple, 0.5f * u * f);
        for (int i = -1; i <= 1; ++i) {
            float aa = std::atan2(dir.y, dir.x) + i * 0.35f;
            PointF tip(hand.x + std::cos(aa) * 12.f * k * u, hand.y + std::sin(aa) * 12.f * k * u);
            cv.taper({ tip, hand }, 1.f * k, 4.f * k, dark, 0.9f * f, false);
            cv.taper({ tip, hand }, 0.6f * k, 2.5f * k, purple, 0.8f * f);
        }
    }
    float a = t - grow;
    if (a < 0.f) return;
    for (int c = 0; c < 3; ++c) {
        float s = a - c * 50.f;
        if (s < 0.f) continue;
        float draw = easeOut(clamp01(s / 110.f));
        float fade = clamp01(1.f - (s - 150.f) / 380.f);
        float off = (c - 1) * 8.f * k;
        PointF p0(B.x - 16.f * k + off, B.y - sc.halfB * 0.7f - 8.f * k);
        PointF p1(B.x + 12.f * k + off, B.y + sc.halfB * 0.6f + 4.f * k);
        std::vector<PointF> pts;
        int n = 8;
        for (int j = n; j >= 0; --j) {
            float u = draw * j / n;
            PointF p = lerp(p0, p1, u);
            p.x += std::sin(u * PI) * 6.f * k;
            pts.push_back(p);
        }
        cv.taper(pts, 7.f * k, 1.f * k, dark, 0.75f * fade, false);
        cv.taper(pts, 4.5f * k, 0.6f * k, purple, 0.95f * fade);
        cv.taper(pts, 1.6f * k, 0.3f * k, rgb(240, 210, 255), 0.9f * fade);
        if (s < 120.f) cv.glow(pts[0], 8.f * k, purple, 0.8f);
    }
    float v = clamp01(a / 600.f);
    if (a < 90.f) cv.glow(B, 26.f * k, purple, 0.6f * (1.f - a / 90.f));
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((a - 150.f) / 450.f);
        if (u <= 0.f) continue;
        PointF c(B.x + srnd(fx.seed, i, 2) * 12.f * k, B.y + srnd(fx.seed, i, 3) * sc.halfB * 0.5f - u * 12.f * k);
        cv.cloud(c, (4.f + 7.f * u) * k, u + i, i, dark, 0.45f * bump(u), false);
    }
    cv.light(B, purple, (int)(4 * (1.f - v)));
}

// Shadow Punch: uma poça de sombra desliza pelo chão de quem usa até o alvo e dela salta um punho escuro em gancho de baixo para cima
void fxMv_shadow_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.6f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color purple = rgb(150, 80, 230), dark = rgb(20, 8, 32);
    const float slide = 320.f, rise = 130.f;
    float fadeAll = clamp01(((float)fx.duration - t) / 250.f);
    float u = easeOut(clamp01(t / slide));
    PointF pool = lerp(feetA, feetB, u);
    // rastro de sombra no chão
    cv.taper({ pool, lerp(feetA, pool, 0.5f), feetA }, 14.f * k, 4.f * k, dark, 0.55f * fadeAll, false);
    cv.shade(pool, 14.f * k, 5.5f * k, dark, 0.8f * fadeAll);
    cv.ring(pool, 12.f * k, 2.5f * k, purple, 0.55f * fadeAll, 0.42f, 0.06f, t * 0.02f);
    float a = t - slide;
    if (a >= 0.f) {
        float r = easeOut(clamp01(a / rise));
        float f = clamp01(1.f - (a - rise) / 260.f);
        PointF fist(feetB.x - 4.f * k, feetB.y - r * (sc.halfB * 1.6f + 6.f * k));
        cv.taper({ fist, PointF(feetB.x - 4.f * k, feetB.y) }, 12.f * k, 8.f * k, dark, 0.85f * f, false);
        cv.glow(fist, 13.f * k, purple, 0.55f * f);
        cv.disc(fist, 8.f * k, 7.f * k, 0.f, dark, 0.95f * f);
        for (int i = 0; i < 4; ++i)
            cv.disc(PointF(fist.x - 4.5f * k + i * 3.f * k, fist.y - 5.f * k), 2.f * k, 2.4f * k, 0.f, dark, 0.95f * f);
        cv.disc(PointF(fist.x, fist.y - 2.f * k), 4.5f * k, 3.f * k, 0.f, purple, 0.6f * f, true);
        float h = a - rise;
        if (h >= 0.f) {
            float v = clamp01(h / 450.f);
            if (h < 80.f) {
                cv.glow(B, 28.f * k, purple, 0.8f * (1.f - h / 80.f));
                cv.glow(B, 9.f * k, WHITE, 1.f - h / 80.f);
            }
            cv.ring(B, (5.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, purple, 0.85f * (1.f - v), 0.8f);
            burst(cv, Mat::Ghost, fx.color, B, fx.seed + 3, h, 8, 450.f, 0.11f, 1.7f, 0.7f, feetB.y);
            cv.light(B, purple, (int)(4 * (1.f - v)));
        }
    }
}

// Shadow Sneak: a sombra de quem usa se estica rasteira pelo chão até o alvo e espinhos de sombra brotam do chão sob ele
void fxMv_shadow_sneak(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    const Color dark = rgb(18, 8, 28), purple = rgb(140, 70, 210);
    const float stretch = 220.f;
    float fadeAll = clamp01(((float)fx.duration - t) / 300.f);
    float u = easeIn(clamp01(t / stretch));
    PointF headP = lerp(feetA, feetB, u);
    std::vector<PointF> pts;
    for (int j = 0; j <= 6; ++j) {
        PointF p = lerp(headP, feetA, j / 6.f);
        float w = std::sin(j * 1.3f + t * 0.03f) * 2.f * k;
        pts.emplace_back(p.x + perp.x * w, p.y + perp.y * w);
    }
    cv.taper(pts, 12.f * k, 10.f * k, dark, 0.7f * fadeAll, false);
    cv.taper(pts, 4.f * k, 2.f * k, purple, 0.4f * fadeAll);
    cv.shade(feetA, 10.f * k, 4.f * k, dark, 0.5f * fadeAll);
    float a = t - stretch;
    if (a >= 0.f) {
        cv.shade(feetB, 18.f * k, 7.f * k, dark, 0.75f * fadeAll);
        for (int i = 0; i < 7; ++i) {
            float s = a - i * 30.f;
            if (s < 0.f) continue;
            float g = easeOut(clamp01(s / 110.f));
            float f = clamp01(1.f - (s - 220.f) / 300.f);
            float ang = i / 7.f * 2.f * PI;
            PointF root(feetB.x + std::cos(ang) * 10.f * k, feetB.y + std::sin(ang) * 4.f * k);
            float hgt = (14.f + 10.f * rnd(fx.seed, i, 2)) * k * g;
            PointF tip(root.x + std::cos(ang) * 3.f * k, root.y - hgt);
            cv.taper({ tip, root }, 1.f * k, 6.f * k, dark, 0.95f * f, false);
            cv.taper({ tip, root }, 0.6f * k, 2.6f * k, purple, 0.7f * f);
        }
        if (a < 80.f) cv.glow(B, 24.f * k, purple, 0.7f * (1.f - a / 80.f));
        float v = clamp01(a / 500.f);
        cv.ring(feetB, (8.f + 22.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.6f * k, purple, 0.7f * (1.f - v), 0.42f);
        cv.light(feetB, purple, (int)(3 * (1.f - v)));
    }
}

// Bullet Seed: rajada rápida de sementes marrom-esverdeadas cuspidas uma atrás da outra, cada uma estoura no alvo em lascas verdes
void fxMv_bullet_seed(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const float travel = std::max(90.f, L / k * 0.9f);
    const PointF mouth(A.x + dir.x * 6.f * k, A.y + dir.y * 6.f * k - 3.f * k);
    const Color seedC = rgb(150, 120, 50), green = rgb(110, 200, 70);
    for (int s = 0; s < 9; ++s) {
        float a = t - s * 65.f;
        if (a < 0.f) continue;
        if (a < 40.f) cv.glow(mouth, 7.f * k, green, 0.6f * (1.f - a / 40.f));
        PointF target(B.x + srnd(fx.seed, s, 1) * sc.halfB * 0.5f, B.y + srnd(fx.seed, s, 2) * sc.halfB * 0.5f);
        if (a < travel) {
            PointF p = lerp(mouth, target, a / travel);
            PointF tail(p.x - dir.x * 12.f * k, p.y - dir.y * 12.f * k);
            cv.taper({ p, tail }, 4.f * k, 0.5f * k, rgb(200, 255, 160), 0.6f);
            cv.disc(p, 3.6f * k, 2.4f * k, ang, rgb(70, 50, 20), 0.95f);
            cv.disc(p, 2.9f * k, 1.8f * k, ang, seedC, 1.f);
            cv.disc(PointF(p.x - perp.x * 0.6f * k, p.y - perp.y * 0.6f * k - 0.6f * k), 1.f * k, 0.6f * k, ang, rgb(230, 210, 140), 0.9f);
            continue;
        }
        float h = a - travel;
        if (h > 420.f) continue;
        float v = h / 420.f;
        if (h < 50.f) cv.glow(target, 10.f * k, green, 0.75f * (1.f - h / 50.f));
        cv.ring(target, (3.f + 9.f * easeOut(v)) * k, 2.5f * k * (1.f - v), green, 0.8f * (1.f - v), 0.8f);
        burst(cv, Mat::Grass, fx.color, target, fx.seed + s * 13u, h, 4, 360.f, 0.09f, 1.2f, 0.5f, B.y + sc.halfB);
        for (int j = 0; j < 3; ++j) {
            float aa = rnd(fx.seed, s * 7 + j, 3) * 2.f * PI;
            PointF p(target.x + std::cos(aa) * 10.f * k * easeOut(v), target.y + std::sin(aa) * 8.f * k * easeOut(v) + v * v * 10.f * k);
            cv.disc(p, 1.6f * k, 1.f * k, aa, seedC, 0.9f * (1.f - v));
        }
    }
}

// Cotton Guard: bolas de algodão macias brotam em volta de quem usa, giram e se juntam numa casca fofa que pulsa e protege
void fxMv_cotton_guard(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color cotton = rgb(252, 250, 245), edge = rgb(150, 170, 120), green = rgb(140, 210, 110);
    float in = clamp01(t / 500.f);
    float fade = clamp01(((float)fx.duration - t) / 400.f);
    const int N = 12;
    for (int i = 0; i < N; ++i) {
        float delay = i * 30.f;
        float g = easeOut(clamp01((t - delay) / 300.f));
        if (g <= 0.f) continue;
        float ang = i * 2.f * PI / N + t * 0.0025f * (1.f - in * 0.7f);
        float R0 = (sc.halfA + 26.f * k) * (1.f - 0.45f * in);
        float h = std::sin(i * 2.1f) * sc.halfA * 0.8f;
        PointF p(A.x + std::cos(ang) * R0, A.y + h + std::sin(ang) * R0 * 0.35f);
        float r = (5.f + 2.f * rnd(fx.seed, i, 1)) * k * g * (1.f + 0.06f * std::sin(t * 0.01f + i));
        cv.cloud(p, r * 1.15f, i * 0.7f, i, edge, 0.55f * fade, false);
        cv.cloud(p, r, i * 0.7f + 0.3f, i, cotton, 0.95f * fade, false);
        cv.glow(PointF(p.x - r * 0.3f, p.y - r * 0.3f), r * 0.5f, WHITE, 0.4f * fade);
    }
    // casca fofa pulsando
    float shell = clamp01((t - 450.f) / 300.f);
    if (shell > 0.f) {
        float pulse = 1.f + 0.05f * std::sin(t * 0.012f);
        float R = (sc.halfA + 10.f * k) * pulse;
        cv.ring(A, R, 7.f * k, edge, 0.35f * shell * fade, 1.f, 0.05f, t * 0.003f, false);
        cv.ring(A, R, 5.f * k, cotton, 0.7f * shell * fade, 1.f, 0.05f, t * 0.003f, false);
        cv.glow(A, R, green, 0.18f * shell * fade);
    }
    // fiapos subindo
    for (int i = 0; i < 6; ++i) {
        float ph = std::fmod(t / 900.f + rnd(fx.seed, i, 3), 1.f);
        PointF p(A.x + srnd(fx.seed, i, 4) * 20.f * k + std::sin(t * 0.004f + i) * 4.f * k, feetA.y - ph * (sc.halfA * 2.f + 20.f * k));
        cv.disc(p, 2.2f * k, 2.2f * k, 0.f, edge, 0.6f * bump(ph) * fade);
        cv.disc(p, 1.7f * k, 1.7f * k, 0.f, cotton, 0.9f * bump(ph) * fade);
    }
    cv.groundLight(feetA, 24.f * k, green, 0.25f * in * fade);
}

// Frenzy Plant: raízes gigantes rompem o chão em sequência de quem usa até o alvo e um bolo de raízes grossas explode sob ele, chicoteando
void fxMv_frenzy_plant(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(feetB.x - feetA.x, feetB.y - feetA.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color bark = rgb(95, 65, 35), barkD = rgb(50, 32, 18), leaf = rgb(90, 180, 60);
    float fadeAll = clamp01(((float)fx.duration - t) / 400.f);
    const float crawl = std::max(400.f, L / k * 2.2f);

    auto root = [&](const PointF& base, float hgt, float wid, float lean, float g, float al, int id) {
        if (g <= 0.f || al <= 0.f) return;
        std::vector<PointF> pts;
        for (int j = 6; j >= 0; --j) {
            float u = j / 6.f * g;
            float sway = std::sin(u * 3.f + t * 0.006f + id) * 4.f * k * u;
            pts.emplace_back(base.x + lean * hgt * u * u + sway, base.y - hgt * u);
        }
        cv.taper(pts, wid * 0.25f, wid * 1.15f, barkD, al, false);
        cv.taper(pts, wid * 0.18f, wid * 0.85f, bark, al, false);
        cv.taper(pts, wid * 0.06f, wid * 0.25f, rgb(150, 110, 60), 0.6f * al, false);
        PointF tip = pts[0];
        cv.disc(PointF(tip.x + 3.f * k, tip.y + 2.f * k), 3.f * k, 1.6f * k, 0.6f, leaf, 0.9f * al);
    };
    // raízes rompendo pelo caminho
    for (int i = 0; i < 6; ++i) {
        float u = (i + 0.5f) / 6.f * 0.85f;
        float s = t - u * crawl;
        if (s < 0.f) continue;
        float g = easeOut(clamp01(s / 200.f)) * (1.f - 0.4f * clamp01((s - 400.f) / 400.f));
        float side = (i % 2 ? 1.f : -1.f) * (6.f + 6.f * rnd(fx.seed, i, 1)) * k;
        PointF base(feetA.x + d.x * u + perp.x * side, feetA.y + d.y * u + perp.y * side);
        groundMark(cv, Mat::Ground, base, 9.f * k, 0.6f * fadeAll * clamp01(s / 100.f), fx.seed + i);
        root(base, (16.f + 8.f * rnd(fx.seed, i, 2)) * k, 7.f * k, srnd(fx.seed, i, 3) * 0.4f, g, fadeAll, i);
        if (s < 300.f) burst(cv, Mat::Ground, fx.color, base, fx.seed + i * 7u, s, 3, 300.f, 0.08f, 1.3f, 0.7f, base.y);
    }
    // explosão de raízes sob o alvo
    float a = t - crawl;
    if (a >= 0.f) {
        float v = clamp01(a / 700.f);
        if (a < 100.f) cv.glow(feetB, 30.f * k, leaf, 0.6f * (1.f - a / 100.f));
        groundMark(cv, Mat::Ground, feetB, 22.f * k, 0.8f * fadeAll, fx.seed + 50);
        cv.ring(feetB, (10.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, barkD, 0.6f * (1.f - v), 0.45f, 0.f, 0.f, false);
        for (int i = 0; i < 7; ++i) {
            float s = a - i * 35.f;
            float g = easeOut(clamp01(s / 180.f));
            float ang = i / 7.f * 2.f * PI;
            PointF base(feetB.x + std::cos(ang) * 12.f * k, feetB.y + std::sin(ang) * 5.f * k);
            float whip = std::sin(a * 0.012f + i) * 0.35f;
            root(base, (34.f + 14.f * rnd(fx.seed, i, 4)) * k, 10.f * k, std::cos(ang) * 0.5f + whip, g, fadeAll, i + 10);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 60, a, 10, 620.f, 0.12f, 2.f, 0.6f, feetB.y);
        burst(cv, Mat::Grass, fx.color, PointF(feetB.x, feetB.y - 20.f * k), fx.seed + 61, a, 8, 700.f, 0.08f, 1.6f, 0.5f, feetB.y);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((a - (i % 3) * 30.f) / 800.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (10.f + 24.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (4.f + 10.f * easeOut(u)) * k - u * 10.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(170, 150, 120), 0.5f * bump(u), false);
        }
    }
}

// Giga Drain: o alvo é envolto por um brilho verde forte, correntes de esferas de vida voam até quem usa, que se enche de luz verde subindo
void fxMv_giga_drain(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color green = rgb(90, 230, 90), lime = rgb(200, 255, 130);
    float fade = clamp01(((float)fx.duration - t) / 300.f);
    float in = clamp01(t / 250.f);
    // alvo sugado: aura e anel que encolhe
    float tg = in * clamp01(((float)fx.duration - 300.f - t) / 300.f);
    cv.glow(B, sc.halfB + 12.f * k, green, 0.45f * tg);
    for (int r = 0; r < 2; ++r) {
        float ph = std::fmod(t / 500.f + r * 0.5f, 1.f);
        cv.ring(B, (sc.halfB + 18.f * k) * (1.f - ph) + 3.f * k, 2.5f * k, green, 0.8f * bump(ph) * tg, 0.7f);
    }
    groundMark(cv, Mat::Grass, feetB, 14.f * k, 0.5f * tg, fx.seed);
    drainFlow(cv, fx, t, A, B, green, 200.f, (float)fx.duration - 600.f);
    // quem usa se enche: luz verde subindo
    float h = clamp01((t - 500.f) / 300.f) * fade;
    cv.glow(A, sc.halfA + 10.f * k, green, 0.4f * h);
    cv.groundLight(feetA, 20.f * k, green, 0.4f * h);
    for (int i = 0; i < 8; ++i) {
        float ph = std::fmod(t / 650.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(A.x + srnd(fx.seed, i, 2) * 14.f * k, feetA.y - ph * (sc.halfA * 2.f + 16.f * k));
        cv.taper({ p, PointF(p.x, p.y + 7.f * k) }, 3.f * k, 0.6f * k, lime, 0.9f * bump(ph) * h);
        cv.glow(p, 2.5f * k, WHITE, 0.8f * bump(ph) * h);
    }
    cv.light(A, green, (int)(3 * h));
    cv.light(B, green, (int)(2 * tg));
}

// Grass Knot: tufos de capim brotam sob os pés do alvo e se trançam num laço apertado que o derruba, levantando poeira
void fxMv_grass_knot(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color grass = rgb(80, 170, 50), grassD = rgb(35, 90, 25), lightG = rgb(160, 230, 100);
    float fade = clamp01(((float)fx.duration - t) / 300.f);
    float grow = easeOut(clamp01(t / 300.f));
    groundMark(cv, Mat::Grass, feetB, 16.f * k, 0.6f * fade * grow, fx.seed);
    // tufos de capim
    for (int i = 0; i < 12; ++i) {
        float ang = i / 12.f * 2.f * PI;
        PointF base(feetB.x + std::cos(ang) * (8.f + 4.f * rnd(fx.seed, i, 1)) * k, feetB.y + std::sin(ang) * 4.f * k);
        float hgt = (10.f + 6.f * rnd(fx.seed, i, 2)) * k * grow;
        float lean = srnd(fx.seed, i, 3) * 4.f * k + std::sin(t * 0.008f + i) * 1.5f * k;
        PointF tip(base.x + lean, base.y - hgt);
        cv.taper({ tip, base }, 0.6f * k, 3.4f * k, grassD, 0.9f * fade, false);
        cv.taper({ tip, base }, 0.4f * k, 2.4f * k, grass, 0.95f * fade, false);
    }
    // laço trançando
    float tie = clamp01((t - 280.f) / 300.f);
    if (tie > 0.f) {
        float tight = 1.f - 0.35f * easeOut(tie);
        PointF c(feetB.x, feetB.y - 4.f * k);
        float R = 12.f * k * tight;
        int segs = (int)(24 * tie) + 2;
        for (int strand = 0; strand < 2; ++strand) {
            std::vector<PointF> pts;
            for (int j = 0; j < segs; ++j) {
                float a = j / 24.f * 2.f * PI + strand * PI;
                float w = std::sin(a * 3.f + strand * PI) * 1.8f * k;
                pts.emplace_back(c.x + std::cos(a) * (R + w), c.y + std::sin(a) * (R + w) * 0.45f);
            }
            cv.polyline(pts, 4.f * k, grassD, 0.9f * fade, false);
            cv.polyline(pts, 2.6f * k, strand ? lightG : grass, 0.95f * fade, false);
        }
        // nó: as duas pontas sobem e se cruzam
        if (tie > 0.6f) {
            float n = clamp01((tie - 0.6f) / 0.4f);
            PointF kn(c.x + R, c.y);
            cv.disc(kn, 3.f * k, 2.4f * k, 0.f, grassD, 0.95f * fade * n);
            cv.disc(kn, 2.2f * k, 1.8f * k, 0.f, grass, fade * n);
            cv.taper({ PointF(kn.x + 7.f * k * n, kn.y - 6.f * k * n), kn }, 0.6f * k, 2.8f * k, grass, fade * n, false);
            cv.taper({ PointF(kn.x + 8.f * k * n, kn.y + 3.f * k * n), kn }, 0.6f * k, 2.8f * k, grass, fade * n, false);
        }
    }
    // tropeço: poeira e tranco
    float a = t - 600.f;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        if (a < 70.f) cv.glow(feetB, 18.f * k, lightG, 0.5f * (1.f - a / 70.f));
        for (int i = 0; i < 7; ++i) {
            float u = clamp01((a - (i % 2) * 30.f) / 480.f);
            float ang = i / 7.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (8.f + 16.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 6.f * easeOut(u)) * k - u * 6.f * k);
            cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(190, 175, 150), 0.55f * bump(u), false);
        }
        burst(cv, Mat::Grass, fx.color, PointF(feetB.x, feetB.y - 4.f * k), fx.seed + 9, a, 6, 450.f, 0.08f, 1.3f, 0.6f, feetB.y);
        cv.light(feetB, grass, (int)(2 * (1.f - v)));
    }
}

// Grass Pledge: colunas de capim e folhas brotam do chão em fila de quem usa até o alvo e uma coluna grande de folhas em redemoinho sobe nele
void fxMv_grass_pledge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const Color green = rgb(80, 200, 70), dark = rgb(30, 100, 30), lightG = rgb(190, 255, 140);
    float fadeAll = clamp01(((float)fx.duration - t) / 350.f);
    const float step = 90.f;
    auto pillar = [&](const PointF& base, float s, float hgt, float rad, int id) {
        if (s < 0.f) return;
        float g = easeOut(clamp01(s / 180.f));
        float f = clamp01(1.f - (s - 320.f) / 300.f) * fadeAll;
        if (f <= 0.f) return;
        cv.groundLight(base, rad * 1.4f, green, 0.4f * f);
        cv.shade(base, rad * 1.1f, rad * 0.45f, dark, 0.4f * f);
        for (int j = 0; j < 7; ++j) {
            float ang = j / 7.f * 2.f * PI + s * 0.004f;
            PointF b(base.x + std::cos(ang) * rad * 0.6f, base.y + std::sin(ang) * rad * 0.25f);
            PointF tip(b.x + std::cos(ang) * 3.f * k, b.y - hgt * g * (0.75f + 0.25f * rnd(fx.seed, id * 7 + j, 1)));
            cv.taper({ tip, b }, 0.8f * k, 4.f * k, dark, 0.85f * f, false);
            cv.taper({ tip, b }, 0.5f * k, 2.8f * k, green, 0.95f * f);
        }
        for (int j = 0; j < 6; ++j) {
            float ph = std::fmod(s / 500.f + j / 6.f, 1.f);
            float ang = s * 0.012f + j * 1.05f;
            PointF p(base.x + std::cos(ang) * rad * 0.7f, base.y - ph * hgt * g * 1.1f + std::sin(ang) * rad * 0.25f);
            cv.disc(p, 3.2f * k, 1.5f * k, ang, dark, 0.8f * bump(ph) * f);
            cv.disc(p, 2.6f * k, 1.1f * k, ang, lightG, 0.9f * bump(ph) * f);
        }
    };
    for (int i = 0; i < 4; ++i) {
        float u = (i + 1) / 5.f;
        pillar(lerp(feetA, feetB, u), t - i * step, 22.f * k, 8.f * k, i);
    }
    float a = t - 4.f * step;
    pillar(feetB, a, 46.f * k, 16.f * k, 9);
    if (a >= 0.f) {
        float v = clamp01(a / 600.f);
        if (a < 90.f) cv.glow(B, 28.f * k, green, 0.7f * (1.f - a / 90.f));
        cv.ring(feetB, (10.f + 28.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, green, 0.8f * (1.f - v), 0.45f);
        burst(cv, Mat::Grass, fx.color, B, fx.seed + 4, a, 10, 700.f, 0.1f, 1.8f, 0.6f, feetB.y);
        groundMark(cv, Mat::Grass, feetB, 18.f * k, 0.6f * fadeAll, fx.seed);
        cv.light(B, green, (int)(4 * (1.f - v)));
    }
}

// Grass Whistle: quem usa toca uma folha e ondas sonoras verdes suaves com notinhas flutuantes vão até o alvo, que fica envolto em pontinhos sonolentos
void fxMv_grass_whistle(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const Color green = rgb(100, 210, 90), dark = rgb(30, 90, 35), mint = rgb(190, 255, 180);
    float fade = clamp01(((float)fx.duration - t) / 300.f);
    PointF mouth(A.x + dir.x * 6.f * k, (A.y + sc.Atop.y) * 0.5f);
    // folha na boca
    float lf = clamp01(t / 150.f) * clamp01(((float)fx.duration - 400.f - t) / 200.f);
    cv.disc(mouth, 5.f * k, 2.4f * k, base + 0.3f, dark, 0.95f * lf);
    cv.disc(mouth, 4.2f * k, 1.8f * k, base + 0.3f, green, lf);
    cv.line(PointF(mouth.x - std::cos(base + 0.3f) * 4.f * k, mouth.y - std::sin(base + 0.3f) * 4.f * k),
            PointF(mouth.x + std::cos(base + 0.3f) * 4.f * k, mouth.y + std::sin(base + 0.3f) * 4.f * k), 1.f * k, mint, 0.8f * lf);
    // ondas sonoras em arco
    const float travel = std::max(500.f, L / k * 3.f);
    for (int w = 0; w < 6; ++w) {
        float a = t - w * 140.f;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        PointF c = lerp(mouth, B, u);
        float r0 = (6.f + 10.f * u) * k;
        std::vector<PointF> arc;
        for (int j = 0; j <= 8; ++j) {
            float aa = base - 0.9f + 1.8f * j / 8.f;
            arc.emplace_back(c.x + std::cos(aa) * r0 * 0.5f, c.y + std::sin(aa) * r0);
        }
        float al = bump(u) * 0.9f + 0.1f;
        cv.polyline(arc, 4.f * k, dark, 0.4f * al, false);
        cv.polyline(arc, 2.6f * k, green, 0.85f * al);
    }
    // notinhas flutuando pelo caminho
    for (int i = 0; i < 5; ++i) {
        float ph = std::fmod(t / 900.f + rnd(fx.seed, i, 1), 1.f);
        if (t < ph * 900.f || t > (float)fx.duration - 300.f + ph * 300.f) continue;
        PointF p = lerp(mouth, B, ph);
        p.x += perp.x * srnd(fx.seed, i, 2) * 12.f * k;
        p.y += perp.y * srnd(fx.seed, i, 2) * 12.f * k - std::sin(ph * PI * 2.f + i) * 6.f * k;
        float al = bump(ph) * fade;
        PointF top(p.x + 2.f * k, p.y - 8.f * k);
        cv.line(PointF(p.x + 2.f * k, p.y), top, 2.5f * k, dark, al, false);
        cv.line(top, PointF(top.x + 3.5f * k, top.y + 2.f * k), 2.5f * k, dark, al, false);
        cv.disc(p, 2.8f * k, 2.f * k, -0.4f, dark, al);
        cv.disc(p, 2.f * k, 1.4f * k, -0.4f, mint, al);
    }
    // alvo envolto em pontinhos sonolentos
    float s = clamp01((t - travel * 0.8f) / 300.f) * fade;
    if (s > 0.f) {
        for (int i = 0; i < 8; ++i) {
            float ang = t * 0.003f + i * PI / 4.f;
            float rr = sc.halfB + 6.f * k + std::sin(t * 0.005f + i) * 3.f * k;
            PointF p(B.x + std::cos(ang) * rr, B.y - 4.f * k + std::sin(ang) * rr * 0.4f);
            cv.glow(p, 4.f * k, green, 0.7f * s);
            cv.glow(p, 1.6f * k, mint, 0.9f * s);
        }
        cv.glow(B, sc.halfB + 8.f * k, green, 0.25f * s);
        cv.light(B, green, (int)(2 * s));
    }
}

// Grassy Glide: quem usa desliza num rastro de grama que brota pelo chão até o alvo, acertando com uma rajada de folhas e capim
void fxMv_grassy_glide(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color grass = rgb(90, 190, 60), dark = rgb(35, 95, 25), lightG = rgb(180, 245, 120);
    const float glide = 260.f;
    float fadeAll = clamp01(((float)fx.duration - t) / 300.f);
    float u = easeOut(clamp01(t / glide));
    // tapete de grama no chão
    PointF front = lerp(feetA, feetB, u * 0.9f);
    cv.taper({ front, lerp(feetA, front, 0.5f), feetA }, 14.f * k, 10.f * k, grass, 0.4f * fadeAll, false);
    for (int i = 0; i < 12; ++i) {
        float pos = (i + 0.5f) / 12.f;
        if (pos > u * 0.9f) continue;
        float side = srnd(fx.seed, i, 1) * 6.f * k;
        PointF b(feetA.x + (feetB.x - feetA.x) * pos + perp.x * side, feetA.y + (feetB.y - feetA.y) * pos + perp.y * side);
        float g = easeOut(clamp01((u * 0.9f - pos) * 6.f));
        PointF tip(b.x - dir.x * 3.f * k, b.y - (6.f + 4.f * rnd(fx.seed, i, 2)) * k * g);
        cv.taper({ tip, b }, 0.5f * k, 3.f * k, dark, 0.9f * fadeAll, false);
        cv.taper({ tip, b }, 0.3f * k, 2.f * k, grass, 0.95f * fadeAll, false);
    }
    // vulto deslizando
    if (t < glide + 120.f) {
        float f = clamp01(1.f - (t - glide) / 120.f);
        PointF p = lerp(A, B, u * 0.85f);
        cv.taper({ p, lerp(A, p, 0.5f), A }, sc.halfA * 1.2f, 4.f * k, lightG, 0.35f * f);
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 3) * sc.halfA;
            PointF a0(p.x + perp.x * lane, p.y + perp.y * lane);
            PointF a1(a0.x - dir.x * L * 0.4f * u, a0.y - dir.y * L * 0.4f * u);
            cv.taper({ a0, a1 }, 2.6f * k, 0.4f * k, grass, 0.8f * f);
        }
    }
    float h = t - glide;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
        if (h < 70.f) {
            cv.glow(hit, 24.f * k, lightG, 0.7f * (1.f - h / 70.f));
            cv.glow(hit, 8.f * k, WHITE, 0.9f * (1.f - h / 70.f));
        }
        cv.ring(hit, (5.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, grass, 0.85f * (1.f - v), 0.6f);
        burst(cv, Mat::Grass, fx.color, hit, fx.seed + 6, h, 10, 600.f, 0.11f, 1.7f, 0.5f, feetB.y);
        for (int i = 0; i < 6; ++i) {
            float ang = std::atan2(dir.y, dir.x) + srnd(fx.seed, i, 4) * 1.2f;
            float sp = (16.f + 12.f * rnd(fx.seed, i, 5)) * k * easeOut(v);
            PointF p(hit.x + std::cos(ang) * sp, hit.y + std::sin(ang) * sp * 0.6f - bump(v) * 8.f * k + v * v * 8.f * k);
            float spin = h * 0.015f + i;
            cv.disc(p, 3.6f * k, 1.7f * k, spin, dark, 0.85f * (1.f - v));
            cv.disc(p, 3.f * k, 1.2f * k, spin, lightG, 0.95f * (1.f - v));
        }
        cv.light(hit, grass, (int)(3 * (1.f - v)));
    }
}
