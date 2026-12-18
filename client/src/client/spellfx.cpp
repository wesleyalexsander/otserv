#include "spellfx.h"
#include "spritemanager.h"
#include "map.h"
#include "creature.h"
#include "lightview.h"

#include <framework/core/clock.h>
#include <framework/graphics/drawqueue.h>
#include <framework/graphics/image.h>
#include <framework/graphics/painter.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/glutil.h>

SpellFxManager g_spellFx;

namespace {

const float PI = 3.14159265f;
// textura dos FX: 5 quadros de 64x64 lado a lado, branco com a cor já multiplicada pelo alfa
const float CELL = 64.f;
enum Region { GLOW = 0, DISC = 1, CLOUD = 2, CLOUD2 = 3, FLAME = 4 };

// número pseudoaleatório estável (0..1) para a partícula i do FX: o mesmo em todo quadro
float rnd(uint32_t seed, uint32_t i, uint32_t salt)
{
    uint32_t h = seed * 0x9E3779B1u ^ (i + 0x7F4A7C15u) * 0x85EBCA77u ^ (salt + 1u) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du;
    h ^= h >> 12; h *= 0x297A2D39u;
    h ^= h >> 15;
    return (h & 0xFFFFFF) / float(0x1000000);
}
float srnd(uint32_t seed, uint32_t i, uint32_t salt) { return rnd(seed, i, salt) * 2.f - 1.f; }

float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
float clamp01Range(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
float easeOut(float v) { v = clamp01(v); return 1.f - (1.f - v) * (1.f - v); }
float easeIn(float v) { v = clamp01(v); return v * v; }
float bump(float u) { return u <= 0.f || u >= 1.f ? 0.f : std::sin(u * PI); }

Color rgb(int r, int g, int b) { return Color(r / 255.f, g / 255.f, b / 255.f, 1.f); }

Color mix(const Color& a, const Color& b, float k)
{
    k = clamp01(k);
    return Color(a.rF() + (b.rF() - a.rF()) * k, a.gF() + (b.gF() - a.gF()) * k, a.bF() + (b.bF() - a.bF()) * k, 1.f);
}

Color darker(const Color& c, float k) { return Color(c.rF() * k, c.gF() * k, c.bF() * k, 1.f); }

float luma(const Color& c) { return c.rF() * 0.3f + c.gF() * 0.59f + c.bF() * 0.11f; }

PointF lerp(const PointF& a, const PointF& b, float k) { return PointF(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k); }

float length(const PointF& v) { return std::sqrt(v.x * v.x + v.y * v.y); }

const Color WHITE(1.f, 1.f, 1.f, 1.f);

// cor de chama pela temperatura (1 = branco quente, 0 = vermelho escuro quase apagando)
Color flameColor(float heat)
{
    heat = clamp01(heat);
    if (heat > 0.75f) return mix(rgb(255, 205, 80), rgb(255, 250, 215), (heat - 0.75f) / 0.25f);
    if (heat > 0.45f) return mix(rgb(255, 120, 25), rgb(255, 205, 80), (heat - 0.45f) / 0.3f);
    if (heat > 0.2f) return mix(rgb(185, 40, 8), rgb(255, 120, 25), (heat - 0.2f) / 0.25f);
    return mix(rgb(60, 12, 4), rgb(185, 40, 8), heat / 0.2f);
}

// os quads vão num lote só, na ordem em que foram pedidos, com blend pré-multiplicado (GL_ONE, 1 - alfa): o que é brilho
// manda alfa 0 e soma luz; fumaça, gotas e pedras mandam alfa e cobrem o que está atrás. Assim dá para pôr fumaça atrás
// da chama e gotas por cima do brilho no mesmo FX
class SpellFxItem : public DrawQueueItem {
public:
    explicit SpellFxItem(const TexturePtr& texture) : DrawQueueItem(texture) {}

    void draw() override
    {
        if (count <= 0) return;
        // muda o estado do Painter para o blend ser refeito no reset
        g_painter->setCompositionMode(Painter::CompositionMode_Add);
        glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE);
        g_painter->drawColoredTexture(m_texture, vertex, tex, color, count);
        g_painter->resetCompositionMode();
    }
    bool cache() override { return false; }

    std::vector<float> vertex, tex, color;
    int count = 0;
};

struct FxLight {
    PointF pos;
    Color color;
    int intensity;
};

// desenho em pixels do mapa (k = escala do sprite: 1 com sprites de 32 px)
class FxCanvas {
public:
    FxCanvas(SpellFxItem& item, float k, std::vector<FxLight>& lights) : m_item(item), m_k(k), m_lights(lights) {}

    float k() const { return m_k; }

    // um quadro da textura, elipse rx/ry girada (radianos). glow = soma luz; senão cobre (alpha normal)
    void sprite(Region region, const PointF& c, float rx, float ry, float angle, const Color& color, float alpha, bool glow)
    {
        if (alpha <= 0.01f || rx <= 0.1f || ry <= 0.1f) return;
        float cs = std::cos(angle), sn = std::sin(angle);
        auto corner = [&](float x, float y) { return PointF(c.x + x * cs - y * sn, c.y + x * sn + y * cs); };
        const PointF q[4] = { corner(-rx, -ry), corner(rx, -ry), corner(-rx, ry), corner(rx, ry) };
        float u0 = region * CELL;
        quad(q, u0, 0.f, u0 + CELL, CELL, color, alpha, glow);
    }

    void glow(const PointF& c, float radius, const Color& color, float alpha)
    {
        sprite(GLOW, c, radius, radius, 0.f, color, alpha, true);
    }
    // mancha macia que cobre (sombra, chão queimado, molhado)
    void shade(const PointF& c, float rx, float ry, const Color& color, float alpha)
    {
        sprite(GLOW, c, rx, ry, 0.f, color, alpha, false);
    }
    void disc(const PointF& c, float rx, float ry, float angle, const Color& color, float alpha, bool glow = false)
    {
        sprite(DISC, c, rx, ry, angle, color, alpha, glow);
    }
    // nuvem com ruído (fumaça, poeira, língua de fogo); variant escolhe um dos dois desenhos
    void cloud(const PointF& c, float radius, float angle, int variant, const Color& color, float alpha, bool glow)
    {
        sprite(variant % 2 ? CLOUD2 : CLOUD, c, radius, radius, angle, color, alpha, glow);
    }

    // língua de fogo em pé (w = meia largura, h = meia altura; sway inclina)
    void flame(const PointF& c, float w, float h, float sway, const Color& color, float alpha)
    {
        sprite(FLAME, c, w, h, sway, color, alpha, true);
    }

    // luz que o efeito joga no chão (mancha achatada que soma luz; aparece de dia também)
    void groundLight(const PointF& c, float r, const Color& color, float alpha)
    {
        sprite(GLOW, c, r, r * 0.42f, 0.f, color, alpha, true);
    }

    // traço com o perfil do brilho na largura (mesma queda da mancha, então emenda com glow nas juntas)
    void line(const PointF& a, const PointF& b, float width, const Color& color, float alpha, bool glow = true)
    {
        if (alpha <= 0.01f || width <= 0.1f) return;
        PointF d(b.x - a.x, b.y - a.y);
        float len = length(d);
        if (len < 0.01f) return;
        float h = width * 0.5f;
        PointF n(-d.y / len * h, d.x / len * h);
        const PointF q[4] = { { a.x + n.x, a.y + n.y }, { b.x + n.x, b.y + n.y },
                              { a.x - n.x, a.y - n.y }, { b.x - n.x, b.y - n.y } };
        quad(q, CELL * 0.5f, 0.f, CELL * 0.5f, CELL, color, alpha, glow);
    }

    // cauda afunilada ao longo de pts (pts[0] = cabeça): a largura cai de wHead até wTail e o alfa de aHead até 0, com
    // curva (a cauda some mais rápido perto da ponta); o perfil na largura é o do brilho, então as bordas ficam macias
    void taper(const std::vector<PointF>& pts, float wHead, float wTail, const Color& color, float aHead, bool glow = true)
    {
        const size_t n = pts.size();
        if (n < 2 || aHead <= 0.01f) return;
        std::vector<PointF> normals(n);
        for (size_t i = 0; i < n; ++i) {
            PointF d = i + 1 < n ? PointF(pts[i + 1].x - pts[i].x, pts[i + 1].y - pts[i].y)
                                 : PointF(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y);
            if (i > 0 && i + 1 < n)
                d = PointF(pts[i + 1].x - pts[i - 1].x, pts[i + 1].y - pts[i - 1].y);
            float len = std::max(0.001f, length(d));
            normals[i] = PointF(-d.y / len, d.x / len);
        }
        auto widthAt = [&](float u) { return wTail + (wHead - wTail) * std::pow(1.f - u, 0.75f); };
        auto alphaAt = [&](float u) { return aHead * std::pow(1.f - u, 1.6f); };
        for (size_t i = 0; i + 1 < n; ++i) {
            float u0 = (float)i / (n - 1), u1 = (float)(i + 1) / (n - 1);
            float h0 = widthAt(u0) * 0.5f, h1 = widthAt(u1) * 0.5f;
            const PointF q[4] = {
                { pts[i].x + normals[i].x * h0, pts[i].y + normals[i].y * h0 },
                { pts[i + 1].x + normals[i + 1].x * h1, pts[i + 1].y + normals[i + 1].y * h1 },
                { pts[i].x - normals[i].x * h0, pts[i].y - normals[i].y * h0 },
                { pts[i + 1].x - normals[i + 1].x * h1, pts[i + 1].y - normals[i + 1].y * h1 },
            };
            const float alphas[4] = { alphaAt(u0), alphaAt(u1), alphaAt(u0), alphaAt(u1) };
            quad(q, CELL * 0.5f, 0.f, CELL * 0.5f, CELL, color, alphas, glow);
        }
        // cabeça arredondada
        sprite(GLOW, pts[0], wHead * 0.5f, wHead * 0.5f, 0.f, color, aHead, glow);
    }

    void polyline(const std::vector<PointF>& pts, float width, const Color& color, float alpha, bool glow = true)
    {
        for (size_t i = 1; i < pts.size(); ++i)
            line(pts[i - 1], pts[i], width, color, alpha, glow);
        for (size_t i = 1; i + 1 < pts.size(); ++i)
            sprite(GLOW, pts[i], width * 0.5f, width * 0.5f, 0.f, color, alpha, glow);
    }

    // anel (squash < 1 achata na vertical, parece deitado no chão); wobble ondula o raio
    void ring(const PointF& c, float r, float width, const Color& color, float alpha, float squash = 1.f,
              float wobble = 0.f, float phase = 0.f, bool glow = true)
    {
        if (alpha <= 0.01f || r <= 0.5f) return;
        int segments = std::max(16, std::min(48, (int)(r / (3.f * m_k))));
        std::vector<PointF> pts;
        pts.reserve(segments + 2);
        for (int i = 0; i <= segments + 1; ++i) {
            float a = (float)i / segments * 2.f * PI;
            float rr = r * (1.f + wobble * std::sin(a * 5.f + phase));
            pts.emplace_back(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * squash);
        }
        polyline(pts, width, color, alpha, glow);
    }

    // faíscas com gravidade a partir de o: age = ms desde a explosão. up puxa para cima (ângulos do semicírculo de cima)
    void sparks(const PointF& o, uint32_t seed, int count, float age, float life, float speed, const Color& color,
                float up = 0.5f, float gravity = 0.0007f)
    {
        for (int i = 0; i < count; ++i) {
            float myLife = life * (0.6f + 0.4f * rnd(seed, i, 41));
            float u = age / myLife;
            if (u < 0.f || u > 1.f) continue;
            float ang = rnd(seed, i, 42) * 2.f * PI;
            float vx = std::cos(ang), vy = std::sin(ang) * (1.f - up) - up;
            float v = speed * m_k * (0.4f + 0.6f * rnd(seed, i, 43));
            auto at = [&](float ms) {
                return PointF(o.x + vx * v * ms, o.y + vy * v * ms + gravity * m_k * ms * ms);
            };
            float ms = age;
            PointF p = at(ms), prev = at(std::max(0.f, ms - 28.f));
            float a = (1.f - u) * (0.7f + 0.3f * std::sin(age * 0.07f + i));
            line(prev, p, 2.2f * m_k, color, a);
            glow(p, 2.2f * m_k, WHITE, a * 0.8f);
        }
    }

    // quad livre com alfa por canto (paredes de água do Surf)
    void rawQuad(const PointF* q, float u0, float v0, float u1, float v1, const Color& color, const float* alphas, bool glow)
    {
        quad(q, u0, v0, u1, v1, color, alphas, glow);
    }

    void light(const PointF& p, const Color& color, int intensity)
    {
        if (intensity > 0)
            m_lights.push_back({ p, color, intensity });
    }

private:
    // cantos: topo-esquerda, topo-direita, baixo-esquerda, baixo-direita
    void quad(const PointF* q, float u0, float v0, float u1, float v1, const Color& color, float alpha, bool glow)
    {
        const float alphas[4] = { alpha, alpha, alpha, alpha };
        quad(q, u0, v0, u1, v1, color, alphas, glow);
    }
    // alfa por canto (mesma ordem dos cantos): degradê ao longo de uma faixa
    void quad(const PointF* q, float u0, float v0, float u1, float v1, const Color& color, const float* alphas, bool glow)
    {
        static const int order[6] = { 0, 1, 2, 2, 1, 3 };
        const float uv[4][2] = { { u0, v0 }, { u1, v0 }, { u0, v1 }, { u1, v1 } };
        for (int i = 0; i < 6; ++i) {
            const int j = order[i];
            const float alpha = clamp01(alphas[j]);
            m_item.vertex.push_back(q[j].x);
            m_item.vertex.push_back(q[j].y);
            m_item.tex.push_back(uv[j][0]);
            m_item.tex.push_back(uv[j][1]);
            m_item.color.push_back(color.rF() * alpha);
            m_item.color.push_back(color.gF() * alpha);
            m_item.color.push_back(color.bF() * alpha);
            m_item.color.push_back(glow ? 0.f : alpha);
        }
        m_item.count += 6;
    }

    SpellFxItem& m_item;
    float m_k;
    std::vector<FxLight>& m_lights;
};

// caminho quebrado do raio entre a e b (refeito a cada quadro do raio, por isso a semente muda com o tempo)
std::vector<PointF> jagged(const PointF& a, const PointF& b, uint32_t seed, float amp, int segments)
{
    PointF d(b.x - a.x, b.y - a.y);
    float len = std::max(0.01f, length(d));
    PointF n(-d.y / len, d.x / len);
    std::vector<PointF> pts;
    pts.reserve(segments + 1);
    float drift = 0.f;
    for (int i = 0; i <= segments; ++i) {
        float u = (float)i / segments;
        // passeio aleatório (os desvios se somam) puxado de volta para a reta: parece raio de verdade, não zigue-zague
        drift = drift * 0.55f + srnd(seed, i, 1) * amp;
        float off = (i == 0 || i == segments) ? 0.f : drift * std::sin(u * PI);
        pts.emplace_back(a.x + d.x * u + n.x * off, a.y + d.y * u + n.y * off);
    }
    return pts;
}

void drawLightning(FxCanvas& cv, const std::vector<PointF>& path, const Color& color, float alpha, float scale)
{
    const float k = cv.k() * scale;
    cv.polyline(path, 30.f * k, color, 0.12f * alpha);
    cv.polyline(path, 13.f * k, color, 0.4f * alpha);
    cv.polyline(path, 5.f * k, mix(color, WHITE, 0.5f), 0.9f * alpha);
    cv.polyline(path, 2.f * k, WHITE, alpha);
}

// raio com galhos (e galhos dos galhos)
void drawBoltPath(FxCanvas& cv, const PointF& A, const PointF& B, const Color& color, uint32_t seed, float alpha)
{
    const float k = cv.k();
    float len = length(PointF(B.x - A.x, B.y - A.y));
    int segments = std::max(6, std::min(24, (int)(len / (5.f * k))));
    float amp = std::min(len * 0.07f, 7.f * k);
    std::vector<PointF> path = jagged(A, B, seed, amp, segments);
    drawLightning(cv, path, color, alpha, 1.f);

    float baseAngle = std::atan2(B.y - A.y, B.x - A.x);
    for (int i = 0; i < 4; ++i) {
        size_t from = (size_t)(segments * (0.15f + 0.65f * rnd(seed, i, 2)));
        if (from >= path.size()) continue;
        float side = rnd(seed, i, 3) < 0.5f ? -1.f : 1.f;
        float angle = baseAngle + side * (0.35f + 0.6f * rnd(seed, i, 4));
        float blen = len * (0.12f + 0.2f * rnd(seed, i, 5));
        PointF end(path[from].x + std::cos(angle) * blen, path[from].y + std::sin(angle) * blen);
        std::vector<PointF> branch = jagged(path[from], end, seed + 31 * (i + 1), blen * 0.15f, 5);
        float fade = 0.75f * alpha * (0.6f + 0.4f * rnd(seed, i, 6));
        drawLightning(cv, branch, color, fade, 0.5f);
        // galho do galho
        if (branch.size() > 3 && rnd(seed, i, 7) < 0.6f) {
            float a2 = angle + side * 0.5f;
            PointF e2(branch[2].x + std::cos(a2) * blen * 0.5f, branch[2].y + std::sin(a2) * blen * 0.5f);
            drawLightning(cv, jagged(branch[2], e2, seed + 97 * (i + 1), blen * 0.1f, 3), color, fade * 0.7f, 0.32f);
        }
    }
}

// cauda de cometa pelo caminho pts (pts[0] = cabeça): camada de fora longa e larga, a do meio mais curta e o miolo bem
// curto junto da cabeça, todas afinando e sumindo até a ponta
void comet(FxCanvas& cv, const std::vector<PointF>& pts, float width, const Color& outer, const Color& mid, const Color& core,
           float alpha, bool glow = true)
{
    if (pts.size() < 2) return;
    auto prefix = [&](float part) {
        size_t n = std::max<size_t>(2, (size_t)std::round(pts.size() * part));
        return std::vector<PointF>(pts.begin(), pts.begin() + std::min(n, pts.size()));
    };
    cv.taper(pts, width, width * 0.12f, outer, 0.5f * alpha, glow);
    cv.taper(prefix(0.65f), width * 0.55f, width * 0.06f, mid, 0.6f * alpha, glow);
    cv.taper(prefix(0.3f), width * 0.28f, width * 0.04f, core, 0.6f * alpha, glow);
}

// caminho já percorrido: posição de agora e de antes (de dt em dt ms), parando no lançamento
template<class F>
std::vector<PointF> trailPath(F at, float t, float dt, int count)
{
    std::vector<PointF> pts;
    for (int j = 0; j <= count; ++j) {
        float tj = t - j * dt;
        if (tj < 0.f) {
            pts.push_back(at(0.f));
            break;
        }
        pts.push_back(at(tj));
    }
    return pts;
}

// marca de queimado no chão
void scorch(FxCanvas& cv, const PointF& c, float r, float alpha, uint32_t seed)
{
    cv.shade(c, r, r * 0.6f, rgb(20, 16, 14), 0.35f * alpha);
    cv.cloud(c, r * 0.8f, rnd(seed, 1, 90) * 2.f * PI, (int)(seed & 1), rgb(25, 20, 18), 0.3f * alpha, false);
}

// raio elétrico do atacante até o alvo, piscando e mudando de forma
void drawBolt(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    const float hold = 320.f;
    float env = t < hold ? 1.f : clamp01(1.f - (t - hold) / 160.f);
    int frame = (int)(t / 45.f);
    float flick = (frame % 3 == 1) ? 0.45f : 1.f;
    float alpha = env * flick;

    scorch(cv, PointF(B.x, B.y + 8.f * k), 12.f * k, clamp01(t / 80.f) * clamp01((fx.duration - t) / 200.f), fx.seed);
    if (alpha > 0.f) {
        drawBoltPath(cv, A, B, fx.color, fx.seed + frame * 7919u, alpha);
        // segundo raio fraco, defasado: parece o rastro na retina
        drawBoltPath(cv, A, B, fx.color, fx.seed + (frame + 1) * 7919u, alpha * 0.25f);
        cv.glow(A, 16.f * k, fx.color, 0.55f * alpha);
        cv.glow(B, 34.f * k * (0.8f + 0.2f * flick), fx.color, 0.5f * alpha);
        cv.glow(B, 12.f * k, WHITE, alpha);
    }
    cv.sparks(B, fx.seed, 16, t, 380.f, 0.16f, mix(fx.color, WHITE, 0.4f), 0.55f);
    cv.groundLight(PointF(B.x, B.y + 14.f * k), 40.f * k, fx.color, 0.35f * env * flick);
    cv.light(B, fx.color, (int)(7 * env));
    cv.light(A, fx.color, (int)(4 * env));
}

// trovão: o raio cai do céu em cima do alvo, com clarão, poeira e onda no chão
void drawThunder(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B, float S)
{
    const float k = cv.k();
    PointF ground(B.x, B.y + S * 0.2f);
    PointF sky(B.x + S * 0.8f, B.y - S * 6.f);
    float env = t < 300.f ? 1.f : clamp01(1.f - (t - 300.f) / 200.f);
    int frame = (int)(t / 45.f);
    float flick = (frame % 3 == 1) ? 0.4f : 1.f;

    scorch(cv, ground, 20.f * k, clamp01(t / 60.f) * clamp01((fx.duration - t) / 250.f), fx.seed);
    // poeira levantada pelo impacto (cobre, atrás do raio)
    for (int i = 0; i < 10; ++i) {
        float u = clamp01((t - 40.f) / 600.f);
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float d = easeOut(u) * (14.f + 14.f * rnd(fx.seed, i, 2)) * k;
        PointF p(ground.x + std::cos(ang) * d, ground.y + std::sin(ang) * d * 0.5f - u * 8.f * k);
        cv.cloud(p, (7.f + 10.f * u) * k, ang + u, i, rgb(150, 140, 130), 0.35f * bump(u), false);
    }
    if (env > 0.f) {
        if (t < 90.f)
            cv.glow(ground, 110.f * k, mix(fx.color, WHITE, 0.6f), 0.35f * (1.f - t / 90.f));
        drawBoltPath(cv, sky, ground, fx.color, fx.seed + frame * 7919u, env * flick);
        cv.glow(ground, 46.f * k, fx.color, 0.45f * env);
        cv.glow(ground, 16.f * k, WHITE, env * flick);
    }
    float v = clamp01(t / 500.f);
    cv.ring(ground, (8.f + 44.f * easeOut(v)) * k, 4.f * k, mix(fx.color, WHITE, 0.4f), 0.7f * (1.f - v), 0.5f);
    cv.sparks(ground, fx.seed + 5, 22, t, 480.f, 0.2f, mix(fx.color, WHITE, 0.4f), 0.7f);
    cv.light(ground, fx.color, (int)(9 * env));
}

// jato genérico de partículas brilhantes; size >= 2 abre em cone
void drawStream(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    PointF d(B.x - A.x, B.y - A.y);
    float L = std::max(1.f, length(d));
    PointF dir(d.x / L, d.y / L);
    PointF perp(-dir.y, dir.x);
    const float emitEnd = fx.duration - 420.f;
    const float spread = (fx.size >= 2 ? 0.5f : 0.16f) * L;
    const Color deep = darker(fx.color, 0.45f);

    float emit = t < emitEnd ? 1.f : clamp01(1.f - (t - emitEnd) / 200.f);
    cv.glow(A, 12.f * k, fx.color2, 0.75f * emit);
    for (int i = 0; i < 84; ++i) {
        float birth = (float)i / 84 * emitEnd + rnd(fx.seed, i, 1) * 25.f;
        float life = 300.f + rnd(fx.seed, i, 2) * 120.f;
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float dist = L * (1.f - std::pow(1.f - u, 1.6f));
        float lateral = srnd(fx.seed, i, 3) * spread * u + std::sin(u * 8.f + rnd(fx.seed, i, 4) * 6.f) * 2.f * k * u;
        PointF p(A.x + dir.x * dist + perp.x * lateral, A.y + dir.y * dist + perp.y * lateral);
        float size = (5.f + 15.f * u) * k * (0.75f + 0.5f * rnd(fx.seed, i, 5));
        Color c = u < 0.35f ? mix(fx.color2, fx.color, u / 0.35f) : mix(fx.color, deep, (u - 0.35f) / 0.65f);
        cv.cloud(p, size, rnd(fx.seed, i, 6) * 6.f + u * 2.f, i, c, std::pow(1.f - u, 1.3f) * 0.85f, true);
    }
    cv.light(B, fx.color, (int)(5 * emit));
}

// lança-chamas: línguas de fogo que esfriam (branco > amarelo > laranja > vermelho), sobem com o calor, soltam fumaça e
// brasas e deixam o chão queimado
void drawFlame(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    PointF d(B.x - A.x, B.y - A.y);
    float L = std::max(1.f, length(d));
    PointF dir(d.x / L, d.y / L);
    PointF perp(-dir.y, dir.x);
    const float emitEnd = 650.f;
    const float spread = (fx.size >= 2 ? 0.45f : 0.13f) * L;
    float emit = t < emitEnd ? 1.f : clamp01(1.f - (t - emitEnd) / 150.f);

    // chão queimado no fim do jato
    float burn = clamp01((t - 150.f) / 300.f) * clamp01((fx.duration - t) / 300.f);
    for (int i = 0; i < 3; ++i)
        scorch(cv, lerp(A, B, 0.6f + 0.2f * i) + PointF(0.f, 8.f * k), (10.f + 4.f * i) * k, burn * 0.8f, fx.seed + i);

    // fumaça (atrás do fogo): sai do fim das chamas, sobe e se espalha
    for (int i = 0; i < 30; ++i) {
        float birth = 120.f + rnd(fx.seed, i, 10) * (emitEnd + 100.f);
        float u = (t - birth) / 900.f;
        if (u < 0.f || u > 1.f) continue;
        float along = 0.55f + 0.45f * rnd(fx.seed, i, 11);
        float lateral = srnd(fx.seed, i, 12) * spread * along;
        PointF p(A.x + d.x * along + perp.x * lateral + srnd(fx.seed, i, 13) * 6.f * k * u,
                 A.y + d.y * along + perp.y * lateral - (6.f + 26.f * u) * k);
        float size = (9.f + 22.f * u) * k;
        cv.cloud(p, size, rnd(fx.seed, i, 14) * 6.f + u * 1.5f, i, rgb(45, 40, 38), 0.42f * bump(u) * (1.f - u * 0.5f), false);
    }

    // chamas
    for (int i = 0; i < 110; ++i) {
        float birth = (float)i / 110 * emitEnd + rnd(fx.seed, i, 1) * 20.f;
        float life = 330.f + rnd(fx.seed, i, 2) * 160.f;
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float dist = L * (1.f - std::pow(1.f - u, 1.5f)) * (0.85f + 0.2f * rnd(fx.seed, i, 3));
        float wobble = std::sin(u * 10.f + rnd(fx.seed, i, 4) * 6.f) * 3.f * k * u;
        float lateral = srnd(fx.seed, i, 5) * spread * u + wobble;
        PointF p(A.x + dir.x * dist + perp.x * lateral, A.y + dir.y * dist + perp.y * lateral - u * u * 14.f * k);
        float heat = 1.f - u * 1.1f + 0.15f * srnd(fx.seed, i, 6);
        float size = (3.5f + 15.f * u) * k * (0.75f + 0.5f * rnd(fx.seed, i, 7));
        float alpha = (u < 0.1f ? u / 0.1f : 1.f) * std::pow(1.f - u, 0.9f);
        float angle = rnd(fx.seed, i, 8) * 6.f + u * 3.f * (rnd(fx.seed, i, 9) < 0.5f ? -1.f : 1.f);
        cv.cloud(p, size, angle, i, flameColor(heat), alpha * 0.9f, true);
        if (heat > 0.6f)
            cv.glow(p, size * 0.5f, flameColor(1.f), (heat - 0.6f) * 1.6f * alpha);
    }
    // o fogo ilumina o chão por onde passa
    for (int i = 0; i <= 4; ++i)
        cv.groundLight(PointF(A.x + d.x * i / 4.f, A.y + d.y * i / 4.f + 14.f * k), 22.f * k, rgb(255, 120, 30), 0.22f * emit);
    // bico do jato: o mais quente, branco
    cv.glow(A + dir * (6.f * k), 13.f * k, rgb(255, 230, 150), 0.8f * emit);
    cv.glow(A + dir * (6.f * k), 6.f * k, WHITE, 0.9f * emit);

    // brasas: pontinhos que voam, sobem devagar e piscam
    for (int i = 0; i < 34; ++i) {
        float birth = rnd(fx.seed, i, 20) * emitEnd;
        float u = (t - birth) / (500.f + 400.f * rnd(fx.seed, i, 21));
        if (u < 0.f || u > 1.f) continue;
        float along = 0.2f + 0.8f * rnd(fx.seed, i, 22);
        PointF base(A.x + d.x * along, A.y + d.y * along);
        PointF p(base.x + perp.x * srnd(fx.seed, i, 23) * spread + srnd(fx.seed, i, 24) * 22.f * k * u,
                 base.y + perp.y * srnd(fx.seed, i, 23) * spread - (10.f + 24.f * rnd(fx.seed, i, 25)) * k * u);
        float blink = 0.6f + 0.4f * std::sin(t * 0.05f + i * 1.7f);
        cv.glow(p, 3.f * k, rgb(255, 140, 40), (1.f - u) * blink);
        cv.glow(p, 1.2f * k, rgb(255, 240, 200), (1.f - u) * blink);
    }
    cv.light(A, rgb(255, 150, 60), (int)(5 * emit));
    cv.light(lerp(A, B, 0.5f), rgb(255, 120, 40), (int)(6 * emit));
    cv.light(B, rgb(255, 100, 30), (int)(5 * emit));
}

// jato d'água: um fio contínuo com gotas e névoa, cai um pouco com a gravidade, espirra no fim e deixa o chão molhado
void drawWaterJet(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B);

// size 2 = jato em cone (Muddy Water, Water Spout...); o resto é o jato sob pressão (drawWaterJet)
void drawWater(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    if (fx.size != 2)
        return drawWaterJet(cv, fx, t, A, B);
    const float k = cv.k();
    PointF d(B.x - A.x, B.y - A.y);
    float L = std::max(1.f, length(d));
    PointF dir(d.x / L, d.y / L);
    PointF perp(-dir.y, dir.x);
    const float emitEnd = 650.f;
    const float spread = (fx.size >= 2 ? 0.4f : 0.08f) * L;
    const Color water = fx.color;
    const Color foam = mix(fx.color2, WHITE, 0.5f);
    float emit = t < emitEnd ? 1.f : clamp01(1.f - (t - emitEnd) / 150.f);
    auto sag = [&](float u) { return u * u * 7.f * k; }; // arco da gravidade

    // chão molhado: escurece e some devagar
    float wet = clamp01((t - 120.f) / 250.f) * clamp01((fx.duration - t) / 500.f);
    cv.shade(PointF(B.x, B.y + 9.f * k), 22.f * k, 12.f * k, rgb(15, 30, 55), 0.35f * wet);
    cv.cloud(PointF(B.x + 4.f * k, B.y + 9.f * k), 16.f * k, rnd(fx.seed, 1, 1) * 6.f, 1, rgb(20, 45, 80), 0.25f * wet, false);

    // fio do jato (cresce até o alvo e depois o rabo vai embora)
    float head = clamp01(t / 110.f);
    float tail = clamp01((t - emitEnd) / 160.f);
    if (head > tail && fx.size < 2) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 12; ++i) {
            float u = tail + (head - tail) * i / 12.f;
            float wav = std::sin(u * 14.f - t * 0.04f) * 1.5f * k;
            pts.emplace_back(A.x + d.x * u + perp.x * wav, A.y + d.y * u + perp.y * wav + sag(u));
        }
        cv.polyline(pts, 12.f * k, water, 0.7f, false);
        cv.polyline(pts, 5.f * k, foam, 0.65f, false);
        cv.polyline(pts, 1.6f * k, WHITE, 0.6f);
    }

    // gotas e névoa ao longo do jato
    for (int i = 0; i < 120; ++i) {
        float birth = (float)i / 120 * emitEnd + rnd(fx.seed, i, 1) * 20.f;
        float life = 260.f + rnd(fx.seed, i, 2) * 120.f;
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float dist = L * u * (0.9f + 0.15f * rnd(fx.seed, i, 3));
        float lateral = srnd(fx.seed, i, 4) * (spread * u + 3.f * k);
        PointF p(A.x + dir.x * dist + perp.x * lateral, A.y + dir.y * dist + perp.y * lateral + sag(u));
        if (i % 3 == 0) {
            cv.cloud(p, (5.f + 9.f * u) * k, rnd(fx.seed, i, 5) * 6.f, i, mix(water, foam, 0.4f), 0.55f * (1.f - u), false);
        } else {
            float r = (1.f + 1.4f * rnd(fx.seed, i, 6)) * k;
            float ang = std::atan2(dir.y, dir.x);
            cv.disc(p, r * 1.8f, r, ang, water, 0.9f * (1.f - u * 0.5f));
            cv.disc(PointF(p.x - r * 0.3f, p.y - r * 0.3f), r * 0.6f, r * 0.45f, ang, WHITE, 0.7f * (1.f - u), true);
        }
    }

    // respingo no alvo: gotas em arco com gravidade, enquanto o jato bate
    for (int i = 0; i < 46; ++i) {
        float birth = 90.f + rnd(fx.seed, i, 30) * emitEnd;
        float age = t - birth;
        float life = 380.f + 200.f * rnd(fx.seed, i, 31);
        float u = age / life;
        if (u < 0.f || u > 1.f) continue;
        float ang = -PI * (0.1f + 0.8f * rnd(fx.seed, i, 32)); // para cima
        float v = (0.06f + 0.1f * rnd(fx.seed, i, 33)) * k;
        PointF p(B.x + std::cos(ang) * v * age - dir.x * 4.f * k, B.y + std::sin(ang) * v * age + 0.0005f * k * age * age);
        float r = (0.9f + 1.3f * rnd(fx.seed, i, 34)) * k;
        cv.disc(p, r, r * 1.3f, 0.f, mix(water, foam, 0.5f), 0.95f * (1.f - u));
        cv.glow(PointF(p.x - r * 0.3f, p.y - r * 0.4f), r * 0.7f, WHITE, 0.6f * (1.f - u));
    }
    // espuma e névoa no ponto do impacto
    float hit = clamp01((t - 90.f) / 100.f) * emit;
    cv.ring(PointF(B.x, B.y + 6.f * k), (9.f + 3.f * std::sin(t * 0.03f)) * k, 3.f * k, foam, 0.55f * hit, 0.45f, 0.15f, t * 0.02f, false);
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 500.f + i / 6.f, 1.f);
        PointF p(B.x + srnd(fx.seed, i, 40) * 10.f * k, B.y - u * 16.f * k);
        cv.cloud(p, (8.f + 10.f * u) * k, i + u, i, foam, 0.3f * bump(u) * hit, false);
    }
    cv.light(B, rgb(120, 190, 255), (int)(3 * hit));
}

