"""Cadastra Pokémon no Domador a partir da PokeAPI (https://pokeapi.co).

Gera:
  data/scripts/lib/tamer_pokemon.lua   espécies (atributos, tipos, golpes, habilidades, evoluções)
  data/monster/pokemon/<nome>.xml      monstro base de cada espécie (o Domador usa vida e aparência dele)
  data/monster/monsters.xml            bloco entre os marcadores "pokemon (gerado)"

O client não tem sprites de Pokémon: cada um usa a aparência de um monstro do Tibia parecido
(LOOK_BY_TYPE e LOOK_OVERRIDE). Para trocar por um sprite próprio, mude o look no XML gerado
ou o LOOK_OVERRIDE aqui e rode de novo.

Uso (na pasta server/):  python tools/pokeapi/generate_pokemon.py
As respostas da PokeAPI ficam em tools/pokeapi/cache/ para não baixar de novo.
"""
import json
import os
import re
import sys
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
DATA = os.path.join(ROOT, 'data')
CACHE = os.path.join(os.path.dirname(__file__), 'cache')
API = 'https://pokeapi.co/api/v2/'

# geração 1 inteira + os lendários/míticos dos banners
IDS = list(range(1, 152)) + [249, 250, 251, 384, 385]

# tipo da PokeAPI -> tipo do Domador (TAMER_TYPES)
TYPE_MAP = {
    'normal': 'normal', 'fighting': 'normal', 'flying': 'normal', 'steel': 'normal',
    'fire': 'fogo', 'dragon': 'fogo',
    'water': 'gelo', 'ice': 'gelo',
    'electric': 'energia',
    'grass': 'terra', 'poison': 'terra', 'ground': 'terra', 'rock': 'terra', 'bug': 'terra',
    'psychic': 'sagrado', 'fairy': 'sagrado',
    'ghost': 'trevas', 'dark': 'trevas',
}

# golpes (TAMER_MOVES) por tipo da PokeAPI, do mais fraco ao mais forte
MOVES_BY_TYPE = {
    'normal': ['mordida', 'garra_feroz', 'furia_selvagem'],
    'fighting': ['pancada_sismica', 'garra_feroz', 'furia_selvagem'],
    'flying': ['garra_feroz', 'pedrada', 'tempestade'],
    'steel': ['endurecer', 'pedra_afiada', 'pancada_sismica'],
    'fire': ['brasa', 'sopro_de_fogo', 'erupcao'],
    'dragon': ['garra_feroz', 'sopro_de_fogo', 'erupcao'],
    'water': ['estilhaco_de_gelo', 'sopro_glacial', 'nevasca'],
    'ice': ['estilhaco_de_gelo', 'sopro_glacial', 'nevasca'],
    'electric': ['faisca', 'trovao', 'tempestade'],
    'grass': ['teia', 'ferroada', 'terremoto'],
    'poison': ['ferroada', 'pedra_afiada', 'terremoto'],
    'ground': ['pedra_afiada', 'pancada_sismica', 'terremoto'],
    'rock': ['pedrada', 'pedra_afiada', 'terremoto'],
    'bug': ['teia', 'ferroada', 'pedra_afiada'],
    'psychic': ['luz_sagrada', 'faisca', 'julgamento'],
    'fairy': ['luz_sagrada', 'recuperar', 'julgamento'],
    'ghost': ['toque_sombrio', 'drenar_vida', 'ceifar'],
    'dark': ['mordida', 'drenar_vida', 'ceifar'],
}

# habilidade (TAMER_ABILITIES) pelo tipo principal e pelo maior atributo base
ABILITY_BY_TYPE = {
    'fire': 'corpo_igneo', 'water': 'corpo_gelido', 'ice': 'corpo_gelido', 'electric': 'condutor',
    'grass': 'raizes', 'ground': 'raizes', 'poison': 'toxina', 'bug': 'toxina',
    'psychic': 'aura_sagrada', 'fairy': 'aura_sagrada', 'ghost': 'sanguessuga', 'dark': 'sanguessuga',
    'normal': 'ferocidade', 'fighting': 'ferocidade', 'dragon': 'ferocidade',
    'rock': 'carapaca', 'steel': 'carapaca', 'flying': 'esquiva',
}
ABILITY_BY_STAT = {
    'hp': 'regeneracao', 'atk': 'furia', 'def': 'couro_grosso',
    'spatk': 'olho_critico', 'spdef': 'carapaca', 'speed': 'pes_ligeiros',
}

