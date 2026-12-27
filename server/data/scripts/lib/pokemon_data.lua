-- Domador: criaturas capturaveis com nivel, IV/EV, natureza, habilidade, golpes e evolucao.
-- Este arquivo so tem dados (o que da para balancear sem mexer na logica); a logica fica em pokemon.lua.
--
-- Escala de forca: a criatura domada usa o proprio monstro do Tibia como base (vida, ataques do XML,
-- armadura e elementos). Os atributos calculados (nivel, IV, EV e natureza) viram um multiplicador
-- sobre essa base: uma criatura no nivel de referencia (refLevel), com IV medio, sem EV e natureza
-- neutra, tem a mesma forca do monstro selvagem. Abaixo disso e mais fraca, acima e mais forte.

POKEMON = {
	opcode = 211, -- extended opcode do modulo game_pokemon do client

	maxLevel = 100,
	refLevel = 50,
	expRate = 1.0, -- multiplica a experiencia do monstro morto
	-- experiencia total para chegar ao nivel n: floor(expCurve * n^3)
	expCurve = 0.8,

	-- natureza (+10% num atributo, -10% em outro): desligada, toda criatura conta como Equilibrada. A sorteada continua
	-- gravada na esfera e volta a valer ao ligar
	useNatures = false,

	maxIv = 31,
	maxEv = 252, -- por atributo
	maxEvTotal = 510,

	shinyChance = 1 / 500, -- criatura rara (brilhante): so visual, como manda a tradicao
	captureRange = 6,
	corpseTime = 120, -- segundos em que o corpo do monstro derrotado ainda pode ser capturado
	moveGlobalCooldown = 0, -- ms entre dois golpes quaisquer (0 = sem recarga global: cada golpe só tem a sua)
	passivePower = 0.6, -- passiva (golpe que dispara sozinho, species.passives) causa esta fração do golpe normal
	passiveCooldown = 6000, -- ms entre dois disparos da mesma passiva
	-- clones do Double Team e do Team (golpes em lib/pokemon_species_clones.lua)
	cloneDamage = 0.5, -- fração do dano da criatura que cada clone causa
	cloneHealth = 0.3, -- fração da vida máxima da criatura que cada clone tem
	combatInterval = 50, -- ms do ciclo que manda a criatura atacar e solta os golpes automaticos
	followSpeedBonus = 20, -- fora de combate a criatura anda na velocidade do jogador + isto
	-- seguindo o jogador, a criatura só aparece do lado dele quando sai da tela (ou vai para outro andar)
	viewRange = { x = 8, y = 6 }, -- sqm visíveis do centro da tela para cada lado
	autoHealBelow = 50, -- golpe automatico de cura so com a vida abaixo desta %
	autoStorage = 45100, -- storage do jogador: golpes automaticos ligados (1) ou nao
	autoMegaStorage = 45101, -- storage do jogador: Mega Evolução automática ao entrar em combate (1) ou não
	autoTargetStorage = 45102, -- storage do jogador: alvo automático (1) ou não
	peaceStorage = 45103, -- storage do jogador: modo paz (/paz), Pokémon selvagem não ataca (1) ou ataca
	autoTargetRange = 6, -- alvo automático: distância máxima (em sqm) do selvagem até a criatura
	maxMoves = 13,
	-- Mega Evolução (golpe "Mega Evolução" dos Pokémon com species.megas, ver Pokemon.megaEvolve)
	megaCooldown = 60000, -- ms até poder mega evoluir de novo (conta a partir da transformação)
	megaDuration = 0, -- ms que a forma Mega dura; 0 = até voltar para a esfera ou desmaiar

	-- cura dentro da esfera: % da vida maxima por minuto guardada (nao revive desmaiada)
	ballRegenPerMinute = 2,
	-- MP: golpe gasta MP (Pokemon.moveMpCost); máximo mpBase + mpPerLevel * nível. Regenera mpRegenPercent do máximo
	-- por segundo fora da esfera e mpBallRegenPercent por segundo guardado; a Enfermeira Joy enche (mpRefillStorage)
	mpBase = 100,
	mpPerLevel = 2,
	mpRegenPercent = 5,
	mpBallRegenPercent = 5,
	mpSupportCost = 12, -- % do máximo para cura e buff
	mpMinCost = 3, -- % mínimo/máximo de um golpe de dano (poder / 20 + 2)
	mpMaxCost = 20,
	mpRefillStorage = 45104, -- storage do jogador: os.time() da última cura na Enfermeira Joy
	thinkInterval = 2000, -- ms do ciclo que salva a vida, aplica regeneracao e confere a esfera
	regenAbilityPercent = 3, -- habilidade Regeneracao: % da vida a cada ciclo
	moveCooldownMult = 0.9, -- recarga de todos os golpes das criaturas (0.9 = 10% menor)
	-- Despertar da Floresta (status do jogador: liga com um Shiny Torterra na equipe): a criatura que está fora
	-- regenera mais vida e MP, o treinador regenera vida e os golpes dela ficam precisos (a esquiva do alvo não funciona)
	forestHpRegenPercent = 2, -- % da vida da criatura e do treinador a cada ciclo
	forestMpRegenPercent = 5, -- % do MP por segundo, somado ao mpRegenPercent

	-- esferas vazias (empilhaveis); ao capturar, viram a esfera cheia (nao empilhavel)
	balls = {
		[2143] = { id = "simples", alias = "poke", name = "Poké Ball", bonus = 1, filled = 12508, effect = CONST_ANI_SMALLHOLY },
		[2144] = { id = "superior", alias = "great", name = "Great Ball", bonus = 1.5, filled = 2178, effect = CONST_ANI_ENERGYBALL },
		[5022] = { id = "suprema", alias = "ultra", name = "Ultra Ball", bonus = 2, filled = 2192, effect = CONST_ANI_REDSTAR },
		[12410] = { id = "absoluta", alias = "master", name = "Master Ball", bonus = 0, guaranteed = true, filled = 2176, effect = CONST_ANI_GREENSTAR },
	},

	-- itens usados na esfera cheia ou na criatura que esta fora
	items = {
		[4839] = { kind = "heal", percent = 50, name = "Potion" },
		[5885] = { kind = "revive", percent = 50, name = "Revive" },
		[7281] = { kind = "level", name = "Rare Candy" },
		-- vitaminas: +10 EV no atributo (respeita os limites de EV)
		[6550] = { kind = "vitamin", stat = "hp", amount = 10, name = "HP Up" },
		[6547] = { kind = "vitamin", stat = "atk", amount = 10, name = "Protein" },
		[6551] = { kind = "vitamin", stat = "def", amount = 10, name = "Iron" },
		[6548] = { kind = "vitamin", stat = "spatk", amount = 10, name = "Calcium" },
		[6549] = { kind = "vitamin", stat = "spdef", amount = 10, name = "Zinc" },
		[4849] = { kind = "vitamin", stat = "speed", amount = 10, name = "Carbos" },
		-- pedras de evolucao (a especie diz qual pedra usa; o mapa pedra -> item fica em tools/pokeapi/generate_pokemon.py)
		[9980] = { kind = "stone", name = "Fire Stone" },
		[9941] = { kind = "stone", name = "Thunder Stone" },
		[9942] = { kind = "stone", name = "Water Stone" },
		[2155] = { kind = "stone", name = "Leaf Stone" },
		[2150] = { kind = "stone", name = "Moon Stone" },
		[9970] = { kind = "stone", name = "Sun Stone" },
		[2145] = { kind = "stone", name = "Shiny Stone" },
		[2153] = { kind = "stone", name = "Dusk Stone" },
		[2158] = { kind = "stone", name = "Dawn Stone" },
		[2146] = { kind = "stone", name = "Ice Stone" },
	},

	-- precos de quem vende esferas e itens (NPC Curandeira Lia)
	shop = {
		{ id = 2143, price = 100 },
		{ id = 2144, price = 400 },
		{ id = 5022, price = 1200 },
		{ id = 4839, price = 150 },
		{ id = 5885, price = 600 },
		{ id = 25377, price = 5000 }, -- IV Reroll Ticket (lib/pokemon_build.lua)
	},
}

