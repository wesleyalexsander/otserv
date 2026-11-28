# Gera os ícones de images/game/: slots do inventário, modos de combate, filtros da batalha e minimapa.
# Mantém o tamanho e a grade de estados (image-clip) de cada imagem original.
#
# Uso (na raiz do projeto):
#   python tools/modern-ui/generate_game.py            -> data/images/game
#   python tools/modern-ui/generate_game.py pirate     -> layouts/pirate/images/game
import math
import os
import sys

from PIL import Image, ImageFont

sys.path.insert(0, os.path.dirname(__file__))
from common import *  # noqa: E402,F403
from themes import THEMES  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
THEME_NAME = sys.argv[1] if len(sys.argv) > 1 else 'modern'
BASE = os.path.join(ROOT, 'data') if THEME_NAME == 'modern' else os.path.join(ROOT, 'layouts', THEME_NAME)
OUT = os.path.join(BASE, 'images', 'game')
ON_ACCENT = WHITE
globals().update(THEMES[THEME_NAME]['palette'])

# cores fixas por significado (iguais em todos os temas)
RED = (232, 84, 72, 255)
YELLOW = (240, 192, 64, 255)
GREEN = (84, 198, 112, 255)
W = 1.5


def save(img, rel):
    path = os.path.join(OUT, rel + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path)
    print('game/' + rel + '.png', img.size)


# ---------------------------------------------------------------- glifos (grade 20x20)
def g_sword(c, w=W):
    c.line([(5.5, 14.5), (16, 4)], w + 0.6, WHITE)
    c.line([(3.8, 12.6), (7.4, 16.2)], w, WHITE)
    c.line([(5.5, 14.5), (3.4, 16.6)], w + 0.2, WHITE)


def shield_pts():
    return [(10, 2.5), (16, 4.6), (16, 9.5), (14.8, 13.2), (10, 17.5), (5.2, 13.2), (4, 9.5), (4, 4.6)]


def g_shield(c, w=W):
    p = shield_pts()
    c.line(p + [p[0]], w, WHITE)


def g_swords(c):
    for sx in (1, -1):
        def p(x, y):
            return (10 + (x - 10) * sx, y)
        c.line([p(3.5, 3.5), p(13, 13)], 2.0, WHITE)
        c.line([p(10.6, 15.4), p(15.4, 10.6)], W, WHITE)
        c.line([p(13.2, 13.2), p(16.5, 16.5)], 1.8, WHITE)


def g_sword_up(c):
    c.line([(15.5, 3.5), (6.5, 12.5)], 2.4, WHITE)
    c.line([(4.4, 10.4), (9.6, 15.6)], 1.8, WHITE)
    c.line([(6.8, 13.2), (3.5, 16.5)], 2.0, WHITE)


def g_balanced(c):
    # escudo à esquerda, espada em pé à direita
    p = [(x * 0.62 - 0.6, y * 0.62 + 4.2) for x, y in shield_pts()]
    c.line(p + [p[0]], 1.7, WHITE)
    c.line([(14.5, 2.5), (14.5, 12)], 2.2, WHITE)
    c.line([(11.8, 12.4), (17.2, 12.4)], 1.7, WHITE)
    c.line([(14.5, 12.4), (14.5, 17)], 1.9, WHITE)


def g_chase(c):
    chevron(c, 7, 10, 10, 'right', 2.0, WHITE)
    chevron(c, 12.5, 10, 10, 'right', 2.0, WHITE)


def g_palm(c):
    c.rrect(5.5, 9, 14.5, 17, 3, WHITE)
    for x, top in [(6.6, 4.5), (9, 3), (11.4, 3.5), (13.6, 5.5)]:
        c.line([(x, top), (x, 10)], 1.9, WHITE)
    c.line([(5.8, 12.5), (3.2, 9.5)], 1.9, WHITE)


def g_fist(c):
    # dedos dobrados (quatro nós) sobre a palma, polegar atravessado
    c.rrect(4.6, 8.4, 15.4, 17, 2.6, WHITE)
    for x in (6.4, 9.0, 11.6, 14.0):
        c.circle(x, 7.6, 1.75, fill=WHITE)
    c.erase(lambda m: [m.line([(x, 5.5), (x, 10.5)], 0.7, WHITE, caps=False) for x in (7.7, 10.3, 12.8)])
    c.erase(lambda m: m.line([(4.6, 12.2), (11.5, 12.2)], 0.9, WHITE, caps=False))


