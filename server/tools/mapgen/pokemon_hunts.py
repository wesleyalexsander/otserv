"""Gera o mapa inteiro: as hunts de Pokémon separadas por geração. Cada hunt é uma área cercada por árvores com uma
espécie só (hunt de Bulbasaur, hunt de Charizard...), uma para cada Pokémon (os da PokeAPI e as formas regionais;
ficam de fora as Mega, que são transformação, e os shiny e customizados da base de origem).

- Centro (cidade 1, o templo: todo jogador nasce e volta para lá): cidade com ruas (city.py), o Centro Pokémon na
  praça do meio e o PokéMart num quarteirão próprio. Sem portais para as gerações (o usuário tirou); os portais de
  volta das ilhas continuam, com o destino escrito em cima (data/scripts/lib/map_portals.lua, gerado aqui).
- Uma ilha por geração (cidades 2 a 10): no alto, o centro da geração (Enfermeira Joy cura, Mercador vende, teleporte
  de volta para o Centro); embaixo, as hunts na ordem da Pokédex (a forma regional logo depois da original). Na
  entrada de cada hunt há uma placa (Look) com o número, o Pokémon e o nível.

O terreno de cada hunt segue o tipo do Pokémon: grama (normal, voador, lutador, elétrico, psíquico, fada), floresta
(inseto, planta), terra com pedras (fogo, pedra, terra, aço), terra com árvores secas (fantasma, venenoso, sombrio),
areia com lagos (água, gelo, dragão).

O forgotten.otbm fica só com isso: o resto do mapa, as casas (forgotten-house.xml) e os spawns (forgotten-spawn.xml)
são apagados. Pode rodar de novo. Os spawns que caem em sqm bloqueado pelas bordas e árvores do rme.py são movidos
(fix_spawns.py). No fim, refaz o minimapa do client (minimap.py).

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/pokemon_hunts.py
"""
import math
import os
import random
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
import fix_spawns  # noqa: E402
import instances  # noqa: E402
import laboratorio  # noqa: E402
import vitrine  # noqa: E402
import city  # noqa: E402
import pokecenter  # noqa: E402
import pokemart  # noqa: E402
import minimap  # noqa: E402
import rme  # noqa: E402
from common import (BIG_ROCKS, BUSHES, COUNTER, DIRT, GRASS, GRASS_DECOR, HOUSES, LAMP, MAP, SAND, SERVER,  # noqa: E402
                    SPAWN, STONE_TILE, STONES, TELEPORT, TREES, WATER, Grid, brush_of)

Z = 7
SIGN = 1429
DEAD_TREES = [2709, 2713]

GENERATIONS = [  # (nome, região, primeiro e último número da Pokédex)
    ('Geração 1', 'Kanto', 1, 151), ('Geração 2', 'Johto', 152, 251), ('Geração 3', 'Hoenn', 252, 386),
    ('Geração 4', 'Sinnoh', 387, 493), ('Geração 5', 'Unova', 494, 649), ('Geração 6', 'Kalos', 650, 721),
    ('Geração 7', 'Alola', 722, 809), ('Geração 8', 'Galar', 810, 905), ('Geração 9', 'Paldea', 906, 1025),
]
MAIN_TOWN = (1, 'Centro')
MAIN_ORIGIN = (70, 88)  # canto da ilha do Centro (a cidade do city.py, com a praça no meio)
MAIN_SIZE = (180, 104)
COLUMNS_X = [100, 660, 1220]  # as ilhas das gerações, em 3 colunas
FIRST_ISLAND_Y = 200
ISLAND_GAP = 40

COLS = 12  # hunts por fileira em cada ilha
CELL = 36  # lado de cada hunt (dentro do cercado de árvores)
GAP = 4  # rua entre as hunts
HUB_HEIGHT = 44  # faixa do centro da geração, em cima da grade
MARGIN = 12  # mar + areia + rua em volta