// feixe de energia: carrega no atacante, dispara até o fim, pulsa com uma espiral em volta, solta faíscas e fumaça onde
// bate. ice = feixe de gelo (flocos no caminho, cristais e chão congelado no fim)
void drawBeam(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, bool ice)
{
    const float k = cv.k();
    const float charge = 220.f, extend = 90.f, holdEnd = fx.duration - (ice ? 520.f : 260.f);
    PointF d(B.x - A.x, B.y - A.y);
    float L = std::max(1.f, length(d));
    PointF dir(d.x / L, d.y / L);
    PointF perp(-dir.y, dir.x);
    const Color core = mix(fx.color2, WHITE, 0.6f);

    if (ice) {
        // chão congelado e cristais que ficam um pouco depois do feixe
        float frost = clamp01((t - charge - 60.f) / 200.f) * clamp01((fx.duration - t) / 300.f);
        cv.shade(PointF(B.x, B.y + 8.f * k), 24.f * k, 13.f * k, rgb(200, 235, 255), 0.45f * frost);
        cv.cloud(PointF(B.x, B.y + 8.f * k), 18.f * k, 0.7f, 0, WHITE, 0.35f * frost, false);
        for (int i = 0; i < 9; ++i) {
            float grow = easeOut((t - charge - 80.f - i * 25.f) / 180.f);
            if (grow <= 0.f) continue;
            float ang = -PI * 0.5f + srnd(fx.seed, i, 50) * 1.3f;
            float h = (7.f + 9.f * rnd(fx.seed, i, 51)) * k * grow;
            PointF base(B.x + srnd(fx.seed, i, 52) * 13.f * k, B.y + 6.f * k + srnd(fx.seed, i, 53) * 4.f * k);
            PointF mid(base.x + std::cos(ang) * h * 0.5f, base.y + std::sin(ang) * h * 0.5f);
            float rot = ang + PI * 0.5f;
            cv.disc(mid, 2.2f * k * grow, h * 0.5f, rot, rgb(150, 215, 245), 0.85f * frost);
            cv.disc(PointF(mid.x - 0.7f * k, mid.y), 1.f * k * grow, h * 0.45f, rot, WHITE, 0.6f * frost, true);
        }
    } else {
        float burn = clamp01((t - charge) / 200.f) * clamp01((fx.duration - t) / 250.f);
        scorch(cv, PointF(B.x, B.y + 8.f * k), 15.f * k, burn, fx.seed);
    }

    if (t < charge) {
        // energia sendo puxada para dentro da boca
        float c = t / charge;
        for (int i = 0; i < 16; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float ph = std::fmod(c * 1.6f + rnd(fx.seed, i, 2), 1.f);
            float r = (1.f - easeIn(ph)) * 34.f * k;
            PointF p(A.x + std::cos(ang) * r, A.y + std::sin(ang) * r);
            PointF q(A.x + std::cos(ang) * (r + 6.f * k), A.y + std::sin(ang) * (r + 6.f * k));
            cv.line(q, p, 2.f * k, fx.color2, 0.8f * c * ph);
        }
        cv.glow(A, (6.f + 18.f * c) * k, fx.color, 0.7f);
        cv.glow(A, (3.f + 7.f * c) * k, WHITE, 0.9f);
        cv.light(A, fx.color, (int)(2 + 4 * c));
        return;
    }

    float head = clamp01((t - charge) / extend);
    PointF E = lerp(A, B, head);
    float w = t > holdEnd ? clamp01(1.f - (t - holdEnd) / (fx.duration - holdEnd - (ice ? 300.f : 0.f))) : 1.f;
    float pulse = 1.f + 0.12f * std::sin(t * 0.035f) + 0.06f * std::sin(t * 0.11f);

    if (w > 0.f) {
        // luz do feixe no chão embaixo dele
        cv.line(PointF(A.x, A.y + 16.f * k), PointF(E.x, E.y + 16.f * k), 30.f * k * w, fx.color, 0.12f);
        cv.line(A, E, 44.f * k * w * pulse, fx.color, 0.13f);
        cv.line(A, E, 22.f * k * w * pulse, fx.color, 0.4f);
        cv.line(A, E, 10.f * k * w * pulse, fx.color, 0.85f);
        cv.line(A, E, 4.f * k * w, core, 1.f);

        // espiral em volta do feixe (duas fitas)
        for (int s = 0; s < 2; ++s) {
            std::vector<PointF> pts;
            int n = std::max(8, (int)(L * head / (4.f * k)));
            for (int i = 0; i <= n; ++i) {
                float u = head * i / n;
                float off = std::sin(u * L / (9.f * k) - t * 0.03f + s * PI) * 8.f * k * w;
                pts.emplace_back(A.x + d.x * u + perp.x * off, A.y + d.y * u + perp.y * off);
            }
            cv.polyline(pts, 2.4f * k, fx.color2, 0.55f * w);
        }
        // pulsos de energia correndo pelo feixe
        for (int i = 0; i < 3; ++i) {
            float ph = std::fmod(t / 260.f + i / 3.f, 1.f);
            if (ph > head) continue;
            cv.glow(lerp(A, B, ph), 11.f * k * w, core, 0.55f * w);
        }
        // partículas (ou flocos de gelo) soltando do feixe
        for (int i = 0; i < 30; ++i) {
            float ph = std::fmod(rnd(fx.seed, i, 2) + t / 420.f, 1.f);
            if (ph > head) continue;
            float side = srnd(fx.seed, i, 3) * (5.f + 9.f * std::fmod(t / 300.f + rnd(fx.seed, i, 5), 1.f)) * k;
            PointF p(A.x + d.x * ph + perp.x * side, A.y + d.y * ph + perp.y * side);
            if (ice)
                cv.disc(p, 1.6f * k, 1.6f * k, t * 0.01f + i, WHITE, 0.85f * w, true);
            else
                cv.glow(p, (2.5f + 2.5f * rnd(fx.seed, i, 4)) * k, core, 0.8f * w);
        }

        cv.glow(A, 18.f * k * w, fx.color, 0.8f);
        cv.glow(A, 8.f * k * w, WHITE, 1.f);
        cv.glow(E, 28.f * k * w * pulse, fx.color, 0.6f);
        cv.glow(E, 11.f * k * w, WHITE, 0.9f);
    }

    if (head >= 1.f) {
        float age = t - charge - extend;
        // fumaça/vapor no ponto em que o feixe bate
        for (int i = 0; i < 10; ++i) {
            float u = std::fmod(age / 600.f + i / 10.f, 1.f);
            if (age < u * 600.f) continue;
            PointF p(B.x + srnd(fx.seed, i, 60) * 8.f * k + u * srnd(fx.seed, i, 61) * 10.f * k, B.y - u * 22.f * k);
            Color c = ice ? rgb(235, 248, 255) : rgb(70, 64, 60);
            cv.cloud(p, (6.f + 12.f * u) * k, i + u, i, c, (ice ? 0.35f : 0.3f) * bump(u) * w, false);
        }
        cv.sparks(B, fx.seed + (uint32_t)(age / 160.f) * 13u, 8, std::fmod(age, 160.f) + 40.f, 320.f, 0.14f,
                  ice ? WHITE : core, 0.6f);
    }
    cv.light(A, fx.color, (int)(4 * w));
    cv.light(E, fx.color, (int)(7 * w));
}

// esfera: voa em arco até o alvo girando e soltando rastro; explode numa bola de fogo/energia com fumaça, faíscas, onda
// de choque e marca no chão. Núcleo escuro (Shadow Ball, Sludge Bomb...) vira fumaça escura em vez de luz
void drawOrb(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float S)
{
    const float k = cv.k();
    const float travel = (float)std::max(1, fx.travel);
    PointF d(B.x - A.x, B.y - A.y);
    float L = length(d);
    float arc = std::min(L * 0.15f, 14.f * k);
    auto at = [&](float u) {
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    const bool darkCore = luma(fx.color2) < 0.25f;
    const Color smoke = darkCore ? mix(fx.color2, fx.color, 0.15f) : rgb(55, 50, 48);

    if (t < travel) {
        float u = t / travel;
        PointF p = at(u);
        // rastro: fumaça escura que fica no ar (núcleo escuro) e a cauda de cometa da energia
        if (darkCore) {
            for (int j = 2; j <= 12; j += 2) {
                float tj = t - j * 16.f;
                if (tj < 0.f) break;
                float f = 1.f - j / 13.f;
                PointF q = at(tj / travel);
                q.y -= (1.f - f) * 5.f * k;
                cv.cloud(q, (6.f + 9.f * (1.f - f)) * k, j * 0.7f + t * 0.01f, j, smoke, 0.45f * f, false);
            }
        }
        comet(cv, trailPath([&](float a) { return at(a / travel); }, t, 14.f, 14), 24.f * k, fx.color,
              mix(fx.color, darkCore ? fx.color : fx.color2, 0.5f), darkCore ? mix(fx.color, WHITE, 0.3f) : mix(fx.color2, WHITE, 0.5f), 1.f);
        PointF floorP = lerp(A, B, u);
        floorP.y += S * 0.55f;
        cv.shade(floorP, 8.f * k, 3.f * k, rgb(0, 0, 0), 0.3f);
        cv.groundLight(floorP, 26.f * k, fx.color, darkCore ? 0.12f : 0.3f);
        // corpo: duas camadas de nuvem girando em sentidos opostos
        cv.glow(p, 22.f * k, fx.color, 0.55f);
        cv.cloud(p, 13.f * k, t * 0.012f, 0, fx.color, 0.9f, true);
        cv.cloud(p, 11.f * k, -t * 0.017f, 1, mix(fx.color, fx.color2, 0.5f), 0.8f, !darkCore);
        if (darkCore) {
            cv.disc(p, 6.f * k, 6.f * k, 0.f, fx.color2, 0.9f);
            cv.ring(p, 8.f * k, 2.f * k, fx.color, 0.6f);
        } else {
            cv.glow(p, 7.f * k, mix(fx.color2, WHITE, 0.6f), 1.f);
        }
        for (int i = 0; i < 4; ++i) {
            float ang = t * 0.02f + i * PI * 0.5f;
            PointF q(p.x + std::cos(ang) * 11.f * k, p.y + std::sin(ang) * 6.f * k);
            cv.glow(q, 2.6f * k, mix(fx.color, WHITE, 0.5f), 0.8f);
        }
        cv.light(p, fx.color, 4);
        return;
    }

    const float age = t - travel;
    const float boom = 420.f;
    float v = clamp01(age / boom);
    float R = (std::max(1, fx.size) + 0.3f) * S * 0.75f;
    PointF ground(B.x, B.y + 8.f * k);

    scorch(cv, ground, R * 0.55f, clamp01(age / 120.f) * clamp01((fx.duration - t) / 300.f), fx.seed);

    // fumaça que sobe depois da explosão (atrás da bola de fogo)
    for (int i = 0; i < 16; ++i) {
        float u = (age - 60.f - rnd(fx.seed, i, 70) * 120.f) / 700.f;
        if (u < 0.f || u > 1.f) continue;
        float ang = rnd(fx.seed, i, 71) * 2.f * PI;
        float dist = R * (0.2f + 0.5f * rnd(fx.seed, i, 72)) * easeOut(u);
        PointF p(B.x + std::cos(ang) * dist, B.y + std::sin(ang) * dist * 0.6f - u * 26.f * k);
        cv.cloud(p, (8.f + 16.f * u) * k, ang + u * 2.f, i, smoke, (darkCore ? 0.6f : 0.45f) * bump(u), false);
    }

    // bola de fogo/energia: nuvens que se expandem e esfriam
    if (age < 120.f)
        cv.glow(B, R * 2.2f, mix(fx.color, WHITE, 0.5f), 0.4f * (1.f - age / 120.f));
    for (int i = 0; i < 16; ++i) {
        float ang = rnd(fx.seed, i, 1) * 2.f * PI;
        float dist = easeOut(v) * R * (0.25f + 0.55f * rnd(fx.seed, i, 2));
        PointF p(B.x + std::cos(ang) * dist, B.y + std::sin(ang) * dist * 0.75f - v * 6.f * k);
        float size = (8.f + 14.f * v) * k * (0.7f + 0.6f * rnd(fx.seed, i, 3));
        Color c = mix(mix(fx.color2, WHITE, darkCore ? 0.f : 0.5f), darker(fx.color, 0.5f), v);
        if (darkCore)
            cv.cloud(p, size, ang + v, i, fx.color2, 0.7f * (1.f - v), false);
        cv.cloud(p, size, ang - v, i + 1, darkCore ? fx.color : c, (1.f - v) * 0.85f, true);
    }
    cv.ring(B, 6.f * k + (R * 1.3f - 6.f * k) * easeOut(v), 3.f * k * (1.f - v) + k, mix(fx.color, WHITE, 0.6f),
            0.8f * (1.f - v), 0.6f);
    cv.glow(B, 16.f * k * (1.f - v * 0.6f), darkCore ? fx.color : WHITE, 1.f - v);
    cv.sparks(B, fx.seed + 3, 22, age, 520.f, 0.2f, mix(fx.color, WHITE, 0.4f), 0.6f);
    cv.light(B, fx.color, (int)(9 * (1.f - v)));
}

// terremoto: rachaduras, ondas de poeira no chão, pedras com sombra pulando e a tela tremendo (getShake)
void drawQuake(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S)
{
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.5f) * S;
    const Color dirt = darker(fx.color, 0.45f);
    const Color rock = mix(darker(fx.color, 0.5f), rgb(92, 86, 80), 0.6f);
    const Color dust = mix(fx.color, WHITE, 0.3f);
    float fade = clamp01((fx.duration - t) / 350.f);

    // chão afundado no centro e rachaduras
    cv.shade(C, R * 0.4f, R * 0.25f, darker(fx.color, 0.25f), 0.35f * clamp01(t / 150.f) * fade);
    float grow = easeOut(t / 260.f);
    for (int i = 0; i < 7; ++i) {
        float ang = (i + rnd(fx.seed, i, 1) * 0.6f) / 7.f * 2.f * PI;
        float len = R * (0.35f + 0.3f * rnd(fx.seed, i, 2)) * grow;
        PointF start(C.x + std::cos(ang) * 5.f * k, C.y + std::sin(ang) * 3.f * k);
        PointF end(C.x + std::cos(ang) * len, C.y + std::sin(ang) * len * 0.65f);
        std::vector<PointF> crack = jagged(start, end, fx.seed + i * 131u, len * 0.12f, 5);
        cv.polyline(crack, 5.f * k, darker(fx.color, 0.55f), 0.35f * fade, false);
        cv.polyline(crack, 2.f * k, darker(fx.color, 0.2f), 0.7f * fade, false);
        // borda clara da rachadura (luz batendo na quina)
        for (auto& p : crack) p.y -= 1.5f * k;
        cv.polyline(crack, 1.2f * k, mix(fx.color, WHITE, 0.4f), 0.35f * fade, false);
    }

    // ondas: anel de poeira que corre pelo chão levantando nuvens
    for (int i = 0; i < 3; ++i) {
        float u = (t - i * 150.f) / 600.f;
        if (u < 0.f || u > 1.f) continue;
        float r = S * 0.3f + (R - S * 0.3f) * easeOut(u);
        cv.ring(C, r, 9.f * k * (1.f - u) + 2.f * k, dirt, 0.35f * (1.f - u), 0.65f, 0.f, 0.f, false);
        for (int j = 0; j < 12; ++j) {
            float ang = (j + rnd(fx.seed, i * 20 + j, 3) * 0.7f) / 12.f * 2.f * PI;
            PointF p(C.x + std::cos(ang) * r, C.y + std::sin(ang) * r * 0.65f - u * 8.f * k);
            cv.cloud(p, (6.f + 10.f * u) * k, ang + u * 2.f, j, dust, 0.4f * bump(u) * (1.f - i * 0.25f), false);
        }
    }

    // pedras: sombra no chão, pedra girando com luz em cima, sobe e cai (gravidade)
    for (int i = 0; i < 30; ++i) {
        float birth = rnd(fx.seed, i, 6) * 450.f;
        float life = 420.f + 220.f * rnd(fx.seed, i, 7);
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float ang = rnd(fx.seed, i, 8) * 2.f * PI;
        float dist = rnd(fx.seed, i, 9) * R * 0.85f + u * 8.f * k;
        float big = i < 6 ? 1.9f : 1.f;
        float hop = bump(u) * (10.f + 16.f * rnd(fx.seed, i, 10)) * k / big;
        PointF base(C.x + std::cos(ang) * dist, C.y + std::sin(ang) * dist * 0.65f);
        PointF p(base.x, base.y - hop);
        float r = (1.5f + 1.3f * rnd(fx.seed, i, 11)) * k * big;
        float spin = srnd(fx.seed, i, 12) * u * 8.f;
        float a = 1.f - easeIn(u) * 0.6f;
        cv.shade(PointF(base.x, base.y + r * 0.4f), r * (1.2f - hop / (40.f * k)), r * 0.5f, rgb(0, 0, 0), 0.35f * a);
        // pedra irregular: dois discos tortos sobrepostos, luz em cima
        cv.disc(p, r * 1.3f, r * 0.85f, spin, rock, a);
        cv.disc(PointF(p.x + r * 0.3f, p.y + r * 0.15f), r * 0.9f, r * 0.7f, spin + 1.1f, darker(rock, 0.8f), a);
        cv.disc(PointF(p.x - r * 0.3f, p.y - r * 0.35f), r * 0.55f, r * 0.35f, spin, mix(rock, WHITE, 0.35f), 0.75f * a);
    }
}

// psíquico: névoa girando em volta do alvo, anéis ondulados fechando nele e um clarão no fim
void drawPsychic(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B)
{
    const float k = cv.k();
    const float flashAt = fx.duration * 0.56f;
    float env = clamp01(1.f - (t - flashAt) / (fx.duration - flashAt));
    float in = clamp01(t / 150.f);

    for (int i = 0; i < 5; ++i) {
        float ang = t * 0.006f + i * 2.f * PI / 5.f;
        PointF p(B.x + std::cos(ang) * 12.f * k, B.y + std::sin(ang) * 8.f * k);
        cv.cloud(p, 14.f * k, ang * 2.f, i, fx.color, 0.3f * in * env, true);
    }
    for (int i = 0; i < 4; ++i) {
        float u = (t - i * 110.f) / 440.f;
        if (u < 0.f || u > 1.f) continue;
        float r = 38.f * k + (5.f * k - 38.f * k) * easeIn(u);
        cv.ring(B, r, 5.f * k, fx.color, 0.4f * bump(u), 0.85f, 0.12f, t * 0.02f + i);
        cv.ring(B, r, 1.8f * k, mix(fx.color, WHITE, 0.6f), 0.8f * bump(u), 0.85f, 0.12f, t * 0.02f + i);
    }
    cv.glow(B, 20.f * k, fx.color, 0.4f * env * in);

    for (int i = 0; i < 12; ++i) {
        float dirSign = rnd(fx.seed, i, 1) < 0.5f ? -1.f : 1.f;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI + t * 0.012f * dirSign;
        float r = (14.f + 8.f * std::sin(t * 0.01f + i)) * k;
        cv.glow(PointF(B.x + std::cos(ang) * r, B.y + std::sin(ang) * r * 0.85f - t * 0.01f * k), 2.6f * k, WHITE, 0.7f * env);
    }

    if (t > flashAt) {
        float v = clamp01((t - flashAt) / (fx.duration - flashAt));
        cv.glow(B, (20.f + 34.f * v) * k, fx.color2, (1.f - v) * 0.9f);
        cv.ring(B, (10.f + 46.f * v) * k, 4.f * k * (1.f - v) + k, fx.color2, 1.f - v, 0.85f);
        cv.ring(B, (6.f + 30.f * v) * k, 2.f * k, WHITE, 0.6f * (1.f - v), 0.85f);
    }
    cv.light(B, fx.color, (int)(5 * env * in));
}

// ---------------------------------------------------------------- materiais (tipo Pokémon do golpe)
using Mat = SpellFx::Material;

bool isHeavy(Mat m) { return m == Mat::Rock || m == Mat::Ground || m == Mat::Steel || m == Mat::Water_ || m == Mat::Ice; }
bool isRising(Mat m) { return m == Mat::Fire || m == Mat::Ghost || m == Mat::Dark || m == Mat::Poison; }

// gravidade por material (px por ms², já em escala k): pedra cai, folha cai devagar, fumaça e fogo sobem
float matGravity(Mat m, float k)
{
    if (isHeavy(m)) return 0.0007f * k;
    if (m == Mat::Grass || m == Mat::Bug) return 0.00012f * k;
    if (isRising(m)) return -0.00012f * k;
    return 0.f;
}

// cor natural do material (pedra é cinza mesmo com a cor do tipo); a cor do tipo entra nos brilhos
Color matColor(Mat m, const Color& typeColor)
{
    switch (m) {
    case Mat::Water_: return rgb(60, 150, 235);
    case Mat::Ice: return rgb(170, 225, 250);
    case Mat::Grass: return rgb(85, 175, 60);
    case Mat::Rock: return rgb(120, 108, 92);
    case Mat::Ground: return rgb(150, 115, 70);
    case Mat::Steel: return rgb(165, 172, 185);
    case Mat::Poison: return rgb(150, 70, 190);
    case Mat::Ghost: return rgb(70, 45, 105);
    case Mat::Dark: return rgb(40, 30, 45);
    default: return typeColor;
    }
}

