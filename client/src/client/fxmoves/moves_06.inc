// Jump Kick: quem usa salta em arco alto e desce com o pé em chamas laranja sobre o alvo; choque, poeira e chão rachado
void fxMv_jump_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float jumpStart = 160.f, jumpEnd = 520.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.3f, B.y - sc.halfB * 0.2f);
    const float apex = std::max(34.f * k, L * 0.6f);

    // agachada: poeira empurrada para os lados dos pés de quem salta
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((t - 60.f) / 480.f);
        if (u <= 0.f) continue;
        float side = i % 2 ? 1.f : -1.f;
        PointF p(feetA.x + side * (5.f + 14.f * easeOut(u)) * k + srnd(fx.seed, i, 1) * 3.f * k, feetA.y - u * 5.f * k);
        cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(190, 176, 156), 0.5f * bump(u), false);
    }

    auto at = [&](float ms) {
        float u = clamp01(ms / (jumpEnd - jumpStart));
        float e = u * u * (3.f - 2.f * u);
        PointF p = lerp(A, hit, e);
        p.y -= std::sin(std::min(1.f, u * 1.1f) * PI) * apex;
        return p;
    };

    float a = t - jumpStart;
    if (a >= 0.f && a < jumpEnd - jumpStart + 60.f) {
        float fade = clamp01(1.f - (a - (jumpEnd - jumpStart)) / 60.f);
        PointF p = at(a), prev = at(std::max(0.f, a - 16.f));
        float ang = std::atan2(p.y - prev.y, p.x - prev.x);
        comet(cv, trailPath(at, a, 16.f, 10), 16.f * k, rgb(200, 70, 30), rgb(255, 150, 60), rgb(255, 235, 190), 0.9f * fade);
        // pé: oval quente esticado no sentido da descida, contorno escuro para ler em chão claro
        cv.disc(p, 9.f * k, 5.f * k, ang, rgb(110, 40, 20), 0.6f * fade);
        cv.disc(p, 7.5f * k, 4.2f * k, ang, rgb(255, 140, 50), 0.95f * fade, true);
        cv.glow(p, 3.f * k, rgb(255, 245, 220), fade);
        cv.glow(p, 14.f * k, rgb(255, 120, 40), 0.4f * fade);
        cv.light(p, rgb(255, 130, 50), 2);
    }

    float h = t - jumpEnd;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        float out = clamp01((D - t) / 300.f);
        groundMark(cv, Mat::Ground, PointF(feetB.x, feetB.y - 1.f * k), 14.f * k, clamp01(h / 100.f) * out, fx.seed);
        // rachaduras curtas no chão
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 2) * 0.4f;
            float r = (10.f + 8.f * rnd(fx.seed, i, 3)) * k * easeOut(clamp01(h / 90.f));
            PointF e(feetB.x + std::cos(ang) * r, feetB.y + std::sin(ang) * r * 0.45f);
            cv.taper({ PointF(feetB.x, feetB.y), e }, 2.8f * k, 0.6f * k, rgb(60, 45, 35), 0.7f * out, false);
        }
        if (h < 70.f) {
            cv.glow(hit, 26.f * k, rgb(255, 170, 80), 0.7f * (1.f - h / 70.f));
            cv.glow(hit, 9.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(PointF(feetB.x, feetB.y), (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.8f * k, rgb(255, 170, 90), 0.8f * (1.f - v), 0.45f);
        // estrela de choque
        for (int i = 0; i < 7; ++i) {
            float ang = i / 7.f * 2.f * PI + 0.3f;
            float r0 = (5.f + 6.f * easeOut(v)) * k, r1 = (14.f + 14.f * easeOut(v)) * k;
            cv.taper({ PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0) },
                     3.2f * k, 0.6f * k, rgb(255, 190, 90), 0.9f * (1.f - v));
        }
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - (i % 2) * 30.f) / 650.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (6.f + 20.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (3.f + 9.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(196, 182, 160), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7, h, 7, 520.f, 0.09f, 1.8f, 0.65f, feetB.y);
        cv.light(hit, rgb(255, 140, 60), (int)(5 * (1.f - v)));
    }
}

// Low Kick: chute rasteiro rente ao chão que acerta a canela do alvo; clarão achatado e poeira baixa
void fxMv_low_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF feetA(A.x, A.y + sc.halfA * 0.75f);
    const PointF shin(B.x - dir.x * sc.halfB * 0.4f, B.y + sc.halfB * 0.6f);
    const float swing = 180.f;

    auto at = [&](float ms) {
        float u = easeIn(clamp01(ms / swing));
        PointF p = lerp(feetA, shin, u);
        p.y += std::sin(u * PI) * 6.f * k;
        return p;
    };
    if (t < swing + 70.f) {
        float fade = clamp01(1.f - (t - swing) / 70.f);
        PointF p = at(t);
        float ang = std::atan2(dir.y, dir.x);
        cv.taper(trailPath(at, t, 14.f, 8), 12.f * k, 2.f * k, rgb(230, 120, 50), 0.6f * fade);
        cv.disc(p, 8.f * k, 4.f * k, ang, rgb(90, 40, 20), 0.55f * fade);
        cv.disc(p, 6.5f * k, 3.3f * k, ang, rgb(255, 150, 70), 0.95f * fade, true);
        cv.glow(p, 2.5f * k, WHITE, fade);
        // poeira raspando pelo caminho
        for (int i = 0; i < 4; ++i) {
            float u = (i + 0.5f) / 4.f * clamp01(t / swing);
            PointF g = lerp(feetA, shin, u);
            cv.cloud(PointF(g.x, g.y + 4.f * k), (4.f + 2.f * i) * k, i + t * 0.01f, i, rgb(196, 182, 160), 0.35f * fade, false);
        }
    }
    float h = t - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 380.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 60.f) cv.glow(shin, 18.f * k, rgb(255, 190, 110), 0.8f * (1.f - h / 60.f));
        // clarão achatado na altura da canela
        cv.disc(shin, (8.f + 22.f * easeOut(v)) * k, (3.f + 4.f * easeOut(v)) * k, 0.f, rgb(255, 170, 80), 0.8f * (1.f - v), true);
        cv.disc(shin, (4.f + 10.f * easeOut(v)) * k, 1.6f * k, 0.f, rgb(255, 245, 220), 1.f - v, true);
        // linhas de choque saindo para os lados, bem baixas
        for (int i = 0; i < 6; ++i) {
            float side = i % 2 ? 1.f : -1.f;
            float ang = (side > 0.f ? 0.f : PI) + srnd(fx.seed, i, 4) * 0.35f;
            float r0 = (6.f + 6.f * easeOut(v)) * k, r1 = (16.f + 16.f * easeOut(v)) * k;
            cv.taper({ PointF(shin.x + std::cos(ang) * r1, shin.y + std::sin(ang) * r1 * 0.5f), PointF(shin.x + std::cos(ang) * r0, shin.y + std::sin(ang) * r0 * 0.5f) },
                     3.f * k, 0.6f * k, rgb(255, 200, 120), 0.9f * (1.f - v));
        }
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((h - i * 15.f) / 520.f);
            if (u <= 0.f) continue;
            float side = srnd(fx.seed, i, 5);
            PointF p(shin.x + side * (6.f + 18.f * easeOut(u)) * k, shin.y + 3.f * k - u * 5.f * k);
            cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(196, 182, 160), 0.5f * bump(u) * out, false);
        }
        burst(cv, Mat::Ground, fx.color, shin, fx.seed + 3, h, 5, 420.f, 0.07f, 1.4f, 0.4f, shin.y + 4.f * k);
        cv.light(shin, rgb(255, 150, 70), (int)(3 * (1.f - v)));
    }
}

// Low Sweep: perna varre em meia-lua deitada no chão em volta dos pés do alvo, levantando uma parede de poeira
void fxMv_low_sweep(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB * 0.85f);
    const float R = std::max(20.f * k, sc.halfB * 1.3f);
    const float sweep = 360.f;
    const float a0 = PI * 0.95f;
    const float span = PI * 1.7f;

    float u = clamp01(t / sweep);
    float head = a0 - easeOut(u) * span;
    auto pt = [&](float ang, float rr) { return PointF(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.42f); };

    // sulco escuro que a varrida deixa
    float out = clamp01((D - t) / 300.f);
    {
        std::vector<PointF> groove;
        for (int i = 0; i <= 12; ++i) groove.push_back(pt(a0 - (a0 - head) * i / 12.f, R * 0.95f));
        if (u > 0.05f) cv.polyline(groove, 2.6f * k, rgb(80, 60, 45), 0.45f * out, false);
    }
    // arco de movimento (cabeça na ponta que avança)
    if (t < sweep + 160.f) {
        float fade = clamp01(1.f - (t - sweep) / 160.f);
        std::vector<PointF> arc;
        for (int i = 0; i <= 10; ++i) arc.push_back(pt(head + i * 0.16f, R));
        cv.taper(arc, 11.f * k, 1.5f * k, rgb(150, 60, 25), 0.55f * fade, false);
        cv.taper(arc, 8.f * k, 1.f * k, rgb(255, 150, 70), 0.9f * fade);
        std::vector<PointF> arcIn;
        for (int i = 0; i <= 6; ++i) arcIn.push_back(pt(head + i * 0.14f, R * 0.8f));
        cv.taper(arcIn, 4.f * k, 0.6f * k, rgb(255, 230, 180), 0.8f * fade);
        PointF tip = pt(head, R);
        cv.glow(tip, 6.f * k, rgb(255, 200, 120), 0.8f * fade);
        cv.light(tip, rgb(255, 150, 70), 1);
    }
    // parede de poeira que sobe atrás da perna
    for (int i = 0; i < 9; ++i) {
        float at = (i / 9.f) * sweep;
        float pu = clamp01((t - at) / 600.f);
        if (pu <= 0.f) continue;
        float ang = a0 - easeOut(at / sweep) * span;
        PointF p = pt(ang, R * (1.f + 0.25f * pu));
        p.y -= pu * 10.f * k;
        cv.cloud(p, (5.f + 8.f * pu) * k, i + pu, i, rgb(198, 184, 160), 0.55f * bump(pu), false);
    }
    // o alvo perde o apoio: tranco nos pés no fim da varrida
    float h = t - sweep * 0.6f;
    if (h >= 0.f) {
        float v = clamp01(h / 380.f);
        if (h < 60.f) cv.glow(feetB, 16.f * k, rgb(255, 180, 100), 0.6f * (1.f - h / 60.f));
        cv.ring(feetB, (6.f + 22.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.6f * k, rgb(255, 170, 90), 0.7f * (1.f - v), 0.42f);
        burst(cv, Mat::Ground, fx.color, feetB, fx.seed + 11, h, 6, 480.f, 0.08f, 1.5f, 0.55f, feetB.y + 2.f * k);
    }
}