TERRAIN_BY_TYPE = {
    'normal': 'campo', 'flying': 'campo', 'fighting': 'campo', 'electric': 'campo', 'psychic': 'campo',
    'fairy': 'campo', 'bug': 'floresta', 'grass': 'floresta', 'fire': 'pedras', 'rock': 'pedras', 'ground': 'pedras',
    'steel': 'pedras', 'ghost': 'sombrio', 'poison': 'sombrio', 'dark': 'sombrio', 'water': 'agua', 'ice': 'agua',
    'dragon': 'agua',
}
SPAWNS_PER_HUNT = 6
RESPAWN = 15  # segundos para um Pokémon comum renascer
BOSS_RESPAWN = 60  # segundos para um boss renascer
PER_SPAWN = (2, 3)
REGIONAL = ('alola ', 'galar ', 'hisui ', 'paldea ')


DUMMIES = [(159, 152)]  # Bonecos de Treino fixos (no parque ao sul da avenida, fora da zona de proteção)

BOSSES = set()  # lendários e míticos (boss = true): a hunt deles tem um boss só, no centro


def load_species():
    """{geração (índice): [(nome do monstro, número, 'min-max', tipos)]} na ordem da Pokédex."""
    lua = open(os.path.join(SERVER, 'data', 'scripts', 'lib', 'pokemon_species.lua'), encoding='utf-8').read()
    monsters = open(os.path.join(SERVER, 'data', 'monster', 'monsters.xml'), encoding='utf-8').read()
    names = {n.lower(): n for n in re.findall(r'<monster name="([^"]+)" file="pokemon/', monsters)}
    rows = []
    for key, body in re.findall(r'\n\t\["([^"]+)"\] = \{(.*?)\n\t\},', lua, re.S):
        if 'megaOf' in body or key.startswith('mega ') or key.startswith('shiny '):
            continue
        regional = key.startswith(REGIONAL)
        if 'variant = true' in body and not regional:
            continue
        name = names.get(key)
        level = re.search(r'wildLevel = \{ (\d+), (\d+) \}', body)
        types = re.search(r'types = \{ ([^}]*) \}', body)
        dex = int(re.search(r'dex = (\d+)', body).group(1))
        if not name or not level:
            continue
        types = [t.strip().strip('"') for t in types.group(1).split(',')] if types else ['normal']
        if 'boss = true' in body:
            BOSSES.add(name)
        rows.append((dex, regional, name, f'{level.group(1)}-{level.group(2)}', types))
    rows.sort()
    by_gen = {i: [] for i in range(len(GENERATIONS))}
    for dex, regional, name, level, types in rows:
        for i, (_, _, first, last) in enumerate(GENERATIONS):
            if first <= dex <= last:
                by_gen[i].append((name, dex, level, types))
                break
    return by_gen


SPECIES = load_species()


def island_size(count):
    rows = max(1, math.ceil(count / COLS))
    width = 2 * MARGIN + COLS * (CELL + GAP) - GAP
    height = 2 * MARGIN + HUB_HEIGHT + rows * (CELL + GAP) - GAP
    return width, height


def layout():
    """[(índice da geração, x0, y0, x1, y1)]: as ilhas em colunas, cada uma embaixo da anterior da mesma coluna."""
    out = []
    column_y = [FIRST_ISLAND_Y] * len(COLUMNS_X)
    for i in range(len(GENERATIONS)):
        col = min(range(len(COLUMNS_X)), key=lambda c: column_y[c])
        w, h = island_size(len(SPECIES[i]))
        x0, y0 = COLUMNS_X[col], column_y[col]
        out.append((i, x0, y0, x0 + w - 1, y0 + h - 1))
        column_y[col] = y0 + h + ISLAND_GAP
    return out


ISLANDS = layout()
MAIN_HUB = (160, 130)  # o templo, na praça da cidade (na frente do Centro Pokémon)


def hub_of(island):
    i, x0, y0, x1, y1 = island
    return (x0 + x1) // 2, y0 + MARGIN + HUB_HEIGHT // 2 - 2