// um pedaço do material em p (size = raio em px). life = 1 no começo, 0 no fim (fogo esfria, faísca apaga)
// stretch > 1: o pedaço está rápido e se estica na direção angle (borrão de movimento de gota, cristal, faísca)
void piece(FxCanvas& cv, Mat m, const PointF& p, float size, float angle, float alpha, float life, const Color& typeColor,
           uint32_t seed, int i, float stretch = 1.f)
{
    const float k = cv.k();
    const Color base = matColor(m, typeColor);
    switch (m) {
    case Mat::Fire: {
        // língua de fogo em pé, balançando; o miolo quente embaixo
        float sway = std::sin(life * 9.f + i * 1.7f) * 0.25f;
        cv.flame(p, size * 0.9f, size * 1.7f, sway, flameColor(0.3f + life * 0.75f), alpha);
        if (life > 0.45f)
            cv.flame(PointF(p.x, p.y + size * 0.35f), size * 0.45f, size * 0.9f, sway, flameColor(1.f), alpha * (life - 0.45f) * 1.8f);
        break;
    }
    case Mat::Water_:
        cv.disc(p, size * 0.8f * stretch, size * 0.75f, stretch > 1.05f ? angle : 0.f, base, alpha * 0.9f);
        cv.glow(PointF(p.x - size * 0.25f, p.y - size * 0.3f), size * 0.4f, WHITE, alpha * 0.75f);
        break;
    case Mat::Ice:
        cv.disc(p, size * 0.35f, size * 1.2f * stretch, angle, base, alpha * 0.9f);
        cv.disc(p, size * 0.15f, size * 1.0f * stretch, angle, WHITE, alpha * 0.7f, true);
        break;
    case Mat::Electric: {
        float r = size * 1.4f;
        std::vector<PointF> pts;
        for (int s = 0; s < 4; ++s) {
            float a = angle + s * 1.9f + srnd(seed, i * 8 + s, 77) * 0.6f;
            float rr = r * (s % 2 ? 0.4f : 1.f);
            pts.emplace_back(p.x + std::cos(a) * rr, p.y + std::sin(a) * rr);
        }
        cv.polyline(pts, 3.f * k, typeColor, 0.5f * alpha);
        cv.polyline(pts, 1.2f * k, WHITE, alpha);
        cv.glow(p, size, typeColor, 0.5f * alpha);
        break;
    }
    case Mat::Grass:
        // folha: elipse verde girando, nervura escura e luz
        cv.disc(p, size * 1.3f, size * 0.5f, angle, base, alpha);
        cv.line(PointF(p.x - std::cos(angle) * size, p.y - std::sin(angle) * size),
                PointF(p.x + std::cos(angle) * size, p.y + std::sin(angle) * size), 0.8f * k, rgb(40, 95, 30), alpha * 0.8f, false);
        cv.disc(PointF(p.x - size * 0.2f, p.y - size * 0.2f), size * 0.6f, size * 0.2f, angle, rgb(170, 230, 120), alpha * 0.6f);
        break;
    case Mat::Bug:
        cv.glow(p, size * 1.2f, typeColor, alpha * 0.6f);
        cv.disc(p, size * 0.45f, size * 0.45f, 0.f, rgb(200, 240, 90), alpha, true);
        break;
    case Mat::Rock:
    case Mat::Ground:
        cv.disc(p, size * 1.1f, size * 0.8f, angle, base, alpha);
        cv.disc(PointF(p.x + size * 0.3f, p.y + size * 0.15f), size * 0.8f, size * 0.6f, angle + 1.1f, darker(base, 0.75f), alpha);
        cv.disc(PointF(p.x - size * 0.3f, p.y - size * 0.3f), size * 0.5f, size * 0.3f, angle, mix(base, WHITE, 0.35f), alpha * 0.75f);
        break;
    case Mat::Steel:
        cv.disc(p, size * 1.2f, size * 0.45f, angle, base, alpha);
        cv.disc(PointF(p.x - size * 0.2f, p.y - size * 0.15f), size * 0.7f, size * 0.15f, angle, WHITE, alpha * 0.8f);
        cv.glow(PointF(p.x + size * 0.5f, p.y - size * 0.3f), size * 0.6f, WHITE, alpha * 0.6f * std::fabs(std::sin(angle * 3.f)));
        break;
    case Mat::Poison:
        // bolha: corpo translúcido, contorno e brilho
        cv.disc(p, size, size, 0.f, base, alpha * 0.45f);
        cv.ring(p, size * 0.9f, 1.f * k, mix(base, WHITE, 0.3f), alpha * 0.8f, 1.f, 0.f, 0.f, false);
        cv.glow(PointF(p.x - size * 0.35f, p.y - size * 0.35f), size * 0.35f, WHITE, alpha * 0.8f);
        break;
    case Mat::Ghost:
    case Mat::Dark:
        cv.cloud(p, size * 1.5f, angle, i, base, alpha * 0.6f, false);
        cv.cloud(p, size * 1.1f, -angle, i + 1, typeColor, alpha * (m == Mat::Ghost ? 0.5f : 0.25f), true);
        break;
    case Mat::Psychic_:
    case Mat::Fairy: {
        cv.glow(p, size * 1.3f, typeColor, alpha * 0.6f);
        float r = size * 1.4f;
        cv.line(PointF(p.x - r, p.y), PointF(p.x + r, p.y), 1.2f * k, WHITE, alpha);
        cv.line(PointF(p.x, p.y - r), PointF(p.x, p.y + r), 1.2f * k, WHITE, alpha);
        break;
    }
    case Mat::Dragon:
        cv.cloud(p, size * 1.4f, angle, i, typeColor, alpha * 0.8f, true);
        cv.glow(p, size * 0.5f, mix(typeColor, WHITE, 0.6f), alpha);
        break;
    default: // normal, lutador, voador: poeira e brilho do impacto
        cv.cloud(p, size * 1.3f, angle, i, rgb(225, 220, 210), alpha * 0.5f, false);
        cv.glow(p, size * 0.6f, mix(typeColor, WHITE, 0.5f), alpha * 0.6f);
        break;
    }
}

// explosão de pedaços do material saindo de c: age (ms desde a explosão), speed em px/ms (k), up puxa para cima
void burst(FxCanvas& cv, Mat m, const Color& typeColor, const PointF& c, uint32_t seed, float age, int count, float life,
           float speed, float size, float up = 0.35f, float groundY = -1e9f)
{
    const float k = cv.k();
    const float g = matGravity(m, k);
    const bool heavy = isHeavy(m);
    const bool hasGround = groundY > -1e8f;
    for (int i = 0; i < count; ++i) {
        float myLife = life * (0.6f + 0.4f * rnd(seed, i, 81));
        float u = age / myLife;
        if (u < 0.f || u > 1.f) continue;
        float ang = rnd(seed, i, 82) * 2.f * PI;
        float vx = std::cos(ang), vy = std::sin(ang) * 0.7f - up;
        float v = speed * k * (0.35f + 0.65f * rnd(seed, i, 83));
        float sway = (m == Mat::Grass || m == Mat::Bug) ? std::sin(age * 0.012f + i) * 5.f * k * u : 0.f;
        // posição no tempo a (ms): as leves freiam no ar; as pesadas seguem, caem e quicam uma vez no chão
        float myGround = hasGround ? groundY + srnd(seed, i, 87) * 4.f * k : 0.f;
        auto at = [&](float a) {
            if (!heavy) {
                float travel = myLife * (1.f - (1.f - a / myLife) * (1.f - a / myLife));
                return PointF(c.x + vx * v * travel + sway, c.y + vy * v * travel + g * a * a);
            }
            PointF q(c.x + vx * v * a, c.y + vy * v * a + g * a * a);
            if (hasGround && q.y > myGround && g > 0.f) {
                // instante do choque: c.y + vy v t + g t² = chão
                float A = g, Bq = vy * v, Cq = c.y - myGround;
                float disc = Bq * Bq - 4.f * A * Cq;
                float tHit = disc > 0.f ? (-Bq + std::sqrt(disc)) / (2.f * A) : a;
                float vyHit = vy * v + 2.f * g * tHit;
                float rest = a - tHit;
                float vy2 = -vyHit * 0.3f, vx2 = vx * v * 0.45f;
                float y2 = vy2 * rest + g * rest * rest;
                return PointF(c.x + vx * v * tHit + vx2 * rest, std::min(myGround, myGround + y2));
            }
            return q;
        };
        PointF p = at(age);
        PointF prev = at(std::max(0.f, age - 14.f));
        float dx = p.x - prev.x, dy = p.y - prev.y;
        float spd = std::sqrt(dx * dx + dy * dy) / (14.f * k);
        float stretch = 1.f + std::min(1.8f, spd * 6.f);
        float velAngle = std::atan2(dy, dx);
        float s = size * k * (0.6f + 0.6f * rnd(seed, i, 84)) * (isRising(m) ? 1.f + u : 1.f);
        float spin = rnd(seed, i, 85) * 6.f + age * 0.01f * srnd(seed, i, 86);
        float alpha = 1.f - easeIn(u);
        // sombra no chão das pesadas (mais forte quanto mais perto do chão)
        if (hasGround && heavy) {
            float height = std::max(0.f, myGround - p.y);
            float sh = clamp01(1.f - height / (30.f * k));
            cv.shade(PointF(p.x, myGround + 1.5f * k), s * (0.6f + 0.6f * sh), s * 0.3f, rgb(0, 0, 0), 0.35f * sh * alpha);
        }
        // gota, cristal e lasca de aço apontam para onde vão e se esticam com a velocidade; pedra e folha giram
        bool aligned = m == Mat::Water_ || m == Mat::Ice || m == Mat::Steel;
        float pieceAngle = aligned ? (m == Mat::Water_ || m == Mat::Steel ? velAngle : velAngle + PI * 0.5f) : spin;
        piece(cv, m, p, s, pieceAngle, alpha, 1.f - u, typeColor, seed, i, aligned ? stretch : 1.f);
    }
}

// marca que o material deixa no chão (queimado, molhado, gelo, poeira, poça de veneno)
void groundMark(FxCanvas& cv, Mat m, const PointF& c, float r, float alpha, uint32_t seed)
{
    switch (m) {
    case Mat::Fire: case Mat::Electric: case Mat::Dragon: scorch(cv, c, r, alpha, seed); break;
    case Mat::Water_: cv.shade(c, r, r * 0.55f, rgb(15, 30, 55), 0.35f * alpha); break;
    case Mat::Ice: cv.shade(c, r, r * 0.55f, rgb(210, 240, 255), 0.45f * alpha); break;
    case Mat::Poison: cv.shade(c, r, r * 0.55f, rgb(80, 30, 100), 0.4f * alpha); break;
    case Mat::Ghost: case Mat::Dark: cv.shade(c, r, r * 0.55f, rgb(10, 5, 15), 0.35f * alpha); break;
    case Mat::Rock: case Mat::Ground: case Mat::Fighting: case Mat::Normal:
        cv.shade(c, r, r * 0.55f, rgb(60, 50, 40), 0.25f * alpha); break;
    default: break;
    }
}

// ---------------------------------------------------------------- golpes corpo a corpo

// impacto (soco, investida, cabeçada): clarão, onda de choque, linhas de velocidade e pedaços do material
void drawImpact(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B)
{
    const float k = cv.k();
    const float v = clamp01(t / 380.f);
    const bool heavy = fx.material == Mat::Fighting || fx.material == Mat::Rock || fx.material == Mat::Ground;
    groundMark(cv, fx.material, PointF(B.x, B.y + 9.f * k), 12.f * k, clamp01(t / 80.f) * clamp01((fx.duration - t) / 200.f), fx.seed);
    if (t < 90.f) {
        cv.glow(B, 30.f * k, mix(fx.color, WHITE, 0.5f), 0.7f * (1.f - t / 90.f));
        cv.glow(B, 12.f * k, WHITE, 1.f - t / 90.f);
    }
    // linhas de velocidade saindo do ponto do golpe
    for (int i = 0; i < 7; ++i) {
        float ang = (i + rnd(fx.seed, i, 1) * 0.5f) / 7.f * 2.f * PI;
        float r0 = (6.f + 16.f * easeOut(v)) * k, r1 = r0 + (8.f + 6.f * rnd(fx.seed, i, 2)) * k * (1.f - v);
        cv.line(PointF(B.x + std::cos(ang) * r0, B.y + std::sin(ang) * r0), PointF(B.x + std::cos(ang) * r1, B.y + std::sin(ang) * r1),
                2.f * k, WHITE, 0.9f * (1.f - v));
    }
    cv.ring(B, (6.f + (heavy ? 30.f : 20.f) * easeOut(v)) * k, 3.f * k * (1.f - v) + k, mix(fx.color, WHITE, 0.5f), 0.8f * (1.f - v), 0.7f);
    burst(cv, fx.material, fx.color, B, fx.seed, t, heavy ? 14 : 10, 520.f, 0.09f, 3.f, 0.45f, B.y + 16.f * k);
    cv.light(B, fx.color, (int)(5 * (1.f - v)));
}

// garra/corte: três riscos curvos cruzando o alvo rápido, com rastro e faíscas
void drawSlash(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B)
{
    const float k = cv.k();
    const float ang = -0.8f + srnd(fx.seed, 0, 1) * 0.4f;
    const PointF dir(std::cos(ang), std::sin(ang)), n(-dir.y, dir.x);
    for (int s = 0; s < 3; ++s) {
        float start = s * 35.f;
        float draw = clamp01((t - start) / 90.f);
        float fade = clamp01(1.f - (t - start - 120.f) / 220.f);
        if (draw <= 0.f || fade <= 0.f) continue;
        float off = (s - 1) * 7.f * k;
        std::vector<PointF> pts;
        const int seg = 10;
        for (int i = 0; i <= seg; ++i) {
            float u = draw * i / seg;
            float along = (u - 0.5f) * 34.f * k;
            float curve = std::sin(u * PI) * 5.f * k;
            pts.emplace_back(B.x + dir.x * along + n.x * (off + curve), B.y + dir.y * along + n.y * (off + curve));
        }
        cv.polyline(pts, 8.f * k * fade, fx.color, 0.45f * fade);
        cv.polyline(pts, 2.4f * k * fade, WHITE, fade);
    }
    if (t > 60.f) {
        cv.sparks(B, fx.seed, 10, t - 60.f, 300.f, 0.15f, mix(fx.color, WHITE, 0.5f), 0.3f);
        burst(cv, fx.material, fx.color, B, fx.seed + 9, t - 60.f, 6, 420.f, 0.07f, 2.5f, 0.35f, B.y + 16.f * k);
    }
    cv.light(B, fx.color, (int)(4 * clamp01(1.f - t / 400.f)));
}

// mordida: arcada de cima e de baixo com dentes fechando no alvo, depois o impacto
void drawBite(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B)
{
    const float k = cv.k();
    float close = easeIn(t / 150.f);
    float fade = clamp01(1.f - (t - 220.f) / 200.f);
    if (fade > 0.f) {
        for (int jaw = 0; jaw < 2; ++jaw) {
            // jaw 0 = de cima (curva para baixo), 1 = de baixo (curva para cima)
            float sign = jaw == 0 ? -1.f : 1.f;
            float gap = (16.f - 13.f * close) * k * sign;
            std::vector<PointF> arc;
            for (int i = 0; i <= 10; ++i) {
                float a = PI * (0.15f + 0.7f * i / 10.f);
                arc.emplace_back(B.x - std::cos(a) * 16.f * k, B.y + gap + sign * std::sin(a) * 9.f * k);
            }
            cv.polyline(arc, 7.f * k, fx.color, 0.4f * fade);
            cv.polyline(arc, 2.f * k, WHITE, 0.9f * fade);
            // dentes apontando para a outra arcada
            for (int i = 2; i <= 8; i += 2) {
                const PointF& p = arc[i];
                cv.disc(PointF(p.x, p.y - sign * 3.f * k), 1.4f * k, 3.5f * k, 0.f, WHITE, 0.95f * fade);
            }
        }
    }
    if (t > 150.f) {
        float a = t - 150.f;
        if (a < 90.f) cv.glow(B, 24.f * k, mix(fx.color, WHITE, 0.5f), 0.7f * (1.f - a / 90.f));
        burst(cv, fx.material, fx.color, B, fx.seed, a, 10, 450.f, 0.08f, 2.8f, 0.35f, B.y + 16.f * k);
    }
    cv.light(B, fx.color, (int)(4 * fade));
}

// ---------------------------------------------------------------- golpes à distância

// projétil: o pedaço do material voa até o alvo (rastro do material) e estoura nele; size = raio do estouro
void drawProjectile(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float S)
{
    const float k = cv.k();
    const float travel = (float)std::max(1, fx.travel);
    PointF d(B.x - A.x, B.y - A.y);
    float L = length(d);
    float arc = isHeavy(fx.material) ? std::min(L * 0.25f, 22.f * k) : std::min(L * 0.08f, 8.f * k);
    float angle = std::atan2(d.y, d.x);
    auto at = [&](float u) {
        PointF p = lerp(A, B, u);
        p.y -= std::sin(u * PI) * arc;
        return p;
    };
    const float big = 1.f + 0.35f * std::max(0, fx.size - 1);

    if (t < travel) {
        float u = t / travel;
        PointF p = at(u);
        // fumaça (fogo) e poeira (pedra) que ficam no ar atrás do projétil
        for (int j = 2; j <= 10; j += 2) {
            float tj = t - j * 18.f;
            if (tj < 0.f) break;
            float f = 1.f - j / 11.f;
            PointF q = at(tj / travel);
            if (fx.material == Mat::Fire)
                cv.cloud(PointF(q.x, q.y - (1.f - f) * 5.f * k), (4.f + 6.f * (1.f - f)) * k, j + t * 0.01f, j, rgb(55, 50, 48), 0.3f * f, false);
            else if (fx.material == Mat::Rock || fx.material == Mat::Ground)
                cv.cloud(q, (3.f + 5.f * (1.f - f)) * k, j * 0.7f, j, rgb(170, 155, 135), 0.3f * f, false);
        }
        // cauda de cometa pelo arco do voo: fogo em degradê de temperatura; água e gelo claros; pedra, aço e folha só
        // um risco de ar fino; energia na cor do tipo
        {
            auto path = trailPath([&](float a) { return at(a / travel); }, t, 14.f, 12);
            const float w = 16.f * k * big;
            switch (fx.material) {
            case Mat::Fire: comet(cv, path, w * 1.2f, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 1.f); break;
            case Mat::Water_: comet(cv, path, w * 0.8f, rgb(60, 140, 230), rgb(150, 210, 255), WHITE, 0.8f); break;
            case Mat::Ice: comet(cv, path, w * 0.7f, rgb(150, 220, 250), rgb(210, 245, 255), WHITE, 0.8f); break;
            case Mat::Rock: case Mat::Ground: case Mat::Steel: case Mat::Grass: case Mat::Bug:
                cv.taper(path, w * 0.45f, w * 0.05f, WHITE, 0.3f);
                break;
            case Mat::Ghost: case Mat::Dark: case Mat::Poison:
                comet(cv, path, w, fx.color, matColor(fx.material, fx.color), mix(fx.color, WHITE, 0.3f), 0.8f);
                break;
            default: comet(cv, path, w, fx.color, mix(fx.color, WHITE, 0.35f), mix(fx.color, WHITE, 0.75f), 1.f); break;
            }
        }
        // sombra no chão embaixo do voo (o chão é a reta entre os pés) e luz que o projétil joga nele
        PointF floorP = lerp(A, B, u);
        floorP.y += S * 0.55f;
        float lift = std::sin(u * PI) * arc;
        cv.shade(floorP, 6.f * k * big * (1.f - lift / (40.f * k)), 2.6f * k * big, rgb(0, 0, 0), 0.3f);
        if (!isHeavy(fx.material) && fx.material != Mat::Grass)
            cv.groundLight(floorP, 18.f * k * big, fx.color, 0.25f);
        // ponta: gelo e aço apontam para onde voam, o resto gira
        float spin = (fx.material == Mat::Ice || fx.material == Mat::Steel) ? angle + PI * 0.5f : t * 0.015f;
        cv.glow(p, 16.f * k * big, fx.color, 0.5f);
        piece(cv, fx.material, p, 7.f * k * big, spin, 1.f, 1.f, fx.color, fx.seed, 0);
        cv.light(p, fx.color, 3);
        return;
    }

    float age = t - travel;
    float v = clamp01(age / 400.f);
    groundMark(cv, fx.material, PointF(B.x, B.y + 9.f * k), 11.f * k * big, clamp01(age / 80.f) * clamp01((fx.duration - t) / 250.f), fx.seed);
    if (age < 80.f) cv.glow(B, 22.f * k * big, mix(fx.color, WHITE, 0.4f), 0.7f * (1.f - age / 80.f));
    cv.ring(B, (5.f + 18.f * big * easeOut(v)) * k, 2.5f * k * (1.f - v) + 0.8f * k, mix(fx.color, WHITE, 0.5f), 0.7f * (1.f - v), 0.7f);
    burst(cv, fx.material, fx.color, B, fx.seed, age, (int)(10 * big), 520.f, 0.08f * big, 3.f * big, 0.4f, B.y + S * 0.55f);
    cv.light(B, fx.color, (int)(5 * (1.f - v)));
}

// queda d'água (Waterfall e chuva de água): um jorro caindo do céu em cima do alvo, com espuma e névoa; chuva fina em
// volta (riscos inclinados); respingo em coroa onde cada gota bate; ondinhas e poças escurecendo o chão
void drawWaterRain(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S)
{
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.5f) * S;
    const PointF ground(C.x, C.y + S * 0.3f);
    const Color water = rgb(70, 150, 230);
    const Color light = rgb(190, 230, 255);
    const float slant = 0.18f; // vento: a chuva cai um pouco inclinada
    const float rainEnd = fx.duration - 500.f;
    float env = clamp01(t / 200.f) * clamp01((rainEnd - t) / 300.f);
    float wet = clamp01(t / 500.f) * clamp01((fx.duration - t) / 450.f);

    // céu fechado: a área escurece um pouco durante a chuva; chão molhado e poças crescendo
    cv.shade(ground, R * 1.6f, R * 1.1f, rgb(10, 20, 35), 0.22f * env);
    cv.shade(ground, R * 1.05f, R * 0.55f, rgb(20, 40, 70), 0.28f * wet);
    for (int i = 0; i < 6; ++i) {
        float ang = rnd(fx.seed, i, 60) * 2.f * PI;
        float dist = std::sqrt(rnd(fx.seed, i, 61)) * R * 0.8f;
        PointF pp(ground.x + std::cos(ang) * dist, ground.y + std::sin(ang) * dist * 0.6f);
        float grow = clamp01((t - 150.f - rnd(fx.seed, i, 62) * 400.f) / 600.f) * wet;
        float r = (6.f + 8.f * rnd(fx.seed, i, 63)) * k * grow;
        cv.shade(pp, r, r * 0.45f, rgb(25, 55, 95), 0.45f * grow);
        cv.disc(PointF(pp.x - r * 0.3f, pp.y - r * 0.12f), r * 0.45f, r * 0.08f, 0.f, rgb(200, 230, 255), 0.35f * grow);
    }

    // chuva fina em volta: riscos caindo rápido e respingos em coroa no chão
    const int drops = 70 + 20 * std::max(1, fx.size);
    for (int i = 0; i < drops; ++i) {
        float birth = rnd(fx.seed, i, 1) * (rainEnd - 250.f);
        float age = t - birth;
        if (age < 0.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float dist = std::sqrt(rnd(fx.seed, i, 3)) * R * 1.1f;
        PointF hit(ground.x + std::cos(ang) * dist, ground.y + std::sin(ang) * dist * 0.6f);
        const float fall = 200.f;
        if (age < fall) {
            float f = age / fall;
            float h = (1.f - f) * S * 4.f;
            PointF p(hit.x + h * slant, hit.y - h);
            PointF tail(p.x + 20.f * k * slant, p.y - 20.f * k);
            cv.line(tail, p, 1.7f * k, rgb(215, 235, 255), 0.7f, false);
            continue;
        }
        float a = age - fall;
        if (a > 260.f) continue;
        float v = a / 260.f;
        // coroa: anel achatado abrindo e gotinhas subindo
        cv.ring(hit, (1.f + 5.f * easeOut(v)) * k, 0.9f * k, light, 0.6f * (1.f - v), 0.4f, 0.f, 0.f, false);
        for (int j = 0; j < 3; ++j) {
            float da = (j - 1) * 0.8f + srnd(fx.seed, i * 3 + j, 4) * 0.3f;
            float hop = bump(v) * (4.f + 3.f * rnd(fx.seed, i * 3 + j, 5)) * k;
            PointF d(hit.x + std::sin(da) * 6.f * k * v, hit.y - hop);
            cv.disc(d, 0.8f * k, 1.f * k, 0.f, light, 0.8f * (1.f - v));
        }
    }

    // o jorro: coluna de água caindo do céu no alvo, com faixas de espuma correndo para baixo
    if (env > 0.f) {
        const float top = ground.y - S * 5.f;
        const float w = 24.f * k * std::max(1.f, fx.size * 0.7f);
        PointF topP(ground.x + S * 5.f * slant, top);
        // corpo do jorro: massa de água descendo (pedaços de nuvem azul e espuma) com a borda irregular
        cv.line(topP, PointF(ground.x, ground.y - 4.f * k), w * 0.9f, water, 0.45f * env, false);
        for (int j = 0; j < 36; ++j) {
            float ph = std::fmod(rnd(fx.seed, j, 24) + t / 320.f, 1.f);
            float wob = std::sin(ph * 9.f + j + t * 0.01f) * w * 0.22f;
            PointF q(topP.x + (ground.x - topP.x) * ph + wob, top + (ground.y - 4.f * k - top) * ph);
            float r = w * (0.35f + 0.25f * rnd(fx.seed, j, 25)) * (0.8f + 0.4f * ph);
            Color c = mix(water, light, rnd(fx.seed, j, 26) * 0.8f);
            cv.cloud(q, r, j + ph * 2.f, j, c, 0.55f * env, false);
            if (j % 3 == 0)
                cv.cloud(PointF(q.x + wob * 0.5f, q.y), r * 0.5f, j * 1.7f, j + 1, WHITE, 0.45f * env, false);
        }
        for (int j = 0; j < 10; ++j) {
            float ph = std::fmod(rnd(fx.seed, j, 20) + t / 260.f, 1.f);
            float side = srnd(fx.seed, j, 21) * w * 0.35f;
            PointF a(ground.x + S * 5.f * slant * (1.f - ph) + side, top + (ground.y - top) * ph);
            PointF b(a.x - 18.f * k * slant, a.y + 18.f * k);
            cv.line(a, b, 2.f * k, WHITE, 0.6f * env, false);
        }
        // impacto do jorro: espuma, coroa grande e névoa subindo
        for (int j = 0; j < 8; ++j) {
            float u = std::fmod(t / 420.f + j / 8.f, 1.f);
            float ang = j / 8.f * 2.f * PI + rnd(fx.seed, j, 22);
            PointF p(ground.x + std::cos(ang) * (4.f + 18.f * u) * k, ground.y - 2.f * k - bump(u) * 10.f * k + std::sin(ang) * 4.f * k);
            cv.cloud(p, (5.f + 8.f * u) * k, ang + u, j, WHITE, 0.45f * (1.f - u) * env, false);
        }
        for (int j = 0; j < 6; ++j) {
            float u = std::fmod(t / 700.f + j / 6.f, 1.f);
            PointF p(ground.x + srnd(fx.seed, j, 23) * 14.f * k + u * 6.f * k, ground.y - u * 26.f * k);
            cv.cloud(p, (8.f + 14.f * u) * k, j + u, j, light, 0.3f * bump(u) * env, false);
        }
        cv.ring(ground, (10.f + 4.f * std::sin(t * 0.03f)) * k, 3.f * k, WHITE, 0.55f * env, 0.4f, 0.12f, t * 0.02f, false);
        burst(cv, Mat::Water_, fx.color, PointF(ground.x, ground.y - 3.f * k), fx.seed + (uint32_t)(t / 180.f) * 7u,
              std::fmod(t, 180.f), 6, 420.f, 0.09f, 2.f, 0.8f, ground.y + 2.f * k);
    }
}

// chuva: pedaços do material caindo do céu em volta do alvo (granizo, pedras, meteoros, folhas, raios...); size = raio
void drawRain(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S)
{
    if (fx.material == Mat::Water_)
        return drawWaterRain(cv, fx, t, C, S);
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.5f) * S;
    const int count = 10 + 6 * std::max(1, fx.size);
    const float fall = fx.material == Mat::Grass ? 500.f : 260.f;
    for (int i = 0; i < count; ++i) {
        float birth = rnd(fx.seed, i, 1) * 650.f;
        float age = t - birth;
        if (age < -150.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        float dist = std::sqrt(rnd(fx.seed, i, 3)) * R;
        PointF ground(C.x + std::cos(ang) * dist, C.y + std::sin(ang) * dist * 0.7f + S * 0.25f);
        PointF sky(ground.x + S * 1.2f, ground.y - S * 4.5f);
        if (age < fall) {
            // sombra crescendo onde vai cair
            float u = clamp01((age + 150.f) / (fall + 150.f));
            if (fx.material != Mat::Electric)
                cv.shade(ground, 5.f * k * u, 2.5f * k * u, rgb(0, 0, 0), 0.3f * u);
            if (age < 0.f) continue;
            float f = age / fall;
            if (fx.material == Mat::Electric) {
                if (f > 0.6f)
                    drawLightning(cv, jagged(PointF(ground.x + S * 0.3f, ground.y - S * 4.f), ground,
                                             fx.seed + i * 31u + (uint32_t)(t / 45.f), 5.f * k, 8), fx.color, 1.f, 0.6f);
                continue;
            }
            PointF p = lerp(sky, ground, easeIn(f));
            PointF prev = lerp(sky, ground, easeIn(std::max(0.f, f - 0.15f)));
            if (fx.material == Mat::Fire)
                cv.line(prev, p, 6.f * k, rgb(255, 120, 30), 0.5f);
            else if (fx.material != Mat::Grass)
                cv.line(prev, p, 2.5f * k, mix(fx.color, WHITE, 0.5f), 0.35f);
            float spin = fx.material == Mat::Ice ? std::atan2(ground.y - sky.y, ground.x - sky.x) + PI * 0.5f : age * 0.02f;
            piece(cv, fx.material, p, 4.f * k, spin, 1.f, 1.f, fx.color, fx.seed, i);
        } else {
            float a = age - fall;
            if (a > 600.f) continue;
            groundMark(cv, fx.material, ground, 6.f * k, clamp01(1.f - a / 600.f), fx.seed + i);
            if (a < 70.f) cv.glow(ground, 10.f * k, mix(fx.color, WHITE, 0.4f), 0.6f * (1.f - a / 70.f));
            burst(cv, fx.material, fx.color, ground, fx.seed + i * 17u, a, 4, 380.f, 0.06f, 2.f, 0.6f);
        }
    }
    cv.light(C, fx.color, (int)(5 * clamp01(1.f - (t - 700.f) / 400.f)));
}

