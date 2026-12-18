"""Gera os equipamentos de Pokémon (sets e tesouros da base de origem) como ITENS NOVOS no servidor.

Fonte: client/tools/pokesprites/equipments.json (transcrito da janela Equipamentos da base de origem; sourceItemId = id do item
no .dat da base de origem, achado comparando o ícone com as sprites). Cada peça com sourceItemId vira um item novo:
  - data/items/items.otb   nó novo no fim (server id a partir de SERVER_BASE, client id logo depois dos itens do .dat)
  - data/items/items.xml   bloco entre os marcadores EQUIP-ITEMS (nome, peso)
  - data/scripts/lib/pokemon_sets.lua   POKEMON_SETS (sets, peças, status, drop) e POKEMON_SET_PIECES (item -> peça)
  - client/tools/pokesprites/equipment_items.json   server id, client id e item da base de origem de cada peça, para o
    client/tools/pokesprites/import_equipments.py colocar as sprites no .dat/.spr do client
A primeira execução guarda items.antes-equip.otb e todas partem dele (e o client parte do Tibia.antes-equip.dat), então
dá para rodar de novo sem duplicar nada.

Uso (na pasta server/):  python tools/equipments/generate_equipments.py
"""
import json
import os
import re
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SERVER = os.path.abspath(os.path.join(HERE, '..', '..'))
CLIENT = os.path.abspath(os.path.join(SERVER, '..', 'client'))
sys.path.insert(0, os.path.join(SERVER, 'tools', 'mapgen'))
import otbm  # noqa: E402

SOURCE = os.path.join(CLIENT, 'tools', 'pokesprites', 'equipments.json')
OUT_ITEMS = os.path.join(CLIENT, 'tools', 'pokesprites', 'equipment_items.json')
OTB = os.path.join(SERVER, 'data', 'items', 'items.otb')
OTB_BASE = os.path.join(SERVER, 'data', 'items', 'items.antes-equip.otb')
ITEMS_XML = os.path.join(SERVER, 'data', 'items', 'items.xml')
LUA = os.path.join(SERVER, 'data', 'scripts', 'lib', 'pokemon_sets.lua')
DAT = os.path.join(CLIENT, 'data', 'things', '1098', 'Tibia.dat')
DAT_BASE = os.path.join(CLIENT, 'data', 'things', '1098', 'Tibia.antes-equip.dat')

SERVER_BASE = 30001
WEIGHT = 20
MARK_BEGIN = '\t<!-- EQUIP-ITEMS: gerado por tools/equipments/generate_equipments.py, não edite à mão -->\n'
MARK_END = '\t<!-- EQUIP-ITEMS fim -->\n'

OTB_ATTR_SERVERID, OTB_ATTR_CLIENTID = 0x10, 0x11
FLAG_USEABLE, FLAG_PICKUPABLE, FLAG_MOVEABLE, FLAG_STACKABLE = 1 << 4, 1 << 5, 1 << 6, 1 << 7
FLAG_ANIMATION, FLAG_FORCEUSE = 1 << 24, 1 << 26
# atributos do .dat (enum do client, ThingAttr) que mudam o protocolo e precisam bater com as flags do items.otb:
# item animado (mais de uma fase) manda 1 byte de fase; empilhável manda a quantidade; "usar com" muda o uso
ATTR_FORCEUSE, ATTR_STACKABLE, ATTR_MULTIUSE = 6, 5, 7
sys.path.insert(0, os.path.join(CLIENT, 'tools', 'pokesprites'))
import import_equipments as client_tool  # noqa: E402  (lê o .dat da base de origem)

SLOTS = {'capacete': 'helmet', 'armadura': 'armor', 'botas': 'boots', 'arma': 'weapon', 'arma (r)': 'weapon',
         'escudo': 'shield'}
STATS = {'ATK': 'atk', 'DEF': 'def', 'HP': 'hp', 'Atk Speed': 'speed', 'SPD': 'speed'}
TYPES = {'ice': 'ice', 'fire': 'fire', 'water': 'water', 'grass': 'grass', 'electric': 'electric',
         'psychic': 'psychic', 'dragon': 'dragon', 'fight': 'fighting', 'fighting': 'fighting', 'fairy': 'fairy',
         'steel': 'steel', 'bug': 'bug', 'normal': 'normal', 'ghost': 'ghost', 'dark': 'dark', 'rock': 'rock',
         'ground': 'ground', 'poison': 'poison', 'flying': 'flying', 'flyng': 'flying'}


