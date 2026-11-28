#include <memory>
#include <stack>
#include <framework/graphics/drawqueue.h>
#include <framework/graphics/painter.h>
#include <framework/graphics/atlas.h>
#include <framework/graphics/graphics.h>
#include <framework/graphics/framebuffermanager.h>
#include <framework/graphics/shadermanager.h>
#include <framework/graphics/textrender.h>
#include <framework/graphics/drawcache.h>
#include <framework/graphics/image.h>
#include <client/spritemanager.h>
#include <client/outfit.h>

std::shared_ptr<DrawQueue> g_drawQueue;

void DrawQueueItemTextureCoords::draw()
{
    g_painter->setColor(m_color);
    g_painter->drawTextureCoords(m_coordsBuffer, m_texture);
}

bool DrawQueueItemTextureCoords::cache()
{
    if (!m_texture->canCache())
        return false;
    m_texture->update();

    uint64_t hash = 100 + m_texture->getUniqueId();
    bool drawNow = false;
    Point atlasPos = g_atlas.cache(hash, m_texture->getSize(), drawNow);
    if (atlasPos.x < 0) { return false; } // can't be cached
    if (drawNow) { g_drawCache.bind(); draw(atlasPos); }

    int size = m_coordsBuffer.getVertexCount();
    if (!g_drawCache.hasSpace(size))
        return false;

    g_drawCache.addTexturedCoords(m_coordsBuffer, atlasPos, m_color);
    return true;
}

void DrawQueueItemTextureCoords::draw(const Point& pos)
{
    g_painter->resetColor();
    g_painter->drawTexturedRect(Rect(pos, m_texture->getSize()), m_texture);
}

void DrawQueueItemColoredTextureCoords::draw()
{
    g_painter->drawTextureCoords(m_coordsBuffer, m_texture, &m_colors);
}

void DrawQueueItemImageWithShader::draw()
{
    if (!m_texture) return;
    PainterShaderProgramPtr shader = g_shaders.getShader(m_shader);
    if (!shader) return;

    g_painter->setShaderProgram(shader);
    shader->bindMultiTextures();
    g_painter->setColor(m_color);
    g_painter->drawTextureCoords(m_coordsBuffer, m_texture);
    g_painter->resetShaderProgram();
}

void DrawQueueItemImageWithShader::draw(const Point& pos)
{
    if (!m_texture) return;
    PainterShaderProgramPtr shader = g_shaders.getShader(m_shader);
    if (!shader) return;

    g_painter->setShaderProgram(shader);
    shader->bindMultiTextures();
    g_painter->resetColor();
    g_painter->drawTexturedRect(Rect(pos, m_texture->getSize()), m_texture);
    g_painter->resetShaderProgram();
}

void DrawQueueItemTexturedRect::draw()
{
    g_painter->setColor(m_color);
    g_painter->drawTexturedRect(m_dest, m_texture, m_src);
}

bool DrawQueueItemTexturedRect::cache()
{
    if (m_dest.size() > m_src.size()) // upscaling may create artifacts
        return false;
    if (!m_texture->canCache())
        return false;

    m_texture->update();
    uint64_t hash = 100 + m_texture->getUniqueId();
    bool drawNow = false;
    Point atlasPos = g_atlas.cache(hash, m_texture->getSize(), drawNow);
    if (atlasPos.x < 0) { return false; } // can't be cached
    if (drawNow) { g_drawCache.bind(); draw(atlasPos); }

    if (!g_drawCache.hasSpace(6))
        return false;

    g_drawCache.addTexturedRect(m_dest, m_src + atlasPos, m_color);
    return true;
}

void DrawQueueItemTexturedRect::draw(const Point& pos)
{
    g_painter->resetColor();
    g_painter->drawTexturedRect(Rect(pos, m_texture->getSize()), m_texture);
}


void DrawQueueItemShadow::draw()
{
    CoordsBuffer coordsBuffer;
    coordsBuffer.addTexturedQuad(m_quad, m_src);
    g_painter->setColor(m_color);
    g_painter->drawTextureCoords(coordsBuffer, m_texture);
}

void DrawQueueItemShadow::draw(const Point& pos)
{
    g_painter->resetColor();
    g_painter->drawTexturedRect(Rect(pos, m_src.size()), m_texture, m_src);
}

