# Gera data/images/topbuttons/*.png: ícones de linha 16x16, brancos (o estilo tinge via icon-color).
#
# Uso (na raiz do projeto):  python tools/modern-ui/generate_icons.py
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'topbuttons')

W = 1.5  # espessura padrão do traço
C = WHITE
ICONS = {}


def icon(name, size=16):
    def deco(fn):
        ICONS[name] = (fn, size)
        return fn
    return deco


def outline_rrect(c, x0, y0, x1, y1, r, w=W):
    """Contorno de retângulo arredondado, com o traço centrado na geometria."""
    h = w / 2
    c.rrect(x0 - h, y0 - h, x1 + h, y1 + h, r + h, C)
    c.erase(lambda m: m.rrect(x0 + h, y0 + h, x1 - h, y1 - h, max(0, r - h), C))


def star(c, cx, cy, r, inner=0.28):
    pts = []
    for i in range(8):
        a = math.pi / 4 * i - math.pi / 2
        rr = r if i % 2 == 0 else r * inner
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    c.poly(pts, C)


# ---------------------------------------------------------------- ícones
@icon('options')
def _(c):
    for i in range(8):
        a = math.pi / 4 * i
        c.line([(8 + 4.6 * math.cos(a), 8 + 4.6 * math.sin(a)),
                (8 + 6.6 * math.cos(a), 8 + 6.6 * math.sin(a))], 2.4, C, caps=False)
    c.circle(8, 8, 5.4, fill=C)
    c.erase(lambda m: m.circle(8, 8, 2.1, fill=C))


@icon('audio')
def _(c):
    c.poly([(2, 6), (5, 6), (8.5, 2.8), (8.5, 13.2), (5, 10), (2, 10)], C)
    c.arc(9.5, 8, 2.4, -50, 50, W, C)
    c.arc(9.5, 8, 4.9, -55, 55, W, C)


@icon('audio_mute')
def _(c):
    c.poly([(2, 6), (5, 6), (8.5, 2.8), (8.5, 13.2), (5, 10), (2, 10)], C)
    c.line([(10.5, 5.8), (14.5, 10.2)], W, C)
    c.line([(14.5, 5.8), (10.5, 10.2)], W, C)


@icon('battle')
def _(c):
    # espadas cruzadas: lâmina, guarda perpendicular e cabo
    for sx in (1, -1):
        def p(x, y):
            return (8 + (x - 8) * sx, y)
        c.line([p(2.5, 2.5), p(10.2, 10.2)], W, C)
        c.line([p(8.4, 12), p(12, 8.4)], W, C)
        c.line([p(10.6, 10.6), p(13.4, 13.4)], 1.8, C)


@icon('bot')
def _(c):
    outline_rrect(c, 2.75, 5.25, 13.25, 13.25, 2.5)
    c.circle(6, 9.2, 1.2, fill=C)
    c.circle(10, 9.2, 1.2, fill=C)
    c.line([(8, 5.25), (8, 3)], W, C)
    c.circle(8, 2.4, 1.3, fill=C)
    c.line([(1, 8.5), (1, 10.5)], W, C)
    c.line([(15, 8.5), (15, 10.5)], W, C)


@icon('buttons')
def _(c):
    for x, y in [(2, 2), (9, 2), (2, 9), (9, 9)]:
        outline_rrect(c, x + 0.75, y + 0.75, x + 4.25, y + 4.25, 1.2)


@icon('combatcontrols')
def _(c):
    shield(c)


def shield(c, inner=False):
    pts = [(8, 1.5), (13.5, 3.5), (13.5, 7.5), (12.6, 10.5), (8, 14.5), (3.4, 10.5), (2.5, 7.5), (2.5, 3.5)]
    c.poly(pts, C)
    c.erase(lambda m: m.poly([(8, 3.2), (12, 4.6), (12, 7.5), (11.3, 9.8), (8, 12.6),
                              (4.7, 9.8), (4, 7.5), (4, 4.6)], C))
    if inner:
        c.poly([(8, 4.8), (10.5, 5.7), (10.4, 8.5), (8, 10.8)], C)


@icon('cooldowns')
def _(c):
    c.ring(8, 8.5, 5.75, W, C)
    c.line([(8, 5.5), (8, 8.5), (10.3, 10)], W, C)
    c.line([(6.5, 1.5), (9.5, 1.5)], W, C)
    c.line([(12.6, 3.4), (13.6, 4.4)], W, C)


@icon('debug')
def _(c):
    c.ellipse(8, 9.5, 3.6, 4.6, fill=C)
    c.erase(lambda m: m.line([(8, 6.5), (8, 13.5)], 1.0, C, caps=False))
    c.ellipse(8, 4.2, 2.2, 1.8, fill=C)
    for y, dx in [(7.5, 0), (10, 0.4), (12.5, 0)]:
        c.line([(4.4, y), (1.8 + dx, y - 1)], 1.2, C)
        c.line([(11.6, y), (14.2 - dx, y - 1)], 1.2, C)


@icon('healthinfo')
def _(c):
    heart(c)


