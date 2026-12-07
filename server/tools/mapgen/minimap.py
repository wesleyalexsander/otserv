"""Gera o minimapa completo do client (client/data/minimap.otmm) a partir do forgotten.otbm: o mapa todo já aparece
aberto no minimapa, em todos os andares.

Formato OTMM do OTCv8 (src/client/minimap.cpp): cabeçalho, depois blocos de 64x64 sqm comprimidos com zlib, cada sqm
com 3 bytes (flags, cor, velocidade do chão / 10). A cor de cada sqm é a última cor de minimapa entre o chão, as bordas
e os itens de baixo/cima (Tile::getMinimapColorByte); as flags dizem se dá para andar (NotWalkable) e se o caminho
automático passa (NotPathable). Os atributos vêm do Tibia.dat do client (ids de client pelo items.otb do servidor).

Uso (na pasta server/):  python tools/mapgen/minimap.py
Os geradores de mapa (pokemon_region.py, pokemon_hunts.py) chamam isto no fim.
"""
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(__file__))
import otbm  # noqa: E402

SERVER = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
CLIENT = os.path.abspath(os.path.join(SERVER, '..', 'client'))
MAP = os.path.join(SERVER, 'data', 'world', 'forgotten.otbm')
OTB = os.path.join(SERVER, 'data', 'items', 'items.otb')
DAT = os.path.join(CLIENT, 'data', 'things', '1098', 'Tibia.dat')
OUT = os.path.join(CLIENT, 'data', 'minimap.otmm')

BLOCK = 64
SIGNATURE = 0x4D4D544F
WAS_SEEN, NOT_PATHABLE, NOT_WALKABLE = 1, 2, 4

# atributos do .dat 10.98 (número no arquivo; a partir de 16 o arquivo é o enum do client + 1)
GROUND, BORDER, BOTTOM, TOP = 0, 1, 2, 3
NOT_WALKABLE_ATTR, NOT_PATHABLE_ATTR = 12, 16
MINIMAP_ATTR = 29
PAYLOAD = {0: 2, 8: 2, 9: 2, 22: 4, 25: 4, 26: 2, 29: 2, 30: 2, 33: 2, 35: 2}


def read_dat():
    """{id de client: (velocidade do chão ou None, é chão/borda/baixo/cima, cor, não anda, não passa)}"""
    data = open(DAT, 'rb').read()
    p = 4
    nitems = struct.unpack_from('<H', data, p)[0]
    p += 8
    things = {}
    for cid in range(100, nitems + 1):
        speed = None
        stack = False
        color = 0
        not_walk = not_path = False
        while True:
            a = data[p]
            p += 1
            if a == 0xFF:
                break
            if a == GROUND:
                speed = struct.unpack_from('<H', data, p)[0]
                stack = True
            elif a in (BORDER, BOTTOM, TOP):
                stack = True
            elif a == NOT_WALKABLE_ATTR:
                not_walk = True
            elif a == NOT_PATHABLE_ATTR:
                not_path = True
            elif a == MINIMAP_ATTR:
                color = struct.unpack_from('<H', data, p)[0]
            if a == 34:  # mercado
                p += 6
                n = struct.unpack_from('<H', data, p)[0]
                p += 2 + n + 4
            elif a in PAYLOAD:
                p += PAYLOAD[a]
        w, h = data[p], data[p + 1]
        p += 2
        if w > 1 or h > 1:
            p += 1
        layers, px, py, pz, phases = data[p:p + 5]
        p += 5
        if phases > 1:
            p += 1 + 4 + 1 + 8 * phases
        p += 4 * w * h * layers * px * py * pz * phases
        things[cid] = (speed, stack, color & 0xFF, not_walk, not_path)
    return things


def read_otb():
    ident, root = otbm.read(OTB)
    server_to_client = {}
    for node in root.children:
        d = node.data
        p = 4
        sid = cid = None
        while p + 3 <= len(d):
            t = d[p]
            ln = struct.unpack_from('<H', d, p + 1)[0]
            v = d[p + 3:p + 3 + ln]
            p += 3 + ln
            if t == 0x10:
                sid = struct.unpack_from('<H', v, 0)[0]
            elif t == 0x11:
                cid = struct.unpack_from('<H', v, 0)[0]
        if sid:
            server_to_client[sid] = cid
    return server_to_client


def tile_items(t):
    data = t.data[2:] if t.type == otbm.OTBM_TILE else t.data[6:]
    ids, p = [], 0
    while p < len(data):
        if data[p] == otbm.ATTR_ITEM:
            ids.append(struct.unpack_from('<H', data, p + 1)[0])
            p += 3
        elif data[p] == otbm.ATTR_TILE_FLAGS:
            p += 5
        else:
            break
    for c in t.children:
        if c.type == otbm.OTBM_ITEM:
            ids.append(struct.unpack_from('<H', c.data, 0)[0])
    return ids


def build():
    things = read_dat()
    s2c = read_otb()
    ident, root = otbm.read(MAP)
    blocks = {}  # (bx, by, z) -> bytearray
    for area in root.children[0].children:
        if area.type != otbm.OTBM_TILE_AREA:
            continue
        ax, ay, z = struct.unpack_from('<HHB', area.data, 0)
        for t in area.children:
            if t.type not in (otbm.OTBM_TILE, otbm.OTBM_HOUSETILE):
                continue
            x, y = ax + t.data[0], ay + t.data[1]
            color = 255
            speed = 0
            flags = WAS_SEEN
            ground_seen = False
            for sid in tile_items(t):
                info = things.get(s2c.get(sid))
                if not info:
                    continue
                g_speed, stack, c, not_walk, not_path = info
                if g_speed is not None:
                    speed = g_speed
                    ground_seen = True
                if stack and c:
                    color = c
                if not_walk:
                    flags |= NOT_WALKABLE
                if not_path:
                    flags |= NOT_PATHABLE
            if not ground_seen:
                flags |= NOT_WALKABLE
            key = (x // BLOCK, y // BLOCK, z)
            block = blocks.get(key)
            if block is None:
                block = blocks[key] = bytearray(b'\x00\xff\x0a' * (BLOCK * BLOCK))
            i = ((y % BLOCK) * BLOCK + (x % BLOCK)) * 3
            block[i:i + 3] = bytes((flags, color, min(255, -(-speed // 10)) if speed else 10))
    out = bytearray()
    out += struct.pack('<IHHI', SIGNATURE, 0, 1, 0)
    desc = b'OTMM 1.0'
    out += struct.pack('<H', len(desc)) + desc
    struct.pack_into('<H', out, 4, len(out))
    for (bx, by, z) in sorted(blocks, key=lambda k: (k[2], k[1], k[0])):
        packed = zlib.compress(bytes(blocks[(bx, by, z)]), 3)
        out += struct.pack('<HHBH', bx * BLOCK, by * BLOCK, z, len(packed)) + packed
    out += struct.pack('<HHB', 0xFFFF, 0xFFFF, 0xFF)
    open(OUT, 'wb').write(bytes(out))
    print(f'minimapa: {len(blocks)} blocos de {BLOCK}x{BLOCK} em {os.path.relpath(OUT, os.path.dirname(SERVER))}')


if __name__ == '__main__':
    build()