def g_horseshoe(c):
    c.arc(10, 9, 4.2, 180, 360, 2.4, WHITE)
    c.line([(4.6, 9), (5.4, 16.5)], 2.4, WHITE)
    c.line([(15.4, 9), (14.6, 16.5)], 2.4, WHITE)
    c.erase(lambda m: [m.circle(x, y, 0.55, fill=WHITE) for x, y in
                       [(5.0, 9.2), (5.4, 13), (15.0, 9.2), (14.6, 13), (7.2, 5.4), (12.8, 5.4)]])


def g_person(c, cx=10, s=1.0):
    c.ring(cx, 6.3, 2.8 * s, W, WHITE)
    c.arc(cx, 18.5, 6 * s, 200, 340, W, WHITE)


def g_npc(c):
    g_person(c, 8)
    c.rrect(12, 2, 18.5, 7, 1.5, WHITE)
    c.poly([(13, 6.5), (13, 9), (15.5, 6.5)], WHITE)
    c.erase(lambda m: [m.circle(x, 4.5, 0.6, fill=WHITE) for x in (13.8, 15.25, 16.7)])


def g_party(c):
    c.ring(7, 6.3, 2.5, W, WHITE)
    c.arc(7, 18.5, 5.4, 205, 335, W, WHITE)
    c.ring(13.4, 7.6, 2.3, W, WHITE)
    c.arc(13.4, 19, 5, 215, 335, W, WHITE)


def g_monster(c):
    c.poly([(4.2, 8), (2.8, 2.5), (8, 5.8)], WHITE)
    c.poly([(15.8, 8), (17.2, 2.5), (12, 5.8)], WHITE)
    c.ellipse(10, 11, 6.2, 6, fill=WHITE)
    c.erase(lambda m: (m.poly([(5.8, 9.2), (9, 10.4), (6.4, 12)], WHITE),
                       m.poly([(14.2, 9.2), (11, 10.4), (13.6, 12)], WHITE),
                       m.poly([(7, 14.2), (13, 14.2), (12, 15.6), (8, 15.6)], WHITE)))


def g_skull(c):
    c.ellipse(10, 8.4, 6.4, 6, fill=WHITE)
    c.rrect(6.4, 11, 13.6, 17, 1.6, WHITE)
    c.erase(lambda m: (m.circle(7.6, 9, 1.8, fill=WHITE), m.circle(12.4, 9, 1.8, fill=WHITE),
                       m.poly([(10, 11.2), (9, 13), (11, 13)], WHITE),
                       m.rect(8.6, 15, 9.4, 17, WHITE), m.rect(10.6, 15, 11.4, 17, WHITE)))


# glifos dos slots
def g_helmet(c):
    c.arc(10, 9.5, 5.6, 180, 360, W, WHITE)
    c.line([(3.65, 9.5), (3.65, 16)], W, WHITE)
    c.line([(16.35, 9.5), (16.35, 16)], W, WHITE)
    c.line([(6.3, 11.2), (13.7, 11.2)], W, WHITE)
    c.line([(10, 11.2), (10, 15)], W, WHITE)


def g_amulet(c):
    c.line([(3.5, 3), (10, 9.6), (16.5, 3)], 1.2, WHITE)
    c.ring(10, 13, 3.2, W, WHITE)
    c.circle(10, 13, 1.2, fill=WHITE)


def g_backpack(c):
    c.line([(4.5, 8.5), (4.5, 15), (6.5, 17), (13.5, 17), (15.5, 15), (15.5, 8.5), (13.5, 6.5), (6.5, 6.5), (4.5, 8.5)],
           W, WHITE)
    c.arc(10, 6.5, 2.4, 180, 360, W, WHITE)
    c.line([(4.5, 10.5), (15.5, 10.5)], W, WHITE)
    c.line([(10, 10.5), (10, 12.6)], W, WHITE)


