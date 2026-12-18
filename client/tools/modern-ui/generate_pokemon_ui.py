# Gera as imagens da barra de golpes do Domador (modules/game_pokemon) em data/images/game/pokemon:
#   bar.png                    fundo da barra (40x40, image-border 12): escuro translúcido com borda e brilho em cima
#   move.png / move_hover.png / move_down.png  slot de golpe redondo (28x28; só os golpes que a criatura tem)
#   passive.png                slot redondo (28x28) das passivas (golpes que disparam sozinhos), anel dourado
#   level.png                  selo do nível no canto do retrato (26x14, image-border 7)
#   spells_round.png           a folha de ícones de magia (data/images/game/spells/defaultspells.png, 12 por linha de
#                              32x32) com cada ícone recortado em círculo: mesmo image-clip da folha original
#   type_ring.png              anel branco (28x28) em volta do ícone (tingido de cinza neutro)
#   card.png                   fundo do cartão do golpe que aparece no hover (24x24, image-border 8)
#   spells_round_small.png / cooldown_small.png  as mesmas em 24px (ícone da barra), reduzidas aqui
#   cooldown.png               recarga redonda: COOLDOWN_FRAMES quadros de 32x32 (COOLDOWN_COLUMNS por linha) de uma
#                              pizza escura que some no sentido horário a partir do topo (quadro 0 = cheia)
#   portrait.png               fundo do retrato (46x46): degradê azul escuro com borda
#   icon_hold.png / icon_auto.png / icon_recall.png / icon_rotate.png / icon_mega.png / icon_target.png  ícones
#                              brancos 14px dos botões (parado, automático, recolher, girar a barra, Mega Evolução
#                              automática, alvo automático)
# Os botões pequenos usam o tool.png do Poke Inventário (generate_pokeinventory.py).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_pokemon_ui.py
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE, CLEAR, rgba  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'pokemon')

EDGE = (60, 70, 92, 255)


def bar():
    c = Canvas(40, 40, ss=8)
    c.frame(0, 0, 40, 40, 12, (14, 17, 24, 228), EDGE, 1)
    c.rect(12, 1, 28, 2, rgba(WHITE, 20))
    return c.result()


def move(fill, edge, s=28):
    c = Canvas(s, s, ss=8)
    c.circle(s / 2, s / 2, s / 2, fill=edge)
    c.circle(s / 2, s / 2, s / 2 - 1.2, fill=fill)
    return c.result()


ICON = 32
ICON_RADIUS = 15.5


def circle_mask(size, radius):
    c = Canvas(size, size, ss=8)
    c.circle(size / 2, size / 2, radius, fill=WHITE)
    return c.result().getchannel('A')


SMALL = 24  # ícone dos golpes na barra (a folha de 32 reduzida aqui, com LANCZOS, e não no client)


def spells_round_small():
    sheet = spells_round()
    cols, rows = sheet.width // ICON, sheet.height // ICON
    big = Image.open(os.path.join(ROOT, 'data', 'images', 'game', 'spells', 'defaultspells.png')).convert('RGBA')
    out = Image.new('RGBA', (cols * SMALL, rows * SMALL), CLEAR)
    mask = circle_mask(SMALL, SMALL / 2 - 0.3)
    from PIL import ImageChops
    for r in range(rows):
        for c in range(cols):
            cell = big.crop((c * ICON, r * ICON, (c + 1) * ICON, (r + 1) * ICON)).resize((SMALL, SMALL), Image.LANCZOS)
            cell.putalpha(ImageChops.multiply(cell.getchannel('A'), mask))
            out.paste(cell, (c * SMALL, r * SMALL))
    return out


def spells_round():
    sheet = Image.open(os.path.join(ROOT, 'data', 'images', 'game', 'spells', 'defaultspells.png')).convert('RGBA')
    mask = circle_mask(ICON, ICON_RADIUS)
    out = Image.new('RGBA', sheet.size, CLEAR)
    from PIL import ImageChops
    for y in range(0, sheet.height, ICON):
        for x in range(0, sheet.width, ICON):
            cell = sheet.crop((x, y, x + ICON, y + ICON))
            cell.putalpha(ImageChops.multiply(cell.getchannel('A'), mask))
            out.paste(cell, (x, y))
    return out


def level_badge():
    # selo do nível no canto do retrato (26x14, image-border 7: estica com o número)
    c = Canvas(26, 14, ss=8)
    c.frame(0, 0, 26, 14, 7, (12, 14, 20, 240), (96, 116, 160, 255), 1)
    return c.result()


def type_ring():
    # anel branco em volta do ícone; a cor do tipo do golpe vem do image-color
    s = 28
    c = Canvas(s, s, ss=8)
    c.ring(s / 2, s / 2, s / 2 - 1.0, 2.0, WHITE)
    return c.result()


def card():
    # fundo do cartão do golpe (hover): escuro, borda neutra (image-border 8)
    c = Canvas(24, 24, ss=8)
    c.frame(0, 0, 24, 24, 8, (14, 17, 24, 245), EDGE, 1)
    return c.result()


COOLDOWN_FRAMES = 40
COOLDOWN_COLUMNS = 8