bool DrawQueueItemShadow::cache()
{
    m_texture->update();

    // same atlas entry as DrawQueueItemTexturedRect, so the texture isn't stored twice
    if (m_texture->canCache()) {
        bool drawNow = false;
        Point atlasPos = g_atlas.cache(100 + m_texture->getUniqueId(), m_texture->getSize(), drawNow);
        if (atlasPos.x >= 0) {
            if (drawNow) {
                g_drawCache.bind();
                g_painter->resetColor();
                g_painter->drawTexturedRect(Rect(atlasPos, m_texture->getSize()), m_texture);
            }
            if (!g_drawCache.hasSpace(6))
                return false;
            g_drawCache.addTexturedQuad(m_quad, m_src.translated(atlasPos), m_color);
            return true;
        }
    }

    // texture too big (outfits), only the silhouette (alpha) of the source rect is cached
    uint64_t hash = ((((uint64_t)m_texture->getUniqueId()) << 48) +
        (((uint64_t)m_src.x()) << 36) +
        (((uint64_t)m_src.y()) << 24) +
        (((uint64_t)m_src.width()) << 12) +
        (((uint64_t)m_src.height()))) ^ 0x9E3779B97F4A7C15ULL; // salt, must not collide with outfits cache
    bool drawNow = false;
    Point atlasPos = g_atlas.cache(hash, m_src.size(), drawNow);
    if (atlasPos.x < 0) { return false; } // can't be cached
    if (drawNow) { g_drawCache.bind(); draw(atlasPos); }

    if (!g_drawCache.hasSpace(6))
        return false;

    g_drawCache.addTexturedQuad(m_quad, Rect(atlasPos, m_src.size()), m_color);
    return true;
}

bool DrawQueueItemFilledRect::cache()
{
    if (!g_drawCache.hasSpace(6)) return false;
    g_drawCache.addRect(m_dest, m_color);
    return true; 
}

void DrawQueueItemClearRect::draw()
{
    g_painter->clearRect(m_color, m_dest);
}

bool DrawQueueItemFillCoords::cache()
{
    int size = m_coordsBuffer.getVertexCount();
    if (!g_drawCache.hasSpace(size))
        return false;

    g_drawCache.addCoords(m_coordsBuffer, m_color);
    return true;
}

void DrawQueueItemText::draw()
{
    g_text.drawText(m_point, m_hash, m_color, m_shadow);
}

void DrawQueueItemTextColored::draw()
{
    g_text.drawColoredText(m_point, m_hash, m_colors, m_shadow);
}

void::DrawQueueItemLine::draw()
{
    g_painter->setColor(m_color);
    static std::vector<float> vertices(1024, 0);
    if (vertices.size() < m_points.size())
        vertices.resize(m_points.size());
    int i = 0;
    for (Point& point : m_points) {
        vertices[i++] = point.x;
        vertices[i++] = point.y;
    }
    g_painter->drawLine(vertices, i / 2, m_width);
}

void DrawQueueConditionClip::start(DrawQueue*)
{
    m_prevClip = g_painter->getClipRect();
    g_painter->setClipRect(m_rect);
}

void DrawQueueConditionClip::end(DrawQueue*)
{
    g_painter->setClipRect(m_prevClip);
}

void DrawQueueConditionRotation::start(DrawQueue*)
{
    g_painter->pushTransformMatrix();
    g_painter->rotate(m_center, m_angle);
}

void DrawQueueConditionRotation::end(DrawQueue*)
{
    g_painter->popTransformMatrix();
}

void DrawQueueConditionMark::start(DrawQueue*)
{
    // nothing
}

void DrawQueueConditionMark::end(DrawQueue* queue)
{
    g_painter->setDrawColorOnTextureShaderProgram();
    g_painter->setColor(m_color);
    for (size_t i = m_start; i < m_end; ++i) {
        DrawQueueItemTexturedRect* texture = dynamic_cast<DrawQueueItemTexturedRect*>(queue->m_queue[i]);
        if (texture)
            g_painter->drawTexturedRect(texture->m_dest, texture->m_texture, texture->m_src);
    }
    g_painter->resetShaderProgram();
}

void DrawQueue::setFrameBuffer(const Rect& dest, const Size& size, const Rect& src)
{
    m_useFrameBuffer = true;
    m_frameBufferSize = size;
    m_frameBufferDest = dest;
    m_frameBufferSrc = src;
    size_t max_size = std::max(m_frameBufferSize.width(), m_frameBufferSize.height());
    while(max_size > 2048u) {
        max_size /= 2;
        m_scaling /= 2.f;
    }
    if (m_scaling < 0.99f) {
        m_frameBufferSize = Size(2048, 2048);
        m_frameBufferSrc = m_frameBufferSrc * m_scaling;
    }
}

void DrawQueue::addText(BitmapFontPtr font, const std::string& text, const Rect& screenCoords, Fw::AlignmentFlag align, const Color& color, bool shadow)
{
    if (!font || text.empty()) return;
    uint64_t hash = g_text.addText(font, text, screenCoords.size(), align);
    m_queue.push_back(new DrawQueueItemText(screenCoords.topLeft(), font->getTexture(), hash, color, shadow));
}

