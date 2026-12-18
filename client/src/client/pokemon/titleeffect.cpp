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
