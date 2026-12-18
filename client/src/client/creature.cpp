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

#include "creature.h"
#include "thingtypemanager.h"
#include "localplayer.h"
#include "map.h"
#include "tile.h"
#include "item.h"
#include "game.h"
#include "effect.h"
#include "luavaluecasts_client.h"
#include "lightview.h"
#include "healthbars.h"

#include <framework/graphics/graphics.h>
#include <framework/core/eventdispatcher.h>
#include <framework/core/clock.h>
#include <framework/core/graphicalapplication.h>

#include <framework/graphics/paintershaderprogram.h>
#include <framework/graphics/texturemanager.h>
#include <framework/graphics/framebuffermanager.h>
#include "spritemanager.h"

#include <framework/util/stats.h>
#include <framework/util/extras.h>

std::array<double, Otc::LastSpeedFormula> Creature::m_speedFormula = { -1,-1,-1 };

Creature::Creature() : Thing()
{
    m_id = 0;
    m_healthPercent = 100;
    m_manaPercent = -1;
    m_speed = 200;
    m_direction = Otc::South;
    m_walkDirection = Otc::South;
    m_walkAnimationPhase = 0;
    m_walkedPixels = 0;
    m_skull = Otc::SkullNone;
    m_shield = Otc::ShieldNone;
    m_emblem = Otc::EmblemNone;
    m_type = Proto::CreatureTypeUnknown;
    m_icon = Otc::NpcIconNone;
    m_lastStepDirection = Otc::InvalidDirection;
    m_footLastStep = 0;
    m_nameCache.setFont(g_fonts.getFont("creature-name"));
    m_nameCache.setAlign(Fw::AlignTopCenter);
    m_footStep = 0;
    //m_speedFormula.fill(-1);
    m_outfitColor = Color::white;
    m_progressBarPercent = 0;
    m_progressBarUpdateEvent = nullptr;
    g_stats.addCreature();
}

Creature::~Creature()
{
    g_stats.removeCreature();
}

void Creature::draw(const Point& dest, bool animate, LightView* lightView)
{   
    if (!canBeSeen())
        return;

    const int sprSize = g_sprites.spriteSize();
    Point jumpOffset = Point(m_jumpOffset.x, m_jumpOffset.y);
    Point creatureCenter = dest - jumpOffset + m_walkOffset - getDisplacement() + Point(sprSize / 2, sprSize / 2);
    drawBottomWidgets(creatureCenter, m_walking ? m_walkDirection : m_direction);

    Point animationOffset = animate ? m_walkOffset : Point(0, 0);

    if (m_showTimedSquare && animate) {
        g_drawQueue->addBoundingRect(Rect(dest - jumpOffset + (animationOffset - getDisplacement() + 2 * g_sprites.getOffsetFactor()), Size(sprSize - 4 * g_sprites.getOffsetFactor(), sprSize - 4 * g_sprites.getOffsetFactor())), 2 * g_sprites.getOffsetFactor(), m_timedSquareColor);
    }

    if (m_showStaticSquare && animate) {
        g_drawQueue->addBoundingRect(Rect(dest - jumpOffset + (animationOffset - getDisplacement()), Size(sprSize, sprSize)), 2 * g_sprites.getOffsetFactor(), m_staticSquareColor);
    }

    if (m_outfit.getCategory() != ThingCategoryCreature)
        animationOffset -= getDisplacement();

    // Pokémon (sprite maior que 1 sqm): o sprite é centralizado no sqm (getSpriteCenterShift)
    Point centerShift;
    bool centered = getSpriteCenterShift(centerShift);
    Point outfitDest = dest - jumpOffset + animationOffset + centerShift;

    size_t drawQueueSize = g_drawQueue->size();
    m_outfit.draw(outfitDest, m_walking ? m_walkDirection : m_direction, m_walkAnimationPhase, true, lightView);
    // criatura translúcida (Pokémon fantasma, game_creatureforms): antes da escala, para valer também no baby
    if (m_opacity < 1.0f)
        g_drawQueue->setOpacity(drawQueueSize, m_opacity);
    // criatura com escala: o outfit (com montaria, asas e aura) muda de tamanho em volta dos pes
    if (m_scale != 1.0f) {
        PointF feet = centered ? PointF(dest.x - jumpOffset.x + animationOffset.x + sprSize / 2.0f, dest.y - jumpOffset.y + animationOffset.y + sprSize)
                               : PointF(creatureCenter.x, creatureCenter.y + sprSize / 2);
        g_drawQueue->scaleSmooth(drawQueueSize, feet, m_scale);
    }
    if (m_marked) {
        g_drawQueue->setMark(drawQueueSize, updatedMarkedColor());
    }

    drawTopWidgets(creatureCenter, m_walking ? m_walkDirection : m_direction);

    Light light = rawGetThingType()->getLight();
    if (m_light.intensity != light.intensity || m_light.color != light.color)
        light = m_light;

    // local player always have a minimum light in complete darkness
    if (isLocalPlayer()) {
        light.intensity = std::max<uint8>(light.intensity, 2);
        if (light.color == 0 || light.color > 215)
            light.color = 215;
    }
    
    if(lightView)
        lightView->addLight(creatureCenter, light);
}

void Creature::drawShadow(const Point& dest)
{
    if (!canBeSeen())
        return;

    Point animationOffset = m_walkOffset;
    if (m_outfit.getCategory() != ThingCategoryCreature)
        animationOffset -= getDisplacement();

    Point centerShift;
    bool centered = getSpriteCenterShift(centerShift);

    size_t drawQueueSize = g_drawQueue->size();
    m_outfit.draw(dest + animationOffset + centerShift, m_walking ? m_walkDirection : m_direction, m_walkAnimationPhase, true, nullptr);
    if (m_scale != 1.0f) {
        const int sprSize = g_sprites.spriteSize();
        Point feet = centered ? dest + m_walkOffset + Point(sprSize / 2, sprSize)
                              : dest + m_walkOffset - getDisplacement() + Point(sprSize / 2, sprSize);
        g_drawQueue->scale(drawQueueSize, PointF(feet.x, feet.y), m_scale);
    }
}

void Creature::drawOutfit(const Rect& destRect, Otc::Direction direction, const Color& color, bool animate, bool ui, bool oldScaling, bool fit)
{
    if (direction == Otc::InvalidDirection)
        direction = m_direction;

    m_outfit.draw(destRect, direction, 0, animate, ui, oldScaling, fit);
}

