// FX dos golpes de pedra: pedra facetada de verdade (polígono irregular com faces sombreadas pela luz), espigão de rocha,
// gema e fragmentos com física. Incluído depois dos lotes (moves.inc); as funções fxMv_* daqui substituem as dos lotes.

// triângulo cheio (quad degenerado no miolo sólido do disco)
void rockTri(FxCanvas& cv, const PointF& a, const PointF& b, const PointF& c, const Color& color, float alpha)
{
    const PointF q[4] = { a, b, c, c };
    const float al[4] = { alpha, alpha, alpha, alpha };
    const float m = CELL * 1.5f;
    cv.rawQuad(q, m - 2.f, CELL * 0.5f - 2.f, m + 2.f, CELL * 0.5f + 2.f, color, al, false);
}

Color rockShade(const Color& base, float lum)
{
    return Color(std::min(1.f, base.rF() * lum), std::min(1.f, base.gF() * lum), std::min(1.f, base.bF() * lum), 1.f);
}

// pedra facetada: vértices irregulares em volta de c; cada face (leque a partir de um ponto puxado para a luz) recebe
// luz conforme está virada para cima-esquerda; contorno escuro e arestas claras nas faces acesas
void rockPoly(FxCanvas& cv, const PointF& c, float r, float rot, uint32_t seed, const Color& base, float alpha)
{
    if (alpha <= 0.01f || r < 0.5f) return;
    const float k = cv.k();
    const int n = 7;
    PointF v[n + 1];
    for (int i = 0; i < n; ++i) {
        float a = rot + (i + 0.35f * srnd(seed, i, 1)) / n * 2.f * PI;
        float rr = r * (0.72f + 0.38f * rnd(seed, i, 2));
        v[i] = PointF(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.85f);
    }
    v[n] = v[0];
    const PointF apex(c.x - r * 0.18f, c.y - r * 0.22f);
    const float lx = -0.6f, ly = -0.8f; // luz vem de cima-esquerda
    // sombra no lado de baixo (dá peso)
    for (int i = 0; i < n; ++i) {
        PointF mid((v[i].x + v[i + 1].x) * 0.5f - apex.x, (v[i].y + v[i + 1].y) * 0.5f - apex.y);
        float len = std::max(0.001f, length(mid));
        float dot = (mid.x * lx + mid.y * ly) / len;
        float lum = 0.62f + 0.55f * dot;
        rockTri(cv, apex, v[i], v[i + 1], rockShade(base, std::max(0.35f, lum)), alpha);
    }
    for (int i = 0; i < n; ++i)
        cv.line(v[i], v[i + 1], 1.1f * k, rockShade(base, 0.35f), 0.9f * alpha, false);
    for (int i = 0; i < n; ++i) {
        PointF mid((v[i].x + v[i + 1].x) * 0.5f - apex.x, (v[i].y + v[i + 1].y) * 0.5f - apex.y);
        float len = std::max(0.001f, length(mid));
        if ((mid.x * lx + mid.y * ly) / len > 0.35f)
            cv.line(v[i], v[i + 1], 0.8f * k, rockShade(base, 1.6f), 0.55f * alpha, false);
    }
    // uma rachadura
    PointF c0 = lerp(apex, v[2], 0.2f), c1 = lerp(apex, v[2], 0.75f);
    cv.line(c0, PointF(c1.x + r * 0.08f, c1.y), 0.7f * k, rockShade(base, 0.3f), 0.6f * alpha, false);
}

// espigão de rocha saindo do chão (base em 'base', altura h, meia largura w, inclinação tilt): face da esquerda acesa, da
// direita na sombra, cume claro e contorno
void stoneSpike(FxCanvas& cv, const PointF& base, float h, float w, float tilt, uint32_t seed, const Color& color, float alpha)
{
    if (h < 1.f || alpha <= 0.01f) return;
    const float k = cv.k();
    const PointF up(std::sin(tilt), -std::cos(tilt));
    const PointF side(std::cos(tilt), std::sin(tilt));
    PointF bl(base.x - side.x * w, base.y - side.y * w), br(base.x + side.x * w, base.y + side.y * w);
    PointF tip(base.x + up.x * h + side.x * w * 0.15f * srnd(seed, 0, 3), base.y + up.y * h);
    PointF ml(lerp(bl, tip, 0.55f).x - side.x * w * 0.18f, lerp(bl, tip, 0.55f).y - side.y * w * 0.18f);
    PointF mr(lerp(br, tip, 0.5f).x + side.x * w * 0.12f, lerp(br, tip, 0.5f).y + side.y * w * 0.12f);
    PointF ridge(base.x + side.x * w * 0.15f, base.y + side.y * w * 0.15f);
    // face acesa (esquerda) e face na sombra (direita)
    rockTri(cv, bl, ml, ridge, rockShade(color, 1.15f), alpha);
    rockTri(cv, ml, tip, ridge, rockShade(color, 1.3f), alpha);
    rockTri(cv, ridge, tip, mr, rockShade(color, 0.7f), alpha);
    rockTri(cv, ridge, mr, br, rockShade(color, 0.55f), alpha);
    std::vector<PointF> outline = { bl, ml, tip, mr, br };
    cv.polyline(outline, 1.2f * k, rockShade(color, 0.3f), 0.9f * alpha, false);
    cv.line(ridge, tip, 0.9f * k, rockShade(color, 1.7f), 0.7f * alpha, false);
    // veios e rachadura
    cv.line(lerp(bl, ml, 0.5f), lerp(ridge, tip, 0.35f), 0.6f * k, rockShade(color, 0.45f), 0.6f * alpha, false);
    // sombra no chão
    cv.shade(PointF(base.x + w * 0.6f, base.y + 1.f * k), w * 1.6f, w * 0.5f, rgb(0, 0, 0), 0.3f * alpha);
}

