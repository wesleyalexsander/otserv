-- Tipos (módulo game_clans no client, opcode CLANS.opcode em creaturescripts/clans.lua). Cada um dos 18 tipos é um
-- "clã" (CLANS.list, na ordem da Pokédex) com uma trilha de CLANS.maxLevel níveis, como a do Battle Pass. O jogador ganha
-- pontos nas tasks diárias (lib/pokemon_clan_tasks.lua) e cada tipo tem os PRÓPRIOS pontos: a task de Fogo só dá
-- pontos para Fogo, e só eles sobem o Fogo (senão bastava fazer a task mais fácil e gastar em qualquer tipo):
--   * o nível n custa CLANS.levelCosts[n] pontos; no client o jogador clica no nível da trilha e confirma, e sobe direto
--     até ele pagando a soma (Clans.levelTo). Pontos gastos não voltam (não existe redistribuir)
--   * cada nível dá um degrau de uma das 4 linhas de bônus do clã (CLANS.pattern diz qual), ou libera uma passiva
--   * linhas de atributo (stat, crit, evasion): para os Pokémon do jogador que têm um dos tipos do clã
--   * linha de golpe (moveDamage): dano nos golpes dos tipos do clã, de qualquer Pokémon do jogador
--   * passivas (level): para os Pokémon que têm um dos tipos do clã; as de golpe (moveType) só nos golpes daquele tipo.
--     Os efeitos estão nos ganchos no fim deste arquivo
--   * nível máximo libera o título do clã (creaturescripts/titles.lua, id clan_<id>)

-- linhas de bônus: value = total com os 3 degraus (cada degrau dá value / 3); short = rótulo curto da trilha
local function stat(name, stats, short, text)
	return { name = name, kind = "stat", stats = stats, value = 6, short = short, text = text }
end

local function crit(name)
	return { name = name, kind = "crit", value = 4.5, short = "Crít", text = "+%s%% de chance de crítico" }
end

local function evasion(name)
	return { name = name, kind = "evasion", value = 3, short = "Esq", text = "+%s%% de esquiva" }
end

local function domain(name)
	return { name = name, kind = "moveDamage", value = 12, short = "Dano", text = "+%s%% de dano nos golpes de %s" }
end

-- bônus de dano de qualquer golpe dos Pokémon do tipo (para tipo próprio, que ainda não tem golpes dele)
local function power(name)
	return { name = name, kind = "damage", value = 12, short = "Dano", text = "+%s%% de dano dos seus Pokémon de %s" }
end

local OFFENSE = { "atk", "spatk" }
local DEFENSE = { "def", "spdef" }
local OFFENSE_TEXT = "+%s%% de ataque e ataque especial"
local DEFENSE_TEXT = "+%s%% de defesa e defesa especial"

-- linhas de bônus comuns (nomes genéricos; o valor e o rótulo curto vêm dos helpers)
local ATQ = function() return stat("Ataque", OFFENSE, "Atq", OFFENSE_TEXT) end
local VIDA = function() return stat("Vida", { "hp" }, "Vida", "+%s%% de vida") end
local DEF = function() return stat("Defesa", DEFENSE, "Def", DEFENSE_TEXT) end
local DEFE = function() return stat("Defesa Especial", { "spdef" }, "DefE", "+%s%% de defesa especial") end
local VEL = function() return stat("Velocidade", { "speed" }, "Vel", "+%s%% de velocidade") end
local CRIT = function() return crit("Crítico") end
local ESQ = function() return evasion("Esquiva") end

-- um "clã" por tipo: id = id do tipo (POKEMON_TYPES), cor = a do ícone do tipo (generate_clans.py), icon = imagens do client
-- (badge_<icon>, emblem_<icon>_22 e banner_<icon> em data/images/game/clans, generate_clans.py).
-- TIPO NOVO: entrada em POKEMON_TYPES (lib/pokemon_data.lua) + clanType(...) no fim desta lista (a posição é o que fica
-- salvo no jogador) + título clan_<id> no fim de TITLES.list. Sem imagens próprias, o client usa o medalhão e o banner
-- genéricos pintados na cor do tipo, com a inicial
-- linha de economia (Ouro): unit "gold" = valor em gold, "%" = porcentagem
local function economy(name, kind, value, short, unit, text)
	return { name = name, kind = kind, value = value, short = short, unit = unit, text = text }
end