// barra de vida/mana sobre a criatura: contorno escuro de cantos cortados, fundo, preenchimento com brilho em cima e
// sombra embaixo e uma marca a cada 25%
static void drawInformationBar(const Rect& rect, float percent, const Color& color)
{
    const Color outline(10, 12, 18, 235);
    int x = rect.x(), y = rect.y(), w = rect.width(), h = rect.height();
    g_drawQueue->addFilledRect(Rect(x + 1, y, w - 2, 1), outline);
    g_drawQueue->addFilledRect(Rect(x + 1, y + h - 1, w - 2, 1), outline);
    g_drawQueue->addFilledRect(Rect(x, y + 1, 1, h - 2), outline);
    g_drawQueue->addFilledRect(Rect(x + w - 1, y + 1, 1, h - 2), outline);

    Rect inner = rect.expanded(-1);
    g_drawQueue->addFilledRect(inner, Color(38, 42, 52, 235));
    int fill = (int)std::round(inner.width() * std::max(0.f, std::min(1.f, percent)));
    if (percent > 0 && fill < 1)
        fill = 1;
    if (fill > 0) {
        Rect bar(inner.x(), inner.y(), fill, inner.height());
        g_drawQueue->addFilledRect(bar, color);
        Color light(std::min(255, color.r() + (255 - color.r()) * 45 / 100), std::min(255, color.g() + (255 - color.g()) * 45 / 100),
                    std::min(255, color.b() + (255 - color.b()) * 45 / 100));
        Color shade(color.r() * 70 / 100, color.g() * 70 / 100, color.b() * 70 / 100);
        g_drawQueue->addFilledRect(Rect(bar.x(), bar.y(), fill, 1), light);
        if (inner.height() > 2)
            g_drawQueue->addFilledRect(Rect(bar.x(), bar.bottom(), fill, 1), shade);
    }
    for (int i = 1; i < 4; ++i) {
        int mark = inner.x() + inner.width() * i / 4;
        g_drawQueue->addFilledRect(Rect(mark, inner.y(), 1, inner.height()), Color(0, 0, 0, 70));
    }
}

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

static void drawTitleEffect(const CachedText& cache, const std::string& effect, const Rect& rect, const Color& base)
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

void Creature::drawInformation(const Point& point, bool useGray, const Rect& parentRect, int drawFlags)
{
    if (!g_game.getFeature(Otc::GameOldInformationBar) && g_game.getClientVersion() >= 760) {
        if (m_healthPercent < 1)  // creature is dead, we get rid of its information bar
            return;
    }

    Color fillColor = Color(96, 96, 96);

    if (!useGray)
        fillColor = m_informationColor;

    // calculate main rects - hp/mana
    Rect backgroundRect = Rect(point.x + m_informationOffset.x - 18, point.y + m_informationOffset.y, 36, 6);
    backgroundRect.bind(parentRect);

    //debug            
    if (g_extras.debugWalking) {
        int footDelay = (getStepDuration(true)) / 3;
        int footAnimPhases = getWalkAnimationPhases() - 1;
        m_nameCache.setText(stdext::format("%i %i %i %i %i\n %i %i\n%i %i %i\n%i %i %i %i %i",
            (int)m_stepDuration, (int)getStepDuration(true), getStepDuration(false), (int)m_walkedPixels, (int)m_walkTimer.ticksElapsed(),
                                           (int)m_walkOffset.x, (int)m_walkOffset.y,
                                           (int)m_speed, (int)getTile()->getGroundSpeed(), (int)g_game.getWalkId(),
                                           (int)(g_clock.millis() - m_footLastStep), (int)footDelay, (int)footAnimPhases, (int)m_walkAnimationPhase, (int)stdext::millis()));
    }

    Size nameSize = m_nameCache.getTextSize();
    Rect textRect = Rect(point.x + m_informationOffset.x - nameSize.width() / 2.0, point.y + m_informationOffset.y - 15, nameSize);
    textRect.bind(parentRect);

    // distance them
    uint32 offset = 12;
    if (isLocalPlayer()) {
        offset *= 2;
    }

    if (textRect.top() == parentRect.top())
        backgroundRect.moveTop(textRect.top() + offset);
    if (backgroundRect.bottom() == parentRect.bottom())
        textRect.moveTop(backgroundRect.top() - offset);

    HealthBarPtr healthBar = nullptr;
    HealthBarPtr manaBar = nullptr;
    if (g_game.getFeature(Otc::GameHealthInfoBackground)) {
        if (m_outfit.getHealthBar() > 0) {
            healthBar = g_healthBars.getHealthBar(m_outfit.getHealthBar());
        }
        if (m_outfit.getManaBar() > 0) {
            manaBar = g_healthBars.getManaBar(m_outfit.getManaBar());
        }
    }

    if (healthBar) {
        backgroundRect.setHeight(healthBar->getHeight());
        backgroundRect.moveTop(backgroundRect.top() + healthBar->getBarOffset().y);
        backgroundRect.moveLeft(backgroundRect.left() + healthBar->getBarOffset().x);
    }

    // health rect is based on background rect, so no worries
    Rect healthRect = backgroundRect.expanded(-1);
    healthRect.setWidth((m_healthPercent / 100.0) * 25);

    // draw
    if (g_game.getFeature(Otc::GameBlueNpcNameColor) && isNpc() && m_healthPercent == 100 && !useGray)
        fillColor = Color(0x66, 0xcc, 0xff);

    // cor do nome fixa (não muda com a vida, só a barra muda): branco (treinador e Pokémon), NPC azul, cinza quando
    // coberto e a cor que o servidor mandar (setInformationColor)
    Color nameColor = Color::white;
    if (useGray)
        nameColor = Color(96, 96, 96);
    else if (g_game.getFeature(Otc::GameBlueNpcNameColor) && isNpc())
        nameColor = Color(0x66, 0xcc, 0xff);
    else if (m_useCustomInformationColor)
        nameColor = m_informationColor;

    if (drawFlags & Otc::DrawBars && (!isNpc() || !g_game.getFeature(Otc::GameHideNpcNames))) {
        if (healthBar) {
            TexturePtr barTexture = healthBar->getTexture();
            Rect barRect = Rect(backgroundRect.x() + healthBar->getOffset().x, backgroundRect.y() + healthBar->getOffset().y, barTexture->getSize());
            g_drawQueue->addTexturedRect(barRect, barTexture, Rect(0, 0, barTexture->getSize()));
            g_drawQueue->addFilledRect(backgroundRect, Color::black);
            g_drawQueue->addFilledRect(healthRect, fillColor);
        } else {
            drawInformationBar(backgroundRect, m_healthPercent / 100.f, fillColor);
        }

        // MP so do Pokemon (o game_pokemon manda o percentual com setManaPercent); o treinador nao usa mana
        if (!isLocalPlayer()) {
            int8 manaPercent = m_manaPercent;
            if (manaPercent >= 0) {
                backgroundRect.moveTop(backgroundRect.bottom());
                if (healthBar) {
                    backgroundRect.moveTop(backgroundRect.top() + healthBar->getBarOffset().y + 1);
                }
                if (manaBar) {
                    if (!healthBar) {
                        backgroundRect.moveTop(backgroundRect.top() + 1);
                    }
                    backgroundRect.setHeight(manaBar->getHeight());
                    backgroundRect.moveTop(backgroundRect.top() + manaBar->getBarOffset().y);
                    backgroundRect.moveLeft(backgroundRect.left() + manaBar->getBarOffset().x);

                    TexturePtr barTexture = manaBar->getTexture();
                    Rect barRect = Rect(backgroundRect.x() + manaBar->getOffset().x, backgroundRect.y() + manaBar->getOffset().y, barTexture->getSize());
                    g_drawQueue->addTexturedRect(barRect, barTexture, Rect(0, 0, barTexture->getSize()));
                }
                if (manaBar) {
                    g_drawQueue->addFilledRect(backgroundRect, Color::black);
                    Rect manaRect = backgroundRect.expanded(-1);
                    manaRect.setWidth(((float)manaPercent / 100.f) * 25);
                    g_drawQueue->addFilledRect(manaRect, Color::blue);
                } else {
                    // colada na vida: moveTop(bottom) acima ja sobrepoe a linha do contorno
                    backgroundRect.setHeight(5);
                    drawInformationBar(backgroundRect, manaPercent / 100.f, Color(70, 150, 255));
                }
            }
        }

        if (getProgressBarPercent()) {
            backgroundRect.moveTop(backgroundRect.bottom());

            drawInformationBar(backgroundRect, getProgressBarPercent() / 100.f, Color(235, 238, 245));
        }
    }

    if (drawFlags & Otc::DrawNames) {
        m_nameCache.draw(textRect, nameColor);

        if (m_titleCache.hasText()) {
            Size titleSize = m_titleCache.getTextSize();
            Point textCenter = textRect.topCenter();
            textRect.setSize(titleSize);
            textRect.moveBottomCenter(textCenter);
            if (m_titleEffect.empty())
                m_titleCache.draw(textRect, m_titleColor);
            else
                drawTitleEffect(m_titleCache, m_titleEffect, textRect, m_titleColor);
        }

        if (m_text) {
            auto extraTextSize = m_text->getCachedText().getTextSize();
            Rect extraTextRect = Rect(point.x + m_informationOffset.x - extraTextSize.width() / 2.0, point.y + m_informationOffset.y + 15, extraTextSize);
            m_text->drawText(extraTextRect.center(), extraTextRect);
        }
    }

    if (!(drawFlags & Otc::DrawIcons))
        return;

    if (m_skull != Otc::SkullNone && m_skullTexture) {
        Rect skullRect = Rect(backgroundRect.x() + 13.5 + 12, backgroundRect.y() + 5, m_skullTexture->getSize());
        g_drawQueue->addTexturedRect(skullRect, m_skullTexture, Rect(0, 0, m_skullTexture->getSize()));
    }
    if (m_shield != Otc::ShieldNone && m_shieldTexture && m_showShieldTexture) {
        Rect shieldRect = Rect(backgroundRect.x() + 13.5, backgroundRect.y() + 5, m_shieldTexture->getSize());
        g_drawQueue->addTexturedRect(shieldRect, m_shieldTexture, Rect(0, 0, m_shieldTexture->getSize()));
    }
    if (m_emblem != Otc::EmblemNone && m_emblemTexture) {
        Rect emblemRect = Rect(backgroundRect.x() + 13.5 + 12, backgroundRect.y() + 16, m_emblemTexture->getSize());
        g_drawQueue->addTexturedRect(emblemRect, m_emblemTexture, Rect(0, 0, m_emblemTexture->getSize()));
    }
    if (m_type != Proto::CreatureTypeUnknown && m_typeTexture) {
        Rect typeRect = Rect(backgroundRect.x() + 13.5 + 12 + 12, backgroundRect.y() + 16, m_typeTexture->getSize());
        g_drawQueue->addTexturedRect(typeRect, m_typeTexture, Rect(0, 0, m_typeTexture->getSize()));
    }
    if (m_icon != Otc::NpcIconNone && m_iconTexture) {
        Rect iconRect = Rect(backgroundRect.x() + 13.5 + 12, backgroundRect.y() + 5, m_iconTexture->getSize());
        g_drawQueue->addTexturedRect(iconRect, m_iconTexture, Rect(0, 0, m_iconTexture->getSize()));
    }
}

