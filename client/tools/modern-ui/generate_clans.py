# Gera as imagens dos Tipos (modules/game_clans: um "clã" por tipo) em data/images/game/clans:
#   badge_<tipo>.png       ícone do tipo do Pokémon GO reduzido para BADGE px (lista de tipos)
#   emblem_<tipo>_22.png   o mesmo ícone em EMBLEM px (cards das tasks)
#   badge_generic.png / emblem_generic_22.png  medalhão cinza para tipo novo sem ícone: o client pinta com a cor do
#                          tipo (image-color) e escreve a inicial por cima
#   banner_<tipo>.png      banner (BANNER): fundo desenhado no tamanho exato na cor do tipo (clarão, feixes de luz),
#                          escurecido à esquerda (texto) e no canto de baixo à direita (nível), com três Pokémon do tipo
#                          (BANNER_POKEMON, renderizações do Pokémon HOME) no meio.
#                          Para usar outra arte, troque o arquivo por uma imagem do mesmo tamanho
#   banner_generic.png     banner cinza sem Pokémon para tipo novo (o client pinta com a cor do tipo)
#   bar_fill.png           preenchimento branco da barra de bônus (BAR, pontas redondas como a barra de vida do
#                          Poke Inventário; o fundo é /images/game/pokeinventory/bar_bg). O client pinta com a cor do tipo
#   round.png              retângulo arredondado branco (ROUND, image-border 7): fundos pintados pelo client
#   inset.png              fundo mais escuro com borda (INSET, image-border 7) dos cards
#   button_blue*.png / button_disabled.png  botão Confirmar do modal de subir nível no tamanho exato (LEVEL)
#   button_gray*_small.png botão Desistir das tasks (SMALL)
#   button_blue*_small.png botão Escolher das tasks (SMALL)
# e o botão do menu do topo (data/images/topbuttons/clans.png).
# Ícones do Pokémon GO: tools/modern-ui/assets/pogo_types/<tipo>.png (64x64), do repositório PokeMiners/pogo_assets
# (Images/Types/POKEMON_TYPE_<TIPO>.png). A cor de cada tipo em TYPES é a média do ícone (a mesma de CLANS.list no
# servidor).
# Tipo novo: acrescente em TYPES; sem ícone/fundo em assets, o client usa o medalhão e o banner genéricos.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_clans.py
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'clans')
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')

BANNER = (738, 150)  # banner no clans.otui (largura da área à direita da lista de tipos)
EMBLEM = 22
BADGE = 32
ROUND = 24
BAR = (24, 8)
INSET = 24
TOP = 16

LEVEL = (364, 36)  # botão Confirmar do modal de subir nível
SMALL = (96, 28)
BUTTON_RADIUS = 7
BLUE_STATES = {
    'button_blue': ((96, 170, 255), (58, 132, 240), (40, 104, 214)),
    'button_blue_hover': ((122, 188, 255), (76, 150, 250), (52, 120, 232)),
    'button_blue_down': ((70, 136, 220), (46, 108, 204), (32, 86, 180)),
}
GRAY_STATES = {
    'button_gray': ((70, 76, 92), (54, 59, 72), (46, 50, 62)),
    'button_gray_hover': ((84, 92, 110), (66, 72, 88), (56, 61, 75)),
    'button_gray_down': ((50, 55, 67), (42, 46, 57), (36, 40, 50)),
}
DISABLED = ((101, 105, 115), (61, 65, 75), (55, 58, 67))

# os tipos na ordem da lista (a mesma de CLANS.list no servidor) e a cor de cada um (média do ícone do GO)
TYPES = [('normal', '#9ca0a2'),
         ('fire', '#fea654'),
         ('water', '#61a9dd'),
         ('grass', '#63bf69'),
         ('electric', '#f6d957'),
         ('ice', '#85d5cb'),
         ('fighting', '#d84660'),
         ('poison', '#b667ce'),
         ('ground', '#d78859'),
         ('flying', '#9bb4e5'),
         ('psychic', '#fa8a89'),
         ('bug', '#9ec536'),
         ('rock', '#cec190'),
         ('ghost', '#6770c1'),
         ('dragon', '#1079c1'),
         ('dark', '#676677'),
         ('steel', '#599aa5'),
         ('fairy', '#ef9be3'),
         # tipos próprios do servidor (sem ícone no GO: custom_icon desenha no mesmo estilo)
         ('crystal', '#7fd8e8'), ('gold', '#d4a24c')]
