# Gera as imagens do módulo de build do Pokémon (modules/game_pokebuild):
#   data/images/topbuttons/pokebuild.png   botão do menu do topo (16x16): escudo azul com uma espada na frente
#   data/images/game/pokebuild/slot_<helmet|armor|weapon|shield|boots>.png
#                                          silhueta apagada da peça (24x24), desenhada no slot vazio do set
#   window.png              fundo da janela, opaco (o card do gacha é translúcido e deixava o mapa aparecer)
#   section.png             cartão de dentro (cabeçalho do Pokémon, conteúdo das abas)
#   row.png / row_hover.png / row_on.png    linha das listas (Pokémon e peças)
#   tab.png / tab_hover.png / tab_on.png    abas em segmento (IVs, EVs, Set)
#   slot.png / slot_hover.png / slot_on.png slot do set 52x52 (on = com peça)
#   bar_track.png / bar_fill.png            barra 8px: trilho escuro e preenchimento branco (pintado com image-color)
#   chip.png                pílula dos dados do cabeçalho (tier, level, perfection, EV livre)
#
# Uso (na raiz do client):  python tools/modern-ui/generate_pokebuild.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'pokebuild')

SHIELD = (74, 163, 255, 255)
SHIELD_EDGE = (28, 72, 140, 255)
SHIELD_LIGHT = (150, 205, 255, 255)
BLADE = (232, 236, 244, 255)
HILT = (255, 196, 64, 255)
GHOST = (255, 255, 255, 46)


def topbutton():
    c = Canvas(16, 16, ss=8)
    shield = [(2.2, 2.6), (13.8, 2.6), (13.8, 8), (8, 14.4), (2.2, 8)]
    c.poly(shield, SHIELD_EDGE)
    c.poly([(3.4, 3.8), (12.6, 3.8), (12.6, 7.6), (8, 12.8), (3.4, 7.6)], SHIELD)
    c.poly([(3.4, 3.8), (8, 3.8), (8, 12.8), (3.4, 7.6)], SHIELD_LIGHT)
    # espada na diagonal por cima do escudo
    c.line([(4, 12), (12.6, 3.4)], 1.6, BLADE)
    c.line([(3.2, 10.2), (5.8, 12.8)], 1.5, HILT)
    c.line([(2.4, 13.6), (3.6, 12.4)], 1.5, HILT)
    return c.result()


WINDOW = (19, 22, 30, 255)
WINDOW_EDGE = (46, 52, 68, 255)
SECTION = (25, 29, 39, 255)
SECTION_EDGE = (38, 44, 58, 255)
ROW = (29, 33, 44, 255)
ROW_HOVER = (35, 40, 54, 255)
ROW_ON = (33, 46, 74, 255)
ACCENT = (74, 140, 240, 255)


def frame(w, h, r, fill, edge, bw=1):
    c = Canvas(w, h, ss=8)
    c.frame(0, 0, w, h, r, fill, edge, bw)
    return c.result()


def bar(fill):
    c = Canvas(24, 8, ss=8)
    c.rrect(0, 0, 24, 8, 4, fill)
    return c.result()


def ghost(kind):
    c = Canvas(24, 24, ss=8)
    if kind == 'helmet':
        c.poly([(5, 14), (5, 10), (8, 5.5), (16, 5.5), (19, 10), (19, 14)], GHOST)
        c.rect(5, 14, 19, 18.5, GHOST)
    elif kind == 'armor':
        c.poly([(6, 5), (10, 5), (12, 7.5), (14, 5), (18, 5), (21, 9), (18, 11), (18, 20), (6, 20), (6, 11), (3, 9)], GHOST)
    elif kind == 'weapon':
        c.line([(6, 18), (18.5, 5.5)], 2.6, GHOST)
        c.line([(4.5, 14.5), (9.5, 19.5)], 2.2, GHOST)
    elif kind == 'shield':
        c.poly([(5, 4.5), (19, 4.5), (19, 12), (12, 20.5), (5, 12)], GHOST)
    elif kind == 'boots':
        c.poly([(7, 4), (12, 4), (12, 14), (19, 15), (19, 20), (7, 20)], GHOST)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    topbutton().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'pokebuild.png'))
    print('topbuttons/pokebuild.png')
    for kind in ('helmet', 'armor', 'weapon', 'shield', 'boots'):
        ghost(kind).save(os.path.join(OUT, 'slot_%s.png' % kind))
        print('game/pokebuild/slot_%s.png' % kind)
    out = {
        'window': frame(32, 32, 10, WINDOW, WINDOW_EDGE),
        'section': frame(32, 32, 8, SECTION, SECTION_EDGE),
        'row': frame(32, 32, 8, ROW, SECTION_EDGE),
        'row_hover': frame(32, 32, 8, ROW_HOVER, (60, 68, 88, 255)),
        'row_on': frame(32, 32, 8, ROW_ON, ACCENT),
        'tab': frame(32, 32, 8, SECTION, SECTION_EDGE),
        'tab_hover': frame(32, 32, 8, ROW_HOVER, (60, 68, 88, 255)),
        'tab_on': frame(32, 32, 8, ROW_ON, ACCENT),
        'slot': frame(52, 52, 9, (16, 19, 26, 255), (48, 55, 72, 255)),
        'slot_hover': frame(52, 52, 9, (21, 25, 34, 255), (90, 104, 132, 255)),
        'slot_on': frame(52, 52, 9, (22, 30, 46, 255), ACCENT),
        'bar_track': bar((12, 14, 20, 255)),
        'bar_fill': bar((255, 255, 255, 255)),
        'chip': frame(24, 22, 7, (31, 36, 48, 255), (52, 60, 78, 255)),
    }
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/pokebuild/' + name + '.png')