# pedras da PokeAPI -> pedras do Domador (TAMER.items, kind = "stone"); as do Eevee ficam distintas
STONES = {
    'fire-stone': 9980,     # Cristal do Poder
    'thunder-stone': 9941,  # Cristal do Foco
    'moon-stone': 9941,
    'water-stone': 9942,    # Cristal do Equilíbrio
    'leaf-stone': 9942,
}
TRADE_LEVEL = 38  # evolução por troca vira evolução por nível

STAT_KEYS = {'hp': 'hp', 'attack': 'atk', 'defense': 'def', 'special-attack': 'spatk',
             'special-defense': 'spdef', 'speed': 'speed'}

# aparência: monstro do Tibia por tipo principal e tamanho (P: até 0,7 m, M: até 1,5 m, G: maior)
LOOK_BY_TYPE = {
    'normal': ('Rabbit', 'Dog', 'Bear'),
    'fighting': ('Sibang', 'Monk', 'Minotaur'),
    'flying': ('Parrot', 'Seagull', 'Terror Bird'),
    'steel': ('Worker Golem', 'Worker Golem', 'Ice Golem'),
    'fire': ('Dragon Hatchling', 'Thornfire Wolf', 'Dragon'),
    'dragon': ('Dragonling', 'Wyvern', 'Dragon Lord'),
    'water': ('Toad', 'Quara Hydromancer', 'Sea Serpent'),
    'ice': ('Penguin', 'Winter Wolf', 'Frost Dragon'),
    'electric': ('Silver Rabbit', 'Energy Elemental', 'Massive Energy Elemental'),
    'grass': ('Spit Nettle', 'Carniphila', 'Haunted Treeling'),
    'poison': ('Slime', 'Bog Raider', 'Defiler'),
    'ground': ('Rotworm', 'Scarab', 'Ancient Scarab'),
    'rock': ('Earth Elemental', 'Stone Golem', 'Behemoth'),
    'bug': ('Larva', 'Wasp', 'Tarantula'),
    'psychic': ('Wisp', 'Merlkin', 'Nightmare'),
    'fairy': ('Silver Rabbit', 'Cat', 'Polar Bear'),
    'ghost': ('Ghost', 'Banshee', 'Phantasm'),
    'dark': ('Cat', 'Gnarlhound', 'Nightmare'),
}
LOOK_OVERRIDE = {
    'rattata': 'Rat', 'raticate': 'Cave Rat', 'ekans': 'Snake', 'arbok': 'Cobra',
    'zubat': 'Bat', 'golbat': 'Bat', 'meowth': 'Cat', 'persian': 'Tiger',
    'growlithe': 'Thornfire Wolf', 'arcanine': 'Hellhound', 'ponyta': 'Horse', 'rapidash': 'Horse',
    'squirtle': 'Tortoise', 'wartortle': 'Thornback Tortoise', 'blastoise': 'Thornback Tortoise',
    'charmander': 'Dragon Hatchling', 'charmeleon': 'Dragonling', 'charizard': 'Dragon',
    'dratini': 'Snake', 'dragonair': 'Serpent Spawn', 'dragonite': 'Dragon',
    'krabby': 'Crab', 'kingler': 'Crab', 'onix': 'Serpent Spawn', 'gyarados': 'Sea Serpent',
    'lapras': 'Sea Serpent', 'kangaskhan': 'Kongra', 'snorlax': 'Bear', 'tauros': 'Mammoth',
    'ditto': 'Slime', 'mankey': 'Sibang', 'primeape': 'Kongra', 'spearow': 'Parrot', 'fearow': 'Terror Bird',
    'doduo': 'Chicken', 'dodrio': 'Terror Bird', 'farfetchd': 'Chicken', 'pidgey': 'Parrot',
    'lugia': 'Frost Dragon', 'ho-oh': 'Dragon Lord', 'rayquaza': 'Ghastly Dragon',
    'mewtwo': 'Juggernaut', 'mew': 'Wisp', 'celebi': 'Wisp', 'jirachi': 'Wisp',
}

# nome do monstro no jogo (ASCII, o client desenha Windows-1252)
NAME_OVERRIDE = {'nidoran-f': 'Nidoran F', 'nidoran-m': 'Nidoran M', 'mr-mime': 'Mr. Mime',
                 'farfetchd': "Farfetch'd", 'ho-oh': 'Ho-Oh'}

