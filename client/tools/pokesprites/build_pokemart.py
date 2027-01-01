"""Desenha os sprites do PokéMart (ao lado do Centro Pokémon, na mesma linguagem moderna) em items/pokemart e registra
no items.json, para o import_items.py.

Reaproveita as funções do build_pokecenter.py com o azul no lugar do vermelho (paredes, janelas em fita, vidro, porta
automática larga e balcão) e desenha as peças da loja: telhado azul, tapete de
entrada, gôndola de 2 sqm, prateleira de parede e cartazes. Piso, plantas e ar-condicionado são os itens do Centro
(o mapgen usa as chaves pokecenter/...).

Uso (na raiz do client):  python tools/pokesprites/build_pokemart.py  e depois o import_items.py
"""
import json
import math
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build_pokecenter as pc  # noqa: E402

OUT = os.path.join(HERE, 'items', 'pokemart')
LIST = os.path.join(HERE, 'items.json')
PREFIX = 'tools/pokesprites/items/pokemart/'

BLUE = (43, 105, 183)
BLUE_DARK = (24, 58, 120)
BLUE_LIGHT = (98, 150, 230)
S = 64
mix, shade, grain, box, canvas, outline = pc.mix, pc.shade, pc.grain, pc.box, pc.canvas, pc.outline


def blue_theme():
    """As funções do Centro leem RED/RED_DARK/RED_LIGHT (e o dourado dos degraus) na hora de desenhar: troca pelo
    azul da loja."""
    pc.RED, pc.RED_DARK, pc.RED_LIGHT = BLUE, BLUE_DARK, BLUE_LIGHT
    pc.GOLD, pc.GOLD_LIGHT = (110, 160, 232), (196, 222, 255)  # borda dos degraus azul-clara no lugar do dourado


# ---------------------------------------------------------------- telhado e tapete

def roof(x, y, e):
    """Telhado de manta azul com emendas e uma linha escura na borda (o mesmo desenho do Centro, em azul)."""
    d = pc.roof_dist(x, y, e)
    if d < 0:
        return None
    if d == 0:
        return (20, 46, 98)
    c = mix((52, 116, 196), (40, 100, 178), (y % 8) / 8)
    if y % 8 == 0:
        c = (30, 76, 146)
    elif y % 8 == 1:
        c = (96, 152, 228)
    return grain(c, x, y, 0.02, 17)