// explosão em volta da criatura (círculo): onda do material até o raio, anel de choque e clarão; size = raio
void drawNova(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S)
{
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.5f) * S;
    float v = clamp01(t / 550.f);
    PointF ground(C.x, C.y + S * 0.25f);
    groundMark(cv, fx.material, ground, R * 0.6f, clamp01(t / 150.f) * clamp01((fx.duration - t) / 300.f), fx.seed);
    if (t < 100.f) cv.glow(C, R * 0.8f, mix(fx.color, WHITE, 0.4f), 0.45f * (1.f - t / 100.f));

    if (fx.material == Mat::Electric) {
        // raios saindo em todas as direções
        float env = clamp01(1.f - (t - 300.f) / 200.f);
        int frame = (int)(t / 50.f);
        for (int i = 0; i < 6; ++i) {
            float ang = (i + rnd(fx.seed, i, 1)) / 6.f * 2.f * PI;
            PointF end(C.x + std::cos(ang) * R * 0.9f, C.y + std::sin(ang) * R * 0.65f);
            if (env > 0.f && (frame + i) % 3 != 0)
                drawLightning(cv, jagged(C, end, fx.seed + i * 53u + frame * 7919u, R * 0.06f, 8), fx.color, env, 0.6f);
        }
    }
    // pedaços do material na frente da onda
    int n = 18 + 6 * std::max(1, fx.size);
    for (int i = 0; i < n; ++i) {
        float delay = rnd(fx.seed, i, 3) * 120.f;
        float u = clamp01((t - delay) / 550.f);
        if (u <= 0.f || u >= 1.f) continue;
        float ang = (i + rnd(fx.seed, i, 4) * 0.8f) / n * 2.f * PI;
        float r = R * (0.15f + 0.85f * easeOut(u)) * (0.85f + 0.25f * rnd(fx.seed, i, 5));
        PointF p(C.x + std::cos(ang) * r, C.y + std::sin(ang) * r * 0.65f);
        if (isHeavy(fx.material)) p.y -= bump(u) * 10.f * k;
        if (isRising(fx.material)) p.y -= u * 10.f * k;
        piece(cv, fx.material, p, (3.f + 2.f * rnd(fx.seed, i, 6)) * k * (isRising(fx.material) ? 1.f + u : 1.f),
              ang + u * 3.f, 1.f - easeIn(u), 1.f - u, fx.color, fx.seed, i);
    }
    cv.ring(C, R * easeOut(v), 6.f * k * (1.f - v) + 1.5f * k, fx.color, 0.6f * (1.f - v), 0.65f);
    cv.ring(C, R * easeOut(v), 2.f * k, WHITE, 0.6f * (1.f - v), 0.65f);
    cv.light(C, fx.color, (int)(7 * (1.f - v)));
}

// floco de neve: três traços cruzados a 60° com pontinhas, brilho no meio
void snowflake(FxCanvas& cv, const PointF& p, float r, float rot, float alpha)
{
    const float k = cv.k();
    for (int a = 0; a < 3; ++a) {
        float ang = rot + a * PI / 3.f;
        PointF d(std::cos(ang) * r, std::sin(ang) * r);
        cv.line(PointF(p.x - d.x, p.y - d.y), PointF(p.x + d.x, p.y + d.y), 0.9f * k, WHITE, alpha);
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            PointF tip(p.x + d.x * 0.6f * sgn, p.y + d.y * 0.6f * sgn);
            float ba = ang + 0.6f;
            PointF b(std::cos(ba) * r * 0.3f, std::sin(ba) * r * 0.3f);
            cv.line(tip, PointF(tip.x + b.x * sgn, tip.y + b.y * sgn), 0.6f * k, WHITE, alpha * 0.8f);
        }
    }
    cv.glow(p, r * 0.7f, rgb(190, 235, 255), alpha * 0.6f);
}

// sopro em cone (onda): o material escoa da criatura para a frente, abrindo e se enrolando. Camadas: volume (névoa,
// gás, poeira), linhas de vento curvas, partículas levadas pelo fluxo e a marca no chão (geada, névoa de veneno, poeira)
void drawGust(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float emitEnd = 600.f;
    const float spread = (fx.size >= 2 ? 0.42f : 0.14f) * L;
    const Mat m = fx.material;
    const bool ice = m == Mat::Ice;
    const bool windy = m == Mat::Flying || m == Mat::Normal || m == Mat::Fighting;
    const bool gas = m == Mat::Poison || m == Mat::Ghost || m == Mat::Dark;
    float emit = t < emitEnd ? 1.f : clamp01(1.f - (t - emitEnd) / 250.f);

    // posição no fluxo: u = 0 na boca e 1 no fim; lane -1..1 = lado do cone; a turbulência enrola o caminho
    auto flow = [&](float u, float lane, float phase) {
        float lateral = lane * spread * (0.15f + 0.85f * u) + std::sin(u * 7.f + phase + t * 0.004f) * 4.f * k * u;
        float along = L * u;
        float lift = windy ? 0.f : u * u * 4.f * k;
        return PointF(A.x + dir.x * along + perp.x * lateral, A.y + dir.y * along + perp.y * lateral - lift);
    };

    // chão: geada se espalhando pelo cone (gelo), névoa roxa (veneno), poeira (terra/vento)
    float floorEnv = clamp01((t - 80.f) / 400.f) * clamp01((fx.duration - t) / 400.f);
    if (ice || m == Mat::Poison || m == Mat::Ground) {
        for (int i = 0; i < 7; ++i) {
            float u = (i + 0.5f) / 7.f;
            float reach = clamp01((t - u * 250.f) / 250.f);
            PointF g = flow(u, srnd(fx.seed, i, 70) * 0.5f, i);
            g.y += 12.f * k;
            float r = (7.f + spread / k * 0.35f * u) * k * reach;
            Color c = ice ? rgb(215, 242, 255) : (m == Mat::Poison ? rgb(110, 50, 130) : rgb(150, 125, 95));
            cv.shade(g, r, r * 0.45f, c, (ice ? 0.55f : 0.25f) * floorEnv * reach);
        }
        if (ice) {
            // cristais brotando no fim do sopro
            for (int i = 0; i < 6; ++i) {
                float grow = easeOut((t - 250.f - i * 40.f) / 220.f) * floorEnv;
                if (grow <= 0.f) continue;
                PointF base = flow(0.75f + 0.25f * rnd(fx.seed, i, 71), srnd(fx.seed, i, 72), i);
                base.y += 12.f * k;
                float h = (5.f + 6.f * rnd(fx.seed, i, 73)) * k * grow;
                float lean = srnd(fx.seed, i, 74) * 0.5f;
                PointF mid(base.x + std::sin(lean) * h * 0.5f, base.y - h * 0.5f);
                cv.disc(mid, 1.8f * k * grow, h * 0.5f, lean, rgb(160, 220, 245), 0.85f);
                cv.disc(PointF(mid.x - 0.5f * k, mid.y), 0.7f * k * grow, h * 0.45f, lean, WHITE, 0.6f, true);
            }
        }
    }

    // volume: nuvens grandes escoando e abrindo pelo cone
    const int puffs = ice || windy ? 40 : 28;
    for (int i = 0; i < puffs; ++i) {
        float birth = (float)i / puffs * emitEnd + rnd(fx.seed, i, 1) * 30.f;
        float life = 520.f + rnd(fx.seed, i, 2) * 200.f;
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float pu = 1.f - std::pow(1.f - u, 1.5f);
        PointF p = flow(pu, srnd(fx.seed, i, 3), rnd(fx.seed, i, 4) * 6.f);
        float r = (8.f + 20.f * pu) * k;
        float a = bump(std::min(1.f, u * 1.4f)) * (1.f - u * 0.4f);
        float ang = rnd(fx.seed, i, 5) * 6.f + u * 2.5f;
        if (ice) {
            cv.cloud(p, r, ang, i, rgb(225, 245, 255), 0.55f * a, false);
            cv.cloud(p, r * 0.7f, -ang, i + 1, rgb(150, 210, 255), 0.18f * a, true);
        } else if (windy) cv.cloud(p, r, ang, i, WHITE, 0.26f * a, false);
        else if (m == Mat::Poison) cv.cloud(p, r, ang, i, mix(rgb(130, 60, 160), rgb(120, 160, 70), rnd(fx.seed, i, 6) * 0.6f), 0.42f * a, false);
        else if (gas) cv.cloud(p, r, ang, i, matColor(m, fx.color), 0.5f * a, false);
        else if (m == Mat::Ground || m == Mat::Rock) cv.cloud(p, r, ang, i, rgb(175, 150, 115), 0.4f * a, false);
        else if (m == Mat::Grass) continue;
        else cv.cloud(p, r * 0.9f, ang, i, fx.color, 0.35f * a, true); // energia: brilho na cor do tipo
    }

    // linhas de vento: riscos curvos afunilados correndo pelo fluxo
    const int streaks = windy || ice ? 34 : (gas ? 8 : 14);
    for (int i = 0; i < streaks; ++i) {
        float birth = (float)i / streaks * emitEnd;
        float u = (t - birth) / 380.f;
        if (u < 0.f || u > 1.f) continue;
        float lane = srnd(fx.seed, i, 10);
        float phase = rnd(fx.seed, i, 11) * 6.f;
        std::vector<PointF> pts;
        for (int j = 0; j <= 12; ++j) {
            float uj = u - j * 0.03f;
            if (uj < 0.f) break;
            pts.push_back(flow(uj, lane, phase));
        }
        Color c = ice ? rgb(220, 245, 255) : (windy ? WHITE : mix(fx.color, WHITE, 0.4f));
        cv.taper(pts, 3.4f * k, 0.3f * k, c, 0.9f * bump(u), !windy && !ice);
    }

    // partículas levadas pelo vento
    const int count = ice ? 70 : 46;
    for (int i = 0; i < count; ++i) {
        float birth = (float)i / count * emitEnd + rnd(fx.seed, i, 20) * 25.f;
        float life = 380.f + rnd(fx.seed, i, 21) * 200.f;
        float u = (t - birth) / life;
        if (u < 0.f || u > 1.f) continue;
        float pu = 1.f - std::pow(1.f - u, 1.3f);
        float lane = srnd(fx.seed, i, 22);
        float phase = rnd(fx.seed, i, 23) * 6.f;
        PointF p = flow(pu, lane, phase);
        PointF prev = flow(std::max(0.f, pu - 0.04f), lane, phase);
        float velAngle = std::atan2(p.y - prev.y, p.x - prev.x);
        float a = std::min(1.f, u * 5.f) * (1.f - easeIn(u));
        float spin = rnd(fx.seed, i, 24) * 6.f + t * 0.006f * srnd(fx.seed, i, 25);
        if (ice) {
            if (i % 3 == 0) {
                // cristal fino esticado na direção do vento
                cv.disc(p, 0.9f * k, 5.f * k, velAngle + PI * 0.5f, rgb(180, 230, 250), 0.9f * a);
                cv.disc(p, 0.4f * k, 4.2f * k, velAngle + PI * 0.5f, WHITE, 0.8f * a, true);
            } else {
                snowflake(cv, p, (2.4f + 2.2f * rnd(fx.seed, i, 26)) * k, spin, a);
            }
        } else if (windy) {
            cv.cloud(p, (1.5f + 2.f * pu) * k, spin, i, rgb(215, 205, 190), 0.5f * a, false);
        } else {
            piece(cv, m, p, (2.f + 2.5f * pu) * k * (gas ? 1.4f : 1.f), m == Mat::Grass ? spin : velAngle, a, 1.f - u, fx.color,
                  fx.seed, i, 1.5f);
        }
    }

    // boca: rajada saindo
    cv.glow(A + dir * (5.f * k), 10.f * k, ice ? rgb(200, 240, 255) : mix(fx.color, WHITE, 0.4f), 0.45f * emit);
    if (!windy)
        cv.light(lerp(A, B, 0.5f), ice ? rgb(180, 230, 255) : fx.color, (int)(4 * emit));
}

// ---------------------------------------------------------------- golpes de status

// aura (buff): anel no chão pulsando, partículas do tipo subindo e um brilho em volta da criatura
// heal (cura): o mesmo em verde, com cruzinhas subindo
void drawAura(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S, bool heal)
{
    const float k = cv.k();
    const Color color = heal ? rgb(110, 255, 140) : fx.color;
    float env = clamp01(t / 120.f) * clamp01((fx.duration - t) / 300.f);
    PointF ground(C.x, C.y + S * 0.3f);
    float grow = clamp01(t / 500.f);
    cv.ring(ground, (14.f + 2.f * std::sin(t * 0.02f)) * k, 3.f * k, color, 0.6f * env, 0.4f);
    cv.ring(ground, 14.f * k * (1.f + grow), 1.5f * k, WHITE, 0.6f * (1.f - grow), 0.4f);
    cv.glow(C, 22.f * k, color, 0.3f * env);
    for (int i = 0; i < 18; ++i) {
        float birth = rnd(fx.seed, i, 1) * (fx.duration - 500.f);
        float u = (t - birth) / 500.f;
        if (u < 0.f || u > 1.f) continue;
        float ang = rnd(fx.seed, i, 2) * 2.f * PI;
        PointF p(ground.x + std::cos(ang) * 12.f * k, ground.y + std::sin(ang) * 5.f * k - u * 30.f * k);
        float a = bump(u) * env;
        if (heal && i % 3 == 0) {
            float r = 3.f * k;
            cv.line(PointF(p.x - r, p.y), PointF(p.x + r, p.y), 1.8f * k, color, a);
            cv.line(PointF(p.x, p.y - r), PointF(p.x, p.y + r), 1.8f * k, color, a);
            cv.glow(p, 1.5f * k, WHITE, a);
        } else {
            cv.glow(p, 3.f * k, color, a * 0.8f);
            cv.glow(p, 1.2f * k, WHITE, a);
        }
    }
    cv.light(C, color, (int)(4 * env));
}

// ---------------------------------------------------------------- dano por tempo e acertos

// tique de condição no corpo da criatura: queimadura = chamas lambendo o corpo com fumaça e brasas; veneno = bolhas
// subindo e gotas escorrendo; gelo = cristais e névoa; elétrico = faíscas em volta; o resto = pedaços do material
void drawStatus(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float half)
{
    // C = centro do corpo, half = meia altura do corpo (o FX cobre a criatura do tamanho dela)
    const float k = cv.k();
    const float feet = C.y + half;
    const float wide = half * 0.75f;
    const float env = clamp01(t / 80.f) * clamp01((fx.duration - t) / 250.f);
    switch (fx.material) {
    case Mat::Fire: {
        cv.groundLight(PointF(C.x, feet), wide * 2.2f, rgb(255, 120, 30), 0.35f * env);
        // fumaça atrás
        for (int i = 0; i < 6; ++i) {
            float u = (t - rnd(fx.seed, i, 1) * 250.f) / 700.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 2) * wide * 0.6f + srnd(fx.seed, i, 10) * 6.f * k * u, C.y - half * 0.4f - u * half * 1.4f);
            cv.cloud(p, (5.f + 9.f * u) * k, rnd(fx.seed, i, 3) * 6.f + u, i, rgb(45, 40, 38), 0.38f * bump(u), false);
        }
        // línguas de fogo subindo pelo corpo, do pé à cabeça
        for (int i = 0; i < 16; ++i) {
            float u = (t - rnd(fx.seed, i, 4) * 380.f) / 430.f;
            if (u < 0.f || u > 1.f) continue;
            float x = srnd(fx.seed, i, 5) * wide;
            float startY = feet - rnd(fx.seed, i, 11) * half * 1.3f;
            PointF p(C.x + x + std::sin(u * 7.f + i) * 1.5f * k, startY - u * half * 0.7f);
            float sz = (4.5f + 3.5f * rnd(fx.seed, i, 6)) * k * (1.f - u * 0.4f);
            float heat = 0.85f - u * 0.95f;
            cv.flame(p, sz, sz * 2.f, std::sin(t * 0.02f + i) * 0.2f, flameColor(heat), bump(u) * 0.75f);
        }
        for (int i = 0; i < 8; ++i) {
            float u = (t - rnd(fx.seed, i, 7) * 420.f) / 520.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 8) * wide + srnd(fx.seed, i, 9) * 10.f * k * u, C.y - u * half * 1.6f);
            float blink = 0.6f + 0.4f * std::sin(t * 0.06f + i);
            cv.glow(p, 2.2f * k, rgb(255, 150, 50), (1.f - u) * blink);
            cv.glow(p, 0.9f * k, rgb(255, 240, 200), (1.f - u) * blink);
        }
        cv.light(C, rgb(255, 130, 40), (int)(3 * env));
        break;
    }
    case Mat::Poison: {
        // gás tóxico agarrado no corpo, subindo devagar
        for (int i = 0; i < 7; ++i) {
            float u = (t - rnd(fx.seed, i, 20) * 300.f) / 750.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 21) * wide * 0.8f + std::sin(u * 4.f + i) * 3.f * k, C.y + half * 0.4f - u * half * 1.3f);
            Color gas = mix(rgb(120, 60, 150), rgb(110, 150, 60), rnd(fx.seed, i, 22) * 0.5f);
            cv.cloud(p, (6.f + 10.f * u) * k, rnd(fx.seed, i, 23) * 6.f + u * 1.5f, i, gas, 0.32f * bump(u), false);
        }
        for (int i = 0; i < 12; ++i) {
            float u = (t - rnd(fx.seed, i, 1) * 350.f) / 520.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 2) * wide + std::sin(u * 6.f + i) * 2.f * k, feet - 4.f * k - u * half * 1.7f);
            float r = (2.f + 2.8f * rnd(fx.seed, i, 3)) * k * (0.6f + 0.6f * u);
            if (u > 0.85f)
                cv.ring(p, r * (1.f + (u - 0.85f) * 6.f), 0.8f * k, rgb(200, 140, 230), (1.f - u) * 6.f, 1.f, 0.f, 0.f, false);
            else
                piece(cv, Mat::Poison, p, r, 0.f, 1.f, 1.f, fx.color, fx.seed, i);
        }
        for (int i = 0; i < 5; ++i) {
            float u = (t - rnd(fx.seed, i, 4) * 300.f) / 450.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 5) * wide * 0.7f, C.y - half * 0.3f + easeIn(u) * half * 1.2f);
            cv.disc(p, 1.1f * k, 1.6f * k * (1.f + u), 0.f, rgb(140, 60, 180), 0.8f * (1.f - u));
        }
        cv.shade(PointF(C.x, feet), wide * 1.2f, wide * 0.45f, rgb(80, 30, 100), 0.25f * env);
        break;
    }
    case Mat::Ice:
        cv.cloud(PointF(C.x, C.y), wide * 1.4f, t * 0.002f, 0, rgb(220, 245, 255), 0.35f * env, false);
        cv.shade(PointF(C.x, feet), wide * 1.3f, wide * 0.5f, rgb(215, 240, 255), 0.4f * env);
        for (int i = 0; i < 10; ++i) {
            float u = (t - rnd(fx.seed, i, 1) * 300.f) / 500.f;
            if (u < 0.f || u > 1.f) continue;
            PointF p(C.x + srnd(fx.seed, i, 2) * wide, feet - rnd(fx.seed, i, 3) * half * 1.8f - u * 6.f * k);
            piece(cv, Mat::Ice, p, 3.f * k * bump(u), rnd(fx.seed, i, 4) * 6.f, 1.f, 1.f, fx.color, fx.seed, i);
        }
        break;
    case Mat::Electric:
        for (int i = 0; i < 6; ++i) {
            float u = (t - rnd(fx.seed, i, 1) * 450.f) / 160.f;
            if (u < 0.f || u > 1.f) continue;
            // arco pulando entre dois pontos do corpo
            float a1 = rnd(fx.seed, i, 2) * 2.f * PI, a2 = a1 + 1.2f + rnd(fx.seed, i, 3) * 1.5f;
            PointF p1(C.x + std::cos(a1) * wide, C.y + std::sin(a1) * half * 0.8f);
            PointF p2(C.x + std::cos(a2) * wide, C.y + std::sin(a2) * half * 0.8f);
            drawLightning(cv, jagged(p1, p2, fx.seed + i * 19u + (uint32_t)(t / 40.f), 4.f * k, 6), fx.color, 1.f - u, 0.35f);
        }
        cv.groundLight(PointF(C.x, feet), wide * 2.f, fx.color, 0.2f * env);
        cv.light(C, fx.color, (int)(3 * env));
        break;
    default:
        burst(cv, fx.material, fx.color, C, fx.seed, t, 8, 500.f, 0.05f, 2.5f, 0.8f, feet);
        break;
    }
}

// acerto pequeno (corpo a corpo e outros danos sem golpe): clarão, linhas curtas e poucos pedaços do material
void drawHit(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float half)
{
    // acerto de verdade: clarão de 1-2 quadros, onda de choque fina, faíscas com rastro caindo, poeira levantando nos pés
    // e lascas do material quicando no chão
    const float k = cv.k();
    const float feet = C.y + half;
    PointF p(C.x + srnd(fx.seed, 0, 1) * half * 0.35f, C.y + srnd(fx.seed, 0, 2) * half * 0.35f);
    if (t < 45.f) {
        cv.glow(p, 14.f * k, mix(fx.color, WHITE, 0.6f), 0.75f * (1.f - t / 45.f));
        cv.glow(p, 5.f * k, WHITE, 1.f - t / 45.f);
    }
    float v = clamp01(t / 220.f);
    cv.ring(p, (3.f + 14.f * easeOut(v)) * k, 1.2f * k, WHITE, 0.45f * (1.f - v), 0.8f);
    cv.sparks(p, fx.seed, 7, t, 300.f, 0.14f, mix(fx.color, rgb(255, 230, 180), 0.5f), 0.25f, 0.0011f);
    // poeira chutada nos pés
    for (int i = 0; i < 4; ++i) {
        float u = (t - 20.f) / 420.f;
        if (u < 0.f || u > 1.f) continue;
        float side = srnd(fx.seed, i, 5);
        PointF d(C.x + side * (6.f + 10.f * easeOut(u)) * k, feet - u * 5.f * k);
        cv.cloud(d, (3.f + 6.f * u) * k, i + u, i, rgb(205, 195, 180), 0.3f * bump(u), false);
    }
    burst(cv, fx.material, fx.color, p, fx.seed, t, 5, 420.f, 0.07f, 1.8f, 0.4f, feet);
}

// ---------------------------------------------------------------- chuva de meteoros (Draco Meteor)

const float METEOR_LAUNCH = 320.f; // a esfera sobe da criatura até sumir no céu
const float METEOR_FALL = 420.f;   // tempo de queda de cada meteoro

int meteorCount(const SpellFx& fx) { return 6 + 2 * std::max(1, fx.size); }
// quando o meteoro i bate no chão (ms desde o início); o getShake usa o mesmo cálculo
float meteorImpact(const SpellFx& fx, int i)
{
    return METEOR_LAUNCH + 120.f + rnd(fx.seed, i, 1) * 900.f + METEOR_FALL;
}

// a criatura lança uma esfera de energia para o céu; dela caem meteoros incandescentes em volta do alvo: rocha com
// rachaduras em brasa, cabeça de fogo, aura do tipo (roxa no dragão), rastro de fumaça e sombra crescendo no chão. No
// impacto: clarão, bola de fogo, onda de choque, pedras quicando, cratera com brasas e fumaça subindo (e a tela treme)
void drawMeteor(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& C, float S)
{
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.3f) * S;
    const Color aura = fx.color;
    const Color hot = mix(fx.color2, WHITE, 0.3f);
    const Color rock = rgb(70, 52, 45);

    // lançamento: esfera subindo com rastro
    const float skyH = S * 4.5f;
    if (t < METEOR_LAUNCH) {
        // carga na boca e a esfera subindo com rastro de energia
        float u = clamp01(t / METEOR_LAUNCH);
        PointF p(A.x, A.y - easeIn(u) * skyH);
        comet(cv, trailPath([&](float a) {
                  return PointF(A.x + std::sin(a * 0.03f) * 2.f * k, A.y - easeIn(clamp01(a / METEOR_LAUNCH)) * skyH);
              }, t, 16.f, 12), 30.f * k, aura, mix(aura, hot, 0.5f), mix(hot, WHITE, 0.5f), 1.f);
        cv.glow(p, 30.f * k, aura, 0.7f);
        cv.cloud(p, 14.f * k, t * 0.02f, 0, mix(aura, hot, 0.5f), 0.9f, true);
        cv.glow(p, 8.f * k, WHITE, 1.f);
        if (t < 160.f) cv.glow(A, 34.f * k, aura, 0.6f * (1.f - t / 160.f));
        cv.light(p, aura, 6);
    } else if (t < METEOR_LAUNCH + 450.f) {
        // a esfera estoura no céu e se divide (os meteoros vêm daí)
        float v = clamp01((t - METEOR_LAUNCH) / 450.f);
        PointF top(A.x, A.y - skyH);
        cv.glow(top, (40.f + 40.f * v) * k, aura, 0.7f * (1.f - v));
        cv.glow(top, 16.f * k * (1.f - v), WHITE, 1.f - v);
        cv.ring(top, (10.f + 70.f * easeOut(v)) * k, 4.f * k * (1.f - v) + k, mix(aura, WHITE, 0.4f), 0.9f * (1.f - v));
        cv.sparks(top, fx.seed + 777u, 14, t - METEOR_LAUNCH, 450.f, 0.22f, mix(aura, hot, 0.5f), 0.f, 0.0004f);
        cv.light(top, aura, (int)(8 * (1.f - v)));
    }

    // brilho no céu sobre a área enquanto os meteoros caem
    float rainEnv = clamp01((t - METEOR_LAUNCH) / 200.f) * clamp01((fx.duration - 500.f - t) / 400.f);
    if (rainEnv > 0.f)
        cv.groundLight(PointF(C.x, C.y + S * 0.3f), R * 1.6f, aura, 0.12f * rainEnv);

    const int n = meteorCount(fx);
    for (int i = 0; i < n; ++i) {
        const float impact = meteorImpact(fx, i);
        const float big = 0.8f + 0.9f * rnd(fx.seed, i, 2) + (i == 0 ? 0.6f : 0.f);
        float ang = rnd(fx.seed, i, 3) * 2.f * PI;
        float dist = (i == 0 ? 0.f : std::sqrt(rnd(fx.seed, i, 4))) * R;
        PointF ground(C.x + std::cos(ang) * dist, C.y + std::sin(ang) * dist * 0.65f + S * 0.3f);
        PointF sky(ground.x + S * (1.6f + rnd(fx.seed, i, 5)), ground.y - S * 7.f);
        float age = t - (impact - METEOR_FALL);

        if (age < METEOR_FALL) {
            if (age < -200.f) continue;
            // sombra e luz crescendo onde vai cair
            float closeness = clamp01((age + 200.f) / (METEOR_FALL + 200.f));
            cv.shade(ground, 13.f * k * big * closeness, 5.5f * k * big * closeness, rgb(0, 0, 0), 0.4f * closeness);
            cv.groundLight(ground, 40.f * k * big * closeness, mix(hot, aura, 0.4f), 0.45f * closeness * closeness);
            if (age < 0.f) continue;

            float f = easeIn(age / METEOR_FALL);
            PointF p = lerp(sky, ground, f);
            PointF dir(ground.x - sky.x, ground.y - sky.y);
            float L = length(dir);
            dir = PointF(dir.x / L, dir.y / L);
            float heading = std::atan2(dir.y, dir.x);

            // fumaça deixada para trás (fica no ar e sobe um pouco)
            for (int j = 1; j <= 7; ++j) {
                float fj = easeIn(std::max(0.f, age - j * 35.f) / METEOR_FALL);
                if (fj <= 0.f) break;
                PointF q = lerp(sky, ground, fj);
                q.y -= j * 1.5f * k;
                cv.cloud(q, (5.f + j * 1.6f) * k * big, j * 0.9f + i, j, rgb(55, 45, 50), 0.32f * (1.f - j / 8.f), false);
            }
            // cauda de cometa: camadas afuniladas (aura do tipo larga e longa, fogo no meio, miolo branco curto) que
            // ondulam de leve, como chama sendo arrastada pelo ar
            auto tailPath = [&](float len, float wave) {
                std::vector<PointF> pts;
                const int segs = 10;
                PointF perp(-dir.y, dir.x);
                for (int j = 0; j <= segs; ++j) {
                    float u = (float)j / segs;
                    float w = std::sin(u * 5.f - age * 0.03f + i) * wave * u * k * big;
                    pts.emplace_back(p.x - dir.x * len * u * k * big + perp.x * w, p.y - dir.y * len * u * k * big + perp.y * w);
                }
                return pts;
            };
            cv.taper(tailPath(125.f, 6.f), 36.f * k * big, 4.f * k * big, aura, 0.55f);
            cv.taper(tailPath(85.f, 4.f), 20.f * k * big, 2.f * k * big, flameColor(0.55f), 0.6f);
            cv.taper(tailPath(50.f, 2.f), 10.f * k * big, 1.f * k * big, flameColor(0.78f), 0.55f);
            cv.taper(tailPath(14.f, 0.f), 5.f * k * big, 1.f * k * big, flameColor(1.f), 0.5f);
            // brasas e faíscas soltando da cauda e ficando para trás
            for (int j = 0; j < 10; ++j) {
                float ph = std::fmod(rnd(fx.seed, i * 17 + j, 30) + age / 260.f, 1.f);
                float along = ph * 90.f * k * big;
                float side = srnd(fx.seed, i * 17 + j, 31) * (4.f + 14.f * ph) * k * big;
                PointF q(p.x - dir.x * along - dir.y * side, p.y - dir.y * along + dir.x * side + ph * ph * 6.f * k);
                float blink = 0.6f + 0.4f * std::sin(age * 0.05f + j * 2.f);
                cv.glow(q, (2.4f - 1.4f * ph) * k * big, j % 3 == 0 ? aura : rgb(255, 170, 70), (1.f - ph) * blink);
            }
            // cabeça de fogo empurrada para trás pelo ar
            for (int j = 0; j < 3; ++j) {
                PointF fp(p.x - dir.x * (6.f + j * 7.f) * k * big, p.y - dir.y * (6.f + j * 7.f) * k * big);
                cv.flame(fp, (10.f - j * 2.f) * k * big, (18.f - j * 3.f) * k * big, heading - PI * 0.5f + PI,
                         mix(flameColor(0.95f - j * 0.2f), aura, 0.15f * j), 0.9f);
            }
            cv.glow(p, 26.f * k * big, aura, 0.45f);
            // a rocha: irregular (três blocos sobrepostos), o lado da frente no escuro e o de trás aceso pelo fogo, com
            // rachaduras em brasa tortas
            {
                const float spin = age * 0.015f + i;
                const PointF back(-dir.x, -dir.y);
                cv.disc(p, 6.5f * k * big, 5.4f * k * big, spin, rock, 1.f);
                cv.disc(PointF(p.x + std::cos(spin + 1.f) * 2.4f * k * big, p.y + std::sin(spin + 1.f) * 2.f * k * big),
                        4.6f * k * big, 3.6f * k * big, spin + 0.7f, rock, 1.f);
                cv.disc(PointF(p.x + std::cos(spin + 3.6f) * 2.2f * k * big, p.y + std::sin(spin + 3.6f) * 2.2f * k * big),
                        4.f * k * big, 3.3f * k * big, spin + 2.f, darker(rock, 1.15f), 1.f);
                // frente escura (o lado que corta o ar) e borda de trás acesa
                cv.disc(PointF(p.x + dir.x * 2.2f * k * big, p.y + dir.y * 2.2f * k * big), 4.2f * k * big, 3.f * k * big, heading,
                        darker(rock, 0.55f), 0.8f);
                cv.disc(PointF(p.x + back.x * 3.f * k * big, p.y + back.y * 3.f * k * big), 4.f * k * big, 1.6f * k * big,
                        heading + PI * 0.5f, rgb(255, 140, 50), 0.75f, true);
                for (int c = 0; c < 2; ++c) {
                    float ca = rnd(fx.seed, i * 5 + c, 40) * 2.f * PI + spin;
                    float off = (0.5f + 1.5f * rnd(fx.seed, i * 5 + c, 41)) * k * big;
                    PointF c0(p.x + std::cos(ca + 2.f) * off, p.y + std::sin(ca + 2.f) * off);
                    PointF c1(c0.x + std::cos(ca) * 3.5f * k * big, c0.y + std::sin(ca) * 3.5f * k * big);
                    PointF c2(c1.x + std::cos(ca + 0.9f) * 2.f * k * big, c1.y + std::sin(ca + 0.9f) * 2.f * k * big);
                    cv.line(c0, c1, 0.9f * k * big, rgb(255, 120, 40), 0.75f);
                    cv.line(c1, c2, 0.7f * k * big, rgb(255, 120, 40), 0.6f);
                }
            }
            cv.light(p, mix(hot, aura, 0.5f), 4);
            continue;
        }

        // impacto
        float a = age - METEOR_FALL;
        if (a > 1100.f) continue;
        float v = clamp01(a / 450.f);
        float big2 = big * 1.1f;
        // cratera: chão queimado com brasas que esfriam
        float crater = clamp01(a / 60.f) * clamp01((fx.duration - t) / 400.f);
        scorch(cv, ground, 16.f * k * big2, crater, fx.seed + i);
        for (int e = 0; e < 5; ++e) {
            PointF ep(ground.x + srnd(fx.seed, i * 9 + e, 6) * 9.f * k * big2, ground.y + srnd(fx.seed, i * 9 + e, 7) * 4.f * k * big2);
            float blink = 0.6f + 0.4f * std::sin(t * 0.03f + e + i);
            cv.glow(ep, 2.2f * k, rgb(255, 110, 30), crater * clamp01(1.f - a / 1100.f) * blink);
        }
        // fumaça subindo da cratera (atrás da bola de fogo)
        for (int j = 0; j < 6; ++j) {
            float u = (a - 60.f - j * 40.f) / 800.f;
            if (u < 0.f || u > 1.f) continue;
            PointF q(ground.x + srnd(fx.seed, i * 7 + j, 8) * 10.f * k * big2 + srnd(fx.seed, i * 7 + j, 9) * 8.f * k * u,
                     ground.y - 4.f * k - u * 34.f * k);
            cv.cloud(q, (7.f + 15.f * u) * k * big2, j + i + u, j, rgb(50, 42, 46), 0.45f * bump(u), false);
        }
        // clarão e bola de fogo
        if (a < 70.f) {
            cv.glow(ground, 60.f * k * big2, mix(hot, aura, 0.3f), 0.35f * (1.f - a / 70.f));
            cv.glow(ground, 18.f * k * big2, WHITE, 1.f - a / 70.f);
        }
        for (int j = 0; j < 14; ++j) {
            float u = clamp01(a / (420.f + 160.f * rnd(fx.seed, i * 11 + j, 10)));
            if (u >= 1.f) continue;
            float fa = rnd(fx.seed, i * 11 + j, 11) * 2.f * PI;
            float fd = easeOut(u) * (12.f + 18.f * rnd(fx.seed, i * 11 + j, 12)) * k * big2;
            PointF q(ground.x + std::cos(fa) * fd, ground.y + std::sin(fa) * fd * 0.6f - u * 20.f * k);
            Color c = mix(flameColor(0.82f - u * 0.7f), aura, 0.25f + 0.4f * u);
            cv.cloud(q, (9.f + 14.f * u) * k * big2, fa + u, j, c, (1.f - u * u) * 0.75f, true);
        }
        cv.ring(ground, (6.f + 38.f * big2 * easeOut(v)) * k, 3.f * k * (1.f - v) + k, mix(hot, WHITE, 0.4f), 0.8f * (1.f - v), 0.55f);
        cv.ring(ground, (4.f + 26.f * big2 * easeOut(v)) * k, 6.f * k * (1.f - v), rgb(120, 100, 85), 0.45f * (1.f - v), 0.55f, 0.f, 0.f, false);
        cv.sparks(ground, fx.seed + i * 3u, 10, a, 520.f, 0.2f, flameColor(0.85f), 0.7f);
        burst(cv, Mat::Rock, fx.color, PointF(ground.x, ground.y - 3.f * k), fx.seed + i * 13u, a, 8, 650.f, 0.11f * big2, 2.6f * big2, 0.75f,
              ground.y + 2.f * k);
        cv.light(ground, mix(hot, aura, 0.3f), (int)(9 * (1.f - v)));
    }
}

