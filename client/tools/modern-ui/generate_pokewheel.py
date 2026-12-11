# Gera as imagens da Pokémon Wheel (modules/game_pokewheel) em data/images/game/pokewheel:
#   wheel.png        a roleta (WHEEL): aro dourado com lâmpadas, 8 fatias alternando dois tons, os círculos onde ficam
#                    os prêmios (raio SLOT_RADIUS) e o miolo escuro. A primeira fatia fica em cima e as outras seguem
#                    no sentido horário, de 45 em 45 graus (a ordem da lista do servidor)
#   pointer.png      ponteiro do meio, do tamanho da roleta e apontando para cima: o client gira com setRotation
#   hub.png          tampa do ponteiro (esfera vermelha e branca), fica parada por cima dele
#   wedge_gold.png / wedge_mythic.png / wedge_light.png  fatia de cima pintada (prêmio muito difícil, quase
#                    impossível e o destaque do prêmio sorteado), do tamanho da roleta: o client gira até a fatia
#   ticket.png / ticket_small.png  ticket dourado (TICKET e TICKET_SMALL)
#   gold.png         moeda de gold (kks) em GOLD px
#   coin.png / coin_small.png  moeda coins nos prêmios (COIN) e no saldo (COIN_SMALL)
#   button_gold.png / _hover / _down / button_disabled.png  botão Girar no tamanho exato (SPIN)
#   button_blue*.png / button_buy_disabled.png  botão Comprar do modal no tamanho exato (BUY)
#   icon_minus.png / icon_plus.png  − e + brancos (ICON_STEP px) dos botões do slider (cor no image-color)
#   icon_prev.png / icon_next.png  setas brancas (ICON_STEP px) do seletor de roleta (cor no image-color)
#   knob.png / knob_hover.png  botão redondo do slider de quantidade (KNOB): dourado com contorno escuro
#   button_blue*_shop.png  botão Comprar tickets embaixo do Girar (SHOP)
# e o botão do menu do topo (data/images/topbuttons/pokewheel.png).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_pokewheel.py
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'pokewheel')
SS = 4

# a roleta tem tamanho ímpar e o centro do desenho em CENTER: o client gira o widget em volta do centro do
# retângulo, que ele calcula como (x1 + x2) / 2 com x2 = x1 + largura - 1; com 340px dava 169 e o centro real (170)
# ficava 1px fora, e a roleta "rebolava" no giro. Com 341px o centro dele é 170, o mesmo do desenho
WHEEL = 341  # wheel no pokewheel.otui
CENTER = 170
SLOTS = 8
SLOT_RADIUS = 110  # distância do centro até o círculo de cada prêmio (SLOT_RADIUS no pokewheel.lua)
SLOT_DISC = 23
INNER = 42
HUB = 46  # hub no pokewheel.otui
TICKET = 22
TICKET_SMALL = 16
GOLD = 16
COIN_SMALL = 16
COIN = 32
TOP = 16

SPIN = (340, 42)  # PwSpinButton no pokewheel.otui (largura da roleta)
BUY = (312, 34)  # PwBuyButton no modal de comprar (largura do modal menos as margens)
KNOB = 20  # botão do slider de quantidade
ICON_STEP = 10
SHOP = (340, 34)  # botão Comprar tickets embaixo do Girar
BUTTON_RADIUS = 7
GOLD_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
}
BLUE_STATES = {
    'button_blue': ((96, 170, 255), (58, 132, 240), (40, 104, 214)),
    'button_blue_hover': ((122, 188, 255), (76, 150, 250), (52, 120, 232)),
    'button_blue_down': ((70, 136, 220), (46, 108, 204), (32, 86, 180)),
}
DISABLED = ((101, 105, 115), (61, 65, 75), (55, 58, 67))

SEG_A = (38, 44, 70)
SEG_B = (28, 32, 52)
SEP = (70, 80, 112)
RIM_OUT = 170
RIM_IN = 156


def polar(cx, cy, r, deg):
    # 0 graus = em cima, sentido horário
    a = math.radians(deg - 90)
    return cx + r * math.cos(a), cy + r * math.sin(a)


def wedge_points(c, r0, r1, a0, a1, steps=24):
    pts = [polar(c, c, r1, a0 + (a1 - a0) * i / steps) for i in range(steps + 1)]
    pts += [polar(c, c, r0, a1 - (a1 - a0) * i / steps) for i in range(steps + 1)]
    return pts