def cooldown(size=ICON):
    rows = (COOLDOWN_FRAMES + COOLDOWN_COLUMNS - 1) // COOLDOWN_COLUMNS
    out = Image.new('RGBA', (COOLDOWN_COLUMNS * size, rows * size), CLEAR)
    ss = 8
    radius = size / 2 - 0.5
    for i in range(COOLDOWN_FRAMES):
        left = 1 - i / COOLDOWN_FRAMES  # parte que ainda falta
        big = Image.new('RGBA', (size * ss, size * ss), CLEAR)
        from PIL import ImageDraw
        d = ImageDraw.Draw(big)
        r = radius * ss
        box = [size * ss / 2 - r, size * ss / 2 - r, size * ss / 2 + r, size * ss / 2 + r]
        start = -90 + (1 - left) * 360
        if left >= 0.999:
            d.ellipse(box, fill=(0, 0, 0, 175))
        else:
            d.pieslice(box, start, 270, fill=(0, 0, 0, 175))
        frame = big.resize((size, size), Image.LANCZOS)
        out.paste(frame, ((i % COOLDOWN_COLUMNS) * size, (i // COOLDOWN_COLUMNS) * size))
    return out


def portrait():
    s = 46
    img = Image.new('RGBA', (s, s), CLEAR)
    for y in range(s):
        t = y / (s - 1)
        col = tuple(round(a + (b - a) * t) for a, b in zip((40, 54, 88, 255), (22, 26, 38, 255)))
        for x in range(s):
            img.putpixel((x, y), col)
    m = Canvas(s, s, ss=8)
    m.rrect(0, 0, s, s, 9, WHITE)
    img.putalpha(m.result().getchannel('A'))
    c = Canvas(s, s, ss=8)
    c.frame(0, 0, s, s, 9, CLEAR, (96, 116, 160, 255), 1)
    img.alpha_composite(c.result())
    return img


def icon_hold():
    c = Canvas(14, 14, ss=8)
    c.rrect(3.4, 2.4, 6.0, 11.6, 1, WHITE)
    c.rrect(8.0, 2.4, 10.6, 11.6, 1, WHITE)
    return c.result()


def icon_auto():
    c = Canvas(14, 14, ss=8)
    c.poly([(2.2, 12.2), (6.0, 1.8), (8.0, 1.8), (11.8, 12.2), (9.6, 12.2), (8.7, 9.6), (5.3, 9.6), (4.4, 12.2)], WHITE)
    c.erase(lambda m: m.poly([(5.9, 7.8), (8.1, 7.8), (7.0, 4.6)], WHITE))
    return c.result()


def icon_rotate():
    # girar a barra (horizontal <-> vertical): uma seta para a direita e outra para baixo saindo do mesmo canto
    c = Canvas(14, 14, ss=8)
    c.line([(2.4, 3.2), (11.0, 3.2)], 1.6, WHITE)
    c.poly([(12.6, 3.2), (9.4, 0.8), (9.4, 5.6)], WHITE)
    c.line([(3.2, 2.4), (3.2, 11.0)], 1.6, WHITE)
    c.poly([(3.2, 12.6), (0.8, 9.4), (5.6, 9.4)], WHITE)
    return c.result()


def icon_mega():
    # símbolo da Mega Evolução: anel com uma gota/chama em espiral no meio
    c = Canvas(14, 14, ss=8)
    c.ring(7, 7, 5.6, 1.3, WHITE)
    c.poly([(7.0, 2.9), (9.6, 6.6), (9.2, 9.0), (7.0, 10.6), (4.8, 9.0), (4.6, 7.2), (6.2, 8.2), (6.0, 6.0)], WHITE)
    return c.result()


def icon_target():
    # alvo automático: mira (anel, ponto no meio e quatro traços para fora)
    c = Canvas(14, 14, ss=8)
    c.ring(7, 7, 4.2, 1.3, WHITE)
    c.rect(6.3, 0.6, 7.7, 3.6, WHITE)
    c.rect(6.3, 10.4, 7.7, 13.4, WHITE)
    c.rect(0.6, 6.3, 3.6, 7.7, WHITE)
    c.rect(10.4, 6.3, 13.4, 7.7, WHITE)
    c.ring(7, 7, 1.2, 1.2, WHITE)
    return c.result()


def icon_recall():
    c = Canvas(14, 14, ss=8)
    c.ring(7, 7, 5.4, 1.4, WHITE)
    c.rect(1.4, 6.3, 4.6, 7.7, WHITE)
    c.rect(9.4, 6.3, 12.6, 7.7, WHITE)
    c.ring(7, 7, 1.9, 1.3, WHITE)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    out = {
        'bar': bar(),
        'move': move((34, 39, 50, 255), (62, 70, 88, 255)),
        'move_hover': move((44, 51, 66, 255), (98, 112, 142, 255)),
        'move_down': move((28, 32, 41, 255), (62, 70, 88, 255)),
        'passive': move((30, 34, 44, 255), (214, 170, 72, 255), 28),
        'level': level_badge(),
        'portrait': portrait(),
        'spells_round': spells_round(),
        'cooldown': cooldown(),
        'spells_round_small': spells_round_small(),
        'cooldown_small': cooldown(SMALL),
        'type_ring': type_ring(),
        'card': card(),
        'icon_hold': icon_hold(),
        'icon_auto': icon_auto(),
        'icon_recall': icon_recall(),
        'icon_rotate': icon_rotate(),
        'icon_mega': icon_mega(),
        'icon_target': icon_target(),
    }
    for name, img in out.items():
        img.save(os.path.join(OUT, name + '.png'))
        print('game/pokemon/' + name + '.png')