def mat(x, y, e):
    """Tapete de entrada azul com borda escura e a trama em listras."""
    d = pc.edge_dist(x, y, e)
    if d == 0:
        return (20, 44, 92)
    if d == 1:
        return (34, 70, 136)
    if d == 3:
        return (226, 234, 248)
    c = (52, 108, 190) if (y // 2) % 2 else (44, 96, 174)
    return grain(c, x, y, 0.03, 13)


# ---------------------------------------------------------------- produtos nas prateleiras

PRODUCTS = [
    ('potion', (150, 80, 220)), ('ball', (226, 50, 62)), ('box', (250, 150, 40)), ('potion', (80, 190, 110)),
    ('ball', (60, 120, 230)), ('box', (236, 70, 90)), ('potion', (236, 116, 56)), ('box', (90, 200, 220)),
]


def product_pixel(cu, top, kind, color):
    """Produto de 5 px usado no tampo da gôndola (vista de cima)."""
    if 1 <= cu <= 3 and top < 4:
        return shade(color, 1.25) if cu == 1 else (shade(color, 0.75) if cu == 3 else color)
    return None

# produtos em pixel art e vidro: os mesmos da vending machine do Centro (build_pokecenter.py)
SPRITE_ART, sprite_color, Niches, glass_over = pc.SPRITE_ART, pc.sprite_color, pc.Niches, pc.glass_over


PALETTE = [(226, 50, 62), (60, 120, 230), (150, 80, 220), (80, 190, 110), (250, 150, 40), (236, 70, 120),
           (40, 170, 190)]



def shelf_face(n_shelves, niches, side=BLUE):
    """Face sul de uma estante (U x V): laterais azuis, prateleiras brancas e o fundo claro de cada prateleira (os
    produtos são carimbados depois, Niches.stamp)."""
    def fn(u, v, U, V):
        if u < 2 or u >= U - 2:
            return shade(side, 1.15) if u in (0, U - 2) else side
        if v < 2:
            return (60, 66, 84)  # rodapé
        if v >= V - 1:
            return (250, 251, 253)
        step = (V - 3) / n_shelves
        k = int((v - 2) / step)
        rv = (v - 2) - k * step
        if rv < 1.2:
            return (232, 236, 246) if rv < 0.6 else (168, 178, 198)  # borda da prateleira
        return mix((222, 228, 242), (196, 204, 222), rv / step), k  # fundo da estante
    return niches.face(fn)


def gondola():
    """Gôndola de 2 sqm (de frente para o sul): estante branca com laterais azuis, 3 prateleiras de produtos, e os
    produtos de cima vistos pelo topo. Desenhada inteira num canvas 96x64 e cortada nas peças a (oeste) e b (leste)."""
    img = Image.new('RGBA', (96, 64), (0, 0, 0, 0))
    x0, x1, y0, y1, H = 3, 61, 14, 27, 20
    pc.floor_shadow(img, x0, x1, y0, y1, 4, 70)

    def top(u, v, U, V):
        if min(u, U - 1 - u) < 2:
            return BLUE_LIGHT
        if v in (0, V - 1):
            return (250, 251, 253)
        kind, color = PRODUCTS[(u // 6 + v // 6) % len(PRODUCTS)]
        if (u % 6) in (1, 2, 3) and (v % 6) in (1, 2, 3):
            return shade(color, 1.1 if (v % 6) == 1 else 0.95)
        return (232, 236, 246)

    def side(u, v, U, V):
        return mix(BLUE_DARK, BLUE, v / V)
    niches = Niches()
    box(img, x0, x1, y0, y1, 0, H, top=top, south=shelf_face(2, niches), east=side)
    arts = ['potion', 'ball', 'box']
    niches.stamp(img, x0, y1, 0, lambda k, i: (arts[(k + i) % 3], PALETTE[(i * 2 + k * 3) % 7]), spacing=8)
    glass_over(niches, img, x0, y1, 0)
    img = outline(img, (24, 30, 48, 150))
    return img.crop((0, 0, 64, 64)), img.crop((32, 0, 96, 64))


def wall_shelf(seed):
    """Prateleira de parede (1 sqm, encostada na parede de cima): 2 prateleiras atrás do vidro com frascos, Poké
    Balls e caixas."""
    img = canvas()
    x0, x1, y0, y1, H = 1, 31, 20, 31, 28
    pc.floor_shadow(img, x0, x1, y0, y1, 3, 60)
    top = lambda u, v, U, V: (250, 251, 253) if v == V - 1 else BLUE_LIGHT
    niches = Niches()
    box(img, x0, x1, y0, y1, 0, H, top=top, south=shelf_face(2, niches),
        east=lambda u, v, U, V: mix(BLUE_DARK, BLUE, v / V))
    arts = ['potion', 'ball', 'box']
    niches.stamp(img, x0, y1, 0, lambda k, i: (arts[(i + k + seed) % 3], PALETTE[(i * 2 + k * 3 + seed * 5) % 7]),
                 spacing=8)
    glass_over(niches, img, x0, y1, 0)
    return outline(img, (24, 30, 48, 150))


def fridge(variant):
    """Geladeira de porta de vidro (1 sqm, encostada na parede do fundo), branca ou azul. O gabinete tem o rodapé
    escuro embaixo e o cabeçalho com a faixa de luz e a plaquinha em cima; a porta é separada dele por uma fresta
    escura em volta (lados, embaixo e logo abaixo do cabeçalho), tem moldura própria com a borracha de vedação em
    volta do vidro, as dobradiças à esquerda e o puxador cromado vertical em 3D na moldura da direita (a porta abre da direita para
    a esquerda). Pelo vidro
    aparece a prateleira com garrafas e latas."""
    img = canvas()
    body = (238, 242, 250) if variant == 'white' else (58, 116, 206)
    dark = (180, 188, 206) if variant == 'white' else (30, 70, 140)
    door = shade(body, 1.04) if variant == 'white' else shade(body, 1.1)
    gap = (118, 126, 144) if variant == 'white' else (20, 40, 86)  # fresta num tom médio: a maçaneta escura destaca
    x0, x1, y0, y1, Hh = 2, 30, 1, 16, 30  # encostada na parede do fundo
    HEAD = 5  # altura do cabeçalho
    HANDLE = (8, Hh - HEAD - 7)  # alturas do puxador vertical (na moldura da direita, a porta abre para a esquerda)
    pc.floor_shadow(img, x0, x1, y0, y1, 3, 60)

    def front(u, v, U, V):
        if v < 2:
            return (52, 58, 74)  # rodapé
        if u == 0 or u == U - 1:
            return dark  # quina do gabinete
        top_gap = V - HEAD - 1
        if v > top_gap:  # cabeçalho
            if v == V - 1:
                return (255, 255, 255)
            if v == V - 3:
                return (230, 250, 255)  # faixa de luz
            if v == V - 4 and U // 2 - 4 <= u <= U // 2 + 3:
                return (250, 252, 255) if variant == 'blue' else BLUE  # plaquinha
            return body
        if u == 1:
            return body  # lateral do gabinete ao lado da porta
        # fresta em volta da porta
        if u == 2 or u == U - 2 or v == 2 or v == top_gap:
            if u == 2 and v in (7, top_gap - 5):
                return (170, 176, 190)  # dobradiças
            return gap
        # moldura da porta
        gu0, gu1, gv0, gv1 = 5, U - 10, 5, top_gap - 3  # moldura da direita larga: é onde fica o puxador
        if u == U - 6 and HANDLE[0] <= v <= HANDLE[1] + 1:
            return shade(door, 0.62)  # sombra do puxador na porta
        if not (gu0 <= u <= gu1 and gv0 <= v <= gv1):
            c = door
            if v == top_gap - 1 or u == 3:
                c = mix(c, (255, 255, 255), 0.35)  # quina da porta pegando a luz
            elif v == 3 or u == U - 3:
                c = shade(c, 0.86)
            return c
        if u in (gu0, gu1) or v in (gv0, gv1):
            return (78, 86, 104)  # borracha de vedação em volta do vidro
        # dentro: 2 prateleiras iluminadas (latas e garrafas empilhadas carimbadas depois, o vidro por cima)
        iv, ih = v - gv0 - 1, (gv1 - gv0 - 1) / 2
        k = min(1, int(iv / ih))
        rv = iv - k * ih
        if rv < 1:
            return (214, 228, 242)
        return mix((176, 214, 238), (128, 178, 216), rv / ih), k

    def side(u, v, U, V):
        if v < 2:
            return (52, 58, 74)
        return mix(shade(body, 0.85), body, v / V)
    top = lambda u, v, U, V: (250, 252, 255) if v == V - 1 else shade(body, 1.05)
    niches = Niches()
    box(img, x0, x1, y0, y1, 0, Hh, top=top, south=niches.face(front), east=side)
    seed = 0 if variant == 'white' else 1
    niches.place3d(img, x0, y1, 0, lambda k, i: ('can' if k == 0 else 'bottle', PALETTE[(i + k * 3 + seed * 2) % 7]),
                   spacing=5, depth=1.2, scale=0.8)
    glass_over(niches, img, x0, y1, 0, 0.26)
    # puxador vertical cromado na moldura da direita (dobradiças à esquerda: a porta abre da direita para a esquerda):
    # barra clara saindo 2 px da porta, face lateral escura e os suportes nas pontas; a sombra fica na porta (front)
    U = x1 - x0
    hx = x0 + U - 8
    h0, h1 = HANDLE
    for hv in (h0, h1 - 1):
        box(img, hx, hx + 2, y1, y1 + 2, hv, hv + 2, top=lambda *a: (150, 158, 176),
            south=lambda *a: (70, 78, 96), east=lambda *a: (50, 56, 72))  # suportes
    # cromo escuro com um fio de brilho: claro ele se perdia na porta
    box(img, hx, hx + 2, y1 + 2, y1 + 3, h0, h1 + 1, top=lambda *a: (170, 178, 196),
        south=lambda u, v, U_, V_: (150, 158, 176) if u == 0 else mix((52, 58, 74), (92, 100, 118), v / V_),
        east=lambda *a: (34, 38, 50))
    return outline(img, (24, 30, 48, 150))


CUBBY_ITEMS = [
    ('ball', (226, 50, 62)), ('potion', (150, 80, 220)), ('box', (250, 150, 40)), ('berry', (230, 70, 110)),
    ('ball', (60, 120, 230)), ('potion', (80, 190, 110)), ('berry', (90, 120, 230)), ('box', (236, 70, 90)),
]


def cubby_face(niches, rows=2):
    """Face sul da estante de nichos: moldura azul, divisórias brancas e o fundo escuro de cada nicho (o produto
    grande de cada nicho é carimbado depois, Niches.stamp)."""
    def fn(u, v, U, V):
        if v < 2:
            return BLUE_DARK  # rodapé
        if v >= V - 2:
            return (250, 251, 253) if v == V - 1 else BLUE_LIGHT
        if u < 2 or u >= U - 2:
            return shade(BLUE, 1.12) if u in (0, U - 2) else BLUE
        cols = max(1, int((U - 4) // 18))
        cw_, ch_ = (U - 4) / cols, (V - 4) / rows
        cx, cy = (u - 2) / cw_, (v - 2) / ch_
        ci, ri = int(cx), int(cy)
        fu, fv = (cx - ci) * cw_, (cy - ri) * ch_
        if fu < 1.4 or fv < 1.4:
            return (246, 248, 252) if fu < 0.7 or fv < 0.7 else (204, 212, 228)  # divisória branca
        return mix((30, 46, 90), (62, 92, 156), fv / ch_), (ri, ci)  # fundo do nicho
    return niches.face(fn)


def cubby_side(u, v, U, V):
    """Lado direito da estante de nichos: painel azul liso com o filete claro em cima e o rodapé."""
    if v < 2:
        return BLUE_DARK
    if v >= V - 2:
        return (250, 251, 253) if v == V - 1 else BLUE_LIGHT
    return mix(shade(BLUE, 0.82), BLUE, v / V)


def cubby_block():
    """Estante de nichos (como as das lojas de referência): 2 sqm de largura, 1 de fundo e altura de parede, moldura
    azul, 2 fileiras de 3 nichos com vidro na frente e um produto grande em pixel art em cada, o lado direito liso e o tampo branco.
    Desenhada inteira num canvas 96x64 e cortada nas peças a (oeste) e b (leste)."""
    img = Image.new('RGBA', (96, 64), (0, 0, 0, 0))
    x0, x1, y0, y1, Hh = 2, 62, 14, 30, 28
    pc.floor_shadow(img, x0, x1, y0, y1, 4, 70)

    def top(u, v, U, V):
        m_ = min(u, v, U - 1 - u, V - 1 - v)
        if m_ < 2:
            return BLUE_LIGHT if m_ >= 1 else BLUE
        return (246, 248, 252)
    niches = Niches()
    box(img, x0, x1, y0, y1, 0, Hh, top=top, south=cubby_face(niches), east=cubby_side)
    niches.place3d(img, x0, y1, 0, lambda rc, i: CUBBY_ITEMS[(rc[1] * 3 + rc[0] * 5) % len(CUBBY_ITEMS)], depth=1.5,
                   scale=1.25)
    glass_over(niches, img, x0, y1, 0, 0.16)
    img = outline(img, (24, 30, 48, 150))
    return {'a': img.crop((0, 0, 64, 64)), 'b': img.crop((32, 0, 96, 64))}


REGISTER_FRAMES = 4


def counter_register(frame=0):
    """Caixa registradora em cima do balcão, desenhada em 3D em 4x e reduzida (sem pixel aparente): base azul com a
    gaveta e o puxador, teclado com as teclas e as de confirmar/cancelar, impressora com o papel saindo, haste com o
    visor do cliente virado para a frente (valor piscando e mudando) e o LED de ligado. Animada em REGISTER_FRAMES."""
    img = pc.counter('mid')
    H = pc.COUNTER_H
    g = pc.Hi3D('s')
    body_d, body = BLUE_DARK, BLUE

    def base(face, u, v, U, V):
        if face == 'top':
            return (226, 232, 244) if (u + v) % 7 else (210, 218, 234)
        if face == 'front':
            if 1.6 <= v <= 2.2:
                return (20, 30, 56)  # emenda da gaveta
            if v < 1.6 and abs(u - U / 2) < 2.2:
                return (210, 216, 230) if v > 0.6 else (150, 158, 176)  # puxador da gaveta
            if v > 3.6 and U - 3 < u < U - 2:
                return (120, 255, 160) if frame % 2 == 0 else (60, 170, 100)  # LED
            return mix(body_d, body, v / V)
        return mix(shade(body_d, 0.85), body_d, v / V)
    g.box(6, 26, 11, 24, H, H + 5, base)

    def keypad(face, u, v, U, V):
        if face != 'top':
            return (40, 46, 62)
        cu, cv = int(u / 2.2), int(v / 2.2)
        if (u % 2.2) < 0.45 or (v % 2.2) < 0.45:
            return (36, 42, 58)  # vão entre as teclas
        if (cu, cv) == (4, 2):
            return (230, 70, 70)  # cancelar
        if (cu, cv) == (4, 1):
            return (80, 200, 110)  # confirmar
        return (238, 241, 248) if cv else (200, 206, 220)
    g.box(8, 19, 15, 22, H + 5, H + 6.2, keypad)

    paper = 1.5 + frame * 0.8  # o papel do recibo saindo da impressora

    def printer(face, u, v, U, V):
        if face == 'top':
            return (30, 34, 46) if 1 < v < 2 else (60, 66, 82)  # fenda do papel
        return mix((44, 50, 66), (70, 76, 92), v / V)
    g.box(20, 25, 12, 17, H + 5, H + 8, printer)
    g.box(21, 24, 13, 13.6, H + 8, H + 8 + paper, lambda face, u, v, U, V: (250, 250, 246) if face != 'top' else (232, 232, 226))
    g.box(22, 23.4, 19, 20.4, H + 5, H + 11, lambda face, u, v, U, V: (150, 158, 176) if face != 'right' else (110, 118, 136))

    price = [(3, 1, 4), (5, 2, 0), (8, 0, 9), (1, 7, 5)][frame]

    def display(face, u, v, U, V):
        if face != 'front':
            return (36, 40, 52)
        if u < 0.7 or u > U - 0.7 or v < 0.7 or v > V - 0.7:
            return (24, 28, 38)  # moldura do visor
        c = mix((20, 110, 120), (50, 190, 190), v / V)
        # três dígitos em blocos (segmentos) que mudam a cada quadro
        for i, dgt in enumerate(price):
            cx = 2.2 + i * 2.6
            if cx - 0.8 < u < cx + 0.8 and 1.5 < v < 4.6:
                seg_on = {0: (1, 1, 1), 1: (0, 1, 0), 2: (1, 0, 1), 3: (1, 1, 1), 4: (0, 1, 0), 5: (1, 1, 1),
                          6: (1, 1, 1), 7: (1, 0, 0), 8: (1, 1, 1), 9: (1, 1, 1)}[dgt]
                row = 0 if v > 3.9 else (1 if v > 2.8 else 2)
                if seg_on[row] or abs(u - cx) > 0.5:
                    c = (200, 255, 245)
        return c
    g.box(17, 27, 20.4, 21.2, H + 11, H + 16.5, display)
    reg = g.finish(outline_color=(24, 30, 48, 110))
    img.alpha_composite(reg)
    return img


def mart_tv(part, wall='top', frame=0):
    """TV de tela plana de 2 sqm presa na parede: na de cima (wall='top', peças left/right, face sul) ou na da esquerda
    (wall='left', peças top/bottom, face leste). Moldura fina escura com o brilho na borda de cima, a barra prateada
    embaixo com o LED vermelho de stand-by respirando (pc.tv_led) e a tela desligada (pc.tv_off)."""
    img = canvas()
    off = 0 if part in ('left', 'top') else 32
    g0, g1 = 5, 59  # a TV inteira ao longo da parede (coordenadas de 2 sqm)
    h0, h1 = 8, 29
    W = g1 - g0
    l0, l1 = max(g0, off) - off, min(g1, off + 32) - off
    if off:
        l0 -= 1  # a 2ª peça começa 1 px antes: a parede do sqm dela é desenhada por cima da ponta da 1ª e abria um furo

    def front(u, v, U, V):
        gu = u + l0 + off - g0
        if wall == 'left':
            gu = W - 1 - gu  # na parede da esquerda a tela é vista de lado: a direita de quem olha é o norte
        if v <= 1:
            if gu == W - 6 and v == 1:
                return pc.tv_led(frame)  # LED de stand-by
            return (196, 202, 214) if v == 1 else (130, 136, 150)  # barra prateada
        if gu <= 0 or gu >= W - 1 or v >= V - 1:
            return (70, 74, 88) if v >= V - 1 else (20, 22, 28)  # moldura (a de cima pega luz)
        if gu == 1 or gu == W - 2 or v == V - 2 or v == 2:
            return (34, 36, 44)
        return pc.tv_off(gu - 2, v - 3, W - 4, V - 5)

    # sem a luz automática do box: a quina clara/escura dela entra na ponta de cada peça e marcava o meio da TV
    dark = lambda *a: (40, 44, 54)
    if wall == 'top':
        box(img, l0, l1, 30, 32, h0, h1, top=lambda *a: (70, 74, 88), south=front,
            east=dark if part == 'right' else None, light=False)
    else:
        box(img, 30, 32, l0, l1, h0, h1, top=lambda *a: (70, 74, 88), east=front,
            south=dark if part == 'bottom' else None, light=False)
    return img


def poster(kind):
    """Cartaz na parede de cima (fica no sqm da parede): moldura branca, fundo claro e a ilustração."""
    img = canvas()

    def face(u, v, U, V):
        if u in (0, U - 1) or v in (0, V - 1):
            return (250, 251, 253)
        if u in (1, U - 2) or v in (1, V - 2):
            return (176, 184, 200)
        su = u - v + V  # coluna da tela (a face sul sai inclinada)
        if kind == 'potion':
            c = mix((206, 232, 250), (240, 248, 255), v / V)
            if 4 <= v <= V - 6 and abs(su - (U // 2 + V // 2)) <= 3:
                c = (150, 80, 220) if v < V - 8 else (246, 246, 250)  # frasco e spray
                if abs(su - (U // 2 + V // 2)) == 3:
                    c = shade(c, 0.8)
            if v == 3 and 3 <= u <= U - 4:
                c = BLUE  # faixa do texto
        else:
            c = mix((255, 232, 210), (255, 246, 236), v / V)
            cx, cy = U // 2 + V // 2, V // 2 + 1
            d = math.hypot(su - cx, (v - cy) * 1.2)
            if d < 5.5:
                c = (40, 34, 44) if d > 4.6 or abs(v - cy) < 0.6 else ((226, 50, 62) if v > cy else (246, 246, 250))
                if d < 1.4:
                    c = (250, 250, 252)
            if v == 3 and 3 <= u <= U - 4:
                c = (226, 50, 62)
        return c
    box(img, 7, 25, 31, 32, 10, 28, south=face)
    return img


# ---------------------------------------------------------------- cantos chanfrados

ORIGIN = (110, 156)  # o mesmo ORIGIN do server/tools/mapgen/pokemart.py (o chão de fora segue o padrão por posição)
W, H = 15, 10


def corner_pieces():
    """Quinas chanfradas (uma parede só por quina), pisos divididos, telhado recortado e o layout (corner_walls)."""
    import corner_walls as cw
    return cw.Building(W, H, ORIGIN, chamfer=32).pieces(pc.ext_face, pc.int_face, pc.floor_tile(), roof)


# ---------------------------------------------------------------- lista

def entries():
    blue_theme()
    out = []

    def add(name, file, img, template, size=(2, 2), duration=200, attrs=None):
        out.append((name, file, img if isinstance(img, list) else [img], template, size, duration, attrs or {}))
    add('pokemart wall', 'ext_wall_h', pc.wall_h(pc.ext_face), pc.T_WALL_H)
    add('pokemart wall', 'ext_wall_v', pc.wall_v(pc.ext_face), pc.T_WALL_V)
    for kind in ('s', 'l', 'm', 'r'):
        add('pokemart window', 'ext_window_h_' + kind, pc.wall_h(pc.window_face(kind)), pc.T_WALL_H)
        add('pokemart window', 'ext_window_v_' + kind, pc.wall_v(pc.window_face(kind)), pc.T_WALL_V)
    add('glass wall', 'ext_glass_h', pc.wall_h(pc.ext_glass), pc.T_WALL_H)
    add('pokemart wall', 'ext_corner', pc.corner(pc.ext_face), pc.T_CORNER)
    add('pokemart wall', 'int_wall_h', pc.int_wall_h(pc.int_face), pc.T_WALL_H)
    add('pokemart wall', 'int_wall_v', pc.int_wall_v(pc.int_face), pc.T_WALL_V)
    add('pokemart wall', 'int_pole', pc.int_pole(pc.int_face), pc.T_POLE)
    for part, side in enumerate(('left', 'mid', 'right')):
        for stage in pc.DOOR_STAGES:
            add('automatic door', 'door_%s_%s' % (side, stage), pc.wide_door(stage, part), pc.T_DOOR)
    for file, img in pc.nine('pokemart roof', roof):
        add('pokemart roof', file.replace('pokemart_', ''), img, pc.T_ROOF, (1, 1))
    for col in ('left', 'mid', 'right'):
        # faixa de uma fileira: borda em cima e embaixo, e nas pontas
        edges = {'n': True, 's': True, 'w': col == 'left', 'e': col == 'right'}
        img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        for y in range(32):
            for x in range(32):
                img.putpixel((x, y), mat(x, y, edges)[:3] + (255,))
        add('entrance mat', 'entrance_mat_' + col, img, pc.T_CARPET, (1, 1))
    for part in ('left', 'mid', 'monitor', 'right', 'end'):
        add('shop counter', 'counter_' + part, pc.counter(part), pc.T_COUNTER)
    a, b = gondola()
    add('shop shelf', 'gondola_a', a, pc.T_COUNTER)
    add('shop shelf', 'gondola_b', b, pc.T_COUNTER)
    for i in range(2):
        add('shop shelf', 'wall_shelf_%d' % i, wall_shelf(i * 3), pc.T_COUNTER)
    for kind in ('potion', 'ball'):
        add('poster', 'poster_' + kind, poster(kind), pc.T_DECOR)
    for part in pc.LOGO_PARTS:  # o mesmo emblema do Centro, em azul
        add('pokeball emblem', 'wall_logo_' + part, pc.wall_logo(part), pc.T_DECOR, duration=90)
    # TVs de tela plana (2 sqm), desligadas: na parede de cima e na da esquerda
    for wall, parts in (('top', ('left', 'right')), ('left', ('top', 'bottom'))):
        for part in parts:
            add('flat screen tv', 'tv_%s_%s' % (wall, part), [mart_tv(part, wall, f) for f in range(pc.TV_FRAMES)],
                pc.T_DECOR, duration=250,
                attrs={'description': 'Use para ver os canais ao vivo.'})
    # escada azul (a mesma do Centro, com corrimão, guarda-corpo e frisos azuis e a borda dos degraus azul-clara)
    for piece in ('tl', 'tr', 'bl', 'br'):
        if piece in ('tl', 'tr'):
            add('stairs', 'stairs_up_' + piece, pc.stairs_up(piece), pc.T_STAIRS_UP, attrs={'floorchange': 'north'})
        else:
            add('stairs', 'stairs_up_' + piece, pc.stairs_up(piece), pc.T_SEAT)  # fileira de baixo: passável
        add('stairs', 'stairs_down_' + piece, pc.stairs_down(piece), pc.T_STAIRS_DOWN, (1, 1),
            attrs={'floorchange': 'down'})
        add('stair railing', 'stairs_rail_' + piece, pc.stairs_rail(piece), pc.T_DOOR)
        if piece in ('tr', 'br'):
            add('stair railing', 'stairs_up_rail_' + piece, pc.stairs_up_rail(piece), pc.T_DOOR)
    for side in ('left', 'right'):
        add('stair landing', 'stairs_landing_' + side, pc.stairs_landing(side), pc.T_DECOR)
    add('stair landing', 'stairs_landing_left_cut', pc.stairs_landing('left', cut=True), pc.T_DECOR)
    add('stairs', 'stairs_up_tl_side', pc.stairs_up('tl'), pc.T_SEAT)
    for variant in ('white', 'blue'):
        add('fridge', 'fridge_' + variant, fridge(variant), pc.T_COUNTER)
    for part, img in cubby_block().items():
        add('shop shelf', 'cubby_' + part, img, pc.T_COUNTER)  # estante de nichos de 2 sqm (peças a e b)
    add('cash register', 'counter_register', [counter_register(f) for f in range(REGISTER_FRAMES)], pc.T_COUNTER,
        duration=400)
    cut = corner_pieces()
    slivers = set(cut['layout']['slivers'])
    for (tx, ty), img in sorted(cut['walls'].items()):
        add('pokemart wall', 'corner_%d_%d' % (tx, ty), img, pc.T_SLIVER if (tx, ty) in slivers else pc.T_WALL_H)
    for (tx, ty), img in sorted(cut['grounds'].items()):
        add('pokemart floor', 'ground_%d_%d' % (tx, ty), img, pc.T_FLOOR, (1, 1))
        add('pokemart floor', 'upfloor_%d_%d' % (tx, ty), cut['uppers'][(tx, ty)], pc.T_FLOOR, (1, 1))
    for (tx, ty), img in sorted(cut['roofs'].items()):
        add('pokemart roof', 'roof_cut_%d_%d' % (tx, ty), img, pc.T_ROOF, (1, 1))
    json.dump(cut['layout'], open(os.path.join(OUT, 'layout.json'), 'w'), indent=1)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        if f.endswith('.png'):
            os.remove(os.path.join(OUT, f))
    items = [i for i in json.load(open(LIST, encoding='utf-8')) if not i['png'].startswith(PREFIX)]
    made = entries()  # também grava items/pokemart/layout.json (quinas chanfradas) para o mapgen
    for name, file, frames, template, size, duration, attrs in made:
        w, h = size
        sheet = Image.new('RGBA', (w * 32, h * 32 * len(frames)), (0, 0, 0, 0))
        for i, f in enumerate(frames):
            sheet.paste(f, (0, i * h * 32))
        sheet.save(os.path.join(OUT, file + '.png'))
        entry = {'name': name, 'png': PREFIX + file + '.png', 'duration': duration, 'template': template,
                 'size': [w, h], 'key': 'pokemart/' + file}
        if attrs:
            entry['attributes'] = attrs
        if file.startswith('wall_logo_'):
            entry['sync'] = True  # o brilho atravessa as 3 peças do emblema: todas no mesmo quadro
        items.append(entry)
    json.dump(items, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('%d sprites do PokéMart em items/pokemart; rode o import_items.py' % len(made))


if __name__ == '__main__':
    main()