// gema facetada (hexágono) com miolo claro, faces alternadas e cintilação
void rockGem(FxCanvas& cv, const PointF& c, float r, float rot, const Color& color, float alpha, float t)
{
    if (alpha <= 0.01f) return;
    const float k = cv.k();
    PointF v[7];
    for (int i = 0; i < 6; ++i) {
        float a = rot + i / 6.f * 2.f * PI;
        v[i] = PointF(c.x + std::cos(a) * r, c.y + std::sin(a) * r * 1.15f);
    }
    v[6] = v[0];
    PointF core(c.x - r * 0.1f, c.y - r * 0.15f);
    for (int i = 0; i < 6; ++i) {
        float lum = (i % 2 ? 0.75f : 1.25f) + 0.25f * std::sin(t * 0.01f + i);
        rockTri(cv, core, v[i], v[i + 1], rockShade(color, lum), alpha);
    }
    for (int i = 0; i < 6; ++i)
        cv.line(v[i], v[i + 1], 0.9f * k, mix(color, WHITE, 0.6f), 0.8f * alpha);
    cv.glow(c, r * 2.f, color, 0.4f * alpha);
    float tw = 0.5f + 0.5f * std::sin(t * 0.02f);
    PointF s(c.x - r * 0.35f, c.y - r * 0.4f);
    cv.line(PointF(s.x - r * 0.6f * tw, s.y), PointF(s.x + r * 0.6f * tw, s.y), 1.f * k, WHITE, alpha);
    cv.line(PointF(s.x, s.y - r * 0.6f * tw), PointF(s.x, s.y + r * 0.6f * tw), 1.f * k, WHITE, alpha);
}

// fragmentos de pedra voando de c: sobem, caem com gravidade, quicam uma vez no chão e param, com sombra
void rockDebris(FxCanvas& cv, const PointF& c, uint32_t seed, float age, int count, float speed, float size, float groundY,
                const Color& color, float up = 0.6f)
{
    if (age < 0.f) return;
    const float k = cv.k();
    const float g = 0.0008f * k;
    for (int i = 0; i < count; ++i) {
        float life = 650.f + 300.f * rnd(seed, i, 11);
        if (age > life) continue;
        float ang = rnd(seed, i, 12) * 2.f * PI;
        float v = speed * k * (0.4f + 0.6f * rnd(seed, i, 13));
        float vx = std::cos(ang) * v, vy = (std::sin(ang) * 0.6f - up) * v;
        float gy = groundY + srnd(seed, i, 14) * 3.f * k;
        float x = c.x + vx * age, y = c.y + vy * age + g * age * age;
        if (y > gy) {
            float A = g, B = vy, C = c.y - gy;
            float disc = B * B - 4.f * A * C;
            float th = disc > 0.f ? (-B + std::sqrt(disc)) / (2.f * A) : age;
            float rest = age - th;
            float vy2 = -(vy + 2.f * g * th) * 0.28f;
            x = c.x + vx * th + vx * 0.4f * std::min(rest, 120.f);
            y = std::min(gy, gy + vy2 * rest + g * rest * rest);
        }
        float a = 1.f - easeIn(age / life);
        float r = size * k * (0.5f + 0.7f * rnd(seed, i, 15));
        float h = std::max(0.f, gy - y);
        cv.shade(PointF(x, gy + 1.f * k), r * (1.1f - std::min(0.6f, h / (40.f * k))), r * 0.35f, rgb(0, 0, 0), 0.3f * a);
        rockPoly(cv, PointF(x, y), r, rnd(seed, i, 16) * 6.f + age * 0.012f * srnd(seed, i, 17), seed + i * 7u, color, a);
    }
}

