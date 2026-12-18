// Barrier: painéis hexagonais de vidro lilás se montam um a um em volta de quem usa, um reflexo corre pela parede e ela se desfaz
void fxMv_barrier(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feet(A.x, A.y + sc.halfA);
    const Color edge = rgb(235, 90, 200), fillC = rgb(180, 140, 255), deep = rgb(110, 40, 150);
    const float fade = clamp01((D - t) / 320.f);
    const float hr = std::max(6.f * k, sc.halfA * 0.42f);
    auto hexAt = [&](const PointF& c, float r, float alpha) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 7; ++i) {
            float a = i / 6.f * 2.f * PI;
            pts.emplace_back(c.x + std::cos(a) * r, c.y + std::sin(a) * r * 0.92f);
        }
        cv.shade(c, r * 0.95f, r * 0.85f, fillC, 0.22f * alpha);
        cv.polyline(pts, 2.4f * k, deep, 0.45f * alpha, false);
        cv.polyline(pts, 1.8f * k, edge, 0.9f * alpha);
    };
    // círculo de apoio no chão
    float g = clamp01(t / 200.f) * fade;
    cv.ring(feet, hr * 2.4f, 1.8f * k, edge, 0.5f * g, 0.45f);
    cv.groundLight(feet, hr * 2.6f, fillC, 0.3f * g);
    // favo: centro + 6 vizinhos, aparecem em sequência
    for (int i = 0; i < 7; ++i) {
        PointF c = A;
        if (i > 0) {
            float a = PI / 6.f + (i - 1) / 6.f * 2.f * PI;
            c = PointF(A.x + std::cos(a) * hr * 1.73f, A.y + std::sin(a) * hr * 1.6f);
        }
        float ap = clamp01((t - 60.f - i * 55.f) / 140.f);
        if (ap <= 0.f) continue;
        float s = 0.6f + 0.4f * easeOut(ap);
        hexAt(c, hr * s, ap * fade);
        if (ap < 1.f) cv.glow(c, hr * 0.8f, WHITE, 0.5f * (1.f - ap));
    }
    // reflexo diagonal correndo pela parede
    float sw = clamp01((t - 480.f) / 360.f);
    if (sw > 0.f && sw < 1.f) {
        float x = A.x - hr * 3.f + sw * hr * 6.f;
        PointF a(x - hr * 0.8f, A.y - hr * 2.4f), b(x + hr * 0.8f, A.y + hr * 2.4f);
        cv.line(a, b, 3.f * k, WHITE, 0.55f * bump(sw));
        cv.line(PointF(a.x + 3.f * k, a.y), PointF(b.x + 3.f * k, b.y), 1.6f * k, fillC, 0.5f * bump(sw));
    }
    // ao sumir, cacos de luz soltam da parede
    float br = t - (D - 320.f);
    if (br > 0.f) cv.sparks(A, fx.seed + 7u, 8, br, 320.f, 0.09f, edge, 0.2f, 0.0004f);
    cv.light(A, edge, (int)(3 * g));
}

// Calm Mind: auréola lilás acima da cabeça, ondas lentas de calma saindo da testa e luzinhas descendo em espiral para dentro da mente
void fxMv_calm_mind(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF head(sc.Atop.x, sc.Atop.y + 3.f * k);
    const Color lav = rgb(175, 120, 255), pinkC = rgb(240, 120, 220);
    const float env = clamp01(t / 260.f) * clamp01((D - t) / 380.f);
    float breath = 0.8f + 0.2f * std::sin(t * 0.007f);
    // aura suave no corpo
    cv.glow(sc.A, std::max(sc.halfA * 1.3f, 14.f * k), lav, 0.22f * env * breath);
    // auréola
    PointF halo(head.x, head.y - 6.f * k);
    cv.ring(halo, 9.f * k, 2.6f * k, rgb(90, 50, 150), 0.35f * env, 0.32f, 0.f, 0.f, false);
    cv.ring(halo, 9.f * k, 1.8f * k, lav, 0.85f * env * breath, 0.32f);
    float ga = t * 0.004f;
    cv.glow(PointF(halo.x + std::cos(ga) * 9.f * k, halo.y + std::sin(ga) * 9.f * k * 0.32f), 2.6f * k, WHITE, 0.8f * env);
    // ondas de calma
    for (int i = 0; i < 4; ++i) {
        float u = (t - 100.f - i * 300.f) / 1000.f;
        if (u < 0.f || u > 1.f) continue;
        cv.ring(head, (4.f + 22.f * easeOut(u)) * k, (2.4f - 1.4f * u) * k, i % 2 ? pinkC : lav, 0.6f * (1.f - u) * env, 0.75f);
    }
    // luzinhas descendo em espiral até a cabeça
    for (int i = 0; i < 10; ++i) {
        float u = std::fmod(t / 950.f + rnd(fx.seed, i, 1), 1.f);
        float ang = rnd(fx.seed, i, 2) * 2.f * PI + u * 2.2f;
        float r = (1.f - easeIn(u)) * 24.f * k;
        PointF p(head.x + std::cos(ang) * r, head.y + std::sin(ang) * r * 0.5f - (1.f - u) * 10.f * k);
        cv.glow(p, 3.f * k, i % 2 ? lav : pinkC, 0.7f * bump(u) * env);
        cv.glow(p, 1.1f * k, WHITE, 0.9f * bump(u) * env);
    }
    cv.light(head, lav, (int)(2 * env));
}

// Cosmic Power: um pedaço de céu noturno envolve quem usa, estrelas cintilam girando em órbita e mergulham no corpo num brilho
void fxMv_cosmic_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feet(A.x, A.y + sc.halfA);
    const Color night = rgb(30, 20, 70), star = rgb(200, 180, 255), gold = rgb(255, 225, 140), pinkC = rgb(240, 100, 220);
    const float env = clamp01(t / 300.f) * clamp01((D - t) / 400.f);
    const float dive = clamp01((t - D * 0.55f) / (D * 0.25f));
    auto twinkle = [&](const PointF& p, float r, float rot, const Color& c, float a) {
        float cs = std::cos(rot), sn = std::sin(rot);
        cv.line(PointF(p.x - cs * r, p.y - sn * r), PointF(p.x + cs * r, p.y + sn * r), 1.6f * k, c, a);
        cv.line(PointF(p.x + sn * r, p.y - cs * r), PointF(p.x - sn * r, p.y + cs * r), 1.6f * k, c, a);
        cv.glow(p, r * 0.6f, c, a * 0.7f);
        cv.glow(p, r * 0.25f, WHITE, a);
    };
    float R = std::max(sc.halfA * 1.6f, 22.f * k);
    // céu escuro em volta
    cv.shade(A, R * 1.1f, R, night, 0.45f * env * (1.f - dive * 0.6f));
    cv.glow(A, R, rgb(90, 60, 200), 0.25f * env);
    // poeira de estrelas fixa
    for (int i = 0; i < 14; ++i) {
        PointF p(A.x + srnd(fx.seed, i, 3) * R, A.y + srnd(fx.seed, i, 4) * R * 0.9f);
        float tw = 0.5f + 0.5f * std::sin(t * 0.012f + i * 1.7f);
        cv.glow(p, 1.4f * k, star, tw * env * (1.f - dive));
    }
    // estrelas em órbita que mergulham no corpo
    for (int i = 0; i < 7; ++i) {
        float ap = clamp01((t - i * 70.f) / 200.f);
        if (ap <= 0.f) continue;
        float ang = i / 7.f * 2.f * PI + t * 0.0035f;
        float r = R * 0.85f * (1.f - easeIn(dive));
        float tilt = 0.45f;
        PointF p(A.x + std::cos(ang) * r, A.y + std::sin(ang) * r * tilt - std::cos(ang) * r * 0.25f);
        float sz = (4.f + 1.5f * std::sin(t * 0.015f + i)) * k;
        Color c = i % 3 == 0 ? gold : (i % 3 == 1 ? star : pinkC);
        if (dive > 0.f && dive < 1.f) {
            PointF tail(A.x + std::cos(ang - 0.4f) * r * 1.2f, A.y + std::sin(ang - 0.4f) * r * tilt * 1.2f);
            cv.taper({ p, tail }, 3.f * k, 0.5f * k, c, 0.6f * env);
        }
        twinkle(p, sz, t * 0.004f + i, c, ap * env * (1.f - dive * dive));
    }
    // brilho quando as estrelas entram no corpo
    float fl = t - (D * 0.8f);
    if (fl > 0.f) {
        float v = clamp01(fl / 300.f);
        cv.glow(A, (16.f + 10.f * v) * k, rgb(200, 160, 255), 0.7f * (1.f - v));
        cv.ring(feet, (6.f + 22.f * easeOut(v)) * k, 2.f * k, gold, 0.7f * (1.f - v), 0.45f);
    }
    cv.light(A, rgb(150, 120, 255), (int)(3 * env));
}

