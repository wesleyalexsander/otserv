// Strength: quem usa recua o punho juntando força (brilho âmbar), avança e acerta um soco pesado; o chão racha em
// volta do alvo, sobe poeira e pedrinhas.
void fxMv_strength(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float charge = 260.f, travel = 120.f, hitT = charge + travel;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float ang = std::atan2(dir.y, dir.x);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF hit(sc.B.x - dir.x * sc.halfB * 0.45f, sc.B.y - dir.y * sc.halfB * 0.35f);
    const Color skin = rgb(222, 168, 116), edge = rgb(84, 50, 28), power = rgb(255, 170, 60);
    auto fist = [&](const PointF& c, float s, float a) {
        cv.glow(c, 12.f * s, power, 0.4f * a);
        cv.disc(c, 8.f * s, 6.8f * s, ang, edge, a);
        cv.disc(c, 6.6f * s, 5.5f * s, ang, skin, a);
        for (int i = 0; i < 4; ++i) {
            float o = (i - 1.5f) * 2.7f * s;
            PointF kn(c.x + dir.x * 4.5f * s + perp.x * o, c.y + dir.y * 4.5f * s + perp.y * o);
            cv.disc(kn, 1.9f * s, 1.9f * s, 0.f, mix(skin, edge, 0.3f), a);
        }
    };
    const PointF start(sc.A.x - dir.x * 10.f * k, sc.A.y - dir.y * 10.f * k - 3.f * k);
    if (t < charge) {
        float u = t / charge;
        PointF c(sc.A.x - dir.x * (3.f + 7.f * easeOut(u)) * k, sc.A.y - dir.y * (3.f + 7.f * easeOut(u)) * k - 3.f * k);
        for (int i = 0; i < 8; ++i) {
            float a0 = rnd(fx.seed, i, 1) * 2.f * PI;
            float uu = clamp01(u * 1.3f - rnd(fx.seed, i, 2) * 0.3f);
            float r = 26.f * (1.f - uu) * k;
            PointF p(c.x + std::cos(a0) * r, c.y + std::sin(a0) * r * 0.7f);
            cv.glow(p, 3.f * k, power, 0.9f * bump(uu));
        }
        cv.glow(c, (10.f + 8.f * u) * k, power, 0.3f + 0.3f * u);
        fist(c, k * (0.85f + 0.2f * u), clamp01(u * 4.f));
        cv.light(c, power, 2);
    } else if (t < hitT) {
        float u = easeIn((t - charge) / travel);
        PointF c = lerp(start, hit, u);
        cv.taper({ c, lerp(start, c, 0.5f), start }, 14.f * k, 3.f * k, rgb(255, 205, 140), 0.55f, false);
        for (int i = 0; i < 5; ++i) {
            float lane = srnd(fx.seed, i, 3) * 8.f * k;
            PointF a(c.x + perp.x * lane - dir.x * 6.f * k, c.y + perp.y * lane - dir.y * 6.f * k);
            PointF b(a.x - dir.x * 22.f * k, a.y - dir.y * 22.f * k);
            cv.taper({ a, b }, 2.8f * k, 0.4f * k, rgb(130, 85, 45), 0.7f, false);
        }
        fist(c, k * 1.05f, 1.f);
        cv.light(c, power, 2);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 500.f);
    float fade = clamp01((D - t) / 300.f);
    groundMark(cv, Mat::Ground, feetB, 16.f * k, 0.7f * clamp01(a / 80.f) * fade, fx.seed);
    // rachaduras abrindo no chão em volta dos pés do alvo
    float grow = easeOut(clamp01(a / 140.f));
    for (int i = 0; i < 7; ++i) {
        float ca = (i + 0.5f) / 7.f * 2.f * PI + srnd(fx.seed, i, 4) * 0.35f;
        float len = (14.f + 10.f * rnd(fx.seed, i, 5)) * k * grow;
        std::vector<PointF> pts;
        for (int j = 0; j <= 3; ++j) {
            float r = len * j / 3.f;
            float jit = j == 0 ? 0.f : srnd(fx.seed, i * 7 + j, 6) * 3.f * k;
            pts.emplace_back(feetB.x + std::cos(ca) * r - std::sin(ca) * jit,
                             feetB.y + (std::sin(ca) * r + std::cos(ca) * jit) * 0.5f);
        }
        cv.polyline(pts, 2.6f * k, rgb(52, 38, 28), 0.85f * fade, false);
    }
    if (a < 120.f) fist(hit, k * 1.05f, 1.f - a / 120.f);
    if (a < 70.f) {
        cv.glow(hit, 28.f * k, power, 0.7f * (1.f - a / 70.f));
        cv.glow(hit, 10.f * k, rgb(255, 245, 220), 1.f - a / 70.f);
    }
    cv.ring(hit, (6.f + 20.f * easeOut(v)) * k, (3.f * (1.f - v) + 0.8f) * k, rgb(255, 215, 160), 0.8f * (1.f - v), 0.8f);
    cv.ring(feetB, (8.f + 34.f * easeOut(v)) * k, (3.5f * (1.f - v) + 0.8f) * k, rgb(190, 150, 100), 0.7f * (1.f - v), 0.5f);
    for (int i = 0; i < 8; ++i) {
        float u = clamp01((a - (i % 2) * 30.f) / 650.f);
        if (u <= 0.f) continue;
        float ca = i / 8.f * 2.f * PI;
        PointF p(feetB.x + std::cos(ca) * (5.f + 20.f * easeOut(u)) * k,
                 feetB.y + std::sin(ca) * (2.f + 9.f * easeOut(u)) * k - u * 10.f * k);
        cv.cloud(p, (5.f + 9.f * u) * k, i + u, i, rgb(186, 168, 140), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 7u, a, 8, 620.f, 0.1f, 2.f, 0.7f, feetB.y);
    cv.light(hit, power, (int)(5.f * (1.f - v)));
}

// Stuff Cheeks: frutinhas vermelhas e roxas voam em arco até a boca de quem usa, as bochechas incham rosadas e um
// brilho alaranjado de energia sobe do chão.
void fxMv_stuff_cheeks(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF mouth(sc.A.x, sc.A.y - sc.halfA * 0.3f);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const float fade = clamp01((D - t) / 300.f);
    // frutinhas
    for (int i = 0; i < 5; ++i) {
        float st = i * 80.f, travel = 280.f;
        float u = (t - st) / travel;
        if (u < 0.f || u > 1.f) continue;
        float a0 = -PI * 0.5f + (i - 2) * 0.7f + srnd(fx.seed, i, 1) * 0.2f;
        PointF from(sc.A.x + std::cos(a0) * 34.f * k, sc.A.y + std::sin(a0) * 22.f * k);
        float e = easeIn(u);
        PointF p = lerp(from, mouth, e);
        p.y -= std::sin(u * PI) * 12.f * k;
        float r = 4.2f * k * (1.f - 0.5f * e);
        Color berry = i % 2 ? rgb(150, 50, 170) : rgb(220, 40, 55);
        cv.shade(PointF(p.x, p.y + 1.f * k), r * 1.3f, r * 1.1f, rgb(40, 20, 30), 0.4f);
        cv.disc(p, r + 1.f * k, r + 1.f * k, 0.f, darker(berry, 0.5f), 1.f);
        cv.disc(p, r, r, 0.f, berry, 1.f);
        cv.disc(PointF(p.x - r * 0.35f, p.y - r * 0.35f), r * 0.3f, r * 0.3f, 0.f, rgb(255, 235, 240), 0.9f);
        cv.line(PointF(p.x, p.y - r), PointF(p.x + 2.f * k, p.y - r - 3.f * k), 2.5f * k, rgb(60, 150, 50), 1.f, false);
        if (u > 0.9f) cv.glow(mouth, 8.f * k, rgb(255, 200, 120), (u - 0.9f) * 6.f);
    }
    // bochechas cheias
    float puff = easeOut(clamp01((t - 300.f) / 350.f)) * fade;
    if (puff > 0.f) {
        float wob = 1.f + 0.06f * std::sin(t * 0.03f);
        for (int s = -1; s <= 1; s += 2) {
            PointF c(mouth.x + s * 9.f * k, mouth.y + 1.f * k);
            float r = (2.f + 5.f * puff) * k * wob;
            cv.disc(c, r + 1.2f * k, r * 0.9f + 1.2f * k, 0.f, rgb(170, 70, 80), 0.85f * puff);
            cv.disc(c, r, r * 0.9f, 0.f, rgb(255, 160, 165), 0.9f * puff);
            cv.disc(PointF(c.x - r * 0.3f, c.y - r * 0.35f), r * 0.3f, r * 0.25f, 0.f, rgb(255, 235, 235), 0.8f * puff);
        }
    }
    // energia subindo
    float b = t - 650.f;
    if (b >= 0.f) {
        float u = clamp01(b / (D - 650.f));
        cv.groundLight(feetA, 22.f * k, rgb(255, 160, 60), 0.5f * bump(u));
        for (int r = 0; r < 2; ++r) {
            float ru = clamp01((b - r * 150.f) / 450.f);
            if (ru <= 0.f || ru >= 1.f) continue;
            cv.ring(PointF(feetA.x, feetA.y - ru * 10.f * k), (8.f + 18.f * easeOut(ru)) * k, 2.6f * k, rgb(255, 150, 50),
                    0.8f * (1.f - ru), 0.45f);
        }
        for (int i = 0; i < 10; ++i) {
            float pu = clamp01((b - rnd(fx.seed, i, 2) * 200.f) / 450.f);
            if (pu <= 0.f || pu >= 1.f) continue;
            PointF p(sc.A.x + srnd(fx.seed, i, 3) * 16.f * k, feetA.y - pu * (sc.halfA * 2.f + 10.f * k));
            cv.line(PointF(p.x, p.y + 6.f * k), p, 2.6f * k, rgb(255, 170, 60), 0.9f * bump(pu));
            cv.glow(p, 3.f * k, rgb(255, 235, 170), bump(pu));
        }
        cv.light(sc.A, rgb(255, 160, 60), (int)(3.f * bump(u)));
    }
}

// Super Fang: duas fileiras de presas enormes (marfim com contorno escuro) fecham sobre o alvo; no fechamento um corte
// vermelho horizontal racha o alvo ao meio e ficam marcas de mordida.
void fxMv_super_fang(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float close = 220.f;
    const PointF B = sc.B;
    const float h = std::max(sc.halfB, 12.f * k);
    const Color ivory = rgb(250, 242, 215), outline = rgb(70, 40, 30);
    auto fang = [&](const PointF& root, const PointF& tip, float w, float a) {
        PointF d(tip.x - root.x, tip.y - root.y);
        float len = std::max(0.01f, length(d));
        PointF n(-d.y / len, d.x / len);
        for (int pass = 0; pass < 2; ++pass) {
            float ww = pass == 0 ? w + 1.6f * k : w;
            Color c = pass == 0 ? outline : ivory;
            for (int j = 0; j < 4; ++j) {
                float o = (j / 3.f - 0.5f) * ww;
                PointF r(root.x + n.x * o, root.y + n.y * o);
                cv.line(r, tip, pass == 0 ? 3.4f * k : 2.6f * k, c, a, false);
            }
        }
        cv.glow(PointF(root.x * 0.7f + tip.x * 0.3f, root.y * 0.7f + tip.y * 0.3f), 2.f * k, WHITE, 0.6f * a);
    };
    // aura escura antes da mordida
    float pre = clamp01(t / close);
    if (t < close + 120.f) cv.shade(B, h * 1.6f, h * 1.3f, rgb(60, 20, 30), 0.35f * pre * clamp01((close + 120.f - t) / 120.f));
    if (t < close + 260.f) {
        float u = easeIn(pre);
        float a = clamp01(t / 60.f) * clamp01((close + 260.f - t) / 120.f);
        float gap = (1.f - u) * h * 1.2f;
        for (int s = -1; s <= 1; s += 2) {
            for (int f = -1; f <= 1; f += 2) {
                float x = B.x + f * 7.f * k;
                float y0 = B.y + s * (gap + h * 0.55f);
                PointF root(x, y0), tip(x + f * 1.f * k, y0 - s * h * 0.55f);
                fang(root, tip, 7.f * k, a);
            }
            // gengiva escura que segura as presas
            cv.line(PointF(B.x - 13.f * k, B.y + s * (gap + h * 0.6f)), PointF(B.x + 13.f * k, B.y + s * (gap + h * 0.6f)),
                    4.f * k, rgb(140, 40, 60), a, false);
        }
    }
    float a = t - close;
    if (a < 0.f) return;
    float v = clamp01(a / 420.f);
    float fade = clamp01((D - t) / 250.f);
    if (a < 70.f) {
        cv.glow(B, 26.f * k, rgb(255, 80, 70), 0.7f * (1.f - a / 70.f));
        cv.glow(B, 9.f * k, WHITE, 1.f - a / 70.f);
    }
    // corte horizontal: metade da vida
    float cut = easeOut(clamp01(a / 90.f));
    float w = h * 1.4f * cut;
    cv.line(PointF(B.x - w, B.y), PointF(B.x + w, B.y), 4.f * k * (1.f - v) + 1.f * k, rgb(200, 20, 30), 0.9f * (1.f - v), false);
    cv.line(PointF(B.x - w, B.y), PointF(B.x + w, B.y), 2.f * k * (1.f - v) + 0.5f * k, rgb(255, 200, 190), (1.f - v));
    cv.ring(B, (8.f + 22.f * easeOut(v)) * k, (2.6f * (1.f - v) + 0.6f) * k, rgb(255, 90, 80), 0.75f * (1.f - v), 0.7f);
    // marcas de mordida que escorrem
    for (int i = 0; i < 4; ++i) {
        float x = B.x + (i < 2 ? -7.f : 7.f) * k;
        float y = B.y + (i % 2 ? 1.f : -1.f) * 4.f * k;
        float drip = easeOut(clamp01(a / 400.f)) * (4.f + 4.f * rnd(fx.seed, i, 1)) * k;
        cv.taper({ PointF(x, y + drip), PointF(x, y) }, 3.f * k, 2.f * k, rgb(170, 10, 25), 0.9f * fade, false);
        cv.disc(PointF(x, y), 2.f * k, 2.f * k, 0.f, rgb(120, 0, 15), 0.9f * fade);
    }
    burst(cv, Mat::Normal, fx.color, B, fx.seed + 3u, a, 6, 380.f, 0.11f, 1.4f, 0.4f);
}

// Supersonic: arcos de som agudos (azul claro com contorno) saem da boca de quem usa e vibram até o alvo; no alvo
// ficam bolinhas de tontura girando acima da cabeça e uma onda trêmula.
void fxMv_supersonic(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const float base = std::atan2(d.y, d.x);
    const PointF mouth(sc.A.x, sc.A.y - sc.halfA * 0.3f);
    const float travel = 420.f;
    const Color fill = rgb(170, 235, 255), edge = rgb(30, 100, 160);
    if (t < 520.f) cv.glow(mouth, 8.f * k, fill, 0.5f + 0.3f * std::sin(t * 0.08f));
    for (int w = 0; w < 6; ++w) {
        float u = (t - w * 70.f) / travel;
        if (u < 0.f || u > 1.f) continue;
        float r = u * L;
        float spread = 0.45f + 0.15f * u;
        float a = clamp01(u * 5.f) * (1.f - u * 0.6f);
        std::vector<PointF> pts;
        for (int j = 0; j < 5; ++j) {
            float ang = base + (j / 4.f - 0.5f) * 2.f * spread;
            float rr = r + std::sin(j * 2.1f + t * 0.09f) * 1.5f * k;
            pts.emplace_back(mouth.x + std::cos(ang) * rr, mouth.y + std::sin(ang) * rr);
        }
        cv.polyline(pts, 4.f * k, edge, 0.7f * a, false);
        cv.polyline(pts, 2.6f * k, fill, a);
    }
    float h = t - travel;
    if (h < 0.f) return;
    float fade = clamp01((D - t) / 300.f);
    const PointF head(sc.B.x, sc.B.y - sc.halfB * 0.9f);
    if (h < 80.f) cv.glow(sc.B, 20.f * k, fill, 0.6f * (1.f - h / 80.f));
    float hv = clamp01(h / 350.f);
    cv.ring(sc.B, (8.f + 18.f * easeOut(hv)) * k, 2.6f * k, edge, 0.6f * (1.f - hv), 0.85f, 0.08f, t * 0.05f, false);
    cv.ring(sc.B, (8.f + 18.f * easeOut(hv)) * k, 1.6f * k, fill, 0.8f * (1.f - hv), 0.85f, 0.08f, t * 0.05f);
    float app = clamp01(h / 150.f) * fade;
    cv.ring(head, 11.f * k, 2.5f * k, rgb(120, 200, 240), 0.5f * app, 0.35f, 0.05f, t * 0.02f);
    for (int i = 0; i < 3; ++i) {
        float ang = t * 0.012f + i * 2.f * PI / 3.f;
        PointF p(head.x + std::cos(ang) * 11.f * k, head.y + std::sin(ang) * 11.f * k * 0.35f);
        float sz = (2.4f + 0.8f * std::sin(ang)) * k;
        cv.disc(p, sz + 0.8f * k, sz + 0.8f * k, 0.f, edge, app);
        cv.disc(p, sz, sz, 0.f, rgb(255, 245, 160), app);
        cv.glow(p, sz * 2.f, rgb(255, 240, 150), 0.5f * app);
    }
    cv.light(sc.B, fill, (int)(2.f * app));
}

// Swallow: uma bola de luz morna aparece na boca, desce pela garganta até a barriga e se espalha em ondas rosadas pelo
// corpo; faíscas de cura em cruz sobem em volta.
void fxMv_swallow(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF mouth(sc.A.x, sc.A.y - sc.halfA * 0.35f);
    const PointF belly(sc.A.x, sc.A.y + sc.halfA * 0.25f);
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color warm = rgb(255, 150, 170), core = rgb(255, 235, 210), heal = rgb(110, 230, 120);
    if (t < 300.f) {
        float u = t / 300.f;
        float r = (3.f + 4.f * easeOut(u)) * k * (1.f + 0.08f * std::sin(t * 0.05f));
        PointF p(mouth.x, mouth.y - 8.f * k * (1.f - u));
        cv.glow(p, r * 2.4f, warm, 0.6f);
        cv.disc(p, r, r, 0.f, warm, 0.95f);
        cv.disc(p, r * 0.55f, r * 0.55f, 0.f, core, 1.f, true);
        cv.light(p, warm, 2);
    } else if (t < 520.f) {
        float u = easeIn((t - 300.f) / 220.f);
        PointF p = lerp(mouth, belly, u);
        cv.line(mouth, p, 3.f * k, warm, 0.6f);
        cv.disc(p, 5.f * k * (1.f - 0.3f * u), 5.f * k * (1.f - 0.3f * u), 0.f, warm, 0.9f, true);
        cv.glow(p, 6.f * k, core, 0.8f);
    }
    float a = t - 520.f;
    if (a < 0.f) return;
    float rest = std::max(1.f, D - 520.f);
    float u = clamp01(a / rest);
    cv.glow(belly, (8.f + 10.f * bump(u)) * k, warm, 0.7f * (1.f - u));
    cv.groundLight(feetA, 24.f * k, heal, 0.5f * bump(u));
    for (int r = 0; r < 3; ++r) {
        float ru = clamp01((a - r * 120.f) / 420.f);
        if (ru <= 0.f || ru >= 1.f) continue;
        cv.ring(belly, (4.f + 18.f * easeOut(ru)) * k, 2.6f * k, warm, 0.7f * (1.f - ru), 0.8f);
    }
    for (int i = 0; i < 8; ++i) {
        float pu = clamp01((a - rnd(fx.seed, i, 1) * 300.f) / 500.f);
        if (pu <= 0.f || pu >= 1.f) continue;
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * 18.f * k, feetA.y - 4.f * k - pu * (sc.halfA * 2.f + 8.f * k));
        float s = 3.5f * k * bump(pu) + 1.f * k;
        float al = bump(pu);
        cv.line(PointF(p.x - s, p.y), PointF(p.x + s, p.y), 2.6f * k, darker(heal, 0.4f), al, false);
        cv.line(PointF(p.x, p.y - s), PointF(p.x, p.y + s), 2.6f * k, darker(heal, 0.4f), al, false);
        cv.line(PointF(p.x - s, p.y), PointF(p.x + s, p.y), 1.6f * k, heal, al);
        cv.line(PointF(p.x, p.y - s), PointF(p.x, p.y + s), 1.6f * k, heal, al);
    }
    cv.light(sc.A, heal, (int)(3.f * bump(u)));
}

