"""Cidade do Centro: quarteirões cortados por ruas americanas (asfalto, faixa dupla amarela, tracejado, faixas de
pedestres com rampa, linha de parada e calçada com guia), com a praça do Centro Pokémon e do PokéMart no meio.

  anel     rua de 2 faixas em volta da cidade (norte, sul, oeste e leste)
  avenida  4 faixas de oeste a leste, logo abaixo da praça
  ruas     2 faixas de norte a sul dos dois lados da praça
  praça    piso de pedra (o mesmo de antes) com o templo e o Centro Pokémon (prédio do pokecenter.py)
  PokéMart num pátio de pedra no quarteirão do sudoeste, com a porta para a rua do sul (prédio do pokemart.py)
  parques  os outros quarteirões (e a grama até a praia): árvores e arbustos
  calçada  placas em 3 tons, postes de LED (streetlight) a cada 8 sqm e, no meio entre dois postes, às vezes um
           hidrante ou uma lixeira; postes também nos cantos da praça

As peças de rua são do client/tools/pokesprites/build_street.py (server id pela chave "street/..." do items.json). A
escolha da peça de cada sqm (guia, quina arredondada, rampa na frente da faixa) segue o traçado das ruas: calçada de 2
sqm em volta de todo asfalto. As ruas, a calçada e a praça são zona de proteção.

O pokemon_hunts.py chama paint() no lugar da praça antiga ao montar a ilha do Centro. Prévia sem mexer no mapa:
  python tools/mapgen/city.py saida.png
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
from common import BUSHES, GRASS, GRASS_DECOR, SERVER, STONE_TILE, TREES  # noqa: E402
import pokemart  # noqa: E402

POKESPRITES = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites')
ITEMS_JSON = os.path.join(POKESPRITES, 'items.json')

TWO_LANES = ['lane', 'lane', 'center', 'lane', 'lane']
FOUR_LANES = ['lane', 'lane', 'dash', 'lane', 'center', 'lane', 'dash', 'lane', 'lane']

# ruas: (eixo, primeira linha/coluna do asfalto, faixas, de, até) — "h" vai de oeste a leste (de/até são x)
WEST, WEST_IN, EAST_IN, EAST = 95, 132, 192, 225  # coluna da esquerda de cada rua de norte a sul
NORTH, AVENUE, SOUTH = 102, 141, 171  # linha de cima de cada rua de oeste a leste
X0, X1 = WEST, EAST + len(TWO_LANES) - 1
Y0, Y1 = NORTH, SOUTH + len(TWO_LANES) - 1
ROADS = [
    ('h', NORTH, TWO_LANES, X0, X1),
    ('h', AVENUE, FOUR_LANES, X0, X1),
    ('h', SOUTH, TWO_LANES, X0, X1),
    ('v', WEST, TWO_LANES, Y0, Y1),
    ('v', WEST_IN, TWO_LANES, Y0, Y1),
    ('v', EAST_IN, TWO_LANES, Y0, Y1),
    ('v', EAST, TWO_LANES, Y0, Y1),
]
SIDEWALK = 2  # largura da calçada
# a praça: entre as ruas de dentro, da rua do norte até a avenida (templo em 160,130, prédios em 153..184 x 114..123)
PLAZA = (WEST_IN + len(TWO_LANES) + SIDEWALK, NORTH + len(TWO_LANES) + SIDEWALK,
         EAST_IN - SIDEWALK - 1, AVENUE - SIDEWALK - 1)
LAMP_STEP = 8  # um poste a cada 8 sqm na faixa de dentro da calçada
# pátio do PokéMart: o prédio com 2 sqm de folga dos lados e atrás, e na frente até a calçada da rua do sul
_mx, _my = pokemart.ORIGIN
MART_LOT = (_mx - 2, _my - 2, _mx + pokemart.WIDTH + 1, SOUTH - SIDEWALK - 1)
SIDES = {'n': (0, -1), 's': (0, 1), 'e': (1, 0), 'w': (-1, 0)}


def street_ids():
    items = json.load(open(ITEMS_JSON, encoding='utf-8'))
    ids = {i['key'][len('street/'):]: i['serverId'] for i in items if i.get('key', '').startswith('street/')}
    if not ids:
        raise SystemExit('sem as peças de rua no items.json: rode o build_street.py e o import_items.py')
    return ids


def roads():
    """{(x, y): (eixo, tipo da faixa, índice da rua)}; onde duas ruas se cruzam o eixo vira 'x' (cruzamento)."""
    out = {}
    for n, (axis, start, lanes, s0, s1) in enumerate(ROADS):
        for i, kind in enumerate(lanes):
            for s in range(s0, s1 + 1):
                pos = (s, start + i) if axis == 'h' else (start + i, s)
                prev = out.get(pos)
                out[pos] = ('x', None, None) if prev and prev[0] != axis else (axis, kind, n)
    return out


def crossings(road):
    """Faixas de pedestres (2 sqm logo fora de cada cruzamento, em cada braço que tem rua) e linhas de parada (1 sqm
    antes da faixa, só nas faixas da mão de quem chega, dirigindo pela direita)."""
    walk, stop = {}, {}
    hs = [r for r in ROADS if r[0] == 'h']
    vs = [r for r in ROADS if r[0] == 'v']
    for _, hy, hl, _, _ in hs:
        hy1 = hy + len(hl) - 1
        hc = hy + hl.index('center')
        for _, vx, vl, _, _ in vs:
            vx1 = vx + len(vl) - 1
            vc = vx + vl.index('center')
            for y in range(hy, hy1 + 1):  # na rua de oeste a leste, dos dois lados do cruzamento
                for xa, d in ((vx - 2, -1), (vx1 + 1, 1)):
                    if road.get((xa, y), ('',))[0] == 'h' and road.get((xa + 1, y), ('',))[0] == 'h':
                        walk[(xa, y)], walk[(xa + 1, y)] = 'crosswalk_h_a', 'crosswalk_h_b'
                        if d < 0 and y > hc:  # chega do oeste (mão para o leste: metade sul)
                            stop[(xa - 1, y)] = 'stop_e'
                        if d > 0 and y < hc:  # chega do leste (metade norte)
                            stop[(xa + 2, y)] = 'stop_w'
            for x in range(vx, vx1 + 1):
                for ya, d in ((hy - 2, -1), (hy1 + 1, 1)):
                    if road.get((x, ya), ('',))[0] == 'v' and road.get((x, ya + 1), ('',))[0] == 'v':
                        walk[(x, ya)], walk[(x, ya + 1)] = 'crosswalk_v_a', 'crosswalk_v_b'
                        if d < 0 and x < vc:  # chega do norte (mão para o sul: metade oeste)
                            stop[(x, ya - 1)] = 'stop_s'
                        if d > 0 and x > vc:  # chega do sul (metade leste)
                            stop[(x, ya + 2)] = 'stop_n'
    stop = {p: k for p, k in stop.items() if road.get(p, ('',))[0] in ('h', 'v') and p not in walk}
    return walk, stop


def spread(x, y):
    """Valor fixo em [0, 1) por sqm, bem espalhado (para os detalhes não formarem desenho)."""
    n = (x * 374761393 + y * 668265263) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFF) / 65536


def layout():
    """{(x, y): nome da peça de rua} da cidade inteira."""
    road = roads()
    walk, stop = crossings(road)
    grid = {}
    for (x, y), (axis, kind, _) in road.items():
        plain = 'asphalt_%d' % (1 + (x * 7 + y * 3) % 4)
        if axis == 'x' or kind == 'lane':
            grid[(x, y)] = plain
        elif kind == 'center':
            grid[(x, y)] = 'center_' + axis
        else:  # tracejado 1:3 como no MUTCD (traço de 10 pés, vão de 30): um sqm pintado, três lisos
            grid[(x, y)] = ('dash_' + axis) if (x if axis == 'h' else y) % 4 == 0 else plain
    grid.update(walk)
    grid.update(stop)
    for x, y in {(x + dx, y + dy) for x, y in road for dx in range(-SIDEWALK, SIDEWALK + 1)
                 for dy in range(-SIDEWALK, SIDEWALK + 1)}:
        if (x, y) in road:
            continue
        sides = ''.join(s for s, (dx, dy) in SIDES.items() if (x + dx, y + dy) in road)
        diag = [c for c, (dx, dy) in (('ne', (1, -1)), ('nw', (-1, -1)), ('se', (1, 1)), ('sw', (-1, 1)))
                if (x + dx, y + dy) in road]
        if sides in ('ne', 'nw', 'se', 'sw'):
            grid[(x, y)] = 'corner_out_' + sides
        elif len(sides) == 1:
            dx, dy = SIDES[sides]
            grid[(x, y)] = ('ramp_' if (x + dx, y + dy) in walk else 'curb_') + sides
        elif not sides and len(diag) == 1:
            grid[(x, y)] = 'corner_in_' + diag[0]
        else:
            grid[(x, y)] = 'sidewalk'
    # detalhes: tampas de bueiro no meio das faixas e bocas de lobo na guia, espalhadas sem cair em faixa/parada
    for pos, key in sorted(grid.items()):
        h = spread(*pos)
        if key.startswith('asphalt_') and h < 0.006:
            grid[pos] = 'manhole'
        elif key.startswith('asphalt_') and h < 0.012:
            grid[pos] = 'asphalt_patch' if h < 0.009 else 'asphalt_crack'
        elif key.startswith('curb_') and h > 0.96:
            grid[pos] = 'drain_' + key[-1]
        elif key == 'sidewalk' and h > 0.98:
            grid[pos] = 'sidewalk_cracked'
        elif key == 'sidewalk':  # placas em 3 tons, para a calçada não ficar repetida
            tone = spread(pos[0] * 3 + 1, pos[1] * 5 + 2)
            grid[pos] = 'sidewalk' if tone < 0.5 else 'sidewalk_2' if tone < 0.8 else 'sidewalk_3'
    return grid


def lamps(grid):
    """{(x, y): peça} dos objetos na faixa de dentro da calçada (a 2 sqm do asfalto, atrás de uma guia reta: longe das
    esquinas e das rampas): poste a cada LAMP_STEP sqm e, no meio entre dois, às vezes um hidrante ou uma lixeira."""
    out = {}
    road = roads()
    for (x, y), key in grid.items():
        if not key.startswith('sidewalk'):
            continue
        for s, (dx, dy) in SIDES.items():
            if (x + 2 * dx, y + 2 * dy) in road and grid.get((x + dx, y + dy), '').startswith('curb_'):
                along = x if s in 'ns' else y
                if along % LAMP_STEP == 0:
                    out[(x, y)] = 'streetlight'
                elif along % LAMP_STEP == LAMP_STEP // 2:
                    h = spread(x * 7 + 3, y * 11 + 5)
                    if h < 0.2:
                        out[(x, y)] = 'hydrant'
                    elif h < 0.45:
                        out[(x, y)] = 'trash_bin'
    return out


def in_plaza(x, y):
    for x0, y0, x1, y1 in (PLAZA, MART_LOT):
        if x0 <= x <= x1 and y0 <= y <= y1:
            return True
    return False


def paint(g, rng, x0, y0, x1, y1):
    """Pinta a cidade no Grid dentro do retângulo de grama da ilha (x0..x1, y0..y1): praça e pátio do PokéMart, ruas,
    calçadas e parques."""
    ids = street_ids()
    grid = layout()
    posts = lamps(grid)
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            if in_plaza(x, y):
                g.set(x, y, STONE_TILE)
                g.flags[(x, y)] = otbm.TILESTATE_PROTECTIONZONE
            elif (x, y) in grid:
                g.set(x, y, ids[grid[(x, y)]])
                g.flags[(x, y)] = otbm.TILESTATE_PROTECTIONZONE
                if (x, y) in posts:
                    g.add(x, y, ids[posts[(x, y)]])
            else:
                park(g, rng, x, y, grid)
    px0, py0, px1, py1 = PLAZA
    for x, y in ((px0, py0), (px1, py0), (px0, py1), (px1, py1)):
        g.add(x, y, ids['streetlight'])


def park(g, rng, x, y, grid):
    """Quarteirão de parque: grama com árvores e arbustos, deixando 1 sqm livre junto da calçada."""
    g.set(x, y, GRASS)
    if any((x + dx, y + dy) in grid for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
        return
    r = rng.random()
    if r < 0.06:
        g.add(x, y, rng.choice(TREES))
    elif r < 0.08:
        g.add(x, y, rng.choice(BUSHES))
    elif r < 0.15:
        g.add(x, y, rng.choice(GRASS_DECOR))


def preview(path):
    """Imagem da cidade com os PNGs de rua (praça em cinza, parques em verde, prédios em vermelho e azul)."""
    from PIL import Image
    grid = layout()
    posts = lamps(grid)
    pad = 6
    W, H = X1 - X0 + 1 + 2 * pad, Y1 - Y0 + 1 + 2 * pad
    img = Image.new('RGB', (W * 32, H * 32), (86, 132, 70))
    cache = {}
    for (x, y), key in grid.items():
        if key not in cache:
            cache[key] = Image.open(os.path.join(POKESPRITES, 'items', 'street', key + '.png')).convert('RGB')
        img.paste(cache[key], ((x - X0 + pad) * 32, (y - Y0 + pad) * 32))
    px0, py0, px1, py1 = PLAZA
    from PIL import ImageDraw
    d = ImageDraw.Draw(img)

    def rect(x0, y0, x1, y1, color):
        d.rectangle(((x0 - X0 + pad) * 32, (y0 - Y0 + pad) * 32, (x1 - X0 + pad + 1) * 32 - 1,
                     (y1 - Y0 + pad + 1) * 32 - 1), fill=color)
    rect(px0, py0, px1, py1, (150, 150, 146))
    rect(*MART_LOT, (150, 150, 146))
    rect(153, 114, 167, 123, (202, 44, 53))
    mx, my = pokemart.ORIGIN
    rect(mx, my, mx + pokemart.WIDTH - 1, my + pokemart.HEIGHT - 1, (43, 105, 183))
    rect(160, 130, 160, 130, (250, 250, 250))
    colors = {'streetlight': (30, 30, 30), 'hydrant': (200, 30, 30), 'trash_bin': (40, 110, 60)}
    for (x, y), key in posts.items():
        rect(x, y, x, y, colors[key])
    img.save(path)
    print('prévia da cidade em', path, img.size)


if __name__ == '__main__':
    preview(sys.argv[1] if len(sys.argv) > 1 else 'city_preview.png')