bool Creature::isInsideOffset(Point offset)
{
    // for worse precision:
    // Rect rect(getDrawOffset() - (m_walking ? m_walkOffset : Point(0,0)), Size(Otc::TILE_PIXELS - getDisplacementY(), Otc::TILE_PIXELS - getDisplacementX()));
    Rect rect(getDrawOffset() - getDisplacement(), Size(g_sprites.spriteSize(), g_sprites.spriteSize()));
    return rect.contains(offset);
}

bool Creature::canShoot(int distance)
{
    return getTile() ? getTile()->canShoot(distance) : false;
}

void Creature::turn(Otc::Direction direction)
{
    setDirection(direction);
    callLuaField("onTurn", direction);
}

void Creature::walk(const Position& oldPos, const Position& newPos)
{
    if (oldPos == newPos)
        return;

    // get walk direction
    m_lastStepDirection = oldPos.getDirectionFromPosition(newPos);
    m_lastStepFromPosition = oldPos;
    m_lastStepToPosition = newPos;

    // set current walking direction
    setDirection(m_lastStepDirection);
    m_walkDirection = m_direction;

    // starts counting walk
    m_walking = true;
    m_walkTimer.restart();
    m_walkedPixels = 0;

    if (m_walkFinishAnimEvent) {
        m_walkFinishAnimEvent->cancel();
        m_walkFinishAnimEvent = nullptr;
    }

    // starts updating walk
    nextWalkUpdate();
}

void Creature::stopWalk()
{
    if (!m_walking)
        return;

    // stops the walk right away
    terminateWalk();
}

void Creature::jump(int height, int duration)
{
    if (!m_jumpOffset.isNull())
        return;

    m_jumpTimer.restart();
    m_jumpHeight = height;
    m_jumpDuration = duration;

    updateJump();
}

