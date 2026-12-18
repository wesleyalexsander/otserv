// FX refeitos à mão (substituem os dos lotes). Usa as peças de rock.inc (rockTri, rockShade, rockDust, rockCracks).

// quadrilátero cheio com uma cor (dois triângulos)
void woodQuad(FxCanvas& cv, const PointF& a, const PointF& b, const PointF& c, const PointF& d, const Color& color, float alpha)
{
    rockTri(cv, a, b, c, color, alpha);
    rockTri(cv, a, c, d, color, alpha);
}

// martelo de madeira: cabo saindo de 'pivot' no ângulo 'ang' com comprimento L; cabeça de tronco atravessada na ponta,
// com casca e veios, anéis nas duas pontas e musgo por cima. s = escala (px)
void woodHammer(FxCanvas& cv, const PointF& pivot, float ang, float L, float s, float alpha, uint32_t seed)
{
    if (alpha <= 0.01f) return;
    const float k = cv.k();
    const Color bark = rgb(112, 74, 42), barkDark = rgb(70, 44, 24), barkLight = rgb(160, 115, 70);
    const Color ringC = rgb(214, 178, 120), ringLine = rgb(150, 110, 65), moss = rgb(80, 150, 55);
    const PointF dir(std::cos(ang), std::sin(ang)), n(-dir.y, dir.x);
    // cabo
    const float hw = 3.2f * s;
    PointF end(pivot.x + dir.x * L, pivot.y + dir.y * L);
    woodQuad(cv, PointF(pivot.x + n.x * hw, pivot.y + n.y * hw), PointF(end.x + n.x * hw, end.y + n.y * hw),
             PointF(end.x - n.x * hw, end.y - n.y * hw), PointF(pivot.x - n.x * hw, pivot.y - n.y * hw), bark, alpha);
    cv.line(PointF(pivot.x + n.x * hw * 0.5f, pivot.y + n.y * hw * 0.5f), PointF(end.x + n.x * hw * 0.5f, end.y + n.y * hw * 0.5f),
            0.9f * k, barkLight, 0.7f * alpha, false);
    cv.line(PointF(pivot.x - n.x * hw * 0.6f, pivot.y - n.y * hw * 0.6f), PointF(end.x - n.x * hw * 0.6f, end.y - n.y * hw * 0.6f),
            0.9f * k, barkDark, 0.8f * alpha, false);
    // cabeça: tronco atravessado (comprido em n, grosso em dir)
    const float headLen = 11.f * s, headThick = 6.5f * s;
    PointF hc(end.x + dir.x * headThick * 0.4f, end.y + dir.y * headThick * 0.4f);
    PointF a0(hc.x + n.x * headLen - dir.x * headThick, hc.y + n.y * headLen - dir.y * headThick);
    PointF a1(hc.x + n.x * headLen + dir.x * headThick, hc.y + n.y * headLen + dir.y * headThick);
    PointF b1(hc.x - n.x * headLen + dir.x * headThick, hc.y - n.y * headLen + dir.y * headThick);
    PointF b0(hc.x - n.x * headLen - dir.x * headThick, hc.y - n.y * headLen - dir.y * headThick);
    // metade de cima mais clara (luz), de baixo mais escura: dá volume de tronco
    PointF m0 = lerp(a0, a1, 0.5f), m1 = lerp(b0, b1, 0.5f);
    bool firstLit = (a0.y + b0.y) < (a1.y + b1.y);
    woodQuad(cv, a0, m0, m1, b0, firstLit ? barkLight : bark, alpha);
    woodQuad(cv, m0, a1, b1, m1, firstLit ? bark : barkLight, alpha);
    // veios da casca ao longo do tronco
    for (int i = 0; i < 5; ++i) {
        float f = (i + 0.5f) / 5.f;
        PointF p0 = lerp(a0, a1, f), p1 = lerp(b0, b1, f);
        PointF w(srnd(seed, i, 1) * 1.5f * k, srnd(seed, i, 2) * 1.5f * k);
        cv.polyline({ p0, PointF(lerp(p0, p1, 0.35f).x + w.x, lerp(p0, p1, 0.35f).y + w.y), lerp(p0, p1, 0.7f), p1 }, 0.8f * k, barkDark,
                    0.7f * alpha, false);
    }
    // contorno
    cv.polyline({ a0, a1, b1, b0, a0 }, 1.2f * k, rgb(45, 28, 15), 0.9f * alpha, false);
    // anéis nas pontas do tronco (a ponta de cada lado vista de leve)
    for (int e = 0; e < 2; ++e) {
        PointF c = e == 0 ? lerp(a0, a1, 0.5f) : lerp(b0, b1, 0.5f);
        PointF out = e == 0 ? n : PointF(-n.x, -n.y);
        c = PointF(c.x + out.x * 1.f * s, c.y + out.y * 1.f * s);
        cv.disc(c, headThick * 0.35f, headThick, ang, ringC, alpha);
        for (int r = 1; r <= 3; ++r)
            cv.ring(c, headThick * 0.3f * r / 3.f, 0.7f * k, ringLine, 0.8f * alpha, 2.8f);
    }
    // musgo e folhinhas por cima
    for (int i = 0; i < 4; ++i) {
        PointF p = lerp(a0, b0, 0.2f + 0.2f * i);
        cv.disc(PointF(p.x - dir.x * 1.f * s, p.y - dir.y * 1.f * s), 2.4f * s, 1.3f * s, ang + i, moss, 0.9f * alpha);
    }
}