# Pokémon de cada tipo no banner (número da Pokédex: o da frente e os dois de trás), imagens em assets/home_pokemon/<n>.png
# (renderizações do Pokémon HOME, 512px: sprites/pokemon/other/home/<n>.png do repositório de sprites da PokeAPI).
# Sombrio e Aço usam Johto (Kanto não tem). Sem lendários
BANNER_POKEMON = {
    'normal': (143, 133, 128), 'fire': (6, 38, 59), 'water': (9, 131, 130), 'grass': (3, 45, 103),
    'electric': (25, 26, 135), 'ice': (91, 87, 124), 'fighting': (68, 106, 107), 'poison': (34, 24, 89),
    'ground': (28, 105, 51), 'flying': (18, 22, 142), 'psychic': (65, 80, 97), 'bug': (123, 12, 127),
    'rock': (95, 76, 139), 'ghost': (94, 92, 93), 'dragon': (149, 147, 148), 'dark': (248, 197, 229),
    'steel': (212, 208, 227), 'fairy': (36, 35, 40),
    # tipos próprios: as variantes Crystal/Gold não têm arte; Magikarp brilhante já é dourado, o resto é pintado
    'crystal': (('tint', 95, 'crystal'), ('tint', 208, 'crystal'), ('tint', 91, 'crystal')),
    'gold': (('shiny', 129), ('tint', 185, 'gold'), ('tint', 133, 'gold')),
}
GENERIC = (200, 204, 214)  # cinza claro: com image-color vira a cor do tipo


def hex_rgb(value):
    value = value.lstrip('#')
    return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4))


def mix(color, other, t):
    return tuple(round(color[i] + (other[i] - color[i]) * t) for i in range(3))


def medal(size, color):
    """Medalhão genérico (tipo sem ícone): degradê vertical, aro escuro e brilho no topo."""
    ss = 8
    m = size / 2
    img = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    rim = Canvas(size, size, ss)
    rim.circle(m, m, m - 0.4, mix(color, (0, 0, 0), 0.5) + (255,))
    img.alpha_composite(rim.result())
    top, bottom = mix(color, (255, 255, 255), 0.25), mix(color, (0, 0, 0), 0.3)
    grad = Image.new('RGBA', (size, size))
    for y in range(size):
        grad.paste(mix(top, bottom, y / (size - 1)) + (255,), (0, y, size, y + 1))
    mask = Canvas(size, size, ss)
    mask.circle(m, m, m - 1.6, (255, 255, 255, 255))
    grad.putalpha(mask.result().getchannel('A'))
    img.alpha_composite(grad)
    shine = Canvas(size, size, ss)
    shine.ellipse(m, m * 0.62, m * 0.62, m * 0.32, (255, 255, 255, 46))
    img.alpha_composite(shine.result())
    return img