def wheel():
    n = WHEEL
    c = Canvas(n, n, SS)
    m = CENTER
    # aro dourado com degradê simples (anel externo mais claro)
    c.circle(m, m, RIM_OUT, (120, 78, 18, 255))
    c.circle(m, m, RIM_OUT - 2, (232, 170, 48, 255))
    c.circle(m, m, RIM_OUT - 6, (196, 132, 30, 255))
    c.circle(m, m, RIM_IN + 1, (70, 44, 10, 255))
    # fatias
    for i in range(SLOTS):
        a0, a1 = i * 45 - 22.5, i * 45 + 22.5
        c.poly(wedge_points(m, INNER, RIM_IN, a0, a1), (SEG_A if i % 2 == 0 else SEG_B) + (255,))
    for i in range(SLOTS):
        a = i * 45 - 22.5
        c.line([polar(m, m, INNER, a), polar(m, m, RIM_IN, a)], 2, SEP + (255,), caps=False)
    # lâmpadas no aro (16, entre as fatias e no meio delas)
    for i in range(16):
        x, y = polar(m, m, (RIM_OUT + RIM_IN) / 2, i * 22.5)
        c.circle(x, y, 3.6, (255, 246, 210, 255))
        c.circle(x, y, 2.2, (255, 255, 255, 255))
    # círculos dos prêmios
    for i in range(SLOTS):
        x, y = polar(m, m, SLOT_RADIUS, i * 45)
        c.circle(x, y, SLOT_DISC, (90, 102, 140, 255))
        c.circle(x, y, SLOT_DISC - 1.5, (16, 18, 28, 255))
    # miolo
    c.circle(m, m, INNER, SEP + (255,))
    c.circle(m, m, INNER - 2, (18, 20, 30, 255))
    c.result().save(os.path.join(OUT, 'wheel.png'))


