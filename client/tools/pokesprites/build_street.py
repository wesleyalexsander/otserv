"""Desenha os sprites de rua americana (asfalto, faixa dupla amarela no meio, tracejado branco entre faixas, faixa de
pedestres em barras largas, linha de parada, calçada de concreto com guia e sarjeta, esquinas arredondadas, rampa com
piso tátil, boca de lobo, tampa de bueiro e poste de LED) em items/street e registra no items.json, para o import_items.py.

Tudo é piso de 32x32 (modelo 406, o mesmo piso do Centro), menos o poste (2x2, modelo 1479, o street lamp). As peças com "_h" são da rua na horizontal (os carros
andam de leste a oeste) e as com "_v" da rua na vertical. A guia da calçada leva o lado onde está a rua: curb_s é a
calçada com a rua ao sul; corner_out_se é a quina do quarteirão com a rua ao sul e a leste; corner_in_se é a calçada
que contorna a rua só na diagonal sudeste. A face da guia só aparece quando ela vira para o sul ou para o leste (o lado
que a câmera vê).

Medidas (1 sqm ~ 1 m): linhas de 3 px, faixa dupla amarela 3 + 4 + 3 px no meio do sqm, tracejado de 24 px (alterne
dash e asfalto liso), faixa de pedestres de 2 sqm (peças _a e _b) com barras de 8 px a cada 16 px, linha de parada de
8 px.

Uso (na raiz do client):  python tools/pokesprites/build_street.py [--preview saida.png]   e depois o import_items.py
  --preview monta um cruzamento de exemplo (avenida de 4 faixas com rua de 2) só com os PNGs gerados
"""
import json
import math
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from build_pokecenter import T_FLOOR, clamp, grain, mix, noise, shade  # noqa: E402

OUT = os.path.join(HERE, 'items', 'street')
LIST = os.path.join(HERE, 'items.json')
PREFIX = 'tools/pokesprites/items/street/'

ASPHALT = (66, 68, 73)
ASPHALT_LIGHT = (96, 98, 103)
ASPHALT_DARK = (46, 47, 51)
TAR = (34, 35, 38)
WHITE = (234, 234, 226)
YELLOW = (230, 180, 54)
CONCRETE = (180, 178, 171)
CONCRETE_JOINT = (148, 146, 140)
TACTILE = (214, 166, 52)


def tile(fn):
    img = Image.new('RGBA', (32, 32))
    for y in range(32):
        for x in range(32):
            img.putpixel((x, y), fn(x, y)[:3] + (255,))
    return img


# ---------------------------------------------------------------- asfalto e tinta

def asphalt(x, y, seed=0):
    """Asfalto com brita: grão fino, pedrinhas claras e poros escuros espalhados (ruído fixo, emenda sem costura)."""
    n = noise(x, y, 101 + seed)
    if n > 0.88:
        c = mix(ASPHALT, ASPHALT_LIGHT, 0.5 + (n - 0.88) * 4)
    elif n < -0.9:
        c = ASPHALT_DARK
    else:
        c = ASPHALT
    return grain(c, x, y, 0.05, 7 + seed)


def paint(color, x, y, seed=0):
    """Tinta de pista gasta: alguns pontos deixam a brita aparecer."""
    base = asphalt(x, y)
    n = noise(x, y, 331 + seed)
    if n > 0.92:
        return mix(color, base, 0.55)
    if n > 0.8:
        return mix(color, base, 0.18)
    return grain(color, x, y, 0.03, 19 + seed)


def marked(marks, seed=0):
    """Asfalto com marcações: marks(x, y) -> cor da tinta ou None."""
    def fn(x, y):
        c = marks(x, y)
        return paint(c, x, y, seed) if c else asphalt(x, y)
    return tile(fn)


def across(axis, x, y):
    """Coordenada transversal à rua (y na horizontal, x na vertical) e a longitudinal."""
    return (y, x) if axis == 'h' else (x, y)


def center_line(axis):
    def marks(x, y):
        t, _ = across(axis, x, y)
        return YELLOW if 11 <= t <= 13 or 18 <= t <= 20 else None
    return marked(marks, 1)


def dash_line(axis):
    def marks(x, y):
        t, s = across(axis, x, y)
        return WHITE if 14 <= t <= 16 and 2 <= s <= 29 else None
    return marked(marks, 2)


def solid_line(axis):
    def marks(x, y):
        t, _ = across(axis, x, y)
        return WHITE if 14 <= t <= 16 else None
    return marked(marks, 3)


def edge_line(side):
    """Linha branca contínua da borda da pista, a 4 px do lado da calçada."""
    def marks(x, y):
        d = {'n': y, 's': 31 - y, 'w': x, 'e': 31 - x}[side]
        return WHITE if 4 <= d <= 6 else None
    return marked(marks, 4)


def crosswalk(axis, part):
    """Faixa de pedestres de 2 sqm no sentido dos carros: barras de 8 px a cada 16 px, paralelas à rua."""
    def marks(x, y):
        t, s = across(axis, x, y)
        bar = 4 <= t % 16 <= 11
        inside = s >= 4 if part == 'a' else s <= 27
        return WHITE if bar and inside else None
    return marked(marks, 5)


def stop_line(side):
    """Linha de parada de 8 px encostada no lado `side` do sqm (antes da faixa de pedestres)."""
    def marks(x, y):
        d = {'n': y, 's': 31 - y, 'w': x, 'e': 31 - x}[side]
        return WHITE if 2 <= d <= 9 else None
    return marked(marks, 6)


def asphalt_variant(seed):
    return tile(lambda x, y: asphalt(x, y, seed))


def asphalt_patch():
    """Remendo de asfalto mais novo (um pouco mais escuro e liso), de borda irregular e selada com piche."""
    def inside(x, y):
        wob = 1.6 * noise(x // 3, y // 3, 41)
        return 5 + wob <= x <= 25 + wob and 8 - wob <= y <= 25 - wob

    def fn(x, y):
        if inside(x, y):
            if not all(inside(x + dx, y + dy) for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1))):
                return mix(asphalt(x, y, 2), TAR, 0.55)
            return grain(mix(ASPHALT_DARK, ASPHALT, 0.6), x, y, 0.035, 5)
        return asphalt(x, y, 2)
    return tile(fn)


