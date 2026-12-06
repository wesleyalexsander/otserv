#ifndef ATLAS_H
#define ATLAS_H

#include "drawqueue.h"
#include "framebuffer.h"
#include <map>
#include <vector>

class Atlas {
public:
    void init();
    void terminate();
    void reload();

    Point cache(uint64_t hash, const Size& size, bool& draw);
    Point cacheFont(const TexturePtr& fontTexture);
    // returns the space of a font no longer used, generation must be the one from cacheFont time
    void releaseFont(const Point& location, const Size& size, int generation);
    int getFontGeneration() { return m_fontGeneration; }

    TexturePtr get(int location) { return m_atlas[location]->getTexture(); }
    void bind();
    void release();
    // filtro do atlas de sprites: linear por padrao; o mapa em resolucao dobrada (DrawQueue::setFrameBuffer) usa nearest,
    // senao a borda de cada sprite pega um pouco do vizinho no atlas e aparecem frestas entre os pisos
    void setSpritesSmooth(bool smooth);

    std::string getStats(); // not thread safe!

private:
    void reset();
    void resetAtlas(int location);
    bool findSpace(int location, int index);
    inline int calculateIndex(const Size& size);

    FrameBufferPtr m_atlas[2];
    std::map<uint64_t, Point> m_cache;
    std::list<Point> m_locations[2][7];
    size_t m_size;
    bool m_doReset = false;
    int m_fontGeneration = 0; // increased when fonts atlas is reset, old fonts locations are invalid after that
};

extern Atlas g_atlas;

#endif