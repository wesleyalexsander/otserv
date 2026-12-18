# Gera os ícones de status (estados do jogador e condições do Pokémon) em data/images/game/states, no mesmo nome e
# tamanho dos antigos (18x18), então quem já usa (game_actionbar/playerstatus.lua, game_pokemon, game_healthinfo,
# game_inventory) troca sozinho:
#   quadradinho arredondado na cor do tipo e, por cima, o símbolo em pixel art com contorno escuro de 1px
#   (assets/states/<nome>.png, 16x16: os símbolos dos ícones clássicos recortados do fundo). A pomba da zona de proteção
#   é desenhada aqui (DOVE), com a mesma silhueta da clássica.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_states.py
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'states')
GLYPHS = os.path.join(os.path.dirname(__file__), 'assets', 'states')
SIZE = 18

# cor do quadradinho e paleta do símbolo (claro, médio, sombra): como na pomba, o símbolo é repintado em três tons de
# uma cor limpa que contrasta com o fundo (conforme a claridade de cada pixel do desenho clássico). Paleta None mantém
# as cores do desenho clássico (veloz, bêbado e fome ficaram bons assim)
STYLE = {
    'poisoned': ((34, 110, 52, 255), ((200, 255, 170), (110, 226, 96), (52, 160, 60))),
    'bleeding': ((120, 24, 36, 255), ((255, 190, 190), (240, 70, 80), (170, 24, 40))),
    'burning': ((120, 48, 14, 255), ((255, 240, 140), (255, 170, 40), (230, 90, 20))),
    'freezing': ((36, 98, 160, 255), ((255, 255, 255), (200, 236, 255), (130, 190, 235))),
    'electrified': ((24, 70, 120, 255), ((240, 255, 255), (120, 240, 255), (40, 180, 230))),
    'dazzled': ((90, 56, 150, 255), ((255, 246, 170), (255, 210, 60), (214, 150, 20))),
    'cursed': ((70, 36, 128, 255), ((236, 232, 250), (176, 166, 208), (112, 102, 152))),
    'drowning': ((22, 64, 140, 255), ((255, 255, 255), (170, 230, 250), (90, 180, 225))),
    'drunk': ((168, 70, 172, 255), None),
    'slowed': ((70, 82, 110, 255), ((255, 206, 200), (244, 100, 86), (176, 44, 40))),
    'haste': ((24, 160, 130, 255), None),
    'magic_shield': ((34, 52, 130, 255), ((220, 236, 255), (120, 170, 255), (60, 100, 220))),
    'strengthened': ((40, 90, 30, 255), ((210, 255, 170), (120, 230, 80), (60, 170, 40))),
    'logout_block': ((130, 34, 30, 255), ((255, 255, 255), (214, 220, 232), (160, 170, 190))),
    'hungry': ((150, 104, 52, 255), None),
}
GOLD = ((255, 246, 170), (255, 214, 60), (214, 150, 20))
OUTLINE = (12, 14, 22, 255)

# cadeado pequeno (combate e sem zona de proteção), no canto de baixo à direita: alça em arco ('o' contorno), corpo
# dourado 'y' com brilho 'h' e buraco da chave 'k'
LOCK = [
    '..oo..',
    '.o..o.',
    '.o..o.',
    'oooooo',
    'ohyyyo',
    'oyykyo',
    'oyyyyo',
    'oooooo',
]


def darker(color, k=0.55):
    return tuple(round(v * k) for v in color[:3]) + (255,)


def tile(color):
    c = Canvas(SIZE, SIZE, ss=8)
    c.frame(0.5, 0.5, SIZE - 0.5, SIZE - 0.5, 4, color, darker(color), 1.2)
    # brilho suave na metade de cima
    c.rrect(2, 1.6, SIZE - 2, 7.5, 3, (255, 255, 255, 34))
    return c


def lum(color):
    return 0.299 * color[0] + 0.587 * color[1] + 0.114 * color[2]


