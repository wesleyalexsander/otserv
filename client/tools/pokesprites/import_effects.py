"""Adiciona efeitos novos (magic effects) ao nosso .dat/.spr (things 10.98) a partir de PNGs com os quadros empilhados
na vertical (32 px de largura, 32 px por quadro), como os exportados do Object Builder.

A lista está em effects.json (nesta pasta): [{"name", "png", "duration"}], na ordem dos ids. O 1º efeito novo fica com
o id (quantidade de efeitos do .dat original + 1) e os outros em seguida; o script grava o id de cada um no json e
imprime a lista, para usar no servidor (position:sendMagicEffect(id)).

A primeira execução guarda os originais em Tibia.antes-efeitos.dat|spr e todas as execuções partem deles, então dá para
rodar de novo (mudar um PNG, acrescentar um efeito) sem duplicar nada. Se outro importador (import_outfits.py,
import_equipments.py) gerar o .dat de novo, apague os antes-efeitos e rode este de novo no fim.

O resultado sai em Tibia.dat.novo|spr.novo; com o client fechado, use --trocar para colocar no lugar.

Uso (na raiz do client):  python tools/pokesprites/import_effects.py [--trocar]
"""
import json
import os
import shutil
import struct
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from import_outfits import PAY_FILE_1098, Reader  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
THINGS = os.path.join(ROOT, 'data', 'things', '1098')
BASE_DAT = os.path.join(THINGS, 'Tibia.antes-efeitos.dat')
BASE_SPR = os.path.join(THINGS, 'Tibia.antes-efeitos.spr')
OUT_DAT = os.path.join(THINGS, 'Tibia.dat.novo')
OUT_SPR = os.path.join(THINGS, 'Tibia.spr.novo')
LIST = os.path.join(os.path.dirname(__file__), 'effects.json')
SIZE = 32


def skip_attrs(r):
    while True:
        a = r.u8()
        if a == 0xFF:
            return
        if a == 34:  # mercado
            r.skip(6); n = r.u16(); r.skip(n + 4)
        elif a in PAY_FILE_1098:
            r.skip(PAY_FILE_1098[a])


def skip_frames(r, groups_present, keep=None):
    groups = r.u8() if groups_present else 1
    for _ in range(groups):
        if groups_present:
            r.u8()
        w, h = r.u8(), r.u8()
        if w > 1 or h > 1:
            r.u8()
        layers, px, py, pz, phases = r.u8(), r.u8(), r.u8(), r.u8(), r.u8()
        if phases > 1:
            start = r.p
            r.skip(1 + 4 + 1)
            if keep is not None and 'animator' not in keep:
                keep['animator'] = r.d[start:r.p]
            r.skip(8 * phases)
        r.skip(4 * w * h * layers * px * py * pz * phases)


def scan(data):
    """(contagens, fim dos efeitos, cabeçalho de animador de um efeito existente)."""
    r = Reader(data)
    r.u32(); nitems, nout, neff, nmis = r.u16(), r.u16(), r.u16(), r.u16()
    for _ in range(100, nitems + 1):
        skip_attrs(r); skip_frames(r, False)
    for _ in range(1, nout + 1):
        skip_attrs(r); skip_frames(r, True)
    keep = {}
    for _ in range(neff):
        skip_attrs(r); skip_frames(r, False, keep)
    effects_end = r.p
    for _ in range(nmis):
        skip_attrs(r); skip_frames(r, False)
    assert r.p == len(data), 'o dat não terminou onde devia'
    return (nitems, nout, neff, nmis), effects_end, keep['animator']