// Dream Eater: névoa de sonho rosada gira em volta da cabeça do alvo, escurece e a energia do sonho é sugada em correntes até quem usa
void fxMv_dream_eater(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF headB(B.x, B.y - sc.halfB * 0.6f);
    const Color dreamC = rgb(255, 150, 230), dusk = rgb(120, 60, 170);
    const float env = clamp01(t / 250.f) * clamp01((D - t) / 450.f);
    const float drained = clamp01((t - 500.f) / 700.f);
    // nuvens do sonho girando sobre a cabeça do alvo, perdem a cor ao serem drenadas
    for (int i = 0; i < 7; ++i) {
        float ang = i / 7.f * 2.f * PI + t * 0.003f;
        float r = (10.f + 3.f * std::sin(t * 0.006f + i)) * k * (1.f - 0.5f * drained);
        PointF p(headB.x + std::cos(ang) * r, headB.y + std::sin(ang) * r * 0.45f - 4.f * k);
        Color c = mix(dreamC, dusk, drained);
        cv.cloud(p, (6.f + 2.f * rnd(fx.seed, i, 1)) * k, ang, i, c, 0.45f * env, false);
        cv.cloud(p, 4.f * k, -ang, i + 1, mix(dreamC, WHITE, 0.4f), 0.35f * env * (1.f - drained), true);
    }
    // bolhas de sonho subindo
    for (int i = 0; i < 5; ++i) {
        float u = std::fmod(t / 800.f + rnd(fx.seed, i, 2), 1.f);
        PointF p(headB.x + srnd(fx.seed, i, 3) * 10.f * k, headB.y - 6.f * k - u * 16.f * k);
        float a = bump(u) * env * (1.f - drained);
        cv.ring(p, (1.5f + 2.f * u) * k, 1.f * k, dreamC, a);
        cv.glow(p, 1.f * k, WHITE, a * 0.6f);
    }
    // alvo fica escuro enquanto perde o sonho
    cv.shade(B, std::max(sc.halfB, 10.f * k) * 1.1f, std::max(sc.halfB, 10.f * k), dusk, 0.25f * drained * env);
    drainFlow(cv, fx, t, sc.A, headB, dreamC, 450.f, 650.f);
}

// Expanding Force: uma esfera de pressão psíquica se forma no alvo e estoura num domo que se expande e empurra poeira e pedras
void fxMv_expanding_force(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color pinkC = rgb(245, 80, 190), violet = rgb(150, 70, 240);
    // carga em quem usa
    float ch = clamp01(t / 250.f) * clamp01((380.f - t) / 120.f);
    cv.glow(sc.A, 14.f * k, pinkC, 0.5f * ch);
    cv.ring(sc.A, (14.f - 8.f * clamp01(t / 300.f)) * k, 2.f * k, violet, 0.7f * ch);
    // esfera comprimida no alvo
    float grow = clamp01((t - 150.f) / 250.f);
    if (t < 420.f && grow > 0.f) {
        float r = (4.f + 10.f * easeIn(grow)) * k;
        cv.glow(B, r * 1.8f, violet, 0.5f * grow);
        cv.disc(B, r, r, t * 0.01f, pinkC, 0.35f * grow, true);
        cv.ring(B, r, 2.f * k, pinkC, 0.9f * grow, 1.f, 0.08f, t * 0.03f);
    }
    float a = t - 400.f;
    if (a < 0.f) return;
    float v = clamp01(a / 600.f);
    float fade = clamp01((D - t) / 300.f);
    if (a < 80.f) {
        cv.glow(B, 34.f * k, pinkC, 0.7f * (1.f - a / 80.f));
        cv.glow(B, 12.f * k, WHITE, 1.f - a / 80.f);
    }
    // domo: anéis de pressão abrindo
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((a - i * 70.f) / 500.f);
        if (u <= 0.f || u >= 1.f) continue;
        float r = (8.f + 46.f * easeOut(u)) * k;
        cv.ring(B, r, (3.f - 2.f * u) * k, i % 2 ? violet : pinkC, 0.8f * (1.f - u), 0.85f, 0.03f, a * 0.02f);
        cv.ring(feetB, r * 1.1f, (2.6f - 1.6f * u) * k, pinkC, 0.6f * (1.f - u), 0.45f);
    }
    cv.glow(B, (20.f + 30.f * v) * k, violet, 0.3f * (1.f - v));
    groundMark(cv, Mat::Ground, feetB, 20.f * k, 0.6f * fade, fx.seed);
    burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 2.f * k), fx.seed + 3u, a, 10, 600.f, 0.14f, 1.8f, 0.5f, feetB.y);
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (6.f + 30.f * easeOut(v)) * k, feetB.y + std::sin(ang) * (3.f + 14.f * easeOut(v)) * k - v * 6.f * k);
        cv.cloud(p, (5.f + 8.f * v) * k, ang + v, i, rgb(190, 175, 165), 0.5f * bump(v), false);
    }
    cv.light(B, pinkC, (int)(5 * (1.f - v)));
}

// Extrasensory: um olho de luz estranho se abre no ar sobre o alvo, a íris gira em cores trocadas e dispara um clarão de raios
void fxMv_extrasensory(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF eye(B.x, B.y - sc.halfB * 0.2f);
    const Color violet = rgb(140, 60, 230), lime = rgb(200, 255, 110), pinkC = rgb(255, 90, 200);
    const float fade = clamp01((D - t) / 300.f);
    // fio de ligação piscando da cabeça de quem usa ao alvo
    float link = clamp01(t / 150.f) * clamp01((500.f - t) / 150.f);
    if (link > 0.f) {
        std::vector<PointF> path = jagged(sc.Atop, eye, fx.seed + (uint32_t)(t / 50.f), 3.f * k, 8);
        cv.polyline(path, 1.4f * k, violet, 0.6f * link);
        cv.glow(sc.Atop, 6.f * k, pinkC, 0.6f * link);
    }
    // o olho abre (lente vertical) e fecha
    float open = easeOut(clamp01((t - 150.f) / 250.f)) * clamp01((800.f - t) / 200.f);
    if (open > 0.f) {
        float rx = 15.f * k, ry = 6.f * k * open + 0.5f * k;
        cv.disc(eye, rx * 1.15f, ry * 1.3f, 0.f, rgb(40, 10, 60), 0.5f * open);
        cv.disc(eye, rx, ry, 0.f, mix(violet, WHITE, 0.3f), 0.55f * open, true);
        std::vector<PointF> lid;
        for (int i = 0; i <= 16; ++i) {
            float a = i / 16.f * 2.f * PI;
            float s = std::sin(a);
            lid.emplace_back(eye.x + std::cos(a) * rx, eye.y + s * std::fabs(s) * ry);
        }
        cv.polyline(lid, 2.2f * k, pinkC, 0.9f * open);
        // íris trocando de cor
        float ir = 4.5f * k * open;
        Color ic = mix(lime, violet, 0.5f + 0.5f * std::sin(t * 0.025f));
        cv.ring(eye, ir, 2.2f * k, ic, open, 1.f, 0.12f, t * 0.04f);
        cv.disc(eye, ir * 0.45f, ir * 0.45f, 0.f, rgb(30, 0, 40), open);
        cv.glow(PointF(eye.x - ir * 0.3f, eye.y - ir * 0.3f), 1.2f * k, WHITE, open);
        cv.light(eye, violet, 3);
    }
    // clarão de raios no alvo
    float a = t - 600.f;
    if (a < 0.f) return;
    float v = clamp01(a / 420.f);
    if (a < 70.f) cv.glow(B, 28.f * k, lime, 0.7f * (1.f - a / 70.f));
    for (int i = 0; i < 10; ++i) {
        float ang = i / 10.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.2f;
        float r0 = (4.f + 10.f * v) * k, r1 = r0 + (14.f + 10.f * rnd(fx.seed, i, 3)) * k * (1.f - v * 0.5f);
        cv.taper({ PointF(B.x + std::cos(ang) * r0, B.y + std::sin(ang) * r0), PointF(B.x + std::cos(ang) * r1, B.y + std::sin(ang) * r1) },
                 3.f * k, 0.4f * k, i % 2 ? lime : pinkC, 0.9f * (1.f - v) * fade);
    }
    cv.ring(B, (6.f + 30.f * easeOut(v)) * k, 2.2f * k, violet, 0.7f * (1.f - v), 0.9f);
    cv.sparks(B, fx.seed + 9u, 8, a, 400.f, 0.1f, lime, 0.4f);
}