POKEMON_STATS = { "hp", "atk", "def", "spatk", "spdef", "speed" }

-- tier da criatura (campo tier da esfera, índice nesta lista; 0 = esfera antiga, vale como o primeiro). Por enquanto
-- só aparece no tooltip, com a cor do tier
POKEMON_TIERS = {
	{ name = "Comum", color = "#c8c8c8" },
	{ name = "Incomum", color = "#4cd964" },
	{ name = "Raro", color = "#3ea8ff" },
	{ name = "Épico", color = "#b45cff" },
	{ name = "Lendário", color = "#ffa31a" },
	{ name = "Mítico", color = "#ff3d6e" },
}
POKEMON_STAT_NAMES = {
	hp = "PV", atk = "Ataque", def = "Defesa", spatk = "At. Especial", spdef = "Def. Especial", speed = "Velocidade",
}

-- tipos: cada um e um tipo de dano do Tibia (a resistencia do alvo vem do XML do monstro)
-- os 18 tipos Pokémon. combat = tipo de dano do TFS (cor do número e habilidades de absorver); a efetividade é a de
-- POKEMON_TYPE_CHART (aplicada em Pokemon.onHealthChange no golpe de uma criatura domada)
POKEMON_TYPES = {
	normal = { name = "Normal", combat = COMBAT_PHYSICALDAMAGE, color = "#a8a77a" },
	fire = { name = "Fogo", combat = COMBAT_FIREDAMAGE, color = "#ee8130" },
	water = { name = "Água", combat = COMBAT_DROWNDAMAGE, color = "#6390f0" },
	electric = { name = "Elétrico", combat = COMBAT_ENERGYDAMAGE, color = "#f7d02c" },
	grass = { name = "Planta", combat = COMBAT_EARTHDAMAGE, color = "#7ac74c" },
	ice = { name = "Gelo", combat = COMBAT_ICEDAMAGE, color = "#96d9d6" },
	fighting = { name = "Lutador", combat = COMBAT_PHYSICALDAMAGE, color = "#c22e28" },
	poison = { name = "Venenoso", combat = COMBAT_EARTHDAMAGE, color = "#a33ea1" },
	ground = { name = "Terrestre", combat = COMBAT_EARTHDAMAGE, color = "#e2bf65" },
	flying = { name = "Voador", combat = COMBAT_PHYSICALDAMAGE, color = "#a98ff3" },
	psychic = { name = "Psíquico", combat = COMBAT_HOLYDAMAGE, color = "#f95587" },
	bug = { name = "Inseto", combat = COMBAT_EARTHDAMAGE, color = "#a6b91a" },
	rock = { name = "Pedra", combat = COMBAT_PHYSICALDAMAGE, color = "#b6a136" },
	ghost = { name = "Fantasma", combat = COMBAT_DEATHDAMAGE, color = "#735797" },
	dragon = { name = "Dragão", combat = COMBAT_ENERGYDAMAGE, color = "#6f35fc" },
	dark = { name = "Sombrio", combat = COMBAT_DEATHDAMAGE, color = "#705746" },
	steel = { name = "Aço", combat = COMBAT_PHYSICALDAMAGE, color = "#b7b7ce" },
	fairy = { name = "Fada", combat = COMBAT_HOLYDAMAGE, color = "#d685ad" },
	-- tipos próprios do servidor (quem tem: lib/pokemon_species_types.lua)
	crystal = { name = "Cristal", combat = COMBAT_ICEDAMAGE, color = "#7fd8e8" },
	gold = { name = "Ouro", combat = COMBAT_PHYSICALDAMAGE, color = "#d4a24c" },
}

