# Gera as imagens do mapa grande (modules/game_minimap, Ctrl+M) em data/images/game/minimap:
#   pokemon_dot.png      marca de um Pokémon selvagem no mapa (9x9): bolinha vermelha com borda branca
#   icon_floor_up.png / icon_floor_down.png / icon_pokemon.png / icon_close.png  ícones brancos 14px dos botões
#                        (subir andar, descer andar, mostrar Pokémon, fechar)
#   btn.png / btn_hover.png / btn_down.png  botão 20x20 por cima do minimapa da miniwindow (zoom e andar),
#                        com o miolo um pouco translúcido para não tapar o mapa
#   icon_zoom_in_s.png / icon_zoom_out_s.png / icon_up_s.png / icon_down_s.png / icon_center_s.png
#                        ícones brancos 12px desses botões (mais, menos, subir, descer, centralizar)
#   icon_expand_s.png    ícone branco 12px do botão que abre o mapa grande (canto de cima do minimapa)
#   coords.png           fundo translúcido da caixinha das coordenadas X, Y e Z por cima do minimapa
#                        (20px de altura, estica na horizontal)
# Os botões do mapa grande usam o tool.png do Poke Inventário (generate_pokeinventory.py) e o painel o bar.png
# do Domador.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_minimap.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'minimap')


def pokemon_dot():
    c = Canvas(9, 9, ss=8)
    c.circle(4.5, 4.5, 4.3, WHITE)
    c.circle(4.5, 4.5, 3.1, (226, 54, 54, 255))
    return c.result()


def icon_floor_up():
    c = Canvas(14, 14, ss=8)
    c.poly([(7, 2), (12.4, 8.2), (1.6, 8.2)], WHITE)
    c.rect(5.6, 8, 8.4, 12.4, WHITE)
    return c.result()


def icon_floor_down():
    c = Canvas(14, 14, ss=8)
    c.poly([(7, 12), (12.4, 5.8), (1.6, 5.8)], WHITE)
    c.rect(5.6, 1.6, 8.4, 6, WHITE)
    return c.result()


def icon_pokemon():
    # pokébola: anel, faixa no meio e o botão
    c = Canvas(14, 14, ss=8)
    c.ring(7, 7, 5.4, 1.4, WHITE)
    c.rect(1.4, 6.3, 12.6, 7.7, WHITE)
    c.circle(7, 7, 2.2, WHITE)
    return c.result()


def icon_close():
    c = Canvas(14, 14, ss=8)
    c.line([(3, 3), (11, 11)], 1.8, WHITE)
    c.line([(11, 3), (3, 11)], 1.8, WHITE)
    return c.result()


def btn(fill, edge):
    c = Canvas(20, 20, ss=8)
    c.frame(0, 0, 20, 20, 5, fill, edge, 1)
    return c.result()


def icon_zoom_in_s():
    c = Canvas(12, 12, ss=8)
    c.line([(2.5, 6), (9.5, 6)], 1.6, WHITE)
    c.line([(6, 2.5), (6, 9.5)], 1.6, WHITE)
    return c.result()


def icon_zoom_out_s():
    c = Canvas(12, 12, ss=8)
    c.line([(2.5, 6), (9.5, 6)], 1.6, WHITE)
    return c.result()


def icon_up_s():
    c = Canvas(12, 12, ss=8)
    c.poly([(6, 2.2), (10.2, 7.4), (1.8, 7.4)], WHITE)
    c.rect(4.9, 7, 7.1, 10.2, WHITE)
    return c.result()


def icon_down_s():
    c = Canvas(12, 12, ss=8)
    c.poly([(6, 9.8), (10.2, 4.6), (1.8, 4.6)], WHITE)
    c.rect(4.9, 1.8, 7.1, 5, WHITE)
    return c.result()


def icon_center_s():
    # mira: anel, ponto no meio e quatro tracinhos
    c = Canvas(12, 12, ss=8)
    c.ring(6, 6, 3.4, 1.3, WHITE)
    c.circle(6, 6, 1.1, WHITE)
    for a, b in (((6, 0.6), (6, 2.4)), ((6, 9.6), (6, 11.4)), ((0.6, 6), (2.4, 6)), ((9.6, 6), (11.4, 6))):
        c.line([a, b], 1.3, WHITE, caps=False)
    return c.result()


def icon_expand_s():
    # quatro cantos apontando para fora (tela cheia)
    c = Canvas(12, 12, ss=8)
    w = 1.5
    c.line([(1.8, 4.6), (1.8, 1.8), (4.6, 1.8)], w, WHITE)
    c.line([(7.4, 1.8), (10.2, 1.8), (10.2, 4.6)], w, WHITE)
    c.line([(10.2, 7.4), (10.2, 10.2), (7.4, 10.2)], w, WHITE)
    c.line([(4.6, 10.2), (1.8, 10.2), (1.8, 7.4)], w, WHITE)
    return c.result()


def coords():
    c = Canvas(24, 20, ss=8)
    c.frame(0, 0, 24, 20, 5, (24, 28, 36, 215), (58, 66, 82, 255), 1)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    out = {
        'pokemon_dot': pokemon_dot(),
        'icon_floor_up': icon_floor_up(),
        'icon_floor_down': icon_floor_down(),
        'icon_pokemon': icon_pokemon(),
        'icon_close': icon_close(),
        'btn': btn((24, 28, 36, 215), (58, 66, 82, 255)),
        'btn_hover': btn((40, 46, 58, 235), (86, 98, 124, 255)),
        'btn_down': btn((18, 21, 28, 235), (58, 66, 82, 255)),
        'icon_zoom_in_s': icon_zoom_in_s(),
        'icon_zoom_out_s': icon_zoom_out_s(),
        'icon_up_s': icon_up_s(),
        'icon_down_s': icon_down_s(),
        'icon_center_s': icon_center_s(),
        'icon_expand_s': icon_expand_s(),
        'coords': coords(),
    }
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/minimap/' + name + '.png')
