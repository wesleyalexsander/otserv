"""Cadastra Pokémon no Domador a partir da PokeAPI (https://pokeapi.co).

Espécies:
  - as de IDS (a geração 1 e os lendários dos banners; os nomes delas não mudam, as esferas guardam a espécie pelo nome)
  - todas as espécies reais e formas de Alola do pokelooktypes.lua da base de origem (client/modules/gamelib), com o nome de lá
  - os customizados da base de origem (eventos e fusões): herdam tipo, atributos e golpes de um Pokémon base (tirando prefixos e
    sufixos como Christmas, Undead, Monster, X/Y; senão CUSTOM_BASE), sem evolução, com o sprite próprio
  - as versões Shiny da base de origem: herdam tudo do Pokémon (ou customizado) normal, com o sprite Shiny
  - as Mega da base de origem: tipos e atributos da forma Mega da PokeAPI (charizard-mega-x...), com o sprite Mega; sem a forma
    na PokeAPI, herdam do Pokémon normal

Golpes: os reais de cada Pokémon (os que ele aprende por nível na geração mais nova da PokeAPI), até MAX_MOVES,
convertidos para o Domador (ver game_move). Os customizados usam os golpes do base e, se aparecerem no
PokedexTierList.lua da base de origem, o tipo de lá.

Gera:
  data/scripts/lib/pokemon_species.lua   espécies (atributos, tipos, golpes, habilidades, evoluções)
  data/scripts/lib/pokemon_moves.lua  golpes reais convertidos (entram em POKEMON_MOVES)
  data/monster/pokemon/<nome>.xml      monstro base de cada espécie (o Domador usa vida e aparência dele)
  data/monster/monsters.xml            bloco entre os marcadores "pokemon (gerado)"
  data/scripts/lib/pokemon_looks.lua     aparências de cada espécie (forma normal + addons), para o Set Addon
  data/scripts/lib/pokemon_species_abilities.lua  habilidades reais (PokeAPI), cada uma com um efeito do Domador

Habilidades: as reais de cada Pokémon (as normais e a oculta). Cada criatura nasce com uma delas (Pokemon.newCreature);
o efeito no combate é um dos de POKEMON_ABILITIES (ver ability_effect).

Aparência: o sprite do Pokémon importado da base de origem (client/modules/gamelib/pokelooktypes.lua, gerado por
client/tools/pokesprites/import_outfits.py; o primeiro looktype da lista é a forma normal). Quem não estiver lá usa
a aparência de um monstro do Tibia parecido (LOOK_BY_TYPE e LOOK_OVERRIDE). O corpo continua o do monstro do Tibia.

Uso (na pasta server/):  python tools/pokeapi/generate_pokemon.py
  --aparencia  só troca o <look> dos XMLs que já existem pelo sprite importado (sem PokeAPI e sem mexer nas
               espécies); serve para depois de importar ou reimportar os sprites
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

# tipo da PokeAPI -> tipo do Domador (POKEMON_TYPES): são os 18 tipos Pokémon, com o mesmo nome
TYPE_MAP = {t: t for t in ('normal', 'fire', 'water', 'electric', 'grass', 'ice', 'fighting', 'poison', 'ground',
                           'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark', 'steel', 'fairy')}

# golpes (POKEMON_MOVES) por tipo da PokeAPI, do mais fraco ao mais forte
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

# habilidade (POKEMON_ABILITIES) pelo tipo principal e pelo maior atributo base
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

# pedras da PokeAPI -> itens do Domador (POKEMON.items, kind = "stone"), uma por pedra real
STONES = {
    'fire-stone': 9980,     # Fire Stone (crystal of power)
    'thunder-stone': 9941,  # Thunder Stone (crystal of focus)
    'water-stone': 9942,    # Water Stone (crystal of balance)
    'leaf-stone': 2155,     # Leaf Stone (green gem)
    'moon-stone': 2150,     # Moon Stone (small amethyst)
    'sun-stone': 9970,      # Sun Stone (small topaz)
    'shiny-stone': 2145,    # Shiny Stone (small diamond)
    'dusk-stone': 2153,     # Dusk Stone (violet gem)
    'dawn-stone': 2158,     # Dawn Stone (blue gem)
    'ice-stone': 2146,      # Ice Stone (small sapphire)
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

# customizados da base de origem sem um Pokémon base no nome (fusões e criações): de quem herdam tipo, atributos e golpes.
# Revise à vontade; o valor é o nome de uma espécie da PokeAPI ou de outro customizado.
CUSTOM_BASE = {
    'Aggromp': 'Aggron', 'Aquaffet': 'Wobbuffet', 'Atreus': 'Lucario', 'Baphlosion': 'Typhlosion',
    'Baylax': 'Snorlax', 'Beautvoir': 'Gardevoir', 'Blasnair': 'Blastoise', 'Bulmander': 'Bulbasaur',
    'Candly 3': 'Litwick', 'Cerberution': 'Houndoom', 'Chanderizor': 'Scizor', 'Charicard X': 'Charizard',
    'Charicard Y': 'Charizard', 'Chartle': 'Charmander', 'Christmas Cerberution': 'Cerberution',
    'Christmas Mega Cerberution': 'Cerberution', 'Demon Cerberution': 'Cerberution',
    'Demon Mega Cerberution': 'Cerberution', 'Monster Cerberution': 'Cerberution', 'Cloyrowak': 'Marowak',
    'Condomffet': 'Wobbuffet', 'Corvkbuzz': 'Corviknight', 'Cryoledge': 'Ceruledge', 'Cubetrode': 'Electrode',
    'Darkchu': 'Pikachu', 'Dementor': 'Dusknoir', 'Demogorgon': 'Hydreigon', 'Dildotrio': 'Dugtrio',
    'Dodonzo': 'Dodrio', 'Dragonbel': 'Dragonite', 'Dragonecro': 'Dragonite', 'Dreavor': 'Kleavor',
    'Easterig': 'Lopunny', 'Eclipsorite': 'Lunatone', 'Electabee': 'Electabuzz', 'Electrimortar': 'Electivire',
    'Embotoise': 'Emboar', 'Enfeite': 'Delibird', 'Fawkes': 'Moltres', 'Freaky Yoshi': 'Sceptile',
    'Freakystein': 'Golurk', 'Frenzyffet': 'Wobbuffet', 'Fuleco': 'Sandslash', 'Furia da Luz': 'Reshiram',
    'Furia da Noite': 'Zekrom', 'Galveon': 'Galvantula', 'Gardeken': 'Gardevoir', 'Gardeslash': 'Gallade',
    'Gascruel': 'Tentacruel', 'Gengazam': 'Gengar', 'Glasir': 'Glalie', 'Glassffet': 'Wobbuffet',
    'Glayrantrum': 'Tyrantrum', 'Goldeon': 'Eevee', 'Haunix': 'Onix', 'Idroid': 'Porygon2',
    'Infernocosta': 'Infernape', 'Iron Bomb': 'Electrode', 'Iron Jet': 'Skarmory', 'Ironffet': 'Wobbuffet',
    'Jabulani': 'Voltorb', 'Kangaskara': 'Kangaskhan', 'Karateon': 'Hitmonlee', 'Kengar': 'Gengar',
    'Lucarioslash': 'Lucario', 'Luxweed': 'Luxray', 'Machampnos': 'Machamp', 'Mawganium': 'Meganium',
    'Metapi': 'Metapod', 'Mickey': 'Rattata', 'Milkchampa': 'Miltank', 'Mimic Spikes': 'Mimikyu',
    'Naguine': 'Seviper', 'Necromence': 'Salamence', 'Noiaplume': 'Vileplume', 'Officer': 'Machoke',
    'Pegasoul': 'Rapidash', 'Pikacruel': 'Pikachu', 'Pikaking': 'Pikachu', 'Pikaqueen': 'Pikachu',
    'Pikatops': 'Pikachu', 'Rockeon': 'Eevee', 'Rockffet': 'Wobbuffet', 'Sacilee': 'Hitmonlee',
    'Simipal': 'Simipour', 'Six Seven': 'Slaking', 'Skorpeon': 'Drapion', 'Squirsaur': 'Squirtle',
    'Thing': 'Ditto', 'Thorffet': 'Wobbuffet', 'Torplume': 'Torkoal', 'Tortunator': 'Torterra',
    'Treshvenu': 'Venusaur', 'Tyranitomb': 'Tyranitar', 'Umbray': 'Umbreon', 'Volcaragon': 'Volcarona',
    'Whomping Willow': 'Sudowoodo', 'Wyveon': 'Noivern', 'Zorocario': 'Zoroark',
    # fusões que só aparecem nas versões Shiny/Mega da base de origem
    'Jaws': 'Sharpedo', 'Venuzard': 'Venusaur', 'Aerokops': 'Aerodactyl', 'Camuwobbu': 'Wobbuffet',
    'Dragoffet': 'Wobbuffet', 'Machampnus': 'Machamp', 'Scythreebell': 'Scyther',
}
# prefixos e sufixos que não mudam a espécie (Christmas Pikachu -> Pikachu, Lycanroc D -> Lycanroc)
CUSTOM_PREFIXES = {'Christmas', 'Undead', 'Monster', 'Elder', 'Gold', 'Golden', 'Demon', 'Dark', 'Easter', 'Crystal',
                   'Baby', 'Big', 'Giant', 'Ghost', 'Ghostly', 'Frost', 'Fire', 'Freaky', 'Evil', 'God', 'Boss',
                   'Champion', 'Clown', 'Dracula', 'Mermaid', 'Witch', 'Red', 'Green', 'Rock', 'Bug', 'Glacial',
                   'Phantom', 'Santa', 'Fenrir', 'G', 'Mega', 'Shiny', 'Ultima', 'Unknown', 'Bomba', 'Iron', 'Paldean',
                   'Alola', 'Cueio'}
CUSTOM_SUFFIXES = ['de Sagitario', 'Strawhat', 'Brasil', 'Woogie', 'Vibro', 'Legion', 'Blackzone', 'Galarian', 'Zen',
                   'X', 'Y', 'Z', 'D', 'M', 'N', 'H', 'F', 'W']
CUSTOM_WORDS = {'Mander': 'Charmander', 'Saur': 'Bulbasaur', 'Nidorana': 'Nidoran F', 'Nidorano': 'Nidoran M'}
# nomes da base de origem que são espécies que já existem com outro nome
SOURCE_ALIASES = {'Farfetchd': 'farfetchd', 'Nidorana': 'nidoran-f', 'Nidorano': 'nidoran-m', 'Mr. Mime': 'mr-mime'}

# ---------------------------------------------------------------- golpes reais
MAX_MOVES = 13
# gerações da PokeAPI, da mais nova para a mais antiga: vale a primeira em que o Pokémon aprende golpes por nível
VERSION_GROUPS = ['scarlet-violet', 'sword-shield', 'ultra-sun-ultra-moon', 'sun-moon', 'omega-ruby-alpha-sapphire',
                  'x-y', 'black-2-white-2', 'black-white', 'heartgold-soulsilver', 'platinum', 'diamond-pearl',
                  'emerald', 'firered-leafgreen', 'ruby-sapphire', 'crystal', 'gold-silver', 'yellow', 'red-blue']
AREA_TARGETS = {'all-opponents', 'all-other-pokemon', 'all-pokemon', 'entire-field', 'opponents-field'}
# aparência por tipo da PokeAPI: ícone (magia do Tibia na barra do client) de golpe corpo a corpo, à distância e em
# área; efeito de distância; efeito no alvo; efeito da área
MOVE_STYLE = {
    'normal': ('Brutal Strike', 'Whirlwind Throw', 'Groundshaker', 'LARGEROCK', 'HITAREA', 'GROUNDSHAKER'),
    'fighting': ('Physical Strike', 'Whirlwind Throw', 'Groundshaker', 'WHIRLWINDSWORD', 'BLOCKHIT', 'GROUNDSHAKER'),
    'flying': ('Front Sweep', 'Whirlwind Throw', 'Rage of the Skies', 'WHIRLWINDSWORD', 'SMALLCLOUDS', 'BIGCLOUDS'),
    'steel': ('Brutal Strike', 'Whirlwind Throw', 'Groundshaker', 'SPEAR', 'BLOCKHIT', 'STONES'),
    'fire': ('Flame Strike', 'Fire Wave', 'Hells Core', 'FIRE', 'FIREATTACK', 'FIREAREA'),
    'dragon': ('Front Sweep', 'Great Fireball', 'Hells Core', 'FIRE', 'PURPLEENERGY', 'EXPLOSIONAREA'),
    'water': ('Ice Strike', 'Ice Wave', 'Eternal Winter', 'SMALLICE', 'WATERSPLASH', 'WATERSPLASH'),
    'ice': ('Ice Strike', 'Ice Wave', 'Eternal Winter', 'SMALLICE', 'ICEATTACK', 'ICETORNADO'),
    'electric': ('Energy Strike', 'Lightning', 'Rage of the Skies', 'ENERGY', 'ENERGYHIT', 'ENERGYAREA'),
    'grass': ('Terra Strike', 'Terra Wave', 'Wrath of Nature', 'SMALLEARTH', 'SMALLPLANTS', 'PLANTATTACK'),
    'poison': ('Envenom', 'Terra Wave', 'Poison Bomb', 'POISON', 'HITBYPOISON', 'GREEN_RINGS'),
    'ground': ('Terra Strike', 'Stone Shower', 'Groundshaker', 'SMALLSTONE', 'STONES', 'GROUNDSHAKER'),
    'rock': ('Terra Strike', 'Stone Shower', 'Stalagmite', 'LARGEROCK', 'STONES', 'STONES'),
    'bug': ('Envenom', 'Terra Strike', 'Wrath of Nature', 'POISON', 'HITBYPOISON', 'CARNIPHILA'),
    'psychic': ('Holy Flash', 'Divine Missile', 'Divine Caldera', 'SMALLHOLY', 'PURPLEENERGY', 'HOLYAREA'),
    'fairy': ('Holy Flash', 'Divine Missile', 'Divine Caldera', 'SMALLHOLY', 'HOLYDAMAGE', 'HOLYAREA'),
    'ghost': ('Death Strike', 'Sudden Death', 'Annihilation', 'DEATH', 'MORTAREA', 'MORTAREA'),
    'dark': ('Physical Strike', 'Death Strike', 'Annihilation', 'SUDDENDEATH', 'MAGIC_RED', 'BLACKSMOKE'),
}
# ícones (magias do Tibia, modules/gamelib/spells.lua do client): vários por tipo, escolhidos pelo nome do golpe,
# para golpes diferentes do mesmo tipo não terem o mesmo ícone na barra
ICON_POOLS = {
    'normal': ['Brutal Strike', 'Physical Strike', 'Front Sweep', 'Whirlwind Throw', 'Berserk', 'Fierce Berserk',
               'Groundshaker', 'Charge'],
    'fighting': ['Physical Strike', 'Brutal Strike', 'Berserk', 'Fierce Berserk', 'Groundshaker', 'Charge',
                 'Blood Rage'],
    'flying': ['Whirlwind Throw', 'Front Sweep', 'Rage of the Skies', 'Ethereal Spear', 'Strong Ethereal Spear',
               'Swift Foot'],
    'steel': ['Ethereal Spear', 'Strong Ethereal Spear', 'Brutal Strike', 'Whirlwind Throw', 'Groundshaker',
              'Physical Strike'],
    'fire': ['Flame Strike', 'Strong Flame Strike', 'Ultimate Flame Strike', 'Fire Wave', 'Great Fireball', 'Fireball',
             'Firebomb', 'Hells Core', 'Explosion'],
    'dragon': ['Great Fireball', 'Hells Core', 'Explosion', 'Ultimate Flame Strike', 'Fierce Berserk', 'Annihilation'],
    'water': ['Ice Strike', 'Strong Ice Strike', 'Ice Wave', 'Strong Ice Wave', 'Eternal Winter', 'Icicle'],
    'ice': ['Ice Strike', 'Strong Ice Strike', 'Ultimate Ice Strike', 'Ice Wave', 'Strong Ice Wave', 'Eternal Winter',
            'Icicle', 'Avalanche'],
    'electric': ['Energy Strike', 'Strong Energy Strike', 'Ultimate Energy Strike', 'Energy Beam', 'Great Energy Beam',
                 'Energy Wave', 'Lightning', 'Thunderstorm', 'Rage of the Skies', 'Energybomb'],
    'grass': ['Terra Strike', 'Strong Terra Strike', 'Ultimate Terra Strike', 'Terra Wave', 'Wrath of Nature',
              'Wild Growth'],
    'poison': ['Envenom', 'Poison Bomb', 'Poison Field', 'Terra Wave', 'Strong Terra Strike'],
    'ground': ['Terra Strike', 'Strong Terra Strike', 'Groundshaker', 'Stone Shower', 'Stalagmite', 'Avalanche'],
    'rock': ['Stone Shower', 'Stalagmite', 'Terra Strike', 'Strong Terra Strike', 'Groundshaker', 'Whirlwind Throw'],
    'bug': ['Envenom', 'Poison Bomb', 'Terra Strike', 'Wrath of Nature', 'Wild Growth'],
    'psychic': ['Holy Flash', 'Divine Missile', 'Holy Missile', 'Divine Caldera', 'Energy Beam', 'Great Energy Beam',
                'Heavy Magic Missile'],
    'fairy': ['Holy Flash', 'Divine Missile', 'Holy Missile', 'Divine Caldera', 'Salvation', 'Divine Healing'],
    'ghost': ['Death Strike', 'Sudden Death', 'Soulfire', 'Curse', 'Inflict Wound', 'Annihilation'],
    'dark': ['Death Strike', 'Sudden Death', 'Curse', 'Inflict Wound', 'Annihilation', 'Soulfire'],
}
HEAL_ICONS = ['Intense Healing', 'Light Healing', 'Ultimate Healing', 'Heal Friend', 'Mass Healing', 'Divine Healing']
DAMAGE_BUFF_ICONS = ['Blood Rage', 'Berserk', 'Sharpshooter', 'Charge']
DEFENSE_BUFF_ICONS = ['Protector', 'Magic Shield', 'Protect Party']
AILMENT_ICONS = {'slow': ['Paralyze', 'Curse', 'Electrify'], 'poison': ['Envenom', 'Poison Bomb'],
                 'burn': ['Ignite', 'Firebomb']}


# forma do golpe (visual e quadros atingidos), pelo alvo da PokeAPI e por palavras do nome:
#   beam   raio em linha reta (length)            Thunderbolt, Hyper Beam, Flamethrower, Ice Beam
#   wave   onda em cone que abre à frente (length, spread)   Surf, Heat Wave, Dragon Breath, Icy Wind
#   circle explosão em volta (radius)            Earthquake, Discharge, Explosion
#   burst  projétil que explode no alvo (radius)  Shadow Ball, Sludge Bomb, Focus Blast
#   rain   chuva de efeitos em volta do alvo (radius)  Rock Slide, Blizzard, Draco Meteor
#   single só o alvo (corpo a corpo ou à distância)
SHAPE_WORDS = [
    ('circle', ('quake', 'discharge', 'explosion', 'destruct', 'magnitude', 'bulldoze', 'eruption', 'lava-plume',
                'sludge-wave', 'boomburst', 'petal-blizzard', 'judgment', 'origin')),
    ('rain', ('slide', 'storm', 'meteor', 'blizzard', 'tomb', 'avalanche', 'fall', 'barrage', 'hail', 'shower',
              'spike-cannon', 'stone-edge', 'leaf-tornado')),
    ('beam', ('beam', 'ray', 'thrower', 'pump', 'cannon', 'gun', 'laser', 'pulse', 'thunderbolt', 'shock', 'spear',
              'arrow', 'jet', 'hydro', 'zap')),
    ('wave', ('wave', 'breath', 'surf', 'wind', 'voice', 'gust', 'snarl', 'cutter', 'muddy', 'hurricane', 'roar',
              'twister', 'swift', 'whirlpool', 'razor-leaf', 'acid', 'smog', 'powder', 'spore')),
    ('burst', ('ball', 'bomb', 'sphere', 'blast', 'orb', 'sludge', 'shadow', 'mist', 'moonblast', 'egg')),
]


def move_shape(slug, target, physical, power):
    """(forma, parâmetros) do golpe; ver SHAPE_WORDS."""
    shape = None
    for name, words in SHAPE_WORDS:
        if any(w in slug for w in words):
            shape = name
            break
    if target == 'all-other-pokemon':
        shape = 'circle'
    elif target in AREA_TARGETS and shape in (None, 'beam', 'burst'):
        shape = 'wave'
    if physical and shape in ('beam', 'burst', 'wave') and target not in AREA_TARGETS:
        shape = None  # golpe de contato com nome parecido (Shadow Claw, Ice Shard...): corpo a corpo
    big = power >= 100
    if shape == 'beam':
        return 'beam', {'length': 6 if big else 5}
    if shape == 'wave':
        return 'wave', {'length': 5 if big else 4, 'spread': 3 if big else 2}
    if shape == 'circle':
        return 'circle', {'area': 3 if big else 2}
    if shape == 'burst':
        return 'burst', {'radius': 2 if big else 1, 'range': 5}
    if shape == 'rain':
        return 'rain', {'radius': 3 if big else 2, 'range': 6}
    return 'single', {}


def pick_icon(pool, slug):
    return pool[sum(ord(c) * (i + 1) for i, c in enumerate(slug)) % len(pool)]


# estado da PokeAPI -> condição do Domador (veneno, queimadura; o resto vira lentidão)
AILMENTS = {'burn': ('burn', 10, 5), 'poison': ('poison', 8, 8), 'paralysis': ('slow', 0, 4), 'freeze': ('slow', 0, 5),
            'sleep': ('slow', 0, 4), 'confusion': ('slow', 0, 3), 'trap': ('slow', 0, 3), 'infatuation': ('slow', 0, 3),
            'yawn': ('slow', 0, 3), 'perish-song': ('slow', 0, 3)}
# elemento do PokedexTierList da base de origem -> tipo da PokeAPI
SOURCE_ELEMENTS = {'fight': 'fighting', 'fighting': 'fighting', 'psychic': 'psychic', 'psy': 'psychic'}
# pasta do client de onde vêm as sprites (variável de ambiente SPRITE_SOURCE_DIR, a mesma do tools/pokesprites)
SOURCE_TIERLIST = os.path.abspath(os.path.join(os.environ.get('SPRITE_SOURCE_DIR', ''), 'modules', 'game_pokedexm',
                                             'PokedexTierList.lua'))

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
    req = urllib.request.Request(url, headers={'User-Agent': 'otserv-pokemon-generator'})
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


# passivas extras dos customizados (depois das do tipo e dos atributos), escolhidas pelo nome para variar
CUSTOM_PASSIVES = ['sanguessuga', 'espinhos', 'olho_critico', 'esquiva', 'regeneracao', 'ferocidade', 'carapaca', 'furia']


from ability_specs import SPECS as ABILITY_SPECS  # noqa: E402

# efeito do Domador de cada habilidade real sem ficha em ability_specs.py: pelas palavras do efeito curto (inglês) da PokeAPI; sem nenhuma, pelo
# tipo do Pokémon (ABILITY_BY_TYPE). A ordem importa: a primeira regra que bater vale.
ABILITY_EFFECT_OVERRIDE = {
    'overgrow': 'furia', 'blaze': 'furia', 'torrent': 'furia', 'swarm': 'furia', 'guts': 'furia',
    'intimidate': 'carapaca', 'levitate': 'esquiva', 'sturdy': 'carapaca', 'multiscale': 'carapaca',
    'flash-fire': 'corpo_igneo', 'water-absorb': 'corpo_gelido', 'storm-drain': 'corpo_gelido',
    'volt-absorb': 'condutor', 'lightning-rod': 'condutor', 'motor-drive': 'condutor',
    'sap-sipper': 'raizes', 'earth-eater': 'raizes', 'thick-fat': 'couro_grosso', 'huge-power': 'ferocidade',
    'pure-power': 'ferocidade', 'speed-boost': 'pes_ligeiros', 'regenerator': 'regeneracao',
    'rough-skin': 'espinhos', 'iron-barbs': 'espinhos', 'poison-point': 'toxina', 'poison-touch': 'toxina',
    'super-luck': 'olho_critico', 'sniper': 'olho_critico',
}
ABILITY_EFFECT_WORDS = [
    (('critical',), 'olho_critico'),
    (('evasion', 'evade', 'avoid'), 'esquiva'),
    (('speed',), 'pes_ligeiros'),
    (('poison',), 'toxina'),
    (('makes contact', 'contact'), 'espinhos'),
    (('drain', 'absorb'), 'sanguessuga'),
    (('heals', 'restores', 'recovers', 'hp'), 'regeneracao'),
    (('fire',), 'corpo_igneo'),
    (('ice', 'hail', 'snow'), 'corpo_gelido'),
    (('electric',), 'condutor'),
    (('ground', 'grass'), 'raizes'),
    (('super effective', 'damage taken', 'reduces damage', 'takes less'), 'carapaca'),
    (('physical', 'defense'), 'couro_grosso'),
    (('power', 'attack', 'damage'), 'ferocidade'),
]
ABILITIES_OUT = {}  # slug -> {name, effect}


def ability_info(slug, poke_types):
    """Nome (inglês, como nos jogos) e efeito do Domador de uma habilidade real."""
    if slug in ABILITIES_OUT:
        return ABILITIES_OUT[slug]
    data = fetch(f'ability/{slug}')
    name = next((n['name'] for n in data['names'] if n['language']['name'] == 'en'), slug.replace('-', ' ').title())
    text = next((e['short_effect'] for e in data.get('effect_entries', []) if e['language']['name'] == 'en'), '')
    if not text:
        text = next((e['flavor_text'] for e in data.get('flavor_text_entries', []) if e['language']['name'] == 'en'), '')
    text = text.lower()
    effect = ABILITY_EFFECT_OVERRIDE.get(slug)
    if not effect:
        for words, candidate in ABILITY_EFFECT_WORDS:
            if any(w in text for w in words):
                effect = candidate
                break
    if not effect:
        effect = ABILITY_BY_TYPE[poke_types[0]]
    ABILITIES_OUT[slug] = {'name': name, 'effect': effect}
    return ABILITIES_OUT[slug]


def real_abilities(poke, poke_types):
    """(normais, oculta) da PokeAPI, na ordem dos slots."""
    normal, hidden = [], None
    for entry in sorted(poke.get('abilities', []), key=lambda a: a['slot']):
        slug = entry['ability']['name']
        ability_info(slug, poke_types)
        if entry['is_hidden']:
            hidden = slug
        elif slug not in normal:
            normal.append(slug)
    if not normal and hidden:
        normal, hidden = [hidden], None
    return normal, hidden


def abilities(types, base, count=2, name=''):
    """Passivas (todas valem juntas): a do tipo principal e a do maior atributo; os customizados ganham também a do
    segundo tipo, a do segundo maior atributo e uma extra até chegar em count (máx. 4)."""
    stats = sorted(('hp', 'atk', 'def', 'spatk', 'spdef', 'speed'), key=lambda s: -base[s])
    candidates = [ABILITY_BY_TYPE[types[0]], ABILITY_BY_STAT[stats[0]]]
    if len(types) > 1:
        candidates.append(ABILITY_BY_TYPE[types[1]])
    candidates.append(ABILITY_BY_STAT[stats[1]])
    seed = sum(ord(c) for c in name)
    candidates += [CUSTOM_PASSIVES[(seed + i) % len(CUSTOM_PASSIVES)] for i in range(len(CUSTOM_PASSIVES))]
    candidates += ['regeneracao', 'ferocidade']
    out = []
    for ability in candidates:
        if ability and ability not in out:
            out.append(ability)
        if len(out) == count:
            break
    return out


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


POKE_LOOKS = os.path.abspath(os.path.join(ROOT, '..', 'client', 'modules', 'gamelib', 'pokelooktypes.lua'))
# nome no Domador -> nome no pokelooktypes.lua da base de origem, quando são escritos diferente
POKE_LOOK_ALIASES = {
    "farfetch'd": 'farfetchd',
    'nidoran f': 'nidorana',
    'nidoran m': 'nidorano',
}


def read_pokemon_looks():
    """nome do Pokémon (minúsculo) -> looktypes no nosso .dat (o primeiro é a forma normal, os outros addons)."""
    if not os.path.exists(POKE_LOOKS):
        return {}
    src = open(POKE_LOOKS, encoding='utf-8').read()
    return {name.lower(): [int(x) for x in re.findall(r'\d+', ids)]
            for name, ids in re.findall(r'\["([^"]+)"\]\s*=\s*\{([^}]*)\}', src) if re.search(r'\d', ids)}


def pokemon_looks(name, poke_looks):
    key = name.lower()
    return poke_looks.get(POKE_LOOK_ALIASES.get(key, key)) or []


def pokemon_look(name, poke_looks):
    looks = pokemon_looks(name, poke_looks)
    return looks[0] if looks else None


def write_pokemon_looks(names, poke_looks):
    """data/scripts/lib/pokemon_looks.lua: POKEMON_LOOKS[espécie] = {normal, addon 1, ...} (espécie em minúsculo, como no
    POKEMON_SPECIES). O Domador usa no Set Addon (Pokemon.setAddon) e quando a criatura sai da esfera."""
    lines = ['-- Aparências das espécies do Domador: a forma normal e os addons (looktypes do nosso .dat). GERADO por',
             '-- tools/pokeapi/generate_pokemon.py a partir de client/modules/gamelib/pokelooktypes.lua: não edite à mão.',
             'POKEMON_LOOKS = {']
    for name in sorted(names, key=str.lower):
        looks = pokemon_looks(name, poke_looks)
        if looks:
            lines.append('\t["%s"] = { %s },' % (name.lower().replace('"', '\\"'), ', '.join(map(str, looks))))
    lines.append('}')
    with open(os.path.join(DATA, 'scripts', 'lib', 'pokemon_looks.lua'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines) + '\n')


def apply_pokemon_looks():
    """--aparencia: troca o look type dos XMLs já gerados pelo sprite importado, mantendo o corpo."""
    poke_looks = read_pokemon_looks()
    if not poke_looks:
        sys.exit('não achei ' + POKE_LOOKS)
    folder = os.path.join(DATA, 'monster', 'pokemon')
    changed, missing, names = 0, [], []
    for file in sorted(os.listdir(folder)):
        if not file.endswith('.xml'):
            continue
        path = os.path.join(folder, file)
        xml = open(path, encoding='utf-8').read()
        name = re.search(r'<monster name="([^"]+)"', xml).group(1)
        names.append(name)
        look = pokemon_look(name, poke_looks)
        if not look:
            missing.append(name)
            continue
        new = re.sub(r'<look type="\d+"', f'<look type="{look}"', xml, count=1)
        new = re.sub(r'aparência: [^>]*?-->', 'aparência: sprite importada -->', new, count=1)
        if new != xml:
            open(path, 'w', encoding='utf-8', newline='\n').write(new)
            changed += 1
    write_pokemon_looks(names, poke_looks)
    print(f'{changed} XMLs com o sprite importado' + (f'; sem sprite: {", ".join(missing)}' if missing else ''))
    print('aparências em data/scripts/lib/pokemon_looks.lua')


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


# nomes dos efeitos no XML dos monstros (src/tools.cpp do servidor): CONST_ME_X -> "nome", CONST_ANI_X -> "nome"
def read_xml_effect_names():
    src = open(os.path.join(ROOT, 'src', 'tools.cpp'), encoding='latin-1').read()
    me = {c: n for n, c in re.findall(r'\{"([a-z0-9]+)",\s*CONST_ME_([A-Z0-9_]+)\}', src)}
    ani = {c: n for n, c in re.findall(r'\{"([a-z0-9]+)",\s*CONST_ANI_([A-Z0-9_]+)\}', src)}
    return me, ani


XML_ME, XML_ANI = read_xml_effect_names()
# tipo do golpe -> nome do ataque (elemento) no XML do monstro
XML_COMBAT = {
    'normal': 'physical', 'fighting': 'physical', 'flying': 'physical', 'rock': 'physical', 'steel': 'physical',
    'fire': 'fire', 'water': 'drown', 'electric': 'energy', 'grass': 'earth', 'poison': 'earth', 'ground': 'earth',
    'bug': 'earth', 'ice': 'ice', 'psychic': 'holy', 'fairy': 'holy', 'ghost': 'death', 'dark': 'death',
    'dragon': 'energy',
}
WILD_MOVES = 4  # golpes reais de cada selvagem (os mais fortes que ele aprende até o nível máximo em que aparece)


# boss: os lendários e míticos da PokeAPI viram chefes (boss = true na espécie; não dá para capturar, ver
# Pokemon.capture). "boss" e não "lendário" para não confundir com o tier Lendário das criaturas. Muito mais vida e
# dano, golpes em área maiores (o de alvo único vira explosão em volta do alvo), um círculo e uma onda do tipo deles,
# cura e imunidade a paralisia
BOSS = {'health': 25, 'melee': 3.5, 'spell': 4, 'exp': 10, 'grow': 3, 'heal': (4, 8), 'armor': 3,
        'circle_chance': 25, 'wave_chance': 20}


def wild_attacks(sp, spell):
    """Ataques do XML do selvagem a partir dos golpes reais da espécie (forma, alcance, efeitos)."""
    out = []
    grow = BOSS['grow'] if sp['legendary'] else 0
    chosen = [MOVES_OUT[m] for lvl, m in sp['moves'] if m in MOVES_OUT and MOVES_OUT[m].get('power')
              and lvl <= sp['wild'][1]]
    chosen.sort(key=lambda mv: -mv['power'])
    for mv in chosen[:WILD_MOVES]:
        damage = max(1, round(spell * mv['power'] / 100))
        chance = int(clamp(round(1500 / mv['cooldown'] * 100), 8, 30))
        attrs = [f'name="{XML_COMBAT.get(mv["type"], "physical")}"', 'interval="2000"', f'chance="{chance}"',
                 f'min="-{max(1, damage * 2 // 3)}"', f'max="-{damage}"']
        shape = mv.get('shape', 'single')
        if grow and shape == 'single':
            # boss: o golpe de alvo único vira uma explosão em volta do alvo
            shape = 'burst'
            mv = dict(mv, range=max(mv.get('range', 1), 4), radius=1)
        if shape == 'beam':
            attrs += [f'length="{mv["length"] + grow * 2}"', 'spread="0"']
        elif shape == 'wave':
            attrs += [f'length="{mv["length"] + grow * 2}"', f'spread="{mv["spread"] + grow // 2}"']
        elif shape == 'circle':
            attrs += [f'radius="{mv["area"] + grow}"', 'target="0"']
        elif shape in ('burst', 'rain'):
            attrs += [f'range="{mv["range"]}"', f'radius="{mv["radius"] + grow}"', 'target="1"']
        else:
            attrs += [f'range="{mv.get("range", 1)}"', 'target="1"']
        inner = []
        if mv.get('shoot') and mv['shoot'][10:] in XML_ANI:
            inner.append(f'\t\t\t<attribute key="shootEffect" value="{XML_ANI[mv["shoot"][10:]]}" />')
        if mv.get('effect') and mv['effect'][9:] in XML_ME:
            inner.append(f'\t\t\t<attribute key="areaEffect" value="{XML_ME[mv["effect"][9:]]}" />')
        out.append(f'\t\t<!-- {mv["name"]} ({mv["type"]}, {shape}) -->')
        out.append('\t\t<attack ' + ' '.join(attrs) + '>')
        out += inner
        out.append('\t\t</attack>')
    return out


def monster_xml(sp, look):
    b = sp['base']
    bst = sum(b.values())
    boss = sp['legendary']  # lendários e míticos da PokeAPI
    health = round(b['hp'] * 3 + bst * 1.2) * (BOSS['health'] if boss else 1)
    # velocidade de andar: 180 + 2x a base (5 a 160 -> 190 a 500, a média ~320); com 100 + base o selvagem se
    # arrastava até o alvo (um personagem nível 100 anda a ~420)
    speed = 180 + 2 * b['speed']
    melee = round((b['atk'] * 0.5 + bst * 0.05) * (BOSS['melee'] if boss else 1))
    spell = round((b['spatk'] * 0.6 + bst * 0.06) * (BOSS['spell'] if boss else 1))
    experience = sp['exp'] * (BOSS['exp'] if boss else 1)
    armor = round(b['def'] / 6)
    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<!-- gerado por tools/pokeapi/generate_pokemon.py (#{sp["dex"]} {sp["name"]}); aparência: {look[2]} -->',
        f'<monster name="{sp["name"]}" nameDescription="{("an" if sp["name"][0] in "AEIOU" else "a")} {sp["name"]}" '
        f'race="blood" experience="{experience}" speed="{speed}">',
        f'\t<health now="{health}" max="{health}" />',
        f'\t<look type="{look[0]}" corpse="{look[1]}" />',
        '\t<targetchange interval="4000" chance="10" />',
        '\t<flags>',
        '\t\t<flag summonable="0" />', '\t\t<flag attackable="1" />', '\t\t<flag hostile="1" />',
        '\t\t<flag illusionable="0" />', '\t\t<flag convinceable="0" />', '\t\t<flag pushable="0" />',
        '\t\t<flag canpushitems="1" />', '\t\t<flag canpushcreatures="0" />',
        # sempre vai para cima do alvo (com distância maior, quem atira ficava se afastando, parecendo fugir)
        '\t\t<flag targetdistance="1" />',
        '\t\t<flag staticattack="90" />', '\t\t<flag runonhealth="0" />',
        # fantasma atravessa parede e objetos (flag nossa do servidor, Tile::queryAdd)
        *(['\t\t<flag passwalls="1" />'] if 'ghost' in sp['pokeTypes'] else []),
        '\t</flags>',
        '\t<attacks>',
        f'\t\t<attack name="melee" interval="2000" min="0" max="-{melee}" />',
    ]
    real = wild_attacks(sp, spell)
    lines += real
    element = None if real else (ELEMENT[sp['pokeTypes'][0]] or (ELEMENT[sp['pokeTypes'][1]] if len(sp['pokeTypes']) > 1 else None))
    if element:
        combat, shoot, area = element
        lines += [
            f'\t\t<attack name="{combat}" interval="2000" chance="15" range="6" target="1" '
            f'min="-{spell // 2}" max="-{spell}">',
            f'\t\t\t<attribute key="shootEffect" value="{shoot}" />',
            f'\t\t\t<attribute key="areaEffect" value="{area}" />',
            '\t\t</attack>',
        ]
    defenses = [f'\t<defenses armor="{armor}" defense="{armor}" />']
    if boss:
        # o poder do boss: um círculo grande em volta dele e uma onda longa, no tipo principal
        main_type = sp['pokeTypes'][0]
        combat = XML_COMBAT.get(main_type, 'physical')
        element = ELEMENT.get(main_type)
        area = element[2] if element else XML_ME.get('GROUNDSHAKER', 'groundshaker')
        lines += [
            f'\t\t<!-- poder do boss: círculo e onda ({main_type}) -->',
            f'\t\t<attack name="{combat}" interval="2000" chance="{BOSS['circle_chance']}" radius="5" target="0" '
            f'min="-{spell}" max="-{round(spell * 1.6)}">',
            f'\t\t\t<attribute key="areaEffect" value="{area}" />',
            '\t\t</attack>',
            f'\t\t<attack name="{combat}" interval="2000" chance="{BOSS['wave_chance']}" length="8" spread="3" '
            f'min="-{spell}" max="-{round(spell * 1.4)}">',
            f'\t\t\t<attribute key="areaEffect" value="{area}" />',
            '\t\t</attack>',
        ]
        low, high = BOSS['heal']
        defenses = [
            f'\t<defenses armor="{armor * BOSS["armor"]}" defense="{armor * BOSS["armor"]}">',
            f'\t\t<defense name="healing" interval="2000" chance="8" min="{health * low // 100}" '
            f'max="{health * high // 100}">',
            '\t\t\t<attribute key="areaEffect" value="blueshimmer" />',
            '\t\t</defense>',
            '\t</defenses>',
            '\t<immunities>',
            '\t\t<immunity paralyze="1" />',
            '\t</immunities>',
        ]
    lines += ['\t</attacks>'] + defenses + ['</monster>', '']
    return '\n'.join(lines)


def species_lua(sp):
    b = sp['base']
    ev = ', '.join(f'{k} = {v}' for k, v in sp['evYield'].items())
    moves = ', '.join(f'{{ {lvl}, {lua_str(m)} }}' for lvl, m in sp['moves'])
    lines = [
        f'\t-- #{sp["dex"]:03d} {sp["name"]} ({"/".join(sp["pokeTypes"])}){" boss" if sp["legendary"] else ""}',
        f'\t[{lua_str(sp["key"])}] = {{',
        f'\t\tdex = {sp["dex"]}, pokemon = true,{" variant = true," if sp.get("variant") else ""}'
        f'{" boss = true," if sp["legendary"] else ""}',
        f'\t\ttypes = {{ {", ".join(lua_str(t) for t in sp["types"])} }}, '
        f'base = {{ hp = {b["hp"]}, atk = {b["atk"]}, def = {b["def"]}, spatk = {b["spatk"]}, '
        f'spdef = {b["spdef"]}, speed = {b["speed"]} }},',
        f'\t\tcatchRate = {sp["catchRate"]}, genderRate = {sp["genderRate"]}, '
        f'wildLevel = {{ {sp["wild"][0]}, {sp["wild"][1]} }}, '
        f'abilities = {{ {", ".join(lua_str(a) for a in sp["abilities"])} }},'
        f'{" hiddenAbility = " + lua_str(sp["hiddenAbility"]) + "," if sp.get("hiddenAbility") else ""}'
        f' evYield = {{ {ev} }},',
        f'\t\tmoves = {{ {moves} }},',
    ]
    if sp.get('megas'):
        lines.append(f'		megas = {{ {", ".join(lua_str(m) for m in sorted(sp["megas"]))} }},')
    if sp.get('megaOf'):
        lines.append(f'		megaOf = {lua_str(sp["megaOf"])},')
    if sp.get('passives'):
        passives = ', '.join('{ move = %s, trigger = %s, chance = %d }' % (lua_str(p['move']), lua_str(p['trigger']),
                             p['chance']) for p in sp['passives'])
        lines.append(f'\t\tpassives = {{ {passives} }},')
    if sp['evolutions']:
        evo = ', '.join('{ to = %s, %s }' % (lua_str(e['to']), f'level = {e["level"]}' if 'level' in e
                        else f'item = {e["item"]}') for e in sp['evolutions'])
        lines.append(f'\t\tevolutions = {{ {evo} }},')
    lines.append('\t},')
    return '\n'.join(lines)


def slugify(name):
    return re.sub(r'[^a-z0-9]+', '-', name.lower().replace("'", '').replace('.', '')).strip('-')


def default_pokemon(species):
    """nome do pokemon padrão da espécie na PokeAPI (aegislash -> aegislash-shield)."""
    for variety in species['varieties']:
        if variety['is_default']:
            return variety['pokemon']['name']
    return species['name']


def custom_base(name, known_species):
    """Espécie base de um customizado (slug da PokeAPI) ou nome de outro customizado em CUSTOM_BASE."""
    if name in CUSTOM_BASE:
        return CUSTOM_BASE[name]
    words = name.split()
    changed = True
    while changed and words:
        changed = False
        if len(words) > 1 and words[0] in CUSTOM_PREFIXES:
            words = words[1:]
            changed = True
        for suffix in CUSTOM_SUFFIXES:
            sw = suffix.split()
            if len(words) > len(sw) and words[-len(sw):] == sw:
                words = words[:-len(sw)]
                changed = True
    candidate = CUSTOM_WORDS.get(' '.join(words), ' '.join(words))
    if slugify(candidate) in known_species:
        return candidate
    return CUSTOM_BASE.get(candidate)  # sobrou o nome de um customizado (Mega Cerberution -> Cerberution)


def clamp(value, lo, hi):
    return max(lo, min(hi, value))


def round_to(value, step):
    return int(round(value / step) * step)


def lua_value(value):
    if isinstance(value, bool):
        return 'true' if value else 'false'
    if isinstance(value, (int, float)):
        return str(value)
    if isinstance(value, str) and value.startswith('CONST_'):
        return value
    if isinstance(value, str):
        return lua_str(value)
    if isinstance(value, dict):
        return '{ ' + ', '.join(f'{k} = {lua_value(v)}' for k, v in value.items()) + ' }'
    raise ValueError(value)


MOVES_OUT = {}  # id -> golpe do Domador (só os que alguém usa)


def game_move(slug):
    """Converte um golpe da PokeAPI para POKEMON_MOVES. Devolve o id ou None (golpe de status sem uso no Domador)."""
    move_id = 'pk_' + slug.replace('-', '_')
    if move_id in MOVES_OUT:
        return move_id
    m = fetch(f'move/{slug}')
    name = next((n['name'] for n in m['names'] if n['language']['name'] == 'en'), slug.replace('-', ' ').title())
    name = name.encode('ascii', 'ignore').decode() or slug
    ptype = m['type']['name']
    if ptype not in MOVE_STYLE:
        return None
    melee_icon, ranged_icon, area_icon, shoot, effect, area_effect = MOVE_STYLE[ptype]
    meta = m.get('meta') or {}
    category = (meta.get('category') or {}).get('name', '')
    ailment = (meta.get('ailment') or {}).get('name', 'none')
    move = {'name': name, 'type': TYPE_MAP[ptype]}
    if m['damage_class']['name'] != 'status':
        power = m['power'] or (150 if category == 'ohko' else 60)
        move['power'] = int(clamp(round(power * 1.15), 35, 200))
        physical = m['damage_class']['name'] == 'physical'
        shape, params = move_shape(slug, m['target']['name'], physical, power)
        move['icon'] = pick_icon(ICON_POOLS[ptype], slug)
        move['shape'] = shape
        move.update(params)
        if shape == 'single':
            move['range'] = 1 if physical else (5 if power >= 80 else 4)
            move['cooldown'] = int(clamp(round_to(power * 90, 500), 3000, 25000))
            if not physical:
                move['shoot'] = 'CONST_ANI_' + shoot
            move['effect'] = 'CONST_ME_' + effect
        else:
            move['cooldown'] = int(clamp(round_to(power * 120, 500), 4000, 30000))
            move['effect'] = 'CONST_ME_' + (effect if shape == 'beam' else area_effect)
            if shape in ('burst', 'rain'):
                move['shoot'] = 'CONST_ANI_' + shoot
        if (meta.get('drain') or 0) > 0:
            move['drain'] = meta['drain']
        if ailment in AILMENTS and (meta.get('ailment_chance') or 0) > 0:
            kind, cpower, ticks = AILMENTS[ailment]
            move['condition'] = {'type': kind, 'chance': meta['ailment_chance'], 'power': cpower, 'ticks': ticks}
    elif (meta.get('healing') or 0) > 0 or category == 'heal':
        move.update(icon=pick_icon(HEAL_ICONS, slug), heal=int(clamp(meta.get('healing') or 50, 20, 50)), cooldown=25000,
                    effect='CONST_ME_MAGIC_GREEN')
    elif category == 'net-good-stats' and any(c['change'] > 0 for c in m['stat_changes']):
        stats = {c['stat']['name'] for c in m['stat_changes'] if c['change'] > 0}
        if stats & {'attack', 'special-attack'}:
            move.update(icon=pick_icon(DAMAGE_BUFF_ICONS, slug), buff={'stat': 'dmg', 'value': 1.3, 'duration': 8000}, cooldown=22000,
                        effect='CONST_ME_MAGIC_BLUE')
        else:
            move.update(icon=pick_icon(DEFENSE_BUFF_ICONS, slug), buff={'stat': 'def', 'value': 0.7, 'duration': 8000}, cooldown=22000,
                        effect='CONST_ME_BLOCKHIT')
    elif category == 'ailment' and ailment in AILMENTS:
        kind, cpower, ticks = AILMENTS[ailment]
        move.update(icon=pick_icon(AILMENT_ICONS[kind], slug), power=25, range=4, cooldown=15000,
                    shoot='CONST_ANI_' + shoot, effect='CONST_ME_' + effect,
                    condition={'type': kind, 'chance': 100, 'power': cpower or 10, 'ticks': ticks})
    else:
        return None
    MOVES_OUT[move_id] = move
    return move_id


def real_learnset(poke):
    """Golpes que o Pokémon aprende por nível (a geração mais nova que tiver), até MAX_MOVES: [(nível, id)]."""
    by_group = {}
    for entry in poke['moves']:
        for detail in entry['version_group_details']:
            if detail['move_learn_method']['name'] == 'level-up':
                group = detail['version_group']['name']
                by_group.setdefault(group, []).append((max(1, detail['level_learned_at']), entry['move']['name']))
    learned = next((by_group[g] for g in VERSION_GROUPS if g in by_group), [])
    moves, seen = [], set()
    for level, slug in sorted(learned):
        move_id = game_move(slug)
        if move_id and move_id not in seen:
            seen.add(move_id)
            moves.append((level, move_id))
    if len(moves) > MAX_MOVES:  # os 2 primeiros (para o começo) e os mais fortes do fim
        moves = moves[:2] + moves[-(MAX_MOVES - 2):]
    if moves:
        moves[0] = (1, moves[0][1])
    return moves


# passivas: golpes que disparam sozinhos (não ocupam slot de golpe). Metade dispara ao ser atingido (contra-ataque),
# metade ao atacar (golpe extra no alvo); chance por evento em %
PASSIVE_TRIGGERS = [('hit', 20), ('attack', 12)]


def pick_passives(poke, poke_types, learned, count):
    """Passivas de ataque: golpes de dano que o Pokémon pode aprender (qualquer forma), do tipo dele, fora dos golpes
    da barra; os de área primeiro, depois os mais fortes. Sem golpes do tipo, vale qualquer golpe de dano dele."""
    used = {m for _, m in learned}
    options = []
    for entry in poke['moves']:
        move_id = game_move(entry['move']['name'])
        move = MOVES_OUT.get(move_id) if move_id else None
        if move and move.get('power') and move.get('power', 0) > 25 and move_id not in used and move_id not in options:
            options.append(move_id)
    own = [m for m in options if MOVES_OUT[m]['type'] in poke_types]
    pool = own if len(own) >= count else own + [m for m in options if m not in own]
    pool.sort(key=lambda m: (0 if MOVES_OUT[m].get('area') else 1, -MOVES_OUT[m]['power']))
    # poucos golpes de dano (Ditto, Wobbuffet...): completa com os golpes genéricos do Domador do tipo dele
    utility = {'endurecer', 'recuperar', 'concentracao', 'teia'}
    for t in poke_types + ['normal'] + list(MOVES_BY_TYPE):
        for move_id in reversed(MOVES_BY_TYPE[t]):
            if len(pool) >= count:
                break
            if move_id not in pool and move_id not in used and move_id not in utility:
                pool.append(move_id)
    passives = []
    for i, move_id in enumerate(pool[:count]):
        trigger, chance = PASSIVE_TRIGGERS[i % len(PASSIVE_TRIGGERS)]
        passives.append({'move': move_id, 'trigger': trigger, 'chance': chance})
    return passives


def read_source_types():
    """Tipos (da PokeAPI) dos Pokémon do PokedexTierList.lua da base de origem, pelo nome em minúsculo."""
    if not os.path.exists(SOURCE_TIERLIST):
        return {}
    src = open(SOURCE_TIERLIST, encoding='latin-1').read()
    out = {}
    for block in re.findall(r'\{([^{}]*)\}', src):
        name = re.search(r'\["name"\]\s*=\s*"([^"]+)"', block)
        element = re.search(r'\["element"\]\s*=\s*"([^"]+)"', block)
        if name and element:
            types = []
            for word in element.group(1).split(','):
                t = SOURCE_ELEMENTS.get(word.strip().lower(), word.strip().lower())
                if t in TYPE_MAP and t not in types:
                    types.append(t)
            if types:
                out[name.group(1).lower()] = types
    return out


def link_megas(result):
    """Liga cada Mega ao Pokémon que mega evolui nela: o base ganha megas = {...} (o golpe Mega Evolução, ver
    Pokemon.megaEvolve) e a Mega ganha megaOf. 'Mega Charizard X' -> 'charizard'; 'Shiny Mega Gengar' -> 'shiny gengar'."""
    by_key = {sp['key']: sp for sp in result}
    for sp in result:
        key = sp['key']
        if key.startswith('shiny mega '):
            inner = 'shiny ' + key[len('shiny mega '):]
        elif key.startswith('mega '):
            inner = key[len('mega '):]
        else:
            continue
        base = inner if inner in by_key else None
        if not base:
            m = re.match(r'(.+) [xyz]$', inner)
            if m and m.group(1) in by_key:
                base = m.group(1)
        if not base or base == key:
            continue
        sp['megaOf'] = base
        by_key[base].setdefault('megas', []).append(key)


def mega_form(name, all_species, all_pokemon):
    """Mega da base de origem ('Mega Charizard X') -> (slug da espécie, slug do pokemon da forma Mega ou o padrão)."""
    rest = name[len('Mega '):]
    suffix = ''
    m = re.match(r'(.+) ([XY])$', rest)
    if m:
        rest, suffix = m.group(1), '-' + m.group(2).lower()
    species_slug = SOURCE_ALIASES.get(rest, slugify(rest))
    if species_slug not in all_species:
        return None, None
    form = f'{species_slug}-mega{suffix}'
    return species_slug, form if form in all_pokemon else None


def build_entry(name, slug, dex, poke, species, chain, known, names_by_slug, looks, poke_looks, variant=False,
                types_override=None, passives=2):
    """Monta a espécie do Domador a partir dos dados da PokeAPI (poke/species do próprio ou do base)."""
    poke_types = types_override or [t['type']['name'] for t in sorted(poke['types'], key=lambda t: t['slot'])]
    types = []
    for t in poke_types:
        if TYPE_MAP[t] not in types:
            types.append(TYPE_MAP[t])
    base = {STAT_KEYS[x['stat']['name']]: x['base_stat'] for x in poke['stats']}
    legendary = species['is_legendary'] or species['is_mythical']
    ev_yield = {STAT_KEYS[x['stat']['name']]: x['effort'] for x in poke['stats'] if x['effort'] > 0}

    # aparência: o sprite importada; sem ele, um monstro do Tibia pelo tipo (voador normal usa pássaro) e tamanho
    look_type = poke_types[0]
    if look_type == 'normal' and 'flying' in poke_types:
        look_type = 'flying'
    look_name = LOOK_OVERRIDE.get(species['name']) or LOOK_BY_TYPE[look_type][size_tier(poke['height'])]
    look = (*looks[look_name.lower()], look_name)
    sprite = pokemon_look(name, poke_looks)
    if sprite:
        look = (sprite, look[1], 'sprite importada')

    moves = real_learnset(poke) or learnset(poke_types, base)
    evolutions = []
    if chain:
        evolutions = [{**e, 'to': names_by_slug[e['to']].lower()} for e in evolutions_of(chain, species['name'], known)]
    return {
        'dex': dex, 'slug': slug, 'name': name, 'key': name.lower(), 'pokeTypes': poke_types, 'types': types,
        'base': base, 'legendary': legendary, 'catchRate': species['capture_rate'],
        'genderRate': species.get('gender_rate', -1),
        'wild': wild_level(sum(base.values()), legendary),
        'abilities': real_abilities(poke, poke_types)[0] or abilities(poke_types, base, 1, name),
        'hiddenAbility': real_abilities(poke, poke_types)[1],
        'passives': pick_passives(poke, poke_types, moves, passives),
        'evYield': ev_yield, 'moves': moves, 'evolutions': evolutions,
        'exp': (poke['base_experience'] or 60) * 2, 'look': look, 'variant': variant,
    }


def main():
    if '--aparencia' in sys.argv:
        return apply_pokemon_looks()
    looks, index = read_tibia_looks()
    poke_looks = read_pokemon_looks()
    source_names = []
    if os.path.exists(POKE_LOOKS):
        source_names = [n for n, _ in re.findall(r'\["([^"]+)"\]\s*=\s*\{([^}]*)\}', open(POKE_LOOKS, encoding='utf-8').read())]
    all_species = {r['name'] for r in fetch('pokemon-species?limit=2000')['results']}
    source_types = read_source_types()
    all_pokemon = {r['name'] for r in fetch('pokemon?limit=2000')['results']}

    # espécies reais: as de IDS (nomes de sempre) e as da base de origem
    real = {}  # slug da espécie -> nome no jogo
    for dex in IDS:
        species = fetch(f'pokemon-species/{dex}')
        real[species['name']] = display_name(species['name'])
    regional, custom, shiny, mega = [], [], [], []
    for name in source_names:
        if name.startswith('Mega '):
            mega.append(name)
            continue
        if name.startswith('Shiny '):
            shiny.append(name)
            continue
        slug = SOURCE_ALIASES.get(name, slugify(name))
        m = re.match(r'Alola (.+)', name)
        if slug in all_species:
            real.setdefault(slug, name)
        elif m and f'{slugify(m.group(1))}-alola' in all_pokemon:
            regional.append((name, f'{slugify(m.group(1))}-alola', slugify(m.group(1))))
        else:
            custom.append(name)

    raw = {}
    for i, slug in enumerate(sorted(real), 1):
        sys.stdout.write(f'\rPokeAPI {i}/{len(real)}')
        sys.stdout.flush()
        species = fetch(f'pokemon-species/{slug}')
        poke = fetch(f'pokemon/{default_pokemon(species)}')
        chain = fetch(species['evolution_chain']['url']) if species.get('evolution_chain') else None
        raw[slug] = (poke, species, chain)
    print()

    tibia_names = {n.lower() for n in re.findall(r'<monster name="([^"]+)"', index.split('<!-- pokemon (gerado) -->')[0])}
    known = set(real)
    result, skipped = [], []

    def add(entry):
        if entry['key'] in tibia_names:
            skipped.append(entry['name'] + ' (já existe um monstro do Tibia com esse nome)')
        elif any(r['key'] == entry['key'] for r in result):
            skipped.append(entry['name'] + ' (repetido)')
        else:
            result.append(entry)

    for slug in sorted(real, key=lambda x: raw[x][1]['id']):
        poke, species, chain = raw[slug]
        add(build_entry(real[slug], slug, species['id'], poke, species, chain, known, real, looks, poke_looks))
    for name, pokemon_slug, species_slug in regional:
        species = fetch(f'pokemon-species/{species_slug}')
        poke = fetch(f'pokemon/{pokemon_slug}')
        add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks, True))
    for name in custom:
        base, seen = custom_base(name, all_species), {name}
        while base and slugify(base) not in all_species and base not in seen:  # base é outro customizado
            seen.add(base)
            base = custom_base(base, all_species)
        if not base or slugify(base) not in all_species:
            skipped.append(name + ' (sem Pokémon base)')
            continue
        species = fetch(f'pokemon-species/{slugify(base)}')
        poke = fetch(f'pokemon/{default_pokemon(species)}')
        add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks, True,
                        source_types.get(name.lower()), passives=4))
    # Mega: a forma Mega da PokeAPI (ou o Pokémon normal, se ela não existir lá)
    for name in mega:
        species_slug, form = mega_form(name, all_species, all_pokemon)
        if not species_slug:  # Mega de customizado: herda o Pokémon base do customizado, 4 passivas
            base, seen = custom_base(name, all_species), {name}
            while base and slugify(base) not in all_species and base not in seen:
                seen.add(base)
                base = custom_base(base, all_species)
            if not base or slugify(base) not in all_species:
                skipped.append(name + ' (sem Pokémon base)')
                continue
            species = fetch(f'pokemon-species/{slugify(base)}')
            poke = fetch(f'pokemon/{default_pokemon(species)}')
            add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks,
                            True, source_types.get(name.lower()), passives=4))
            continue
        species = fetch(f'pokemon-species/{species_slug}')
        poke = fetch(f'pokemon/{form or default_pokemon(species)}')
        add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks, True,
                        source_types.get(name.lower())))
    # Shiny: o mesmo Pokémon (ou customizado) normal, com o sprite Shiny; customizado continua com 4 passivas
    for name in shiny:
        inner = name[len('Shiny '):]
        if inner.startswith('Mega '):
            species_slug, form = mega_form(inner, all_species, all_pokemon)
            if species_slug:
                species = fetch(f'pokemon-species/{species_slug}')
                poke = fetch(f'pokemon/{form or default_pokemon(species)}')
                add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks,
                                True, source_types.get(name.lower()) or source_types.get(inner.lower())))
                continue
        inner_slug = SOURCE_ALIASES.get(inner, slugify(inner))
        is_custom = inner_slug not in all_species and not re.match(r'Alola ', inner)
        base, seen = (inner if not is_custom else custom_base(inner, all_species)), {name, inner}
        if is_custom:
            while base and slugify(base) not in all_species and base not in seen:
                seen.add(base)
                base = custom_base(base, all_species)
        base_slug = inner_slug if not is_custom else (slugify(base) if base else None)
        m = re.match(r'Alola (.+)', inner)
        if m:
            base_slug = slugify(m.group(1))
        if not base_slug or base_slug not in all_species:
            skipped.append(name + ' (sem Pokémon base)')
            continue
        species = fetch(f'pokemon-species/{base_slug}')
        pokemon_slug = f'{base_slug}-alola' if m else default_pokemon(species)
        poke = fetch(f'pokemon/{pokemon_slug}')
        add(build_entry(name, slugify(name), species['id'], poke, species, None, known, real, looks, poke_looks, True,
                        source_types.get(name.lower()) or source_types.get(inner.lower()), passives=4 if is_custom else 2))

    # espécies
    out = [
        '-- Pokémon do Domador. GERADO por tools/pokeapi/generate_pokemon.py a partir da PokeAPI: não edite à mão,',
        '-- mude o gerador e rode de novo. Os campos são os mesmos de POKEMON_SPECIES (ver pokemon_data.lua);',
        '-- dex = número da Pokédex, pokemon = true separa estas espécies dos monstros do Tibia; variant = true marca as',
        '-- formas regionais e os customizados da base de origem (repetem o dex do Pokémon base).',
        '-- O monstro base de cada um fica em data/monster/pokemon/.',
        '',
        'local POKEMON = {',
    ]
    link_megas(result)
    out += [species_lua(sp) for sp in result]
    out += ['}', '', 'for key, species in pairs(POKEMON) do', '\tPOKEMON_SPECIES[key] = species', 'end', '']
    with open(os.path.join(DATA, 'scripts', 'lib', 'pokemon_species.lua'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out))

    # golpes reais
    out = ['-- Golpes reais dos Pokémon (PokeAPI) convertidos para o Domador. GERADO por tools/pokeapi/generate_pokemon.py:',
           '-- não edite à mão. Mesmos campos de POKEMON_MOVES (ver pokemon_data.lua).', '']
    for move_id in sorted(MOVES_OUT):
        out.append(f'POKEMON_MOVES[{lua_str(move_id)}] = {lua_value(MOVES_OUT[move_id])}')
    # ícones possíveis por tipo: a barra troca um ícone repetido no mesmo Pokémon pelo próximo livre (Pokemon.describe)
    out += ['', 'POKEMON_ICON_POOLS = {']
    for t, pool in ICON_POOLS.items():
        out.append('	%s = { %s },' % (t, ', '.join(lua_str(i) for i in pool)))
    out.append('}')
    with open(os.path.join(DATA, 'scripts', 'lib', 'pokemon_moves.lua'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')

    # habilidades reais
    out = ['-- Habilidades reais dos Pokémon (PokeAPI). GERADO por tools/pokeapi/generate_pokemon.py: não edite à mão.',
           '-- spec: o efeito no combate (tools/pokeapi/ability_specs.py, lido pelo motor de habilidades de pokemon.lua).',
           '-- Sem spec, effect aponta para um dos efeitos antigos de POKEMON_ABILITIES (pokemon_data.lua).', '']
    for slug in sorted(ABILITIES_OUT):
        info = ABILITIES_OUT[slug]
        if slug in ABILITY_SPECS:
            # efeito revisado (ability_specs.py): a ficha que o motor de habilidades aplica e a descrição do efeito no jogo
            text, spec = ABILITY_SPECS[slug]
            out.append(f'POKEMON_ABILITIES[{lua_str(slug)}] = {{ name = {lua_str(info["name"])}, description = {lua_str(text)}, '
                       f'spec = {spec} }}')
        else:
            # sem ficha: o efeito aproximado pelas palavras do efeito (ver ability_effect)
            print(f'  habilidade sem ficha em ability_specs.py: {slug} (usando {info["effect"]})')
            out.append(f'POKEMON_ABILITIES[{lua_str(slug)}] = {{ name = {lua_str(info["name"])}, effect = {lua_str(info["effect"])}, '
                       f'description = POKEMON_ABILITIES[{lua_str(info["effect"])}].description }}')
    with open(os.path.join(DATA, 'scripts', 'lib', 'pokemon_species_abilities.lua'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(out) + '\n')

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

    write_pokemon_looks([sp['name'] for sp in result], poke_looks)
    print(f'{len(result)} Pokémon gerados ({len(real)} espécies, {len(regional)} regionais, {len(shiny)} shiny, '
          f'{len(mega)} mega, {len(result) - len(real) - len(regional) - len(shiny) - len(mega)} customizados)')
    print(f'{len(MOVES_OUT)} golpes reais em data/scripts/lib/pokemon_moves.lua')
    for line in skipped:
        print('  fora: ' + line)


if __name__ == '__main__':
    main()