// ---------------------------------------------------------------- Surf e Mega Evolução

// cor do arco-íris (h 0..1)
Color hue(float h)
{
    h = h - std::floor(h);
    float r = clamp01(std::fabs(h * 6.f - 3.f) - 1.f);
    float g = clamp01(2.f - std::fabs(h * 6.f - 2.f));
    float b = clamp01(2.f - std::fabs(h * 6.f - 4.f));
    return Color(r, g, b, 1.f);
}

// quad cheio (miolo do disco) com cor e alfa por canto: paredes de água
void solidQuad(FxCanvas& cv, const PointF* q, const Color& color, const float* alphas)
{
    const float c = CELL * 1.5f;
    cv.rawQuad(q, c - 2.f, CELL * 0.5f - 2.f, c + 2.f, CELL * 0.5f + 2.f, color, alphas, false);
}

// Surf: uma onda em anel sai da criatura, sobe como parede d'água com crista de espuma enrolando para fora, alaga o
// chão por onde passa, quebra no raio do golpe (espuma e spray) e a água recua deixando o chão molhado; size = raio
void drawSurf(FxCanvas& cv, const SpellFx& fx, float t, const PointF& C, float S)
{
    const float k = cv.k();
    const float R = (std::max(1, fx.size) + 0.6f) * S;
    const PointF ground(C.x, C.y + S * 0.3f);
    const Color deep = rgb(35, 95, 175), water = rgb(70, 150, 225), light = rgb(200, 235, 255);
    const float travel = 760.f;
    const float v = clamp01(t / travel);
    const float r = S * 0.35f + (R - S * 0.35f) * easeOut(v);
    // altura da onda: sobe rápido, se mantém e despenca quando quebra
    const float H = (14.f + 6.f * fx.size) * k * clamp01(t / 160.f) * (v < 0.85f ? 1.f : clamp01(1.f - (v - 0.85f) / 0.15f));
    const float squash = 0.62f;

    // água por dentro da onda e chão molhado depois
    float flood = clamp01(t / 200.f) * clamp01((fx.duration - t) / 500.f);
    cv.shade(ground, r * 0.95f, r * 0.95f * squash, deep, 0.35f * flood * (t < travel ? 1.f : clamp01(1.f - (t - travel) / 500.f)));
    cv.shade(ground, R, R * squash, rgb(20, 40, 70), 0.25f * clamp01((t - 300.f) / 400.f) * flood);

    if (H > 0.5f) {
        const int segs = 44;
        std::vector<PointF> base(segs + 1), crest(segs + 1);
        for (int i = 0; i <= segs; ++i) {
            float a = (float)i / segs * 2.f * PI;
            float wob = 1.f + 0.06f * std::sin(a * 5.f + t * 0.01f);
            PointF out(std::cos(a), std::sin(a) * squash);
            base[i] = PointF(ground.x + out.x * r * wob, ground.y + out.y * r * wob);
            float h = H * (0.8f + 0.25f * std::sin(a * 3.f + fx.seed * 0.001f + t * 0.006f));
            // a crista enrola para fora
            crest[i] = PointF(base[i].x + out.x * h * 0.35f, base[i].y + out.y * h * 0.35f - h);
        }
        // parede: de trás para a frente (de cima da tela para baixo) para a parte de baixo cobrir a de cima
        std::vector<int> order(segs);
        for (int i = 0; i < segs; ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](int a, int b) { return base[a].y < base[b].y; });
        for (int i : order) {
            // face da onda: embaixo escura (fundo), em cima clara (luz atravessando a crista)
            PointF m0 = lerp(base[i], crest[i], 0.5f), m1 = lerp(base[i + 1], crest[i + 1], 0.5f);
            const PointF lower[4] = { m0, m1, base[i], base[i + 1] };
            const float la[4] = { 0.8f, 0.8f, 0.45f, 0.45f };
            solidQuad(cv, lower, deep, la);
            const PointF upper[4] = { crest[i], crest[i + 1], m0, m1 };
            const float ua[4] = { 0.75f, 0.75f, 0.85f, 0.85f };
            solidQuad(cv, upper, water, ua);
            // manchas de água e espuma escorrendo na face (quebra a cor lisa)
            float ph = std::fmod(rnd(fx.seed, i, 5) + t / 500.f, 1.f);
            PointF f = lerp(lerp(crest[i], crest[i + 1], 0.5f), lerp(base[i], base[i + 1], 0.5f), ph);
            cv.cloud(f, (3.f + 3.f * rnd(fx.seed, i, 6)) * k, i + t * 0.004f, i, i % 3 ? light : rgb(110, 185, 240), 0.45f * (1.f - ph), false);
            // reflexo claro perto do topo
            PointF h0 = lerp(base[i], crest[i], 0.8f), h1 = lerp(base[i + 1], crest[i + 1], 0.8f);
            cv.line(h0, h1, 1.6f * k, light, 0.55f, false);
        }
        // crista de espuma contínua e grossa, com spray saindo dela
        cv.polyline(crest, 5.f * k, WHITE, 0.8f, false);
        for (int i = 0; i < segs; ++i) {
            PointF c = crest[i];
            cv.cloud(PointF(c.x, c.y - 1.f * k), (4.5f + 3.5f * rnd(fx.seed, i, 1)) * k, t * 0.01f + i, i, WHITE, 0.8f, false);
        }
        for (int i = 0; i < 30; ++i) {
            float ph = std::fmod(rnd(fx.seed, i, 2) + t / 300.f, 1.f);
            int idx = (int)(rnd(fx.seed, i, 3) * segs);
            PointF c = crest[idx];
            PointF out(c.x - ground.x, c.y - ground.y);
            float len = std::max(1.f, length(out));
            PointF p(c.x + out.x / len * ph * 10.f * k, c.y + out.y / len * ph * 6.f * k - bump(ph) * 8.f * k);
            cv.disc(p, 0.9f * k, 1.2f * k, 0.f, light, 0.8f * (1.f - ph));
        }
    }

    // a onda quebra no raio: espuma explodindo e spray em volta
    if (t > travel * 0.8f) {
        float a = t - travel * 0.8f;
        for (int i = 0; i < 14; ++i) {
            float ang = (i + rnd(fx.seed, i, 4) * 0.6f) / 14.f * 2.f * PI;
            PointF p(ground.x + std::cos(ang) * R, ground.y + std::sin(ang) * R * squash);
            float u = clamp01(a / 600.f);
            cv.cloud(PointF(p.x, p.y - bump(u) * 10.f * k), (6.f + 10.f * u) * k, ang + u, i, WHITE, 0.55f * (1.f - u), false);
            if (i % 2 == 0)
                burst(cv, Mat::Water_, fx.color, PointF(p.x, p.y - 4.f * k), fx.seed + i * 11u, a, 4, 520.f, 0.08f, 1.8f, 0.8f, p.y + 2.f * k);
        }
    }
    cv.light(ground, rgb(120, 190, 255), (int)(3 * flood));
}

// Mega Evolução (inspirada no anime, desenho próprio): a pedra do treinador acende, duas fitas de energia em hélice com
// as cores do arco-íris vão dele até o Pokémon, um casulo de luz envolve o Pokémon e fica branco (o servidor troca a
// forma nesse pico, ~1,1 s), a casca racha e estoura em estilhaços com onda de choque, e a forma nova fica com aura
void drawMega(FxCanvas& cv, const SpellFx& fx, float t, const PointF& T, const PointF& P, float half)
{
    const float k = cv.k();
    const float peak = 1100.f, shatter = 1250.f;
    const float R = std::max(14.f * k, half * 1.35f);

    // 1. pedra do treinador
    float stone = clamp01(t / 150.f) * clamp01(1.f - (t - 900.f) / 300.f);
    if (stone > 0.f) {
        cv.glow(T, 16.f * k, hue(t * 0.0012f), 0.7f * stone);
        cv.glow(T, 5.f * k, WHITE, stone);
        for (int i = 0; i < 6; ++i) {
            float a = i / 6.f * 2.f * PI + t * 0.004f;
            cv.line(T, PointF(T.x + std::cos(a) * 14.f * k, T.y + std::sin(a) * 14.f * k), 1.4f * k, hue(i / 6.f + t * 0.001f), 0.7f * stone);
        }
        cv.light(T, WHITE, (int)(4 * stone));
    }

    // 2. fitas em hélice do treinador até o Pokémon
    float reach = easeOut(clamp01((t - 120.f) / 380.f));
    float ribbons = clamp01(1.f - (t - 950.f) / 250.f);
    if (reach > 0.f && ribbons > 0.f) {
        PointF d(P.x - T.x, P.y - T.y);
        float L = std::max(1.f, length(d));
        PointF n(-d.y / L, d.x / L);
        for (int s = 0; s < 2; ++s) {
            const int segs = 28;
            for (int i = 0; i < segs; ++i) {
                float u0 = reach * i / segs, u1 = reach * (i + 1) / segs;
                auto at = [&](float u) {
                    float off = std::sin(u * L / (10.f * k) - t * 0.02f + s * PI) * 7.f * k * std::sin(u * PI);
                    return PointF(T.x + d.x * u + n.x * off, T.y + d.y * u + n.y * off);
                };
                Color c = hue(u0 * 0.9f + s * 0.5f - t * 0.0008f);
                cv.line(at(u0), at(u1), 6.f * k, c, 0.4f * ribbons);
                cv.line(at(u0), at(u1), 2.f * k, mix(c, WHITE, 0.6f), 0.9f * ribbons);
            }
        }
        // faíscas correndo pelas fitas
        for (int i = 0; i < 10; ++i) {
            float ph = std::fmod(rnd(fx.seed, i, 1) + t / 400.f, 1.f) * reach;
            PointF p(T.x + d.x * ph, T.y + d.y * ph);
            cv.glow(p, 3.f * k, WHITE, 0.8f * ribbons);
        }
    }

    // 3. casulo de luz
    float grow = clamp01((t - 350.f) / (peak - 350.f));
    if (t > 350.f && t < shatter + 60.f) {
        float white = easeIn(grow);
        cv.groundLight(PointF(P.x, P.y + half), R * 2.2f, hue(t * 0.001f), 0.4f * grow);
        // raios de luz girando
        for (int i = 0; i < 10; ++i) {
            float a = i / 10.f * 2.f * PI + t * 0.0025f;
            float len = R * (1.4f + 0.6f * std::sin(t * 0.01f + i)) * grow;
            cv.taper({ PointF(P.x + std::cos(a) * len, P.y + std::sin(a) * len), P }, 0.5f * k, 9.f * k * grow,
                     hue(i / 10.f + t * 0.0006f), 0.5f * grow);
        }
        cv.glow(P, R * 1.6f, mix(hue(t * 0.0009f), WHITE, 0.4f), 0.5f * grow);
        cv.glow(P, R * (0.6f + 0.5f * grow), WHITE, 0.3f + 0.7f * white);
        // casca: disco branco que cobre o Pokémon no pico (a troca de forma fica escondida)
        cv.disc(P, R * 0.95f * grow, R * 1.05f * grow, 0.f, WHITE, 0.92f * white);
        cv.ring(P, R * (0.95f + 0.05f * std::sin(t * 0.02f)) * grow, 2.5f * k, hue(t * 0.0015f), 0.9f * grow, 1.1f);
        // faíscas girando em volta
        for (int i = 0; i < 12; ++i) {
            float a = rnd(fx.seed, i, 2) * 2.f * PI + t * 0.006f * (i % 2 ? 1.f : -1.f);
            PointF p(P.x + std::cos(a) * R * 1.2f, P.y + std::sin(a) * R * 1.3f);
            cv.glow(p, 2.6f * k, hue(i / 12.f), grow);
        }
        // rachaduras logo antes de estourar
        if (t > peak) {
            float c = clamp01((t - peak) / (shatter - peak));
            for (int i = 0; i < 6; ++i) {
                float a = i / 6.f * 2.f * PI + rnd(fx.seed, i, 3);
                PointF end(P.x + std::cos(a) * R * c, P.y + std::sin(a) * R * 1.05f * c);
                cv.polyline(jagged(P, end, fx.seed + i * 7u, R * 0.12f, 5), 1.6f * k, rgb(255, 220, 140), 0.9f);
            }
        }
        cv.light(P, WHITE, (int)(3 + 6 * grow));
    }

    // 4. estouro: clarão, estilhaços da casca, onda de choque e anel de cor
    if (t >= shatter) {
        float a = t - shatter;
        float v = clamp01(a / 600.f);
        if (a < 90.f) {
            cv.glow(P, R * 4.f, WHITE, 0.6f * (1.f - a / 90.f));
            cv.glow(P, R * 1.5f, WHITE, 1.f - a / 90.f);
        }
        for (int i = 0; i < 22; ++i) {
            float ang = rnd(fx.seed, i, 4) * 2.f * PI;
            float sp = (0.12f + 0.12f * rnd(fx.seed, i, 5)) * k;
            PointF p(P.x + std::cos(ang) * (R * 0.8f + sp * a), P.y + std::sin(ang) * (R * 0.9f + sp * a) + 0.0003f * k * a * a);
            float spin = rnd(fx.seed, i, 6) * 6.f + a * 0.02f;
            float al = 1.f - easeIn(v);
            cv.disc(p, 3.f * k, 1.4f * k, spin, WHITE, 0.9f * al);
            cv.glow(p, 3.f * k, hue(i / 22.f), 0.6f * al);
        }
        cv.ring(P, R * (1.f + 3.f * easeOut(v)), 4.f * k * (1.f - v) + k, WHITE, 0.9f * (1.f - v), 0.8f);
        cv.ring(P, R * (0.8f + 2.4f * easeOut(v)), 6.f * k * (1.f - v), hue(v * 0.5f + 0.1f), 0.7f * (1.f - v), 0.8f);
        // 5. aura da forma nova e faíscas subindo
        float aura = clamp01(1.f - (a - 200.f) / 900.f);
        cv.glow(P, R * 1.4f, hue(t * 0.0008f), 0.35f * aura);
        for (int i = 0; i < 14; ++i) {
            float u = std::fmod(rnd(fx.seed, i, 7) + a / 700.f, 1.f);
            PointF p(P.x + srnd(fx.seed, i, 8) * R, P.y + half - u * half * 2.6f);
            cv.glow(p, 2.4f * k, hue(i / 14.f + u * 0.3f), bump(u) * aura);
            cv.glow(p, 1.f * k, WHITE, bump(u) * aura);
        }
        cv.light(P, WHITE, (int)(8 * (1.f - v)));
    }
}

// faixa macia de largura variável ao longo de pts (alfa constante; perfil do brilho na largura): corpo do jato d'água
void softStrip(FxCanvas& cv, const std::vector<PointF>& pts, const std::vector<float>& widths, const Color& color, float alpha)
{
    const size_t n = pts.size();
    if (n < 2 || alpha <= 0.01f) return;
    std::vector<PointF> normals(n);
    for (size_t i = 0; i < n; ++i) {
        PointF d = (i > 0 && i + 1 < n) ? PointF(pts[i + 1].x - pts[i - 1].x, pts[i + 1].y - pts[i - 1].y)
                 : (i + 1 < n ? PointF(pts[i + 1].x - pts[i].x, pts[i + 1].y - pts[i].y) : PointF(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y));
        float len = std::max(0.001f, length(d));
        normals[i] = PointF(-d.y / len, d.x / len);
    }
    const float alphas[4] = { alpha, alpha, alpha, alpha };
    for (size_t i = 0; i + 1 < n; ++i) {
        float h0 = widths[i] * 0.5f, h1 = widths[i + 1] * 0.5f;
        const PointF q[4] = {
            { pts[i].x + normals[i].x * h0, pts[i].y + normals[i].y * h0 },
            { pts[i + 1].x + normals[i + 1].x * h1, pts[i + 1].y + normals[i + 1].y * h1 },
            { pts[i].x - normals[i].x * h0, pts[i].y - normals[i].y * h0 },
            { pts[i + 1].x - normals[i + 1].x * h1, pts[i + 1].y - normals[i + 1].y * h1 },
        };
        cv.rawQuad(q, CELL * 0.5f, 0.f, CELL * 0.5f, CELL, color, alphas, false);
    }
}

// jato d'água sob pressão (Water Gun; size 3 = Hydro Pump/Hydro Cannon, bem mais grosso): corpo tubular com sombreado,
// riscos de espuma correndo, gotas se soltando em espiral, estouro na boca, coroa de respingo no alvo, ondas e poça
void drawWaterJet(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    const bool cannon = fx.size >= 3;
    const float W = (cannon ? 38.f : 18.f) * k;
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float emitEnd = cannon ? 750.f : 600.f;
    const Color deep = rgb(25, 80, 165), water = rgb(60, 145, 230), light = rgb(175, 225, 255);
    const PointF groundOff(0.f, 14.f * k);
    float emit = t < emitEnd ? 1.f : clamp01(1.f - (t - emitEnd) / 150.f);
    float head = clamp01(t / (cannon ? 150.f : 120.f));
    float tail = clamp01((t - emitEnd) / 180.f);
    bool hitting = head >= 1.f && tail < 1.f;
    auto at = [&](float u) {
        float wob = std::sin(u * 10.f - t * 0.05f) * (cannon ? 1.6f : 1.f) * k * u;
        float sag = u * u * (cannon ? 4.f : 6.f) * k;
        return PointF(A.x + d.x * u + perp.x * wob, A.y + d.y * u + perp.y * wob + sag);
    };

    // chão molhado embaixo do caminho e poça no alvo
    float wet = clamp01((t - 80.f) / 300.f) * clamp01((fx.duration - t) / 500.f);
    for (int i = 0; i <= 5; ++i) {
        PointF g = at(i / 5.f) + groundOff;
        cv.shade(g, (8.f + 6.f * i / 5.f) * k * (cannon ? 1.4f : 1.f), 4.f * k * (cannon ? 1.4f : 1.f), rgb(15, 35, 65), 0.3f * wet * head);
    }
    PointF hitG = B + groundOff;
    cv.shade(hitG, (cannon ? 30.f : 18.f) * k, (cannon ? 13.f : 8.f) * k, rgb(20, 45, 85), 0.4f * wet);
    cv.disc(PointF(hitG.x - 6.f * k, hitG.y - 2.f * k), (cannon ? 12.f : 7.f) * k, 1.2f * k, 0.f, rgb(200, 230, 255), 0.3f * wet);

    // corpo do jato: borda funda, corpo, miolo claro e reflexo por cima
    if (head > tail) {
        std::vector<PointF> pts;
        std::vector<float> widths;
        const int segs = 18;
        for (int i = 0; i <= segs; ++i) {
            float u = tail + (head - tail) * i / segs;
            pts.push_back(at(u));
            // a ponta afina enquanto o jato avança; o corpo abre um pouco perto do alvo (spray)
            float front = head < 1.f ? clamp01((head - u) / 0.12f) : 1.f;
            float back = tail > 0.f ? clamp01((u - tail) / 0.12f) : 1.f;
            float pulse = 1.f + 0.08f * std::sin(u * 20.f - t * 0.06f);
            widths.push_back(W * (0.85f + 0.35f * u) * pulse * std::sqrt(front * back));
        }
        softStrip(cv, pts, widths, deep, 0.7f * emit);
        std::vector<float> w2(widths), w3(widths), w4(widths);
        for (size_t i = 0; i < widths.size(); ++i) {
            w2[i] *= 0.78f;
            w3[i] *= 0.42f;
            w4[i] *= 0.16f;
        }
        softStrip(cv, pts, w2, water, 0.85f * emit);
        softStrip(cv, pts, w3, light, 0.7f * emit);
        std::vector<PointF> shine(pts);
        for (auto& p : shine) p.y -= W * 0.18f;
        softStrip(cv, shine, w4, WHITE, 0.75f * emit);

        // riscos de espuma correndo pelo jato
        for (int i = 0; i < (cannon ? 22 : 12); ++i) {
            float ph = std::fmod(rnd(fx.seed, i, 1) + t / (cannon ? 160.f : 200.f), 1.f);
            float u = tail + (head - tail) * ph;
            float lane = srnd(fx.seed, i, 2) * 0.35f;
            PointF p = at(u), q = at(std::max(tail, u - 0.07f));
            PointF off(perp.x * W * lane * 0.6f, perp.y * W * lane * 0.6f);
            cv.line(PointF(q.x + off.x, q.y + off.y), PointF(p.x + off.x, p.y + off.y), (cannon ? 2.2f : 1.4f) * k, WHITE, 0.6f * emit, false);
        }
    }

    // gotas se soltando em espiral e caindo
    for (int i = 0; i < (cannon ? 46 : 22); ++i) {
        float birth = rnd(fx.seed, i, 10) * emitEnd;
        float a = t - birth;
        float life = 350.f + 150.f * rnd(fx.seed, i, 11);
        if (a < 0.f || a > life) continue;
        float u0 = rnd(fx.seed, i, 12) * std::min(head, 1.f);
        if (u0 < tail) continue;
        PointF origin = at(u0);
        float side = rnd(fx.seed, i, 13) < 0.5f ? -1.f : 1.f;
        float spd = (0.05f + 0.06f * rnd(fx.seed, i, 14)) * k;
        PointF p(origin.x + perp.x * side * (W * 0.22f + spd * a) + dir.x * spd * a * 1.5f,
                 origin.y + perp.y * side * (W * 0.22f + spd * a) + dir.y * spd * a * 1.5f + 0.0007f * k * a * a);
        float v = a / life;
        float ang = std::atan2(perp.y * side + 0.001f * a, perp.x * side + dir.x * 1.5f);
        cv.disc(p, 1.7f * k, 1.1f * k, ang, light, 0.85f * (1.f - v));
        cv.glow(PointF(p.x - 0.4f * k, p.y - 0.4f * k), 0.8f * k, WHITE, 0.6f * (1.f - v));
    }

    // boca: estouro de água e névoa
    if (emit > 0.f) {
        for (int i = 0; i < 4; ++i) {
            float u = std::fmod(t / 260.f + i / 4.f, 1.f);
            PointF p(A.x + dir.x * u * 10.f * k + perp.x * srnd(fx.seed, i, 20) * 6.f * k,
                     A.y + dir.y * u * 10.f * k + perp.y * srnd(fx.seed, i, 20) * 6.f * k - u * 3.f * k);
            cv.cloud(p, (4.f + 6.f * u) * k * (cannon ? 1.4f : 1.f), i + u, i, light, 0.4f * (1.f - u) * emit, false);
        }
    }

    // impacto: coroa de respingo, gotas voando para trás, névoa, espuma e ondas no chão
    if (hitting || (head >= 1.f && t < emitEnd + 500.f)) {
        float since = t - (cannon ? 150.f : 120.f);
        float hit = clamp01(since / 80.f) * clamp01(1.f - (t - emitEnd - 100.f) / 400.f);
        float big = cannon ? 2.1f : 1.1f;
        for (int j = 0; j < 3; ++j) {
            float u = std::fmod(since / 300.f + j / 3.f, 1.f);
            cv.ring(hitG, (6.f + 26.f * big * u) * k, 2.f * k * (1.f - u) + 0.6f * k, light, 0.7f * (1.f - u) * hit, 0.45f, 0.f, 0.f, false);
        }
        // coroa: fios de água subindo em leque e caindo
        for (int i = 0; i < (cannon ? 16 : 9); ++i) {
            float u = std::fmod(since / 330.f + rnd(fx.seed, i, 30), 1.f);
            float ang = -PI * 0.5f + srnd(fx.seed, i, 31) * 1.1f - dir.x * 0.5f;
            float h = (16.f + 14.f * rnd(fx.seed, i, 32)) * k * big;
            PointF base(B.x + srnd(fx.seed, i, 33) * 6.f * k * big, B.y + 4.f * k);
            PointF p(base.x + std::cos(ang) * h * u, base.y + std::sin(ang) * h * u + 30.f * k * u * u);
            PointF q(base.x + std::cos(ang) * h * std::max(0.f, u - 0.15f), base.y + std::sin(ang) * h * std::max(0.f, u - 0.15f) +
                     30.f * k * std::max(0.f, u - 0.15f) * std::max(0.f, u - 0.15f));
            cv.line(q, p, 2.2f * k, light, 0.8f * (1.f - u) * hit, false);
            cv.disc(p, 1.3f * k, 1.6f * k, 0.f, WHITE, 0.8f * (1.f - u) * hit);
        }
        for (int i = 0; i < 6; ++i) {
            float u = std::fmod(since / 600.f + i / 6.f, 1.f);
            PointF p(B.x - dir.x * u * 10.f * k + srnd(fx.seed, i, 34) * 12.f * k * big, B.y - u * 22.f * k * big);
            cv.cloud(p, (8.f + 14.f * u) * k * big, i + u, i, WHITE, 0.35f * bump(u) * hit, false);
        }
        cv.cloud(B, 9.f * k * big, t * 0.01f, 0, WHITE, 0.6f * hit, false);
        burst(cv, Mat::Water_, fx.color, B, fx.seed + (uint32_t)(since / 140.f) * 7u, std::fmod(std::max(0.f, since), 140.f),
              cannon ? 8 : 5, 480.f, 0.1f * big, 1.8f, 0.7f, hitG.y);
    }
    cv.light(B, rgb(120, 190, 255), (int)(3 * emit));
}

