# Gera as imagens do Poke Inventário (modules/game_pokeinventory) em data/images/game/pokeinventory:
#   hero_day.png / hero_night.png  card do Pokémon ativo (178x104) com cenário de dia e de noite (céu, sol ou lua e
#                        estrelas, morros e chão), escurecido à esquerda para o texto ler bem e sombra no chão onde o
#                        Pokémon fica (como o PokeTime da base de origem, que troca o fundo pelo horário)
#   slot.png / slot_hover.png / slot_active.png  slot da equipe (56x56) com a pokébola apagada no fundo; o ativo
#                        tem fundo azulado e borda clara
#   bar_mini_bg.png / bar_mini_hp.png / bar_mini_low.png  barrinha de vida (4px, borda 2 nas laterais) dos slots
#   tool.png / tool_hover.png / tool_down.png  botão da barra de atalhos (22x22)
#   badge.png            pílula escura (18x12) do selo P2 do Pokémon assistente e do Zz de dormindo
#   weather_*.png        clima (14px, coloridos): sunny, cloudy, rainy, snow, fog, sandstorm, hail
#   action.png / action_hover.png / action_down.png  botão de ação (42x42)
#   bar_bg.png / bar_hp.png / bar_xp.png  barras de 8px (borda só nas laterais, 4px: pontas sempre redondas e
#                        miolo sólido na direção em que crescem)
#   chip.png             pílula dos números (18 de altura, image-border 9)
#   icon_*.png           ícones brancos (a cor vem do icon-color): 12px nos números, 28px nas ações (luva,
#                        console, chave, brotinho e pokébola, como na referência melhorarideia.png)
#   ball_icon.png        pokébola branca 16px do título da janela e do botão do menu do topo
# Tudo no tamanho exato em que aparece (o GPU esticando borra e o OTCv8 repete o miolo com image-border).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_pokeinventory.py
import math
import os
import random
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE, CLEAR, rgba  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'pokeinventory')

TOP = (34, 44, 70, 255)
BOTTOM = (22, 26, 38, 255)
EDGE = (64, 78, 112, 255)
SLOT = (24, 28, 36, 255)
SLOT_EDGE = (46, 52, 64, 255)
SLOT_EDGE_H = (90, 104, 132, 255)
ACTIVE = (232, 72, 72, 255)
BTN = (40, 46, 58, 255)
BTN_H = (52, 60, 76, 255)
BTN_D = (32, 37, 47, 255)
BTN_EDGE = (58, 66, 82, 255)
BTN_EDGE_H = (86, 98, 124, 255)


def vgradient(w, h, top, bottom):
    img = Image.new('RGBA', (w, h), CLEAR)
    for y in range(h):
        t = y / max(1, h - 1)
        c = tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(4))
        for x in range(w):
            img.putpixel((x, y), c)
    return img


def mask_rrect(w, h, r):
    c = Canvas(w, h, ss=8)
    c.rrect(0, 0, w, h, r, WHITE)
    return c.result().getchannel('A')


def pokeball(c, cx, cy, r, color, band=None):
    """Pokébola de linha: contorno, faixa do meio e botão; band = espessura da faixa."""
    band = band or r * 0.16
    c.ring(cx, cy, r - band / 2, band, color)
    c.rect(cx - r, cy - band / 2, cx - r * 0.34, cy + band / 2, color)
    c.rect(cx + r * 0.34, cy - band / 2, cx + r, cy + band / 2, color)
    c.ring(cx, cy, r * 0.25, band, color)
    c.circle(cx, cy, r * 0.11, fill=color)


HERO_W, HERO_H = 178, 104
SPOT = (134, 52)  # centro do retrato no card (o UICreature fica centrado aqui)

SCENES = {
    'day': dict(sky=((64, 118, 168, 255), (128, 176, 190, 255)), far=(58, 104, 92, 255), near=(44, 92, 62, 255),
                ground=(52, 108, 64, 255), body='sun'),
    'night': dict(sky=((14, 18, 42, 255), (40, 50, 92, 255)), far=(26, 40, 62, 255), near=(20, 34, 44, 255),
                  ground=(24, 44, 46, 255), body='moon'),
}


def hills(c, base, amp, freq, phase, color, w):
    pts = [(0, HERO_H)]
    for x in range(0, w + 1, 2):
        pts.append((x, base - amp * (0.6 * math.sin(x * freq + phase) + 0.4 * math.sin(x * freq * 2.3 + phase * 1.7))))
    pts.append((w, HERO_H))
    c.poly(pts, color)