// poeira de pedra subindo em anel em volta de c (chão)
void rockDust(FxCanvas& cv, const PointF& c, uint32_t seed, float age, float radius, int count, float alpha)
{
    if (age < 0.f) return;
    const float k = cv.k();
    for (int i = 0; i < count; ++i) {
        float u = clamp01((age - (i % 3) * 25.f) / 750.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = (i + rnd(seed, i, 21) * 0.7f) / count * 2.f * PI;
        PointF p(c.x + std::cos(ang) * radius * (0.3f + 0.9f * easeOut(u)), c.y + std::sin(ang) * radius * 0.45f * (0.3f + 0.9f * easeOut(u)) - u * 12.f * k);
        cv.cloud(p, (5.f + 10.f * u) * k, ang + u * 1.5f, i, rgb(176, 160, 136), alpha * 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
}

// rachaduras no chão saindo de c
void rockCracks(FxCanvas& cv, const PointF& c, uint32_t seed, float len, int count, float alpha)
{
    if (alpha <= 0.01f) return;
    const float k = cv.k();
    for (int i = 0; i < count; ++i) {
        float ang = (i + rnd(seed, i, 31) * 0.6f) / count * 2.f * PI;
        float l = len * (0.6f + 0.5f * rnd(seed, i, 32));
        PointF end(c.x + std::cos(ang) * l, c.y + std::sin(ang) * l * 0.5f);
        std::vector<PointF> crack = jagged(c, end, seed + i * 41u, l * 0.15f, 5);
        cv.polyline(crack, 2.6f * k, rgb(45, 35, 28), 0.55f * alpha, false);
        for (auto& p : crack) p.y -= 1.f * k;
        cv.polyline(crack, 0.8f * k, rgb(200, 185, 160), 0.35f * alpha, false);
    }
    cv.shade(c, len * 0.35f, len * 0.16f, rgb(40, 30, 22), 0.3f * alpha);
}

const Color ROCK_GRAY = rgb(132, 120, 104);
const Color ROCK_DARK = rgb(98, 86, 74);

// Stone Edge: espigões afiados de rocha irrompem do chão em volta do alvo, um atrás do outro (o maior embaixo dele),
// com rachaduras, poeira e lascas; ficam um instante e afundam se desfazendo
void fxMv_stone_edge(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    const float R = (std::max(1.f, (float)fx.size) + 0.3f) * sc.S * 0.55f;
    const float dur = (float)fx.duration, sink = dur - 380.f;
    rockCracks(cv, feet, fx.seed, R * 1.1f, 7, clamp01(t / 150.f) * clamp01((dur - t) / 300.f));
    const int N = 10;
    // ordem de baixo para cima na tela (os da frente cobrem os de trás)
    int order[N];
    float ys[N];
    PointF bases[N];
    for (int i = 0; i < N; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float dist = i == 0 ? 0.f : (0.35f + 0.65f * rnd(fx.seed, i, 2)) * R;
        bases[i] = PointF(feet.x + std::cos(ang) * dist, feet.y + std::sin(ang) * dist * 0.5f);
        ys[i] = bases[i].y;
        order[i] = i;
    }
    std::sort(order, order + N, [&](int a, int b) { return ys[a] < ys[b]; });
    for (int oi = 0; oi < N; ++oi) {
        int i = order[oi];
        float a = t - i * 45.f;
        if (a < 0.f) continue;
        float rise = easeOut(clamp01(a / 90.f));
        float down = clamp01((t - sink - i * 15.f) / 300.f);
        float h = (i == 0 ? 34.f : 16.f + 14.f * rnd(fx.seed, i, 3)) * k * rise * (1.f - easeIn(down));
        float w = (i == 0 ? 8.f : 4.5f + 2.5f * rnd(fx.seed, i, 4)) * k;
        float tilt = srnd(fx.seed, i, 5) * 0.35f;
        stoneSpike(cv, bases[i], h, w, tilt, fx.seed + i, i % 2 ? ROCK_GRAY : ROCK_DARK, 1.f - down * 0.3f);
        if (a < 80.f) cv.glow(PointF(bases[i].x, bases[i].y - h), 6.f * k, rgb(255, 235, 200), 0.6f * (1.f - a / 80.f));
        rockDust(cv, bases[i], fx.seed + i * 13u, a, w * 2.2f, 5, 0.9f);
        rockDebris(cv, PointF(bases[i].x, bases[i].y - 3.f * k), fx.seed + i * 29u, a, 4, 0.09f, 1.6f, bases[i].y, ROCK_GRAY);
        if (down > 0.f)
            rockDust(cv, bases[i], fx.seed + i * 17u, (t - sink - i * 15.f), w * 2.f, 4, 0.8f);
    }
    cv.light(feet, rgb(240, 210, 170), (int)(3 * clamp01(1.f - t / 300.f)));
}

// Rock Slide: pedregulhos rolando e caindo de lado sobre a área, girando; sombra crescendo onde vão cair; no impacto
// poeira, rachadura e lascas
void fxMv_rock_slide(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF center(sc.B.x, sc.B.y + sc.halfB);
    const float R = (std::max(1.f, (float)fx.size) + 0.4f) * sc.S * 0.55f;
    const int N = 7;
    const float fall = 380.f;
    for (int i = 0; i < N; ++i) {
        float birth = i * 85.f + rnd(fx.seed, i, 1) * 60.f;
        float a = t - birth;
        if (a < -150.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float dist = i == 0 ? 0.f : std::sqrt(rnd(fx.seed, i, 3)) * R;
        PointF ground(center.x + std::cos(ang) * dist, center.y + std::sin(ang) * dist * 0.5f);
        float r = (7.f + 5.f * rnd(fx.seed, i, 4)) * k * (i == 0 ? 1.3f : 1.f);
        PointF from(ground.x - sc.S * 2.5f, ground.y - sc.S * 3.5f);
        if (a < fall) {
            float u = clamp01((a + 150.f) / (fall + 150.f));
            cv.shade(ground, r * 1.3f * u, r * 0.45f * u, rgb(0, 0, 0), 0.35f * u);
            if (a < 0.f) continue;
            float f = easeIn(a / fall);
            PointF p = lerp(from, ground, f);
            p.y -= r * 0.8f;
            // poeira que o pedregulho solta caindo
            for (int j = 1; j <= 3; ++j) {
                PointF q = lerp(from, ground, easeIn(std::max(0.f, a - j * 40.f) / fall));
                cv.cloud(q, (3.f + j * 2.f) * k, j + i, j, rgb(170, 155, 130), 0.25f * (1.f - j / 4.f), false);
            }
            rockPoly(cv, p, r, a * 0.012f + i, fx.seed + i * 5u, i % 2 ? ROCK_GRAY : ROCK_DARK, 1.f);
            continue;
        }
        float h = a - fall;
        float stay = clamp01(1.f - (h - 250.f) / 350.f);
        rockCracks(cv, ground, fx.seed + i * 3u, r * 2.2f, 5, stay);
        if (h < 60.f) cv.glow(ground, r * 2.f, rgb(255, 230, 190), 0.5f * (1.f - h / 60.f));
        // o pedregulho assentado afunda/esmaece
        rockPoly(cv, PointF(ground.x, ground.y - r * 0.7f), r, fall * 0.012f + i, fx.seed + i * 5u, i % 2 ? ROCK_GRAY : ROCK_DARK, stay);
        rockDust(cv, ground, fx.seed + i * 9u, h, r * 2.4f, 7, 1.f);
        rockDebris(cv, PointF(ground.x, ground.y - r * 0.5f), fx.seed + i * 31u, h, 6, 0.11f, 2.f, ground.y, ROCK_GRAY);
    }
}

// Rock Tomb: pedras caem do alto formando um anel em volta do alvo (uma tumba); empilham com poeira, seguram e desmancham
void fxMv_rock_tomb(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    const float ring = std::max(sc.halfB, 14.f * k) * 1.3f;
    const int N = 8;
    const float fall = 300.f, dur = (float)fx.duration;
    struct Slot { PointF g; float r; int i; };
    Slot slots[N];
    for (int i = 0; i < N; ++i) {
        float ang = i / (float)N * 2.f * PI + 0.2f;
        slots[i] = { PointF(feet.x + std::cos(ang) * ring, feet.y + std::sin(ang) * ring * 0.5f), (6.5f + 2.5f * rnd(fx.seed, i, 1)) * k, i };
    }
    std::sort(slots, slots + N, [](const Slot& a, const Slot& b) { return a.g.y < b.g.y; });
    for (const Slot& s : slots) {
        float a = t - s.i * 55.f;
        if (a < -120.f) continue;
        PointF top(s.g.x + sc.S * 0.4f, s.g.y - sc.S * 3.f);
        float crumble = clamp01((t - (dur - 350.f)) / 300.f);
        if (a < fall) {
            float u = clamp01((a + 120.f) / (fall + 120.f));
            cv.shade(s.g, s.r * 1.2f * u, s.r * 0.4f * u, rgb(0, 0, 0), 0.35f * u);
            if (a < 0.f) continue;
            PointF p = lerp(top, PointF(s.g.x, s.g.y - s.r * 0.7f), easeIn(a / fall));
            rockPoly(cv, p, s.r, a * 0.01f + s.i, fx.seed + s.i * 3u, s.i % 2 ? ROCK_GRAY : ROCK_DARK, 1.f);
            continue;
        }
        float h = a - fall;
        cv.shade(s.g, s.r * 1.3f, s.r * 0.4f, rgb(0, 0, 0), 0.35f * (1.f - crumble));
        rockPoly(cv, PointF(s.g.x, s.g.y - s.r * 0.7f + crumble * s.r * 0.6f), s.r * (1.f - crumble * 0.5f), fall * 0.01f + s.i,
                 fx.seed + s.i * 3u, s.i % 2 ? ROCK_GRAY : ROCK_DARK, 1.f - crumble);
        rockDust(cv, s.g, fx.seed + s.i * 7u, h, s.r * 2.f, 4, 0.8f);
        if (crumble > 0.f) {
            rockDust(cv, s.g, fx.seed + s.i * 11u, t - (dur - 350.f), s.r * 2.f, 4, 0.9f);
            rockDebris(cv, s.g, fx.seed + s.i * 13u, t - (dur - 350.f), 3, 0.06f, 1.6f, s.g.y, ROCK_GRAY, 0.3f);
        }
    }
}

// Rock Blast: rochas disparadas em rajada (4) da criatura até o alvo, girando com poeira atrás; cada uma estoura em lascas
void fxMv_rock_blast(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(150.f, L / k * 1.2f);
    const float groundB = sc.B.y + sc.halfB;
    for (int j = 0; j < 4; ++j) {
        float a = t - j * 120.f;
        if (a < 0.f) continue;
        PointF target(sc.B.x + srnd(fx.seed, j, 1) * sc.halfB * 0.4f, sc.B.y + srnd(fx.seed, j, 2) * sc.halfB * 0.3f);
        float arc = std::min(L * 0.15f, 14.f * k);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(sc.A, target, u);
            p.y -= std::sin(u * PI) * arc;
            return p;
        };
        if (a < travel) {
            PointF p = at(a);
            for (int s = 1; s <= 4; ++s) {
                PointF q = at(std::max(0.f, a - s * 22.f));
                cv.cloud(q, (2.5f + s * 1.5f) * k, s + j, s, rgb(175, 160, 135), 0.3f * (1.f - s / 5.f), false);
            }
            cv.shade(PointF(lerp(sc.A, target, a / travel).x, lerp(PointF(0, sc.A.y + sc.halfA), PointF(0, groundB), a / travel).y),
                     5.f * k, 2.f * k, rgb(0, 0, 0), 0.3f);
            rockPoly(cv, p, 5.5f * k, a * 0.03f + j, fx.seed + j * 7u, j % 2 ? ROCK_GRAY : ROCK_DARK, 1.f);
            continue;
        }
        float h = a - travel;
        if (h < 50.f) cv.glow(target, 12.f * k, rgb(255, 230, 190), 0.6f * (1.f - h / 50.f));
        rockDust(cv, PointF(target.x, groundB), fx.seed + j * 9u, h, 14.f * k, 5, 0.8f);
        rockDebris(cv, target, fx.seed + j * 23u, h, 6, 0.1f, 1.8f, groundB, ROCK_GRAY);
    }
}

// Ancient Power: pedras antigas brilhando em dourado sobem do chão em volta da criatura, giram em órbita e são lançadas
// no alvo; impacto com clarão dourado e lascas
void fxMv_ancient_power(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const Color gold = rgb(255, 200, 90);
    const float rise = 300.f, orbit = 300.f, fly = 220.f;
    const int N = 5;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    cv.groundLight(feetA, 34.f * k, gold, 0.35f * clamp01(t / 200.f) * clamp01(1.f - (t - rise - orbit) / 200.f));
    for (int i = 0; i < N; ++i) {
        float baseAng = i / (float)N * 2.f * PI;
        float a = t - i * 30.f;
        if (a < 0.f) continue;
        float r = (4.f + 2.f * rnd(fx.seed, i, 1)) * k;
        PointF p;
        if (a < rise + orbit) {
            float up = easeOut(clamp01(a / rise));
            float spin = a > rise ? (a - rise) * 0.008f : 0.f;
            float ang = baseAng + spin;
            p = PointF(sc.A.x + std::cos(ang) * 20.f * k, feetA.y - up * (sc.halfA * 1.6f + 6.f * k) + std::sin(ang) * 6.f * k);
            if (a < rise) {
                PointF g(sc.A.x + std::cos(baseAng) * 20.f * k, feetA.y + std::sin(baseAng) * 6.f * k);
                rockDust(cv, g, fx.seed + i * 5u, a, 8.f * k, 3, 0.7f);
            }
        } else {
            float u = clamp01((a - rise - orbit) / fly);
            float ang = baseAng + orbit * 0.008f;
            PointF start(sc.A.x + std::cos(ang) * 20.f * k, feetA.y - (sc.halfA * 1.6f + 6.f * k) + std::sin(ang) * 6.f * k);
            if (u >= 1.f) {
                float h = a - rise - orbit - fly;
                if (h < 50.f) cv.glow(sc.B, 22.f * k, gold, 0.7f * (1.f - h / 50.f));
                rockDebris(cv, sc.B, fx.seed + i * 19u, h, 4, 0.09f, 1.5f, sc.B.y + sc.halfB, ROCK_GRAY);
                cv.sparks(sc.B, fx.seed + i * 3u, 4, h, 300.f, 0.13f, gold, 0.4f);
                continue;
            }
            p = lerp(start, sc.B, easeIn(u));
            cv.taper(trailPath([&](float ms) { return lerp(start, sc.B, easeIn(clamp01(ms / fly))); }, a - rise - orbit, 14.f, 6),
                     7.f * k, 0.5f * k, gold, 0.6f);
        }
        cv.glow(p, r * 2.2f, gold, 0.55f);
        rockPoly(cv, p, r, a * 0.006f + i, fx.seed + i * 11u, rgb(150, 130, 95), 1.f);
        cv.glow(p, r * 0.6f, rgb(255, 240, 200), 0.5f);
        cv.light(p, gold, 2);
    }
}

// Power Gem: uma gema facetada se forma girando na frente da criatura e dispara um raio de luz prismática; no alvo
// cristais estouram e cintilam
void fxMv_power_gem(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float form = 280.f, beam = 300.f;
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    PointF gemPos(sc.A.x + dir.x * 14.f * k, sc.A.y + dir.y * 14.f * k - 6.f * k);
    float grow = easeOut(clamp01(t / form));
    float fade = clamp01(1.f - (t - form - beam) / 200.f);
    Color gemColor = rgb(240, 90, 170);
    if (fade > 0.f) {
        // brilhos convergindo enquanto a gema se forma
        if (t < form) {
            for (int i = 0; i < 8; ++i) {
                float a = i / 8.f * 2.f * PI + t * 0.01f;
                float r = (1.f - grow) * 26.f * k;
                cv.glow(PointF(gemPos.x + std::cos(a) * r, gemPos.y + std::sin(a) * r), 2.2f * k, hue(i / 8.f), 0.9f);
            }
        }
        rockGem(cv, gemPos, 7.f * k * grow, t * 0.006f, gemColor, fade, t);
        cv.light(gemPos, gemColor, 3);
    }
    float b = t - form;
    if (b >= 0.f && b < beam + 150.f) {
        float w = clamp01(1.f - (b - beam) / 150.f);
        float reach = easeOut(clamp01(b / 80.f));
        PointF end = lerp(gemPos, sc.B, reach);
        // raio prismático: faixas de cores lado a lado
        PointF n(-dir.y, dir.x);
        for (int c = 0; c < 5; ++c) {
            float off = (c - 2) * 2.2f * k * w;
            cv.line(PointF(gemPos.x + n.x * off, gemPos.y + n.y * off), PointF(end.x + n.x * off, end.y + n.y * off), 3.f * k * w, hue(c / 5.f + b * 0.001f), 0.7f * w);
        }
        cv.line(gemPos, end, 3.f * k * w, WHITE, 0.9f * w);
        cv.glow(end, 14.f * k * w, gemColor, 0.6f);
    }
    float h = t - form - 80.f;
    if (h >= 0.f) {
        for (int i = 0; i < 7; ++i) {
            float u = clamp01(h / 500.f);
            if (u >= 1.f) break;
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            PointF p(sc.B.x + std::cos(ang) * 18.f * k * easeOut(u), sc.B.y + std::sin(ang) * 14.f * k * easeOut(u) + u * u * 10.f * k);
            rockGem(cv, p, 2.5f * k, ang + h * 0.01f, hue(i / 7.f), 1.f - u, t);
        }
    }
}

// Smack Down: uma rocha arremessada em arco bem alto despenca no alvo e o derruba: rachadura em anel, poeira e lascas
void fxMv_smack_down(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float travel = 420.f;
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    if (t < travel) {
        float u = t / travel;
        PointF p = lerp(sc.A, sc.B, u);
        p.y -= std::sin(u * PI) * sc.S * 2.f;
        PointF g = lerp(PointF(sc.A.x, sc.A.y + sc.halfA), feet, u);
        cv.shade(g, 7.f * k * (0.5f + 0.5f * u), 2.5f * k, rgb(0, 0, 0), 0.3f);
        rockPoly(cv, p, 7.f * k, t * 0.02f, fx.seed, ROCK_GRAY, 1.f);
        return;
    }
    float h = t - travel;
    if (h < 60.f) cv.glow(sc.B, 24.f * k, rgb(255, 225, 180), 0.6f * (1.f - h / 60.f));
    float v = clamp01(h / 400.f);
    rockCracks(cv, feet, fx.seed, 26.f * k, 8, clamp01(1.f - (h - 400.f) / 300.f));
    cv.ring(feet, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + k, rgb(230, 210, 180), 0.7f * (1.f - v), 0.45f);
    rockDust(cv, feet, fx.seed + 3u, h, 22.f * k, 9, 1.f);
    rockDebris(cv, PointF(sc.B.x, sc.B.y - 2.f * k), fx.seed + 5u, h, 9, 0.12f, 1.9f, feet.y, ROCK_GRAY);
}

// Head Smash: a cabeça coberta de rocha avança e bate com tudo: investida com lascas ficando para trás, impacto enorme
// com estilhaços, rachadura funda, poeira; faíscas de recuo em quem bateu
void fxMv_head_smash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dash = 140.f;
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    float head = clamp01(t / dash);
    if (t < dash + 100.f) {
        PointF hp = lerp(sc.A, sc.B, head * 0.85f);
        // carapaça de rocha na frente da investida
        rockPoly(cv, PointF(hp.x + dir.x * 4.f * k, hp.y + dir.y * 4.f * k - 4.f * k), 9.f * k, 0.3f, fx.seed, ROCK_DARK, clamp01(1.f - (t - dash) / 100.f));
        for (int i = 1; i <= 5; ++i) {
            PointF q = lerp(sc.A, sc.B, std::max(0.f, head - i * 0.12f) * 0.85f);
            rockPoly(cv, PointF(q.x, q.y + srnd(fx.seed, i, 1) * 6.f * k), (3.f - i * 0.3f) * k, i * 1.3f, fx.seed + i, ROCK_GRAY, 0.7f * (1.f - i / 6.f));
        }
        cv.taper({ hp, sc.A }, 14.f * k, 3.f * k, rgb(220, 205, 180), 0.3f);
    }
    float h = t - dash;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 80.f) {
            cv.glow(sc.B, 34.f * k, WHITE, 0.6f * (1.f - h / 80.f));
            cv.glow(sc.B, 12.f * k, WHITE, 1.f - h / 80.f);
        }
        rockCracks(cv, feet, fx.seed + 1u, 36.f * k, 9, clamp01(1.f - (h - 500.f) / 300.f));
        cv.ring(sc.B, (8.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + k, WHITE, 0.8f * (1.f - v), 0.6f);
        rockDust(cv, feet, fx.seed + 2u, h, 30.f * k, 12, 1.f);
        rockDebris(cv, sc.B, fx.seed + 4u, h, 14, 0.15f, 2.2f, feet.y, ROCK_DARK);
        cv.sparks(sc.A, fx.seed + 6u, 6, h - 60.f, 300.f, 0.1f, rgb(255, 220, 180), 0.5f);
        cv.light(sc.B, WHITE, (int)(6 * (1.f - v)));
    }
}

// Rock Wrecker: um pedregulho enorme se monta na frente da criatura (pedaços se juntando), é lançado e explode no alvo
// numa chuva de destroços e nuvem de poeira
void fxMv_rock_wrecker(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float build = 380.f, fly = 280.f;
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    PointF start(sc.A.x + dir.x * 18.f * k, sc.A.y + dir.y * 18.f * k - 10.f * k);
    const float R = 15.f * k;
    if (t < build) {
        float u = easeOut(t / build);
        for (int i = 0; i < 9; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            PointF from(start.x + std::cos(ang) * 46.f * k, start.y + std::sin(ang) * 30.f * k + 20.f * k);
            PointF p = lerp(from, PointF(start.x + std::cos(ang) * R * 0.4f, start.y + std::sin(ang) * R * 0.4f), u);
            rockPoly(cv, p, (4.f + 2.f * rnd(fx.seed, i, 2)) * k, ang + t * 0.01f, fx.seed + i, ROCK_GRAY, 1.f);
        }
        rockPoly(cv, start, R * u, 0.4f, fx.seed + 99u, ROCK_DARK, u);
        cv.shade(PointF(start.x, sc.A.y + sc.halfA), R * u, R * 0.3f * u, rgb(0, 0, 0), 0.3f);
        return;
    }
    float a = t - build;
    if (a < fly) {
        float u = easeIn(a / fly);
        PointF p = lerp(start, sc.B, u);
        p.y -= std::sin(u * PI) * 12.f * k;
        for (int s = 1; s <= 4; ++s) {
            PointF q = lerp(start, sc.B, easeIn(std::max(0.f, a - s * 25.f) / fly));
            cv.cloud(q, (6.f + s * 3.f) * k, s, s, rgb(170, 155, 130), 0.3f * (1.f - s / 5.f), false);
        }
        rockPoly(cv, p, R, 0.4f + a * 0.012f, fx.seed + 99u, ROCK_DARK, 1.f);
        return;
    }
    float h = a - fly;
    const PointF feet(sc.B.x, sc.B.y + sc.halfB);
    float v = clamp01(h / 600.f);
    if (h < 90.f) cv.glow(sc.B, 46.f * k, rgb(255, 220, 170), 0.6f * (1.f - h / 90.f));
    rockCracks(cv, feet, fx.seed + 7u, 44.f * k, 10, clamp01(1.f - (h - 600.f) / 300.f));
    cv.ring(feet, (10.f + 56.f * easeOut(v)) * k, 5.f * k * (1.f - v) + k, rgb(230, 210, 180), 0.7f * (1.f - v), 0.45f);
    rockDust(cv, feet, fx.seed + 8u, h, 44.f * k, 14, 1.f);
    rockDebris(cv, sc.B, fx.seed + 9u, h, 18, 0.17f, 2.6f, feet.y, ROCK_DARK);
    cv.light(sc.B, rgb(255, 220, 170), (int)(7 * (1.f - v)));
}

// Accelerock: investida rapidíssima envolta em rocha: faixa de vento com lascas de pedra ficando para trás e choque com
// estilhaços
void fxMv_accelerock(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float dash = 80.f;
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    float head = clamp01(t / dash);
    float fade = clamp01(1.f - (t - dash) / 250.f);
    if (fade > 0.f) {
        PointF front = lerp(sc.A, sc.B, head);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, std::max(sc.halfA, 10.f * k), 3.f * k, rgb(215, 200, 175), 0.45f * fade, false);
        for (int i = 0; i < 9; ++i) {
            float u = rnd(fx.seed, i, 1) * head;
            float side = srnd(fx.seed, i, 2) * 10.f * k;
            PointF p(sc.A.x + d.x * u + perp.x * side, sc.A.y + d.y * u + perp.y * side);
            rockPoly(cv, p, (1.6f + 1.2f * rnd(fx.seed, i, 3)) * k, i + t * 0.02f, fx.seed + i, ROCK_GRAY, fade);
        }
        for (int i = 0; i < 6; ++i) {
            float lane = srnd(fx.seed, i, 4) * 12.f * k;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            cv.taper({ a, PointF(a.x - dir.x * L * 0.5f * head, a.y - dir.y * L * 0.5f * head) }, 2.2f * k, 0.3f * k, WHITE, 0.8f * fade, false);
        }
    }
    float h = t - dash;
    if (h >= 0.f) {
        if (h < 50.f) cv.glow(sc.B, 20.f * k, WHITE, 0.6f * (1.f - h / 50.f));
        rockDebris(cv, sc.B, fx.seed + 7u, h, 8, 0.12f, 1.7f, sc.B.y + sc.halfB, ROCK_GRAY);
        rockDust(cv, PointF(sc.B.x, sc.B.y + sc.halfB), fx.seed + 9u, h, 16.f * k, 6, 0.8f);
    }
}

