#ifndef DRAWQUEUE_H
#define DRAWQUEUE_H

#include <vector>
#include <framework/graphics/declarations.h>
#include <framework/graphics/coordsbuffer.h>
#include <framework/graphics/paintershaderprogram.h>
#include <framework/graphics/texture.h>
#include <framework/graphics/colorarray.h>
#include <framework/graphics/deptharray.h>
#include <framework/ui/uiwidget.h>

class DrawQueue;
struct DrawQueueItem;

enum DrawType : uint8_t {
    DRAW_ALL = 0,
    DRAW_BEFORE_MAP = 1,
    DRAW_AFTER_MAP = 2
};

struct DrawQueueItem {
    DrawQueueItem(const TexturePtr& texture, const Color& color = Color::white) : 
        m_texture(texture), m_color(color) {}
    virtual ~DrawQueueItem() = default;
    virtual void draw() {}
    virtual void draw(const Point& pos) {}
    virtual bool cache() { return false; }
    // criatura com escala (ex.: pokemon baby): o item muda de tamanho em volta de anchor
    virtual void scale(const PointF& anchor, float factor) {}

    TexturePtr m_texture;
    Color m_color;
};

struct DrawQueueItemTexturedRect : public DrawQueueItem {
    DrawQueueItemTexturedRect() : DrawQueueItem(nullptr) {}
    DrawQueueItemTexturedRect(const Rect& dest, const TexturePtr& texture, const Rect& src, const Color& color) :
        DrawQueueItem(texture, color), m_dest(dest), m_src(src) {};
    virtual ~DrawQueueItemTexturedRect() = default;

    virtual void draw();
    void scale(const PointF& anchor, float factor) override
    {
        int left = (int)std::round(anchor.x + (m_dest.left() - anchor.x) * factor);
        int top = (int)std::round(anchor.y + (m_dest.top() - anchor.y) * factor);
        int right = (int)std::round(anchor.x + (m_dest.left() + m_dest.width() - anchor.x) * factor);
        int bottom = (int)std::round(anchor.y + (m_dest.top() + m_dest.height() - anchor.y) * factor);
        m_dest = Rect(left, top, std::max(1, right - left), std::max(1, bottom - top));
    }
    virtual void draw(const Point& pos);
    virtual bool cache();

    Rect m_dest;
    Rect m_src;
};

struct DrawQueueItemTextureCoords : public DrawQueueItem {
    DrawQueueItemTextureCoords(CoordsBuffer& coordsBuffer, const TexturePtr& texture, const Color& color) :
        DrawQueueItem(texture, color), m_coordsBuffer(std::move(coordsBuffer))
    {};

    void draw();
    void draw(const Point& pos);
    bool cache();

    CoordsBuffer m_coordsBuffer;
};

struct DrawQueueItemColoredTextureCoords : public DrawQueueItem {
    DrawQueueItemColoredTextureCoords(CoordsBuffer& coordsBuffer, const TexturePtr& texture, const std::vector<std::pair<int, Color>>& colors) :
        DrawQueueItem(texture), m_coordsBuffer(std::move(coordsBuffer)), m_colors(colors)
    {};

    void draw();

    CoordsBuffer m_coordsBuffer;
    std::vector<std::pair<int, Color>> m_colors;
};

struct DrawQueueItemImageWithShader : public DrawQueueItemTextureCoords {
    DrawQueueItemImageWithShader(CoordsBuffer& coords, const TexturePtr& texture, const Color& color, const std::string& shader) :
        DrawQueueItemTextureCoords(coords, texture, color), m_shader(shader)
    {};

    void draw() override;
    void draw(const Point& pos) override;
    bool cache() override {
        return false;
    }

    std::string m_shader;
};

struct DrawQueueItemShadow : public DrawQueueItem {
    // quad corners order: topLeft, topRight, bottomLeft, bottomRight
    DrawQueueItemShadow(const TexturePtr& texture, const Rect& src, const PointF* quad, const Color& color) :
        DrawQueueItem(texture, color), m_src(src)
    {
        std::copy(quad, quad + 4, m_quad);
    };