// Wood Hammer: cipós e folhas giram em volta da criatura montando um martelo de tronco no alto; ele desce em arco por
// cima e bate no alvo: clarão, onda achatada, rachaduras, lascas de madeira voando e quicando, folhas e poeira; o martelo
// se desfaz em folhas e quem usou sente o recuo (faíscas nele)
void fxMv_wood_hammer(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.35f;
    const float form = 260.f, swing = 170.f;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float dist = std::max(1.f, length(d));
    const float side = d.x >= 0.f ? 1.f : -1.f;
    // o martelo gira em volta de um ponto acima de quem usa; a cabeça termina em cima do alvo
    const PointF pivot(sc.A.x + d.x * 0.25f, sc.A.y - sc.halfA * 0.6f + d.y * 0.25f);
    PointF toTarget(sc.B.x - pivot.x, sc.B.y - sc.halfB * 0.3f - pivot.y);
    const float L = std::max(18.f * k, length(toTarget) - 9.f * k);
    const float endAng = std::atan2(toTarget.y, toTarget.x);
    const float startAng = endAng - side * 2.3f; // erguido para trás, por cima
    const float s = k;

    float alpha = clamp01(1.f - (t - form - swing - 260.f) / 220.f);
    float ang, scale;
    if (t < form) {
        float u = easeOut(t / form);
        ang = startAng;
        scale = u;
        // cipós girando e folhas convergindo
        for (int i = 0; i < 10; ++i) {
            float a = i / 10.f * 2.f * PI + t * 0.012f;
            float r = (1.f - u) * 34.f * k + 6.f * k;
            PointF p(pivot.x + std::cos(a) * r, pivot.y + std::sin(a) * r * 0.7f);
            piece(cv, Mat::Grass, p, 2.6f * k, a, 1.f, 1.f, fx.color, fx.seed, i);
        }
        cv.glow(pivot, 22.f * k * u, rgb(140, 230, 110), 0.35f);
    } else {
        float u = clamp01((t - form) / swing);
        float e = u * u * (3.f - 2.f * u);
        ang = startAng + (endAng - startAng) * easeIn(e);
        scale = 1.f;
        // rastro do golpe (arco da cabeça)
        if (u < 1.f || t - form - swing < 120.f) {
            std::vector<PointF> arc;
            float fade = u < 1.f ? 1.f : clamp01(1.f - (t - form - swing) / 120.f);
            for (int i = 0; i <= 10; ++i) {
                float aa = ang - side * i * 0.12f;
                arc.emplace_back(pivot.x + std::cos(aa) * (L + 6.f * k), pivot.y + std::sin(aa) * (L + 6.f * k));
            }
            cv.taper(arc, 18.f * k, 2.f * k, rgb(200, 170, 110), 0.35f * fade, false);
            cv.taper(arc, 6.f * k, 0.6f * k, rgb(170, 240, 130), 0.6f * fade);
        }
    }
    // sombra do martelo no chão
    PointF headPos(pivot.x + std::cos(ang) * L, pivot.y + std::sin(ang) * L);
    cv.shade(PointF(headPos.x, feetB.y + 1.f * k), 12.f * k * scale, 4.f * k * scale, rgb(0, 0, 0), 0.3f * alpha);
    woodHammer(cv, pivot, ang, L * scale, s * scale, alpha, fx.seed);

    // impacto
    float h = t - form - swing;
    if (h >= 0.f) {
        float v = clamp01(h / 500.f);
        if (h < 70.f) {
            cv.glow(sc.B, 34.f * k, rgb(255, 240, 200), 0.6f * (1.f - h / 70.f));
            cv.glow(sc.B, 12.f * k, WHITE, 1.f - h / 70.f);
        }
        rockCracks(cv, feetB, fx.seed + 3u, 30.f * k, 8, clamp01(1.f - (h - 500.f) / 300.f));
        cv.ring(feetB, (8.f + 40.f * easeOut(v)) * k, 4.f * k * (1.f - v) + k, rgb(235, 220, 190), 0.75f * (1.f - v), 0.45f);
        rockDust(cv, feetB, fx.seed + 4u, h, 28.f * k, 11, 1.f);
        // lascas de madeira: tiras finas girando, caem e quicam
        for (int i = 0; i < 12; ++i) {
            float life = 700.f;
            if (h > life) break;
            float a = rnd(fx.seed, i, 40) * 2.f * PI;
            float sp = (0.08f + 0.08f * rnd(fx.seed, i, 41)) * k;
            float vx = std::cos(a) * sp, vy = (std::sin(a) * 0.5f - 0.7f) * sp;
            float g = 0.0008f * k;
            float x = sc.B.x + vx * h, y = sc.B.y + vy * h + g * h * h;
            if (y > feetB.y) y = feetB.y - std::fabs(std::sin(h * 0.02f + i)) * 2.f * k;
            float fadeChip = 1.f - easeIn(h / life);
            float rot = rnd(fx.seed, i, 42) * 6.f + h * 0.02f * srnd(fx.seed, i, 43);
            cv.disc(PointF(x, y), 0.9f * k, 3.2f * k, rot, rgb(150, 105, 60), fadeChip);
            cv.disc(PointF(x - 0.4f * k, y), 0.4f * k, 2.6f * k, rot, rgb(215, 180, 125), 0.8f * fadeChip);
        }
        burst(cv, Mat::Grass, fx.color, sc.B, fx.seed + 7u, h, 10, 800.f, 0.09f, 2.6f, 0.6f, feetB.y);
        // o martelo se desfaz em folhas
        float gone = t - (form + swing + 260.f);
        if (gone > 0.f)
            burst(cv, Mat::Grass, fx.color, headPos, fx.seed + 11u, gone, 12, 700.f, 0.05f, 2.4f, 0.2f);
        // recuo em quem usou
        cv.sparks(sc.A, fx.seed + 13u, 6, h - 40.f, 320.f, 0.1f, rgb(255, 230, 190), 0.5f);
        cv.light(sc.B, rgb(255, 235, 190), (int)(5 * (1.f - v)));
    }
}

