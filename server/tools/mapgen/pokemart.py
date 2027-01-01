"""PokéMart moderno no quarteirão do sudoeste da cidade do Centro, num pátio de pedra com a porta para a rua do
sul (mesma linguagem do Centro Pokémon, em azul).

  térreo (z 7)   fachada com janelas em fita e a porta automática larga (3 sqm), o balcão de parede a parede com a
                 vendedora (NPC Vendedora, vende pelo POKEMON.shop como o Mercador), geladeiras, prateleiras de
                 parede, estantes de nichos, cartazes, TVs na parede da esquerda, tapete de entrada, plantas e a
                 escada azul encostada na parede da esquerda
  andar 1 (z 6)  janelas em fita, 2 TVs na parede de cima, estantes de nichos e plantas
  telhado (z 5)  azul com ar-condicionado
As 4 quinas são chanfradas nos dois andares (corner_walls.Building no build_pokemart.py).

Os sprites são do client/tools/pokesprites/build_pokemart.py (chaves pokemart/...); piso, plantas e
ar-condicionado são os do Centro (chaves pokecenter/...); a escada é a do Centro em azul (pokemart/stairs_*). Mexe só nos sqm do prédio (andares 7, 6 e 5) do forgotten.otbm e grava
data/scripts/lib/pokemart_positions.lua com as posições que o creaturescripts/pokemart.lua usa. As paredes seguem a
regra do Centro: ficam na borda de baixo (horizontal) ou da direita (vertical) do sqm, o salão vai de 1 até a fachada
e a coluna da direita; a linha 0 e a coluna 0 ficam do lado de fora das paredes de cima e da esquerda.

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/pokemart.py
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
from common import MAP, SERVER  # noqa: E402

ITEMS_JSON = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites', 'items.json')
# quinas chanfradas: quais sqm recebem peça de canto/piso dividido e quais peças retas saem (build_pokemart.py)
CORNERS_JSON = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites', 'items', 'pokemart', 'layout.json')
LUA = os.path.join(SERVER, 'data', 'scripts', 'lib', 'pokemart_positions.lua')

ORIGIN = (110, 156)  # canto de cima à esquerda (parede): quarteirão do sudoeste da cidade, porta para a rua do sul
# (x % 4 e y % 2 iguais aos de antes, 170,114: o chão de fora das quinas usa o padrão 4x2 do piso 424 por posição)
WIDTH, HEIGHT = 15, 10  # com as paredes
DOOR = (6, 7, 8)  # colunas da porta larga na linha de baixo
GROUND_OUTSIDE = 424  # piso da praça
GROUND, UPPER, ROOF = 7, 6, 5

# fachada (linha de baixo, x = 1..13) e coluna da direita (y = 1..8) de cada andar
FRONT = {
    GROUND: ['ext_wall_h', 'ext_wall_h', 'ext_window_h', 'ext_window_h', 'ext_wall_h', 'DOOR', 'DOOR', 'DOOR',
             'ext_wall_h', 'ext_window_h', 'ext_window_h', 'ext_wall_h', 'ext_wall_h'],
    UPPER: ['ext_wall_h', 'ext_wall_h', 'ext_window_h', 'ext_window_h', 'ext_wall_h', 'ext_wall_h', 'ext_wall_h',
            'ext_wall_h', 'ext_wall_h', 'ext_window_h', 'ext_window_h', 'ext_wall_h', 'ext_wall_h'],
}
RIGHT = {
    GROUND: ['ext_wall_v', 'ext_wall_v', 'ext_window_v', 'ext_window_v', 'ext_wall_v', 'ext_window_v', 'ext_window_v',
             'ext_wall_v'],
    UPPER: ['ext_wall_v', 'ext_wall_v', 'ext_window_v', 'ext_window_v', 'ext_wall_v', 'ext_window_v', 'ext_window_v',
            'ext_wall_v'],
}
# escada 2x2 azul (o desenho da do Centro), encostada na parede da esquerda e, pelo patamar, na quina chanfrada de cima
# como a do Centro: degraus em (1..2, 2..3), patamar em y 1 (a peça da esquerda recortada pela diagonal); em cima, a
# abertura nos mesmos sqm e quem sobe chega no patamar; o degrau de cima da esquerda sobe pelo sqm da direita (em
# cima ele dá na quina; MoveEvent em creaturescripts/pokemart.lua)
STAIRS = (1, 2)

# os cantos chanfrados passam pelos sqm do canto: o balcão e a vendedora ficam uma fileira abaixo; balcão à direita
# (a escada fica à esquerda); register = caixa registradora
# balcão de parede a parede (da escada até a parede da direita), fechando o fundo; a caixa registradora fica na
# frente da vendedora
COUNTER = [(x, 3, 'left' if x == 3 else 'end' if x == 14 else 'register' if x == 11 else 'mid')
           for x in range(3, 15)]  # a última peça (end) vai até a face da parede da direita
CLERK = (11, 2)
MAT = (6, 8, 8)  # x0, x1, y do tapete de entrada
FURNITURE = {
    GROUND: [
        # nada atrás do balcão; estantes de nichos (2 sqm), uma de cada lado do salão; plantas um sqm para dentro
        # (encostadas, a copa atravessa a parede)
        (4, 5, 'CUBBY'), (10, 5, 'CUBBY'),
        (2, 8, 'pokecenter/plant'), (4, 8, 'pokecenter/plant'), (10, 8, 'pokecenter/plant'),
        (12, 8, 'pokecenter/plant'),
    ],
    UPPER: [
        # na parede de cima: as TVs e, 1 sqm depois delas, as geladeiras
        (11, 1, 'pokemart/fridge_white'), (12, 1, 'pokemart/fridge_blue'),
        (4, 5, 'CUBBY'), (9, 5, 'CUBBY'),
        # plantas como as do térreo e a de cima à direita bem no canto (encostada na quina)
        (2, 8, 'pokecenter/plant'), (4, 8, 'pokecenter/plant'), (10, 8, 'pokecenter/plant'),
        (12, 8, 'pokecenter/plant'), (13, 1, 'pokecenter/plant'),
    ],
}
POSTERS = [(5, 0, 'pokemart/poster_potion'), (11, 0, 'pokemart/poster_ball')]  # na parede de cima
# TVs de tela plana (2 sqm) com o anúncio animado: (x, y) da primeira peça; na parede de cima as peças vão para a
# direita (left/right), na da esquerda para baixo (top/bottom)
# do lado de fora (pátio, y = 10): bancos de madeira do Centro na frente das janelas do térreo
OUTSIDE_PROPS = [(3, 10, 'pokecenter/bench_left'), (4, 10, 'pokecenter/bench_right'),
                 (10, 10, 'pokecenter/bench_left'), (11, 10, 'pokecenter/bench_right')]
LOGO = (7, 9)  # emblema de pokébola azul na fachada do andar de cima: peça do meio (177, 123, 6) e uma de cada lado
TVS = {
    UPPER: [(5, 0, 'top'), (8, 0, 'top')],  # no meio, separadas por 1 sqm
    GROUND: [(0, 4, 'left'), (0, 6, 'left')],
}
# os mesmos ar-condicionados do Centro, nas mesmas posições (o grande ocupa 2 sqm)
AC_UNITS = [(2, 2, 'pokecenter/ac_large_left'), (3, 2, 'pokecenter/ac_large_right'), (12, 2, 'pokecenter/ac_tall'),
            (5, 2, 'pokecenter/ac_small'), (2, 7, 'pokecenter/ac_medium'), (12, 7, 'pokecenter/ac_small'),
            (13, 6, 'pokecenter/ac_small'), (11, 8, 'pokecenter/ac_medium')]


def ribbon(keys):
    """Janelas vizinhas viram uma fita contínua (sufixo s/l/m/r), como no Centro."""
    out = []
    for i, key in enumerate(keys):
        if key.startswith('ext_window'):
            prev = i > 0 and keys[i - 1] == key
            nxt = i + 1 < len(keys) and keys[i + 1] == key
            key += '_' + ('m' if prev and nxt else 'r' if prev else 'l' if nxt else 's')
        out.append(key)
    return out


def nine_key(name, x, y, x0, y0, x1, y1):
    row = 'top' if y == y0 else ('bottom' if y == y1 else 'mid')
    col = 'left' if x == x0 else ('right' if x == x1 else 'mid')
    return '%s_%s_%s' % (name, row, col)


def corners():
    data = json.load(open(CORNERS_JSON, encoding='utf-8'))
    return {k: [tuple(t) for t in v] for k, v in data.items()}


def layout():
    """{(x, y, z): [chave do chão, chaves dos itens...]} em coordenadas relativas."""
    W, H = WIDTH, HEIGHT
    x1, y1 = W - 1, H - 1
    tiles = {}
    t = lambda x, y, key, z: tiles.setdefault((x, y, z), [None]).append(key)
    cut = corners()
    replaced, out_tiles, split_tiles = set(cut['replaced']), set(cut['outside']), set(cut['grounds'])
    sx, sy = STAIRS
    hole = {(sx, sy): 'tl', (sx + 1, sy): 'tr', (sx, sy + 1): 'bl', (sx + 1, sy + 1): 'br'}
    for z in (GROUND, UPPER):
        for x in range(W):
            for y in range(H):
                inside = x >= 1 and y >= 1
                if z == GROUND:
                    tiles[(x, y, z)] = ['pokecenter/floor' if inside else 'OUTSIDE']
                elif inside:
                    tiles[(x, y, z)] = ['pokemart/stairs_down_' + hole[(x, y)] if (x, y) in hole else 'pokecenter/floor']
                else:
                    tiles[(x, y, z)] = [None]
        # paredes retas (menos onde a quina chanfrada passa; a fita das janelas é refeita sem as que saíram)
        wall = lambda x, y, key: None if (x, y) in replaced else t(x, y, key, z)
        wall(0, 0, 'pokemart/int_pole')
        for x in range(1, W):
            wall(x, 0, 'pokemart/int_wall_h')
        for y in range(1, H):
            wall(0, y, 'pokemart/int_wall_v')
        front = ['-' if (1 + i, y1) in replaced else k for i, k in enumerate(FRONT[z])]
        for i, key in enumerate(ribbon(front)):
            if key == '-':
                continue
            if key == 'DOOR':
                key = 'door_%s_closed' % ('left', 'mid', 'right')[DOOR.index(1 + i)]
            t(1 + i, y1, 'pokemart/' + key, z)
        right = ['-' if (x1, 1 + i) in replaced else k for i, k in enumerate(RIGHT[z])]
        for i, key in enumerate(ribbon(right)):
            if key != '-':
                t(x1, 1 + i, 'pokemart/' + key, z)
        wall(x1, y1, 'pokemart/ext_corner')
        # quinas chanfradas: piso dividido (térreo com o chão de fora, andar de cima recortado) e as peças de canto
        # (as mesmas nos dois andares; as lascas podem cair fora do retângulo)
        for x, y in out_tiles:
            tiles[(x, y, z)][0] = 'OUTSIDE' if z == GROUND else None
        for x, y in split_tiles:
            tiles[(x, y, z)][0] = 'pokemart/%s_%d_%d' % ('ground' if z == GROUND else 'upfloor', x, y)
        for x, y in cut['corners']:
            tiles.setdefault((x, y, z), ['OUTSIDE' if z == GROUND else None])
            t(x, y, 'pokemart/corner_%d_%d' % (x, y), z)
        for x, y, key in FURNITURE[z]:
            if key in ('GONDOLA', 'CUBBY'):
                part = 'gondola' if key == 'GONDOLA' else 'cubby'
                t(x, y, 'pokemart/%s_a' % part, z)
                t(x + 1, y, 'pokemart/%s_b' % part, z)
            elif key == 'pokecenter/plant':  # os 2 modelos de planta alternados pela posição
                t(x, y, 'pokecenter/plant_2' if (x + y) % 2 else key, z)
            else:
                t(x, y, key, z)
    # térreo: tapete, cartazes, balcão e a escada (a mesma do Centro, com o guarda-corpo em volta da abertura em cima)
    mx0, mx1, my = MAT
    for x in range(mx0, mx1 + 1):
        t(x, my, 'pokemart/entrance_mat_' + ('left' if x == mx0 else 'right' if x == mx1 else 'mid'), GROUND)
    for x, y, key in POSTERS:
        t(x, y, key, GROUND)
    for x, y, key in OUTSIDE_PROPS:
        tiles.setdefault((x, y, GROUND), ['OUTSIDE'])
        t(x, y, key, GROUND)
    for dx, part in ((-1, 'left'), (0, 'mid'), (1, 'right')):
        t(LOGO[0] + dx, LOGO[1], 'pokemart/wall_logo_' + part, UPPER)
    for z, tvs in TVS.items():
        for x, y, wall in tvs:
            first, second, dx, dy = ('left', 'right', 1, 0) if wall == 'top' else ('top', 'bottom', 0, 1)
            t(x, y, 'pokemart/tv_%s_%s' % (wall, first), z)
            t(x + dx, y + dy, 'pokemart/tv_%s_%s' % (wall, second), z)
    for x, y, part in COUNTER:
        t(x, y, 'pokemart/counter_' + part, GROUND)
    for (x, y), piece in hole.items():
        t(x, y, 'pokemart/stairs_up_tl_side' if piece == 'tl' else 'pokemart/stairs_up_' + piece, GROUND)
        if x == sx + 1:
            t(x, y, 'pokemart/stairs_up_rail_' + piece, GROUND)
        t(x, y, 'pokemart/stairs_rail_' + piece, UPPER)
    t(sx, sy - 1, 'pokemart/stairs_landing_left_cut', GROUND)
    t(sx, sy, 'pokecenter/roof_block', UPPER)  # a abertura da esquerda levaria para o degrau bloqueado
    t(sx + 1, sy - 1, 'pokemart/stairs_landing_right', GROUND)
    # telhado em cima do andar de cima
    roof_tiles = set(cut.get('roofs', cut['grounds']))  # telhado recortado (diagonal recuada)
    for x in range(1, W):
        for y in range(1, H):
            if (x, y) in out_tiles:
                continue  # fora do prédio chanfrado: sem telhado
            key = 'roof_cut_%d_%d' % (x, y) if (x, y) in roof_tiles else nine_key('roof', x, y, 1, 1, x1, y1)
            tiles[(x, y, ROOF)] = ['pokemart/' + key]
            if (x, y) in roof_tiles:
                t(x, y, 'pokecenter/roof_block', ROOF)  # sem andar na parte transparente do telhado recortado
    for x, y, key in AC_UNITS:
        t(x, y, key, ROOF)
    return tiles


def server_ids():
    ids = {'OUTSIDE': GROUND_OUTSIDE}
    for entry in json.load(open(ITEMS_JSON, encoding='utf-8')):
        if entry.get('key') and entry.get('serverId'):
            ids[entry['key']] = entry['serverId']
    return ids


def abs_pos(x, y):
    return ORIGIN[0] + x, ORIGIN[1] + y


def is_protected(x, y, z):
    return z != ROOF and 1 <= x < WIDTH and 1 <= y < HEIGHT


def apply_map():
    ids = server_ids()
    tiles = layout()
    missing = sorted({k for keys in tiles.values() for k in keys if k and k not in ids})
    if missing:
        raise SystemExit('sem server id no items.json (rode o build_pokemart.py e o import_items.py): %s' % missing)
    ident, root = otbm.read(MAP)
    md = root.children[0]
    ox, oy = ORIGIN
    # troca só os sqm do prédio (as lascas das quinas podem cair fora do retângulo; o resto da praça fica)
    ours = {(ox + x, oy + y, z) for x, y, z in tiles}
    # o prédio e o anel de 1 sqm em volta: lascas de quinas de gerações antigas que caíram fora do retângulo saem;
    # no anel, o que não é do prédio atual volta a ser só o chão da praça (nos andares de cima fica vazio)
    ring = [(x, y) for x in range(-1, WIDTH + 1) for y in range(-1, HEIGHT + 1)]
    ours |= {(ox + x, oy + y, z) for x, y in ring for z in (GROUND, UPPER, ROOF)}
    for x, y in ring:
        tiles.setdefault((x, y, GROUND), ['OUTSIDE'])  # o que sobrou de antes
    for node in md.children:
        if node.type != otbm.OTBM_TILE_AREA:
            continue
        bx, by, z = struct.unpack('<HHB', node.data[:5])
        if z not in (GROUND, UPPER, ROOF, 6):
            continue
        node.children = [t for t in node.children if t.type not in (otbm.OTBM_TILE, otbm.OTBM_HOUSETILE)
                         or (bx + t.data[0], by + t.data[1], z) not in ours]
    md.children = [ch for ch in md.children if ch.type != otbm.OTBM_TILE_AREA or ch.children]

    areas = {}
    for (x, y, z), keys in sorted(tiles.items()):
        ax, ay = abs_pos(x, y)
        key = (ax & 0xFF00, ay & 0xFF00, z)
        node = areas.get(key)
        if node is None:
            node = areas[key] = otbm.tile_area(ax, ay, z)
        ground = ids[keys[0]] if keys[0] else None
        items = [ids[k] for k in keys[1:]]
        flags = otbm.TILESTATE_PROTECTIONZONE if is_protected(x, y, z) else 0
        node.children.append(otbm.tile(ax, ay, ground, items, flags))
    town_node = next(ch for ch in md.children if ch.type == otbm.OTBM_TOWNS)
    index = md.children.index(town_node)
    md.children[index:index] = list(areas.values())
    otbm.write(MAP, ident, root)
    return ids


def write_lua(ids):
    pos = lambda x, y: '{ x = %d, y = %d, z = %d }' % (abs_pos(x, y) + (GROUND,))
    y1 = HEIGHT - 1
    doors = []
    for x, side in zip(DOOR, ('left', 'mid', 'right')):
        stages = ', '.join(str(ids['pokemart/door_%s_%s' % (side, st)]) for st in ('closed', 's1', 's2', 'open'))
        doors.append('{ pos = %s, stages = { %s } }' % (pos(x, y1), stages))
    sensors = [pos(x, y) for x in DOOR for y in (y1 - 1, y1, y1 + 1)]
    lines = [
        '-- Posições do PokéMart do Centro. GERADO por tools/mapgen/pokemart.py: não edite à mão.\n\n',
        'POKEMART_POSITIONS = {\n',
        '\tclerk = %s,\n' % pos(*CLERK),
        '\t-- porta automática larga: as 3 peças com os quadros da animação e os sqm que fazem ela abrir\n',
        '\tdoors = {\n\t\t%s,\n\t},\n' % ',\n\t\t'.join(doors),
        '\tdoorSensors = {\n\t\t%s,\n\t},\n' % ',\n\t\t'.join(sensors),
        '\t-- canto de cima à esquerda da escada 2x2 no térreo (a abertura fica nos mesmos x/y no andar de cima)\n',
        '\tstairs = %s,\n' % pos(*STAIRS),
        '\t-- TVs de tela plana (as peças das duas paredes): abrem os canais do Spectate (lib/spectate_config.lua)\n',
        '\ttvItems = { %s },\n' % ', '.join(
            str(ids['pokemart/tv_%s' % p]) for p in ('top_left', 'top_right', 'left_top', 'left_bottom')),
        '}\n',
    ]
    open(LUA, 'w', encoding='utf-8', newline='\n').write(''.join(lines))


def main():
    ids = apply_map()
    write_lua(ids)
    print('PokéMart em %d,%d (%dx%d, 2 andares) e %s' % (ORIGIN[0], ORIGIN[1], WIDTH, HEIGHT,
                                                         os.path.relpath(LUA, SERVER)))


if __name__ == '__main__':
    main()
