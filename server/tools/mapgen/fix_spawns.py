"""Confere os spawns de monstros contra o mapa final e move os que caíram em sqm bloqueado.

O pokemon_hunts.py escolhe os spawns antes das bordas automáticas (rme.py): um sqm de areia na beira da água ganha
depois a borda "shallow water" (4644-4663), que bloqueia, e o pincel de floresta espalha árvores. O TFS então tenta os
vizinhos e, quando todos estão bloqueados, não cria o monstro ("Couldn't spawn monster"). Aqui cada monstro em sqm
bloqueado (item com blocksolid no items.otb, sem chão ou em zona de proteção) vai para o sqm livre mais perto dele,
dentro do raio do spawn, sem repetir sqm no mesmo spawn. Não usa sorteio: rodar de novo não muda nada.

Roda no fim do pokemon_hunts.py e também sozinho (na pasta server/):  python tools/mapgen/fix_spawns.py
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402

OTB = os.path.join('data', 'items', 'items.otb')
MAP = os.path.join('data', 'world', 'forgotten.otbm')
SPAWNS = os.path.join('data', 'world', 'forgotten-spawn.xml')
OTB_FLAG_BLOCK_SOLID = 1
OTB_ATTR_SERVER_ID = 0x10


def blocking_items():
    _, root = otbm.read(OTB)
    out = set()
    for node in root.children:
        d = node.data
        flags = struct.unpack_from('<I', d, 0)[0]
        p, server_id = 4, None
        while p < len(d):
            attr, size = d[p], struct.unpack_from('<H', d, p + 1)[0]
            p += 3
            if attr == OTB_ATTR_SERVER_ID:
                server_id = struct.unpack_from('<H', d, p)[0]
            p += size
        if server_id and flags & OTB_FLAG_BLOCK_SOLID:
            out.add(server_id)
    return out


def map_tiles():
    """(x, y, z) -> (ids dos itens do sqm, flags do sqm)"""
    _, root = otbm.read(MAP)
    out = {}
    for area in root.children[0].children:
        if area.type != otbm.OTBM_TILE_AREA:
            continue
        bx, by, bz = struct.unpack_from('<HHB', area.data, 0)
        for tile in area.children:
            if tile.type not in (otbm.OTBM_TILE, otbm.OTBM_HOUSETILE):
                continue
            d = tile.data[2:]
            p = 4 if tile.type == otbm.OTBM_HOUSETILE else 0
            ids, flags = [], 0
            while p < len(d):
                attr = d[p]
                p += 1
                if attr == otbm.ATTR_TILE_FLAGS:
                    flags = struct.unpack_from('<I', d, p)[0]
                    p += 4
                elif attr == otbm.ATTR_ITEM:
                    ids.append(struct.unpack_from('<H', d, p)[0])
                    p += 2
                else:
                    break
            ids += [struct.unpack_from('<H', c.data, 0)[0] for c in tile.children if c.type == otbm.OTBM_ITEM]
            out[(bx + tile.data[0], by + tile.data[1], bz)] = (ids, flags)
    return out


def fix():
    blocking = blocking_items()
    tiles = map_tiles()

    def free(x, y, z):
        tile = tiles.get((x, y, z))
        if tile is None:
            return False
        ids, flags = tile
        return not flags & otbm.TILESTATE_PROTECTIONZONE and not any(i in blocking for i in ids)

    # o arquivo tem nomes com acento em latin-1: lê e grava byte a byte
    text = open(SPAWNS, 'rb').read().decode('latin-1')
    moved, lost = 0, []

    def fix_spawn(m):
        nonlocal moved
        cx, cy, radius = int(m.group(1)), int(m.group(2)), int(m.group(4))
        body = m.group(5)
        used = {(int(x), int(y)) for x, y in re.findall(r'<monster [^>]*x="(-?\d+)" y="(-?\d+)"', body)}

        def fix_monster(mm):
            nonlocal moved
            dx, dy, z = int(mm.group(2)), int(mm.group(3)), int(mm.group(4))
            if free(cx + dx, cy + dy, z):
                return mm.group(0)
            options = [(nx, ny) for nx in range(-radius, radius + 1) for ny in range(-radius, radius + 1)
                       if (nx, ny) not in used and free(cx + nx, cy + ny, z)]
            if not options:
                lost.append((mm.group(1), cx + dx, cy + dy, z))
                return mm.group(0)
            nx, ny = min(options, key=lambda o: (max(abs(o[0] - dx), abs(o[1] - dy)), abs(o[0] - dx) + abs(o[1] - dy), o))
            used.discard((dx, dy))
            used.add((nx, ny))
            moved += 1
            return mm.group(0).replace('x="%d" y="%d"' % (dx, dy), 'x="%d" y="%d"' % (nx, ny), 1)

        new_body = re.sub(r'<monster name="([^"]+)" x="(-?\d+)" y="(-?\d+)" z="(\d+)"', fix_monster, body)
        return m.group(0).replace(body, new_body, 1)

    text = re.sub(r'<spawn centerx="(\d+)" centery="(\d+)" centerz="(\d+)" radius="(\d+)">(.*?)</spawn>', fix_spawn,
                  text, flags=re.S)
    open(SPAWNS, 'wb').write(text.encode('latin-1'))
    print(f'spawns: {moved} monstros movidos para um sqm livre')
    for name, x, y, z in lost:
        print(f'  sem sqm livre no raio do spawn: {name} em {x}, {y}, {z}')
    return moved, lost


if __name__ == '__main__':
    fix()