# passivas da base de origem: cada nome vira o golpe de mesmo nome em pokemon_moves.lua ou em pokemon_moves_equip.lua (os
# golpes próprios das peças: Hakai, Articuno Glacie, Reflect...); os que sobram usam um golpe parecido daqui
PASSIVE_ALIASES = {
    'mega absorb': 'pk_absorb', 'softboiled': 'pk_recover', 'focus energy': 'pk_bulk_up',
}
# chance e recarga das passivas "sorteada entre" (a base de origem não mostra)
RANDOM_PASSIVE = {'trigger': 'attack', 'chance': 10, 'cooldown': 4000}
MOVES_FILES = [os.path.join(SERVER, 'data', 'scripts', 'lib', name)
               for name in ('pokemon_moves.lua', 'pokemon_moves_equip.lua')]


def load_move_names():
    names = {}
    for path in MOVES_FILES:
        text = open(path, encoding='utf-8').read()
        for m in re.finditer(r'(?:POKEMON_MOVES|M)\["([^"]+)"\]\s*=\s*\{\s*name\s*=\s*"([^"]+)"', text):
            names[m.group(2).lower()] = m.group(1)
    return names


def parse_passive(text, move_names):
    """'Hakai (21% ao causar dano, recarga 2s)' -> { moves, trigger (attack/hit), chance, cooldown ms }"""
    if not text:
        return None

    def move_id(name):
        key = name.strip().lower()
        return move_names.get(key) or PASSIVE_ALIASES.get(key)

    m = re.match(r'\s*(.+?)\s*\((\d+)% ao (causar|receber) dano, recarga (\d+(?:[.,]\d+)?)s\)', text)
    if m:
        move = move_id(m.group(1))
        if not move:
            return None
        return {'moves': [move], 'trigger': 'attack' if m.group(3) == 'causar' else 'hit',
                'chance': int(m.group(2)), 'cooldown': int(float(m.group(4).replace(',', '.')) * 1000)}
    m = re.match(r'\s*Passiva sorteada entre:\s*(.+)', text)
    if m:
        moves = [move_id(n) for n in m.group(1).split(',')]
        moves = [x for x in moves if x]
        if moves:
            return dict(RANDOM_PASSIVE, moves=moves)
    return None


def tier_of(level):
    # nível do set na base de origem -> tier (POKEMON_TIERS: Comum, Incomum, Raro, Épico, Lendário, Mítico)
    if level is None or level <= 80:
        return 1
    if level <= 150:
        return 2
    if level <= 165:
        return 3
    if level <= 200:
        return 4
    if level <= 220:
        return 5
    return 6


def parse_full(text):
    """Bônus do set completo -> efeitos que o Domador aplica; o que não for reconhecido fica só como texto."""
    effects = []
    for line in (text or '').split('\n'):
        m = re.search(r'(\d+)%\+?\s*(?:de\s+)?(?:DMG|Dano)\s+([A-Za-z]+)', line, re.I)
        if m and m.group(2).lower() in TYPES:
            effects.append({'kind': 'type', 'type': TYPES[m.group(2).lower()], 'value': int(m.group(1))})
            continue
        m = re.search(r'(\d+)%\+?\s*DMG em golpes Super Efetivos', line, re.I)
        if m:
            effects.append({'kind': 'superEffective', 'value': int(m.group(1))})
            continue
        m = re.search(r'(\d+)% Redu\S* de Dano (Special|Physical)', line, re.I)
        if m:
            effects.append({'kind': 'guard', 'category': m.group(2).lower(), 'value': int(m.group(1))})
    return effects


def parse_drop(source):
    if not source:
        return None
    m = re.search(r'tipo\s+([A-Za-z]+)', source)
    if m and m.group(1).lower() in TYPES:
        return {'types': [TYPES[m.group(1).lower()]]}
    m = re.search(r'(?:World Boss|Daily|Derrotando)\s+([A-Za-z][\w\- ]*)', source)
    if m:
        return {'species': [m.group(1).strip().lower()]}
    m = re.match(r'([A-Za-z]+)\s+Blackzone', source)
    if m:
        return {'species': [m.group(1).lower()]}
    return None


