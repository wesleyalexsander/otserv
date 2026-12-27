"""Vitrine dos sets: sala fechada de mármore com os sets de equipamento expostos no chão, cada um montado como os slots do
inventário (colar, capacete e mochila em cima; arma, armadura e escudo; calça e anel; botas embaixo; os slots que o set
não tem ficam vazios) e uma coluna vazia entre um set e outro.

Os itens vêm do client/tools/pokesprites/items.json (server id de cada peça, gravado pelo import_items.py), em grupos de
9 na ordem das peças do make_set_sprites.py. Cada item exposto ganha o action id VITRINE_ACTION_ID, e o
default_onMoveItem.lua não deixa mexer neles nem guardar nada dentro da mochila exposta. Toda a sala é zona de proteção.

Na praça do Centro fica o teleporte de entrada (com "Vitrine" escrito em cima); dentro da sala, o de saída leva de volta
para a praça, logo abaixo do de entrada.

Mexe só nos sqm da faixa VITRINE_AREA e no sqm do teleporte de entrada do forgotten.otbm (o resto do mapa fica igual) e
acrescenta os textos dos dois teleportes no fim de data/scripts/lib/map_portals.lua. O pokemon_hunts.py chama este
script depois de escrever o map_portals.lua, então a sala sobrevive quando o mapa é gerado de novo.

Uso (na pasta server/, com o servidor desligado):  python tools/mapgen/vitrine.py
"""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402
from common import MAP, SERVER, TELEPORT, Grid  # noqa: E402
import laboratorio  # noqa: E402  (mesmo piso, paredes e troca de sqm no mapa)

ITEMS_JSON = os.path.join(SERVER, '..', 'client', 'tools', 'pokesprites', 'items.json')
VITRINE_ACTION_ID = 47950  # o mesmo do data/scripts/eventcallbacks/player/default_onMoveItem.lua

Z = laboratorio.Z
VITRINE_AREA = (450, 1395, 475, 1420)  # x0, y0, x1, y1: tudo aqui dentro é apagado e refeito
ORIGIN = (452, 1400)  # canto de cima à esquerda da sala (parede)
WIDTH, HEIGHT = 17, 12  # com as paredes: miolo de 15 x 10
SETS_AT = (5, 3)  # sqm (dentro da sala) da coluna da esquerda, linha de cima, do primeiro set
SET_ORDER = ['mimic', 'shiny_mimic']  # da esquerda para a direita
ENTRY = (8, 9)  # onde chega quem entra na sala (embaixo, no meio, logo acima do teleporte de saída)
EXIT = (8, 10)  # teleporte de saída, na linha de baixo
CENTRO_PORTAL = (160, 126)  # teleporte de entrada na praça do Centro: 4 sqm acima do templo, na linha da placa
CENTRO_BACK = (160, 128)  # onde chega quem sai da sala (logo abaixo do teleporte de entrada)
PORTALS_LUA = os.path.join(SERVER, 'data', 'scripts', 'lib', 'map_portals.lua')
PORTALS_MARK = '\t-- vitrine (tools/mapgen/vitrine.py)\n'

# posição (coluna, linha) de cada peça do set, como nos slots do inventário
LAYOUT = {
    'amulet': (0, 0), 'helmet': (1, 0), 'backpack': (2, 0),
    'sword': (0, 1), 'armor': (1, 1), 'shield': (2, 1),
    'legs': (1, 2), 'ring': (2, 2),
    'boots': (1, 3),
}
WALL_POLE = 1113  # poste da parede de mármore: no canto de cima à esquerda (o "L" do laboratório sobrava para fora da sala)


def set_pieces():
    """{set: {peça: server id}} a partir do items.json."""
    sets = {}
    for entry in json.load(open(ITEMS_JSON, encoding='utf-8')):
        name = os.path.splitext(os.path.basename(entry['png']))[0]  # ex.: charizard_helmet, shiny_mimic_sword
        poke, piece = name.rsplit('_', 1)
        sets.setdefault(poke, {})[piece] = entry['serverId']
    return sets