def paint_cell(g, rng, rect, terrain):
    x0, y0, x1, y1 = rect
    ponds = []
    if terrain == 'agua':
        for _ in range(2):
            ponds.append((rng.randint(x0 + 9, x1 - 9), rng.randint(y0 + 10, y1 - 8), rng.randint(4, 6), rng.randint(3, 5)))
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            edge = x in (x0, x1) or y in (y0, y1)
            if terrain in ('pedras', 'sombrio'):
                g.set(x, y, DIRT)
            elif terrain == 'agua':
                g.set(x, y, SAND)
            else:
                g.set(x, y, GRASS)
            if edge:
                continue
            r = rng.random()
            if terrain == 'campo':
                if r < 0.025:
                    g.add(x, y, rng.choice(BUSHES))
                elif r < 0.08:
                    g.add(x, y, rng.choice(GRASS_DECOR))
            elif terrain == 'floresta':
                if r < 0.15:
                    g.add(x, y, rng.choice(TREES))
                elif r < 0.2:
                    g.add(x, y, rng.choice(GRASS_DECOR))
            elif terrain == 'pedras':
                if r < 0.03:
                    g.add(x, y, rng.choice(BIG_ROCKS))
                elif r < 0.1:
                    g.add(x, y, rng.choice(STONES))
            elif terrain == 'sombrio':
                if r < 0.025:
                    g.add(x, y, rng.choice(DEAD_TREES))
                elif r < 0.07:
                    g.add(x, y, rng.choice(STONES))
            elif terrain == 'agua':
                for px, py, rx, ry in ponds:
                    if ((x - px) / rx) ** 2 + ((y - py) / ry) ** 2 <= 1:
                        g.set(x, y, rng.choice(WATER))
    # cerca de árvores em volta, com a entrada de 3 sqm no meio da parede de cima
    mid = (x0 + x1) // 2
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            if (x in (x0, x1) or y in (y0, y1)) and not (y == y0 and mid - 1 <= x <= mid + 1):
                g.set(x, y, GRASS if terrain in ('campo', 'floresta') else g.ground[(x, y)] if g.ground[(x, y)] not in WATER else SAND)
                g.add(x, y, rng.choice(TREES))
    return mid



def pick_spawns(g, rng, hunts):
    spawns = []
    for name, (x0, y0, x1, y1) in hunts:
        if name in BOSSES:
            # boss: um só, no centro da hunt (o sqm livre mais perto do meio)
            cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
            spot = min(((x, y) for x in range(x0 + 2, x1 - 1) for y in range(y0 + 2, y1 - 1) if not g.blocked(x, y)),
                       key=lambda p: abs(p[0] - cx) + abs(p[1] - cy))
            spawns.append((spot[0], spot[1], [(name, 0, 0)]))
            continue
        centers = []
        tries = 0
        while len(centers) < SPAWNS_PER_HUNT and tries < 4000:
            tries += 1
            x, y = rng.randint(x0 + 3, x1 - 3), rng.randint(y0 + 4, y1 - 3)
            if g.blocked(x, y) or any(abs(x - cx) + abs(y - cy) < 8 for cx, cy in centers):
                continue
            monsters = []
            for _ in range(rng.randint(*PER_SPAWN)):
                for _ in range(40):
                    dx, dy = rng.randint(-4, 4), rng.randint(-4, 4)
                    px, py = x + dx, y + dy
                    if x0 < px < x1 and y0 < py < y1 and not g.blocked(px, py) \
                            and all(max(abs(dx - m[1]), abs(dy - m[2])) >= 3 for m in monsters):
                        monsters.append((name, dx, dy))
                        break
            if monsters:
                centers.append((x, y))
                spawns.append((x, y, monsters))
    return spawns



def sea_island(g, rng, x0, y0, x1, y1, inner=DIRT):
    """Ilha: mar na borda, areia, e o chão de dentro."""
    for x in range(x0, x1 + 1):
        for y in range(y0, y1 + 1):
            edge = min(x - x0, x1 - x, y - y0, y1 - y)
            if edge < 5:
                g.set(x, y, rng.choice(WATER))
            elif edge < 7:
                g.set(x, y, SAND)
            else:
                g.set(x, y, inner)


def plaza(g, hx, hy, half_w, half_h):
    for x in range(hx - half_w, hx + half_w + 1):
        for y in range(hy - half_h, hy + half_h + 1):
            g.set(x, y, STONE_TILE)
            g.flags[(x, y)] = otbm.TILESTATE_PROTECTIONZONE
    for x, y in [(hx - half_w, hy - half_h), (hx + half_w, hy - half_h), (hx - half_w, hy + half_h), (hx + half_w, hy + half_h)]:
        g.add(x, y, LAMP)


PORTALS = []  # (x, y, texto em cima do portal)


