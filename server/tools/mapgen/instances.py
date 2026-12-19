"""Modelos das instâncias: áreas fechadas ao sul das ilhas (y 1400+, ninguém chega andando) que o servidor copia para
uma região livre a cada grupo que entra (Game.cloneArea, src/instance/instance.cpp). Os jogadores nunca vão ao modelo.

- caverna: dungeon com boss. Três salas ligadas por corredores; os grupos de Pokémon ficam nas duas primeiras e o
  boss aparece na última quando todos caem; morto o boss, o grupo sai sozinho (data/scripts/lib/instances.lua).
- bosque: caça privada. Floresta cercada de árvores; os Pokémon nascem em sqm livres sorteados e renascem.
- cratera: raid. Caminho de salas e corredores com Pokémon e trechos de trap até a arena (chão de pedra); o boss
  aparece no centro dela quando alguém entra e, a cada fase de vida, volta ao centro invulnerável enquanto a arena
  dispara ondas de trap.

Mexe só nos sqm da faixa TEMPLATE_AREA do forgotten.otbm (o resto do mapa fica igual) e escreve as posições de cada
modelo em data/scripts/lib/instance_templates.lua. O pokemon_hunts.py chama este script no fim, então os modelos
sobrevivem quando o mapa é gerado de novo.

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/instances.py
"""
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
import rme  # noqa: E402
from common import BIG_ROCKS, DIRT, GRASS, GRASS_DECOR, MAP, SERVER, STONE_TILE, STONES, TREES, Grid  # noqa: E402

Z = 7
TEMPLATE_AREA = (90, 1390, 400, 1470)  # x0, y0, x1, y1: tudo aqui dentro é apagado e refeito

CAVE_ORIGIN = (100, 1400)
CAVE_SIZE = (58, 30)
# salas e corredores (miolo andável, relativo ao canto do modelo): entrada, salão do meio e sala do boss
CAVE_ROOMS = [(1, 9, 12, 20), (13, 13, 20, 15), (21, 7, 34, 22), (35, 13, 42, 15), (43, 5, 56, 24)]
CAVE_ENTRY = (3, 14)
CAVE_GROUPS = [(8, 14), (25, 11), (30, 18)]  # centro de cada grupo de Pokémon
CAVE_BOSS = (50, 14)

FOREST_ORIGIN = (200, 1400)
FOREST_SIZE = (38, 38)
FOREST_ENTRY = (19, 2)

RAID_ORIGIN = (300, 1400)
RAID_SIZE = (87, 35)
# sala de entrada, corredor, sala, corredor, sala, corredor (miolo andável, relativo ao canto do modelo)
RAID_ROOMS = [(1, 13, 8, 22), (9, 16, 20, 18), (21, 10, 34, 24), (35, 16, 48, 18), (49, 11, 58, 23), (59, 16, 64, 18)]
RAID_ARENA = (65, 7, 85, 27)  # arena do boss (21x21), centro em RAID_BOSS
RAID_ENTRY = (3, 17)
RAID_GROUPS = [(25, 14), (30, 20), (53, 17)]
RAID_TRAPS = [(12, 16, 17, 18), (38, 16, 45, 18), (60, 16, 63, 18)]  # trechos de trap no caminho (x0, y0, x1, y1)
RAID_BOSS = (75, 17)


def safe_spot(g, x, y, ground):
    """Sqm livre (e os 8 vizinhos) para entrada, grupo ou boss: tira a decoração que bloquearia."""
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            if (x + dx, y + dy) in g.ground:
                g.set(x + dx, y + dy, ground)


def protect(g, x, y):
    for dx in (-1, 0, 1):
        for dy in (-1, 0, 1):
            g.flags[(x + dx, y + dy)] = otbm.TILESTATE_PROTECTIONZONE


