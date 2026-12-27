"""Leitura dos itens do .dat/.spr 10.98 deste client (atributos, tamanho, sprites) e do items.otb do servidor.

Usado pelo build_tiles.py (paredes, piso e móveis desenhados por nós) e para inspecionar itens existentes:
  python tools/pokesprites/things.py 1111 1112 406      -> atributos dos itens (ids do SERVIDOR) e PNG em _things/
"""
import os
import struct
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from import_outfits import PAY_FILE_1098, Reader  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SERVER = os.path.abspath(os.path.join(ROOT, '..', 'server'))
sys.path.insert(0, os.path.join(SERVER, 'tools', 'mapgen'))
import otbm  # noqa: E402

THINGS = os.path.join(ROOT, 'data', 'things', '1098')
OTB = os.path.join(SERVER, 'data', 'items', 'items.otb')

ATTR_NAMES = {
    0: 'ground', 1: 'groundBorder', 2: 'onBottom', 3: 'onTop', 4: 'container', 5: 'stackable', 6: 'forceUse',
    7: 'multiUse', 8: 'writable', 9: 'writableOnce', 10: 'fluid', 11: 'splash', 12: 'notWalkable', 13: 'notMoveable',
    14: 'blockProjectile', 15: 'notPathable', 16: 'noMoveAnimation', 17: 'pickupable', 18: 'hangable',
    19: 'hookSouth', 20: 'hookEast', 21: 'rotateable', 22: 'light', 23: 'dontHide', 24: 'translucent',
    25: 'displacement', 26: 'elevation', 27: 'lyingCorpse', 28: 'animateAlways', 29: 'minimap', 30: 'lensHelp',
    31: 'fullGround', 32: 'look', 33: 'cloth', 34: 'market', 35: 'defaultAction', 36: 'wrappable',
    37: 'unwrappable', 38: 'topEffect', 39: 'usable',
}


def read_attrs(r):
    attrs = []
    while True:
        a = r.u8()
        if a == 0xFF:
            return attrs
        start = r.p
        if a == 34:
            r.skip(6); n = r.u16(); r.skip(n + 4)
        elif a in PAY_FILE_1098:
            r.skip(PAY_FILE_1098[a])
        attrs.append((a, r.d[start:r.p]))


def read_frames(r):
    w, h = r.u8(), r.u8()
    exact = r.u8() if w > 1 or h > 1 else 32
    layers, px, py, pz, phases = r.u8(), r.u8(), r.u8(), r.u8(), r.u8()
    anim = None
    if phases > 1:
        start = r.p
        r.skip(1 + 4 + 1 + 8 * phases)
        anim = r.d[start:r.p]
    n = w * h * layers * px * py * pz * phases
    sprites = list(struct.unpack_from('<%dI' % n, r.d, r.p))
    r.skip(4 * n)
    return dict(w=w, h=h, exact=exact, layers=layers, px=px, py=py, pz=pz, phases=phases, anim=anim, sprites=sprites)


def load_items(dat_path=None):
    data = open(dat_path or os.path.join(THINGS, 'Tibia.dat'), 'rb').read()
    r = Reader(data)
    r.u32()
    nitems = r.u16()
    r.u16(); r.u16(); r.u16()
    items = {}
    for cid in range(100, nitems + 1):
        start = r.p
        attrs = read_attrs(r)
        f = read_frames(r)
        f['attrs'] = attrs
        f['raw'] = data[start:r.p]
        items[cid] = f
    return items


def server_to_client():
    _, root = otbm.read(OTB)
    out = {}
    for node in root.children:
        d = node.data
        sid = cid = None
        i = 4
        while i + 3 <= len(d):
            attr = d[i]
            size = struct.unpack_from('<H', d, i + 1)[0]
            if attr == 0x10:
                sid = struct.unpack_from('<H', d, i + 3)[0]
            elif attr == 0x11:
                cid = struct.unpack_from('<H', d, i + 3)[0]
            i += 3 + size
        if sid:
            out[sid] = cid
    return out


class Sprites:
    def __init__(self, path=None):
        self.f = open(path or os.path.join(THINGS, 'Tibia.spr'), 'rb')
        self.f.seek(4)
        self.count = struct.unpack('<I', self.f.read(4))[0]

    def image(self, sid):
        img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        if sid == 0:
            return img
        self.f.seek(8 + (sid - 1) * 4)
        off = struct.unpack('<I', self.f.read(4))[0]
        if not off:
            return img
        self.f.seek(off + 3)
        size = struct.unpack('<H', self.f.read(2))[0]
        data = self.f.read(size)
        p = 0
        pos = 0
        px = img.load()
        while p < len(data):
            t, c = struct.unpack_from('<HH', data, p)
            p += 4
            pos += t
            for _ in range(c):
                r_, g, b, a = data[p:p + 4]
                p += 4
                px[pos % 32, pos // 32] = (r_, g, b, a)
                pos += 1
        return img


def render(item, spr, layer=0, x=0, y=0, z=0, phase=0):
    """Imagem do item (w*32 x h*32), com o sprite (0,0) no canto de baixo à direita, como o Tibia desenha."""
    w, h = item['w'], item['h']
    img = Image.new('RGBA', (w * 32, h * 32), (0, 0, 0, 0))
    for yy in range(h):
        for xx in range(w):
            idx = ((((((phase * item['pz'] + z) * item['py'] + y) * item['px'] + x) * item['layers'] + layer)
                    * item['h'] + yy) * item['w'] + xx)
            tile = spr.image(item['sprites'][idx])
            img.alpha_composite(tile, ((w - 1 - xx) * 32, (h - 1 - yy) * 32))
    return img


def describe(item):
    parts = []
    for a, payload in item['attrs']:
        name = ATTR_NAMES.get(a, str(a))
        if payload and a != 34:
            vals = struct.unpack('<%dH' % (len(payload) // 2), payload) if len(payload) % 2 == 0 else payload
            name += str(tuple(vals))
        parts.append(name)
    return '%dx%d layers=%d pat=%dx%dx%d phases=%d | %s' % (
        item['w'], item['h'], item['layers'], item['px'], item['py'], item['pz'], item['phases'], ', '.join(parts))


def main():
    s2c = server_to_client()
    items = load_items()
    spr = Sprites()
    out = os.path.join(HERE, '_things')
    os.makedirs(out, exist_ok=True)
    for arg in sys.argv[1:]:
        sid = int(arg)
        cid = s2c.get(sid)
        item = items.get(cid)
        if not item:
            print(sid, 'sem item')
            continue
        print('server %d / client %d: %s' % (sid, cid, describe(item)))
        img = render(item, spr)
        img.resize((img.width * 3, img.height * 3), Image.NEAREST).save(os.path.join(out, '%d.png' % sid))


if __name__ == '__main__':
    main()