def hero(scene):
    sc = SCENES[scene]
    w, h = HERO_W, HERO_H
    img = vgradient(w, h, sc['sky'][0], sc['sky'][1])
    c = Canvas(w, h, ss=8)
    if sc['body'] == 'sun':
        for i in range(6, 0, -1):
            c.circle(150, 18, 6 + i * 2.2, fill=(255, 236, 170, 10 + (6 - i) * 6))
        c.circle(150, 18, 6.5, fill=(255, 240, 190, 255))
    else:
        rnd = random.Random(7)
        for _ in range(26):
            x, y, r = rnd.uniform(4, w - 4), rnd.uniform(3, 46), rnd.choice((0.5, 0.6, 0.8))
            c.circle(x, y, r, fill=(230, 236, 255, rnd.randint(110, 230)))
        c.circle(152, 17, 7, fill=(236, 238, 250, 255))
        c.circle(155.5, 15, 6.2, fill=sc['sky'][0])
    hills(c, 62, 7, 0.045, 0.6, sc['far'], w)
    hills(c, 74, 5, 0.07, 2.1, sc['near'], w)
    c.rect(0, 80, w, h, sc['ground'])
    for i in range(8, 0, -1):
        c.ellipse(SPOT[0], SPOT[1] + 27, 21 * i / 8, 5 * i / 8, fill=(4, 6, 10, round(14 + (8 - i) * 9)))
    img.alpha_composite(c.result())
    # escurece a esquerda (nome, nível e barras) e um pouco embaixo (chips), sem apagar o cenário atrás do Pokémon
    shade = Image.new('RGBA', (w, h), CLEAR)
    for x in range(w):
        for y in range(h):
            a = max(0.0, 1 - x / 118) * 165 + max(0.0, (y - 70) / 34) * 70
            shade.putpixel((x, y), (8, 11, 20, min(220, round(a))))
    img.alpha_composite(shade)
    border = Canvas(w, h, ss=8)
    border.frame(0, 0, w, h, 8, CLEAR, EDGE, 1)
    border.rect(10, 1, w - 10, 2, rgba(WHITE, 22))
    img.alpha_composite(border.result())
    img.putalpha(Image.composite(img.getchannel('A'), Image.new('L', (w, h), 0), mask_rrect(w, h, 8)))
    return img


def slot(edge, active=False):
    s = 56
    if active:
        img = vgradient(s, s, (38, 50, 80, 255), (26, 31, 44, 255))
        img.putalpha(mask_rrect(s, s, 9))
        c = Canvas(s, s, ss=8)
        c.frame(0, 0, s, s, 9, CLEAR, (112, 140, 196, 255), 1)
        pokeball(c, s / 2, s / 2, 17, rgba(WHITE, 18), band=3.2)
        img.alpha_composite(c.result())
        return img
    c = Canvas(s, s, ss=8)
    c.frame(0, 0, s, s, 9, SLOT, edge, 1)
    pokeball(c, s / 2, s / 2, 17, rgba(WHITE, 16), band=3.2)
    return c.result()


def action(fill, edge):
    s = 42
    c = Canvas(s, s, ss=8)
    c.frame(0, 0, s, s, 8, fill, edge, 1)
    c.rect(8, 1, s - 8, 2, rgba(WHITE, 18))
    return c.result()


def bar(color, w=24, h=8):
    c = Canvas(w, h, ss=8)
    c.rrect(0, 0, w, h, h / 2, color)
    return c.result()


def tool(fill, edge):
    s = 22
    c = Canvas(s, s, ss=8)
    c.frame(0, 0, s, s, 6, fill, edge, 1)
    return c.result()


def badge():
    c = Canvas(18, 12, ss=8)
    c.frame(0, 0, 18, 12, 6, (12, 14, 20, 235), (90, 100, 124, 255), 1)
    return c.result()


def chip():
    c = Canvas(24, 18, ss=8)
    c.frame(0, 0, 24, 18, 9, (18, 21, 28, 230), (56, 64, 80, 255), 1)
    return c.result()


# ---------------------------------------------------------------- ícones (brancos)
ICONS = {}


def icon(name, size, out=None):
    """size = grade em que o ícone é desenhado; out = tamanho do png (reduzido da versão em alta, sem borrar)."""
    def deco(fn):
        ICONS[name] = (fn, size, out or size)
        return fn
    return deco


@icon('icon_heart', 12)
def _(c):
    c.circle(3.6, 4.2, 2.8, fill=WHITE)
    c.circle(8.4, 4.2, 2.8, fill=WHITE)
    c.poly([(0.9, 5.0), (11.1, 5.0), (6, 10.8)], WHITE)


@icon('icon_clock', 12)
def _(c):
    c.ring(6, 6, 4.6, 1.4, WHITE)
    c.line([(6, 6), (6, 3.4)], 1.3, WHITE)
    c.line([(6, 6), (7.9, 7.2)], 1.3, WHITE)


@icon('ball_icon', 16)
def _(c):
    pokeball(c, 8, 8, 6.8, WHITE, band=1.6)