// ---------------------------------------------------------------- golpes um a um

// Tackle: a criatura avança contra o alvo. Rastro de ar deformado (vulto) de quem avança até o alvo, poeira chutada nos
// pés na largada, marcas de derrapagem no chão; no choque: clarão curto, onda achatada, poeira subindo dos pés do alvo,
// pedrinhas quicando e a poeira assentando. A = corpo de quem avança, B = corpo do alvo, halfA/halfB = meia altura
void drawTackle(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfA, float halfB)
{
    const float k = cv.k();
    const float dash = 130.f; // tempo da investida até o choque
    const PointF feetA(A.x, A.y + halfA), feetB(B.x, B.y + halfB);
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);

    // marcas de derrapagem no chão (dois riscos escuros do pé de quem avança até o alvo), somem devagar
    float skid = clamp01(t / dash) * clamp01((fx.duration - t) / 350.f);
    for (int s = -1; s <= 1; s += 2) {
        PointF off(perp.x * s * 4.f * k, perp.y * s * 2.f * k);
        PointF a(feetA.x + off.x, feetA.y + off.y), b(lerp(feetA, feetB, 0.85f * clamp01(t / dash)));
        b = PointF(b.x + off.x, b.y + off.y);
        cv.taper({ b, a }, 3.6f * k, 1.f * k, rgb(55, 45, 35), 0.55f * skid, false);
    }

    // poeira chutada na largada (para trás de quem avança)
    for (int i = 0; i < 5; ++i) {
        float u = clamp01(t / 520.f);
        float side = srnd(fx.seed, i, 1);
        PointF p(feetA.x - dir.x * (4.f + 14.f * easeOut(u)) * k + perp.x * side * 8.f * k,
                 feetA.y - dir.y * (4.f + 14.f * easeOut(u)) * k + perp.y * side * 4.f * k - u * 6.f * k);
        cv.cloud(p, (4.f + 7.f * u) * k, i + u, i, rgb(200, 188, 170), 0.4f * bump(u), false);
    }

    // vulto: rastro de ar da investida (faixa clara que afina até quem avançou) e linhas de velocidade
    if (t < dash + 160.f) {
        float head = clamp01(t / dash);
        float fade = clamp01(1.f - (t - dash) / 160.f);
        PointF front = lerp(A, B, head * 0.92f);
        cv.taper({ front, lerp(A, front, 0.5f), A }, std::max(halfB, halfA) * 1.4f, 4.f * k, WHITE, 0.4f * fade, false);
        // poeira levantada pelo caminho
        for (int i = 0; i < 5; ++i) {
            float u = (i + 0.5f) / 5.f * head;
            PointF g = lerp(feetA, feetB, u);
            cv.cloud(PointF(g.x, g.y - 3.f * k), (5.f + 3.f * i) * k, i + t * 0.01f, i, rgb(200, 188, 168), 0.35f * fade, false);
        }
        for (int i = 0; i < 10; ++i) {
            float lane = srnd(fx.seed, i, 2) * std::max(halfA, 10.f * k);
            float len = (0.35f + 0.4f * rnd(fx.seed, i, 3)) * L * head;
            PointF a(front.x + perp.x * lane, front.y + perp.y * lane);
            PointF b(a.x - dir.x * len, a.y - dir.y * len);
            cv.taper({ a, b }, 2.6f * k, 0.3f * k, WHITE, 0.9f * fade, false);
            cv.taper({ PointF(a.x, a.y + 1.f * k), PointF(b.x, b.y + 1.f * k) }, 3.2f * k, 0.4f * k, rgb(90, 90, 95), 0.25f * fade, false);
        }
    }

    // choque
    float a = t - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        PointF hit(B.x - dir.x * halfB * 0.5f, B.y - dir.y * halfB * 0.4f); // de frente para quem veio
        if (a < 60.f) {
            cv.glow(hit, 20.f * k, WHITE, 0.55f * (1.f - a / 60.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - a / 60.f);
        }
        // onda achatada de frente para o golpe
        float ring = (5.f + 26.f * easeOut(v)) * k;
        cv.ring(hit, ring, 2.2f * k * (1.f - v) + 0.6f * k, WHITE, 0.75f * (1.f - v), 0.55f);
        // "amassado": arco de pressão do lado do impacto
        std::vector<PointF> arc;
        float base = std::atan2(-dir.y, -dir.x);
        for (int i = 0; i <= 8; ++i) {
            float ang = base - 0.9f + 1.8f * i / 8.f;
            float rr = (8.f + 10.f * easeOut(v)) * k;
            arc.emplace_back(hit.x + std::cos(ang) * rr, hit.y + std::sin(ang) * rr * 0.8f);
        }
        cv.polyline(arc, 2.f * k, WHITE, 0.8f * (1.f - v));
        // poeira: anel de nuvens abrindo nos pés do alvo (mais forte para a frente do golpe) e subindo
        for (int i = 0; i < 12; ++i) {
            float u = clamp01((a - (i % 3) * 20.f) / 700.f);
            if (u <= 0.f) continue;
            float ang = i / 12.f * 2.f * PI;
            float push = 0.6f + 0.6f * std::max(0.f, std::cos(ang) * dir.x + std::sin(ang) * dir.y);
            PointF p(feetB.x + std::cos(ang) * (4.f + 18.f * easeOut(u)) * k * push,
                     feetB.y + std::sin(ang) * (2.f + 9.f * easeOut(u)) * k * push - u * 8.f * k);
            cv.cloud(p, (5.f + 10.f * u) * k, i + u * 1.5f, i, rgb(196, 184, 164), 0.6f * bump(std::min(1.f, u * 1.3f)), false);
        }
        burst(cv, Mat::Ground, fx.color, PointF(feetB.x, feetB.y - 3.f * k), fx.seed + 5, a, 6, 520.f, 0.08f, 1.6f, 0.6f, feetB.y);
    }
}

// Ember: três brasas pequenas cuspidas em sequência, cada uma uma bolinha de fogo com cauda de chama que voa em arco baixo
// e estoura no alvo em faíscas, labareda curta e fumacinha; o chão do alvo fica chamuscado
void drawEmber(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k();
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(140.f, L / k * 1.6f);
    const PointF feetB(B.x, B.y + halfB);
    scorch(cv, PointF(feetB.x, feetB.y - 1.f * k), 9.f * k, clamp01((t - travel) / 120.f) * clamp01((fx.duration - t) / 300.f), fx.seed);
    // faísca na boca a cada cuspida
    for (int e = 0; e < 3; ++e) {
        float start = e * 110.f;
        float a = t - start;
        if (a < 0.f) continue;
        if (a < 60.f) cv.glow(A, 9.f * k, rgb(255, 170, 60), 0.7f * (1.f - a / 60.f));
        // cada brasa sai um pouco desviada e cai no alvo em pontos diferentes
        PointF target(B.x + srnd(fx.seed, e, 1) * halfB * 0.5f, B.y + srnd(fx.seed, e, 2) * halfB * 0.4f);
        float arc = std::min(L * 0.12f, 10.f * k) * (0.6f + 0.6f * rnd(fx.seed, e, 3));
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            PointF p = lerp(A, target, u);
            p.y -= std::sin(u * PI) * arc;
            return p;
        };
        if (a < travel) {
            PointF p = at(a);
            comet(cv, trailPath(at, a, 12.f, 9), 18.f * k, flameColor(0.4f), flameColor(0.7f), flameColor(0.95f), 1.f);
            cv.flame(p, 7.f * k, 12.f * k, std::atan2(d.y, d.x) + PI * 0.5f, flameColor(0.8f), 0.95f);
            cv.flame(p, 4.f * k, 7.f * k, std::atan2(d.y, d.x) + PI * 0.5f, flameColor(1.f), 0.8f);
            cv.glow(p, 12.f * k, rgb(255, 140, 40), 0.55f);
            cv.glow(p, 3.5f * k, rgb(255, 245, 210), 1.f);
            cv.light(p, rgb(255, 140, 50), 2);
            continue;
        }
        // estouro
        float h = a - travel;
        if (h > 600.f) continue;
        float v = clamp01(h / 260.f);
        if (h < 60.f) cv.glow(target, 24.f * k, rgb(255, 180, 90), 0.7f * (1.f - h / 60.f));
        for (int j = 0; j < 5; ++j) {
            float u = clamp01(h / (260.f + 60.f * j));
            PointF fp(target.x + srnd(fx.seed, e * 9 + j, 4) * 9.f * k, target.y + 5.f * k - u * 18.f * k);
            cv.flame(fp, (8.f - j * 0.8f) * k * (1.f - u * 0.4f), (14.f - j) * k, srnd(fx.seed, e * 9 + j, 5) * 0.3f,
                     flameColor(0.85f - u * 0.6f), (1.f - u));
        }
        for (int j = 0; j < 2; ++j) {
            float u = clamp01((h - 60.f) / 520.f);
            if (u <= 0.f) continue;
            PointF sp(target.x + srnd(fx.seed, e * 5 + j, 6) * 5.f * k, target.y - 6.f * k - u * 16.f * k);
            cv.cloud(sp, (3.f + 6.f * u) * k, j + u, j, rgb(55, 50, 48), 0.35f * bump(u), false);
        }
        cv.sparks(target, fx.seed + e * 31u, 6, h, 360.f, 0.12f, rgb(255, 170, 70), 0.55f);
        cv.light(target, rgb(255, 130, 40), (int)(4 * (1.f - v)));
    }
}

// Vine Whip: dois cipós saem da criatura em curva, a ponta faz um laço e estala no alvo (chicotada), voam folhas e fica
// um corte verde; depois os cipós recolhem
void drawVineWhip(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const Color vine = rgb(60, 140, 45), vineDark = rgb(35, 90, 30), vineLight = rgb(140, 210, 90);
    const float strike = 200.f, retract = 420.f;
    for (int v = 0; v < 2; ++v) {
        float side = v == 0 ? -1.f : 1.f;
        float start = v * 90.f;
        float a = t - start;
        if (a < 0.f) continue;
        // alcance do cipó: estica até o alvo, fica um instante e recolhe
        float reach = a < strike ? easeOut(a / strike) : (a < retract ? 1.f : clamp01(1.f - (a - retract) / 220.f));
        if (reach <= 0.01f) continue;
        // curva: arco para o lado, com uma onda que corre pelo cipó (o chicote)
        auto at = [&](float u) {
            float bow = std::sin(u * PI) * L * 0.28f * side;
            float wave = std::sin(u * 9.f - a * 0.03f) * 3.f * k * u;
            float snap = a < strike ? 0.f : std::sin(u * PI) * 6.f * k * side * clamp01(1.f - (a - strike) / 120.f);
            return PointF(A.x + d.x * u + perp.x * (bow + wave + snap), A.y + d.y * u + perp.y * (bow + wave + snap));
        };
        std::vector<PointF> pts;
        const int segs = 16;
        for (int i = 0; i <= segs; ++i)
            pts.push_back(at(reach * i / segs));
        std::reverse(pts.begin(), pts.end()); // ponta primeiro (afina na ponta)
        std::vector<float> wDark, wMid, wLight;
        for (int i = 0; i <= segs; ++i) {
            float u = (float)(segs - i) / segs; // 0 na base, 1 na ponta
            float w = (9.f - 6.f * u) * k;
            wDark.push_back(w);
            wMid.push_back(w * 0.72f);
            wLight.push_back(w * 0.25f);
        }
        softStrip(cv, pts, wDark, vineDark, 0.95f);
        softStrip(cv, pts, wMid, vine, 0.95f);
        std::vector<PointF> lit(pts);
        for (auto& p : lit) p.y -= 1.f * k;
        softStrip(cv, lit, wLight, vineLight, 0.8f);
        // folhinhas presas no cipó
        for (int i = 2; i < segs; i += 4) {
            PointF p = pts[i];
            float ang = std::atan2(pts[i + 1].y - p.y, pts[i + 1].x - p.x) + side * 0.9f;
            PointF leaf(p.x + std::cos(ang) * 3.f * k, p.y + std::sin(ang) * 3.f * k);
            piece(cv, Mat::Grass, leaf, 2.2f * k, ang, 1.f, 1.f, fx.color, fx.seed, i);
        }
        // estalo na ponta quando chega
        float h = a - strike;
        if (h >= 0.f && h < 500.f) {
            PointF tip = at(1.f);
            float u = clamp01(h / 300.f);
            if (h < 50.f) cv.glow(tip, 14.f * k, rgb(220, 255, 180), 0.7f * (1.f - h / 50.f));
            cv.ring(tip, (3.f + 12.f * easeOut(u)) * k, 1.6f * k, WHITE, 0.7f * (1.f - u), 0.7f);
            // corte verde no alvo
            float cut = clamp01(1.f - h / 450.f);
            PointF c0(tip.x - perp.x * 14.f * k - dir.x * 5.f * k, tip.y - perp.y * 14.f * k + 6.f * k * side);
            PointF c1(tip.x + perp.x * 14.f * k + dir.x * 5.f * k, tip.y + perp.y * 14.f * k - 6.f * k * side);
            cv.taper({ c1, lerp(c0, c1, 0.5f), c0 }, 7.f * k, 0.8f * k, rgb(160, 255, 120), 0.8f * cut);
            cv.taper({ c1, c0 }, 2.4f * k, 0.4f * k, WHITE, 0.9f * cut);
            burst(cv, Mat::Grass, fx.color, tip, fx.seed + v * 7u, h, 7, 600.f, 0.07f, 2.2f, 0.4f);
        }
    }
}

// Thunder Shock: estática crepitando em volta do corpo por um instante (arcos curtos pulando no corpo e faíscas), depois
// três arcos finos e tremidos em leque até o fim do raio, com clarão e faíscas onde batem; tudo pisca
void drawThunderShock(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfA)
{
    const float k = cv.k();
    const Color yellow = fx.color;
    const float charge = 160.f;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    int frame = (int)(t / 40.f);
    // estática no corpo (antes e durante o disparo)
    float stat = clamp01(1.f - (t - 380.f) / 150.f);
    for (int i = 0; i < 5 && stat > 0.f; ++i) {
        if ((frame + i) % 2) continue;
        float a1 = rnd(fx.seed + frame, i, 1) * 2.f * PI, a2 = a1 + 0.8f + rnd(fx.seed + frame, i, 2) * 1.2f;
        float r = std::max(halfA, 10.f * k);
        PointF p1(A.x + std::cos(a1) * r * 0.9f, A.y + std::sin(a1) * r);
        PointF p2(A.x + std::cos(a2) * r * 0.9f, A.y + std::sin(a2) * r);
        drawLightning(cv, jagged(p1, p2, fx.seed + frame * 13u + i, 3.f * k, 5), yellow, stat, 0.3f);
    }
    cv.glow(A, std::max(halfA, 10.f * k) * 1.4f, yellow, 0.25f * stat * (frame % 2 ? 0.6f : 1.f));
    cv.light(A, yellow, (int)(3 * stat));
    if (t < charge) return;

    // três arcos em leque até o fim do raio
    float a = t - charge;
    float env = clamp01(1.f - (a - 180.f) / 160.f);
    for (int b = 0; b < 3; ++b) {
        if (((frame + b) % 3) == 2) continue; // pisca
        float spread = (b - 1) * 0.12f * L;
        PointF end(B.x + perp.x * spread, B.y + perp.y * spread);
        float reach = clamp01(a / 70.f);
        PointF tip = lerp(A, end, reach);
        std::vector<PointF> path = jagged(A, tip, fx.seed + frame * 7919u + b * 31u, std::min(L * 0.06f, 6.f * k), 10);
        cv.polyline(path, 9.f * k, yellow, 0.3f * env);
        cv.polyline(path, 3.f * k, mix(yellow, WHITE, 0.5f), 0.9f * env);
        cv.polyline(path, 1.2f * k, WHITE, env);
        if (reach >= 1.f) {
            cv.glow(end, 12.f * k, yellow, 0.6f * env);
            cv.glow(end, 4.f * k, WHITE, env);
        }
    }
    cv.sparks(B, fx.seed + 3u, 12, a - 60.f, 380.f, 0.15f, mix(yellow, WHITE, 0.4f), 0.5f);
    cv.groundLight(PointF(B.x, B.y + 14.f * k), 30.f * k, yellow, 0.3f * env);
    cv.light(B, yellow, (int)(6 * env));
}

// Scratch: três rasgos de garra riscando o alvo em sequência rápida (grossos no começo e afinando no fim, curvos), que
// ficam marcados um instante; clarão curto e lascas saindo do risco
void drawScratch(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B, float halfB)
{
    const float k = cv.k();
    const float size = std::max(halfB, 14.f * k) * 1.4f;
    const float ang = -0.95f + srnd(fx.seed, 0, 1) * 0.25f;
    const PointF dir(std::cos(ang), std::sin(ang)), n(-dir.y, dir.x);
    for (int c = 0; c < 3; ++c) {
        float start = c * 28.f;
        float draw = clamp01((t - start) / 70.f);
        float fade = clamp01(1.f - (t - start - 180.f) / 260.f);
        if (draw <= 0.f || fade <= 0.f) continue;
        float off = (c - 1) * size * 0.32f;
        std::vector<PointF> pts;
        const int segs = 10;
        for (int i = 0; i <= segs; ++i) {
            float u = draw * i / segs;
            float along = (u - 0.5f) * size * 1.9f;
            float curve = std::sin(u * PI) * size * 0.18f;
            pts.emplace_back(B.x + dir.x * along + n.x * (off + curve), B.y + dir.y * along + n.y * (off + curve));
        }
        // grosso no começo do risco e fino na ponta: marca escura por baixo, brilho avermelhado e o risco branco
        std::vector<float> wDark, wGlow, wCore;
        for (size_t i = 0; i < pts.size(); ++i) {
            float u = (float)i / (pts.size() - 1);
            float w = 1.f - u * 0.85f;
            wDark.push_back(8.f * k * w);
            wGlow.push_back(14.f * k * w);
            wCore.push_back(4.f * k * w);
        }
        softStrip(cv, pts, wDark, rgb(60, 20, 20), 0.55f * fade);
        std::reverse(pts.begin(), pts.end());
        std::reverse(pts.begin(), pts.end());
        {
            // as camadas que brilham vão como faixa somando luz (rawQuad com glow)
            const size_t n = pts.size();
            for (int layer = 0; layer < 2; ++layer) {
                const std::vector<float>& ws = layer == 0 ? wGlow : wCore;
                const Color c = layer == 0 ? rgb(255, 150, 120) : WHITE;
                const float al = (layer == 0 ? 0.5f : 1.f) * fade;
                for (size_t i = 0; i + 1 < n; ++i) {
                    PointF dd(pts[i + 1].x - pts[i].x, pts[i + 1].y - pts[i].y);
                    float len = std::max(0.001f, length(dd));
                    PointF nn(-dd.y / len, dd.x / len);
                    float h0 = ws[i] * 0.5f, h1 = ws[i + 1] * 0.5f;
                    const PointF q[4] = { { pts[i].x + nn.x * h0, pts[i].y + nn.y * h0 }, { pts[i + 1].x + nn.x * h1, pts[i + 1].y + nn.y * h1 },
                                          { pts[i].x - nn.x * h0, pts[i].y - nn.y * h0 }, { pts[i + 1].x - nn.x * h1, pts[i + 1].y - nn.y * h1 } };
                    const float alphas[4] = { al, al, al, al };
                    cv.rawQuad(q, CELL * 0.5f, 0.f, CELL * 0.5f, CELL, c, alphas, true);
                }
            }
        }
        if (draw >= 1.f && t - start < 140.f) {
            PointF tip = pts.back();
            cv.glow(tip, 7.f * k, WHITE, 0.7f * (1.f - (t - start - 70.f) / 70.f));
        }
    }
    if (t > 40.f) {
        cv.sparks(B, fx.seed, 8, t - 40.f, 300.f, 0.13f, rgb(255, 240, 220), 0.3f);
        burst(cv, Mat::Normal, fx.color, B, fx.seed + 3u, t - 40.f, 5, 420.f, 0.06f, 1.8f, 0.3f);
    }
}

// Quick Attack: investida relâmpago em zigue-zague (três trechos) com rastro de luz branca, vultos brilhantes pelo
// caminho e choque com estrela de faíscas
void drawQuickAttack(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfA, float halfB)
{
    const float k = cv.k();
    const float dash = 90.f;
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    // caminho em zigue-zague
    std::vector<PointF> zig = { A };
    for (int i = 1; i <= 3; ++i) {
        float u = i / 4.f;
        float side = (i % 2 ? 1.f : -1.f) * std::min(L * 0.18f, 16.f * k);
        zig.emplace_back(A.x + d.x * u + perp.x * side, A.y + d.y * u + perp.y * side);
    }
    zig.push_back(B);
    auto along = [&](float u) {
        float f = u * (zig.size() - 1);
        int i = std::min((int)f, (int)zig.size() - 2);
        return lerp(zig[i], zig[i + 1], f - i);
    };
    float head = clamp01(t / dash);
    float fade = clamp01(1.f - (t - dash) / 260.f);
    if (fade > 0.f) {
        std::vector<PointF> pts;
        for (int i = 0; i <= 24; ++i) pts.push_back(along(head * (1.f - i / 24.f)));
        cv.taper(pts, std::max(halfA, 8.f * k) * 0.9f, 2.f * k, rgb(220, 235, 255), 0.4f * fade);
        cv.taper(pts, 3.f * k, 0.6f * k, WHITE, 0.95f * fade);
        // vultos brilhantes nos cantos do zigue-zague
        for (size_t i = 1; i + 1 < zig.size(); ++i) {
            if ((float)i / (zig.size() - 1) > head) break;
            cv.glow(zig[i], std::max(halfA, 8.f * k) * 0.9f, WHITE, 0.35f * fade);
            cv.ring(zig[i], 5.f * k + (1.f - fade) * 10.f * k, 1.2f * k, WHITE, 0.6f * fade, 0.6f);
        }
    }
    float a = t - dash;
    if (a >= 0.f) {
        float v = clamp01(a / 320.f);
        PointF hit(B.x - dir.x * halfB * 0.4f, B.y - dir.y * halfB * 0.3f);
        if (a < 50.f) {
            cv.glow(hit, 22.f * k, WHITE, 0.7f * (1.f - a / 50.f));
            cv.glow(hit, 7.f * k, WHITE, 1.f - a / 50.f);
        }
        // estrela de faíscas
        for (int i = 0; i < 8; ++i) {
            float ang = i / 8.f * 2.f * PI + 0.2f;
            float r0 = (3.f + 6.f * easeOut(v)) * k, r1 = r0 + (i % 2 ? 7.f : 13.f) * k * (1.f - v);
            cv.taper({ PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0) },
                     0.4f * k, 2.2f * k, WHITE, 0.9f * (1.f - v));
        }
        cv.sparks(hit, fx.seed, 10, a, 320.f, 0.16f, rgb(230, 240, 255), 0.4f);
        cv.light(hit, WHITE, (int)(4 * (1.f - v)));
    }
}

// Gust: um redemoinho (funil de vento girando, aros de ar empilhados que abrem para cima) anda da criatura até o fim do
// alcance levando poeira e folhinhas, cresce no caminho e se desfaz no fim
void drawGustTornado(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float S)
{
    const float k = cv.k();
    const float travel = 620.f;
    const float u = easeOut(clamp01(t / travel));
    const float fade = clamp01(1.f - (t - travel) / 300.f);
    const float grow = clamp01(t / 150.f) * fade;
    PointF base = lerp(A, B, u);
    base.y += S * 0.3f; // pé do funil no chão
    const float H = (40.f + 22.f * u) * k;
    // sombra e poeira no chão
    cv.shade(base, 14.f * k * grow, 5.f * k * grow, rgb(0, 0, 0), 0.2f * grow);
    for (int i = 0; i < 6; ++i) {
        float ang = t * 0.012f + i * 1.05f;
        PointF p(base.x + std::cos(ang) * 12.f * k, base.y + std::sin(ang) * 4.f * k - 2.f * k);
        cv.cloud(p, 6.f * k, ang, i, rgb(205, 195, 178), 0.4f * grow, false);
    }
    // aros de vento empilhados, cada um girando (a parte de trás mais fraca)
    for (int r = 0; r < 7; ++r) {
        float h = r / 6.f;
        float radius = (7.f + 22.f * h * h + 6.f * h) * k;
        PointF c(base.x + std::sin(t * 0.01f + h * 3.f) * 4.f * k * h, base.y - H * h);
        const int segs = 16;
        float spin = t * 0.02f + r * 0.7f;
        for (int i = 0; i < segs; ++i) {
            float a0 = spin + (float)i / segs * 2.f * PI, a1 = spin + (float)(i + 1) / segs * 2.f * PI;
            PointF p0(c.x + std::cos(a0) * radius, c.y + std::sin(a0) * radius * 0.3f);
            PointF p1(c.x + std::cos(a1) * radius, c.y + std::sin(a1) * radius * 0.3f);
            float front = 0.5f + 0.5f * std::sin(a0); // a frente do aro (de baixo) mais forte
            if (i % 4 == 3) continue; // falhas no aro: parece ar, não arame
            cv.line(PointF(p0.x, p0.y + 1.f * k), PointF(p1.x, p1.y + 1.f * k), 3.f * k, rgb(110, 110, 120), 0.18f * front * grow, false);
            cv.line(p0, p1, 2.6f * k, WHITE, (0.35f + 0.6f * front) * grow, false);
        }
    }
    // folhinhas e poeira girando no funil
    for (int i = 0; i < 12; ++i) {
        float h = std::fmod(rnd(fx.seed, i, 1) + t / 700.f, 1.f);
        float radius = (7.f + 22.f * h * h) * k;
        float ang = t * 0.025f + rnd(fx.seed, i, 2) * 6.f;
        PointF p(base.x + std::cos(ang) * radius, base.y - H * h + std::sin(ang) * radius * 0.3f);
        if (i % 3 == 0)
            piece(cv, Mat::Grass, p, 1.8f * k, ang, grow, 1.f, fx.color, fx.seed, i);
        else
            cv.cloud(p, 2.f * k, ang, i, rgb(215, 205, 190), 0.6f * grow, false);
    }
}