void Creature::updateJump()
{
    int t = m_jumpTimer.ticksElapsed();
    double a = -4 * m_jumpHeight / (m_jumpDuration * m_jumpDuration);
    double b = +4 * m_jumpHeight / (m_jumpDuration);

    double height = a * t * t + b * t;
    int roundHeight = stdext::round(height);
    int halfJumpDuration = m_jumpDuration / 2;

    // schedules next update
    if (m_jumpTimer.ticksElapsed() < m_jumpDuration) {
        m_jumpOffset = PointF(height, height);

        int diff = 0;
        if (m_jumpTimer.ticksElapsed() < halfJumpDuration)
            diff = 1;
        else if (m_jumpTimer.ticksElapsed() > halfJumpDuration)
            diff = -1;

        int nextT, i = 1;
        do {
            nextT = stdext::round((-b + std::sqrt(std::max<double>(b * b + 4 * a * (roundHeight + diff * i), 0.0)) * diff) / (2 * a));
            ++i;

            if (nextT < halfJumpDuration)
                diff = 1;
            else if (nextT > halfJumpDuration)
                diff = -1;
        } while (nextT - m_jumpTimer.ticksElapsed() == 0 && i < 3);

        auto self = static_self_cast<Creature>();
        g_dispatcher.scheduleEvent([self] {
            self->updateJump();
        }, nextT - m_jumpTimer.ticksElapsed());
    } else
        m_jumpOffset = PointF(0, 0);
}

void Creature::onPositionChange(const Position& newPos, const Position& oldPos)
{
    callLuaField("onPositionChange", newPos, oldPos);
}

void Creature::onAppear()
{
    // cancel any disappear event
    if (m_disappearEvent) {
        m_disappearEvent->cancel();
        m_disappearEvent = nullptr;
    }

    // creature appeared the first time or wasn't seen for a long time
    if (m_removed) {
        stopWalk();
        m_removed = false;
        callLuaField("onAppear");
        // walk
    } else if (m_oldPosition != m_position && m_oldPosition.isInRange(m_position, 1, 1) && m_allowAppearWalk) {
        m_allowAppearWalk = false;
        walk(m_oldPosition, m_position);
        callLuaField("onWalk", m_oldPosition, m_position);
        // teleport
    } else if (m_oldPosition != m_position) {
        stopWalk();
        callLuaField("onDisappear");
        callLuaField("onAppear");
    } // else turn
}

void Creature::onDisappear()
{
    if (m_disappearEvent)
        m_disappearEvent->cancel();

    m_oldPosition = m_position;

    // a pair onDisappear and onAppear events are fired even when creatures walks or turns,
    // so we must filter
    auto self = static_self_cast<Creature>();
    m_disappearEvent = g_dispatcher.addEvent([self] {
        self->m_removed = true;
        self->stopWalk();

        self->callLuaField("onDisappear");

        // invalidate this creature position
        if (!self->isLocalPlayer())
            self->setPosition(Position());
        self->m_oldPosition = Position();
        self->m_disappearEvent = nullptr;
        self->clearWidgets();
    });
}

void Creature::onDeath()
{
    callLuaField("onDeath");
}

int Creature::getWalkAnimationPhases()
{
    if (!getAnimator())
        return getAnimationPhases();
    // com GameIdleAnimations o quadro 0 e o do grupo "parado" e os de andar vem depois; uma outfit feita so com o grupo
    // de andar (sem o parado) teria um quadro a mais que nao existe, e a sprite sumiria nele (piscando ao andar)
    int phases = getAnimator()->getAnimationPhases() + (g_game.getFeature(Otc::GameIdleAnimations) ? 1 : 0);
    return std::min<int>(phases, getAnimationPhases());
}

void Creature::updateWalkAnimation(uint8 totalPixelsWalked)
{
    // update outfit animation
    if (m_outfit.getCategory() != ThingCategoryCreature)
        return;

    int footAnimPhases = getWalkAnimationPhases() - 1;
    // TODO, should be /2 for <= 810
    uint16 footDelay = getStepDuration(true);
    if (footAnimPhases > 0) {
        footDelay = ((getStepDuration(true) + 20) / (g_game.getFeature(Otc::GameFasterAnimations) ? footAnimPhases * 2 : footAnimPhases));
    }
    if (!g_game.getFeature(Otc::GameFasterAnimations))
        footDelay += 10;
    if (footDelay < 20)
        footDelay = 20;

    // Since mount is a different outfit we need to get the mount animation phases
    if (m_outfit.getMount() != 0) {
        ThingType* type = g_things.rawGetThingType(m_outfit.getMount(), m_outfit.getCategory());
        footAnimPhases = std::min<int>(footAnimPhases, type->getAnimationPhases() - 1);
    }

    if (footAnimPhases == 0) {
        m_walkAnimationPhase = 0;
    } else if (g_clock.millis() >= m_footLastStep + footDelay && totalPixelsWalked < g_sprites.spriteSize()) {
        m_footStep++;
        m_walkAnimationPhase = 1 + (m_footStep % footAnimPhases);
        m_footLastStep = (g_clock.millis() - m_footLastStep) > footDelay * 1.5 ? g_clock.millis() : m_footLastStep + footDelay;
    } else if (m_walkAnimationPhase == 0 && totalPixelsWalked < g_sprites.spriteSize()) {
        m_walkAnimationPhase = 1 + (m_footStep % footAnimPhases);
    }

    if (totalPixelsWalked == g_sprites.spriteSize() && !m_walkFinishAnimEvent) {
        auto self = static_self_cast<Creature>();
        m_walkFinishAnimEvent = g_dispatcher.scheduleEvent([self] {
            self->m_footStep = 0;
            self->m_walkAnimationPhase = 0;
            self->m_walkFinishAnimEvent = nullptr;
        }, 50);
    }

}

void Creature::updateWalkOffset(uint8 totalPixelsWalked, bool inNextFrame)
{
    Point& walkOffset = inNextFrame ? m_walkOffsetInNextFrame : m_walkOffset;
    walkOffset = Point(0, 0);
    if (m_walkDirection == Otc::North || m_walkDirection == Otc::NorthEast || m_walkDirection == Otc::NorthWest)
        walkOffset.y = g_sprites.spriteSize() - totalPixelsWalked;
    else if (m_walkDirection == Otc::South || m_walkDirection == Otc::SouthEast || m_walkDirection == Otc::SouthWest)
        walkOffset.y = totalPixelsWalked - g_sprites.spriteSize();

    if (m_walkDirection == Otc::East || m_walkDirection == Otc::NorthEast || m_walkDirection == Otc::SouthEast)
        walkOffset.x = totalPixelsWalked - g_sprites.spriteSize();
    else if (m_walkDirection == Otc::West || m_walkDirection == Otc::NorthWest || m_walkDirection == Otc::SouthWest)
        walkOffset.x = g_sprites.spriteSize() - totalPixelsWalked;
}