def build_cave(g, rng):
    ox, oy = CAVE_ORIGIN
    floor = set()
    for x0, y0, x1, y1 in CAVE_ROOMS:
        for x in range(x0, x1 + 1):
            for y in range(y0, y1 + 1):
                floor.add((x, y))
    for x, y in sorted(floor):
        g.set(ox + x, oy + y, DIRT)
        if rng.random() < 0.03:
            g.add(ox + x, oy + y, rng.choice(STONES))
    # parede de pedra em volta do chão (o resto do retângulo fica vazio: preto no client)
    for x, y in sorted(floor):
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                wall = (x + dx, y + dy)
                if wall not in floor and (ox + wall[0], oy + wall[1]) not in g.ground:
                    g.set(ox + wall[0], oy + wall[1], DIRT)
                    g.add(ox + wall[0], oy + wall[1], rng.choice(BIG_ROCKS))
    for x, y in [CAVE_ENTRY, CAVE_BOSS] + CAVE_GROUPS:
        safe_spot(g, ox + x, oy + y, DIRT)
    protect(g, ox + CAVE_ENTRY[0], oy + CAVE_ENTRY[1])


def build_raid(g, rng):
    ox, oy = RAID_ORIGIN
    floor = {}
    for x0, y0, x1, y1 in RAID_ROOMS:
        for x in range(x0, x1 + 1):
            for y in range(y0, y1 + 1):
                floor[(x, y)] = DIRT
    ax0, ay0, ax1, ay1 = RAID_ARENA
    for x in range(ax0, ax1 + 1):
        for y in range(ay0, ay1 + 1):
            floor[(x, y)] = STONE_TILE
    clear = set()  # trap e arena: sem pedra no caminho
    for x0, y0, x1, y1 in RAID_TRAPS + [RAID_ARENA]:
        for x in range(x0, x1 + 1):
            for y in range(y0, y1 + 1):
                clear.add((x, y))
    for (x, y), ground in sorted(floor.items()):
        g.set(ox + x, oy + y, ground)
        if ground == DIRT and (x, y) not in clear and rng.random() < 0.03:
            g.add(ox + x, oy + y, rng.choice(STONES))
    for x, y in sorted(floor):
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                wall = (x + dx, y + dy)
                if wall not in floor and (ox + wall[0], oy + wall[1]) not in g.ground:
                    g.set(ox + wall[0], oy + wall[1], DIRT)
                    g.add(ox + wall[0], oy + wall[1], rng.choice(BIG_ROCKS))
    for x, y in [RAID_ENTRY] + RAID_GROUPS:
        safe_spot(g, ox + x, oy + y, DIRT)
    protect(g, ox + RAID_ENTRY[0], oy + RAID_ENTRY[1])


def build_forest(g, rng, grass):
    ox, oy = FOREST_ORIGIN
    w, h = FOREST_SIZE
    for x in range(w):
        for y in range(h):
            g.set(ox + x, oy + y, grass.pick(rng))
            if x in (0, w - 1) or y in (0, h - 1):
                g.add(ox + x, oy + y, rng.choice(TREES))
                continue
            r = rng.random()
            if r < 0.08:
                g.add(ox + x, oy + y, rng.choice(TREES))
            elif r < 0.14:
                g.add(ox + x, oy + y, rng.choice(GRASS_DECOR))
    ex, ey = FOREST_ENTRY
    safe_spot(g, ox + ex, oy + ey, GRASS)
    protect(g, ox + ex, oy + ey)


