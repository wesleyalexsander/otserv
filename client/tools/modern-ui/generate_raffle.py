# Gera as imagens do módulo de sorteios (modules/game_raffle):
#   data/images/topbuttons/raffle.png   botão do menu do topo (16x16): ticket dourado com o picote e uma estrela
#   data/images/game/raffle/button_gold*.png  botão principal (comprar/criar) no tamanho exato (BUTTON), com as cores
#       dos botões dourados do Altar do Mew; o degradê esticado com image-border mostraria um degrau
#   data/images/game/raffle/icon_ranking.png  pódio branco (16x16) do botão de ranking
# O resto da janela usa as peças do game_pokebuild e do Egg Banner.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_raffle.py
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'raffle')
SS = 8
BUTTON = (288, 38)  # mainButton no raffle.otui (largura da janela menos as margens)
BUTTON_RADIUS = 8
# cor no topo, no meio e embaixo de cada estado (as mesmas de generate_mew.py)
BUTTON_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
    'button_disabled': ((101, 105, 115), (61, 65, 75), (55, 58, 67)),
}

TICKET = (255, 196, 64, 255)
TICKET_DARK = (214, 140, 34, 255)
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
    c.rrect(0.6, 3.4, 15.4, 12.6, 1.4, EDGE)
    c.rrect(1.4, 4.2, 14.6, 11.8, 0.9, TICKET)
    # recortes redondos nas laterais e o picote
    c.erase(lambda m: (m.circle(0.6, 8.0, 1.9, EDGE), m.circle(15.4, 8.0, 1.9, EDGE)))
    for y in (5.0, 6.8, 8.6, 10.4):
        c.rrect(10.6, y, 11.4, y + 0.9, 0.3, TICKET_DARK)
    c.poly(star(6.0, 8.1, 2.6, 1.1), STAR)
    return c.result()


def button(name, stops):
    w, h = BUTTON
    img = Image.new('RGBA', BUTTON)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), BUTTON_RADIUS * SS, fill=255)
    img.putalpha(mask.resize(BUTTON, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def ranking_icon():
    # pódio: 2º à esquerda, 1º no meio (mais alto), 3º à direita
    c = Canvas(16, 16, ss=SS)
    white = (255, 255, 255, 255)
    c.rrect(0.5, 9.5, 5.2, 15.0, 0.8, white)
    c.rrect(5.7, 7.0, 10.3, 15.0, 0.8, white)
    c.rrect(10.8, 11.0, 15.5, 15.0, 0.8, white)
    c.poly(star(8.0, 3.4, 3.0, 1.25), white)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    topbutton().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'raffle.png'))
    print('topbuttons/raffle.png')
    for name, stops in BUTTON_STATES.items():
        button(name, stops)
        print('game/raffle/%s.png' % name)
    ranking_icon().save(os.path.join(OUT, 'icon_ranking.png'))
    print('game/raffle/icon_ranking.png')