// Future Sight: os olhos de quem usa brilham e uma esfera sobe ao céu; depois de uma pausa, um marcador aparece no alvo e um pilar de luz cai do alto sobre ele
void fxMv_future_sight(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color pinkC = rgb(255, 90, 200), violet = rgb(160, 80, 255), pale = rgb(255, 210, 245);
    // olhos brilhando e esfera subindo
    float eyes = clamp01(t / 150.f) * clamp01((500.f - t) / 150.f);
    cv.glow(sc.Atop, 7.f * k, pinkC, 0.8f * eyes);
    cv.glow(sc.Atop, 2.5f * k, WHITE, eyes);
    float up = clamp01((t - 150.f) / 400.f);
    if (up > 0.f && up < 1.f) {
        auto at = [&](float ms) {
            float u = easeIn(clamp01((ms - 150.f) / 400.f));
            return PointF(sc.Atop.x + std::sin(u * 6.f) * 3.f * k, sc.Atop.y - u * 70.f * k);
        };
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 7), 10.f * k, violet, pinkC, pale, 1.f - up * up);
        cv.glow(p, 8.f * k, pinkC, 0.8f * (1.f - up));
        cv.light(p, pinkC, 2);
    }
    // marcador de premonição no chão do alvo
    float mark = clamp01((t - 600.f) / 300.f) * clamp01((1260.f - t) / 80.f);
    if (mark > 0.f) {
        float pulse = 0.6f + 0.4f * std::sin(t * 0.02f);
        cv.ring(feetB, 13.f * k, 2.f * k, pinkC, 0.7f * mark * pulse, 0.45f, 0.f, 0.f);
        cv.ring(feetB, 8.f * k, 1.4f * k, violet, 0.6f * mark, 0.45f, 0.06f, t * 0.01f);
        cv.groundLight(feetB, 16.f * k, pinkC, 0.35f * mark * pulse);
    }
    // pilar de luz caindo
    float fall = clamp01((t - 1100.f) / 160.f);
    if (fall > 0.f) {
        float top = B.y - 120.f * k;
        float bottom = top + (feetB.y - top) * easeIn(fall);
        float a = t - 1260.f;
        float fade = a > 0.f ? clamp01(1.f - a / 450.f) : 1.f;
        PointF p0(B.x, top), p1(B.x, bottom);
        cv.line(p0, p1, 22.f * k, violet, 0.35f * fade);
        cv.line(p0, p1, 11.f * k, pinkC, 0.7f * fade);
        cv.line(p0, p1, 4.f * k, pale, 0.95f * fade);
        cv.light(p1, pinkC, (int)(5 * fade));
        if (a > 0.f) {
            float v = clamp01(a / 500.f);
            if (a < 80.f) cv.glow(B, 36.f * k, pale, 0.8f * (1.f - a / 80.f));
            cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, pinkC, 0.8f * (1.f - v), 0.45f);
            cv.ring(B, (6.f + 24.f * easeOut(v)) * k, 2.2f * k, violet, 0.6f * (1.f - v), 0.9f);
            burst(cv, Mat::Psychic_, fx.color, B, fx.seed + 11u, a, 10, 520.f, 0.13f, 1.6f, 0.55f, feetB.y);
            groundMark(cv, Mat::Psychic_, feetB, 16.f * k, clamp01((D - t) / 300.f), fx.seed);
        }
    }
}

// Heal Pulse: batimento de cura: uma linha de pulso cardíaco rosa corta o corpo e anéis de luz rosa e verde saem a cada batida, com faíscas subindo
void fxMv_heal_pulse(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feet(A.x, A.y + sc.halfA);
    const Color pinkC = rgb(255, 110, 190), green = rgb(110, 240, 150);
    const float env = clamp01(t / 200.f) * clamp01((D - t) / 350.f);
    cv.glow(A, std::max(sc.halfA * 1.3f, 14.f * k), pinkC, 0.25f * env);
    // linha de pulso (sobe e desce no meio) passando pelo peito
    float w = std::max(sc.halfA * 1.6f, 18.f * k);
    float draw = clamp01(t / 500.f);
    std::vector<PointF> ecg;
    const int N = 16;
    for (int i = 0; i <= N; ++i) {
        float u = (float)i / N;
        if (u > draw) break;
        float y = 0.f;
        if (i == 7) y = -1.f;
        else if (i == 8) y = 1.2f;
        else if (i == 9) y = -0.5f;
        ecg.emplace_back(A.x - w * 0.5f + u * w, A.y + y * 7.f * k);
    }
    if (ecg.size() >= 2) {
        cv.polyline(ecg, 3.2f * k, rgb(150, 30, 100), 0.4f * env, false);
        cv.polyline(ecg, 2.f * k, pinkC, 0.95f * env);
        cv.glow(ecg.back(), 4.f * k, WHITE, 0.9f * env);
    }
    // batidas: anéis no chão e no corpo
    for (int b = 0; b < 3; ++b) {
        float a = t - 200.f - b * 280.f;
        if (a < 0.f) continue;
        float v = clamp01(a / 480.f);
        if (v >= 1.f) continue;
        Color c = b % 2 ? green : pinkC;
        if (a < 60.f) cv.glow(A, 16.f * k, c, 0.5f * (1.f - a / 60.f));
        cv.ring(feet, (6.f + 26.f * easeOut(v)) * k, (2.6f - 1.4f * v) * k, c, 0.8f * (1.f - v), 0.45f);
        cv.ring(A, (5.f + 18.f * easeOut(v)) * k, 1.8f * k, c, 0.5f * (1.f - v), 1.f);
    }
    // faíscas de cura subindo
    for (int i = 0; i < 10; ++i) {
        float u = std::fmod(t / 750.f + rnd(fx.seed, i, 1), 1.f);
        PointF p(A.x + srnd(fx.seed, i, 2) * w * 0.5f, feet.y - u * sc.halfA * 2.4f);
        Color c = i % 2 ? green : pinkC;
        float a = bump(u) * env;
        cv.line(PointF(p.x - 2.f * k, p.y), PointF(p.x + 2.f * k, p.y), 1.2f * k, c, a);
        cv.line(PointF(p.x, p.y - 2.f * k), PointF(p.x, p.y + 2.f * k), 1.2f * k, c, a);
        cv.glow(p, 1.f * k, WHITE, a);
    }
    cv.light(A, pinkC, (int)(3 * env));
}

// Heart Stamp: a mão de quem usa brilha rosa e carimba o alvo, deixando um coração de luz que se expande com onda de choque
void fxMv_heart_stamp(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const Color pinkC = rgb(255, 80, 170), deep = rgb(160, 20, 90), pale = rgb(255, 190, 225);
    const float hit = 200.f;
    auto heart = [&](const PointF& c, float s, std::vector<PointF>& pts) {
        pts.clear();
        for (int i = 0; i <= 24; ++i) {
            float a = i / 24.f * 2.f * PI;
            float sa = std::sin(a);
            float x = 16.f * sa * sa * sa;
            float y = 13.f * std::cos(a) - 5.f * std::cos(2.f * a) - 2.f * std::cos(3.f * a) - std::cos(4.f * a);
            pts.emplace_back(c.x + x / 16.f * s, c.y - y / 16.f * s);
        }
    };
    // palma avançando
    if (t < hit + 60.f) {
        float u = easeIn(clamp01(t / hit));
        PointF p = lerp(sc.A, B, u * 0.85f);
        cv.glow(p, 8.f * k, pinkC, 0.7f);
        cv.disc(p, 4.f * k, 5.f * k, 0.f, pale, 0.8f, true);
        cv.taper({ p, lerp(sc.A, p, 0.5f) }, 6.f * k, 1.f * k, pinkC, 0.5f * u);
    }
    float a = t - hit;
    if (a < 0.f) return;
    float v = clamp01(a / (D - hit));
    if (a < 70.f) {
        cv.glow(B, 22.f * k, pale, 0.8f * (1.f - a / 70.f));
        cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    std::vector<PointF> pts;
    float s = (7.f + 9.f * easeOut(clamp01(a / 250.f))) * k;
    heart(B, s, pts);
    float fade = 1.f - v;
    cv.shade(B, s * 0.9f, s * 0.8f, pinkC, 0.35f * fade);
    cv.polyline(pts, 3.6f * k, deep, 0.5f * fade, false);
    cv.polyline(pts, 2.4f * k, pinkC, fade);
    // eco do coração crescendo
    heart(B, s * (1.f + 0.8f * v), pts);
    cv.polyline(pts, 1.6f * k, pale, 0.6f * fade);
    cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 1.8f * k, pinkC, 0.6f * fade, 0.7f);
    cv.sparks(B, fx.seed + 4u, 8, a, 420.f, 0.11f, pinkC, 0.5f);
    cv.light(B, pinkC, (int)(4 * fade));
}