-- efetividade: POKEMON_TYPE_CHART[tipo do golpe][tipo de quem recebe] (o que não está aqui é 1). Com dois tipos, multiplica.
POKEMON_TYPE_CHART = {
	normal = { rock = 0.5, ghost = 0, steel = 0.5 },
	fire = { fire = 0.5, water = 0.5, grass = 2, ice = 2, bug = 2, rock = 0.5, dragon = 0.5, steel = 2 },
	water = { fire = 2, water = 0.5, grass = 0.5, ground = 2, rock = 2, dragon = 0.5 },
	electric = { water = 2, electric = 0.5, grass = 0.5, ground = 0, flying = 2, dragon = 0.5 },
	grass = { fire = 0.5, water = 2, grass = 0.5, poison = 0.5, ground = 2, flying = 0.5, bug = 0.5, rock = 2, dragon = 0.5, steel = 0.5 },
	ice = { fire = 0.5, water = 0.5, grass = 2, ice = 0.5, ground = 2, flying = 2, dragon = 2, steel = 0.5 },
	fighting = { normal = 2, ice = 2, poison = 0.5, flying = 0.5, psychic = 0.5, bug = 0.5, rock = 2, ghost = 0, dark = 2, steel = 2, fairy = 0.5 },
	poison = { grass = 2, poison = 0.5, ground = 0.5, rock = 0.5, ghost = 0.5, steel = 0, fairy = 2 },
	ground = { fire = 2, electric = 2, grass = 0.5, poison = 2, flying = 0, bug = 0.5, rock = 2, steel = 2 },
	flying = { electric = 0.5, grass = 2, fighting = 2, bug = 2, rock = 0.5, steel = 0.5 },
	psychic = { fighting = 2, poison = 2, psychic = 0.5, dark = 0, steel = 0.5 },
	bug = { fire = 0.5, grass = 2, fighting = 0.5, poison = 0.5, flying = 0.5, psychic = 2, ghost = 0.5, dark = 2, steel = 0.5, fairy = 0.5 },
	rock = { fire = 2, ice = 2, fighting = 0.5, ground = 0.5, flying = 2, bug = 2, steel = 0.5 },
	ghost = { normal = 0, psychic = 2, ghost = 2, dark = 0.5 },
	dragon = { dragon = 2, steel = 0.5, fairy = 0 },
	dark = { fighting = 0.5, psychic = 2, ghost = 2, dark = 0.5, fairy = 0.5 },
	steel = { fire = 0.5, water = 0.5, electric = 0.5, ice = 2, rock = 2, steel = 0.5, fairy = 2 },
	fairy = { fire = 0.5, fighting = 2, poison = 0.5, dragon = 2, dark = 2, steel = 0.5, gold = 0.5 },
	-- tipos próprios: Cristal (forte contra Dragão, Sombrio e Gelo) e Ouro (forte contra Psíquico, Fada e Fantasma)
	crystal = { dragon = 2, dark = 2, ice = 2, fire = 0.5, steel = 0.5, crystal = 0.5 },
	gold = { psychic = 2, fairy = 2, ghost = 2, fire = 0.5, steel = 0.5, gold = 0.5 },
}
-- o que acerta os tipos próprios: Cristal é fraco a Lutador, Terrestre e Aço e resiste a Dragão, Sombrio, Psíquico e
-- Gelo; Ouro é fraco a Fogo, Terrestre e Água, resiste a Normal e Inseto e é imune a Venenoso (Fada já ficou acima)
for attack, row in pairs({
	fighting = { crystal = 2 }, ground = { crystal = 2, gold = 2 }, steel = { crystal = 2 },
	dragon = { crystal = 0.5 }, dark = { crystal = 0.5 }, psychic = { crystal = 0.5 }, ice = { crystal = 0.5 },
	fire = { gold = 2 }, water = { gold = 2 }, normal = { gold = 0.5 }, bug = { gold = 0.5 }, poison = { gold = 0 },
}) do
	for defend, value in pairs(row) do
		POKEMON_TYPE_CHART[attack][defend] = value
	end
end

-- natureza: +10% em um atributo e -10% em outro (iguais = neutra)
POKEMON_NATURES = {
	{ name = "Equilibrada" },
	{ name = "Impulsiva", up = "atk", down = "def" },
	{ name = "Bruta", up = "atk", down = "spatk" },
	{ name = "Imprudente", up = "atk", down = "spdef" },
	{ name = "Destemida", up = "atk", down = "speed" },
	{ name = "Paciente", up = "def", down = "atk" },
	{ name = "Neutra" },
	{ name = "Firme", up = "def", down = "spatk" },
	{ name = "Despreocupada", up = "def", down = "spdef" },
	{ name = "Sossegada", up = "def", down = "speed" },
	{ name = "Estudiosa", up = "spatk", down = "atk" },
	{ name = "Sonhadora", up = "spatk", down = "def" },
	{ name = "Tranquila" },
	{ name = "Excentrica", up = "spatk", down = "spdef" },
	{ name = "Meticulosa", up = "spatk", down = "speed" },
	{ name = "Serena", up = "spdef", down = "atk" },
	{ name = "Delicada", up = "spdef", down = "def" },
	{ name = "Prudente", up = "spdef", down = "spatk" },
	{ name = "Comum" },
	{ name = "Orgulhosa", up = "spdef", down = "speed" },
	{ name = "Agil", up = "speed", down = "atk" },
	{ name = "Afobada", up = "speed", down = "def" },
	{ name = "Animada", up = "speed", down = "spatk" },
	{ name = "Inquieta", up = "speed", down = "spdef" },
	{ name = "Estavel" },
}

-- habilidades passivas (o efeito de cada uma esta em pokemon.lua, procurando pelo id)
POKEMON_ABILITIES = {
	couro_grosso = { name = "Couro Grosso", description = "Recebe 25% menos dano físico." },
	carapaca = { name = "Carapaça", description = "Recebe 15% menos dano de todos os tipos." },
	corpo_igneo = { name = "Corpo Ígneo", description = "Dano de fogo recebido cura metade do valor." },
	corpo_gelido = { name = "Corpo Gélido", description = "Dano de gelo recebido cura metade do valor." },
	condutor = { name = "Condutor", description = "Dano de energia recebido cura metade do valor." },
	raizes = { name = "Raízes", description = "Dano de terra recebido cura metade do valor." },
	aura_sagrada = { name = "Aura Sagrada", description = "Recebe 40% menos dano de trevas." },
	regeneracao = { name = "Regeneração", description = "Recupera vida aos poucos durante a batalha." },
	sanguessuga = { name = "Sanguessuga", description = "Cura 15% do dano que causa." },
	furia = { name = "Fúria", description = "Causa 30% mais dano com menos de 35% de vida." },
	ferocidade = { name = "Ferocidade", description = "Causa 10% mais dano." },
	pes_ligeiros = { name = "Pés Ligeiros", description = "Anda 20% mais rápido." },
	olho_critico = { name = "Olho Crítico", description = "12% de chance de causar 50% a mais de dano." },
	esquiva = { name = "Esquiva", description = "10% de chance de desviar de um ataque." },
	espinhos = { name = "Espinhos", description = "Devolve 20% do dano corpo a corpo recebido." },
	toxina = { name = "Toxina", description = "Ataques têm 20% de chance de envenenar." },
}