// Swift: uma rajada de estrelas douradas de cinco pontas, girando com rastro de brilho, sai em leque para a frente e
// estoura em faíscas no fim do alcance.
void fxMv_swift(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float halfW = sc.S * 1.1f;
    const float travel = 420.f;
    const Color gold = rgb(255, 225, 70), rim = rgb(220, 110, 20);
    auto star = [&](const PointF& c, float r, float rot, float a) {
        cv.glow(c, r * 1.8f, rgb(255, 210, 90), 0.45f * a);
        for (int pass = 0; pass < 2; ++pass) {
            for (int j = 0; j < 5; ++j) {
                float ang = rot + j * 2.f * PI / 5.f - PI * 0.5f;
                PointF tip(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r);
                if (pass == 0) cv.line(c, tip, 4.4f * k, rim, a, false);
                else cv.line(c, tip, 2.6f * k, gold, a);
            }
        }
        cv.disc(c, r * 0.38f, r * 0.38f, 0.f, rgb(255, 250, 200), a, true);
    };
    if (t < 380.f) cv.glow(sc.from, 10.f * k, gold, 0.5f * (1.f - t / 380.f));
    for (int i = 0; i < 9; ++i) {
        float st = i * 40.f;
        float a = t - st;
        if (a < 0.f) continue;
        float lane = srnd(fx.seed, i, 1);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            float wav = std::sin(u * PI * 2.f + i) * 3.f * k;
            return PointF(sc.from.x + dir.x * u * L + perp.x * (lane * halfW * u + wav),
                          sc.from.y + dir.y * u * L + perp.y * (lane * halfW * u + wav));
        };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 14.f, 6), 6.f * k, 1.f * k, rgb(255, 200, 80), 0.6f);
            star(p, 6.f * k, a * 0.02f + i, 1.f);
            if (i % 3 == 0) cv.light(p, gold, 2);
        } else {
            float h = a - travel;
            if (h > 400.f) continue;
            PointF p = at(travel);
            if (h < 60.f) star(p, 6.f * k * (1.f + h / 60.f), i * 1.f, 1.f - h / 60.f);
            cv.sparks(p, fx.seed + i * 13u, 4, h, 320.f, 0.1f, gold, 0.4f);
        }
    }
}