// Hypnosis: anéis ondulantes violeta saem de quem usa até o alvo e viram uma espiral girando na cabeça dele, com bolinhas sonolentas em órbita
void fxMv_hypnosis(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF headB(sc.B.x, sc.B.y - sc.halfB * 0.7f);
    const Color violet = rgb(150, 70, 230), pinkC = rgb(240, 110, 220);
    const float fade = clamp01((D - t) / 380.f);
    // ondas que viajam
    for (int i = 0; i < 5; ++i) {
        float a = t - i * 110.f;
        float u = a / 520.f;
        if (u < 0.f || u > 1.f) continue;
        PointF p = lerp(sc.Atop, headB, easeOut(u));
        float r = (4.f + 8.f * u) * k;
        cv.ring(p, r, 2.2f * k, i % 2 ? pinkC : violet, 0.8f * bump(std::min(1.f, u * 1.6f)), 1.f, 0.12f, t * 0.02f);
    }
    cv.glow(sc.Atop, 7.f * k, violet, 0.6f * clamp01(t / 100.f) * clamp01((600.f - t) / 150.f));
    // espiral na cabeça do alvo
    float sp = clamp01((t - 480.f) / 250.f) * fade;
    if (sp > 0.f) {
        float rot = t * 0.009f;
        float R = std::max(10.f * k, sc.halfB * 0.6f);
        cv.disc(headB, R * 1.1f, R * 0.6f, 0.f, rgb(40, 10, 60), 0.25f * sp);
        for (int arm = 0; arm < 2; ++arm) {
            std::vector<PointF> pts;
            for (int i = 0; i <= 22; ++i) {
                float u = i / 22.f;
                float ang = rot + arm * PI + u * 3.f * PI;
                float r = u * R;
                pts.emplace_back(headB.x + std::cos(ang) * r, headB.y + std::sin(ang) * r * 0.55f);
            }
            cv.polyline(pts, 2.4f * k, arm ? pinkC : violet, 0.85f * sp);
        }
        cv.glow(headB, 4.f * k, WHITE, 0.6f * sp);
        for (int i = 0; i < 4; ++i) {
            float ang = -rot * 0.7f + i / 4.f * 2.f * PI;
            PointF p(headB.x + std::cos(ang) * R * 1.3f, headB.y - 6.f * k + std::sin(ang) * R * 0.4f);
            cv.glow(p, 3.f * k, pinkC, 0.8f * sp);
            cv.glow(p, 1.2f * k, WHITE, sp);
        }
        cv.light(headB, violet, 2);
    }
}

// Luster Purge: pontos de luz se juntam numa esfera radiante sobre quem usa, ela voa até o alvo e explode em raios de luz rosa-dourada
void fxMv_luster_purge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF orb0(sc.A.x, sc.Atop.y - 10.f * k);
    const Color pinkC = rgb(255, 110, 200), gold = rgb(255, 225, 150), pale = rgb(255, 240, 250);
    const float charge = 450.f, travel = 300.f;
    // carga
    if (t < charge + 20.f) {
        float u = clamp01(t / charge);
        for (int i = 0; i < 10; ++i) {
            float uu = std::fmod(u * 1.6f + rnd(fx.seed, i, 1), 1.f);
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float r = (1.f - uu) * 28.f * k;
            PointF p(orb0.x + std::cos(ang) * r, orb0.y + std::sin(ang) * r);
            cv.taper({ p, PointF(p.x + std::cos(ang) * 6.f * k, p.y + std::sin(ang) * 6.f * k) }, 2.6f * k, 0.4f * k, gold, 0.8f * uu);
        }
        float r = (3.f + 7.f * u) * k;
        cv.glow(orb0, r * 2.2f, pinkC, 0.5f * u);
        cv.disc(orb0, r, r, 0.f, pale, 0.8f * u, true);
        cv.light(orb0, pinkC, (int)(3 * u));
    }
    // voo
    float f = t - charge;
    if (f >= 0.f && f < travel) {
        auto at = [&](float ms) {
            float u = clamp01((ms - charge) / travel);
            PointF p = lerp(orb0, B, u);
            p.y -= std::sin(u * PI) * 10.f * k;
            return p;
        };
        PointF p = at(t);
        comet(cv, trailPath(at, t, 12.f, 9), 18.f * k, pinkC, gold, pale, 1.f);
        cv.glow(p, 16.f * k, pinkC, 0.6f);
        cv.disc(p, 9.f * k, 9.f * k, 0.f, pale, 0.9f, true);
        cv.light(p, pinkC, 3);
    }
    // explosão radiante
    float a = t - charge - travel;
    if (a < 0.f) return;
    float v = clamp01(a / (D - charge - travel));
    if (a < 90.f) {
        cv.glow(B, 40.f * k, pale, 0.85f * (1.f - a / 90.f));
        cv.glow(B, 14.f * k, WHITE, 1.f - a / 90.f);
    }
    for (int i = 0; i < 12; ++i) {
        float ang = i / 12.f * 2.f * PI + v * 0.4f;
        float len = (18.f + 22.f * easeOut(v) + 8.f * rnd(fx.seed, i, 3)) * k;
        PointF tip(B.x + std::cos(ang) * len, B.y + std::sin(ang) * len * 0.8f);
        cv.taper({ B, tip }, (i % 2 ? 5.f : 3.5f) * k, 0.4f * k, i % 2 ? gold : pinkC, 0.9f * (1.f - v));
    }
    cv.glow(B, 24.f * k, pinkC, 0.5f * (1.f - v));
    cv.ring(B, (8.f + 40.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, gold, 0.8f * (1.f - v), 0.85f);
    cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, 2.2f * k, pinkC, 0.6f * (1.f - v), 0.45f);
    cv.sparks(B, fx.seed + 6u, 12, a, 500.f, 0.14f, gold, 0.45f);
    groundMark(cv, Mat::Psychic_, feetB, 14.f * k, clamp01((D - t) / 300.f), fx.seed);
    cv.light(B, pinkC, (int)(6 * (1.f - v)));
}

// Meditate: pétalas de luz se abrem no chão como uma flor sob quem usa, chamas pálidas de aura sobem do corpo e o brilho pulsa como respiração
void fxMv_meditate(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feet(A.x, A.y + sc.halfA);
    const Color lav = rgb(200, 140, 255), pinkC = rgb(255, 120, 210);
    const float env = clamp01(t / 300.f) * clamp01((D - t) / 400.f);
    // flor de pétalas no chão
    float open = easeOut(clamp01(t / 450.f));
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI + t * 0.0006f;
        float r = (5.f + 9.f * open) * k;
        PointF p(feet.x + std::cos(ang) * r, feet.y + std::sin(ang) * r * 0.45f);
        float rot = std::atan2(std::sin(ang) * 0.45f, std::cos(ang));
        cv.disc(p, 6.f * k * open, 2.4f * k, rot, i % 2 ? lav : pinkC, 0.55f * env, true);
        cv.disc(p, 6.5f * k * open, 2.8f * k, rot, rgb(100, 40, 140), 0.2f * env);
    }
    cv.groundLight(feet, 20.f * k, lav, 0.4f * env);
    // chamas pálidas de aura
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 700.f + rnd(fx.seed, i, 1), 1.f);
        float x = srnd(fx.seed, i, 2) * std::max(sc.halfA * 0.7f, 8.f * k);
        PointF p(A.x + x, feet.y - 4.f * k - u * sc.halfA * 1.8f);
        cv.flame(p, 4.f * k * (1.f - u * 0.5f), 9.f * k, std::sin(t * 0.004f + i) * 0.15f, i % 2 ? lav : pinkC, 0.55f * bump(u) * env);
    }
    // respiração do brilho
    float breath = 0.5f + 0.5f * std::sin(t * 0.008f);
    cv.glow(A, std::max(sc.halfA * 1.2f, 14.f * k) * (1.f + 0.15f * breath), lav, (0.2f + 0.2f * breath) * env);
    // contas girando devagar em volta
    for (int i = 0; i < 5; ++i) {
        float ang = i / 5.f * 2.f * PI + t * 0.0025f;
        PointF p(A.x + std::cos(ang) * 16.f * k, A.y + std::sin(ang) * 6.f * k);
        cv.glow(p, 2.6f * k, pinkC, 0.75f * env);
        cv.glow(p, 1.f * k, WHITE, 0.9f * env);
    }
    cv.light(A, lav, (int)(2 + 2 * breath * env));
}

