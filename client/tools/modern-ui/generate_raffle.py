# Gera as imagens do módulo de sorteios (modules/game_raffle):
#   data/images/topbuttons/raffle.png   botão do menu do topo (16x16): ticket dourado com o picote e uma estrela
#   data/images/game/raffle/button_gold*.png  botão principal (comprar/criar) no tamanho exato (BUTTON), com as cores
#       dos botões dourados do Altar do Mew; o degradê esticado com image-border mostraria um degrau
#   data/images/game/raffle/icon_ranking.png  pódio branco (16x16) do botão de ranking
#   data/images/game/raffle/ticket.png  ticket dourado do sorteio (TICKET_SIZE): parte principal nas cores do card
#       Premium do Battle Pass (generate_battlepass.py) e o canhoto (STUB px à direita) num dourado mais escuro,
#       separados pelo picote, com recortes redondos em cima e embaixo do picote e nas laterais
#   data/images/game/raffle/window.png / window_hover.png  janela escura do item no ticket (WINDOW), com um brilho
#       roxo no meio; a hover aparece ao arrastar um item para criar o sorteio
#   data/images/game/raffle/stub_icon.png  ticket desenhado em marrom no canhoto (STUB_ICON)
#   data/images/game/raffle/ticket_small.png  ticket dourado pequeno (16px) da lista de participantes
#   data/images/game/raffle/sweep_00..17.png  quadros do light sweep do ticket (os mesmos do Battle Pass: faixa diagonal
#       atravessando, recortada no formato do ticket); SWEEP_FRAMES no raffle.lua
# O resto da janela usa as peças do game_pokebuild e do Egg Banner.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_raffle.py
import math
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'raffle')
SS = 8
BUTTON = (140, 40)  # mainButton (RfGoldButton) no raffle.otui
BUTTON_RADIUS = 8
# cor no topo, no meio e embaixo de cada estado (as mesmas de generate_mew.py)
BUTTON_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
    'button_disabled': ((101, 105, 115), (61, 65, 75), (55, 58, 67)),
}

# ticket do sorteio: o ticket no raffle.otui
TICKET_SIZE = (704, 212)
TICKET_RADIUS = 12
STUB = 200         # largura do canhoto (à direita do picote)
NOTCH = 12         # raio dos recortes
WINDOW = (172, 172)  # janela do item (slot no raffle.otui)
STUB_ICON = (64, 40)
# (topo, base, brilho, borda): as do card_gold do Battle Pass; o canhoto é mais escuro
GOLD = ((255, 216, 96), (234, 156, 28), (255, 246, 210), (255, 240, 180))
STUB_GOLD = ((242, 184, 60), (206, 128, 18))
BROWN = (120, 70, 8)
SWEEP_FRAMES = 18
SWEEP_WIDTH = 46
SWEEP_ANGLE = 18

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


def ticket_mask():
    w, h = TICKET_SIZE
    px = w - STUB
    m = Image.new('L', (w * SS, h * SS), 0)
    d = ImageDraw.Draw(m)
    d.rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), TICKET_RADIUS * SS, fill=255)
    r = NOTCH * SS
    for cx, cy in ((0, h / 2), (w, h / 2), (px, 0), (px, h)):
        d.ellipse((cx * SS - r, cy * SS - r, cx * SS + r, cy * SS + r), fill=0)
    return m


def gradient(size, top, bottom):
    w, h = size
    img = Image.new('RGBA', size)
    for y in range(h):
        t = y / (h - 1)
        img.paste(tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,), (0, y, w, y + 1))
    return img