void DrawQueue::addColoredText(BitmapFontPtr font, const std::string& text, const Rect& screenCoords, Fw::AlignmentFlag align, const std::vector<std::pair<int, Color>>& colors, bool shadow)
{
    if (!font || text.empty()) return;
    uint64_t hash = g_text.addText(font, text, screenCoords.size(), align);
    m_queue.push_back(new DrawQueueItemTextColored(screenCoords.topLeft(), font->getTexture(), hash, colors, shadow));
}

void DrawQueue::convertToShadows(size_t start, float skew, float scale, const Color& color)
{
    if (start >= m_queue.size())
        return;

    // shadow is projected from the lowest pixel of the whole thing, so all its layers share the same base
    float base = 0;
    bool hasTextures = false;
    for (size_t i = start; i < m_queue.size(); ++i) {
        if (DrawQueueItemTexturedRect* item = dynamic_cast<DrawQueueItemTexturedRect*>(m_queue[i])) {
            if (!item->m_texture || !item->m_dest.isValid())
                continue;
            base = hasTextures ? std::max<float>(base, item->m_dest.bottom() + 1) : item->m_dest.bottom() + 1;
            hasTextures = true;
        }
    }

    // shadows are created first, queue is modified only when nothing else can throw
    std::vector<std::unique_ptr<DrawQueueItem>> shadows;
    shadows.reserve(m_queue.size() - start);
    for (size_t i = start; i < m_queue.size(); ++i) {
        DrawQueueItemTexturedRect* item = dynamic_cast<DrawQueueItemTexturedRect*>(m_queue[i]);
        if (item && item->m_texture && item->m_dest.isValid() && hasTextures) {
            const Rect& dest = item->m_dest;
            auto project = [&](float x, float y) {
                float height = base - y;
                return PointF(x + height * skew, base - height * scale);
            };
            PointF quad[4] = {
                project(dest.left(), dest.top()),
                project(dest.right() + 1, dest.top()),
                project(dest.left(), dest.bottom() + 1),
                project(dest.right() + 1, dest.bottom() + 1)
            };
            Color shadowColor = color;
            shadowColor.setAlpha(color.aF() * item->m_color.aF());
            shadows.emplace_back(new DrawQueueItemShadow(item->m_texture, item->m_src, quad, shadowColor));
        }
    }

    removeFrom(start);
    for (auto& shadow : shadows)
        m_queue.push_back(shadow.release());
}

void DrawQueue::convertToBlobShadow(size_t start, const TexturePtr& blob, const Color& color)
{
    if (start >= m_queue.size())
        return;

    // bounding box of everything drawn by the thing (outfit, mount, addons)
    Rect bounds;
    for (size_t i = start; i < m_queue.size(); ++i) {
        DrawQueueItemTexturedRect* item = dynamic_cast<DrawQueueItemTexturedRect*>(m_queue[i]);
        if (item && item->m_texture && item->m_dest.isValid())
            bounds = bounds.isValid() ? bounds.united(item->m_dest) : item->m_dest;
    }

    std::unique_ptr<DrawQueueItem> shadow;
    if (blob && bounds.isValid()) {
        const float spriteSize = g_sprites.spriteSize();
        float width = stdext::clamp<float>(bounds.width() * 0.9f, spriteSize * 0.65f, spriteSize * 1.4f);
        float height = width * 0.4f;
        int x = bounds.horizontalCenter() - width / 2;
        int y = bounds.bottom() + 1 - height * 0.55f; // centered a bit above the lowest pixel, around the feet
        shadow.reset(new DrawQueueItemTexturedRect(Rect(x, y, (int)width, (int)height), blob, Rect(Point(0, 0), blob->getSize()), color));
    }

    removeFrom(start);
    if (shadow)
        m_queue.push_back(shadow.release());
}

void DrawQueue::removeFrom(size_t start)
{
    // conditions (marks, clips, rotations) of removed items
    m_conditions.erase(std::remove_if(m_conditions.begin(), m_conditions.end(), [&](DrawQueueCondition* condition) {
        if (condition->m_start < start)
            return false;
        delete condition;
        return true;
    }), m_conditions.end());

    for (size_t i = start; i < m_queue.size(); ++i)
        delete m_queue[i];
    m_queue.resize(start);
}