// Swords Dance: quatro espadas de aço giram em volta de quem usa subindo em espiral e no fim se cruzam acima da
// cabeça com um clarão.
void fxMv_swords_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const float spin = 900.f;
    const Color steel = rgb(170, 180, 195), dark = rgb(45, 50, 65), hilt = rgb(150, 95, 40), gold = rgb(240, 200, 80);
    auto sword = [&](const PointF& base, float tilt, float a) {
        PointF up(std::sin(tilt), -std::cos(tilt));
        PointF side(-up.y, up.x);
        PointF tip(base.x + up.x * 18.f * k, base.y + up.y * 18.f * k);
        PointF pom(base.x - up.x * 5.f * k, base.y - up.y * 5.f * k);
        cv.line(pom, base, 3.f * k, hilt, a, false);
        cv.line(PointF(base.x - side.x * 4.5f * k, base.y - side.y * 4.5f * k),
                PointF(base.x + side.x * 4.5f * k, base.y + side.y * 4.5f * k), 2.6f * k, gold, a, false);
        cv.line(base, tip, 4.6f * k, dark, a, false);
        cv.line(base, tip, 3.f * k, steel, a, false);
        cv.line(PointF(base.x + up.x * 2.f * k, base.y + up.y * 2.f * k), tip, 1.2f * k, WHITE, a);
    };
    cv.groundLight(feetA, 24.f * k, rgb(200, 210, 230), 0.35f * clamp01(t / 200.f) * clamp01((D - t) / 300.f));
    if (t < spin) {
        float u = t / spin;
        float app = clamp01(t / 150.f);
        for (int i = 0; i < 4; ++i) {
            float ang = t * 0.011f + i * PI * 0.5f;
            float depth = std::sin(ang);
            float rx = 22.f * k, ry = 8.f * k;
            PointF base(sc.A.x + std::cos(ang) * rx, feetA.y - 6.f * k + depth * ry - easeOut(u) * sc.halfA * 1.2f);
            float a = app * (depth < 0.f ? 0.55f : 1.f);
            sword(base, std::cos(ang) * 0.35f, a);
            PointF gp(base.x, base.y - 9.f * k);
            cv.glow(gp, 8.f * k, rgb(220, 230, 255), 0.25f * a);
        }
        // rastro de corte em volta
        std::vector<PointF> arc;
        for (int j = 0; j < 7; ++j) {
            float ang = t * 0.011f - j * 0.12f;
            arc.emplace_back(sc.A.x + std::cos(ang) * 22.f * k, feetA.y - 2.f * k + std::sin(ang) * 8.f * k - easeOut(u) * sc.halfA * 1.2f);
        }
        cv.taper(arc, 3.f * k, 0.8f * k, rgb(200, 220, 255), 0.6f * app);
    } else {
        float a = t - spin;
        float rest = std::max(1.f, D - spin);
        float u = clamp01(a / 180.f);
        float fade = clamp01(1.f - (a - 180.f) / (rest - 180.f));
        PointF top(sc.A.x, sc.Atop.y - 8.f * k);
        for (int i = 0; i < 4; ++i) {
            float off = (i - 1.5f) * 10.f * k * (1.f - easeOut(u));
            float tilt = (i < 2 ? -1.f : 1.f) * (0.35f + 0.1f * (i % 2));
            PointF base(top.x + off - std::sin(tilt) * 6.f * k, top.y + 10.f * k);
            sword(base, tilt, fade);
        }
        if (a < 120.f) {
            cv.glow(top, 22.f * k, rgb(220, 235, 255), 0.8f * (1.f - a / 120.f));
            cv.glow(top, 7.f * k, WHITE, 1.f - a / 120.f);
        }
        cv.sparks(top, fx.seed, 8, a, 380.f, 0.11f, rgb(220, 230, 255), 0.7f);
        cv.light(top, rgb(220, 230, 255), (int)(4.f * fade));
    }
}