def heart(c, cx=8, cy=8, s=1.0, fill=True):
    pts = []
    for i in range(60):
        t = 2 * math.pi * i / 60
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        pts.append((cx + x * 0.39 * s, cy - y * 0.39 * s - 0.4))
    c.poly(pts, C)
    if not fill:
        c.erase(lambda m: m.poly([(cx + (x - cx) * 0.7, cy + (y - cy) * 0.7 - 0.3) for x, y in pts], C))


@icon('hotkeys')
def _(c):
    outline_rrect(c, 1.75, 4.25, 14.25, 12.25, 1.8)
    for x in (4.5, 7, 9.5, 12):
        c.rect(x - 0.6, 6.4, x + 0.6, 7.6, C)
    c.rect(3.9, 8.6, 5.1, 9.8, C)
    c.rect(10.9, 8.6, 12.1, 9.8, C)
    c.rect(6.2, 8.6, 9.8, 9.8, C)


@icon('inventory')
def _(c):
    outline_rrect(c, 2.75, 4.75, 13.25, 14.25, 2.5)
    c.arc(8, 4.75, 2.4, 180, 360, W, C)
    c.line([(2.75, 8.5), (13.25, 8.5)], W, C, caps=False)
    c.line([(8, 8.5), (8, 10.3)], W, C)


@icon('keypad')
def _(c):
    for d in ('up', 'down', 'left', 'right'):
        dx, dy = {'up': (0, -1), 'down': (0, 1), 'left': (-1, 0), 'right': (1, 0)}[d]
        cx, cy = 8 + dx * 4.2, 8 + dy * 4.2
        px, py = -dy, dx
        c.poly([(cx + dx * 2.8, cy + dy * 2.8), (cx + px * 3.0 - dx * 0.6, cy + py * 3.0 - dy * 0.6),
                (cx - px * 3.0 - dx * 0.6, cy - py * 3.0 - dy * 0.6)], C)
    c.circle(8, 8, 1.2, fill=C)


@icon('login')
def _(c):
    c.line([(9.5, 2.25), (12.5, 2.25), (13.75, 3.5), (13.75, 12.5), (12.5, 13.75), (9.5, 13.75)], W, C)
    c.line([(2, 8), (9.5, 8)], W, C)
    c.line([(6.7, 5), (9.7, 8), (6.7, 11)], W, C)


@icon('logout')
def _(c):
    c.line([(6.5, 2.25), (3.5, 2.25), (2.25, 3.5), (2.25, 12.5), (3.5, 13.75), (6.5, 13.75)], W, C)
    c.line([(6.5, 8), (14, 8)], W, C)
    c.line([(11, 5), (14, 8), (11, 11)], W, C)


@icon('exit')
def _(c):
    c.arc(8, 8.7, 5.25, -60, 240, W, C)
    c.line([(8, 1.8), (8, 7.5)], W, C)


@icon('minimap')
def _(c):
    pts = [(1.75, 3.5), (5.75, 2), (10.25, 3.5), (14.25, 2), (14.25, 12.5), (10.25, 14), (5.75, 12.5), (1.75, 14), (1.75, 3.5)]
    c.line(pts, W, C)
    c.line([(5.75, 2), (5.75, 12.5)], W, C)
    c.line([(10.25, 3.5), (10.25, 14)], W, C)


@icon('modulemanager')
def _(c):
    c.poly([(8, 1.5), (14.5, 4.8), (8, 8.1), (1.5, 4.8)], C)
    c.line([(1.8, 8), (8, 11.2), (14.2, 8)], W, C)
    c.line([(1.8, 11.2), (8, 14.4), (14.2, 11.2)], W, C)


@icon('motd')
def _(c):
    outline_rrect(c, 1.75, 2.25, 14.25, 11, 2.2)
    c.poly([(4, 10.5), (4, 14.5), (8, 10.5)], C)
    c.line([(4.8, 5.4), (11.2, 5.4)], 1.3, C)
    c.line([(4.8, 8), (9, 8)], 1.3, C)


@icon('particles')
def _(c):
    star(c, 6, 9.5, 5.2)
    star(c, 12.2, 3.8, 3.2)
    c.circle(12.8, 12.3, 1.2, fill=C)


def target(c, cx, cy):
    c.ring(cx, cy, 5.25, W, C)
    c.circle(cx, cy, 1.7, fill=C)
    for dx, dy in [(0, -1), (0, 1), (-1, 0), (1, 0)]:
        c.line([(cx + dx * 5.2, cy + dy * 5.2), (cx + dx * 7.2, cy + dy * 7.2)], W, C)


@icon('prey')
def _(c):
    target(c, 8, 8)


@icon('prey_window')
def _(c):
    # pegada (patinha)
    c.ellipse(8, 10.6, 3.6, 3.0, fill=C)
    for x, y, r in [(3.4, 7, 1.5), (6.1, 4, 1.6), (9.9, 4, 1.6), (12.6, 7, 1.5)]:
        c.ellipse(x, y, r, r * 1.2, fill=C)