-- golpes: power = % do dano base da especie (100 = um ataque normal da especie)
--   icon: magia do Tibia cujo icone aparece na barra de golpes do client (modules/gamelib/spells.lua)
--   type: tipo do dano; range: distancia maxima; cooldown em ms
--   area: raio em volta da criatura (sem area = so o alvo)
--   shoot: efeito de distancia ate o alvo; effect: efeito no alvo
--   heal: % da vida maxima (golpe de cura); drain: % do dano que vira cura
--   condition: { type = "poison"|"burn"|"slow", chance = %, power = % do dano base, ticks }
--   buff: { stat = "def"|"dmg", value = multiplicador, duration = ms }
POKEMON_MOVES = {
	investida = { name = "Investida", icon = "Brutal Strike", type = "normal", power = 60, range = 1, cooldown = 4000, effect = CONST_ME_HITAREA },
	mordida = { name = "Mordida", icon = "Physical Strike", type = "normal", power = 85, range = 1, cooldown = 6000, effect = CONST_ME_DRAWBLOOD },
	garra_feroz = { name = "Garra Feroz", icon = "Front Sweep", type = "normal", power = 120, range = 1, cooldown = 9000, effect = CONST_ME_DRAWBLOOD },
	pedrada = { name = "Pedrada", icon = "Whirlwind Throw", type = "rock", power = 80, range = 5, cooldown = 6000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA },
	pancada_sismica = { name = "Pancada Sísmica", icon = "Groundshaker", type = "fighting", power = 90, area = 1, cooldown = 12000, effect = CONST_ME_GROUNDSHAKER },
	furia_selvagem = { name = "Fúria Selvagem", icon = "Fierce Berserk", type = "normal", power = 170, range = 1, cooldown = 20000, effect = CONST_ME_EXPLOSIONAREA },

	brasa = { name = "Brasa", icon = "Flame Strike", type = "fire", power = 70, range = 4, cooldown = 5000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA,
		condition = { type = "burn", chance = 20, power = 10, ticks = 5 } },
	sopro_de_fogo = { name = "Sopro de Fogo", icon = "Fire Wave", type = "fire", power = 130, range = 5, cooldown = 12000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK },
	erupcao = { name = "Erupção", icon = "Hells Core", type = "fire", power = 150, area = 2, cooldown = 20000, effect = CONST_ME_FIREAREA },

	estilhaco_de_gelo = { name = "Estilhaço de Gelo", icon = "Ice Strike", type = "ice", power = 70, range = 4, cooldown = 5000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_ICEATTACK },
	sopro_glacial = { name = "Sopro Glacial", icon = "Ice Wave", type = "ice", power = 125, range = 5, cooldown = 12000, shoot = CONST_ANI_ICE, effect = CONST_ME_GIANTICE,
		condition = { type = "slow", chance = 30, ticks = 4 } },
	nevasca = { name = "Nevasca", icon = "Eternal Winter", type = "ice", power = 140, area = 2, cooldown = 18000, effect = CONST_ME_ICETORNADO },

	faisca = { name = "Faísca", icon = "Energy Strike", type = "electric", power = 70, range = 4, cooldown = 5000, shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT },
	trovao = { name = "Trovão", icon = "Lightning", type = "electric", power = 140, range = 5, cooldown = 14000, shoot = CONST_ANI_ENERGYBALL, effect = CONST_ME_BIGCLOUDS },
	tempestade = { name = "Tempestade", icon = "Rage of the Skies", type = "electric", power = 145, area = 2, cooldown = 20000, effect = CONST_ME_ENERGYAREA },

	ferroada = { name = "Ferroada Venenosa", icon = "Envenom", type = "poison", power = 55, range = 3, cooldown = 5000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON,
		condition = { type = "poison", chance = 50, power = 8, ticks = 8 } },
	teia = { name = "Teia", icon = "Paralyze", type = "bug", power = 30, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_POFF,
		condition = { type = "slow", chance = 100, ticks = 6 } },
	pedra_afiada = { name = "Pedra Afiada", icon = "Terra Strike", type = "rock", power = 115, range = 4, cooldown = 10000, shoot = CONST_ANI_SMALLSTONE, effect = CONST_ME_STONES },
	terremoto = { name = "Terremoto", icon = "Wrath of Nature", type = "ground", power = 140, area = 2, cooldown = 18000, effect = CONST_ME_GROUNDSHAKER },

	luz_sagrada = { name = "Luz Sagrada", icon = "Divine Missile", type = "fairy", power = 90, range = 4, cooldown = 8000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_HOLYDAMAGE },
	julgamento = { name = "Julgamento", icon = "Divine Caldera", type = "psychic", power = 170, range = 5, cooldown = 20000, shoot = CONST_ANI_HOLY, effect = CONST_ME_HOLYAREA },

	toque_sombrio = { name = "Toque Sombrio", icon = "Death Strike", type = "ghost", power = 70, range = 3, cooldown = 5000, shoot = CONST_ANI_DEATH, effect = CONST_ME_MORTAREA },
	drenar_vida = { name = "Drenar Vida", icon = "Curse", type = "dark", power = 90, range = 3, cooldown = 10000, shoot = CONST_ANI_SUDDENDEATH, effect = CONST_ME_MAGIC_RED, drain = 50 },
	ceifar = { name = "Ceifar", icon = "Sudden Death", type = "ghost", power = 160, area = 2, cooldown = 20000, effect = CONST_ME_MORTAREA },

	recuperar = { name = "Recuperar", icon = "Intense Healing", type = "normal", heal = 30, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN },
	endurecer = { name = "Endurecer", icon = "Protector", type = "normal", buff = { stat = "def", value = 0.6, duration = 6000 }, cooldown = 25000, effect = CONST_ME_BLOCKHIT },
	concentracao = { name = "Concentração", icon = "Blood Rage", type = "normal", buff = { stat = "dmg", value = 1.4, duration = 6000 }, cooldown = 25000, effect = CONST_ME_MAGIC_BLUE },
}