// Tail Slap: uma cauda fofa cor de creme chicoteia o alvo três vezes, alternando os lados, com rastro curvo e
// estalos brancos a cada acerto.
void fxMv_tail_slap(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const PointF B = sc.B;
    const float R = std::max(sc.halfB * 1.25f, 16.f * k);
    const Color fur = rgb(245, 225, 180), furDark = rgb(150, 110, 60);
    for (int s = 0; s < 3; ++s) {
        float st = 60.f + s * 190.f;
        float a = t - st;
        if (a < 0.f || a > 520.f) continue;
        float side = s % 2 ? -1.f : 1.f;
        float swing = 170.f;
        float u = clamp01(a / swing);
        float fade = clamp01(1.f - (a - swing) / 150.f);
        if (fade > 0.f) {
            std::vector<PointF> pts;
            for (int j = 0; j < 7; ++j) {
                float uu = std::max(0.f, u - j * 0.07f);
                float ang = side > 0.f ? (-2.6f + 2.6f * easeOut(uu)) : (-0.54f - 2.6f * easeOut(uu));
                pts.emplace_back(B.x + std::cos(ang) * R, B.y + std::sin(ang) * R * 0.75f);
            }
            cv.taper(pts, 11.f * k, 2.f * k, furDark, 0.75f * fade, false);
            cv.taper(pts, 8.f * k, 1.5f * k, fur, 0.95f * fade, false);
            PointF tip = pts[0];
            cv.cloud(tip, 6.f * k, a * 0.01f, s, fur, 0.9f * fade, false);
            cv.disc(tip, 4.f * k, 4.f * k, 0.f, rgb(255, 245, 225), 0.8f * fade);
        }
        float h = a - swing * 0.8f;
        if (h >= 0.f) {
            float v = clamp01(h / 300.f);
            PointF hp(B.x - side * R * 0.25f, B.y - R * 0.2f);
            if (h < 60.f) {
                cv.glow(hp, 16.f * k, rgb(255, 240, 200), 0.7f * (1.f - h / 60.f));
                for (int j = 0; j < 5; ++j) {
                    float ang = j / 5.f * 2.f * PI + s;
                    PointF e(hp.x + std::cos(ang) * 11.f * k, hp.y + std::sin(ang) * 11.f * k);
                    cv.line(PointF(hp.x + std::cos(ang) * 4.f * k, hp.y + std::sin(ang) * 4.f * k), e, 2.8f * k,
                            rgb(255, 190, 90), 1.f - h / 60.f);
                }
            }
            cv.ring(hp, (5.f + 14.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(255, 215, 150), 0.8f * (1.f - v), 0.7f);
            burst(cv, Mat::Normal, fx.color, hp, fx.seed + s * 17u, h, 4, 300.f, 0.1f, 1.3f, 0.4f);
        }
    }
}

// Take Down: investida descontrolada envolta num rastro avermelhado, choque pesado que joga poeira e pedras no alvo e
// um tranco de recuo (faíscas vermelhas) em quem usou.
void fxMv_take_down(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float dash = 150.f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA), feetB(sc.B.x, sc.B.y + sc.halfB);
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color rage = rgb(230, 70, 50);
    // sulco no chão
    float skid = clamp01(t / dash) * clamp01((D - t) / 350.f);
    PointF sb = lerp(feetA, feetB, 0.85f * clamp01(t / dash));
    cv.taper({ sb, feetA }, 7.f * k, 2.f * k, rgb(70, 52, 38), 0.5f * skid, false);
    if (t < dash + 180.f) {
        float head = clamp01(t / dash);
        float fade = clamp01(1.f - (t - dash) / 180.f);
        PointF front = lerp(sc.A, sc.B, head * 0.9f);
        float w = std::max(sc.halfA, sc.halfB) * 1.6f;
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, w, 5.f * k, rage, 0.35f * fade, true);
        cv.taper({ front, lerp(sc.A, front, 0.5f), sc.A }, w * 0.6f, 3.f * k, rgb(255, 230, 200), 0.35f * fade, false);
        for (int i = 0; i < 8; ++i) {
            float lane = srnd(fx.seed, i, 2) * std::max(sc.halfA, 12.f * k);
            float len = (0.3f + 0.4f * rnd(fx.seed, i, 3)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 3.f * k, 0.4f * k, i % 2 ? rage : rgb(255, 245, 230), 0.85f * fade, false);
        }
        for (int i = 0; i < 4; ++i) {
            PointF g = lerp(feetA, feetB, (i + 0.5f) / 4.f * head);
            cv.cloud(PointF(g.x, g.y - 3.f * k), (6.f + 2.f * i) * k, i + t * 0.01f, i, rgb(190, 175, 150), 0.4f * fade, false);
        }
    }
    float a = t - dash;
    if (a < 0.f) return;
    float v = clamp01(a / 480.f);
    PointF hit(sc.B.x - dir.x * sc.halfB * 0.5f, sc.B.y - dir.y * sc.halfB * 0.4f);
    if (a < 80.f) {
        cv.glow(hit, 30.f * k, rgb(255, 170, 120), 0.7f * (1.f - a / 80.f));
        cv.glow(hit, 10.f * k, WHITE, 1.f - a / 80.f);
    }
    cv.ring(hit, (6.f + 30.f * easeOut(v)) * k, (3.f * (1.f - v) + 0.7f) * k, rgb(255, 200, 160), 0.8f * (1.f - v), 0.6f);
    cv.ring(feetB, (8.f + 30.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.6f * k, rgb(150, 115, 80), 0.6f * (1.f - v), 0.45f);
    groundMark(cv, Mat::Ground, feetB, 14.f * k, 0.6f * clamp01(a / 80.f) * clamp01((D - t) / 300.f), fx.seed);
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((a - (i % 3) * 20.f) / 680.f);
        if (u <= 0.f) continue;
        float ang = i / 10.f * 2.f * PI;
        float push = 0.6f + 0.7f * std::max(0.f, std::cos(ang) * dir.x + std::sin(ang) * dir.y);
        PointF p(feetB.x + std::cos(ang) * (4.f + 18.f * easeOut(u)) * k * push,
                 feetB.y + std::sin(ang) * (2.f + 8.f * easeOut(u)) * k * push - u * 9.f * k);
        cv.cloud(p, (5.f + 10.f * u) * k, i + u, i, rgb(190, 176, 152), 0.55f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5u, a, 7, 560.f, 0.1f, 1.8f, 0.6f, feetB.y);
    // recuo em quem usou
    float r = a - 60.f;
    if (r >= 0.f && r < 360.f) {
        float ru = r / 360.f;
        cv.glow(sc.A, 16.f * k, rage, 0.45f * (1.f - ru));
        for (int i = 0; i < 4; ++i) {
            float ang = PI * 1.2f + i * 0.5f + srnd(fx.seed, i, 9) * 0.2f;
            PointF o(sc.A.x + std::cos(ang) * 8.f * k, sc.A.y + std::sin(ang) * 8.f * k);
            PointF e(sc.A.x + std::cos(ang) * (13.f + 4.f * ru) * k, sc.A.y + std::sin(ang) * (13.f + 4.f * ru) * k);
            cv.line(o, e, 2.6f * k, rage, 1.f - ru);
        }
    }
    cv.light(hit, rgb(255, 160, 120), (int)(4.f * (1.f - v)));
}

// Teeter Dance: luzinhas coloridas saem de quem usa dançando em zigue-zague até o alvo; em volta da cabeça do alvo
// fica uma espiral de tontura girando e bolinhas coloridas balançando.
void fxMv_teeter_dance(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float travel = 520.f;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    // quem usa balança: arco colorido nos pés
    float sw = std::sin(t * 0.015f);
    float pre = clamp01(t / 150.f) * clamp01((travel + 200.f - t) / 200.f);
    cv.ring(feetA, 16.f * k, 2.6f * k, hue(std::fmod(t * 0.0008f, 1.f)), 0.6f * pre, 0.4f, 0.1f, sw * 2.f);
    for (int i = 0; i < 6; ++i) {
        float a = t - i * 60.f;
        if (a < 0.f || a > travel) continue;
        float u = a / travel;
        Color c = hue(i / 6.f);
        auto at = [&](float ms) {
            float uu = clamp01(ms / travel);
            float zig = std::sin(uu * PI * 5.f + i) * 10.f * k * (1.f - uu * 0.5f);
            float hop = std::abs(std::sin(uu * PI * 3.f)) * 10.f * k;
            return PointF(sc.A.x + d.x * uu + perp.x * zig, sc.A.y + d.y * uu + perp.y * zig - hop);
        };
        PointF p = at(a);
        cv.taper(trailPath(at, a, 14.f, 6), 5.f * k, 1.f * k, c, 0.6f);
        cv.disc(p, 4.f * k, 4.f * k, 0.f, darker(c, 0.45f), 1.f);
        cv.disc(p, 3.f * k, 3.f * k, 0.f, mix(c, WHITE, 0.4f), 1.f, true);
        cv.glow(p, 8.f * k, c, 0.5f * bump(u));
    }
    float h = t - travel;
    if (h < 0.f) return;
    float app = clamp01(h / 150.f) * clamp01((D - t) / 300.f);
    const PointF head(sc.B.x + std::sin(t * 0.012f) * 3.f * k, sc.B.y - sc.halfB * 0.9f);
    if (h < 90.f) cv.glow(sc.B, 20.f * k, rgb(255, 200, 240), 0.6f * (1.f - h / 90.f));
    // espiral girando
    std::vector<PointF> sp;
    for (int j = 0; j < 14; ++j) {
        float ang = -t * 0.012f + j * 0.75f;
        float r = (1.f + j * 0.85f) * k;
        sp.emplace_back(head.x + std::cos(ang) * r, head.y + std::sin(ang) * r * 0.5f);
    }
    cv.polyline(sp, 3.8f * k, rgb(90, 40, 120), 0.7f * app, false);
    cv.polyline(sp, 2.5f * k, rgb(255, 150, 230), app);
    for (int i = 0; i < 5; ++i) {
        float ang = t * 0.009f + i * 2.f * PI / 5.f;
        float bob = std::sin(t * 0.02f + i) * 3.f * k;
        PointF p(head.x + std::cos(ang) * 15.f * k, head.y + std::sin(ang) * 6.f * k + bob);
        Color c = hue(i / 5.f);
        cv.disc(p, 2.8f * k, 2.8f * k, 0.f, darker(c, 0.4f), app);
        cv.disc(p, 2.f * k, 2.f * k, 0.f, mix(c, WHITE, 0.3f), app, true);
    }
    cv.light(head, rgb(255, 160, 230), (int)(2.f * app));
}