    void draw() override;
    void draw(const Point& pos) override;
    bool cache() override;

    Rect m_src;
    PointF m_quad[4];
};

struct DrawQueueItemFilledRect : public DrawQueueItem {
    DrawQueueItemFilledRect(const Rect& rect, const Color& color) :
        DrawQueueItem(nullptr, color), m_dest(rect) {};
    bool cache();

    Rect m_dest;
};

struct DrawQueueItemClearRect : public DrawQueueItem {
    DrawQueueItemClearRect(const Rect& rect, const Color& color) :
        DrawQueueItem(nullptr, color), m_dest(rect)
    {};
    void draw();

    Rect m_dest;
};

struct DrawQueueItemFillCoords : public DrawQueueItem {
    DrawQueueItemFillCoords(CoordsBuffer& coordsBuffer, const Color& color) :
        DrawQueueItem(nullptr, color), m_coordsBuffer(std::move(coordsBuffer))
    {};
    bool cache();

    CoordsBuffer m_coordsBuffer;
};

struct DrawQueueItemText : public DrawQueueItem {
    DrawQueueItemText(const Point& point, const TexturePtr& texture, uint64_t hash, const Color& color, bool shadow = false) :
        DrawQueueItem(texture, color), m_point(point), m_hash(hash), m_shadow(shadow)
    {};
    void draw();

    Point m_point;
    uint64_t m_hash;
    bool m_shadow = false;
};

struct DrawQueueItemTextColored : public DrawQueueItem {
    DrawQueueItemTextColored(const Point& point, const TexturePtr& texture, uint64_t hash, const std::vector<std::pair<int, Color>>& colors, bool shadow = false) :
        DrawQueueItem(texture), m_point(point), m_hash(hash), m_colors(colors), m_shadow(shadow)
    {};
    void draw();

    Point m_point;
    uint64_t m_hash;
    std::vector<std::pair<int, Color>> m_colors;
    bool m_shadow = false;
};

struct DrawQueueItemLine : public DrawQueueItem {
    DrawQueueItemLine(const std::vector<Point>& points, int width, const Color& color) :
        DrawQueueItem(nullptr, color), m_points(points), m_width(width)
    {};
    void draw();

    std::vector<Point> m_points;
    int m_width;
};

struct DrawQueueCondition {
    DrawQueueCondition(size_t start, size_t end) :
        m_start(start), m_end(end) {}
    virtual ~DrawQueueCondition() = default;

    virtual void start(DrawQueue*) = 0;
    virtual void end(DrawQueue*) = 0;

    size_t m_start;
    size_t m_end;
};

struct DrawQueueConditionClip : public DrawQueueCondition {
    DrawQueueConditionClip(size_t start, size_t end, const Rect& rect) :
        DrawQueueCondition(start, end), m_rect(rect) {}

    void start(DrawQueue* queue) override;
    void end(DrawQueue* queue) override;

    Rect m_rect;
    Rect m_prevClip;
};

struct DrawQueueConditionRotation : public DrawQueueCondition {
    DrawQueueConditionRotation(size_t start, size_t end, const Point& center, float angle) :
        DrawQueueCondition(start, end), m_center(center), m_angle(angle) {}

    void start(DrawQueue* queue) override;
    void end(DrawQueue* queue) override;

    Point m_center;
    float m_angle;
};

struct DrawQueueConditionMark : public DrawQueueCondition {
    DrawQueueConditionMark(size_t start, size_t end, const Color& color) :
        DrawQueueCondition(start, end), m_color(color)
    {}

    void start(DrawQueue* queue) override;
    void end(DrawQueue* queue) override;

    Color m_color;
};

