"""Laboratório inicial: sala fechada (ninguém chega andando) onde todo personagem novo começa. Lá ele fala com o
Professor Burst Unlimited para escolher um dos iniciais de Kanto; ao lado dele fica um Moltres parado, voando. Depois
de escolher, o NPC leva o jogador para o Centro (data/scripts/creaturescripts/starter_lab.lua).

Sala com piso e parede de mármore (peças do walls.xml do RME 1098): o professor no fundo, três pedestais de cristal
(verde, vermelho e azul, os três iniciais) na frente dele, estantes, globo, telescópio, máquinas de destilação, uma
máquina misteriosa, plantas e um tapete azul da entrada até os pedestais. Toda a sala é zona de proteção.

Mexe só nos sqm da faixa LAB_AREA do forgotten.otbm (o resto do mapa fica igual) e escreve as posições em
data/scripts/lib/starter_lab_positions.lua. O pokemon_hunts.py chama este script no fim, então a sala sobrevive quando o
mapa é gerado de novo.

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/laboratorio.py
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
from common import MAP, SERVER, Grid  # noqa: E402

Z = 7
LAB_AREA = (415, 1395, 445, 1420)  # x0, y0, x1, y1: tudo aqui dentro é apagado e refeito
ORIGIN = (420, 1400)  # canto de cima à esquerda da sala (parede)
WIDTH, HEIGHT = 13, 11  # com as paredes: miolo de 11 x 9

MARBLE = 406  # white marble floor
# marble wall (RME walls.xml): horizontal nas linhas de cima e de baixo, vertical nas colunas e a peça de canto (o "L")
# em cima à esquerda e em baixo à direita (com o poste do RME o canto de baixo ficava aberto)
WALL_H, WALL_V, WALL_CORNER = 1112, 1111, 1115

PROFESSOR = (6, 3)  # Burst Unlimited, no fundo da sala
MOLTRES = (7, 2)  # 1 sqm à direita e 1 acima do professor
SPAWN = (6, 8)  # onde o personagem novo aparece (em cima do tapete)

# móveis (x, y, item), todos com sprite conferida no Tibia.dat do client
BOOKCASE_SOUTH = 1719  # estante encostada na parede de cima
BOOKCASE_EAST = 1722  # estante encostada na parede da esquerda
PEDESTALS = [(4, 4, 9979), (6, 4, 9976), (8, 4, 9977)]  # cristal verde, vermelho e azul: os três iniciais
# o inicial em cima de cada pedestal (NPC só de decoração, criado em creaturescripts/starter_lab.lua)
STARTERS_ON_PEDESTALS = [("Bulbasaur", 4, 4), ("Charmander", 6, 4), ("Squirtle", 8, 4)]
FURNITURE = [
    (1, 1, BOOKCASE_SOUTH), (2, 1, BOOKCASE_SOUTH), (3, 1, BOOKCASE_SOUTH),
    (9, 1, BOOKCASE_SOUTH), (10, 1, BOOKCASE_SOUTH), (11, 1, BOOKCASE_SOUTH),
    (4, 1, 2098),  # globo
    (8, 1, 2581),  # telescópio
    (1, 3, BOOKCASE_EAST), (1, 4, BOOKCASE_EAST), (1, 5, BOOKCASE_EAST),
    (11, 4, 5470), (11, 6, 5514),  # máquinas de destilação na parede da direita
    (10, 9, 7911),  # máquina misteriosa no canto
    (1, 9, 4015), (1, 7, 2106),  # plantas
]
# tapete azul da entrada até os pedestais (peças do conjunto 5569-5577: cantos, bordas e miolo)
CARPET = (5, 5, 7, 9)  # x0, y0, x1, y1: da frente dos pedestais até a parede de baixo
CARPET_PIECES = {
    ('top', 'left'): 5569, ('top', 'mid'): 5570, ('top', 'right'): 5571,
    ('mid', 'left'): 5572, ('mid', 'mid'): 5573, ('mid', 'right'): 5574,
    ('bottom', 'left'): 5575, ('bottom', 'mid'): 5576, ('bottom', 'right'): 5577,
}


def build(g):
    ox, oy = ORIGIN
    x1, y1 = WIDTH - 1, HEIGHT - 1
    for x in range(WIDTH):
        for y in range(HEIGHT):
            # a parede deste pacote de sprites fica na borda de cima/esquerda do sqm: na linha de baixo e na coluna da
            # direita o sqm da parede fica sem piso, senão o piso aparece do lado de fora dela
            outer = x == x1 or y == y1
            g.ground[(ox + x, oy + y)] = None if outer else MARBLE
            g.flags[(ox + x, oy + y)] = otbm.TILESTATE_PROTECTIONZONE
    # paredes
    g.add(ox, oy, WALL_CORNER)
    for x in range(1, x1 + 1):
        g.add(ox + x, oy, WALL_H)
    for x in range(1, x1):
        g.add(ox + x, oy + y1, WALL_H)
    for y in range(1, y1 + 1):
        g.add(ox, oy + y, WALL_V)
    for y in range(1, y1):
        g.add(ox + x1, oy + y, WALL_V)
    g.add(ox + x1, oy + y1, WALL_CORNER)
    # tapete (embaixo dos outros itens)
    cx0, cy0, cx1, cy1 = CARPET
    for x in range(cx0, cx1 + 1):
        for y in range(cy0, cy1 + 1):
            row = 'top' if y == cy0 else ('bottom' if y == cy1 else 'mid')
            col = 'left' if x == cx0 else ('right' if x == cx1 else 'mid')
            g.add(ox + x, oy + y, CARPET_PIECES[(row, col)])
    for x, y, item in PEDESTALS + FURNITURE:
        g.add(ox + x, oy + y, item)


def apply_map(g, area=LAB_AREA):
    """Troca só os sqm da faixa `area` (a do laboratório, ou a da vitrine.py) no forgotten.otbm."""
    ident, root = otbm.read(MAP)
    md = root.children[0]
    x0, y0, x1, y1 = area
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


def write_lua():
    ox, oy = ORIGIN

    def pos(p):
        return f'{{ x = {ox + p[0]}, y = {oy + p[1]}, z = {Z} }}'

    lines = [
        '-- Posições do laboratório inicial no mapa. GERADO por tools/mapgen/laboratorio.py: não edite à mão.',
        '',
        'STARTER_LAB_POSITIONS = {',
        f'\tspawn = {pos(SPAWN)},',
        f'\tprofessor = {pos(PROFESSOR)},',
        f'\tmoltres = {pos(MOLTRES)},',
        '\tpedestals = {',
    ] + [f'\t\t{{ name = "{name}", position = {pos((x, y))} }},' for name, x, y in STARTERS_ON_PEDESTALS] + [
        '\t},',
        '}',
    ]
    path = os.path.join(SERVER, 'data', 'scripts', 'lib', 'starter_lab_positions.lua')
    open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')


def main():
    g = Grid()
    build(g)
    apply_map(g)
    write_lua()
    print(f'laboratório inicial em {ORIGIN} ({WIDTH}x{HEIGHT})')


if __name__ == '__main__':
    main()
