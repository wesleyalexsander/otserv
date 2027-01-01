"""Centro Pokémon moderno de 2 andares na praça do Centro, de frente para o templo.

  térreo (z 7)   fachada de vidro com a porta automática larga (3 sqm, folhas que deslizam para os lados), Enfermeira
                 Joy atrás do balcão de parede a parede, máquinas de cura, PC, TVs na parede da esquerda, plantas e a escada (2x2, branca e vermelha)
                 encostada na parede da esquerda, com o patamar no fundo
  andar 1 (z 6)  tapete, TVs na parede do fundo, máquinas de bebida na parede da esquerda e plantas
  telhado (z 5)  vermelho com ar-condicionado

Os sprites são do client/tools/pokesprites/build_pokecenter.py (server id de cada peça no items.json, pela chave
"key"). Mexe só nos sqm do prédio (andares 7, 6 e 5) do forgotten.otbm e grava data/scripts/lib/pokecenter_positions.lua
com as posições que os scripts usam (porta automática, Enfermeira Joy, PC, TVs). O pokemon_hunts.py chama este script
no fim, então o prédio sobrevive quando o mapa é gerado de novo.

As peças de parede ficam na borda de baixo (horizontal) ou da direita (vertical) do sqm: o piso do salão vai da coluna/
linha 1 até a fachada e a coluna da direita (que ficam do lado de dentro); a linha 0 e a coluna 0 ficam do lado de fora
das paredes de cima e da esquerda, com o chão da praça. Cada andar de cima é desenhado 1 sqm para cima e para a esquerda, então
o piso/telhado do andar de cima em (1..W-1, 1..H-1) cobre o salão de baixo e deixa a fachada à mostra.
A escada: degraus (floorchange north) no térreo em STAIRS; em cima, a abertura (floorchange down) no mesmo sqm e quem
sobe chega 1 sqm ao norte.

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/pokecenter.py
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
from common import MAP, SERVER  # noqa: E402

ITEMS_JSON = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites', 'items.json')
LUA = os.path.join(SERVER, 'data', 'scripts', 'lib', 'pokecenter_positions.lua')
# quinas chanfradas: peças de canto, pisos divididos e peças retas que saem (build_pokecenter.py)
CORNERS_JSON = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites', 'items', 'pokecenter', 'layout.json')
TELEVISION = 30173  # televisão do Spectate (game_tv)

ORIGIN = (153, 114)  # canto de cima à esquerda (parede); a porta fica no meio, na coluna do templo (160, 130)
WIDTH, HEIGHT = 15, 10  # com as paredes
DOOR = (6, 7, 8)  # colunas da porta larga na linha de baixo (esquerda, meio, direita)
GROUND_OUTSIDE = 424  # piso da praça (embaixo da linha de baixo e da coluna da direita do térreo)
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

def ribbon(keys):
    """Janelas vizinhas viram uma fita contínua: cada ext_window_* ganha o sufixo s (sozinha), l (começo), m (meio) ou
    r (fim) conforme os vizinhos da lista."""
    out = []
    for i, key in enumerate(keys):
        if key.startswith('ext_window'):
            prev = i > 0 and keys[i - 1] == key
            nxt = i + 1 < len(keys) and keys[i + 1] == key
            key += '_' + ('m' if prev and nxt else 'r' if prev else 'l' if nxt else 's')
        out.append(key)
    return out


# máquina de bebidas de 2 sqm: onde fica a peça b em relação à a, por direção (igual ao build_pokecenter.py)

STAIRS = (1, 2)  # canto de cima à esquerda da escada 2x2, encostada na parede da esquerda e, pelo patamar, na quina
# chanfrada de cima: degraus de cima (sobem para o norte) em y = 2, de baixo (passáveis, elevados) em y = 3; o patamar
# maciço fica em y = 1 (a peça da esquerda recortada pela diagonal); em cima, a abertura 2x2 ocupa os mesmos sqm e
# quem sobe chega em y = 1. O sqm (1, 1) de cima é a quina: o degrau de cima da esquerda leva para cima pelo sqm da
# direita (MoveEvent em creaturescripts/pokecenter.lua) e a abertura da esquerda fica bloqueada
NURSE = (7, 2)
# balcão de parede a parede (da escada até a parede da direita), fechando o fundo: x0, x1, y; os monitores ficam
# na frente da enfermeira
COUNTER = (3, 14, 3)  # a última peça (end) vai até a face da parede da direita
COUNTER_MONITORS = (6, 8)
CARPET = (4, 5, 10, 7)  # x0, y0, x1, y1: tapete na horizontal entre o balcão e a porta (7x3, CARPET_SIZES)
FURNITURE = {
    GROUND: [
        (3, 1, 'plant'), (13, 1, 'plant'),
        # máquina de cura única (3 sqm) atrás da enfermeira; o PC fica do lado de fora do balcão
        (6, 1, 'heal_machine_0_left'), (7, 1, 'heal_machine_0_mid'), (8, 1, 'heal_machine_0_right'),
        (13, 4, 'pc_s'),
        (2, 8, 'plant'), (5, 8, 'plant'), (9, 8, 'plant'), (12, 8, 'plant'),
    ],
    UPPER: [
        # vending machines encostadas na parede da esquerda, um sqm abaixo da escada, de frente para o salão
        (1, 5, 'vending_red_e'), (1, 6, 'vending_blue_e'),
        # plantas nas mesmas posições das do térreo
        (13, 1, 'plant'), (2, 8, 'plant'), (5, 8, 'plant'), (9, 8, 'plant'), (12, 8, 'plant'),
    ],
}
UPPER_CARPET = (4, 3, 10, 6)  # tapete do lounge, na horizontal (7x4, CARPET_SIZES do build_pokecenter.py)
# TVs de tela plana (2 sqm) na parede do fundo do andar de cima, no meio, separadas por 1 sqm (as duas abrem os canais
# do Spectate)
WALL_TVS = [(5, 0), (8, 0)]
# do lado de fora (praça, y = 10): bancos de madeira na frente das janelas do térreo e a lixeira ao lado da porta
OUTSIDE_PROPS = [(3, 10, 'bench_left'), (4, 10, 'bench_right'), (10, 10, 'bench_left'), (11, 10, 'bench_right'),
                 (5, 10, 'trash_can')]
LOGO = (7, 9)  # emblema de pokébola na fachada do andar de cima: peça do meio (160, 123, 6) e uma de cada lado
# TVs na parede da esquerda do térreo (peça de cima no sqm dado, a de baixo no seguinte), abaixo da escada
LEFT_TVS = [(0, 4), (0, 6)]
# ar-condicionado no telhado (vários tamanhos, ventilador girando): (x, y, tipo); large ocupa x e x + 1
AC_UNITS = [(2, 2, 'large'), (12, 2, 'tall'), (5, 2, 'small'), (2, 7, 'medium'), (12, 7, 'small'), (13, 6, 'small'),
            (11, 8, 'medium')]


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

    for z in (GROUND, UPPER):
        for x in range(W):
            for y in range(H):
                # as paredes ficam na borda de baixo (horizontal) e da direita (vertical) do sqm: o salão vai de 1 até
                # x1/y1 (a linha da fachada e a coluna da direita ficam do lado de dentro) e a linha 0 / coluna 0 ficam
                # do lado de fora das paredes de cima e da esquerda
                inside = x >= 1 and y >= 1
                if z == GROUND:
                    tiles[(x, y, z)] = ['floor' if inside else 'OUTSIDE']
                elif inside:
                    sx, sy = STAIRS
                    hole = {(sx, sy): 'stairs_down_tl', (sx + 1, sy): 'stairs_down_tr',
                            (sx, sy + 1): 'stairs_down_bl', (sx + 1, sy + 1): 'stairs_down_br'}.get((x, y), 'floor')
                    tiles[(x, y, z)] = [hole]
                else:
                    tiles[(x, y, z)] = [None]
        # paredes retas (menos onde a quina chanfrada passa; a fita das janelas é refeita sem as que saíram)
        wall = lambda x, y, key: None if (x, y) in replaced else t(x, y, key, z)
        wall(0, 0, 'int_pole')
        for x in range(1, W):
            wall(x, 0, 'int_wall_h')
        for y in range(1, H):
            wall(0, y, 'int_wall_v')
        front = ['-' if (1 + i, y1) in replaced else k for i, k in enumerate(FRONT[z])]
        for i, key in enumerate(ribbon(front)):
            if key == '-':
                continue
            if key == 'DOOR':
                key = 'door_%s_closed' % ('left', 'mid', 'right')[DOOR.index(1 + i)]
            t(1 + i, y1, key, z)
        right = ['-' if (x1, 1 + i) in replaced else k for i, k in enumerate(RIGHT[z])]
        for i, key in enumerate(ribbon(right)):
            if key != '-':
                t(x1, 1 + i, key, z)
        wall(x1, y1, 'ext_corner')
        # quinas chanfradas: piso dividido (térreo com o chão de fora, andar de cima recortado) e as peças de canto
        # (as mesmas nos dois andares; as lascas podem cair fora do retângulo)
        for x, y in out_tiles:
            tiles[(x, y, z)][0] = 'OUTSIDE' if z == GROUND else None
        for x, y in split_tiles:
            tiles[(x, y, z)][0] = ('ground_%d_%d' if z == GROUND else 'upfloor_%d_%d') % (x, y)
        for x, y in cut['corners']:
            tiles.setdefault((x, y, z), ['OUTSIDE' if z == GROUND else None])
            t(x, y, 'corner_%d_%d' % (x, y), z)

    # térreo: tapete (embaixo dos outros itens), balcão, escada e móveis
    cx0, cy0, cx1, cy1 = CARPET
    for x in range(cx0, cx1 + 1):
        for y in range(cy0, cy1 + 1):
            t(x, y, 'carpet_ground_%d_%d' % (x - cx0, y - cy0), GROUND)
    bx0, bx1, by = COUNTER
    for x in range(bx0, bx1 + 1):
        part = 'left' if x == bx0 else 'end' if x == bx1 else 'monitor' if x in COUNTER_MONITORS else 'mid'
        t(x, by, 'counter_' + part, GROUND)
    sx, sy = STAIRS
    for dx, dy, piece in ((0, 0, 'tl'), (1, 0, 'tr'), (0, 1, 'bl'), (1, 1, 'br')):
        t(sx + dx, sy + dy, 'stairs_up_tl_side' if piece == 'tl' else 'stairs_up_' + piece, GROUND)
        if dx == 1:  # guarda-corpo da direita por cima de quem sobe por esse lado
            t(sx + dx, sy + dy, 'stairs_up_rail_' + piece, GROUND)
        # guarda-corpo em volta da abertura no andar de cima (o norte fica livre: é por onde se desce)
        t(sx + dx, sy + dy, 'stairs_rail_' + piece, UPPER)
    for tx, ty in LEFT_TVS:
        t(tx, ty, 'wall_tv_top', GROUND)
        t(tx, ty + 1, 'wall_tv_bottom', GROUND)
    for dx, part in ((-1, 'left'), (0, 'mid'), (1, 'right')):
        t(LOGO[0] + dx, LOGO[1], 'wall_logo_' + part, UPPER)
    for x, y, key in OUTSIDE_PROPS:
        tiles.setdefault((x, y, GROUND), ['OUTSIDE'])
        t(x, y, key, GROUND)
    for tx, ty in WALL_TVS:
        t(tx, ty, 'wall_tv_left', UPPER)
        t(tx + 1, ty, 'wall_tv_right', UPPER)
    t(sx, sy - 1, 'stairs_landing_left_cut', GROUND)
    t(sx + 1, sy - 1, 'stairs_landing_right', GROUND)
    t(sx, sy, 'roof_block', UPPER)  # a abertura da esquerda levaria para o degrau bloqueado
    # andar de cima: tapete do lounge
    cx0, cy0, cx1, cy1 = UPPER_CARPET
    for x in range(cx0, cx1 + 1):
        for y in range(cy0, cy1 + 1):
            t(x, y, 'carpet_upper_%d_%d' % (x - cx0, y - cy0), UPPER)
    for z, furniture in FURNITURE.items():
        for x, y, key in furniture:
            if key == 'TABLE':  # mesa 2x2 a partir do canto de cima à esquerda
                for dx, dy, part in ((0, 0, 'tl'), (1, 0, 'tr'), (0, 1, 'bl'), (1, 1, 'br')):
                    t(x + dx, y + dy, 'table_' + part, z)
            elif key == 'plant':  # os 2 modelos de planta alternados pela posição
                t(x, y, 'plant_2' if (x + y) % 2 else 'plant', z)
            else:
                t(x, y, key, z)

    # telhado em cima do andar de cima
    roof_tiles = set(cut.get('roofs', cut['grounds']))  # telhado recortado (diagonal recuada)
    for x in range(1, W):
        for y in range(1, H):
            if (x, y) in out_tiles:
                continue  # fora do prédio chanfrado: sem telhado
            key = 'roof_cut_%d_%d' % (x, y) if (x, y) in roof_tiles else nine_key('pokecenter_roof', x, y, 1, 1, x1, y1)
            tiles[(x, y, ROOF)] = [key]
            if (x, y) in roof_tiles:
                t(x, y, 'roof_block', ROOF)  # sem andar na parte transparente do telhado recortado
    for x, y, kind in AC_UNITS:
        if kind == 'large':
            t(x, y, 'ac_large_left', ROOF)
            t(x + 1, y, 'ac_large_right', ROOF)
        else:
            t(x, y, 'ac_' + kind, ROOF)
    # as chaves são do build_pokecenter.py (pokecenter/<arquivo>), menos as de fora
    return {pos: [k if k in (None, 'OUTSIDE', 'TV') else 'pokecenter/' + k for k in keys]
            for pos, keys in tiles.items()}


def server_ids():
    ids = {'TV': TELEVISION, 'OUTSIDE': GROUND_OUTSIDE}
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
    ident, root = otbm.read(MAP)
    md = root.children[0]
    ox, oy = ORIGIN
    # troca os sqm do prédio inteiro e as lascas das quinas que caem fora do retângulo (o resto da praça fica)
    ours = {(ox + x, oy + y, z) for x, y, z in tiles}
    # o prédio e o anel de 1 sqm em volta: lascas de quinas de gerações antigas que caíram fora do retângulo saem;
    # no anel, o que não é do prédio atual volta a ser só o chão da praça (nos andares de cima fica vazio)
    ring = [(x, y) for x in range(-1, WIDTH + 1) for y in range(-1, HEIGHT + 1)]
    ours |= {(ox + x, oy + y, z) for x, y in ring for z in (GROUND, UPPER, ROOF)}
    for x, y in ring:
        tiles.setdefault((x, y, GROUND), ['OUTSIDE'])
    for node in md.children:
        if node.type != otbm.OTBM_TILE_AREA:
            continue
        bx, by, z = struct.unpack('<HHB', node.data[:5])
        if z not in (GROUND, UPPER, ROOF):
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
    pos = lambda x, y, z=GROUND: '{ x = %d, y = %d, z = %d }' % (abs_pos(x, y) + (z,))
    y1 = HEIGHT - 1
    tvs = [pos(x, y, z) for z, furniture in FURNITURE.items() for x, y, key in furniture if key == 'TV']
    pcs = [pos(x, y, z) for z, furniture in FURNITURE.items() for x, y, key in furniture if key.startswith('pc_')]
    doors = []
    for x, side in zip(DOOR, ('left', 'mid', 'right')):
        stages = ', '.join(str(ids['pokecenter/door_%s_%s' % (side, st)]) for st in ('closed', 's1', 's2', 'open'))
        doors.append('{ pos = %s, stages = { %s } }' % (pos(x, y1), stages))
    sensors = [pos(x, y) for x in DOOR for y in (y1 - 1, y1, y1 + 1)]
    lines = [
        '-- Posições do Centro Pokémon do Centro. GERADO por tools/mapgen/pokecenter.py: não edite à mão.\n\n',
        'POKECENTER_POSITIONS = {\n',
        '\tnurse = %s,\n' % pos(*NURSE),
        '\t-- porta automática larga: as 3 peças com os quadros da animação e os sqm que fazem ela abrir\n',
        '\tdoors = {\n\t\t%s,\n\t},\n' % ',\n\t\t'.join(doors),
        '\tdoorSensors = {\n\t\t%s,\n\t},\n' % ',\n\t\t'.join(sensors),
        '\t-- o PC gira (4 direções): qualquer uma abre o PC Pokémon\n',
        '\tpcItems = { %s },\n' % ', '.join(str(ids['pokecenter/pc_' + f]) for f in 'senw'),
        '\tpcs = { %s },\n' % ', '.join(pcs),
        '\t-- máquina de cura (3 peças): ids do modelo com 0 a 6 pokébolas; a Enfermeira Joy troca na cura\n',
        '\thealMachineItems = {\n%s\t},\n' % ''.join(
            '\t\t%s = { %s },\n' % (part, ', '.join(str(ids['pokecenter/heal_machine_%d_%s' % (n, part)])
                                                    for n in range(7))) for part in ('left', 'mid', 'right')),
        '\t-- canto de cima à esquerda da escada 2x2 no térreo (a abertura fica nos mesmos x/y no andar de cima)\n',
        '\tstairs = %s,\n' % pos(*STAIRS),
        '\ttelevisions = { %s },\n' % ', '.join(tvs),
        '\t-- TV de tela plana da parede (as duas peças): também abre os canais do Spectate (lib/spectate_config.lua)\n',
        '\twallTvItems = { %s },\n' % ', '.join(
            str(ids['pokecenter/wall_tv_' + p]) for p in ('left', 'right', 'top', 'bottom')),
        '}\n',
    ]
    open(LUA, 'w', encoding='utf-8', newline='\n').write(''.join(lines))


def main():
    ids = apply_map()
    write_lua(ids)
    print('Centro Pokémon em %d,%d (%dx%d, 2 andares) e %s' % (
        ORIGIN[0], ORIGIN[1], WIDTH, HEIGHT, os.path.relpath(LUA, SERVER)))


if __name__ == '__main__':
    main()