def custom_icon(name, color):
    """Ícone dos tipos próprios no estilo dos do Pokémon GO (64px): círculo com degradê vertical (mais saturado em
    cima, uns 20% mais claro embaixo, medido nos ícones do GO) e uma silhueta branca simples, um pouco inclinada, que
    ocupa ~42% do círculo e tem só um ou dois cortes finos (como a pedra do Pedra e os dois blocos do Terrestre)."""
    size, ss = 64, 8
    m = size / 2
    grad = Image.new('RGBA', (size, size))
    top, bottom = mix(color, (0, 0, 0), 0.07), mix(color, (255, 255, 255), 0.2)
    for y in range(size):
        grad.paste(mix(top, bottom, y / (size - 1)) + (255,), (0, y, size, y + 1))
    mask = Canvas(size, size, ss)
    mask.circle(m, m, m - 0.5, (255, 255, 255, 255))
    grad.putalpha(mask.result().getchannel('A'))
    sym = Canvas(size, size, ss)
    white = (255, 255, 255, 255)
    # o desenho fica no quadrado [x0, x0 + box] da unidade, um pouco abaixo do centro como no GO
    box, x0, y0 = 0.42, 0.29, 0.3

    def P(points):
        return [((x0 + x * box) * size, (y0 + y * box) * size) for x, y in points]

    def cut(points, width=0.075):
        sym.erase(lambda c: c.line(P(points), width * box * size, white, caps=False))

    if name == 'crystal':
        # dois fragmentos de cristal: um alto com um corte do bico até a base, e um baixo ao lado
        sym.poly(P([(0.36, 0.0), (0.62, 0.16), (0.6, 1.0), (0.18, 1.0), (0.12, 0.22)]), white)
        sym.poly(P([(0.84, 0.36), (1.0, 0.52), (0.96, 1.0), (0.7, 1.0), (0.68, 0.5)]), white)
        cut([(0.36, 0.0), (0.4, 1.0)])
    elif name == 'gold':
        # uma barra de ouro em perspectiva: cortes separando o topo e o lado da frente
        sym.poly(P([(0.0, 0.86), (0.1, 0.44), (0.34, 0.16), (0.9, 0.16), (1.0, 0.6), (0.8, 0.86)]), white)
        cut([(0.1, 0.44), (0.72, 0.44)])
        cut([(0.72, 0.44), (0.8, 0.86)])
        cut([(0.72, 0.44), (0.9, 0.16)])
    else:
        return None
    img = grad
    img.alpha_composite(sym.result())
    return img


def go_icon(name):
    """Ícone do tipo: o do Pokémon GO (assets/pogo_types) ou o desenhado para tipo próprio (custom_icon)."""
    path = os.path.join(ASSETS, 'pogo_types', name + '.png')
    if os.path.exists(path):
        return Image.open(path).convert('RGBA')
    color = dict(TYPES).get(name)
    return custom_icon(name, hex_rgb(color)) if color else None


# símbolos das passivas na fileira de status, desenhados pixel a pixel (# = branco; o contorno preto é automático):
# reduzir o ícone do GO para 12px deformava os desenhos
STATUS_GLYPHS = {
    'normal': """
...######...
..########..
.###....###.
.##......##.
.##......##.
.##......##.
.###....###.
..########..
...######...""",
    'fire': """
.....#......
....##......
....###..#..
...####.##..
..########..
..#########.
.##########.
.####..####.
.###....###.
.###....###.
..###..###..
...######...""",
    'water': """
.....##.....
.....##.....
....####....
....####....
...######...
..########..
..########..
.##########.
.##########.
.##########.
..########..
...######...""",
    'grass': """
..........##
.......#####
.....#######
....#####.##
...#####.###
..#####.####
..####.####.
.####.####..
.###.####...
.##.####....
.#######....
#...........""",
    'electric': """
......####..
.....####...
....####....
...####.....
..#########.
..########..
......####..
.....####...
....####....
...###......
..##........
.#..........""",
    'ice': """
.....##.....
..#..##..#..
...#.##.#...
....####....
.##########.
.##########.
....####....
...#.##.#...
..#..##..#..
.....##.....""",
    'fighting': """
..########..
.##########.
.#.#.#.#.##.
.##########.
.##########.
.###########
.##########.
.#########..
..########..
...######...
...######...""",
    'poison': """
...######...
..########..
.##########.
.##..##..##.
.##..##..##.
.##########.
..####.###..
...######...
...#.##.#...
...######...""",
    'ground': """
....##......
...####.....
..######.##.
..#####.####
.######.####
.###########
############""",
    'flying': """
........####
......######
....########
..#########.
.#########..
##########..
.########...
..######....
...####.....""",
    'psychic': """
...######...
.##########.
##...##...##
#...####...#
#...####...#
##...##...##
.##########.
...######...""",
    'bug': """
..#......#..
...#....#...
....####....
...######...
#.###..###.#
.####..####.
#.###..###.#
.####..####.
#.###..###.#
..###..###..
...##..##...""",
    'rock': """
....#####...
...#######..
..#########.
.####.######
.###.#######
.##.########
.###########
..#########.
...#######..""",
    'ghost': """
...######...
..########..
.##########.
.###.##.###.
.###.##.###.
.##########.
.##########.
.##########.
.##.###.###.
.#...#...#..""",
    'dragon': """
...#....#...
..##...##...
.###..###..#
.###..###.##
.##..###.###
.##..##..##.
.#..##..##..
#...#...#...""",
    'dark': """
...#####....
.#####......
.####.......
####........
####........
####........
####.......#
.#####...##.
..########..
...######...""",
    'steel': """
.....##.....
..#.####.#..
.##########.
..###..###..
####....####
####....####
..###..###..
.##########.
..#.####.#..
.....##.....""",
    'fairy': """
.....##.....
.....##.....
....####....
...######...
############
############
...######...
....####....
.....##.....
.....##.....""",
    'crystal': """
..########..
.##.####.##.
############
.##########.
..########..
...######...
....####....
.....##.....""",
    'gold': """
...######...
..##....##..
.##########.
############
############
.##########.""",
}


