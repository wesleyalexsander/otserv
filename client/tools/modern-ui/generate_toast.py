# Gera as imagens dos avisos no canto da tela (modules/game_toast) em data/images/game/toast:
#   toast.png            fundo do aviso (estica com image-border 10): escuro, um pouco translúcido, borda fina
#   timer.png            barra de 5px colada no pé do aviso, de uma ponta à outra, que encolhe até ele sumir: são as
#                        5 linhas de baixo do toast.png (mesmos cantos arredondados), em azul (image-border 8 dos lados).
#                        O client recorta a ponta direita reta enquanto ela encolhe (widget com clipping)
#   timer_track.png      o mesmo formato bem apagado, atrás da barra (o tempo que já passou)
#   icon_battlepass.png  "BATTLE" e "PASS" em letras de blocos douradas com relevo (block_text_icon)
#   icon_levelup.png     "LEVEL" e "UP!" em letras de blocos claras com relevo: subir de nível do personagem
#   icon_pvp.png         caveira em blocos (cor de osso, lateral vermelha): um jogador matou outro (pvp_killfeed.lua)
#                        Os três têm ICON_SIZE (44x44), sem fundo, inclinados em perspectiva: a base sobe
#                        para a direita e as hastes ficam em pé
#   icon_info.png        círculo azul em blocos com o "i" vazado, para avisos sem ícone próprio
#   icon_capture.png     esfera em blocos (vermelha em cima, faixa escura, branca embaixo): Pokémon capturado
#   icon_success.png     círculo verde com o "✓" vazado (avisos de sucesso)
#   icon_warning.png     triângulo amarelo com o "!" vazado (avisos de atenção)
#   icon_error.png       círculo vermelho com o "X" vazado (avisos de erro)
#                        Todos têm ICON_SIZE (44x44), sem fundo e com relevo; a caveira e o "i" ficam retos
#
# Uso (na raiz do client):  python tools/modern-ui/generate_toast.py
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'toast')


TOAST_RADIUS = 8
TIMER = (90, 140, 235, 255)
TIMER_TRACK = (90, 140, 235, 40)
TIMER_HEIGHT = 5


def toast():
    c = Canvas(32, 32, ss=8)
    c.frame(0, 0, 32, 32, TOAST_RADIUS, (19, 22, 28, 235), (58, 66, 82, 255), 1)
    return c.result()


def timer(color):
    c = Canvas(32, 32, ss=8)
    c.rrect(0, 0, 32, 32, TOAST_RADIUS, color)
    return c.result().crop((0, 32 - TIMER_HEIGHT, 32, 32))


# letras em blocos (3x5) dos ícones de texto; "1" é bloco cheio
PIXEL_GLYPHS = {
    'A': ['111', '101', '111', '101', '101'],
    'B': ['110', '101', '110', '101', '110'],
    'E': ['111', '100', '110', '100', '111'],
    'K': ['101', '101', '110', '101', '101'],
    'L': ['100', '100', '100', '100', '111'],
    'O': ['111', '101', '101', '101', '111'],
    'P': ['111', '101', '111', '100', '100'],
    'S': ['111', '100', '111', '001', '111'],
    'T': ['111', '010', '010', '010', '010'],
    'U': ['101', '101', '101', '101', '111'],
    'V': ['10001', '10001', '10001', '01010', '00100'],
    '!': ['1', '1', '1', '0', '1'],
}
BLOCK_SLOPE = 0.36   # quanto a linha de base sobe para a direita (tan ~20 graus); as hastes continuam em pé
BLOCK_SHADOW = (0, 0, 0, 90)
BLOCK_MAX = 2.1      # tamanho máximo do bloco em px: palavras curtas ficam na mesma escala de LEVEL UP!
ICON_SIZE = 44       # área do ícone no toast.otui (iconArea)
ART_SIZE = 26        # lado maior dos desenhos (caveira, info, success...) em px: mesmo peso visual do texto
FACE_LIGHT = 0.45    # quanto a face clareia no topo (degradê de cima para baixo em cada ícone)


