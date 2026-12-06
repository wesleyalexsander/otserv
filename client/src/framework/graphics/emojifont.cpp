#include "emojifont.h"

#include <framework/core/resourcemanager.h>
#include <framework/core/logger.h>
#include "texturemanager.h"
#include "drawqueue.h"
#include "texture.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

EmojiFont g_emojiFont;

// desenha em SUPERSAMPLE vezes o tamanho e reduz: as camadas pequenas ficam sem emendas e o contorno mais suave
static const int SUPERSAMPLE = 3;

uint16 EmojiFont::u16(uint32 offset) const
{
    if (offset + 2 > m_data.size()) return 0;
    const uint8* p = (const uint8*)m_data.data() + offset;
    return (uint16)((p[0] << 8) | p[1]);
}

uint32 EmojiFont::u32(uint32 offset) const
{
    if (offset + 4 > m_data.size()) return 0;
    const uint8* p = (const uint8*)m_data.data() + offset;
    return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) | ((uint32)p[2] << 8) | p[3];
}

uint32 EmojiFont::findTable(const char* tag)
{
    uint16 numTables = u16(4);
    for (uint16 i = 0; i < numTables; ++i) {
        uint32 record = 12 + 16 * i;
        if (record + 16 > m_data.size()) break;
        if (memcmp(m_data.data() + record, tag, 4) == 0)
            return u32(record + 8);
    }
    return 0;
}

// COLR v0: glifo base -> camadas (glifo + índice na paleta)
void EmojiFont::parseColr(uint32 offset)
{
    uint16 numBase = u16(offset + 2);
    uint32 baseOffset = offset + u32(offset + 4);
    uint32 layerOffset = offset + u32(offset + 8);
    for (uint16 i = 0; i < numBase; ++i) {
        uint32 record = baseOffset + 6 * i;
        uint16 glyph = u16(record);
        uint16 first = u16(record + 2);
        uint16 count = u16(record + 4);
        std::vector<Layer>& layers = m_layers[glyph];
        for (uint16 j = 0; j < count; ++j) {
            uint32 layer = layerOffset + 4 * (first + j);
            layers.push_back({ u16(layer), u16(layer + 2) });
        }
    }
}

// CPAL: primeira paleta, cores em BGRA
void EmojiFont::parseCpal(uint32 offset)
{
    uint16 numEntries = u16(offset + 2);
    uint32 recordsOffset = offset + u32(offset + 8);
    uint16 firstIndex = u16(offset + 12);
    for (uint16 i = 0; i < numEntries; ++i) {
        uint32 record = recordsOffset + 4 * (firstIndex + i);
        if (record + 4 > m_data.size()) break;
        const uint8* p = (const uint8*)m_data.data() + record;
        m_palette.push_back((uint32)p[2] | ((uint32)p[1] << 8) | ((uint32)p[0] << 16) | ((uint32)p[3] << 24));
    }
}

// GSUB tipo 4 (ligaduras): bandeiras e sequências com ZWJ viram um glifo só
void EmojiFont::parseLigatures(uint32 subtable)
{
    if (u16(subtable) != 1) return;
    uint32 coverage = subtable + u16(subtable + 2);
    uint16 setCount = u16(subtable + 4);

    // glifos da cobertura, na ordem dos LigatureSets
    std::vector<uint16> covered;
    uint16 format = u16(coverage);
    if (format == 1) {
        uint16 count = u16(coverage + 2);
        for (uint16 i = 0; i < count; ++i)
            covered.push_back(u16(coverage + 4 + 2 * i));
    } else if (format == 2) {
        uint16 ranges = u16(coverage + 2);
        for (uint16 i = 0; i < ranges; ++i) {
            uint32 range = coverage + 4 + 6 * i;
            uint16 start = u16(range), end = u16(range + 2), startIndex = u16(range + 4);
            if (covered.size() < (size_t)startIndex + (end - start + 1))
                covered.resize((size_t)startIndex + (end - start + 1));
            for (uint32 g = start; g <= end; ++g)
                covered[startIndex + (g - start)] = (uint16)g;
        }
    }

    for (uint16 i = 0; i < setCount && i < covered.size(); ++i) {
        uint32 set = subtable + u16(subtable + 6 + 2 * i);
        uint16 ligCount = u16(set);
        for (uint16 j = 0; j < ligCount; ++j) {
            uint32 lig = set + u16(set + 2 + 2 * j);
            uint16 ligGlyph = u16(lig);
            uint16 components = u16(lig + 2);
            std::vector<uint16> rest;
            for (uint16 k = 1; k < components; ++k)
                rest.push_back(u16(lig + 4 + 2 * (k - 1)));
            m_ligatures[covered[i]].push_back({ rest, ligGlyph });
        }
    }
}