def wedge(name, top, bottom, alpha):
    """Fatia de cima (de -22,5 a 22,5 graus) num degradê radial de bottom (miolo) a top (aro)."""
    n = WHEEL
    m = CENTER
    mask = Image.new('L', (n * SS, n * SS), 0)
    ImageDraw.Draw(mask).polygon([(x * SS, y * SS) for x, y in wedge_points(m, INNER, RIM_IN, -22.5, 22.5)], fill=255)
    mask = mask.resize((n, n), Image.LANCZOS)
    img = Image.new('RGBA', (n, n))
    px = img.load()
    for y in range(n):
        for x in range(n):
            r = math.hypot(x + 0.5 - m, y + 0.5 - m)
            t = max(0.0, min(1.0, (r - INNER) / (RIM_IN - INNER)))
            px[x, y] = tuple(round(bottom[i] + (top[i] - bottom[i]) * t) for i in range(3)) + (0,)
    a = mask.point(lambda v: v * alpha // 255)
    img.putalpha(a)
    # o círculo do prêmio continua visível por cima da cor
    hole = Canvas(n, n, SS)
    x, y = polar(m, m, SLOT_RADIUS, 0)
    hole.circle(x, y, SLOT_DISC - 1.5, (255, 255, 255, 255))
    img = Image.composite(Image.new('RGBA', (n, n), (0, 0, 0, 0)), img, hole.result().getchannel('A'))
    img.save(os.path.join(OUT, name + '.png'))


def pointer():
    n = WHEEL
    m = CENTER
    c = Canvas(n, n, SS)
    tip = m - 84
    # contorno escuro e o corpo dourado, com a ponta vermelha
    c.poly([(m, tip - 3), (m + 17, m - 2), (m, m + 16), (m - 17, m - 2)], (40, 24, 6, 255))
    c.poly([(m, tip), (m + 14, m - 3), (m, m + 12), (m - 14, m - 3)], (244, 186, 52, 255))
    c.poly([(m, tip), (m + 6, tip + 28), (m - 6, tip + 28)], (226, 54, 54, 255))
    c.poly([(m, tip + 8), (m + 5, m - 6), (m, m), (m, tip + 8)], (255, 226, 130, 255))
    c.result().save(os.path.join(OUT, 'pointer.png'))


def hub():
    n = HUB
    m = n / 2
    c = Canvas(n, n, SS)
    c.circle(m, m, m - 1, (24, 24, 30, 255))
    c.circle(m, m, m - 4, (244, 244, 248, 255))
    # metade de cima vermelha
    c.poly([polar(m, m, m - 4, a) for a in range(-90, 91, 6)], (222, 52, 52, 255))
    c.rect(4, m - 2, n - 4, m + 2, (24, 24, 30, 255))
    c.circle(m, m, 8, (24, 24, 30, 255))
    c.circle(m, m, 5.2, (244, 244, 248, 255))
    c.result().save(os.path.join(OUT, 'hub.png'))


def ticket(size, name):
    c = Canvas(size, size, 8)
    s = size / 22
    edge = (110, 66, 12, 255)
    c.rrect(1 * s, 5 * s, 21 * s, 17 * s, 2 * s, edge)
    c.rrect(2 * s, 6 * s, 20 * s, 16 * s, 1.4 * s, (250, 196, 64, 255))
    c.erase(lambda k: (k.circle(1 * s, 11 * s, 2.6 * s, edge), k.circle(21 * s, 11 * s, 2.6 * s, edge)))
    for y in (7.2, 9.6, 12.0, 14.4):
        c.rrect(14.6 * s, y * s, 15.6 * s, (y + 1.2) * s, 0.4 * s, (214, 140, 34, 255))
    c.circle(8 * s, 11 * s, 3 * s, (255, 255, 255, 255))
    c.circle(8 * s, 11 * s, 1.6 * s, (222, 52, 52, 255))
    c.result().save(os.path.join(OUT, name + '.png'))


def gold_coin():
    c = Canvas(GOLD, GOLD, 8)
    m = GOLD / 2
    c.circle(m, m, m - 0.5, (120, 78, 18, 255))
    c.circle(m, m, m - 1.6, (250, 204, 70, 255))
    c.circle(m, m, m - 4, (230, 168, 40, 255))
    c.result().save(os.path.join(OUT, 'gold.png'))


def button(name, stops, size):
    w, h = size
    img = Image.new('RGBA', size)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    mask = Image.new('L', (w * 8, h * 8), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * 8 - 1, h * 8 - 1), BUTTON_RADIUS * 8, fill=255)
    img.putalpha(mask.resize(size, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def knob(name, face):
    c = Canvas(KNOB, KNOB, 8)
    m = KNOB / 2
    c.circle(m, m, m - 0.5, (70, 40, 12, 255))
    c.circle(m, m, m - 2, face)
    c.circle(m, m - 1.2, m - 5, (255, 236, 170, 255))
    c.circle(m, m, m - 6, face)
    c.result().save(os.path.join(OUT, name + '.png'))


def step_icon(name, plus):
    c = Canvas(ICON_STEP, ICON_STEP, 8)
    m = ICON_STEP / 2
    c.rrect(0.5, m - 1, ICON_STEP - 0.5, m + 1, 0.8, (255, 255, 255, 255))
    if plus:
        c.rrect(m - 1, 0.5, m + 1, ICON_STEP - 0.5, 0.8, (255, 255, 255, 255))
    c.result().save(os.path.join(OUT, name + '.png'))


def chevron_icon(name, left):
    c = Canvas(ICON_STEP, ICON_STEP, 8)
    a, b = (6.8, 3.2) if left else (3.2, 6.8)
    c.line([(a, 1.2), (b, ICON_STEP / 2), (a, ICON_STEP - 1.2)], 1.8, (255, 255, 255, 255))
    c.result().save(os.path.join(OUT, name + '.png'))


def topbutton():
    c = Canvas(TOP, TOP, ss=8)
    m = TOP / 2
    c.circle(m, m, 7.6, (70, 40, 12, 255))
    c.circle(m, m, 6.6, (245, 176, 40, 255))
    for i in range(SLOTS):
        col = (222, 52, 52, 255) if i % 2 == 0 else (244, 244, 248, 255)
        c.poly([(m, m)] + [polar(m, m, 5.6, i * 45 - 22.5 + k * 9) for k in range(6)], col)
    c.circle(m, m, 1.8, (40, 24, 6, 255))
    c.result().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'pokewheel.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    wheel()
    pointer()
    hub()
    wedge('wedge_gold', (255, 214, 92), (150, 96, 14), 200)
    wedge('wedge_mythic', (255, 120, 220), (110, 40, 190), 210)
    wedge('wedge_light', (255, 246, 200), (255, 226, 140), 90)
    ticket(TICKET, 'ticket')
    ticket(TICKET_SMALL, 'ticket_small')
    gold_coin()
    coin = Image.open(os.path.join(ASSETS, 'coin.png')).convert('RGBA')
    coin.resize((COIN_SMALL, COIN_SMALL), Image.LANCZOS).save(os.path.join(OUT, 'coin_small.png'))
    coin.resize((COIN, COIN), Image.LANCZOS).save(os.path.join(OUT, 'coin.png'))
    for name, stops in GOLD_STATES.items():
        button(name, stops, SPIN)
    button('button_disabled', DISABLED, SPIN)
    for name, stops in BLUE_STATES.items():
        button(name, stops, BUY)
    button('button_buy_disabled', DISABLED, BUY)
    for name, stops in BLUE_STATES.items():
        button(name + '_shop', stops, SHOP)
    step_icon('icon_minus', False)
    step_icon('icon_plus', True)
    chevron_icon('icon_prev', True)
    chevron_icon('icon_next', False)
    knob('knob', (240, 176, 44, 255))
    knob('knob_hover', (255, 200, 70, 255))
    topbutton()


if __name__ == '__main__':
    main()
