# Gera as imagens do módulo de títulos do treinador e do Pokémon (modules/game_titles):
#   data/images/topbuttons/titles.png   botão do menu do topo (16x16): faixa dourada com as pontas dobradas e uma estrela
# O resto da janela usa as peças do game_pokebuild (window, section, row, tab, chip).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_titles.py
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))

RIBBON = (255, 196, 64, 255)
RIBBON_DARK = (196, 120, 30, 255)
EDGE = (70, 40, 12, 255)
STAR = (255, 255, 255, 255)


def star(cx, cy, r_out, r_in):
    pts = []
    for i in range(10):
        a = math.radians(-90 + 36 * i)
        r = r_out if i % 2 == 0 else r_in
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    return pts


def topbutton():
    c = Canvas(16, 16, ss=8)
    # pontas da faixa, atrás, com o corte em V
    c.poly([(0.6, 6.4), (4.2, 6.4), (4.2, 12.2), (0.6, 12.2), (2.0, 9.3)], EDGE)
    c.poly([(15.4, 6.4), (11.8, 6.4), (11.8, 12.2), (15.4, 12.2), (14.0, 9.3)], EDGE)
    c.poly([(1.5, 7.2), (4.2, 7.2), (4.2, 11.4), (1.5, 11.4), (2.7, 9.3)], RIBBON_DARK)
    c.poly([(14.5, 7.2), (11.8, 7.2), (11.8, 11.4), (14.5, 11.4), (13.3, 9.3)], RIBBON_DARK)
    # faixa da frente
    c.rrect(3.0, 4.2, 13.0, 10.6, 1.2, EDGE)
    c.rrect(3.8, 5.0, 12.2, 9.8, 0.8, RIBBON)
    c.poly(star(8.0, 7.4, 2.2, 0.95), STAR)
    return c.result()


if __name__ == '__main__':
    topbutton().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'titles.png'))
    print('topbuttons/titles.png')
