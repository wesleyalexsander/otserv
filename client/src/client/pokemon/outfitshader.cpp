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

// Shader no outfit (game_outfitshaders e auras das formas): a sprite é isolada com margem antes do shader
// (DrawQueueItemOutfitWithShader, declarado em outfit.h)

#include "../outfit.h"
#include "../game.h"
#include "../spritemanager.h"
#include <framework/graphics/painter.h>
#include <framework/graphics/drawcache.h>
#include <framework/graphics/drawqueue.h>
#include <framework/graphics/atlas.h>
#include <framework/graphics/texturemanager.h>
#include <framework/graphics/image.h>
#include <framework/graphics/framebuffermanager.h>
#include <framework/graphics/shadermanager.h>

// margem transparente (em pixels da sprite) em volta da sprite isolada: shaders como o outfit_aura desenham uma aura
// para fora da sprite
static const int OUTFIT_SHADER_MARGIN = 28;


// aura parametrizada: "outfit_aura#MEIO#PONTAS/pulsação,intensidade,pontas,velocidade,tom" (só MEIO é obrigatório;
// sem PONTAS, elas são o meio escurecido). Devolve o nome do shader sem os parâmetros.
struct AuraParams {
    bool enabled = false;
    Color color = Color::white, outer = Color::white;
    float tint = 0.45f, flickerSpeed = 9.0f, flickerDepth = 0.12f, tongueFreq = 1.0f, flameSpeed = 1.0f;
};

static bool parseHexColor(const std::string& hex, Color& color)
{
    if (hex.size() != 6 || hex.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos)
        return false;
    unsigned value = std::stoul(hex, nullptr, 16);
    color = Color((uint8)((value >> 16) & 0xFF), (uint8)((value >> 8) & 0xFF), (uint8)(value & 0xFF));
    return true;
}

static std::string parseAuraShader(const std::string& shader, AuraParams& aura)
{
    size_t hash = shader.find('#');
    if (hash == std::string::npos)
        return shader;
    std::string rest = shader.substr(hash + 1);
    std::string params;
    size_t slash = rest.find('/');
    if (slash != std::string::npos) {
        params = rest.substr(slash + 1);
        rest = rest.substr(0, slash);
    }
    size_t second = rest.find('#');
    std::string mid = rest.substr(0, second);
    if (!parseHexColor(mid, aura.color))
        return shader.substr(0, hash);
    aura.enabled = true;
    if (second == std::string::npos || !parseHexColor(rest.substr(second + 1), aura.outer))
        aura.outer = Color((uint8)(aura.color.r() * 0.55f), (uint8)(aura.color.g() * 0.55f), (uint8)(aura.color.b() * 0.55f));
    float* values[] = { &aura.flickerSpeed, &aura.flickerDepth, &aura.tongueFreq, &aura.flameSpeed, &aura.tint };
    size_t start = 0;
    for (float* value : values) {
        if (start >= params.size())
            break;
        size_t comma = params.find(',', start);
        std::string part = params.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        try {
            if (!part.empty())
                *value = std::stof(part);
        } catch (...) {}
        if (comma == std::string::npos)
            break;
        start = comma + 1;
    }
    return shader.substr(0, hash);
}