def build(rng):
    g = Grid()
    npcs = []
    PORTALS.clear()

    # Centro: a cidade
    mx0, my0 = MAIN_ORIGIN
    mx1, my1 = mx0 + MAIN_SIZE[0] - 1, my0 + MAIN_SIZE[1] - 1
    # a ilha antiga (100,100 de 120x60) gastava estes sorteios: gasta os mesmos num rascunho para as hunts das outras
    # ilhas saírem iguais, e a ilha da cidade usa um sorteio só dela
    sea_island(Grid(), rng, 100, 100, 219, 159, GRASS)
    sea_island(g, random.Random(1560), mx0, my0, mx1, my1, GRASS)
    hx, hy = MAIN_HUB
    city.paint(g, random.Random(1561), mx0 + 7, my0 + 7, mx1 - 7, my1 - 7)  # ruas, praça e parques (fora da areia)

    hunts = []
    for island in ISLANDS:
        i, x0, y0, x1, y1 = island
        name, region, first, last = GENERATIONS[i]
        sea_island(g, rng, x0, y0, x1, y1)
        gx, gy = hub_of(island)
        plaza(g, gx, gy, 16, 12)
        for x in range(gx - 12, gx - 5):
            g.add(x, gy - 8, COUNTER)
        npcs.append(('Enfermeira Joy', (gx - 9, gy - 9)))
        for x in range(gx + 6, gx + 13):
            g.add(x, gy - 8, COUNTER)
        npcs.append(('Mercador', (gx + 9, gy - 9)))
        g.add(gx, gy + 6, ('tp', (hx, hy + 8)))
        PORTALS.append((gx, gy + 6, MAIN_TOWN[1]))
        grid_x0, grid_y0 = x0 + MARGIN, y0 + MARGIN + HUB_HEIGHT
        for index, (mname, dex, level, types) in enumerate(SPECIES[i]):
            col, row = index % COLS, index // COLS
            cx0 = grid_x0 + col * (CELL + GAP)
            cy0 = grid_y0 + row * (CELL + GAP)
            rect = (cx0, cy0, cx0 + CELL - 1, cy0 + CELL - 1)
            terrain = TERRAIN_BY_TYPE.get(types[0], 'campo')
            if types[0] == 'normal' and len(types) > 1:
                terrain = TERRAIN_BY_TYPE.get(types[1], terrain)
            mid = paint_cell(g, rng, rect, terrain)
            kind = 'boss' if mname in BOSSES else 'hunt'
            g.add(mid + 2, cy0 - 1, ('sign', f'#{dex:03d} {mname}: {kind} (nível {level}).'))
            hunts.append((mname, rect))
    return g, npcs, hunts


def towns():
    out = [otbm.town(MAIN_TOWN[0], MAIN_TOWN[1], MAIN_HUB[0], MAIN_HUB[1], Z)]
    for island in ISLANDS:
        i = island[0]
        gx, gy = hub_of(island)
        out.append(otbm.town(2 + i, f'{GENERATIONS[i][0]} ({GENERATIONS[i][1]})', gx, gy, Z))
    return out


def apply_map(g):
    """O mapa fica só com isto: apaga todos os sqm (todos os andares), as cidades e os waypoints antigos."""
    ident, root = otbm.read(MAP)
    md = root.children[0]
    md.children = [ch for ch in md.children if ch.type != otbm.OTBM_TILE_AREA]
    town_node = next(ch for ch in md.children if ch.type == otbm.OTBM_TOWNS)
    town_node.children = towns()
    for ch in md.children:
        if ch.type == otbm.OTBM_WAYPOINTS:
            ch.children = []

    brushes = rme.load()
    brush_at = {pos: brush_of(ground) for pos, ground in g.ground.items() if brush_of(ground)}
    borders = rme.borderize(brush_at, brushes)
    rng = random.Random(1429)
    areas = {}
    for (x, y), ground in sorted(g.ground.items()):
        brush = brush_at.get((x, y))
        if brush in ('grass', 'sea'):
            ground = brushes[brush].pick(rng)
        key = (x & 0xFF00, y & 0xFF00)
        area = areas.get(key)
        if area is None:
            area = areas[key] = otbm.tile_area(x, y, Z)
        items = list(borders.get((x, y), []))
        for it in g.items.get((x, y), []):
            if isinstance(it, tuple) and it[0] == 'sign':
                text = it[1].encode('utf-8')  # o client desenha UTF-8
                items.append((SIGN, struct.pack('<BH', otbm.ATTR_TEXT, len(text)) + text))
            elif isinstance(it, tuple) and it[0] == 'tp':
                items.append((TELEPORT, otbm.teleport_attrs(it[1][0], it[1][1], Z)))
            else:
                items.append(it)
        area.children.append(otbm.tile(x, y, ground, items, g.flags.get((x, y), 0)))
    index = md.children.index(town_node)
    md.children[index:index] = list(areas.values())
    otbm.write(MAP, ident, root)


