#ifndef EMOJIFONT_H
#define EMOJIFONT_H

#include "declarations.h"
#include "image.h"

#include <map>
#include <unordered_map>

// Emojis coloridos desenhados a partir de uma fonte TTF com camadas COLR v0 + paleta CPAL (ex.: Twemoji Mozilla).
// Cada emoji vira uma textura pelo TextureManager: "/emoji/<codepoints em hex separados por '-'>@<tamanho em px>",
// por exemplo "/emoji/1f600@12" ou "/emoji/1f1e7-1f1f7@20" (bandeira do Brasil, pela ligadura do GSUB).
//
// Emojis no meio do texto: o Lua registra os códigos (g_emojis.register("sorriso", "1f600")) e os widgets com
// text-emoji (e o texto em cima dos personagens) trocam ":sorriso:" por um caractere EMOJI_GLYPH, que a fonte trata
// como um glifo vazio da largura do emoji. O emoji é desenhado por cima, na posição desse glifo. A lista de códigos
// fica no widget, na ordem dos EMOJI_GLYPH do texto; para o Lua o texto volta com os códigos.
const uchar EMOJI_GLYPH = 0x01;

class EmojiFont
{
public:
    // spec: "1f600@12"; devolve nullptr se a fonte não carregou ou o emoji não existe nela
    ImagePtr render(const std::string& spec);
    void setFontFile(const std::string& file) { m_file = file; m_loaded = false; }

    void registerEmoji(const std::string& code, const std::string& codepoints);
    bool hasEmojis() const { return !m_codes.empty(); }
    // ":sorriso:" -> EMOJI_GLYPH (os códigos vão para codes, na ordem)
    std::string encode(const std::string& text, std::vector<std::string>* codes) const;
    // EMOJI_GLYPH -> ":código:", usando codes a partir de first
    static std::string decode(const std::string& text, const std::vector<std::string>& codes, size_t first = 0);
    // desenha o emoji centralizado no retângulo do glifo
    void draw(const std::string& code, const Rect& glyphRect);

private:
    struct Layer { uint16 glyph; uint16 color; };

    bool load();
    uint16 glyphFor(const std::vector<uint32>& codepoints);
    void parseColr(uint32 offset);
    void parseCpal(uint32 offset);
    void parseGsub(uint32 offset);
    void parseLigatures(uint32 subtable);
    uint32 findTable(const char* tag);
    uint16 u16(uint32 offset) const;
    uint32 u32(uint32 offset) const;

    std::string m_file = "/fonts/twemoji.ttf";
    bool m_loaded = false;
    bool m_failed = false;
    std::string m_data;
    std::shared_ptr<void> m_info; // stbtt_fontinfo
    std::unordered_map<uint16, std::vector<Layer>> m_layers;
    std::vector<uint32> m_palette; // RGBA
    // primeiro glifo -> (glifos seguintes, glifo da ligadura)
    std::unordered_map<uint16, std::vector<std::pair<std::vector<uint16>, uint16>>> m_ligatures;
    std::unordered_map<std::string, std::string> m_codes; // código -> codepoints em hex
};

extern EmojiFont g_emojiFont;

#endif