// Mach Punch: soco rapidíssimo: borrão de imagens do punho, linhas de velocidade e um estrondo em anel no alvo
void fxMv_mach_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF perp(-dir.y, dir.x);
    const float travel = 90.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.45f, B.y - dir.y * sc.halfB * 0.35f);
    const float ang = std::atan2(dir.y, dir.x);

    float u = clamp01(t / travel);
    float fade = clamp01(1.f - (t - travel) / 180.f);
    if (fade > 0.f) {
        PointF fist = lerp(A, hit, easeOut(u));
        // linhas de velocidade paralelas
        for (int i = 0; i < 9; ++i) {
            float lane = srnd(fx.seed, i, 1) * 10.f * k;
            float len = (0.4f + 0.5f * rnd(fx.seed, i, 2)) * L * u;
            PointF a(fist.x + perp.x * lane - dir.x * 6.f * k, fist.y + perp.y * lane - dir.y * 6.f * k);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, rgb(255, 230, 190), 0.85f * fade, false);
            cv.taper({ PointF(a.x, a.y + 1.f * k), PointF(b.x, b.y + 1.f * k) }, 3.f * k, 0.4f * k, rgb(150, 70, 30), 0.35f * fade, false);
        }
        // imagens repetidas do punho (fantasmas)
        for (int i = 3; i >= 0; --i) {
            PointF g = lerp(A, hit, easeOut(clamp01(u - i * 0.18f)));
            float al = (i == 0 ? 1.f : 0.45f - i * 0.1f) * fade;
            cv.disc(g, 8.f * k, 7.f * k, ang, rgb(120, 50, 20), 0.5f * al);
            cv.disc(g, 6.5f * k, 5.8f * k, ang, rgb(255, 150, 70), al, true);
        }
        cv.glow(fist, 3.f * k, WHITE, fade);
        // cone do estrondo atrás do punho
        for (int s = -1; s <= 1; s += 2) {
            PointF tip(fist.x + dir.x * 4.f * k, fist.y + dir.y * 4.f * k);
            PointF back(fist.x - dir.x * 16.f * k + perp.x * s * 11.f * k, fist.y - dir.y * 16.f * k + perp.y * s * 11.f * k);
            cv.taper({ tip, back }, 3.f * k, 0.6f * k, rgb(255, 240, 210), 0.8f * fade);
        }
        cv.light(fist, rgb(255, 150, 70), 2);
    }
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 380.f);
        if (h < 50.f) {
            cv.glow(hit, 22.f * k, rgb(255, 180, 90), 0.7f * (1.f - h / 50.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - h / 50.f);
        }
        // anéis do estrondo, de frente para o soco (achatados na direção do golpe)
        for (int r = 0; r < 2; ++r) {
            float rv = clamp01((h - r * 60.f) / 320.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            std::vector<PointF> arc;
            for (int i = 0; i <= 12; ++i) {
                float a = -PI * 0.5f + PI * i / 12.f;
                float rx = (3.f + 6.f * easeOut(rv)) * k, ry = (8.f + 18.f * easeOut(rv)) * k;
                PointF loc(std::cos(a) * rx, std::sin(a) * ry);
                arc.emplace_back(hit.x + dir.x * (loc.x + rv * 10.f * k) + perp.x * loc.y, hit.y + dir.y * (loc.x + rv * 10.f * k) + perp.y * loc.y);
            }
            cv.polyline(arc, 2.8f * k * (1.f - rv) + 0.6f * k, rgb(255, 210, 150), 0.85f * (1.f - rv));
        }
        cv.sparks(hit, fx.seed + 9, 7, h, 320.f, 0.16f, rgb(255, 180, 90), 0.3f);
        cv.light(hit, rgb(255, 160, 80), (int)(4 * (1.f - v)));
    }
}

// Meteor Assault: uma chuva de golpes em chamas cai do céu como meteoros em volta do alvo, abrindo crateras
void fxMv_meteor_assault(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const float area = std::max(1.f, (float)fx.size) * sc.S * 0.75f;
    const int N = 6;
    const float fall = 260.f;
    const PointF sky(-0.55f, -1.f);

    // sombra crescente da área sob ataque
    float out = clamp01((D - t) / 350.f);
    cv.shade(feetB, area * 1.1f, area * 0.5f, rgb(60, 30, 20), 0.18f * clamp01(t / 300.f) * out);

    for (int i = 0; i < N; ++i) {
        float start = i * 170.f;
        float a = t - start;
        if (a < 0.f) continue;
        PointF land;
        if (i == N - 1) land = feetB;
        else {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float rr = (0.35f + 0.65f * rnd(fx.seed, i, 2)) * area;
            land = PointF(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.5f);
        }
        float big = i == N - 1 ? 1.5f : 1.f;
        float dist = 150.f * k;
        PointF top(land.x - sky.x * dist, land.y + sky.y * dist);
        auto at = [&](float ms) { return lerp(top, land, easeIn(clamp01(ms / fall))); };
        if (a < fall) {
            PointF p = at(a);
            float u = a / fall;
            // sombra do meteoro no chão crescendo
            cv.shade(land, 10.f * k * big * u, 4.f * k * big * u, rgb(30, 20, 15), 0.35f * u);
            comet(cv, trailPath(at, a, 18.f, 10), 20.f * k * big, rgb(190, 60, 30), rgb(255, 150, 60), rgb(255, 240, 200), 0.95f);
            cv.disc(p, 7.f * k * big, 6.f * k * big, 0.f, rgb(110, 60, 40), 0.9f);
            cv.disc(p, 5.f * k * big, 4.5f * k * big, 0.f, rgb(255, 170, 70), 0.85f, true);
            cv.glow(p, 16.f * k * big, rgb(255, 120, 40), 0.5f);
            cv.light(p, rgb(255, 130, 50), 2);
            continue;
        }
        float h = a - fall;
        if (h > 900.f) continue;
        float v = clamp01(h / 500.f);
        float stay = clamp01((D - t) / 300.f);
        scorch(cv, land, 11.f * k * big, clamp01(h / 80.f) * stay, fx.seed + i);
        groundMark(cv, Mat::Ground, land, 13.f * k * big, 0.7f * clamp01(h / 80.f) * stay, fx.seed + i * 3);
        if (h < 70.f) {
            cv.glow(land, 30.f * k * big, rgb(255, 170, 80), 0.75f * (1.f - h / 70.f));
            cv.glow(land, 10.f * k * big, WHITE, 1.f - h / 70.f);
        }
        cv.ring(land, (6.f + 30.f * easeOut(v)) * k * big, 3.f * k * (1.f - v) + 0.8f * k, rgb(255, 160, 80), 0.8f * (1.f - v), 0.48f);
        for (int j = 0; j < 4; ++j) {
            float u = clamp01((h - j * 25.f) / 600.f);
            if (u <= 0.f) continue;
            float ang = j / 4.f * 2.f * PI + i;
            PointF p(land.x + std::cos(ang) * 14.f * k * big * easeOut(u), land.y + std::sin(ang) * 6.f * k * big * easeOut(u) - u * 12.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k * big, j + u, j, rgb(110, 95, 85), 0.5f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(land.x, land.y - 2.f * k), fx.seed + i * 13, h, 5, 600.f, 0.11f, 1.6f * big, 0.65f, land.y);
        cv.light(land, rgb(255, 130, 50), (int)(5 * (1.f - v)));
    }
}

// No Retreat: quem usa finca os pés: chão racha sob ele e uma aura vermelha de determinação pulsa e sobe pelo corpo
void fxMv_no_retreat(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    (void)cv;
    FxCanvas& s = *sc.self;
    const float k = s.k() * 1.4f;
    const float D = (float)fx.duration;
    const PointF A = sc.A;
    const PointF feetA(A.x, A.y + sc.halfA);
    const float out = clamp01((D - t) / 350.f);
    const float in = clamp01(t / 200.f);

    // pés fincados: rachaduras e anel de pó
    float st = t - 120.f;
    if (st >= 0.f) {
        float v = clamp01(st / 120.f);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
            float r = (12.f + 8.f * rnd(fx.seed, i, 2)) * k * easeOut(v);
            PointF mid(feetA.x + std::cos(ang + 0.2f) * r * 0.5f, feetA.y + std::sin(ang + 0.2f) * r * 0.22f);
            PointF e(feetA.x + std::cos(ang) * r, feetA.y + std::sin(ang) * r * 0.45f);
            s.polyline({ feetA, mid, e }, 2.6f * k, rgb(60, 40, 30), 0.65f * out, false);
        }
        float rv = clamp01(st / 450.f);
        s.ring(feetA, (8.f + 24.f * easeOut(rv)) * k, 2.6f * k * (1.f - rv) + 0.5f * k, rgb(255, 120, 80), 0.75f * (1.f - rv), 0.42f);
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((st - i * 10.f) / 520.f);
            if (u <= 0.f) continue;
            float ang = i / 6.f * 2.f * PI;
            PointF p(feetA.x + std::cos(ang) * (8.f + 14.f * easeOut(u)) * k, feetA.y + std::sin(ang) * (4.f + 6.f * easeOut(u)) * k - u * 5.f * k);
            s.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(190, 175, 155), 0.45f * bump(u), false);
        }
    }
    // aura: halo vermelho que bate como coração (dois pulsos)
    float beat = 0.f;
    for (int b = 0; b < 2; ++b) {
        float pb = t - (300.f + b * 450.f);
        if (pb >= 0.f && pb < 400.f) {
            float v = pb / 400.f;
            beat = std::max(beat, 1.f - v);
            s.ring(A, (sc.halfA * 0.8f + 26.f * k * easeOut(v)), 3.f * k * (1.f - v) + 0.6f * k, rgb(255, 80, 60), 0.8f * (1.f - v), 0.9f);
        }
    }
    s.glow(A, sc.halfA * 1.4f + 6.f * k * beat, rgb(230, 50, 40), (0.3f + 0.3f * beat) * in * out);
    s.groundLight(feetA, 26.f * k, rgb(255, 70, 50), 0.4f * in * out);
    // faixas de energia subindo pelo corpo
    for (int i = 0; i < 10; ++i) {
        float cyc = 520.f + 200.f * rnd(fx.seed, i, 3);
        float ph = std::fmod(t + rnd(fx.seed, i, 4) * cyc, cyc) / cyc;
        float x = A.x + srnd(fx.seed, i, 5) * sc.halfA * 0.9f;
        float y0 = feetA.y - ph * (sc.halfA * 2.4f);
        PointF a(x, y0), b(x, y0 + (10.f + 8.f * rnd(fx.seed, i, 6)) * k);
        float al = bump(ph) * in * out;
        s.taper({ a, b }, 3.2f * k, 0.6f * k, rgb(255, 90, 60), 0.85f * al);
        s.glow(a, 2.f * k, rgb(255, 220, 190), 0.7f * al);
    }
    s.light(A, rgb(255, 70, 50), (int)(3 + 2 * beat));
}

