"""Importa as outfits dos Pokémon da base de origem (things 8.54) para o nosso .dat/.spr (things 10.98).

Fonte:
  $SPRITE_SOURCE_DIR/modules/gamelib/pokelooktypes.lua   ["Nome"] = {forma normal, addons...}
  $SPRITE_SOURCE_DIR/data/things/854/Tibia.dat|spr       8.54, sprites u32, com canal alpha, sem grupos de quadros
  (SPRITE_SOURCE_DIR: variável de ambiente com a pasta do client de onde vêm as sprites)
Destino:
  client/data/things/1098/Tibia.dat|spr         10.98, sprites u32, grupos de quadros e durações
  client/modules/gamelib/pokelooktypes.lua      o mesmo mapa com os looktypes novos (o primeiro é a forma normal)
  client/tools/pokesprites/looktypes.json         looktype da base de origem -> looktype novo

O que muda no nosso formato:
  - o .spr passa a ter canal alpha (os sprites importadas usam transparência parcial em sombras e brilhos): os sprites que
    já existiam são convertidos com alpha 255, sem perda, e o client liga GameSpritesAlphaChannel
    (modules/game_features/features.lua; o Tibia.otfi fica com transparency: true para o Object Builder)
  - as outfits novas entram depois das que já existem (looktype 905 em diante), na ordem do pokelooktypes.lua
  - atributos 8.54 -> 10.98 (só luz, deslocamento e animação contínua aparecem nessas outfits)
  - quadros: com animação contínua (Pokémon que flutuam) fica um grupo só, com todos os quadros e duração de
    1000 / fases ms (o que o client 8.54 fazia); os outros ficam com o quadro 0 no grupo "parado" e o resto no
    grupo "andando", como o 8.54 anima o passo (quadro 0 parado, 1..n-1 andando)

A primeira execução guarda os originais em Tibia.antes-sprites.dat|spr e todas as execuções partem deles, então dá para
rodar de novo sem duplicar nada. O resultado sai em Tibia.dat.novo|spr.novo; com o client fechado, use --trocar para
colocar no lugar.

Uso (na raiz do client):  python tools/pokesprites/import_outfits.py [--trocar]
"""
import json
import os
import re
import shutil
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SOURCE = os.path.abspath(os.environ.get('SPRITE_SOURCE_DIR', ''))
THINGS = os.path.join(ROOT, 'data', 'things', '1098')
PK_DAT = os.path.join(SOURCE, 'data', 'things', '854', 'Tibia.dat')
PK_SPR = os.path.join(SOURCE, 'data', 'things', '854', 'Tibia.spr')
PK_LOOKS = os.path.join(SOURCE, 'modules', 'gamelib', 'pokelooktypes.lua')
BASE_DAT = os.path.join(THINGS, 'Tibia.antes-sprites.dat')
BASE_SPR = os.path.join(THINGS, 'Tibia.antes-sprites.spr')
OUT_DAT = os.path.join(THINGS, 'Tibia.dat.novo')
OUT_SPR = os.path.join(THINGS, 'Tibia.spr.novo')
OUT_LUA = os.path.join(ROOT, 'modules', 'gamelib', 'pokelooktypes.lua')
OUT_JSON = os.path.join(os.path.dirname(__file__), 'looktypes.json')

ATTR_LIGHT, ATTR_DISPLACEMENT, ATTR_ANIMATE_ALWAYS = 21, 24, 27
FRAME_IDLE, FRAME_MOVING = 0, 1
WALK_DURATION = 300  # ms por quadro de andar (o mesmo das outfits 10.98 que já existem)


class Reader:
    def __init__(self, data):
        self.d, self.p = data, 0

    def u8(self):
        v = self.d[self.p]; self.p += 1; return v

    def u16(self):
        v = struct.unpack_from('<H', self.d, self.p)[0]; self.p += 2; return v

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.p)[0]; self.p += 4; return v

    def skip(self, n):
        self.p += n


# ---------------------------------------------------------------- .dat da base de origem (8.54)
PAY_ENUM = {0: 2, 8: 2, 9: 2, 21: 4, 24: 4, 25: 2, 28: 2, 29: 2, 32: 2, 34: 2, 38: 16}


def read_attrs_854(r):
    """Atributos 8.54 já convertidos para o enum do client: [(enum, bytes)]."""
    out = []
    while True:
        a = r.u8()
        if a == 0xFF:
            return out
        if a == 8:  # cargas: não existe mais no 10.98
            continue
        e = a - 1 if a > 8 else a
        if e == 33:  # mercado
            start = r.p
            r.skip(6); n = r.u16(); r.skip(n + 4)
            out.append((e, r.d[start:r.p]))
        elif e in PAY_ENUM:
            out.append((e, r.d[r.p:r.p + PAY_ENUM[e]]))
            r.skip(PAY_ENUM[e])
        else:
            out.append((e, b''))


