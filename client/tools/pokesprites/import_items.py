"""Adiciona itens novos desenhados por nós (sprites 32x32, quadros empilhados na vertical, como os que o
make_set_sprites.py gera) ao .dat/.spr do client e ao items.otb/items.xml do servidor.

A lista está em items.json (nesta pasta): [{"name", "png", "duration", "weight", "container"?, "attributes"}], na
ordem dos ids. O 1º item novo fica com o client id (itens do .dat original + 1) e o server id (maior id do items.otb
original + 1), os outros em seguida; o script grava os ids no json e imprime a lista. "attributes" vira
<attribute key value> no items.xml (slotType, armor, attack...) e "container" deixa o item abrir como mochila.
"fixed": true faz um objeto de chão (TV do sistema de TV): bloqueia o sqm e não pode ser pego nem arrastado.

A primeira execução guarda os originais em Tibia.antes-itens.dat|spr e items.antes-itens.otb e todas partem deles, então
dá para rodar de novo (mudar um PNG, acrescentar um item) sem duplicar nada. Se outro importador (import_outfits.py,
import_equipments.py, import_effects.py, generate_equipments.py) gerar os arquivos de novo, apague os antes-itens e rode
este de novo no fim (e depois o import_creatures.py, que parte do .dat que este gera).

O .dat/.spr sai em Tibia.dat.novo|spr.novo; com o client fechado, use --trocar para colocar no lugar. O items.otb e o
items.xml do servidor são gravados direto (precisa reiniciar o servidor).

Uso (na raiz do client):  python tools/pokesprites/import_items.py [--trocar]
"""
import json
import os
import re
import shutil
import struct
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from import_effects import SIZE, encode_sprite, skip_attrs, skip_frames  # noqa: E402
from import_outfits import Reader  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SERVER = os.path.abspath(os.path.join(ROOT, '..', 'server'))
sys.path.insert(0, os.path.join(SERVER, 'tools', 'mapgen'))
import otbm  # noqa: E402

THINGS = os.path.join(ROOT, 'data', 'things', '1098')
BASE_DAT = os.path.join(THINGS, 'Tibia.antes-itens.dat')
BASE_SPR = os.path.join(THINGS, 'Tibia.antes-itens.spr')
OUT_DAT = os.path.join(THINGS, 'Tibia.dat.novo')
OUT_SPR = os.path.join(THINGS, 'Tibia.spr.novo')
OTB = os.path.join(SERVER, 'data', 'items', 'items.otb')
OTB_BASE = os.path.join(SERVER, 'data', 'items', 'items.antes-itens.otb')
ITEMS_XML = os.path.join(SERVER, 'data', 'items', 'items.xml')
LIST = os.path.join(HERE, 'items.json')

MARK_BEGIN = '\t<!-- ITENS-NOVOS: gerado por client/tools/pokesprites/import_items.py, nao edite a mao -->\n'
MARK_END = '\t<!-- ITENS-NOVOS fim -->\n'

# atributos do .dat 10.98 (código no arquivo)
DAT_CONTAINER, DAT_NOT_WALKABLE, DAT_NOT_MOVEABLE, DAT_NOT_PATHABLE, DAT_PICKUPABLE = 4, 12, 13, 15, 17
# items.otb: grupo do nó e flags
OTB_GROUP_NONE, OTB_GROUP_CONTAINER = 0, 2
OTB_ATTR_SERVERID, OTB_ATTR_CLIENTID = 0x10, 0x11
FLAG_BLOCK_SOLID, FLAG_BLOCK_PATHFIND = 1 << 0, 1 << 2
FLAG_PICKUPABLE, FLAG_MOVEABLE, FLAG_ANIMATION = 1 << 5, 1 << 6, 1 << 24


def scan(data):
    """(quantidade de itens, fim dos itens, cabeçalho de animador de um item animado existente)."""
    r = Reader(data)
    r.u32()
    nitems = r.u16()
    r.u16(); r.u16(); r.u16()
    keep = {}
    for _ in range(100, nitems + 1):
        skip_attrs(r)
        skip_frames(r, False, keep)
    return nitems, r.p, keep['animator']


def otb_server_id(node):
    i = node.data.find(bytes([OTB_ATTR_SERVERID, 2, 0]), 4)
    return struct.unpack_from('<H', node.data, i + 3)[0] if i >= 0 else 0