// Power-Up Punch: soco laranja que acerta o alvo e, logo depois, setas de força sobem em volta de quem usou (ataque sobe)
void fxMv_power_up_punch(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const float travel = 170.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    const float ang = std::atan2(dir.y, dir.x);

    auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / travel))); };
    if (t < travel) {
        PointF p = at(t);
        comet(cv, trailPath(at, t, 14.f, 8), 14.f * k, rgb(200, 90, 30), rgb(255, 160, 70), rgb(255, 235, 200), 0.85f);
        cv.disc(p, 8.f * k, 7.f * k, ang, rgb(120, 55, 20), 0.6f);
        cv.disc(p, 6.5f * k, 5.8f * k, ang, rgb(255, 160, 70), 1.f, true);
        cv.glow(p, 3.f * k, WHITE, 1.f);
        cv.light(p, rgb(255, 150, 70), 2);
    }
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 400.f);
        if (h < 60.f) {
            cv.glow(hit, 22.f * k, rgb(255, 170, 70), 0.75f * (1.f - h / 60.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - h / 60.f);
        }
        cv.ring(hit, (5.f + 22.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(255, 180, 90), 0.8f * (1.f - v), 0.7f);
        for (int i = 0; i < 6; ++i) {
            float a = i / 6.f * 2.f * PI + 0.5f;
            float r0 = (5.f + 5.f * easeOut(v)) * k, r1 = (12.f + 14.f * easeOut(v)) * k;
            cv.taper({ PointF(hit.x + std::cos(a) * r1, hit.y + std::sin(a) * r1), PointF(hit.x + std::cos(a) * r0, hit.y + std::sin(a) * r0) },
                     3.f * k, 0.6f * k, rgb(255, 200, 110), 0.9f * (1.f - v));
        }
        cv.sparks(hit, fx.seed + 4, 6, h, 360.f, 0.12f, rgb(255, 180, 80), 0.4f);
        cv.light(hit, rgb(255, 150, 60), (int)(4 * (1.f - v)));
    }
    // força volta para quem socou: setas em V subindo em volta do corpo
    float g = t - travel - 120.f;
    if (g >= 0.f) {
        FxCanvas& s = *sc.self;
        const float ks = s.k() * 1.4f;
        float out = clamp01((D - t) / 250.f);
        s.glow(A, sc.halfA * 1.3f, rgb(255, 140, 50), 0.35f * clamp01(g / 150.f) * out);
        for (int i = 0; i < 4; ++i) {
            float u = clamp01((g - i * 90.f) / 480.f);
            if (u <= 0.f || u >= 1.f) continue;
            float x = A.x + (i % 2 ? 1.f : -1.f) * sc.halfA * (0.5f + 0.3f * rnd(fx.seed, i, 7));
            float y = A.y + sc.halfA * 0.6f - u * sc.halfA * 1.8f;
            float w = 6.f * ks;
            float al = bump(u) * out;
            std::vector<PointF> chev = { PointF(x - w, y + w * 0.8f), PointF(x, y), PointF(x + w, y + w * 0.8f) };
            s.polyline(chev, 4.f * ks, rgb(150, 60, 20), 0.5f * al, false);
            s.polyline(chev, 3.f * ks, rgb(255, 170, 70), 0.95f * al);
        }
        s.light(A, rgb(255, 150, 60), 2);
    }
}

// Revenge: quem usa absorve a dor numa aura carmesim que se fecha nele e devolve num soco vermelho pesado
void fxMv_revenge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const float charge = 450.f, travel = 150.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    const Color crim = rgb(200, 25, 40);

    // aura carmesim se fechando em quem usa
    if (t < charge + 100.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 100.f);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + u * 1.5f;
            float r = (1.f - easeIn(u)) * 30.f * k + sc.halfA * 0.6f;
            PointF p(A.x + std::cos(ang) * r, A.y + std::sin(ang) * r * 0.8f);
            cv.cloud(p, (6.f - 3.f * u) * k, i + u * 2.f, i, rgb(60, 10, 15), 0.45f * fade, false);
            cv.cloud(p, (4.f - 2.f * u) * k, i + u * 2.f, i + 1, crim, 0.6f * fade, true);
        }
        cv.glow(A, sc.halfA * (0.8f + 0.6f * u), crim, 0.5f * u * fade);
        cv.light(A, crim, (int)(3 * u));
    }
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / travel))); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 12.f, 9), 20.f * k, rgb(90, 10, 20), crim, rgb(255, 190, 180), 0.95f);
        cv.disc(p, 9.f * k, 8.f * k, 0.f, rgb(70, 10, 15), 0.7f);
        cv.disc(p, 7.f * k, 6.5f * k, 0.f, rgb(240, 50, 50), 1.f, true);
        cv.glow(p, 3.f * k, WHITE, 1.f);
        cv.light(p, crim, 3);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 70.f) {
            cv.glow(hit, 30.f * k, rgb(255, 60, 60), 0.75f * (1.f - h / 70.f));
            cv.glow(hit, 10.f * k, WHITE, 1.f - h / 70.f);
        }
        for (int r = 0; r < 2; ++r) {
            float rv = clamp01((h - r * 80.f) / 380.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            cv.ring(hit, (6.f + 28.f * easeOut(rv)) * k, 3.4f * k * (1.f - rv) + 0.6f * k, r ? rgb(120, 10, 25) : rgb(255, 70, 70), 0.85f * (1.f - rv), 0.75f);
        }
        // estilhaços de energia vermelha
        for (int i = 0; i < 8; ++i) {
            float ang = rnd(fx.seed, i, 2) * 2.f * PI;
            float sp = (0.6f + 0.4f * rnd(fx.seed, i, 3));
            float r = easeOut(v) * 30.f * k * sp;
            PointF p(hit.x + std::cos(ang) * r, hit.y + std::sin(ang) * r);
            cv.disc(p, 3.5f * k, 1.4f * k, ang, rgb(255, 80, 70), (1.f - v) * out, true);
        }
        cv.shade(PointF(B.x, B.y + sc.halfB), 14.f * k, 5.f * k, rgb(90, 10, 15), 0.3f * (1.f - v));
        cv.light(hit, crim, (int)(5 * (1.f - v)));
    }
}

// Reversal: espiral laranja-rosada gira ao contrário em volta de quem usa e dispara como broca em hélice até o alvo
void fxMv_reversal(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF perp(-dir.y, dir.x);
    const float charge = 420.f, travel = 200.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.3f, B.y - dir.y * sc.halfB * 0.2f);
    const Color c1 = rgb(255, 140, 90), c2 = rgb(255, 90, 150);

    if (t < charge + 80.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 80.f);
        // dois anéis girando em sentidos opostos, fechando
        for (int r = 0; r < 2; ++r) {
            float rr = (sc.halfA * 1.1f + 10.f * k) * (1.f - 0.55f * easeIn(u));
            float spin = (r ? -1.f : 1.f) * t * 0.012f;
            std::vector<PointF> arc;
            for (int i = 0; i <= 10; ++i) {
                float a = spin + i * 0.22f;
                arc.emplace_back(A.x + std::cos(a) * rr, A.y + std::sin(a) * rr * (r ? 0.5f : 0.9f));
            }
            cv.taper(arc, 5.f * k, 1.f * k, r ? c2 : c1, 0.9f * fade);
            std::vector<PointF> arc2;
            for (int i = 0; i <= 10; ++i) {
                float a = spin + PI + i * 0.22f;
                arc2.emplace_back(A.x + std::cos(a) * rr, A.y + std::sin(a) * rr * (r ? 0.5f : 0.9f));
            }
            cv.taper(arc2, 5.f * k, 1.f * k, r ? c2 : c1, 0.9f * fade);
        }
        cv.glow(A, sc.halfA * 0.9f, c1, 0.4f * u * fade);
        cv.light(A, c1, 2);
    }
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        float u = easeIn(a / travel);
        PointF head = lerp(A, hit, u);
        // hélice de duas fitas em volta do caminho
        for (int s = 0; s < 2; ++s) {
            std::vector<PointF> strand;
            for (int i = 0; i <= 12; ++i) {
                float w = u - i * 0.04f;
                if (w < 0.f) break;
                PointF c = lerp(A, hit, w);
                float tw = std::sin(w * 26.f + s * PI) * 7.f * k;
                strand.emplace_back(c.x + perp.x * tw, c.y + perp.y * tw);
            }
            if (strand.size() >= 2) cv.taper(strand, 5.f * k, 1.f * k, s ? c2 : c1, 0.95f);
        }
        cv.glow(head, 10.f * k, c1, 0.6f);
        cv.glow(head, 4.f * k, WHITE, 1.f);
        cv.light(head, c1, 2);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 460.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 60.f) {
            cv.glow(hit, 26.f * k, c1, 0.75f * (1.f - h / 60.f));
            cv.glow(hit, 9.f * k, WHITE, 1.f - h / 60.f);
        }
        // redemoinho que abre girando ao contrário
        for (int r = 0; r < 3; ++r) {
            float rr = (6.f + (12.f + r * 7.f) * easeOut(v)) * k;
            std::vector<PointF> arc;
            for (int i = 0; i <= 8; ++i) {
                float an = -t * 0.01f * (r % 2 ? -1.f : 1.f) + r * 2.1f + i * 0.3f;
                arc.emplace_back(hit.x + std::cos(an) * rr, hit.y + std::sin(an) * rr * 0.75f);
            }
            cv.taper(arc, 4.f * k, 0.8f * k, r % 2 ? c2 : c1, 0.85f * (1.f - v) * out);
        }
        cv.sparks(hit, fx.seed + 6, 7, h, 380.f, 0.13f, c2, 0.4f);
        cv.light(hit, c1, (int)(4 * (1.f - v)));
    }
}