def ticket():
    w, h = TICKET_SIZE
    px = w - STUB
    top, bottom, shine, edge = GOLD
    img = gradient(TICKET_SIZE, top, bottom)
    img.paste(gradient((STUB, h), *STUB_GOLD), (px, 0))
    # brilho suave no terço de cima (igual ao card do Battle Pass)
    glow = Image.new('L', TICKET_SIZE, 0)
    for y in range(h // 3):
        glow.paste(int(60 * (1 - y / (h / 3))), (0, y, w, y + 1))
    img = Image.composite(Image.new('RGBA', TICKET_SIZE, shine + (255,)), img, glow)

    # picote: tracinhos marrons entre os recortes de cima e de baixo
    deco = Image.new('RGBA', (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(deco)
    y = NOTCH + 6
    while y < h - NOTCH - 10:
        d.rounded_rectangle(((px - 1) * SS, y * SS, (px + 1) * SS, (y + 6) * SS), SS, fill=BROWN + (200,))
        y += 11
    img = Image.alpha_composite(img, deco.resize(TICKET_SIZE, Image.LANCZOS))

    big = ticket_mask()
    border = ImageChops.subtract(big, big.filter(ImageFilter.MinFilter(2 * SS + 1))).resize(TICKET_SIZE, Image.LANCZOS)
    img = Image.composite(Image.new('RGBA', TICKET_SIZE, edge + (255,)), img, border)
    img.putalpha(big.resize(TICKET_SIZE, Image.LANCZOS))
    return img


def item_window(border_color):
    w, h = WINDOW
    m = Image.new('RGBA', (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(m)
    d.rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), 12 * SS, fill=border_color)
    d.rounded_rectangle((3 * SS, 3 * SS, w * SS - 1 - 3 * SS, h * SS - 1 - 3 * SS), 10 * SS, fill=(20, 17, 28, 255))
    m = m.resize(WINDOW, Image.LANCZOS)
    # brilho roxo no meio, atrás do item, e sombra interna no topo (só dentro da borda)
    light = Image.new('RGBA', WINDOW, (0, 0, 0, 0))
    lp = light.load()
    for y in range(h):
        for x in range(w):
            dist = math.hypot(x - w / 2, y - h / 2) / (w / 2)
            if dist < 1:
                lp[x, y] = (88, 56, 150, int(150 * (1 - dist) ** 1.8))
    for y in range(3, 14):
        for x in range(4, w - 4):
            a = int(80 * (1 - (y - 3) / 11))
            r_, g_, b_, a0 = lp[x, y]
            lp[x, y] = (0, 0, 0, max(a0, a)) if a > a0 else lp[x, y]
    inner = Image.new('L', WINDOW, 0)
    ImageDraw.Draw(inner).rounded_rectangle((3, 3, w - 4, h - 4), 10, fill=255)
    light.putalpha(ImageChops.multiply(light.getchannel('A'), inner))
    return Image.alpha_composite(m, light)


def stub_icon():
    c = Canvas(*STUB_ICON, ss=SS)
    w, h = STUB_ICON
    c.rrect(1, 1, w - 1, h - 1, 6, BROWN + (255,))
    c.rrect(3.2, 3.2, w - 3.2, h - 3.2, 4.2, (250, 200, 90, 255))
    c.erase(lambda m: (m.circle(1, h / 2, 5, BROWN + (255,)), m.circle(w - 1, h / 2, 5, BROWN + (255,))))
    for y in (8, 15, 22, 29):
        c.rrect(w - 20, y, w - 18, y + 4, 0.8, BROWN + (255,))
    for y in (13, 19, 25):
        c.rrect(12, y, 34, y + 2.4, 1.2, BROWN + (220,))
    return c.result()


def small_ticket():
    c = Canvas(16, 16, ss=SS)
    c.rrect(0.6, 3.4, 15.4, 12.6, 1.4, EDGE)
    c.rrect(1.4, 4.2, 14.6, 11.8, 0.9, TICKET)
    c.erase(lambda m: (m.circle(0.6, 8.0, 1.9, EDGE), m.circle(15.4, 8.0, 1.9, EDGE)))
    for y in (5.0, 6.8, 8.6, 10.4):
        c.rrect(10.6, y, 11.4, y + 0.9, 0.3, TICKET_DARK)
    return c.result()


def sweep_frames():
    w, h = TICKET_SIZE
    shape = ticket_mask().resize(TICKET_SIZE, Image.LANCZOS)
    slope = math.tan(math.radians(SWEEP_ANGLE))
    skew = h / 2 * slope
    start, end = -SWEEP_WIDTH - skew, w + SWEEP_WIDTH + skew
    for f in range(SWEEP_FRAMES):
        cx = start + (end - start) * f / (SWEEP_FRAMES - 1)
        band = Image.new('L', TICKET_SIZE, 0)
        px = band.load()
        for y in range(h):
            for x in range(w):
                dd = abs((x - cx) + (y - h / 2) * slope) / SWEEP_WIDTH
                if dd < 1:
                    px[x, y] = int(150 * (1 - dd) ** 1.6)
        out = Image.new('RGBA', TICKET_SIZE, (255, 255, 255, 0))
        out.putalpha(Image.composite(band, Image.new('L', TICKET_SIZE, 0), shape))
        out.save(os.path.join(OUT, 'sweep_%02d.png' % f))


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    topbutton().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'raffle.png'))
    print('topbuttons/raffle.png')
    for name, stops in BUTTON_STATES.items():
        button(name, stops)
        print('game/raffle/%s.png' % name)
    ranking_icon().save(os.path.join(OUT, 'icon_ranking.png'))
    print('game/raffle/icon_ranking.png')
    ticket().save(os.path.join(OUT, 'ticket.png'))
    item_window((150, 92, 16, 255)).save(os.path.join(OUT, 'window.png'))
    item_window((255, 236, 160, 255)).save(os.path.join(OUT, 'window_hover.png'))
    stub_icon().save(os.path.join(OUT, 'stub_icon.png'))
    small_ticket().save(os.path.join(OUT, 'ticket_small.png'))
    sweep_frames()
    print('game/raffle/ticket.png, window*.png, sweep_00..%02d.png' % (SWEEP_FRAMES - 1))