// Tera Blast: cristais prismáticos giram e se juntam numa joia brilhante acima de quem usa; a joia vira um cometa
// furta-cor que explode no alvo em estilhaços de cristal coloridos e um anel facetado.
void fxMv_tera_blast(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const float charge = 450.f, travel = 260.f, hitT = charge + travel;
    const PointF jewel(sc.A.x, sc.Atop.y - 10.f * k);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    auto gem = [&](const PointF& c, float r, float rot, const Color& col, float a) {
        std::vector<PointF> q;
        for (int j = 0; j <= 4; ++j) {
            float ang = rot + j * PI * 0.5f;
            float rr = j % 2 ? r * 0.6f : r;
            q.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr);
        }
        cv.disc(c, r * 0.6f, r * 0.95f, rot + PI * 0.5f, mix(col, WHITE, 0.35f), 0.85f * a, true);
        cv.polyline(q, 2.5f * k, darker(col, 0.5f), a, false);
        cv.line(q[0], q[2], 1.2f * k, WHITE, 0.7f * a);
    };
    if (t < charge) {
        float u = t / charge;
        for (int i = 0; i < 6; ++i) {
            float ang = t * 0.008f + i * PI / 3.f;
            float r = (30.f * (1.f - easeIn(u)) + 2.f) * k;
            PointF p(jewel.x + std::cos(ang) * r, jewel.y + 14.f * k * (1.f - u) + std::sin(ang) * r * 0.45f);
            gem(p, 4.f * k, ang, hue(i / 6.f + t * 0.0005f), clamp01(t / 120.f));
        }
        float grow = easeOut(clamp01((t - 200.f) / 250.f));
        if (grow > 0.f) {
            gem(jewel, 9.f * k * grow, -PI * 0.25f + std::sin(t * 0.01f) * 0.1f, hue(t * 0.001f), 1.f);
            cv.glow(jewel, 22.f * k * grow, hue(t * 0.001f + 0.3f), 0.5f);
        }
        cv.light(jewel, hue(t * 0.001f), 3);
    } else if (t < hitT) {
        float u = easeIn((t - charge) / travel);
        auto at = [&](float ms) {
            float uu = clamp01(ms / travel);
            PointF p = lerp(jewel, sc.B, uu);
            p.y -= std::sin(uu * PI) * 12.f * k;
            return p;
        };
        float ms = t - charge;
        PointF p = at(ms);
        Color c = hue(t * 0.002f);
        comet(cv, trailPath(at, ms, 16.f, 8), 18.f * k, c, mix(c, WHITE, 0.4f), WHITE, 1.f);
        gem(p, 8.f * k, ms * 0.03f, c, 1.f);
        cv.light(p, c, 3);
        (void)u;
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 550.f);
    float fade = clamp01((D - t) / 300.f);
    const float area = sc.S * 1.2f;
    if (a < 90.f) {
        cv.glow(sc.B, 40.f * k, hue(0.55f), 0.7f * (1.f - a / 90.f));
        cv.glow(sc.B, 14.f * k, WHITE, 1.f - a / 90.f);
    }
    cv.ring(feetB, 6.f * k + area * easeOut(v), (3.f * (1.f - v) + 0.6f) * k, hue(0.1f + v), 0.85f * (1.f - v), 0.55f, 0.06f, a * 0.01f);
    cv.ring(sc.B, 6.f * k + area * 0.7f * easeOut(v), 2.6f * k, hue(0.6f + v), 0.6f * (1.f - v), 1.f);
    cv.groundLight(feetB, area, hue(a * 0.001f), 0.5f * fade * (1.f - v * 0.5f));
    // estilhaços de cristal
    for (int i = 0; i < 12; ++i) {
        float myLife = 520.f + 120.f * rnd(fx.seed, i, 1);
        float u = a / myLife;
        if (u > 1.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float sp = (0.5f + 0.5f * rnd(fx.seed, i, 3)) * area;
        PointF p(sc.B.x + std::cos(ang) * sp * easeOut(u), sc.B.y + std::sin(ang) * sp * 0.6f * easeOut(u) - bump(u) * 10.f * k);
        Color c = hue(i / 12.f);
        float s = 3.5f * k * (1.f - u * 0.5f);
        cv.disc(p, s * 0.55f + 0.8f * k, s * 1.4f + 0.8f * k, ang + PI * 0.5f, darker(c, 0.5f), 1.f - u);
        cv.disc(p, s * 0.55f, s * 1.4f, ang + PI * 0.5f, mix(c, WHITE, 0.3f), 1.f - u, true);
    }
    cv.light(sc.B, hue(a * 0.001f), (int)(5.f * (1.f - v)));
}