def parse_elemental(text):
    m = re.search(r'\+?(\d+)%\s*([A-Za-z]+)', text or '')
    if m and m.group(2).lower() in TYPES:
        return {'type': TYPES[m.group(2).lower()], 'value': int(m.group(1))}
    return None


def lua(value, indent=''):
    if value is None:
        return 'nil'
    if isinstance(value, bool):
        return 'true' if value else 'false'
    if isinstance(value, (int, float)):
        return str(value)
    if isinstance(value, str):
        return '"' + value.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
    if isinstance(value, list):
        return '{ ' + ', '.join(lua(v) for v in value) + ' }'
    if isinstance(value, dict):
        return '{ ' + ', '.join('%s = %s' % (k if re.match(r'^[A-Za-z_]\w*$', k) else '["%s"]' % k, lua(v))
                                for k, v in value.items() if v is not None) + ' }'
    raise TypeError(value)


def slug(text):
    return re.sub(r'[^a-z0-9]+', '_', text.lower()).strip('_')


def main():
    data = json.load(open(SOURCE, encoding='utf-8'))
    move_names = load_move_names()
    print('lendo o dat da base de origem...')
    pk_items = client_tool.load_source_items()
    no_passive = []
    if not os.path.exists(OTB_BASE):
        shutil.copyfile(OTB, OTB_BASE)
        print('items.otb original guardado em items.antes-equip.otb')
    dat_path = DAT_BASE if os.path.exists(DAT_BASE) else DAT
    client_base = struct.unpack_from('<H', open(dat_path, 'rb').read(6), 4)[0]

    # uma entrada por peça (nome) com sprite na base de origem
    pieces, by_name, skipped = [], {}, []
    sets = []
    for entry in data:
        set_pieces = []
        for p in entry.get('pieces') or []:
            name = p.get('name')
            slot = SLOTS.get((p.get('slot') or '').lower())
            if not name or not slot or not p.get('sourceItemId'):
                skipped.append('%s / %s' % (entry['set'], name))
                continue
            key = name.lower()
            if key not in by_name:
                item = {
                    'name': name, 'slot': slot, 'sourceItemId': p['sourceItemId'],
                    'serverId': SERVER_BASE + len(pieces), 'clientId': client_base + 1 + len(pieces),
                    'stats': {STATS[k]: v for k, v in (p.get('stats') or {}).items() if k in STATS},
                    'elemental': parse_elemental(p.get('elemental')), 'elementalText': p.get('elemental'),
                    'passive': p.get('passive'), 'extra': p.get('extra'),
                    'passiveCast': parse_passive(p.get('passive'), move_names),
                }
                if p.get('passive') and not item['passiveCast']:
                    no_passive.append('%s (%s)' % (name, p.get('passive')))
                by_name[key] = item
                pieces.append(item)
            set_pieces.append(by_name[key])
        if not set_pieces:
            continue
        category = 'treasure' if 'esouro' in (entry.get('category') or '') else 'set'
        level = entry.get('level')
        sets.append({
            'id': slug(entry['set']), 'name': entry['set'], 'category': category, 'level': level,
            'tier': tier_of(level), 'source': entry.get('source'),
            'fullText': entry.get('fullSetBonus') if entry.get('fullSetBonus') not in (None, '?') else None,
            'full': parse_full(entry.get('fullSetBonus')), 'drop': parse_drop(entry.get('source')),
            'pieces': [p['serverId'] for p in set_pieces],
        })

    # items.otb: os itens novos no fim
    ident, root = otbm.read(OTB_BASE)
    for p in pieces:
        attrs, frames, _ = pk_items[p['sourceItemId']]
        enums = {e for e, _ in attrs}
        flags = FLAG_PICKUPABLE | FLAG_MOVEABLE
        if frames['phases'] > 1:
            flags |= FLAG_ANIMATION
        if ATTR_STACKABLE in enums:
            flags |= FLAG_STACKABLE
        if ATTR_MULTIUSE in enums:
            flags |= FLAG_USEABLE
        if ATTR_FORCEUSE in enums:
            flags |= FLAG_FORCEUSE
        node = otbm.Node(0)
        node.data += struct.pack('<I', flags)
        node.data += struct.pack('<BHH', OTB_ATTR_SERVERID, 2, p['serverId'])
        node.data += struct.pack('<BHH', OTB_ATTR_CLIENTID, 2, p['clientId'])
        root.children.append(node)
    otbm.write(OTB, ident, root)

    # items.xml: bloco gerado antes do </items>
    raw = open(ITEMS_XML, 'rb').read()
    crlf = b'\r\n' in raw
    xml = raw.decode('latin-1').replace('\r\n', '\n')
    xml = re.sub(re.escape(MARK_BEGIN) + r'.*?' + re.escape(MARK_END), '', xml, flags=re.S)
    block = [MARK_BEGIN]
    for p in pieces:
        name = p['name'].lower().encode('latin-1', 'replace').decode('latin-1').replace('"', "'")
        block.append('\t<item id="%d" article="a" name="%s">\n' % (p['serverId'], name))
        block.append('\t\t<attribute key="weight" value="%d" />\n' % WEIGHT)
        block.append('\t</item>\n')
    block.append(MARK_END)
    xml = xml.replace('</items>', ''.join(block) + '</items>')
    if crlf:
        xml = xml.replace('\n', '\r\n')
    open(ITEMS_XML, 'wb').write(xml.encode('latin-1'))

    # lib/pokemon_sets.lua
    out = ['-- Sets e tesouros de equipamento do Pokémon (da base de origem). GERADO por tools/equipments/generate_equipments.py a partir de',
           '-- client/tools/pokesprites/equipments.json: não edite à mão, mude o JSON ou o gerador e rode de novo.',
           '-- stats em % (atk = Atk e Sp. Atk, def = Def e Sp. Def, hp, speed); elemental = % a mais nos golpes do tipo;',
           '-- full = efeitos do set completo (type, superEffective, guard) e fullText o texto da base de origem; drop = de quem cai.',
           '-- As regras ficam em lib/pokemon_build.lua.', '', 'POKEMON_EQUIP_ITEMS = {']
    for p in pieces:
        out.append('\t[%d] = %s,' % (p['serverId'], lua({
            'name': p['name'], 'slot': p['slot'], 'stats': p['stats'], 'elemental': p['elemental'],
            'elementalText': p['elementalText'], 'passive': p['passive'], 'passiveCast': p['passiveCast'],
            'extra': ' / '.join(p['extra']) if isinstance(p['extra'], list) else p['extra']})))
    out.append('}')
    out.append('')
    out.append('POKEMON_SETS = {')
    for s in sets:
        out.append('\t%s,' % lua(s))
    out.append('}')
    out.append('')
    out.append('-- item -> { set, piece }: um item pode estar em mais de um set (o primeiro vale)')
    out.append('POKEMON_SET_PIECES = {}')
    out.append('for _, set in ipairs(POKEMON_SETS) do')
    out.append('\tfor _, itemId in ipairs(set.pieces) do')
    out.append('\t\tif not POKEMON_SET_PIECES[itemId] then')
    out.append('\t\t\tPOKEMON_SET_PIECES[itemId] = { set = set, piece = POKEMON_EQUIP_ITEMS[itemId], slot = POKEMON_EQUIP_ITEMS[itemId].slot }')
    out.append('\t\tend')
    out.append('\tend')
    out.append('end')
    open(LUA, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')

    json.dump([{'name': p['name'], 'serverId': p['serverId'], 'clientId': p['clientId'],
                'sourceItemId': p['sourceItemId']} for p in pieces], open(OUT_ITEMS, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('%d itens novos (server %d-%d, client %d-%d), %d sets/tesouros' % (
        len(pieces), pieces[0]['serverId'], pieces[-1]['serverId'], pieces[0]['clientId'], pieces[-1]['clientId'],
        len(sets)))
    if no_passive:
        print('passivas sem golpe (ficam só no texto): ' + ', '.join(no_passive))
    if skipped:
        print('sem sprite importada (ficaram de fora): ' + ', '.join(skipped))


if __name__ == '__main__':
    main()