void Creature::updateWalkingTile()
{
    // determine new walking tile
    TilePtr newWalkingTile;
    Rect virtualCreatureRect(g_sprites.spriteSize() + (m_walkOffset.x - getDisplacementX()),
        g_sprites.spriteSize() + (m_walkOffset.y - getDisplacementY()),
        g_sprites.spriteSize(), g_sprites.spriteSize());
    for (int xi = -1; xi <= 1 && !newWalkingTile; ++xi) {
        for (int yi = -1; yi <= 1 && !newWalkingTile; ++yi) {
            Rect virtualTileRect((xi + 1) * g_sprites.spriteSize(), (yi + 1) * g_sprites.spriteSize(), g_sprites.spriteSize(), g_sprites.spriteSize());

            // only render creatures where bottom right is inside tile rect
            if (virtualTileRect.contains(virtualCreatureRect.bottomRight())) {
                newWalkingTile = g_map.getOrCreateTile(getPrewalkingPosition().translated(xi, yi, 0));
            }
        }
    }

    if (newWalkingTile != m_walkingTile) {
        if (m_walkingTile)
            m_walkingTile->removeWalkingCreature(static_self_cast<Creature>());
        if (newWalkingTile) {
            newWalkingTile->addWalkingCreature(static_self_cast<Creature>());

            // recache visible tiles in map views
            if (newWalkingTile->isEmpty())
                g_map.notificateTileUpdate(newWalkingTile->getPosition());
        }
        m_walkingTile = newWalkingTile;
    }
}

void Creature::nextWalkUpdate()
{
    // remove any previous scheduled walk updates
    if (m_walkUpdateEvent)
        m_walkUpdateEvent->cancel();

    // do the update
    updateWalk();

    // schedules next update
    if (!m_walking) {
        return;
    }
	
	auto self = static_self_cast<Creature>();
    m_walkUpdateEvent = g_dispatcher.scheduleEvent([self]{
        self->m_walkUpdateEvent = nullptr;
        self->nextWalkUpdate();
    }, g_game.getFeature(Otc::GameNewUpdateWalk) ? 
        std::max(getStepDuration(true) / std::max(g_app.getFps(), 1), 1) : (float)getStepDuration() / g_sprites.spriteSize()
    );
}

void Creature::updateWalk()
{
    float walkTicksPerPixel = ((float)(getStepDuration(true) + (g_game.getFeature(Otc::GameNewUpdateWalk) ? 0 : 10))) / (float)g_sprites.spriteSize();
    uint8 totalPixelsWalked = std::min<uint8>(m_walkTimer.ticksElapsed() / walkTicksPerPixel, g_sprites.spriteSize());
    uint8 totalPixelsWalkedInNextFrame = std::min<uint8>((m_walkTimer.ticksElapsed() + (g_game.getFeature(Otc::GameNewUpdateWalk) ? std::max(1000.f / g_app.getFps(), 1.0f) : 15)) / walkTicksPerPixel, g_sprites.spriteSize());

    // needed for paralyze effect
    m_walkedPixels = std::max<uint8>(m_walkedPixels, totalPixelsWalked);
    uint8 walkedPixelsInNextFrame = std::max<uint8>(m_walkedPixels, totalPixelsWalkedInNextFrame);

    // update walk animation and offsets
    updateWalkAnimation(totalPixelsWalked);
    updateWalkOffset(m_walkedPixels);
    updateWalkOffset(walkedPixelsInNextFrame, true);
    updateWalkingTile();

    // terminate walk
    if (!isLocalPlayer() && m_walking && m_walkTimer.ticksElapsed() >= getStepDuration())
        terminateWalk();
}

void Creature::terminateWalk()
{
    // remove any scheduled walk update
    if (m_walkUpdateEvent) {
        m_walkUpdateEvent->cancel();
        m_walkUpdateEvent = nullptr;
    }

    if (m_walkingTile) {
        m_walkingTile->removeWalkingCreature(static_self_cast<Creature>());
        m_walkingTile = nullptr;
    }

    m_walking = false;
    m_walkedPixels = 0;
    m_walkOffset = Point(0, 0);
    m_walkOffsetInNextFrame = Point(0, 0);

    // reset walk animation states
    if (!m_walkFinishAnimEvent) {
        auto self = static_self_cast<Creature>();
        m_walkFinishAnimEvent = g_dispatcher.scheduleEvent([self] {
            self->m_footStep = 0;
            self->m_walkAnimationPhase = 0;
            self->m_walkFinishAnimEvent = nullptr;
        }, 50);
    }
}

void Creature::setName(const std::string& name)
{
    m_nameCache.setText(name);
    m_name = name;
}

void Creature::setHealthPercent(uint8 healthPercent)
{
    if (healthPercent > 100)
        healthPercent = 100;

    if (!m_useCustomInformationColor) {
        // cor do nome e da barra de vida (mais vivas que as cores clássicas, por causa do contorno escuro)
        if (healthPercent > 92)
            m_informationColor = Color(0x4C, 0xDC, 0x6A);
        else if (healthPercent > 60)
            m_informationColor = Color(0x8C, 0xD2, 0x4E);
        else if (healthPercent > 30)
            m_informationColor = Color(0xF0, 0xC4, 0x3C);
        else if (healthPercent > 8)
            m_informationColor = Color(0xEC, 0x5E, 0x3C);
        else if (healthPercent > 3)
            m_informationColor = Color(0xD2, 0x32, 0x32);
        else
            m_informationColor = Color(0xA0, 0x22, 0x22);
    }

    bool changed = m_healthPercent != healthPercent;
    m_healthPercent = healthPercent;
    if (changed) {
        callLuaField("onHealthPercentChange", healthPercent);
    }

    if (healthPercent <= 0)
        onDeath();
}

void Creature::setDirection(Otc::Direction direction)
{
    VALIDATE(direction != Otc::InvalidDirection);
    m_direction = direction;
}

void Creature::setOutfit(const Outfit& outfit)
{
    Outfit oldOutfit = m_outfit;
    if (outfit.getCategory() != ThingCategoryCreature) {
        if (!g_things.isValidDatId(outfit.getAuxId(), outfit.getCategory()))
            return;
        m_outfit.setAuxId(outfit.getAuxId());
        m_outfit.setCategory(outfit.getCategory());
        m_outfit.setWings(0);
        m_outfit.setAura(0);
    } else {
        if (outfit.getId() > 0 && !g_things.isValidDatId(outfit.getId(), ThingCategoryCreature))
            return;
        m_outfit = outfit;
    }
    m_walkAnimationPhase = 0; // might happen when player is walking and outfit is changed.

    callLuaField("onOutfitChange", m_outfit, oldOutfit);
}

void Creature::setOutfitColor(const Color& color, int duration)
{
    if (m_outfitColorUpdateEvent) {
        m_outfitColorUpdateEvent->cancel();
        m_outfitColorUpdateEvent = nullptr;
    }

    if (duration > 0) {
        Color delta = (color - m_outfitColor) / (float)duration;
        m_outfitColorTimer.restart();
        updateOutfitColor(m_outfitColor, color, delta, duration);
    } else
        m_outfitColor = color;
}

