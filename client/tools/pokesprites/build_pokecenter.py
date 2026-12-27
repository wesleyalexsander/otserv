"""Desenha os sprites do Centro Pokémon moderno (paredes, vidro, porta automática, piso, tapete, telhado, escada e
móveis) e põe cada um no items.json com o item original que serve de modelo (atributos do .dat e do items.otb), para o
import_items.py importar.

As peças são caixas projetadas como o Tibia desenha: a altura h sobe para cima e para a esquerda (1 px de altura = 1 px
para a esquerda e 1 para cima), o sqm do item é o canto de baixo à direita de uma imagem 64x64. Paredes têm 32 de
altura e 8 de espessura, como a parede de mármore: a horizontal na borda de baixo do sqm (vê-se a face sul), a vertical
na borda da direita (vê-se a face leste).

Luz de cima e da esquerda: topo claro, face sul um pouco mais escura, face leste mais escura; as faces escurecem perto do
chão (oclusão), ganham um filete de brilho na quina de cima e os móveis deixam uma sombra suave no chão. As cores do
Centro: branco, vermelho e cinza claro.

  ext_*  fachada (linha de baixo e coluna da direita do prédio: a face visível fica do lado de fora)
  int_*  parede de dentro (linha de cima e coluna da esquerda: a face visível fica para dentro do salão)

Uso (na raiz do client):  python tools/pokesprites/build_pokecenter.py   (depois import_items.py e import_creatures.py)
"""
import json
import math
import os

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'items', 'pokecenter')
LIST = os.path.join(HERE, 'items.json')
PREFIX = 'tools/pokesprites/items/pokecenter/'
S, O = 64, 32  # imagem 64x64, sqm do item a partir de (32, 32)

# modelos (server id do item original)
T_WALL_H, T_WALL_V, T_POLE, T_CORNER = 1112, 1111, 1113, 1115
T_FLOOR, T_CARPET, T_ROOF = 406, 5569, 926
T_DOOR, T_COUNTER, T_DECOR = 1211, 1617, 5470
T_STAIRS_UP, T_STAIRS_DOWN = 1385, 411  # degraus que sobem para o norte e a abertura no andar de cima
T_SEAT = 7520  # passável, fixo e com elevação: dá para subir no sofá
# móveis que giram: o TFS só gira item que não seja "on bottom" (procura com getTopDownItem), então os modelos são
# um bloqueio simples fixo (921, flat roof) e um assento passável com elevação (1646, throne)
T_ROT_BLOCK, T_ROT_SEAT = 921, 1646
# lasca de parede das quinas chanfradas num sqm do salão: fixa e pisável, sem flag de chão (o modelo de tapete é borda de
# chão e era pintado junto com os pisos, antes dos itens, e ficava coberto: o piso parecia afundado)
T_SLIVER = 1336
CENTER_ORIGIN = (153, 114)  # o mesmo ORIGIN do server/tools/mapgen/pokecenter.py (o chão de fora segue a posição)
CENTER_W, CENTER_H = 15, 10

# paleta quente (estudo de cores de um Centro Pokémon de referência: creme em vez de branco frio e vermelho carmim)
RED = (202, 44, 53)
RED_DARK = (123, 17, 36)
RED_LIGHT = (238, 82, 82)
WHITE = (252, 244, 230)
CREAM = (246, 234, 218)
SILVER = (192, 198, 210)
SILVER_DARK = (118, 126, 142)
INK = (32, 31, 42)
K_TOP, K_SOUTH, K_EAST = 1.0, 0.93, 0.80


# ---------------------------------------------------------------- base

def clamp(v):
    return max(0, min(255, int(round(v))))


def shade(c, k):
    return tuple(clamp(v * k) for v in c[:3]) + (c[3] if len(c) > 3 else 255,)


def mix(a, b, t):
    t = max(0.0, min(1.0, t))
    out = tuple(clamp(a[i] + (b[i] - a[i]) * t) for i in range(3))
    return out + (a[3] if len(a) > 3 else 255,)


def rgba(c, a=255):
    return tuple(c[:3]) + (a,)


def noise(x, y, seed=0):
    """Ruído fixo por pixel em [-1, 1] (textura leve dos materiais)."""
    n = (x * 374761393 + y * 668265263 + seed * 2147483647) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFF) / 32767.5 - 1


def grain(c, x, y, amount=0.025, seed=0):
    return shade(c, 1 + amount * noise(x, y, seed))


def canvas():
    return Image.new('RGBA', (S, S), (0, 0, 0, 0))


def put(img, x, y, c):
    if c is None or not (0 <= x < img.width and 0 <= y < img.height):
        return
    if len(c) == 3:
        c = c + (255,)
    if c[3] >= 255:
        img.putpixel((x, y), c)
        return
    under = img.getpixel((x, y))
    a = c[3] / 255.0
    ua = under[3] / 255.0
    oa = a + ua * (1 - a)
    if oa <= 0:
        return
    col = tuple(clamp((c[i] * a + under[i] * ua * (1 - a)) / oa) for i in range(3))
    img.putpixel((x, y), col + (clamp(oa * 255),))


def lit(fn, k, bevel=True, ao=True):
    """Envolve a cor de uma face lateral com a luz: escurece perto do chão e clareia a quina de cima."""
    def wrapped(u, v, U, V):
        c = fn(u, v, U, V)
        if c is None:
            return None
        f = k
        if ao and V > 4:
            f *= 0.86 + 0.14 * min(1.0, v / max(1, V * 0.35))
        if bevel and v == V - 1 and not getattr(fn, 'flat', False):
            f *= 1.08  # face de parede (flat): sem clarear a linha de cima, o topo fica liso
        return shade(c, f) if len(c) < 4 or c[3] == 255 else rgba(shade(c, f), c[3])
    return wrapped


def lit_top(fn, bevel=True):
    bevel = bevel and not getattr(fn, 'flat', False)  # topo de parede: liso, sem a quina clara/escura
    """Topo: filete claro na borda da frente (sul) e da direita, borda de trás um pouco mais escura."""
    def wrapped(u, v, U, V):
        c = fn(u, v, U, V)
        if c is None:
            return None
        f = K_TOP
        if bevel and (v == V - 1 or u == U - 1):
            f *= 1.07
        elif bevel and v == 0:
            f *= 0.94
        return shade(c, f) if len(c) < 4 or c[3] == 255 else rgba(shade(c, f), c[3])
    return wrapped


def box(img, x0, x1, y0, y1, h0, h1, top=None, south=None, east=None, light=True):
    """Caixa [x0,x1) x [y0,y1) x [h0,h1) em coordenadas do sqm. Cada face recebe (u, v, largura, altura) e devolve a
    cor (ou None): sul = (x, h), leste = (y, h), topo = (x, y); v = 0 embaixo na sul/leste e em cima (norte) no topo.
    Com light, as faces passam pela iluminação (lit/lit_top)."""
    if light:
        top = lit_top(top) if top else None
        south = lit(south, K_SOUTH) if south else None
        east = lit(east, K_EAST) if east else None
    if east:
        for u in range(y0, y1):
            for v in range(h0, h1):
                put(img, O + x1 - 1 - v, O + u - v, east(u - y0, v - h0, y1 - y0, h1 - h0))
    if south:
        for u in range(x0, x1):
            for v in range(h0, h1):
                put(img, O + u - v, O + y1 - 1 - v, south(u - x0, v - h0, x1 - x0, h1 - h0))
    if top:
        for u in range(x0, x1):
            for v in range(y0, y1):
                put(img, O + u - h1, O + v - h1, top(u - x0, v - y0, x1 - x0, y1 - y0))


# sombras dos móveis no chão desligadas (pedido do usuário): nas peças lado a lado, como o balcão, a sombra de cada uma
# passava da ponta e se somava com a da vizinha, marcando uma linha escura em cada emenda
SHADOWS = False