// Rock Smash: uma rocha surge na frente do alvo e o soco a estilhaça: rachaduras, cascalho voando e pó cinza
void fxMv_rock_smash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const float travel = 170.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.45f, B.y - dir.y * sc.halfB * 0.3f + 2.f * k);
    const PointF feetB(B.x, B.y + sc.halfB);

    // rocha inteira antes do soco
    if (t < travel) {
        float in = clamp01(t / 80.f);
        cv.shade(PointF(hit.x, feetB.y), 12.f * k, 4.f * k, rgb(30, 25, 20), 0.35f * in);
        cv.disc(hit, 11.f * k, 9.5f * k, 0.3f, rgb(70, 62, 56), in);
        cv.disc(PointF(hit.x - 1.f * k, hit.y - 1.f * k), 9.5f * k, 8.f * k, 0.3f, rgb(140, 128, 116), in);
        cv.disc(PointF(hit.x - 3.f * k, hit.y - 3.f * k), 4.f * k, 3.f * k, 0.3f, rgb(190, 180, 168), 0.7f * in);
        // punho chegando
        auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / travel))); };
        PointF p = at(t);
        cv.taper(trailPath(at, t, 14.f, 7), 11.f * k, 2.f * k, rgb(230, 130, 60), 0.6f);
        cv.disc(p, 7.f * k, 6.f * k, 0.f, rgb(110, 50, 20), 0.6f);
        cv.disc(p, 5.8f * k, 5.f * k, 0.f, rgb(255, 160, 80), 1.f, true);
    }
    float h = t - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 400.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 60.f) {
            cv.glow(hit, 22.f * k, rgb(255, 200, 140), 0.7f * (1.f - h / 60.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - h / 60.f);
        }
        // rachaduras na rocha antes de ela sumir
        if (h < 140.f) {
            float fa = 1.f - h / 140.f;
            cv.disc(hit, 11.f * k, 9.5f * k, 0.3f, rgb(120, 110, 100), 0.8f * fa);
            for (int i = 0; i < 5; ++i) {
                float ang = i / 5.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.4f;
                PointF e(hit.x + std::cos(ang) * 11.f * k, hit.y + std::sin(ang) * 9.f * k);
                cv.polyline(jagged(hit, e, fx.seed + i, 2.f * k, 3), 2.5f * k, rgb(40, 34, 30), fa, false);
            }
        }
        burst(cv, Mat::Rock, fx.color, hit, fx.seed + 3, h, 10, 620.f, 0.13f, 2.2f, 0.5f, feetB.y);
        for (int i = 0; i < 6; ++i) {
            float u = clamp01((h - i * 12.f) / 620.f);
            if (u <= 0.f) continue;
            float ang = i / 6.f * 2.f * PI;
            PointF p(hit.x + std::cos(ang) * 16.f * k * easeOut(u), hit.y + std::sin(ang) * 10.f * k * easeOut(u) - u * 6.f * k);
            cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(150, 142, 134), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
        }
        groundMark(cv, Mat::Rock, PointF(hit.x, feetB.y), 12.f * k, clamp01(h / 120.f) * out, fx.seed);
        cv.light(hit, rgb(255, 180, 110), (int)(3 * (1.f - v)));
    }
}

// Rolling Kick: quem usa gira e a perna vira um disco de movimento que corre até o alvo e acerta de lado
void fxMv_rolling_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const float spinEnd = 480.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.3f, B.y);

    if (t < spinEnd + 120.f) {
        float u = clamp01(t / spinEnd);
        float fade = clamp01(1.f - (t - spinEnd) / 120.f);
        PointF c = lerp(A, hit, easeIn(clamp01((u - 0.45f) / 0.55f)) * 0.75f);
        float R = std::max(16.f * k, sc.halfA * 1.1f);
        float spin = t * 0.03f;
        // perna em giro: arco com cabeça quente e rastro
        std::vector<PointF> arc;
        for (int i = 0; i <= 14; ++i) {
            float a = spin - i * 0.28f;
            arc.emplace_back(c.x + std::cos(a) * R, c.y + std::sin(a) * R * 0.45f);
        }
        cv.taper(arc, 12.f * k, 1.5f * k, rgb(140, 55, 20), 0.5f * fade, false);
        cv.taper(arc, 9.f * k, 1.f * k, rgb(255, 160, 70), 0.9f * fade);
        cv.glow(arc[0], 5.f * k, rgb(255, 230, 190), fade);
        // linhas de ar circulando por fora
        for (int s = 0; s < 3; ++s) {
            std::vector<PointF> w;
            float rr = R * (1.25f + s * 0.15f);
            for (int i = 0; i <= 5; ++i) {
                float a = spin * 0.9f + s * 2.1f - i * 0.2f;
                w.emplace_back(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.45f - 4.f * k);
            }
            cv.taper(w, 3.f * k, 0.5f * k, rgb(235, 225, 210), 0.6f * fade, false);
            cv.taper(w, 3.4f * k, 0.6f * k, rgb(110, 100, 90), 0.25f * fade, false);
        }
        cv.cloud(PointF(c.x, c.y + sc.halfA * 0.8f), (8.f + 4.f * u) * k, t * 0.01f, 1, rgb(196, 182, 160), 0.3f * fade, false);
        cv.light(c, rgb(255, 150, 70), 2);
    }
    float h = t - spinEnd;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 60.f) {
            cv.glow(hit, 22.f * k, rgb(255, 180, 90), 0.7f * (1.f - h / 60.f));
            cv.glow(hit, 8.f * k, WHITE, 1.f - h / 60.f);
        }
        // crescente de impacto lateral
        std::vector<PointF> cres;
        float base = std::atan2(-dir.y, -dir.x);
        for (int i = 0; i <= 9; ++i) {
            float a = base - 1.1f + 2.2f * i / 9.f;
            float rr = (9.f + 14.f * easeOut(v)) * k;
            cres.emplace_back(hit.x + std::cos(a) * rr, hit.y + std::sin(a) * rr);
        }
        cv.polyline(cres, 3.2f * k * (1.f - v) + 0.6f * k, rgb(255, 190, 110), 0.85f * (1.f - v));
        cv.sparks(hit, fx.seed + 2, 7, h, 380.f, 0.13f, rgb(255, 170, 80), 0.45f);
        burst(cv, Mat::Ground, fx.color, PointF(B.x, B.y + sc.halfB), fx.seed + 5, h, 5, 480.f, 0.08f, 1.4f, 0.6f, B.y + sc.halfB);
        cv.light(hit, rgb(255, 150, 70), (int)(4 * (1.f - v) * out));
    }
}

// Sacred Sword: uma lâmina de luz dourada com fio azul se forma sobre o alvo e corta na diagonal, deixando o risco do corte
void fxMv_sacred_sword(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const float form = 240.f, cut = 130.f;
    const float bl = std::max(34.f * k, sc.halfB * 2.4f); // comprimento da lâmina
    const Color gold = rgb(255, 222, 130), edge = rgb(110, 180, 255);
    const float ang = -PI * 0.25f - PI * 0.5f; // lâmina inclinada, ponta para cima-esquerda
    const PointF ax(std::cos(ang), std::sin(ang));
    const PointF nx(-ax.y, ax.x);

    auto blade = [&](const PointF& c, float al) {
        PointF tip(c.x + ax.x * bl * 0.5f, c.y + ax.y * bl * 0.5f);
        PointF hilt(c.x - ax.x * bl * 0.5f, c.y - ax.y * bl * 0.5f);
        cv.taper({ tip, hilt }, 3.f * k, 9.f * k, rgb(30, 60, 120), 0.45f * al, false);
        cv.taper({ tip, hilt }, 2.f * k, 7.f * k, edge, 0.9f * al);
        cv.taper({ tip, hilt }, 1.f * k, 3.5f * k, gold, al);
        // guarda
        PointF g0(hilt.x + nx.x * 7.f * k, hilt.y + nx.y * 7.f * k), g1(hilt.x - nx.x * 7.f * k, hilt.y - nx.y * 7.f * k);
        cv.line(g0, g1, 3.f * k, gold, al);
        cv.glow(tip, 4.f * k, WHITE, al);
    };

    // a lâmina se forma acima-direita do alvo com brilhos convergindo
    PointF start(B.x + nx.x * 22.f * k, B.y + nx.y * 22.f * k - 6.f * k);
    PointF finish(B.x - nx.x * 22.f * k, B.y - nx.y * 22.f * k + 6.f * k);
    if (t < form) {
        float u = t / form;
        for (int i = 0; i < 8; ++i) {
            float a = rnd(fx.seed, i, 1) * 2.f * PI;
            float r = (1.f - easeOut(u)) * 30.f * k;
            PointF p(start.x + std::cos(a) * r, start.y + std::sin(a) * r);
            cv.glow(p, 2.5f * k, gold, 0.8f * u);
        }
        blade(start, easeIn(u));
        cv.light(start, gold, 2);
    }
    float a = t - form;
    if (a >= 0.f && a < cut + 90.f) {
        float u = easeIn(clamp01(a / cut));
        float fade = clamp01(1.f - (a - cut) / 90.f);
        PointF c = lerp(start, finish, u);
        // rastro do corte (arco de luz)
        for (int i = 1; i <= 4; ++i) {
            PointF g = lerp(start, finish, std::max(0.f, u - i * 0.12f));
            cv.taper({ PointF(g.x + ax.x * bl * 0.45f, g.y + ax.y * bl * 0.45f), PointF(g.x - ax.x * bl * 0.4f, g.y - ax.y * bl * 0.4f) },
                     5.f * k, 5.f * k, edge, 0.18f * fade * (5 - i) / 4.f);
        }
        blade(c, fade);
        cv.light(c, gold, 3);
    }
    float h = a - cut * 0.6f;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        float out = clamp01((D - t) / 200.f);
        // risco do corte atravessando o alvo
        float len = bl * 0.6f * easeOut(clamp01(h / 60.f));
        PointF c0(B.x + ax.x * len, B.y + ax.y * len), c1(B.x - ax.x * len, B.y - ax.y * len);
        float sep = easeOut(v) * 3.f * k;
        cv.line(PointF(c0.x + nx.x * sep, c0.y + nx.y * sep), PointF(c1.x + nx.x * sep, c1.y + nx.y * sep), 3.f * k, edge, 0.9f * (1.f - v) * out);
        cv.line(PointF(c0.x - nx.x * sep, c0.y - nx.y * sep), PointF(c1.x - nx.x * sep, c1.y - nx.y * sep), 2.5f * k, gold, (1.f - v) * out);
        if (h < 70.f) {
            cv.glow(B, 24.f * k, gold, 0.7f * (1.f - h / 70.f));
            cv.glow(B, 8.f * k, WHITE, 1.f - h / 70.f);
        }
        // brilhos se soltando do corte
        for (int i = 0; i < 8; ++i) {
            float w = srnd(fx.seed, i, 2);
            PointF p(B.x + ax.x * w * len + nx.x * srnd(fx.seed, i, 3) * 10.f * k * v, B.y + ax.y * w * len - v * 14.f * k * rnd(fx.seed, i, 4));
            cv.disc(p, 2.4f * k, 2.4f * k, PI * 0.25f, i % 2 ? gold : edge, bump(v) * out, true);
        }
        cv.light(B, gold, (int)(4 * (1.f - v)));
    }
}