// Mirror Coat: uma película espelhada com reflexo de arco-íris cobre quem usa, e um feixe de luz espelhada é devolvido ao alvo estilhaçando em cacos brilhantes
void fxMv_mirror_coat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const Color pinkC = rgb(255, 100, 200), silver = rgb(210, 220, 245);
    // película espelhada
    float coat = clamp01(t / 200.f) * clamp01((650.f - t) / 200.f);
    if (coat > 0.f) {
        float R = std::max(sc.halfA * 1.2f, 16.f * k);
        cv.disc(A, R, R * 1.1f, 0.f, silver, 0.18f * coat, true);
        for (int i = 0; i < 3; ++i)
            cv.ring(A, R - i * 1.6f * k, 1.6f * k, hue(std::fmod(t * 0.0012f + i * 0.15f, 1.f)), 0.7f * coat, 1.1f);
        float sw = clamp01((t - 100.f) / 350.f);
        float x = A.x - R + 2.f * R * sw;
        cv.line(PointF(x - R * 0.3f, A.y - R * 0.8f), PointF(x + R * 0.3f, A.y + R * 0.8f), 3.f * k, WHITE, 0.6f * bump(sw) * coat);
        cv.light(A, silver, 2);
    }
    // feixe devolvido
    float bt = t - 420.f;
    if (bt >= 0.f) {
        float grow = easeOut(clamp01(bt / 140.f));
        float fade = clamp01(1.f - (bt - 260.f) / 200.f);
        PointF tip = lerp(A, B, grow);
        PointF d(B.x - A.x, B.y - A.y);
        float L = std::max(1.f, length(d));
        PointF perp(-d.y / L, d.x / L);
        for (int i = -1; i <= 1; ++i) {
            PointF o(perp.x * i * 2.2f * k, perp.y * i * 2.2f * k);
            cv.line(PointF(A.x + o.x, A.y + o.y), PointF(tip.x + o.x, tip.y + o.y), 2.6f * k, hue(std::fmod(0.85f + i * 0.12f + bt * 0.001f, 1.f)), 0.8f * fade);
        }
        cv.line(A, tip, 10.f * k, pinkC, 0.3f * fade);
        cv.line(A, tip, 2.f * k, WHITE, 0.9f * fade);
        cv.light(tip, pinkC, (int)(4 * fade));
    }
    // cacos no alvo
    float a = t - 560.f;
    if (a < 0.f) return;
    float v = clamp01(a / (D - 560.f));
    if (a < 70.f) cv.glow(B, 28.f * k, silver, 0.8f * (1.f - a / 70.f));
    for (int i = 0; i < 12; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float sp = (0.6f + 0.6f * rnd(fx.seed, i, 2));
        float r = (4.f + 30.f * easeOut(v) * sp) * k;
        PointF p(B.x + std::cos(ang) * r, B.y + std::sin(ang) * r * 0.8f + v * v * 10.f * k);
        float rot = ang + a * 0.01f * srnd(fx.seed, i, 3);
        cv.disc(p, 3.f * k, 1.4f * k, rot, rgb(90, 90, 130), 0.5f * (1.f - v));
        cv.disc(p, 2.6f * k, 1.1f * k, rot, hue(rnd(fx.seed, i, 4)), 0.9f * (1.f - v), true);
    }
    cv.ring(B, (6.f + 26.f * easeOut(v)) * k, 2.2f * k, pinkC, 0.7f * (1.f - v), 0.9f);
}

// Mist Ball: uma bola de névoa rosada com plumas girando voa até o alvo e estoura numa nuvem de névoa que se espalha pela área
void fxMv_mist_ball(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color mist = rgb(250, 200, 235), pinkC = rgb(240, 110, 200), shadowC = rgb(150, 90, 150);
    const float travel = 500.f;
    const float R = std::max(1.f, (float)fx.size) * sc.S * 0.9f;
    auto ball = [&](const PointF& p, float s, float a) {
        cv.glow(p, 16.f * k * s, pinkC, 0.45f * a);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + t * 0.008f;
            PointF q(p.x + std::cos(ang) * 6.f * k * s, p.y + std::sin(ang) * 6.f * k * s);
            cv.cloud(q, 7.f * k * s, ang, i, mist, 0.6f * a, false);
        }
        cv.disc(p, 7.f * k * s, 7.f * k * s, 0.f, mist, 0.6f * a, true);
        cv.glow(p, 3.f * k * s, WHITE, a);
    };
    if (t < travel) {
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.A, B, u);
            p.y -= std::sin(u * PI) * 14.f * k;
            return p;
        };
        PointF p = at(t);
        float s = 0.6f + 0.4f * clamp01(t / 120.f);
        cv.taper(trailPath(at, t, 16.f, 8), 14.f * k, 2.f * k, mist, 0.5f, false);
        ball(p, s, 1.f);
        cv.shade(PointF(p.x, lerp(sc.A, B, clamp01(t / travel)).y + sc.halfB), 8.f * k, 3.f * k, rgb(40, 20, 40), 0.3f);
        cv.light(p, pinkC, 2);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / (D - travel));
    if (a < 80.f) {
        cv.glow(B, 30.f * k, mist, 0.8f * (1.f - a / 80.f));
        ball(B, 1.f + a / 80.f, 1.f - a / 80.f);
    }
    // nuvem de névoa se espalhando no chão
    for (int i = 0; i < 14; ++i) {
        float ang = i / 14.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.2f;
        float u = clamp01((a - (i % 3) * 30.f) / 700.f);
        float r = (0.15f + 0.85f * easeOut(u)) * R * (0.7f + 0.3f * rnd(fx.seed, i, 2));
        PointF p(feetB.x + std::cos(ang) * r, feetB.y - 6.f * k + std::sin(ang) * r * 0.5f - u * 6.f * k);
        cv.cloud(p, (9.f + 10.f * u) * k, ang + u, i, i % 3 ? mist : pinkC, 0.55f * (1.f - v) * clamp01(u * 4.f), false);
    }
    cv.cloud(B, (14.f + 12.f * v) * k, v, 1, mist, 0.5f * (1.f - v), true);
    cv.shade(feetB, R, R * 0.45f, shadowC, 0.25f * (1.f - v));
    cv.ring(feetB, (8.f + R / k * 0.9f * easeOut(v)) * k, 2.4f * k, pinkC, 0.6f * (1.f - v), 0.5f);
    cv.light(B, pinkC, (int)(4 * (1.f - v)));
}

