# Gera os ícones de summon que aparecem ao lado da barra de vida da criatura (data/images/game/creaturetype, 11x11,
# usados por gamelib/creature.lua getTypeImagePath): uma pokébola em pixel art com contorno escuro.
#   summon_own.png     o seu Pokémon (pokébola vermelha)
#   summon_other.png   o Pokémon de outro jogador (pokébola azul)
#
# Uso (na raiz do client):  python tools/modern-ui/generate_creaturetype.py
import os

from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'creaturetype')
SIZE = 11
OUTLINE = (12, 14, 22, 255)
WHITE = (244, 246, 250, 255)
WHITE_SHADE = (190, 196, 210, 255)
WHITE_DEEP = (150, 156, 172, 255)


def pokeball(top, top_light, top_shade):
    """Pokébola 11x11 em pixel art: círculo com contorno de 1px, faixa escura no meio, botão redondo branco com anel
    escuro, brilho no alto à esquerda e sombra embaixo à direita."""
    image = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    c = (SIZE - 1) / 2.0
    radius = SIZE / 2.0 + 0.1

    def inside(x, y):
        return (x - c) ** 2 + (y - c) ** 2 <= radius ** 2

    for y in range(SIZE):
        for x in range(SIZE):
            if not inside(x, y):
                continue
            dx, dy = x - c, y - c
            edge = not all(inside(x + ox, y + oy) for ox, oy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            ring = max(abs(dx), abs(dy))
            if edge:
                color = OUTLINE
            elif ring == 0:
                color = WHITE
            elif ring <= 1:
                # anel escuro do botão
                color = OUTLINE
            elif y == int(c):
                color = OUTLINE
            elif y < c:
                if dx + dy <= -6:
                    color = top_light
                elif dx >= 3 or (dx + dy >= -1 and dy >= -2):
                    color = top_shade
                else:
                    color = top
            else:
                if dx + dy >= 6:
                    color = WHITE_DEEP
                elif dx >= 3 or dy >= 3:
                    color = WHITE_SHADE
                else:
                    color = WHITE
            image.putpixel((x, y), color)
    # brilho: dois pixels claros no alto à esquerda
    for x, y in ((2, 3), (3, 2)):
        image.putpixel((x, y), (255, 255, 255, 255))
    return image


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    pokeball((226, 46, 52, 255), (255, 132, 128, 255), (166, 24, 34, 255)).save(os.path.join(OUT, 'summon_own.png'))
    pokeball((52, 120, 230, 255), (132, 190, 255, 255), (26, 74, 170, 255)).save(os.path.join(OUT, 'summon_other.png'))
    print('gerado summon_own e summon_other')