// punho de energia: palma, quatro nós dos dedos em cima, polegar de lado, contorno e luz; 'rot' gira o punho, s = escala
void energyFist(FxCanvas& cv, const PointF& c, float s, float rot, const Color& glowColor, float alpha)
{
    if (alpha <= 0.01f) return;
    const float k = cv.k();
    const Color skin = rgb(255, 200, 150), skinDark = rgb(205, 120, 80), line = rgb(120, 50, 30);
    const float cs = std::cos(rot), sn = std::sin(rot);
    auto P = [&](float x, float y) { return PointF(c.x + (x * cs - y * sn) * s, c.y + (x * sn + y * cs) * s); };
    cv.glow(c, 16.f * s, glowColor, 0.55f * alpha);
    // palma (sombra embaixo, base, luz em cima)
    cv.disc(P(0.f, 0.8f), 7.5f * s, 6.f * s, rot, skinDark, alpha);
    cv.disc(P(0.f, 0.f), 7.f * s, 5.8f * s, rot, skin, alpha);
    // nós dos dedos
    for (int i = 0; i < 4; ++i) {
        PointF kn = P(-5.f + i * 3.4f, -4.8f);
        cv.disc(kn, 2.1f * s, 2.f * s, rot, skin, alpha);
        cv.ring(kn, 1.9f * s, 0.6f * k, line, 0.6f * alpha, 1.f, 0.f, 0.f, false);
        cv.glow(P(-5.4f + i * 3.4f, -5.6f), 0.9f * s, WHITE, 0.6f * alpha);
    }
    // dedos dobrados (linhas) e polegar
    for (int i = 0; i < 3; ++i)
        cv.line(P(-3.3f + i * 3.4f, -3.5f), P(-3.3f + i * 3.4f, -0.5f), 0.7f * k, line, 0.5f * alpha, false);
    cv.disc(P(-6.5f, 0.5f), 2.2f * s, 3.6f * s, rot + 0.5f, skin, alpha);
    cv.ring(P(0.f, 0.f), 7.f * s, 0.9f * k, line, 0.7f * alpha, 0.83f, 0.f, 0.f, false);
}