// Seismic Toss: o alvo é envolvido em energia, erguido bem alto e arremessado contra o chão: tremor, rachaduras e poeira
void fxMv_seismic_toss(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float lift = 520.f, drop = 220.f;
    const float H = std::max(70.f * k, sc.halfB * 4.f);
    const Color en = rgb(255, 140, 60);

    float y;
    if (t < lift) y = B.y - easeOut(t / lift) * H;
    else y = B.y - H + easeIn(clamp01((t - lift) / drop)) * (H + sc.halfB * 0.6f);
    PointF ball(B.x, y);

    if (t < lift + drop) {
        float g = clamp01(t / 120.f);
        // sombra no chão que diminui quanto mais alto
        float hgt = (B.y - y) / H;
        cv.shade(feetB, (14.f - 6.f * hgt) * k, (5.f - 2.f * hgt) * k, rgb(30, 25, 20), 0.45f * g);
        if (t < lift) {
            // laço de energia: anéis girando em volta do alvo enquanto sobe
            for (int r = 0; r < 2; ++r) {
                float tilt = r ? 0.35f : 0.75f;
                cv.ring(ball, sc.halfB * 1.1f + 4.f * k, 3.f * k, en, 0.75f * g, tilt, 0.08f, t * 0.01f + r);
            }
            // poeira levantando no ponto de partida
            for (int i = 0; i < 5; ++i) {
                float u = clamp01((t - i * 30.f) / 500.f);
                if (u <= 0.f) continue;
                PointF p(feetB.x + srnd(fx.seed, i, 1) * 14.f * k, feetB.y - u * 16.f * k);
                cv.cloud(p, (4.f + 6.f * u) * k, i + u, i, rgb(196, 182, 160), 0.45f * bump(u), false);
            }
            // riscos de subida
            for (int i = 0; i < 5; ++i) {
                float x = ball.x + srnd(fx.seed, i, 2) * sc.halfB;
                cv.taper({ PointF(x, ball.y + sc.halfB * 0.6f), PointF(x, ball.y + sc.halfB * 0.6f + 18.f * k) }, 2.6f * k, 0.4f * k, rgb(255, 210, 150), 0.6f * g);
            }
            cv.glow(ball, sc.halfB * 1.4f, en, 0.45f * g);
        } else {
            auto at = [&](float ms) {
                float u = clamp01(ms / drop);
                return PointF(B.x, B.y - H + easeIn(u) * (H + sc.halfB * 0.6f));
            };
            float a = t - lift;
            comet(cv, trailPath(at, a, 16.f, 9), sc.halfB * 1.6f, rgb(190, 60, 20), en, rgb(255, 235, 200), 0.85f);
            cv.glow(ball, sc.halfB * 1.2f, en, 0.6f);
        }
        cv.glow(ball, sc.halfB * 0.6f, rgb(255, 230, 190), 0.55f * g);
        cv.light(ball, en, 3);
    }
    float h = t - lift - drop;
    if (h >= 0.f) {
        float v = clamp01(h / 600.f);
        float out = clamp01((D - t) / 300.f);
        groundMark(cv, Mat::Ground, feetB, 20.f * k, clamp01(h / 100.f) * out, fx.seed);
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + srnd(fx.seed, i, 3) * 0.3f;
            float r = (20.f + 12.f * rnd(fx.seed, i, 4)) * k * easeOut(clamp01(h / 120.f));
            PointF e(feetB.x + std::cos(ang) * r, feetB.y + std::sin(ang) * r * 0.45f);
            cv.polyline(jagged(feetB, e, fx.seed + i * 7, 3.f * k, 4), 3.f * k, rgb(55, 40, 30), 0.75f * out, false);
        }
        if (h < 80.f) {
            cv.glow(feetB, 36.f * k, en, 0.8f * (1.f - h / 80.f));
            cv.glow(feetB, 12.f * k, WHITE, 1.f - h / 80.f);
        }
        for (int r = 0; r < 3; ++r) {
            float rv = clamp01((h - r * 90.f) / 480.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            cv.ring(feetB, (10.f + 44.f * easeOut(rv)) * k, 3.4f * k * (1.f - rv) + 0.8f * k, r ? rgb(200, 150, 100) : rgb(255, 170, 90), 0.8f * (1.f - rv), 0.42f);
        }
        for (int i = 0; i < 10; ++i) {
            float u = clamp01((h - (i % 3) * 25.f) / 800.f);
            if (u <= 0.f) continue;
            float ang = i / 10.f * 2.f * PI;
            PointF p(feetB.x + std::cos(ang) * (8.f + 30.f * easeOut(u)) * k, feetB.y + std::sin(ang) * (4.f + 13.f * easeOut(u)) * k - u * 10.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, i + u, i, rgb(190, 176, 154), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 9, h, 9, 650.f, 0.12f, 1.8f, 0.7f, feetB.y);
        cv.light(feetB, en, (int)(5 * (1.f - v)));
    }
}

// Sky Uppercut: soco que sobe em coluna de vento azul e branco, acerta o queixo do alvo e continua rumo ao céu
void fxMv_sky_uppercut(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const PointF chin(B.x, B.y - sc.halfB * 0.4f);
    const float rise = 300.f;
    const float top = B.y - sc.halfB - 70.f * k;
    const Color sky = rgb(110, 180, 255), core = rgb(255, 200, 120);

    // carga: poeira e brilho rente ao chão
    if (t < 140.f) {
        float u = t / 140.f;
        cv.groundLight(feetB, 18.f * k, sky, 0.5f * u);
        for (int i = 0; i < 4; ++i) {
            float ang = i / 4.f * 2.f * PI + u;
            cv.cloud(PointF(feetB.x + std::cos(ang) * 10.f * k * (1.f - u), feetB.y + std::sin(ang) * 4.f * k), 5.f * k, (float)i, i, rgb(196, 184, 166), 0.4f * u, false);
        }
    }
    float a = t - 100.f;
    if (a >= 0.f && a < rise + 220.f) {
        float u = clamp01(a / rise);
        float fade = clamp01(1.f - (a - rise) / 220.f);
        float headY = feetB.y + (top - feetB.y) * easeOut(u);
        PointF head(B.x, headY);
        // coluna de vento: faixa afunilada do punho até o chão
        cv.taper({ head, PointF(B.x, (head.y + feetB.y) * 0.5f), feetB }, 18.f * k, 6.f * k, sky, 0.5f * fade);
        cv.taper({ head, PointF(B.x, (head.y + feetB.y) * 0.5f), feetB }, 8.f * k, 2.f * k, core, 0.8f * fade);
        // fitas de vento em espiral subindo
        for (int s = 0; s < 2; ++s) {
            std::vector<PointF> spiral;
            for (int i = 0; i <= 12; ++i) {
                float yy = head.y + i * (feetB.y - head.y) / 12.f;
                float w = std::sin(i * 0.9f + t * 0.03f + s * PI) * (8.f + i * 0.6f) * k;
                spiral.emplace_back(B.x + w, yy);
            }
            cv.taper(spiral, 3.6f * k, 0.6f * k, s ? rgb(230, 245, 255) : sky, 0.75f * fade);
        }
        cv.disc(head, 7.f * k, 8.f * k, 0.f, rgb(120, 55, 20), 0.6f * fade);
        cv.disc(head, 6.f * k, 7.f * k, 0.f, core, fade, true);
        cv.glow(head, 3.f * k, WHITE, fade);
        cv.light(head, sky, 3);
    }
    // acerto no queixo
    float hitT = 100.f + rise * 0.35f;
    float h = t - hitT;
    if (h >= 0.f) {
        float v = clamp01(h / 420.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 60.f) {
            cv.glow(chin, 24.f * k, sky, 0.75f * (1.f - h / 60.f));
            cv.glow(chin, 8.f * k, WHITE, 1.f - h / 60.f);
        }
        for (int i = 0; i < 6; ++i) {
            float ang = -PI * 0.5f + (i - 2.5f) * 0.4f;
            float r0 = (5.f + 6.f * easeOut(v)) * k, r1 = (14.f + 18.f * easeOut(v)) * k;
            cv.taper({ PointF(chin.x + std::cos(ang) * r1, chin.y + std::sin(ang) * r1), PointF(chin.x + std::cos(ang) * r0, chin.y + std::sin(ang) * r0) },
                     3.f * k, 0.6f * k, rgb(200, 230, 255), 0.9f * (1.f - v) * out);
        }
        cv.ring(chin, (5.f + 20.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.6f * k, sky, 0.75f * (1.f - v), 0.45f);
        cv.sparks(chin, fx.seed + 3, 7, h, 380.f, 0.14f, sky, 0.85f, 0.0004f);
        cv.light(chin, sky, (int)(4 * (1.f - v)));
    }
}

// Storm Throw: redemoinho de vento gira em volta do alvo e três arremessos batem no chão da área com poeira e tranco
void fxMv_storm_throw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF feetB(B.x, B.y + sc.halfB);
    const float area = std::max(1.f, (float)fx.size) * sc.S * 0.7f;
    const Color wind = rgb(200, 225, 240), fist = rgb(255, 150, 70);
    const float out = clamp01((D - t) / 300.f);

    // redemoinho em volta do alvo
    float wv = clamp01(t / 200.f) * clamp01((900.f - t) / 300.f);
    if (wv > 0.f) {
        for (int s = 0; s < 4; ++s) {
            float rr = area * (0.5f + 0.15f * s);
            std::vector<PointF> arc;
            for (int i = 0; i <= 10; ++i) {
                float a = t * 0.012f + s * 1.6f - i * 0.2f;
                arc.emplace_back(feetB.x + std::cos(a) * rr, feetB.y - s * 8.f * k + std::sin(a) * rr * 0.4f);
            }
            cv.taper(arc, 4.f * k, 0.6f * k, rgb(90, 110, 130), 0.3f * wv, false);
            cv.taper(arc, 3.f * k, 0.5f * k, wind, 0.75f * wv);
        }
        for (int i = 0; i < 6; ++i) {
            float a = t * 0.01f + i * 1.05f;
            PointF p(feetB.x + std::cos(a) * area * 0.7f, feetB.y + std::sin(a) * area * 0.28f - 4.f * k);
            cv.cloud(p, 7.f * k, a, i, rgb(196, 184, 166), 0.3f * wv, false);
        }
    }
    // três arremessos em pontos diferentes da área
    for (int j = 0; j < 3; ++j) {
        float start = 250.f + j * 220.f;
        float a = t - start;
        if (a < 0.f) continue;
        PointF land;
        if (j == 2) land = feetB;
        else {
            float ang = rnd(fx.seed, j, 1) * 2.f * PI;
            float rr = (0.4f + 0.5f * rnd(fx.seed, j, 2)) * area;
            land = PointF(feetB.x + std::cos(ang) * rr, feetB.y + std::sin(ang) * rr * 0.45f);
        }
        const float fall = 150.f;
        PointF top(land.x + (j % 2 ? 30.f : -30.f) * k, land.y - 60.f * k);
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / fall));
            PointF p = lerp(top, land, u);
            p.x += std::sin(u * PI) * 14.f * k * (j % 2 ? 1.f : -1.f);
            return p;
        };
        if (a < fall) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 14.f, 8), 14.f * k, 2.f * k, wind, 0.7f);
            cv.glow(p, 9.f * k, fist, 0.6f);
            cv.glow(p, 3.f * k, WHITE, 1.f);
            continue;
        }
        float h = a - fall;
        if (h > 700.f) continue;
        float v = clamp01(h / 450.f);
        if (h < 60.f) cv.glow(land, 22.f * k, fist, 0.7f * (1.f - h / 60.f));
        cv.ring(land, (6.f + 24.f * easeOut(v)) * k, 3.f * k * (1.f - v) + 0.6f * k, rgb(255, 190, 120), 0.8f * (1.f - v), 0.45f);
        groundMark(cv, Mat::Ground, land, 11.f * k, clamp01(h / 100.f) * out, fx.seed + j);
        for (int i = 0; i < 5; ++i) {
            float u = clamp01((h - i * 15.f) / 560.f);
            if (u <= 0.f) continue;
            float ang = i / 5.f * 2.f * PI + j;
            PointF p(land.x + std::cos(ang) * 14.f * k * easeOut(u), land.y + std::sin(ang) * 6.f * k * easeOut(u) - u * 7.f * k);
            cv.cloud(p, (5.f + 7.f * u) * k, i + u, i, rgb(196, 182, 160), 0.5f * bump(u), false);
        }
        burst(cv, Mat::Ground, fx.color, land, fx.seed + j * 17, h, 4, 450.f, 0.08f, 1.4f, 0.6f, land.y + 1.f * k);
        cv.light(land, fist, (int)(3 * (1.f - v)));
    }
}