// Rollout: a criatura vira um pedregulho rolando até o alvo levantando poeira, com marcas no chão; bate e quica de leve
void fxMv_rollout(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.2f;
    const float roll = 380.f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float R = std::max(sc.halfA * 0.7f, 10.f * k);
    float u = easeIn(clamp01(t / roll));
    float stay = clamp01(1.f - (t - roll - 200.f) / 250.f);
    PointF g = lerp(feetA, feetB, std::min(u, 0.85f));
    float bounce = t > roll ? std::sin(clamp01((t - roll) / 200.f) * PI) * 8.f * k : 0.f;
    // marcas e poeira do rolamento
    cv.taper({ g, feetA }, 6.f * k, 2.f * k, rgb(70, 58, 45), 0.4f * stay, false);
    for (int i = 0; i < 5; ++i) {
        float uu = std::max(0.f, std::min(u, 0.85f) - i * 0.06f);
        PointF q = lerp(feetA, feetB, uu);
        cv.cloud(PointF(q.x, q.y - 4.f * k), (5.f + i * 2.f) * k, i + t * 0.01f, i, rgb(175, 160, 135), 0.35f * stay * (1.f - i / 6.f), false);
    }
    PointF c(g.x, g.y - R - bounce);
    cv.shade(PointF(g.x, g.y + 1.f * k), R * 1.1f, R * 0.3f, rgb(0, 0, 0), 0.35f * stay);
    rockPoly(cv, c, R, -t * 0.03f * (sc.B.x >= sc.A.x ? -1.f : 1.f), fx.seed, ROCK_GRAY, stay);
    if (t > roll) {
        float h = t - roll;
        if (h < 50.f) cv.glow(sc.B, 20.f * k, WHITE, 0.6f * (1.f - h / 50.f));
        rockDust(cv, feetB, fx.seed + 3u, h, 20.f * k, 8, 1.f);
        rockDebris(cv, sc.B, fx.seed + 5u, h, 6, 0.1f, 1.6f, feetB.y, ROCK_GRAY);
    }
}