def floor_shadow(img, x0, x1, y0, y1, spread=4, alpha=80):
    """Sombra suave no chão (h = 0) embaixo de um móvel, puxada para baixo e para a direita (luz de cima à esquerda)."""
    if not SHADOWS:
        return
    for ly in range(y0 - 1, y1 + spread):
        for lx in range(x0 - 1, x1 + spread):
            dx = max(x0 + 1 - lx, 0, lx - (x1 - 1 + spread // 2))
            dy = max(y0 + 1 - ly, 0, ly - (y1 - 1 + spread // 2))
            d = math.hypot(dx, dy)
            if d >= spread:
                continue
            a = alpha * (1 - d / spread) ** 1.5
            if a >= 1:
                put(img, O + lx, O + ly, (20, 16, 24, int(a)))


def outline(img, color=(34, 28, 38, 140)):
    src = img.copy()
    px = src.load()
    W, H = img.size
    for y in range(H):
        for x in range(W):
            if px[x, y][3] > 40:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < W and 0 <= ny < H and px[nx, ny][3] > 140:
                    put(img, x, y, color)
                    break
    return img


def circle(img, cx, cy, r, fn):
    for y in range(int(cy - r - 1), int(cy + r + 2)):
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
            if d <= r:
                put(img, x, y, fn(x + 0.5 - cx, y + 0.5 - cy, d))


def ball(img, cx, cy, r, flat=False):
    """Esfera vermelha e branca com brilho (emblema)."""
    def fn(dx, dy, d):
        if d > r - 1 or abs(dy) < max(0.7, r * 0.12):
            return INK + (255,)
        if d < r * 0.36:
            return INK + (255,) if d > r * 0.22 else (250, 250, 252, 255)
        base = RED if dy < 0 else (240, 242, 246)
        if flat:
            return base + (255,)
        k = 1.18 - 0.38 * ((dx + dy) / (2 * r) + 0.5)
        c = shade(base, k)
        hx, hy = dx + r * 0.38, dy + r * 0.45
        if hx * hx + hy * hy < (r * 0.22) ** 2 and dy < 0:
            c = mix(c, (255, 255, 255), 0.75)
        return c
    circle(img, cx, cy, r, fn)


# ---------------------------------------------------------------- faces das paredes

def panel_seam(u, period, offset=0):
    """0 = sem junta, -1 = sombra da junta, +1 = brilho logo depois."""
    m = (u + offset) % period
    return -1 if m == 0 else (1 if m == 1 else 0)


def ext_face(u, v, U, V):
    """Fachada: rodapé vermelho brilhante, painel branco com juntas, friso vermelho e cornija."""
    if v == 0:
        return RED_DARK
    if v <= 5:
        return mix(RED, RED_LIGHT, (v - 1) / 6)
    if v == 6:
        return (201, 179, 165)
    if v >= 30:
        return TOP_CREAM if v == 31 else (232, 218, 204)
    if v == 29:
        return RED_DARK
    if v == 28:
        return RED_LIGHT
    c = mix((232, 218, 204), WHITE, (v - 7) / 21)
    seam = panel_seam(u, 16)
    if seam < 0:
        c = shade(c, 0.9)
    elif seam > 0:
        c = shade(c, 1.04)
    return grain(c, u, v, 0.012, 3)


def lambri_color(t, k=1.0):
    """Cor do lambri (a faixa de baixo das paredes internas) no tom do prédio: RED_LIGHT clareado (rosado no Centro,
    azul-claro no PokéMart, que troca o RED_* no blue_theme); t = 0 embaixo a 1 em cima, k escurece (rodapé)."""
    c = mix(mix(RED_LIGHT, (255, 255, 255), 0.55), mix(RED_LIGHT, (255, 255, 255), 0.75), t)
    return shade(c, k) if k != 1.0 else c


def int_face(u, v, U, V):
    """Parede do salão vista de dentro: rodapé escuro, lambri rosado em painéis com régua, filete vermelho e a parede
    creme em painéis verticais (junta escura + brilho), escurecendo para baixo, com a moldura clara no alto. Os
    painéis e o degradê fazem a face ler como parede em pé (lisa e clara, parecia piso saindo do prédio)."""
    if v <= 1:
        return lambri_color(0.0, 0.62 if v == 0 else 0.74)  # rodapé
    seam = panel_seam(u, 8)
    if v <= 9:
        c = lambri_color((v - 2) / 7)
        return shade(c, 0.88) if seam < 0 else (shade(c, 1.04) if seam > 0 else c)
    if v == 10:
        return RED
    if v == 11:
        return RED_LIGHT
    if v >= 30:
        return TOP_CREAM if v == 31 else (232, 218, 204)  # moldura do alto (a mesma da fachada)
    c = mix((232, 218, 204), WHITE, (v - 12) / 17)  # o mesmo creme da fachada: o tom bate com as paredes da frente
    seam = panel_seam(u, 16, 4)
    if seam < 0:
        c = shade(c, 0.88)
    elif seam > 0:
        c = shade(c, 1.04)
    return grain(c, u, v, 0.015, 7)


# topo das paredes: creme uniforme (um degradê recomeçava em cada sqm e marcava uma linha em cada emenda, mais
# visível nas quinas chanfradas, que usam a mesma cor em corner_walls.Building.wall_top)
TOP_CREAM = (238, 228, 214)


def wall_top(u, v, U, V):
    """Topo das paredes: creme liso, sem filete branco nas bordas nem a quina clara/escura do lit_top (flat)."""
    return TOP_CREAM


def int_wall_top(u, v, U, V):
    """Topo das paredes internas (de cima e da esquerda): o mesmo creme liso das outras paredes."""
    return TOP_CREAM


wall_top.flat = int_wall_top.flat = True


FRAME = (180, 158, 146)  # caixilho creme com sombra rosada (paleta quente)
FRAME_LIGHT = (246, 234, 218)


def glass_color(u, v, y0, y1, seed=0, shadow=0.0):
    """Vidro transparente (dá para ver o lado de dentro): leve tom azulado com pouca opacidade, o brilho diagonal largo
    mais opaco (repete a cada 32 px, então os vidros vizinhos emendam sem corte) e a sombra do caixilho (shadow 0..1)
    escurecendo. Devolve RGBA."""
    d = (u + (v - y0) * 0.8 + seed * 11) % 32
    c, a = (42, 166, 199), 72  # ciano saturado
    if 5 <= d <= 14:
        k = 1 - abs(d - 9.5) / 4.5
        c, a = mix(c, (133, 255, 255), 0.7 * k), int(72 + 110 * k)  # brilho
    elif 17 <= d < 18.5:
        c, a = (200, 255, 255), 150
    if shadow:
        c, a = mix(c, (25, 118, 156), shadow), int(a + (170 - a) * shadow)
    return rgba(c, a)


def glass(u, v, x0, y0, x1, y1, alpha=235, frame=FRAME, seed=0):
    """Folha de vidro com caixilho fino (claro em cima/à esquerda, escuro embaixo/à direita) e a sombra que o caixilho
    joga no vidro."""
    if not (x0 <= u <= x1 and y0 <= v <= y1):
        return None
    if u == x0 or v == y1:
        return rgba(mix(frame, FRAME_LIGHT, 0.8))
    if u == x1 or v == y0:
        return rgba(shade(frame, 0.8))
    if v == y1 - 1:
        return glass_color(u, v, y0, y1, seed, 0.8)  # sombra do caixilho de cima
    return glass_color(u, v, y0, y1, seed, 0.35 if u == x0 + 1 else 0.0)


WIN_Y0, WIN_Y1 = 8, 27  # faixa de vidro das janelas (a verga é o friso vermelho da fachada)


def window_face(kind):
    """Janela em fita (kind: s = sozinha, l = começo, m = meio, r = fim): os vidros dos vizinhos emendam num pano
    contínuo com um montante fino na emenda de cada sqm; só as pontas têm o batente largo. Peitoril claro com sombra embaixo e
    verga escura logo abaixo do friso vermelho."""
    start = kind in ('s', 'l')
    end = kind in ('s', 'r')

    def fn(u, v, U, V):
        x0 = 3 if start else 0
        x1 = U - 4 if end else U - 1
        if v == WIN_Y0 - 1 and (x0 - 1 <= u <= x1 + 1):
            return (250, 251, 253)  # peitoril pegando luz
        if v == WIN_Y0 - 2 and (x0 - 1 <= u <= x1 + 1):
            return (150, 158, 174)  # sombra do peitoril
        if not (x0 <= u <= x1 and WIN_Y0 <= v <= WIN_Y1):
            return ext_face(u, v, U, V)
        if (start and u <= x0 + 1) or (end and u >= x1 - 1):
            return FRAME_LIGHT if (start and u == x0) else (shade(FRAME, 0.82) if end and u == x1 else FRAME)
        if v >= WIN_Y1 - 1:
            return FRAME if v == WIN_Y1 else shade(FRAME, 0.8)  # verga
        if v <= WIN_Y0:
            return shade(FRAME, 0.9)
        if u == 0:
            return FRAME  # montante na emenda com o vizinho
        if u == 1:
            return FRAME_LIGHT
        if v == WIN_Y1 - 2:
            return glass_color(u, v, WIN_Y0, WIN_Y1, 0, 0.8)  # sombra da verga no vidro
        return glass_color(u, v, WIN_Y0, WIN_Y1, 0, 0.35 if u == 2 or (start and u == x0 + 2) else 0.0)
    fn.flat = True
    return fn


ext_face.flat = int_face.flat = True  # faces de parede: a linha de cima no creme do topo, sem clarear (lit)


def ext_window(u, v, U, V):
    return window_face('s')(u, v, U, V)


def ext_glass(u, v, U, V):
    """Pano de vidro de piso a teto dos lados da porta: travessa no meio, montantes nas pontas."""
    if v <= 2 or v >= 28:
        return ext_face(u, 0 if v == 0 else (3 if v <= 2 else v), U, V)
    if u in (0, U - 1) or v in (3, 27):
        return FRAME_LIGHT if (u == 0 or v == 27) else shade(FRAME, 0.82)
    if u in (1, U - 2) or v in (15, 16):
        return FRAME if v != 16 else FRAME_LIGHT
    if v in (26, 14):
        return glass_color(u, v, 3, 27, 5, 0.8)
    return glass_color(u, v, 3, 27, 5, 0.35 if u == 2 else 0.0)


ext_glass.flat = True


# ---------------------------------------------------------------- paredes

H_BOX = (0, 32, 24, 32)  # x0, x1, y0, y1 da parede horizontal
V_BOX = (24, 32, 0, 32)  # e da vertical
INT_THICK = 8  # espessura das paredes de cima e da esquerda (a mesma das outras; o usuário não quis parede fina)


def int_wall_h(face):
    img = canvas()
    box(img, 0, 32, 32 - INT_THICK, 32, 0, 32, top=int_wall_top, south=face)
    return img


def int_wall_v(face):
    img = canvas()
    box(img, 32 - INT_THICK, 32, 0, 32, 0, 32, top=int_wall_top, east=face)
    return img


def int_pole(face):
    img = canvas()
    box(img, 32 - INT_THICK, 32, 32 - INT_THICK, 32, 0, 32, top=int_wall_top, south=face, east=face)
    return img


def wall_h(face):
    img = canvas()
    x0, x1, y0, y1 = H_BOX
    box(img, x0, x1, y0, y1, 0, 32, top=wall_top, south=face)
    return img


def wall_v(face):
    img = canvas()
    x0, x1, y0, y1 = V_BOX
    box(img, x0, x1, y0, y1, 0, 32, top=wall_top, east=face)
    return img


def corner(face):
    img = canvas()
    x0, x1, y0, y1 = V_BOX
    box(img, x0, x1, y0, y1, 0, 32, top=wall_top, east=face)
    x0, x1, y0, y1 = H_BOX
    box(img, x0, x1, y0, y1, 0, 32, top=wall_top, south=face)
    return img


def pole(face):
    img = canvas()
    box(img, 24, 32, 24, 32, 0, 32, top=wall_top, south=face, east=face)
    return img


# ---------------------------------------------------------------- porta automática larga (3 sqm)

DOOR_W = 96


def wide_door_face(t, part):
    """Face sul de uma das 3 peças (0 = esquerda) da porta larga com abertura t (0 fechada, 1 aberta): travessa
    vermelha com faixa de luz, batentes cromados e duas folhas de vidro que deslizam para os lados e somem atrás dos
    batentes (a animação usa os quadros de DOOR_STAGES)."""
    slide = 36
    half = DOOR_W // 2 - 3  # largura de cada folha
    left_end = DOOR_W // 2 - 1 - int(round(slide * t))
    right_start = DOOR_W // 2 + int(round(slide * t))

    def fn(u, v, U, V):
        g = part * 32 + u
        if v >= 25:
            if v == 25:
                return RED_DARK
            if v == 31:
                return TOP_CREAM
            if v == 27:
                return (255, 214, 216)  # faixa de luz da travessa
            if part == 2 and u in (25, 26) and v in (29, 30):
                return (90, 230, 120) if t > 0 else (255, 120, 110)
            return RED if v < 30 else RED_LIGHT
        if g <= 1 or g >= DOOR_W - 2:
            return shade(SILVER, 1.12) if g in (0, DOOR_W - 2) else SILVER_DARK
        hit = None
        if 2 <= g <= left_end:
            # a folha inteira vai de left_end - half até left_end; a parte além do batente fica escondida
            hit = glass(g, v, max(2, left_end - half), 0, left_end, 24, alpha=175, seed=0)
            if 9 <= v <= 16 and g == left_end - 2:
                hit = shade(SILVER, 0.85 if v % 2 else 1.1)  # puxador acompanha a folha
        elif right_start <= g <= DOOR_W - 3:
            hit = glass(g, v, right_start, 0, min(DOOR_W - 3, right_start + half), 24, alpha=175, seed=5)
            if 9 <= v <= 16 and g == right_start + 2:
                hit = shade(SILVER, 0.85 if v % 2 else 1.1)
        if hit is None and v == 0:
            return (140, 146, 158)  # trilho no chão
        return hit
    fn.flat = True
    return fn


DOOR_STAGES = ['closed', 's1', 's2', 'open']  # quadros da animação da porta (o script anda um por vez)


def wide_door(stage, part):
    img = canvas()
    x0, x1, y0, y1 = H_BOX
    t = DOOR_STAGES.index(stage) / (len(DOOR_STAGES) - 1)
    box(img, x0, x1, y0, y1, 0, 32, top=wall_top, south=wide_door_face(t, part))
    return img


# ---------------------------------------------------------------- piso, tapete, telhado

def floor_tile():
    """Porcelanato claro em placa inteira (uma por sqm): rejunte com volume só nas bordas, leve variação de tom e o
    reflexo suave da luz em diagonal."""
    img = Image.new('RGBA', (32, 32))
    for y in range(32):
        for x in range(32):
            if x == 0 or y == 0:
                c = (205, 201, 195)
            elif x == 31 or y == 31:
                # borda da placa quase no tom dela: com um tom médio o rejunte tinha 2 px e, no cruzamento das 4 placas,
                # virava um quadradinho mais escuro (bolinha) em vez de continuar as linhas; vem antes do brilho, que
                # também cortava a linha
                c = (241, 239, 234)
            elif x == 1 or y == 1:
                c = (252, 251, 249)
            else:
                c = mix((247, 245, 241), (238, 236, 231), (x + y) / 62)
                c = grain(c, x, y, 0.01, 11)
                band = (x + y) - 26
                if -3 <= band <= 2 and 3 < x < 29 and 3 < y < 29:
                    c = mix(c, (255, 255, 255), 0.5 - 0.1 * abs(band + 0.5))
                elif (x + y) in (14, 15) and x > 3 and y > 3:
                    c = mix(c, (255, 255, 255), 0.25)
            img.putpixel((x, y), c[:3] + (255,))
    return img


def nine(name, draw):
    """As 9 peças (cantos, bordas e meio) de algo que forma retângulos: draw(x, y, edges) -> cor."""
    pieces = []
    for row in ('top', 'mid', 'bottom'):
        for col in ('left', 'mid', 'right'):
            img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
            edges = {'n': row == 'top', 's': row == 'bottom', 'w': col == 'left', 'e': col == 'right'}
            for y in range(32):
                for x in range(32):
                    c = draw(x, y, edges)
                    if c:
                        img.putpixel((x, y), c[:3] + ((c[3],) if len(c) == 4 else (255,)))
            pieces.append(('%s_%s_%s' % (name.replace(' ', '_'), row, col), img))
    return pieces


def edge_dist(x, y, e):
    d = 99
    if e['n']:
        d = min(d, y)
    if e['s']:
        d = min(d, 31 - y)
    if e['w']:
        d = min(d, x)
    if e['e']:
        d = min(d, 31 - x)
    return d


def carpet(x, y, e):
    """Tapete de veludo: borda escura com friso branco e o miolo com trama."""
    d = edge_dist(x, y, e)
    if d == 0:
        return (120, 24, 32)
    if d == 1:
        return (156, 32, 42)
    if d == 3:
        return (244, 222, 224)
    if d <= 4:
        return (178, 38, 48)
    c = (200, 44, 54) if (x + y) % 2 else (192, 40, 50)
    if (x * 3 + y) % 7 == 0:
        c = (212, 52, 62)
    return grain(c, x, y, 0.03, 13)


# o telhado para antes da parede de fora na direita e embaixo (8 px, a espessura dela no último sqm): assim o topo dela
# aparece como borda creme, igual ao das paredes de cima e da esquerda (que ficam fora do telhado)
ROOF_INSET = 8


def roof_dist(x, y, e):
    """Distância até a borda do telhado no sqm (negativa = fora: transparente), com o recuo da direita e de baixo."""
    d = 99
    if e['n']:
        d = min(d, y)
    if e['w']:
        d = min(d, x)
    if e['s']:
        d = min(d, 31 - ROOF_INSET - y)
    if e['e']:
        d = min(d, 31 - ROOF_INSET - x)
    return d


def roof(x, y, e):
    """Telhado de manta vermelha com emendas e uma linha escura na borda (sem as faixas claras do rufo)."""
    d = roof_dist(x, y, e)
    if d < 0:
        return None
    if d == 0:
        return (130, 26, 34)
    c = mix((214, 56, 64), (196, 44, 52), (y % 8) / 8)
    if y % 8 == 0:
        c = (170, 36, 44)
    elif y % 8 == 1:
        c = (232, 88, 94)
    return grain(c, x, y, 0.02, 17)


AC_FRAMES = 4  # quadros do giro do ventilador (cada quadro gira 1/4 do espaço entre duas pás)
AC_K = 4  # o ar-condicionado é desenhado em 4x e reduzido (bordas e detalhes finos)

# medidas de cada tamanho: caixa (x0, x1, y0, y1), altura, ventiladores (centro x, centro y, raio, pás), canos
AC_SPECS = {
    'small': dict(box=(9, 23, 11, 25), h=8, fans=[(16, 18, 5.2, 4)], pipes=False),
    'medium': dict(box=(6, 26, 8, 26), h=10, fans=[(16, 17, 7.4, 4)], pipes=True),
    'tall': dict(box=(8, 24, 10, 26), h=22, fans=[(16, 18, 6.3, 3)], pipes=False),
    'large': dict(box=(4, 60, 9, 27), h=12, fans=[(18, 18, 7.8, 4), (46, 18, 7.8, 4)], pipes=True),
}


def ac(kind, frame, part=None):
    """Ar-condicionado do telhado em 3D com z-buffer, desenhado em 4x: gabinete de metal com quinas chanfradas e
    gradiente, apoiado em trilhos (vão de sombra embaixo); venezianas com profundidade nas laterais; placa e LED na
    frente; ventilador(es) embutido(s) num aro saliente, pás curvas girando com rastro e a grade de arame por cima;
    canos de cobre descendo até o telhado. large = 2 sqm (peça left/right)."""
    K = AC_K
    spec = AC_SPECS[kind]
    off = 0 if part != 'right' else 32
    W = S * K
    hi = Image.new('RGBA', (W, W), (0, 0, 0, 0))
    px = hi.load()
    zbuf = {}
    x0, x1, y0, y1 = spec['box']
    H = spec['h']
    lift = 1.5  # trilhos de apoio
    step = 1.0 / K

    def plot(x, y, h, c):
        if not off - 0.75 <= x < off + 32.75:
            return  # a peça só desenha o próprio sqm (large), com sobra de 3/4 px para a emenda fechar
        sx, sy = int((O + x - off - h) * K), int((O + y - h) * K)
        if 0 <= sx < W and 0 <= sy < W:
            depth = x + y + h
            if zbuf.get((sx, sy), -1e9) <= depth:
                zbuf[(sx, sy)] = depth
                px[sx, sy] = c[:3] + (255,)

    def frange(a, b, s=step):
        v = a
        while v < b:
            yield v
            v += s

    metal_top = (228, 232, 238)
    metal_side = (196, 201, 211)

    def side_color(t, slats=True, vpos=0.0, k=1.0):
        # t = altura relativa (0 embaixo); venezianas: lâmina clara em cima, fresta escura embaixo
        c = mix(shade(metal_side, 0.85), metal_side, t)
        if slats and 0.12 < t < 0.9:
            ph = (vpos * 0.9) % 2.2
            if ph < 0.45:
                c = (88, 94, 108)  # fresta
            elif ph < 0.8:
                c = shade(c, 1.12)  # borda de cima da lâmina
        return shade(c, k)

    # trilhos de apoio
    for rx in (x0 + 2, x1 - 3):
        for x in frange(rx, rx + 1.5):
            for y in frange(y0 + 1, y1 - 1):
                for h in frange(0, lift):
                    plot(x, y, h, (70, 74, 86))
    # gabinete: faces sul e leste (venezianas), topo
    hb = lift
    for x in frange(x0, x1):
        for h in frange(hb, hb + H):
            t = (h - hb) / H
            plot(x, y1, h, side_color(t, True, h, 0.95))
    for y in frange(y0, y1):
        for h in frange(hb, hb + H):
            t = (h - hb) / H
            plot(x1, y, h, side_color(t, True, h, 0.82))
    top_h = hb + H
    fans = spec['fans']
    for x in frange(x0, x1):
        for y in frange(y0, y1):
            if any(math.hypot(x - fx, y - fy) < R + 0.2 for fx, fy, R, _ in fans):
                continue  # o ventilador fica rebaixado dentro do aro
            edge = min(x - x0, x1 - x, y - y0, y1 - y)
            c = metal_top
            if edge < 0.6:
                c = (250, 251, 253)  # quina chanfrada pegando luz
            elif edge < 1.1:
                c = shade(metal_top, 0.92)
            c = grain(c, int(x * 3), int(y * 3), 0.012, 19)
            plot(x, y, top_h, c)
    # placa e LED na frente (face sul)
    for x in frange(x0 + 2, min(x1 - 2, x0 + 9)):
        for h in frange(hb + H * 0.55, hb + H * 0.55 + 2.2):
            plot(x, y1 + 0.01, h, (48, 52, 64) if h < hb + H * 0.55 + 1.8 else (120, 126, 140))
    led_x = x1 - 2.5
    for x in frange(led_x, led_x + 1):
        for h in frange(hb + H * 0.6, hb + H * 0.6 + 1):
            plot(x, y1 + 0.02, h, (120, 255, 150) if frame % 2 == 0 else (50, 130, 76))
    # canos de cobre descendo pelo lado leste até o telhado
    if spec['pipes']:
        for i, (py, r) in enumerate(((y0 + 4, 0.8), (y0 + 7, 0.6))):
            for h in frange(0, hb + H * 0.5):
                for a in range(24):
                    ang = a / 24 * 2 * math.pi
                    nx, ny = math.cos(ang), math.sin(ang)
                    k = 0.75 + 0.35 * max(0.0, -nx * 0.6 - ny * 0.6 + 0.4)
                    plot(x1 + 1.2 + nx * r, py + ny * r, h, shade((196, 118, 66), k))
            for x in frange(x1, x1 + 1.3):
                for a in range(12):
                    ang = a / 12 * 2 * math.pi
                    plot(x, py + math.cos(ang) * r, hb + H * 0.5 + math.sin(ang) * r, (214, 136, 80))
    # ventiladores
    for fx, fy, R, blades in spec['fans']:
        bstep = 2 * math.pi / blades
        rot = frame * bstep / AC_FRAMES
        # parede interna do rebaixo (a de trás aparece entre o aro e o fundo)
        for a in range(int(2 * math.pi * R * K * 2)):
            ang = a / (R * K * 2)
            for h in frange(top_h - 1.7, top_h + 0.01, 0.25):
                k = 0.55 + 0.25 * (h - (top_h - 1.7)) / 1.7
                plot(fx + math.cos(ang) * R, fy + math.sin(ang) * R, h, shade((120, 126, 140), k))
        # fundo escuro rebaixado
        for x in frange(fx - R, fx + R):
            for y in frange(fy - R, fy + R):
                d = math.hypot(x - fx, y - fy)
                if d <= R:
                    plot(x, y, top_h - 1.6, (22, 24, 30))
        # pás curvas (com rastro do giro)
        for x in frange(fx - R, fx + R):
            for y in frange(fy - R, fy + R):
                d = math.hypot(x - fx, y - fy)
                if d < 1.4 or d > R - 0.7:
                    continue
                a = (math.atan2(y - fy, x - fx) - rot - d * 0.09) % bstep
                width = bstep * (0.22 + 0.12 * d / R)
                if a < width:
                    k = 0.8 + 0.4 * (1 - a / width)
                    plot(x, y, top_h - 0.8, shade((112, 120, 136), k))
                elif a < width + bstep * 0.12:
                    plot(x, y, top_h - 0.9, (52, 56, 66))  # rastro
        # eixo
        for x in frange(fx - 1.4, fx + 1.4):
            for y in frange(fy - 1.4, fy + 1.4):
                d = math.hypot(x - fx, y - fy)
                if d <= 1.4:
                    plot(x, y, top_h - 0.4, (210, 214, 222) if d < 0.8 else (120, 126, 140))
        # aro saliente
        for a in range(int(2 * math.pi * R * K * 2)):
            ang = a / (R * K * 2)
            for rr in frange(R - 0.6, R + 0.6):
                x, y = fx + math.cos(ang) * rr, fy + math.sin(ang) * rr
                k = 0.85 + 0.3 * max(0.0, -math.cos(ang) * 0.7 - math.sin(ang) * 0.7)
                plot(x, y, top_h + 0.6, shade((150, 156, 170), k))
        # grade de arame: anéis e raios
        for ring in (R * 0.35, R * 0.62, R * 0.86):
            for a in range(int(2 * math.pi * ring * K * 2)):
                ang = a / (ring * K * 2)
                plot(fx + math.cos(ang) * ring, fy + math.sin(ang) * ring, top_h + 0.3, (172, 178, 190))
        for sp in range(4):
            ang = sp * math.pi / 2 + math.pi / 4
            for rr in frange(1.4, R):
                plot(fx + math.cos(ang) * rr, fy + math.sin(ang) * rr, top_h + 0.3, (160, 166, 178))

    img = hi.resize((S, S), Image.LANCZOS)
    data = img.load()
    for yy in range(S):
        for xx in range(S):
            r_, g_, b_, a_ = data[xx, yy]
            data[xx, yy] = (r_, g_, b_, 255) if a_ >= 130 else (0, 0, 0, 0)
    out = canvas()
    lx0, lx1 = max(x0, off) - off, min(x1, off + 32) - off
    floor_shadow(out, lx0, lx1, y0, y1, 4, 70)
    out.alpha_composite(img)
    # a unidade grande é cortada em 2 peças: sem contorno, senão aparece uma linha na emenda
    return out if kind == 'large' else outline(out, (30, 30, 40, 120))


# ---------------------------------------------------------------- escada (2 sqm lado a lado, branca e vermelha)

STEPS = 16  # degraus da escada inteira (4 px de piso e 2 px de espelho cada)
STAIR_W, STAIR_L = 64, 64  # 2 sqm de largura e 2 de comprimento
RAIL_WALL = 4  # espessura da mureta
PIECES = {'tl': (0, 0), 'tr': (1, 0), 'bl': (0, 1), 'br': (1, 1)}


def rail_height(gy):
    """Altura do chão do guarda-corpo na linha gy: rampa contínua acompanhando a escada (corrimão liso)."""
    return (STAIR_L - gy) / 2 + 1


def stair_height(gy):
    """Altura do degrau na linha gy da escada inteira (0 = topo, ao norte; STAIR_L = pé, ao sul)."""
    j = int((STAIR_L - 1 - gy) // 4)
    return 2 * (j + 1)


GOLD = (232, 184, 74)
GOLD_LIGHT = (255, 226, 140)
COOL_SHADOW = (150, 162, 192)  # sombra azulada embaixo dos degraus (como nas referências)


def banister(img, path, off, axis, r=2.4, wall=True):
    """Corrimão vermelho grosso e arredondado (tubo) sobre uma mureta vermelha maciça, desenhado ponto a ponto com
    z-buffer. path = [(x, y, h)] do centro do tubo em coordenadas da escada inteira, bem denso; axis = 'y' (corre
    norte-sul) ou 'x' (corre leste-oeste)."""
    ox, oy = off
    zb = {}

    def plot(x, y, h, c):
        sx, sy = int(math.floor(O + x - ox - h)), int(math.floor(O + y - oy - h))
        if not (0 <= sx < S and 0 <= sy < S):
            return
        d = x + y + h
        if zb.get((sx, sy), -1e9) <= d:
            zb[(sx, sy)] = d
            img.putpixel((sx, sy), c[:3] + (255,))

    def tube_color(ca, sa):
        # ca/sa: direção da normal no corte (lado de fora / para cima)
        k = 0.62 + 0.5 * max(0.0, -0.55 * ca + 0.83 * sa)
        c = shade(RED, k)
        if sa > 0.55 and ca < 0.1:
            c = mix(c, (255, 255, 255), 0.4)  # brilho no alto do tubo (segue a cor do RED)
        return c

    for x, y, h in path:
        if not (ox - 1 <= x < ox + 33 and oy - 1 <= y < oy + 33):
            continue
        if wall:
            v = 0.0
            while v < h:
                # mureta: face de fora branca (parede do centro) com friso vermelho logo abaixo do tubo
                c = (232, 235, 242) if v < h - r - 1.2 else shade(RED, 0.94)
                c = shade(c, 0.86 + 0.14 * v / max(1.0, h))
                if axis == 'y':
                    plot(x + r * 0.8, y, v, c)
                    plot(x - r * 0.8, y, v, shade(c, 0.82))
                else:
                    plot(x, y + r * 0.8, v, c)
                v += 0.5
        for a in range(20):
            ang = a / 20 * 2 * math.pi
            ca, sa = math.cos(ang), math.sin(ang)
            if axis == 'y':
                plot(x + ca * r, y, h + sa * r, tube_color(ca, sa))
            else:
                plot(x, y + ca * r, h + sa * r, tube_color(-ca, sa))


def stair_banister_path(side):
    """Centro do corrimão ao longo da escada: sobe com os degraus e, nos últimos sqm, abre para fora e desce num
    arco (como as referências)."""
    pts = []
    cx0 = 2.4 if side == 'left' else STAIR_W - 2.4
    gy = 0.0
    while gy <= STAIR_L - 0.25:
        h = rail_height(gy) + 6
        x = cx0
        flare_start = STAIR_L - 12
        if gy > flare_start:
            t = (gy - flare_start) / 12
            x = cx0 + (-1 if side == 'left' else 1) * 4 * t * t
            h = h - 3 * t * t
        pts.append((x, gy, h))
        gy += 0.25
    return pts


def railing_strip(img, gx0, gx1, gy0, gy1, base, off, posts):
    """Guarda-corpo em coordenadas da escada inteira (off = canto do sqm da peça): mureta branca com friso vermelho e
    corrimão vermelho em tubo sobre colunas cromadas; base(gy) = altura do chão naquela linha. Desenhado ponto a ponto
    em passos de 1/4 de pixel ao longo da rampa, para a mureta e o tubo saírem lisos (sem degraus nem tracejado)."""
    ox, oy = off
    wall_h = 8

    def plot(x, y, h, c):
        put(img, int(math.floor(O + x - ox - h)), int(math.floor(O + y - oy - h)), c)

    def wall_color(v, top):
        if v >= top - 1:
            return RED
        if v >= top - 2:
            return RED_LIGHT
        return mix((216, 220, 228), WHITE, v / max(1.0, top))

    sub_steps = 4
    # mureta: face leste e topo, de trás (norte) para a frente (sul)
    for k in range((gy1 - gy0) * sub_steps):
        gy = gy0 + k / sub_steps
        if not oy <= gy < oy + 32:
            continue
        top = base(gy) + wall_h
        v = 0.0
        while v <= top:
            plot(gx1 - 0.01, gy, v, wall_color(v, top))
            v += 0.5
        x = gx0
        while x < gx1:
            plot(x, gy, top, (252, 252, 254) if x > gx1 - 1 else (244, 234, 220))
            x += 0.5
    # ponta da frente da mureta (face sul)
    if oy <= gy1 - 1 < oy + 32:
        top = base(gy1 - 1) + wall_h
        x = gx0
        while x < gx1:
            v = 0.0
            while v <= top:
                plot(x, gy1 - 0.01, v, shade(wall_color(v, top), 0.95))
                v += 0.5
            x += 0.5
    cx = (gx0 + gx1) / 2
    # colunas cromadas
    for gy in posts:
        if gy0 <= gy < gy1 and oy <= gy < oy + 32:
            top = base(gy) + wall_h
            v = top
            while v <= top + 5:
                plot(cx - 0.5, gy, v, shade(SILVER, 1.15))
                plot(cx + 0.5, gy, v, SILVER_DARK)
                v += 0.5
    # tubo do corrimão: 3 linhas na tela (brilho em cima, vermelho, sombra embaixo)
    for k in range((gy1 - gy0) * sub_steps):
        gy = gy0 + k / sub_steps
        if not oy <= gy < oy + 32:
            continue
        h = base(gy) + wall_h + 6
        sx = int(math.floor(O + cx - ox - h))
        sy = int(math.floor(O + gy - oy - h))
        for dx in (-1, 0, 1):
            put(img, sx + dx, sy - 1, mix(RED_LIGHT, (255, 255, 255), 0.45))
            put(img, sx + dx, sy, RED)
            put(img, sx + dx, sy + 1, RED_DARK)


def newel(img, gx, gy, base, off):
    """Pilar do pé da escada: branco com tampa vermelha."""
    lx, ly = gx - off[0], gy - off[1]
    if not (0 <= lx < 32 and 0 <= ly < 32):
        return
    b = int(round(base(gy)))
    box(img, lx, lx + 5, ly - 4, ly + 1, 0, b + 15,
        top=lambda u, v, U, V: RED_LIGHT if u == 0 or v == 0 else RED,
        south=lambda u, v, U, V: RED if v >= V - 2 else mix((226, 212, 198), WHITE, v / V),
        east=lambda u, v, U, V: RED if v >= V - 2 else (212, 216, 224))


def stairs_up(piece):
    """Uma das 4 peças da escada (2 de largura x 2 de comprimento) que sobe para o norte: degraus brancos com focinho
    vermelho numa superfície só (as peças são cortes da mesma escada) e guarda-corpo dos dois lados. A fileira de
    baixo é passável e elevada (o personagem já sobe), a de cima leva ao andar de cima."""
    img = canvas()
    col, row = PIECES[piece]
    off = (col * 32, row * 32)
    gx0, gx1 = RAIL_WALL, STAIR_W - RAIL_WALL
    lx0, lx1 = max(gx0, off[0]) - off[0], min(gx1, off[0] + 32) - off[0]
    if col == 0:
        # o corrimão da esquerda fica a oeste dos degraus, mais longe de quem olha: vem antes (e por baixo de quem
        # sobe); o da direita é o item stairs_up_rail_* (por cima)
        banister(img, stair_banister_path('left'), off, 'y')
    for i in range(STEPS - 1, -1, -1):  # do degrau de cima (longe) para o de baixo (perto)
        gy0, gy1 = STAIR_L - 4 * (i + 1), STAIR_L - 4 * i
        if not (off[1] <= gy0 < off[1] + 32):
            continue
        y0, y1 = gy0 - off[1], gy1 - off[1]
        h1 = 2 * (i + 1)

        def tread(u, v, U, V, i=i):
            if v >= V - 1:
                return GOLD_LIGHT  # borda dourada do degrau pegando luz
            c = (250, 242, 228) if v < V - 2 else (238, 226, 210)
            return grain(c, u + lx0 + off[0], v + i * 4, 0.012, 23)

        def riser(u, v, U, V):
            # espelho inteiro e opaco: a parte de baixo fica escondida pelo degrau da frente (desenhado depois)
            if v == V - 1:
                return GOLD  # focinho dourado
            return COOL_SHADOW if v == V - 2 else (176, 186, 210)
        box(img, lx0, lx1, y0, y1, 0, h1, top=tread, south=riser, light=False)
    return img


def stairs_up_rail(piece):
    """Guarda-corpo da direita da escada (peças tr e br) como item próprio que fica por cima do personagem: ele está
    a leste dos degraus, mais perto de quem olha, então cobre quem sobe por esse lado."""
    img = canvas()
    col, row = PIECES[piece]
    off = (col * 32, row * 32)
    banister(img, stair_banister_path('right'), off, 'y')
    return img


def stairs_landing(part, cut=False):
    """Patamar maciço atrás da escada, encostado na parede do fundo: o topo fica na altura do andar de cima. cut: a peça
    da esquerda no sqm da quina chanfrada, com o topo recortado pela diagonal (até o meio da parede), para a escada
    encostar na parede chanfrada sem o patamar aparecer do lado de fora."""
    img = canvas()
    top = lambda u, v, U, V: None if cut and u + v < 30 else TOP_CREAM

    def face(u, v, U, V):
        if v >= V - 2:
            return RED if v == V - 2 else RED_LIGHT
        if v <= 1:
            return lambri_color(0.0, 0.62)  # rodapé no tom do lambri das paredes
        c = mix((232, 218, 204), WHITE, v / V)  # o creme das paredes
        if panel_seam(u + (0 if part == 'left' else 32), 16) < 0:
            c = shade(c, 0.92)
        return grain(c, u, v, 0.01, 67)
    box(img, 0, 32, 0, 32, 0, 32, top=top, south=face, east=face if part == 'right' else None)
    return img


def stairs_down(piece):
    """Abertura 2x2 da escada no andar de cima com profundidade: para cada pixel, o raio de visão (que desce para cima
    e para a esquerda) bate nos degraus que descem para o sul, no espelho de um degrau ou nas paredes do poço; quanto
    mais fundo, mais escuro. Desenhada em 4x e reduzida."""
    K = 4
    col, row = PIECES[piece]
    ox, oy = col * 32, row * 32
    hi = Image.new('RGBA', (32 * K, 32 * K))
    for py in range(32 * K):
        for px_ in range(32 * K):
            X0, Y0 = ox + (px_ + 0.5) / K, oy + (py + 0.5) / K
            prev_j = None
            c = (40, 40, 48)
            d = 0.0
            while d < 70:
                x, y, h = X0 - d, Y0 - d, -d
                if x < 0:
                    c = grain((218, 222, 229), int(y * 2), int(d * 2), 0.02, 71)
                    break
                if y < 0:
                    c = grain((230, 233, 239), int(x * 2), int(d * 2), 0.02, 73)
                    break
                j = min(STEPS - 1, int(y // 4))
                top = -2 * (j + 1)
                if h <= top:
                    if prev_j is not None and prev_j != j:
                        c = GOLD if h > top - 0.6 else COOL_SHADOW  # espelho
                    else:
                        front = 4 * (j + 1) - y
                        c = GOLD_LIGHT if front < 0.8 else ((250, 251, 253) if front < 1.6 else (236, 238, 243))
                    break
                prev_j = j
                d += 0.25
            k = 1 - 0.45 * min(1.0, d / 40)
            hi.putpixel((px_, py), shade(c, k)[:3] + (255,))
    return hi.resize((32, 32), Image.LANCZOS)


def stairs_rail(piece):
    """Guarda-corpo em volta da abertura 2x2 no andar de cima, no mesmo estilo do corrimão da escada: tubo vermelho
    grosso sobre a mureta vermelha, nos lados de fora e no lado sul (o norte fica livre para descer)."""
    img = canvas()
    col, row = PIECES[piece]
    off = (col * 32, row * 32)
    h = 7.5
    cx = 2.4 if col == 0 else STAIR_W - 2.4
    # a ponta norte desce em curva até o chão e começa mais para dentro: quem chega em cima para no sqm ao norte da
    # abertura, que é desenhado antes, e a altura do corrimão no começo cobria os pés dele
    start, ramp, r = 6.0, 10.0, 2.4
    side = []
    for gy in range(int(start * 4), (STAIR_L - 3) * 4):
        k = min(1.0, (gy / 4 - start) / ramp)
        k = k * k * (3 - 2 * k)
        side.append((cx, gy / 4, r + (h - r) * k))
    banister(img, side, off, 'y')
    if row == 1:
        south = [(gx / 4, STAIR_L - 2.6, h) for gx in range(0, STAIR_W * 4)]
        banister(img, south, off, 'x')
    return img


COUNTER_H = 15  # altura do balcão (um nível só, da frente até a enfermeira)


def counter_desk(H):
    """Posto da enfermeira em cima do balcão, desenhado em 4x (Hi3D): monitor fino de moldura escura num pé
    prateado, com o sistema do Centro na tela (cabeçalho vermelho, menu lateral, batimento e a fila de atendimento) e
    o LED aceso; teclado de teclas brancas com o Enter vermelho e o mouse num mousepad."""
    g = Hi3D('s')
    SILVER_M = (204, 210, 222)
    BEZEL = (34, 38, 50)

    # pé: base oval e haste
    for x in g.frange(10.5, 17.5):
        for y in g.frange(10.2, 13.6):
            if ((x - 14) / 3.5) ** 2 + ((y - 11.9) / 1.7) ** 2 <= 1:
                g.plot(x, y, H + 0.5, (232, 236, 244) if y < 11.4 else SILVER_M)
    g.box(13.3, 14.7, 11.0, 12.0, H, H + 5, lambda face, u, v, U, V: (176, 184, 198) if face != 'top' else SILVER_M)

    def screen(face, u, v, U, V):
        if face == 'top':
            return (64, 70, 86)
        if face != 'front':
            return (48, 52, 66)
        if u < 0.6 or u > U - 0.6 or v > V - 0.5 or v < 0.9:
            if v < 0.9 and U - 2.2 < u < U - 1.4 and v > 0.3:
                return (90, 220, 255)  # LED
            return BEZEL
        su, sv = u - 0.6, v - 0.9  # dentro da tela
        SW, SH = U - 1.2, V - 1.4
        if sv > SH - 2.0:  # cabeçalho vermelho com o título e o relógio
            if 1.0 < su < 6.5 and abs(sv - (SH - 1.0)) < 0.35:
                return (255, 255, 255)
            if SW - 3.0 < su < SW - 0.8 and abs(sv - (SH - 1.0)) < 0.35:
                return (255, 210, 214)
            return (214, 52, 60)
        if su < 4.2:  # menu lateral com ícones coloridos
            row = int((SH - 2.0 - sv) / 1.6)
            if 0.8 < su < 1.8 and (SH - 2.0 - sv) % 1.6 > 0.5 and row < 5:
                return [(214, 52, 60), (60, 170, 230), (90, 200, 110), (250, 170, 50), (160, 110, 230)][row]
            if 2.2 < su < 3.6 and abs((SH - 2.0 - sv) % 1.6 - 1.0) < 0.3 and row < 5:
                return (150, 160, 178)
            return (232, 236, 244)
        # área principal: batimento verde e a fila de atendimento
        mu = su - 4.2
        if sv > SH - 6.2:
            base = SH - 4.3
            beat = mu % 7.0
            y = base + {1: 0.0}.get(0, 0)
            if 2.4 < beat < 2.9:
                y = base + 1.6
            elif 2.9 < beat < 3.3:
                y = base - 1.2
            elif 3.3 < beat < 3.6:
                y = base + 0.5
            if abs(sv - y) < 0.4 or (2.4 < beat < 3.6 and min(base - 1.2, base + 1.6) <= sv <= max(base - 1.2, base + 1.6)
                                     and abs(beat - 2.9) < 0.25):
                return (60, 220, 120)
            return (20, 40, 46)  # fundo escuro do monitor cardíaco
        row = int(sv / 1.3)
        if (sv % 1.3) < 0.75 and 0.6 < mu < SW - 4.2 - 0.6:
            if mu < 1.6:
                return [(214, 52, 60), (90, 200, 110), (250, 170, 50)][row % 3]  # status de cada paciente
            if mu < 2.0:
                return (246, 248, 252)
            return (176, 186, 204) if mu < 2.0 + (row * 3 % 5) + 4 else (246, 248, 252)
        return (246, 248, 252)
    g.box(4.5, 23.5, 10.4, 11.2, H + 3, H + 14.5, screen)

    def keyboard(face, u, v, U, V):
        # alinhado aos pixels (x e y inteiros, altura inteira): cada tecla é 1 px claro com 1 px de vão, duas
        # fileiras e a barra de espaço, senão as teclas somem ao reduzir de 4x
        if face != 'top':
            return (36, 40, 52)
        col, row = int(u), int(v)
        if row % 2 == 1:
            return (40, 44, 56)
        if row == 4:
            return (240, 242, 247) if 4 <= col <= 9 else (40, 44, 56)
        if col % 2 == 1:
            return (40, 44, 56)
        if row == 2 and col == 12:
            return (230, 64, 74)  # Enter vermelho
        return (246, 247, 251) if (col + row) % 6 else (200, 206, 220)
    g.box(7.0, 21.0, 15.0, 20.0, H, H + 1, keyboard)
    # mousepad escuro e mouse branco
    for x in g.frange(22.0, 26.0):
        for y in g.frange(15.0, 19.0):
            g.plot(x, y, H + 0.2, (46, 52, 68))
    for x in g.frange(22.6, 25.4):
        for y in g.frange(15.4, 18.8):
            d = ((x - 24.0) / 1.4) ** 2 + ((y - 17.1) / 1.7) ** 2
            if d <= 1:
                c = (252, 252, 254) if d < 0.5 else (206, 212, 226)
                if abs(x - 24.0) < 0.15 and y < 16.8:
                    c = (140, 148, 166)  # divisão dos botões
                g.plot(x, y, H + 0.7 + 0.5 * (1 - d), c)
    return g.finish(outline_color=(24, 28, 40, 150))


def counter(part):
    """Balcão de atendimento num nível só: tampo de quartzo branco inteiro (da frente até a enfermeira) com o friso
    vermelho na borda da frente, frente em painéis brancos com a faixa vermelha iluminada e rodapé recuado escuro.
    As pontas são arredondadas no tampo; a variante monitor tem a tela da enfermeira virada para quem chega."""
    img = canvas()
    # end: a ponta que vai até a face de dentro da parede da direita (24 = onde a parede de fora começa no sqm),
    # reta e sem lateral (a parede cobre); right: a ponta arredondada solta no salão
    x0, x1 = {'left': (3, 32), 'right': (0, 29), 'end': (0, 24)}.get(part, (0, 32))
    y0, y1 = 8, 27
    H = COUNTER_H
    floor_shadow(img, x0, x1, y0, y1, 4, 70)

    def top(u, v, U, V):
        gu = u + x0  # coluna no sqm (o friso e o reflexo continuam de uma peça para a outra)
        if part == 'left' and u == 0 and (v == 0 or v == V - 1):
            return None  # canto arredondado
        if part == 'right' and u == U - 1 and (v == 0 or v == V - 1):
            return None
        if v >= V - 2:
            return mix(RED_LIGHT, (255, 255, 255), 0.55) if v == V - 1 else RED  # friso vermelho na borda da frente
        if v == V - 3:
            return (250, 251, 253)
        # quartzo liso: sem o reflexo em faixas, que atravessava de uma peça para a outra
        return grain(mix((232, 235, 241), (246, 248, 251), v / V), gu, v, 0.015, 29)

    def front(u, v, U, V):
        gu = u + x0
        if v <= 1:
            return (70, 76, 90) if v == 0 else (96, 102, 116)  # rodapé recuado (sombra)
        if v == 2:
            return (176, 182, 194)
        if 5 <= v <= 6:
            return mix(RED_LIGHT, (255, 255, 255), 0.4) if v == 6 else RED  # faixa vermelha iluminada
        if v == V - 1:
            return (255, 255, 255)
        # frente lisa: sem as juntas dos painéis, que passavam de uma peça para a outra
        return mix((232, 218, 204), WHITE, (v - 3) / (V - 3))

    def side(u, v, U, V):
        if v <= 1:
            return (70, 76, 90)
        if 5 <= v <= 6:
            return mix(RED_LIGHT, (255, 255, 255), 0.4) if v == 6 else RED
        return mix((214, 218, 226), (240, 242, 247), v / V)
    box(img, x0, x1, y0, y1, 0, H, south=front, east=side if part == 'right' else None)
    # tampo sem o chanfro automático do lit_top (ele clareava a borda direita de cada peça e marcava a emenda)
    box(img, x0, x1, y0, y1, 0, H, top=lambda u, v, U, V: (lambda c: c and shade(c, K_TOP))(top(u, v, U, V)),
        light=False)

    if part == 'monitor':
        img.alpha_composite(counter_desk(H))

    # sem contorno escuro (#221B26): ele corria pelas bordas de uma peça para a outra do balcão
    if part == 'end':
        # a ponta fica no mesmo sqm da parede da direita, e os itens do sqm são desenhados depois da parede: tira os
        # pixels que ficam onde a parede aparece, para o balcão encostar nela por trás e não ficar por cima
        wall = wall_v(ext_face).load()
        px = img.load()
        for yy in range(img.height):
            for xx in range(img.width):
                if wall[xx, yy][3] > 0:
                    px[xx, yy] = (0, 0, 0, 0)
    return img


# ---------------------------------------------------------------- móveis que giram (4 direções)
#
# Cada móvel é uma lista de caixas no "espaço local" (de frente para o sul, como no desenho padrão). Para cada direção
# (s, e, n, w) as caixas giram em volta do centro do sqm e cada face visível no mundo (sul e leste) recebe a face local
# que foi parar ali: de frente para o leste, a frente aparece na face leste e o lado esquerdo na face sul; de costas
# (norte), aparecem as costas e o lado esquerdo; de frente para o oeste, as costas (leste) e o lado direito (sul).
# Os 4 itens ficam ligados no items.xml por rotateTo (o import_items.py liga pelo grupo "rotate").

FACINGS = ['s', 'e', 'n', 'w']
# face do mundo -> (face local, espelhar u)
VISIBLE = {
    's': {'south': ('front', False), 'east': ('right', False)},
    'e': {'south': ('left', False), 'east': ('front', True)},
    'n': {'south': ('back', True), 'east': ('left', True)},
    'w': {'south': ('right', True), 'east': ('back', False)},
}


def rot_point(f, lx, ly):
    if f == 's':
        return lx, ly
    if f == 'e':
        return ly, 32 - lx
    if f == 'n':
        return 32 - lx, 32 - ly
    return 32 - ly, lx


def unrot_point(f, wx, wy):
    if f == 's':
        return wx, wy
    if f == 'e':
        return 32 - wy, wx
    if f == 'n':
        return 32 - wx, 32 - wy
    return wy, 32 - wx


def rot_box(f, x0, x1, y0, y1):
    ax, ay = rot_point(f, x0, y0)
    bx, by = rot_point(f, x1, y1)
    return min(ax, bx), max(ax, bx), min(ay, by), max(ay, by)


def draw_parts(img, parts, f):
    """Desenha as caixas locais (dicts com box e faces) giradas para a direção f, de trás para a frente."""
    world = []
    for part in parts:
        x0, x1, y0, y1, h0, h1 = part['box']
        wx0, wx1, wy0, wy1 = rot_box(f, x0, x1, y0, y1)
        world.append(((wx0 + wx1) / 2 + (wy0 + wy1) / 2, h0, part, (wx0, wx1, wy0, wy1, h0, h1), (x0, x1, y0, y1)))
    world.sort(key=lambda w: (w[0], w[1]))
    for _, _, part, (wx0, wx1, wy0, wy1, h0, h1), (lx0, lx1, ly0, ly1) in world:
        faces = part['faces']
        shaders = {}
        for wface, (lface, flip) in VISIBLE[f].items():
            fn = faces.get(lface)
            if fn:
                shaders[wface] = (lambda fn, flip: (lambda u, v, U, V: fn(U - 1 - u if flip else u, v, U, V)))(fn, flip)
        top = faces.get('top')
        if top:
            def top_w(u, v, U, V, top=top, wx0=wx0, wy0=wy0, lx0=lx0, ly0=ly0, lx1=lx1, ly1=ly1):
                lx, ly = unrot_point(f, wx0 + u + 0.5, wy0 + v + 0.5)
                return top(int(lx - lx0), int(ly - ly0), lx1 - lx0, ly1 - ly0)
            shaders['top'] = top_w
        box(img, int(wx0), int(wx1), int(wy0), int(wy1), h0, h1, top=shaders.get('top'), south=shaders.get('south'),
            east=shaders.get('east'))


def screen_of(f, lx, ly, h):
    wx, wy = rot_point(f, lx, ly)
    return O + wx - h, O + wy - h


def footprint_shadow(img, f, x0, x1, y0, y1, spread=4, alpha=75):
    wx0, wx1, wy0, wy1 = rot_box(f, x0, x1, y0, y1)
    floor_shadow(img, int(wx0), int(wx1), int(wy0), int(wy1), spread, alpha)


def plain(c):
    return lambda u, v, U, V: c


class Hi3D:
    """Desenho 3D em 4x com z-buffer para móveis que giram: pontos no espaço local (de frente para o sul) são girados
    para a direção f, projetados como o Tibia (altura sobe para cima-esquerda) e o mais perto de quem olha fica na
    frente. As faces recebem a luz pela direção do mundo (topo claro, sul médio, leste escuro)."""
    K = 4

    def __init__(self, f):
        self.f = f
        self.W = S * self.K
        self.img = Image.new('RGBA', (self.W, self.W), (0, 0, 0, 0))
        self.px = self.img.load()
        self.z = {}

    def plot(self, lx, ly, h, c):
        wx, wy = rot_point(self.f, lx, ly)
        sx, sy = int((O + wx - h) * self.K), int((O + wy - h) * self.K)
        if 0 <= sx < self.W and 0 <= sy < self.W:
            depth = wx + wy + h
            if self.z.get((sx, sy), -1e9) <= depth:
                self.z[(sx, sy)] = depth
                self.px[sx, sy] = c[:3] + (255,)

    def light(self, normal):
        """Fator de luz de uma face pela normal local (nx, ny, nz) girada para o mundo."""
        nx, ny, nz = normal
        if nz > 0.5:
            return 1.0
        wx, wy = rot_point(self.f, 16 + nx, 16 + ny)
        wx, wy = wx - 16, wy - 16
        return 0.93 * max(0.0, wy) + 0.80 * max(0.0, wx) + 0.72 * max(0.0, -wx) + 0.78 * max(0.0, -wy)

    def frange(self, a, b):
        s = 1.0 / self.K
        v = a
        while v < b:
            yield v
            v += s

    def box(self, x0, x1, y0, y1, h0, h1, fn):
        """Caixa com as 5 faces (o z-buffer decide o que aparece). fn(face, u, v, U, V) -> cor ou None; faces:
        top, front (sul local), back, left, right; v = altura (0 embaixo) nas laterais."""
        for face, normal in (('front', (0, 1, 0)), ('back', (0, -1, 0)), ('left', (-1, 0, 0)), ('right', (1, 0, 0))):
            k = self.light(normal)
            horiz = face in ('front', 'back')
            a0, a1 = (x0, x1) if horiz else (y0, y1)
            for a in self.frange(a0, a1):
                for h in self.frange(h0, h1):
                    u, U = a - a0, a1 - a0
                    c = fn(face, u, h - h0, U, h1 - h0)
                    if c is None:
                        continue
                    ao = 0.86 + 0.14 * min(1.0, (h - h0) / max(1.0, (h1 - h0) * 0.35))
                    if face == 'front':
                        self.plot(a, y1, h, shade(c, k * ao))
                    elif face == 'back':
                        self.plot(a, y0, h, shade(c, k * ao))
                    elif face == 'left':
                        self.plot(x0, a, h, shade(c, k * ao))
                    else:
                        self.plot(x1, a, h, shade(c, k * ao))
        for x in self.frange(x0, x1):
            for y in self.frange(y0, y1):
                c = fn('top', x - x0, y - y0, x1 - x0, y1 - y0)
                if c is not None:
                    self.plot(x, y, h1, c)

    def sphere(self, cx, cy, ch, r, colors):
        """Esfera (vermelha em cima, branca embaixo, faixa e botão) com brilho; colors = (cima, baixo)."""
        n = int(r * self.K * 7)  # denso o bastante para não deixar furos (o fundo escuro vazava e acinzentava)
        for i in range(n + 1):
            th = math.pi * i / n
            for j in range(2 * n):
                ph = 2 * math.pi * j / (2 * n)
                nx, ny, nz = math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th)
                if nz < -0.2:
                    continue
                # metade vermelha voltada para o alto da tela (cima e para trás no mundo), seja qual for a direção
                wx, wy = rot_point(self.f, 16 + nx, 16 + ny)
                # quem olha está em +(1, 1, 1): "para cima na tela" é (1, -2, 1) e "para a direita" é (2, -1, -1)
                wx, wy = wx - 16, wy - 16
                up = (wx - 2 * wy + nz) / 2.449
                side = (2 * wx - wy - nz) / 2.449
                band = abs(up) < 0.1
                base = INK if band else (colors[0] if up > 0 else colors[1])
                if abs(up) < 0.2 and abs(side) < 0.22 and wx + wy + nz > 0:
                    base = (250, 250, 252) if abs(up) < 0.12 and abs(side) < 0.13 else INK  # botão
                d = max(0.0, -0.45 * nx - 0.45 * ny + 0.77 * nz)
                c = shade(base, 0.78 + 0.4 * d)
                if d > 0.93:
                    c = mix(c, (255, 255, 255), 0.7)
                self.plot(cx + nx * r, cy + ny * r, ch + nz * r, c)

    def ball(self, cx, cy, ch, r, colors):
        """Esfera redonda na tela (a projeção oblíqua deixaria a sphere oval): disco voltado para quem olha, metade de
        cima colorida, faixa escura com o botão, sombreado de cima à esquerda, brilho e contorno escuro."""
        wx, wy = rot_point(self.f, cx, cy)
        sx0, sy0 = (O + wx - ch) * self.K, (O + wy - ch) * self.K
        R = r * self.K
        depth0 = wx + wy + ch
        for sy in range(int(sy0 - R) - 1, int(sy0 + R) + 2):
            for sx in range(int(sx0 - R) - 1, int(sx0 + R) + 2):
                dx, dy = (sx + 0.5 - sx0) / R, (sy + 0.5 - sy0) / R
                q = dx * dx + dy * dy
                if q > 1 or not (0 <= sx < self.W and 0 <= sy < self.W):
                    continue
                nz = math.sqrt(1 - q)
                depth = depth0 + r * nz * 1.7
                if self.z.get((sx, sy), -1e9) > depth:
                    continue
                self.z[(sx, sy)] = depth
                if q > 0.8:
                    c = (22, 22, 30)  # contorno
                elif abs(dy) < 0.11:
                    c = INK
                    if abs(dx) < 0.28:
                        c = (250, 250, 252) if abs(dx) < 0.17 and abs(dy) < 0.08 else INK  # botão
                else:
                    base = colors[0] if dy < 0 else colors[1]
                    d = max(0.0, -0.5 * dx - 0.55 * dy + 0.65 * nz)
                    c = shade(base, 0.7 + 0.45 * d)
                    if math.hypot(dx + 0.38, dy + 0.5) < 0.16:
                        c = mix(c, (255, 255, 255), 0.75)  # brilho
                self.px[sx, sy] = tuple(int(v) for v in c[:3]) + (255,)

    def finish(self, shadow=None, outline_color=(30, 26, 36, 130)):
        img = self.img.resize((S, S), Image.LANCZOS)
        data = img.load()
        for y in range(S):
            for x in range(S):
                r_, g_, b_, a_ = data[x, y]
                data[x, y] = (r_, g_, b_, 255) if a_ >= 130 else (0, 0, 0, 0)
        out = canvas()
        if shadow:
            footprint_shadow(out, self.f, *shadow)
        out.alpha_composite(img)
        return outline(out, outline_color)


MACHINE_FRAMES = 6


def machine(f, frame):
    """Máquina de cura (desenho próprio, guiado pelas referências): gabinete de metal azulado claro, moldura vermelha
    curva em volta de uma bandeja escura rebaixada com as 6 esferas grandes (acendem uma por vez, a sequência da cura)
    e uma faixa de luz ciano na frente que pulsa; painel em arco atrás com o friso vermelho."""
    g = Hi3D(f)
    METAL = (226, 233, 244)
    METAL_D = (188, 198, 216)
    CYAN = (96, 226, 255)
    pulse = 0.75 + 0.25 * math.cos(frame / MACHINE_FRAMES * 2 * math.pi)
    TX0, TX1, TY0, TY1, TR = 5.5, 26.5, 12.5, 26.0, 3.0  # bandeja (cantos arredondados)

    def rr_dist(x, y, x0, x1, y0, y1, r):
        # distância para dentro de um retângulo arredondado (negativa = fora)
        qx = max(x0 + r - x, 0, x - (x1 - r))
        qy = max(y0 + r - y, 0, y - (y1 - r))
        if qx > 0 and qy > 0:
            return r - math.hypot(qx, qy)
        return min(x - x0, x1 - x, y - y0, y1 - y)

    def base(face, u, v, U, V):
        if face == 'top':
            return None  # o topo é desenhado à parte (moldura e bandeja)
        if v < 1.0:
            return (120, 130, 152)  # rodapé
        if face == 'front':
            if 6.8 <= v <= 8.6:
                return RED_LIGHT if v > 8.0 else RED  # a moldura vermelha desce pela frente
            if 3.0 <= v <= 4.6 and 4 <= u <= U - 4:
                if v < 3.4 or v > 4.2 or u < 4.4 or u > U - 4.4:
                    return (40, 50, 70)
                return mix(CYAN, (230, 255, 255), 0.35 * pulse)  # faixa de luz
        return mix(METAL_D, METAL, v / V)
    g.box(3, 29, 9, 28, 0, 11, base)
    for x in g.frange(3, 29):
        for y in g.frange(9, 28):
            d = rr_dist(x, y, TX0, TX1, TY0, TY1, TR)
            if d >= 0:
                g.plot(x, y, 10.0, (38, 46, 64) if d > 0.6 else (24, 30, 44))  # bandeja escura rebaixada
            elif d > -1.6:
                g.plot(x, y, 11.3, RED_LIGHT if d > -0.5 else RED)  # moldura vermelha curva
            else:
                edge = min(x - 3, 29 - x, y - 9, 28 - y)
                g.plot(x, y, 11, (246, 249, 255) if edge < 0.6 else METAL)
    lit = frame % MACHINE_FRAMES
    for idx, (i, j) in enumerate(((0, 0), (1, 0), (2, 0), (0, 1), (1, 1), (2, 1))):
        cx, cy = 9.5 + i * 6.5, 16.2 + j * 6.2
        # aro escuro em volta (contorno nítido da esfera vista de cima)
        for x in g.frange(cx - 3.4, cx + 3.4):
            for y in g.frange(cy - 3.4, cy + 3.4):
                if math.hypot(x - cx, y - cy) < 3.3:
                    g.plot(x, y, 10.2, (14, 16, 24))
        on = idx == lit
        top = (255, 140, 166) if on else (244, 64, 74)
        g.ball(cx, cy, 11.6, 3.25, (top, (255, 240, 246) if on else (246, 248, 252)))

    def arch_h(x):
        t = (x - 16) / 13.0
        return 19 + 4 * math.sqrt(max(0.0, 1 - t * t))

    def panel(face, u, v, U, V):
        x = 3 + u if face in ('front', 'back') else None
        if x is not None and v > arch_h(x):
            return None
        if face == 'front':
            if v >= arch_h(x) - 1.6:
                return RED_LIGHT if v >= arch_h(x) - 0.6 else RED  # friso vermelho no arco
            if 13 <= v <= 15 and 7 <= u <= U - 7:
                k = int((u - 7) // 3)
                if (u - 7) % 3 < 2:
                    return CYAN if (k + frame) % 4 == 0 else (60, 120, 150)  # luzes de status
                return (40, 50, 70)
        return mix(METAL_D, METAL, v / max(1.0, V))
    g.box(3, 29, 5, 9, 0, 23, panel)
    for x in g.frange(3, 29):
        h = arch_h(x)
        for y in g.frange(5, 9):
            g.plot(x, y, h, (248, 250, 255) if y > 8.4 else (220, 228, 240))
    return g.finish(shadow=(3, 29, 5, 28, 4, 75), outline_color=(24, 30, 48, 170))


def pc(f, frame):
    """PC Pokémon (desenho próprio, guiado pelas referências): terminal de metal branco-azulado num pedestal, com o
    tampo inclinado: tela ciano em cima (menu com as linhas e o cursor piscando) e teclado escuro embaixo, e a capa
    arredondada atrás da tela."""
    g = Hi3D(f)
    METAL = (230, 236, 246)
    METAL_D = (182, 194, 214)

    def column(face, u, v, U, V):
        if face == 'top':
            return METAL
        if v < 1:
            return (112, 122, 146)
        if face == 'front' and 4 <= v <= 5 and 2 <= u <= U - 2:
            return (110, 250, 160) if frame != 1 else (50, 130, 90)  # LED
        return mix(METAL_D, METAL, v / V)
    g.box(11, 21, 15, 24, 0, 8, column)
    g.box(8, 24, 13, 26, 0, 1.5, lambda face, u, v, U, V: (150, 160, 182) if face != 'top' else (204, 212, 228))

    def hood(face, u, v, U, V):
        if face == 'top':
            return (246, 249, 255)
        return mix(METAL_D, METAL, v / V)
    g.box(6, 26, 11, 14, 8, 17, hood)  # capa atrás da tela
    # tampo inclinado: da frente (y = 28, h = 8) até atrás (y = 14, h = 15)
    Y_FRONT, Y_BACK, H_FRONT, H_BACK = 28.0, 14.0, 8.0, 15.0
    L = Y_FRONT - Y_BACK
    steps = int(L * Hi3D.K * 1.6)
    for x in g.frange(6, 26):
        u = x - 6
        for si in range(steps + 1):
            t = si / steps  # 0 na frente, 1 atrás
            y = Y_FRONT - L * t
            h = H_FRONT + (H_BACK - H_FRONT) * t
            d = t * L  # distância ao longo do tampo
            c = METAL
            if u < 0.7 or u > 19.3 or t < 0.03 or t > 0.97:
                c = (250, 252, 255)  # borda clara
            elif 6.0 <= d <= 13.6 and 1.6 <= u <= 18.4:
                if d < 6.6 or d > 13.0 or u < 2.2 or u > 17.8:
                    c = (26, 34, 52)  # moldura da tela
                else:
                    c = mix((40, 196, 220), (130, 240, 255), (d - 6.6) / 6.4)
                    rows = (11.8, 10.2, 8.6, 7.2)
                    for i, rd in enumerate(rows):
                        if abs(d - rd) < 0.45 and 4.0 <= u <= 15.5 - (i * 2 + frame) % 5:
                            c = (236, 255, 255) if i else (255, 255, 255)
                    if frame != 2 and 2.8 <= u <= 3.6 and abs(d - rows[(frame + 1) % 4]) < 0.45:
                        c = (20, 60, 90)  # cursor
            elif 1.0 <= d <= 5.2 and 2.0 <= u <= 18.0:
                c = (48, 54, 70)  # teclado escuro
                if (u - 2.0) % 1.6 < 1.1 and (d - 1.2) % 1.3 < 0.85:
                    c = (92, 102, 124)
            g.plot(x, y, h, c)
            g.plot(x, y, h - 0.6, shade(METAL_D, 0.8))
    # espessura do tampo: laterais e frente
    for si in range(steps + 1):
        t = si / steps
        y = Y_FRONT - L * t
        h = H_FRONT + (H_BACK - H_FRONT) * t
        for hh in g.frange(h - 1.6, h):
            g.plot(26, y, hh, shade(METAL_D, 0.85))
            g.plot(6, y, hh, shade(METAL_D, 0.85))
    for x in g.frange(6, 26):
        for hh in g.frange(H_FRONT - 1.6, H_FRONT):
            g.plot(x, Y_FRONT, hh, mix(METAL_D, METAL, 0.4))
    return g.finish(shadow=(8, 24, 13, 26, 3, 55), outline_color=(24, 30, 48, 170))


# ---------------------------------------------------------------- produtos em pixel art
# Cada produto é um sprite pequeno desenhado à mão, em pé na tela, carimbado dentro do nicho/prateleira depois que a
# caixa do móvel é desenhada (recortado pelo nicho). Letras: o contorno escuro da cor, b cor, h brilho, d sombra,
# w branco, g cinza claro, k preto, l folha verde, s brilho branco.
SPRITE_ART = {
    # Poké Ball: metade de cima colorida com brilho, faixa preta com o botão branco, metade de baixo branca sombreada
    'ball': ['..kkkk..',
             '.kshbbk.',
             'kshbbbdk',
             'khbbbbdk',
             'kkkswkkk',
             'kwwwkwgk',
             '.kwwggk.',
             '..kkkk..'],
    # frasco de spray (poção): gatilho e cabeça cinza, gargalo, ombro, corpo colorido com o rótulo branco e a marca
    'potion': ['..ggg..',
               '.gggg..',
               '..kkk..',
               '.obbbo.',
               'ohhbbdo',
               'ohwwwdo',
               'ohwbwdo',
               'ohwwwdo',
               'ohbbbdo',
               '.ooooo.'],
    # caixa (repelente/reanimar): aresta de cima clara, rótulo branco com o símbolo e a faixa embaixo
    'box': ['ooooooo',
            'ohhhhbo',
            'ohbbbdo',
            'owwwwwo',
            'owwbwwo',
            'owbbbwo',
            'owwbwwo',
            'owwwwwo',
            'ohbbbdo',
            'ooooooo'],
    # frutinha com cabo e folha
    'berry': ['....ll.',
              '...lll.',
              '...k...',
              '.ooooo.',
              'osbbbbo',
              'ohbbbdo',
              'ohbbbdo',
              'obbbddo',
              '.ooooo.'],
    # garrafa (geladeira): tampa, gargalo, rótulo com a faixa colorida
    'bottle': ['.ggg.',
               '.oho.',
               '.obo.',
               'ohbbo',
               'owwwo',
               'owbwo',
               'owwwo',
               'ohbdo',
               'ohbdo',
               '.ooo.'],
    # lata: tampa e fundo de metal, corpo com o rótulo
    # produtos médios da geladeira (6 px de altura, 2 prateleiras empilhadas)
    'can_m': ['.ggg.',
              'hbbbd',
              'hwwbd',
              'hbbbd',
              'hbbbd',
              '.ooo.'],
    'bottle_m': ['.g.',
                 '.d.',
                 'hbd',
                 'hwd',
                 'hbd',
                 'obo'],
    # produtos pequenos da vitrine da vending machine (4 px de altura)
    'can_t': ['ggg',
              'hbd',
              'hwd',
              'hbd'],
    'bottle_t': ['.d.',
                 'hbd',
                 'hwd',
                 'hbd'],
    'snack_t': ['hbbd',
                'hwwd',
                'hbbd',
                'obbo'],
    'can': ['.gggg.',
            'oggggo',
            'ohbbdo',
            'ohwwdo',
            'ohwbdo',
            'ohbbdo',
            'ohbbdo',
            '.oooo.'],
}


def sprite_color(ch, color):
    if ch == 'o':
        return shade(color, 0.42)
    if ch == 'b':
        return color
    if ch == 'h':
        return mix(color, (255, 255, 255), 0.45)
    if ch == 'd':
        return shade(color, 0.72)
    if ch == 's':
        return (255, 255, 255)
    return {'w': (250, 250, 252), 'g': (198, 204, 216), 'k': (38, 32, 44), 'l': (72, 172, 84)}[ch]


class Niches:
    """Guarda quais pixels de uma face são fundo de nicho/prateleira (por nicho) para carimbar os produtos depois.
    face(fn) embrulha a função da face: fn devolve (cor, id do nicho) no fundo e a cor sozinha no resto."""

    def __init__(self):
        self.cells = {}

    def face(self, fn):
        def wrapped(u, v, U, V):
            c = fn(u, v, U, V)
            if isinstance(c, tuple) and len(c) == 2 and isinstance(c[0], tuple):
                c, nid = c
                self.cells.setdefault(nid, set()).add((u, v))
            return c
        return wrapped

    def stamp(self, img, x0, y1, h0, pick, spacing=None):
        """Carimba os produtos da face sul de box(img, x0, .., .., y1, h0, ..): pick(nid, i) -> (sprite, cor). Um
        produto no meio de cada nicho, ou um a cada spacing px numa prateleira comprida. O produto fica em pé na tela
        com a base na primeira linha do nicho e só aparece dentro dele."""
        for nid, cells in sorted(self.cells.items()):
            us = [u for u, v in cells]
            vs = [v for u, v in cells]
            u0, u1, v0 = min(us), max(us) + 1, min(vs)
            n = max(1, (u1 - u0) // spacing) if spacing else 1
            step = (u1 - u0) / n
            for i in range(n):
                art, color = pick(nid, i)
                rows = SPRITE_ART[art]
                h, w = len(rows), len(rows[0])
                uc = u0 + step * (i + 0.5)
                sx = int(round(O + x0 + uc - (h0 + v0 + h / 2))) - w // 2
                for j, row in enumerate(rows):
                    v = v0 + (h - 1 - j)
                    y = O + y1 - 1 - (h0 + v)
                    for k, ch in enumerate(row):
                        if ch == '.':
                            continue
                        x = sx + k
                        if (x - O - x0 + h0 + v, v) not in cells:
                            continue
                        put(img, x, y, sprite_color(ch, color))

    def place3d(self, img, x0, y1, h0, pick, spacing=None, depth=3.0, scale=1.0):
        """Produtos em 3D na projeção do jogo (45 graus: a altura sobe para cima-esquerda), apoiados na prateleira de
        cada nicho um pouco atrás da frente (depth) e vistos só pela abertura dele. pick(nid, i) -> (tipo, cor);
        tipos: ball, berry, can, bottle, potion, box. Desenhados em 4x e reduzidos (sem pixel aparente)."""
        K = 4
        W, Hh = img.size
        layer = Image.new('RGBA', (W * K, Hh * K), (0, 0, 0, 0))
        lp = layer.load()
        zbuf = {}

        def plot(X, Y, h, c):
            sx, sy = int((O + X - h) * K), int((O + Y - h) * K)
            if 0 <= sx < W * K and 0 <= sy < Hh * K:
                d = X + Y + h
                if zbuf.get((sx, sy), -1e9) <= d:
                    zbuf[(sx, sy)] = d
                    lp[sx, sy] = tuple(int(v) for v in c[:3]) + (255,)

        def frange(a, b, st=1.0 / K):
            v = a
            while v < b:
                yield v
                v += st

        def side_light(nx, ny):
            return 0.62 + 0.38 * max(0.0, 0.7 * nx + 0.7 * ny) if nx + ny > -0.2 else 0.55

        def cylinder(cx, cy, hb, ht, r, color_at, top_color):
            n = max(16, int(r * K * 8))
            for h in frange(hb, ht):
                for i in range(n):
                    a = 2 * math.pi * i / n
                    nx, ny = math.cos(a), math.sin(a)
                    if nx + ny < -0.3:
                        continue
                    plot(cx + nx * r, cy + ny * r, h, shade(color_at(h - hb, ht - hb, nx, ny), side_light(nx, ny)))
            for y in frange(cy - r, cy + r):
                for x in frange(cx - r, cx + r):
                    if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                        plot(x, y, ht, top_color)

        def cuboid(bx0, bx1, by0, by1, hb, ht, color, label=None):
            for h in frange(hb, ht):
                for x in frange(bx0, bx1):
                    c = color if not (label and label[0] <= h - hb < label[1]) else (250, 250, 246)
                    plot(x, by1, h, shade(c, 0.9))
                for y in frange(by0, by1):
                    plot(bx1, y, h, shade(color, 0.72))
            for x in frange(bx0, bx1):
                for y in frange(by0, by1):
                    plot(x, y, ht, shade(color, 1.12))

        def sphere(cx, cy, hc, r, top, bottom, band=True, leaf=False):
            sx0, sy0 = (O + cx - hc) * K, (O + cy - hc) * K
            R = r * K
            d0 = cx + cy + hc
            for sy in range(int(sy0 - R) - 1, int(sy0 + R) + 2):
                for sx in range(int(sx0 - R) - 1, int(sx0 + R) + 2):
                    dx, dy = (sx + 0.5 - sx0) / R, (sy + 0.5 - sy0) / R
                    q = dx * dx + dy * dy
                    if q > 1 or not (0 <= sx < W * K and 0 <= sy < Hh * K):
                        continue
                    nz = math.sqrt(1 - q)
                    dep = d0 + r * nz * 1.7
                    if zbuf.get((sx, sy), -1e9) > dep:
                        continue
                    zbuf[(sx, sy)] = dep
                    if band and abs(dy) < 0.12:
                        c = (250, 250, 252) if abs(dx) < 0.22 else (30, 28, 36)
                    else:
                        base = top if dy < 0 else bottom
                        c = shade(base, 0.68 + 0.42 * max(0.0, -0.5 * dx - 0.55 * dy + 0.65 * nz))
                        if math.hypot(dx + 0.38, dy + 0.48) < 0.2:
                            c = mix(c, (255, 255, 255), 0.7)
                    if q > 0.86:
                        c = shade(c, 0.55)
                    lp[sx, sy] = tuple(int(v) for v in c[:3]) + (255,)
            if leaf:
                for t in frange(0, r * 0.9):
                    plot(cx + t * 0.4, cy - t * 0.2, hc + r + t * 0.6, (70, 170, 80))

        def product(kind, color, X, Y, hb):
            s = scale
            light = mix(color, (255, 255, 255), 0.45)
            if kind == 'ball':
                r = 3.2 * s
                sphere(X, Y, hb + r, r, color, (244, 246, 250))
            elif kind == 'berry':
                r = 2.6 * s
                sphere(X, Y, hb + r, r, color, shade(color, 0.85), band=False, leaf=True)
            elif kind == 'box':
                w, d, hh = 2.8 * s, 1.8 * s, 7 * s
                cuboid(X - w, X + w, Y - d, Y + d, hb, hb + hh, color, label=(hh * 0.35, hh * 0.62))
            elif kind in ('can', 'bottle', 'potion'):
                r = (1.7 if kind == 'can' else 1.5 if kind == 'bottle' else 2.0) * s
                body = (5.0 if kind == 'can' else 5.5 if kind == 'bottle' else 5.5) * s
                lab = (body * 0.35, body * 0.65)
                col = lambda t, T, nx, ny: (250, 250, 248) if lab[0] <= t < lab[1] else color
                cylinder(X, Y, hb, hb + body, r, col, light if kind != 'can' else (205, 210, 220))
                if kind == 'bottle':
                    cylinder(X, Y, hb + body, hb + body + 1.6 * s, r * 0.5, lambda *a: shade(color, 0.9),
                             (200, 206, 218))
                elif kind == 'potion':
                    cylinder(X, Y, hb + body, hb + body + 1.2 * s, r * 0.45, lambda *a: (200, 206, 218),
                             (230, 234, 242))
                    cuboid(X - 0.4, X + 1.4 * s, Y - 0.4, Y + 0.4, hb + body + 1.2 * s, hb + body + 2 * s,
                           (210, 214, 226))

        items = []
        for nid, cells in self.cells.items():
            us = [u for u, v in cells]
            vs = [v for u, v in cells]
            u0, u1, v0 = min(us), max(us) + 1, min(vs)
            n = max(1, (u1 - u0) // spacing) if spacing else 1
            step = (u1 - u0) / n
            for i in range(n):
                kind, color = pick(nid, i)
                # atrás da frente (depth) o ponto sobe e anda para a direita na tela: X recua para ficar no meio
                X = x0 + u0 + step * (i + 0.5) - depth
                items.append((X + (y1 - 1 - depth), kind, color, X, y1 - 1 - depth, h0 + v0))
        for _, kind, color, X, Y, hb in sorted(items):
            product(kind, color, X, Y, hb)
        small = layer.resize((W, Hh), Image.LANCZOS)
        sp_ = small.load()
        px = img.load()
        visible = set()
        for nid, cells in self.cells.items():
            for u, v in cells:
                visible.add((O + x0 + u - (h0 + v), O + y1 - 1 - (h0 + v)))
        for (sx, sy) in visible:
            if 0 <= sx < W and 0 <= sy < Hh:
                r_, g_, b_, a_ = sp_[sx, sy]
                if a_ >= 110:
                    base = px[sx, sy]
                    k = min(1.0, a_ / 255)
                    px[sx, sy] = (int(base[0] + (r_ - base[0]) * k), int(base[1] + (g_ - base[1]) * k),
                                  int(base[2] + (b_ - base[2]) * k), 255)


def glass_over(niches, img, x0, y1, h0, strength=0.2):
    """Vidro na frente dos nichos/prateleiras (depois dos produtos): leve tom azul-claro, a borda de cima de cada
    nicho mais clara (o vidro pegando a luz) e as faixas de reflexo inclinadas."""
    for nid, cells in niches.cells.items():
        vtop = max(v for u, v in cells)
        for u, v in cells:
            x, y = O + x0 + u - (h0 + v), O + y1 - 1 - (h0 + v)
            if not (0 <= x < img.width and 0 <= y < img.height):
                continue
            r, g, b, a = img.getpixel((x, y))
            c = mix((r, g, b), (214, 240, 252), strength)
            band = (u + 2 * v) % 26
            if band in (4, 5, 6) or band == 9:
                c = mix(c, (255, 255, 255), 0.42 if band != 9 else 0.25)
            if v == vtop:
                c = mix(c, (255, 255, 255), 0.35)
            img.putpixel((x, y), tuple(c[:3]) + (a,))


VENDING_COLORS = [((214, 48, 58), (150, 28, 38)), ((46, 116, 212), (26, 70, 146))]
# produtos da vitrine (de baixo para cima): latas, garrafas e salgadinhos
VENDING_ROWS = [['can_t', 'can_t', 'can_t'], ['bottle_t', 'bottle_t', 'bottle_t'], ['snack_t', 'snack_t', 'snack_t']]
VENDING_PALETTE = [(226, 46, 56), (40, 140, 230), (60, 186, 104), (250, 150, 40), (150, 80, 220), (236, 70, 130)]


def vending_window_bg(u, v, U, V, row_h):
    """Fundo iluminado da vitrine (u, v dentro dela; v = 0 embaixo): degradê claro e as 3 prateleiras de metal com
    as plaquinhas de preço brancas."""
    r = min(2, int(v / row_h))
    rv = v - r * row_h
    if rv < 1.0:
        return (255, 255, 255) if (u // 2) % 3 == 1 else (140, 150, 170)  # prateleira com as plaquinhas
    return mix((128, 156, 196), (182, 206, 232), rv / row_h), r  # fundo mais escuro: os produtos aparecem


def vending_window_side(u, v, U, V, seed):
    """Vitrine vista de lado (máquina virada para leste): os produtos aparecem como faixas coloridas em cada
    prateleira, com o reflexo do vidro por cima."""
    row_h = V / 3.0
    r = min(2, int(v / row_h))
    rv = v - r * row_h
    if rv < 1.0:
        c = (140, 150, 170)
    else:
        c = mix((206, 220, 238), (246, 250, 255), rv / row_h)
        cell, cu = divmod(int(u), 5)
        col = VENDING_PALETTE[(cell + r * 3 + seed) % len(VENDING_PALETTE)]
        top = rv - 2
        if 1 <= cu <= 3 and 0 <= top < 4:
            c = shade(col, 1.2 if cu == 1 else (0.78 if cu == 3 else 1.0))
            if 1 <= top < 2:
                c = (250, 250, 252)  # rótulo
    c = mix(c, (214, 240, 252), 0.18)
    d = (u + 2 * v) % 26
    if d in (4, 5, 6):
        c = mix(c, (255, 255, 255), 0.42)
    if v >= V - 1:
        c = mix(c, (255, 255, 255), 0.35)
    return c


def vending_front(variant, frame=0, niches=None):
    """Frente da máquina: rodapé, letreiro aceso no topo, vitrine com 3 prateleiras (os produtos são carimbados
    depois quando a frente é a sul, Niches.stamp; de lado ela desenha as faixas), gaveta de retirada e o painel com a
    telinha, o teclado, a entrada de moedas e o leitor de cartão."""
    body, dark = VENDING_COLORS[variant]

    def fn(u, v, U, V):
        if v < 2:
            return (58, 62, 74)  # rodapé
        if v >= V - 4:
            if v >= V - 1:
                return (255, 255, 255)
            if 3 <= u <= U - 9 and v == V - 3 and (u // 2) % 3 != 2:
                return body  # letreiro
            return (240, 244, 250)
        if u < 1 or u >= U - 1:
            return dark
        wx0, wx1, wy0, wy1 = 2, U - 8, 8, V - 5  # vitrine (moldura inclusa)
        if wx0 <= u <= wx1 and wy0 <= v <= wy1:
            if u in (wx0, wx1) or v in (wy0, wy1):
                return (36, 40, 52)
            iu, iv, IU, IV = u - wx0 - 1, v - wy0 - 1, wx1 - wx0 - 1, wy1 - wy0 - 1
            if niches is None:
                return vending_window_side(iu, iv, IU, IV, variant * 2)
            return vending_window_bg(iu, iv, IU, IV, IV / 3.0)
        if wx0 + 1 <= u <= wx1 - 1 and 3 <= v <= 6:  # gaveta de retirada
            if v == 6:
                return shade(dark, 0.8)
            return (24, 26, 34) if v >= 4 else (70, 74, 86)
        px0 = U - 7  # painel da direita
        if px0 <= u <= U - 2:
            pu = u - px0
            if V - 11 <= v <= V - 7:
                if v in (V - 11, V - 7) or pu in (0, 5):
                    return (30, 34, 44)
                if v == V - 9 and 1 <= pu <= 4 and (pu + frame) % 3 != 0:
                    return (210, 255, 250)
                return (60, 210, 220)  # telinha
            if 13 <= v <= V - 13 and 1 <= pu <= 4:
                return (238, 240, 246) if (pu - 1) % 2 == 0 and (v - 13) % 2 == 0 else (44, 48, 60)  # teclas
            if 9 <= v <= 10 and 1 <= pu <= 2:
                return (20, 22, 28) if v == 9 else (180, 186, 198)  # moedas
            if 9 <= v <= 10 and 3 <= pu <= 4:
                return (20, 22, 28) if v == 9 else (120, 230, 150)  # cartão com luz verde
        c = mix(shade(body, 0.88), shade(body, 1.08), v / V)
        if u == 2 or u == U - 8:
            c = mix(c, (255, 255, 255), 0.3)  # brilho da pintura
        return c
    return niches.face(fn) if niches is not None else fn


def vending_back(variant):
    body, dark = VENDING_COLORS[variant]

    def fn(u, v, U, V):
        if v < 2:
            return (58, 62, 74)
        if v >= V - 1:
            return (255, 255, 255)
        if 8 <= v <= 18 and 4 <= u <= U - 5 and v % 2 == 0:
            return shade(dark, 0.85)  # grade de ventilação
        if 22 <= v <= 25 and U // 2 - 5 <= u <= U // 2 + 5:
            return (240, 244, 250)  # etiqueta
        return mix(shade(body, 0.85), body, v / V)
    return fn


def vending_side(variant):
    body, dark = VENDING_COLORS[variant]

    def fn(u, v, U, V):
        if v < 2:
            return (58, 62, 74)
        if v >= V - 4:
            return (240, 244, 250) if v < V - 1 else (255, 255, 255)
        if 2 <= u <= 3:
            return mix(body, (255, 255, 255), 0.3)
        return mix(shade(body, 0.85), body, v / V)
    return fn


def vending(variant, f, frame=0):
    """Máquina de bebidas de 1 sqm (o Girar alterna entre de frente para sul e para leste): corpo colorido, vitrine com
    vidro e 3 prateleiras de produtos em pixel art (latas, garrafas e salgadinhos), painel com telinha que pisca."""
    img = canvas()
    hgt = 32
    # as costas encostadas na parede do lado oposto à frente (de frente para leste, encostada na parede da esquerda)
    x0, x1, y0, y1 = {'s': (3, 29, 1, 16), 'n': (3, 29, 15, 30), 'e': (1, 16, 3, 29), 'w': (15, 30, 3, 29)}[f]
    floor_shadow(img, x0, x1, y0, y1, 4, 80)
    body = VENDING_COLORS[variant][0]
    top = lambda u, v, U, V: (255, 255, 255) if min(u, v, U - 1 - u, V - 1 - v) == 0 else shade(body, 1.12)
    niches = Niches() if f == 's' else None
    if f == 's':
        box(img, x0, x1, y0, y1, 0, hgt, top=top, south=vending_front(variant, frame, niches), east=vending_side(variant))
        rows = VENDING_ROWS
        niches.stamp(img, x0, y1, 0, lambda r, i: (rows[r][i % 3], VENDING_PALETTE[(i + r * 2 + variant) % 6]),
                     spacing=4)
        glass_over(niches, img, x0, y1, 0, 0.14)
    elif f == 'n':
        box(img, x0, x1, y0, y1, 0, hgt, top=top, south=vending_back(variant), east=vending_side(variant))
    elif f == 'e':
        # de frente para leste a frente fica na face leste, vista de lado: a direita de quem olha é o norte, então o
        # desenho é espelhado (sem isso o teclado e os produtos ficavam trocados de lado, como na TV da parede)
        front = vending_front(variant, frame)
        box(img, x0, x1, y0, y1, 0, hgt, top=top, south=vending_side(variant),
            east=lambda u, v, U, V: front(U - 1 - u, v, U, V))
    else:
        box(img, x0, x1, y0, y1, 0, hgt, top=top, south=vending_side(variant), east=vending_back(variant))
    return outline(img)


# ---------------------------------------------------------------- móveis

def armchair(f):
    """Poltrona de tecido vermelho (1 sqm, gira): encosto, assento com almofada fofa e costura, braços dos dois lados.
    Lado a lado formam o sofá. Dá para subir nela (modelo passável com elevação)."""
    img = canvas()
    cloth = (198, 52, 62)
    footprint_shadow(img, f, 3, 29, 7, 28, 3, 60)

    def fabric(c, u, v):
        return grain(c, u, v, 0.035, 41)

    def upright(u, v, U, V):
        if v == 0:
            return shade(cloth, 0.6)
        return fabric(mix(shade(cloth, 0.85), cloth, v / V), u, v)

    def seat_top(u, v, U, V):
        puff = math.sin(math.pi * (u + 0.5) / U) * math.sin(math.pi * (v + 0.5) / V)
        c = mix(shade(cloth, 0.95), (236, 104, 112), puff * 0.8)
        if v == V - 2:
            c = mix(c, (255, 170, 176), 0.35)  # costura da frente
        return fabric(c, u, v)

    def seat_face(u, v, U, V):
        if v == 0:
            return shade(cloth, 0.55)
        if v == 1:
            return (80, 70, 74)  # pezinho
        return fabric(mix(shade(cloth, 0.8), cloth, v / V), u, v)
    soft = lambda u, v, U, V: fabric(shade(cloth, 1.12), u, v)
    parts = [
        {'box': (3, 29, 7, 12, 0, 19), 'faces': {'top': soft, 'front': upright, 'back': upright, 'left': upright,
                                                   'right': upright}},
        {'box': (8, 24, 12, 27, 0, 8), 'faces': {'top': seat_top, 'front': seat_face, 'back': seat_face,
                                                   'left': seat_face, 'right': seat_face}},
        {'box': (3, 8, 7, 27, 0, 13), 'faces': {'top': soft, 'front': upright, 'back': upright, 'left': upright,
                                                  'right': upright}},
        {'box': (24, 29, 7, 27, 0, 13), 'faces': {'top': soft, 'front': upright, 'back': upright, 'left': upright,
                                                    'right': upright}},
    ]
    draw_parts(img, parts, f)
    return outline(img)


def table(part):
    """Mesa de centro 2x2 (uma das 4 peças): tampo branco laqueado com borda vermelha e reflexo, pés cromados."""
    img = canvas()
    # a mesa inteira ocupa [6, 58) x [8, 56) em coordenadas de 2 sqm; cada peça desenha a parte do seu sqm
    col, row = {'tl': (0, 0), 'tr': (1, 0), 'bl': (0, 1), 'br': (1, 1)}[part]
    gx0, gx1, gy0, gy1 = 6, 58, 8, 56
    x0, x1 = max(gx0, col * 32) - col * 32, min(gx1, col * 32 + 32) - col * 32
    y0, y1 = max(gy0, row * 32) - row * 32, min(gy1, row * 32 + 32) - row * 32
    floor_shadow(img, x0, x1, y0, y1, 3, 32)
    for gx, gy in ((gx0 + 2, gy0 + 2), (gx1 - 4, gy0 + 2), (gx0 + 2, gy1 - 4), (gx1 - 4, gy1 - 4)):
        lx, ly = gx - col * 32, gy - row * 32
        if 0 <= lx < 32 and 0 <= ly < 32:
            box(img, lx, lx + 2, ly, ly + 2, 0, 9, south=lambda u, v, U, V: shade(SILVER, 1.1 if u == 0 else 0.85),
                east=lambda *a: SILVER_DARK)

    def top(u, v, U, V):
        gu, gv = u + x0 + col * 32, v + y0 + row * 32
        if gu in (gx0, gx1 - 1) or gv in (gy0, gy1 - 1):
            return RED if gv != gy1 - 1 else RED_LIGHT
        c = mix((236, 238, 243), WHITE, (gu - gx0 + gv - gy0) / 100)
        band = (gu - gx0) - (gv - gy0) * 0.6
        if 14 < band < 20 or 30 < band < 32:
            c = mix(c, (255, 255, 255), 0.7)
        return grain(c, gu, gv, 0.01, 43)

    def edge(u, v, U, V):
        return RED if v == V - 1 else RED_DARK
    box(img, x0, x1, y0, y1, 9, 11, top=top, south=edge if row == 1 else None, east=edge if col == 1 else None)
    return img


def plant():
    """Planta em vaso, em pixel art: copa compacta de 9 folhas largas e pontudas abertas em estrela (5 embaixo, 4 em
    cima) e o vaso baixo cor de malva aparecendo embaixo à direita. As folhas são montadas em 3D (na projeção de 45
    graus do jogo) só para saber qual folha aparece em cada pixel; cada folha tem a metade de cima clara e a de baixo
    escura, a nervura central escura, a borda iluminada puxando para o verde-limão, linha escura onde uma folha passa
    na frente da outra e contorno verde quase preto."""
    K = 4
    light = (-0.45, -0.45, 0.77)
    greens = [(10, 34, 20), (30, 72, 30), (52, 106, 38), (82, 146, 48), (128, 188, 70), (186, 222, 110)]
    mauve = [(58, 42, 54), (104, 80, 94), (146, 120, 130), (178, 156, 160), (212, 194, 196)]
    buf = {}  # (sx, sy) em 4x -> (profundidade, peça, tom)

    def norm(v):
        n = math.sqrt(sum(c * c for c in v)) or 1
        return tuple(c / n for c in v)

    def plot(x, y, h, piece, tone):
        sx, sy = int((O + x - h) * K), int((O + y - h) * K)
        d = x + y + h
        old = buf.get((sx, sy))
        if old is None or old[0] <= d:
            buf[(sx, sy)] = (d, piece, tone)

    cx, cy = 16.5, 20.5
    R, H = 6.2, 6.0
    # vaso baixo: lateral malva com brilho à esquerda e a terra escura em cima
    for hi in range(int(H * K) + 1):
        h = hi / K
        r = R * (0.86 + 0.14 * h / H)
        n_t = int(2 * math.pi * r * K * 1.8)
        for i in range(n_t):
            th = 2 * math.pi * i / n_t
            nx, ny = math.cos(th), math.sin(th)
            lam = max(0.0, nx * light[0] + ny * light[1] + 0.35)
            tone = 1 + min(3, int(lam * 3.2))
            if h > H - 0.8:
                tone = 4  # borda do vaso
            plot(cx + nx * r, cy + ny * r, h, 'pot', tone)
    for ri in range(int(R * K)):
        r = ri / K
        n_t = max(6, int(2 * math.pi * r * K * 1.8))
        for i in range(n_t):
            th = 2 * math.pi * i / n_t
            plot(cx + math.cos(th) * r, cy + math.sin(th) * r, H, 'soil', 0)

    # folhas: (azimute em graus, 0 = leste, 90 = sul; inclinação para cima; caule; comprimento; largura)
    leaves = []
    for i in range(5):
        leaves.append((i * 72 + 20, 14, 1.5, 15.5, 5.6))
    for i in range(4):
        leaves.append((i * 90 + 55, 44, 3.0, 12.5, 5.0))
    top = (cx - 0.8, cy - 0.8, H + 1.0)
    for idx, (az, el, stem, length, width) in enumerate(leaves):
        a, e = math.radians(az), math.radians(el)
        d0 = (math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))
        side = (-math.sin(a), math.cos(a), 0.0)
        base = tuple(top[k] + d0[k] * stem for k in range(3))
        droop = 0.8 * math.cos(e) + 0.1
        n_t = int(length * K * 3)
        for it in range(n_t + 1):
            t = it / n_t
            c0 = (base[0] + d0[0] * length * t, base[1] + d0[1] * length * t,
                  base[2] + d0[2] * length * t - 0.45 * droop * length * t * t)
            half = width * math.sin(math.pi * min(1.0, t ** 0.7)) ** 0.9  # larga no meio e pontuda
            n_s = max(2, int(half * K * 2.6))
            for js in range(-n_s, n_s + 1):
                sv = js / n_s
                p = (c0[0] + side[0] * half * sv, c0[1] + side[1] * half * sv, c0[2] - 0.22 * half * sv * sv)
                # metade de cima (a que pega luz: lado esquerdo/de cima) clara, a outra escura
                up = (side[0] * sv * light[0] + side[1] * sv * light[1]) < 0
                tone = 3 if up else 2
                if el > 30 and up:
                    tone = 4  # as folhas de cima pegam mais luz
                if not up and t < 0.35:
                    tone = 1  # perto do centro, embaixo das outras
                if abs(sv) < 0.1 and t < 0.9:
                    tone = 1  # nervura
                elif abs(sv) > 0.8 and up and t > 0.25:
                    tone = 5 if el > 30 else 4  # borda iluminada
                plot(p[0], p[1], p[2], ('leaf', idx), min(5, tone))

    # reduz para 1x: em cada pixel vale a peça que mais aparece na frente, com o tom mais comum dela
    cells = {}
    for (sx, sy), sample in buf.items():
        cells.setdefault((sx // K, sy // K), []).append(sample)
    pix = {}
    for key, samples in cells.items():
        if len(samples) < K * K * 0.45:
            continue
        front = max(sm[0] for sm in samples)
        near = [sm for sm in samples if sm[0] > front - 1.5]
        count = {}
        for d, piece, tone in near:
            count[piece] = count.get(piece, 0) + 1
        piece = max(count, key=count.get)
        tones = [sm[2] for sm in near if sm[1] == piece]
        tone = max(set(tones), key=tones.count)
        pix[key] = (piece, tone, max(sm[0] for sm in near if sm[1] == piece))
    img = canvas()
    for (x, y), (piece, tone, d) in pix.items():
        if piece == 'soil':
            c = (52, 34, 26)
        elif piece == 'pot':
            c = mauve[tone]
        else:
            c = greens[tone]
        img.putpixel((x, y), c + (255,))
    for (x, y), (piece, tone, d) in pix.items():
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            o = pix.get((x + dx, y + dy))
            if o is None:
                img.putpixel((x, y), ((26, 20, 26) if piece == 'pot' else greens[0]) + (255,))
                break
            if o[0] != piece and o[2] >= d:
                img.putpixel((x, y), (mauve[0] if piece == 'pot' else greens[1]) + (255,))  # folha passando na frente
                break
    out = canvas()
    floor_shadow(out, int(cx - R), int(cx + R), int(cy - R), int(cy + R), 4, 75)
    out.alpha_composite(img)
    return out


def tv_off(gu, v, W, H, side=False):
    """Tela de TV desligada (gu, v dentro da tela, v = 0 embaixo): preto-azulado com um degradê bem leve e o reflexo do
    vidro, uma faixa larga e suave com um fio de brilho mais forte. side: a TV da parede da esquerda (face leste); lá a
    faixa segue a coluna da face (gu), que na tela vira uma diagonal certinha de 45 graus (inclinada pela altura, ela
    virava uma escadinha irregular de pixels)."""
    c = mix((14, 16, 24), (30, 34, 46), v / max(1, H - 1))
    if side:
        # TV da parede da esquerda: na face leste cada altura (v) é uma coluna da tela, então faixas por v ficam
        # retas e verticais na tela (as diagonais por gu ainda pareciam pixeladas); por baixo, um brilho suave
        c = mix(c, (60, 70, 92), 0.35 * (1 - gu / max(1, W - 1)) * (v / max(1, H - 1)))
        d = v
        bands = ((H * 0.72, 2.5, 0.12), (H * 0.40, 1.2, 0.18))
    else:
        d = gu + (H - 1 - v) * 1.2
        bands = ((W * 0.32, 7.0, 0.16), (W * 0.32 + 9, 1.6, 0.28), (W * 0.72, 3.5, 0.08))
    for center, width, k in bands:
        x = abs(d - center)
        if x < width:
            t = 1 - x / width
            c = mix(c, (210, 222, 240), k * t * t * (3 - 2 * t))  # falloff suave (smoothstep)
    return c


def wall_tv(part):
    """TV de tela plana presa na parede do fundo (2 sqm de largura, peça esquerda ou direita): moldura fina escura,
    borda prateada embaixo com o LED vermelho de stand-by e a tela desligada com o reflexo do vidro (tv_off). Fica na
    face sul da parede de cima (y = 32), entre as alturas 9 e 29. Peças top/bottom: a mesma TV na parede da esquerda
    (face leste, x = 32), descendo de um sqm para o de baixo."""
    img = canvas()
    off = 0 if part in ('left', 'top') else 32
    gx0, gx1 = 5, 59  # a tela inteira em coordenadas de 2 sqm
    h0, h1 = 9, 29
    W, H = gx1 - gx0, h1 - h0
    lx0, lx1 = max(gx0, off) - off, min(gx1, off + 32) - off
    if off:
        lx0 -= 1  # a 2ª peça começa 1 px antes: a parede do sqm dela é desenhada por cima da ponta da 1ª e abria um furo

    def front(u, v, U, V):
        gu = u + lx0 + off - gx0
        if part in ('top', 'bottom'):
            gu = W - 1 - gu  # na parede da esquerda a tela é vista de lado: a direita de quem olha é o norte
        if v <= 1:
            if gu == W - 6 and v == 1:
                return (230, 50, 50)  # LED de stand-by
            return (176, 182, 194) if v == 1 else (130, 136, 150)  # barra prateada de baixo
        if gu <= 0 or gu >= W - 1 or v >= V - 1:
            return (24, 26, 32)
        if gu == 1 or gu == W - 2 or v == V - 2 or v == 2:
            return (38, 41, 50)
        return tv_off(gu - 2, v - 3, W - 4, V - 5, side=part in ('top', 'bottom'))

    # sem a luz automática do box: a quina clara/escura dela entra na ponta de cada peça e marcava o meio da TV
    dark = lambda u, v, U, V: (40, 44, 54)
    if part in ('left', 'right'):
        box(img, lx0, lx1, 30, 32, h0, h1, top=lambda u, v, U, V: (60, 64, 76), south=front,
            east=dark if part == 'right' else None, light=False)
    else:
        box(img, 30, 32, lx0, lx1, h0, h1, top=lambda u, v, U, V: (60, 64, 76), east=front,
            south=dark if part == 'bottom' else None, light=False)
    return img


# ---------------------------------------------------------------- saída

def entries():
    """[(nome do item, arquivo, imagem ou lista de quadros, modelo, tamanho, duração, atributos do items.xml)]"""
    out = []
    def add(name, file, img, template, size=(2, 2), duration=200, attrs=None, rotate=None):
        out.append((name, file, img if isinstance(img, list) else [img], template, size, duration, attrs or {}, rotate))
    add('pokecenter wall', 'ext_wall_h', wall_h(ext_face), T_WALL_H)
    add('pokecenter wall', 'ext_wall_v', wall_v(ext_face), T_WALL_V)
    for kind in ('s', 'l', 'm', 'r'):
        add('pokecenter window', 'ext_window_h_' + kind, wall_h(window_face(kind)), T_WALL_H)
        add('pokecenter window', 'ext_window_v_' + kind, wall_v(window_face(kind)), T_WALL_V)
    add('glass wall', 'ext_glass_h', wall_h(ext_glass), T_WALL_H)
    add('pokecenter wall', 'ext_corner', corner(ext_face), T_CORNER)
    add('pokecenter wall', 'ext_pole', pole(ext_face), T_POLE)
    add('pokecenter wall', 'int_wall_h', int_wall_h(int_face), T_WALL_H)
    add('pokecenter wall', 'int_wall_v', int_wall_v(int_face), T_WALL_V)
    add('pokecenter wall', 'int_pole', int_pole(int_face), T_POLE)
    for part, side in enumerate(('left', 'mid', 'right')):
        for stage in DOOR_STAGES:
            add('automatic door', 'door_%s_%s' % (side, stage), wide_door(stage, part), T_DOOR)
    for piece in ('tl', 'tr', 'bl', 'br'):
        if piece in ('tl', 'tr'):
            add('stairs', 'stairs_up_' + piece, stairs_up(piece), T_STAIRS_UP, attrs={'floorchange': 'north'})
        else:
            add('stairs', 'stairs_up_' + piece, stairs_up(piece), T_SEAT)  # fileira de baixo: passável e elevada
        add('stairs', 'stairs_down_' + piece, stairs_down(piece), T_STAIRS_DOWN, (1, 1), attrs={'floorchange': 'down'})
        add('stair railing', 'stairs_rail_' + piece, stairs_rail(piece), T_DOOR)
        if piece in ('tr', 'br'):
            add('stair railing', 'stairs_up_rail_' + piece, stairs_up_rail(piece), T_DOOR)
    for side in ('left', 'right'):
        add('stair landing', 'stairs_landing_' + side, stairs_landing(side), T_DECOR)
    # escada encostada na quina chanfrada: o patamar da esquerda recortado e o degrau de cima à esquerda passável sem
    # floorchange (em cima o sqm dele é a quina): quem pisa nele sobe pelo sqm da direita (MoveEvent no servidor)
    add('stair landing', 'stairs_landing_left_cut', stairs_landing('left', cut=True), T_DECOR)
    add('stairs', 'stairs_up_tl_side', stairs_up('tl'), T_SEAT)
    for variant, color in enumerate(('red', 'blue')):
        # só as direções vistas de frente (s) e de lado (e): o Girar alterna entre as duas
        for f in ('s', 'e'):
            add('vending machine', 'vending_%s_%s' % (color, f), [vending(variant, f, fr) for fr in range(2)],
                T_ROT_BLOCK, duration=700, rotate='vending_' + color)
    add('pokecenter floor', 'floor', floor_tile(), T_FLOOR, (1, 1))
    for file, img in nine('red carpet', carpet):
        add('red carpet', file, img, T_CARPET, (1, 1))
    for file, img in nine('pokecenter roof', roof):
        add('pokecenter roof', file, img, T_ROOF, (1, 1))
    # beirada do telhado: item invisível que bloqueia a passagem nos sqm cortados pela diagonal das quinas (o chão do
    # roof_cut é inteiro, então dava para andar na parte transparente e ficar voando fora do telhado)
    add('roof edge', 'roof_block', Image.new('RGBA', (32, 32), (0, 0, 0, 0)), T_COUNTER, (1, 1))
    for kind in ('small', 'medium', 'tall'):
        add('air conditioner', 'ac_' + kind, [ac(kind, fr) for fr in range(AC_FRAMES)], T_DECOR, duration=110)
    for part in ('left', 'right'):
        add('air conditioner', 'ac_large_' + part, [ac('large', fr, part) for fr in range(AC_FRAMES)], T_DECOR,
            duration=110)
    for part in ('left', 'mid', 'monitor', 'right', 'end'):
        add('counter', 'counter_' + part, counter(part), T_COUNTER)
    for f in FACINGS:
        add('healing machine', 'machine_' + f, [machine(f, fr) for fr in range(MACHINE_FRAMES)], T_ROT_BLOCK, duration=180,
            rotate='machine')
    for f in FACINGS:
        add('pokemon pc', 'pc_' + f, [pc(f, fr) for fr in range(3)], T_ROT_BLOCK, duration=500, rotate='pc')
    for f in FACINGS:
        add('armchair', 'armchair_' + f, armchair(f), T_ROT_SEAT, rotate='armchair')
    for part in ('tl', 'tr', 'bl', 'br'):
        add('coffee table', 'table_' + part, table(part), T_COUNTER)
    add('potted plant', 'plant', plant(), T_DECOR)
    for part in ('left', 'right', 'top', 'bottom'):
        add('flat screen tv', 'wall_tv_' + part, wall_tv(part), T_DECOR,
            attrs={'description': 'Use para ver os canais ao vivo.'})
    # quinas chanfradas (uma parede só por quina, as mesmas peças nos dois andares), pisos divididos (térreo com o
    # chão da praça, andar de cima transparente fora) e telhado recortado; o layout vai para o mapgen
    import corner_walls as cw
    cut = cw.Building(CENTER_W, CENTER_H, CENTER_ORIGIN, chamfer=32).pieces(ext_face, int_face, floor_tile(), roof)
    slivers = set(cut['layout']['slivers'])
    for (tx, ty), img in sorted(cut['walls'].items()):
        add('pokecenter wall', 'corner_%d_%d' % (tx, ty), img, T_SLIVER if (tx, ty) in slivers else T_WALL_H)
    for (tx, ty), img in sorted(cut['grounds'].items()):
        add('pokecenter floor', 'ground_%d_%d' % (tx, ty), img, T_FLOOR, (1, 1))
        add('pokecenter floor', 'upfloor_%d_%d' % (tx, ty), cut['uppers'][(tx, ty)], T_FLOOR, (1, 1))
    for (tx, ty), img in sorted(cut['roofs'].items()):
        add('pokecenter roof', 'roof_cut_%d_%d' % (tx, ty), img, T_ROOF, (1, 1))
    os.makedirs(OUT, exist_ok=True)
    json.dump(cut['layout'], open(os.path.join(OUT, 'layout.json'), 'w'), indent=1)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        if f.endswith('.png'):
            os.remove(os.path.join(OUT, f))
    items = [i for i in json.load(open(LIST, encoding='utf-8')) if not i['png'].startswith(PREFIX)]
    made = entries()
    for name, file, frames, template, size, duration, attrs, rotate in made:
        w, h = size
        sheet = Image.new('RGBA', (w * 32, h * 32 * len(frames)), (0, 0, 0, 0))
        for i, f in enumerate(frames):
            sheet.paste(f, (0, i * h * 32))
        sheet.save(os.path.join(OUT, file + '.png'))
        entry = {'name': name, 'png': PREFIX + file + '.png', 'duration': duration, 'template': template,
                 'size': [w, h], 'key': 'pokecenter/' + file}
        if attrs:
            entry['attributes'] = attrs
        if rotate:
            entry['rotate'] = rotate  # o import_items.py liga as 4 direções por rotateTo
        items.append(entry)
    json.dump(items, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('%d sprites do Centro Pokémon em items/pokecenter; rode o import_items.py' % len(made))


if __name__ == '__main__':
    main()
