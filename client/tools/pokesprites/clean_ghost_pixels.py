"""Limpa pixels "fantasmas" das outfits importadas da base de origem (looktype >= 900) no Tibia.spr.

Algumas sprites importadas trazem manchas quase transparentes (alpha <= GHOST_ALPHA) soltas nas bordas do frame, sobra do
recorte da folha de sprites. Não aparecem no jogo, mas o client recorta a outfit pelos pixels com alpha > 0
(ThingType::getTexture) e centraliza a criatura na UI por esse retângulo (DrawQueue::correctOutfit com creature-fit):
a mancha puxa o centro e o Pokémon fica torto no slot (ex.: Shiny Haxorus, looktype 2509).

Regra: em cada frame montado (w x h sprites), um pixel visível só fica se estiver ligado (8 vizinhos, por pixels
visíveis) a algum pixel forte (alpha > GHOST_ALPHA). O brilho em volta do corpo encosta no corpo e fica; mancha solta
sai. Uma sprite usada em vários frames só perde o pixel que saiu em todos eles.

A codificação RLE nunca cresce ao apagar pixels, então cada sprite é regravada no mesmo lugar.

Uso: python clean_ghost_pixels.py            -> só mostra quantas outfits/sprites mudariam
     python clean_ghost_pixels.py --gravar   -> salva Tibia.spr.antes-fantasmas e grava o Tibia.spr limpo
Com o client fechado (o client segura o .spr aberto).
"""
import os
import shutil
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(__file__))
from import_outfits import Reader, PAY_FILE_1098, skip_attrs_1098, skip_frames_1098  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
THINGS = os.path.join(ROOT, 'data', 'things', '1098')
DAT = os.path.join(THINGS, 'Tibia.dat')
SPR = os.path.join(THINGS, 'Tibia.spr')
BACKUP = os.path.join(THINGS, 'Tibia.spr.antes-fantasmas')
FIRST_IMPORTED = 900
GHOST_ALPHA = 40


def skip_attrs(r):
    while True:
        a = r.u8()
        if a == 0xFF:
            return
        if a == 34:
            r.skip(6); n = r.u16(); r.skip(n + 4)
        elif a in PAY_FILE_1098:
            r.skip(PAY_FILE_1098[a])


def outfit_frames(dat):
    """[(looktype, w, h, [lista de sprite ids de cada frame])]"""
    r = Reader(dat)
    r.u32(); nitems, nout, neff, nmis = r.u16(), r.u16(), r.u16(), r.u16()
    for _ in range(100, nitems + 1):
        skip_attrs_1098(r); skip_frames_1098(r, False)
    out = []
    for look in range(1, nout + 1):
        skip_attrs(r)
        for _ in range(r.u8()):
            r.u8()
            w, h = r.u8(), r.u8()
            if w > 1 or h > 1:
                r.u8()
            layers, px, py, pz, phases = [r.u8() for _ in range(5)]
            if phases > 1:
                r.skip(6 + 8 * phases)
            n = w * h * layers * px * py * pz * phases
            sprites = struct.unpack_from('<%dI' % n, r.d, r.p); r.skip(4 * n)
            if look >= FIRST_IMPORTED and (w > 1 or h > 1):
                for k in range(0, n, w * h):
                    out.append((look, w, h, sprites[k:k + w * h]))
    return out


class Sprites:
    def __init__(self, data):
        self.d = data
        self.count = struct.unpack_from('<I', data, 4)[0]

    def offset(self, sid):
        return struct.unpack_from('<I', self.d, 8 + (sid - 1) * 4)[0] if 0 < sid <= self.count else 0

    def decode(self, sid):
        img = np.zeros((32, 32, 4), np.uint8)
        off = self.offset(sid)
        if not off:
            return img
        p = off + 3
        size = struct.unpack_from('<H', self.d, p)[0]; p += 2
        end, px = p + size, 0
        flat = img.reshape(-1, 4)
        while p < end:
            t, c = struct.unpack_from('<HH', self.d, p); p += 4
            px += t
            flat[px:px + c] = np.frombuffer(self.d, np.uint8, 4 * c, p).reshape(-1, 4)
            p += 4 * c; px += c
        return img


def encode(img):
    flat = img.reshape(-1, 4)
    out = bytearray()
    px, total = 0, 32 * 32
    while px < total:
        t = 0
        while px < total and flat[px, 3] == 0:
            t += 1; px += 1
        c0 = px
        while px < total and flat[px, 3] != 0:
            px += 1
        c = px - c0
        if c == 0 and px >= total:
            break
        out += struct.pack('<HH', t, c) + flat[c0:px].tobytes()
    return bytes(out)


def ghost_mask(alpha):
    """Pixels visíveis sem ligação com pixel forte."""
    visible = alpha > 0
    reach = alpha > GHOST_ALPHA
    while True:
        grown = reach.copy()
        grown[1:, :] |= reach[:-1, :]; grown[:-1, :] |= reach[1:, :]
        grown[:, 1:] |= reach[:, :-1]; grown[:, :-1] |= reach[:, 1:]
        grown[1:, 1:] |= reach[:-1, :-1]; grown[:-1, :-1] |= reach[1:, 1:]
        grown[1:, :-1] |= reach[:-1, 1:]; grown[:-1, 1:] |= reach[1:, :-1]
        grown &= visible
        if (grown == reach).all():
            return visible & ~reach
        reach = grown


def main():
    write = '--gravar' in sys.argv
    dat = open(DAT, 'rb').read()
    spr = Sprites(open(SPR, 'rb').read())
    cache = {}
    votes = {}     # sid -> máscara 32x32 dos pixels que saíram em todos os frames vistos até agora
    looks = set()
    for look, w, h, sprites in outfit_frames(dat):
        if not any(sprites):
            continue
        frame = np.zeros((h * 32, w * 32, 4), np.uint8)
        for yy in range(h):
            for xx in range(w):
                sid = sprites[yy * w + xx]
                if sid:
                    if sid not in cache:
                        cache[sid] = spr.decode(sid)
                    y0, x0 = (h - 1 - yy) * 32, (w - 1 - xx) * 32
                    frame[y0:y0 + 32, x0:x0 + 32] = cache[sid]
        ghosts = ghost_mask(frame[:, :, 3])
        if ghosts.any():
            looks.add(look)
        for yy in range(h):
            for xx in range(w):
                sid = sprites[yy * w + xx]
                if not sid:
                    continue
                y0, x0 = (h - 1 - yy) * 32, (w - 1 - xx) * 32
                local = ghosts[y0:y0 + 32, x0:x0 + 32]
                votes[sid] = local if sid not in votes else (votes[sid] & local)
    changed = {sid: m for sid, m in votes.items() if m.any()}
    print('outfits com mancha solta: %d; sprites alteradas: %d; pixels apagados: %d'
          % (len(looks), len(changed), sum(int(m.sum()) for m in changed.values())))
    if not write:
        print('(simulação: rode com --gravar para salvar)')
        return
    data = bytearray(spr.d)
    for sid, mask in changed.items():
        img = cache[sid].copy()
        img[mask] = 0
        blob = encode(img)
        off = spr.offset(sid)
        old = struct.unpack_from('<H', data, off + 3)[0]
        assert len(blob) <= old, sid
        struct.pack_into('<H', data, off + 3, len(blob))
        data[off + 5:off + 5 + len(blob)] = blob
    if not os.path.exists(BACKUP):
        shutil.copyfile(SPR, BACKUP)
    open(SPR, 'wb').write(data)
    print('gravado %s (original em %s)' % (SPR, BACKUP))


if __name__ == '__main__':
    main()
