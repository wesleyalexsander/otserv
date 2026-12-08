"""Coloca no nosso .dat/.spr (10.98) os itens novos de equipamento de Pokémon, com as sprites importadas (8.54).

Entrada: tools/pokesprites/equipment_items.json, gerado por server/tools/equipments/generate_equipments.py: para cada peça, o
client id novo (logo depois dos itens que o .dat já tem) e o item da base de origem de onde vêm sprite, animação e atributos.
Os itens novos entram no fim da lista de itens do .dat (o cabeçalho passa a contar com eles) e as sprites no fim do .spr.

A primeira execução guarda Tibia.antes-equip.dat|spr e todas partem deles, então dá para rodar de novo sem duplicar
nada. O resultado sai em Tibia.dat.novo|spr.novo; com o client fechado, use --trocar para colocar no lugar.

Uso (na raiz do client):  python tools/pokesprites/import_equipments.py [--trocar]
"""
import json
import os
import shutil
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import import_outfits as pk  # noqa: E402  (leitura do .dat/.spr da base de origem e do nosso)

THINGS = pk.THINGS
BASE_DAT = os.path.join(THINGS, 'Tibia.antes-equip.dat')
BASE_SPR = os.path.join(THINGS, 'Tibia.antes-equip.spr')
OUT_DAT = os.path.join(THINGS, 'Tibia.dat.novo')
OUT_SPR = os.path.join(THINGS, 'Tibia.spr.novo')
ITEMS_JSON = os.path.join(os.path.dirname(__file__), 'equipment_items.json')
ITEM_DURATION = 150  # ms por quadro dos itens animados (o .dat 8.54 da base de origem não guarda a duração; 500 ficava lento)
CHUNK = 1 << 20


def load_source_items():
    r = pk.Reader(open(pk.PK_DAT, 'rb').read())
    r.u32()
    nitems = r.u16()
    r.u16(); r.u16(); r.u16()
    items = {}
    for i in range(100, nitems + 1):
        attrs = pk.read_attrs_854(r)
        frames, sprites = pk.read_frames_854(r)
        items[i] = (attrs, frames, sprites)
    return items


def items_end(data):
    """Fim da lista de itens no nosso .dat (onde os novos entram) e o cabeçalho de animador de uma outfit."""
    r = pk.Reader(data)
    r.u32()
    nitems = r.u16()
    r.u16(); r.u16(); r.u16()
    for _ in range(100, nitems + 1):
        pk.skip_attrs_1098(r)
        pk.skip_frames_1098(r, False)
    end = r.p
    _, _, animator = pk.scan_our_dat(data)
    return nitems, end, animator


def serialize_item(attrs, f, sprites, animator_head):
    out = bytearray()
    for e, payload in attrs:
        out.append(pk.enum_to_file_1098(e))
        out += payload
    out.append(0xFF)
    out += bytes([f['w'], f['h']])
    if f['w'] > 1 or f['h'] > 1:
        out.append(f['exact'])
    out += bytes([f['layers'], f['px'], f['py'], f['pz'], f['phases']])
    if f['phases'] > 1:
        out += animator_head
        for _ in range(f['phases']):
            out += struct.pack('<II', ITEM_DURATION, ITEM_DURATION)
    out += struct.pack('<%dI' % len(sprites), *sprites)
    return out


def main():
    swap = '--trocar' in sys.argv
    if not os.path.exists(BASE_DAT):
        shutil.copyfile(os.path.join(THINGS, 'Tibia.dat'), BASE_DAT)
        shutil.copyfile(os.path.join(THINGS, 'Tibia.spr'), BASE_SPR)
        print('originais guardados em Tibia.antes-equip.dat|spr')
    wanted = sorted(json.load(open(ITEMS_JSON, encoding='utf-8')), key=lambda e: e['clientId'])

    print('lendo o dat da base de origem...')
    pk_items = load_source_items()
    base_dat = open(BASE_DAT, 'rb').read()
    nitems, end, animator = items_end(base_dat)
    if wanted[0]['clientId'] != nitems + 1:
        sys.exit('o json espera o primeiro item novo no client id %d, mas o .dat base tem %d itens: rode de novo o '
                 'server/tools/equipments/generate_equipments.py' % (wanted[0]['clientId'], nitems))

    with open(BASE_SPR, 'rb') as f:
        sig, count = struct.unpack('<II', f.read(8))

    # sprites novos, na ordem em que aparecem
    sprite_map, new_sprites = {}, []
    blob = bytearray()
    for i, entry in enumerate(wanted):
        if entry['clientId'] != nitems + 1 + i:
            sys.exit('client ids fora de sequência no json')
        attrs, frames, sprites = pk_items[entry['sourceItemId']]
        for s in sprites:
            if s and s not in sprite_map:
                sprite_map[s] = count + len(new_sprites) + 1
                new_sprites.append(s)
        blob += serialize_item(attrs, frames, [sprite_map.get(s, 0) for s in sprites], animator)

    dat = bytearray(base_dat[:end])
    struct.pack_into('<H', dat, 4, nitems + len(wanted))
    dat += blob + base_dat[end:]
    open(OUT_DAT, 'wb').write(dat)
    print('dat: %d itens (%d novos, client %d-%d), %d sprites novos' % (
        nitems + len(wanted), len(wanted), wanted[0]['clientId'], wanted[-1]['clientId'], len(new_sprites)))

    # spr: cabeçalho maior (os endereços antigos andam 4 bytes por sprite novo), dados antigos e os novos no fim
    total = count + len(new_sprites)
    delta = 4 * len(new_sprites)
    with open(BASE_SPR, 'rb') as base, open(pk.PK_SPR, 'rb') as pkf, open(OUT_SPR, 'wb') as out:
        base.seek(8)
        offsets = list(struct.unpack('<%dI' % count, base.read(4 * count)))
        offsets = [o + delta if o else 0 for o in offsets]
        out.write(struct.pack('<II', sig, total))
        out.write(struct.pack('<%dI' % count, *offsets))
        out.write(b'\0' * (4 * len(new_sprites)))
        while True:
            chunk = base.read(CHUNK)
            if not chunk:
                break
            out.write(chunk)
        new_offsets = []
        for s in new_sprites:
            data = pk.read_sprite_blob(pkf, 8, s)
            if data is None:
                new_offsets.append(0)
                continue
            new_offsets.append(out.tell())
            out.write(data)
        out.seek(8 + 4 * count)
        out.write(struct.pack('<%dI' % len(new_offsets), *new_offsets))
    print('spr: %d sprites' % total)

    if swap:
        os.replace(OUT_DAT, os.path.join(THINGS, 'Tibia.dat'))
        os.replace(OUT_SPR, os.path.join(THINGS, 'Tibia.spr'))
        print('Tibia.dat|spr trocados')


if __name__ == '__main__':
    main()