// Hammer Arm: um braço de energia sai do ombro, ergue o punho bem alto (linhas de força convergindo) e desce como martelo
// em cima do alvo: clarão, duas ondas, rachaduras, poeira e pedrinhas; quem usou fica pesado (poeira nos pés, aura escura)
void fxMv_hammer_arm(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.35f;
    const float raise = 240.f, slam = 130.f;
    const Color energy = rgb(255, 120, 60);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB), feetA(sc.A.x, sc.A.y + sc.halfA);
    PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float side = d.x >= 0.f ? 1.f : -1.f;
    const PointF shoulder(sc.A.x + side * sc.halfA * 0.4f, sc.A.y - sc.halfA * 0.4f);
    const PointF top(lerp(sc.A, sc.B, 0.45f).x, std::min(sc.A.y, sc.B.y) - sc.S * 1.6f);
    const PointF hit(sc.B.x, sc.B.y - sc.halfB * 0.6f);
    PointF fist;
    float fistRot;
    if (t < raise) {
        float u = easeOut(t / raise);
        fist = lerp(PointF(shoulder.x + side * 8.f * k, shoulder.y), top, u);
        fistRot = -side * 0.4f * u;
        // linhas de força convergindo para o punho
        for (int i = 0; i < 8; ++i) {
            float a = i / 8.f * 2.f * PI + t * 0.006f;
            float r = (1.f - u) * 30.f * k + 10.f * k;
            PointF p(fist.x + std::cos(a) * r, fist.y + std::sin(a) * r);
            cv.taper({ PointF(p.x + std::cos(a) * 8.f * k, p.y + std::sin(a) * 8.f * k), p }, 0.4f * k, 2.f * k, energy, 0.8f * u);
        }
    } else {
        float u = clamp01((t - raise) / slam);
        fist = lerp(top, hit, easeIn(u));
        fistRot = -side * 0.4f + side * 0.4f * u;
        // rastro da descida
        cv.taper({ fist, lerp(top, fist, 0.6f), top }, 16.f * k, 3.f * k, energy, 0.4f * clamp01(1.f - (t - raise - slam) / 150.f));
    }
    float fade = clamp01(1.f - (t - raise - slam - 220.f) / 200.f);
    // braço de energia: do ombro ao punho, curvo
    if (fade > 0.f) {
        PointF elbow(lerp(shoulder, fist, 0.5f).x - side * 6.f * k, lerp(shoulder, fist, 0.5f).y - 8.f * k);
        std::vector<PointF> arm = { fist, elbow, shoulder };
        softStrip(cv, arm, { 15.f * k, 13.f * k, 10.f * k }, rgb(200, 80, 40), 0.6f * fade);
        cv.taper(arm, 9.f * k, 5.f * k, energy, 0.55f * fade);
        energyFist(cv, fist, k * 1.7f, fistRot, energy, fade);
        cv.light(fist, energy, (int)(3 * fade));
    }
    // impacto
    float h = t - raise - slam;
    if (h >= 0.f) {
        float v = clamp01(h / 550.f);
        if (h < 80.f) {
            cv.glow(hit, 36.f * k, rgb(255, 210, 160), 0.7f * (1.f - h / 80.f));
            cv.glow(hit, 12.f * k, WHITE, 1.f - h / 80.f);
        }
        for (int r = 0; r < 2; ++r) {
            float vv = clamp01((h - r * 90.f) / 450.f);
            if (vv <= 0.f || vv >= 1.f) continue;
            cv.ring(feetB, (8.f + 44.f * easeOut(vv)) * k, 4.f * k * (1.f - vv) + k, r ? energy : rgb(255, 235, 210), 0.8f * (1.f - vv), 0.45f);
        }
        // linhas de impacto saindo do ponto do golpe
        for (int i = 0; i < 9; ++i) {
            float a = i / 9.f * 2.f * PI;
            float r0 = (6.f + 14.f * easeOut(v)) * k, r1 = r0 + 12.f * k * (1.f - v);
            cv.taper({ PointF(hit.x + std::cos(a) * r1, hit.y + std::sin(a) * r1 * 0.8f), PointF(hit.x + std::cos(a) * r0, hit.y + std::sin(a) * r0 * 0.8f) },
                     0.4f * k, 2.6f * k, WHITE, 0.9f * (1.f - v));
        }
        rockCracks(cv, feetB, fx.seed + 3u, 34.f * k, 9, clamp01(1.f - (h - 500.f) / 300.f));
        rockDust(cv, feetB, fx.seed + 4u, h, 30.f * k, 12, 1.f);
        rockDebris(cv, PointF(sc.B.x, feetB.y - 3.f * k), fx.seed + 5u, h, 8, 0.11f, 1.6f, feetB.y, ROCK_GRAY);
        cv.light(hit, rgb(255, 200, 150), (int)(6 * (1.f - v)));
        // quem usou fica pesado: poeira assentando nos pés e uma aura escura breve
        float heavy = clamp01((h - 120.f) / 150.f) * clamp01(1.f - (h - 450.f) / 250.f);
        if (heavy > 0.f) {
            cv.shade(feetA, sc.halfA * 1.2f, sc.halfA * 0.35f, rgb(40, 30, 50), 0.3f * heavy);
            cv.glow(sc.A, sc.halfA * 1.4f, rgb(80, 60, 120), 0.25f * heavy);
            rockDust(cv, feetA, fx.seed + 6u, h - 120.f, 14.f * k, 6, 0.6f);
        }
    }
}