-- especies: a chave e o nome do monstro no monsters.xml (minusculo)
--   types: 1 ou 2 tipos (golpe do mesmo tipo da +20%)
--   base: atributos base (escala 1-255; o formato importa: quem tem mais ataque cresce mais no ataque)
--   catchRate: 3 (dificil) a 255 (facil); wildLevel: nivel sorteado na captura
--   abilities: uma e sorteada na captura; evYield: EV que da para quem derrota
--   moves: { nivel, golpe }; a criatura usa os ultimos 4 que aprendeu
--   evolutions: { to = especie, level = n } ou { to = especie, item = id da pedra }
--   damage: dano base dos golpes (sem isso: 12% da vida do monstro)
POKEMON_SPECIES = {
	-- ratos
	["rat"] = {
		types = { "normal" }, base = { hp = 30, atk = 56, def = 35, spatk = 25, spdef = 35, speed = 72 },
		catchRate = 255, wildLevel = { 2, 6 }, abilities = { "pes_ligeiros", "furia" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 10, "concentracao" } },
		evolutions = { { to = "cave rat", level = 14 } },
	},
	["cave rat"] = {
		types = { "normal" }, base = { hp = 55, atk = 81, def = 60, spatk = 50, spdef = 70, speed = 97 },
		catchRate = 127, wildLevel = { 12, 18 }, abilities = { "pes_ligeiros", "furia" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 10, "concentracao" }, { 18, "garra_feroz" }, { 30, "furia_selvagem" } },
	},

	-- insetos do deserto
	["larva"] = {
		types = { "bug" }, base = { hp = 45, atk = 40, def = 55, spatk = 30, spdef = 40, speed = 35 },
		catchRate = 255, wildLevel = { 3, 8 }, abilities = { "carapaca", "regeneracao" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 4, "teia" }, { 9, "ferroada" } },
		evolutions = { { to = "scarab", level = 20 } },
	},
	["scarab"] = {
		types = { "bug" }, base = { hp = 60, atk = 75, def = 90, spatk = 45, spdef = 60, speed = 50 },
		catchRate = 120, wildLevel = { 18, 26 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 4, "teia" }, { 9, "ferroada" }, { 20, "pedra_afiada" }, { 28, "endurecer" } },
		evolutions = { { to = "ancient scarab", level = 42 } },
	},
	["ancient scarab"] = {
		types = { "bug", "ghost" }, base = { hp = 80, atk = 100, def = 125, spatk = 70, spdef = 85, speed = 45 },
		catchRate = 45, wildLevel = { 40, 50 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 3 },
		moves = { { 1, "ferroada" }, { 20, "pedra_afiada" }, { 28, "endurecer" }, { 42, "terremoto" }, { 55, "ceifar" } },
	},

	-- lobos
	["wolf"] = {
		types = { "normal" }, base = { hp = 40, atk = 60, def = 40, spatk = 30, spdef = 35, speed = 75 },
		catchRate = 200, wildLevel = { 4, 9 }, abilities = { "pes_ligeiros", "ferocidade" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 6, "mordida" } },
		evolutions = { { to = "war wolf", level = 18 } },
	},
	["war wolf"] = {
		types = { "normal" }, base = { hp = 65, atk = 90, def = 60, spatk = 40, spdef = 55, speed = 95 },
		catchRate = 90, wildLevel = { 16, 24 }, abilities = { "pes_ligeiros", "ferocidade" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 6, "mordida" }, { 18, "garra_feroz" }, { 26, "concentracao" } },
		evolutions = { { to = "werewolf", level = 36 } },
	},
	["werewolf"] = {
		types = { "normal", "dark" }, base = { hp = 90, atk = 120, def = 80, spatk = 60, spdef = 70, speed = 100 },
		catchRate = 45, wildLevel = { 34, 44 }, abilities = { "furia", "regeneracao" }, evYield = { atk = 3 },
		moves = { { 1, "mordida" }, { 18, "garra_feroz" }, { 26, "concentracao" }, { 36, "drenar_vida" }, { 48, "furia_selvagem" } },
	},
	["winter wolf"] = {
		types = { "ice" }, base = { hp = 55, atk = 70, def = 50, spatk = 65, spdef = 55, speed = 90 },
		catchRate = 150, wildLevel = { 8, 16 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 1, spatk = 1 },
		moves = { { 1, "mordida" }, { 8, "estilhaco_de_gelo" }, { 16, "sopro_glacial" }, { 30, "nevasca" } },
	},

	-- aranhas
	["spider"] = {
		types = { "bug" }, base = { hp = 35, atk = 50, def = 40, spatk = 40, spdef = 40, speed = 60 },
		catchRate = 255, wildLevel = { 2, 6 }, abilities = { "toxina", "esquiva" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 4, "teia" } },
		evolutions = { { to = "poison spider", level = 12 } },
	},
	["poison spider"] = {
		types = { "bug", "poison" }, base = { hp = 50, atk = 65, def = 50, spatk = 60, spdef = 50, speed = 70 },
		catchRate = 190, wildLevel = { 10, 16 }, abilities = { "toxina", "esquiva" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 4, "teia" }, { 12, "ferroada" } },
		evolutions = { { to = "giant spider", level = 36 } },
	},
	["giant spider"] = {
		types = { "bug", "poison" }, base = { hp = 90, atk = 105, def = 85, spatk = 90, spdef = 75, speed = 80 },
		catchRate = 40, wildLevel = { 34, 46 }, abilities = { "toxina", "couro_grosso" }, evYield = { atk = 1, spatk = 2 },
		moves = { { 4, "teia" }, { 12, "ferroada" }, { 36, "pedra_afiada" }, { 44, "terremoto" }, { 52, "garra_feroz" } },
	},

	-- serpentes
	["snake"] = {
		types = { "poison" }, base = { hp = 35, atk = 55, def = 40, spatk = 45, spdef = 45, speed = 55 },
		catchRate = 255, wildLevel = { 2, 7 }, abilities = { "toxina", "esquiva" }, evYield = { atk = 1 },
		moves = { { 1, "mordida" }, { 6, "ferroada" } },
		evolutions = { { to = "cobra", level = 22 } },
	},
	["cobra"] = {
		types = { "poison" }, base = { hp = 60, atk = 85, def = 60, spatk = 75, spdef = 70, speed = 85 },
		catchRate = 90, wildLevel = { 20, 28 }, abilities = { "toxina", "esquiva" }, evYield = { atk = 2 },
		moves = { { 1, "mordida" }, { 6, "ferroada" }, { 22, "pedra_afiada" }, { 30, "concentracao" } },
	},

	-- dragoes
	["dragon hatchling"] = {
		types = { "fire", "dragon" }, base = { hp = 50, atk = 64, def = 50, spatk = 60, spdef = 50, speed = 50 },
		catchRate = 60, wildLevel = { 8, 16 }, abilities = { "corpo_igneo", "furia" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 6, "brasa" }, { 14, "mordida" } },
		evolutions = { { to = "dragon", level = 30 } },
	},
	["dragon"] = {
		types = { "fire", "dragon" }, base = { hp = 80, atk = 95, def = 85, spatk = 100, spdef = 80, speed = 70 },
		catchRate = 30, wildLevel = { 28, 40 }, abilities = { "corpo_igneo", "furia" }, evYield = { spatk = 2 },
		moves = { { 6, "brasa" }, { 14, "mordida" }, { 30, "sopro_de_fogo" }, { 38, "garra_feroz" }, { 46, "erupcao" } },
		evolutions = { { to = "dragon lord", item = 9980 } },
	},
	["dragon lord hatchling"] = {
		types = { "fire", "dragon" }, base = { hp = 60, atk = 74, def = 60, spatk = 75, spdef = 60, speed = 60 },
		catchRate = 45, wildLevel = { 14, 22 }, abilities = { "corpo_igneo", "ferocidade" }, evYield = { spatk = 1 },
		moves = { { 1, "brasa" }, { 10, "mordida" }, { 20, "sopro_de_fogo" } },
		evolutions = { { to = "dragon lord", level = 45 } },
	},
	["dragon lord"] = {
		types = { "fire", "dragon" }, base = { hp = 95, atk = 115, def = 95, spatk = 130, spdef = 95, speed = 80 },
		catchRate = 6, wildLevel = { 45, 60 }, abilities = { "corpo_igneo", "ferocidade" }, evYield = { spatk = 3 },
		moves = { { 14, "mordida" }, { 30, "sopro_de_fogo" }, { 38, "garra_feroz" }, { 46, "erupcao" }, { 60, "concentracao" } },
	},
	["frost dragon hatchling"] = {
		types = { "ice", "dragon" }, base = { hp = 55, atk = 60, def = 55, spatk = 65, spdef = 55, speed = 50 },
		catchRate = 45, wildLevel = { 12, 20 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 6, "estilhaco_de_gelo" }, { 14, "mordida" } },
		evolutions = { { to = "frost dragon", level = 35 } },
	},
	["frost dragon"] = {
		types = { "ice", "dragon" }, base = { hp = 90, atk = 100, def = 90, spatk = 115, spdef = 90, speed = 70 },
		catchRate = 15, wildLevel = { 35, 48 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spatk = 2, def = 1 },
		moves = { { 6, "estilhaco_de_gelo" }, { 14, "mordida" }, { 35, "sopro_glacial" }, { 42, "nevasca" }, { 50, "garra_feroz" } },
	},

	-- elementais
	["fire elemental"] = {
		types = { "fire" }, base = { hp = 45, atk = 50, def = 45, spatk = 80, spdef = 55, speed = 65 },
		catchRate = 120, wildLevel = { 12, 20 }, abilities = { "corpo_igneo", "furia" }, evYield = { spatk = 1 },
		moves = { { 1, "brasa" }, { 15, "sopro_de_fogo" } },
		evolutions = { { to = "blazing fire elemental", level = 30 } },
	},
	["blazing fire elemental"] = {
		types = { "fire" }, base = { hp = 65, atk = 65, def = 60, spatk = 105, spdef = 70, speed = 75 },
		catchRate = 60, wildLevel = { 28, 38 }, abilities = { "corpo_igneo", "furia" }, evYield = { spatk = 2 },
		moves = { { 1, "brasa" }, { 15, "sopro_de_fogo" }, { 30, "erupcao" } },
		evolutions = { { to = "massive fire elemental", level = 50 } },
	},
	["massive fire elemental"] = {
		types = { "fire" }, base = { hp = 90, atk = 80, def = 80, spatk = 130, spdef = 90, speed = 70 },
		catchRate = 25, wildLevel = { 48, 60 }, abilities = { "corpo_igneo", "furia" }, evYield = { spatk = 3 },
		moves = { { 1, "brasa" }, { 15, "sopro_de_fogo" }, { 30, "erupcao" }, { 50, "concentracao" } },
	},
	["energy elemental"] = {
		types = { "electric" }, base = { hp = 50, atk = 50, def = 50, spatk = 90, spdef = 60, speed = 85 },
		catchRate = 60, wildLevel = { 25, 35 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { spatk = 1, speed = 1 },
		moves = { { 1, "faisca" }, { 20, "trovao" }, { 30, "tempestade" } },
		evolutions = { { to = "massive energy elemental", level = 45 } },
	},
	["massive energy elemental"] = {
		types = { "electric" }, base = { hp = 80, atk = 70, def = 75, spatk = 125, spdef = 85, speed = 100 },
		catchRate = 20, wildLevel = { 45, 58 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { spatk = 2, speed = 1 },
		moves = { { 1, "faisca" }, { 20, "trovao" }, { 30, "tempestade" }, { 45, "concentracao" } },
	},
	["earth elemental"] = {
		types = { "ground", "rock" }, base = { hp = 70, atk = 75, def = 95, spatk = 55, spdef = 60, speed = 35 },
		catchRate = 60, wildLevel = { 25, 35 }, abilities = { "raizes", "carapaca" }, evYield = { def = 2 },
		moves = { { 1, "pedrada" }, { 20, "pedra_afiada" }, { 30, "terremoto" } },
		evolutions = { { to = "massive earth elemental", level = 45 } },
	},
	["massive earth elemental"] = {
		types = { "ground", "rock" }, base = { hp = 100, atk = 100, def = 130, spatk = 70, spdef = 80, speed = 35 },
		catchRate = 20, wildLevel = { 45, 58 }, abilities = { "raizes", "carapaca" }, evYield = { def = 3 },
		moves = { { 1, "pedrada" }, { 20, "pedra_afiada" }, { 30, "terremoto" }, { 45, "endurecer" } },
	},
	["water elemental"] = {
		types = { "water" }, base = { hp = 65, atk = 55, def = 60, spatk = 80, spdef = 85, speed = 55 },
		catchRate = 60, wildLevel = { 25, 35 }, abilities = { "corpo_gelido", "regeneracao" }, evYield = { spdef = 2 },
		moves = { { 1, "estilhaco_de_gelo" }, { 10, "ferroada" }, { 25, "recuperar" }, { 32, "nevasca" } },
		evolutions = { { to = "massive water elemental", level = 45 } },
	},
	["massive water elemental"] = {
		types = { "water" }, base = { hp = 95, atk = 70, def = 85, spatk = 110, spdef = 115, speed = 60 },
		catchRate = 20, wildLevel = { 45, 58 }, abilities = { "corpo_gelido", "regeneracao" }, evYield = { spdef = 3 },
		moves = { { 10, "ferroada" }, { 25, "recuperar" }, { 32, "nevasca" }, { 45, "sopro_glacial" } },
	},

	-- mortos-vivos
	["skeleton"] = {
		types = { "ghost" }, base = { hp = 40, atk = 55, def = 50, spatk = 40, spdef = 35, speed = 40 },
		catchRate = 220, wildLevel = { 4, 10 }, abilities = { "couro_grosso", "furia" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 7, "toque_sombrio" } },
		evolutions = { { to = "ghoul", level = 20 } },
	},
	["ghoul"] = {
		types = { "ghost" }, base = { hp = 65, atk = 75, def = 65, spatk = 60, spdef = 55, speed = 40 },
		catchRate = 120, wildLevel = { 18, 26 }, abilities = { "sanguessuga", "couro_grosso" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 7, "toque_sombrio" }, { 20, "drenar_vida" }, { 28, "mordida" } },
		evolutions = { { to = "demon skeleton", item = 9941 } },
	},
	["demon skeleton"] = {
		types = { "ghost", "dark" }, base = { hp = 85, atk = 100, def = 90, spatk = 85, spdef = 75, speed = 55 },
		catchRate = 45, wildLevel = { 30, 40 }, abilities = { "sanguessuga", "couro_grosso" }, evYield = { atk = 2 },
		moves = { { 7, "toque_sombrio" }, { 20, "drenar_vida" }, { 28, "mordida" }, { 36, "ceifar" } },
	},
	["ghost"] = {
		types = { "ghost" }, base = { hp = 55, atk = 50, def = 45, spatk = 95, spdef = 85, speed = 80 },
		catchRate = 60, wildLevel = { 20, 32 }, abilities = { "esquiva", "sanguessuga" }, evYield = { spatk = 2 },
		moves = { { 1, "toque_sombrio" }, { 15, "drenar_vida" }, { 30, "ceifar" } },
	},

	-- ciclopes
	["cyclops"] = {
		types = { "normal", "fighting" }, base = { hp = 85, atk = 90, def = 70, spatk = 40, spdef = 50, speed = 45 },
		catchRate = 90, wildLevel = { 18, 26 }, abilities = { "couro_grosso", "furia" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 8, "pedrada" }, { 18, "pancada_sismica" } },
		evolutions = { { to = "cyclops drone", level = 28 } },
	},
	["cyclops drone"] = {
		types = { "normal", "fighting" }, base = { hp = 95, atk = 100, def = 80, spatk = 45, spdef = 55, speed = 50 },
		catchRate = 60, wildLevel = { 26, 34 }, abilities = { "couro_grosso", "furia" }, evYield = { hp = 2, atk = 1 },
		moves = { { 8, "pedrada" }, { 18, "pancada_sismica" }, { 28, "garra_feroz" } },
		evolutions = { { to = "cyclops smith", level = 44 } },
	},
	["cyclops smith"] = {
		types = { "normal", "steel" }, base = { hp = 105, atk = 120, def = 95, spatk = 50, spdef = 65, speed = 50 },
		catchRate = 35, wildLevel = { 40, 50 }, abilities = { "couro_grosso", "ferocidade" }, evYield = { atk = 3 },
		moves = { { 8, "pedrada" }, { 18, "pancada_sismica" }, { 28, "garra_feroz" }, { 44, "furia_selvagem" } },
	},

	-- orcs
	["orc"] = {
		types = { "fighting" }, base = { hp = 45, atk = 60, def = 45, spatk = 30, spdef = 35, speed = 50 },
		catchRate = 220, wildLevel = { 4, 10 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 8, "pedrada" } },
		evolutions = { { to = "orc warrior", level = 15 } },
	},
	["orc warrior"] = {
		types = { "fighting" }, base = { hp = 60, atk = 80, def = 60, spatk = 35, spdef = 45, speed = 55 },
		catchRate = 150, wildLevel = { 13, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 8, "pedrada" }, { 15, "garra_feroz" } },
		evolutions = { { to = "orc berserker", level = 30 } },
	},
	["orc berserker"] = {
		types = { "fighting" }, base = { hp = 75, atk = 110, def = 55, spatk = 35, spdef = 45, speed = 85 },
		catchRate = 80, wildLevel = { 28, 36 }, abilities = { "furia", "ferocidade" }, evYield = { atk = 2, speed = 1 },
		moves = { { 8, "pedrada" }, { 15, "garra_feroz" }, { 30, "concentracao" }, { 40, "furia_selvagem" } },
	},

	-- minotauros: evolucao com dois caminhos (nivel ou pedra)
	["minotaur"] = {
		types = { "fighting" }, base = { hp = 60, atk = 75, def = 60, spatk = 40, spdef = 45, speed = 50 },
		catchRate = 170, wildLevel = { 10, 16 }, abilities = { "couro_grosso", "ferocidade" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 6, "pedrada" }, { 14, "mordida" } },
		evolutions = { { to = "minotaur guard", level = 25 }, { to = "minotaur mage", item = 9941 } },
	},
	["minotaur guard"] = {
		types = { "fighting", "steel" }, base = { hp = 85, atk = 95, def = 95, spatk = 40, spdef = 60, speed = 45 },
		catchRate = 90, wildLevel = { 23, 32 }, abilities = { "couro_grosso", "carapaca" }, evYield = { def = 2 },
		moves = { { 6, "pedrada" }, { 14, "mordida" }, { 25, "endurecer" }, { 32, "pancada_sismica" } },
	},
	["minotaur mage"] = {
		types = { "psychic" }, base = { hp = 60, atk = 45, def = 55, spatk = 100, spdef = 80, speed = 60 },
		catchRate = 90, wildLevel = { 23, 32 }, abilities = { "condutor", "esquiva" }, evYield = { spatk = 2 },
		moves = { { 6, "faisca" }, { 18, "recuperar" }, { 25, "trovao" }, { 34, "tempestade" } },
	},

	-- animais
	["bear"] = {
		types = { "normal" }, base = { hp = 75, atk = 80, def = 60, spatk = 35, spdef = 50, speed = 50 },
		catchRate = 160, wildLevel = { 8, 14 }, abilities = { "couro_grosso", "furia" }, evYield = { hp = 1, atk = 1 },
		moves = { { 1, "investida" }, { 6, "mordida" }, { 14, "garra_feroz" } },
		evolutions = { { to = "polar bear", item = 9942 } },
	},
	["polar bear"] = {
		types = { "normal", "ice" }, base = { hp = 95, atk = 95, def = 75, spatk = 55, spdef = 65, speed = 55 },
		catchRate = 110, wildLevel = { 14, 22 }, abilities = { "couro_grosso", "corpo_gelido" }, evYield = { hp = 2 },
		moves = { { 6, "mordida" }, { 14, "garra_feroz" }, { 20, "estilhaco_de_gelo" }, { 30, "nevasca" } },
	},
	["tortoise"] = {
		types = { "ground" }, base = { hp = 60, atk = 45, def = 100, spatk = 40, spdef = 60, speed = 20 },
		catchRate = 190, wildLevel = { 5, 12 }, abilities = { "carapaca", "regeneracao" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 8, "endurecer" }, { 14, "pedrada" } },
		evolutions = { { to = "thornback tortoise", level = 25 } },
	},
	["thornback tortoise"] = {
		types = { "ground", "rock" }, base = { hp = 80, atk = 65, def = 130, spatk = 50, spdef = 80, speed = 25 },
		catchRate = 90, wildLevel = { 23, 32 }, abilities = { "carapaca", "espinhos" }, evYield = { def = 2 },
		moves = { { 8, "endurecer" }, { 14, "pedrada" }, { 25, "pedra_afiada" }, { 35, "terremoto" } },
	},
	["rotworm"] = {
		types = { "ground" }, base = { hp = 55, atk = 55, def = 50, spatk = 35, spdef = 40, speed = 30 },
		catchRate = 230, wildLevel = { 4, 10 }, abilities = { "regeneracao", "carapaca" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 6, "mordida" } },
		evolutions = { { to = "carrion worm", level = 18 } },
	},
	["carrion worm"] = {
		types = { "ground", "poison" }, base = { hp = 75, atk = 70, def = 65, spatk = 45, spdef = 50, speed = 35 },
		catchRate = 140, wildLevel = { 16, 24 }, abilities = { "regeneracao", "toxina" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 6, "mordida" }, { 18, "ferroada" }, { 26, "recuperar" } },
	},
	["rabbit"] = {
		types = { "normal" }, base = { hp = 30, atk = 35, def = 30, spatk = 30, spdef = 35, speed = 90 },
		catchRate = 255, wildLevel = { 1, 4 }, abilities = { "pes_ligeiros", "esquiva" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 8, "recuperar" } },
	},
	["penguin"] = {
		types = { "ice", "water" }, base = { hp = 40, atk = 40, def = 45, spatk = 50, spdef = 50, speed = 45 },
		catchRate = 230, wildLevel = { 2, 8 }, abilities = { "corpo_gelido", "esquiva" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 6, "estilhaco_de_gelo" } },
	},
	["wyvern"] = {
		types = { "dragon", "flying" }, base = { hp = 75, atk = 85, def = 70, spatk = 75, spdef = 65, speed = 80 },
		catchRate = 50, wildLevel = { 24, 34 }, abilities = { "toxina", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "mordida" }, { 10, "ferroada" }, { 24, "garra_feroz" }, { 32, "terremoto" } },
	},
	["hydra"] = {
		types = { "water", "dragon" }, base = { hp = 105, atk = 95, def = 90, spatk = 110, spdef = 90, speed = 55 },
		catchRate = 15, wildLevel = { 40, 52 }, abilities = { "regeneracao", "carapaca" }, evYield = { hp = 2, spatk = 1 },
		moves = { { 1, "mordida" }, { 20, "ferroada" }, { 35, "sopro_glacial" }, { 42, "recuperar" }, { 50, "terremoto" } },
	},
	["behemoth"] = {
		types = { "rock", "fighting" }, base = { hp = 120, atk = 130, def = 100, spatk = 50, spdef = 70, speed = 55 },
		catchRate = 10, wildLevel = { 48, 60 }, abilities = { "couro_grosso", "furia" }, evYield = { atk = 3 },
		moves = { { 1, "pedrada" }, { 20, "pancada_sismica" }, { 35, "garra_feroz" }, { 48, "furia_selvagem" } },
	},
	["demon"] = {
		types = { "fire", "dark" }, base = { hp = 120, atk = 130, def = 110, spatk = 140, spdef = 110, speed = 90 },
		catchRate = 3, wildLevel = { 65, 75 }, abilities = { "corpo_igneo", "ferocidade" }, evYield = { atk = 1, spatk = 2 },
		moves = { { 1, "brasa" }, { 30, "sopro_de_fogo" }, { 45, "drenar_vida" }, { 60, "erupcao" }, { 70, "ceifar" } },
	},
	-- boss: não é capturado e não escala pelo nível (força do monsters/mimic.xml); solta o set Mimic (lib/pokemon_sets_custom.lua)
	["mimic"] = {
		boss = true,
		types = { "ghost", "dark" }, base = { hp = 150, atk = 130, def = 140, spatk = 100, spdef = 120, speed = 60 },
		catchRate = 3, wildLevel = { 165, 165 }, abilities = { "carapaca", "ferocidade" }, evYield = { def = 3 },
		moves = { { 1, "mordida" }, { 1, "toque_sombrio" }, { 1, "drenar_vida" }, { 1, "ceifar" } },
	},
}
