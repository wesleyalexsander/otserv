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

// Pokémon com sprite maior que 1 sqm: o corpo fica centralizado no sqm e o nome e as barras ficam em cima dele
// (declarado em creature.h e thingtype.h)

#include "../creature.h"
#include "../thingtype.h"
#include "../spritemanager.h"
#include "../game.h"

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
    m_idleHasHead = false;
    m_idleMaxBottom = -1;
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
        if (count > 0) {
            m_idleHeadCenterX = m_idleBodyCenterX + sum / count;
            m_idleHasHead = true;
        }
        // o desenho do treinador fica no mesmo lugar do quadro em todas as direções: a base e o topo são os de todas
        // elas juntas, senão o corpo (e o nome junto) sobe e desce quando ele vira (capa, sombra mais baixa de lado)
        m_idleMinTop = rect.top();
        m_idleMaxBottom = rect.top() + rect.height();
        for (int pattern = 0; pattern < std::min<int>(4, type->getNumPatternX()); ++pattern) {
            Rect other = type->getDrawSize(dest, 0, pattern, 0, 0, 0);
            if (other.width() <= 1 || other.height() <= 1)
                continue;
            m_idleMinTop = std::min<int>(m_idleMinTop, other.top());
            m_idleMaxBottom = std::max<int>(m_idleMaxBottom, other.top() + other.height());
        }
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
    int bottom = m_idleMaxBottom >= 0 ? m_idleMaxBottom : rect.top() + rect.height();
    shift.y = (sprSize - 2 * g_sprites.getOffsetFactor()) - bottom;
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
    float centerX = m_idleHasHead ? sprSize / 2.0f + (m_idleHeadCenterX - m_idleBodyCenterX) : sprSize / 2.0f;
    float top = (float)(rect.top() + shift.y);
    // a altura da direção mais alta (os pés ficam no mesmo lugar), para o nome não subir e descer quando a criatura vira
    if (m_idleMaxBottom >= 0)
        top = (float)(m_idleMinTop + shift.y);
    else if (m_idleMaxHeight > 0)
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

bool ThingType::getDrawHeadCenterX(const Point& dest, int layer, int xPattern, int yPattern, int zPattern, int animationPhase, float& x)
{
    if (m_null || animationPhase < 0 || animationPhase >= m_animationPhases)
        return false;

    const TexturePtr& texture = getTexture(animationPhase);
    if (!texture)
        return false;

    uint frameIndex = getTextureIndex(layer, xPattern, yPattern, zPattern);
    if (frameIndex >= m_texturesFramesHeadX[animationPhase].size() || m_texturesFramesHeadX[animationPhase][frameIndex] < 0)
        return false;

    x = dest.x + m_texturesFramesHeadX[animationPhase][frameIndex] - m_displacement.x - (m_size.width() - 1) * g_sprites.spriteSize();
    return true;
}

bool ThingType::getDrawBodyCenterX(const Point& dest, int layer, int xPattern, int yPattern, int zPattern, int animationPhase, float& x)
{
    if (m_null || animationPhase < 0 || animationPhase >= m_animationPhases)
        return false;

    const TexturePtr& texture = getTexture(animationPhase);
    if (!texture)
        return false;

    uint frameIndex = getTextureIndex(layer, xPattern, yPattern, zPattern);
    if (frameIndex >= m_texturesFramesBodyX[animationPhase].size() || m_texturesFramesBodyX[animationPhase][frameIndex] < 0)
        return false;

    x = dest.x + m_texturesFramesBodyX[animationPhase][frameIndex] - m_displacement.x - (m_size.width() - 1) * g_sprites.spriteSize();
    return true;
}