@icon('quest_tracker')
def _(c):
    c.line([(3.5, 14.5), (3.5, 2)], W, C)
    c.poly([(3.5, 2), (13.5, 2), (11, 5), (13.5, 8.5), (3.5, 8.5)], C)


@icon('questlog')
def _(c):
    book(c)


def book(c):
    c.line([(8, 4), (8, 13.5)], W, C)
    c.line([(8, 4), (5.5, 2.75), (1.75, 2.75), (1.75, 12.25), (5.5, 12.25), (8, 13.5)], W, C)
    c.line([(8, 4), (10.5, 2.75), (14.25, 2.75), (14.25, 12.25), (10.5, 12.25), (8, 13.5)], W, C)


@icon('compedium')
def _(c):
    book(c)
    c.line([(3.9, 6), (5.8, 6)], 1.1, C)
    c.line([(10.2, 6), (12.1, 6)], 1.1, C)
    c.line([(3.9, 8.6), (5.8, 8.6)], 1.1, C)
    c.line([(10.2, 8.6), (12.1, 8.6)], 1.1, C)


@icon('ciclopedia')
def _(c):
    c.ring(8, 8, 5.75, W, C)
    c.ellipse(8, 8, 2.4, 6.5, outline=C, width=1.2)
    c.line([(2.5, 8), (13.5, 8)], 1.2, C)


@icon('shop')
def _(c):
    c.poly([(2.2, 5), (13.8, 5), (13, 14.2), (3, 14.2)], C)
    c.erase(lambda m: m.poly([(3.8, 6.5), (12.2, 6.5), (11.6, 12.7), (4.4, 12.7)], C))
    c.arc(8, 5, 2.6, 180, 360, W, C)
    c.line([(5.4, 5), (5.4, 7.6)], W, C)
    c.line([(10.6, 5), (10.6, 7.6)], W, C)


@icon('skills')
def _(c):
    c.line([(1.75, 14.25), (14.25, 14.25)], W, C)
    for x, top in [(3.5, 10), (7, 6.5), (10.5, 9), (14, 3)]:
        c.rrect(x - 1.3, top, x + 1.3, 13, 0.6, C)


@icon('spelllist')
def _(c):
    c.line([(2.2, 13.8), (10, 6)], 2.0, C)
    star(c, 11.6, 4.4, 3.6)
    c.circle(4.6, 4, 0.9, fill=C)
    c.circle(13.4, 11, 0.9, fill=C)


@icon('terminal')
def _(c):
    outline_rrect(c, 1.75, 2.75, 14.25, 13.25, 2)
    c.line([(4.5, 6), (6.8, 8), (4.5, 10)], W, C)
    c.line([(8.3, 10.3), (11.5, 10.3)], W, C)


@icon('unjustifiedpoints', size=11)
def _(c):
    c.ellipse(5.5, 4.6, 4.3, 3.9, fill=C)
    c.rrect(3, 6.5, 8, 10.2, 1, C)
    c.erase(lambda m: (m.circle(3.8, 4.8, 1.25, fill=C), m.circle(7.2, 4.8, 1.25, fill=C),
                       m.rect(5, 8.7, 6, 10.2, C)))


@icon('viplist')
def _(c):
    c.ring(6.5, 5, 2.6, W, C)
    c.arc(6.5, 14.8, 5, 200, 340, W, C)
    star(c, 12.6, 4.4, 2.8, 0.42)


@icon('party')
def _(c):
    c.ring(5.6, 5, 2.4, W, C)
    c.arc(5.6, 14.6, 4.6, 200, 340, W, C)
    c.ring(11.2, 4.4, 2.1, W, C)
    c.arc(11.4, 13.2, 4.2, 230, 340, W, C)


@icon('zoomin')
def _(c):
    magnifier(c)
    c.line([(6.8, 4.9), (6.8, 8.7)], 1.3, C)
    c.line([(4.9, 6.8), (8.7, 6.8)], 1.3, C)


@icon('zoomout')
def _(c):
    magnifier(c)
    c.line([(4.9, 6.8), (8.7, 6.8)], 1.3, C)


def magnifier(c):
    c.ring(6.8, 6.8, 4.5, W, C)
    c.line([(10.4, 10.4), (14, 14)], 2.0, C)


@icon('analyzers')
def _(c):
    c.line([(1.5, 8.5), (4.5, 8.5), (6.3, 4), (9.3, 12.5), (11.2, 7), (14.5, 7)], W, C)


@icon('dailyreward')
def _(c):
    outline_rrect(c, 2.75, 7.25, 13.25, 14.25, 1)
    c.rrect(1.5, 4.5, 14.5, 7.6, 1, C)
    c.line([(8, 4.5), (8, 14.25)], W, C)
    c.arc(5.8, 3.6, 1.6, 120, 380, 1.3, C)
    c.arc(10.2, 3.6, 1.6, 160, 420, 1.3, C)


def render(name):
    fn, size = ICONS[name]
    c = Canvas(size, size, ss=8)
    fn(c)
    img = c.result()
    img.save(os.path.join(OUT, name + '.png'))
    return img


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for n in ICONS:
        render(n)
        print('topbuttons/' + n + '.png')