void EmojiFont::parseGsub(uint32 offset)
{
    uint32 lookupList = offset + u16(offset + 8);
    uint16 lookupCount = u16(lookupList);
    for (uint16 i = 0; i < lookupCount; ++i) {
        uint32 lookup = lookupList + u16(lookupList + 2 + 2 * i);
        uint16 type = u16(lookup);
        uint16 subCount = u16(lookup + 4);
        for (uint16 j = 0; j < subCount; ++j) {
            uint32 subtable = lookup + u16(lookup + 6 + 2 * j);
            if (type == 7 && u16(subtable + 2) == 4) // extensão apontando para ligaduras
                parseLigatures(subtable + u32(subtable + 4));
            else if (type == 4)
                parseLigatures(subtable);
        }
    }
}

bool EmojiFont::load()
{
    if (m_loaded) return true;
    if (m_failed) return false;
    m_failed = true;
    try {
        m_data = g_resources.readFileContents(m_file);
    } catch (stdext::exception& e) {
        g_logger.error(stdext::format("Unable to load emoji font '%s': %s", m_file, e.what()));
        return false;
    }

    auto info = std::make_shared<stbtt_fontinfo>();
    const unsigned char* buffer = (const unsigned char*)m_data.data();
    if (!stbtt_InitFont(info.get(), buffer, stbtt_GetFontOffsetForIndex(buffer, 0))) {
        g_logger.error(stdext::format("Invalid emoji font '%s'", m_file));
        return false;
    }
    m_info = info;

    uint32 colr = findTable("COLR"), cpal = findTable("CPAL"), gsub = findTable("GSUB");
    if (!colr || !cpal) {
        g_logger.error(stdext::format("Emoji font '%s' has no COLR/CPAL tables", m_file));
        return false;
    }
    parseColr(colr);
    parseCpal(cpal);
    if (gsub)
        parseGsub(gsub);

    m_failed = false;
    m_loaded = true;
    return true;
}

uint16 EmojiFont::glyphFor(const std::vector<uint32>& codepoints)
{
    stbtt_fontinfo* info = (stbtt_fontinfo*)m_info.get();
    auto tryGlyphs = [&](const std::vector<uint32>& cps) -> uint16 {
        std::vector<uint16> glyphs;
        for (uint32 cp : cps) {
            int glyph = stbtt_FindGlyphIndex(info, (int)cp);
            if (!glyph) return 0;
            glyphs.push_back((uint16)glyph);
        }
        if (glyphs.empty()) return 0;
        if (glyphs.size() == 1) return glyphs[0];
        auto it = m_ligatures.find(glyphs[0]);
        if (it == m_ligatures.end()) return 0;
        std::vector<uint16> rest(glyphs.begin() + 1, glyphs.end());
        for (auto& lig : it->second) {
            if (lig.first == rest) return lig.second;
        }
        return 0;
    };

    if (uint16 glyph = tryGlyphs(codepoints)) return glyph;
    // sem o seletor de variação (fe0f), que nem toda sequência traz
    std::vector<uint32> stripped;
    for (uint32 cp : codepoints)
        if (cp != 0xFE0F) stripped.push_back(cp);
    if (uint16 glyph = tryGlyphs(stripped)) return glyph;
    return stripped.empty() ? 0 : (uint16)stbtt_FindGlyphIndex(info, (int)stripped[0]);
}