// Stone Axe: uma lâmina de pedra (laje afiada) desce em arco sobre o alvo e, onde bate, espigões de rocha brotam em linha
// e ficam no chão um tempo
void fxMv_stone_axe(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float swing = 160.f;
    const float R = std::max(sc.halfB, 14.f * k) * 1.5f;
    float u = easeIn(clamp01(t / swing));
    float fade = clamp01(1.f - (t - swing - 80.f) / 150.f);
    if (fade > 0.f) {
        float ang = -2.4f + 1.9f * u;
        PointF tip(sc.B.x + std::cos(ang) * R, sc.B.y + std::sin(ang) * R);
        PointF handle(sc.B.x + std::cos(ang) * R * 0.2f, sc.B.y + std::sin(ang) * R * 0.2f);
        // lâmina de pedra: laje facetada ao longo do raio
        PointF n(-std::sin(ang), std::cos(ang));
        PointF b0(handle.x + n.x * 3.f * k, handle.y + n.y * 3.f * k), b1(handle.x - n.x * 3.f * k, handle.y - n.y * 3.f * k);
        PointF e0(tip.x + n.x * 8.f * k, tip.y + n.y * 8.f * k), e1(tip.x - n.x * 4.f * k, tip.y - n.y * 4.f * k);
        rockTri(cv, b0, e0, tip, rockShade(ROCK_GRAY, 1.2f), fade);
        rockTri(cv, b0, tip, b1, rockShade(ROCK_GRAY, 0.9f), fade);
        rockTri(cv, b1, tip, e1, rockShade(ROCK_GRAY, 0.6f), fade);
        cv.polyline({ b0, e0, tip, e1, b1 }, 1.2f * k, rockShade(ROCK_GRAY, 0.3f), fade, false);
        // rastro do golpe
        std::vector<PointF> arc;
        for (int i = 0; i <= 8; ++i) {
            float aa = ang - i * 0.12f;
            arc.emplace_back(sc.B.x + std::cos(aa) * R, sc.B.y + std::sin(aa) * R);
        }
        cv.taper(arc, 6.f * k, 0.5f * k, rgb(230, 215, 190), 0.6f * fade);
    }
    float h = t - swing;
    if (h >= 0.f) {
        const PointF feet(sc.B.x, sc.B.y + sc.halfB);
        if (h < 50.f) cv.glow(sc.B, 20.f * k, rgb(255, 230, 190), 0.6f * (1.f - h / 50.f));
        float stay = clamp01(1.f - (h - 450.f) / 300.f);
        rockCracks(cv, feet, fx.seed, 24.f * k, 6, stay);
        for (int i = 0; i < 5; ++i) {
            float a = h - i * 40.f;
            if (a < 0.f) continue;
            float off = (i - 2) * 9.f * k;
            PointF base(feet.x + off, feet.y + std::fabs(off) * 0.2f);
            float hh = (12.f + 8.f * rnd(fx.seed, i, 1) - std::fabs(off) * 0.3f) * k * easeOut(clamp01(a / 80.f)) * (0.4f + 0.6f * stay);
            stoneSpike(cv, base, hh, 3.5f * k, off * 0.02f, fx.seed + i, ROCK_GRAY, stay);
            rockDust(cv, base, fx.seed + i * 3u, a, 8.f * k, 3, 0.7f);
        }
        rockDebris(cv, sc.B, fx.seed + 11u, h, 6, 0.1f, 1.6f, feet.y, ROCK_GRAY);
    }
}

