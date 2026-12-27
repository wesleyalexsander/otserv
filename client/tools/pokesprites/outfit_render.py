"""Lê outfits do .dat/.spr 10.98 deste client e devolve os quadros já pintados pela máscara de cores (cabeça, corpo,
pernas e pés), como o client desenha. Serve para olhar e comparar outfits existentes:

  python tools/pokesprites/outfit_render.py 136 137 140   -> folha em _things/outfits.png (as 4 direções, parada)
"""
import os
import struct
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from import_outfits import PAY_FILE_1098, Reader  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
THINGS = os.path.join(ROOT, 'data', 'things', '1098')


def _attrs(r):
    out = {}
    while True:
        a = r.u8()
        if a == 0xFF:
            return out
        if a == 34:
            r.skip(6); n = r.u16(); r.skip(n + 4)
        elif a in PAY_FILE_1098:
            out[a] = r.d[r.p:r.p + PAY_FILE_1098[a]]; r.skip(PAY_FILE_1098[a])
        else:
            out[a] = b''


def _groups(r, outfit):
    groups = r.u8() if outfit else 1
    gs = []
    for _ in range(groups):
        gtype = r.u8() if outfit else 0
        w, h = r.u8(), r.u8()
        if w > 1 or h > 1:
            r.u8()
        layers, px, py, pz, phases = r.u8(), r.u8(), r.u8(), r.u8(), r.u8()
        if phases > 1:
            r.skip(6 + 8 * phases)
        n = w * h * layers * px * py * pz * phases
        ids = struct.unpack_from('<%dI' % n, r.d, r.p); r.skip(4 * n)
        gs.append(dict(gtype=gtype, w=w, h=h, layers=layers, px=px, py=py, pz=pz, phases=phases, ids=ids))
    return gs


class Things:
    def __init__(self, dat=None, spr=None):
        self.dat = open(dat or os.path.join(THINGS, 'Tibia.dat'), 'rb').read()
        self.spr = open(spr or os.path.join(THINGS, 'Tibia.spr'), 'rb').read()
        r = Reader(self.dat)
        r.u32(); ni, no, ne, nm = r.u16(), r.u16(), r.u16(), r.u16()
        for _ in range(100, ni + 1):
            _attrs(r); _groups(r, False)
        self.outfits = {}
        for o in range(1, no + 1):
            a = _attrs(r)
            self.outfits[o] = (a, _groups(r, True))

    def sprite(self, sid):
        img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        if not sid:
            return img
        off = struct.unpack_from('<I', self.spr, 8 + (sid - 1) * 4)[0]
        if not off:
            return img
        size = struct.unpack_from('<H', self.spr, off + 3)[0]
        for bpp in (4, 3):
            p, end, i = off + 5, off + 5 + size, 0
            px = img.load()
            try:
                while p < end:
                    t, c = struct.unpack_from('<HH', self.spr, p); p += 4; i += t
                    for _ in range(c):
                        q = self.spr[p:p + bpp]; p += bpp
                        px[i % 32, i // 32] = (q[0], q[1], q[2], q[3] if bpp == 4 else 255); i += 1
                return img
            except IndexError:
                img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        return img

    def frame(self, looktype, direction, phase=0, group=0, layer=0, addon=0):
        """Quadro w*32 x h*32 (o sqm embaixo à direita). direction: 0 norte, 1 leste, 2 sul, 3 oeste."""
        g = self.outfits[looktype][1][min(group, len(self.outfits[looktype][1]) - 1)]
        W, H = g['w'] * 32, g['h'] * 32
        img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        if layer >= g['layers']:
            return img
        phase %= g['phases']
        addon = min(addon, g['py'] - 1)
        for hh in range(g['h']):
            for ww in range(g['w']):
                idx = (((((phase * g['pz'] + 0) * g['py'] + addon) * g['px'] + direction) * g['layers'] + layer)
                       * g['h'] + hh) * g['w'] + ww
                img.alpha_composite(self.sprite(g['ids'][idx]), ((g['w'] - 1 - ww) * 32, (g['h'] - 1 - hh) * 32))
        return img

    def colored(self, looktype, direction, colors, phase=0, group=0, addon=0):
        """Quadro pintado pela máscara: colors = (cabeça, corpo, pernas, pés) em RGB."""
        base = self.frame(looktype, direction, phase, group, 0, addon)
        if addon:
            base = Image.alpha_composite(self.frame(looktype, direction, phase, group, 0, 0), base)
        mask = self.frame(looktype, direction, phase, group, 1, addon)
        bp, mp = base.load(), mask.load()
        for y in range(base.height):
            for x in range(base.width):
                r, g, b, a = mp[x, y]
                if not a:
                    continue
                key = {(255, 255, 0): 0, (255, 0, 0): 1, (0, 255, 0): 2, (0, 0, 255): 3}.get((r, g, b))
                if key is None:
                    continue
                c = colors[key]
                br, bg, bb, ba = bp[x, y]
                bp[x, y] = (br * c[0] // 255, bg * c[1] // 255, bb * c[2] // 255, ba)
        return base


def main():
    t = Things()
    looks = [int(a) for a in sys.argv[1:]]
    colors = ((250, 250, 250), (250, 250, 250), (250, 250, 250), (220, 50, 60))
    sheet = Image.new('RGBA', (64 * 4, 64 * len(looks)), (90, 90, 90, 255))
    for i, lt in enumerate(looks):
        for d in range(4):
            sheet.alpha_composite(t.colored(lt, d, colors).crop((0, 0, 64, 64)) if True else None, (d * 64, i * 64))
    out = os.path.join(HERE, '_things')
    os.makedirs(out, exist_ok=True)
    sheet.save(os.path.join(out, 'outfits.png'))
    print('folha em', os.path.join(out, 'outfits.png'))


if __name__ == '__main__':
    main()