// Confusion: ondas psíquicas onduladas saem da criatura até o alvo; o alvo fica envolto em aura cintilante com anéis de
// distorção girando e faíscas, e no fim um pulso psíquico
void drawConfusion(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k();
    const Color pink = fx.color, light = mix(fx.color, WHITE, 0.6f);
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float R = std::max(halfB, 12.f * k) * 1.3f;
    // ondas indo até o alvo: arcos ondulados viajando
    for (int w = 0; w < 4; ++w) {
        float u = (t - w * 90.f) / 320.f;
        if (u < 0.f || u > 1.f) continue;
        PointF c = lerp(A, B, u);
        std::vector<PointF> arc;
        float span = (12.f + 18.f * u) * k;
        for (int i = 0; i <= 10; ++i) {
            float s = (i / 10.f - 0.5f) * 2.f;
            float bulge = (1.f - s * s) * 5.f * k;
            float ripple = std::sin(s * 6.f + t * 0.03f) * 1.2f * k;
            arc.emplace_back(c.x + perp.x * s * span + dir.x * (bulge + ripple), c.y + perp.y * s * span + dir.y * (bulge + ripple));
        }
        cv.polyline(arc, 7.f * k, pink, 0.45f * bump(u));
        cv.polyline(arc, 2.2f * k, light, 0.95f * bump(u));
    }
    // aura no alvo
    float on = clamp01((t - 250.f) / 150.f) * clamp01((fx.duration - t) / 250.f);
    if (on > 0.f) {
        cv.glow(B, R * 1.5f, pink, 0.35f * on);
        for (int r = 0; r < 3; ++r) {
            float rr = R * (0.8f + 0.25f * r) * (1.f + 0.05f * std::sin(t * 0.02f + r));
            cv.ring(B, rr, 2.f * k, r == 1 ? light : pink, 0.6f * on, 0.9f, 0.1f, t * 0.015f * (r % 2 ? 1.f : -1.f) + r);
        }
        for (int i = 0; i < 10; ++i) {
            float ang = rnd(fx.seed, i, 3) * 2.f * PI + t * 0.008f * (i % 2 ? 1.f : -1.f);
            PointF p(B.x + std::cos(ang) * R * 1.1f, B.y + std::sin(ang) * R * 0.9f - std::fmod(t * 0.02f + i * 3.f, 10.f) * k);
            cv.glow(p, 2.4f * k, light, on);
        }
        cv.light(B, pink, (int)(4 * on));
    }
    // pulso no fim
    float pulse = t - 620.f;
    if (pulse > 0.f) {
        float v = clamp01(pulse / 300.f);
        cv.ring(B, R * (0.6f + 1.6f * easeOut(v)), 3.f * k * (1.f - v) + k, light, 1.f - v, 0.85f);
        if (pulse < 60.f) cv.glow(B, R * 1.4f, WHITE, 0.5f * (1.f - pulse / 60.f));
    }
}

// Bite (sombrio): uma mandíbula de sombra (fumaça escura em arco) com presas brancas abre em cima do alvo e fecha com
// força; no fechamento clarão vermelho escuro e um estouro de sombra
void drawDarkBite(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B, float halfB)
{
    const float k = cv.k();
    const float R = std::max(halfB, 14.f * k) * 1.7f;
    const float closeAt = 200.f;
    float open = t < 120.f ? easeOut(t / 120.f) : 1.f - easeIn(clamp01((t - 120.f) / (closeAt - 120.f)));
    float fade = clamp01(1.f - (t - closeAt - 120.f) / 200.f);
    if (fade > 0.f) {
        for (int jaw = 0; jaw < 2; ++jaw) {
            float sign = jaw == 0 ? -1.f : 1.f;
            float gap = (2.f + open * R * 0.7f) * sign;
            std::vector<PointF> arc;
            for (int i = 0; i <= 12; ++i) {
                float a = PI * (0.1f + 0.8f * i / 12.f);
                arc.emplace_back(B.x - std::cos(a) * R, B.y + gap + sign * std::sin(a) * R * 0.55f);
            }
            // a mandíbula: fumaça escura grossa e borda roxa
            for (size_t i = 0; i < arc.size(); i += 2)
                cv.cloud(arc[i], 9.f * k, i + t * 0.01f, (int)i, rgb(25, 12, 30), 0.8f * fade, false);
            cv.polyline(arc, 3.f * k, rgb(150, 60, 170), 0.55f * fade);
            // presas
            for (int i = 2; i <= 10; i += 2) {
                const PointF& p = arc[i];
                float len = (i == 2 || i == 10 ? 11.f : 8.f) * k;
                std::vector<PointF> fang = { PointF(p.x, p.y - sign * len), p };
                softStrip(cv, fang, { 0.6f * k, 4.5f * k }, WHITE, fade);
            }
        }
    }
    float a = t - closeAt;
    if (a >= 0.f) {
        float v = clamp01(a / 420.f);
        if (a < 70.f) cv.glow(B, R * 1.6f, rgb(200, 40, 60), 0.6f * (1.f - a / 70.f));
        for (int i = 0; i < 10; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            float dist = easeOut(v) * R * (0.6f + 0.6f * rnd(fx.seed, i, 2));
            PointF p(B.x + std::cos(ang) * dist, B.y + std::sin(ang) * dist * 0.7f - v * 6.f * k);
            cv.cloud(p, (4.f + 7.f * v) * k, ang + v, i, rgb(30, 15, 35), 0.6f * (1.f - v), false);
        }
        cv.ring(B, R * (0.5f + easeOut(v)), 2.f * k, rgb(170, 70, 190), 0.6f * (1.f - v), 0.8f);
    }
}

// Razor Leaf: folhas afiadas girando em leque, cada uma com rastro fino, cruzam até o fim do alcance cortando (riscos
// verdes) e se espalham
void drawRazorLeaf(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k();
    const PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const int leaves = 12;
    for (int i = 0; i < leaves; ++i) {
        float start = i * 30.f;
        float a = t - start;
        float travel = 300.f + 80.f * rnd(fx.seed, i, 1);
        if (a < 0.f) continue;
        float lane = srnd(fx.seed, i, 2) * 0.45f;
        auto at = [&](float ms) {
            float u = clamp01(ms / travel);
            float curve = std::sin(u * PI) * 8.f * k * srnd(fx.seed, i, 3);
            return PointF(A.x + d.x * u + perp.x * (lane * L * u + curve), A.y + d.y * u + perp.y * (lane * L * u + curve));
        };
        if (a < travel) {
            PointF p = at(a);
            cv.taper(trailPath(at, a, 14.f, 7), 4.f * k, 0.4f * k, rgb(170, 240, 120), 0.7f);
            float spin = a * 0.04f + i;
            piece(cv, Mat::Grass, p, 5.5f * k, spin, 1.f, 1.f, fx.color, fx.seed, i);
            cv.glow(p, 3.f * k, rgb(200, 255, 160), 0.3f);
            continue;
        }
        // corte onde a folha chega e a folha caindo girando
        float h = a - travel;
        if (h > 520.f) continue;
        PointF end = at(travel);
        float cut = clamp01(1.f - h / 260.f);
        float ca = std::atan2(dir.y, dir.x) + PI * 0.5f + srnd(fx.seed, i, 4) * 0.6f;
        PointF c0(end.x + std::cos(ca) * 7.f * k, end.y + std::sin(ca) * 7.f * k), c1(end.x - std::cos(ca) * 7.f * k, end.y - std::sin(ca) * 7.f * k);
        softStrip(cv, std::vector<PointF>{ c0, end, c1 }, { 0.6f * k, 4.f * k, 0.6f * k }, rgb(170, 255, 130), 0.85f * cut);
        PointF fall(end.x + dir.x * h * 0.02f * k + std::sin(h * 0.02f + i) * 4.f * k, end.y + h * 0.03f * k);
        piece(cv, Mat::Grass, fall, 4.5f * k, h * 0.01f + i, clamp01(1.f - h / 520.f), 1.f, fx.color, fx.seed, i);
    }
}

// Peck: três bicadas rápidas: uma cunha afiada (bico de luz) entra no alvo vindo de quem bica, com estalo e penas soltas
void drawPeck(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.7f; // golpe pequeno: maior para aparecer no mapa
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    for (int j = 0; j < 3; ++j) {
        float a = t - j * 110.f;
        if (a < 0.f || a > 320.f) continue;
        PointF hit(B.x + perp.x * srnd(fx.seed, j, 1) * halfB * 0.4f, B.y + perp.y * srnd(fx.seed, j, 1) * halfB * 0.4f - srnd(fx.seed, j, 2) * 4.f * k);
        float thrust = a < 60.f ? easeOut(a / 60.f) : clamp01(1.f - (a - 60.f) / 120.f);
        float len = 26.f * k;
        PointF tip(hit.x - dir.x * (1.f - thrust) * 10.f * k, hit.y - dir.y * (1.f - thrust) * 10.f * k);
        PointF back(tip.x - dir.x * len, tip.y - dir.y * len);
        std::vector<PointF> beak = { tip, lerp(tip, back, 0.5f), back };
        softStrip(cv, beak, { 0.5f * k, 6.f * k, 9.f * k }, rgb(255, 210, 120), 0.6f * thrust);
        softStrip(cv, beak, { 0.3f * k, 2.5f * k, 4.f * k }, WHITE, 0.9f * thrust);
        if (a > 55.f) {
            float h = a - 55.f;
            float v = clamp01(h / 200.f);
            if (h < 40.f) cv.glow(hit, 12.f * k, WHITE, 0.7f * (1.f - h / 40.f));
            for (int i = 0; i < 5; ++i) {
                float ang = std::atan2(-dir.y, -dir.x) + srnd(fx.seed, j * 7 + i, 3) * 1.3f;
                float r0 = 3.f * k + easeOut(v) * 5.f * k, r1 = r0 + 6.f * k * (1.f - v);
                cv.taper({ PointF(hit.x + std::cos(ang) * r1, hit.y + std::sin(ang) * r1), PointF(hit.x + std::cos(ang) * r0, hit.y + std::sin(ang) * r0) },
                         0.3f * k, 1.6f * k, WHITE, 0.9f * (1.f - v));
            }
        }
    }
    // penas soltas caindo devagar, balançando
    for (int i = 0; i < 6; ++i) {
        float a = t - 60.f - i * 40.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 700.f);
        PointF p(B.x + srnd(fx.seed, i, 4) * 12.f * k + std::sin(a * 0.012f + i) * 5.f * k, B.y - 4.f * k + u * 16.f * k);
        float sway = std::sin(a * 0.012f + i) * 0.8f;
        cv.disc(p, 1.4f * k, 4.f * k, sway, WHITE, 0.9f * (1.f - u));
        cv.line(PointF(p.x - std::sin(sway) * 3.f * k, p.y + std::cos(sway) * 3.f * k), PointF(p.x + std::sin(sway) * 3.f * k, p.y - std::cos(sway) * 3.f * k),
                0.5f * k, rgb(180, 180, 190), 0.8f * (1.f - u), false);
    }
}

// Poison Sting: um ferrão roxo disparado em linha reta crava no alvo, espirra gotas de veneno e solta bolhas roxas
void drawPoisonSting(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.9f; // golpe pequeno: maior para aparecer no mapa
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    const float travel = std::max(70.f, L / k * 0.8f);
    const Color purple = rgb(170, 70, 200), dark = rgb(80, 20, 100);
    PointF hit(B.x - dir.x * halfB * 0.3f, B.y - dir.y * halfB * 0.2f);
    float u = clamp01(t / travel);
    PointF tip = lerp(A, hit, u);
    if (t < travel + 220.f) {
        float stay = clamp01(1.f - (t - travel - 120.f) / 100.f);
        PointF back(tip.x - dir.x * 14.f * k, tip.y - dir.y * 14.f * k);
        std::vector<PointF> needle = { tip, lerp(tip, back, 0.4f), back };
        softStrip(cv, needle, { 0.4f * k, 3.f * k, 4.f * k }, dark, stay);
        softStrip(cv, needle, { 0.2f * k, 1.2f * k, 1.6f * k }, purple, stay);
        if (t < travel)
            cv.taper(trailPath([&](float ms) { return lerp(A, hit, clamp01(ms / travel)); }, t, 10.f, 6), 3.f * k, 0.3f * k, purple, 0.5f);
        cv.glow(PointF(tip.x - dir.x * 2.f * k, tip.y - dir.y * 2.f * k), 1.6f * k, WHITE, 0.8f * stay);
    }
    float a = t - travel;
    if (a >= 0.f) {
        float v = clamp01(a / 300.f);
        if (a < 50.f) cv.glow(hit, 12.f * k, purple, 0.7f * (1.f - a / 50.f));
        cv.ring(hit, (2.f + 10.f * easeOut(v)) * k, 1.2f * k, rgb(220, 160, 240), 0.8f * (1.f - v), 0.8f);
        burst(cv, Mat::Poison, fx.color, hit, fx.seed, a, 8, 480.f, 0.07f, 1.6f, 0.5f);
        for (int i = 0; i < 5; ++i) {
            float b = std::fmod(a / 500.f + i / 5.f, 1.f);
            if (a < i * 60.f) continue;
            PointF p(hit.x + srnd(fx.seed, i, 5) * 8.f * k, hit.y - b * 18.f * k);
            piece(cv, Mat::Poison, p, (1.5f + 1.5f * b) * k, 0.f, (1.f - b) * clamp01(1.f - (a - 500.f) / 200.f), 1.f, fx.color, fx.seed, i);
        }
    }
}

// Bubble: bolhas translúcidas de vários tamanhos saem em cone flutuando e balançando, com brilho iridescente na borda e
// reflexo, e estouram no fim (anelzinho e gotículas)
void drawBubbles(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B)
{
    const float k = cv.k() * 1.5f; // golpe pequeno: maior para aparecer no mapa
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    for (int i = 0; i < 22; ++i) {
        float birth = i * 22.f;
        float life = 520.f + 180.f * rnd(fx.seed, i, 1);
        float a = t - birth;
        if (a < 0.f) continue;
        float u = a / life;
        float r = (2.5f + 4.5f * rnd(fx.seed, i, 2)) * k;
        float lane = srnd(fx.seed, i, 3) * 0.45f;
        float reach = 0.55f + 0.45f * rnd(fx.seed, i, 4);
        float pu = easeOut(std::min(u, 1.f)) * reach;
        PointF p(A.x + d.x * pu + perp.x * (lane * L * pu + std::sin(a * 0.012f + i) * 3.f * k),
                 A.y + d.y * pu + perp.y * (lane * L * pu) - std::sin(a * 0.008f + i) * 3.f * k - u * 4.f * k);
        if (u < 1.f) {
            float wob = 1.f + 0.08f * std::sin(a * 0.03f + i);
            cv.disc(p, r * wob, r / wob, 0.f, rgb(140, 200, 255), 0.18f);
            cv.ring(p, r * 0.92f, 0.9f * k, rgb(200, 235, 255), 0.75f, 1.f / (wob * wob), 0.f, 0.f, false);
            // borda iridescente (um arco colorido girando) e reflexo
            float ha = a * 0.004f + i;
            cv.ring(p, r * 0.85f, 0.6f * k, hue(ha), 0.35f, 1.f);
            cv.glow(PointF(p.x - r * 0.35f, p.y - r * 0.4f), r * 0.35f, WHITE, 0.9f);
            continue;
        }
        // estouro
        float h = a - life;
        if (h > 200.f) continue;
        float v = h / 200.f;
        cv.ring(p, r * (1.f + v), 0.8f * k, WHITE, 0.8f * (1.f - v), 1.f);
        for (int j = 0; j < 4; ++j) {
            float ang = j * PI * 0.5f + i;
            PointF q(p.x + std::cos(ang) * r * (1.f + 1.5f * v), p.y + std::sin(ang) * r * (1.f + 1.5f * v) + v * v * 4.f * k);
            cv.disc(q, 0.7f * k, 0.9f * k, 0.f, rgb(200, 235, 255), 1.f - v);
        }
    }
}

// Rock Throw: uma pedra é arrancada do chão perto da criatura (poeira), sobe e voa em arco alto girando com sombra no
// chão, e se espatifa no alvo: poeira, lascas quicando e marca no chão
void drawRockThrow(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float S)
{
    const float k = cv.k() * 1.5f; // golpe pequeno: maior para aparecer no mapa
    const PointF groundA(A.x + 6.f * k, A.y + S * 0.3f), groundB(B.x, B.y + S * 0.3f);
    const float lift = 140.f, travel = 360.f;
    const Color rock = rgb(125, 112, 95);
    auto drawRock = [&](const PointF& p, float spin, float scale) {
        float r = 7.f * k * scale;
        cv.disc(p, r * 1.15f, r * 0.9f, spin, rock, 1.f);
        cv.disc(PointF(p.x + r * 0.3f, p.y + r * 0.2f), r * 0.8f, r * 0.6f, spin + 1.f, darker(rock, 0.7f), 1.f);
        cv.disc(PointF(p.x - r * 0.3f, p.y - r * 0.35f), r * 0.5f, r * 0.3f, spin, mix(rock, WHITE, 0.35f), 0.8f);
    };
    if (t < lift) {
        float u = easeOut(t / lift);
        PointF p(groundA.x, groundA.y - u * 16.f * k);
        cv.shade(groundA, 8.f * k, 3.f * k, rgb(0, 0, 0), 0.3f);
        for (int i = 0; i < 4; ++i) {
            float ang = i * 1.6f;
            cv.cloud(PointF(groundA.x + std::cos(ang) * 8.f * k * u, groundA.y - 2.f * k - u * 4.f * k), 5.f * k, ang, i, rgb(175, 155, 125), 0.4f * (1.f - u * 0.5f), false);
        }
        drawRock(p, t * 0.01f, 1.f);
        return;
    }
    float a = t - lift;
    if (a < travel) {
        float u = a / travel;
        PointF start(groundA.x, groundA.y - 16.f * k);
        PointF p = lerp(start, B, u);
        p.y -= std::sin(u * PI) * 34.f * k;
        PointF g = lerp(groundA, groundB, u);
        cv.shade(g, 8.f * k * (0.6f + 0.4f * u), 3.f * k, rgb(0, 0, 0), 0.3f);
        cv.taper(trailPath([&](float ms) {
                     float uu = clamp01(ms / travel);
                     PointF q = lerp(start, B, uu);
                     q.y -= std::sin(uu * PI) * 34.f * k;
                     return q;
                 }, a, 14.f, 6), 6.f * k, 0.5f * k, WHITE, 0.25f);
        drawRock(p, a * 0.02f, 1.f);
        return;
    }
    float h = a - travel;
    float v = clamp01(h / 500.f);
    cv.shade(groundB, 16.f * k, 6.f * k, rgb(60, 50, 40), 0.35f * clamp01((fx.duration - t) / 300.f));
    if (h < 50.f) cv.glow(B, 16.f * k, WHITE, 0.5f * (1.f - h / 50.f));
    for (int i = 0; i < 8; ++i) {
        float ang = i / 8.f * 2.f * PI;
        PointF p(groundB.x + std::cos(ang) * (4.f + 16.f * easeOut(v)) * k, groundB.y + std::sin(ang) * (2.f + 7.f * easeOut(v)) * k - v * 8.f * k);
        cv.cloud(p, (5.f + 8.f * v) * k, ang + v, i, rgb(180, 160, 130), 0.55f * bump(std::min(1.f, v * 1.3f)), false);
    }
    burst(cv, Mat::Rock, fx.color, PointF(B.x, B.y - 2.f * k), fx.seed, h, 10, 600.f, 0.1f, 2.4f, 0.7f, groundB.y);
}

// Mud-Slap: bolas de lama arremessadas (marrom com brilho úmido) que esborracham no alvo: respingos grudados que
// escorrem um pouco e gotas de lama voando
void drawMudSlap(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.6f; // golpe pequeno: maior para aparecer no mapa
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const float travel = std::max(140.f, L / k * 1.3f);
    const Color mud = rgb(95, 70, 45), mudDark = rgb(60, 42, 28), shine = rgb(190, 160, 120);
    for (int j = 0; j < 3; ++j) {
        float a = t - j * 70.f;
        if (a < 0.f) continue;
        PointF target(B.x + srnd(fx.seed, j, 1) * halfB * 0.6f, B.y + srnd(fx.seed, j, 2) * halfB * 0.5f);
        if (a < travel) {
            float u = a / travel;
            PointF p = lerp(A, target, u);
            p.y -= std::sin(u * PI) * 12.f * k;
            float r = (4.f + 1.5f * j) * k;
            cv.disc(p, r * 1.2f, r * 0.9f, a * 0.01f, mud, 1.f);
            cv.disc(PointF(p.x - r * 0.3f, p.y - r * 0.3f), r * 0.4f, r * 0.25f, 0.f, shine, 0.8f);
            continue;
        }
        float h = a - travel;
        float stay = clamp01(1.f - (h - 350.f) / 300.f);
        if (stay <= 0.f) continue;
        // respingo grudado: borrão irregular com pingos em volta, escorrendo
        float drip = std::min(h, 400.f) * 0.012f * k;
        for (int s = 0; s < 5; ++s) {
            float ang = rnd(fx.seed, j * 9 + s, 3) * 2.f * PI;
            float dist = (s == 0 ? 0.f : (3.f + 4.f * rnd(fx.seed, j * 9 + s, 4)) * k);
            PointF p(target.x + std::cos(ang) * dist, target.y + std::sin(ang) * dist * 0.8f + (s == 0 ? drip : 0.f));
            float r = (s == 0 ? 5.f : 1.8f) * k;
            cv.disc(p, r * 1.2f, r, ang, s == 0 ? mud : mudDark, 0.95f * stay);
        }
        cv.disc(PointF(target.x, target.y + drip * 2.f), 1.4f * k, 2.4f * k + drip, 0.f, mudDark, 0.9f * stay);
        cv.disc(PointF(target.x - 1.5f * k, target.y - 1.5f * k), 1.6f * k, 0.8f * k, 0.f, shine, 0.6f * stay);
        // gotas voando no impacto
        for (int i = 0; i < 5; ++i) {
            float u = clamp01(h / 380.f);
            if (u >= 1.f) break;
            float ang = std::atan2(-d.y, -d.x) + srnd(fx.seed, j * 5 + i, 5) * 1.4f;
            float sp = (10.f + 10.f * rnd(fx.seed, j * 5 + i, 6)) * k;
            PointF p(target.x + std::cos(ang) * sp * u, target.y + std::sin(ang) * sp * u + 14.f * k * u * u);
            cv.disc(p, 1.2f * k, 1.f * k, 0.f, mud, 1.f - u);
        }
    }
}

// energia vital sendo puxada do alvo até quem drena: esferas de luz em correntes curvas (Leech Life vermelho, Absorb verde)
void drainFlow(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, const Color& c, float start, float span)
{
    const float k = cv.k();
    PointF d(A.x - B.x, A.y - B.y);
    const float L = std::max(1.f, length(d));
    const PointF perp(-d.y / L, d.x / L);
    for (int i = 0; i < 14; ++i) {
        float birth = start + rnd(fx.seed, i, 10) * span;
        float a = t - birth;
        float life = 420.f;
        if (a < 0.f || a > life) continue;
        float u = easeIn(a / life);
        float curve = std::sin(u * PI) * srnd(fx.seed, i, 11) * L * 0.35f;
        auto at = [&](float ms) {
            float uu = easeIn(clamp01(ms / life));
            float cc = std::sin(uu * PI) * srnd(fx.seed, i, 11) * L * 0.35f;
            return PointF(B.x + d.x * uu + perp.x * cc, B.y + d.y * uu + perp.y * cc);
        };
        PointF p(B.x + d.x * u + perp.x * curve, B.y + d.y * u + perp.y * curve);
        cv.taper(trailPath(at, a, 14.f, 5), 4.f * k, 0.4f * k, c, 0.6f);
        cv.glow(p, 4.f * k, c, 0.8f);
        cv.glow(p, 1.6f * k, WHITE, 1.f);
    }
    // quem drena brilha quando a energia chega
    float glow = clamp01((t - start - 300.f) / 200.f) * clamp01((fx.duration - t) / 300.f);
    cv.glow(A, 18.f * k, c, 0.35f * glow);
    for (int i = 0; i < 6; ++i) {
        float u = std::fmod(t / 600.f + i / 6.f, 1.f);
        cv.glow(PointF(A.x + srnd(fx.seed, i, 12) * 10.f * k, A.y + 6.f * k - u * 20.f * k), 2.f * k, mix(c, WHITE, 0.5f), bump(u) * glow);
    }
    cv.light(A, c, (int)(3 * glow));
}

// Leech Life: picada de ferrão (agulhinha entra e sai) e depois a energia vital vermelha é sugada do alvo de volta
void drawLeechLife(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k();
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L);
    float stab = t < 90.f ? easeOut(t / 90.f) : clamp01(1.f - (t - 90.f) / 120.f);
    if (stab > 0.f) {
        PointF tip(B.x - dir.x * (1.f - stab) * 8.f * k, B.y - dir.y * (1.f - stab) * 8.f * k);
        PointF back(tip.x - dir.x * 18.f * k, tip.y - dir.y * 18.f * k);
        softStrip(cv, { tip, back }, { 0.4f * k, 3.f * k }, rgb(90, 110, 30), stab);
        if (t > 80.f && t < 140.f) cv.glow(B, 12.f * k, rgb(255, 80, 80), 0.6f);
    }
    float red = clamp01((t - 90.f) / 100.f) * clamp01((fx.duration - t) / 300.f);
    cv.glow(B, std::max(halfB, 12.f * k) * 1.3f, rgb(255, 60, 70), 0.25f * red);
    drainFlow(cv, fx, t, A, B, rgb(255, 80, 90), 120.f, 380.f);
}

// Absorb: o alvo fica envolto em brilho verde e esferas de vida saem dele em correntes curvas até quem absorve
void drawAbsorb(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k();
    float on = clamp01(t / 150.f) * clamp01((fx.duration - t) / 300.f);
    float R = std::max(halfB, 12.f * k) * 1.3f;
    cv.glow(B, R * 1.3f, rgb(120, 255, 120), 0.3f * on);
    for (int i = 0; i < 8; ++i) {
        float u = std::fmod(t / 500.f + i / 8.f, 1.f);
        float ang = i / 8.f * 2.f * PI;
        PointF p(B.x + std::cos(ang) * R * (1.f - u), B.y + std::sin(ang) * R * (1.f - u) * 0.8f);
        cv.glow(p, 2.f * k, rgb(200, 255, 170), bump(u) * on);
    }
    drainFlow(cv, fx, t, A, B, rgb(120, 255, 110), 100.f, 450.f);
}

// Wing Attack: duas lâminas de vento em meia-lua (bordas de pena) varrem o alvo em sentidos cruzados, com linhas de
// vento e penas soltas
void drawWingAttack(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.6f; // golpe pequeno: maior para aparecer no mapa
    const float R = std::max(halfB, 14.f * k) * 1.5f;
    for (int w = 0; w < 2; ++w) {
        float a = t - w * 120.f;
        float sweep = clamp01(a / 130.f);
        float fade = clamp01(1.f - (a - 150.f) / 200.f);
        if (a < 0.f || fade <= 0.f) continue;
        float sign = w == 0 ? 1.f : -1.f;
        float base = (w == 0 ? -2.4f : -0.7f);
        std::vector<PointF> arc;
        const int segs = 14;
        float from = base, to = base + sign * 2.2f * sweep;
        for (int i = 0; i <= segs; ++i) {
            float ang = to + (from - to) * i / segs; // ponta (mais nova) primeiro
            arc.emplace_back(B.x + std::cos(ang) * R, B.y + std::sin(ang) * R * 0.7f);
        }
        std::vector<float> wide, thin;
        for (int i = 0; i <= segs; ++i) {
            float u = (float)i / segs;
            wide.push_back((2.f + 10.f * std::sin(u * PI)) * k);
            thin.push_back((0.8f + 3.f * std::sin(u * PI)) * k);
        }
        softStrip(cv, arc, wide, rgb(170, 160, 240), 0.45f * fade);
        softStrip(cv, arc, thin, WHITE, fade);
        {
            // brilho somando por cima, para a lâmina aparecer em chão claro
            std::vector<PointF> head(arc.begin(), arc.begin() + std::min<size_t>(arc.size(), 9));
            cv.taper(head, 8.f * k, 1.f * k, rgb(190, 170, 255), 0.6f * fade);
        }
        // bordas de pena: riscos curtos saindo da lâmina
        for (int i = 2; i < segs; i += 2) {
            PointF p = arc[i];
            PointF out(p.x - B.x, p.y - B.y);
            float len = std::max(1.f, length(out));
            cv.taper({ PointF(p.x + out.x / len * 6.f * k, p.y + out.y / len * 6.f * k), p }, 0.3f * k, 1.6f * k, WHITE, 0.7f * fade);
        }
    }
    for (int i = 0; i < 7; ++i) {
        float a = t - 100.f - i * 30.f;
        if (a < 0.f) continue;
        float u = clamp01(a / 650.f);
        PointF p(B.x + srnd(fx.seed, i, 1) * 16.f * k + std::sin(a * 0.01f + i) * 6.f * k, B.y - 6.f * k + u * 18.f * k);
        float sway = std::sin(a * 0.012f + i) * 0.9f;
        cv.disc(p, 1.6f * k, 4.5f * k, sway, rgb(235, 230, 250), 0.9f * (1.f - u));
    }
}

// Karate Chop: a mão-faca desce na diagonal como uma lâmina de luz rápida, corta o alvo, choque achatado no chão e poeira
void drawKarateChop(FxCanvas& cv, const SpellFx& fx, float t, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.5f; // golpe pequeno: maior para aparecer no mapa
    const float R = std::max(halfB, 14.f * k) * 1.6f;
    const float fall = 100.f;
    const PointF start(B.x + R * 0.5f, B.y - R * 1.2f), end(B.x - R * 0.3f, B.y + R * 0.5f);
    float u = easeIn(clamp01(t / fall));
    float fade = clamp01(1.f - (t - fall - 120.f) / 200.f);
    if (fade > 0.f) {
        PointF head = lerp(start, end, u);
        std::vector<PointF> blade = { head, lerp(start, head, 0.6f), start };
        softStrip(cv, blade, { 3.f * k, 9.f * k, 1.f * k }, rgb(255, 170, 120), 0.5f * fade);
        softStrip(cv, blade, { 1.2f * k, 3.5f * k, 0.4f * k }, WHITE, fade);
    }
    float a = t - fall;
    if (a >= 0.f) {
        float v = clamp01(a / 450.f);
        PointF hit = lerp(start, end, 0.8f);
        if (a < 60.f) cv.glow(hit, 20.f * k, rgb(255, 200, 160), 0.7f * (1.f - a / 60.f));
        PointF ground(B.x, B.y + halfB);
        cv.ring(ground, (6.f + 30.f * easeOut(v)) * k, 3.f * k * (1.f - v) + k, WHITE, 0.7f * (1.f - v), 0.4f);
        cv.ring(hit, (4.f + 16.f * easeOut(v)) * k, 1.6f * k, rgb(255, 200, 170), 0.8f * (1.f - v), 0.8f);
        for (int i = 0; i < 6; ++i) {
            float ang = i / 6.f * 2.f * PI;
            PointF p(ground.x + std::cos(ang) * (6.f + 14.f * easeOut(v)) * k, ground.y + std::sin(ang) * 4.f * k - v * 6.f * k);
            cv.cloud(p, (4.f + 6.f * v) * k, ang, i, rgb(200, 190, 175), 0.5f * bump(std::min(1.f, v * 1.4f)), false);
        }
        cv.sparks(hit, fx.seed, 8, a, 320.f, 0.14f, rgb(255, 220, 190), 0.3f);
    }
}

