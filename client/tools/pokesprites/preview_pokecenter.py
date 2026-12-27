"""Prévia do Centro Pokémon sem abrir o jogo: monta o layout do server/tools/mapgen/pokecenter.py com os PNGs do
build_pokecenter.py na ordem de desenho do client (diagonais, andar de cima deslocado 32 px para cima e para a esquerda).

Uso (na raiz do client):  python tools/pokesprites/preview_pokecenter.py [saida.png]
  gera três imagens lado a lado: de fora (com telhado), o térreo e o andar de cima
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SERVER = os.path.abspath(os.path.join(HERE, '..', '..', '..', 'server'))
sys.path.insert(0, os.path.join(SERVER, 'tools', 'mapgen'))
import pokecenter  # noqa: E402

PNG = os.path.join(HERE, 'items', 'pokecenter')
MARGIN = 3


def load(key, cache={}):
    if key not in cache:
        if key == 'OUTSIDE':
            img = Image.new('RGBA', (32, 32), (150, 150, 146, 255))
            for i in range(32):
                img.putpixel((i, 0), (136, 136, 132, 255))
                img.putpixel((0, i), (136, 136, 132, 255))
        elif key == 'TV':
            sheet = Image.open(os.path.join(HERE, 'items', 'tv_screen.png')).convert('RGBA')
            img = sheet.crop((0, 0, 32, 32))
        else:
            sheet = Image.open(os.path.join(PNG, key.split('/', 1)[1] + '.png')).convert('RGBA')
            size = 64 if sheet.width == 64 else 32
            img = sheet.crop((0, 0, size, size))
        cache[key] = img
    return cache[key]


def render(floors):
    tiles = pokecenter.layout()
    W, H = pokecenter.WIDTH + 2 * MARGIN, pokecenter.HEIGHT + 2 * MARGIN
    img = Image.new('RGBA', (W * 32, H * 32), (150, 150, 146, 255))
    for x in range(W):
        for y in range(H):
            img.alpha_composite(load('OUTSIDE'), (x * 32, y * 32))
    for z in floors:
        shift = (7 - z) * 32
        order = sorted((k for k in tiles if k[2] == z), key=lambda p: (p[0] + p[1], p[1]))
        for x, y, _ in order:
            keys = tiles[(x, y, z)]
            px, py = (x + MARGIN) * 32 - shift, (y + MARGIN) * 32 - shift
            for i, key in enumerate(keys):
                if not key:
                    continue
                sprite = load(key)
                if sprite.width == 64:
                    img.alpha_composite(sprite, (px - 32, py - 32))
                else:
                    img.alpha_composite(sprite, (px, py))
    return img


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '_things', 'pokecenter_preview.png')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    views = [render([7, 6, 5]), render([7]), render([7, 6])]
    w, h = views[0].size
    sheet = Image.new('RGBA', (w * 3 + 32, h), (30, 30, 30, 255))
    for i, v in enumerate(views):
        sheet.paste(v, (i * (w + 16), 0))
    sheet.save(out)
    print(out)


if __name__ == '__main__':
    main()