// Rock Polish (buff): lascas de pedra polida girando em volta da criatura, brilho de polimento varrendo o corpo e pó caindo
void fxMv_rock_polish(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    FxCanvas& c = *sc.self;
    const float k = c.k() * 1.2f;
    const float dur = (float)fx.duration;
    float env = clamp01(t / 150.f) * clamp01((dur - t) / 300.f);
    const float R = std::max(sc.halfA, 12.f * k) * 1.4f;
    for (int i = 0; i < 9; ++i) {
        float ang = i / 9.f * 2.f * PI + t * 0.008f;
        float hgt = std::sin(t * 0.004f + i) * sc.halfA * 0.6f;
        PointF p(sc.A.x + std::cos(ang) * R, sc.A.y + hgt + std::sin(ang) * R * 0.35f);
        rockPoly(c, p, 2.4f * k, ang * 2.f, fx.seed + i, rgb(190, 175, 150), env);
        if ((int)(t / 90.f + i) % 4 == 0) c.glow(PointF(p.x - 1.f * k, p.y - 1.f * k), 3.f * k, WHITE, 0.8f * env);
    }
    // brilho de polimento varrendo o corpo de cima a baixo
    float sweep = std::fmod(t / 500.f, 1.f);
    float y = sc.A.y - sc.halfA + sweep * sc.halfA * 2.f;
    c.line(PointF(sc.A.x - sc.halfA * 0.8f, y), PointF(sc.A.x + sc.halfA * 0.8f, y - 6.f * k), 4.f * k, WHITE, 0.55f * env);
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t / 600.f + i / 8.f, 1.f);
        PointF p(sc.A.x + srnd(fx.seed, i, 3) * sc.halfA, sc.A.y + u * sc.halfA * 1.2f);
        c.disc(p, 0.9f * k, 0.9f * k, 0.f, rgb(200, 185, 160), env * (1.f - u));
    }
    c.groundLight(PointF(sc.A.x, sc.A.y + sc.halfA), R * 1.2f, rgb(240, 225, 200), 0.25f * env);
}