def read_frames_854(r):
    w, h = r.u8(), r.u8()
    exact = r.u8() if (w > 1 or h > 1) else None
    layers, px, py, pz, phases = r.u8(), r.u8(), r.u8(), r.u8(), r.u8()
    n = w * h * layers * px * py * pz * phases
    sprites = list(struct.unpack_from('<%dI' % n, r.d, r.p))
    r.skip(4 * n)
    return dict(w=w, h=h, exact=exact, layers=layers, px=px, py=py, pz=pz, phases=phases), sprites


def load_source_outfits():
    r = Reader(open(PK_DAT, 'rb').read())
    r.u32(); nitems, nout, neff, nmis = r.u16(), r.u16(), r.u16(), r.u16()
    for _ in range(100, nitems + 1):
        read_attrs_854(r); read_frames_854(r)
    outfits = {}
    for i in range(1, nout + 1):
        attrs = read_attrs_854(r)
        frames, sprites = read_frames_854(r)
        outfits[i] = (attrs, frames, sprites)
    for _ in range(neff + nmis):
        read_attrs_854(r); read_frames_854(r)
    assert r.p == len(r.d), 'dat da base de origem não terminou onde devia'
    return outfits


# ---------------------------------------------------------------- nosso .dat (10.98)
PAY_FILE_1098 = {0: 2, 8: 2, 9: 2, 22: 4, 25: 4, 26: 2, 29: 2, 30: 2, 33: 2, 35: 2}


def skip_attrs_1098(r):
    while True:
        a = r.u8()
        if a == 0xFF:
            return
        if a == 34:  # mercado (no arquivo 10.98 o enum 33 vira 34)
            r.skip(6); n = r.u16(); r.skip(n + 4)
        elif a in PAY_FILE_1098:
            r.skip(PAY_FILE_1098[a])


def skip_frames_1098(r, outfit, keep=None):
    groups = r.u8() if outfit else 1
    for _ in range(groups):
        gtype = r.u8() if outfit else 0
        w, h = r.u8(), r.u8()
        if w > 1 or h > 1:
            r.u8()
        layers, px, py, pz, phases = r.u8(), r.u8(), r.u8(), r.u8(), r.u8()
        if phases > 1:
            start = r.p
            r.skip(1 + 4 + 1)
            if keep is not None and gtype == FRAME_MOVING and 'animator' not in keep:
                keep['animator'] = r.d[start:r.p]
            r.skip(8 * phases)
        r.skip(4 * w * h * layers * px * py * pz * phases)


def scan_our_dat(data):
    """Devolve (contagens, fim das outfits, cabeçalho de animador de uma outfit existente)."""
    r = Reader(data)
    r.u32(); nitems, nout, neff, nmis = r.u16(), r.u16(), r.u16(), r.u16()
    for _ in range(100, nitems + 1):
        skip_attrs_1098(r); skip_frames_1098(r, False)
    keep = {}
    for _ in range(1, nout + 1):
        skip_attrs_1098(r); skip_frames_1098(r, True, keep)
    outfits_end = r.p
    for _ in range(neff + nmis):
        skip_attrs_1098(r); skip_frames_1098(r, False)
    assert r.p == len(data), 'nosso dat não terminou onde devia'
    return (nitems, nout, neff, nmis), outfits_end, keep['animator']


def enum_to_file_1098(e):
    return e + 1 if e >= 16 else e


def write_group(out, gtype, f, phases, sprites, animator_head, duration):
    out += bytes([gtype, f['w'], f['h']])
    if f['w'] > 1 or f['h'] > 1:
        out.append(f['exact'])
    out += bytes([f['layers'], f['px'], f['py'], f['pz'], phases])
    if phases > 1:
        out += animator_head
        for _ in range(phases):
            out += struct.pack('<II', duration, duration)
    out += struct.pack('<%dI' % len(sprites), *sprites)


def serialize_outfit(attrs, f, sprites, animator_head):
    out = bytearray()
    animate_always = False
    for e, payload in attrs:
        if e == ATTR_ANIMATE_ALWAYS:
            animate_always = True
        out.append(enum_to_file_1098(e))
        out += payload
    out.append(0xFF)
    phases = f['phases']
    per_phase = len(sprites) // phases
    if phases == 1 or animate_always:
        out.append(1)
        write_group(out, FRAME_MOVING if phases > 1 else FRAME_IDLE, f, phases, sprites, animator_head,
                    max(50, round(1000 / phases)))
    else:
        out.append(2)
        write_group(out, FRAME_IDLE, f, 1, sprites[:per_phase], animator_head, WALK_DURATION)
        write_group(out, FRAME_MOVING, f, phases - 1, sprites[per_phase:], animator_head, WALK_DURATION)
    return out


# ---------------------------------------------------------------- sprites
def rle_rgb_to_rgba(data):
    """Sprite RGB (3 bytes por pixel colorido) -> RGBA com alpha 255."""
    out = bytearray()
    p = 0
    while p < len(data):
        t, c = struct.unpack_from('<HH', data, p)
        p += 4
        out += struct.pack('<HH', t, c)
        for _ in range(c):
            out += data[p:p + 3] + b'\xff'
            p += 3
    return bytes(out)