// Submission: os dois rolam embolados numa bola de poeira e golpes que vai e volta até o alvo; no fim, tranco vermelho em quem usou
void fxMv_submission(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const float roll = 900.f;
    const float R = std::max(14.f * k, std::max(sc.halfA, sc.halfB) * 0.9f);

    if (t < roll + 120.f) {
        float u = clamp01(t / roll);
        float fade = clamp01(1.f - (t - roll) / 120.f);
        // vai e volta três vezes entre perto de quem usa e o alvo
        float w = 0.55f + 0.45f * std::sin(u * 3.f * 2.f * PI - PI * 0.5f) * 1.f;
        PointF c = lerp(A, B, 0.35f + 0.65f * w);
        c.y -= std::fabs(std::sin(u * 6.f * PI)) * 6.f * k;
        float spin = t * 0.025f;
        cv.shade(PointF(c.x, c.y + R * 0.9f), R * 1.1f, R * 0.35f, rgb(40, 30, 25), 0.35f * fade);
        // bola de poeira girando
        for (int i = 0; i < 6; ++i) {
            float a = spin + i / 6.f * 2.f * PI;
            PointF p(c.x + std::cos(a) * R * 0.55f, c.y + std::sin(a) * R * 0.45f);
            cv.cloud(p, R * 0.6f, a, i, rgb(186, 170, 148), 0.55f * fade, false);
        }
        // braços e pernas como riscos laranja girando
        for (int i = 0; i < 4; ++i) {
            float a = -spin * 1.3f + i * PI * 0.5f;
            std::vector<PointF> arc;
            for (int j = 0; j <= 5; ++j) {
                float aa = a - j * 0.25f;
                arc.emplace_back(c.x + std::cos(aa) * R * 0.8f, c.y + std::sin(aa) * R * 0.7f);
            }
            cv.taper(arc, 4.f * k, 0.8f * k, rgb(255, 150, 70), 0.85f * fade);
        }
        // estrelinhas de pancada quando encosta no alvo
        if (w > 0.92f) cv.glow(B, 16.f * k, rgb(255, 190, 110), 0.6f * fade * (w - 0.92f) / 0.08f);
        cv.light(c, rgb(255, 150, 70), 1);
    }
    // pancadas no alvo
    for (int j = 0; j < 3; ++j) {
        float hitT = (j + 0.5f) / 3.f * roll;
        float h = t - hitT;
        if (h < 0.f || h > 400.f) continue;
        float v = h / 400.f;
        cv.ring(B, (5.f + 18.f * easeOut(v)) * k, 2.8f * k * (1.f - v) + 0.5f * k, rgb(255, 180, 100), 0.75f * (1.f - v), 0.65f);
        burst(cv, Mat::Ground, fx.color, PointF(B.x, B.y + sc.halfB), fx.seed + j * 7, h, 4, 400.f, 0.07f, 1.3f, 0.6f, B.y + sc.halfB);
    }
    // recuo: tranco vermelho em quem usou
    float r = t - roll;
    if (r >= 0.f) {
        float v = clamp01(r / 380.f);
        float out = clamp01((D - t) / 200.f);
        cv.glow(A, sc.halfA * 1.1f, rgb(220, 40, 40), 0.55f * (1.f - v) * out);
        for (int i = 0; i < 5; ++i) {
            float ang = i / 5.f * 2.f * PI + 0.3f;
            float r0 = sc.halfA * 0.5f, r1 = sc.halfA * 0.5f + (8.f + 10.f * easeOut(v)) * k;
            cv.taper({ PointF(A.x + std::cos(ang) * r1, A.y + std::sin(ang) * r1), PointF(A.x + std::cos(ang) * r0, A.y + std::sin(ang) * r0) },
                     2.8f * k, 0.5f * k, rgb(255, 80, 70), 0.8f * (1.f - v) * out);
        }
    }
}

// Superpower: quem usa concentra uma força enorme (aura vermelho-laranja, chão rachando, pedrinhas flutuando), solta um soco colossal e depois fica abatido
void fxMv_superpower(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF perp(-dir.y, dir.x);
    const PointF feetA(A.x, A.y + sc.halfA), feetB(B.x, B.y + sc.halfB);
    const float charge = 520.f, travel = 110.f;
    const PointF hit(B.x - dir.x * sc.halfB * 0.4f, B.y - dir.y * sc.halfB * 0.3f);
    const Color pw = rgb(255, 90, 40);

    if (t < charge + 120.f) {
        float u = clamp01(t / charge);
        float fade = clamp01(1.f - (t - charge) / 120.f);
        float shake = std::sin(t * 0.25f) * 1.2f * k * u;
        PointF c(A.x + shake, A.y);
        cv.glow(c, sc.halfA * (1.1f + 0.5f * u), pw, (0.3f + 0.35f * u) * fade);
        cv.groundLight(feetA, (18.f + 14.f * u) * k, pw, 0.5f * u * fade);
        // energia subindo em línguas
        for (int i = 0; i < 8; ++i) {
            float cyc = 360.f + 120.f * rnd(fx.seed, i, 1);
            float ph = std::fmod(t + rnd(fx.seed, i, 2) * cyc, cyc) / cyc;
            PointF p(c.x + srnd(fx.seed, i, 3) * sc.halfA * 0.9f, feetA.y - ph * sc.halfA * 2.3f);
            cv.cloud(p, (4.f + 3.f * u) * k, ph * 3.f + i, i, i % 2 ? pw : rgb(255, 170, 80), 0.6f * bump(ph) * u * fade, true);
        }
        // rachaduras no chão
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI + 0.4f;
            float r = (10.f + 10.f * rnd(fx.seed, i, 4)) * k * easeOut(u);
            PointF e(feetA.x + std::cos(ang) * r, feetA.y + std::sin(ang) * r * 0.45f);
            cv.taper({ feetA, e }, 3.f * k, 0.6f * k, rgb(60, 40, 30), 0.7f * fade, false);
        }
        // pedrinhas flutuando
        for (int i = 0; i < 6; ++i) {
            float ang = rnd(fx.seed, i, 5) * 2.f * PI;
            float lift = easeOut(clamp01((t - i * 40.f) / 400.f)) * (10.f + 8.f * rnd(fx.seed, i, 6)) * k;
            PointF p(feetA.x + std::cos(ang) * 18.f * k, feetA.y + std::sin(ang) * 7.f * k - lift);
            piece(cv, Mat::Rock, p, 1.8f * k, t * 0.003f + i, fade, 1.f, fx.color, fx.seed, i);
        }
        cv.light(c, pw, (int)(2 + 3 * u));
    }
    float a = t - charge;
    if (a >= 0.f && a < travel) {
        auto at = [&](float ms) { return lerp(A, hit, easeIn(clamp01(ms / travel))); };
        PointF p = at(a);
        comet(cv, trailPath(at, a, 12.f, 9), 26.f * k, rgb(170, 40, 20), pw, rgb(255, 235, 200), 1.f);
        cv.disc(p, 11.f * k, 10.f * k, 0.f, rgb(110, 30, 15), 0.6f);
        cv.disc(p, 9.f * k, 8.f * k, 0.f, rgb(255, 130, 60), 1.f, true);
        cv.glow(p, 4.f * k, WHITE, 1.f);
        cv.light(p, pw, 4);
    }
    float h = a - travel;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        float out = clamp01((D - t) / 300.f);
        if (h < 90.f) {
            cv.glow(hit, 40.f * k, rgb(255, 150, 70), 0.8f * (1.f - h / 90.f));
            cv.glow(hit, 14.f * k, WHITE, 1.f - h / 90.f);
        }
        for (int r = 0; r < 2; ++r) {
            float rv = clamp01((h - r * 70.f) / 420.f);
            if (rv <= 0.f || rv >= 1.f) continue;
            cv.ring(hit, (8.f + 40.f * easeOut(rv)) * k, 4.f * k * (1.f - rv) + 0.8f * k, r ? rgb(255, 210, 150) : pw, 0.85f * (1.f - rv), 0.7f);
        }
        // cone de choque atravessando o alvo
        for (int i = 0; i < 8; ++i) {
            float lane = srnd(fx.seed, i, 7) * sc.halfB * 1.1f;
            float len = (20.f + 20.f * rnd(fx.seed, i, 8)) * k * easeOut(v);
            PointF a0(hit.x + perp.x * lane, hit.y + perp.y * lane);
            PointF a1(a0.x + dir.x * len, a0.y + dir.y * len);
            cv.taper({ a1, a0 }, 3.2f * k, 0.6f * k, rgb(255, 200, 130), 0.85f * (1.f - v));
        }
        groundMark(cv, Mat::Ground, feetB, 16.f * k, clamp01(h / 100.f) * out, fx.seed);
        burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 4, h, 8, 620.f, 0.12f, 1.8f, 0.6f, feetB.y);
        cv.light(hit, pw, (int)(6 * (1.f - v)));
    }
    // depois do esforço: quem usou fica abatido (setas azuladas descendo)
    float g = t - charge - travel - 250.f;
    if (g >= 0.f) {
        float out = clamp01((D - t) / 200.f);
        for (int i = 0; i < 3; ++i) {
            float u = clamp01((g - i * 90.f) / 420.f);
            if (u <= 0.f || u >= 1.f) continue;
            float x = A.x + (i - 1) * sc.halfA * 0.7f;
            float y = A.y - sc.halfA * 0.8f + u * sc.halfA * 1.6f;
            float w = 5.f * k;
            std::vector<PointF> chev = { PointF(x - w, y - w * 0.8f), PointF(x, y), PointF(x + w, y - w * 0.8f) };
            cv.polyline(chev, 3.6f * k, rgb(40, 50, 90), 0.45f * bump(u) * out, false);
            cv.polyline(chev, 2.6f * k, rgb(120, 150, 230), 0.9f * bump(u) * out);
        }
    }
}