@icon('icon_key', 24, 28)
def _(c):
    c.ring(8, 8, 4.4, 2.6, WHITE)
    c.line([(11.2, 11.2), (20.4, 20.4)], 2.6, WHITE)
    c.line([(16.2, 16.2), (18.8, 13.6)], 2.4, WHITE)
    c.line([(19.0, 19.0), (21.4, 16.6)], 2.4, WHITE)


@icon('icon_sprout', 24, 28)
def _(c):
    c.ellipse(12, 15.2, 8.6, 2.4, fill=WHITE)
    c.poly([(3.4, 15.2), (20.6, 15.2), (18.4, 20.4), (5.6, 20.4)], WHITE)
    c.rrect(5.6, 18.6, 18.4, 21.2, 1.4, WHITE)
    c.erase(lambda m: m.ellipse(12, 15.2, 6.6, 1.2, fill=WHITE))
    c.line([(12, 15), (12, 8.6)], 1.5, WHITE)
    c.poly([(12, 9.6), (7.0, 6.4), (5.4, 1.8), (9.8, 4.0)], WHITE)
    c.poly([(12, 8.4), (13.6, 3.6), (17.4, 1.6), (16.4, 6.2)], WHITE)


@icon('icon_console', 24, 28)
def _(c):
    c.rrect(4, 3, 20, 14, 2.2, WHITE)
    c.rrect(2, 11, 22, 21, 3.2, WHITE)
    c.erase(lambda m: m.rrect(6.4, 5.4, 17.6, 11.6, 1.0, WHITE))
    c.erase(lambda m: m.rect(5.2, 15.4, 9.8, 16.8, WHITE))
    c.erase(lambda m: m.rect(6.8, 13.8, 8.2, 18.4, WHITE))
    c.erase(lambda m: m.circle(16.8, 16.1, 1.5, fill=WHITE))


@icon('icon_glove', 24, 28)
def _(c):
    c.rrect(6.4, 10, 19.6, 20.6, 4.4, WHITE)
    for x, top in ((8.2, 4.4), (11.4, 2.6), (14.6, 3.0), (17.6, 5.0)):
        c.rrect(x - 1.55, top, x + 1.55, 13, 1.55, WHITE)
    c.line([(7.4, 15.4), (3.6, 11.6)], 3.2, WHITE)
    c.rrect(7.6, 19.6, 18.4, 22.8, 1.2, WHITE)
    c.erase(lambda m: m.ring(13, 14.0, 2.8, 1.3, WHITE))
    c.erase(lambda m: m.rect(7.6, 19.4, 18.4, 20.0, WHITE))


@icon('icon_point_down', 24, 28)
def _(c):
    c.rrect(7.4, 1.2, 18.6, 4.4, 1.2, WHITE)
    c.rrect(6.2, 4.0, 19.6, 14.4, 3.6, WHITE)
    c.line([(9.6, 12), (9.6, 21.6)], 3.4, WHITE)
    c.erase(lambda m: m.rect(7.4, 3.8, 18.6, 4.6, WHITE))
    for y in (7.6, 10.6):
        c.erase(lambda m, y=y: m.line([(12.4, y), (19.6, y)], 0.8, WHITE, caps=False))
    c.erase(lambda m: m.line([(11.6, 13.2), (11.6, 15.0)], 0.8, WHITE, caps=False))


@icon('icon_ball', 24, 28)
def _(c):
    pokeball(c, 12, 12, 9.4, WHITE, band=2.2)


@icon('icon_bag', 14)
def _(c):
    c.rrect(2, 4.6, 12, 13, 2.2, WHITE)
    c.arc(7, 4.8, 2.3, 180, 360, 1.3, WHITE)
    c.erase(lambda m: m.rrect(5, 7.6, 9, 8.8, 0.6, WHITE))


@icon('icon_refresh', 14)
def _(c):
    c.arc(7, 7, 4.4, 200, 330, 1.5, WHITE)
    c.arc(7, 7, 4.4, 20, 150, 1.5, WHITE)
    c.poly([(11.9, 1.6), (12.4, 6.0), (8.4, 4.6)], WHITE)
    c.poly([(2.1, 12.4), (1.6, 8.0), (5.6, 9.4)], WHITE)


@icon('icon_tm', 14)
def _(c):
    c.circle(7, 7, 5.8, fill=WHITE)
    c.erase(lambda m: m.ring(7, 7, 3.6, 0.8, WHITE))
    c.erase(lambda m: m.circle(7, 7, 1.5, fill=WHITE))


@icon('icon_evolve', 14)
def _(c):
    c.circle(7, 7, 6, fill=WHITE)
    c.erase(lambda m: m.rrect(6.1, 2.8, 7.9, 8.4, 0.9, WHITE))
    c.erase(lambda m: m.circle(7, 10.6, 1.1, fill=WHITE))