def crack_path():
    pts = set()
    for i in range(40):
        t = i / 39
        x = 2 + t * 27
        y = 20 + 7 * math.sin(t * 5.1) - 9 * t
        pts.add((int(round(x)), int(round(y))))
        if 12 <= i <= 20:  # galho da rachadura
            pts.add((int(round(x - 2)), int(round(y + (i - 12) * 0.9 + 1))))
    return pts


CRACK = crack_path()


def asphalt_crack():
    """Rachadura selada com piche (a "cobrinha" preta das ruas americanas)."""
    def fn(x, y):
        if (x, y) in CRACK:
            return TAR
        if any((x + dx, y + dy) in CRACK for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1))):
            return mix(asphalt(x, y, 3), TAR, 0.45)
        return asphalt(x, y, 3)
    return tile(fn)


# ---------------------------------------------------------------- supersampling

SS = 4  # amostras por px em cada eixo: bordas curvas (guia, bueiro, pontos do piso tátil) saem suaves


def tile_ss(fn, k=SS):
    """Sqm de 32x32 com fn(xf, yf, ix, iy) avaliada k x k vezes por px (xf, yf contínuos em 0..32; ix, iy o px, para o
    ruído do material ficar na escala do sqm) e a média das amostras."""
    img = Image.new('RGBA', (32, 32))
    for iy in range(32):
        for ix in range(32):
            acc = [0.0, 0.0, 0.0]
            for sy in range(k):
                for sx in range(k):
                    c = fn(ix + (sx + 0.5) / k, iy + (sy + 0.5) / k, ix, iy)
                    acc[0] += c[0]
                    acc[1] += c[1]
                    acc[2] += c[2]
            n = k * k
            img.putpixel((ix, iy), (clamp(acc[0] / n), clamp(acc[1] / n), clamp(acc[2] / n), 255))
    return img


LIGHT2 = (-0.62, -0.78)  # luz vinda de cima e da esquerda, na tela


def relief(height, x, y, e=0.25):
    """Quanto a superfície de altura height(x, y) vira para a luz: > 0 clareia, < 0 escurece (diferenças finitas)."""
    gx = (height(x + e, y) - height(x - e, y)) / (2 * e)
    gy = (height(x, y + e) - height(x, y - e)) / (2 * e)
    return -(gx * LIGHT2[0] + gy * LIGHT2[1])


# ---------------------------------------------------------------- tampa de bueiro

IRON_BASE = (74, 74, 76)
IRON_HI = (150, 148, 142)
IRON_LO = (34, 34, 37)
RUST = (126, 72, 42)