// Triple Kick: três chutes seguidos em pontos diferentes do alvo, cada um mais forte e mais brilhante que o anterior
void fxMv_triple_kick(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF perp(-dir.y, dir.x);
    const float out = clamp01((D - t) / 200.f);

    for (int j = 0; j < 3; ++j) {
        float start = j * 260.f;
        float a = t - start;
        if (a < 0.f) continue;
        float pw = 1.f + j * 0.3f;
        float heights[3] = { 0.45f, -0.2f, 0.1f };
        float sides[3] = { -0.5f, 0.55f, 0.f };
        PointF hit(B.x - dir.x * sc.halfB * 0.35f + perp.x * sides[j] * sc.halfB, B.y + heights[j] * sc.halfB + perp.y * sides[j] * sc.halfB);
        PointF from(A.x + perp.x * sides[j] * sc.halfA * 1.4f, A.y + heights[j] * sc.halfA);
        Color hot = mix(rgb(255, 140, 60), rgb(255, 230, 120), j * 0.5f);
        const float travel = 110.f;
        auto at = [&](float ms) {
            float u = easeIn(clamp01(ms / travel));
            PointF p = lerp(from, hit, u);
            p.x += perp.x * std::sin(u * PI) * 10.f * k * (j % 2 ? 1.f : -1.f);
            p.y += perp.y * std::sin(u * PI) * 10.f * k * (j % 2 ? 1.f : -1.f);
            return p;
        };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 12.f, 8), 11.f * k * pw, 1.5f * k, hot, 0.8f);
            cv.disc(p, 6.5f * k * pw, 3.6f * k * pw, std::atan2(dir.y, dir.x), rgb(110, 45, 20), 0.55f);
            cv.disc(p, 5.5f * k * pw, 3.f * k * pw, std::atan2(dir.y, dir.x), hot, 1.f, true);
            cv.glow(p, 2.5f * k, WHITE, 1.f);
            continue;
        }
        float h = a - travel;
        if (h > 450.f) continue;
        float v = h / 450.f;
        if (h < 50.f) {
            cv.glow(hit, 18.f * k * pw, hot, 0.75f * (1.f - h / 50.f));
            cv.glow(hit, 6.f * k * pw, WHITE, 1.f - h / 50.f);
        }
        // estrela de impacto com 4 + j pontas
        int n = 4 + j;
        for (int i = 0; i < n; ++i) {
            float ang = i / (float)n * 2.f * PI + j * 0.4f;
            float r0 = 4.f * k * pw, r1 = (10.f + 10.f * easeOut(v)) * k * pw;
            cv.taper({ PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0) },
                     3.f * k, 0.6f * k, hot, 0.9f * (1.f - v) * out);
        }
        cv.ring(hit, (4.f + 14.f * easeOut(v)) * k * pw, 2.6f * k * (1.f - v) + 0.5f * k, rgb(150, 60, 20), 0.45f * (1.f - v), 0.8f, 0.f, 0.f, false);
        cv.sparks(hit, fx.seed + j * 11, 3 + j * 2, h, 320.f, 0.12f, hot, 0.4f);
        cv.light(hit, hot, (int)((2 + j) * (1.f - v)));
    }
}

// Upper Hand: palma aberta sobe de baixo e bate no queixo do alvo; estrelinhas de tontura (recuo) giram em volta da cabeça
void fxMv_upper_hand(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const PointF chin(B.x, B.y - sc.halfB * 0.35f);
    const PointF startP(B.x - 4.f * k, B.y + sc.halfB * 1.2f);
    const float rise = 150.f;
    const Color palm = rgb(255, 170, 90);

    auto palmAt = [&](const PointF& c, float al) {
        // quatro dedos em leque + base da palma
        cv.disc(PointF(c.x, c.y + 5.f * k), 8.f * k, 6.f * k, 0.f, rgb(110, 50, 20), 0.55f * al);
        cv.disc(PointF(c.x, c.y + 5.f * k), 6.8f * k, 5.f * k, 0.f, palm, al, true);
        for (int i = 0; i < 4; ++i) {
            float ang = -PI * 0.5f + (i - 1.5f) * 0.28f;
            PointF b(c.x + std::cos(ang) * 3.f * k, c.y + std::sin(ang) * 3.f * k);
            PointF e(c.x + std::cos(ang) * 11.f * k, c.y + std::sin(ang) * 11.f * k);
            cv.taper({ e, b }, 3.2f * k, 3.8f * k, palm, al);
        }
        cv.glow(c, 3.f * k, WHITE, al);
    };

    if (t < rise + 120.f) {
        float u = easeIn(clamp01(t / rise));
        float fade = clamp01(1.f - (t - rise) / 120.f);
        PointF c = lerp(startP, chin, u);
        auto at = [&](float ms) { return lerp(startP, chin, easeIn(clamp01(ms / rise))); };
        cv.taper(trailPath(at, std::min(t, rise), 12.f, 7), 14.f * k, 3.f * k, palm, 0.5f * fade);
        palmAt(c, fade);
        cv.light(c, palm, 2);
    }
    float h = t - rise;
    if (h >= 0.f) {
        float v = clamp01(h / 400.f);
        float out = clamp01((D - t) / 220.f);
        if (h < 60.f) {
            cv.glow(chin, 22.f * k, palm, 0.75f * (1.f - h / 60.f));
            cv.glow(chin, 8.f * k, WHITE, 1.f - h / 60.f);
        }
        // leque de choque para cima
        for (int i = 0; i < 5; ++i) {
            float ang = -PI * 0.5f + (i - 2.f) * 0.45f;
            float r0 = 6.f * k, r1 = (14.f + 14.f * easeOut(v)) * k;
            cv.taper({ PointF(chin.x + std::cos(ang) * r1, chin.y + std::sin(ang) * r1), PointF(chin.x + std::cos(ang) * r0, chin.y + std::sin(ang) * r0) },
                     3.f * k, 0.6f * k, rgb(255, 215, 150), 0.9f * (1.f - v));
        }
        // estrelinhas de tontura girando em volta da cabeça
        float st = clamp01((h - 60.f) / 120.f) * out;
        PointF crown(B.x, B.y - sc.halfB * 0.95f);
        for (int i = 0; i < 3; ++i) {
            float ang = h * 0.009f + i * 2.f * PI / 3.f;
            PointF p(crown.x + std::cos(ang) * 12.f * k, crown.y + std::sin(ang) * 4.f * k);
            float sz = 3.2f * k;
            cv.disc(p, sz, sz * 0.4f, 0.f, rgb(150, 100, 20), 0.6f * st);
            cv.disc(p, sz * 0.4f, sz, 0.f, rgb(150, 100, 20), 0.6f * st);
            cv.disc(p, sz * 0.8f, sz * 0.3f, 0.f, rgb(255, 225, 90), st, true);
            cv.disc(p, sz * 0.3f, sz * 0.8f, 0.f, rgb(255, 225, 90), st, true);
        }
        cv.light(chin, palm, (int)(3 * (1.f - v)));
    }
}

