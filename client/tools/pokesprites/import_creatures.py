"""Adiciona outfits novas desenhadas por nós (monstros e bosses) ao .dat/.spr (things 10.98) a partir de uma folha PNG.

A folha tem uma coluna por direção (norte, leste, sul, oeste) e uma linha por quadro da animação; cada célula tem
size x size px (64 = outfit 2x2, como os Pokémon grandes), com a criatura encostada no canto de baixo à direita, como o
Tibia desenha. A animação roda o tempo todo (mesmo parada), com duration ms por quadro.

A lista está em creatures.json (nesta pasta): [{"name", "png", "size", "duration", "idle"?, "offset"?,
"displacement"?}], na ordem dos looktypes. Para outfit de jogador: "idle": n faz como as outfits originais (as n
primeiras linhas são a pose parada, sem animação, e o resto é o andar, que o client só toca andando); "displacement":
[x, y] grava o deslocamento do .dat (as outfits humanas usam [8, 8]); "offset": [x, y] move cada quadro da folha antes
de importar, para a figura pisar no mesmo ponto da célula que as outfits do jogo (o PNG de origem não muda). A 1ª outfit
nova fica com o looktype (outfits do .dat original + 1) e as outras em seguida; o script grava o looktype de cada uma no
json e imprime a lista, para usar no <look type> do monstro.

A primeira execução guarda os originais em Tibia.antes-criaturas.dat|spr e todas partem deles, então dá para rodar de
novo (mudar um PNG, acrescentar uma criatura) sem duplicar nada. Este é o último da fila: se outro importador
(import_outfits.py, import_equipments.py, import_effects.py, import_items.py) gerar o .dat de novo, apague os
antes-criaturas e rode este de novo no fim.

O .dat/.spr sai em Tibia.dat.novo|spr.novo; com o client fechado, use --trocar para colocar no lugar.

Uso (na raiz do client):  python tools/pokesprites/import_creatures.py [--trocar]
"""
import json
import os
import shutil
import struct
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from import_effects import SIZE, encode_sprite  # noqa: E402
from import_outfits import (ATTR_ANIMATE_ALWAYS, ATTR_DISPLACEMENT, FRAME_IDLE, FRAME_MOVING,  # noqa: E402
                            enum_to_file_1098, scan_our_dat)

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
THINGS = os.path.join(ROOT, 'data', 'things', '1098')
BASE_DAT = os.path.join(THINGS, 'Tibia.antes-criaturas.dat')
BASE_SPR = os.path.join(THINGS, 'Tibia.antes-criaturas.spr')
OUT_DAT = os.path.join(THINGS, 'Tibia.dat.novo')
OUT_SPR = os.path.join(THINGS, 'Tibia.spr.novo')
LIST = os.path.join(HERE, 'creatures.json')
DIRECTIONS = 4  # colunas da folha: norte, leste, sul, oeste


def main():
    swap = '--trocar' in sys.argv
    if not os.path.exists(BASE_DAT):
        shutil.copyfile(os.path.join(THINGS, 'Tibia.dat'), BASE_DAT)
        shutil.copyfile(os.path.join(THINGS, 'Tibia.spr'), BASE_SPR)
        print('originais guardados em Tibia.antes-criaturas.dat|spr')

    creatures = json.load(open(LIST, encoding='utf-8'))
    base_dat = open(BASE_DAT, 'rb').read()
    (nitems, nout, neff, nmis), outfits_end, animator_head = scan_our_dat(base_dat)
    spr = open(BASE_SPR, 'rb').read()
    sig, count = struct.unpack_from('<II', spr, 0)

    blobs = []  # sprites novos, na ordem
    things = bytearray()
    for index, creature in enumerate(creatures):
        img = Image.open(os.path.join(ROOT, creature['png'])).convert('RGBA')
        size = creature.get('size', 2 * SIZE)
        if creature.get('offset'):
            ox, oy = creature['offset']
            moved = Image.new('RGBA', img.size, (0, 0, 0, 0))
            for cy in range(0, img.height, size):
                for cx in range(0, img.width, size):
                    cell = img.crop((cx, cy, cx + size, cy + size))
                    shifted = Image.new('RGBA', (size, size), (0, 0, 0, 0))
                    shifted.paste(cell, (ox, oy))
                    moved.paste(shifted, (cx, cy))
            img = moved
        tiles = size // SIZE
        if size % SIZE or img.width != DIRECTIONS * size or img.height % size:
            raise SystemExit('%s: precisa ter %d colunas de %d px e altura múltipla de %d' % (
                creature['png'], DIRECTIONS, size, size))
        phases = img.height // size
        sprite_ids = []
        # ordem do .dat: quadro > direção > altura > largura; o tile (0, 0) é o de baixo à direita
        for phase in range(phases):
            for direction in range(DIRECTIONS):
                for h in range(tiles):
                    for w in range(tiles):
                        x = direction * size + (tiles - 1 - w) * SIZE
                        y = phase * size + (tiles - 1 - h) * SIZE
                        blob = encode_sprite(img.crop((x, y, x + SIZE, y + SIZE)))
                        if blob is None:
                            sprite_ids.append(0)
                        else:
                            blobs.append(blob)
                            sprite_ids.append(count + len(blobs))
        idle = creature.get('idle', 0)  # quadros da pose parada (as primeiras linhas); o resto é o andar
        per_phase = DIRECTIONS * tiles * tiles

        def group(kind, n, ids):
            out = bytearray([kind, tiles, tiles])
            if tiles > 1:
                out.append(size)
            out += bytes([1, DIRECTIONS, 1, 1, n])  # 1 camada, 4 direções, sem addons nem montaria
            if n > 1:
                out += animator_head
                for _ in range(n):
                    out += struct.pack('<II', creature['duration'], creature['duration'])
            return out + struct.pack('<%dI' % len(ids), *ids)
        if creature.get('displacement'):
            things.append(enum_to_file_1098(ATTR_DISPLACEMENT))
            things += struct.pack('<HH', *creature['displacement'])
        if idle and 0 < idle < phases:
            # como as outfits originais: grupo parado (sem animação) e grupo andando
            things.append(0xFF)
            things.append(2)
            things += group(FRAME_IDLE, idle, sprite_ids[:idle * per_phase])
            things += group(FRAME_MOVING, phases - idle, sprite_ids[idle * per_phase:])
        else:
            if phases > 1:
                things.append(enum_to_file_1098(ATTR_ANIMATE_ALWAYS))
            things.append(0xFF)
            things.append(1)  # um grupo de quadros só (parado e andando com a mesma animação)
            things += group(FRAME_MOVING if phases > 1 else FRAME_IDLE, phases, sprite_ids)
        creature['lookType'] = nout + index + 1
        creature['frames'] = phases

    dat = bytearray(base_dat[:outfits_end]) + things + base_dat[outfits_end:]
    struct.pack_into('<H', dat, 4 + 2, nout + len(creatures))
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

    json.dump(creatures, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('outfits: %d no dat (%d novas), %d sprites novos' % (nout + len(creatures), len(creatures), len(blobs)))
    for creature in creatures:
        print('  looktype %d  %s (%d quadros de %d ms)' % (
            creature['lookType'], creature['name'], creature['frames'], creature['duration']))
    if swap:
        os.replace(OUT_DAT, os.path.join(THINGS, 'Tibia.dat'))
        os.replace(OUT_SPR, os.path.join(THINGS, 'Tibia.spr'))
        print('Tibia.dat|spr trocados')


if __name__ == '__main__':
    main()