def render_blocks(blocks, grid_w, grid_h, face, side, max_block, slope=BLOCK_SLOPE, size=ICON_SIZE, ss=8, face_light=None):
    """Desenha blocos (coordenadas de grade) com relevo e, com slope, inclinados em perspectiva: cada bloco é um
    paralelogramo (x igual, y sobe com x) e o relevo é a cópia escura deslocada para baixo/direita."""
    depth = 0.55  # relevo, em blocos
    # tamanho do bloco para caber no ícone com folga (largura e altura já com a inclinação)
    b = min(max_block, (size - 3) / (grid_w + depth), (size - 3) / (grid_h + depth + grid_w * slope))
    total_w = (grid_w + depth) * b
    total_h = (grid_h + depth + grid_w * slope) * b
    x0 = (size - total_w) / 2
    y0 = (size - total_h) / 2 + grid_w * slope * b

    def quad(gx, gy, dx=0.0, dy=0.0):
        pts = []
        for px, py in ((gx, gy), (gx + 1, gy), (gx + 1, gy + 1), (gx, gy + 1)):
            x = x0 + (px + dx) * b
            y = y0 + (py + dy) * b - (px + dx) * b * slope
            pts.append((x, y))
        return pts

    # cada bloco pode trazer as próprias cores: (gx, gy) ou (gx, gy, face, side)
    blocks = [b4 if len(b4) == 4 else (b4[0], b4[1], face, side) for b4 in blocks]

    amount = FACE_LIGHT if face_light is None else face_light

    def lit(color, gy):
        light = tuple(round(v + (255 - v) * amount) for v in color[:3])
        t = gy / max(1, grid_h - 1)
        return tuple(round(light[i] + (color[i] - light[i]) * t) for i in range(3)) + (255,)

    c = Canvas(size, size, ss=ss)
    for gx, gy, _, _ in blocks:
        c.poly(quad(gx, gy, depth + 0.35, depth + 0.6), BLOCK_SHADOW)
    steps = 6
    for k in range(steps, 0, -1):
        t = depth * k / steps
        for gx, gy, _, block_side in blocks:
            c.poly(quad(gx, gy, t * 0.6, t), block_side)
    for gx, gy, block_face, _ in blocks:
        c.poly(quad(gx, gy), lit(block_face, gy))
    return c.result()


def block_text_icon(lines, face, side):
    """Texto em letras de blocos (PIXEL_GLYPHS), linhas centralizadas umas sob as outras."""

    def cells(text):
        out, x = [], 0
        for ch in text:
            glyph = PIXEL_GLYPHS[ch]
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == '1':
                        out.append((x + gx, gy))
            x += len(glyph[0]) + 1
        return out, x - 1

    line_step = 6.4
    widths = [cells(t)[1] for t in lines]
    grid_w = max(widths)
    blocks = []
    for li, text in enumerate(lines):
        cs, w = cells(text)
        ox = (grid_w - w) / 2
        for cx, cy in cs:
            blocks.append((cx + ox, cy + li * line_step))
    return render_blocks(blocks, grid_w, 5 + line_step * (len(lines) - 1), face, side, BLOCK_MAX)


def block_art_icon(rows, face, side, palette=None, face_light=None):
    """Desenho em blocos (cada linha uma string; "1" é bloco na cor face/side e, com palette, cada letra é um bloco
    com as cores dela): mesmo relevo das letras, reto (a inclinação só combina com texto)."""
    palette = palette or {}
    blocks = []
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch == '1':
                blocks.append((x, y))
            elif ch in palette:
                blocks.append((x, y) + palette[ch])
    grid = max(max(len(r) for r in rows), len(rows))
    return render_blocks(blocks, max(len(r) for r in rows), len(rows), face, side, ART_SIZE / grid, slope=0,
                         face_light=face_light)


SKULL = [
    '001111100',
    '011111110',
    '111111111',
    '100111001',
    '100111001',
    '111111111',
    '111101111',
    '011111110',
    '001010100',
    '001111100',
]

def carved(w, h, inside, strokes, width=1.9):
    """Forma de w x h blocos (inside(x, y) diz se o bloco é da forma) com traços vazados: strokes são polilinhas em
    coordenadas de grade (centro dos blocos) e some todo bloco a menos de width/2 de algum segmento, então as
    diagonais ficam com 2 blocos de largura em vez de pontilhadas."""

    def near(x, y):
        for line in strokes:
            for (ax, ay), (bx, by) in zip(line, line[1:]):
                dx, dy = bx - ax, by - ay
                length = dx * dx + dy * dy
                t = 0.0 if length == 0 else max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / length))
                if (x - ax - t * dx) ** 2 + (y - ay - t * dy) ** 2 <= (width / 2) ** 2:
                    return True
        return False

    return [''.join('1' if inside(x, y) and not near(x, y) else '0' for x in range(w)) for y in range(h)]