# TFS: elemento do ataque do monstro, efeito de distância e de área
ELEMENT = {
    'normal': None, 'fighting': None, 'flying': None, 'steel': None,
    'fire': ('fire', 'fire', 'firearea'), 'dragon': ('fire', 'fire', 'firearea'),
    'water': ('ice', 'smallice', 'iceattack'), 'ice': ('ice', 'smallice', 'iceattack'),
    'electric': ('energy', 'energy', 'energyarea'),
    'grass': ('earth', 'smallearth', 'smallplants'), 'poison': ('earth', 'poison', 'poison'),
    'ground': ('earth', 'smallearth', 'stones'), 'rock': ('earth', 'largerock', 'stones'),
    'bug': ('earth', 'poison', 'poison'),
    'psychic': ('holy', 'smallholy', 'holydamage'), 'fairy': ('holy', 'smallholy', 'holydamage'),
    'ghost': ('death', 'death', 'mortarea'), 'dark': ('death', 'death', 'mortarea'),
}


def fetch(path):
    os.makedirs(CACHE, exist_ok=True)
    key = re.sub(r'[^a-z0-9]+', '_', path.lower()).strip('_') + '.json'
    file = os.path.join(CACHE, key)
    if os.path.exists(file):
        with open(file, encoding='utf-8') as f:
            return json.load(f)
    url = path if path.startswith('http') else API + path
    req = urllib.request.Request(url, headers={'User-Agent': 'otserv-tamer-generator'})
    with urllib.request.urlopen(req, timeout=30) as r:
        data = json.loads(r.read().decode('utf-8'))
    with open(file, 'w', encoding='utf-8') as f:
        json.dump(data, f)
    return data


def display_name(slug):
    return NAME_OVERRIDE.get(slug, slug.replace('-', ' ').title())


def size_tier(height_dm):
    return 0 if height_dm <= 7 else 1 if height_dm <= 15 else 2


def wild_level(bst, legendary):
    if legendary:
        return (50, 60)
    for limit, levels in ((300, (3, 10)), (400, (10, 20)), (480, (20, 32)), (560, (30, 45))):
        if bst < limit:
            return levels
    return (45, 60)


def learnset(types, base):
    primary = MOVES_BY_TYPE[types[0]]
    second = MOVES_BY_TYPE[types[1]] if len(types) > 1 else None
    physical = base['atk'] >= base['spatk']
    utility = 'endurecer' if base['def'] >= max(base['hp'], base['spdef']) else \
        'recuperar' if base['hp'] >= base['spdef'] else 'concentracao'
    plan = [
        (1, 'investida'),
        (5, primary[0]),
        (9, second[0] if second else 'mordida'),
        (16, primary[1]),
        (22, utility),
        (30, second[1] if second else ('garra_feroz' if physical else 'concentracao')),
        (38, primary[2]),
        (48, second[2] if second else ('furia_selvagem' if physical else utility)),
    ]
    seen, moves = set(), []
    for level, move in plan:
        if move not in seen:
            seen.add(move)
            moves.append((level, move))
    return moves


def abilities(types, base):
    first = ABILITY_BY_TYPE[types[0]]
    top = max(('hp', 'atk', 'def', 'spatk', 'spdef', 'speed'), key=lambda s: base[s])
    second = ABILITY_BY_STAT[top]
    if second == first:
        second = ABILITY_BY_TYPE.get(types[1]) if len(types) > 1 else 'regeneracao'
        if second in (None, first):
            second = 'regeneracao' if first != 'regeneracao' else 'ferocidade'
    return [first, second]


def evolutions_of(chain, slug, known):
    """Evoluções diretas de 'slug' para espécies que estão no cadastro."""
    def walk(node):
        if node['species']['name'] == slug:
            return node['evolves_to']
        for child in node['evolves_to']:
            found = walk(child)
            if found is not None:
                return found
        return None

    out = []
    for nxt in walk(chain['chain']) or []:
        target = nxt['species']['name']
        if target not in known:
            continue
        for detail in nxt['evolution_details']:
            trigger = detail['trigger']['name']
            if trigger == 'level-up' and detail.get('min_level'):
                out.append({'to': target, 'level': detail['min_level']})
                break
            if trigger == 'use-item' and detail.get('item') and detail['item']['name'] in STONES:
                out.append({'to': target, 'item': STONES[detail['item']['name']]})
                break
            if trigger == 'trade':
                out.append({'to': target, 'level': TRADE_LEVEL})
                break
    return out