// criatura com escala (ex.: pokemon baby) desenhada com qualidade: os itens dela vao para um framebuffer no tamanho
// original e o resultado e reduzido com filtro linear. Reduzir cada sprite direto no mapa (filtro nearest) pula linhas e
// colunas inteiras da sprite. m_dest e o destino ja reduzido; m_texture so existe depois do draw (o DrawQueueConditionMark
// usa os dois para pintar a marca por cima)
struct DrawQueueItemScaledGroup : public DrawQueueItemTexturedRect {
    DrawQueueItemScaledGroup(std::vector<DrawQueueItem*>&& items, const Rect& bounds, const Rect& dest) :
        DrawQueueItemTexturedRect(dest, nullptr, Rect(0, 0, bounds.size()), Color::white), m_items(std::move(items)), m_bounds(bounds) {}
    ~DrawQueueItemScaledGroup() override
    {
        for (auto& item : m_items)
            delete item;
    }

    void draw() override;
    bool cache() override { return false; }

    std::vector<DrawQueueItem*> m_items;
    Rect m_bounds;
};

class DrawQueue {
public:
    DrawQueue() = default;
    DrawQueue(const DrawQueue&) = delete;
    DrawQueue& operator= (const DrawQueue&) = delete;
    ~DrawQueue() {
        for (auto& item : m_queue)
            delete item;
        m_queue.clear();
        for (auto& condition : m_conditions)
            delete condition;
        m_conditions.clear();
    }

    void draw(DrawType drawType = DRAW_ALL);

    void add(DrawQueueItem* item)
    {
        if (!item) return;
        m_queue.push_back(item);
    }
    DrawQueueItemTexturedRect* addTexturedRect(const Rect& dest, const TexturePtr& texture, const Rect& src, const Color& color = Color::white)
    {
        DrawQueueItemTexturedRect* item(new DrawQueueItemTexturedRect(dest, texture, src, color));
        m_queue.push_back(item);
        return item;
    }
    void addTextureCoords(CoordsBuffer& coords, const TexturePtr& texture, const Color& color = Color::white)
    {
        m_queue.push_back(new DrawQueueItemTextureCoords(coords, texture, color));
    }
    void addColoredTextureCoords(CoordsBuffer& coords, const TexturePtr& texture, const std::vector<std::pair<int, Color>>& colors)
    {
        m_queue.push_back(new DrawQueueItemColoredTextureCoords(coords, texture, colors));
    }
    void addFilledRect(const Rect& dest, const Color& color = Color::white)
    {
        m_queue.push_back(new DrawQueueItemFilledRect(dest, color));
    }
    void addFillCoords(CoordsBuffer& coords, const Color& color = Color::white)
    {
        m_queue.push_back(new DrawQueueItemFillCoords(coords, color));
    }
    void addClearRect(const Rect& dest, const Color& color = Color::white)
    {
        m_queue.push_back(new DrawQueueItemClearRect(dest, color));
    }
    void addText(BitmapFontPtr font, const std::string& text, const Rect& screenCoords, Fw::AlignmentFlag align = Fw::AlignTopLeft, const Color& color = Color::white, bool shadow = false);
    void addColoredText(BitmapFontPtr font, const std::string& text, const Rect& screenCoords, Fw::AlignmentFlag align, const std::vector<std::pair<int, Color>>& colors, bool shadow = false);

    void addFilledTriangle(const Point& a, const Point& b, const Point& c, const Color& color = Color::white)
    {
        if (a == b || a == c || b == c)
            return;

        CoordsBuffer coordsBuffer;
        coordsBuffer.addTriangle(a, b, c);
        addFillCoords(coordsBuffer, color);
    }
    void addBoundingRect(const Rect& dest, int innerLineWidth, const Color& color = Color::white)
    {
        if (dest.isEmpty() || innerLineWidth == 0)
            return;

        CoordsBuffer coordsBuffer;
        coordsBuffer.addBoudingRect(dest, innerLineWidth);
        addFillCoords(coordsBuffer, color);
    }

    void addLine(const std::vector<Point>& points, int width, const Color& color = Color::white)
    {
        if (points.empty() || width < 0)
            return;

        m_queue.push_back(new DrawQueueItemLine(points, width, color));
    }