// Psychic Fangs: duas fileiras de presas translúcidas cor-de-rosa aparecem em cima e embaixo do alvo e fecham com força numa mordida que racha o ar
void fxMv_psychic_fangs(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const Color pinkC = rgb(255, 120, 210), deep = rgb(150, 30, 140), pale = rgb(255, 215, 240);
    const float shutT = 300.f;
    float ap = clamp01(t / 150.f);
    float shut = easeIn(clamp01((t - 160.f) / (shutT - 160.f)));
    float fade = clamp01((D - t) / 280.f);
    float W = std::max(14.f * k, sc.halfB * 0.9f);
    float gap = (1.f - shut) * 14.f * k + 2.f * k;
    for (int row = 0; row < 2; ++row) {
        float s = row == 0 ? -1.f : 1.f;
        // gengiva: arco de energia
        std::vector<PointF> gum;
        for (int i = 0; i <= 10; ++i) {
            float u = i / 10.f;
            float x = B.x - W + 2.f * W * u;
            float y = B.y + s * (gap + 7.f * k) + (-s) * std::sin(u * PI) * 3.f * k;
            gum.emplace_back(x, y);
        }
        cv.polyline(gum, 4.f * k, deep, 0.5f * ap * fade, false);
        cv.polyline(gum, 2.6f * k, pinkC, 0.9f * ap * fade);
        // presas
        for (int i = 0; i < 4; ++i) {
            float u = (i + 0.5f) / 4.f;
            float x = B.x - W + 2.f * W * u;
            float baseY = B.y + s * (gap + 7.f * k) + (-s) * std::sin(u * PI) * 3.f * k;
            float len = (i == 0 || i == 3 ? 10.f : 7.f) * k;
            PointF base(x, baseY), tip(x, baseY - s * len);
            cv.taper({ base, tip }, 6.f * k, 0.6f * k, deep, 0.45f * ap * fade, false);
            cv.taper({ base, tip }, 4.6f * k, 0.5f * k, pale, 0.95f * ap * fade);
            cv.line(PointF(x - 2.2f * k, baseY), tip, 1.f * k, pinkC, 0.8f * ap * fade);
        }
    }
    float a = t - shutT;
    if (a < 0.f) return;
    float v = clamp01(a / (D - shutT));
    if (a < 70.f) {
        cv.glow(B, 22.f * k, pinkC, 0.8f * (1.f - a / 70.f));
        cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    // rachadura no ar
    for (int i = 0; i < 4; ++i) {
        float ang = (i < 2 ? 0.f : PI) + srnd(fx.seed, i, 1) * 0.4f;
        PointF e(B.x + std::cos(ang) * (16.f + 6.f * rnd(fx.seed, i, 2)) * k, B.y + std::sin(ang) * 6.f * k);
        cv.polyline(jagged(B, e, fx.seed + i, 2.f * k, 4), 1.8f * k, pinkC, 0.8f * (1.f - v));
    }
    cv.ring(B, (6.f + 20.f * easeOut(v)) * k, 1.8f * k, pinkC, 0.6f * (1.f - v), 0.6f);
    burst(cv, Mat::Psychic_, fx.color, B, fx.seed + 2u, a, 8, 400.f, 0.1f, 1.4f, 0.4f, B.y + sc.halfB);
    cv.light(B, pinkC, (int)(3 * (1.f - v)));
}

// Psychic Noise: ondas sonoras tortas com chiado de estática (cores desalinhadas) viajam até o alvo e o envolvem em interferência
void fxMv_psychic_noise(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float base = std::atan2(dir.y, dir.x);
    const Color magC = rgb(255, 60, 190), cyanC = rgb(80, 220, 255), violet = rgb(150, 60, 220);
    const uint32_t jit = fx.seed + (uint32_t)(t / 45.f);
    // arcos sonoros
    for (int w = 0; w < 6; ++w) {
        float a = t - w * 95.f;
        float u = a / 480.f;
        if (u < 0.f || u > 1.f) continue;
        PointF c(A.x + dir.x * L * u, A.y + dir.y * L * u);
        float r = (6.f + 10.f * u) * k;
        std::vector<PointF> arc, arc2;
        for (int i = 0; i <= 9; ++i) {
            float ang = base - 0.9f + 1.8f * i / 9.f;
            float n = srnd(jit, w * 13 + i, 1) * 1.6f * k;
            arc.emplace_back(c.x + std::cos(ang) * (r + n), c.y + std::sin(ang) * (r + n));
            arc2.emplace_back(c.x + std::cos(ang) * (r + n) + 1.6f * k, c.y + std::sin(ang) * (r + n));
        }
        float al = 0.85f * bump(std::min(1.f, u * 1.5f));
        cv.polyline(arc2, 2.f * k, cyanC, al * 0.6f);
        cv.polyline(arc, 2.6f * k, magC, al);
    }
    cv.glow(A, 8.f * k, magC, 0.4f * clamp01((600.f - t) / 200.f));
    // interferência no alvo
    float a = t - 420.f;
    if (a < 0.f) return;
    float v = clamp01(a / (D - 420.f));
    float fade = 1.f - v;
    if (a < 60.f) cv.glow(B, 22.f * k, magC, 0.6f * (1.f - a / 60.f));
    for (int i = 0; i < 12; ++i) {
        if (rnd(jit, i, 2) < 0.35f) continue;
        PointF p(B.x + srnd(jit, i, 3) * std::max(sc.halfB, 12.f * k), B.y + srnd(jit, i, 4) * std::max(sc.halfB, 12.f * k));
        float w = (3.f + 6.f * rnd(jit, i, 5)) * k;
        cv.disc(p, w, 1.2f * k, 0.f, i % 2 ? magC : cyanC, 0.8f * fade, true);
        cv.disc(PointF(p.x + 1.5f * k, p.y + 1.f * k), w, 1.f * k, 0.f, rgb(30, 10, 40), 0.35f * fade);
    }
    for (int i = 0; i < 2; ++i) {
        float u = clamp01((a - i * 140.f) / 420.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(B, (6.f + 22.f * u) * k, 2.2f * k, violet, 0.7f * (1.f - u), 0.9f, 0.15f, t * 0.05f);
    }
    cv.light(B, magC, (int)(3 * fade));
}

// Psycho Boost: quem usa puxa correntes de energia em espiral e forma uma esfera enorme e instável, que é lançada e explode em clarão gigante
void fxMv_psycho_boost(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const PointF orb0(A.x, sc.Atop.y - 14.f * k);
    const Color pinkC = rgb(255, 70, 190), violet = rgb(140, 50, 240), pale = rgb(255, 220, 250);
    const float charge = 650.f, travel = 260.f;
    if (t < charge + 30.f) {
        float u = clamp01(t / charge);
        cv.ring(feetA, (24.f - 10.f * u) * k, 2.4f * k, violet, 0.7f * u, 0.45f, 0.05f, t * 0.02f);
        cv.groundLight(feetA, 26.f * k, pinkC, 0.4f * u);
        // correntes em espiral para a esfera
        for (int s = 0; s < 5; ++s) {
            std::vector<PointF> pts;
            float rot = t * 0.008f + s / 5.f * 2.f * PI;
            for (int i = 0; i <= 8; ++i) {
                float uu = i / 8.f;
                float r = (6.f + 30.f * uu) * k;
                float ang = rot + uu * 2.2f;
                pts.emplace_back(orb0.x + std::cos(ang) * r, orb0.y + std::sin(ang) * r * 0.7f);
            }
            cv.taper(pts, 3.6f * k, 0.5f * k, s % 2 ? violet : pinkC, 0.8f * u);
        }
        float r = (4.f + 14.f * easeIn(u)) * k;
        cv.glow(orb0, r * 2.4f, violet, 0.6f * u);
        cv.disc(orb0, r, r, t * 0.02f, pinkC, 0.6f * u, true);
        cv.ring(orb0, r, 2.4f * k, pale, 0.8f * u, 1.f, 0.1f, t * 0.04f);
        if (u > 0.5f) drawLightning(cv, jagged(PointF(orb0.x - r, orb0.y), PointF(orb0.x + r, orb0.y + srnd(fx.seed + (uint32_t)(t / 60.f), 0, 1) * r), fx.seed + (uint32_t)(t / 60.f), 3.f * k, 5), pale, 0.7f, 1.f);
        cv.light(orb0, pinkC, (int)(5 * u));
    }
    float f = t - charge;
    if (f >= 0.f && f < travel) {
        auto at = [&](float ms) { return lerp(orb0, B, easeIn(clamp01((ms - charge) / travel))); };
        PointF p = at(t);
        comet(cv, trailPath(at, t, 12.f, 8), 30.f * k, violet, pinkC, pale, 1.f);
        cv.glow(p, 30.f * k, pinkC, 0.6f);
        cv.disc(p, 16.f * k, 16.f * k, t * 0.02f, pale, 0.85f, true);
        cv.light(p, pinkC, 6);
    }
    float a = t - charge - travel;
    if (a < 0.f) return;
    float v = clamp01(a / (D - charge - travel));
    if (a < 110.f) {
        cv.glow(B, 60.f * k, pale, 0.9f * (1.f - a / 110.f));
        cv.glow(B, 24.f * k, WHITE, 1.f - a / 110.f);
    }
    cv.glow(B, (30.f + 30.f * v) * k, pinkC, 0.5f * (1.f - v));
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((a - i * 60.f) / 450.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(B, (10.f + 60.f * easeOut(u)) * k, (4.f - 3.f * u) * k, i == 1 ? violet : pinkC, 0.85f * (1.f - u), 0.85f);
    }
    cv.ring(feetB, (10.f + 56.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, violet, 0.7f * (1.f - v), 0.45f);
    for (int i = 0; i < 10; ++i) {
        float ang = i / 10.f * 2.f * PI;
        float len = (24.f + 30.f * easeOut(v)) * k;
        cv.taper({ B, PointF(B.x + std::cos(ang) * len, B.y + std::sin(ang) * len * 0.8f) }, 6.f * k, 0.5f * k, i % 2 ? pale : pinkC, 0.8f * (1.f - v));
    }
    burst(cv, Mat::Psychic_, fx.color, B, fx.seed + 13u, a, 14, 650.f, 0.18f, 2.f, 0.5f, feetB.y);
    burst(cv, Mat::Ground, fx.color, feetB, fx.seed + 17u, a, 8, 600.f, 0.12f, 1.8f, 0.7f, feetB.y);
    groundMark(cv, Mat::Psychic_, feetB, 26.f * k, clamp01((D - t) / 300.f), fx.seed);
    cv.light(B, pinkC, (int)(8 * (1.f - v)));
}

// Psycho Cut: uma lâmina em meia-lua de energia rosa se forma junto de quem usa, gira até o alvo e deixa um corte brilhante no ar
void fxMv_psycho_cut(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float base = std::atan2(dir.y, dir.x);
    const Color pinkC = rgb(255, 80, 200), deep = rgb(140, 20, 130), pale = rgb(255, 200, 240);
    const float form = 160.f, fly = 180.f;
    auto crescent = [&](const PointF& c, float r, float rot, float a) {
        for (int side = -1; side <= 1; side += 2) {
            std::vector<PointF> pts;
            for (int i = 0; i <= 6; ++i) {
                float ang = rot + side * (i / 6.f) * 1.3f;
                pts.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
            }
            cv.taper(pts, 6.f * k, 0.5f * k, deep, 0.4f * a, false);
            cv.taper(pts, 4.4f * k, 0.4f * k, pinkC, a);
            cv.taper(pts, 1.6f * k, 0.2f * k, pale, a);
        }
    };
    if (t < form + fly) {
        float ap = clamp01(t / form);
        float u = easeIn(clamp01((t - form) / fly));
        PointF c = lerp(PointF(A.x + dir.x * 6.f * k, A.y + dir.y * 6.f * k), B, u);
        float spin = base + t * 0.02f * u;
        crescent(c, 9.f * k, spin, ap);
        cv.glow(c, 12.f * k, pinkC, 0.35f * ap);
        cv.light(c, pinkC, 2);
    }
    float a = t - form - fly;
    if (a < 0.f) return;
    float v = clamp01(a / (D - form - fly));
    float sl = base + PI * 0.5f + 0.6f;
    float grow = easeOut(clamp01(a / 80.f));
    float len = std::max(16.f * k, sc.halfB * 1.3f);
    PointF p0(B.x - std::cos(sl) * len, B.y - std::sin(sl) * len);
    PointF p1(B.x + std::cos(sl) * len, B.y + std::sin(sl) * len);
    PointF tip = lerp(p0, p1, grow);
    if (a < 70.f) cv.glow(B, 20.f * k, pale, 0.8f * (1.f - a / 70.f));
    cv.taper({ tip, p0 }, 6.f * k, 1.f * k, deep, 0.45f * (1.f - v), false);
    cv.taper({ tip, p0 }, 4.f * k, 0.8f * k, pinkC, 1.f - v);
    cv.taper({ tip, p0 }, 1.4f * k, 0.3f * k, WHITE, 1.f - v);
    cv.sparks(B, fx.seed + 5u, 8, a, 380.f, 0.1f, pinkC, 0.3f);
    cv.light(B, pinkC, (int)(3 * (1.f - v)));
}

// Psyshield Bash: um escudo de placas hexagonais psíquicas se forma na frente de quem usa, avança junto na investida e se estilhaça no alvo
void fxMv_psyshield_bash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color pinkC = rgb(245, 90, 210), deep = rgb(110, 30, 150), fillC = rgb(190, 140, 255);
    const float form = 220.f, dash = 170.f;
    const float hr = 5.f * k;
    auto hex = [&](const PointF& c, float r, float a) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 7; ++i) {
            float ang = i / 6.f * 2.f * PI + PI / 6.f;
            pts.emplace_back(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
        }
        cv.shade(c, r * 0.9f, r * 0.9f, fillC, 0.3f * a);
        cv.polyline(pts, 2.6f * k, deep, 0.4f * a, false);
        cv.polyline(pts, 1.7f * k, pinkC, 0.95f * a);
    };
    // posições das placas (cruz de 5) no plano perpendicular ao avanço
    const float offs[5][2] = { { 0.f, 0.f }, { 1.7f, 0.f }, { -1.7f, 0.f }, { 0.85f, -1.5f }, { -0.85f, 1.5f } };
    float hitT = form + dash;
    if (t < hitT) {
        float u = easeIn(clamp01((t - form) / dash));
        PointF c = lerp(PointF(A.x + dir.x * 10.f * k, A.y + dir.y * 10.f * k), PointF(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.5f), u);
        for (int i = 0; i < 5; ++i) {
            float ap = clamp01((t - i * 35.f) / 120.f);
            PointF p(c.x + perp.x * offs[i][0] * hr + 0.f, c.y + perp.y * offs[i][0] * hr + offs[i][1] * hr);
            hex(p, hr * (0.6f + 0.4f * easeOut(ap)), ap);
        }
        cv.glow(c, 16.f * k, fillC, 0.35f);
        if (u > 0.f) {
            for (int i = 0; i < 6; ++i) {
                float lane = srnd(fx.seed, i, 1) * 12.f * k;
                PointF a(c.x + perp.x * lane, c.y + perp.y * lane);
                PointF b(a.x - dir.x * L * 0.5f * u, a.y - dir.y * L * 0.5f * u);
                cv.taper({ a, b }, 2.6f * k, 0.3f * k, pinkC, 0.7f * u, true);
            }
            cv.taper({ lerp(feetA, feetB, u * 0.85f), feetA }, 3.f * k, 1.f * k, rgb(60, 45, 40), 0.4f * u, false);
        }
        cv.light(c, pinkC, 2);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / (D - hitT));
    PointF hit(B.x - dir.x * sc.halfB * 0.5f, B.y - dir.y * sc.halfB * 0.5f);
    if (a < 70.f) {
        cv.glow(hit, 26.f * k, fillC, 0.8f * (1.f - a / 70.f));
        cv.glow(hit, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    // cacos das placas voando
    for (int i = 0; i < 10; ++i) {
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float r = (3.f + 26.f * easeOut(v) * (0.6f + 0.5f * rnd(fx.seed, i, 3))) * k;
        PointF p(hit.x + std::cos(ang) * r + dir.x * 8.f * k * v, hit.y + std::sin(ang) * r * 0.8f + v * v * 12.f * k);
        float rot = ang + a * 0.015f;
        cv.disc(p, 3.2f * k, 1.6f * k, rot, deep, 0.45f * (1.f - v));
        cv.disc(p, 2.6f * k, 1.2f * k, rot, pinkC, 0.9f * (1.f - v), true);
    }
    cv.ring(hit, (6.f + 26.f * easeOut(v)) * k, 2.2f * k * (1.f - v) + 0.6f * k, pinkC, 0.75f * (1.f - v), 0.6f);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01(a / 600.f);
        float ang = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ang) * (4.f + 16.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k - u * 6.f * k);
        cv.cloud(p, (4.f + 8.f * u) * k, ang + u, i, rgb(196, 184, 164), 0.5f * bump(u), false);
    }
    cv.light(hit, pinkC, (int)(4 * (1.f - v)));
}

// Psystrike: dezenas de lascas de energia psíquica surgem numa esfera em volta do alvo e convergem todas de uma vez sobre ele
void fxMv_psystrike(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const Color pinkC = rgb(255, 80, 200), violet = rgb(130, 60, 240), pale = rgb(255, 215, 245);
    // olhos/aura de quem usa
    float selfGlow = clamp01(t / 150.f) * clamp01((700.f - t) / 200.f);
    cv.glow(sc.A, std::max(sc.halfA * 1.2f, 14.f * k), violet, 0.35f * selfGlow);
    cv.glow(sc.Atop, 6.f * k, pinkC, 0.8f * selfGlow);
    const int N = 14;
    const float R = std::max(34.f * k, sc.halfB * 2.f);
    float conv0 = 480.f;
    for (int i = 0; i < N; ++i) {
        float ap = clamp01((t - 80.f - i * 18.f) / 160.f);
        if (ap <= 0.f) continue;
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float tilt = 0.55f + 0.4f * rnd(fx.seed, i, 2);
        PointF home(B.x + std::cos(ang) * R * (0.8f + 0.2f * rnd(fx.seed, i, 3)), B.y + std::sin(ang) * R * tilt);
        float st = conv0 + rnd(fx.seed, i, 4) * 90.f;
        float u = easeIn(clamp01((t - st) / 150.f));
        if (u >= 1.f) continue;
        PointF p = lerp(home, B, u);
        float dirA = std::atan2(B.y - home.y, B.x - home.x);
        float wob = u > 0.f ? 0.f : std::sin(t * 0.02f + i) * 1.5f * k;
        p.y += wob;
        if (u > 0.f) {
            PointF tail = lerp(home, B, std::max(0.f, u - 0.35f));
            cv.taper({ p, tail }, 4.f * k, 0.5f * k, pinkC, 0.7f);
        }
        piece(cv, Mat::Psychic_, p, 3.f * k, dirA, ap, 1.f, fx.color, fx.seed, i, 1.f + 2.f * u);
        cv.glow(p, 4.f * k, violet, 0.5f * ap);
    }
    // impacto concentrado
    float a = t - conv0 - 120.f;
    if (a < 0.f) {
        cv.glow(B, 10.f * k, pinkC, 0.3f * clamp01((t - 200.f) / 200.f));
        return;
    }
    float v = clamp01(a / (D - conv0 - 120.f));
    float flick = 0.7f + 0.3f * std::sin(a * 0.08f);
    cv.glow(B, (18.f + 16.f * v) * k, pinkC, 0.6f * (1.f - v) * flick);
    if (a < 160.f) cv.glow(B, 10.f * k, WHITE, 0.9f * (1.f - a / 160.f));
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((a - i * 80.f) / 400.f);
        if (u <= 0.f || u >= 1.f) continue;
        cv.ring(B, (6.f + 30.f * easeOut(u)) * k, 2.4f * k, i % 2 ? violet : pale, 0.75f * (1.f - u), 0.85f);
    }
    cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 2.2f * k, pinkC, 0.6f * (1.f - v), 0.45f);
    burst(cv, Mat::Psychic_, fx.color, B, fx.seed + 21u, a, 10, 500.f, 0.14f, 1.6f, 0.5f, feetB.y);
    cv.light(B, pinkC, (int)(5 * (1.f - v)));
}