def write_spawns(spawns, npcs):
    lines = ['<?xml version="1.0"?>\n<spawns>\n',
             '\t<!-- gerado por tools/mapgen/pokemon_hunts.py: não edite à mão, mude o gerador e rode de novo -->\n']
    for name, (x, y) in npcs:
        lines.append(f'\t<spawn centerx="{x}" centery="{y}" centerz="7" radius="1">\n')
        lines.append(f'\t\t<npc name="{name}" x="0" y="0" z="7" spawntime="60" direction="2" />\n')
        lines.append('\t</spawn>\n')
    for cx, cy, monsters in spawns:
        lines.append(f'\t<spawn centerx="{cx}" centery="{cy}" centerz="7" radius="5">\n')
        for name, dx, dy in monsters:
            respawn = BOSS_RESPAWN if name in BOSSES else RESPAWN
            lines.append(f'\t\t<monster name="{name}" x="{dx}" y="{dy}" z="7" spawntime="{respawn}" />\n')
        lines.append('\t</spawn>\n')
    lines.append('</spawns>\n')
    open(SPAWN, 'w', encoding='latin-1', newline='').write(''.join(lines))


def write_portals():
    """Destino de cada portal, escrito em cima dele no client (modules/game_minimap, via minimap_radar.lua)."""
    lines = ['-- Portais do mapa e o texto que aparece em cima de cada um no client. GERADO por',
             '-- tools/mapgen/pokemon_hunts.py: não edite à mão.', '', 'MAP_PORTALS = {']
    for x, y, text in PORTALS:
        escaped = text.replace('\n', '\\n')  # o texto pode ter duas linhas
        lines.append(f'\t{{ x = {x}, y = {y}, z = {Z}, text = "{escaped}" }},')
    lines.append('}')
    path = os.path.join(SERVER, 'data', 'scripts', 'lib', 'map_portals.lua')
    open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')


def write_houses():
    """Sem casas: o mapa só tem as ilhas das hunts."""
    open(HOUSES, 'w', encoding='latin-1', newline='').write('<?xml version="1.0"?>\n<houses>\n</houses>\n')


def main():
    rng = random.Random(1330)
    g, npcs, hunts = build(rng)
    spawns = pick_spawns(g, rng, hunts)
    apply_map(g)
    instances.main()  # os modelos das instâncias (o apply_map apagou todos os sqm)
    laboratorio.main()  # o laboratório inicial dos personagens novos
    write_spawns(spawns, npcs)
    fix_spawns.fix()  # move os que caíram em borda de água ou árvore colocada depois (rme.py)
    write_houses()
    write_portals()
    vitrine.main()  # a sala com os sets expostos (depois do write_portals: acrescenta o texto dos teleportes dela)
    pokecenter.main()  # o Centro Pokémon moderno na praça do Centro
    pokemart.main()  # o PokéMart ao lado do Centro
    minimap.build()  # minimapa do client com o mapa novo
    total = sum(len(m) for _, _, m in spawns)
    print(f'{len(hunts)} hunts em {len(ISLANDS)} gerações, {len(spawns)} spawns, {total} Pokemon; '
          f'templo do {MAIN_TOWN[1]} (cidade {MAIN_TOWN[0]}) {MAIN_HUB}')
    for island in ISLANDS:
        i, x0, y0, x1, y1 = island
        print(f'  cidade {2 + i} {GENERATIONS[i][0]} ({GENERATIONS[i][1]}): {len(SPECIES[i])} hunts, '
              f'x {x0}-{x1}, y {y0}-{y1}, centro {hub_of(island)}')


if __name__ == '__main__':
    main()