def g_armor(c):
    p = [(6.5, 3), (3.2, 5.2), (3.2, 10), (5.5, 10), (5.5, 17), (14.5, 17), (14.5, 10), (16.8, 10), (16.8, 5.2),
         (13.5, 3), (11.5, 5.4), (8.5, 5.4)]
    c.line(p + [p[0]], W, WHITE)
    c.line([(5.5, 12.5), (14.5, 12.5)], 1.1, WHITE)


def g_legs(c):
    p = [(4.8, 3), (15.2, 3), (15.8, 17), (11.4, 17), (10, 8.5), (8.6, 17), (4.2, 17)]
    c.line(p + [p[0]], W, WHITE)
    c.line([(4.8, 5.6), (15.2, 5.6)], 1.1, WHITE)


def g_boots(c):
    p = [(5.5, 3), (11, 3), (11, 10.5), (16.2, 12.8), (16.2, 17), (5.5, 17)]
    c.line(p + [p[0]], W, WHITE)
    c.line([(5.5, 5.6), (11, 5.6)], 1.1, WHITE)
    c.line([(5.5, 15), (16.2, 15)], 1.1, WHITE)


def g_ring(c):
    c.ring(10, 12.2, 4.4, 1.7, WHITE)
    c.poly([(10, 2.6), (12.8, 5.4), (10, 8.2), (7.2, 5.4)], WHITE)


def g_arrow(c):
    c.line([(4.5, 15.5), (14.5, 5.5)], W, WHITE)
    c.poly([(17, 3), (11.3, 4.6), (15.4, 8.7)], WHITE)
    c.line([(4.5, 15.5), (2.6, 13.2)], 1.2, WHITE)
    c.line([(4.5, 15.5), (6.8, 17.4)], 1.2, WHITE)
    c.line([(6.4, 13.6), (4.5, 11.3)], 1.2, WHITE)
    c.line([(6.4, 13.6), (8.7, 15.5)], 1.2, WHITE)


def g_coinbag(c):
    c.ellipse(10, 12.5, 6, 5.5, fill=WHITE)
    c.poly([(7, 7.8), (13, 7.8), (14.5, 3.5), (5.5, 3.5)], WHITE)
    c.erase(lambda m: m.line([(6.5, 7.6), (13.5, 7.6)], 1.0, WHITE, caps=False))