def main():
    swap = '--trocar' in sys.argv
    if not os.path.exists(BASE_DAT):
        shutil.copyfile(os.path.join(THINGS, 'Tibia.dat'), BASE_DAT)
        shutil.copyfile(os.path.join(THINGS, 'Tibia.spr'), BASE_SPR)
        print('originais guardados em Tibia.antes-itens.dat|spr')
    if not os.path.exists(OTB_BASE):
        shutil.copyfile(OTB, OTB_BASE)
        print('items.otb original guardado em items.antes-itens.otb')

    items = json.load(open(LIST, encoding='utf-8'))
    base_dat = open(BASE_DAT, 'rb').read()
    nitems, items_end, animator_head = scan(base_dat)
    spr = open(BASE_SPR, 'rb').read()
    sig, count = struct.unpack_from('<II', spr, 0)
    ident, root = otbm.read(OTB_BASE)
    first_server = max(otb_server_id(n) for n in root.children) + 1

    blobs = []  # sprites novos, na ordem
    things = bytearray()
    for index, item in enumerate(items):
        img = Image.open(os.path.join(ROOT, item['png'])).convert('RGBA')
        if img.width != SIZE or img.height % SIZE:
            raise SystemExit('%s: precisa ter %d px de largura e altura múltipla de %d' % (item['png'], SIZE, SIZE))
        phases = img.height // SIZE
        sprite_ids = []
        for p in range(phases):
            blob = encode_sprite(img.crop((0, p * SIZE, SIZE, (p + 1) * SIZE)))
            if blob is None:
                sprite_ids.append(0)
            else:
                blobs.append(blob)
                sprite_ids.append(count + len(blobs))
        if item.get('container'):
            things.append(DAT_CONTAINER)
        if item.get('fixed'):
            things += bytes([DAT_NOT_WALKABLE, DAT_NOT_MOVEABLE, DAT_NOT_PATHABLE])
        else:
            things.append(DAT_PICKUPABLE)
        things.append(0xFF)
        things += bytes([1, 1, 1, 1, 1, 1, phases])  # 1x1, 1 camada, sem padrões, quadros
        if phases > 1:
            things += animator_head
            for _ in range(phases):
                things += struct.pack('<II', item['duration'], item['duration'])
        things += struct.pack('<%dI' % phases, *sprite_ids)
        item['clientId'] = nitems + index + 1
        item['serverId'] = first_server + index
        item['frames'] = phases

    dat = bytearray(base_dat[:items_end]) + things + base_dat[items_end:]
    struct.pack_into('<H', dat, 4, nitems + len(items))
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

    # items.otb: os itens novos no fim
    for item in items:
        if item.get('fixed'):
            flags = FLAG_BLOCK_SOLID | FLAG_BLOCK_PATHFIND
        else:
            flags = FLAG_PICKUPABLE | FLAG_MOVEABLE
        flags |= FLAG_ANIMATION if item['frames'] > 1 else 0
        node = otbm.Node(OTB_GROUP_CONTAINER if item.get('container') else OTB_GROUP_NONE)
        node.data += struct.pack('<I', flags)
        node.data += struct.pack('<BHH', OTB_ATTR_SERVERID, 2, item['serverId'])
        node.data += struct.pack('<BHH', OTB_ATTR_CLIENTID, 2, item['clientId'])
        root.children.append(node)
    otbm.write(OTB, ident, root)

    # items.xml: bloco gerado antes do </items>
    raw = open(ITEMS_XML, 'rb').read()
    crlf = b'\r\n' in raw
    xml = raw.decode('latin-1').replace('\r\n', '\n')
    xml = re.sub(re.escape(MARK_BEGIN) + r'.*?' + re.escape(MARK_END), '', xml, flags=re.S)
    block = [MARK_BEGIN]
    for item in items:
        article = 'an' if item['name'][0] in 'aeiou' else 'a'
        block.append('\t<item id="%d" article="%s" name="%s">\n' % (item['serverId'], article, item['name']))
        if item.get('weight'):
            block.append('\t\t<attribute key="weight" value="%d" />\n' % item['weight'])
        if item.get('container'):
            block.append('\t\t<attribute key="containerSize" value="%d" />\n' % item['container'])
        for key, value in item.get('attributes', {}).items():
            block.append('\t\t<attribute key="%s" value="%s" />\n' % (key, value))
        block.append('\t</item>\n')
    block.append(MARK_END)
    xml = xml.replace('</items>', ''.join(block) + '</items>')
    if crlf:
        xml = xml.replace('\n', '\r\n')
    open(ITEMS_XML, 'wb').write(xml.encode('latin-1'))

    json.dump(items, open(LIST, 'w', encoding='utf-8'), ensure_ascii=False, indent=2)
    print('itens: %d no dat (%d novos), %d sprites novos' % (nitems + len(items), len(items), len(blobs)))
    for item in items:
        print('  server %d / client %d  %s (%d quadros de %d ms)' % (
            item['serverId'], item['clientId'], item['name'], item['frames'], item['duration']))
    if swap:
        os.replace(OUT_DAT, os.path.join(THINGS, 'Tibia.dat'))
        os.replace(OUT_SPR, os.path.join(THINGS, 'Tibia.spr'))
        print('Tibia.dat|spr trocados')


if __name__ == '__main__':
    main()