ImagePtr EmojiFont::render(const std::string& spec)
{
    if (!load()) return nullptr;

    size_t at = spec.find('@');
    int size = at == std::string::npos ? 16 : std::max(4, std::min(128, atoi(spec.c_str() + at + 1)));
    std::vector<uint32> codepoints;
    for (const std::string& part : stdext::split(spec.substr(0, at), "-")) {
        uint32 cp = (uint32)strtoul(part.c_str(), nullptr, 16);
        if (cp) codepoints.push_back(cp);
    }
    uint16 glyph = glyphFor(codepoints);
    if (!glyph) return nullptr;

    stbtt_fontinfo* info = (stbtt_fontinfo*)m_info.get();
    std::vector<Layer> layers;
    auto it = m_layers.find(glyph);
    if (it != m_layers.end())
        layers = it->second;
    else
        layers.push_back({ glyph, 0xFFFF }); // sem camadas: o próprio glifo, em branco

    // caixa que cobre todas as camadas, em pixels do tamanho grande
    int big = size * SUPERSAMPLE;
    float scale = stbtt_ScaleForMappingEmToPixels(info, (float)big);
    int x0 = INT_MAX, y0 = INT_MAX, x1 = INT_MIN, y1 = INT_MIN;
    for (const Layer& layer : layers) {
        int lx0, ly0, lx1, ly1;
        stbtt_GetGlyphBitmapBox(info, layer.glyph, scale, scale, &lx0, &ly0, &lx1, &ly1);
        if (lx1 <= lx0 || ly1 <= ly0) continue;
        x0 = std::min(x0, lx0); y0 = std::min(y0, ly0);
        x1 = std::max(x1, lx1); y1 = std::max(y1, ly1);
    }
    if (x1 <= x0 || y1 <= y0) return nullptr;

    // o emoji é encaixado (sem distorcer) e centralizado no quadrado grande
    int boxW = x1 - x0, boxH = y1 - y0;
    float fit = std::min(1.0f, (float)big / std::max(boxW, boxH));
    if (fit < 1.0f) {
        scale *= fit;
        x0 = INT_MAX; y0 = INT_MAX; x1 = INT_MIN; y1 = INT_MIN;
        for (const Layer& layer : layers) {
            int lx0, ly0, lx1, ly1;
            stbtt_GetGlyphBitmapBox(info, layer.glyph, scale, scale, &lx0, &ly0, &lx1, &ly1);
            if (lx1 <= lx0 || ly1 <= ly0) continue;
            x0 = std::min(x0, lx0); y0 = std::min(y0, ly0);
            x1 = std::max(x1, lx1); y1 = std::max(y1, ly1);
        }
        boxW = x1 - x0; boxH = y1 - y0;
    }
    int offX = (big - boxW) / 2 - x0, offY = (big - boxH) / 2 - y0;

    std::vector<float> canvas((size_t)big * big * 4, 0.0f); // RGBA pré-multiplicado
    std::vector<unsigned char> mask;
    for (const Layer& layer : layers) {
        int lx0, ly0, lx1, ly1;
        stbtt_GetGlyphBitmapBox(info, layer.glyph, scale, scale, &lx0, &ly0, &lx1, &ly1);
        int w = lx1 - lx0, h = ly1 - ly0;
        if (w <= 0 || h <= 0) continue;
        mask.assign((size_t)w * h, 0);
        stbtt_MakeGlyphBitmap(info, mask.data(), w, h, w, scale, scale, layer.glyph);

        uint32 rgba = layer.color < m_palette.size() ? m_palette[layer.color] : 0xFFFFFFFF;
        float r = (rgba & 0xFF) / 255.0f, g = ((rgba >> 8) & 0xFF) / 255.0f, b = ((rgba >> 16) & 0xFF) / 255.0f;
        float a = ((rgba >> 24) & 0xFF) / 255.0f;
        for (int y = 0; y < h; ++y) {
            int cy = ly0 + y + offY;
            if (cy < 0 || cy >= big) continue;
            for (int x = 0; x < w; ++x) {
                int cx = lx0 + x + offX;
                if (cx < 0 || cx >= big) continue;
                float alpha = mask[(size_t)y * w + x] / 255.0f * a;
                if (alpha <= 0.0f) continue;
                float* px = &canvas[((size_t)cy * big + cx) * 4];
                px[0] = r * alpha + px[0] * (1.0f - alpha);
                px[1] = g * alpha + px[1] * (1.0f - alpha);
                px[2] = b * alpha + px[2] * (1.0f - alpha);
                px[3] = alpha + px[3] * (1.0f - alpha);
            }
        }
    }

    // reduz SUPERSAMPLE x SUPERSAMPLE pixels para 1 e tira a pré-multiplicação
    ImagePtr image(new Image(Size(size, size), 4));
    uint8* out = image->getPixelData();
    const float area = (float)(SUPERSAMPLE * SUPERSAMPLE);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float sum[4] = { 0, 0, 0, 0 };
            for (int sy = 0; sy < SUPERSAMPLE; ++sy) {
                for (int sx = 0; sx < SUPERSAMPLE; ++sx) {
                    const float* px = &canvas[((size_t)(y * SUPERSAMPLE + sy) * big + (x * SUPERSAMPLE + sx)) * 4];
                    for (int c = 0; c < 4; ++c) sum[c] += px[c];
                }
            }
            float alpha = sum[3] / area;
            uint8* dst = out + ((size_t)y * size + x) * 4;
            if (alpha <= 0.0f) {
                dst[0] = dst[1] = dst[2] = dst[3] = 0;
                continue;
            }
            for (int c = 0; c < 3; ++c)
                dst[c] = (uint8)std::min(255.0f, std::round(sum[c] / area / alpha * 255.0f));
            dst[3] = (uint8)std::min(255.0f, std::round(alpha * 255.0f));
        }
    }
    return image;
}