    void setFrameBuffer(const Rect& dest, const Size& size, const Rect& src);
    bool hasFrameBuffer()
    {
        return m_useFrameBuffer;
    }
    Rect getFrameBufferDest()
    {
        return m_frameBufferDest;
    }
    Size getFrameBufferSize()
    {
        return m_frameBufferSize;
    }
    Rect getFrameBufferSrc()
    {
        return m_frameBufferSrc;
    }

    size_t size()
    {
        return m_queue.size();
    }

    void setOpacity(size_t start, float opacity)
    {
        for (size_t i = start; i < m_queue.size(); ++i) {
            m_queue[i]->m_color = m_queue[i]->m_color.opacity(opacity);
        }
    }

    void setClip(size_t start, const Rect& clip)
    {
        if (start == m_queue.size()) return;
        m_conditions.push_back(new DrawQueueConditionClip(start, m_queue.size(), clip));
    }

    void setRotation(size_t start, const Point& center, float angle)
    {
        if (start == m_queue.size() || angle == 0) return;
        m_conditions.push_back(new DrawQueueConditionRotation(start, m_queue.size(), center, angle));
    }

    // muda o tamanho dos itens desenhados desde start em volta de anchor (criatura com escala)
    void scale(size_t start, const PointF& anchor, float factor)
    {
        if (factor == 1.0f) return;
        for (size_t i = start; i < m_queue.size(); ++i)
            m_queue[i]->scale(anchor, factor);
    }
    // igual ao scale, mas junta os itens num DrawQueueItemScaledGroup (reducao suave); se algum item ou condicao nao
    // puder ir para o grupo, cai no scale
    void scaleSmooth(size_t start, const PointF& anchor, float factor);

    // escala do mapa que esta sendo desenhado agora (2 com o mapa em resolucao dobrada; 1 fora do draw)
    static float currentScaling;
    // qualidade do mapa (opcao do client, GraphicalApplication::setMapQuality): como o mapa e ampliado para a tela
    enum MapQuality {
        MAP_PIXEL = 0,   // pixels duros (sem filtro)
        MAP_SMOOTH = 1,  // filtro bilinear
        MAP_SHARP = 2,   // retro nitido: amplia por inteiro sem filtro e so a sobra e suavizada (sharp bilinear)
        MAP_HD = 3,      // desenha na resolucao da tela (ate 4x) e reduz suave
        MAP_XBR = 4      // resolucao normal e o shader map_xbr arredonda as bordas do pixel art
    };
    static int mapQuality;

    void setMark(size_t start, const Color& color)
    {
        if (start == m_queue.size()) return;
        m_conditions.push_back(new DrawQueueConditionMark(start, m_queue.size(), color));
    }

    // replaces items queued since start by their shadows, projected from the lowest point of these items
    // skew moves the shadow horizontally and scale vertically (negative scale casts it downwards), both per pixel of height
    void convertToShadows(size_t start, float skew, float scale, const Color& color);
    // replaces items queued since start by a single soft blob (ellipse texture) under their lowest point
    void convertToBlobShadow(size_t start, const TexturePtr& blob, const Color& color);

    void markMapPosition()
    {
        mapPosition = m_queue.size();
    }
    // fit: a criatura inteira dentro de dest e centralizada (diminui as grandes, não aumenta as pequenas)
    void correctOutfit(const Rect& dest, int fromPos, bool oldScaling, bool fit = false);

    void setShader(const std::string& shader)
    {
        m_shader = shader;
    }

    std::string getShader()
    {
        return m_shader;
    }

private:
    std::vector<DrawQueueItem*> m_queue;
    std::vector<DrawQueueCondition*> m_conditions;
    Size m_frameBufferSize;
    Rect m_frameBufferDest, m_frameBufferSrc;
    size_t mapPosition = 0;
    bool m_useFrameBuffer = false;
    float m_scaling = 1.f;
    std::string m_shader;

    // deletes items and conditions queued since start
    void removeFrom(size_t start);

    friend struct DrawQueueConditionMark;
};

extern std::shared_ptr<DrawQueue> g_drawQueue;

#endif