void DrawQueue::correctOutfit(const Rect& dest, int fromPos, bool oldScaling)
{
    std::vector<Rect*> rects;
    if (!oldScaling) {
        bool center = false;
        int centerX = 0;
        int centerY = 0;
        for (size_t i = fromPos; i < m_queue.size(); ++i) {
            if (DrawQueueItemOutfit* texture = dynamic_cast<DrawQueueItemOutfit*>(m_queue[i])) {
                rects.push_back(&texture->m_dest);
                if (!center) {
                    center = texture->m_doCenter;
                }

                if (texture->m_doCenter) {
                    centerX = std::max<int>(centerX, texture->m_dest.center().x);
                    centerY = std::max<int>(centerY, texture->m_dest.center().y);
                }
            }
            else if (DrawQueueItemOutfitWithShader* texture = dynamic_cast<DrawQueueItemOutfitWithShader*>(m_queue[i])) {
                rects.push_back(&texture->m_dest);
                if (!center) {
                    center = texture->m_doCenter;
                }

                if (texture->m_doCenter) {
                    centerX = std::max<int>(centerX, texture->m_dest.center().x);
                }
            }
            else if (DrawQueueItemTexturedRect* texture = dynamic_cast<DrawQueueItemTexturedRect*>(m_queue[i])) {
                rects.push_back(&texture->m_dest);
            }
        }

        int x1 = -g_sprites.spriteSize(), y1 = -g_sprites.spriteSize(), x2 = g_sprites.spriteSize(), y2 = g_sprites.spriteSize();
        float scale = std::min<float>((float)dest.height() / (y2 - y1), (float)dest.width() / (x2 - x1));
        for (auto& rect : rects) {
            int x = rect->left() - x1 - centerX, y = rect->top() - y1 - centerY; // offset
            *rect = Rect(dest.left() + x * scale, dest.top() + y * scale, rect->size() * scale);
        }
    }
    else {
        for (size_t i = fromPos; i < m_queue.size(); ++i) {
            if (DrawQueueItemTexturedRect* texture = dynamic_cast<DrawQueueItemTexturedRect*>(m_queue[i]))
                rects.push_back(&texture->m_dest);
        }

        int x1 = 0, y1 = 1, x2 = 0, y2 = 0;
        for (auto& rect : rects) {
            x1 = std::min<int>(x1, rect->left());
            y1 = std::min<int>(y1, rect->top());
            x2 = std::max<int>(x2, rect->right());
            y2 = std::max<int>(y2, rect->bottom());
        }
        if (x1 == x2 || y1 == y2) return;

        float scale = std::min<float>((float)dest.height() / (y2 - y1), (float)dest.width() / (x2 - x1));
        for (auto& rect : rects) {
            int x = rect->left() - x1, y = rect->top() - y1; // offset
            *rect = Rect(dest.left() + x * scale, dest.top() + y * scale, rect->size() * scale);
        }
    }
}

void DrawQueue::draw(DrawType drawType)
{
    size_t start = 0;
    size_t end = m_queue.size();
    if (drawType == DRAW_BEFORE_MAP) {
        end = mapPosition;
    } else if (drawType == DRAW_AFTER_MAP) {
        start = mapPosition;
    }

    std::sort(m_conditions.begin(), m_conditions.end(), [](const DrawQueueCondition* a, const DrawQueueCondition* b) -> bool {
        return a->m_start == b->m_start ? a->m_end < b->m_end : a->m_start < b->m_start;
    });

    Size originalResolution = g_painter->getResolution();
    if (m_scaling > 0.f && m_scaling < 0.99f) {
        Size resolution = originalResolution * (1.f / m_scaling);
        Matrix3 projectionMatrix = { 
            2.0f / resolution.width(),  0.0f,                      0.0f,
            0.0f,                    -2.0f / resolution.height(),  0.0f,
            -1.0f,                     1.0f,                      1.0f 
        };
        g_painter->setProjectionMatrix(projectionMatrix);
    }

    auto condition = m_conditions.begin();
    std::stack<DrawQueueCondition*> activeConditions;
    // skip conditions
    while (condition != m_conditions.end() && (*condition)->m_end <= start)
        ++condition;
    // execute conditions & draw
    for (size_t i = start; i < end; ++i) {
        while (!activeConditions.empty() && activeConditions.top()->m_end <= i) {
            g_drawCache.draw();
            activeConditions.top()->end(this);
            activeConditions.pop();
        }
        while (condition != m_conditions.end() && (*condition)->m_start <= i) {
            g_drawCache.draw();
            (*condition)->start(this);
            activeConditions.push(*condition);
            ++condition;
        }

        if (!m_queue[i]->cache()) {
            g_drawCache.draw();
            if (!m_queue[i]->cache()) { // try to cache again, now g_drawCache should be empty, maybe there's new space
                m_queue[i]->draw();
            }
        }
        if (g_drawCache.getSize() >= g_drawCache.HALF_MAX_SIZE) {
            g_drawCache.draw();
        }
    }
    g_drawCache.draw();
    // end all actibe conditions
    while (!activeConditions.empty()) {
        activeConditions.top()->end(this);
        activeConditions.pop();
    }

    g_painter->setResolution(originalResolution);
    g_painter->resetState();
    g_graphics.checkForError(__FUNCTION__, __FILE__, __LINE__);
}