void EmojiFont::registerEmoji(const std::string& code, const std::string& codepoints)
{
    std::string key = code;
    stdext::tolower(key);
    m_codes[key] = codepoints;
}

static bool isCodeChar(uchar c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

std::string EmojiFont::encode(const std::string& text, std::vector<std::string>* codes) const
{
    bool hasGlyph = text.find((char)EMOJI_GLYPH) != std::string::npos;
    if (m_codes.empty() || (text.find(':') == std::string::npos && !hasGlyph))
        return text;

    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        uchar c = text[i];
        if (c == EMOJI_GLYPH) // um EMOJI_GLYPH solto não tem código: some
            continue;
        if (c == ':') {
            size_t end = i + 1;
            while (end < text.size() && end - i <= 32 && isCodeChar(text[end]))
                ++end;
            if (end < text.size() && text[end] == ':' && end > i + 1) {
                std::string code = text.substr(i + 1, end - i - 1);
                stdext::tolower(code);
                if (m_codes.find(code) != m_codes.end()) {
                    out += (char)EMOJI_GLYPH;
                    if (codes)
                        codes->push_back(code);
                    i = end;
                    continue;
                }
            }
        }
        out += (char)c;
    }
    return out;
}

std::string EmojiFont::decode(const std::string& text, const std::vector<std::string>& codes, size_t first)
{
    if (text.find((char)EMOJI_GLYPH) == std::string::npos)
        return text;
    std::string out;
    out.reserve(text.size() + codes.size() * 8);
    size_t index = first;
    for (char c : text) {
        if ((uchar)c == EMOJI_GLYPH) {
            if (index < codes.size())
                out += ":" + codes[index] + ":";
            ++index;
        } else {
            out += c;
        }
    }
    return out;
}

void EmojiFont::draw(const std::string& code, const Rect& glyphRect)
{
    auto it = m_codes.find(code);
    if (it == m_codes.end() || !glyphRect.isValid())
        return;
    int size = std::max(8, glyphRect.height() - 2);
    TexturePtr texture = g_textures.getTexture(stdext::format("/emoji/%s@%d", it->second, size));
    if (!texture)
        return;
    Rect dest(glyphRect.left() + (glyphRect.width() - size) / 2, glyphRect.top() + (glyphRect.height() - size) / 2,
              size, size);
    g_drawQueue->addTexturedRect(dest, texture, Rect(0, 0, texture->getSize()));
}