// Rock Throw: uma pedra é arrancada do chão ao lado da criatura (com poeira), sobe e voa em arco alto girando com sombra
// no chão, e se espatifa no alvo em poeira, lascas quicando e rachadura
void fxMv_rock_throw(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF groundA(sc.A.x + 8.f * k, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const float lift = 150.f, travel = 360.f, r = 7.f * k;
    if (t < lift) {
        float u = easeOut(t / lift);
        cv.shade(groundA, r * 1.2f, r * 0.4f, rgb(0, 0, 0), 0.35f);
        rockCracks(cv, groundA, fx.seed + 1u, 12.f * k, 4, 1.f);
        rockDust(cv, groundA, fx.seed + 2u, t, 12.f * k, 5, 0.8f);
        rockPoly(cv, PointF(groundA.x, groundA.y - r * 0.6f - u * 18.f * k), r, t * 0.01f, fx.seed, ROCK_GRAY, 1.f);
        return;
    }
    float a = t - lift;
    PointF start(groundA.x, groundA.y - r * 0.6f - 18.f * k);
    if (a < travel) {
        float u = a / travel;
        PointF p = lerp(start, sc.B, u);
        p.y -= std::sin(u * PI) * 34.f * k;
        cv.shade(lerp(groundA, feetB, u), r * (0.7f + 0.4f * u), r * 0.35f, rgb(0, 0, 0), 0.3f);
        for (int s = 1; s <= 3; ++s) {
            float us = std::max(0.f, a - s * 25.f) / travel;
            PointF q = lerp(start, sc.B, us);
            q.y -= std::sin(us * PI) * 34.f * k;
            cv.cloud(q, (2.5f + s * 1.5f) * k, s, s, rgb(175, 160, 135), 0.3f * (1.f - s / 4.f), false);
        }
        rockPoly(cv, p, r, a * 0.02f, fx.seed, ROCK_GRAY, 1.f);
        return;
    }
    float h = a - travel;
    if (h < 60.f) cv.glow(sc.B, 18.f * k, rgb(255, 230, 190), 0.6f * (1.f - h / 60.f));
    rockCracks(cv, feetB, fx.seed + 3u, 18.f * k, 6, clamp01(1.f - (h - 400.f) / 300.f));
    rockDust(cv, feetB, fx.seed + 4u, h, 18.f * k, 8, 1.f);
    rockDebris(cv, PointF(sc.B.x, sc.B.y - 2.f * k), fx.seed + 5u, h, 9, 0.11f, 1.9f, feetB.y, ROCK_GRAY);
}