def glyph(fn, size, color):
    """Desenha fn na grade 20x20 e reduz direto para size, já tingido com color."""
    c = Canvas(20, 20, ss=8)
    fn(c)
    c.w = c.h = size
    g = c.result()
    tint = Image.new('RGBA', g.size, color[:3] + (255,))
    a = g.getchannel('A').point(lambda v: v * color[3] // 255)
    tint.putalpha(a)
    return tint


# ---------------------------------------------------------------- slots
SLOTS = {
    'head': g_helmet, 'neck': g_amulet, 'back': g_backpack, 'body': g_armor, 'left-hand': g_sword,
    'right-hand': g_shield, 'legs': g_legs, 'feet': g_boots, 'finger': g_ring, 'ammo': g_arrow,
}


def slots():
    for name, fn in SLOTS.items():
        for blessed in (False, True):
            c = Canvas(34, 34)
            if blessed:
                c.frame(0, 0, 34, 34, 3, BG_FIELD, GOLD)
                c.rrect(1, 1, 33, 33, 2, rgba(GOLD, 50))
                c.rrect(2, 2, 32, 32, 1, BG_FIELD)
            else:
                c.frame(0, 0, 34, 34, 2, BG_FIELD, BORDER_SOFT)
                c.rect(2, 1, 32, 2, (255, 255, 255, 10))
            img = c.result()
            img.alpha_composite(glyph(fn, 22, rgba(GOLD, 165) if blessed else rgba(TEXT, 95)), (6, 6))
            save(img, 'slots/' + name + ('-blessed' if blessed else ''))

    # botão da bolsa (34x12: normal e ON/pressionado)
    img = sheet(34, 24)
    for i, (fill, border, fg) in enumerate([(BG_BTN, BORDER, MUTED), (ACCENT_DIM, ACCENT, ACCENT_H)]):
        c = Canvas(34, 12)
        c.frame(0, 0, 34, 12, 2, fill, border)
        t = c.result()
        t.alpha_composite(glyph(g_coinbag, 9, fg), (12, 1))
        paste(img, t, 0, i * 12)
    save(img, 'slots/purse')

    # fundo do rótulo de soul/capacidade
    c = Canvas(34, 20)
    c.frame(0, 0, 34, 20, 2, BG_FIELD, BORDER_SOFT)
    save(c.result(), 'slots/soulcap')


# ---------------------------------------------------------------- modos de combate (20x40: desligado / ligado)
def mode_tile(on, color, w=20):
    c = Canvas(w, 20)
    if on:
        c.frame(0, 0, w, 20, 3, BG_FIELD, color)
        c.rrect(1, 1, w - 1, 19, 2, rgba(color, 40))
    else:
        c.frame(0, 0, w, 20, 3, BG_BTN, BORDER)
    return c.result()


COMBAT = {
    'fightoffensive': (g_sword_up, g_sword_up, RED),
    'fightbalanced': (g_balanced, g_balanced, YELLOW),
    'fightdefensive': (g_shield, g_shield, GREEN),
    'chasemode': (g_chase, g_chase, GREEN),
    'safefight': (g_palm, g_fist, RED),
    'mount': (g_horseshoe, g_horseshoe, GREEN),
}


def combatmodes():
    for name, (off, on, color) in COMBAT.items():
        img = sheet(20, 40)
        for row, (fn, fg) in enumerate([(off, MUTED), (on, color)]):
            t = mode_tile(row == 1, color)
            t.alpha_composite(glyph(fn, 14, fg), (3, 3))
            paste(img, t, 0, row * 20)
        save(img, 'combatmodes/' + name)

    # pvp (42x40): "PvP" + mão aberta / punho vermelho
    font = None
    for f in ('C:/Windows/Fonts/segoeuib.ttf', 'C:/Windows/Fonts/arialbd.ttf', 'DejaVuSans-Bold.ttf'):
        try:
            font = ImageFont.truetype(f, 10 * 8)
            break
        except OSError:
            pass
    img = sheet(42, 40)
    for row, (fn, fg) in enumerate([(g_palm, MUTED), (g_fist, RED)]):
        t = mode_tile(row == 1, RED, 42)
        if font:
            c = Canvas(42, 20, ss=8)
            c.d.text((3 * 8, 9.6 * 8), 'PvP', font=font, fill=fg if row else TEXT, anchor='lm')
            t.alpha_composite(c.result())
        t.alpha_composite(glyph(fn, 14, fg), (25, 3))
        paste(img, t, 0, row * 20)
    save(img, 'combatmodes/pvp')


# ---------------------------------------------------------------- filtros da batalha (20x80)
# linhas: visível, oculto (checked), hover visível, hover oculto
BATTLE = {'players': g_person, 'npcs': g_npc, 'monsters': g_monster, 'skulls': g_skull, 'party': g_party}


def battle():
    for name, fn in BATTLE.items():
        img = sheet(20, 80)
        for row, (hidden, hover) in enumerate([(0, 0), (1, 0), (0, 1), (1, 1)]):
            c = Canvas(20, 20)
            if hidden:
                c.frame(0, 0, 20, 20, 3, BG_FIELD, BORDER_H if hover else BORDER_SOFT)
            else:
                c.frame(0, 0, 20, 20, 3, BG_BTN_H if hover else BG_BTN, BORDER_H if hover else BORDER)
            t = c.result()
            fg = rgba(MUTED, 150) if hidden else (WHITE if hover else TEXT)
            t.alpha_composite(glyph(fn, 14, fg), (3, 3))
            if hidden:  # risco diagonal = filtrado
                s = Canvas(20, 20)
                s.line([(4.5, 15.5), (15.5, 4.5)], 1.6, DANGER)
                t.alpha_composite(s.result())
            paste(img, t, 0, row * 20)
        save(img, 'battle/battle_' + name)


# ---------------------------------------------------------------- minimapa
# Marcas do mapa (11x11). O índice é o que fica salvo no mapa do jogador, então cada flagN mantém o
# significado original; só o desenho muda: selo redondo colorido com o símbolo em branco.
def m_check(c):
    c.line([(3.2, 5.7), (4.8, 7.3), (7.9, 3.9)], 1.4, WHITE)


def m_question(c):
    c.arc(5.5, 4.2, 1.5, 200, 400, 1.3, WHITE)
    c.line([(5.9, 5.6), (5.5, 6.4)], 1.3, WHITE)
    c.circle(5.5, 8.1, 0.7, fill=WHITE)


def m_exclaim(c):
    c.line([(5.5, 2.8), (5.5, 6.2)], 1.5, WHITE)
    c.circle(5.5, 8.1, 0.75, fill=WHITE)


def m_star(c):
    pts = []
    for i in range(10):
        a = math.pi / 5 * i - math.pi / 2
        rr = 3.6 if i % 2 == 0 else 1.5
        pts.append((5.5 + rr * math.cos(a), 5.7 + rr * math.sin(a)))
    c.poly(pts, WHITE)


def m_x(c):
    c.line([(3.6, 3.6), (7.4, 7.4)], 1.5, WHITE)
    c.line([(7.4, 3.6), (3.6, 7.4)], 1.5, WHITE)


def m_cross(c):
    c.line([(5.5, 2.6), (5.5, 8.6)], 1.5, WHITE)
    c.line([(3.4, 4.6), (7.6, 4.6)], 1.5, WHITE)


def m_talk(c):
    c.rrect(2.6, 2.9, 8.4, 6.9, 1.4, WHITE)
    c.poly([(3.6, 6.5), (3.6, 8.6), (5.6, 6.5)], WHITE)


def m_spear(c):
    c.line([(3, 8), (7, 4)], 1.0, WHITE)
    c.poly([(8.6, 2.4), (5.6, 3.6), (7.4, 5.4)], WHITE)


def m_sword(c):
    c.line([(4.4, 6.6), (8.2, 2.8)], 1.4, WHITE)
    c.line([(3.2, 5.4), (5.6, 7.8)], 1.1, WHITE)
    c.line([(4.4, 6.6), (2.9, 8.1)], 1.2, WHITE)


def m_flag(c):
    c.line([(3.6, 2.6), (3.6, 8.6)], 1.1, WHITE)
    c.poly([(3.6, 2.6), (8.2, 4.1), (3.6, 5.8)], WHITE)


def m_lock(c):
    c.arc(5.5, 4.4, 1.5, 180, 360, 1.1, WHITE)
    c.line([(4.0, 4.4), (4.0, 5.4)], 1.1, WHITE, caps=False)
    c.line([(7.0, 4.4), (7.0, 5.4)], 1.1, WHITE, caps=False)
    c.rrect(3.2, 5.2, 7.8, 8.6, 0.8, WHITE)


def m_bag(c):
    c.ellipse(5.5, 6.7, 2.9, 2.3, fill=WHITE)
    c.poly([(4.5, 4.6), (6.5, 4.6), (7.8, 2.5), (3.2, 2.5)], WHITE)
    c.erase(lambda m: m.line([(3.8, 4.7), (7.2, 4.7)], 0.7, WHITE, caps=False))


def m_skull(c):
    c.ellipse(5.5, 4.9, 2.9, 2.6, fill=WHITE)
    c.rrect(3.9, 6, 7.1, 8.6, 0.6, WHITE)
    c.erase(lambda m: (m.circle(4.4, 5.2, 0.85, fill=WHITE), m.circle(6.6, 5.2, 0.85, fill=WHITE)))


def m_dollar(c):
    c.arc(5.5, 4.4, 1.4, 90, 330, 1.1, WHITE)
    c.arc(5.5, 6.8, 1.4, 270, 510, 1.1, WHITE)
    c.line([(5.5, 2.2), (5.5, 9.0)], 0.9, WHITE)


def m_arrow(direction):
    def fn(c):
        dx, dy = {'up': (0, -1), 'down': (0, 1), 'left': (-1, 0), 'right': (1, 0)}[direction]
        px, py = -dy, dx
        tip = (5.5 + dx * 3.2, 5.5 + dy * 3.2)
        base = (5.5 + dx * 0.2, 5.5 + dy * 0.2)
        c.poly([tip, (base[0] + px * 2.9, base[1] + py * 2.9), (base[0] - px * 2.9, base[1] - py * 2.9)], WHITE)
        c.line([(5.5 - dx * 2.8, 5.5 - dy * 2.8), base], 1.6, WHITE, caps=False)
    return fn


FLAG_RED = (214, 64, 56, 255)
FLAG_GREEN = (56, 168, 88, 255)
FLAGS = [
    (m_check, FLAG_GREEN), (m_question, (52, 116, 214, 255)), (m_exclaim, FLAG_RED),
    (m_star, (236, 142, 36, 255)), (m_x, FLAG_RED), (m_cross, (150, 96, 56, 255)),
    (m_talk, (206, 76, 128, 255)), (m_spear, (104, 120, 148, 255)), (m_sword, (84, 96, 120, 255)),
    (m_flag, FLAG_GREEN), (m_lock, (196, 150, 40, 255)), (m_bag, (136, 92, 56, 255)),
    (m_skull, (92, 92, 100, 255)), (m_dollar, (46, 150, 76, 255)),
    (m_arrow('up'), FLAG_RED), (m_arrow('down'), FLAG_RED), (m_arrow('right'), FLAG_RED),
    (m_arrow('left'), FLAG_RED), (m_arrow('up'), FLAG_GREEN), (m_arrow('down'), FLAG_GREEN),
]


def minimap():
    for i, (fn, color) in enumerate(FLAGS):
        c = Canvas(11, 11, ss=8)
        c.circle(5.5, 5.5, 5.5, fill=(0, 0, 0, 170))  # contorno escuro: aparece em qualquer cor de chão
        c.circle(5.5, 5.5, 4.7, fill=color)
        c.circle(5.5, 4.9, 3.4, fill=(255, 255, 255, 28))
        fn(c)
        save(c.result(), 'minimap/flag%d' % i)

    # mira no centro do minimapa: quatro traços e um ponto, brancos com contorno escuro
    def cross(c, w, color):
        for a, b in [((8, 2), (8, 5.5)), ((8, 10.5), (8, 14)), ((2, 8), (5.5, 8)), ((10.5, 8), (14, 8))]:
            c.line([a, b], w, color)
        c.circle(8, 8, w * 0.75, fill=color)
    c = Canvas(16, 16, ss=8)
    cross(c, 3.6, (0, 0, 0, 210))
    cross(c, 1.7, WHITE)
    save(c.result(), 'minimap/cross')

    # botões de andar: chevron simples, 16x48 com pressionado / hover / normal
    for name, d in [('floor_up', 'up'), ('floor_down', 'down')]:
        img = sheet(16, 48)
        for row, fg in enumerate([ACCENT_H, WHITE, TEXT]):
            c = Canvas(16, 16, ss=8)
            chevron(c, 8, 8, 10, d, 2.0, fg)
            paste(img, c.result(), 0, row * 16)
        save(img, 'minimap/' + name)

    for name, plus in [('zoom_in', True), ('zoom_out', False)]:
        c = Canvas(16, 16, ss=8)
        c.ring(6.8, 6.8, 4.4, 1.5, TEXT)
        c.line([(10.3, 10.3), (14, 14)], 2.0, TEXT)
        c.line([(4.9, 6.8), (8.7, 6.8)], 1.3, TEXT)
        if plus:
            c.line([(6.8, 4.9), (6.8, 8.7)], 1.3, TEXT)
        save(c.result(), 'minimap/' + name)

    # caixas da janela de marcas (26x26, desenhadas em 15x15, image-border 3):
    # marcada, desmarcada, hover marcada, hover desmarcada
    img = sheet(104, 26)
    for i, (fill, border, bw) in enumerate([
        (ACCENT_DIM, ACCENT, 3), (BG_FIELD, BORDER, 2), (ACCENT_DIM, ACCENT_H, 3), (BG_BTN_H, BORDER_H, 2),
    ]):
        c = Canvas(26, 26)
        c.frame(0, 0, 26, 26, 5, fill, border, bw=bw)
        paste(img, c.result(), i * 26, 0)
    save(img, 'minimap/flagcheckbox')


def actionbar():
    # slot vazio da action bar: o mesmo quadro dos slots do inventário, sem glifo
    c = Canvas(34, 34)
    c.frame(0, 0, 34, 34, 2, BG_FIELD, BORDER_SOFT)
    c.rect(2, 1, 32, 2, (255, 255, 255, 10))
    save(c.result(), 'actionbar/actionbarslot')


if __name__ == '__main__':
    actionbar()
    slots()
    combatmodes()
    battle()
    minimap()