def read_tibia_looks():
    """nome do monstro (minúsculo) -> (look type, corpse) dos monstros que já existem."""
    looks = {}
    with open(os.path.join(DATA, 'monster', 'monsters.xml'), encoding='utf-8') as f:
        index = f.read()
    for name, file in re.findall(r'<monster name="([^"]+)" file="([^"]+)"', index):
        path = os.path.join(DATA, 'monster', file)
        if not os.path.exists(path):
            continue
        with open(path, encoding='utf-8', errors='replace') as f:
            xml = f.read()
        m = re.search(r'<look type="(\d+)"[^>]*?corpse="(\d+)"', xml)
        if m:
            looks[name.lower()] = (int(m.group(1)), int(m.group(2)))
    return looks, index


def lua_str(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def monster_xml(sp, look):
    b = sp['base']
    bst = sum(b.values())
    health = round(b['hp'] * 3 + bst * 1.2) * (2 if sp['legendary'] else 1)
    speed = 100 + b['speed']
    melee = round(b['atk'] * 0.5 + bst * 0.05)
    spell = round(b['spatk'] * 0.6 + bst * 0.06)
    armor = round(b['def'] / 6)
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<!-- gerado por tools/pokeapi/generate_pokemon.py (#{sp["dex"]} {sp["name"]}); aparência: {look[2]} -->',
        f'<monster name="{sp["name"]}" nameDescription="{("an" if sp["name"][0] in "AEIOU" else "a")} {sp["name"]}" '
        f'race="blood" experience="{sp["exp"]}" speed="{speed}">',
        f'\t<health now="{health}" max="{health}" />',
        f'\t<look type="{look[0]}" corpse="{look[1]}" />',
        '\t<targetchange interval="4000" chance="10" />',
        '\t<flags>',
        '\t\t<flag summonable="0" />', '\t\t<flag attackable="1" />', '\t\t<flag hostile="1" />',
        '\t\t<flag illusionable="0" />', '\t\t<flag convinceable="0" />', '\t\t<flag pushable="0" />',
        '\t\t<flag canpushitems="1" />', '\t\t<flag canpushcreatures="0" />',
        f'\t\t<flag targetdistance="{1 if b["atk"] >= b["spatk"] else 3}" />',
        '\t\t<flag staticattack="90" />', '\t\t<flag runonhealth="0" />',
        '\t</flags>',
        '\t<attacks>',
        f'\t\t<attack name="melee" interval="2000" min="0" max="-{melee}" />',
    ]
    element = ELEMENT[sp['pokeTypes'][0]] or (ELEMENT[sp['pokeTypes'][1]] if len(sp['pokeTypes']) > 1 else None)
    if element:
        combat, shoot, area = element
        lines += [
            f'\t\t<attack name="{combat}" interval="2000" chance="15" range="6" target="1" '
            f'min="-{spell // 2}" max="-{spell}">',
            f'\t\t\t<attribute key="shootEffect" value="{shoot}" />',
            f'\t\t\t<attribute key="areaEffect" value="{area}" />',
            '\t\t</attack>',
        ]
    lines += [
        '\t</attacks>',
        f'\t<defenses armor="{armor}" defense="{armor}" />',
        '</monster>',
        '',
    ]
    return '\n'.join(lines)


def species_lua(sp):
    b = sp['base']
    ev = ', '.join(f'{k} = {v}' for k, v in sp['evYield'].items())
    moves = ', '.join(f'{{ {lvl}, {lua_str(m)} }}' for lvl, m in sp['moves'])
    lines = [
        f'\t-- #{sp["dex"]:03d} {sp["name"]} ({"/".join(sp["pokeTypes"])}){" lendário" if sp["legendary"] else ""}',
        f'\t[{lua_str(sp["key"])}] = {{',
        f'\t\tdex = {sp["dex"]}, pokemon = true,',
        f'\t\ttypes = {{ {", ".join(lua_str(t) for t in sp["types"])} }}, '
        f'base = {{ hp = {b["hp"]}, atk = {b["atk"]}, def = {b["def"]}, spatk = {b["spatk"]}, '
        f'spdef = {b["spdef"]}, speed = {b["speed"]} }},',
        f'\t\tcatchRate = {sp["catchRate"]}, wildLevel = {{ {sp["wild"][0]}, {sp["wild"][1]} }}, '
        f'abilities = {{ {", ".join(lua_str(a) for a in sp["abilities"])} }}, evYield = {{ {ev} }},',
        f'\t\tmoves = {{ {moves} }},',
    ]
    if sp['evolutions']:
        evo = ', '.join('{ to = %s, %s }' % (lua_str(e['to']), f'level = {e["level"]}' if 'level' in e
                        else f'item = {e["item"]}') for e in sp['evolutions'])
        lines.append(f'\t\tevolutions = {{ {evo} }},')
    lines.append('\t},')
    return '\n'.join(lines)


def main():
    looks, index = read_tibia_looks()
    raw = []
    for i, dex in enumerate(IDS, 1):
        sys.stdout.write(f'\rPokeAPI {i}/{len(IDS)}')
        sys.stdout.flush()
        poke = fetch(f'pokemon/{dex}')
        species = fetch(f'pokemon-species/{dex}')
        chain = fetch(species['evolution_chain']['url'])
        raw.append((dex, poke, species, chain))
    print()

    slugs = {species['name'] for _, _, species, _ in raw}
    tibia_names = {n.lower() for n in re.findall(r'<monster name="([^"]+)"', index.split('<!-- pokemon (gerado) -->')[0])}
    result = []
    for dex, poke, species, chain in raw:
        slug = species['name']
        name = display_name(slug)
        key = name.lower()
        if key in tibia_names:
            sys.exit(f'{name}: já existe um monstro do Tibia com esse nome')
        poke_types = [t['type']['name'] for t in sorted(poke['types'], key=lambda t: t['slot'])]
        types = []
        for t in poke_types:
            if TYPE_MAP[t] not in types:
                types.append(TYPE_MAP[t])
        base = {STAT_KEYS[s['stat']['name']]: s['base_stat'] for s in poke['stats']}
        legendary = species['is_legendary'] or species['is_mythical']
        ev_yield = {STAT_KEYS[s['stat']['name']]: s['effort'] for s in poke['stats'] if s['effort'] > 0}

        # aparência: override por espécie; senão tipo (voador normal usa pássaro) e tamanho
        look_type = poke_types[0]
        if look_type == 'normal' and 'flying' in poke_types:
            look_type = 'flying'
        look_name = LOOK_OVERRIDE.get(slug) or LOOK_BY_TYPE[look_type][size_tier(poke['height'])]
        if look_name.lower() not in looks:
            sys.exit(f'{name}: monstro de aparência "{look_name}" não existe no monsters.xml')
        look = (*looks[look_name.lower()], look_name)

        result.append({
            'dex': dex, 'slug': slug, 'name': name, 'key': key, 'pokeTypes': poke_types, 'types': types,
            'base': base, 'legendary': legendary, 'catchRate': species['capture_rate'],
            'wild': wild_level(sum(base.values()), legendary), 'abilities': abilities(poke_types, base),
            'evYield': ev_yield, 'moves': learnset(poke_types, base),
            'evolutions': [{**e, 'to': display_name(e['to']).lower()} for e in evolutions_of(chain, slug, slugs)],
            'exp': (poke['base_experience'] or 60) * 2, 'look': look,
        })

    # espécies
    out = [
        '-- Pokémon do Domador. GERADO por tools/pokeapi/generate_pokemon.py a partir da PokeAPI: não edite à mão,',
        '-- mude o gerador e rode de novo. Os campos são os mesmos de TAMER_SPECIES (ver tamer_data.lua);',
        '-- dex = número da Pokédex, pokemon = true separa estas espécies dos monstros do Tibia.',
        '-- O monstro base de cada um fica em data/monster/pokemon/.',
        '',
        'local POKEMON = {',
    ]
    out += [species_lua(sp) for sp in result]
    out += ['}', '', 'for key, species in pairs(POKEMON) do', '\tTAMER_SPECIES[key] = species', 'end', '']
    with open(os.path.join(DATA, 'scripts', 'lib', 'tamer_pokemon.lua'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out))

    # monstros
    folder = os.path.join(DATA, 'monster', 'pokemon')
    os.makedirs(folder, exist_ok=True)
    for old in os.listdir(folder):
        if old.endswith('.xml'):
            os.remove(os.path.join(folder, old))
    entries = []
    for sp in result:
        file = re.sub(r'[^a-z0-9]+', '_', sp['slug']).strip('_') + '.xml'
        with open(os.path.join(folder, file), 'w', encoding='utf-8', newline='\n') as f:
            f.write(monster_xml(sp, sp['look']))
        entries.append(f'\t<monster name="{sp["name"]}" file="pokemon/{file}" />')

    block = '\t<!-- pokemon (gerado) -->\n' + '\n'.join(entries) + '\n\t<!-- /pokemon (gerado) -->\n'
    index = re.sub(r'\t<!-- pokemon \(gerado\) -->.*?<!-- /pokemon \(gerado\) -->\n', '', index, flags=re.S)
    index = index.replace('</monsters>', block + '</monsters>')
    with open(os.path.join(DATA, 'monster', 'monsters.xml'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(index)

    print(f'{len(result)} Pokémon gerados')


if __name__ == '__main__':
    main()