@icon('icon_up', 14)
def _(c):
    c.line([(7, 12), (7, 2.6)], 1.8, WHITE)
    c.line([(3, 6.4), (7, 2.4), (11, 6.4)], 1.8, WHITE)


@icon('icon_down', 14)
def _(c):
    c.line([(7, 2), (7, 11.4)], 1.8, WHITE)
    c.line([(3, 7.6), (7, 11.6), (11, 7.6)], 1.8, WHITE)


SUN = (255, 204, 77, 255)
CLOUD = (226, 232, 242, 255)
RAIN = (110, 176, 255, 255)
SAND = (222, 176, 110, 255)


def cloud(c, cx, cy, color, k=1.0):
    c.circle(cx - 2.4 * k, cy + 0.6 * k, 2.4 * k, fill=color)
    c.circle(cx + 0.4 * k, cy - 0.8 * k, 3.0 * k, fill=color)
    c.circle(cx + 3.0 * k, cy + 0.8 * k, 2.2 * k, fill=color)
    c.rrect(cx - 4.6 * k, cy + 0.6 * k, cx + 5.0 * k, cy + 3.0 * k, 1.2 * k, color)


@icon('weather_sunny', 14)
def _(c):
    for i in range(8):
        a = math.pi / 4 * i
        c.line([(7 + 4.4 * math.cos(a), 7 + 4.4 * math.sin(a)), (7 + 6.2 * math.cos(a), 7 + 6.2 * math.sin(a))], 1.2, SUN)
    c.circle(7, 7, 3.2, fill=SUN)


@icon('weather_cloudy', 14)
def _(c):
    c.circle(9.6, 4.4, 2.6, fill=SUN)
    cloud(c, 6.4, 7.6, CLOUD)


@icon('weather_rainy', 14)
def _(c):
    cloud(c, 7, 4.6, CLOUD)
    for x in (4.2, 7.2, 10.2):
        c.line([(x, 9.4), (x - 0.8, 12.2)], 1.1, RAIN)


@icon('weather_snow', 14)
def _(c):
    for i in range(3):
        a = math.pi / 3 * i
        c.line([(7 - 5.6 * math.cos(a), 7 - 5.6 * math.sin(a)), (7 + 5.6 * math.cos(a), 7 + 5.6 * math.sin(a))], 1.3, CLOUD)
    c.circle(7, 7, 1.6, fill=CLOUD)


@icon('weather_fog', 14)
def _(c):
    for y, x0, x1 in ((4, 2, 10), (7, 4, 12.4), (10, 1.6, 9.6)):
        c.line([(x0, y), (x1, y)], 1.4, CLOUD)


@icon('weather_sandstorm', 14)
def _(c):
    c.arc(7, 7, 4.6, 200, 470, 1.4, SAND)
    c.arc(7, 7, 2.2, 20, 300, 1.4, SAND)
    c.line([(1.6, 12.2), (9, 12.2)], 1.2, SAND)


@icon('weather_hail', 14)
def _(c):
    cloud(c, 7, 4.6, CLOUD)
    for x, y in ((4.2, 10.4), (7.4, 11.6), (10.4, 10.2)):
        c.circle(x, y, 1.1, fill=(190, 225, 255, 255))


def render_icon(name):
    fn, size, out = ICONS[name]
    c = Canvas(size, size, ss=8)
    fn(c)
    if out == size:
        return c.result()
    return c.img.resize((out, out), Image.LANCZOS)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    out = {
        'hero_day': hero('day'),
        'hero_night': hero('night'),
        'bar_mini_bg': bar((12, 14, 19, 255), w=12, h=4),
        'bar_mini_hp': bar((92, 210, 120, 255), w=12, h=4),
        'bar_mini_low': bar((236, 84, 76, 255), w=12, h=4),
        'tool': tool(BTN, BTN_EDGE),
        'tool_hover': tool(BTN_H, BTN_EDGE_H),
        'tool_down': tool(BTN_D, BTN_EDGE),
        'badge': badge(),
        'slot': slot(SLOT_EDGE),
        'slot_hover': slot(SLOT_EDGE_H),
        'slot_active': slot(SLOT_EDGE_H, active=True),
        'action': action(BTN, BTN_EDGE),
        'action_hover': action(BTN_H, BTN_EDGE_H),
        'action_down': action(BTN_D, BTN_EDGE),
        'bar_bg': bar((12, 14, 19, 255)),
        'bar_hp': bar((92, 210, 120, 255)),
        'bar_xp': bar((90, 150, 245, 255)),
        'chip': chip(),
    }
    for name in ICONS:
        out[name] = render_icon(name)
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/pokeinventory/' + name + '.png')