// Vacuum Wave: o punho empurra o ar e crescentes de vácuo azul-claro, com borda escura, avançam abrindo em cone até o fim do alcance
void fxMv_vacuum_wave(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k();
    const float D = (float)fx.duration;
    const PointF F = sc.from, E = sc.end;
    const PointF d(E.x - F.x, E.y - F.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF perp(-dir.y, dir.x);
    const float travel = 380.f;
    const Color air = rgb(175, 220, 255), rim = rgb(50, 85, 140);

    // empurrão na saída
    if (t < 180.f) {
        float u = t / 180.f;
        cv.glow(F, (10.f + 12.f * u) * k, air, 0.7f * (1.f - u));
        cv.glow(F, 5.f * k, WHITE, 1.f - u);
        cv.ring(F, (4.f + 12.f * u) * k, 2.6f * k, air, 0.8f * (1.f - u), 0.9f);
    }
    for (int w = 0; w < 3; ++w) {
        float a = t - w * 80.f;
        if (a < 0.f) continue;
        float u = a / travel;
        if (u >= 1.25f) continue;
        float uu = std::min(1.f, u);
        float fade = clamp01(1.f - (u - 1.f) / 0.25f) * (1.f - 0.2f * w);
        PointF c = lerp(F, E, easeOut(uu));
        float half = sc.S * (0.3f + 0.75f * easeOut(uu));
        float bend = (6.f + 10.f * uu) * k;
        std::vector<PointF> arc;
        for (int i = 0; i <= 12; ++i) {
            float s = -1.f + 2.f * i / 12.f;
            float fwd = (1.f - s * s) * bend;
            arc.emplace_back(c.x + perp.x * s * half + dir.x * fwd, c.y + perp.y * s * half + dir.y * fwd);
        }
        // borda escura e corpo claro: lê em qualquer chão
        cv.polyline(arc, 6.f * k, rim, 0.35f * fade, false);
        cv.polyline(arc, 4.f * k, air, 0.8f * fade);
        // distorção: véu translúcido atrás da crescente
        std::vector<PointF> veil;
        for (int i = 0; i <= 12; ++i) {
            float s = -1.f + 2.f * i / 12.f;
            float fwd = (1.f - s * s) * bend - 6.f * k;
            veil.emplace_back(c.x + perp.x * s * half * 0.9f + dir.x * fwd, c.y + perp.y * s * half * 0.9f + dir.y * fwd);
        }
        cv.polyline(veil, 8.f * k, air, 0.18f * fade);
        if (w == 0) cv.light(c, air, 2);
        // poeira levantada pelo chão por onde a onda passa
        if (w == 0) {
            for (int i = 0; i < 4; ++i) {
                float s = srnd(fx.seed, i, 1);
                float pu = clamp01((a - i * 40.f) / 500.f);
                PointF g(c.x + perp.x * s * half * 0.7f, c.y + perp.y * s * half * 0.7f + 10.f * k);
                cv.cloud(g, (5.f + 5.f * pu) * k, i + pu, i, rgb(200, 190, 175), 0.3f * bump(pu) * fade, false);
            }
        }
    }
    // alvo atingido pelo vácuo
    if (sc.hasTarget) {
        float hitT = travel * clamp01(length(PointF(sc.B.x - F.x, sc.B.y - F.y)) / L) * 0.7f;
        float h = t - hitT;
        if (h >= 0.f && h < 400.f) {
            float v = h / 400.f;
            cv.ring(sc.B, (4.f + 20.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, air, 0.8f * (1.f - v) * clamp01((D - t) / 150.f), 0.8f);
            if (h < 50.f) cv.glow(sc.B, 16.f * k, air, 0.6f * (1.f - h / 50.f));
        }
    }
}

// Vital Throw: quem usa espera firme (anel no chão), agarra e lança o alvo num arco por cima; a silhueta laranja cai e bate no chão
void fxMv_vital_throw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const PointF d(B.x - A.x, B.y - A.y);
    const float dl = length(d);
    const float L = std::max(1.f, dl);
    const PointF dir = dl > 1.5f ? PointF(d.x / L, d.y / L) : PointF(1.f, 0.f);
    const PointF feetA(A.x, A.y + sc.halfA);
    const float wait = 320.f, fly = 380.f;
    const PointF land(B.x + dir.x * 10.f * k, B.y + sc.halfB);
    const Color en = rgb(255, 150, 70);

    // postura: anel firme no chão em volta de quem usa
    if (t < wait + 200.f) {
        float u = clamp01(t / wait);
        float fade = clamp01(1.f - (t - wait) / 200.f);
        cv.ring(feetA, (12.f + 4.f * u) * k + sc.halfA * 0.4f, 3.f * k, en, 0.75f * u * fade, 0.42f);
        cv.groundLight(feetA, 22.f * k, en, 0.35f * u * fade);
        cv.glow(A, sc.halfA, en, 0.25f * u * fade);
    }
    // arremesso: a silhueta do alvo faz um arco alto por cima e desce à frente
    float a = t - wait;
    const float apex = std::max(50.f * k, L * 0.8f);
    auto at = [&](float ms) {
        float u = clamp01(ms / fly);
        float e = u * u * (3.f - 2.f * u);
        PointF p = lerp(B, PointF(land.x, land.y - sc.halfB), e);
        p.y -= std::sin(u * PI) * apex;
        return p;
    };
    if (a >= 0.f && a < fly) {
        PointF p = at(a);
        PointF prev = at(std::max(0.f, a - 16.f));
        float ang = std::atan2(p.y - prev.y, p.x - prev.x) + a * 0.012f;
        cv.taper(trailPath(at, a, 18.f, 10), sc.halfB * 1.4f, 4.f * k, en, 0.45f);
        cv.disc(p, sc.halfB * 0.8f, sc.halfB * 0.55f, ang, rgb(120, 55, 20), 0.45f);
        cv.disc(p, sc.halfB * 0.7f, sc.halfB * 0.45f, ang, en, 0.7f, true);
        cv.glow(p, 4.f * k, WHITE, 0.8f);
        // mãos que agarram: dois pontos de luz no início
        if (a < 90.f) {
            cv.glow(B, 12.f * k, rgb(255, 210, 150), 0.7f * (1.f - a / 90.f));
        }
        cv.shade(PointF(p.x, lerp(PointF(B.x, B.y + sc.halfB), land, a / fly).y), 10.f * k, 3.5f * k, rgb(30, 25, 20), 0.35f);
        cv.light(p, en, 2);
    }
    float h = a - fly;
    if (h >= 0.f) {
        float v = clamp01(h / 520.f);
        float out = clamp01((D - t) / 250.f);
        groundMark(cv, Mat::Ground, land, 14.f * k, clamp01(h / 100.f) * out, fx.seed);
        if (h < 70.f) {
            cv.glow(land, 26.f * k, en, 0.75f * (1.f - h / 70.f));
            cv.glow(land, 9.f * k, WHITE, 1.f - h / 70.f);
        }
        cv.ring(land, (8.f + 30.f * easeOut(v)) * k, 3.2f * k * (1.f - v) + 0.7f * k, rgb(255, 180, 100), 0.8f * (1.f - v), 0.42f);
        for (int i = 0; i < 8; ++i) {
            float u = clamp01((h - (i % 2) * 25.f) / 640.f);
            if (u <= 0.f) continue;
            float ang = i / 8.f * 2.f * PI;
            PointF p(land.x + std::cos(ang) * (6.f + 20.f * easeOut(u)) * k, land.y + std::sin(ang) * (3.f + 8.f * easeOut(u)) * k - u * 8.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, i + u, i, rgb(196, 182, 160), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(land.x, land.y - 2.f * k), fx.seed + 3, h, 6, 500.f, 0.09f, 1.6f, 0.65f, land.y);
        cv.light(land, en, (int)(4 * (1.f - v)));
    }
}

// Wake-Up Slap: tapa de mão aberta varre o rosto do alvo, deixa a marca vermelha da mão e arcos de estalo dos dois lados
void fxMv_wake_up_slap(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF A = sc.A, B = sc.B;
    const float side = B.x >= A.x ? -1.f : 1.f; // o tapa vem do lado de quem usa
    const PointF face(B.x, B.y - sc.halfB * 0.35f);
    const float swipe = 130.f;
    const Color hand = rgb(255, 150, 130), mark = rgb(230, 50, 70);

    // mão varrendo em arco
    if (t < swipe + 100.f) {
        float u = easeIn(clamp01(t / swipe));
        float fade = clamp01(1.f - (t - swipe) / 100.f);
        float R = 22.f * k;
        PointF pivot(face.x + side * R * 0.9f, face.y + R * 0.3f);
        float headA = (side > 0.f ? PI : 0.f) + (side > 0.f ? 1.f : -1.f) * (1.f - u) * 1.2f;
        // quatro riscos de dedos em leque, seguindo o arco
        for (int f = 0; f < 4; ++f) {
            float rr = R * (0.75f + f * 0.12f);
            std::vector<PointF> arc;
            for (int i = 0; i <= 6; ++i) {
                float aa = headA + (side > 0.f ? 1.f : -1.f) * i * 0.12f;
                arc.emplace_back(pivot.x + std::cos(aa) * rr, pivot.y + std::sin(aa) * rr);
            }
            cv.taper(arc, 4.2f * k, 0.8f * k, rgb(150, 60, 50), 0.4f * fade, false);
            cv.taper(arc, 3.4f * k, 0.6f * k, hand, 0.9f * fade);
        }
        PointF tip(pivot.x + std::cos(headA) * R, pivot.y + std::sin(headA) * R);
        cv.glow(tip, 6.f * k, rgb(255, 220, 200), 0.6f * fade);
    }
    float h = t - swipe;
    if (h >= 0.f) {
        float v = clamp01(h / 450.f);
        float out = clamp01((D - t) / 250.f);
        if (h < 50.f) {
            cv.glow(face, 22.f * k, rgb(255, 160, 150), 0.75f * (1.f - h / 50.f));
            cv.glow(face, 7.f * k, WHITE, 1.f - h / 50.f);
        }
        // marca vermelha da mão na bochecha
        float ma = clamp01(h / 60.f) * out * 0.8f;
        PointF palm(face.x + side * 2.f * k, face.y + 2.f * k);
        cv.disc(palm, 5.f * k, 4.f * k, 0.f, mark, ma);
        for (int f = 0; f < 4; ++f) {
            float aa = -PI * 0.5f + (f - 1.5f) * 0.32f;
            PointF fp(palm.x + std::cos(aa) * 6.5f * k, palm.y + std::sin(aa) * 6.5f * k);
            cv.disc(fp, 1.4f * k, 3.f * k, aa + PI * 0.5f, mark, ma);
        }
        // arcos de estalo dos dois lados
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j < 3; ++j) {
                float rv = clamp01((h - j * 50.f) / 300.f);
                if (rv <= 0.f || rv >= 1.f) continue;
                float rr = (10.f + 8.f * j + 10.f * rv) * k;
                std::vector<PointF> arc;
                for (int i = 0; i <= 6; ++i) {
                    float aa = (s > 0 ? 0.f : PI) - 0.6f + 1.2f * i / 6.f;
                    arc.emplace_back(face.x + std::cos(aa) * rr, face.y + std::sin(aa) * rr);
                }
                cv.polyline(arc, 3.f * k, rgb(150, 40, 60), 0.35f * (1.f - rv), false);
                cv.polyline(arc, 2.5f * k, rgb(255, 120, 140), 0.9f * (1.f - rv));
            }
        }
        cv.sparks(face, fx.seed + 2, 5, h, 300.f, 0.12f, rgb(255, 200, 120), 0.6f);
        cv.light(face, rgb(255, 120, 130), (int)(3 * (1.f - v)));
    }
}
