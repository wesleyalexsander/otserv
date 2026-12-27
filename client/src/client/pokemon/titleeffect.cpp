/*
 * Copyright (c) 2010-2017 OTClient <https://github.com/edubart/otclient>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "titleeffect.h"
#include <framework/graphics/bitmapfont.h>
#include <framework/core/clock.h>
#include <functional>

// ---------------------------------------------------------------- efeitos do título
// O título é texto (CachedText), então o efeito não é um shader: a cada quadro o texto é desenhado com uma cor por
// letra (drawColoredText), em cópias deslocadas ou letra por letra. O efeito vem do servidor (titles.lua) e é
// ligado pelo game_creatureforms com Creature:setTitleEffect.

static Color mixColor(const Color& a, const Color& b, float t)
{
    t = std::max(0.f, std::min(1.f, t));
    return Color(a.rF() + (b.rF() - a.rF()) * t, a.gF() + (b.gF() - a.gF()) * t, a.bF() + (b.bF() - a.bF()) * t,
                 a.aF() + (b.aF() - a.aF()) * t);
}

static Color hueColor(float h)
{
    h = h - std::floor(h);
    float r = std::max(0.f, std::min(1.f, std::abs(h * 6.f - 3.f) - 1.f));
    float g = std::max(0.f, std::min(1.f, 2.f - std::abs(h * 6.f - 2.f)));
    float b = std::max(0.f, std::min(1.f, 2.f - std::abs(h * 6.f - 4.f)));
    // um pouco claro, para ler bem em cima do mapa
    return Color(0.25f + r * 0.75f, 0.25f + g * 0.75f, 0.25f + b * 0.75f);
}

static float hash1(float x)
{
    float v = std::sin(x * 12.9898f) * 43758.5453f;
    return v - std::floor(v);
}

// ---------------------------------------------------------------- efeitos dos títulos dos tipos (game_clans)
// Cada "type_<tipo>" dá, por letra, uma cor e um deslocamento (a letra sobe, desce ou treme); alguns também desenham
// uma camada atrás (aura do Psíquico, rastro do Fantasma). As mesmas contas estão na prévia do game_titles.

struct LetterLook {
    Color color;
    Point offset;
};

static float wave01(float x) { return 0.5f + 0.5f * std::sin(x); }

// Cristal e Ouro: cores do tipo, brilho (contorno suave que pulsa) e um feixe de luz que atravessa o texto
struct Shine {
    Color dark, light, highlight, glow;
};

static const Shine& shineOf(const std::string& type)
{
    static const Shine crystal{ Color(80, 185, 215), Color(165, 232, 248), Color(240, 253, 255), Color(127, 216, 232) };
    static const Shine gold{ Color(185, 120, 30), Color(240, 190, 75), Color(255, 246, 205), Color(235, 175, 60) };
    return type == "gold" ? gold : crystal;
}

// quanto o feixe ilumina a letra (0 a 1): uma faixa larga e suave que passa a cada ~4 segundos
static float sweepAt(float fi, int n, float t)
{
    float pos = std::fmod(t * 9.f, n + 24.f) - 6.f;
    float k = std::max(0.f, 1.f - std::abs(fi - pos) / 3.f);
    return k * k * (3.f - 2.f * k);
}

// Dragão: ritmo de respiração (0 a 1), sobe devagar e desce mais rápido
static float dragonBreath(float t)
{
    float p = std::fmod(t, 2.6f) / 2.6f;
    float k = p < 0.65f ? p / 0.65f : 1.f - (p - 0.65f) / 0.35f;
    return k * k * (3.f - 2.f * k);
}

static bool typeLetter(const std::string& type, int i, int n, float t, LetterLook& out)
{
    out.offset = Point(0, 0);
    float fi = (float)i;
    if (type == "normal") {
        float sheen = std::fmod(t * 6.f, n + 10.f) - 5.f;
        Color c = mixColor(Color(150, 155, 160), Color(225, 228, 232), wave01(fi * 0.5f - t * 1.5f));
        out.color = mixColor(c, Color(255, 255, 255), 1.f - std::abs(fi - sheen) / 1.5f);
    } else if (type == "fire") {
        // brasas: cor que tremula e letras que pulam de vez em quando
        float k = wave01(t * 8.f + fi * 1.9f + std::sin(t * 11.f + fi) * 1.5f);
        out.color = k < 0.5f ? mixColor(Color(235, 60, 25), Color(255, 140, 40), k * 2.f)
                             : mixColor(Color(255, 140, 40), Color(255, 220, 120), (k - 0.5f) * 2.f);
        if (hash1(fi * 5.f + std::floor(t * 8.f)) > 0.82f)
            out.offset.y = -1;
    } else if (type == "water") {
        // onda azul com espuma branca na crista
        float s = std::sin(t * 4.f - fi * 0.5f);
        out.offset.y = (int)std::round(s * 1.5f);
        out.color = s > 0.85f ? Color(235, 248, 255) : mixColor(Color(55, 135, 225), Color(150, 215, 255), 0.5f + 0.5f * s);
    } else if (type == "grass") {
        // folhas balançando no vento
        out.offset.y = (int)std::round(std::sin(t * 2.2f + fi * 0.9f));
        out.color = mixColor(Color(70, 170, 80), Color(175, 235, 120), wave01(t * 1.3f + fi * 0.4f));
    } else if (type == "electric") {
        // faíscas aleatórias e um raio que corre pelo texto
        float frame = std::floor(t * 14.f);
        float bolt = std::fmod(t * 25.f, n + 35.f) - 2.f;
        out.color = mixColor(Color(250, 215, 80), Color(255, 240, 170), wave01(t * 3.f + fi));
        if (std::abs(fi - bolt) < 1.2f) {
            out.color = Color(235, 250, 255);
            out.offset.y = -1;
        } else if (hash1(fi * 3.f + frame) > 0.9f) {
            out.color = Color(255, 255, 255);
            out.offset.x = hash1(fi + frame) > 0.5f ? 1 : -1;
        }
    } else if (type == "ice") {
        // o gelo toma conta das letras da esquerda para a direita e depois derrete
        float front = std::fmod(t * 0.45f, 1.4f) * (n + 4.f) - 2.f;
        out.color = fi < front ? Color(215, 245, 255) : mixColor(Color(95, 190, 225), Color(150, 220, 240), wave01(t * 2.f + fi));
        if (hash1(fi * 7.f + std::floor(t * 4.f)) > 0.9f)
            out.color = Color(255, 255, 255);
    } else if (type == "fighting") {
        // soco: de tempos em tempos o texto inteiro leva um tranco e clareia
        float p = std::fmod(t, 1.3f);
        if (p < 0.14f) {
            out.offset.x = p < 0.07f ? 2 : -1;
            out.color = Color(255, 205, 205);
        } else
            out.color = mixColor(Color(195, 45, 70), Color(255, 115, 115), wave01(t * 4.f + fi * 0.2f));
    } else if (type == "poison") {
        // bolhas: cada letra sobe sozinha e fica verde no alto
        float b = std::pow(std::max(0.f, std::sin(t * 3.f + hash1(fi + 1.f) * 6.283f)), 6.f);
        out.offset.y = -(int)std::round(b * 2.f);
        out.color = b > 0.5f ? Color(165, 240, 120) : mixColor(Color(145, 80, 200), Color(205, 145, 235), wave01(t * 1.5f + fi * 0.5f));
    } else if (type == "ground") {
        // terra salpicada e um tremor a cada 2 segundos
        out.color = mixColor(Color(165, 105, 60), Color(230, 175, 115), hash1(fi * 2.3f + 4.f) * 0.7f + 0.3f * wave01(t + fi));
        if (std::fmod(t, 2.f) < 0.35f)
            out.offset.y = (int)std::round(std::sin(t * 60.f + fi * 2.f));
    } else if (type == "flying") {
        // flutuando, com uma rajada de vento clara passando
        float sheen = std::fmod(t * 7.f, n + 12.f) - 6.f;
        out.offset.y = (int)std::round(std::sin(t * 1.8f - fi * 0.3f) * 2.f);
        out.color = mixColor(Color(140, 175, 235), Color(240, 247, 255), 1.f - std::abs(fi - sheen) / 2.5f);
    } else if (type == "psychic") {
        out.color = mixColor(Color(250, 120, 150), Color(215, 140, 255), wave01(t * 2.f + fi * 0.3f));
    } else if (type == "bug") {
        // vagalumes: cada letra acende e apaga no seu tempo
        float glow = std::pow(std::max(0.f, std::sin(t * 2.5f + hash1(fi + 3.f) * 20.f)), 3.f);
        out.color = mixColor(Color(120, 165, 40), Color(230, 255, 125), glow);
    } else if (type == "rock") {
        // pedra: tom fixo por letra e um brilho lento
        float sheen = std::fmod(t * 3.f, n + 10.f) - 5.f;
        Color c = mixColor(Color(145, 135, 105), Color(215, 205, 160), hash1(fi * 2.1f + 1.f));
        out.color = mixColor(c, Color(240, 235, 210), (1.f - std::abs(fi - sheen) / 2.f) * 0.7f);
    } else if (type == "ghost") {
        // letras que somem e voltam
        float a = 0.35f + 0.65f * wave01(t * 1.6f - fi * 0.45f);
        Color c = mixColor(Color(140, 145, 230), Color(220, 215, 255), wave01(t * 0.8f + fi * 0.2f));
        out.color = Color(c.rF(), c.gF(), c.bF(), a);
    } else if (type == "dragon") {
        // respiração do dragão: azul real que clareia junto com a aura (dragonBreath) e um reflexo largo e lento
        float breath = dragonBreath(t);
        Color c = mixColor(Color(30, 85, 185), Color(70, 140, 235), 0.35f + 0.65f * breath);
        float pos = std::fmod(t * 4.f, n + 14.f) - 5.f;
        float k = std::max(0.f, 1.f - std::abs(fi - pos) / 4.f);
        out.color = mixColor(c, Color(185, 215, 255), k * k * 0.75f);
    } else if (type == "dark") {
        // uma luz fraca que vai e volta pelas letras
        float pos = wave01(t * 1.2f) * (n - 1);
        out.color = mixColor(Color(75, 72, 90), Color(210, 205, 235), 1.f - std::abs(fi - pos) / 3.f);
    } else if (type == "steel") {
        // metal com um reflexo rápido e fino
        float sheen = std::fmod(t * 14.f, n + 22.f) - 4.f;
        Color c = mixColor(Color(105, 145, 155), Color(180, 205, 215), wave01(fi * 0.8f));
        out.color = mixColor(c, Color(255, 255, 255), 1.f - std::abs(fi - sheen));
    } else if (type == "fairy") {
        // rosa com estrelinhas piscando
        out.color = mixColor(Color(240, 145, 215), Color(255, 205, 240), wave01(t * 2.f - fi * 0.4f));
        if (hash1(fi * 11.f + std::floor(t * 5.f)) > 0.85f)
            out.color = Color(255, 255, 255);
    } else if (type == "crystal" || type == "gold") {
        // cor do tipo com um feixe de luz (light sweep) passando; o brilho em volta vem de drawTypeEffect
        const Shine& shine = shineOf(type);
        Color c = mixColor(shine.dark, shine.light, wave01(fi * 0.7f - t * 1.5f));
        out.color = mixColor(c, shine.highlight, sweepAt(fi, n, t));
    } else
        return false;
    return true;
}

static void drawTypeEffect(const BitmapFontPtr& font, const std::string& text, const std::string& type, const Rect& rect,
                           float t, int glyphs)
{
    // camadas atrás do texto
    if (type == "psychic") {
        int dx = (int)std::round(std::sin(t * 3.f) * 2.f);
        font->drawText(text, rect.translated(dx, 0), Fw::AlignCenter, Color(250, 130, 210, 80));
        font->drawText(text, rect.translated(-dx, 0), Fw::AlignCenter, Color(170, 130, 255, 80));
    } else if (type == "ghost") {
        float p = std::fmod(t, 1.6f) / 1.6f;
        font->drawText(text, rect.translated(0, -(int)std::round(p * 5.f)), Fw::AlignCenter,
                       Color(180.f / 255.f, 180.f / 255.f, 1.f, 0.35f * (1.f - p)));
    }
    Size box;
    std::vector<Point> positions = font->calculateGlyphsPositions(text, Fw::AlignTopLeft, &box);
    Point origin = rect.topLeft() + Point((rect.width() - box.width()) / 2, (rect.height() - box.height()) / 2);
    if (type == "dragon") {
        // aura violeta escura em volta das letras, que acompanha a respiração
        static const Point around[] = { Point(-1, 0), Point(1, 0), Point(0, -1), Point(0, 1), Point(1, 1) };
        Color aura(70.f / 255.f, 40.f / 255.f, 160.f / 255.f, 0.25f + 0.45f * dragonBreath(t));
        for (const Point& d : around)
            font->drawText(text, rect.translated(d.x, d.y), Fw::AlignCenter, aura);
    }
    if (type == "crystal" || type == "gold") {
        // brilho: cópias da letra 1px em volta, na cor do tipo, que pulsam e ficam mais fortes onde o feixe passa
        const Shine& shine = shineOf(type);
        static const Point around[] = { Point(-1, 0), Point(1, 0), Point(0, -1), Point(0, 1) };
        float pulse = 0.18f + 0.1f * wave01(t * 2.5f);
        for (size_t i = 0, glyph = 0; i < text.size() && i < positions.size(); ++i) {
            if ((uint8)text[i] < 32)
                continue;
            float alpha = std::min(1.f, pulse + 0.55f * sweepAt((float)glyph, glyphs, t));
            Color glow(shine.glow.rF(), shine.glow.gF(), shine.glow.bF(), alpha);
            std::string letter(1, text[i]);
            Size size = font->calculateTextRectSize(letter);
            for (const Point& d : around)
                font->drawText(letter, Rect(origin + positions[i] + d, size), Fw::AlignTopLeft, glow);
            glyph++;
        }
    }
    LetterLook look;
    for (size_t i = 0, glyph = 0; i < text.size() && i < positions.size(); ++i) {
        if ((uint8)text[i] < 32)
            continue;
        typeLetter(type, (int)glyph, glyphs, t, look);
        std::string letter(1, text[i]);
        Point at = origin + positions[i] + look.offset;
        font->drawText(letter, Rect(at, font->calculateTextRectSize(letter)), Fw::AlignTopLeft, look.color);
        glyph++;
    }
}

void drawTitleEffect(const CachedText& cache, const std::string& effect, const Rect& rect, const Color& base)
{
    BitmapFontPtr font = cache.getFont();
    std::string text = cache.getText();
    if (!font || text.empty())
        return;
    float t = g_clock.millis() / 1000.f;
    int glyphs = 0;
    for (char c : text) {
        if ((uint8)c >= 32)
            glyphs++;
    }

    auto perGlyph = [&](const Rect& where, const std::function<Color(int)>& colorAt) {
        std::vector<std::pair<int, Color>> colors;
        for (int i = 0; i < glyphs; ++i)
            colors.push_back(std::make_pair(i + 1, colorAt(i)));
        font->drawColoredText(text, where, Fw::AlignCenter, colors);
    };

    if (effect.compare(0, 5, "type_") == 0) {
        LetterLook probe;
        std::string type = effect.substr(5);
        if (typeLetter(type, 0, glyphs, t, probe)) {
            drawTypeEffect(font, text, type, rect, t, glyphs);
            return;
        }
    }

    if (effect == "rainbow") {
        perGlyph(rect, [&](int i) { return hueColor(t * 0.35f + i * 0.07f); });
    } else if (effect == "gold") {
        // dourado com um brilho que passa pelas letras
        float sheen = std::fmod(t * 9.f, glyphs + 8.f) - 4.f;
        perGlyph(rect, [&](int i) {
            Color gold = mixColor(Color(215, 140, 30), Color(255, 210, 80), 0.5f + 0.5f * std::sin(i * 0.9f + t * 2.f));
            return mixColor(gold, Color(255, 252, 225), 1.f - std::abs(i - sheen) / 1.6f);
        });
    } else if (effect == "fire") {
        perGlyph(rect, [&](int i) {
            float n = 0.5f + 0.5f * std::sin(t * 9.f + i * 1.7f + std::sin(t * 13.f + i) * 1.3f);
            return n < 0.5f ? mixColor(Color(255, 55, 20), Color(255, 150, 30), n * 2.f)
                            : mixColor(Color(255, 150, 30), Color(255, 235, 100), (n - 0.5f) * 2.f);
        });
    } else if (effect == "ice") {
        float step = std::floor(t * 3.f);
        perGlyph(rect, [&](int i) {
            if (hash1(i * 7.f + step) > 0.86f)
                return Color(255, 255, 255);
            return mixColor(Color(110, 195, 255), Color(225, 248, 255), 0.5f + 0.5f * std::sin(i * 0.6f - t * 2.f));
        });
    } else if (effect == "neon") {
        // rosa e ciano correndo pelas letras; de vez em quando a lâmpada falha
        float dim = hash1(std::floor(t * 10.f)) > 0.93f ? 0.45f : 1.f;
        perGlyph(rect, [&](int i) {
            Color c = mixColor(Color(255, 60, 200), Color(40, 230, 255), 0.5f + 0.5f * std::sin(t * 1.5f + i * 0.25f));
            return Color(c.rF() * dim, c.gF() * dim, c.bF() * dim);
        });
    } else if (effect == "shadow") {
        perGlyph(rect, [&](int i) {
            return mixColor(Color(95, 35, 145), Color(200, 130, 255), 0.5f + 0.5f * std::sin(t * 2.f - i * 0.35f));
        });
    } else if (effect == "wave") {
        // letra por letra, subindo e descendo em onda
        Size box;
        std::vector<Point> positions = font->calculateGlyphsPositions(text, Fw::AlignTopLeft, &box);
        Point origin = rect.topLeft() + Point((rect.width() - box.width()) / 2, (rect.height() - box.height()) / 2);
        for (size_t i = 0, glyph = 0; i < text.size() && i < positions.size(); ++i) {
            if ((uint8)text[i] < 32)
                continue;
            std::string letter(1, text[i]);
            int dy = (int)std::round(std::sin(t * 6.f - glyph * 0.55f) * 2.f);
            Point at = origin + positions[i] + Point(0, dy);
            font->drawText(letter, Rect(at, font->calculateTextRectSize(letter)), Fw::AlignTopLeft, base);
            glyph++;
        }
    } else if (effect == "glitch") {
        // cópias vermelha e ciano deslocadas; em rajadas o texto treme e letras piscam
        bool burst = std::fmod(t, 1.7f) < 0.28f;
        float frame = std::floor(t * 20.f);
        int jitter = burst ? (int)std::round((hash1(frame) - 0.5f) * 4.f) : 0;
        int split = burst ? 2 : 1;
        font->drawText(text, rect.translated(-split + jitter, 0), Fw::AlignCenter, Color(255, 40, 70, burst ? 190 : 110));
        font->drawText(text, rect.translated(split + jitter, 0), Fw::AlignCenter, Color(40, 230, 255, burst ? 190 : 110));
        perGlyph(rect.translated(jitter, 0), [&](int i) {
            if (burst && hash1(i * 3.f + frame) > 0.75f)
                return hash1(i + frame * 1.3f) > 0.5f ? Color(255, 255, 255) : Color(30, 30, 40);
            return base;
        });
    } else {
        cache.getFont()->drawText(text, rect, Fw::AlignCenter, base);
    }
}