// Psywave: frentes de onda psíquica ondulantes saem de quem usa e se alargam em cone, com uma linha de onda senoidal no meio
void fxMv_psywave(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF F = sc.from, E = sc.end;
    PointF d(E.x - F.x, E.y - F.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color pinkC = rgb(255, 80, 200), violet = rgb(150, 70, 240), pale = rgb(255, 200, 240);
    const float fade = clamp01((D - t) / 300.f);
    auto halfW = [&](float s) { return sc.S * (0.3f + 1.5f * s / L); };
    // senoide central
    float reach = L * easeOut(clamp01(t / 500.f));
    std::vector<PointF> carrier;
    for (int i = 0; i <= 20; ++i) {
        float s = reach * i / 20.f;
        float off = std::sin(s / (10.f * k) - t * 0.02f) * 5.f * k;
        carrier.emplace_back(F.x + dir.x * s + perp.x * off, F.y + dir.y * s + perp.y * off);
    }
    cv.polyline(carrier, 2.6f * k, violet, 0.7f * fade);
    cv.polyline(carrier, 1.2f * k, pale, 0.8f * fade);
    // frentes de onda
    for (int w = 0; w < 6; ++w) {
        float a = t - w * 110.f;
        float u = a / 560.f;
        if (u < 0.f || u > 1.f) continue;
        float s = L * easeOut(u);
        float hw = halfW(s);
        std::vector<PointF> front;
        for (int i = 0; i <= 12; ++i) {
            float q = -1.f + 2.f * i / 12.f;
            float fwd = std::sin(q * 3.f * PI + t * 0.03f) * 3.f * k - q * q * 6.f * k;
            front.emplace_back(F.x + dir.x * (s + fwd) + perp.x * q * hw, F.y + dir.y * (s + fwd) + perp.y * q * hw);
        }
        float al = bump(std::min(1.f, u * 1.4f)) * fade;
        cv.polyline(front, 4.f * k, w % 2 ? violet : pinkC, 0.45f * al);
        cv.polyline(front, 2.2f * k, w % 2 ? pinkC : pale, 0.9f * al);
        PointF g(F.x + dir.x * s, F.y + dir.y * s + sc.S * 0.4f);
        cv.groundLight(g, hw, pinkC, 0.25f * al);
        if (w % 2 == 0) cv.light(PointF(F.x + dir.x * s, F.y + dir.y * s), pinkC, 2);
    }
    cv.glow(F, 10.f * k, pinkC, 0.5f * clamp01((700.f - t) / 200.f));
}

// Stored Power: esferas coloridas de poder acumulado aparecem uma a uma girando em volta de quem usa e são disparadas em sequência contra o alvo
void fxMv_stored_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF feetA(A.x, A.y + sc.halfA);
    const Color cols[5] = { rgb(255, 80, 190), rgb(150, 80, 255), rgb(90, 170, 255), rgb(255, 210, 90), rgb(110, 235, 150) };
    const float launch0 = 480.f, gapT = 90.f, travel = 240.f;
    float aura = clamp01(t / 200.f) * clamp01((launch0 + 5 * gapT - t) / 200.f);
    cv.glow(A, std::max(sc.halfA * 1.2f, 14.f * k), cols[0], 0.3f * aura);
    cv.ring(feetA, 16.f * k, 2.f * k, cols[1], 0.6f * aura, 0.45f, 0.f, 0.f);
    for (int i = 0; i < 5; ++i) {
        float ap = clamp01((t - i * 80.f) / 120.f);
        if (ap <= 0.f) continue;
        float ang = i / 5.f * 2.f * PI + t * 0.006f;
        PointF orbit(A.x + std::cos(ang) * 18.f * k, A.y - 4.f * k + std::sin(ang) * 7.f * k);
        float st = launch0 + i * gapT;
        float f = t - st;
        if (f < 0.f) {
            cv.glow(orbit, 7.f * k * ap, cols[i], 0.6f * ap);
            cv.disc(orbit, 3.6f * k * ap, 3.6f * k * ap, 0.f, cols[i], 0.9f * ap, true);
            cv.glow(orbit, 1.6f * k, WHITE, ap);
            if (ap < 1.f) cv.ring(orbit, (3.f + 8.f * ap) * k, 1.4f * k, cols[i], 1.f - ap);
            continue;
        }
        float angL = i / 5.f * 2.f * PI + st * 0.006f;
        PointF startP(A.x + std::cos(angL) * 18.f * k, A.y - 4.f * k + std::sin(angL) * 7.f * k);
        PointF target(B.x + srnd(fx.seed, i, 1) * sc.halfB * 0.4f, B.y + srnd(fx.seed, i, 2) * sc.halfB * 0.3f);
        if (f < travel) {
            auto at = [&](float ms) {
                float uu = easeIn(clamp01(ms / travel));
                PointF p = lerp(startP, target, uu);
                p.y -= std::sin(uu * PI) * 12.f * k;
                return p;
            };
            PointF p = at(f);
            comet(cv, trailPath(at, f, 12.f, 7), 9.f * k, cols[i], mix(cols[i], WHITE, 0.4f), WHITE, 1.f);
            cv.disc(p, 4.f * k, 4.f * k, 0.f, cols[i], 0.9f, true);
            cv.light(p, cols[i], 2);
            continue;
        }
        float h = f - travel;
        float v = clamp01(h / 380.f);
        if (v >= 1.f) continue;
        if (h < 60.f) cv.glow(target, 18.f * k, cols[i], 0.8f * (1.f - h / 60.f));
        cv.ring(target, (4.f + 16.f * easeOut(v)) * k, 2.2f * k, cols[i], 0.8f * (1.f - v), 0.85f);
        cv.sparks(target, fx.seed + 7u * (i + 1), 5, h, 340.f, 0.1f, cols[i], 0.4f);
        cv.light(target, cols[i], (int)(3 * (1.f - v)));
    }
    float fade = clamp01((D - t) / 300.f);
    float end0 = t - (launch0 + 4 * gapT + travel);
    if (end0 > 0.f) groundMark(cv, Mat::Psychic_, PointF(B.x, B.y + sc.halfB), 12.f * k, clamp01(end0 / 150.f) * fade, fx.seed);
}