def apply_map(g):
    """Troca só os sqm da faixa dos modelos no forgotten.otbm."""
    ident, root = otbm.read(MAP)
    md = root.children[0]
    x0, y0, x1, y1 = TEMPLATE_AREA
    for area in md.children:
        if area.type != otbm.OTBM_TILE_AREA:
            continue
        bx, by, z = struct.unpack('<HHB', area.data[:5])
        if z != Z:
            continue
        area.children = [t for t in area.children if t.type not in (otbm.OTBM_TILE, otbm.OTBM_HOUSETILE)
                         or not (x0 <= bx + t.data[0] <= x1 and y0 <= by + t.data[1] <= y1)]
    md.children = [ch for ch in md.children if ch.type != otbm.OTBM_TILE_AREA or ch.children]

    areas = {}
    for (x, y), ground in sorted(g.ground.items()):
        key = (x & 0xFF00, y & 0xFF00)
        area = areas.get(key)
        if area is None:
            area = areas[key] = otbm.tile_area(x, y, Z)
        area.children.append(otbm.tile(x, y, ground, g.items.get((x, y), []), g.flags.get((x, y), 0)))
    town_node = next(ch for ch in md.children if ch.type == otbm.OTBM_TOWNS)
    index = md.children.index(town_node)
    md.children[index:index] = list(areas.values())
    otbm.write(MAP, ident, root)


def lua_pos(x, y):
    return f'{{ x = {x}, y = {y} }}'


def lua_rect(rect):
    x0, y0, x1, y1 = rect
    return f'{{ from = {lua_pos(x0, y0)}, to = {lua_pos(x1, y1)} }}'


def write_lua():
    cx, cy = CAVE_ORIGIN
    fx, fy = FOREST_ORIGIN
    rx, ry = RAID_ORIGIN
    lines = [
        '-- Modelos das instâncias no mapa: área copiada a cada grupo (from/to absolutos) e os pontos dentro dela',
        '-- (relativos ao canto from). GERADO por tools/mapgen/instances.py: não edite à mão.',
        '',
        'INSTANCE_TEMPLATES = {',
        '\tcaverna = {',
        f'\t\tfrom = {{ x = {cx}, y = {cy}, z = {Z} }}, to = {{ x = {cx + CAVE_SIZE[0] - 1}, y = {cy + CAVE_SIZE[1] - 1}, z = {Z} }},',
        f'\t\tentry = {lua_pos(*CAVE_ENTRY)},',
        '\t\tgroups = { ' + ', '.join(lua_pos(*p) for p in CAVE_GROUPS) + ' },',
        f'\t\tboss = {lua_pos(*CAVE_BOSS)},',
        '\t},',
        '\tbosque = {',
        f'\t\tfrom = {{ x = {fx}, y = {fy}, z = {Z} }}, to = {{ x = {fx + FOREST_SIZE[0] - 1}, y = {fy + FOREST_SIZE[1] - 1}, z = {Z} }},',
        f'\t\tentry = {lua_pos(*FOREST_ENTRY)},',
        '\t},',
        '\tcratera = {',
        f'\t\tfrom = {{ x = {rx}, y = {ry}, z = {Z} }}, to = {{ x = {rx + RAID_SIZE[0] - 1}, y = {ry + RAID_SIZE[1] - 1}, z = {Z} }},',
        f'\t\tentry = {lua_pos(*RAID_ENTRY)},',
        '\t\tgroups = { ' + ', '.join(lua_pos(*p) for p in RAID_GROUPS) + ' },',
        '\t\ttraps = { ' + ', '.join(lua_rect(r) for r in RAID_TRAPS) + ' },',
        f'\t\tarena = {lua_rect(RAID_ARENA)},',
        f'\t\tboss = {lua_pos(*RAID_BOSS)},',
        '\t},',
        '}',
    ]
    path = os.path.join(SERVER, 'data', 'scripts', 'lib', 'instance_templates.lua')
    open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')


def main():
    rng = random.Random(2026)
    brushes = rme.load()
    g = Grid()
    build_cave(g, rng)
    build_forest(g, rng, brushes['grass'])
    build_raid(g, random.Random(383))  # rng próprio: os outros modelos ficam iguais
    apply_map(g)
    write_lua()
    print(f'modelos das instancias: caverna em {CAVE_ORIGIN}, bosque em {FOREST_ORIGIN}, cratera em {RAID_ORIGIN} ({len(g.ground)} sqm)')


if __name__ == '__main__':
    main()