void Creature::updateOutfitColor(Color color, Color finalColor, Color delta, int duration)
{
    if (m_outfitColorTimer.ticksElapsed() < duration) {
        m_outfitColor = color + delta * m_outfitColorTimer.ticksElapsed();

        auto self = static_self_cast<Creature>();
        m_outfitColorUpdateEvent = g_dispatcher.scheduleEvent([=] {
            self->updateOutfitColor(color, finalColor, delta, duration);
        }, 100);
    } else {
        m_outfitColor = finalColor;
    }
}

void Creature::setSpeed(uint16 speed)
{
    uint16 oldSpeed = m_speed;
    m_speed = speed;

    // speed can change while walking (utani hur, paralyze, etc..)
    if (m_walking)
        nextWalkUpdate();

    callLuaField("onSpeedChange", m_speed, oldSpeed);
}

void Creature::setBaseSpeed(double baseSpeed)
{
    if (m_baseSpeed != baseSpeed) {
        double oldBaseSpeed = m_baseSpeed;
        m_baseSpeed = baseSpeed;

        callLuaField("onBaseSpeedChange", baseSpeed, oldBaseSpeed);
    }
}

void Creature::setSkull(uint8 skull)
{
    m_skull = skull;
    callLuaField("onSkullChange", m_skull);
}

void Creature::setShield(uint8 shield)
{
    m_shield = shield;
    callLuaField("onShieldChange", m_shield);
}

void Creature::setEmblem(uint8 emblem)
{
    m_emblem = emblem;
    callLuaField("onEmblemChange", m_emblem);
}

void Creature::setType(uint8 type)
{
    m_type = type;
    callLuaField("onTypeChange", m_type);
}

void Creature::setIcon(uint8 icon)
{
    m_icon = icon;
    callLuaField("onIconChange", m_icon);
}

void Creature::setSkullTexture(const std::string& filename)
{
    m_skullTexture = g_textures.getTexture(filename);
}

void Creature::setShieldTexture(const std::string& filename, bool blink)
{
    m_shieldTexture = g_textures.getTexture(filename);
    m_showShieldTexture = true;

    if (blink && !m_shieldBlink) {
        auto self = static_self_cast<Creature>();
        g_dispatcher.scheduleEvent([self]() {
            self->updateShield();
        }, SHIELD_BLINK_TICKS);
    }

    m_shieldBlink = blink;
}

void Creature::setEmblemTexture(const std::string& filename)
{
    m_emblemTexture = g_textures.getTexture(filename);
}

void Creature::setTypeTexture(const std::string& filename)
{
    m_typeTexture = g_textures.getTexture(filename);
}

void Creature::setIconTexture(const std::string& filename)
{
    m_iconTexture = g_textures.getTexture(filename);
}

void Creature::setSpeedFormula(double speedA, double speedB, double speedC)
{
    m_speedFormula[Otc::SpeedFormulaA] = speedA;
    m_speedFormula[Otc::SpeedFormulaB] = speedB;
    m_speedFormula[Otc::SpeedFormulaC] = speedC;
}

bool Creature::hasSpeedFormula()
{
    return m_speedFormula[Otc::SpeedFormulaA] != -1 && m_speedFormula[Otc::SpeedFormulaB] != -1
        && m_speedFormula[Otc::SpeedFormulaC] != -1;
}

void Creature::addTimedSquare(uint8 color)
{
    m_showTimedSquare = true;
    m_timedSquareColor = Color::from8bit(color);

    // schedule removal
    auto self = static_self_cast<Creature>();
    g_dispatcher.scheduleEvent([self]() {
        self->removeTimedSquare();
    }, VOLATILE_SQUARE_DURATION);
}


void Creature::updateShield()
{
    m_showShieldTexture = !m_showShieldTexture;

    if (m_shield != Otc::ShieldNone && m_shieldBlink) {
        auto self = static_self_cast<Creature>();
        g_dispatcher.scheduleEvent([self]() {
            self->updateShield();
        }, SHIELD_BLINK_TICKS);
    } else if (!m_shieldBlink)
        m_showShieldTexture = true;
}

bool Creature::getIdleSpriteRect(Rect& rect)
{
    if (m_outfit.getCategory() != ThingCategoryCreature || m_outfit.getMount() != 0)
        return false;
    ThingType* type = rawGetThingType();
    if (!type || type->isNull() || (type->getWidth() <= 1 && type->getHeight() <= 1))
        return false;

    // a mesma direção do Outfit::draw (diagonal vira leste/oeste) e o quadro parado
    Otc::Direction direction = m_walking ? m_walkDirection : m_direction;
    if (direction == Otc::NorthEast || direction == Otc::SouthEast)
        direction = Otc::East;
    else if (direction == Otc::NorthWest || direction == Otc::SouthWest)
        direction = Otc::West;
    int xPattern = std::min<int>((int)direction, type->getNumPatternX() - 1);

    Point dest;
    if (g_game.getFeature(Otc::GameCenteredOutfits))
        dest.x += (type->getWidth() - 1) * (g_sprites.spriteSize() / 2);
    rect = type->getDrawSize(dest, 0, xPattern, 0, 0, 0);
    // centro do corpo (colunas pesadas pelo alpha ao quadrado): a lança do Iron Valiant ou uma cauda comprida não tiram
    // o corpo do meio do sqm (getSpriteCenterShift); sem ele, o centro do retângulo
    if (!type->getDrawBodyCenterX(dest, 0, xPattern, 0, 0, 0, m_idleBodyCenterX))
        m_idleBodyCenterX = rect.left() + rect.width() / 2.0f;
    // treinador e NPC (pose diagonal, a cabeça fica de lado): o nome vai em cima da cabeça (getAutoInformationPoint).
    // É a média das direções (cabeça menos corpo), para o nome não pular quando a criatura vira
    m_idleHeadCenterX = -1;
    // todos: a altura da direção mais alta, para o nome não subir e descer quando a criatura vira
    m_idleMaxHeight = 0;
    for (int pattern = 0; pattern < std::min<int>(4, type->getNumPatternX()); ++pattern)
        m_idleMaxHeight = std::max<int>(m_idleMaxHeight, type->getDrawSize(dest, 0, pattern, 0, 0, 0).height());
    if (isPlayer() || isNpc()) {
        float sum = 0;
        int count = 0;
        for (int pattern = 0; pattern < std::min<int>(4, type->getNumPatternX()); ++pattern) {
            float head, body;
            if (type->getDrawHeadCenterX(dest, 0, pattern, 0, 0, 0, head) && type->getDrawBodyCenterX(dest, 0, pattern, 0, 0, 0, body)) {
                sum += head - body;
                ++count;
            }
        }
        if (count > 0)
            m_idleHeadCenterX = m_idleBodyCenterX + sum / count;
    }
    return rect.width() > 1 && rect.height() > 1;
}