def is_gold(color):
    return color[0] > 200 and color[1] > 170 and color[2] < 110


def recolor(glyph, ramp):
    """Repinta o desenho em três tons (ramp: claro, médio, sombra) pela claridade de cada pixel; o contorno fica e as
    partes amarelas (o "+" do fortalecido) usam o dourado."""
    pixels = [(x, y, glyph.getpixel((x, y))) for y in range(glyph.height) for x in range(glyph.width)]
    body = [p for p in pixels if p[2][3] > 0 and p[2] != OUTLINE and not is_gold(p[2])]
    values = sorted(lum(p[2]) for p in body)
    if not values:
        return glyph
    low, high = values[len(values) // 3], values[2 * len(values) // 3]
    out = Image.new('RGBA', glyph.size, (0, 0, 0, 0))
    for x, y, color in pixels:
        if color[3] == 0:
            continue
        if color == OUTLINE:
            out.putpixel((x, y), OUTLINE)
            continue
        tones = GOLD if is_gold(color) else ramp
        value = lum(color)
        tone = tones[0] if value >= high else (tones[1] if value >= low else tones[2])
        out.putpixel((x, y), tone + (255,))
    return out


def draw_lock(image):
    colors = {'o': OUTLINE, 's': (196, 204, 220, 255), 'y': GOLD[1] + (255,), 'h': GOLD[0] + (255,),
              'k': OUTLINE}
    x0, y0 = SIZE - len(LOCK[0]) - 1, SIZE - len(LOCK) - 1
    for y, row in enumerate(LOCK):
        for x, ch in enumerate(row):
            if ch in colors:
                image.putpixel((x0 + x, y0 + y), colors[ch])


def from_glyph(name):
    color, ramp = STYLE[name]
    image = tile(color).result()
    glyph = Image.open(os.path.join(GLYPHS, name + '.png')).convert('RGBA')
    if ramp:
        glyph = recolor(glyph, ramp)
    image.alpha_composite(glyph, ((SIZE - glyph.width) // 2, (SIZE - glyph.height) // 2))
    if name == 'logout_block':
        draw_lock(image)
    return image


# pomba da zona de proteção: a mesma silhueta do ícone clássico (pomba voando na diagonal, asa erguida), em pixel art
# de 1px sobre o quadradinho azul. '#' branco, 's' cinza claro (sombra), 'o' contorno escuro
DOVE = [
    '................',
    '........oo......',
    '.......oso.oooo.',
    '......ossoo###o.',
    '...ooosso##sso..',
    '..o###oo#ssso...',
    '.o#so###sssso...',
    '.osss###ss.o....',
    '..oos####.o.....',
    '....o######o....',
    '....o#######o...',
    '.....o#######ooo',
    '......ossssss##o',
    '.......ooooosso.',
    '............ooo.',
    '................',
]


def protection_zone(background=(46, 128, 214, 255)):
    c = tile(background)
    colors = {'#': (255, 255, 255, 255), 's': (190, 206, 226, 255), 'o': (12, 40, 86, 255)}
    x0, y0 = (SIZE - len(DOVE[0])) // 2, (SIZE - len(DOVE)) // 2
    for y, row in enumerate(DOVE):
        for x, ch in enumerate(row):
            if ch in colors:
                c.rect(x0 + x, y0 + y, x0 + x + 1, y0 + y + 1, colors[ch])
    return c.result()


# ---------------------------------------------------------------- símbolos desenhados aqui (pixel art por formas)
# Cada símbolo é uma lista de camadas (máscara por pixel + cor); o contorno escuro de 1px é posto em volta de tudo e
# cada camada ganha brilho no alto à esquerda e sombra embaixo à direita, como a pomba.

def _in_polygon(x, y, points):
    inside = False
    j = len(points) - 1
    for i in range(len(points)):
        xi, yi = points[i]
        xj, yj = points[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            inside = not inside
        j = i
    return inside


def _circle(cx, cy, r):
    return lambda x, y: (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def _poly(*points):
    return lambda x, y: _in_polygon(x, y, points)


def _union(*shapes):
    return lambda x, y: any(shape(x, y) for shape in shapes)


def _drop(cx, top, bottom, r):
    """Gota: círculo embaixo e ponta em cima."""
    cy = bottom - r
    return _union(_circle(cx, cy, r), _poly((cx, top), (cx + r * 0.92, cy - r * 0.2), (cx - r * 0.92, cy - r * 0.2)))


def _shade(color, k):
    return tuple(max(0, min(255, round(v * k))) for v in color[:3]) + (255,)


def _light(color, k):
    return tuple(round(v + (255 - v) * k) for v in color[:3]) + (255,)


def symbol(layers, background, outline=OUTLINE, shading=True):
    """layers: [(máscara(x, y) no centro do pixel, cor)], a última por cima. Desenha num quadradinho 18x18."""
    image = tile(background).result()
    grid = [[None] * SIZE for _ in range(SIZE)]
    for mask, color in layers:
        cells = [(x, y) for y in range(SIZE) for x in range(SIZE) if mask(x + 0.5, y + 0.5)]
        if not cells:
            continue
        xs = [c[0] for c in cells]
        ys = [c[1] for c in cells]
        cx, cy = (min(xs) + max(xs)) / 2.0, (min(ys) + max(ys)) / 2.0
        span = max(max(xs) - min(xs), max(ys) - min(ys), 1)
        for x, y in cells:
            tone = color
            if shading:
                t = ((x - cx) + (y - cy)) / span
                if t < -0.45:
                    tone = _light(color, 0.45)
                elif t > 0.4:
                    tone = _shade(color, 0.7)
            grid[y][x] = tone
    for y in range(SIZE):
        for x in range(SIZE):
            if grid[y][x] is None and any(0 <= x + ox < SIZE and 0 <= y + oy < SIZE and grid[y + oy][x + ox] is not None
                                          for ox, oy in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1))):
                image.putpixel((x, y), outline)
    for y in range(SIZE):
        for x in range(SIZE):
            if grid[y][x] is not None:
                image.putpixel((x, y), grid[y][x])
    return image


def _segment(x0, y0, x1, y1, width):
    def mask(x, y):
        dx, dy = x1 - x0, y1 - y0
        t = max(0.0, min(1.0, ((x - x0) * dx + (y - y0) * dy) / float(dx * dx + dy * dy)))
        px, py = x0 + t * dx, y0 + t * dy
        return (x - px) ** 2 + (y - py) ** 2 <= (width / 2.0) ** 2
    return mask


def pixels(grid, palette, background, outline=True):
    """Pixel art à mão: grid de até 12x12 (letras da palette, '.' vazio), centralizado no quadradinho; o contorno escuro
    de 1px é posto em volta (8 vizinhos) de tudo que foi desenhado, como a pomba."""
    image = tile(background).result()
    width = max(len(row) for row in grid)
    ox, oy = (SIZE - width) // 2, (SIZE - len(grid)) // 2
    cells = {}
    for y, row in enumerate(grid):
        for x, ch in enumerate(row):
            if ch in palette:
                cells[(ox + x, oy + y)] = palette[ch]
    for y in range(SIZE):
        for x in range(SIZE):
            if outline and (x, y) not in cells and any((x + dx, y + dy) in cells for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
                image.putpixel((x, y), OUTLINE)
    for (x, y), color in cells.items():
        image.putpixel((x, y), tuple(color[:3]) + (255,))
    return image


def icon_logout_block():
    # em combate: duas espadas cruzadas ('w' fio da lâmina, 'b' lâmina, 'g' guarda dourada, 'c' cabo, 'p' pomo)
    size = 12
    grid = [['.'] * size for _ in range(size)]

    def put(x, y, ch):
        if 0 <= x < size and 0 <= y < size:
            grid[y][x] = ch

    for mirror in (True, False):
        def at(x, y, ch):
            put(size - 1 - x if mirror else x, y, ch)
        for i in range(0, 7):
            at(i, i, 'w')
            at(i + 1, i, 'b')
        for g in range(-2, 3):
            at(8 + g, 7 - g, 'g')
        at(8, 8, 'c')
        at(9, 9, 'c')
        at(10, 10, 'p')
    palette = {'w': (246, 248, 252), 'b': (168, 178, 198), 'g': (240, 186, 52), 'c': (126, 76, 38), 'p': (255, 222, 96)}
    return pixels([''.join(row) for row in grid], palette, (150, 36, 36, 255))


def _disc(grid, cx, cy, r, ch, light, dark):
    """Bola no grid: 'ch' no meio, 'light' no alto à esquerda e 'dark' embaixo à direita."""
    for y in range(len(grid)):
        for x in range(len(grid[0])):
            dx, dy = x + 0.5 - cx, y + 0.5 - cy
            if math.hypot(dx, dy) <= r:
                grid[y][x] = light if dx + dy < -r * 0.6 else (dark if dx + dy > r * 0.7 else ch)


def icon_poisoned():
    # envenenado: três bolhas de veneno ('v' verde, 'V' claro, 'D' escuro, 'W' brilho)
    grid = [['.'] * 12 for _ in range(12)]
    _disc(grid, 4.5, 7.5, 3.6, 'v', 'V', 'D')
    _disc(grid, 9.2, 3.6, 2.4, 'v', 'V', 'D')
    _disc(grid, 9.6, 9.6, 1.7, 'v', 'V', 'D')
    grid[5][3] = 'W'
    grid[2][8] = 'W'
    palette = {'v': (110, 220, 60), 'V': (190, 255, 130), 'D': (50, 140, 40), 'W': (240, 255, 230)}
    return pixels([''.join(row) for row in grid], palette, (86, 40, 120, 255))


def icon_bleeding():
    # sangrando: três cortes na diagonal (sobem 1px a cada 2 colunas; no meio 2px, em cima 'h' claro e embaixo 'd'
    # sombra, pontas 'r') com sangue descendo na vertical em gotas ('r' escorrido, gota 2x2 em 'r'/'d')
    grid = [
        '..........r...',
        '........hr....',
        '......hhd....r',
        '....hhdd...hh.',
        '..hhdd.r.rhdd.',
        'rrdd...r..d...',
        '..r....rd...rr',
        '..r....dd.hh..',
        '..rd....hhdd..',
        '..dd..hhdd....',
        '....hhddr.....',
        '..hhdd..r.....',
        'rrdd....rd....',
        '........dd....',
    ]
    palette = {'h': (255, 116, 150), 'r': (236, 34, 92), 'd': (176, 18, 66)}
    return pixels(grid, palette, (52, 18, 34, 255))

def icon_burning():
    # queimando: chama em camadas (de fora para dentro: vermelho, laranja, amarelo e miolo quase branco), montada pelas
    # bordas de cada linha para a silhueta sair limpa
    outer = [(6, 6), (5, 6), (5, 7), (4, 7), (3, 8), (2, 9), (1, 10), (1, 10), (1, 10), (1, 10), (2, 9), (3, 8)]
    tongues = {2: [(2, 2), (9, 9)], 3: [(1, 2), (9, 10)], 4: [(1, 2), (10, 10)]}
    middle = {5: (5, 6), 6: (4, 7), 7: (3, 8), 8: (3, 8), 9: (2, 9), 10: (3, 8), 11: (4, 7)}
    inner = {7: (5, 6), 8: (4, 7), 9: (4, 7), 10: (4, 7)}
    core = {9: (5, 6), 10: (5, 6)}
    grid = [['.'] * 12 for _ in range(12)]
    for y, (left, right) in enumerate(outer):
        for x in range(left, right + 1):
            grid[y][x] = 'r'
    for y, spans in tongues.items():
        for left, right in spans:
            for x in range(left, right + 1):
                grid[y][x] = 'r'
    for layer, ch in ((middle, 'a'), (inner, 'y'), (core, 'w')):
        for y, (left, right) in layer.items():
            for x in range(left, right + 1):
                grid[y][x] = ch
    palette = {'r': (220, 44, 26), 'a': (252, 132, 30), 'y': (255, 214, 60), 'w': (255, 250, 214)}
    return pixels([''.join(row) for row in grid], palette, (96, 30, 12, 255))


def icon_electrified():
    # eletrificado: um raio grande e um pequeno ('w' reflexo, 'h' amarelo claro, 'y' amarelo, 'd' sombra)
    grid = [
        '....wwh.....',
        '...whhd.....',
        '..whhd...wh.',
        '.whhyyd.whd.',
        '.wwhhyd.whhd',
        '...hhd...hd.',
        '..hyd...hd..',
        '..yd...hd...',
        '.yd....d....',
        '.d..........',
    ]
    palette = {'w': (255, 255, 236), 'h': (255, 240, 120), 'y': (255, 206, 32), 'd': (206, 128, 12)}
    return pixels(grid, palette, (26, 58, 120, 255))


def icon_strengthened():
    # fortalecido: espada para cima ('w' fio, 'b' lâmina, 'g'/'G' guarda, 'c' cabo, 'p' pomo) e seta de aumento ('a')
    grid = [
        '...w........',
        '..wwb.......',
        '..wbb....a..',
        '..wbb...aaa.',
        '..wbb..aaaaa',
        '..wbb....a..',
        '..wbb....a..',
        '..wbb.......',
        'ggggggg.....',
        'GGGGGGG.....',
        '..ccc.......',
        '..ppp.......',
    ]
    palette = {'w': (246, 248, 252), 'b': (168, 178, 198), 'g': (255, 214, 80), 'G': (214, 150, 30),
               'c': (126, 76, 38), 'p': (255, 222, 96), 'a': (120, 240, 90)}
    return pixels(grid, palette, (150, 70, 20, 255))


def icon_forest_awakening():
    # Despertar da Floresta (provisório, até o desenho definitivo): uma folha verde inclinada com a nervura do meio
    # ('h' claro, 'g' verde, 'd' sombra, 'v' nervura) e o cabinho, sobre o quadradinho verde-musgo
    grid = [
        '.........ggg',
        '.......hhggd',
        '.....hhhgvgd',
        '....hhhgvggd',
        '...hhhgvgggd',
        '..hhggvgggd.',
        '..hgvvggggd.',
        '.hgvgggggd..',
        '.hvggggdd...',
        '.vgdddd.....',
        'v...........',
    ]
    palette = {'h': (150, 226, 120), 'g': (80, 180, 78), 'd': (40, 116, 52), 'v': (196, 246, 170)}
    return pixels(grid, palette, (28, 64, 40, 255))


CUSTOM = {
    'logout_block': icon_logout_block,
    'poisoned': icon_poisoned,
    'bleeding': icon_bleeding,
    'burning': icon_burning,
    'electrified': icon_electrified,
    'strengthened': icon_strengthened,
    'forest_awakening': icon_forest_awakening,
}



if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for name in list(STYLE) + [n for n in CUSTOM if n not in STYLE]:
        (CUSTOM[name]() if name in CUSTOM else from_glyph(name)).save(os.path.join(OUT, name + '.png'))
        print('gerado', name)
    protection_zone().save(os.path.join(OUT, 'protection_zone.png'))
    # sem zona de proteção: a mesma pomba sobre laranja, com o cadeado
    block = protection_zone((176, 72, 28, 255))
    draw_lock(block)
    block.save(os.path.join(OUT, 'protection_zone_block.png'))
    print('gerado protection_zone e protection_zone_block')