def build(g):
    ox, oy = ORIGIN
    x1, y1 = WIDTH - 1, HEIGHT - 1
    for x in range(WIDTH):
        for y in range(HEIGHT):
            outer = x == x1 or y == y1  # a parede da direita e a de baixo ficam sem piso (como no laboratório)
            g.ground[(ox + x, oy + y)] = None if outer else laboratorio.MARBLE
            g.flags[(ox + x, oy + y)] = otbm.TILESTATE_PROTECTIONZONE
    g.add(ox, oy, WALL_POLE)
    for x in range(1, x1 + 1):
        g.add(ox + x, oy, laboratorio.WALL_H)
    for x in range(1, x1):
        g.add(ox + x, oy + y1, laboratorio.WALL_H)
    for y in range(1, y1 + 1):
        g.add(ox, oy + y, laboratorio.WALL_V)
    for y in range(1, y1):
        g.add(ox + x1, oy + y, laboratorio.WALL_V)
    g.add(ox + x1, oy + y1, laboratorio.WALL_CORNER)
    g.add(ox + EXIT[0], oy + EXIT[1], (TELEPORT, otbm.teleport_attrs(CENTRO_BACK[0], CENTRO_BACK[1], Z)))

    locked = struct.pack('<BH', otbm.ATTR_ACTION_ID, VITRINE_ACTION_ID)
    sets = set_pieces()
    sx, sy = SETS_AT
    for index, poke in enumerate(SET_ORDER):
        for piece, (col, row) in LAYOUT.items():
            if piece not in sets[poke]:  # sets de 5 peças (Mimic) deixam os slots que não têm vazios
                continue
            g.add(ox + sx + index * 4 + col, oy + sy + row, (sets[poke][piece], locked))


def place_entrance():
    """Põe o teleporte de entrada no sqm da praça do Centro (troca o que já houver lá, mantendo o chão)."""
    ident, root = otbm.read(MAP)
    md = root.children[0]
    x, y = CENTRO_PORTAL
    for area in md.children:
        if area.type != otbm.OTBM_TILE_AREA:
            continue
        bx, by, z = struct.unpack('<HHB', area.data[:5])
        if z != Z or (bx, by) != (x & 0xFF00, y & 0xFF00):
            continue
        for tile in area.children:
            if tile.type == otbm.OTBM_TILE and (bx + tile.data[0], by + tile.data[1]) == (x, y):
                tile.children = [c for c in tile.children if struct.unpack_from('<H', c.data)[0] != TELEPORT]
                ex, ey = ORIGIN[0] + ENTRY[0], ORIGIN[1] + ENTRY[1]
                tile.children.append(otbm.item(TELEPORT, otbm.teleport_attrs(ex, ey, Z)))
                otbm.write(MAP, ident, root)
                return
    sys.exit(f'não achei o sqm {x}, {y}, {Z} na praça do Centro para o teleporte de entrada')


def write_portal_texts():
    """Texto em cima dos dois teleportes, no fim do MAP_PORTALS (troca o bloco da vitrine se já existir)."""
    text = open(PORTALS_LUA, encoding='utf-8').read()
    if PORTALS_MARK in text:
        text = text[:text.index(PORTALS_MARK)] + '}\n'
    ex, ey = ORIGIN[0] + EXIT[0], ORIGIN[1] + EXIT[1]
    block = PORTALS_MARK + (f'\t{{ x = {CENTRO_PORTAL[0]}, y = {CENTRO_PORTAL[1]}, z = {Z}, text = "Vitrine" }},\n'
                            f'\t{{ x = {ex}, y = {ey}, z = {Z}, text = "Centro" }},\n')
    end = text.rindex('}')
    open(PORTALS_LUA, 'w', encoding='utf-8', newline='\n').write(text[:end] + block + text[end:])


def main():
    g = Grid()
    build(g)
    laboratorio.apply_map(g, VITRINE_AREA)
    place_entrance()
    write_portal_texts()
    ex, ey = ORIGIN[0] + ENTRY[0], ORIGIN[1] + ENTRY[1]
    print(f'vitrine dos sets em {ORIGIN} ({WIDTH}x{HEIGHT}), entrada em {ex}, {ey}, {Z}')


if __name__ == '__main__':
    main()