bool Creature::getSpriteCenterShift(Point& shift)
{
    Rect rect;
    if (!getIdleSpriteRect(rect))
        return false;
    const int sprSize = g_sprites.spriteSize();
    // centro do sprite no centro do sqm e os pés (base do sprite) 2 px acima do fim do sqm
    shift.x = (int)std::round(sprSize / 2.0f - m_idleBodyCenterX);
    shift.y = (sprSize - 2 * g_sprites.getOffsetFactor()) - (rect.top() + rect.height());
    return true;
}

bool Creature::getAutoInformationPoint(Point& point)
{
    Rect rect;
    Point shift;
    if (!getIdleSpriteRect(rect) || !getSpriteCenterShift(shift))
        return false;
    const int sprSize = g_sprites.spriteSize();
    // depois de centralizado, o sprite fica no meio do sqm: nome e barras no centro e em cima dele (treinador e NPC: em
    // cima da cabeça)
    float centerX = m_idleHeadCenterX >= 0 ? m_idleHeadCenterX + shift.x : sprSize / 2.0f;
    float top = (float)(rect.top() + shift.y);
    // a altura da direção mais alta (os pés ficam no mesmo lugar), para o nome não subir e descer quando a criatura vira
    if (m_idleMaxHeight > 0)
        top = (float)(rect.top() + rect.height() + shift.y - m_idleMaxHeight);
    if (m_scale != 1.0f) {
        // criatura com escala (baby): o sprite encolhe em volta dos pés, no centro do sqm (ver Creature::draw)
        top = sprSize + (top - sprSize) * m_scale;
        centerX = sprSize / 2.0f + (centerX - sprSize / 2.0f) * m_scale;
    }
    // o mapview soma este ponto ao lugar da criatura sem o deslocamento do outfit: desconta aqui
    // o topo do sprite: o MapView sobe as barras (em pixels da tela) para ficarem inteiras acima da cabeça
    point = Point((int)std::round(centerX), (int)std::round(top));
    return true;
}

Point Creature::getDrawOffset()
{
    Point drawOffset;
    if (m_walking) {
        if (m_walkingTile)
            drawOffset -= Point(1, 1) * m_walkingTile->getDrawElevation() * g_sprites.getOffsetFactor();
        drawOffset += m_walkOffset;
    } else {
        const TilePtr& tile = getTile();
        if (tile)
            drawOffset -= Point(1, 1) * tile->getDrawElevation() * g_sprites.getOffsetFactor();
    }
    return drawOffset;
}

uint16 Creature::getStepDuration(bool ignoreDiagonal, Otc::Direction dir)
{
    uint16 speed = m_speed;
    if (speed < 1)
        return 0;

    if (g_game.getFeature(Otc::GameNewSpeedLaw))
        speed *= 2;

    // todos os pisos tem a mesma velocidade, igual ao servidor (creature.cpp getStepDuration)
    uint16 groundSpeed = 100;

    int interval = 1000;
    if (groundSpeed > 0 && speed > 0)
        interval = 1000 * groundSpeed;

    if (g_game.getFeature(Otc::GameNewSpeedLaw) && hasSpeedFormula()) {
        int formulatedSpeed = 1;
        if (speed > -m_speedFormula[Otc::SpeedFormulaB]) {
            formulatedSpeed = std::max<int>(1, (int)floor((m_speedFormula[Otc::SpeedFormulaA] * log((speed / 2)
                                                                                                    + m_speedFormula[Otc::SpeedFormulaB]) + m_speedFormula[Otc::SpeedFormulaC]) + 0.5));
        }
        interval = std::floor(interval / (double)formulatedSpeed);
    } else
        interval /= speed;

    if (g_game.getClientVersion() >= 900 && !g_game.getFeature(Otc::GameNewWalking))
        interval = std::ceil((float)interval / (float)g_game.getServerBeat()) * g_game.getServerBeat();

    // passo na diagonal dura 1,4x o passo reto, igual ao servidor (DIAGONAL_STEP_PERCENT em server/src/const.h)
    float factor = 1.4f;

    interval = std::max<int>(interval, g_game.getServerBeat());

    if (!ignoreDiagonal && (m_lastStepDirection == Otc::NorthWest || m_lastStepDirection == Otc::NorthEast ||
                            m_lastStepDirection == Otc::SouthWest || m_lastStepDirection == Otc::SouthEast))
        interval *= factor;

    if (!isServerWalking() && g_game.getFeature(Otc::GameSlowerManualWalking)) {
        interval += 25;
    }
    if (isServerWalking() && g_game.getFeature(Otc::GameNewWalking) && m_stepDuration > 0) // just use server value
    {
        interval = m_stepDuration;
    }

    return interval;
}

Point Creature::getDisplacement()
{
    if (m_outfit.getCategory() == ThingCategoryEffect)
        return Point(8, 8) * g_sprites.getOffsetFactor();
    else if (m_outfit.getCategory() == ThingCategoryItem)
        return Point(0, 0);

    if (m_outfit.getMount() != 0) {
        auto datType = g_things.rawGetThingType(m_outfit.getMount(), ThingCategoryCreature);
        return datType->getDisplacement() * g_sprites.getOffsetFactor();
    }

    return Thing::getDisplacement() * g_sprites.getOffsetFactor();
}

int Creature::getDisplacementX()
{
    if (m_outfit.getCategory() == ThingCategoryEffect)
        return 8 * g_sprites.getOffsetFactor();
    else if (m_outfit.getCategory() == ThingCategoryItem)
        return 0;

    if (m_outfit.getMount() != 0) {
        auto datType = g_things.rawGetThingType(m_outfit.getMount(), ThingCategoryCreature);
        return datType->getDisplacementX() * g_sprites.getOffsetFactor();
    }

    return Thing::getDisplacementX() * g_sprites.getOffsetFactor();
}

int Creature::getDisplacementY()
{
    if (m_outfit.getCategory() == ThingCategoryEffect)
        return 8 * g_sprites.getOffsetFactor();
    else if (m_outfit.getCategory() == ThingCategoryItem)
        return 0;

    if (m_outfit.getMount() != 0) {
        auto datType = g_things.rawGetThingType(m_outfit.getMount(), ThingCategoryCreature);
        if (datType) {
            return datType->getDisplacementY() * g_sprites.getOffsetFactor();
        }
    }

    return Thing::getDisplacementY() * g_sprites.getOffsetFactor();
}

int Creature::getExactSize(int layer, int xPattern, int yPattern, int zPattern, int animationPhase)
{
    int exactSize = 0;

    animationPhase = 0;
    xPattern = Otc::South;

    zPattern = 0;
    if (m_outfit.getMount() != 0)
        zPattern = 1;

    for (yPattern = 0; yPattern < getNumPatternY(); yPattern++) {
        if (yPattern > 0 && !(m_outfit.getAddons() & (1 << (yPattern - 1))))
            continue;

        for (layer = 0; layer < getLayers(); ++layer)
            exactSize = std::max<int>(exactSize, Thing::getExactSize(layer, xPattern, yPattern, zPattern, animationPhase));
    }

    return exactSize;
}

