# Gera as imagens do módulo de shaders do personagem e do Pokémon (modules/game_outfitshaders):
#   data/images/topbuttons/outfitshaders.png   botão do menu do topo (16x16): gota em degradê de arco-íris com um brilho
# O resto da janela usa as peças do game_pokebuild (window, section, row, tab, chip).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_outfitshaders.py
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))

EDGE = (40, 30, 70, 255)
SPARK = (255, 255, 255, 255)
# faixas da gota, de cima para baixo
BANDS = [(255, 92, 140, 255), (255, 186, 64, 255), (120, 220, 110, 255), (80, 170, 255, 255), (170, 110, 255, 255)]


def drop(cx, cy, r, steps=40):
    # gota: ponta em cima, corpo redondo embaixo
    pts = [(cx, cy - r * 1.75)]
    for i in range(steps + 1):
        a = math.radians(-30 + 240 * i / steps)
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    return pts


def topbutton():
    c = Canvas(16, 16, ss=8)
    c.poly(drop(8, 9.6, 5.6), EDGE)
    inner = drop(8, 9.6, 4.5)
    top, bottom = 9.6 - 4.5 * 1.75, 9.6 + 4.5
    step = (bottom - top) / len(BANDS)
    for i, color in enumerate(BANDS):
        y0, y1 = top + step * i, top + step * (i + 1)
        clipped = [(x, min(max(y, y0), y1)) for x, y in inner]
        c.poly(clipped, color)
    c.circle(6.2, 10.2, 1.1, fill=SPARK)
    return c.result()


if __name__ == '__main__':
    topbutton().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'outfitshaders.png'))
    print('topbuttons/outfitshaders.png')
