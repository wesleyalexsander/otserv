# Gera as imagens do mapa grande (modules/game_minimap, Ctrl+M) em data/images/game/minimap:
#   pokemon_dot.png      marca de um Pokémon selvagem no mapa (9x9): bolinha vermelha com borda branca
#   icon_floor_up.png / icon_floor_down.png / icon_pokemon.png / icon_close.png  ícones brancos 14px dos botões
#                        (subir andar, descer andar, mostrar Pokémon, fechar)
# Os botões usam o tool.png do Poke Inventário (generate_pokeinventory.py) e o painel o bar.png do Domador.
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


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    out = {
        'pokemon_dot': pokemon_dot(),
        'icon_floor_up': icon_floor_up(),
        'icon_floor_down': icon_floor_down(),
        'icon_pokemon': icon_pokemon(),
        'icon_close': icon_close(),
    }
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/minimap/' + name + '.png')