def status_icon(name, color):
    """Ícone 18x18 da passiva na fileira de status (game_pokemon), no padrão pixel art de data/images/game/states
    (símbolo colorido sobre fundo escuro, como o fogo do Queimado): a moldura do haste.png escurecida e tingida com a
    cor do tipo, e o símbolo de STATUS_GLYPHS na cor do tipo com luz na borda de cima, sombra embaixo e contorno
    preto de 1px."""
    frame = Image.open(os.path.join(ROOT, 'data', 'images', 'game', 'states', 'haste.png')).convert('RGBA')
    base = (0x36, 0xac, 0x92)
    # o haste tem a bota desenhada por cima: as linhas do meio viram cópias da linha 3 (só moldura e fundo) e a de
    # baixo do fundo fica um pouco mais escura, como no original
    clean = [frame.getpixel((x, 3)) for x in range(18)]
    for y in range(3, 15):
        for x in range(18):
            frame.putpixel((x, y), clean[x])
    for x in range(3, 15):
        frame.putpixel((x, 14), (0x2a, 0x9c, 0x82, 255))
    lum = lambda c: 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]
    out = Image.new('RGBA', frame.size)
    for y in range(18):
        for x in range(18):
            r, g, b, a = frame.getpixel((x, y))
            k = lum((r, g, b)) / lum(base)
            out.putpixel((x, y), tuple(max(0, min(255, int(c * k * 0.46 + 6))) for c in color) + (a,))
    rows = STATUS_GLYPHS[name].strip().split()
    width = max(len(row) for row in rows)
    x0, y0 = (18 - width) // 2, (18 - len(rows)) // 2
    filled = set()
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            if ch == '#':
                filled.add((x0 + x, y0 + y))
    # luz e sombra: borda de cima bem clara, de baixo escura, e o meio clareando de baixo para cima
    # símbolo sempre claro o bastante para ler (tipos escuros como Fantasma e Sombrio clareiam)
    glyph = color
    while 0.3 * glyph[0] + 0.59 * glyph[1] + 0.11 * glyph[2] < 165:
        glyph = mix(glyph, (255, 255, 255), 0.12)
    color = glyph
    light = mix(color, (255, 255, 255), 0.6)
    dark = mix(color, (0, 0, 0), 0.35)
    top, height = y0, max(1, len(rows) - 1)
    for (x, y) in filled:
        if (x, y - 1) not in filled:
            c = light
        elif (x, y + 1) not in filled:
            c = dark
        else:
            c = mix(mix(color, (255, 255, 255), 0.3), color, (y - top) / height)
            if (x - 1, y) not in filled:
                c = mix(c, (255, 255, 255), 0.2)
        out.putpixel((x, y), tuple(int(v) for v in c) + (255,))
    for (x, y) in filled:
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            n = (x + dx, y + dy)
            if n not in filled and 1 <= n[0] <= 16 and 1 <= n[1] <= 16:
                out.putpixel(n, (0x0c, 0x0e, 0x16, 255))
    return out