// Terrain Pulse: um pulso de energia corre rente ao chão para a frente; por onde passa a terra estufa em calombos,
// abre anéis de onda e chuta pedrinhas e poeira.
void fxMv_terrain_pulse(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float D = (float)fx.duration;
    const float yo = sc.halfA * 0.5f;
    const PointF g0(sc.from.x, sc.from.y + yo), g1(sc.end.x, sc.end.y + yo);
    const PointF d(g1.x - g0.x, g1.y - g0.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float run = 520.f;
    const Color earth = rgb(140, 100, 55), energy = rgb(150, 230, 120);
    float head = clamp01(t / run);
    float fade = clamp01((D - t) / 300.f);
    PointF front = lerp(g0, g1, easeOut(head));
    if (t < run + 200.f) {
        float f = clamp01(1.f - (t - run) / 200.f);
        cv.taper({ front, lerp(g0, front, 0.5f), g0 }, 12.f * k, 3.f * k, energy, 0.6f * f);
        cv.taper({ front, lerp(g0, front, 0.6f), g0 }, 5.f * k, 1.5f * k, rgb(240, 255, 220), 0.7f * f);
        cv.glow(front, 14.f * k, energy, 0.7f * f);
        cv.light(front, energy, 2);
    }
    const int N = 7;
    for (int i = 0; i < N; ++i) {
        float pos = (i + 0.5f) / N;
        float passT = run * (1.f - std::sqrt(1.f - pos));
        float a = t - passT;
        if (a < 0.f) continue;
        PointF c = lerp(g0, g1, pos);
        float v = clamp01(a / 450.f);
        groundMark(cv, Mat::Ground, c, 8.f * k, 0.55f * fade, fx.seed + i);
        // calombo de terra estufando
        float rise = bump(clamp01(a / 300.f));
        if (rise > 0.f) {
            PointF m(c.x, c.y - rise * 4.f * k);
            cv.disc(m, 9.f * k, (2.f + 4.f * rise) * k, 0.f, darker(earth, 0.4f), 0.9f * rise);
            cv.disc(PointF(m.x, m.y - 1.f * k), 7.f * k, (1.5f + 3.f * rise) * k, 0.f, earth, 0.95f * rise);
        }
        cv.ring(c, (4.f + 14.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, energy, 0.7f * (1.f - v), 0.45f);
        if (a < 500.f) {
            cv.cloud(PointF(c.x + dir.x * 3.f * k, c.y - 4.f * k - v * 8.f * k), (5.f + 6.f * v) * k, i + v, i,
                     rgb(175, 150, 115), 0.5f * bump(v), false);
            burst(cv, Mat::Ground, fx.color, PointF(c.x, c.y - 2.f * k), fx.seed + i * 11u, a, 3, 420.f, 0.09f, 1.4f, 0.8f, c.y);
        }
    }
}

// Thrash: quem usa entra em fúria (vapor vermelho em volta) e desce uma sequência de golpes desordenados no alvo:
// riscos de pancada em arco, estalos e poeira subindo.
void fxMv_thrash(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color rage = rgb(220, 50, 40);
    float fadeAll = clamp01((D - t) / 300.f);
    // fúria em quem usa
    for (int i = 0; i < 5; ++i) {
        float cyc = std::fmod(t + i * 90.f, 450.f) / 450.f;
        PointF p(sc.A.x + srnd(fx.seed, i, 1) * 12.f * k, sc.A.y + sc.halfA * 0.4f - cyc * sc.halfA * 1.6f);
        cv.cloud(p, (4.f + 5.f * cyc) * k, i + cyc, i, rage, 0.45f * bump(cyc) * fadeAll, true);
    }
    const float h = std::max(sc.halfB, 12.f * k);
    for (int s = 0; s < 5; ++s) {
        float st = 80.f + s * 180.f;
        float a = t - st;
        if (a < 0.f || a > 520.f) continue;
        PointF hp(sc.B.x + srnd(fx.seed, s, 2) * h * 0.6f, sc.B.y + srnd(fx.seed, s, 3) * h * 0.5f);
        float ang0 = rnd(fx.seed, s, 4) * 2.f * PI;
        float sw = clamp01(a / 90.f);
        float sf = clamp01(1.f - (a - 90.f) / 140.f);
        if (sf > 0.f) {
            std::vector<PointF> arc;
            for (int j = 0; j < 6; ++j) {
                float ang = ang0 + 1.6f * sw - j * 0.22f * sw;
                arc.emplace_back(hp.x + std::cos(ang) * 14.f * k, hp.y + std::sin(ang) * 10.f * k);
            }
            cv.taper(arc, 6.f * k, 1.f * k, rgb(120, 20, 20), 0.6f * sf, false);
            cv.taper(arc, 4.f * k, 0.8f * k, rgb(255, 235, 210), 0.95f * sf);
        }
        float hh = a - 90.f;
        if (hh < 0.f) continue;
        float v = clamp01(hh / 350.f);
        if (hh < 60.f) {
            cv.glow(hp, 18.f * k, rgb(255, 120, 90), 0.75f * (1.f - hh / 60.f));
            for (int j = 0; j < 6; ++j) {
                float ang = j / 6.f * 2.f * PI + s;
                float r0 = 4.f * k, r1 = (10.f + 4.f * (j % 2)) * k;
                cv.line(PointF(hp.x + std::cos(ang) * r0, hp.y + std::sin(ang) * r0),
                        PointF(hp.x + std::cos(ang) * r1, hp.y + std::sin(ang) * r1), 2.8f * k, rgb(255, 210, 80), 1.f - hh / 60.f);
            }
        }
        cv.ring(hp, (4.f + 14.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 170, 120), 0.75f * (1.f - v), 0.75f);
        PointF dp(feetB.x + srnd(fx.seed, s, 5) * 10.f * k, feetB.y - 2.f * k - v * 10.f * k);
        cv.cloud(dp, (5.f + 8.f * v) * k, s + v, s, rgb(190, 175, 150), 0.5f * bump(v), false);
        cv.light(hp, rgb(255, 140, 100), (int)(3.f * (1.f - v)));
    }
    groundMark(cv, Mat::Ground, feetB, 14.f * k, 0.5f * clamp01((t - 200.f) / 200.f) * fadeAll, fx.seed);
}

// Tri Attack: três esferas (fogo vermelho, gelo azul e raio amarelo) formam um triângulo de luz que gira e voa até o
// alvo; no choque cada uma estoura do seu jeito: chamas, floco de gelo e faísca elétrica.
void fxMv_tri_attack(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.3f;
    const float D = (float)fx.duration;
    const float form = 320.f, travel = 320.f, hitT = form + travel;
    const Color cols[3] = { rgb(255, 90, 40), rgb(80, 180, 255), rgb(255, 225, 50) };
    const PointF d(sc.B.x - sc.A.x, sc.B.y - sc.A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const PointF start(sc.A.x + dir.x * 14.f * k, sc.A.y + dir.y * 14.f * k - 6.f * k);
    if (t < hitT) {
        float u = t < form ? 0.f : easeIn((t - form) / travel);
        PointF c = lerp(start, sc.B, u);
        float grow = easeOut(clamp01(t / form));
        float r = 11.f * k * grow;
        float rot = t * 0.012f;
        PointF v[3];
        for (int i = 0; i < 3; ++i) {
            float ang = rot + i * 2.f * PI / 3.f - PI * 0.5f;
            v[i] = PointF(c.x + std::cos(ang) * r, c.y + std::sin(ang) * r * 0.85f);
        }
        for (int i = 0; i < 3; ++i) {
            cv.line(v[i], v[(i + 1) % 3], 3.6f * k, rgb(60, 60, 80), 0.6f * grow, false);
            cv.line(v[i], v[(i + 1) % 3], 2.5f * k, mix(cols[i], cols[(i + 1) % 3], 0.5f), 0.9f * grow);
        }
        cv.glow(c, 10.f * k * grow, WHITE, 0.35f);
        for (int i = 0; i < 3; ++i) {
            cv.glow(v[i], 9.f * k, cols[i], 0.6f * grow);
            cv.disc(v[i], 4.f * k, 4.f * k, 0.f, darker(cols[i], 0.4f), grow);
            cv.disc(v[i], 3.f * k, 3.f * k, 0.f, mix(cols[i], WHITE, 0.4f), grow, true);
        }
        if (u > 0.f) cv.taper({ c, lerp(start, c, 0.6f) }, 10.f * k, 2.f * k, rgb(255, 245, 230), 0.4f);
        cv.light(c, WHITE, 3);
        return;
    }
    float a = t - hitT;
    float v = clamp01(a / 600.f);
    float fade = clamp01((D - t) / 300.f);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    if (a < 70.f) cv.glow(sc.B, 28.f * k, WHITE, 0.8f * (1.f - a / 70.f));
    const float off = std::max(sc.halfB * 0.6f, 9.f * k);
    PointF pf(sc.B.x - off, sc.B.y + off * 0.3f), pi(sc.B.x + off, sc.B.y + off * 0.3f), pe(sc.B.x, sc.B.y - off * 0.7f);
    // fogo
    for (int j = 0; j < 4; ++j) {
        float u = clamp01(a / (300.f + 60.f * j));
        PointF fp(pf.x + srnd(fx.seed, j, 1) * 5.f * k, pf.y + 4.f * k - u * 14.f * k);
        cv.flame(fp, (6.f - j) * k * (1.f - u * 0.4f), (11.f - j) * k, srnd(fx.seed, j, 2) * 0.3f, flameColor(0.9f - u * 0.6f), (1.f - u) * fade);
    }
    // gelo
    snowflake(cv, pi, (5.f + 6.f * easeOut(clamp01(a / 200.f))) * k, a * 0.003f, (1.f - v) * fade);
    burst(cv, Mat::Ice, cols[1], pi, fx.seed + 3u, a, 5, 420.f, 0.09f, 1.6f, 0.5f);
    // raio
    if (a < 360.f) {
        uint32_t sd = fx.seed + (uint32_t)(t / 50.f);
        drawLightning(cv, jagged(PointF(pe.x - 10.f * k, pe.y - 12.f * k), PointF(pe.x + 4.f * k, pe.y + 8.f * k), sd, 5.f * k, 6),
                      cols[2], 1.f - a / 360.f, k);
    }
    cv.ring(feetB, (6.f + 24.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, WHITE, 0.4f * (1.f - v), 0.5f);
    cv.ring(feetB, (6.f + 24.f * easeOut(v)) * k, 1.6f * k * (1.f - v) + 0.4f * k, rgb(255, 120, 200), 0.5f * (1.f - v), 0.5f);
    cv.light(sc.B, WHITE, (int)(5.f * (1.f - v)));
}

// Trump Card: cinco cartas brancas com borda azul e um losango vermelho se abrem em leque acima de quem usa e são
// lançadas girando contra o alvo, estourando em brilho dourado.
void fxMv_trump_card(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float fan = 300.f, travel = 260.f;
    const PointF top(sc.A.x, sc.Atop.y - 6.f * k);
    auto card = [&](const PointF& c, float rot, float a) {
        float cs = std::cos(rot), sn = std::sin(rot);
        auto P = [&](float x, float y) { return PointF(c.x + x * cs - y * sn, c.y + x * sn + y * cs); };
        float hw = 4.f * k, hh = 5.8f * k;
        cv.shade(PointF(c.x + 1.f * k, c.y + 1.5f * k), hw * 1.3f, hh * 1.2f, rgb(20, 20, 40), 0.3f * a);
        for (int j = 0; j < 3; ++j) {
            float x = (j - 1) * hw * 0.62f;
            cv.line(P(x, -hh), P(x, hh), hw * 0.9f, rgb(250, 248, 240), a, false);
        }
        cv.polyline({ P(-hw, -hh), P(hw, -hh), P(hw, hh), P(-hw, hh), P(-hw, -hh) }, 2.5f * k, rgb(40, 70, 170), a, false);
        cv.disc(c, 1.8f * k, 2.6f * k, rot, rgb(210, 30, 40), a);
    };
    for (int i = 0; i < 5; ++i) {
        float spreadAng = (i - 2) * 0.35f;
        PointF fp(top.x + std::sin(spreadAng) * 16.f * k, top.y - std::cos(spreadAng) * 6.f * k);
        float st = fan + i * 50.f;
        float a = t - st;
        if (a < 0.f) {
            float u = easeOut(clamp01(t / fan));
            PointF p = lerp(top, fp, u);
            card(p, spreadAng * u, clamp01(t / 100.f));
            continue;
        }
        PointF target(sc.B.x + srnd(fx.seed, i, 1) * sc.halfB * 0.5f, sc.B.y + srnd(fx.seed, i, 2) * sc.halfB * 0.4f);
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(fp, target, easeIn(u));
            p.y -= std::sin(u * PI) * 8.f * k;
            return p;
        };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 14.f, 6), 7.f * k, 1.f * k, rgb(150, 180, 255), 0.5f);
            card(p, spreadAng + a * 0.04f, 1.f);
            continue;
        }
        float h = a - travel;
        if (h > 420.f) continue;
        float v = h / 420.f;
        if (h < 60.f) {
            cv.glow(target, 16.f * k, rgb(255, 220, 120), 0.8f * (1.f - h / 60.f));
            card(target, spreadAng + travel * 0.04f, 1.f - h / 60.f);
        }
        cv.ring(target, (3.f + 12.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.5f * k, rgb(255, 200, 80), 0.8f * (1.f - v), 0.8f);
        cv.sparks(target, fx.seed + i * 7u, 4, h, 360.f, 0.09f, rgb(255, 210, 90), 0.5f);
        cv.light(target, rgb(255, 210, 120), (int)(3.f * (1.f - v)));
    }
}

// Uproar: três gritos seguidos fazem ondas de som grossas e serrilhadas (vermelho e amarelo) abrirem em leque para a
// frente, sacudindo poeira e pedrinhas do chão.
void fxMv_uproar(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const PointF d(sc.end.x - sc.from.x, sc.end.y - sc.from.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float halfW = sc.S * 1.1f;
    const float travel = 460.f;
    for (int s = 0; s < 3; ++s) {
        float a = t - s * 260.f;
        if (a < 0.f) continue;
        if (a < 90.f) {
            cv.glow(sc.from, 14.f * k, rgb(255, 150, 60), 0.6f * (1.f - a / 90.f));
            cv.light(sc.from, rgb(255, 150, 60), 2);
        }
        for (int w = 0; w < 2; ++w) {
            float u = (a - w * 60.f) / travel;
            if (u < 0.f || u > 1.f) continue;
            float dist = 8.f * k + u * (L - 8.f * k);
            float wd = (0.25f + 0.75f * u) * halfW;
            float al = clamp01(u * 6.f) * (1.f - u * u);
            std::vector<PointF> pts;
            for (int j = 0; j < 7; ++j) {
                float x = (j / 6.f - 0.5f) * 2.f;
                float bend = (1.f - x * x) * 6.f * k;
                float zig = (j % 2 ? 1.f : -1.f) * 3.f * k * (0.6f + 0.4f * std::sin(t * 0.05f + j));
                float along = dist + bend + zig;
                pts.emplace_back(sc.from.x + dir.x * along + perp.x * x * wd, sc.from.y + dir.y * along + perp.y * x * wd);
            }
            cv.polyline(pts, 5.f * k, rgb(170, 40, 30), 0.7f * al, false);
            cv.polyline(pts, 2.8f * k, rgb(255, 210, 90), al);
        }
    }
    // chão tremendo
    for (int i = 0; i < 6; ++i) {
        float pos = (i + 0.5f) / 6.f;
        float a = t - pos * travel;
        if (a < 0.f) continue;
        float v = clamp01(a / 600.f);
        float lane = srnd(fx.seed, i, 1) * halfW * pos;
        PointF g(sc.from.x + dir.x * pos * L + perp.x * lane, sc.from.y + dir.y * pos * L + perp.y * lane + sc.halfA * 0.5f);
        cv.cloud(PointF(g.x, g.y - v * 8.f * k), (4.f + 7.f * v) * k, i + v, i, rgb(185, 165, 135), 0.45f * bump(v), false);
        burst(cv, Mat::Ground, fx.color, g, fx.seed + i * 19u, a, 3, 400.f, 0.07f, 1.3f, 0.85f, g.y);
    }
}

// Vise Grip: duas pinças de aço curvas surgem dos lados do alvo, fecham com força, soltam faíscas de metal e apertam
// tremendo antes de soltar.
void fxMv_vice_grip(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float close = 240.f;
    const PointF B = sc.B;
    const float R = std::max(sc.halfB * 1.05f, 14.f * k);
    float shut = easeIn(clamp01(t / close));
    float shake = t > close ? std::sin(t * 0.09f) * 1.5f * k * clamp01((D - 200.f - t) / 200.f) : 0.f;
    float app = clamp01(t / 80.f) * clamp01((D - t) / 220.f);
    float open = (1.f - shut) * 16.f * k + (t > D - 300.f ? (t - (D - 300.f)) / 300.f * 10.f * k : 0.f);
    for (int s = -1; s <= 1; s += 2) {
        float base = s > 0 ? 0.f : PI;
        PointF c(B.x + s * (open + shake), B.y);
        std::vector<PointF> pts;
        for (int j = 0; j < 7; ++j) {
            float u = j / 6.f;
            float ang = base + (u - 0.5f) * 2.4f;
            float rr = R * (1.f - 0.35f * std::pow(std::abs(u - 0.5f) * 2.f, 3.f));
            pts.emplace_back(c.x + std::cos(ang) * rr, c.y + std::sin(ang) * rr * 0.85f);
        }
        cv.polyline(pts, 6.f * k, rgb(40, 45, 55), app, false);
        cv.polyline(pts, 4.f * k, rgb(165, 172, 185), app, false);
        cv.polyline(pts, 1.4f * k, rgb(240, 245, 255), 0.8f * app);
        for (int e = 0; e < 2; ++e) {
            PointF tp = pts[e == 0 ? 0 : 6];
            cv.disc(tp, 3.f * k, 3.f * k, 0.f, rgb(40, 45, 55), app);
            cv.disc(tp, 2.f * k, 2.f * k, 0.f, rgb(200, 205, 215), app);
        }
    }
    float a = t - close;
    if (a < 0.f) return;
    float v = clamp01(a / 400.f);
    if (a < 70.f) {
        cv.glow(B, 24.f * k, rgb(255, 230, 180), 0.75f * (1.f - a / 70.f));
        cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    for (int s = -1; s <= 1; s += 2) {
        for (int e = -1; e <= 1; e += 2) {
            PointF sp(B.x, B.y + e * R * 0.8f);
            cv.sparks(sp, fx.seed + (uint32_t)(s + 2) * 7u + (uint32_t)(e + 2), 3, a, 320.f, 0.12f, rgb(255, 210, 120), 0.5f);
        }
    }
    // linhas de pressão
    for (int i = 0; i < 4; ++i) {
        float sd = i < 2 ? -1.f : 1.f;
        float y = B.y + (i % 2 ? 5.f : -5.f) * k;
        float x0 = B.x + sd * (R + 4.f * k), x1 = B.x + sd * (R + (9.f + 4.f * std::sin(t * 0.04f)) * k);
        cv.line(PointF(x0, y), PointF(x1, y), 2.6f * k, rgb(255, 255, 255), 0.7f * app * (0.4f + 0.6f * (1.f - v)));
        cv.line(PointF(x0, y + 1.f * k), PointF(x1, y + 1.f * k), 2.6f * k, rgb(60, 60, 70), 0.3f * app, false);
    }
    cv.light(B, rgb(255, 220, 170), (int)(3.f * (1.f - v)));
}

// Weather Ball: uma bola azul-clara com nuvens girando por dentro é lançada em arco e estoura no alvo numa rajada de
// vento, nuvens se abrindo e respingos de chuva.
void fxMv_weather_ball(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.4f;
    const float D = (float)fx.duration;
    const float charge = 220.f, travel = 380.f, hitT = charge + travel;
    const PointF hand(sc.A.x, sc.Atop.y - 4.f * k);
    const PointF feetB(sc.B.x, sc.B.y + sc.halfB);
    const Color sky = rgb(120, 190, 255), rim = rgb(40, 90, 170);
    auto ball = [&](const PointF& c, float r, float a) {
        cv.glow(c, r * 1.8f, sky, 0.45f * a);
        cv.disc(c, r + 1.2f * k, r + 1.2f * k, 0.f, rim, a);
        cv.disc(c, r, r, 0.f, sky, a);
        for (int j = 0; j < 3; ++j) {
            float ang = t * 0.01f + j * 2.1f;
            PointF p(c.x + std::cos(ang) * r * 0.4f, c.y + std::sin(ang) * r * 0.3f);
            cv.cloud(p, r * 0.55f, ang, j, rgb(250, 252, 255), 0.85f * a, false);
        }
        cv.disc(PointF(c.x - r * 0.4f, c.y - r * 0.45f), r * 0.22f, r * 0.15f, -0.6f, WHITE, 0.9f * a, true);
    };
    if (t < charge) {
        float u = easeOut(t / charge);
        ball(hand, 8.f * k * u, clamp01(t / 80.f));
        cv.light(hand, sky, 2);
    } else if (t < hitT) {
        float ms = t - charge;
        auto at = [&](float m) {
            float u = clamp01(m / travel);
            PointF p = lerp(hand, sc.B, u);
            p.y -= std::sin(u * PI) * 22.f * k;
            return p;
        };
        cv.taper(trailPath(at, ms, 14.f, 7), 12.f * k, 2.f * k, rgb(200, 230, 255), 0.5f);
        ball(at(ms), 8.f * k, 1.f);
        cv.light(at(ms), sky, 2);
    }
    float a = t - hitT;
    if (a < 0.f) return;
    float v = clamp01(a / 550.f);
    float fade = clamp01((D - t) / 300.f);
    const float area = sc.S * 1.1f;
    if (a < 80.f) {
        cv.glow(sc.B, 30.f * k, sky, 0.7f * (1.f - a / 80.f));
        cv.glow(sc.B, 10.f * k, WHITE, 1.f - a / 80.f);
    }
    // rajada de vento em espiral
    for (int i = 0; i < 4; ++i) {
        std::vector<PointF> arc;
        float r = 6.f * k + area * easeOut(v) * (0.6f + 0.1f * i);
        for (int j = 0; j < 6; ++j) {
            float ang = i * PI * 0.5f + a * 0.006f + j * 0.25f;
            arc.emplace_back(sc.B.x + std::cos(ang) * r, sc.B.y + std::sin(ang) * r * 0.55f);
        }
        cv.taper(arc, 3.5f * k, 0.8f * k, rgb(210, 235, 255), 0.85f * (1.f - v));
        cv.taper(arc, 4.5f * k, 1.f * k, rim, 0.3f * (1.f - v), false);
    }
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + srnd(fx.seed, i, 1) * 0.3f;
        float u = clamp01(a / 700.f);
        PointF p(sc.B.x + std::cos(ang) * area * 0.7f * easeOut(u), sc.B.y + std::sin(ang) * area * 0.4f * easeOut(u) - 6.f * k);
        cv.cloud(p, (6.f + 8.f * u) * k, ang + u, i, rgb(235, 242, 250), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
    }
    burst(cv, Mat::Water_, sky, sc.B, fx.seed + 9u, a, 10, 560.f, 0.12f, 1.6f, 0.5f, feetB.y);
    groundMark(cv, Mat::Water_, feetB, area * 0.6f, 0.5f * clamp01(a / 150.f) * fade, fx.seed);
    cv.light(sc.B, sky, (int)(4.f * (1.f - v)));
}

// Work Up: quem usa se concentra; labaredas de energia laranja sobem do corpo, setas em V sobem em volta e dois pulsos
// saem dos pés até um clarão final.
void fxMv_work_up(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF feetA(sc.A.x, sc.A.y + sc.halfA);
    const Color fire = rgb(255, 140, 40), hot = rgb(255, 225, 140), dark = rgb(150, 60, 10);
    float app = clamp01(t / 150.f) * clamp01((D - t) / 300.f);
    cv.groundLight(feetA, 26.f * k, fire, 0.5f * app);
    for (int i = 0; i < 6; ++i) {
        float cyc = std::fmod(t + rnd(fx.seed, i, 1) * 400.f, 400.f) / 400.f;
        PointF p(sc.A.x + srnd(fx.seed, i, 2) * 13.f * k, feetA.y - 4.f * k - cyc * sc.halfA * 1.8f);
        cv.cloud(p, (5.f - 2.f * cyc) * k, cyc * 3.f + i, i, fire, 0.5f * bump(cyc) * app, true);
    }
    for (int i = 0; i < 6; ++i) {
        float cyc = std::fmod(t * 1.2f + i * 160.f, 700.f) / 700.f;
        float side = i % 2 ? 1.f : -1.f;
        PointF c(sc.A.x + side * (15.f + 4.f * rnd(fx.seed, i, 3)) * k, feetA.y - cyc * (sc.halfA * 2.2f + 8.f * k));
        float s = 4.f * k;
        float al = bump(cyc) * app;
        for (int pass = 0; pass < 2; ++pass) {
            float w = pass == 0 ? 4.f * k : 2.5f * k;
            Color col = pass == 0 ? dark : hot;
            cv.line(PointF(c.x - s, c.y + s * 0.8f), c, w, col, al, pass == 1);
            cv.line(PointF(c.x + s, c.y + s * 0.8f), c, w, col, al, pass == 1);
        }
    }
    for (int r = 0; r < 2; ++r) {
        float ru = clamp01((t - 150.f - r * 300.f) / 450.f);
        if (ru <= 0.f || ru >= 1.f) continue;
        cv.ring(feetA, (6.f + 22.f * easeOut(ru)) * k, 2.8f * k, fire, 0.8f * (1.f - ru), 0.45f);
    }
    float f = t - (D - 380.f);
    if (f >= 0.f && f < 160.f) {
        cv.glow(sc.A, 26.f * k, fire, 0.6f * (1.f - f / 160.f));
        cv.glow(sc.A, 10.f * k, hot, 0.8f * (1.f - f / 160.f));
    }
    cv.light(sc.A, fire, (int)(3.f * app));
}

// Wrap: uma faixa longa cor de couro sai de quem usa e se enrola em três voltas em volta do alvo, apertando e
// pulsando enquanto prende.
void fxMv_wrap(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float reach = 200.f;
    const PointF B = sc.B;
    const float h = std::max(sc.halfB, 12.f * k);
    const Color band = rgb(205, 160, 95), edge = rgb(85, 55, 25);
    float fade = clamp01((D - t) / 300.f);
    // faixa saindo de quem usa até o alvo
    float ru = easeOut(clamp01(t / reach));
    float tf = clamp01(1.f - (t - 500.f) / 300.f) * fade;
    if (tf > 0.f) {
        PointF tip = lerp(sc.A, PointF(B.x, B.y + h * 0.5f), ru);
        PointF mid = lerp(sc.A, tip, 0.5f);
        mid.y -= 8.f * k * (1.f - ru);
        cv.polyline({ sc.A, mid, tip }, 6.f * k, edge, 0.8f * tf, false);
        cv.polyline({ sc.A, mid, tip }, 4.f * k, band, tf, false);
    }
    float a = t - reach;
    if (a < 0.f) return;
    float tight = easeOut(clamp01(a / 600.f));
    float pulse = 1.f + 0.05f * std::sin(a * 0.025f) * tight;
    for (int l = 0; l < 3; ++l) {
        float lu = clamp01((a - l * 90.f) / 180.f);
        if (lu <= 0.f) continue;
        float y = B.y + h * 0.5f - l * h * 0.5f;
        float r = h * (1.4f - 0.55f * tight) * pulse;
        // atrás (só a metade de cima, apagada) e na frente
        for (int side = 0; side < 2; ++side) {
            std::vector<PointF> pts;
            for (int j = 0; j < 10; ++j) {
                float u = j / 9.f;
                float ang = side == 0 ? PI + u * PI : u * PI;
                if (side == 1 && u > lu) break;
                pts.emplace_back(B.x + std::cos(ang) * r, y + std::sin(ang) * r * 0.32f);
            }
            if (pts.size() < 2) continue;
            float al = (side == 0 ? 0.45f : 1.f) * fade;
            cv.polyline(pts, 6.f * k, edge, al, false);
            cv.polyline(pts, 4.f * k, side == 0 ? darker(band, 0.25f) : band, al, false);
        }
        cv.line(PointF(B.x - r * 0.6f, y + r * 0.27f), PointF(B.x + r * 0.2f, y + r * 0.31f), 1.2f * k,
                rgb(255, 235, 200), 0.6f * fade * lu);
    }
    if (a < 80.f) cv.glow(B, 18.f * k, rgb(255, 220, 170), 0.5f * (1.f - a / 80.f));
    float sq = std::fmod(a, 400.f) / 400.f;
    cv.ring(B, h * (1.2f + 0.4f * sq), 2.5f * k, rgb(255, 210, 150), 0.35f * (1.f - sq) * fade, 0.5f);
}

// Wring Out: duas faixas de força violeta torcem o alvo em sentidos opostos, apertando como um pano; no aperto
// máximo espirram gotas para fora com um estalo.
void fxMv_wring_out(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const PointF B = sc.B;
    const float h = std::max(sc.halfB, 12.f * k);
    const float squeeze = 620.f;
    float app = clamp01(t / 120.f) * clamp01((D - t) / 300.f);
    float tight = easeIn(clamp01(t / squeeze));
    float R = h * (1.2f - 0.6f * tight);
    for (int s = 0; s < 2; ++s) {
        float dirS = s == 0 ? 1.f : -1.f;
        std::vector<PointF> pts;
        for (int j = 0; j < 9; ++j) {
            float u = j / 8.f;
            float y = B.y - h * 1.1f + u * h * 2.2f;
            float ph = dirS * (t * 0.012f * (1.f + tight)) + u * PI * 2.f * dirS + s * PI;
            pts.emplace_back(B.x + std::sin(ph) * R, y);
        }
        cv.polyline(pts, 5.f * k, rgb(70, 40, 100), 0.7f * app, false);
        cv.polyline(pts, 3.f * k, s == 0 ? rgb(200, 170, 240) : rgb(240, 200, 230), app);
    }
    cv.glow(B, R * 1.2f, rgb(170, 130, 220), 0.3f * app * tight);
    float a = t - squeeze;
    if (a < 0.f) return;
    float v = clamp01(a / 450.f);
    if (a < 70.f) {
        cv.glow(B, 24.f * k, rgb(220, 190, 255), 0.7f * (1.f - a / 70.f));
        cv.glow(B, 8.f * k, WHITE, 1.f - a / 70.f);
    }
    cv.ring(B, (6.f + 22.f * easeOut(v)) * k, 2.6f * k * (1.f - v) + 0.5f * k, rgb(160, 110, 220), 0.7f * (1.f - v), 0.6f);
    burst(cv, Mat::Water_, rgb(160, 200, 255), B, fx.seed + 4u, a, 12, 520.f, 0.13f, 1.6f, 0.45f, B.y + sc.halfB);
    for (int i = 0; i < 6; ++i) {
        float ang = i / 6.f * 2.f * PI + 0.3f;
        PointF o(B.x + std::cos(ang) * 6.f * k, B.y + std::sin(ang) * 6.f * k);
        PointF e(B.x + std::cos(ang) * (12.f + 10.f * v) * k, B.y + std::sin(ang) * (12.f + 10.f * v) * k);
        cv.line(o, e, 2.6f * k, rgb(200, 160, 255), 0.8f * (1.f - v));
    }
    cv.light(B, rgb(190, 150, 240), (int)(3.f * (1.f - v)));
}

// Yawn: uma bolha lilás grande sai da boca de quem usa e flutua devagar, balançando, até a cabeça do alvo; ela estoura
// numa névoa sonolenta e letras "z" roxas sobem.
void fxMv_yawn(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc)
{
    const float k = cv.k() * 1.5f;
    const float D = (float)fx.duration;
    const float travel = 760.f;
    const PointF mouth(sc.A.x, sc.A.y - sc.halfA * 0.3f);
    const PointF head(sc.B.x, sc.B.y - sc.halfB * 0.6f);
    const Color lilac = rgb(200, 170, 240), edge = rgb(110, 80, 170);
    if (t < travel) {
        float u = t / travel;
        float grow = easeOut(clamp01(t / 220.f));
        PointF p = lerp(mouth, head, easeOut(u) * clamp01((t - 150.f) / (travel - 150.f) * 1.2f));
        p.x += std::sin(t * 0.012f) * 4.f * k;
        p.y += std::sin(t * 0.008f) * 3.f * k - grow * 6.f * k;
        float r = 9.f * k * grow;
        float sq = 1.f + 0.07f * std::sin(t * 0.02f);
        cv.shade(p, r, r / sq, lilac, 0.3f);
        cv.ring(p, r, 2.6f * k, edge, 0.75f, 1.f / sq / sq, 0.f, 0.f, false);
        cv.ring(p, r, 1.6f * k, lilac, 0.9f, 1.f / sq / sq);
        cv.disc(PointF(p.x - r * 0.4f, p.y - r * 0.45f), r * 0.22f, r * 0.14f, -0.6f, WHITE, 0.9f, true);
        cv.light(p, lilac, 1);
        return;
    }
    float a = t - travel;
    float v = clamp01(a / 250.f);
    float fade = clamp01((D - t) / 350.f);
    if (a < 250.f) {
        cv.ring(head, (9.f + 12.f * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.4f * k, lilac, 0.9f * (1.f - v));
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI;
            PointF dp(head.x + std::cos(ang) * (9.f + 10.f * v) * k, head.y + std::sin(ang) * (9.f + 10.f * v) * k + v * v * 6.f * k);
            cv.disc(dp, 1.8f * k, 1.8f * k, 0.f, lilac, 1.f - v);
        }
    }
    for (int i = 0; i < 5; ++i) {
        float u = clamp01((a - i * 40.f) / 600.f);
        if (u <= 0.f) continue;
        PointF p(head.x + srnd(fx.seed, i, 1) * 14.f * k, head.y + srnd(fx.seed, i, 2) * 6.f * k - u * 6.f * k);
        cv.cloud(p, (6.f + 7.f * u) * k, i + u, i, rgb(215, 200, 245), 0.5f * bump(std::min(1.f, u * 1.2f)) * fade, false);
    }
    for (int i = 0; i < 3; ++i) {
        float u = clamp01((a - 100.f - i * 170.f) / 600.f);
        if (u <= 0.f || u >= 1.f) continue;
        float s = (2.5f + 1.5f * i) * k;
        PointF c(head.x + 6.f * k + i * 6.f * k + std::sin(u * 6.f) * 2.f * k, head.y - 8.f * k - u * 22.f * k - i * 4.f * k);
        float al = bump(u) * fade;
        PointF p0(c.x - s, c.y - s), p1(c.x + s, c.y - s), p2(c.x - s, c.y + s), p3(c.x + s, c.y + s);
        for (int pass = 0; pass < 2; ++pass) {
            float w = pass == 0 ? 3.8f * k : 2.5f * k;
            Color col = pass == 0 ? rgb(60, 30, 100) : rgb(190, 150, 255);
            cv.polyline({ p0, p1, p2, p3 }, w, col, al, false);
        }
    }
    cv.light(head, lilac, (int)(2.f * fade * (1.f - v * 0.5f)));
}
