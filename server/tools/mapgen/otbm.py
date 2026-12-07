"""Leitura e escrita do formato OTBM (mapa do TFS) preservando tudo o que não é mexido.

O arquivo é uma árvore de nós: 0xFE <tipo> <dados> <filhos...> 0xFF, com 0xFD escapando bytes 0xFD/0xFE/0xFF dentro
dos dados. Cada nó guarda os dados já sem escape (bytearray) e os filhos; write() refaz o arquivo byte a byte.
"""
import struct

NODE_START, NODE_END, ESC = 0xFE, 0xFF, 0xFD

# tipos de nó
OTBM_ROOTV1 = 1
OTBM_MAP_DATA = 2
OTBM_TILE_AREA = 4
OTBM_TILE = 5
OTBM_ITEM = 6
OTBM_TOWNS = 12
OTBM_TOWN = 13
OTBM_HOUSETILE = 14
OTBM_WAYPOINTS = 15

# atributos
ATTR_DESCRIPTION = 1
ATTR_TILE_FLAGS = 3
ATTR_ACTION_ID = 4
ATTR_UNIQUE_ID = 5
ATTR_TEXT = 6
ATTR_TELE_DEST = 8
ATTR_ITEM = 9
ATTR_HOUSEDOORID = 14
ATTR_COUNT = 15
ATTR_EXT_SPAWN_FILE = 11
ATTR_EXT_HOUSE_FILE = 13

TILESTATE_PROTECTIONZONE = 1
TILESTATE_NOPVP = 4
TILESTATE_NOLOGOUT = 8


class Node:
    __slots__ = ('type', 'data', 'children')

    def __init__(self, type_, data=b'', children=None):
        self.type = type_
        self.data = bytearray(data)
        self.children = children if children is not None else []


def read(path):
    raw = open(path, 'rb').read()
    ident = raw[:4]
    pos = 4
    stack = []
    root = None
    n = len(raw)
    while pos < n:
        b = raw[pos]
        if b == NODE_START:
            node = Node(raw[pos + 1])
            if stack:
                stack[-1].children.append(node)
            else:
                root = node
            stack.append(node)
            pos += 2
        elif b == NODE_END:
            stack.pop()
            pos += 1
        elif b == ESC:
            stack[-1].data.append(raw[pos + 1])
            pos += 2
        else:
            stack[-1].data.append(b)
            pos += 1
    return ident, root


def _escape(data, out):
    for b in data:
        if b in (NODE_START, NODE_END, ESC):
            out.append(ESC)
        out.append(b)


def write(path, ident, root):
    out = bytearray(ident)
    # iterativo: (nó, fase)
    stack = [(root, 0)]
    while stack:
        node, phase = stack.pop()
        if phase == 0:
            out.append(NODE_START)
            out.append(node.type)
            _escape(node.data, out)
            stack.append((node, 1))
            for child in reversed(node.children):
                stack.append((child, 0))
        else:
            out.append(NODE_END)
    open(path, 'wb').write(bytes(out))


# ------------------------------------------------------------------ montagem de nós novos

def tile_area(x, y, z):
    return Node(OTBM_TILE_AREA, struct.pack('<HHB', x & 0xFF00, y & 0xFF00, z))


def tile(x, y, ground=None, items=(), flags=0):
    """Tile com o chão inline (ATTR_ITEM) e os outros itens como nós filhos. items: id ou (id, bytes de atributos)."""
    data = bytearray(struct.pack('<BB', x & 0xFF, y & 0xFF))
    if flags:
        data += struct.pack('<BI', ATTR_TILE_FLAGS, flags)
    children = []
    if ground:
        children.append(item(ground))
    for it in items:
        if isinstance(it, tuple):
            children.append(item(it[0], it[1]))
        else:
            children.append(item(it))
    return Node(OTBM_TILE, data, children)


def item(item_id, attrs=b''):
    return Node(OTBM_ITEM, struct.pack('<H', item_id) + attrs)


def teleport_attrs(x, y, z):
    return struct.pack('<BHHB', ATTR_TELE_DEST, x, y, z)


def town(town_id, name, x, y, z):
    encoded = name.encode('utf-8')  # o client desenha UTF-8
    return Node(OTBM_TOWN, struct.pack('<I', town_id) + struct.pack('<H', len(encoded)) + encoded + struct.pack('<HHB', x, y, z))