// Lick: uma língua fantasma translúcida (rosa-arroxeada) se estica da criatura até o alvo, dá uma lambida (curva para
// cima), recolhe e deixa gosma roxa brilhando no alvo, com arrepios de fantasma (fumacinhas subindo)
void drawLick(FxCanvas& cv, const SpellFx& fx, float t, const PointF& A, const PointF& B, float halfB)
{
    const float k = cv.k() * 1.8f; // golpe pequeno: maior para aparecer no mapa
    PointF d(B.x - A.x, B.y - A.y);
    const float L = std::max(1.f, length(d));
    const PointF dir(d.x / L, d.y / L), perp(-dir.y, dir.x);
    const float out = 150.f, licking = 200.f, back = 180.f;
    float reach = t < out ? easeOut(t / out) : (t < out + licking ? 1.f : clamp01(1.f - (t - out - licking) / back));
    if (reach > 0.01f) {
        float lick = t > out && t < out + licking ? std::sin((t - out) / licking * PI) : 0.f;
        std::vector<PointF> pts;
        std::vector<float> ws;
        const int segs = 14;
        for (int i = 0; i <= segs; ++i) {
            float u = reach * (1.f - (float)i / segs); // ponta primeiro
            float wave = std::sin(u * 7.f - t * 0.02f) * 2.f * k;
            float curl = -lick * u * u * 14.f * k;
            pts.emplace_back(A.x + d.x * u + perp.x * wave, A.y + d.y * u + perp.y * wave + curl);
            float uu = (float)i / segs;
            ws.push_back((5.f + 4.f * uu) * k);
        }
        softStrip(cv, pts, ws, rgb(190, 70, 160), 0.8f);
        cv.taper(pts, 7.f * k, 3.f * k, rgb(230, 110, 200), 0.35f);
        std::vector<float> ws2(ws);
        for (auto& w : ws2) w *= 0.45f;
        std::vector<PointF> lit(pts);
        for (auto& p : lit) p.y -= 1.2f * k;
        softStrip(cv, lit, ws2, rgb(255, 170, 220), 0.6f);
        cv.glow(pts.front(), 5.f * k, rgb(230, 120, 200), 0.5f);
    }
    float a = t - out;
    if (a >= 0.f) {
        float stay = clamp01(1.f - (a - 500.f) / 300.f);
        float R = std::max(halfB, 12.f * k);
        cv.glow(B, R * 1.3f, rgb(170, 80, 200), 0.3f * stay);
        for (int i = 0; i < 5; ++i) {
            float ang = rnd(fx.seed, i, 1) * 2.f * PI;
            PointF p(B.x + std::cos(ang) * R * 0.5f, B.y + std::sin(ang) * R * 0.4f + std::min(a, 500.f) * 0.01f * k);
            cv.disc(p, 2.2f * k, 1.6f * k, ang, rgb(150, 60, 180), 0.6f * stay);
            cv.glow(PointF(p.x - 0.6f * k, p.y - 0.6f * k), 1.f * k, WHITE, 0.6f * stay);
        }
        for (int i = 0; i < 5; ++i) {
            float u = std::fmod(a / 600.f + i / 5.f, 1.f);
            PointF p(B.x + srnd(fx.seed, i, 2) * R, B.y - u * R * 1.8f);
            cv.cloud(p, (3.f + 4.f * u) * k, i + u, i, rgb(120, 70, 160), 0.45f * bump(u) * stay, false);
        }
    }
}

// ---------------------------------------------------------------- FX próprio de cada golpe (client/src/client/fxmoves)
// Cada golpe tem uma função fxMv_<id>(cv, fx, t, sc) num arquivo fxmoves/moves_NN.inc e uma linha no registro
// (fxmoves/registry.inc): nome (= id do golpe, "pk_..."), função, duração em ms e se é frontal (segue o lado em que a
// criatura está virada). O servidor manda o id do golpe como kind (lib/tamer_move_fx_custom.lua).
struct FxScene {
    PointF A;         // centro do corpo de quem usa o golpe
    PointF Atop;      // topo da cabeça de quem usa
    float halfA;      // meia altura do corpo de quem usa
    PointF B;         // centro do corpo do alvo (ou o fim do alcance, sem alvo)
    float halfB;      // meia altura do corpo do alvo
    PointF from;      // ponto de saída de golpe frontal (topo da cabeça quando a criatura olha para cima)
    PointF end;       // fim do alcance (golpe frontal: na direção em que a criatura está virada)
    float S;          // tamanho do sqm em pixels
    bool hasTarget;   // existe criatura alvo
    FxCanvas* body;   // canvas já escalado pelo tamanho do alvo (efeitos no corpo do alvo)
    FxCanvas* self;   // canvas já escalado pelo tamanho de quem usa (aura, buff, cura)
};
typedef void (*FxMoveFn)(FxCanvas& cv, const SpellFx& fx, float t, const FxScene& sc);
struct FxMoveEntry {
    const char* name;
    FxMoveFn fn;
    int duration;
    bool frontal;
};

#include "fxmoves/moves.inc"

const FxMoveEntry FX_MOVES[] = {
#include "fxmoves/registry.inc"
    { nullptr, nullptr, 0, false },
};

int findFxMove(const std::string& name)
{
    static std::map<std::string, int> index;
    if (index.empty()) {
        for (int i = 0; FX_MOVES[i].name; ++i)
            index[FX_MOVES[i].name] = i;
    }
    auto it = index.find(name);
    return it == index.end() ? -1 : it->second;
}

// ruído de valor (0..1) suave, para a textura de nuvem
float valueNoise(float x, float y, uint32_t seed)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - xi, fy = y - yi;
    auto h = [&](int a, int b) { return rnd(seed, (uint32_t)(a * 73856093) ^ (uint32_t)(b * 19349663), 7); };
    float sx = fx * fx * (3.f - 2.f * fx), sy = fy * fy * (3.f - 2.f * fy);
    float top = h(xi, yi) + (h(xi + 1, yi) - h(xi, yi)) * sx;
    float bottom = h(xi, yi + 1) + (h(xi + 1, yi + 1) - h(xi, yi + 1)) * sx;
    return top + (bottom - top) * sy;
}

} // namespace

void SpellFxManager::terminate()
{
    m_effects.clear();
    m_texture = nullptr;
}

TexturePtr SpellFxManager::getTexture()
{
    if (m_texture)
        return m_texture;

    const int cell = (int)CELL;
    ImagePtr image(new Image(Size(cell * 5, cell)));
    for (int region = 0; region < 5; ++region) {
        for (int y = 0; y < cell; ++y) {
            for (int x = 0; x < cell; ++x) {
                float dx = (x + 0.5f - cell * 0.5f) / (cell * 0.5f);
                float dy = (y + 0.5f - cell * 0.5f) / (cell * 0.5f);
                float d = std::sqrt(dx * dx + dy * dy);
                float edge = clamp01((1.f - d) / 0.15f);
                edge = edge * edge * (3.f - 2.f * edge);
                float f = 0.f;
                if (region == GLOW) {
                    // gaussiana que chega a zero na borda
                    f = std::exp(-d * d * 4.5f) * edge;
                } else if (region == DISC) {
                    // disco cheio com borda de ~2 px (gotas, pedras, cristais)
                    f = clamp01((0.94f - d) / 0.06f);
                } else if (region == FLAME) {
                    // chama: gota com base larga embaixo e ponta fina em cima, com ruído subindo (línguas de fogo)
                    float v = (y + 0.5f) / cell;            // 0 em cima, 1 embaixo
                    float half = 0.12f + 0.38f * std::pow(v, 0.7f) * (1.f - std::pow(v, 6.f) * 0.5f);
                    float ax = std::fabs((x + 0.5f) / cell - 0.5f) / std::max(0.01f, half);
                    float body = clamp01(1.f - ax) * clamp01((1.f - v) * 8.f) * clamp01(v * 3.f + 0.15f);
                    float n = valueNoise(x / (float)cell * 4.f, y / (float)cell * 3.f, 41u) * 0.6f +
                              valueNoise(x / (float)cell * 9.f, y / (float)cell * 7.f, 42u) * 0.4f;
                    f = clamp01((std::pow(body, 0.8f) * (0.55f + n * 0.9f) - 0.2f) * 1.7f);
                } else {
                    // nuvem: mancha com ruído em 3 oitavas, borda irregular
                    uint32_t seed = region == CLOUD ? 11u : 23u;
                    float n = 0.f, amp = 0.5f, freq = 3.f;
                    for (int o = 0; o < 3; ++o) {
                        n += valueNoise(x / (float)cell * freq, y / (float)cell * freq, seed + o) * amp;
                        amp *= 0.5f;
                        freq *= 2.f;
                    }
                    float blob = std::exp(-d * d * 3.f) * edge;
                    f = clamp01((blob * (0.45f + n * 1.1f) - 0.18f) * 1.6f);
                }
                uint8 v = (uint8)std::round(clamp01(f) * 255.f);
                image->setPixel(region * cell + x, y, Color(v, v, v, v));
            }
        }
    }
    m_texture = TexturePtr(new Texture(image, false, false, true));
    return m_texture;
}

bool SpellFxManager::add(const std::string& kind, const Position& from, const Position& to, const Color& color,
                         const Color& color2, int size, uint32_t fromCreature, uint32_t toCreature, const std::string& material)
{
    static const std::map<std::string, SpellFx::Kind> kinds = {
        { "bolt", SpellFx::Bolt }, { "thunder", SpellFx::Thunder }, { "stream", SpellFx::Stream },
        { "flame", SpellFx::Flame }, { "water", SpellFx::Water }, { "beam", SpellFx::Beam },
        { "icebeam", SpellFx::IceBeam }, { "orb", SpellFx::Orb }, { "quake", SpellFx::Quake },
        { "psychic", SpellFx::Psychic }, { "impact", SpellFx::Impact }, { "slash", SpellFx::Slash },
        { "bite", SpellFx::Bite }, { "projectile", SpellFx::Projectile }, { "rain", SpellFx::Rain },
        { "nova", SpellFx::Nova }, { "gust", SpellFx::Gust }, { "aura", SpellFx::Aura }, { "heal", SpellFx::Heal },
        { "status", SpellFx::Status }, { "hit", SpellFx::Hit }, { "meteor", SpellFx::Meteor },
        { "surf", SpellFx::Surf }, { "mega", SpellFx::Mega }, { "tackle", SpellFx::Tackle },
        { "lick", SpellFx::Lick },
        { "karatechop", SpellFx::KarateChop },
        { "wingattack", SpellFx::WingAttack },
        { "absorb", SpellFx::Absorb },
        { "leechlife", SpellFx::LeechLife },
        { "mudslap", SpellFx::MudSlap },
        { "rockthrow", SpellFx::RockThrow },
        { "bubbles", SpellFx::Bubbles },
        { "poisonsting", SpellFx::PoisonSting },
        { "peck", SpellFx::Peck },
        { "razorleaf", SpellFx::RazorLeaf },
        { "darkbite", SpellFx::DarkBite },
        { "confusion", SpellFx::Confusion },
        { "gusttornado", SpellFx::GustTornado },
        { "quickattack", SpellFx::QuickAttack },
        { "scratch", SpellFx::Scratch },
        { "thundershock", SpellFx::ThunderShock },
        { "vinewhip", SpellFx::VineWhip },
        { "ember", SpellFx::Ember },
    };
    static const std::map<std::string, SpellFx::Material> materials = {
        { "normal", SpellFx::Normal }, { "fire", SpellFx::Fire }, { "water", SpellFx::Water_ },
        { "electric", SpellFx::Electric }, { "grass", SpellFx::Grass }, { "ice", SpellFx::Ice },
        { "fighting", SpellFx::Fighting }, { "poison", SpellFx::Poison }, { "ground", SpellFx::Ground },
        { "flying", SpellFx::Flying }, { "psychic", SpellFx::Psychic_ }, { "bug", SpellFx::Bug },
        { "rock", SpellFx::Rock }, { "ghost", SpellFx::Ghost }, { "dragon", SpellFx::Dragon },
        { "dark", SpellFx::Dark }, { "steel", SpellFx::Steel }, { "fairy", SpellFx::Fairy },
    };
    auto it = kinds.find(kind);
    int custom = it == kinds.end() ? findFxMove(kind) : -1;
    if ((it == kinds.end() && custom < 0) || !from.isValid() || !to.isValid())
        return false;

    SpellFx fx;
    fx.kind = custom >= 0 ? SpellFx::Custom : it->second;
    fx.custom = custom;
    auto mat = materials.find(material);
    fx.material = mat != materials.end() ? mat->second : SpellFx::Normal;
    fx.from = from;
    fx.to = to;
    fx.color = color;
    fx.color2 = color2;
    fx.size = size;
    fx.fromCreature = fromCreature;
    fx.toCreature = toCreature;
    fx.seed = (++m_counter) * 2654435761u ^ (uint32_t)g_clock.millis();
    fx.start = g_clock.millis();
    fx.travel = 0;

    float dx = (float)to.x - from.x, dy = (float)to.y - from.y;
    float tiles = std::sqrt(dx * dx + dy * dy);
    switch (fx.kind) {
    case SpellFx::Bolt: fx.duration = 600; break;
    case SpellFx::Thunder: fx.duration = 750; break;
    case SpellFx::Stream: fx.duration = 820; break;
    case SpellFx::Flame: fx.duration = 1350; break;
    case SpellFx::Water: fx.duration = 1600; break;
    case SpellFx::Beam: fx.duration = 1000; break;
    case SpellFx::IceBeam: fx.duration = 1300; break;
    case SpellFx::Orb:
        fx.travel = std::max(180, (int)(tiles * 65.f));
        fx.duration = fx.travel + 1000;
        break;
    case SpellFx::Quake: fx.duration = 1150; break;
    case SpellFx::Psychic: fx.duration = 850; break;
    case SpellFx::Impact: fx.duration = 750; break;
    case SpellFx::Slash: fx.duration = 650; break;
    case SpellFx::Bite: fx.duration = 750; break;
    case SpellFx::Projectile:
        fx.travel = std::max(140, (int)(tiles * 55.f));
        fx.duration = fx.travel + 750;
        break;
    case SpellFx::Rain: fx.duration = 1600; break;
    case SpellFx::Nova: fx.duration = 1000; break;
    case SpellFx::Gust: fx.duration = 1100; break;
    case SpellFx::Aura: case SpellFx::Heal: fx.duration = 1100; break;
    case SpellFx::Status: fx.duration = 900; break;
    case SpellFx::Hit: fx.duration = 450; break;
    case SpellFx::Meteor: fx.duration = 0; break;
    case SpellFx::Surf: fx.duration = 1700; break;
    case SpellFx::Mega: fx.duration = 2600; break;
    case SpellFx::Tackle: fx.duration = 900; break;
    case SpellFx::Lick: fx.duration = 1100; break;
    case SpellFx::KarateChop: fx.duration = 800; break;
    case SpellFx::WingAttack: fx.duration = 900; break;
    case SpellFx::Absorb: fx.duration = 1100; break;
    case SpellFx::LeechLife: fx.duration = 1000; break;
    case SpellFx::MudSlap: fx.duration = 1100; break;
    case SpellFx::RockThrow: fx.duration = 1200; break;
    case SpellFx::Bubbles: fx.duration = 1300; break;
    case SpellFx::PoisonSting: fx.duration = 900; break;
    case SpellFx::Peck: fx.duration = 900; break;
    case SpellFx::RazorLeaf: fx.duration = 1100; break;
    case SpellFx::DarkBite: fx.duration = 750; break;
    case SpellFx::Confusion: fx.duration = 950; break;
    case SpellFx::GustTornado: fx.duration = 1000; break;
    case SpellFx::QuickAttack: fx.duration = 600; break;
    case SpellFx::Scratch: fx.duration = 650; break;
    case SpellFx::ThunderShock: fx.duration = 750; break;
    case SpellFx::VineWhip: fx.duration = 900; break;
    case SpellFx::Ember: fx.duration = 1300; break;
    }

    if (fx.kind == SpellFx::Custom)
        fx.duration = std::max(100, FX_MOVES[custom].duration);
    if (fx.kind == SpellFx::Meteor) {
        float last = 0.f;
        for (int i = 0; i < meteorCount(fx); ++i)
            last = std::max(last, meteorImpact(fx, i));
        fx.duration = (int)last + 1200;
    }

    // golpes demais ao mesmo tempo: o mais antigo sai
    if (m_effects.size() >= 64)
        m_effects.erase(m_effects.begin());
    m_effects.push_back(fx);
    return true;
}

Point SpellFxManager::getShake(const Position& camera)
{
    const ticks_t now = g_clock.millis();
    float amp = 0.f;
    float t = 0.f;
    for (const SpellFx& fx : m_effects) {
        if ((fx.kind != SpellFx::Quake && fx.kind != SpellFx::Meteor) || fx.from.z != camera.z)
            continue;
        const Position& center = fx.kind == SpellFx::Meteor ? fx.to : fx.from;
        int dist = std::max(std::abs(center.x - camera.x), std::abs(center.y - camera.y));
        if (dist > 9)
            continue;
        float age = (float)(now - fx.start);
        float a = (1.f - clamp01(age / 650.f)) * (1.f - dist / 12.f) * (2.f + std::max(1, fx.size));
        if (fx.kind == SpellFx::Meteor) {
            // o tranco do meteoro que bateu por último
            a = 0.f;
            for (int i = 0; i < meteorCount(fx); ++i) {
                float since = age - meteorImpact(fx, i);
                if (since >= 0.f && since < 300.f)
                    a = std::max(a, (1.f - since / 300.f) * (1.f - dist / 12.f) * (i == 0 ? 4.f : 2.5f));
            }
        }
        if (a > amp) {
            amp = a;
            t = age;
        }
    }
    if (amp <= 0.f)
        return Point();
    const float k = g_sprites.getOffsetFactor();
    return Point((int)std::round(std::sin(t * 0.09f) * amp * k), (int)std::round(std::cos(t * 0.13f) * amp * 0.6f * k));
}

void SpellFxManager::drawFloor(int floor, const std::function<Point(const Position&)>& toScreen, LightView* lightView)
{
    if (m_effects.empty() || !g_drawQueue)
        return;

    const ticks_t now = g_clock.millis();
    m_effects.erase(std::remove_if(m_effects.begin(), m_effects.end(),
                                   [now](const SpellFx& fx) { return now - fx.start >= fx.duration; }),
                    m_effects.end());

    const float S = (float)g_sprites.spriteSize();
    const float k = g_sprites.getOffsetFactor();
    SpellFxItem* item = nullptr;
    std::vector<FxLight> lights;

    for (const SpellFx& fx : m_effects) {
        if (fx.from.z != floor)
            continue;
        if (!item)
            item = new SpellFxItem(getTexture());
        FxCanvas cv(*item, k, lights);

        // canto do sqm na tela; com a criatura presa ao FX, onde ela está desenhada agora (no meio do passo também)
        auto corner = [&](uint32_t id, const Position& pos) {
            if (id) {
                CreaturePtr creature = g_map.getCreatureById(id);
                if (creature && creature->getPrewalkingPosition().z == pos.z) {
                    PointF jump = creature->getJumpOffset();
                    Point p = toScreen(creature->getPrewalkingPosition()) + creature->getDrawOffset();
                    return PointF(p.x - jump.x, p.y - jump.y);
                }
            }
            Point p = toScreen(pos);
            return PointF((float)p.x, (float)p.y);
        };
        const float body = S * 0.25f;
        const float t = (float)(now - fx.start);
        // atacante: anda junto. Alvo: a criatura alvo; sem alvo (fim do raio/onda), o mesmo deslocamento em sqms a
        // partir do atacante, então o raio acompanha quem soltou
        PointF from = corner(fx.fromCreature, fx.from);
        PointF to = fx.toCreature ? corner(fx.toCreature, fx.to)
            : PointF(from.x + (fx.to.x - fx.from.x) * S, from.y + (fx.to.y - fx.from.y) * S);
        // golpe frontal (raio, jato, feixe sem alvo próprio): sai para o lado em que a criatura está virada agora, com o
        // mesmo alcance em sqms
        const bool frontal = !fx.toCreature && fx.fromCreature && fx.from != fx.to &&
            (fx.kind == SpellFx::Bolt || fx.kind == SpellFx::ThunderShock || fx.kind == SpellFx::GustTornado ||
             fx.kind == SpellFx::RazorLeaf || fx.kind == SpellFx::Bubbles ||
             (fx.kind == SpellFx::Custom && FX_MOVES[fx.custom].frontal) || fx.kind == SpellFx::Stream || fx.kind == SpellFx::Flame ||
             fx.kind == SpellFx::Water || fx.kind == SpellFx::Beam || fx.kind == SpellFx::IceBeam ||
             fx.kind == SpellFx::Gust);
        if (frontal) {
            CreaturePtr caster = g_map.getCreatureById(fx.fromCreature);
            if (caster) {
                static const int steps[8][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 } };
                int dir = (int)caster->getDirection();
                if (dir >= 0 && dir < 8) {
                    int range = std::max(std::abs(fx.to.x - fx.from.x), std::abs(fx.to.y - fx.from.y));
                    to = PointF(from.x + steps[dir][0] * range * S, from.y + steps[dir][1] * range * S);
                }
            }
        }
        // a esfera, depois de solta, não segue mais o atacante
        if (fx.kind == SpellFx::Orb || fx.kind == SpellFx::Projectile) {
            Point p = toScreen(fx.from);
            from = PointF((float)p.x, (float)p.y);
        }
        auto center = [&](const PointF& p, float lift) { return PointF(p.x + S * 0.5f, p.y + S * 0.5f - lift); };

        // corpo da criatura: centro e meia altura pelo sprite (o mesmo topo que posiciona nome e barras); os pés ficam
        // 2 px acima do fim do sqm (Creature::getSpriteCenterShift)
        struct Body { PointF center, top; float half; };
        auto bodyOf = [&](uint32_t id, const PointF& corner) {
            Body b{ center(corner, body), PointF(corner.x + S * 0.5f, corner.y + S * 0.2f), S * 0.3f };
            CreaturePtr creature = id ? g_map.getCreatureById(id) : nullptr;
            Point top;
            if (creature && creature->getAutoInformationPoint(top)) {
                float feet = S - 2.f * k;
                float h = std::max(S * 0.35f, feet - (float)top.y);
                b.half = h * 0.5f;
                b.center = PointF(corner.x + S * 0.5f, corner.y + feet - b.half);
                b.top = PointF(corner.x + top.x, corner.y + top.y + 3.f * k);
            }
            return b;
        };
        Body fromBody = bodyOf(fx.fromCreature, from);
        Body toBody = bodyOf(fx.toCreature ? fx.toCreature : fx.fromCreature, to);
        // golpe frontal para cima: sai do alto da cabeça (senão o raio passa por cima do próprio sprite)
        PointF frontalFrom = center(from, body);
        if (frontal && fx.fromCreature) {
            CreaturePtr caster = g_map.getCreatureById(fx.fromCreature);
            int dir = caster ? (int)caster->getDirection() : -1;
            if (dir == Otc::North || dir == Otc::NorthEast || dir == Otc::NorthWest)
                frontalFrom = fromBody.top;
        }
        // os efeitos no corpo crescem com a criatura (meia altura de referência: 30% do sqm)
        FxCanvas bodyCv(*item, k * clamp01Range(toBody.half / (S * 0.3f), 0.8f, 2.4f), lights);
        FxCanvas selfCv(*item, k * clamp01Range(fromBody.half / (S * 0.3f), 0.8f, 2.4f), lights);

        switch (fx.kind) {
        case SpellFx::Bolt: drawBolt(cv, fx, t, frontalFrom, fx.toCreature ? toBody.center : center(to, body)); break;
        case SpellFx::Thunder: drawThunder(cv, fx, t, center(to, body), S); break;
        case SpellFx::Stream: drawStream(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::Flame: drawFlame(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::Water: drawWater(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::Beam: drawBeam(cv, fx, t, frontalFrom, center(to, body), false); break;
        case SpellFx::IceBeam: drawBeam(cv, fx, t, frontalFrom, center(to, body), true); break;
        case SpellFx::Orb: drawOrb(cv, fx, t, center(from, body), center(to, body), S); break;
        case SpellFx::Quake: drawQuake(cv, fx, t, center(from, 0.f), S); break;
        case SpellFx::Psychic: drawPsychic(bodyCv, fx, t, toBody.center); break;
        case SpellFx::Impact: drawImpact(bodyCv, fx, t, toBody.center); break;
        case SpellFx::Slash: drawSlash(bodyCv, fx, t, toBody.center); break;
        case SpellFx::Bite: drawBite(bodyCv, fx, t, toBody.center); break;
        case SpellFx::Projectile: drawProjectile(cv, fx, t, center(from, body), center(to, body), S); break;
        case SpellFx::Rain: drawRain(cv, fx, t, center(to, body), S); break;
        case SpellFx::Nova: drawNova(cv, fx, t, center(from, body), S); break;
        case SpellFx::Gust: drawGust(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::Aura: drawAura(selfCv, fx, t, fromBody.center, fromBody.half * 2.f, false); break;
        case SpellFx::Heal: drawAura(selfCv, fx, t, fromBody.center, fromBody.half * 2.f, true); break;
        case SpellFx::Status: drawStatus(selfCv, fx, t, fromBody.center, fromBody.half); break;
        case SpellFx::Hit: drawHit(selfCv, fx, t, fromBody.center, fromBody.half); break;
        case SpellFx::Surf: drawSurf(cv, fx, t, center(from, body), S); break;
        case SpellFx::Custom: {
            FxScene sc;
            sc.A = fromBody.center;
            sc.Atop = fromBody.top;
            sc.halfA = fromBody.half;
            sc.end = center(to, body);
            sc.B = fx.toCreature ? toBody.center : sc.end;
            sc.halfB = toBody.half;
            sc.from = frontalFrom;
            sc.S = S;
            sc.hasTarget = fx.toCreature != 0;
            sc.body = &bodyCv;
            sc.self = &selfCv;
            FX_MOVES[fx.custom].fn(cv, fx, t, sc);
            break;
        }
        case SpellFx::Ember: drawEmber(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::VineWhip: drawVineWhip(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body)); break;
        case SpellFx::ThunderShock: drawThunderShock(cv, fx, t, frontalFrom, center(to, body), fromBody.half); break;
        case SpellFx::Scratch: drawScratch(bodyCv, fx, t, toBody.center, toBody.half); break;
        case SpellFx::QuickAttack: drawQuickAttack(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), fromBody.half, toBody.half); break;
        case SpellFx::GustTornado: drawGustTornado(cv, fx, t, frontalFrom, center(to, body), S); break;
        case SpellFx::Confusion: drawConfusion(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::DarkBite: drawDarkBite(bodyCv, fx, t, toBody.center, toBody.half); break;
        case SpellFx::RazorLeaf: drawRazorLeaf(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::Peck: drawPeck(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::PoisonSting: drawPoisonSting(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::Bubbles: drawBubbles(cv, fx, t, frontalFrom, center(to, body)); break;
        case SpellFx::RockThrow: drawRockThrow(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), S); break;
        case SpellFx::MudSlap: drawMudSlap(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::LeechLife: drawLeechLife(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::Absorb: drawAbsorb(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::WingAttack: drawWingAttack(bodyCv, fx, t, toBody.center, toBody.half); break;
        case SpellFx::KarateChop: drawKarateChop(bodyCv, fx, t, toBody.center, toBody.half); break;
        case SpellFx::Lick: drawLick(cv, fx, t, fromBody.center, fx.toCreature ? toBody.center : center(to, body), toBody.half); break;
        case SpellFx::Tackle: drawTackle(cv, fx, t, fromBody.center, toBody.center, fromBody.half, toBody.half); break;
        case SpellFx::Mega: drawMega(cv, fx, t, fromBody.center, toBody.center, toBody.half); break;
        case SpellFx::Meteor: drawMeteor(cv, fx, t, fromBody.top, fx.toCreature ? toBody.center : center(to, body), S); break;
        }
    }

    if (item)
        g_drawQueue->add(item);

    if (lightView) {
        for (const FxLight& light : lights)
            lightView->addLight(Point((int)light.pos.x, (int)light.pos.y), Color::to8bit(light.color),
                                (uint8_t)std::min(light.intensity, 10));
    }
}