-- options.custom = tipo próprio do servidor: o 4º bônus vale para qualquer golpe dos Pokémon dele (não há golpes do
-- tipo), as tasks só usam o próprio Pokémon (as variantes não nascem no mapa) e o client usa o medalhão genérico
local function clanType(id, name, color, role, theme, title, lines, passives, options)
	options = options or {}
	if not options.fullLines then
		lines[#lines + 1] = options.custom and power("Dano de " .. name) or domain("Dano de " .. name)
	end
	return { id = id, name = name, types = { id }, color = color, icon = id, role = role, theme = theme,
		titleName = title, lines = lines, passives = passives, custom = options.custom }
end

local TYPE_CLANS = {
	clanType("normal", "Normal", "#9ca0a2", "Versátil", "Equilíbrio em tudo", "Mestre Normal",
		{ ATQ(), VIDA(), CRIT() }, {
			{ name = "Adaptável", kind = "stat", stats = { "hp", "atk", "def", "spatk", "spdef", "speed" }, value = 4,
				text = "+4% em todos os atributos." },
			{ name = "Persistência", kind = "focus", step = 3, max = 15,
				text = "+3% de dano a cada golpe seguido no mesmo alvo (até +15%)." },
			{ name = "Primeiro Golpe", kind = "opener", value = 20, text = "+20% de dano no primeiro golpe em cada alvo." },
		}),
	clanType("fire", "Fogo", "#fea654", "Dano explosivo", "Chamas eternas", "Mestre do Fogo",
		{ ATQ(), VIDA(), CRIT() }, {
			{ name = "Brasa", kind = "inflict", moveType = "fire", status = "burn", chance = 15,
				text = "Golpes de Fogo têm 15% de chance de queimar." },
			{ name = "Fúria Ardente", kind = "fury", value = 20, text = "Até +20% de dano conforme a vida do Pokémon cai." },
			{ name = "Combustão", kind = "ignite", value = 25, text = "+25% de dano em alvos queimando." },
		}),
	clanType("water", "Água", "#61a9dd", "Sustento", "Marés e correntezas", "Mestre da Água",
		{ VIDA(), DEF(), VEL() }, {
			{ name = "Fonte", kind = "regen", value = 1, text = "Regenera 1% da vida a cada 2 segundos." },
			{ name = "Maré Alta", kind = "lowHpGuard", below = 40, value = 15,
				text = "Abaixo de 40% de vida, recebe 15% menos dano." },
			{ name = "Correnteza", kind = "stat", stats = { "speed" }, value = 10, text = "+10% de velocidade." },
		}),
	clanType("grass", "Planta", "#63bf69", "Sustento", "Floresta viva", "Mestre da Planta",
		{ VIDA(), DEF(), ATQ() }, {
			{ name = "Absorver", kind = "leech", moveType = "grass", value = 5,
				text = "Golpes de Planta recuperam 5% do dano causado em vida." },
			{ name = "Florescer", kind = "bloom", value = 10, text = "Derrotar um selvagem cura 10% da vida." },
			{ name = "Raízes Profundas", kind = "hitHeal", value = 1.5, text = "Cada golpe que acerta cura 1,5% da vida." },
		}),
	clanType("electric", "Elétrico", "#f6d957", "Crítico", "Tempestade", "Mestre Elétrico",
		{ VEL(), ATQ(), CRIT() }, {
			{ name = "Estática", kind = "inflict", moveType = "electric", status = "paralyze", chance = 10,
				text = "Golpes Elétricos têm 10% de chance de paralisar." },
			{ name = "Sobrecarga", kind = "crit", value = 10, text = "+10% de chance de crítico." },
			{ name = "Supercondutor", kind = "superBoost", value = 20, text = "+20% de dano em golpes super efetivos." },
		}),
	clanType("ice", "Gelo", "#85d5cb", "Controle", "Geleiras", "Mestre do Gelo",
		{ DEF(), ATQ(), ESQ() }, {
			{ name = "Congelar", kind = "inflict", moveType = "ice", status = "freeze", chance = 10, seconds = 2,
				text = "Golpes de Gelo têm 10% de chance de congelar o alvo por 2 segundos." },
			{ name = "Geleira", kind = "shatter", value = 20, text = "+20% de dano em alvos lentos ou congelados." },
			{ name = "Armadura de Gelo", kind = "specialGuard", value = 10, text = "Recebe 10% menos dano especial." },
		}),
	clanType("fighting", "Lutador", "#d84660", "Combo", "Disciplina", "Mestre Lutador",
		{ ATQ(), VIDA(), ESQ() }, {
			{ name = "Golpe Duplo", kind = "doubleHit", chance = 10, text = "10% de chance de o golpe acertar duas vezes." },
			{ name = "Disposição", kind = "fullHp", value = 15, text = "+15% de dano com a vida cheia." },
			{ name = "Aura", kind = "critHeal", value = 5, text = "Golpe crítico cura 5% da vida." },
		}),
	clanType("poison", "Venenoso", "#b667ce", "Dano contínuo", "Toxinas", "Mestre Venenoso",
		{ ATQ(), VIDA(), ESQ() }, {
			{ name = "Toxina", kind = "inflict", moveType = "poison", status = "poison", chance = 20,
				text = "Golpes de Veneno têm 20% de chance de envenenar." },
			{ name = "Predador", kind = "predator", value = 15, text = "+15% de dano em alvos envenenados." },
			{ name = "Praga", kind = "plague", radius = 2,
				text = "Alvo envenenado que morre passa o veneno aos selvagens em volta." },
		}),
	clanType("ground", "Terrestre", "#d78859", "Tanque e controle", "Terra firme", "Mestre da Terra",
		{ VIDA(), DEF(), ATQ() }, {
			{ name = "Tremor", kind = "inflict", moveType = "ground", status = "slow", chance = 10,
				text = "Golpes de Terra têm 10% de chance de deixar o alvo lento." },
			{ name = "Raízes Firmes", kind = "physicalGuard", value = 10, text = "Recebe 10% menos dano físico." },
			{ name = "Terremoto", kind = "mastery", types = { "ground" }, text = "Golpes de Terra nunca são pouco efetivos." },
		}),
	clanType("flying", "Voador", "#9bb4e5", "Mobilidade e esquiva", "Céus abertos", "Mestre dos Céus",
		{ VEL(), ESQ(), ATQ() }, {
			{ name = "Esquiva", kind = "evasion", value = 8, text = "8% de chance de desviar de um golpe." },
			{ name = "Céu Aberto", kind = "giantSlayer", value = 15,
				text = "+15% de dano em alvos com mais vida máxima que o Pokémon." },
			{ name = "Olho do Furacão", kind = "counter", value = 30,
				text = "Depois de desviar, o próximo golpe causa +30% de dano." },
		}),
	clanType("psychic", "Psíquico", "#fa8a89", "Controle mental", "Mente", "Mestre Psíquico",
		{ ATQ(), DEFE(), CRIT() }, {
			{ name = "Mente Blindada", kind = "cleanse", chance = 25,
				text = "A cada 2 segundos, 25% de chance de se livrar de status." },
			{ name = "Premonição", kind = "superGuard", value = 20, text = "Recebe 20% menos dano de golpes super efetivos." },
			{ name = "Poder Mental", kind = "specialBoost", value = 15, text = "+15% de dano em golpes especiais." },
		}),
	clanType("bug", "Inseto", "#9ec536", "Enxame", "Colmeia", "Mestre dos Insetos",
		{ ATQ(), DEF(), VEL() }, {
			{ name = "Instinto", kind = "physicalBoost", value = 15, text = "+15% de dano em golpes físicos." },
			{ name = "Exoesqueleto", kind = "thorns", value = 3,
				text = "Quem acerta o Pokémon leva de volta 3% da vida máxima dele." },
			{ name = "Carapaça", kind = "stat", stats = { "def" }, value = 10, text = "+10% de defesa." },
		}),
	clanType("rock", "Pedra", "#cec190", "Tanque", "Montanhas", "Mestre da Pedra",
		{ VIDA(), DEF(), DEFE() }, {
			{ name = "Robustez", kind = "stat", stats = { "hp" }, value = 10, text = "+10% de vida." },
			{ name = "Fortaleza", kind = "fortress", below = 30, value = 15, cooldown = 60,
				text = "Abaixo de 30% de vida, recupera 15% na hora (1 vez por minuto)." },
			{ name = "Desmoronar", kind = "highHpBoost", above = 75, value = 20,
				text = "+20% de dano em alvos com mais de 75% de vida." },
		}),
	clanType("ghost", "Fantasma", "#6770c1", "Assombração", "Espíritos", "Mestre Fantasma",
		{ ATQ(), ESQ(), CRIT() }, {
			{ name = "Intangível", kind = "phase", chance = 10, text = "10% de chance de atravessar um golpe físico." },
			{ name = "Assombrar", kind = "revenge", value = 20, text = "+20% de dano em quem atacou o Pokémon por último." },
			{ name = "Imortal", kind = "deathSave", cooldown = 240,
				text = "Sobrevive com 1 de vida a um golpe que o derrubaria (1 vez a cada 4 minutos)." },
		}),
	clanType("dragon", "Dragão", "#1079c1", "Força bruta", "Linhagem ancestral", "Mestre Dragão",
		{ ATQ(), VIDA(), CRIT() }, {
			{ name = "Sangue de Dragão", kind = "stat", stats = { "atk", "spatk" }, value = 10,
				text = "+10% de ataque e ataque especial." },
			{ name = "Ira", kind = "rage", step = 3, max = 15, seconds = 5,
				text = "Cada golpe recebido dá +3% de dano por 5 segundos (até +15%)." },
			{ name = "Majestade", kind = "levelGuard", value = 15,
				text = "Recebe 15% menos dano de selvagens de nível menor que o Pokémon." },
		}),
	clanType("dark", "Sombrio", "#676677", "Execução", "Sombras", "Mestre das Sombras",
		{ ATQ(), VEL(), CRIT() }, {
			{ name = "Sorrateiro", kind = "ambush", value = 15, text = "+15% de dano em alvos que não estão atacando o Pokémon." },
			{ name = "Ceifador", kind = "execute", below = 25, value = 25, text = "+25% de dano em alvos abaixo de 25% de vida." },
			{ name = "Fuga nas Sombras", kind = "lowHpEvasion", below = 30, value = 20,
				text = "Abaixo de 30% de vida, +20% de chance de desviar." },
		}),
	clanType("steel", "Aço", "#599aa5", "Defesa", "Metal", "Mestre do Aço",
		{ DEF(), DEFE(), VIDA() }, {
			{ name = "Blindagem", kind = "reflect", value = 10, text = "Devolve 10% do dano recebido a quem atacou." },
			{ name = "Aço Temperado", kind = "critGuard", value = 50, text = "Recebe 50% menos dano de golpes críticos." },
			{ name = "Couraça de Aço", kind = "guard", value = 8, text = "Recebe 8% menos dano de qualquer golpe." },
		}),
	clanType("fairy", "Fada", "#ef9be3", "Encanto", "Magia", "Mestre das Fadas",
		{ VIDA(), DEFE(), ATQ() }, {
			{ name = "Encanto", kind = "charm", moveType = "fairy", chance = 10, value = 20, seconds = 5,
				text = "Golpes de Fada têm 10% de chance de enfraquecer o alvo (-20% de dano por 5s)." },
			{ name = "Pó de Fada", kind = "hitTakenHeal", chance = 10, value = 8,
				text = "Ao ser atingido, 10% de chance de curar 8% da vida." },
			{ name = "Bênção", kind = "trainerRegen", value = 2, text = "O treinador regenera 2% da vida a cada 2 segundos." },
		}),
	-- tipos próprios do servidor (POKEMON_TYPES crystal/gold; quem tem: lib/pokemon_species_types.lua)
	clanType("crystal", "Cristal", "#7fd8e8", "Defesa e reflexo", "Gemas e prismas", "Mestre do Cristal",
		{ DEF(), DEFE(), VIDA() }, {
			{ name = "Refração", kind = "barrier", cooldown = 45,
				text = "Anula o próximo golpe recebido (renova a cada 45 segundos)." },
			{ name = "Lapidação", kind = "stat", stats = { "spdef" }, value = 12, text = "+12% de defesa especial." },
			{ name = "Endurecer", kind = "harden", step = 2, max = 10, seconds = 6,
				text = "Cada golpe recebido reduz o dano seguinte em 2% por 6 segundos (até 10%)." },
		}, { custom = true }),
	-- Ouro: só economia (gold e drops) quando o Pokémon de Ouro está fora
	clanType("gold", "Ouro", "#d4a24c", "Gold e drops", "Tesouros", "Mestre do Ouro",
		{ economy("Garimpo", "killGold", 300, "Gold", "gold", "+%s gold por selvagem derrotado"),
			economy("Faro de Tesouro", "lootChance", 6, "Drop", "%", "+%s%% de chance de duplicar um item do loot"),
			economy("Achado Raro", "setLuck", 30, "Set", "%", "+%s%% na chance de cair peça de set"),
			economy("Lucro", "goldBonus", 30, "Lucro", "%", "+%s%% em todo o gold que o Ouro rende") }, {
			{ name = "Toque de Midas", kind = "midas", chance = 10, min = 1000, max = 5000,
				text = "Derrotar um selvagem tem 10% de chance de render de 1.000 a 5.000 gold." },
			{ name = "Saque Duplo", kind = "doubleLoot", chance = 5, text = "5% de chance de duplicar todo o loot do selvagem." },
			{ name = "Pote de Ouro", kind = "jackpot", chance = 0.5, min = 20000, max = 60000,
				text = "Derrotar um selvagem tem 0,5% de chance de render de 20.000 a 60.000 gold." },
		}, { custom = true, fullLines = true }),
}

CLANS = {
	opcode = 231,
	cooldown = 400, -- ms entre ações de um jogador

	storageLevel = 48100, -- + posição do tipo (1..100): nível do tipo
	storagePoints = 48900, -- + posição do tipo (1..100): pontos ganhos nas tasks dele (os gastos saem do nível)

	maxLevel = 15,
	levelCosts = { 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 7, 7 }, -- 75 pontos para o nível máximo
	-- o que cada nível dá: o número é a linha de bônus (lines), "passive" libera a próxima passiva do clã
	pattern = { 1, 2, 3, 4, "passive", 1, 2, 3, 4, "passive", 1, 2, 3, 4, "passive" },

	-- os 18 tipos na ordem da Pokédex (TYPE_CLANS acima). icon = símbolo oficial no client (data/images/game/clans/
	-- badge_<icon>.png e emblem_<icon>_22.png, generate_clans.py); a arte do banner é banner_<id>.png
	list = TYPE_CLANS,
}

-- nível em que cada passiva libera (a ordem de pattern) e o título do nível máximo
do
	local passiveLevels = {}
	for level, what in ipairs(CLANS.pattern) do
		if what == "passive" then
			passiveLevels[#passiveLevels + 1] = level
		end
	end
	for _, clan in ipairs(CLANS.list) do
		for i, passive in ipairs(clan.passives) do
			passive.level = passiveLevels[i]
			passive.type = clan.id
		end
		clan.title = { id = "clan_" .. clan.id, name = clan.titleName }
	end
end

Clans = Clans or {}
Clans.cache = {} -- [playerId] = { bonus = por clã, profiles = [espécie] = perfil }

local COUNT = #CLANS.list

-- clã de cada tipo: { fire = índice do clã, ... }
Clans.clanOfType = {}
for index, clan in ipairs(CLANS.list) do
	for _, t in ipairs(clan.types) do
		Clans.clanOfType[t] = index
	end
end

-- estado de combate das passivas, por id de criatura
Clans.focus = {} -- Foco: [atacante] = { target, stacks }
Clans.counter = {} -- Olho do Furacão: [criatura] = true depois de desviar
Clans.fortress = {} -- Fortaleza: [criatura] = quando pode de novo
Clans.charmed = {} -- Encanto: [criatura enfraquecida] = { untilAt, value }
Clans.opened = {} -- Primeiro Golpe: [atacante] = { [alvo] = true }
Clans.rage = {} -- Ira: [criatura] = { stacks, untilAt }
Clans.harden = {} -- Endurecer: [criatura] = { stacks, untilAt }
Clans.barrier = {} -- Refração: [criatura] = quando renova
Clans.deathSave = {} -- Imortal: [criatura] = quando pode de novo

function Clans.getLevel(player, clan)
	return math.min(CLANS.maxLevel, math.max(0, player:getStorageValue(CLANS.storageLevel + clan)))
end

function Clans.getLevels(player)
	local out = {}
	for clan = 1, COUNT do
		out[clan] = Clans.getLevel(player, clan)
	end
	return out
end

-- pontos para chegar ao nível (soma dos custos)
function Clans.costUpTo(level)
	local total = 0
	for i = 1, level do
		total = total + CLANS.levelCosts[i]
	end
	return total
end

-- pontos do tipo: ganhos nas tasks dele, gastos no nível dele e o que sobra
function Clans.getEarned(player, clan)
	return math.max(0, player:getStorageValue(CLANS.storagePoints + clan))
end

function Clans.addPoints(player, clan, points)
	player:setStorageValue(CLANS.storagePoints + clan, Clans.getEarned(player, clan) + points)
end

function Clans.getSpent(player, clan)
	return Clans.costUpTo(Clans.getLevel(player, clan))
end

function Clans.getAvailable(player, clan)
	return math.max(0, Clans.getEarned(player, clan) - Clans.getSpent(player, clan))
end

-- o que o nível dá: { kind = "line", line = n, def = linha } ou { kind = "passive", def = passiva }
function Clans.levelReward(clan, level)
	local what = CLANS.pattern[level]
	local def = CLANS.list[clan]
	if what == "passive" then
		for _, passive in ipairs(def.passives) do
			if passive.level == level then
				return { kind = "passive", def = passive }
			end
		end
		return nil
	end
	return { kind = "line", line = what, def = def.lines[what] }
end

-- quantos degraus a linha tem até o nível
function Clans.lineSteps(level, line)
	local steps = 0
	for i = 1, level do
		if CLANS.pattern[i] == line then
			steps = steps + 1
		end
	end
	return steps
end

function Clans.lineMaxSteps(line)
	return Clans.lineSteps(CLANS.maxLevel, line)
end

-- bônus dos níveis, por clã: stats = { hp = %, ... }, crit, evasion, moveDamage e as passivas liberadas
function Clans.computeBonus(levels)
	local out = {}
	for clan, def in ipairs(CLANS.list) do
		local level = levels[clan] or 0
		local bonus = { stats = {}, crit = 0, evasion = 0, moveDamage = 0, damage = 0, values = {}, passives = {},
			level = level }
		for line, lineDef in ipairs(def.lines) do
			local value = lineDef.value * Clans.lineSteps(level, line) / Clans.lineMaxSteps(line)
			if lineDef.kind == "stat" then
				for _, name in ipairs(lineDef.stats) do
					bonus.stats[name] = (bonus.stats[name] or 0) + value
				end
			elseif bonus[lineDef.kind] then
				bonus[lineDef.kind] = bonus[lineDef.kind] + value
			else
				bonus.values[lineDef.kind] = (bonus.values[lineDef.kind] or 0) + value
			end
		end
		for _, passive in ipairs(def.passives) do
			if level >= passive.level then
				bonus.passives[#bonus.passives + 1] = passive
			end
		end
		out[clan] = bonus
	end
	return out
end

local function playerCache(player)
	local id = player:getId()
	local cached = Clans.cache[id]
	if not cached then
		cached = { bonus = Clans.computeBonus(Clans.getLevels(player)), profiles = {} }
		Clans.cache[id] = cached
	end
	return cached
end

function Clans.bonus(player)
	return player and playerCache(player).bonus or nil
end

-- o que vale para um Pokémon da espécie: a soma dos clãs que têm algum tipo dela (Pokémon com tipos de clãs
-- diferentes recebe dos dois). { stats, crit, evasion, passives = lista }
function Clans.profile(player, speciesName)
	if not player then
		return nil
	end
	local cached = playerCache(player)
	local profile = cached.profiles[speciesName]
	if profile then
		return profile
	end
	profile = { stats = {}, crit = 0, evasion = 0, damage = 0, values = {}, passives = {} }
	local species = Pokemon.getSpecies(speciesName)
	local seen = {}
	for _, t in ipairs(species and species.types or {}) do
		local clan = Clans.clanOfType[t]
		if clan and not seen[clan] then
			seen[clan] = true
			local bonus = cached.bonus[clan]
			for name, value in pairs(bonus.stats) do
				profile.stats[name] = (profile.stats[name] or 0) + value
			end
			profile.crit = profile.crit + bonus.crit
			profile.evasion = profile.evasion + bonus.evasion
			profile.damage = profile.damage + bonus.damage
			for kind, value in pairs(bonus.values) do
				profile.values[kind] = (profile.values[kind] or 0) + value
			end
			for _, passive in ipairs(bonus.passives) do
				profile.passives[#profile.passives + 1] = passive
				if passive.kind == "stat" then
					for _, name in ipairs(passive.stats) do
						profile.stats[name] = (profile.stats[name] or 0) + passive.value
					end
				elseif passive.kind == "crit" or passive.kind == "evasion" then
					profile[passive.kind] = profile[passive.kind] + passive.value
				end
			end
		end
	end
	cached.profiles[speciesName] = profile
	return profile
end

-- grava o nível do clã, zera o cache, reaplica os atributos no Pokémon que está fora e libera o título no máximo
function Clans.setLevel(player, clan, level)
	player:setStorageValue(CLANS.storageLevel + clan, level)
	Clans.cache[player:getId()] = nil
	Clans.refreshSummon(player)
	local def = CLANS.list[clan]
	if level >= CLANS.maxLevel and Titles and Titles.missing(player, def.title.id, "player", player:getLevel()) ~= "" then
		if Titles.unlock(player, def.title.id) then
			player:sendToast("Título liberado!", string.format("%s: %s chegou ao nível máximo.", def.title.name, def.name),
				"success", def.color)
		end
	end
end

-- pontos para ir do nível from até o nível to
function Clans.costBetween(from, to)
	return Clans.costUpTo(to) - Clans.costUpTo(from)
end

-- sobe o tipo direto até o nível target pagando a soma com os pontos livres. Devolve o nível novo ou nil e o motivo
function Clans.levelTo(player, clan, target)
	local def = clan and CLANS.list[clan]
	if not def then
		return nil, "Tipo inválido."
	end
	local level = Clans.getLevel(player, clan)
	if level >= CLANS.maxLevel then
		return nil, def.name .. " já está no nível máximo."
	end
	target = math.floor(tonumber(target) or 0)
	if target <= level or target > CLANS.maxLevel then
		return nil, "Nível inválido."
	end
	local cost = Clans.costBetween(level, target)
	if Clans.getAvailable(player, clan) < cost then
		return nil, string.format("Você precisa de %d pontos de %s (faça as tasks de %s).", cost, def.name, def.name)
	end
	Clans.setLevel(player, clan, target)
	return target
end

function Clans.refreshSummon(player)
	local entry = Pokemon.getEntry(player)
	if entry then
		Pokemon.modify(player, entry.data.uid, function() return true end)
	end
end

-- primeira passiva do tipo no perfil (e, com moveType, só a desse tipo de golpe)
local function passiveOf(profile, kind, moveType)
	for _, passive in ipairs(profile and profile.passives or {}) do
		if passive.kind == kind and (not moveType or passive.moveType == moveType) then
			return passive
		end
	end
	return nil
end

-- dono de uma criatura domada (ou do clone dela)
function Clans.ownerOf(creature)
	if not creature then
		return nil
	end
	local master = creature:getMaster()
	if master and master:isPlayer() then
		return master
	end
	local ownerId = Pokemon.cloneOwner and Pokemon.cloneOwner[creature:getId()]
	return ownerId and Player(ownerId) or nil
end

-- perfil da criatura domada (ou do clone): perfil, dono e entrada; nil para selvagem e jogador
local function creatureProfile(creature)
	if not creature then
		return nil
	end
	local entry = Pokemon.entryBySummon(creature:getId()) or (Pokemon.cloneEntry and Pokemon.cloneEntry(creature:getId()))
	local owner = entry and Clans.ownerOf(creature)
	if not owner then
		return nil
	end
	return Clans.profile(owner, entry.data.species), owner, entry
end

local function healthRatio(creature)
	return creature:getHealth() / math.max(1, creature:getMaxHealth())
end

local function heal(creature, amount)
	amount = math.floor(amount)
	if amount >= 1 and creature:getHealth() > 0 and creature:getHealth() < creature:getMaxHealth() then
		creature:addHealth(amount)
	end
end

-- acúmulos com tempo (Ira, Endurecer): [criatura] = { stacks, untilAt }
local function stacksOf(map, id)
	local state = map[id]
	if state and state.untilAt > os.mtime() then
		return state.stacks
	end
	map[id] = nil
	return 0
end

local function addStack(map, id, passive)
	map[id] = { stacks = math.min(passive.max / passive.step, stacksOf(map, id) + 1),
		untilAt = os.mtime() + passive.seconds * 1000 }
end

-- status das passivas "inflict": burn/poison/slow pelo mesmo caminho dos golpes (Pokemon.applyStatus, que respeita
-- as habilidades de imunidade); paralyze e freeze deixam o alvo bem mais lento por pouco tempo
local STATUS = { burn = CONDITION_FIRE, poison = CONDITION_POISON, slow = CONDITION_PARALYZE,
	paralyze = CONDITION_PARALYZE, freeze = CONDITION_PARALYZE }

local function inflict(attacker, target, passive, entry)
	if target:getCondition(STATUS[passive.status]) then
		return
	end
	if passive.status == "paralyze" or passive.status == "freeze" then
		local condition = Condition(CONDITION_PARALYZE)
		condition:setParameter(CONDITION_PARAM_TICKS, (passive.seconds or 3) * 1000)
		local slow = passive.status == "freeze" and -0.9 or -0.6
		condition:setFormula(slow, 0, slow, 0)
		condition:setParameter(CONDITION_PARAM_OWNER, attacker:getId())
		target:addCondition(condition)
		target:getPosition():sendMagicEffect(passive.status == "freeze" and CONST_ME_ICEATTACK or CONST_ME_ENERGYHIT)
		return
	end
	if Pokemon.applyStatus then
		Pokemon.applyStatus(attacker, target, { type = passive.status, power = 6, ticks = 6 },
			Pokemon.damageBase(entry.data.species))
	end
end

-- ---------------------------------------------------------------- ganchos de lib/pokemon.lua

-- bônus de atributo (%) para a espécie (Pokemon.calcStats)
function Pokemon.clanStatBonus(player, data)
	local profile = Clans.profile(player, data.species)
	return profile and profile.stats or nil
end

-- chance de crítico a mais (%) da criatura domada
function Pokemon.clanCrit(creature)
	local profile = creatureProfile(creature)
	return profile and profile.crit or 0
end

-- chance de esquiva a mais (%) da criatura domada (Fuga nas Sombras soma com a vida baixa)
function Pokemon.clanEvasion(creature)
	local profile = creatureProfile(creature)
	if not profile then
		return 0
	end
	local evasion = profile.evasion
	local low = passiveOf(profile, "lowHpEvasion")
	if low and healthRatio(creature) < low.below / 100 then
		evasion = evasion + low.value
	end
	return evasion
end

-- a criatura desviou de um golpe (Olho do Furacão: o próximo golpe dela é mais forte)
function Pokemon.clanOnDodge(creature)
	if passiveOf(creatureProfile(creature), "counter") then
		Clans.counter[creature:getId()] = true
	end
end

-- multiplicador do dano causado pela criatura domada: bônus de dano do dono no tipo do golpe e as passivas de ataque
function Pokemon.clanDamageMult(attacker, target, moveType, effect, indirect, physical)
	local mult = 1
	local clan = moveType and Clans.clanOfType[moveType]
	local bonus = clan and Clans.bonus(Clans.ownerOf(attacker))
	if bonus then
		mult = mult * (1 + bonus[clan].moveDamage / 100)
	end
	local profile, _, entry = creatureProfile(attacker)
	if profile and profile.damage > 0 then
		mult = mult * (1 + profile.damage / 100)
	end
	if not profile or #profile.passives == 0 then
		return mult
	end
	local attackerId, targetId = attacker:getId(), target:getId()
	for _, passive in ipairs(profile.passives) do
		local kind = passive.kind
		local value = (passive.value or 0) / 100
		if kind == "fury" then
			mult = mult * (1 + value * (1 - healthRatio(attacker)))
		elseif kind == "mastery" and effect and effect > 0 and effect < 1 then
			for _, t in ipairs(passive.types) do
				if t == moveType then
					mult = mult / effect
					break
				end
			end
		elseif kind == "execute" and healthRatio(target) < passive.below / 100 then
			mult = mult * (1 + value)
		elseif kind == "highHpBoost" and healthRatio(target) > passive.above / 100 then
			mult = mult * (1 + value)
		elseif kind == "predator" and target:getCondition(CONDITION_POISON) then
			mult = mult * (1 + value)
		elseif kind == "ignite" and target:getCondition(CONDITION_FIRE) then
			mult = mult * (1 + value)
		elseif kind == "shatter" and target:getCondition(CONDITION_PARALYZE) then
			mult = mult * (1 + value)
		elseif kind == "superBoost" and effect and effect > 1 then
			mult = mult * (1 + value)
		elseif kind == "fullHp" and attacker:getHealth() >= attacker:getMaxHealth() then
			mult = mult * (1 + value)
		elseif kind == "giantSlayer" and target:getMaxHealth() > attacker:getMaxHealth() then
			mult = mult * (1 + value)
		elseif kind == "specialBoost" and physical == false then
			mult = mult * (1 + value)
		elseif kind == "physicalBoost" and physical then
			mult = mult * (1 + value)
		elseif kind == "revenge" and entry and entry.lastAttackerId == targetId then
			mult = mult * (1 + value)
		elseif kind == "ambush" and target:getTarget() ~= attacker then
			mult = mult * (1 + value)
		elseif kind == "rage" then
			mult = mult * (1 + stacksOf(Clans.rage, attackerId) * passive.step / 100)
		elseif kind == "doubleHit" and not indirect and math.random(100) <= passive.chance then
			mult = mult * 2
			target:getPosition():sendMagicEffect(CONST_ME_HITAREA)
		elseif kind == "opener" and not indirect then
			local hit = Clans.opened[attackerId] or {}
			Clans.opened[attackerId] = hit
			if not hit[targetId] then
				hit[targetId] = true
				mult = mult * (1 + value)
			end
		elseif kind == "counter" and not indirect and Clans.counter[attackerId] then
			Clans.counter[attackerId] = nil
			mult = mult * (1 + value)
			target:getPosition():sendMagicEffect(CONST_ME_GROUNDSHAKER)
		elseif kind == "focus" and not indirect then
			local state = Clans.focus[attackerId]
			if state and state.target == targetId then
				state.stacks = math.min(passive.max / passive.step, state.stacks + 1)
			else
				state = { target = targetId, stacks = 0 }
				Clans.focus[attackerId] = state
			end
			mult = mult * (1 + state.stacks * passive.step / 100)
		end
	end
	return mult
end

-- multiplicador do dano recebido pela criatura domada, ou nil quando ela anula o golpe (Intangível, Refração)
function Pokemon.clanDefend(creature, attacker, physical, indirect, inType, critical)
	local mult = 1
	-- Encanto: quem foi enfraquecido por uma passiva bate menos em qualquer criatura domada
	local charm = attacker and Clans.charmed[attacker:getId()]
	if charm then
		if charm.untilAt > os.mtime() then
			mult = mult * (1 - charm.value / 100)
		else
			Clans.charmed[attacker:getId()] = nil
		end
	end
	local profile, _, entry = creatureProfile(creature)
	if not profile then
		return mult
	end
	local id = creature:getId()
	for _, passive in ipairs(profile.passives) do
		local kind = passive.kind
		local value = (passive.value or 0) / 100
		if kind == "guard" or (kind == "physicalGuard" and physical) or (kind == "specialGuard" and not physical) then
			mult = mult * (1 - value)
		elseif kind == "lowHpGuard" and healthRatio(creature) < passive.below / 100 then
			mult = mult * (1 - value)
		elseif kind == "critGuard" and critical then
			mult = mult * (1 - value)
		elseif kind == "superGuard" and inType and Pokemon.effectiveness(inType, Pokemon.creatureTypes(creature)) > 1 then
			mult = mult * (1 - value)
		elseif kind == "levelGuard" and attacker then
			local wild = Pokemon.wildInfo and Pokemon.wildInfo(attacker)
			if wild and entry and wild.level < entry.data.level then
				mult = mult * (1 - value)
			end
		elseif kind == "harden" then
			mult = mult * (1 - stacksOf(Clans.harden, id) * passive.step / 100)
		elseif kind == "phase" and physical and not indirect and math.random(100) <= passive.chance then
			return nil
		elseif kind == "barrier" and not indirect and (Clans.barrier[id] or 0) <= os.time() then
			Clans.barrier[id] = os.time() + passive.cooldown
			creature:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
			return nil
		end
	end
	return mult
end

-- depois do golpe (dealt = dano que vai sair): status, dreno e cura de quem bateu; o que reage em quem levou
function Pokemon.clanAfterHit(attacker, creature, moveType, dealt, critical, indirect)
	if dealt <= 0 or indirect or not attacker or attacker == creature then
		return
	end
	local profile, _, entry = creatureProfile(attacker)
	if profile then
		for _, passive in ipairs(profile.passives) do
			local kind = passive.kind
			if passive.moveType and passive.moveType ~= moveType then
				-- passiva de outro tipo de golpe
			elseif kind == "inflict" and math.random(100) <= passive.chance then
				inflict(attacker, creature, passive, entry)
			elseif kind == "leech" then
				heal(attacker, dealt * passive.value / 100)
			elseif kind == "hitHeal" then
				heal(attacker, attacker:getMaxHealth() * passive.value / 100)
			elseif kind == "critHeal" and critical then
				heal(attacker, attacker:getMaxHealth() * passive.value / 100)
			elseif kind == "charm" and math.random(100) <= passive.chance then
				Clans.charmed[creature:getId()] = { untilAt = os.mtime() + passive.seconds * 1000, value = passive.value }
				creature:getPosition():sendMagicEffect(CONST_ME_HEARTS)
			end
		end
	end
	local targetProfile = creatureProfile(creature)
	if not targetProfile then
		return
	end
	local id = creature:getId()
	for _, passive in ipairs(targetProfile.passives) do
		local kind = passive.kind
		if kind == "reflect" and attacker:getHealth() > 0 then
			local back = math.floor(dealt * passive.value / 100)
			if back >= 1 then
				attacker:addHealth(-back)
			end
		elseif kind == "thorns" and attacker:getHealth() > 0 then
			-- pela vida do próprio Pokémon (pela do atacante, um boss de vida enorme morreria sozinho)
			local back = math.floor(creature:getMaxHealth() * passive.value / 100)
			if back >= 1 then
				attacker:addHealth(-back)
			end
		elseif kind == "rage" then
			addStack(Clans.rage, id, passive)
		elseif kind == "harden" then
			addStack(Clans.harden, id, passive)
		elseif kind == "hitTakenHeal" and math.random(100) <= passive.chance then
			heal(creature, creature:getMaxHealth() * passive.value / 100)
			creature:getPosition():sendMagicEffect(CONST_ME_HEARTS)
		elseif kind == "fortress" then
			local left = creature:getHealth() - dealt
			if left < creature:getMaxHealth() * passive.below / 100 and (Clans.fortress[id] or 0) <= os.time() then
				Clans.fortress[id] = os.time() + passive.cooldown
				heal(creature, creature:getMaxHealth() * passive.value / 100)
				creature:getPosition():sendMagicEffect(CONST_ME_BLOCKHIT)
			end
		elseif kind == "deathSave" and dealt >= creature:getHealth() and (Clans.deathSave[id] or 0) <= os.time() then
			-- cura antes do dano entrar: sobra 1 de vida (se o golpe não for maior que a vida máxima)
			Clans.deathSave[id] = os.time() + passive.cooldown
			heal(creature, dealt - creature:getHealth() + 1)
			creature:getPosition():sendMagicEffect(CONST_ME_MORTAREA)
		end
	end
end

-- a cada POKEMON.thinkInterval, na criatura que está fora: regeneração, limpeza de status e a cura do treinador
function Pokemon.clanThink(player, entry, summon)
	local profile = Clans.profile(player, entry.data.species)
	for _, passive in ipairs(profile and profile.passives or {}) do
		if passive.kind == "regen" then
			heal(summon, summon:getMaxHealth() * passive.value / 100)
		elseif passive.kind == "trainerRegen" then
			heal(player, player:getMaxHealth() * passive.value / 100)
		elseif passive.kind == "cleanse" and math.random(100) <= passive.chance then
			local had = false
			for _, condition in ipairs({ CONDITION_FIRE, CONDITION_POISON, CONDITION_PARALYZE }) do
				if summon:getCondition(condition) then
					summon:removeCondition(condition)
					had = true
				end
			end
			if had then
				summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
			end
		end
	end
end

-- gold do Ouro (Garimpo, Toque de Midas e Pote de Ouro) com o Lucro somado
local function giveGold(player, profile, amount, label, effectPos)
	amount = math.floor(amount * (1 + (profile.values.goldBonus or 0) / 100))
	if amount < 1 then
		return
	end
	player:addMoney(amount)
	if label then
		player:sendTextMessage(MESSAGE_STATUS_SMALL, string.format("%s: +%d gold.", label, amount))
		effectPos:sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	end
end

-- o jogador (ou o Pokémon dele) derrotou um selvagem: cura, veneno que espalha e o gold/itens do Ouro
local kills = 0
function Clans.onKill(player, target)
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		return
	end
	local profile = Clans.profile(player, entry.data.species)
	if not profile then
		return
	end
	local pos = target:getPosition()
	-- linhas do Ouro
	if (profile.values.killGold or 0) > 0 then
		giveGold(player, profile, profile.values.killGold)
	end
	for _, passive in ipairs(profile.passives) do
		if passive.kind == "bloom" then
			heal(summon, summon:getMaxHealth() * passive.value / 100)
		elseif passive.kind == "midas" and math.random(100) <= passive.chance then
			giveGold(player, profile, math.random(passive.min, passive.max), "Toque de Midas", pos)
		elseif passive.kind == "jackpot" and math.random() * 100 < passive.chance then
			giveGold(player, profile, math.random(passive.min, passive.max), "Pote de Ouro", pos)
		elseif passive.kind == "plague" and target:getCondition(CONDITION_POISON) and Pokemon.applyStatus then
			local r = passive.radius
			for _, other in ipairs(Game.getSpectators(pos, false, false, r, r, r, r)) do
				if other ~= target and Pokemon.isWildPokemon(other) and not other:getCondition(CONDITION_POISON) then
					Pokemon.applyStatus(summon, other, { type = "poison", power = 6, ticks = 6 },
						Pokemon.damageBase(entry.data.species))
					other:getPosition():sendMagicEffect(CONST_ME_GREEN_RINGS)
				end
			end
		end
	end
	-- de vez em quando, esquece o estado de criaturas que não existem mais
	kills = kills + 1
	if kills % 200 == 0 then
		for _, map in ipairs({ Clans.focus, Clans.counter, Clans.fortress, Clans.charmed, Clans.opened, Clans.rage,
				Clans.harden, Clans.barrier, Clans.deathSave }) do
			for id in pairs(map) do
				if not Creature(id) then
					map[id] = nil
				end
			end
		end
	end
end

-- corpo do selvagem com o loot já dentro (Pokemon.onDeath): Faro de Tesouro e Saque Duplo de quem mais bateu
function Clans.onWildCorpse(creature, corpse)
	if not corpse or not corpse:isContainer() then
		return
	end
	local best, bestDamage
	for attackerId, info in pairs(creature:getDamageMap() or {}) do
		local ownerId = Pokemon.bySummon[attackerId] or (Pokemon.cloneOwner and Pokemon.cloneOwner[attackerId])
		local player = Player(ownerId or attackerId)
		local total = type(info) == "table" and (info.total or 0) or 0
		if player and (not bestDamage or total > bestDamage) then
			best, bestDamage = player, total
		end
	end
	local entry = best and Pokemon.getEntry(best)
	local profile = entry and Clans.profile(best, entry.data.species)
	if not profile then
		return
	end
	local items = {}
	for i = 0, corpse:getSize() - 1 do
		local item = corpse:getItem(i)
		if item and not item:isContainer() then
			items[#items + 1] = { id = item:getId(), count = item:getCount() }
		end
	end
	if #items == 0 then
		return
	end
	local double = passiveOf(profile, "doubleLoot")
	if double and math.random() * 100 < double.chance then
		for _, item in ipairs(items) do
			corpse:addItem(item.id, item.count)
		end
		best:sendTextMessage(MESSAGE_STATUS_SMALL, "Saque Duplo: o loot veio em dobro.")
		corpse:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	elseif (profile.values.lootChance or 0) > 0 and math.random() * 100 < profile.values.lootChance then
		local item = items[math.random(#items)]
		corpse:addItem(item.id, item.count)
		best:sendTextMessage(MESSAGE_STATUS_SMALL, "Faro de Tesouro: um item a mais no loot.")
	end
end

-- ---------------------------------------------------------------- passivas na fileira de status (game_pokemon)

-- passivas com recarga ([kind] = mapa com quando renova, em segundos) e com acúmulo ([kind] = mapa e passo)
local RECHARGE = { fortress = "fortress", deathSave = "deathSave", barrier = "barrier" }
local STACKS = { rage = "rage", harden = "harden" }

-- entradas da fileira de status para o Pokémon que está fora: { id, ms, name, desc, icon, text, dim } e uma assinatura
-- (Pokemon.syncConditions só reenvia quando ela muda; a contagem da recarga corre no client)
function Clans.statusList(player, entry, summon)
	local profile = Clans.profile(player, entry.data.species)
	local list, parts = {}, {}
	if not profile or not summon then
		return list, ""
	end
	local id, now = summon:getId(), os.time()
	for _, passive in ipairs(profile.passives) do
		local status = { id = "clan_" .. passive.kind, ms = -1, name = passive.name, desc = passive.text,
			icon = "/images/game/clans/status_" .. passive.type, text = "" }
		local map = RECHARGE[passive.kind] and Clans[RECHARGE[passive.kind]]
		if map and (map[id] or 0) > now then
			status.ms = (map[id] - now) * 1000
			status.dim = true
		elseif STACKS[passive.kind] then
			local state = Clans[STACKS[passive.kind]][id]
			if state and state.untilAt > os.mtime() and state.stacks > 0 then
				status.text = "+" .. math.floor(state.stacks * passive.step)
			end
		elseif passive.kind == "focus" then
			local state = Clans.focus[id]
			if state and state.stacks > 0 then
				status.text = "+" .. math.floor(state.stacks * passive.step)
			end
		elseif passive.kind == "counter" and Clans.counter[id] then
			status.text = "!"
		end
		list[#list + 1] = status
		parts[#parts + 1] = status.id .. ":" .. (status.dim and math.floor(status.ms / 1000) or -1) .. ":" .. status.text
	end
	return list, table.concat(parts, ",")
end

-- Achado Raro (linha do Ouro): % a mais na chance de peça de set (Pokemon.rollSetDrop), com o Pokémon de Ouro fora
function Clans.setDropBonus(player)
	local entry = player and Pokemon.getEntry(player)
	if not entry or not Creature(entry.cid) then
		return 0
	end
	local profile = Clans.profile(player, entry.data.species)
	return profile and profile.values.setLuck or 0
end