def read_sprite_blob(f, offsets_base, sid):
    """Bloco cru de um sprite (cor-chave + tamanho + dados) do .spr da base de origem."""
    f.seek(offsets_base + (sid - 1) * 4)
    off = struct.unpack('<I', f.read(4))[0]
    if off == 0:
        return None
    f.seek(off)
    head = f.read(5)
    size = struct.unpack_from('<H', head, 3)[0]
    return head + f.read(size)


def main():
    swap = '--trocar' in sys.argv
    for path in (PK_DAT, PK_SPR, PK_LOOKS):
        if not os.path.exists(path):
            sys.exit('não achei ' + path)
    if not os.path.exists(BASE_DAT):
        shutil.copyfile(os.path.join(THINGS, 'Tibia.dat'), BASE_DAT)
        shutil.copyfile(os.path.join(THINGS, 'Tibia.spr'), BASE_SPR)
        print('originais guardados em Tibia.antes-sprites.dat|spr')

    # lista de Pokémon (mantém a ordem do arquivo)
    src = open(PK_LOOKS, encoding='latin-1').read()
    entries = [(name, [int(x) for x in re.findall(r'\d+', lst)])
               for name, lst in re.findall(r'\[\s*"([^"]+)"\s*\]\s*=\s*\{([^}]*)\}', src)]
    order = []
    for _, ids in entries:
        for i in ids:
            if i not in order:
                order.append(i)

    print('lendo o dat da base de origem...')
    pk = load_source_outfits()

    base_dat = open(BASE_DAT, 'rb').read()
    (nitems, nout, neff, nmis), outfits_end, animator_head = scan_our_dat(base_dat)

    # sprites do nosso spr
    base_spr = open(BASE_SPR, 'rb').read()
    sig, our_count = struct.unpack_from('<II', base_spr, 0)

    # sprites novos, na ordem em que aparecem
    sprite_map = {}
    new_sprites = []
    for look in order:
        for s in pk[look][2]:
            if s and s not in sprite_map:
                sprite_map[s] = our_count + len(new_sprites) + 1
                new_sprites.append(s)

    # outfits novas
    look_map = {}
    new_outfits = bytearray()
    for n, look in enumerate(order):
        attrs, frames, sprites = pk[look]
        look_map[look] = nout + n + 1
        new_outfits += serialize_outfit(attrs, frames, [sprite_map.get(s, 0) for s in sprites], animator_head)
    total_out = nout + len(order)
    if total_out > 0xFFFF:
        sys.exit('outfits demais para um u16')

    dat = bytearray(base_dat[:outfits_end])
    struct.pack_into('<H', dat, 4 + 2, total_out)
    dat += new_outfits + base_dat[outfits_end:]
    open(OUT_DAT, 'wb').write(dat)
    print('dat: %d outfits (%d novas), %d sprites novos' % (total_out, len(order), len(new_sprites)))

    # spr: os nossos convertidos para RGBA + os da base de origem (já RGBA)
    total = our_count + len(new_sprites)
    header = 8 + 4 * total
    offsets = [0] * total
    with open(OUT_SPR, 'wb') as out, open(PK_SPR, 'rb') as pkf:
        out.write(struct.pack('<II', sig, total))
        out.write(b'\0' * (4 * total))
        pos = header
        for i in range(our_count):
            off = struct.unpack_from('<I', base_spr, 8 + 4 * i)[0]
            if off == 0:
                continue
            size = struct.unpack_from('<H', base_spr, off + 3)[0]
            rgba = rle_rgb_to_rgba(base_spr[off + 5:off + 5 + size])
            blob = base_spr[off:off + 3] + struct.pack('<H', len(rgba)) + rgba
            offsets[i] = pos
            out.write(blob)
            pos += len(blob)
            if i % 50000 == 0:
                print('  convertendo os nossos: %d/%d' % (i, our_count))
        for n, s in enumerate(new_sprites):
            blob = read_sprite_blob(pkf, 8, s)
            if blob is None:
                continue
            offsets[our_count + n] = pos
            out.write(blob)
            pos += len(blob)
            if n % 20000 == 0:
                print('  copiando da base de origem: %d/%d' % (n, len(new_sprites)))
        out.seek(8)
        out.write(struct.pack('<%dI' % total, *offsets))
    print('spr: %d sprites, %.1f MB' % (total, pos / 1048576))

    # mapas
    json.dump({str(k): v for k, v in look_map.items()}, open(OUT_JSON, 'w'), indent=0)
    lines = ['-- Looktypes dos Pokémon no nosso .dat (gerado por tools/pokesprites/import_outfits.py a partir do',
             '-- pokelooktypes.lua da base de origem): o primeiro de cada lista é a forma normal, os outros são os addons.',
             'return {']
    for name, ids in entries:
        lines.append('    ["%s"] = {%s},' % (name, ','.join(str(look_map[i]) for i in ids)))
    lines.append('}')
    open(OUT_LUA, 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    print('mapa em modules/gamelib/pokelooktypes.lua e tools/pokesprites/looktypes.json')

    if swap:
        os.replace(OUT_DAT, os.path.join(THINGS, 'Tibia.dat'))
        os.replace(OUT_SPR, os.path.join(THINGS, 'Tibia.spr'))
        print('Tibia.dat|spr trocados')


if __name__ == '__main__':
    main()