void DrawQueueItemOutfitWithShader::draw()
{
    if (!m_texture) return;
    AuraParams aura;
    PainterShaderProgramPtr shader = g_shaders.getShader(parseAuraShader(m_shader, aura));
    if (!shader) return DrawQueueItemTexturedRect::draw();

    // A textura do outfit e uma folha com todos os quadros lado a lado: um shader que olha em volta de cada pixel
    // (brilho, contorno) pegaria os quadros vizinhos. Entao a sprite e copiada sozinha, com margem transparente, e a
    // camada de cores (template, em m_src + m_offset) vai ao lado dela; o shader le dessa copia.
    const int margin = OUTFIT_SHADER_MARGIN;
    const Size cell = m_src.size() + Size(margin * 2, margin * 2);
    const bool hasTemplate = m_offset != Point(0, 0); // outfit de uma camada so nao tem template
    // framebuffer onde a sprite (e a camada de cores) e copiada sozinha antes do shader; e do g_framebuffers, que o
    // libera antes do fim do client (um FrameBufferPtr estatico seria destruido depois, e o ~FrameBuffer quebra)
    const FrameBufferPtr& isolationFramebuffer = g_framebuffers.getOutfitIsolationFrameBuffer();
    isolationFramebuffer->resize(Size(hasTemplate ? cell.width() * 2 : cell.width(), cell.height()));
    isolationFramebuffer->bind();
    g_painter->clear(Color::alpha);
    g_painter->resetColor();
    g_painter->drawTexturedRect(Rect(margin, margin, m_src.size()), m_texture, m_src);
    if (hasTemplate)
        g_painter->drawTexturedRect(Rect(cell.width() + margin, margin, m_src.size()), m_texture,
                                    Rect(m_src.topLeft() + m_offset, m_src.size()));
    isolationFramebuffer->release();
    const TexturePtr& isolated = isolationFramebuffer->getTexture();

    // o shader ve a resolucao de quem esta sendo desenhado (mapa), mesmo dentro do framebuffer temporario
    Size outerResolution = g_painter->getResolution();
    bool scaled = m_dest.size() != m_src.size();
    float fx = (float)m_dest.width() / std::max(1, m_src.width());
    float fy = (float)m_dest.height() / std::max(1, m_src.height());
    // centro da criatura dentro da celula (a sprite no tamanho original com a margem em volta)
    Point cellCenter(margin + (int)std::round((m_center.x - m_dest.left()) / fx),
                     margin + (int)std::round((m_center.y - m_dest.top()) / fy));

    Rect drawRect;
    Point center;
    if (scaled) {
        // menor/maior que o original: o shader desenha a celula no tamanho original e o resultado e reduzido
        g_framebuffers.getTemporaryFrameBuffer()->resize(cell);
        g_framebuffers.getTemporaryFrameBuffer()->bind();
        g_painter->clear(Color::alpha);
        g_painter->setShaderResolution(outerResolution);
        drawRect = Rect(0, 0, cell);
        center = cellCenter;
    } else {
        drawRect = Rect(m_dest.topLeft() - Point(margin, margin), cell);
        center = drawRect.topLeft() + cellCenter;
    }

    Matrix4 mat4;
    for (int x = 0; x < 4; ++x) {
        Color color = Color::getOutfitColor((m_colors >> (x * 8)) & 0xFF);
        mat4(x + 1, 1) = color.rF();
        mat4(x + 1, 2) = color.gF();
        mat4(x + 1, 3) = color.bF();
        mat4(x + 1, 4) = color.aF();
    }
    g_painter->setShaderProgram(shader);
    g_painter->setOffset(Point(hasTemplate ? cell.width() : 0, 0));
    shader->setMatrixColor(mat4);
    if (aura.enabled)
        shader->setAura(aura.color, aura.tint, aura.outer, aura.flickerSpeed, aura.flickerDepth, aura.tongueFreq,
                        aura.flameSpeed);
    shader->setCenter(center);
    shader->bindMultiTextures();
    g_painter->drawTexturedRect(drawRect, isolated, Rect(0, 0, cell));
    g_painter->resetShaderProgram();

    if (scaled) {
        g_painter->setShaderResolution(Size());
        g_framebuffers.getTemporaryFrameBuffer()->release();
        g_painter->resetColor();
        // a celula (sprite + margem) vai para o destino com a margem na mesma proporcao
        int mx = (int)std::round(margin * fx);
        int my = (int)std::round(margin * fy);
        g_framebuffers.getTemporaryFrameBuffer()->draw(Rect(m_dest.left() - mx, m_dest.top() - my,
                                                             m_dest.width() + mx * 2, m_dest.height() + my * 2));
    }
}