def manhole():
    """Tampa de ferro fundido (r 11,5) num aro de aço, dentro de um remendo redondo de asfalto: relevo de anéis, raios
    e losangos que pega a luz de cima e da esquerda, dois furos de içar e ferrugem nos baixos. Fica maior que a
    medida real (~66 cm daria r 6,6): o usuário preferiu assim. M reduz o desenho se um dia precisar."""
    C = 16.0
    M = 1.0

    def height(x, y):
        dx, dy = (x - C) / M, (y - C) / M
        r = math.hypot(dx, dy)
        if r > 11.5:
            return 0.0
        if r > 10.4:  # borda chanfrada da tampa
            return 1.0 - (r - 10.4) / 1.1 * 0.6
        a = math.atan2(dy, dx)
        h = 1.0
        if abs(r - 3.0) < 0.55 or abs(r - 7.0) < 0.5 or abs(r - 9.7) < 0.45:
            h += 0.5  # anéis em relevo
        elif 3.5 < r < 6.5 and abs(((a / (2 * math.pi) * 12) % 1) - 0.5) > 0.42:
            h += 0.45  # raios entre os anéis de dentro
        elif 7.5 < r < 9.2:
            u, v = (dx + dy) / 1.414, (dx - dy) / 1.414
            if min(abs((u % 2.6) - 1.3), abs((v % 2.6) - 1.3)) > 0.9:
                h += 0.35  # losangos do anel de fora
        if r < 1.6:
            h += 0.4  # botão do meio
        for hx in (-5.0, 5.0):  # furos de içar
            if math.hypot(dx - hx, dy) < 0.9:
                h -= 0.9
        return h

    def fn(x, y, ix, iy):
        r = math.hypot(x - C, y - C) / M
        if r > 14.0:
            return asphalt(ix, iy, 1)
        if r > 12.6:  # remendo de asfalto liso em volta do aro
            return grain(mix(ASPHALT_DARK, ASPHALT, 0.55), ix, iy, 0.03, 8)
        if r > 11.6:  # aro de aço
            lit = -((x - C) * LIGHT2[0] + (y - C) * LIGHT2[1]) / (r * M)
            return mix(IRON_LO, IRON_HI, 0.35 + 0.35 * lit if r < 12.1 else 0.2 - 0.15 * lit)
        if r > 11.45:
            return IRON_LO  # fresta entre o aro e a tampa
        h = height(x, y)
        k = max(-1.0, min(1.0, relief(height, x, y) * 1.6 * M))
        c = mix(IRON_BASE, IRON_HI, k) if k > 0 else mix(IRON_BASE, IRON_LO, -k)
        if h < 0.5:
            c = IRON_LO
        elif h <= 1.0 and noise(ix // 2, iy // 2, 9) > 0.45:
            c = mix(c, RUST, 0.35)  # ferrugem nos baixos
        return grain(c, ix, iy, 0.04, 4)
    return tile_ss(fn)


# ---------------------------------------------------------------- calçada e guia

def smooth_noise(x, y, cell, seed):
    """Ruído suave (interpolado entre os pontos de uma grade de `cell` px), para manchas sem degraus."""
    gx, gy = x / cell, y / cell
    x0, y0 = int(math.floor(gx)), int(math.floor(gy))
    fx, fy = gx - x0, gy - y0
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    n00, n10 = noise(x0, y0, seed), noise(x0 + 1, y0, seed)
    n01, n11 = noise(x0, y0 + 1, seed), noise(x0 + 1, y0 + 1, seed)
    return (n00 * (1 - fx) + n10 * fx) * (1 - fy) + (n01 * (1 - fx) + n11 * fx) * fy


SIDEWALK_TINTS = [(181, 179, 172), (176, 175, 169), (184, 181, 173)]


def concrete(x, y, ix, iy, variant=0):
    """Placa de concreto da calçada (uma por sqm): junta riscada entre as placas, faixa alisada pela colher em volta
    (borda de 2 px mais lisa e clara), miolo com textura de vassoura e manchas suaves."""
    base = SIDEWALK_TINTS[variant % len(SIDEWALK_TINTS)]
    e = min(x, y, 32 - x, 32 - y)  # distância até a borda da placa
    if x < 0.7 or y < 0.7:
        return mix(CONCRETE_JOINT, (112, 110, 105), 0.4)  # junta (sulco) no lado de cima e da esquerda
    if x < 1.2 or y < 1.2:
        return shade(base, 0.9)  # sombra do sulco
    if e < 2.8:
        return grain(shade(base, 1.05), ix, iy, 0.012, 21 + variant)  # borda alisada
    if e < 3.2:
        return shade(base, 0.95)  # risco da colher entre a borda e o miolo
    streak = noise(iy, ix // 7, 31 + variant) * 0.018  # vassoura: riscos finos de um lado ao outro
    stain = max(0.0, smooth_noise(x, y, 7.0, 50 + variant) - 0.35) * 0.09
    return grain(shade(base, 1 + streak - stain), ix, iy, 0.03, 11 + variant)


SIDEWALK_CRACK = [(6 + i * 0.7, 4 + i + 2 * math.sin(i * 0.5)) for i in range(27)]


def sidewalk(cracked=False, variant=0):
    def fn(x, y, ix, iy):
        if cracked:
            d = min(math.hypot(x - px, y - py) for px, py in SIDEWALK_CRACK)
            if d < 0.45:
                return (96, 94, 90)
            if d < 1.0:
                return shade(concrete(x, y, ix, iy, variant), 0.9)
        return concrete(x, y, ix, iy, variant)
    return tile_ss(fn)


def curb_geom(kind, x, y):
    """Distância (px, contínua) do ponto até a borda da rua, medida para dentro da calçada, e a normal que aponta para a
    rua. kind: 'n'/'s'/'e'/'w' (guia reta), 'out_ne'... (quina do quarteirão, rua nos dois lados) ou 'in_ne'... (a rua
    só na diagonal). A quina é desenhada no quadrante sudeste e espelhada."""
    if len(kind) == 1:
        return {'s': (32 - y, (0, 1)), 'n': (y, (0, -1)), 'e': (32 - x, (1, 0)), 'w': (x, (-1, 0))}[kind]
    shape, corner = kind.split('_')
    sx = 1 if 'e' in corner else -1
    sy = 1 if 's' in corner else -1
    X = x if sx > 0 else 32 - x
    Y = y if sy > 0 else 32 - y
    if shape == 'out':
        R = 17
        c = 32 - R
        if X <= c:
            d, n = 32 - Y, (0, 1)
        elif Y <= c:
            d, n = 32 - X, (1, 0)
        else:
            r = math.hypot(X - c, Y - c) or 1e-6
            d, n = R - r, ((X - c) / r, (Y - c) / r)
    else:
        dx, dy = 32 - X, 32 - Y
        r = math.hypot(dx, dy) or 1e-6
        d, n = r, (dx / r, dy / r)
    return d, (n[0] * sx, n[1] * sy)


# escala (pesquisa, 2026-12-29): o player humano tem ~60 px de x+y, a altura h entra 2 vezes: ~1,75 m = h 25, então
# na altura 1 m ~ 14,5 px; na largura 1 m ~ 20 px (a altura aparece na diagonal, 1,41x mais longa na tela)
HEIGHT_PX, WIDTH_PX = 14.5, 20.0
# sarjeta de concreto 45-60 cm (8 px), face da guia de 15 cm (h ~2 px), topo da guia 15 cm (3 px), em px inteiros
GUT, FACE, TOP = 8, 2, 3
GUTTER_C = (160, 158, 151)
FACE_HI, FACE_LO = (158, 156, 150), (100, 99, 95)
TOP_C = (208, 206, 199)
NOSE_C = (234, 232, 226)
IRON_MID = (104, 104, 104)


def curb_pixel(kind, x, y, ix, iy, feature=None, variant=0):
    d, (nx, ny) = curb_geom(kind, x, y)
    visible = nx + ny > 0.05  # face virada para o sul/leste: a câmera vê
    face = FACE if visible else 1
    straight = len(kind) == 1
    t = (x if kind in ('n', 's') else y) if straight else 0  # posição ao longo da guia reta
    joint = straight and t < 1  # junta da guia, alinhada com a da calçada
    if feature == 'drain':
        c = drain_pixel(int(d), int(t), visible, face, ix, iy)
        if c:
            return c
    if feature == 'ramp' and 1 <= t < 31:
        c = ramp_pixel(int(d), int(t), ix, iy, x, y)
        if c:
            return c
    if d < 0:
        return asphalt(ix, iy)
    if d < 1:
        return mix(GUTTER_C, ASPHALT_DARK, 0.55)  # emenda do asfalto com a sarjeta
    if d < GUT:
        c = grain(GUTTER_C, ix, iy, 0.035, 3)
        if d >= GUT - 1:
            c = mix(c, (118, 114, 106), 0.35)  # sujeira que junta no pé da guia
        if visible and d >= GUT - 2:
            c = shade(c, 0.78 if d >= GUT - 1 else 0.9)  # sombra da guia na sarjeta
        return shade(c, 0.85) if joint else c
    if d < GUT + face:
        if not visible:
            return (92, 90, 87)  # vê-se só o canto de cima da face, contra a luz
        k = (d - GUT) / face  # 0 no pé, 1 em cima
        return shade(grain(mix(FACE_LO, FACE_HI, k), ix, iy, 0.03, 4), 0.85 if joint else 1)
    top = d - GUT - face
    if top < 1:
        return NOSE_C  # quina arredondada pegando a luz
    if top < TOP:
        c = grain(TOP_C if top < TOP - 1 else shade(TOP_C, 0.95), ix, iy, 0.02, 5)
        return shade(c, 0.8) if joint else c
    if top < TOP + 1:
        return (146, 144, 138)  # junta entre a guia e a calçada
    return concrete(x, y, ix, iy, variant)


def iron(ix, iy, k=1.0, seed=0):
    """Ferro fundido de rua: cinza escuro com grão, ferrugem e sujeira em manchas."""
    c = grain(shade(IRON_BASE, k), ix, iy, 0.07, 60 + seed)
    rust = smooth_noise(ix + 0.5, iy + 0.5, 3.0, 61 + seed)
    if rust > 0.25:
        c = mix(c, RUST, min(0.5, (rust - 0.25) * 1.2))
    return c


def drain_pixel(r, c, visible, face, ix, iy):
    """Boca de lobo (r = fileira a partir da rua, c = coluna ao longo da guia): grelha de ferro fundido na sarjeta
    (moldura, barras com a quina de cima clara, vãos que escurecem para o fundo, ferrugem e sujeira), avental de
    concreto manchado em volta e, na guia, a boca funda (escura, com a umidade) e a chapa de aço gasta por cima;
    quando a face da guia não aparece, uma tampa de aço com nervuras no topo da guia."""
    if r < GUT:
        if c in (6, 25):
            return grain(mix((170, 168, 160), (120, 116, 106), 0.3), ix, iy, 0.04, 62)  # avental de concreto
        if 7 <= c <= 24 and r < GUT - 1:
            if r in (0, GUT - 2) or c in (7, 24):
                return iron(ix, iy, 1.25 if (r == GUT - 2 or c == 7) else 0.95, 1)  # moldura
            if (c - 8) % 2 == 0:
                return iron(ix, iy, 1.35 if r == 1 else 1.0 - 0.04 * r, 2)  # barra
            return mix((34, 33, 32), (5, 5, 6), (r - 1) / (GUT - 3))  # vão, mais escuro no fundo
        return None
    if visible and r < GUT + face and 6 <= c <= 25:
        k = r - GUT
        side = min(c - 6, 25 - c)
        base = ((34, 33, 32), (12, 12, 13), (20, 20, 21))[min(k, 2)]
        return grain(shade(base, 1.3 - 0.1 * min(side, 3)), ix, iy, 0.08, 63)  # boca funda, umidade nas pontas
    if visible and r == GUT + face and 5 <= c <= 26:
        steel = (150, 152, 154) if c not in (8, 23) else (96, 96, 98)  # chapa com 2 parafusos
        return grain(mix(steel, RUST, max(0.0, smooth_noise(ix, iy, 3.0, 64) - 0.3)), ix, iy, 0.05, 65)
    if not visible and GUT <= r < GUT + face + TOP and 7 <= c <= 24:
        if r == GUT or c in (7, 24):
            return iron(ix, iy, 0.9, 3)
        if (c - 7) % 4 == 0:
            return iron(ix, iy, 1.45, 4)  # nervura
        return iron(ix, iy, 1.15, 5)
    return None


TACTILE_WORN = (192, 158, 74)


def tactile(x, y, ix, iy):
    """Piso tátil de pontos (truncated domes; pesquisa: base de 2,3-3,6 cm a cada 4-6 cm): amarelo desbotado e sujo,
    pontos numa grade fina de 2 px com relevo (luz de cima e da esquerda) e sujeira entre eles."""
    def height(px, py):
        gx, gy = (px % 2.0) - 1.0, (py % 2.0) - 1.0
        return max(0.0, 1 - (math.hypot(gx, gy) / 0.72) ** 2) * 0.8
    lit = relief(height, x, y, 0.2)
    base = grain(TACTILE_WORN, ix, iy, 0.05, 70)
    if height(x, y) <= 0:
        base = mix(base, (110, 96, 64), 0.25 + 0.2 * max(0.0, smooth_noise(ix + 0.5, iy + 0.5, 4.0, 71)))
    return shade(base, 1 + max(-0.35, min(0.3, lit * 0.5)))


def ramp_pixel(r, c, ix, iy, x, y):
    """Rebaixo da guia em frente à faixa de pedestres: a guia some, o concreto desce em rampa (mais escuro embaixo,
    ranhuras finas, manchas), abas laterais com vinco em diagonal e o piso tátil de pontos com a borda gasta."""
    if r < GUT:
        return None  # sarjeta normal (sem sombra: aqui não há face)

    def conc(k, seed):
        return grain(shade(CONCRETE, k), ix, iy, 0.035, seed)
    w = min(c - 1, 30 - c)  # 0..3 nas abas
    if w < 4:
        edge = GUT + 3 + (w * 17) // 3  # vinco da aba, da sarjeta até o alto da rampa
        if r > edge + 1:
            return None
        if r == edge:
            return conc(0.76, 72)
        if r == edge + 1:
            return conc(1.08, 73)
        return conc(0.9 + 0.012 * (r - GUT), 74)  # aba
    top = GUT + 20
    if r == GUT:
        return conc(0.84, 75)  # rebaixo encostado na sarjeta
    if r > top + 1:
        return None
    if r == top:
        return conc(0.8, 76)  # vinco no alto da rampa
    if r == top + 1:
        return conc(1.07, 77)
    if 5 <= c <= 26 and GUT + 1 <= r <= GUT + 12:
        if c in (5, 26) or r in (GUT + 1, GUT + 12):
            return grain(shade(TACTILE_WORN, 0.62), ix, iy, 0.05, 78)  # borda do piso tátil
        return tactile(x, y, ix, iy)
    k = 0.9 + 0.01 * (r - GUT - 12)
    if (r - GUT) % 2 == 0:
        k -= 0.03  # ranhuras antiderrapantes paralelas à guia
    stain = smooth_noise(ix + 0.5, iy + 0.5, 5.0, 80)
    return shade(conc(k, 79), 1 - max(0.0, stain - 0.3) * 0.12)


def curb(kind, feature=None):
    """Guia: as retas pixel a pixel (nítidas), a rampa em 2x (os pontos do piso tátil com relevo) e as quinas em
    supersampling (curva suave)."""
    k = SS if len(kind) > 1 else 4 if feature == 'ramp' else 1
    return tile_ss(lambda x, y, ix, iy: curb_pixel(kind, x, y, ix, iy, feature), k)


# ---------------------------------------------------------------- objetos 3D (poste, hidrante, lixeira)

# luz dos objetos: de cima e puxada para o sul, como nos prédios (topo 1.0, face sul ~0.93, face leste ~0.80); vinda do
# noroeste, as faces que a câmera vê (sul e leste) ficavam de costas para a luz e o objeto saía escuro
LIGHT3 = (0.05, 0.5, 0.86)


class Solid:
    """Mini renderizador na projeção do Tibia, em 4x com z-buffer: cada ponto (x, y, h) vai para a tela em
    (x - h, y - h) e fica na frente quem tem x + y + h maior. A luz sai em degraus de tom e a redução para 1x pega a
    cor que mais aparece em cada bloco (borda nítida, sem borrão); a borda do objeto escurece a própria cor em vez de
    um contorno preto. size = sqm de lado da imagem (2 = 64x64, 3 = 96x96); o sqm do objeto é o canto de baixo à direita
    e self.c (48 numa de 64, 80 numa de 96) é o meio dele no chão."""

    def __init__(self, k=4, ao=2.5, rough=0.05, seed=0, size=2):
        self.k = k
        self.ao, self.rough, self.seed = ao, rough, seed
        self.S = 32 * size
        self.c = self.S - 16.0
        self.n = self.S * k
        self.col = {}
        self.dep = {}

    def put(self, x, y, h, color):
        if color is None:
            return
        if self.ao and h < self.ao:  # oclusão: escurece perto do chão
            color = shade(color, 0.72 + 0.28 * h / self.ao)
        if self.rough:  # grão do material, fixo no espaço do objeto
            n = noise(int(x * 6) + 977, int((y - h) * 6) + int(h * 3), self.seed)
            color = shade(color, 1 + self.rough * n)
        X, Y = int((x - h) * self.k), int((y - h) * self.k)
        if not (0 <= X < self.n and 0 <= Y < self.n):
            return
        dpt = x + y + h
        if dpt >= self.dep.get((X, Y), -1e9):
            self.dep[(X, Y)] = dpt
            self.col[(X, Y)] = color

    @staticmethod
    def shade(base, nrm, spec=0.25, amb=0.56, gloss=18):
        """Luz contínua: ambiente + difusa + um pouco de luz refletida do chão, e o brilho especular (spec = força,
        gloss = quão concentrado) pelo meio-vetor entre a luz e a câmera, que olha de (1, 1, 1)."""
        lam = max(0.0, nrm[0] * LIGHT3[0] + nrm[1] * LIGHT3[1] + nrm[2] * LIGHT3[2])
        bounce = max(0.0, -nrm[2]) * 0.08 + max(0.0, nrm[0] + nrm[1]) * 0.04
        c = shade(base, amb + 0.68 * lam + bounce)
        if spec:
            hx, hy, hz = LIGHT3[0] + 0.577, LIGHT3[1] + 0.577, LIGHT3[2] + 0.577
            hl = math.sqrt(hx * hx + hy * hy + hz * hz)
            sp = max(0.0, (nrm[0] * hx + nrm[1] * hy + nrm[2] * hz) / hl) ** gloss
            c = mix(c, (255, 255, 255), spec * sp)
        return c

    def lathe(self, cx, cy, h0, h1, radius, color, cap=True):
        """Sólido de revolução: radius(h) -> r; color(a, h, normal) -> cor (a = None na tampa de cima)."""
        step = 0.5 / self.k
        h = h0
        while h <= h1 + 1e-9:
            r = radius(h)
            dr = (radius(min(h1, h + step)) - radius(max(h0, h - step))) / (2 * step)
            na = max(8, int(2 * math.pi * r * self.k * 2))
            ln = math.sqrt(1 + dr * dr)
            for i in range(na):
                a = 2 * math.pi * i / na
                ca, sa = math.cos(a), math.sin(a)
                self.put(cx + r * ca, cy + r * sa, h, color(a, h, (ca / ln, sa / ln, -dr / ln)))
            h += step
        if cap:
            self.disc(cx, cy, h1, radius(h1), lambda px, py, rr: color(None, h1, (0.0, 0.0, 1.0)))

    def disc(self, cx, cy, h, r, color):
        """Disco horizontal: color(px, py, raio do ponto) -> cor."""
        k2 = self.k * 2
        R = int(r * k2) + 1
        for j in range(-R, R + 1):
            for i in range(-R, R + 1):
                px, py = i / k2, j / k2
                rr = math.hypot(px, py)
                if rr <= r:
                    self.put(cx + px, cy + py, h, color(px, py, rr))

    def tube(self, x, y, h, ax, ay, length, r, color, cap=True):
        """Cilindro deitado, saindo de (x, y, h) na direção (ax, ay) do chão (saídas do hidrante)."""
        step = 0.5 / self.k
        ux, uy = -ay, ax
        na = max(8, int(2 * math.pi * r * self.k * 2))
        t = 0.0
        while t <= length + 1e-9:
            for i in range(na):
                a = 2 * math.pi * i / na
                ca, sa = math.cos(a), math.sin(a)
                n = (ca * ux, ca * uy, sa)
                self.put(x + ax * t + r * n[0], y + ay * t + r * n[1], h + r * n[2], color(n))
            t += step
        if cap:
            k2 = self.k * 2
            R = int(r * k2) + 1
            for j in range(-R, R + 1):
                for i in range(-R, R + 1):
                    p, q = i / k2, j / k2
                    if p * p + q * q <= r * r:
                        self.put(x + ax * length + p * ux, y + ay * length + p * uy, h + q, color((ax, ay, 0.0)))

    def sphere(self, cx, cy, ch, r, base, spec=0.4):
        steps = max(8, int(math.pi * r * self.k * 2))
        for i in range(steps + 1):
            th = math.pi * i / steps
            ring = max(8, int(2 * math.pi * r * math.sin(th) * self.k * 2))
            for j in range(ring):
                ph = 2 * math.pi * j / ring
                n = (math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph), math.cos(th))
                self.put(cx + r * n[0], cy + r * n[1], ch + r * n[2], Solid.shade(base, n, spec))

    def image(self, shadow=None):
        """Reduz para o tamanho final: o pixel é do objeto se ele cobre metade do bloco k x k ou mais (silhueta nítida) e a cor é
        a média só das amostras do objeto (luz suave por dentro, sem misturar com o fundo). A borda do lado da sombra
        escurece só um pouco (sem contorno). shadow = (rx, ry) da sombra suave no chão, para baixo e para a direita."""
        k = self.k
        S = self.S
        top = Image.new('RGBA', (S, S), (0, 0, 0, 0))
        for y in range(S):
            for x in range(S):
                acc, n = [0.0, 0.0, 0.0], 0
                for j in range(k):
                    for i in range(k):
                        c = self.col.get((x * k + i, y * k + j))
                        if c:
                            acc[0] += c[0]
                            acc[1] += c[1]
                            acc[2] += c[2]
                            n += 1
                if n * 2 >= k * k:
                    top.putpixel((x, y), (clamp(acc[0] / n), clamp(acc[1] / n), clamp(acc[2] / n), 255))
        solid = {(x, y) for y in range(S) for x in range(S) if top.getpixel((x, y))[3]}
        for x, y in solid:
            if (x + 1, y) not in solid or (x, y + 1) not in solid:
                top.putpixel((x, y), shade(top.getpixel((x, y)), 0.86)[:3] + (255,))
        img = Image.new('RGBA', (S, S), (0, 0, 0, 0))
        if shadow:
            rx, ry = shadow
            for y in range(S):
                for x in range(S):
                    e = ((x + 0.5 - (self.c + 1.5)) / rx) ** 2 + ((y + 0.5 - (self.c + 1.5)) / ry) ** 2
                    if e < 1:
                        img.putpixel((x, y), (14, 14, 18, int(105 * (1 - e) ** 0.8)))
        img.alpha_composite(top)
        return img


def plain(base, spec=0.3):
    return lambda a, h, n: Solid.shade(base, n, spec)


STEEL = (146, 150, 152)  # aço galvanizado
STEEL_DARK = (78, 80, 84)
LED = (255, 246, 220)
LED_WARM = (255, 210, 130)
T_LAMP = 1479  # street lamp original: bloqueia, fixo e acende (light)
T_PROP = 1617  # balcão: bloqueia e é fixo (hidrante e lixeira, como a lixeira do Centro)
CX = CY = 48.0


def prism(s, cx, cy, h0, h1, R, sides, base, rot=0.0, spec=0.3):
    """Prisma de `sides` lados em pé (porca pentagonal do hidrante): R = raio até o vértice."""
    step = 0.5 / s.k
    seg = 2 * math.pi / sides
    h = h0
    while h <= h1 + 1e-9:
        for i in range(sides):
            a0 = rot + i * seg
            nrm = (math.cos(a0 + seg / 2), math.sin(a0 + seg / 2), 0.0)
            n = max(4, int(R * seg * s.k * 2))
            for j in range(n + 1):
                t = j / n
                ax, ay = math.cos(a0) * (1 - t) + math.cos(a0 + seg) * t, math.sin(a0) * (1 - t) + math.sin(a0 + seg) * t
                s.put(cx + R * ax, cy + R * ay, h, Solid.shade(base, nrm, spec))
        h += step
    k2 = s.k * 2
    for j in range(-int(R * k2) - 1, int(R * k2) + 2):
        for i in range(-int(R * k2) - 1, int(R * k2) + 2):
            px, py = i / k2, j / k2
            ang = (math.atan2(py, px) - rot) % seg
            if math.hypot(px, py) <= R * math.cos(seg / 2) / math.cos(ang - seg / 2):
                s.put(cx + px, cy + py, h1, Solid.shade(base, (0.0, 0.0, 1.0), spec))


POWDER = (78, 82, 86)  # grafite acetinado de pintura eletrostática (postes decorativos)


def streetlight():
    """Poste decorativo americano de 3x3 (referência: post top "acorn" em base de alumínio fundido estilo Arlen): base
    larga canelada com rodapé, anel no meio e capitel; haste canelada afinando; colar; globo de acrílico prismático
    aceso (gomos verticais); tampa com anel e pináculo. Na escala real a haste teria 3-4 px: aqui ela é engrossada em
    relação à altura, como os postes e árvores do Tibia, para não virar um palito."""
    s = Solid(rough=0.05, seed=1, size=3, ao=3.0)
    C = s.c

    def fluted(n, depth, base=POWDER, spec=0.35):
        def fn(a, h, nrm):
            if a is None:
                return Solid.shade(base, nrm, spec, gloss=14)
            f = math.cos(a * n)  # canelura: o fundo do sulco escurece, a aresta pega luz
            return Solid.shade(shade(base, 1 + depth * f), nrm, spec * (0.6 + 0.4 * f), gloss=14)
        return fn
    s.lathe(C, C, 0, 1.2, lambda h: 5.0, plain(shade(POWDER, 0.9), 0.25))  # rodapé
    s.lathe(C, C, 1.2, 2.0, lambda h: 4.6, plain(POWDER, 0.4))
    s.lathe(C, C, 2.0, 11.5, lambda h: 4.2 - (h - 2.0) * 0.13, fluted(16, 0.22))  # base canelada (~0,9 m)
    s.lathe(C, C, 5.6, 6.4, lambda h: 4.3, plain(POWDER, 0.5))  # anel do meio
    s.lathe(C, C, 11.5, 12.5, lambda h: 3.3, plain(POWDER, 0.5))  # capitel
    s.lathe(C, C, 12.5, 13.3, lambda h: 2.9 - (h - 12.5) * 0.5, plain(POWDER, 0.45))
    s.lathe(C, C, 13.3, 50.0, lambda h: 2.3 - (h - 13.3) / 36.7 * 0.5, fluted(12, 0.12, spec=0.45))  # haste
    s.lathe(C, C, 50.0, 51.2, lambda h: 2.4, plain(POWDER, 0.5))  # colar
    s.lathe(C, C, 51.2, 52.0, lambda h: 3.2, plain(POWDER, 0.5))  # suporte do globo

    def globe(a, h, nrm):
        t = (h - 52.0) / 10.0
        core = max(0.0, 1 - abs(t - 0.38) / 0.4)  # a lâmpada brilha no terço de baixo
        c = mix(mix((236, 214, 168), LED, core), (255, 255, 255), 0.3 * core)
        if a is not None and math.cos(a * 18) > 0.55:
            c = shade(c, 0.93)  # gomos do acrílico prismático
        back = max(0.0, -(nrm[0] * LIGHT3[0] + nrm[1] * LIGHT3[1]))
        return mix(c, (255, 196, 120), 0.18 * back)

    def acorn(h):
        t = (h - 52.0) / 10.0
        return max(1.3, 4.2 * math.sin(math.pi * min(1.0, 0.18 + t * 0.95)) ** 0.7)
    s.lathe(C, C, 52.0, 62.0, acorn, globe, cap=False)
    s.lathe(C, C, 62.0, 62.8, lambda h: 2.5, plain(POWDER, 0.5))  # anel da tampa
    s.lathe(C, C, 62.8, 64.6, lambda h: 2.2 - (h - 62.8) * 0.8, plain(POWDER, 0.5))
    s.sphere(C, C, 65.3, 0.9, POWDER, 0.6)  # pináculo
    return s.image(shadow=(6.5, 5.0))


# hidrante desenhado pixel a pixel no Aseprite (MCP), fonte em TibiaAssets/source/environment/hydrant.aseprite
HYDRANT_PNG = os.path.join(HERE, '..', '..', '..', 'TibiaAssets', 'output', 'environment', 'hydrant.png')


def hydrant():
    """Hidrante americano (~0,8 m): o sprite vem pronto do Aseprite (TibiaAssets/output/environment/hydrant.png,
    64x64, sqm no canto de baixo à direita); aqui só é lido para entrar no items.json como as outras peças."""
    if not os.path.exists(HYDRANT_PNG):
        # a fonte foi apagada: a peça sai vazia, mas continua na lista para os ids das peças seguintes não mudarem
        print('hydrant.png não encontrado: hidrante sai vazio')
        return Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    img = Image.open(HYDRANT_PNG).convert('RGBA')
    if img.size != (64, 64):
        raise SystemExit('hydrant.png precisa ter 64x64 (tem %dx%d)' % img.size)
    return img


def trash_bin():
    """Lixeira de rua de 32 galões (pesquisa: ~66 cm de diâmetro x 76-86 cm; aqui r 6,4, h 11,6) de aço verde: pé escuro, 24 ripas facetadas (cada uma com
    a luz dela) com a fresta escura entre elas, duas cintas, aro grosso e, em cima, o saco plástico dobrado por cima da
    borda e a boca escura."""
    s = Solid(rough=0.07, seed=3)
    green = (44, 78, 56)  # verde de pintura eletrostática, fosco
    SL = 24

    def slats(a, h, n):
        f = (a / (2 * math.pi)) * SL
        if f % 1 < 0.18:
            return shade(green, 0.32)  # fresta
        ac = (math.floor(f) + 0.59) / SL * 2 * math.pi  # normal da ripa (quase plana, um pouco abaulada)
        bend = (f % 1 - 0.59) * 0.5
        c = Solid.shade(green, (math.cos(ac + bend), math.sin(ac + bend), 0.0), 0.18, gloss=10)
        if smooth_noise(a * 5 + 3, h * 1.2, 1.0, 91) > 0.6:
            c = mix(c, (120, 124, 118), 0.35)  # arranhão / tinta gasta
        return c
    s.lathe(CX, CY, 0, 0.8, lambda h: 5.8, plain((44, 48, 50)))
    s.lathe(CX, CY, 0.8, 10.4, lambda h: 6.4, slats, cap=False)
    for h0 in (3.0, 7.8):
        s.lathe(CX, CY, h0, h0 + 0.8, lambda h: 6.75, plain(shade(green, 0.72), 0.45))
    s.lathe(CX, CY, 10.4, 11.6, lambda h: 7.0, lambda a, h, n: None if a is None else
            Solid.shade(shade(green, 0.85), n, 0.45), cap=False)

    def top(px, py, rr):
        if rr > 5.7:
            return Solid.shade(shade(green, 0.92), (0.0, 0.0, 1.0), 0.3)  # topo do aro
        if rr > 4.7:  # saco plástico dobrado por cima da borda, com vincos
            ang = math.atan2(py, px)
            fold = 0.5 + 0.5 * math.cos(ang * 9 + 0.6 * math.sin(ang * 4))
            c = mix((30, 31, 34), (78, 80, 88), fold)  # plástico preto com dobras e reflexo
            return mix(c, (150, 152, 160), 0.35 * max(0.0, fold - 0.85) / 0.15)
        inner = (px + py) / (4.7 * 1.414)  # a parede de dentro que a luz pega (embaixo e à direita)
        return (36, 38, 42) if inner > 0.35 and rr > 3.5 else (12, 13, 15)
    s.disc(CX, CY, 11.6, 7.0, top)
    return s.image(shadow=(8.0, 6.2))


# ---------------------------------------------------------------- lista

def entries():
    out = []

    def add(name, file, img, template=T_FLOOR, size=(1, 1)):
        out.append((name, file, img, template, size))

    for i in range(4):
        add('asphalt', 'asphalt_%d' % (i + 1), asphalt_variant(i * 13))
    add('asphalt', 'asphalt_patch', asphalt_patch())
    add('asphalt', 'asphalt_crack', asphalt_crack())
    add('manhole cover', 'manhole', manhole())
    for axis in ('h', 'v'):
        add('road marking', 'center_' + axis, center_line(axis))
        add('road marking', 'dash_' + axis, dash_line(axis))
        add('road marking', 'solid_' + axis, solid_line(axis))
        for part in ('a', 'b'):
            add('crosswalk', 'crosswalk_%s_%s' % (axis, part), crosswalk(axis, part))
    for side in 'nsew':
        add('stop line', 'stop_' + side, stop_line(side))
        add('road marking', 'edge_' + side, edge_line(side))
    add('sidewalk', 'sidewalk', sidewalk())
    add('sidewalk', 'sidewalk_cracked', sidewalk(True))
    for side in 'nsew':
        add('curb', 'curb_' + side, curb(side))
        add('curb ramp', 'ramp_' + side, curb(side, 'ramp'))
        add('storm drain', 'drain_' + side, curb(side, 'drain'))
    for corner in ('ne', 'nw', 'se', 'sw'):
        add('curb', 'corner_out_' + corner, curb('out_' + corner))
        add('curb', 'corner_in_' + corner, curb('in_' + corner))
    add('street light', 'streetlight', streetlight(), T_LAMP, (3, 3))
    # peças novas no fim da lista (os ids das de antes não mudam)
    add('sidewalk', 'sidewalk_2', sidewalk(variant=1))
    add('sidewalk', 'sidewalk_3', sidewalk(variant=2))
    add('fire hydrant', 'hydrant', hydrant(), T_PROP, (2, 2))
    add('trash can', 'trash_bin', trash_bin(), T_PROP, (2, 2))
    return out


# ---------------------------------------------------------------- prévia

def street_layout(W, H, roads, crosswalks):
    """Escolhe a peça de cada sqm de um traçado: roads = [(eixo, início, faixas)] com faixas = lista das peças ao longo
    da largura ('lane', 'dash', 'center'); crosswalks = sqm de faixa de pedestres. Calçada de 2 sqm em volta da rua.
    É a mesma regra que um mapgen de rua usaria."""
    road = {}
    for axis, start, lanes in roads:
        for i, kind in enumerate(lanes):
            for s in range(W if axis == 'h' else H):
                pos = (s, start + i) if axis == 'h' else (start + i, s)
                prev = road.get(pos)
                road[pos] = ('x', None) if prev and prev[0] != axis else (axis, kind)
    grid = {}
    for (x, y), (axis, kind) in road.items():
        if axis == 'x' or kind == 'lane':
            grid[(x, y)] = 'asphalt_%d' % (1 + (x * 7 + y * 3) % 4)
        else:
            grid[(x, y)] = '%s_%s' % ('center' if kind == 'center' else 'dash', axis)
            if kind == 'dash' and (x if axis == 'h' else y) % 4:
                grid[(x, y)] = 'asphalt_%d' % (1 + (x + y) % 4)
    for pos, piece in crosswalks.items():
        grid[pos] = piece
    near = {(x + dx, y + dy) for x, y in road for dx in range(-2, 3) for dy in range(-2, 3)}
    for x, y in near:
        if (x, y) in road or not (0 <= x < W and 0 <= y < H):
            continue
        sides = ''.join(s for s, (dx, dy) in zip('nsew', ((0, -1), (0, 1), (1, 0), (-1, 0))) if (x + dx, y + dy) in road)
        diag = [c for c, (dx, dy) in zip(('ne', 'nw', 'se', 'sw'), ((1, -1), (-1, -1), (1, 1), (-1, 1)))
                if (x + dx, y + dy) in road]
        if len(sides) == 2 and sides in ('ne', 'nw', 'se', 'sw'):
            grid[(x, y)] = 'corner_out_' + sides
        elif len(sides) == 1:
            dx, dy = dict(zip('nsew', ((0, -1), (0, 1), (1, 0), (-1, 0))))[sides]
            grid[(x, y)] = ('ramp_' if (x + dx, y + dy) in crosswalks else 'curb_') + sides
        elif not sides and diag:
            grid[(x, y)] = 'corner_in_' + diag[0]
        else:
            grid[(x, y)] = 'sidewalk'
    return grid


def preview(path, imgs):
    W, H = 28, 24
    avenue = ['lane', 'lane', 'dash', 'lane', 'center', 'lane', 'dash', 'lane', 'lane']  # 4 faixas, y 8..16
    street = ['lane', 'lane', 'center', 'lane', 'lane']  # 2 faixas, x 12..16
    cw = {}
    for y in range(8, 17):
        for x0 in (10, 17):
            cw[(x0, y)], cw[(x0 + 1, y)] = 'crosswalk_h_a', 'crosswalk_h_b'
    for x in range(12, 17):
        for y0 in (6, 17):
            cw[(x, y0)], cw[(x, y0 + 1)] = 'crosswalk_v_a', 'crosswalk_v_b'
    grid = street_layout(W, H, [('h', 8, avenue), ('v', 12, street)], cw)
    for y in range(13, 17):
        grid[(9, y)] = 'stop_e'  # quem vem do oeste (mão leste, metade sul) para antes da faixa
    for y in range(8, 12):
        grid[(19, y)] = 'stop_w'
    for x in range(12, 14):
        grid[(x, 5)] = 'stop_s'
    for x in range(15, 17):
        grid[(x, 19)] = 'stop_n'
    grid[(4, 14)] = 'manhole'
    grid[(23, 10)] = 'asphalt_patch'
    grid[(16, 22)] = 'asphalt_crack'
    grid[(5, 7)] = 'drain_s'
    grid[(22, 17)] = 'drain_n'
    grid[(3, 6)] = 'sidewalk_cracked'
    sheet = Image.new('RGBA', (W * 32, H * 32), (86, 132, 70, 255))
    for (x, y), key in grid.items():
        sheet.paste(imgs[key], (x * 32, y * 32))
    sheet.save(path)
    print('prévia em', path)


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        if f.endswith('.png'):
            os.remove(os.path.join(OUT, f))
    made = entries()
    if '--preview' in sys.argv:
        i = sys.argv.index('--preview')
        preview(sys.argv[i + 1] if i + 1 < len(sys.argv) else 'street_preview.png', {f: img for _, f, img, _, _ in made})
    items = [i for i in json.load(open(LIST, encoding='utf-8')) if not i['png'].startswith(PREFIX)]
    for name, file, img, template, size in made:
        img.save(os.path.join(OUT, file + '.png'))
        items.append({'name': name, 'png': PREFIX + file + '.png', 'duration': 200, 'template': template,
                      'size': list(size), 'key': 'street/' + file})
    json.dump(items, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('%d sprites de rua em items/street; rode o import_items.py' % len(made))


if __name__ == '__main__':
    main()