def circle_shape(n=12):
    c = (n - 1) / 2
    return lambda x, y: (x - c) ** 2 + (y - c) ** 2 <= (c + 0.45) ** 2


def triangle_shape(w=12, h=11):
    c = (w - 1) / 2
    return lambda x, y: abs(x - c) <= 0.55 + y * (c + 0.25) / (h - 1)


# todos na mesma grade de 12 (centro em 5.5), com traços de 2 blocos
INFO = carved(12, 12, circle_shape(), [[(5.5, 2.8), (5.5, 2.8)], [(5.5, 5), (5.5, 8.7)]])
SUCCESS = carved(12, 12, circle_shape(), [[(2.6, 6), (4.8, 8.2), (8.9, 3.6)]])
ERROR = carved(12, 12, circle_shape(), [[(3.4, 3.4), (7.6, 7.6)], [(7.6, 3.4), (3.4, 7.6)]])
WARNING = carved(12, 11, triangle_shape(), [[(5.5, 3.3), (5.5, 5.8)], [(5.5, 8.5), (5.5, 8.5)]])


# esfera: metade de cima vermelha, faixa escura com o botão branco no meio, metade de baixo branca
BALL = [
    '....rrrr....',
    '..rhhrrrrr..',
    '.rhhrrrrrrr.',
    '.rrrrrrrrrr.',
    'rrrrrkkrrrrr',
    'kkkkkbbkkkkk',
    'kkkkkbbkkkkk',
    'wwwwwkkwwwww',
    '.wwwwwwwwww.',
    '.wwwwwwwwww.',
    '..wwwwwwww..',
    '....wwww....',
]
# cores vivas de Poké Ball: vermelho com brilho (h), faixa quase preta, branco de verdade e o botão bem branco
BALL_COLORS = {
    'r': ((232, 20, 28, 255), (120, 0, 8, 255)),
    'h': ((255, 96, 96, 255), (160, 10, 18, 255)),
    'w': ((252, 252, 255, 255), (150, 158, 178, 255)),
    'k': ((16, 16, 20, 255), (0, 0, 0, 255)),
    'b': ((255, 255, 255, 255), (170, 176, 196, 255)),
}


def icon_levelup():
    return block_text_icon(['LEVEL', 'UP!'], (206, 220, 255, 255), (84, 104, 206, 255))


def icon_battlepass():
    return block_text_icon(['BATTLE', 'PASS'], (255, 192, 0, 255), (196, 100, 0, 255))


def icon_pvp():
    # caveira cor de osso com a lateral vermelha
    return block_art_icon(SKULL, (236, 226, 206, 255), (226, 34, 48, 255))


def icon_info():
    # círculo azul com o "i" vazado
    return block_art_icon(INFO, (40, 140, 255, 255), (16, 64, 176, 255))


def icon_capture():
    # luz fraca: a luz padrão das faces (FACE_LIGHT) mistura branco e deixava o vermelho de cima rosado
    return block_art_icon(BALL, None, None, BALL_COLORS, face_light=0.12)


def icon_success():
    # círculo verde com o "✓" vazado
    return block_art_icon(SUCCESS, (22, 204, 104, 255), (6, 116, 56, 255))


def icon_warning():
    # triângulo amarelo com o "!" vazado
    return block_art_icon(WARNING, (255, 186, 0, 255), (200, 96, 0, 255))


def icon_error():
    # círculo vermelho com o "X" vazado
    return block_art_icon(ERROR, (255, 56, 64, 255), (158, 14, 30, 255))


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    out = {
        'toast': toast(),
        'timer': timer(TIMER),
        'timer_track': timer(TIMER_TRACK),
        'icon_battlepass': icon_battlepass(),
        'icon_levelup': icon_levelup(),
        'icon_pvp': icon_pvp(),
        'icon_info': icon_info(),
        'icon_success': icon_success(),
        'icon_capture': icon_capture(),
        'icon_warning': icon_warning(),
        'icon_error': icon_error(),
    }
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/toast/' + name + '.png')