const ThingTypePtr& Creature::getThingType()
{
    return g_things.getThingType(m_outfit.getId(), ThingCategoryCreature);
}

ThingType* Creature::rawGetThingType()
{
    return g_things.rawGetThingType(m_outfit.getId(), ThingCategoryCreature);
}

void Creature::setText(const std::string& text, const Color& color)
{
    if (!m_text) {
        m_text = StaticTextPtr(new StaticText());
    }
    m_text->setText(text);
    m_text->setColor(color);
}

std::string Creature::getText()
{
    if (!m_text) {
        return "";
    }
    return m_text->getText();
}


// widgets
void Creature::addTopWidget(const UIWidgetPtr& widget)
{
    if (!widget) return;
    if (std::find(m_topWidgets.begin(), m_topWidgets.end(), widget) == m_topWidgets.end()) {
        m_topWidgets.push_back(widget);
    }
}

void Creature::addBottomWidget(const UIWidgetPtr& widget)
{
    if (!widget) return;
    if (std::find(m_bottomWidgets.begin(), m_bottomWidgets.end(), widget) == m_bottomWidgets.end()) {
        m_bottomWidgets.push_back(widget);
    }
}

void Creature::addDirectionalWidget(const UIWidgetPtr& widget)
{
    if (!widget) return;
    if (std::find(m_directionalWidgets.begin(), m_directionalWidgets.end(), widget) == m_directionalWidgets.end()) {
        m_directionalWidgets.push_back(widget);
    }
}

void Creature::removeTopWidget(const UIWidgetPtr& widget)
{
    auto it = std::remove(m_topWidgets.begin(), m_topWidgets.end(), widget);
    while(it != m_topWidgets.end()) {
        (*it)->destroy();
        it = m_topWidgets.erase(it);
    }
}

void Creature::removeBottomWidget(const UIWidgetPtr& widget)
{
    auto it = std::remove(m_bottomWidgets.begin(), m_bottomWidgets.end(), widget);
    while (it != m_topWidgets.end()) {
        (*it)->destroy();
        it = m_bottomWidgets.erase(it);
    }
}

void Creature::removeDirectionalWidget(const UIWidgetPtr& widget)
{    
    auto it = m_directionalWidgets.erase(std::remove(m_directionalWidgets.begin(), m_directionalWidgets.end(), widget));
    while (it != m_topWidgets.end()) {
        (*it)->destroy();
        it = m_directionalWidgets.erase(it);
    }

}

std::list<UIWidgetPtr> Creature::getTopWidgets()
{
    return m_topWidgets;
}

std::list<UIWidgetPtr> Creature::getBottomWidgets()
{
    return m_bottomWidgets;
}

std::list<UIWidgetPtr> Creature::getDirectionalWdigets()
{
    return m_directionalWidgets;
}

void Creature::clearWidgets()
{
    clearTopWidgets();
    clearBottomWidgets();
    clearDirectionalWidgets();
}

void Creature::clearTopWidgets()
{
    for (auto& widget : m_topWidgets) {
        widget->destroy();
    }
    m_topWidgets.clear();
}

void Creature::clearBottomWidgets()
{
    for (auto& widget : m_bottomWidgets) {
        widget->destroy();
    }
    m_bottomWidgets.clear();
}

void Creature::clearDirectionalWidgets()
{
    for (auto& widget : m_directionalWidgets) {
        widget->destroy();
    }
    m_directionalWidgets.clear();
}

void Creature::drawTopWidgets(const Point& dest, const Otc::Direction direction)
{
    if (direction == Otc::North || direction == Otc::West) {
        for (auto& widget : m_directionalWidgets) {
            Rect dest_rect = widget->getRect();
            dest_rect = Rect(dest - Point(dest_rect.width() / 2, dest_rect.height() / 2), dest_rect.width(), dest_rect.height());
            widget->setRect(dest_rect);
            widget->draw(dest_rect, Fw::ForegroundPane);
        }
    }
    for (auto& widget : m_topWidgets) {
        Rect dest_rect = widget->getRect();
        dest_rect = Rect(dest - Point(dest_rect.width() / 2, dest_rect.height() / 2), dest_rect.width(), dest_rect.height());
        widget->setRect(dest_rect);
        widget->draw(dest_rect, Fw::ForegroundPane);
    }
}

void Creature::drawBottomWidgets(const Point& dest, const Otc::Direction direction)
{
    for (auto& widget : m_bottomWidgets) {
        Rect dest_rect = widget->getRect();
        dest_rect = Rect(dest - Point(dest_rect.width() / 2, dest_rect.height() / 2), dest_rect.width(), dest_rect.height());
        widget->setRect(dest_rect);
        widget->draw(dest_rect, Fw::ForegroundPane);
    }

    if (direction == Otc::South || direction == Otc::East) {
        for (auto& widget : m_directionalWidgets) {
            Rect dest_rect = widget->getRect();
            dest_rect = Rect(dest - Point(dest_rect.width() / 2, dest_rect.height() / 2), dest_rect.width(), dest_rect.height());
            widget->setRect(dest_rect);
            widget->draw(dest_rect, Fw::ForegroundPane);
        }
    }
}

void Creature::setProgressBar(uint32 duration, bool ltr)
{
    if (m_progressBarUpdateEvent) {
        m_progressBarUpdateEvent->cancel();
        m_progressBarUpdateEvent = nullptr;
    }

    if (duration > 0) {
        m_progressBarTimer.restart();
        updateProgressBar(duration, ltr);
    } else
        m_progressBarPercent = 0;

    callLuaField("onProgressBarStart", duration, ltr);
}

void Creature::updateProgressBar(uint32 duration, bool ltr)
{
    if (m_progressBarTimer.ticksElapsed() < duration) {
        if (ltr)
            m_progressBarPercent = abs(m_progressBarTimer.ticksElapsed() / static_cast<double>(duration) * 100);
        else
            m_progressBarPercent = abs((m_progressBarTimer.ticksElapsed() / static_cast<double>(duration) * 100) - 100);

        auto self = static_self_cast<Creature>();
        m_progressBarUpdateEvent = g_dispatcher.scheduleEvent([=] {
            self->updateProgressBar(duration, ltr);
        }, 50);
    } else {
        m_progressBarPercent = 0;
    }
    callLuaField("onProgressBarUpdate", m_progressBarPercent, duration, ltr);
}

void Creature::setTitle(const std::string& title, const std::string& font, const Color& color)
{
    m_titleCache.setText(title);
    if (!font.empty()) {
        m_titleCache.setFont(g_fonts.getFont(font));
    }
    m_titleColor = color;
}