def status_symbol(name, color):
    """Ícone 18x18 da passiva na fileira de status (game_pokemon): só o símbolo do ícone do tipo (a parte branca do
    ícone do GO, sem o círculo), pintado na cor do tipo com contorno escuro para ler em cima do mapa. Feito em 8x e
    reduzido com suavização (cortar pixel a pixel em 12px deformava os desenhos)."""
    from PIL import ImageFilter, ImageChops
    big = 144
    icon = go_icon(name).resize((big, big), Image.LANCZOS)
    r, g, b, a = icon.split()
    # branco E opaco: a borda transparente do círculo também é branca por baixo
    white = ImageChops.multiply(ImageChops.darker(ImageChops.darker(r, g), b).point(lambda v: 255 if v > 200 else 0),
                                a.point(lambda v: 255 if v > 230 else 0))
    box = white.getbbox()
    glyph = white.crop(box)
    scale = 118 / max(glyph.size)
    glyph = glyph.resize((max(1, round(glyph.width * scale)), max(1, round(glyph.height * scale))), Image.LANCZOS)
    mask = Image.new('L', (big, big))
    mask.paste(glyph, ((big - glyph.width) // 2, (big - glyph.height) // 2))
    outline = mask.filter(ImageFilter.MaxFilter(17))
    fill = color
    while 0.3 * fill[0] + 0.59 * fill[1] + 0.11 * fill[2] < 150:
        fill = mix(fill, (255, 255, 255), 0.12)
    # degradê de cima (mais claro) para baixo, como os ícones de status
    grad = Image.new('RGBA', (big, big))
    for y in range(big):
        grad.paste(mix(mix(fill, (255, 255, 255), 0.35), mix(fill, (0, 0, 0), 0.12), y / (big - 1)) + (255,),
                   (0, y, big, y + 1))
    out = Image.new('RGBA', (big, big), (12, 14, 22, 0))
    dark = Image.new('RGBA', (big, big), (12, 14, 22, 255))
    out.paste(dark, (0, 0), outline)
    out.paste(grad, (0, 0), mask)
    return out.resize((18, 18), Image.LANCZOS)


def status_pixel(name, color):
    """Ícone 18x18 da passiva no padrão pixel art de data/images/game/states: a caixa do haste.png escurecida e
    tingida na cor do tipo, com o símbolo do ícone do GO (só a parte branca) reduzido para 12px em pixel art: pixel
    cheio na cor do tipo (luz em cima, sombra embaixo), pixel de borda num tom mais escuro e contorno preto."""
    from PIL import ImageChops
    frame = Image.open(os.path.join(ROOT, 'data', 'images', 'game', 'states', 'haste.png')).convert('RGBA')
    base = (0x36, 0xac, 0x92)
    clean = [frame.getpixel((x, 3)) for x in range(18)]
    for y in range(3, 15):
        for x in range(18):
            frame.putpixel((x, y), clean[x])
    for x in range(3, 15):
        frame.putpixel((x, 14), (0x2a, 0x9c, 0x82, 255))
    lum = lambda c: 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]
    out = Image.new('RGBA', (18, 18))
    for y in range(18):
        for x in range(18):
            r, g, b, a = frame.getpixel((x, y))
            k = lum((r, g, b)) / lum(base)
            out.putpixel((x, y), tuple(max(0, min(255, int(c * k * 0.46 + 6))) for c in color) + (a,))
    # símbolo: branco e opaco do ícone do GO, recortado e reduzido por média (cobertura de cada pixel)
    icon = go_icon(name).resize((192, 192), Image.LANCZOS)
    r, g, b, a = icon.split()
    white = ImageChops.multiply(ImageChops.darker(ImageChops.darker(r, g), b).point(lambda v: 255 if v > 200 else 0),
                                a.point(lambda v: 255 if v > 230 else 0))
    glyph = white.crop(white.getbbox())
    size = 12
    scale = size / max(glyph.size)
    gw, gh = max(1, round(glyph.width * scale)), max(1, round(glyph.height * scale))
    cover = glyph.resize((gw, gh), Image.BOX)
    x0, y0 = (18 - gw) // 2, (18 - gh) // 2
    fill = color
    while lum(fill) < 165:
        fill = mix(fill, (255, 255, 255), 0.12)
    solid, edge = set(), set()
    for y in range(gh):
        for x in range(gw):
            v = cover.getpixel((x, y))
            if v >= 140:
                solid.add((x0 + x, y0 + y))
            elif v >= 60:
                edge.add((x0 + x, y0 + y))
    shape = solid | edge
    for (x, y) in shape:
        if (x, y) in edge:
            c = mix(fill, (0, 0, 0), 0.45)
        elif (x, y - 1) not in shape:
            c = mix(fill, (255, 255, 255), 0.55)
        elif (x, y + 1) not in shape:
            c = mix(fill, (0, 0, 0), 0.25)
        else:
            c = mix(mix(fill, (255, 255, 255), 0.25), fill, (y - y0) / max(1, gh - 1))
        out.putpixel((x, y), c + (255,))
    for (x, y) in shape:
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            n = (x + dx, y + dy)
            if n not in shape and 1 <= n[0] <= 16 and 1 <= n[1] <= 16:
                out.putpixel(n, (0x0c, 0x0e, 0x16, 255))
    return out


def status_icons():
    for name, color in TYPES:
        if go_icon(name):
            status_pixel(name, hex_rgb(color)).save(os.path.join(OUT, 'status_%s.png' % name))


def emblems():
    for name, _ in TYPES:
        icon = go_icon(name)
        if icon:
            icon.resize((BADGE, BADGE), Image.LANCZOS).save(os.path.join(OUT, 'badge_%s.png' % name))
            icon.resize((EMBLEM, EMBLEM), Image.LANCZOS).save(os.path.join(OUT, 'emblem_%s_%d.png' % (name, EMBLEM)))
    medal(BADGE, GENERIC).save(os.path.join(OUT, 'badge_generic.png'))
    medal(EMBLEM, GENERIC).save(os.path.join(OUT, 'emblem_generic_%d.png' % EMBLEM))


def shade(img):
    """Escurece sem emenda: forte à esquerda (texto) sumindo até o meio, e o canto de baixo à direita (nível)."""
    w, h = img.size
    layer = Image.new('RGBA', img.size, (0, 0, 0, 0))
    px = layer.load()
    for x in range(w):
        left = 215 * max(0.0, 1 - x / (w * 0.6)) ** 1.3
        tx = max(0.0, min(1.0, (x - w * 0.5) / (w * 0.35)))
        for y in range(h):
            ty = max(0.0, min(1.0, (y - h * 0.3) / (h * 0.7)))
            px[x, y] = (12, 14, 20, round(max(left, 200 * tx ** 0.7 * ty)))
    img.alpha_composite(layer)


# paletas para pintar a renderização das variantes que não têm arte própria (escuro -> claro)
TINTS = {
    'crystal': [(24, 60, 92), (70, 150, 190), (150, 220, 240), (235, 252, 255)],
    'gold': [(70, 40, 8), (170, 110, 24), (236, 186, 70), (255, 243, 190)],
}


def tint(im, palette):
    """Pinta a imagem pela luminosidade com a paleta (mantém o sombreado e o alfa)."""
    lum = im.convert('L')
    stops = len(palette) - 1
    table = []
    for v in range(256):
        t = v / 255 * stops
        i = min(stops - 1, int(t))
        table.append(mix(palette[i], palette[i + 1], t - i))
    out = Image.new('RGBA', im.size)
    lp, op, ap = lum.load(), out.load(), im.getchannel('A').load()
    for y in range(im.height):
        for x in range(im.width):
            op[x, y] = table[lp[x, y]] + (ap[x, y],)
    return out


def pokemon_image(spec):
    """Pokémon (renderização do Pokémon HOME, 512px) recortado no desenho, sem a sobra transparente, ou None.
    spec = número da Pokédex, ('shiny', n) para a versão brilhante ou ('tint', n, paleta de TINTS)."""
    if isinstance(spec, tuple):
        kind, dex = spec[0], spec[1]
    else:
        kind, dex = 'normal', spec
    folder = os.path.join(ASSETS, 'home_pokemon', 'shiny') if kind == 'shiny' else os.path.join(ASSETS, 'home_pokemon')
    path = os.path.join(folder, '%d.png' % dex)
    if not os.path.exists(path):
        return None
    im = Image.open(path).convert('RGBA')
    im = im.crop(im.getchannel('A').getbbox())
    if kind == 'tint':
        im = tint(im, TINTS[spec[2]])
    return im


def place(img, poke, cx, bottom, box, dim=1.0):
    """Cola o Pokémon cabendo em box (largura, altura), centrado em cx e com os pés em bottom; dim < 1 escurece."""
    scale = min(box[0] / poke.width, box[1] / poke.height)
    size = (max(1, round(poke.width * scale)), max(1, round(poke.height * scale)))
    # reduz em duas etapas (metade do caminho e depois o resto): de 512px direto para ~130px o LANCZOS perde nitidez
    mid = (max(size[0], round(poke.width * (scale ** 0.5))), max(size[1], round(poke.height * (scale ** 0.5))))
    poke = poke.resize(mid, Image.LANCZOS).resize(size, Image.LANCZOS)
    if dim < 1:
        r, g, b, a = poke.split()
        r, g, b = (ch.point(lambda v: round(v * dim)) for ch in (r, g, b))
        poke = Image.merge('RGBA', (r, g, b, a))
    shadow = Canvas(img.width, img.height, 2)
    shadow.ellipse(cx, bottom - 2, poke.width * 0.36, 5, (0, 0, 0, 110))
    img.alpha_composite(shadow.result().filter(ImageFilter.GaussianBlur(2)))
    img.alpha_composite(poke, (round(cx - poke.width / 2), round(bottom - poke.height)))


def background(rgb):
    """Fundo desenhado no tamanho exato do banner (nada esticado): escuro nas pontas e a cor do tipo no meio, um
    clarão atrás do grupo, feixes de luz saindo dele, listras diagonais bem leves e o chão um pouco mais escuro."""
    w, h = BANNER
    dark = (14, 16, 23)
    img = Image.new('RGBA', BANNER)
    px = img.load()
    deep = mix(rgb, dark, 0.62)
    for x in range(w):
        # cor do tipo mais forte no meio-direita, sumindo para as pontas
        t = max(0.0, 1 - abs(x - w * 0.5) / (w * 0.55))
        col = mix(dark, deep, t ** 1.2)
        for y in range(h):
            v = 1 - 0.22 * (y / (h - 1))
            px[x, y] = tuple(round(c * v) for c in col) + (255,)
    cx, cy = 372, h * 0.55
    light = Canvas(w, h, 2)
    light.ellipse(cx, cy, 200, 90, mix(rgb, (255, 255, 255), 0.15) + (70,))
    light.ellipse(cx, cy, 110, 60, mix(rgb, (255, 255, 255), 0.35) + (70,))
    img.alpha_composite(light.result().filter(ImageFilter.GaussianBlur(30)))
    rays = Canvas(w, h, 2)
    for k in range(9):
        a = math.radians(-90 + (k - 4) * 17)
        spread = math.radians(4)
        far = 420
        rays.poly([(cx, cy + 20), (cx + far * math.cos(a - spread), cy + 20 + far * math.sin(a - spread)),
                   (cx + far * math.cos(a + spread), cy + 20 + far * math.sin(a + spread))], (255, 255, 255, 12))
    img.alpha_composite(rays.result().filter(ImageFilter.GaussianBlur(6)))
    stripes = Image.new('RGBA', BANNER, (0, 0, 0, 0))
    d = ImageDraw.Draw(stripes)
    for x in range(-h, w, 18):
        d.line([(x, h), (x + h, 0)], fill=(255, 255, 255, 6), width=6)
    img.alpha_composite(stripes)
    floor = Image.new('RGBA', BANNER, (0, 0, 0, 0))
    fp = floor.load()
    for y in range(int(h * 0.78), h):
        a = round(70 * (y - h * 0.78) / (h * 0.22))
        for x in range(w):
            fp[x, y] = (0, 0, 0, a)
    img.alpha_composite(floor)
    return img


def banner(name, rgb):
    """Fundo desenhado na cor do tipo, sombras para o texto e o nível e três Pokémon dele no meio (BANNER_POKEMON: o
    da frente e dois atrás, mais escuros)."""
    w, h = BANNER
    img = background(rgb)
    shade(img)
    team = [pokemon_image(dex) for dex in BANNER_POKEMON.get(name, ())] if name else []
    if team and all(team):
        cx = 372
        main, left, right = team
        place(img, left, cx - 96, h - 12, (112, 98), dim=0.7)
        place(img, right, cx + 96, h - 12, (112, 98), dim=0.7)
        place(img, main, cx, h - 6, (176, 136))
    img.save(os.path.join(OUT, 'banner_%s.png' % (name or 'generic')))


def button(name, stops, size):
    w, h = size
    img = Image.new('RGBA', size)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    mask = Image.new('L', (w * 8, h * 8), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * 8 - 1, h * 8 - 1), BUTTON_RADIUS * 8, fill=255)
    img.putalpha(mask.resize(size, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def bar_fill():
    w, h = BAR
    c = Canvas(w, h, 8)
    c.rrect(0, 0, w, h, h / 2, (255, 255, 255, 255))
    c.result().save(os.path.join(OUT, 'bar_fill.png'))


def round_white():
    c = Canvas(ROUND, ROUND, 8)
    c.rrect(0, 0, ROUND, ROUND, 7, (255, 255, 255, 255))
    c.result().save(os.path.join(OUT, 'round.png'))


def inset():
    c = Canvas(INSET, INSET, 8)
    c.frame(0, 0, INSET, INSET, 7, (19, 22, 30, 255), (40, 46, 62, 255))
    c.result().save(os.path.join(OUT, 'inset.png'))


def topbutton():
    """As cores dos tipos em volta de um círculo."""
    c = Canvas(TOP, TOP, ss=8)
    m = TOP / 2
    c.circle(m, m, 7.6, (24, 28, 39, 255))
    slice_ = 360 / len(TYPES)
    for i, (_, color) in enumerate(TYPES):
        a0 = math.radians(i * slice_ - 90)
        a1 = math.radians((i + 1) * slice_ - 90)
        pts = [(m + 3 * math.cos(a0), m + 3 * math.sin(a0))]
        pts += [(m + 7 * math.cos(a0 + (a1 - a0) * k / 3), m + 7 * math.sin(a0 + (a1 - a0) * k / 3)) for k in range(4)]
        pts += [(m + 3 * math.cos(a1), m + 3 * math.sin(a1))]
        c.poly(pts, hex_rgb(color) + (255,))
    c.circle(m, m, 2.2, (240, 242, 248, 255))
    c.result().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'clans.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    emblems()
    status_icons()
    for name, color in TYPES:
        banner(name, hex_rgb(color))
    banner(None, GENERIC)
    round_white()
    bar_fill()
    inset()
    for name, stops in BLUE_STATES.items():
        button(name, stops, LEVEL)
        button(name + '_small', stops, SMALL)
    button('button_disabled', DISABLED, LEVEL)
    button('button_disabled_small', DISABLED, SMALL)
    for name, stops in GRAY_STATES.items():
        button(name + '_small', stops, SMALL)
    topbutton()


if __name__ == '__main__':
    main()
