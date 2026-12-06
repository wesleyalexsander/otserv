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

#include "uiwidget.h"
#include <framework/graphics/emojifont.h>
#include "uitranslator.h"
#include <framework/graphics/fontmanager.h>
#include <framework/graphics/painter.h>
#include <framework/core/application.h>

void UIWidget::initText()
{
    m_font = g_fonts.getDefaultFont();
    m_textAlign = Fw::AlignCenter;
}

void UIWidget::updateText()
{
    if (m_textWrap && m_rect.isValid()) {
        m_drawTextColors = m_textColors;
        m_drawText = m_font->wrapText(m_text, getWidth() - m_textOffset.x, &m_drawTextColors);
    } else {
        m_drawText = m_text;
        m_drawTextColors = m_textColors;
    }

    // update rect size
    if(!m_rect.isValid() || m_textHorizontalAutoResize || m_textVerticalAutoResize) {
        Size textBoxSize = getTextSize();
        textBoxSize += Size(m_padding.left + m_padding.right, m_padding.top + m_padding.bottom) + m_textOffset.toSize();
        Size size = getSize();
        if(size.width() <= 0 || (m_textHorizontalAutoResize && !m_textWrap))
            size.setWidth(textBoxSize.width());
        if(size.height() <= 0 || m_textVerticalAutoResize)
            size.setHeight(textBoxSize.height());
        setSize(size);
    }

    m_textMustRecache = true;
}

void UIWidget::parseTextStyle(const OTMLNodePtr& styleNode)
{
    for(const OTMLNodePtr& node : styleNode->children()) {
        if(node->tag() == "text")
            setText(node->value());
        else if(node->tag() == "text-align")
            setTextAlign(Fw::translateAlignment(node->value()));
        else if(node->tag() == "text-offset")
            setTextOffset(node->value<Point>());
        else if(node->tag() == "text-wrap")
            setTextWrap(node->value<bool>());
        else if(node->tag() == "text-auto-resize")
            setTextAutoResize(node->value<bool>());
        else if(node->tag() == "text-horizontal-auto-resize")
            setTextHorizontalAutoResize(node->value<bool>());
        else if(node->tag() == "text-vertical-auto-resize")
            setTextVerticalAutoResize(node->value<bool>());
        else if(node->tag() == "text-only-upper-case")
            setTextOnlyUpperCase(node->value<bool>());
        else if(node->tag() == "text-emoji")
            setTextEmoji(node->value<bool>());
        else if(node->tag() == "font")
            setFont(node->value());
        else if (node->tag() == "shadow")
            setShadow(node->value<bool>());
    }
}

void UIWidget::drawText(const Rect& screenCoords)
{
    if(m_drawText.length() == 0 || m_color.aF() == 0.0f)
        return;

    if(screenCoords != m_textCachedScreenCoords || m_textMustRecache) {
        Rect coords = Rect(screenCoords.topLeft() + m_textOffset, screenCoords.bottomRight());
        m_textMustRecache = false;
        m_textCachedScreenCoords = coords;
    }

    if (!m_drawTextColors.empty()) {
        m_font->drawColoredText(m_drawText, m_textCachedScreenCoords, m_textAlign, m_drawTextColors, m_shadow);
    } else {
        m_font->drawText(m_drawText, m_textCachedScreenCoords, m_textAlign, m_color, m_shadow);
    }

    if (!m_emojis.empty())
        drawEmojis(m_drawText, m_font->calculateEmojiRects(m_drawText, m_textCachedScreenCoords, m_textAlign));
}

// desenha os emojis do texto nos retangulos dos EMOJI_GLYPH (na ordem de m_emojis)
void UIWidget::drawEmojis(const std::string& text, const std::vector<Rect>& rects)
{
    for (size_t i = 0; i < rects.size() && i < m_emojis.size(); ++i) {
        if (rects[i].isValid())
            g_emojiFont.draw(m_emojis[i], rects[i]);
    }
}

// ":codigo:" vira EMOJI_GLYPH; um texto que ja tem EMOJI_GLYPH (o proprio m_text de volta) usa os codigos atuais
std::string UIWidget::encodeEmojis(std::string text)
{
    if (!m_textEmoji) {
        m_emojis.clear();
        return text;
    }
    std::vector<std::string> codes;
    text = g_emojiFont.encode(EmojiFont::decode(text, m_emojis), &codes);
    m_emojis = codes;
    return text;
}

void UIWidget::setTextEmoji(bool textEmoji)
{
    if (m_textEmoji == textEmoji)
        return;
    std::string text = getLuaText();
    m_textEmoji = textEmoji;
    m_emojis.clear();
    m_text = "";
    setText(text, true);
}

std::string UIWidget::getLuaText()
{
    return EmojiFont::decode(m_text, m_emojis);
}

void UIWidget::onTextChange(const std::string& text, const std::string& oldText)
{
    callLuaField("onTextChange", text, oldText);
}

void UIWidget::onFontChange(const std::string& font)
{
    callLuaField("onFontChange", font);
}

void UIWidget::setText(std::string text, bool dontFireLuaCall)
{
    // aceita UTF-8 (otui, Lua, servidor): as fontes desenham bytes Windows-1252
    text = stdext::utf8_to_display(text);

    if(m_textOnlyUpperCase)
        stdext::toupper(text);

    std::vector<std::string> oldEmojis = m_emojis;
    text = encodeEmojis(text);

    m_textColors.clear();
    m_drawTextColors.clear();

    if(m_text == text && m_emojis == oldEmojis)
        return;

    std::string oldText = m_text;
    m_text = text;
    updateText();

    if(!dontFireLuaCall) {
        // o Lua ve os emojis como ":codigo:"
        onTextChange(getLuaText(), EmojiFont::decode(oldText, oldEmojis));
    }
}

void UIWidget::setColoredText(const std::vector<std::string>& texts, bool dontFireLuaCall)
{
    m_textColors.clear();
    m_drawTextColors.clear();

    std::string text = "";
    std::vector<std::string> codes;
    for(size_t i = 0, p = 0; i < texts.size() - 1; i += 2) {
        Color c(Color::white);
        stdext::cast<Color>(texts[i + 1], c);
        // cada trecho e convertido antes de contar os caracteres (a posicao das cores depende disso)
        std::string part = stdext::utf8_to_display(texts[i]);
        if (m_textEmoji)
            part = g_emojiFont.encode(part, &codes);
        text += part;
        for (auto& c : part) {
            if ((uint8)c >= 32)
                p += 1;
        }
        m_textColors.push_back(std::make_pair(p, c));
    }

    if (m_textOnlyUpperCase)
        stdext::toupper(text);

    m_emojis = codes;
    std::string oldText = m_text;
    m_text = text;
    updateText();

    if (!dontFireLuaCall) {
        onTextChange(text, oldText);
    }
}

void UIWidget::setFont(const std::string& fontName)
{
    m_font = g_fonts.getFont(fontName);
    updateText();
    onFontChange(fontName);
}