def encode_sprite(img):
    """Quadro 32x32 RGBA -> bloco do .spr (cor-chave + tamanho + RLE com alpha). None se for todo transparente."""
    px = [img.getpixel((x, y)) for y in range(SIZE) for x in range(SIZE)]
    out = bytearray()
    i, n = 0, len(px)
    while i < n:
        transparent = 0
        while i < n and px[i][3] == 0:
            transparent += 1; i += 1
        colored = []
        while i < n and px[i][3] != 0:
            colored.append(px[i]); i += 1
        if not colored and i >= n:
            break
        out += struct.pack('<HH', transparent, len(colored))
        for r, g, b, a in colored:
            out += bytes((r, g, b, a))
    if not out:
        return None
    return b'\xff\x00\xff' + struct.pack('<H', len(out)) + bytes(out)


def main():
    swap = '--trocar' in sys.argv
    if not os.path.exists(BASE_DAT):
        shutil.copyfile(os.path.join(THINGS, 'Tibia.dat'), BASE_DAT)
        shutil.copyfile(os.path.join(THINGS, 'Tibia.spr'), BASE_SPR)
        print('originais guardados em Tibia.antes-efeitos.dat|spr')

    effects = json.load(open(LIST, encoding='utf-8'))
    dat = bytearray(open(BASE_DAT, 'rb').read())
    (nitems, nout, neff, nmis), effects_end, animator_head = scan(dat)
    spr = open(BASE_SPR, 'rb').read()
    sig, count = struct.unpack_from('<II', spr, 0)

    blobs = []  # sprites novos, na ordem
    things = bytearray()
    for index, effect in enumerate(effects):
        img = Image.open(os.path.join(ROOT, effect['png'])).convert('RGBA')
        if img.width != SIZE or img.height % SIZE:
            raise SystemExit('%s: precisa ter %d px de largura e altura múltipla de %d' % (effect['png'], SIZE, SIZE))
        phases = img.height // SIZE
        sprite_ids = []
        for p in range(phases):
            blob = encode_sprite(img.crop((0, p * SIZE, SIZE, (p + 1) * SIZE)))
            if blob is None:
                sprite_ids.append(0)
            else:
                blobs.append(blob)
                sprite_ids.append(count + len(blobs))
        things.append(0xFF)  # sem atributos
        things += bytes([1, 1, 1, 1, 1, 1, phases])  # 1x1, 1 camada, sem padrões, quadros
        if phases > 1:
            things += animator_head
            for _ in range(phases):
                things += struct.pack('<II', effect['duration'], effect['duration'])
        things += struct.pack('<%dI' % phases, *sprite_ids)
        effect['id'] = neff + index + 1
        effect['frames'] = phases

    dat[effects_end:effects_end] = things
    struct.pack_into('<H', dat, 4 + 4, neff + len(effects))
    open(OUT_DAT, 'wb').write(dat)

    # spr: tabela de offsets cresce, então todos os offsets antigos andam 4 * novos
    total = count + len(blobs)
    shift = 4 * len(blobs)
    with open(OUT_SPR, 'wb') as out:
        out.write(struct.pack('<II', sig, total))
        offsets = list(struct.unpack_from('<%dI' % count, spr, 8))
        offsets = [o + shift if o else 0 for o in offsets]
        pos = 8 + 4 * total + (len(spr) - (8 + 4 * count))
        new_offsets = []
        for blob in blobs:
            new_offsets.append(pos)
            pos += len(blob)
        out.write(struct.pack('<%dI' % total, *(offsets + new_offsets)))
        out.write(spr[8 + 4 * count:])
        for blob in blobs:
            out.write(blob)

    json.dump(effects, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('efeitos: %d no dat (%d novos), %d sprites novos' % (neff + len(effects), len(effects), len(blobs)))
    for effect in effects:
        print('  %d  %s (%d quadros de %d ms)' % (effect['id'], effect['name'], effect['frames'], effect['duration']))
    if swap:
        os.replace(OUT_DAT, os.path.join(THINGS, 'Tibia.dat'))
        os.replace(OUT_SPR, os.path.join(THINGS, 'Tibia.spr'))
        print('Tibia.dat|spr trocados')


if __name__ == '__main__':
    main()
