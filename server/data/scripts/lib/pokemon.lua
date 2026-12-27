-- Domador: logica das criaturas capturaveis (dados em pokemon_data.lua).
--
-- A criatura vive na esfera cheia (atributos customizados do item, salvos com o personagem). Ao soltar,
-- vira um summon do jogador; a entrada em Pokemon.active guarda o estado enquanto ela esta fora e e
-- gravada de volta na esfera ao ganhar experiencia, a cada ciclo (vida) e ao recolher/deslogar/morrer.

Pokemon = Pokemon or {}
Pokemon.active = Pokemon.active or {} -- [playerId] = entrada da criatura que esta fora
Pokemon.bySummon = Pokemon.bySummon or {} -- [summonId] = playerId
Pokemon.capturing = Pokemon.capturing or {} -- [monsterId] = true enquanto a esfera balanca

local PREFIX = "t_"
-- form: forma da criatura fora da esfera (baby e aura, creaturescripts/creatureforms.lua; 0 = normal)
-- addon: aparência escolhida no Set Addon (posição em POKEMON_LOOKS[espécie]; 0 = forma normal)
-- gender: POKEMON_GENDER (1 macho, 2 fêmea, 3 sem sexo; 0 = esfera antiga, sorteado na primeira leitura)
-- tier: posição em POKEMON_TIERS (0 = esfera antiga, vale como o primeiro)
-- eq_<slot> e evSpent: equipamento e EV distribuído no módulo de build (lib/pokemon_build.lua)
-- shader: shader escolhido para a criatura (creaturescripts/outfitshaders.lua; "" = nenhum)
-- title: título escolhido para a criatura (creaturescripts/titles.lua; "" = nenhum)
local FIELDS_NUMBER = { "level", "exp", "hp", "nature", "abilitySlot", "recall", "form", "addon", "gender", "tier",
	"eq_helmet", "eq_armor", "eq_weapon", "eq_shield", "eq_boots", "evSpent", "mpUsed" }
local FIELDS_STRING = { "uid", "species", "nick", "ball", "ot", "shader", "title" }

-- ---------------------------------------------------------------- utilidades

-- textos que aparecem no mapa (fala de criatura) sao desenhados sem conversao: so ASCII
local ASCII = {
	["á"] = "a", ["à"] = "a", ["â"] = "a", ["ã"] = "a", ["é"] = "e", ["ê"] = "e", ["í"] = "i",
	["ó"] = "o", ["ô"] = "o", ["õ"] = "o", ["ú"] = "u", ["ç"] = "c",
	["Á"] = "A", ["É"] = "E", ["Í"] = "I", ["Ó"] = "O", ["Ú"] = "U", ["Ç"] = "C",
}
function Pokemon.ascii(text)
	return (text:gsub("[\195][\128-\191]", function(c) return ASCII[c] or "" end))
end

-- texto UTF-8 (os scripts) -> Latin-1, que o console e as mensagens do client desenham certo ("é" em vez de "Ã©")
function Pokemon.latin1(text)
	-- só as letras de U+0080 a U+00FF (bytes C2/C3 + continuação), que são as do português
	return (text:gsub("([\194\195])([\128-\191])", function(lead, cont)
		return string.char(cont:byte() + (lead == "\195" and 64 or 0))
	end))
end

-- avisos do Domador como toast (data/scripts/lib/toast.lua), não mais no meio da tela. kind: "info" (padrão),
-- "success", "warning" ou "error"; MESSAGE_STATUS_SMALL continua a linha pequena de baixo (experiência a cada abate)
-- e MESSAGE_EVENT_ADVANCE vira "success"
function Pokemon.message(player, text, kind)
	if kind == MESSAGE_STATUS_SMALL then
		player:sendTextMessage(kind, Pokemon.latin1(text))
		return
	end
	local icon = type(kind) == "string" and kind or (kind == MESSAGE_EVENT_ADVANCE and "success" or "info")
	player:sendToast("Pokémon", text, icon)
end

-- JSON minimo para o client (o TFS 1.4.2 nao traz biblioteca de JSON)
local function encode(value)
	local t = type(value)
	if t == "table" then
		local parts = {}
		if #value > 0 or next(value) == nil then
			for _, v in ipairs(value) do
				parts[#parts + 1] = encode(v)
			end
			return "[" .. table.concat(parts, ",") .. "]"
		end
		for k, v in pairs(value) do
			parts[#parts + 1] = encode(tostring(k)) .. ":" .. encode(v)
		end
		return "{" .. table.concat(parts, ",") .. "}"
	elseif t == "string" then
		-- só os controles ASCII (0-31): %c também pega bytes acima de 127 conforme o locale, e escapar o 0xAD do "í"
		-- quebrava o UTF-8 ("Difícil" chegava errado no client)
		return '"' .. value:gsub('[%z\1-\31"\\]', function(c)
			return string.format("\\u%04x", c:byte())
		end) .. '"'
	elseif t == "number" then
		if value ~= value or value == math.huge or value == -math.huge then
			return "0"
		end
		if value == math.floor(value) then
			return string.format("%d", value)
		end
		return string.format("%.4f", value)
	elseif t == "boolean" then
		return tostring(value)
	end
	return "null"
end
Pokemon.encode = encode

-- mensagens grandes vao em partes (prefixos S/P/E que o ProtocolGame do OTCv8 junta)
local CHUNK = 8000
function Pokemon.send(player, data)
	local json = encode(data)
	if #json <= CHUNK then
		player:sendExtendedOpcode(POKEMON.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(POKEMON.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function clamp(v, lo, hi)
	return math.max(lo, math.min(hi, v))
end

-- ---------------------------------------------------------------- especies, golpes e atributos

function Pokemon.getSpecies(name)
	return name and POKEMON_SPECIES[name:lower()]
end

function Pokemon.speciesName(name)
	local mtype = MonsterType(name)
	return mtype and mtype:name() or name
end

function Pokemon.displayName(data)
	return data.nick ~= "" and data.nick or Pokemon.speciesName(data.species)
end

function Pokemon.expForLevel(level)
	if level <= 1 then
		return 0
	end
	return math.floor(POKEMON.expCurve * level ^ 3)
end

function Pokemon.getNature(data)
	if not POKEMON.useNatures then
		return POKEMON_NATURES[1]
	end
	return POKEMON_NATURES[data.nature] or POKEMON_NATURES[1]
end

-- habilidade: o Pokémon tem UMA das habilidades reais da espécie (pokemon_species_abilities.lua), a de abilitySlot
-- (1..#abilities = normais, #abilities + 1 = a oculta, hiddenAbility). Os monstros do Tibia continuam com todas as
-- da espécie valendo juntas. Não ocupam os slots de golpe.
function Pokemon.getAbilities(data)
	local species = Pokemon.getSpecies(data.species)
	if not species then
		return {}
	end
	local list = species.abilities or {}
	if not species.pokemon or #list == 0 then
		return list
	end
	local slot = data.abilitySlot or 1
	if slot == #list + 1 and species.hiddenAbility then
		return { species.hiddenAbility }
	end
	return { list[(math.max(1, slot) - 1) % #list + 1] }
end

-- efeito no combate de uma habilidade (a real aponta para um dos efeitos de POKEMON_ABILITIES)
function Pokemon.abilityEffect(id)
	local info = POKEMON_ABILITIES[id]
	return info and info.effect or id
end

-- slot sorteado ao nascer: uma das normais; 5% de chance da oculta
function Pokemon.rollAbilitySlot(species)
	local count = math.max(1, #(species.abilities or {}))
	if species.hiddenAbility and math.random(100) <= 5 then
		return count + 1
	end
	return math.random(count)
end

-- primeira passiva (para quem só mostra uma)
function Pokemon.getAbilityId(data)
	return Pokemon.getAbilities(data)[1]
end

function Pokemon.hasAbility(data, id)
	for _, ability in ipairs(Pokemon.getAbilities(data)) do
		if ability == id or Pokemon.abilityEffect(ability) == id then
			return true
		end
	end
	return false
end

-- nomes das passivas separados por vírgula ("Fúria, Carapaça")
function Pokemon.abilityNames(data)
	local names = {}
	for _, id in ipairs(Pokemon.getAbilities(data)) do
		names[#names + 1] = POKEMON_ABILITIES[id] and POKEMON_ABILITIES[id].name or id
	end
	return #names > 0 and table.concat(names, ", ") or "-"
end

local function statFormula(base, iv, ev, level, natureMult, isHp)
	local core = math.floor((2 * base + iv + math.floor(ev / 4)) * level / 100)
	if isHp then
		return core + level + 10
	end
	return math.floor((core + 5) * natureMult)
end

-- atributos calculados e o multiplicador de cada um contra o monstro selvagem (ver pokemon_data.lua). Com o player
-- (o dono), entra também a Clãs (lib/pokemon_clans.lua)
function Pokemon.calcStats(data, player)
	local species = Pokemon.getSpecies(data.species)
	local nature = Pokemon.getNature(data)
	local stats, mult = {}, {}
	local clanBonus = player and Pokemon.clanStatBonus and Pokemon.clanStatBonus(player, data) or {}
	for _, stat in ipairs(POKEMON_STATS) do
		local base = species.base[stat]
		local natureMult = (nature.up == stat and 1.1) or (nature.down == stat and 0.9) or 1
		local isHp = stat == "hp"
		stats[stat] = statFormula(base, data.iv[stat], data.ev[stat], data.level, natureMult, isHp)
		-- equipamento e set completo (lib/pokemon_build.lua)
		local bonus = Pokemon.equipBonus and Pokemon.equipBonus(data)[stat]
		if bonus then
			stats[stat] = math.floor(stats[stat] * (1 + bonus / 100) + 0.5)
		end
		if clanBonus[stat] and clanBonus[stat] > 0 then
			stats[stat] = math.floor(stats[stat] * (1 + clanBonus[stat] / 100) + 0.5)
		end
		local ref = statFormula(base, 15, 0, POKEMON.refLevel, 1, isHp)
		mult[stat] = stats[stat] / ref
	end
	return stats, mult
end

-- ---------------------------------------------------------------- nível do selvagem
-- O monstro do XML tem a força de uma criatura no refLevel. O selvagem que nasce no mapa sorteia um nível dentro do
-- wildLevel da espécie e recebe a mesma escala da criatura domada nesse nível (IV médio, sem EV): vida (ao nascer),
-- dano que causa e defesa (no onHealthChange). Boss e monstros criados por script (instâncias) ficam com a força do XML.

-- multiplicador de cada atributo de uma espécie no nível dado, contra o refLevel
function Pokemon.wildScale(speciesName, level)
	local species = Pokemon.getSpecies(speciesName)
	local mult = {}
	for _, stat in ipairs(POKEMON_STATS) do
		local isHp = stat == "hp"
		mult[stat] = statFormula(species.base[stat], 15, 0, level, 1, isHp)
			/ statFormula(species.base[stat], 15, 0, POKEMON.refLevel, 1, isHp)
	end
	return mult
end

-- sorteia o nível (ou usa o dado) e ajusta a vida máxima. Chamado no onSpawn, antes de o monstro ter id: o nível fica
-- só na vida e Pokemon.wildInfo o reconstrói quando precisa
function Pokemon.applyWildLevel(monster, level)
	local species = Pokemon.getSpecies(monster:getName())
	if not species or species.boss or not species.wildLevel then
		return
	end
	level = level or math.random(species.wildLevel[1], species.wildLevel[2])
	local mult = Pokemon.wildScale(monster:getName(), level)
	local maxHealth = math.max(1, math.floor(monster:getType():maxHealth() * mult.hp))
	monster:setMaxHealth(maxHealth)
	monster:addHealth(maxHealth - monster:getHealth())
	if monster:getId() ~= 0 then
		Pokemon.wildCache[monster:getId()] = { level = level, mult = mult }
	end
end

Pokemon.wildCache = Pokemon.wildCache or {} -- [cid] = { level, mult } | false (sem escala)

-- nível e multiplicadores do selvagem (ou nil): vêm do cache ou da vida máxima que o applyWildLevel deixou
function Pokemon.wildInfo(creature)
	if not creature or not creature:isMonster() or creature:getMaster() then
		return nil
	end
	local cid = creature:getId()
	local cached = Pokemon.wildCache[cid]
	if cached ~= nil then
		return cached or nil
	end
	local species = Pokemon.getSpecies(creature:getName())
	local mtype = creature:getType()
	local ratio = species and not species.boss and mtype and creature:getMaxHealth() / math.max(1, mtype:maxHealth())
	if not ratio or ratio >= 0.999 then
		Pokemon.wildCache[cid] = false
		return nil
	end
	local best, bestDiff
	for level = 1, POKEMON.maxLevel do
		local diff = math.abs(Pokemon.wildScale(creature:getName(), level).hp - ratio)
		if not bestDiff or diff < bestDiff then
			best, bestDiff = level, diff
		end
	end
	local info = { level = best, mult = Pokemon.wildScale(creature:getName(), best) }
	Pokemon.wildCache[cid] = info
	return info
end

function Pokemon.damageBase(speciesName)
	local species = Pokemon.getSpecies(speciesName)
	if species and species.damage then
		return species.damage
	end
	local mtype = MonsterType(speciesName)
	return math.max(4, math.floor((mtype and mtype:maxHealth() or 100) * 0.12))
end

-- os ultimos POKEMON.maxMoves golpes aprendidos ate o nivel atual
function Pokemon.getMoves(data)
	local species = Pokemon.getSpecies(data.species)
	local learned = {}
	for _, entry in ipairs(species.moves) do
		if entry[1] <= data.level and POKEMON_MOVES[entry[2]] then
			for i = #learned, 1, -1 do
				if learned[i] == entry[2] then
					table.remove(learned, i)
				end
			end
			learned[#learned + 1] = entry[2]
		end
	end
	local moves = {}
	for i = math.max(1, #learned - POKEMON.maxMoves + 1), #learned do
		moves[#moves + 1] = learned[i]
	end
	-- Mega Evolução: um golpe para cada Mega da espécie (Charizard tem X e Y); some enquanto está em forma Mega
	if species.megas and not data.megaBase then
		for _, megaKey in ipairs(species.megas) do
			local id = Pokemon.megaMoveId(megaKey, #species.megas > 1)
			if id then
				moves[#moves + 1] = id
			end
		end
	end
	return moves
end

-- golpe "Mega Evolução" de uma Mega (criado na primeira vez que é pedido)
function Pokemon.megaMoveId(megaKey, withSuffix)
	local mega = Pokemon.getSpecies(megaKey)
	if not mega then
		return nil
	end
	local id = "mega:" .. megaKey
	if not POKEMON_MOVES[id] then
		local suffix = withSuffix and megaKey:match(" ([xyz])$")
		POKEMON_MOVES[id] = {
			name = "Mega Evolução" .. (suffix and (" " .. suffix:upper()) or ""),
			icon = "Divine Caldera", type = mega.types[1], cooldown = POKEMON.megaCooldown, mega = megaKey,
		}
	end
	return id
end

-- tipos de uma criatura para a efetividade: a criatura domada pela espécie dela; o monstro selvagem pela espécie de
-- mesmo nome (POKEMON_SPECIES); jogador e monstro sem espécie não têm tipo (efetividade 1)
function Pokemon.creatureTypes(creature)
	local entry = Pokemon.entryBySummon(creature:getId())
	local species = entry and Pokemon.getSpecies(entry.data.species)
	if not species and creature:isMonster() then
		species = POKEMON_SPECIES[creature:getName():lower()]
	end
	return species and species.types or nil
end

-- Pokémon selvagem: monstro sem dono cuja espécie é um Pokémon (POKEMON_SPECIES com pokemon = true)
function Pokemon.isWildPokemon(creature)
	if not creature or not creature:isMonster() or creature:getMaster() then
		return false
	end
	local species = POKEMON_SPECIES[creature:getName():lower()]
	return species ~= nil and species.pokemon == true
end

-- modo paz (/paz, conta GM/admin): Pokémon selvagem não ataca o jogador
function Pokemon.isPeaceful(player)
	return player:getStorageValue(POKEMON.peaceStorage) == 1
end

-- criatura do Domador que o jogador tem fora (nil se nenhuma)
function Pokemon.activeSummon(player)
	local entry = Pokemon.active[player:getId()]
	return entry and Creature(entry.cid) or nil
end

function Pokemon.effectiveness(moveType, types)
	local chart = POKEMON_TYPE_CHART[moveType]
	if not chart or not types then
		return 1
	end
	local mult = 1
	for _, t in ipairs(types) do
		mult = mult * (chart[t] or 1)
	end
	return mult
end

local EFFECTIVENESS_TEXT = {
	{ 0, "Não teve efeito." },
	{ 0.99, "Não é muito efetivo..." },
	{ 1.01, nil },
	{ 100, "É super efetivo!" },
}

function Pokemon.isStab(speciesName, moveType)
	local species = Pokemon.getSpecies(speciesName)
	for _, t in ipairs(species.types) do
		if t == moveType then
			return true
		end
	end
	return false
end

-- ---------------------------------------------------------------- habilidades (efeitos)
-- Cada habilidade tem uma ficha (spec) com o que ela faz no combate: as reais vêm de pokemon_species_abilities.lua
-- (gerada a partir de tools/pokeapi/ability_specs.py, onde estão as chaves e o que cada uma faz); as antigas dos
-- monstros do Tibia (POKEMON_ABILITIES de pokemon_data.lua) usam LEGACY_SPECS. Os efeitos de várias habilidades somam.

local LEGACY_SPECS = {
	couro_grosso = { physicalResist = 0.75 },
	carapaca = { taken = 0.85 },
	corpo_igneo = { absorb = { types = { "fire" }, halfDamage = true } },
	corpo_gelido = { absorb = { types = { "ice" }, halfDamage = true } },
	condutor = { absorb = { types = { "electric", "dragon" }, halfDamage = true } },
	raizes = { absorb = { types = { "grass", "ground", "poison", "bug" }, halfDamage = true } },
	aura_sagrada = { resist = { types = { "ghost", "dark" }, mult = 0.6 } },
	regeneracao = { regen = -1 }, -- -1: POKEMON.regenAbilityPercent (o POKEMON carrega depois deste arquivo)
	sanguessuga = { leech = 15 },
	furia = { typeBoost = { mult = 1.3, lowHp = 0.35 } },
	ferocidade = { dmg = 1.1 },
	pes_ligeiros = { speed = 1.2 },
	olho_critico = { critChance = 12 },
	esquiva = { evasion = 10 },
	espinhos = { contactDamage = 20 },
	toxina = { inflict = { { type = "poison", chance = 20 } } },
}

local NO_SPECS = {}
local STATUS_CONDITIONS = { poison = CONDITION_POISON, burn = CONDITION_FIRE, slow = CONDITION_PARALYZE }
local ALL_STATUS = { "poison", "burn", "slow" }
-- tipo Pokémon de um dano que não veio de golpe de criatura domada (monstro selvagem sem espécie, condição)
local COMBAT_DEFAULT_TYPE = {
	[COMBAT_PHYSICALDAMAGE] = "normal", [COMBAT_FIREDAMAGE] = "fire", [COMBAT_DROWNDAMAGE] = "water",
	[COMBAT_ENERGYDAMAGE] = "electric", [COMBAT_EARTHDAMAGE] = "grass", [COMBAT_ICEDAMAGE] = "ice",
	[COMBAT_HOLYDAMAGE] = "psychic", [COMBAT_DEATHDAMAGE] = "ghost",
}
local BASE_CRIT_CHANCE = 5
local BASE_CRIT_MULT = 1.5
local TIMED_BUFF = 10000 -- ms dos reforços que as habilidades dão (killBuff, hitTypeBuff...)

function Pokemon.abilitySpec(id)
	local info = POKEMON_ABILITIES[id]
	if info and info.spec then
		return info.spec
	end
	return LEGACY_SPECS[info and info.effect or id] or NO_SPECS
end

function Pokemon.abilitySpecs(data)
	local list = {}
	for _, id in ipairs(Pokemon.getAbilities(data)) do
		list[#list + 1] = Pokemon.abilitySpec(id)
	end
	return list
end

local function specProduct(specs, key)
	local value = 1
	for _, spec in ipairs(specs) do
		if type(spec[key]) == "number" then
			value = value * spec[key]
		end
	end
	return value
end

local function specSum(specs, key)
	local value = 0
	for _, spec in ipairs(specs) do
		if type(spec[key]) == "number" then
			value = value + spec[key]
		end
	end
	return value
end

local function specAny(specs, key)
	for _, spec in ipairs(specs) do
		if spec[key] ~= nil then
			return spec[key]
		end
	end
	return nil
end

local function inList(list, value)
	if not list then
		return true
	end
	for _, item in ipairs(list) do
		if item == value then
			return true
		end
	end
	return false
end

local function nameMatches(moveId, words)
	if not moveId then
		return false
	end
	for _, word in ipairs(words) do
		if moveId:find(word, 1, true) then
			return true
		end
	end
	return false
end

local function hasStatus(creature, conditions)
	for _, name in ipairs(conditions or ALL_STATUS) do
		if creature:getCondition(STATUS_CONDITIONS[name]) then
			return true
		end
	end
	return false
end

-- reforço com tempo dado por habilidade (entry.abilityBuffs[nome] = {mult, untilTime})
local function abilityBuff(entry, name)
	local buff = entry.abilityBuffs and entry.abilityBuffs[name]
	if buff and buff.untilTime > os.mtime() then
		return buff.mult
	end
	return 1
end

local function setAbilityBuff(entry, name, mult, duration)
	entry.abilityBuffs = entry.abilityBuffs or {}
	entry.abilityBuffs[name] = { mult = mult, untilTime = os.mtime() + (duration or TIMED_BUFF) }
end

-- ---------------------------------------------------------------- esfera (item)

function Pokemon.isFilledBall(item)
	return item and item:isItem() and item:getCustomAttribute(PREFIX .. "species") ~= nil
end

function Pokemon.getTier(data)
	return POKEMON_TIERS[data.tier] or POKEMON_TIERS[1]
end

-- índice do tier pelo nome, sem diferenciar maiúsculas nem acentos ("mitico", "Épico"); nil se não existir
function Pokemon.tierIndex(name)
	local wanted = Pokemon.ascii(tostring(name)):lower()
	for index, tier in ipairs(POKEMON_TIERS) do
		if Pokemon.ascii(tier.name):lower() == wanted then
			return index
		end
	end
	return nil
end

POKEMON_GENDER = { male = 1, female = 2, none = 3 }
POKEMON_GENDER_NAMES = { [1] = "Male", [2] = "Female", [3] = "Sexless" }
-- cor do sexo no tooltip: azul, rosa e cinza
POKEMON_GENDER_COLORS = { [1] = "#4aa3ff", [2] = "#ff7eb6", [3] = "#aab1c2" }
-- cor da perfeição (soma dos IVs): degradê do vermelho (0%) pelo amarelo (50%) até o verde (100%); o olhar no client
-- faz a mesma conta (modules/game_textmessage/textmessage.lua)
POKEMON_PERFECTION_STOPS = { { 232, 72, 72 }, { 240, 200, 60 }, { 76, 217, 100 } }

function Pokemon.perfectionColor(percent)
	local t = math.max(0, math.min(100, percent)) / 50
	local from = POKEMON_PERFECTION_STOPS[t < 1 and 1 or 2]
	local to = POKEMON_PERFECTION_STOPS[t < 1 and 2 or 3]
	local k = t < 1 and t or t - 1
	return string.format("#%02x%02x%02x", math.floor(from[1] + (to[1] - from[1]) * k + 0.5),
		math.floor(from[2] + (to[2] - from[2]) * k + 0.5), math.floor(from[3] + (to[3] - from[3]) * k + 0.5))
end

-- nomes dos atributos nas linhas de IV
POKEMON_STAT_SHORT = { hp = "Hp", atk = "Atk", def = "Def", spatk = "Sp. Atk", spdef = "Sp. Def", speed = "Speed" }

-- linhas da criatura na esfera, as mesmas no tooltip (creaturescripts/itemtooltip.lua) e no olhar (pokemon/pokemon.lua):
-- { rótulo, valor, cor }. Tier, nível, sexo, IV de cada atributo com o EV ganho entre parênteses, a perfeição (soma
-- dos IVs sobre o máximo) e a habilidade
function Pokemon.creatureRows(data)
	local rows = {}
	local tier = Pokemon.getTier(data)
	rows[#rows + 1] = { "Tier", tier.name, tier.color }
	rows[#rows + 1] = { "Level", tostring(data.level) }
	rows[#rows + 1] = { "Sex", POKEMON_GENDER_NAMES[data.gender] or POKEMON_GENDER_NAMES[3], POKEMON_GENDER_COLORS[data.gender] or POKEMON_GENDER_COLORS[3] }
	local ivTotal = 0
	for _, stat in ipairs(POKEMON_STATS) do
		ivTotal = ivTotal + data.iv[stat]
		rows[#rows + 1] = { POKEMON_STAT_SHORT[stat], string.format("%d (+%d)", data.iv[stat], data.ev[stat]) }
	end
	local perfection = math.floor(ivTotal * 100 / (#POKEMON_STATS * POKEMON.maxIv) + 0.5)
	rows[#rows + 1] = { "Perfection", string.format("%d%%", perfection), Pokemon.perfectionColor(perfection) }
	rows[#rows + 1] = { "Ability", Pokemon.abilityNames(data) }
	return rows
end

-- sexo pela proporção da espécie (genderRate da PokeAPI: -1 sem sexo, 0 a 8 = oitavos de chance de ser fêmea)
function Pokemon.rollGender(speciesName)
	local species = Pokemon.getSpecies(speciesName)
	local rate = species and species.genderRate or 4
	if rate < 0 then
		return POKEMON_GENDER.none
	end
	return math.random(8) <= rate and POKEMON_GENDER.female or POKEMON_GENDER.male
end

function Pokemon.read(item)
	if not Pokemon.isFilledBall(item) then
		return nil
	end
	local data = { iv = {}, ev = {} }
	for _, k in ipairs(FIELDS_NUMBER) do
		data[k] = tonumber(item:getCustomAttribute(PREFIX .. k)) or 0
	end
	for _, k in ipairs(FIELDS_STRING) do
		local v = item:getCustomAttribute(PREFIX .. k)
		data[k] = v ~= nil and tostring(v) or ""
	end
	for _, stat in ipairs(POKEMON_STATS) do
		data.iv[stat] = tonumber(item:getCustomAttribute(PREFIX .. "iv_" .. stat)) or 0
		data.ev[stat] = tonumber(item:getCustomAttribute(PREFIX .. "ev_" .. stat)) or 0
	end
	data.shiny = item:getCustomAttribute(PREFIX .. "shiny") == 1
	if not Pokemon.getSpecies(data.species) then
		return nil
	end
	data.level = clamp(data.level, 1, POKEMON.maxLevel)
	if not POKEMON_GENDER_NAMES[data.gender] then
		data.gender = Pokemon.rollGender(data.species)
		item:setCustomAttribute(PREFIX .. "gender", data.gender)
	end
	return data
end

function Pokemon.write(item, data)
	-- em forma Mega a esfera guarda o Pokémon normal (a Mega só existe enquanto ele está fora)
	local megaSpecies = data.megaBase and data.species
	if megaSpecies then
		data.species = data.megaBase
	end
	for _, k in ipairs(FIELDS_NUMBER) do
		item:setCustomAttribute(PREFIX .. k, data[k] or 0)
	end
	for _, k in ipairs(FIELDS_STRING) do
		item:setCustomAttribute(PREFIX .. k, data[k] or "")
	end
	for _, stat in ipairs(POKEMON_STATS) do
		item:setCustomAttribute(PREFIX .. "iv_" .. stat, data.iv[stat])
		item:setCustomAttribute(PREFIX .. "ev_" .. stat, data.ev[stat])
	end
	item:setCustomAttribute(PREFIX .. "shiny", data.shiny and 1 or 0)
	-- o item fica com o nome da esfera (items.xml: "poke ball"...); o Pokémon aparece nas linhas de baixo do olhar e no
	-- tooltip. Esferas antigas tinham o nome trocado para "Mew (Nv. 100)": some quando a esfera é gravada de novo
	item:removeAttribute(ITEM_ATTRIBUTE_ARTICLE)
	item:removeAttribute(ITEM_ATTRIBUTE_NAME)
	if megaSpecies then
		data.species = megaSpecies
	end
end

function Pokemon.newCreature(speciesName, level, ballKey, otName)
	local species = Pokemon.getSpecies(speciesName)
	local data = {
		uid = string.format("%d%05d", os.time(), math.random(0, 99999)),
		species = speciesName:lower(),
		nick = "",
		level = clamp(level, 1, POKEMON.maxLevel),
		hp = 1,
		nature = math.random(#POKEMON_NATURES),
		abilitySlot = Pokemon.rollAbilitySlot(species),
		recall = os.time(),
		ball = ballKey,
		ot = otName or "",
		shiny = math.random() < POKEMON.shinyChance,
		gender = Pokemon.rollGender(speciesName),
		iv = {}, ev = {},
	}
	data.exp = Pokemon.expForLevel(data.level)
	for _, stat in ipairs(POKEMON_STATS) do
		data.iv[stat] = math.random(0, POKEMON.maxIv)
		data.ev[stat] = 0
	end
	return data
end

-- todas as esferas cheias que o jogador carrega (equipamento e mochilas, com o que tem dentro)
function Pokemon.listBalls(player)
	local balls = {}
	local function visit(item)
		if Pokemon.isFilledBall(item) then
			balls[#balls + 1] = item
		end
		if item:isContainer() then
			for _, inner in ipairs(item:getItems(true)) do
				if Pokemon.isFilledBall(inner) then
					balls[#balls + 1] = inner
				end
			end
		end
	end
	for slot = CONST_SLOT_HEAD, CONST_SLOT_AMMO do
		local item = player:getSlotItem(slot)
		if item then
			visit(item)
		end
	end
	return balls
end

-- alguma esfera da equipe (inventário e mochilas) guarda essa espécie? Lê só o atributo da espécie (é chamado a cada
-- ciclo dos status do jogador, playerstatus.lua)
function Pokemon.hasSpecies(player, species)
	species = species:lower()
	for _, ball in ipairs(Pokemon.listBalls(player)) do
		local value = ball:getCustomAttribute(PREFIX .. "species")
		if value and tostring(value):lower() == species then
			return true
		end
	end
	return false
end

function Pokemon.findBall(player, uid)
	for _, item in ipairs(Pokemon.listBalls(player)) do
		if item:getCustomAttribute(PREFIX .. "uid") == uid then
			return item
		end
	end
	return nil
end

-- ---------------------------------------------------------------- criatura fora da esfera

function Pokemon.getEntry(player)
	return Pokemon.active[player:getId()]
end

-- ---------------------------------------------------------------- MP
-- a esfera guarda o MP gasto (mpUsed, fração do máximo: esfera antiga ou nova começa cheia); fora da esfera o MP fica
-- em entry.mp (pontos)

function Pokemon.maxMp(data)
	return POKEMON.mpBase + POKEMON.mpPerLevel * data.level
end

-- MP de quem está na esfera, com o que regenerou desde que voltou (data.recall)
function Pokemon.ballMp(data)
	local max = Pokemon.maxMp(data)
	local used = clamp(data.mpUsed or 0, 0, 1)
	if used > 0 and (data.recall or 0) > 0 then
		used = math.max(0, used - (os.time() - data.recall) * POKEMON.mpBallRegenPercent / 100)
	end
	return math.floor(max * (1 - used) + 0.5), max
end

-- custo em pontos: cura e buff gastam mpSupportCost% do máximo; dano, poder / 20 + 2 (entre mpMinCost e mpMaxCost)
function Pokemon.moveMpCost(data, move)
	if move.mega then
		return 0
	end
	local percent
	if move.heal or move.buff then
		percent = POKEMON.mpSupportCost
	else
		percent = clamp((move.power or 0) / 20 + 2, POKEMON.mpMinCost, POKEMON.mpMaxCost)
	end
	return math.max(1, math.floor(Pokemon.maxMp(data) * percent / 100 + 0.5))
end

local function syncMpUsed(entry)
	local max = Pokemon.maxMp(entry.data)
	entry.mp = clamp(entry.mp or max, 0, max)
	entry.data.mpUsed = 1 - entry.mp / max
end

function Pokemon.entryBySummon(creatureId)
	local playerId = Pokemon.bySummon[creatureId]
	return playerId and Pokemon.active[playerId]
end

-- as janelas de shader e de título mostram o Pokémon que está fora: avisa quando ele sai ou volta para a esfera
local function notifySummonChange(player)
	if OutfitShaders and OutfitShaders.sendState then
		OutfitShaders.sendState(player)
	end
	if Titles and Titles.sendState then
		Titles.sendState(player)
	end
end

local function clearEntry(playerId)
	local entry = Pokemon.active[playerId]
	if entry then
		Pokemon.bySummon[entry.cid] = nil
		Pokemon.active[playerId] = nil
		Pokemon.removeClones(playerId)
		local player = Player(playerId)
		if player then
			notifySummonChange(player)
		end
	end
end

-- grava o estado da criatura que esta fora na esfera (falso se a esfera nao estiver com o jogador)
function Pokemon.save(player, entry)
	local summon = Creature(entry.cid)
	if summon then
		entry.data.hp = summon:getHealth() / math.max(1, summon:getMaxHealth())
	end
	syncMpUsed(entry)
	local ball = Pokemon.findBall(player, entry.data.uid)
	if not ball then
		return false
	end
	Pokemon.write(ball, entry.data)
	return true
end

-- aplica vida maxima e velocidade calculadas ao summon, mantendo a proporcao de vida
local function applyStats(summon, entry, ratio)
	local mtype = summon:getType()
	entry.stats, entry.mult = Pokemon.calcStats(entry.data, summon:getMaster())
	local maxHealth = math.max(1, math.floor(mtype:maxHealth() * entry.mult.hp))
	ratio = ratio or summon:getHealth() / math.max(1, summon:getMaxHealth())
	summon:setMaxHealth(maxHealth)
	local wanted = clamp(math.floor(maxHealth * ratio + 0.5), 1, maxHealth)
	summon:addHealth(wanted - summon:getHealth())

	local speedMult = clamp(entry.mult.speed, 0.7, 1.5) * specProduct(Pokemon.abilitySpecs(entry.data), "speed")
	-- velocidade de combate; seguindo o jogador ela pode correr mais (Pokemon.combatThink)
	entry.speed = math.floor(mtype:baseSpeed() * speedMult)
	summon:changeSpeed(entry.speed - summon:getSpeed())
end

-- muda os dados de uma criatura do jogador pela uid (módulo de build): fn(data) recebe os dados (os da criatura que
-- está fora, se for ela), e depois grava na esfera e reaplica os atributos no summon. Devolve o retorno de fn ou nil
function Pokemon.modify(player, uid, fn)
	local ball = Pokemon.findBall(player, uid)
	if not ball then
		return nil, "Pokémon não encontrado."
	end
	local entry = Pokemon.getEntry(player)
	local out = entry and entry.data.uid == uid
	local data = out and entry.data or Pokemon.read(ball)
	local result, err = fn(data)
	if result == nil then
		return nil, err
	end
	local summon = out and Creature(entry.cid)
	if summon then
		applyStats(summon, entry)
		Pokemon.save(player, entry)
	else
		Pokemon.write(ball, data)
	end
	return result
end

-- alvo valido para a criatura atacar: vivo, no mesmo andar e fora de zona de protecao
local function canEngage(summon, target)
	if not target or target:isRemoved() or target:getHealth() <= 0 then
		return false
	end
	local pos, targetPos = summon:getPosition(), target:getPosition()
	if pos.z ~= targetPos.z then
		return false
	end
	local tile = Tile(targetPos)
	return tile ~= nil and not tile:hasFlag(TILESTATE_PROTECTIONZONE)
end

-- sqm visíveis do centro da tela para cada lado: o client manda os dele ({"action":"view"}, muda com o tamanho da
-- janela); sem isso, POKEMON.viewRange. Limitado à área que o servidor manda ao client (Map::maxClientViewport 16 x 9)
Pokemon.views = Pokemon.views or {}

function Pokemon.setViewRange(player, x, y)
	Pokemon.views[player:getId()] = { x = clamp(x, 1, 16), y = clamp(y, 1, 9) }
end

function Pokemon.viewRange(player)
	return Pokemon.views[player:getId()] or POKEMON.viewRange
end

-- fora de combate a criatura acompanha o jogador: anda pelo menos tao rapido quanto ele e, se ficar
-- longe demais ou em outro andar, aparece do lado dele
local function followMaster(player, summon, entry, fighting)
	local holding = summon:isHoldingPosition()
	local wanted = entry.speed or summon:getSpeed()
	if not fighting and not holding then
		wanted = math.max(wanted, player:getSpeed() + POKEMON.followSpeedBonus)
	end
	if summon:getSpeed() ~= wanted then
		summon:changeSpeed(wanted - summon:getSpeed())
	end
	local playerPos, summonPos = player:getPosition(), summon:getPosition()
	local far
	-- parado ou seguindo: saiu da tela do jogador, volta para o lado dele (enquanto aparece na tela, fica ou vai andando)
	local view = Pokemon.viewRange(player)
	far = math.abs(playerPos.x - summonPos.x) > view.x or math.abs(playerPos.y - summonPos.y) > view.y
	if playerPos.z ~= summonPos.z or far then
		-- fora da tela (ou outro andar): volta para o lado do jogador; se estava parada (Stop), continua parada ali
		-- (desligar e ligar de novo limpa o caminho de uma ordem que ainda estivesse andando)
		if holding then
			summon:setHoldPosition(false)
			summon:setHoldPosition(true)
		end
		summon:teleportTo(playerPos, true)
		summon:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
	end
end

-- Stop: a criatura fica parada no lugar (continua atacando o que estiver ao alcance); de novo, volta a seguir
function Pokemon.toggleStop(player)
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Pokemon.message(player, "Você não tem uma criatura fora da esfera.", "warning")
		return false
	end
	local hold = not summon:isHoldingPosition()
	summon:setHoldPosition(hold)
	summon:getPosition():sendMagicEffect(hold and CONST_ME_BLOCKHIT or CONST_ME_MAGIC_BLUE)
	player:sendToast("Stop", hold and string.format("%s vai ficar parado aqui.", Pokemon.displayName(entry.data))
		or string.format("%s voltou a seguir você.", Pokemon.displayName(entry.data)), "info")
	Pokemon.sendParty(player)
	return true
end

-- Ordem: num quadro vazio a criatura anda ate la e fica parada; num monstro, vai ataca-lo;
-- no proprio jogador, volta a segui-lo
function Pokemon.order(player, position)
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Pokemon.message(player, "Você não tem uma criatura fora da esfera.", "warning")
		return false
	end
	local playerPos = player:getPosition()
	-- só dentro da tela: parada fora dela, a criatura seria puxada de volta (followMaster)
	local view = Pokemon.viewRange(player)
	if position.z ~= playerPos.z or math.abs(position.x - playerPos.x) > view.x
			or math.abs(position.y - playerPos.y) > view.y then
		player:sendToast("Order", "Longe demais para dar essa ordem.", "warning")
		return false
	end
	local tile = Tile(position)
	if not tile then
		return false
	end
	local name = Pokemon.displayName(entry.data)
	local creature = tile:getTopCreature()
	if creature and creature:getId() == player:getId() then
		summon:setHoldPosition(false)
		player:sendToast("Order", string.format("%s voltou a seguir você.", name), "info")
	elseif creature and creature:getId() ~= summon:getId() then
		if not creature:isMonster() or Pokemon.bySummon[creature:getId()] == player:getId() or not canEngage(summon, creature) then
			player:sendToast("Order", string.format("%s não pode atacar isso.", name), "warning")
			return false
		end
		summon:setHoldPosition(false)
		if not summon:selectTarget(creature) then
			summon:setTarget(creature)
			summon:setFollowCreature(creature)
		end
		creature:getPosition():sendMagicEffect(CONST_ME_HITAREA)
		player:sendToast("Order", string.format("%s vai atacar %s.", name, creature:getName()), "info")
	else
		summon:setHoldPosition(true)
		if not summon:walkTo(position) then
			player:sendToast("Order", string.format("%s não encontrou caminho até lá.", name), "warning")
		else
			position:sendMagicEffect(CONST_ME_TUTORIALARROW)
		end
	end
	Pokemon.sendParty(player)
	return true
end

-- cria o summon perto de position (ou do jogador) a partir de entry.data
-- quadro livre do lado do jogador para a criatura aparecer. Em zona de protecao ela so pode entrar
-- depois de ter dono, entao ali e criada "a forca" num quadro livre escolhido aqui.
local function freeTileNear(center)
	for _, offset in ipairs({ { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } }) do
		local pos = Position(center.x + offset[1], center.y + offset[2], center.z)
		local tile = Tile(pos)
		if tile and tile:getGround() and not tile:getTopCreature() and not tile:hasProperty(CONST_PROP_BLOCKSOLID)
				and not tile:hasFlag(TILESTATE_FLOORCHANGE) and not tile:hasFlag(TILESTATE_TELEPORT) then
			return pos
		end
	end
	return nil
end

local function spawnSummon(player, data, position, ratio)
	local center = position or player:getPosition()
	local summon
	local tile = Tile(center)
	if tile and tile:hasFlag(TILESTATE_PROTECTIONZONE) and not position then
		local free = freeTileNear(center)
		summon = free and Game.createMonster(data.species, free, false, true)
	elseif position then
		-- troca da criatura (evolução, apelido): no mesmo sqm; o "estendido" do TFS a jogaria para o lado
		summon = Game.createMonster(data.species, center, false, true) or Game.createMonster(data.species, center, true, false)
	else
		summon = Game.createMonster(data.species, center, true, false)
	end
	if not summon then
		return nil
	end
	summon:setMaster(player)
	summon:setDropLoot(false)
	summon:rename(Pokemon.ascii(Pokemon.displayName(data)), string.format("%s de %s", Pokemon.ascii(Pokemon.displayName(data)), player:getName()))

	local entry = Pokemon.active[player:getId()] or { cooldowns = {}, buffs = {}, lastMove = 0 }
	entry.cid = summon:getId()
	entry.data = data
	-- estado das habilidades: Intimidate/Download contam a partir daqui; Disguise e Flash Fire recomeçam
	entry.releasedAt = os.mtime()
	entry.firstHitUsed = false
	entry.flashFire = false
	entry.abilityBuffs = {}
	entry.sentStatus = nil
	entry.sentClanStatus = nil
	-- MP: o mesmo Pokémon (respawn, evolução) mantém o que tinha; outro sai com o da esfera
	if entry.mpUid ~= data.uid then
		entry.mp = Pokemon.ballMp(data)
		entry.mpUid = data.uid
	end
	entry.mpRefill = player:getStorageValue(POKEMON.mpRefillStorage)
	Pokemon.active[player:getId()] = entry
	Pokemon.bySummon[summon:getId()] = player:getId()
	applyStats(summon, entry, ratio)
	-- barra de MP embaixo da vida aparece já ao sair (o ciclo só manda quando o MP muda)
	Pokemon.sendMp(player, entry)
	-- addon e forma guardados na esfera voltam quando a criatura sai
	local addonLook = Pokemon.addonLook(data)
	if addonLook then
		local outfit = summon:getOutfit()
		outfit.lookType = addonLook
		summon:setOutfit(outfit)
	end
	if CreatureForms and (data.form or 0) > 0 then
		CreatureForms.set(summon, CreatureForms.decode(data.form))
	end
	if OutfitShaders and data.shader ~= "" then
		OutfitShaders.restore(summon, data.shader)
	end
	if Titles and data.title ~= "" then
		Titles.restore(summon, data.title)
	end
	notifySummonChange(player)
	return summon, entry
end

-- ---------------------------------------------------------------- addon (aparência)

-- aparências da espécie: {forma normal, addon 1, ...} (data/scripts/lib/pokemon_looks.lua)
function Pokemon.addonLooks(data)
	return POKEMON_LOOKS and POKEMON_LOOKS[data.species] or {}
end

-- looktype do addon escolhido (nil na forma normal ou se o addon não existir mais)
function Pokemon.addonLook(data)
	local index = data.addon or 0
	if index <= 0 then
		return nil
	end
	return Pokemon.addonLooks(data)[index + 1]
end

-- Set Addon: troca a aparência da criatura que está fora (index 0 = forma normal) e guarda na esfera
function Pokemon.setAddon(player, index)
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Pokemon.message(player, "Coloque a criatura para fora da esfera para trocar o addon.", "warning")
		return false
	end
	local looks = Pokemon.addonLooks(entry.data)
	local look = looks[index + 1]
	if index < 0 or not look then
		Pokemon.message(player, "Essa criatura não tem esse addon.", "warning")
		return false
	end
	entry.data.addon = index
	local outfit = summon:getOutfit()
	outfit.lookType = look
	summon:setOutfit(outfit)
	summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	Pokemon.save(player, entry)
	Pokemon.sendParty(player)
	return true
end

function Pokemon.release(player, ball)
	-- assistindo uma transmissão o jogador é um fantasma no sqm de quem transmite (data/scripts/spectate)
	if player:isSpectating() then
		return false
	end
	local data = Pokemon.read(ball)
	if not data then
		return false
	end
	local entry = Pokemon.getEntry(player)
	if entry then
		if entry.data.uid == data.uid then
			return Pokemon.recall(player)
		end
		-- outra criatura fora: troca (recolhe a que está fora e solta esta), se esta não estiver desmaiada
		if data.hp > 0 then
			Pokemon.recall(player)
		end
	end
	if data.hp <= 0 then
		Pokemon.message(player, string.format("%s está desmaiada. Use uma %s ou visite a Enfermeira Joy.",
			Pokemon.displayName(data), "Revive"), "warning")
		player:getPosition():sendMagicEffect(CONST_ME_POFF)
		return false
	end
	if #player:getSummons() > 0 then
		Pokemon.message(player, "Você já tem uma criatura invocada.", "warning")
		return false
	end

	-- descanso dentro da esfera
	if data.hp < 1 and data.recall > 0 then
		local minutes = (os.time() - data.recall) / 60
		data.hp = math.min(1, data.hp + minutes * POKEMON.ballRegenPerMinute / 100)
	end

	local summon = spawnSummon(player, data, nil, data.hp)
	if not summon then
		Pokemon.message(player, "Não há espaço para soltar a criatura aqui.", "warning")
		player:getPosition():sendMagicEffect(CONST_ME_POFF)
		return false
	end

	local ballInfo = Pokemon.ballByKey(data.ball)
	player:getPosition():sendDistanceEffect(summon:getPosition(), ballInfo and ballInfo.effect or CONST_ANI_SMALLHOLY)
	summon:getPosition():sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_TELEPORT)
	player:say(string.format("Vai, %s!", Pokemon.ascii(Pokemon.displayName(data))), TALKTYPE_MONSTER_SAY)
	Pokemon.write(ball, data)
	Pokemon.sendParty(player)
	-- Mega Evolução automática ligada: mega evolui assim que sai da esfera
	entry = Pokemon.getEntry(player)
	if entry and Pokemon.isAutoMega(player) then
		Pokemon.autoMega(player, entry)
	end
	return true
end

function Pokemon.recall(player, silent)
	local entry = Pokemon.getEntry(player)
	if not entry then
		return false
	end
	local summon = Creature(entry.cid)
	entry.data.recall = os.time()
	local recallHeal = specSum(Pokemon.abilitySpecs(entry.data), "recallHeal")
	if summon and recallHeal > 0 and summon:getHealth() > 0 then
		summon:addHealth(math.floor(summon:getMaxHealth() * recallHeal / 100))
	end
	Pokemon.save(player, entry)
	clearEntry(player:getId())
	if summon then
		if not silent then
			player:getPosition():sendDistanceEffect(summon:getPosition(), CONST_ANI_SMALLHOLY)
			summon:getPosition():sendMagicEffect(CONST_ME_POFF)
			player:say(string.format("Volte, %s!", Pokemon.ascii(Pokemon.displayName(entry.data))), TALKTYPE_MONSTER_SAY)
		end
		summon:remove()
	end
	if not silent then
		Pokemon.sendParty(player)
	end
	return true
end

-- troca o summon por um novo (evolucao ou apelido), no mesmo lugar e com a mesma vida
local function respawn(player, entry)
	local summon = Creature(entry.cid)
	if not summon then
		return
	end
	local position = summon:getPosition()
	local ratio = summon:getHealth() / math.max(1, summon:getMaxHealth())
	local holding = summon:isMonster() and summon:isHoldingPosition()
	Pokemon.bySummon[entry.cid] = nil
	summon:remove()
	local newSummon = spawnSummon(player, entry.data, position, ratio)
	if not newSummon then
		clearEntry(player:getId())
		Pokemon.message(player, string.format("%s voltou para a esfera.", Pokemon.displayName(entry.data)))
	elseif holding then
		-- continua no Stop (parado no lugar)
		newSummon:setHoldPosition(true)
	end
end

function Pokemon.ballByKey(key)
	-- id interno (gravado nas esferas cheias: simples, superior...) ou o apelido do nome (poke, great, ultra, master)
	for _, ball in pairs(POKEMON.balls) do
		if ball.id == key or ball.alias == key then
			return ball
		end
	end
	return nil
end

-- ---------------------------------------------------------------- experiencia, nivel e evolucao

-- entry: a entrada da criatura que esta fora (nil se estiver na esfera)
function Pokemon.evolve(player, data, entry, toSpecies)
	local fromName = Pokemon.speciesName(data.species)
	local wasDefaultName = data.nick == ""
	data.species = toSpecies
	if entry then
		respawn(player, entry)
		local summon = Creature(entry.cid)
		if summon then
			summon:getPosition():sendMagicEffect(CONST_ME_HOLYAREA)
		end
	else
		player:getPosition():sendMagicEffect(CONST_ME_HOLYAREA)
	end
	Pokemon.message(player, string.format("%s evoluiu para %s!", wasDefaultName and fromName or data.nick,
		Pokemon.speciesName(toSpecies)), "success")
end

-- animação de evoluir (botão Evoluir e pedra): a criatura que está fora para e não ataca, vira uma silhueta branca
-- (shader "evolve" pelo CreatureForms, client: data/shaders/outfit_evolve.frag) que alterna entre a forma antiga e a
-- nova cada vez mais rápido, com brilhos em volta; no fim vem o clarão e Pokemon.evolve troca a criatura de verdade.
-- Sem a criatura fora (esfera), evolui direto. A evolução vale mesmo se ela for recolhida no meio da animação.
local EVOLVE_STEPS = { 650, 560, 480, 410, 350, 300, 250, 210, 180, 150, 130, 110, 100, 90, 80, 80, 80 }

function Pokemon.evolveAnimated(player, data, entry, toSpecies)
	local summon = entry and Creature(entry.cid)
	local newType = MonsterType(toSpecies)
	if not summon or not newType or entry.evolving then
		Pokemon.evolve(player, data, entry, toSpecies)
		return
	end
	entry.evolving = true
	local playerId, summonId, uid = player:getId(), summon:getId(), data.uid
	local oldOutfit = summon:getOutfit()
	local newOutfit = newType:outfit()
	local wasHolding = summon:isMonster() and summon:isHoldingPosition()
	if summon:isMonster() then
		summon:setHoldPosition(true)
		summon:setPassive(true)
	end
	if CreatureForms then
		CreatureForms.setShader(summon, "evolve")
	end
	summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	Pokemon.message(player, string.format("%s está evoluindo!", Pokemon.displayName(data)), "info")

	local at, showNew = 0, false
	for i, wait in ipairs(EVOLVE_STEPS) do
		at = at + wait
		local step = i
		showNew = not showNew
		local outfit = showNew and newOutfit or oldOutfit
		addEvent(function()
			local current = Creature(summonId)
			if not current then
				return
			end
			current:setOutfit(outfit)
			if step % 3 == 0 then
				current:getPosition():sendMagicEffect(CONST_ME_HOLYDAMAGE)
			end
		end, at)
	end
	addEvent(function()
		local owner = Player(playerId)
		local current = Creature(summonId)
		local active = owner and Pokemon.getEntry(owner)
		if current then
			current:getPosition():sendMagicEffect(CONST_ME_HOLYAREA)
			current:getPosition():sendMagicEffect(CONST_ME_FIREWORK_BLUE)
		end
		if not owner then
			return
		end
		if active and active.data.uid == uid and current then
			active.evolving = nil
			-- volta ao estado de antes (Stop ou seguindo) para a troca da criatura manter
			if current:isMonster() then
				current:setHoldPosition(wasHolding)
				current:setPassive(false)
			end
			Pokemon.evolve(owner, active.data, active, toSpecies)
			Pokemon.save(owner, active)
		else
			-- recolhida no meio: evolui na esfera
			local ball = Pokemon.findBall(owner, uid)
			local ballData = ball and Pokemon.read(ball)
			if ballData then
				Pokemon.evolve(owner, ballData, nil, toSpecies)
				Pokemon.write(ball, ballData)
			end
		end
		Pokemon.sendParty(owner)
	end, at + 400)
end

-- Mega Evolução: a criatura que está fora vira a Mega (mesma vida proporcional, nível, IV/EV e habilidade pelo
-- mesmo slot). A esfera continua com o Pokémon normal (Pokemon.write); ele volta ao normal ao ser recolhido, ao desmaiar
-- ou, com POKEMON.megaDuration, quando o tempo acaba.
function Pokemon.megaEvolve(player, entry, megaKey)
	local data = entry.data
	if data.megaBase then
		return false, string.format("%s já está em forma Mega.", Pokemon.displayName(data))
	end
	local species = Pokemon.getSpecies(data.species)
	local allowed = false
	for _, key in ipairs(species and species.megas or {}) do
		if key == megaKey then
			allowed = true
		end
	end
	if not allowed or not Pokemon.getSpecies(megaKey) then
		return false, string.format("%s não tem essa Mega Evolução.", Pokemon.displayName(data))
	end
	local fromName = Pokemon.displayName(data)
	data.megaBase = data.species
	data.species = megaKey
	respawn(player, entry)
	local summon = Creature(entry.cid)
	if not summon then
		data.species = data.megaBase
		data.megaBase = nil
		return false, "Não foi possível mega evoluir aqui."
	end
	summon:getPosition():sendMagicEffect(CONST_ME_HOLYAREA)
	player:say(string.format("%s, Mega Evolua!", Pokemon.ascii(fromName)), TALKTYPE_MONSTER_SAY)
	Pokemon.sendParty(player)
	if (POKEMON.megaDuration or 0) > 0 then
		local uid, playerId = data.uid, player:getId()
		addEvent(function()
			local owner = Player(playerId)
			local current = owner and Pokemon.getEntry(owner)
			if current and current.data.uid == uid and current.data.megaBase then
				Pokemon.megaRevert(owner, current)
			end
		end, POKEMON.megaDuration)
	end
	return true
end

-- volta da forma Mega para o Pokémon normal, com a criatura fora
function Pokemon.megaRevert(player, entry)
	local data = entry.data
	if not data.megaBase then
		return false
	end
	data.species = data.megaBase
	data.megaBase = nil
	respawn(player, entry)
	local summon = Creature(entry.cid)
	if summon then
		summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	end
	Pokemon.message(player, string.format("%s voltou à forma normal.", Pokemon.displayName(data)))
	Pokemon.sendParty(player)
	return true
end

local function levelEvolution(data)
	local species = Pokemon.getSpecies(data.species)
	for _, evolution in ipairs(species.evolutions or {}) do
		if evolution.level and data.level >= evolution.level and Pokemon.getSpecies(evolution.to) then
			return evolution.to
		end
	end
	return nil
end

-- soma experiencia; sobe de nivel, aprende golpes e evolui. Grava na esfera (ball) ou na entrada.
function Pokemon.addExperience(player, data, amount, entry, ball)
	if data.level >= POKEMON.maxLevel or amount <= 0 then
		return
	end
	data.exp = data.exp + math.floor(amount)
	local oldLevel = data.level
	local oldMoves = Pokemon.getMoves(data)
	while data.level < POKEMON.maxLevel and data.exp >= Pokemon.expForLevel(data.level + 1) do
		data.level = data.level + 1
	end
	if data.level >= POKEMON.maxLevel then
		data.exp = Pokemon.expForLevel(POKEMON.maxLevel)
	end

	if data.level > oldLevel then
		local name = Pokemon.displayName(data)
		Pokemon.message(player, string.format("%s subiu para o nível %d!", name, data.level), "success")
		local known = {}
		for _, id in ipairs(oldMoves) do
			known[id] = true
		end
		for _, id in ipairs(Pokemon.getMoves(data)) do
			if not known[id] then
				Pokemon.message(player, string.format("%s aprendeu %s!", name, POKEMON_MOVES[id].name), "success")
			end
		end
		local summon = entry and Creature(entry.cid)
		if summon then
			summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
			applyStats(summon, entry)
		end
		-- nada evolui sozinho: ao chegar no nível da evolução só avisa; quem evolui é o botão Evoluir do Poke Inventário
		-- (Pokemon.evolveActive)
		local evolution = levelEvolution(data)
		if evolution and not levelEvolution({ species = data.species, level = oldLevel }) then
			Pokemon.message(player, string.format("%s já pode evoluir para %s! Use o botão Evoluir do Poke Inventário.",
				name, Pokemon.speciesName(evolution)), "success")
		end
	end

	if entry then
		Pokemon.save(player, entry)
	elseif ball then
		Pokemon.write(ball, data)
	end
	Pokemon.sendParty(player)
end

function Pokemon.addEvs(data, yield)
	local total = 0
	for _, stat in ipairs(POKEMON_STATS) do
		total = total + data.ev[stat]
	end
	local changed = false
	for stat, amount in pairs(yield or {}) do
		local room = math.min(POKEMON.maxEv - data.ev[stat], POKEMON.maxEvTotal - total)
		local add = math.min(amount, room)
		if add > 0 then
			data.ev[stat] = data.ev[stat] + add
			total = total + add
			changed = true
		end
	end
	return changed
end

-- ---------------------------------------------------------------- captura

-- chance de captura no estilo classico: vida baixa e esfera melhor ajudam.
-- hpRatio: vida atual / maxima (0 = corpo do monstro derrotado)
local function catchValue(hpRatio, species, ball)
	return (3 - 2 * hpRatio) / 3 * species.catchRate * ball.bonus
end

-- devolve (capturou, balancos)
function Pokemon.rollCapture(hpRatio, species, ball)
	local a = catchValue(hpRatio, species, ball)
	if ball.guaranteed or a >= 255 then
		return true, 3
	end
	local b = 65536 / (255 / math.max(a, 0.1)) ^ 0.25
	for shake = 1, 3 do
		if math.random(0, 65535) >= b then
			return false, shake - 1
		end
	end
	return true, 3
end

function Pokemon.captureChance(hpRatio, species, ball)
	if species and species.boss then
		return 0
	end
	local a = catchValue(hpRatio, species, ball)
	if ball.guaranteed or a >= 255 then
		return 100
	end
	return ((65536 / (255 / math.max(a, 0.1)) ^ 0.25) / 65536) ^ 3 * 100
end

-- melhor chance entre as esferas comuns (para a descricao ao olhar)
function Pokemon.bestChance(hpRatio, species)
	local best
	for _, ball in pairs(POKEMON.balls) do
		if not ball.guaranteed then
			local chance = Pokemon.captureChance(hpRatio, species, ball)
			if not best or chance > best.chance then
				best = { chance = chance, name = ball.name }
			end
		end
	end
	return best
end

-- o corpo do monstro derrotado guarda a especie por POKEMON.corpseTime segundos (ou ate ser capturado)
function Pokemon.corpseSpecies(item)
	local name = item and item:isItem() and item:getCustomAttribute(PREFIX .. "corpse")
	local died = name and tonumber(item:getCustomAttribute(PREFIX .. "died")) or 0
	if not name or os.time() - died > POKEMON.corpseTime then
		return nil
	end
	return Pokemon.getSpecies(name) and name or nil
end

-- alvo escolhido no client ("Usar com" em item do Domador): chega pelo opcode logo antes do "usar"
Pokemon.pendingTarget = Pokemon.pendingTarget or {}

function Pokemon.setPendingTarget(player, info)
	info.time = os.mtime()
	Pokemon.pendingTarget[player:getId()] = info
end

function Pokemon.takePendingTarget(player)
	local info = Pokemon.pendingTarget[player:getId()]
	Pokemon.pendingTarget[player:getId()] = nil
	if not info or os.mtime() - info.time > 3000 then
		return nil
	end
	if info.creature > 0 then
		return Creature(info.creature)
	end
	if info.x == 0xFFFF then
		-- item no inventario: y = slot, ou 64 + id do container aberto (z = posicao nele)
		if info.y >= 0x40 then
			local container = player:getContainerById(info.y - 0x40)
			return container and container:getItem(info.z)
		end
		return player:getSlotItem(info.y)
	end
	local tile = Tile(Position(info.x, info.y, info.z))
	if not tile then
		return nil
	end
	local thing = tile:getThing(info.stack)
	if thing and thing:isItem() and thing:getType():getClientId() == info.clientId then
		return thing
	end
	for _, item in ipairs(tile:getItems() or {}) do
		if item:getType():getClientId() == info.clientId then
			return item
		end
	end
	return tile:getTopCreature() or tile:getTopDownItem()
end

-- alvo automatico ao "Usar" a esfera sem escolher: o monstro que o jogador esta atacando, senao o
-- corpo capturavel mais perto (que o jogador possa pegar)
function Pokemon.findCaptureTarget(player)
	local attacked = player:getTarget()
	if attacked and attacked:isMonster() and not attacked:getMaster() and Pokemon.getSpecies(attacked:getName()) then
		return attacked
	end
	local pos = player:getPosition()
	local best, bestDistance
	local r = POKEMON.captureRange
	for dx = -r, r do
		for dy = -r, r do
			local tile = Tile(Position(pos.x + dx, pos.y + dy, pos.z))
			local items = tile and tile:getItems() or {}
			for _, item in ipairs(items) do
				if Pokemon.corpseSpecies(item) then
					local owner = item:isContainer() and item:getCorpseOwner() or 0
					local distance = math.max(math.abs(dx), math.abs(dy))
					if (owner == 0 or owner == player:getId() or not Player(owner)) and (not best or distance < bestDistance)
							and pos:isSightClear(item:getPosition()) then
						best, bestDistance = item, distance
					end
				end
			end
		end
	end
	return best
end

-- alvo: monstro selvagem vivo (enfraquecido) ou o corpo de um monstro derrotado
function Pokemon.throwBall(player, item, target)
	local ball = POKEMON.balls[item:getId()]
	local corpse = target and Pokemon.corpseSpecies(target) and target
	local speciesName, hpRatio, wildLevel
	if corpse then
		local owner = corpse:isContainer() and corpse:getCorpseOwner() or 0
		if owner ~= 0 and owner ~= player:getId() and Player(owner) then
			Pokemon.message(player, "Só quem derrotou a criatura pode capturá-la agora.", "warning")
			return false
		end
		speciesName, hpRatio = Pokemon.corpseSpecies(corpse), 0
		wildLevel = tonumber(corpse:getCustomAttribute(PREFIX .. "level"))
	else
		if not target or not target:isCreature() or not target:isMonster() then
			Pokemon.message(player, "Use a esfera em uma criatura selvagem ou no corpo dela.", "warning")
			return false
		end
		if target:getMaster() then
			Pokemon.message(player, "Essa criatura já tem dono.", "warning")
			return false
		end
		if not Pokemon.getSpecies(target:getName()) then
			Pokemon.message(player, "Essa criatura não pode ser capturada.", "warning")
			return false
		end
		if Pokemon.capturing[target:getId()] then
			return false
		end
		speciesName = target:getName():lower()
		hpRatio = target:getHealth() / math.max(1, target:getMaxHealth())
		local wild = Pokemon.wildInfo(target)
		wildLevel = wild and wild.level
	end
	local species = Pokemon.getSpecies(speciesName)
	-- boss (os lendários e míticos, boss = true na espécie): não pode ser capturado; a esfera não é gasta
	if species and species.boss then
		Pokemon.message(player, string.format("%s é um boss e não pode ser capturado.", Pokemon.speciesName(speciesName)), "warning")
		return false
	end
	local from, to = player:getPosition(), target:getPosition()
	if from.z ~= to.z or from:getDistance(to) > POKEMON.captureRange or not from:isSightClear(to) then
		Pokemon.message(player, "A criatura está longe demais.", "warning")
		return false
	end

	local captured, shakes = Pokemon.rollCapture(hpRatio, species, ball)
	local playerId = player:getId()
	local monsterId, health
	item:remove(1)
	from:sendDistanceEffect(to, ball.effect)
	to:sendMagicEffect(CONST_ME_POFF)
	if corpse then
		-- o corpo fica (com o loot); so deixa de ser capturavel
		if captured then
			corpse:removeCustomAttribute(PREFIX .. "corpse")
		end
	else
		monsterId, health = target:getId(), target:getHealth()
		Pokemon.capturing[monsterId] = true
		Pokemon.wildCache[monsterId] = nil
		target:remove()
	end

	local function finish()
		if monsterId then
			Pokemon.capturing[monsterId] = nil
		end
		local p = Player(playerId)
		if captured then
			-- o nível com que o selvagem nasceu (Pokemon.wildInfo); sem ele, sorteado no wildLevel
			local level = wildLevel or math.random(species.wildLevel[1], species.wildLevel[2])
			local data = Pokemon.newCreature(speciesName, level, ball.id, p and p:getName() or "")
			-- equipe cheia (6): a esfera vai direto para o PC (lib/pokemon_pc.lua)
			local filled = p and Pokemon.giveBall and Pokemon.giveBall(p, ball.filled, data) or nil
			if not filled then
				filled = Game.createItem(ball.filled, 1, p and p:getPosition() or to)
				if filled then
					Pokemon.write(filled, data)
				end
			end
			to:sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_MAGIC_GREEN)
			if p then
				-- aviso no canto da tela (data/scripts/lib/toast.lua), não mais no meio
				p:sendToast(data.shiny and "Captura brilhante!" or "Pokémon capturado!",
					string.format("%s%s, nível %d, com a %s.", Pokemon.speciesName(speciesName),
						data.shiny and " brilhante" or "", level, ball.name),
					"capture", data.shiny and "#d97bff" or "#ff3c48")
				Pokemon.sendParty(p)
				-- missões "capturar" do Battle Pass (creaturescripts/battlepass.lua)
				if BattlePass then
					BattlePass.addProgress(p, "capture", 1)
				end
				-- tasks "capturar" da Clãs (lib/pokemon_clan_tasks.lua)
				if ClanTasks then
					ClanTasks.addCapture(p, Pokemon.getSpecies(speciesName).types)
				end
			end
		else
			if monsterId then
				local monster = Game.createMonster(speciesName, to, true, true)
				if monster then
					-- volta com o mesmo nível (a vida máxima dele) e a vida que tinha
					if wildLevel then
						Pokemon.applyWildLevel(monster, wildLevel)
					end
					monster:addHealth(health - monster:getHealth())
				end
			end
			to:sendMagicEffect(CONST_ME_POFF)
			if p then
				local hints = { "Escapou na hora!", "Quase!", "Por pouco!" }
				p:sendToast("Escapou!", string.format("%s escapou da esfera. %s%s", Pokemon.speciesName(speciesName),
					hints[shakes + 1] or "", corpse and " Tente de novo." or ""), "warning")
			end
		end
	end

	-- a esfera balanca uma vez por segundo antes do resultado
	for i = 1, shakes do
		addEvent(function() to:sendMagicEffect(CONST_ME_SOUND_YELLOW) end, i * 900)
	end
	addEvent(finish, shakes * 900 + 700)
	return true
end

-- ---------------------------------------------------------------- golpes

-- condições de status da criatura que está fora, mostradas embaixo da barra de golpes (game_pokemon):
-- {"action":"conditions","list":[{id,ms}]} (ms -1 = sem fim). Lê o que a criatura tem de fato (golpe do Domador, ataque
-- de selvagem do XML, campo de fogo...) com condition:getRemainingTime() (C++: a de dano conta pelos danos que faltam).
-- Chamado no ciclo de combate; só manda quando muda o conjunto ou quando uma é renovada. Tipos em STATUS_CONDITIONS
function Pokemon.syncConditions(player, entry, summon)
	local now, list = os.mtime(), {}
	local sent = entry.sentStatus or {}
	local changed = false
	local current = {}
	for _, id in ipairs({ "burn", "poison", "slow" }) do
		local condition = summon and summon:getCondition(STATUS_CONDITIONS[id])
		if condition then
			local ms = condition.getRemainingTime and condition:getRemainingTime() or -1
			if ms ~= 0 then
				local finish = ms < 0 and -1 or now + ms
				current[id] = finish
				list[#list + 1] = { id = id, ms = ms }
				local before = sent[id]
				if not before or (finish < 0) ~= (before < 0) or (finish > 0 and math.abs(finish - before) > 1500) then
					changed = true
				end
			end
		end
	end
	-- em combate: o mesmo tempo do treinador (Pokemon.markInFight), que não desloga enquanto durar
	local fight = player:getCondition(CONDITION_INFIGHT)
	local fightMs = fight and fight.getRemainingTime and fight:getRemainingTime() or 0
	if fightMs ~= 0 then
		local finish = fightMs < 0 and -1 or now + fightMs
		current.combat = finish
		list[#list + 1] = { id = "combat", ms = fightMs }
		local before = sent.combat
		if not before or (finish < 0) ~= (before < 0) or (finish > 0 and math.abs(finish - before) > 1500) then
			changed = true
		end
	end
	for id in pairs(sent) do
		if not current[id] then
			changed = true
		end
	end
	-- passivas dos tipos (lib/pokemon_clans.lua): ícone fixo, recarga com contagem e acúmulos
	local clanList, clanKey = {}, ""
	if Clans and Clans.statusList then
		clanList, clanKey = Clans.statusList(player, entry, summon)
	end
	if clanKey ~= (entry.sentClanStatus or "") then
		changed = true
	end
	for _, status in ipairs(clanList) do
		list[#list + 1] = status
	end
	if changed then
		entry.sentClanStatus = clanKey
		entry.sentStatus = current
		Pokemon.send(player, { action = "conditions", list = list })
	end
end

local function applyCondition(attacker, target, info, damageBase)
	if not target or not info or math.random(100) > (info.chance or 100) then
		return
	end
	-- habilidade que impede o status (Immunity, Limber, Water Veil...)
	local targetEntry = Pokemon.entryBySummon(target:getId())
	if targetEntry then
		for _, spec in ipairs(Pokemon.abilitySpecs(targetEntry.data)) do
			if spec.statusImmune and inList(spec.statusImmune, info.type) then
				return
			end
		end
	end
	local condition
	if info.type == "slow" then
		condition = Condition(CONDITION_PARALYZE)
		condition:setParameter(CONDITION_PARAM_TICKS, (info.ticks or 4) * 1000)
		condition:setFormula(-0.4, 0, -0.4, 0)
	else
		condition = Condition(info.type == "burn" and CONDITION_FIRE or CONDITION_POISON)
		condition:setParameter(CONDITION_PARAM_DELAYED, true)
		local tick = math.max(1, math.floor(damageBase * (info.power or 8) / 100))
		condition:addDamage(info.ticks or 6, 2000, -tick)
	end
	condition:setParameter(CONDITION_PARAM_OWNER, attacker:getId())
	target:addCondition(condition)
end
-- para as passivas da Clãs (lib/pokemon_clans.lua)
Pokemon.applyStatus = applyCondition

-- alvo valido para golpe em area: monstro selvagem, ou o proprio alvo escolhido
local function isAreaTarget(summon, player, creature, mainTarget)
	if creature == summon or creature == player then
		return false
	end
	if mainTarget and creature == mainTarget then
		return true
	end
	if creature:isMonster() and not creature:getMaster() then
		return not Tile(creature:getPosition()):hasFlag(TILESTATE_PROTECTIONZONE)
	end
	return false
end

-- alvo dos golpes: o que a criatura ataca, senao o alvo do jogador (nunca uma criatura do proprio jogador)
local function moveTarget(player, summon)
	local target = summon:getTarget() or player:getTarget()
	if target and (target:getId() == summon:getId() or Pokemon.bySummon[target:getId()] == player:getId()) then
		return nil
	end
	return target
end

-- auto: golpe disparado pelo modo automatico (sem mensagens; so usa quando faz sentido)
-- ---------------------------------------------------------------- forma dos golpes
-- move.shape (pokemon_moves.lua): single (só o alvo), beam (raio em linha, length), wave (cone, length/spread),
-- circle (em volta, area), burst (projétil que explode no alvo, radius), rain (chuva em volta do alvo, radius).
-- Golpes sem shape: area = circle, senão single.

local DIRECTION_STEP = {
	[DIRECTION_NORTH] = { 0, -1 }, [DIRECTION_EAST] = { 1, 0 }, [DIRECTION_SOUTH] = { 0, 1 }, [DIRECTION_WEST] = { -1, 0 },
	[DIRECTION_NORTHEAST] = { 1, -1 }, [DIRECTION_SOUTHEAST] = { 1, 1 }, [DIRECTION_SOUTHWEST] = { -1, 1 },
	[DIRECTION_NORTHWEST] = { -1, -1 },
}

-- direção (8 lados) para o alvo; sem alvo, para onde a criatura está virada
local function aimStep(summon, target)
	local pos = summon:getPosition()
	if target then
		local tp = target:getPosition()
		local dx, dy = tp.x - pos.x, tp.y - pos.y
		local sx = dx > 0 and 1 or (dx < 0 and -1 or 0)
		local sy = dy > 0 and 1 or (dy < 0 and -1 or 0)
		if math.abs(dx) > math.abs(dy) * 2 then
			sy = 0
		elseif math.abs(dy) > math.abs(dx) * 2 then
			sx = 0
		end
		if sx ~= 0 or sy ~= 0 then
			return sx, sy
		end
	end
	local step = DIRECTION_STEP[summon:getDirection()] or { 0, 1 }
	return step[1], step[2]
end

local function moveShape(move)
	return move.shape or (move.area and "circle") or "single"
end

-- quadros atingidos pela forma (o da própria criatura nunca entra)
local function shapeTiles(move, summon, target)
	local pos = summon:getPosition()
	local shape = moveShape(move)
	local tiles = {}
	local function add(x, y)
		if x ~= pos.x or y ~= pos.y then
			tiles[#tiles + 1] = Position(x, y, pos.z)
		end
	end
	if shape == "circle" then
		local r = move.area or 1
		for dx = -r, r do
			for dy = -r, r do
				if dx * dx + dy * dy <= r * r + r then
					add(pos.x + dx, pos.y + dy)
				end
			end
		end
	elseif shape == "beam" or shape == "wave" then
		local sx, sy = aimStep(summon, target)
		local px, py = -sy, sx
		for i = 1, move.length or 4 do
			local width = shape == "wave" and math.min(move.spread or 2, math.floor((i + 1) / 2)) or 0
			for k = -width, width do
				add(pos.x + sx * i + px * k, pos.y + sy * i + py * k)
			end
		end
	elseif (shape == "burst" or shape == "rain") and target then
		local c = target:getPosition()
		local r = move.radius or 1
		for dx = -r, r do
			for dy = -r, r do
				if dx * dx + dy * dy <= r * r + r and (shape == "burst" or (dx == 0 and dy == 0) or math.random(100) <= 55) then
					tiles[#tiles + 1] = Position(c.x + dx, c.y + dy, c.z)
				end
			end
		end
	end
	return tiles
end

-- executa o dano do golpe pela forma dele (golpe da barra e passiva). Devolve ok e o motivo quando não deu.
local function executeMove(summon, player, entry, move, target, maxDamage, minDamage, damageBase, auto)
	local pos = summon:getPosition()
	local typeInfo = POKEMON_TYPES[move.type] or POKEMON_TYPES.normal
	local shape = moveShape(move)
	if shape == "single" or shape == "burst" or shape == "rain" then
		if not target then
			return false, "Escolha um alvo para o golpe."
		end
		local tp = target:getPosition()
		local range = shape == "single" and (move.range or 1) or (move.range or 5)
		if tp.z ~= pos.z or pos:getDistance(tp) > range or not pos:isSightClear(tp) then
			return false, string.format("O alvo está longe demais para %s.", move.name)
		end
		if Tile(tp):hasFlag(TILESTATE_PROTECTIONZONE) then
			return false, "O alvo está em zona de proteção."
		end
	end

	local victims = {}
	if shape == "single" then
		victims[1] = target
		if move.shoot then
			pos:sendDistanceEffect(target:getPosition(), move.shoot)
		end
	else
		local tiles = shapeTiles(move, summon, target)
		local seen = {}
		for _, tilePos in ipairs(tiles) do
			local tile = Tile(tilePos)
			if tile and pos:isSightClear(tilePos) then
				for _, creature in ipairs(tile:getCreatures() or {}) do
					if not seen[creature:getId()] and isAreaTarget(summon, player, creature, target) then
						seen[creature:getId()] = true
						victims[#victims + 1] = creature
					end
				end
			end
		end
		-- no automático, golpe que mira um alvo (explosão/chuva) sem ninguém na área não sai; os em volta ou à frente da
		-- criatura (círculo, raio, onda) saem livremente, mesmo sem inimigo perto
		if auto and #victims == 0 and (shape == "burst" or shape == "rain") then
			return false
		end
		if shape == "burst" and move.shoot then
			pos:sendDistanceEffect(target:getPosition(), move.shoot)
		end
		for _, tilePos in ipairs(tiles) do
			local tile = Tile(tilePos)
			if tile and tile:getGround() and not tile:hasProperty(CONST_PROP_BLOCKPROJECTILE) then
				if shape == "rain" and move.shoot then
					Position(tilePos.x - 3, tilePos.y - 4, tilePos.z):sendDistanceEffect(tilePos, move.shoot)
				end
				tilePos:sendMagicEffect(move.effect or CONST_ME_HITAREA)
			end
		end
	end

	local condition = move.condition
	if condition then
		local specs = Pokemon.abilitySpecs(entry.data)
		if specAny(specs, "sheerForce") then
			condition = nil
		else
			local chanceMult = specProduct(specs, "conditionChance")
			if chanceMult ~= 1 then
				local copy = {}
				for k, v in pairs(condition) do
					copy[k] = v
				end
				copy.chance = math.min(100, (condition.chance or 100) * chanceMult)
				condition = copy
			end
		end
	end
	entry.pendingDrain = move.drain
	for _, creature in ipairs(victims) do
		doTargetCombat(summon, creature, typeInfo.combat, -maxDamage, -minDamage,
			shape == "single" and (move.effect or CONST_ME_NONE) or CONST_ME_NONE, ORIGIN_SPELL)
		applyCondition(summon, creature, condition, damageBase)
	end
	entry.pendingDrain = nil
	return true
end

-- ---------------------------------------------------------------- clones (Double Team e Team)
-- move.clones (lib/pokemon_species_clones.lua): cópias da criatura que está fora aparecem do lado dela por
-- move.cloneDuration ms. Têm a mesma aparência, seguem o treinador como summons dele e, enquanto estão em campo, soltam
-- junto cada golpe de dano que ela usa (da posição delas, no mesmo alvo), com POKEMON.cloneDamage do dano. Têm
-- POKEMON.cloneHealth da vida máxima dela, não deixam corpo nem dão experiência e somem ao acabar o tempo, ao morrer ou
-- quando ela volta para a esfera ou desmaia. Usar o golpe de novo troca as cópias que estiverem em campo.

Pokemon.clones = Pokemon.clones or {} -- [playerId] = { ids = { cloneId, ... }, uid = esfera, untilTime = ms }
Pokemon.cloneOwner = Pokemon.cloneOwner or {} -- [cloneId] = playerId

-- entrada da criatura original de um clone (nil se não for clone)
function Pokemon.cloneEntry(creatureId)
	local playerId = Pokemon.cloneOwner[creatureId]
	return playerId and Pokemon.active[playerId]
end

function Pokemon.isClone(creatureId)
	return Pokemon.cloneOwner[creatureId] ~= nil
end

function Pokemon.removeClones(playerId)
	local group = Pokemon.clones[playerId]
	if not group then
		return
	end
	Pokemon.clones[playerId] = nil
	for _, id in ipairs(group.ids) do
		Pokemon.cloneOwner[id] = nil
		local clone = Creature(id)
		if clone then
			clone:getPosition():sendMagicEffect(CONST_ME_POFF)
			clone:remove()
		end
	end
end

-- o clone morreu: sai da lista (o corpo é removido em Pokemon.onDeath)
local function forgetClone(cloneId)
	local playerId = Pokemon.cloneOwner[cloneId]
	Pokemon.cloneOwner[cloneId] = nil
	local group = playerId and Pokemon.clones[playerId]
	if group then
		for i = #group.ids, 1, -1 do
			if group.ids[i] == cloneId then
				table.remove(group.ids, i)
			end
		end
		if #group.ids == 0 then
			Pokemon.clones[playerId] = nil
		end
	end
end

local function spawnClones(player, summon, entry, move)
	local playerId = player:getId()
	Pokemon.removeClones(playerId)
	local data = entry.data
	local name = Pokemon.ascii(Pokemon.displayName(data))
	local outfit = summon:getOutfit()
	local center = summon:getPosition()
	local maxHealth = math.max(1, math.floor(summon:getMaxHealth() * POKEMON.cloneHealth))
	local speed = entry.speed or summon:getSpeed()
	local group = { ids = {}, uid = data.uid, untilTime = os.mtime() + (move.cloneDuration or 15000) }
	for _ = 1, move.clones do
		local pos = freeTileNear(center)
		local clone = Game.createMonster(data.species, pos or center, pos == nil, false)
		if clone then
			clone:setMaster(player)
			clone:setDropLoot(false)
			clone:rename(name, string.format("%s de %s", name, player:getName()))
			clone:setOutfit(outfit)
			clone:setMaxHealth(maxHealth)
			clone:addHealth(maxHealth - clone:getHealth())
			clone:changeSpeed(speed - clone:getSpeed())
			clone:registerEvent("PokemonHealth")
			clone:registerEvent("PokemonDeath")
			if CreatureForms and (data.form or 0) > 0 then
				CreatureForms.set(clone, CreatureForms.decode(data.form))
			end
			if OutfitShaders and data.shader ~= "" then
				OutfitShaders.restore(clone, data.shader)
			end
			local target = summon:getTarget()
			if target then
				clone:selectTarget(target)
			end
			center:sendDistanceEffect(clone:getPosition(), CONST_ANI_SMALLHOLY)
			clone:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
			group.ids[#group.ids + 1] = clone:getId()
			Pokemon.cloneOwner[clone:getId()] = playerId
		end
	end
	if #group.ids == 0 then
		return false, "Não há espaço para os clones aqui."
	end
	Pokemon.clones[playerId] = group
	return true
end

-- os clones soltam o golpe de dano que a criatura acabou de usar (auto: sem alvo ou longe, falham em silêncio)
local function castClones(player, entry, move, target, maxDamage, minDamage, damageBase)
	local group = Pokemon.clones[player:getId()]
	if not group then
		return
	end
	for _, id in ipairs(group.ids) do
		local clone = Creature(id)
		if clone then
			executeMove(clone, player, entry, move, target, maxDamage, minDamage, damageBase, true)
		end
	end
end

-- ciclo de combate: tempo dos clones, alvo igual ao da criatura e, longe demais, voltam para o lado dela
local function clonesThink()
	local now = os.mtime()
	for playerId, group in pairs(Pokemon.clones) do
		local entry = Pokemon.active[playerId]
		local summon = entry and Creature(entry.cid)
		if not summon or entry.data.uid ~= group.uid or now >= group.untilTime then
			Pokemon.removeClones(playerId)
		else
			local target = summon:getTarget()
			local summonPos = summon:getPosition()
			for i = #group.ids, 1, -1 do
				local clone = Creature(group.ids[i])
				if not clone then
					Pokemon.cloneOwner[group.ids[i]] = nil
					table.remove(group.ids, i)
				else
					local pos = clone:getPosition()
					if pos.z ~= summonPos.z or pos:getDistance(summonPos) > 7 then
						clone:teleportTo(summonPos, true)
						clone:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
					end
					if target then
						local current = clone:getTarget()
						if not current or current:getId() ~= target:getId() then
							if not clone:selectTarget(target) then
								clone:setTarget(target)
							end
						end
						local following = clone:getFollowCreature()
						if not following or following:getId() ~= target:getId() then
							clone:setFollowCreature(target)
						end
					end
				end
			end
			if #group.ids == 0 then
				Pokemon.clones[playerId] = nil
			end
		end
	end
end

function Pokemon.useMove(player, slot, auto)
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	local function fail(text, cancel)
		if not auto and text then
			if cancel then
				player:sendCancelMessage(text)
			else
				Pokemon.message(player, text, "warning")
			end
		end
		return false
	end
	if not summon then
		return fail("Você não tem uma criatura fora da esfera.")
	end
	local data = entry.data
	local moveId = Pokemon.getMoves(data)[slot]
	local move = moveId and POKEMON_MOVES[moveId]
	if not move then
		return fail(string.format("%s não conhece um golpe %d.", Pokemon.displayName(data), slot))
	end

	local now = os.mtime()
	if now - entry.lastMove < POKEMON.moveGlobalCooldown then
		return false
	end
	local ready = entry.cooldowns[moveId] or 0
	if ready > now then
		return fail(string.format("%s fica pronto em %d s.", move.name, math.ceil((ready - now) / 1000)), true)
	end
	local mpCost = Pokemon.moveMpCost(data, move)
	if (entry.mp or 0) < mpCost then
		return fail(string.format("MP insuficiente para %s (%d/%d).", move.name, math.floor(entry.mp or 0), mpCost), true)
	end
	if move.mega then
		if auto then
			return false
		end
		local ok, reason = Pokemon.megaEvolve(player, entry, move.mega)
		if not ok then
			return fail(reason, true)
		end
		entry.lastMove = now
		entry.cooldowns[moveId] = now + move.cooldown
		Pokemon.send(player, { action = "cooldown", slot = slot, move = moveId, ms = move.cooldown })
		return true
	end

	local pos = summon:getPosition()
	if not move.heal and not move.buff and Tile(pos):hasFlag(TILESTATE_PROTECTIONZONE) then
		return fail(string.format("%s está em zona de proteção.", Pokemon.displayName(data)), true)
	end
	local typeInfo = POKEMON_TYPES[move.type] or POKEMON_TYPES.normal
	local damageBase = Pokemon.damageBase(data.species)
	local target = moveTarget(player, summon)

	if move.heal then
		if auto and summon:getHealth() > summon:getMaxHealth() * POKEMON.autoHealBelow / 100 then
			return false
		end
		summon:addHealth(math.floor(summon:getMaxHealth() * move.heal / 100))
		pos:sendMagicEffect(move.effect or CONST_ME_MAGIC_GREEN)
	elseif move.buff then
		local active = entry.buffs[move.buff.stat]
		if auto and active and active.untilTime > now then
			return false
		end
		local buffMult = specProduct(Pokemon.abilitySpecs(data), "buffMult")
		entry.buffs[move.buff.stat] = { value = 1 + (move.buff.value - 1) * buffMult, untilTime = now + move.buff.duration }
		pos:sendMagicEffect(move.effect or CONST_ME_MAGIC_BLUE)
	elseif move.clones then
		-- no automático só em combate e com os clones anteriores já fora de campo
		if auto and (not target or Pokemon.clones[player:getId()]) then
			return false
		end
		local ok, reason = spawnClones(player, summon, entry, move)
		if not ok then
			return fail(reason, true)
		end
		pos:sendMagicEffect(move.effect or CONST_ME_TELEPORT)
	else
		local stab = Pokemon.isStab(data.species, move.type) and 1.5 or 1
		entry.pendingMoveType = move.type
		entry.pendingMove = move
		entry.pendingMoveId = moveId
		entry.effectivenessShown = false
		local maxDamage = math.max(1, math.floor(damageBase * move.power / 100 * stab))
		local minDamage = math.max(1, math.floor(maxDamage * 0.85))

		local ok, reason = executeMove(summon, player, entry, move, target, maxDamage, minDamage, damageBase, auto)
		if not ok then
			entry.pendingMoveType = nil
			entry.pendingMove = nil
			return fail(reason, true)
		end
		castClones(player, entry, move, target, maxDamage, minDamage, damageBase)
	end

	entry.pendingMoveType = nil
	entry.pendingMove = nil
	Pokemon.moveText(summon, move)
	entry.lastMove = now
	local specs = Pokemon.abilitySpecs(data)
	local cooldown = move.cooldown * POKEMON.moveCooldownMult * specProduct(specs, "cooldownMult")
	if move.heal or move.buff then
		cooldown = cooldown * specProduct(specs, "supportCooldown")
	end
	cooldown = math.floor(cooldown)
	entry.cooldowns[moveId] = now + cooldown
	Pokemon.send(player, { action = "cooldown", slot = slot, move = moveId, ms = cooldown })
	if mpCost > 0 then
		entry.mp = math.max(0, (entry.mp or 0) - mpCost)
		Pokemon.sendMp(player, entry)
	end
	return true
end

-- nome do golpe subindo em cima da criatura, na cor do tipo, para quem estiver vendo (client: game_pokemon, texto
-- flutuante; dá para desligar nas opções). Antes era uma fala em maiúsculas que empilhava
function Pokemon.moveText(summon, move)
	local info = POKEMON_TYPES[move.type] or POKEMON_TYPES.normal
	local message = { action = "movetext", cid = summon:getId(), name = move.name, color = info and info.color or "#ffffff" }
	for _, spectator in ipairs(Game.getSpectators(summon:getPosition(), false, true, 9, 9, 7, 7)) do
		Pokemon.send(spectator, message)
	end
end

-- MP da criatura que está fora para o client (barra do Poke Inventário, golpes sem MP na barra e a barra de MP embaixo
-- da vida da criatura, pelo cid)
function Pokemon.sendMp(player, entry)
	Pokemon.send(player, { action = "mp", uid = entry.data.uid, cid = entry.cid, mp = math.floor(entry.mp or 0), maxMp = Pokemon.maxMp(entry.data) })
end

-- ---------------------------------------------------------------- combate (ciclo rapido)


-- ---------------------------------------------------------------- passivas (golpes que disparam sozinhos)
-- species.passives = { { move = id, trigger = "hit"|"attack", chance = % }, ... }: "hit" dispara quando a criatura
-- domada é atingida (em área em volta dela ou no agressor), "attack" quando ela causa dano (golpe extra no alvo).
-- Causam POKEMON.passivePower do dano normal, com STAB e efetividade; uma passiva não dispara outra (entry.inPassive).

local function castPassive(summonId, otherId, moveId)
	local summon = Creature(summonId)
	local entry = summon and Pokemon.entryBySummon(summonId)
	local player = summon and summon:getMaster()
	local move = POKEMON_MOVES[moveId]
	if not entry or not player or not move or not move.power then
		return
	end
	local pos = summon:getPosition()
	if Tile(pos):hasFlag(TILESTATE_PROTECTIONZONE) then
		return
	end
	local other = otherId and Creature(otherId)
	local data = entry.data
	local typeInfo = POKEMON_TYPES[move.type] or POKEMON_TYPES.normal
	local damageBase = Pokemon.damageBase(data.species)
	local stab = Pokemon.isStab(data.species, move.type) and 1.5 or 1
	local maxDamage = math.max(1, math.floor(damageBase * move.power / 100 * stab * POKEMON.passivePower))
	local minDamage = math.max(1, math.floor(maxDamage * 0.85))

	entry.inPassive = true
	entry.pendingMoveType = move.type
	entry.pendingMove = move
	entry.pendingMoveId = moveId
	entry.effectivenessShown = false
	local ok = executeMove(summon, player, entry, move, other, maxDamage, minDamage, damageBase, true)
	if not ok then
		entry.pendingMoveType = nil
		entry.pendingMove = nil
		entry.inPassive = false
		return
	end
	entry.pendingMoveType = nil
	entry.pendingMove = nil
	entry.inPassive = false
	Pokemon.moveText(summon, move)
end

-- sorteia as passivas do gatilho (no máximo uma por evento); o disparo vai para depois do dano atual
-- passiva de status de uma peça de set (golpe sem dano): cura ou buff na própria criatura, como se ela usasse o golpe
local function castPassiveSelf(summon, entry, move)
	local pos = summon:getPosition()
	if move.heal then
		summon:addHealth(math.floor(summon:getMaxHealth() * move.heal / 100))
	elseif move.buff then
		local buffMult = specProduct(Pokemon.abilitySpecs(entry.data), "buffMult")
		entry.buffs[move.buff.stat] = { value = 1 + (move.buff.value - 1) * buffMult, untilTime = os.mtime() + move.buff.duration }
	else
		return
	end
	pos:sendMagicEffect(move.effect or (move.heal and CONST_ME_MAGIC_GREEN or CONST_ME_MAGIC_BLUE))
	Pokemon.moveText(summon, move)
end

-- passivas das peças de set equipadas (POKEMON_EQUIP_ITEMS[item].passiveCast, lib/pokemon_sets.lua): chance e recarga de
-- cada peça; golpe de dano vai pelo castPassive, golpe de status (cura/buff) é aplicado na hora
local function triggerEquipPassives(entry, summon, trigger, other, now)
	if not POKEMON_EQUIP_ITEMS or not POKEMON_BUILD then
		return false
	end
	for _, slot in ipairs(POKEMON_BUILD.slots) do
		local itemId = entry.data["eq_" .. slot] or 0
		local piece = POKEMON_EQUIP_ITEMS[itemId]
		local cast = piece and piece.passiveCast
		local key = "eq" .. itemId
		if cast and cast.trigger == trigger and (entry.passiveReady[key] or 0) <= now and math.random(100) <= cast.chance then
			local moveId = cast.moves[math.random(#cast.moves)]
			local move = POKEMON_MOVES[moveId]
			if move then
				-- Random Beam: um tipo sorteado a cada disparo
				if move.randomType then
					local types = {}
					for typeId in pairs(POKEMON_TYPES) do
						types[#types + 1] = typeId
					end
					move.type = types[math.random(#types)]
				end
				entry.passiveReady[key] = now + (cast.cooldown or POKEMON.passiveCooldown)
				-- /passivas: aviso no console (azul) para testar
				local owner = summon:getMaster()
				if owner and owner:isPlayer() and owner:getStorageValue(POKEMON_BUILD.debugStorage) == 1 then
					owner:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, string.format("[Passiva] %s -> %s (%s, %d%%, recarga %.1fs)",
						piece.name, move.name, trigger == "attack" and "ao causar dano" or "ao receber dano", cast.chance,
						(cast.cooldown or POKEMON.passiveCooldown) / 1000))
				end
				if move.power then
					addEvent(castPassive, 100, summon:getId(), other and other:getId() or nil, moveId)
				else
					castPassiveSelf(summon, entry, move)
				end
				return true
			end
		end
	end
	return false
end

function Pokemon.triggerPassives(entry, summon, trigger, other)
	if entry.inPassive then
		return
	end
	local now = os.mtime()
	entry.passiveReady = entry.passiveReady or {}
	if triggerEquipPassives(entry, summon, trigger, other, now) then
		return
	end
	local species = Pokemon.getSpecies(entry.data.species)
	if not species or not species.passives then
		return
	end
	for _, passive in ipairs(species.passives) do
		if passive.trigger == trigger and (entry.passiveReady[passive.move] or 0) <= now
				and math.random(100) <= (passive.chance or 15) then
			entry.passiveReady[passive.move] = now + POKEMON.passiveCooldown
			addEvent(castPassive, 100, summon:getId(), other and other:getId() or nil, passive.move)
			-- o client mostra a passiva entrando em recarga
			local owner = summon:getMaster()
			if owner and owner:isPlayer() then
				Pokemon.send(owner, { action = "passivecd", move = passive.move, ms = POKEMON.passiveCooldown })
			end
			return
		end
	end
end

function Pokemon.setAuto(player, enabled)
	player:setStorageValue(POKEMON.autoStorage, enabled and 1 or 0)
end

function Pokemon.isAuto(player)
	return player:getStorageValue(POKEMON.autoStorage) == 1
end

function Pokemon.setAutoTarget(player, enabled)
	player:setStorageValue(POKEMON.autoTargetStorage, enabled and 1 or 0)
end

function Pokemon.isAutoTarget(player)
	return player:getStorageValue(POKEMON.autoTargetStorage) == 1
end

-- alvo automático: o selvagem mais perto da criatura (até POKEMON.autoTargetRange, à vista, fora de zona de proteção);
-- mantém o atual enquanto ele for válido
local function autoTarget(summon)
	local current = summon:getTarget()
	if current and current:isMonster() and not current:getMaster() and canEngage(summon, current) then
		return current
	end
	local pos = summon:getPosition()
	local range = POKEMON.autoTargetRange
	local best, bestDistance
	for _, creature in ipairs(Game.getSpectators(pos, false, false, range, range, range, range)) do
		if creature:isMonster() and not creature:getMaster() and canEngage(summon, creature) then
			local cpos = creature:getPosition()
			local distance = pos:getDistance(cpos)
			if (not bestDistance or distance < bestDistance) and pos:isSightClear(cpos) then
				best, bestDistance = creature, distance
			end
		end
	end
	return best
end

function Pokemon.setAutoMega(player, enabled)
	player:setStorageValue(POKEMON.autoMegaStorage, enabled and 1 or 0)
end

function Pokemon.isAutoMega(player)
	return player:getStorageValue(POKEMON.autoMegaStorage) == 1
end

-- Mega Evolução automática: usa o primeiro golpe de Mega Evolução que estiver pronto (Charizard: a X). Chamada ao
-- entrar em combate e ao sair da esfera (Pokemon.release)
function Pokemon.autoMega(player, entry)
	if entry.data.megaBase then
		return
	end
	local now = os.mtime()
	if now - entry.lastMove < POKEMON.moveGlobalCooldown then
		return
	end
	for slot, id in ipairs(Pokemon.getMoves(entry.data)) do
		local move = POKEMON_MOVES[id]
		if move and move.mega then
			if (entry.cooldowns[id] or 0) <= now then
				Pokemon.useMove(player, slot)
			end
			return
		end
	end
end

-- a criatura vai ate o alvo do jogador e ataca; no modo automatico, solta os golpes sozinha
function Pokemon.combatThink()
	clonesThink()
	for playerId, entry in pairs(Pokemon.active) do
		local player = Player(playerId)
		local summon = player and Creature(entry.cid)
		if summon then
			-- Pokémon selvagem não ataca o jogador que tem criatura fora: quem estiver mirando nele vai na criatura
			for _, wild in ipairs(Game.getSpectators(player:getPosition(), false, false, 9, 9, 7, 7)) do
				if Pokemon.isWildPokemon(wild) then
					local current = wild:getTarget()
					if current and current:getId() == playerId then
						wild:selectTarget(summon)
					end
				end
			end
			local target = player:getTarget()
			-- sem alvo do jogador, o alvo automático escolhe o selvagem mais perto
			if not (target and canEngage(summon, target)) and Pokemon.isAutoTarget(player) then
				target = autoTarget(summon)
			end
			local targetId = target and target:getId()
			local engage = target and targetId ~= summon:getId() and Pokemon.bySummon[targetId] ~= playerId and canEngage(summon, target)
			followMaster(player, summon, entry, engage or summon:getTarget() ~= nil)
			Pokemon.syncConditions(player, entry, summon)
			if engage then
				local current = summon:getTarget()
				if not current or current:getId() ~= targetId then
					summon:selectTarget(target)
				end
				local following = summon:getFollowCreature()
				if not summon:isHoldingPosition() and (not following or following:getId() ~= targetId) then
					summon:setFollowCreature(target)
				end
			end
			if Pokemon.isAutoMega(player) and moveTarget(player, summon) then
				Pokemon.autoMega(player, entry)
			end
			if Pokemon.isAuto(player) then
				-- em sequência, m1 -> m13 e volta ao m1: tenta a partir do golpe seguinte ao último que saiu; o que está
				-- em recarga ou não pode sair agora (cura com a vida cheia, golpe de alvo sem alvo: falham em silêncio no
				-- modo automático) é pulado
				local count = #Pokemon.getMoves(entry.data)
				local start = entry.autoNextSlot or 1
				if start > count then
					start = 1
				end
				for i = 0, count - 1 do
					local slot = (start - 1 + i) % count + 1
					if Pokemon.useMove(player, slot, true) then
						entry.autoNextSlot = slot + 1
						break
					end
				end
			end
		end
	end
end

-- ---------------------------------------------------------------- dano (onHealthChange)

local function buffValue(entry, stat)
	local buff = entry.buffs[stat]
	if buff and buff.untilTime > os.mtime() then
		return buff.value
	end
	return 1
end

-- tipo Pokémon do dano recebido: o do golpe da criatura domada; senão o tipo do agressor que bate com o dano; senão
-- o tipo padrão do dano do Tibia
local function incomingType(attacker, attackerEntry, primaryType)
	if attackerEntry and attackerEntry.pendingMoveType then
		return attackerEntry.pendingMoveType
	end
	if attacker then
		for _, t in ipairs(Pokemon.creatureTypes(attacker) or {}) do
			local info = POKEMON_TYPES[t]
			if info and info.combat == primaryType then
				return t
			end
		end
	end
	return COMBAT_DEFAULT_TYPE[primaryType]
end

local function inflictAll(source, target, list, damageBase, contact)
	for _, info in ipairs(list or {}) do
		if (not info.contact or contact) and not target:getCondition(STATUS_CONDITIONS[info.type]) then
			applyCondition(source, target, { type = info.type, chance = info.chance, power = 6, ticks = 6 }, damageBase)
		end
	end
end

local function blocked(creature, effect, primaryType, secondaryType)
	creature:getPosition():sendMagicEffect(effect)
	return 0, primaryType, 0, secondaryType
end

-- treinador em combate pelo tempo do pzLocked do config.lua, como quando ele mesmo luta: o client mostra as espadas e o
-- servidor não deixa deslogar (Player::canLogout) enquanto durar
function Pokemon.markInFight(player)
	if not player or not player:isPlayer() then
		return
	end
	local condition = Condition(CONDITION_INFIGHT)
	condition:setParameter(CONDITION_PARAM_TICKS, configManager.getNumber(configKeys.PZ_LOCKED))
	player:addCondition(condition)
end

-- o dono da criatura está com o Despertar da Floresta (status do jogador, scripts/creaturescripts/playerstatus.lua:
-- liga com um Shiny Torterra na equipe)
local function forestActive(player)
	return player and player:isPlayer() and PlayerStatus and PlayerStatus.has(player, "forest")
end

function Pokemon.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
	if primaryType == COMBAT_HEALING then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	-- dano sem elemento e sem atacante (traps das instâncias, data/scripts/lib/instances_raid.lua): fração exata da
	-- vida, sem tipo, habilidade nem defesa
	if primaryType == COMBAT_UNDEFINEDDAMAGE and not attacker then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	local mult = 1
	local physical = primaryType == COMBAT_PHYSICALDAMAGE
	local indirect = origin == ORIGIN_CONDITION
	local now = os.mtime()

	local attackerEntry = attacker and Pokemon.entryBySummon(attacker:getId())
	-- clone (Double Team/Team) bate como a criatura original, com POKEMON.cloneDamage do dano e sem disparar passivas
	local attackerClone = false
	if attacker and not attackerEntry then
		attackerEntry = Pokemon.cloneEntry(attacker:getId())
		attackerClone = attackerEntry ~= nil
		if attackerClone then
			mult = mult * POKEMON.cloneDamage
		end
	end
	local targetEntry = Pokemon.entryBySummon(creature:getId())
	-- criatura domada em batalha (batendo ou apanhando): o treinador fica em combate (ícone de espadas e não desloga)
	if attacker and attacker:getId() ~= creature:getId() then
		if attackerEntry then
			Pokemon.markInFight(attacker:getMaster())
		end
		if targetEntry then
			Pokemon.markInFight(creature:getMaster())
		end
	end
	local attackerSpecs = attackerEntry and Pokemon.abilitySpecs(attackerEntry.data) or NO_SPECS
	-- Despertar da Floresta do dono: golpes precisos (a esquiva do alvo não funciona)
	local attackerForest = attackerEntry and forestActive(attacker:getMaster())
	local targetSpecs = targetEntry and Pokemon.abilitySpecs(targetEntry.data) or NO_SPECS
	-- Mold Breaker e parecidas: as habilidades de defesa do alvo não valem
	if specAny(attackerSpecs, "ignoreAbilities") then
		targetSpecs = NO_SPECS
	end
	local move = attackerEntry and attackerEntry.pendingMove
	local moveId = attackerEntry and attackerEntry.pendingMoveId
	local contact = origin == ORIGIN_MELEE or (move ~= nil and (move.range or 1) <= 1)

	-- o treinador protegido pela criatura que está fora (Friend Guard)
	if creature:isPlayer() then
		local ownEntry = Pokemon.getEntry(creature)
		if ownEntry then
			mult = mult * specProduct(Pokemon.abilitySpecs(ownEntry.data), "ownerGuard")
		end
	end

	-- quem ataca e uma criatura domada
	local moveType = attackerEntry and attackerEntry.pendingMoveType
	local effect = 1
	local critical = false
	if attackerEntry then
		local data = attackerEntry.data
		if moveType then
			-- golpe Normal que vira outro tipo (Pixilate...) ou todos viram Normais (Normalize)
			local normalTo = specAny(attackerSpecs, "normalTo")
			if normalTo and moveType == "normal" then
				moveType = normalTo.type
				mult = mult * normalTo.mult
			end
			local normalizeAll = specAny(attackerSpecs, "normalizeAll")
			if normalizeAll then
				moveType = "normal"
				mult = mult * normalizeAll
			end
			-- efetividade do tipo do golpe contra os tipos de quem recebe (o aviso vai para o dono, uma vez por golpe)
			effect = Pokemon.effectiveness(moveType, Pokemon.creatureTypes(creature))
			if effect == 0 and specAny(attackerSpecs, "scrappy") and (moveType == "normal" or moveType == "fighting") then
				effect = 1
			end
			if effect ~= 1 and not attackerEntry.effectivenessShown then
				attackerEntry.effectivenessShown = true
				local owner = attacker:getMaster()
				for _, entry in ipairs(EFFECTIVENESS_TEXT) do
					if effect <= entry[1] then
						if owner and owner:isPlayer() and entry[2] then
							owner:sendTextMessage(MESSAGE_STATUS_SMALL, entry[2])
						end
						break
					end
				end
			end
			if effect == 0 then
				return blocked(creature, CONST_ME_POFF, primaryType, secondaryType)
			end
			if effect < 1 then
				mult = mult * specProduct(attackerSpecs, "notVeryEffective")
			end
			mult = mult * effect

			-- golpe do mesmo tipo (o 1,5× já vem no dano do golpe): Adaptability aumenta; Protean dá a todos
			if Pokemon.isStab(data.species, attackerEntry.pendingMoveType) then
				mult = mult * specProduct(attackerSpecs, "stab")
			elseif specAny(attackerSpecs, "stabAll") then
				mult = mult * 1.5
			end
			if attackerEntry.flashFire and moveType == "fire" then
				mult = mult * 1.5
			end
			for _, spec in ipairs(attackerSpecs) do
				if spec.nameBoost and nameMatches(moveId, spec.nameBoost.words) then
					mult = mult * spec.nameBoost.mult
				end
			end
			if move and move.power and move.power <= 60 then
				mult = mult * specProduct(attackerSpecs, "weak")
			end
			if contact then
				mult = mult * specProduct(attackerSpecs, "contact")
			end
			if move and move.condition then
				mult = mult * specProduct(attackerSpecs, "sheerForce")
			end
			if physical and not indirect and math.random(100) <= specSum(attackerSpecs, "missPhysical") then
				return blocked(creature, CONST_ME_POFF, primaryType, secondaryType)
			end
		end
		-- golpes de um tipo (sem types = todos), com ou sem limite de vida (Blaze, Overgrow...)
		local healthRatio = attacker:getHealth() / math.max(1, attacker:getMaxHealth())
		for _, spec in ipairs(attackerSpecs) do
			local boost = spec.typeBoost
			if boost and (not boost.types or (moveType and inList(boost.types, moveType)))
					and (not boost.lowHp or healthRatio <= boost.lowHp) then
				mult = mult * boost.mult
			end
		end

		mult = mult * (physical and attackerEntry.mult.atk or attackerEntry.mult.spatk) * buffValue(attackerEntry, "dmg")
		-- set completo com bônus no tipo do golpe (lib/pokemon_build.lua)
		if moveType and Pokemon.equipDamageMult then
			mult = mult * Pokemon.equipDamageMult(data, moveType, effect)
		end
		-- Clãs do dono: dano no clã do tipo do golpe e as passivas de ataque (lib/pokemon_clans.lua)
		if Pokemon.clanDamageMult then
			mult = mult * Pokemon.clanDamageMult(attacker, creature, moveType, effect, indirect, physical)
		end
		mult = mult * specProduct(attackerSpecs, "dmg") * specProduct(attackerSpecs, physical and "physical" or "special")
		if creature:getHealth() < creature:getMaxHealth() then
			mult = mult * specProduct(attackerSpecs, "analytic")
		end
		if healthRatio <= 0.5 then
			mult = mult * specProduct(attackerSpecs, "lowHpPenalty")
		end
		for _, spec in ipairs(attackerSpecs) do
			local boost = spec.statusBoost
			if boost and (not boost.physical or physical) and hasStatus(attacker, boost.conditions) then
				mult = mult * boost.mult
			end
			local slowed = spec.slowedBoost
			if slowed and attacker:getCondition(CONDITION_PARALYZE) then
				mult = mult * ((physical and slowed.physical or slowed.special) or 1)
			end
			local intro = spec.introDmg
			if intro and attackerEntry.releasedAt and now - attackerEntry.releasedAt < intro.seconds * 1000 then
				mult = mult * intro.mult
			end
		end
		mult = mult * abilityBuff(attackerEntry, "kill") * abilityBuff(attackerEntry, "hit") * abilityBuff(attackerEntry, "crit")
			* abilityBuff(attackerEntry, "moodyDmg")
		-- Rivalry: o sexo das duas criaturas domadas
		if specAny(attackerSpecs, "rivalry") and targetEntry then
			local mine, theirs = data.gender, targetEntry.data.gender
			if mine ~= POKEMON_GENDER.none and theirs ~= POKEMON_GENDER.none and POKEMON_GENDER_NAMES[mine] and POKEMON_GENDER_NAMES[theirs] then
				mult = mult * (mine == theirs and 1.25 or 0.75)
			end
		end
		if not indirect then
			-- golpe crítico: chance base para todos, mais a das habilidades; o alvo pode ser imune
			local chance = BASE_CRIT_CHANCE + specSum(attackerSpecs, "critChance")
				+ (Pokemon.clanCrit and Pokemon.clanCrit(attacker) or 0)
			if not specAny(targetSpecs, "critImmune") and math.random(100) <= chance then
				critical = true
				mult = mult * (specAny(attackerSpecs, "critMult") or BASE_CRIT_MULT)
				creature:getPosition():sendMagicEffect(CONST_ME_CRAPS)
			end
			for _, spec in ipairs(attackerSpecs) do
				if spec.inflict then
					inflictAll(attacker, creature, spec.inflict, Pokemon.damageBase(data.species), contact)
				end
			end
		end
	end

	-- selvagem com nível (Pokemon.wildInfo): bate e aguenta conforme o nível dele
	local attackerWild = not attackerEntry and Pokemon.wildInfo(attacker)
	if attackerWild then
		mult = mult * (physical and attackerWild.mult.atk or attackerWild.mult.spatk)
	end
	local targetWild = not targetEntry and Pokemon.wildInfo(creature)
	if targetWild then
		mult = mult / (physical and targetWild.mult.def or targetWild.mult.spdef)
	end

	-- quem recebe e uma criatura domada
	if targetEntry then
		local data = targetEntry.data
		local defBuff = specAny(attackerSpecs, "ignoreBuffs") and 1 or buffValue(targetEntry, "def")
		mult = mult / (physical and targetEntry.mult.def or targetEntry.mult.spdef) * defBuff
		-- set completo que reduz o dano recebido (lib/pokemon_build.lua)
		if Pokemon.equipGuardMult then
			mult = mult * Pokemon.equipGuardMult(targetEntry.data, physical)
		end
		local inType = incomingType(attacker, attackerEntry, primaryType)
		if attackerEntry and moveType then
			inType = moveType
		end
		-- Clãs do dono: passivas de defesa e o Encanto de quem ataca (nil = atravessou o golpe)
		if Pokemon.clanDefend then
			local clanMult = Pokemon.clanDefend(creature, attacker, physical, indirect, inType, critical)
			if not clanMult then
				return blocked(creature, CONST_ME_BLOCKHIT, primaryType, secondaryType)
			end
			mult = mult * clanMult
		end
		if attacker and attacker ~= creature then
			targetEntry.lastAttackerId = attacker:getId()
		end
		if not indirect then
			for _, spec in ipairs(targetSpecs) do
				local hitBuff = spec.hitTypeBuff
				if hitBuff and inList(hitBuff.types, inType) then
					setAbilityBuff(targetEntry, "hit", hitBuff.mult)
				end
				if critical and spec.critTakenBuff then
					setAbilityBuff(targetEntry, "crit", spec.critTakenBuff)
				end
			end
			for _, spec in ipairs(targetSpecs) do
				local absorb = spec.absorb
				if absorb and inList(absorb.types, inType) then
					creature:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
					if absorb.halfDamage then
						return math.floor(math.abs(primaryDamage) * 0.5), COMBAT_HEALING, 0, COMBAT_NONE
					end
					return math.max(1, math.floor(creature:getMaxHealth() * absorb.heal / 100)), COMBAT_HEALING, 0, COMBAT_NONE
				end
				if spec.immune and inList(spec.immune, inType) then
					if spec.flashFire and inType == "fire" then
						targetEntry.flashFire = true
					end
					return blocked(creature, CONST_ME_POFF, primaryType, secondaryType)
				end
				if spec.nameImmune and nameMatches(moveId, spec.nameImmune) then
					return blocked(creature, CONST_ME_POFF, primaryType, secondaryType)
				end
			end
		end
		if indirect then
			if specAny(targetSpecs, "noIndirect") then
				return 0, primaryType, 0, secondaryType
			end
			if specAny(targetSpecs, "poisonHeal") and creature:getCondition(CONDITION_POISON) and primaryType == COMBAT_EARTHDAMAGE then
				return math.abs(primaryDamage), COMBAT_HEALING, 0, COMBAT_NONE
			end
		else
			-- efetividade do que ela recebe: a do golpe domado; a do tipo do agressor selvagem
			local incomingEffect = attackerEntry and moveType and effect or Pokemon.effectiveness(inType, Pokemon.creatureTypes(creature))
			if specAny(targetSpecs, "wonderGuard") and incomingEffect <= 1 then
				return blocked(creature, CONST_ME_BLOCKHIT, primaryType, secondaryType)
			end
			if specAny(targetSpecs, "firstHit") and not targetEntry.firstHitUsed then
				targetEntry.firstHitUsed = true
				return blocked(creature, CONST_ME_BLOCKHIT, primaryType, secondaryType)
			end
			local evasion = specSum(targetSpecs, "evasion") + (Pokemon.clanEvasion and Pokemon.clanEvasion(creature) or 0)
			if not specAny(attackerSpecs, "ignoreEvasion") and not attackerForest and math.random(100) <= evasion then
				-- Clãs: Olho do Furacão (o próximo golpe de quem desviou é mais forte)
				if Pokemon.clanOnDodge then
					Pokemon.clanOnDodge(creature)
				end
				return blocked(creature, CONST_ME_BLOCKHIT, primaryType, secondaryType)
			end
			if incomingEffect > 1 then
				mult = mult * specProduct(targetSpecs, "superResist")
			end
		end
		for _, spec in ipairs(targetSpecs) do
			if spec.resist and inList(spec.resist.types, inType) then
				mult = mult * spec.resist.mult
			end
			if spec.nameResist and nameMatches(moveId, spec.nameResist.words) then
				mult = mult * spec.nameResist.mult
			end
			local intro = spec.introResist
			if intro and targetEntry.releasedAt and now - targetEntry.releasedAt < intro.seconds * 1000 then
				mult = mult * intro.mult
			end
		end
		mult = mult * specProduct(targetSpecs, physical and "physicalResist" or "specialResist") * specProduct(targetSpecs, "taken")
		if creature:getHealth() >= creature:getMaxHealth() then
			mult = mult * specProduct(targetSpecs, "fullHpResist")
		end
		if hasStatus(creature) then
			mult = mult * specProduct(targetSpecs, "statusDefense")
		end
		mult = mult * abilityBuff(targetEntry, "moodyDef")
	end

	if mult ~= 1 then
		-- um acerto que causava dano continua causando pelo menos 1 (defesa alta não zera golpe fraco; o retorno do
		-- Boneco de Treino, de 1, precisa chegar para disparar o que vale ao receber dano)
		local sign = primaryDamage < 0 and -1 or (primaryDamage > 0 and 1 or 0)
		primaryDamage = math.floor(primaryDamage * mult + 0.5)
		secondaryDamage = math.floor(secondaryDamage * mult + 0.5)
		if sign ~= 0 and mult > 0 and primaryDamage == 0 then
			primaryDamage = sign
		end
	end
	-- Sturdy: com a vida cheia, um golpe não derruba
	if targetEntry and not indirect and specAny(targetSpecs, "sturdy") and creature:getHealth() >= creature:getMaxHealth() then
		local health = creature:getHealth()
		if math.abs(primaryDamage) + math.abs(secondaryDamage) >= health then
			secondaryDamage = 0
			primaryDamage = (primaryDamage < 0 and -1 or 1) * math.max(0, health - 1)
			creature:getPosition():sendMagicEffect(CONST_ME_BLOCKHIT)
		end
	end
	local dealt = math.abs(primaryDamage) + math.abs(secondaryDamage)

	if attackerEntry and dealt > 0 then
		local heal = dealt * specSum(attackerSpecs, "leech") / 100
		if attackerEntry.pendingDrain then
			heal = heal + dealt * attackerEntry.pendingDrain / 100
		end
		if heal >= 1 then
			-- Liquid Ooze: quem drena perde a vida em vez de curar
			if specAny(targetSpecs, "oozeDrain") then
				attacker:addHealth(-math.floor(heal))
			else
				attacker:addHealth(math.floor(heal))
			end
		end
		if dealt >= creature:getHealth() then
			local killBuff = specProduct(attackerSpecs, "killBuff")
			if killBuff ~= 1 then
				setAbilityBuff(attackerEntry, "kill", killBuff)
			end
		end
	end
	-- passivas de ataque: ao ser atingida e ao causar dano
	if dealt > 0 then
		if targetEntry and attacker and attacker ~= creature then
			Pokemon.triggerPassives(targetEntry, creature, "hit", attacker)
		end
		if attackerEntry and not attackerClone then
			Pokemon.triggerPassives(attackerEntry, attacker, "attack", creature)
		end
	end
	-- set completo que reflete parte do dano recebido (lib/pokemon_build.lua)
	if targetEntry and attacker and attacker ~= creature and not indirect and dealt > 0 and Pokemon.equipReflect then
		local reflected = math.floor(dealt * Pokemon.equipReflect(targetEntry.data) / 100)
		if reflected > 0 then
			attacker:addHealth(-reflected)
		end
	end
	-- Clãs: status, dreno e cura de quem bateu; reflexo e Fortaleza de quem levou (lib/pokemon_clans.lua)
	if Pokemon.clanAfterHit and (attackerEntry or targetEntry) then
		Pokemon.clanAfterHit(attacker, creature, moveType, dealt, critical, indirect)
	end
	-- habilidades de contato: quem a ataca corpo a corpo leva dano ou status
	if targetEntry and attacker and attacker ~= creature and contact and not indirect and dealt > 0 then
		local reflect = math.floor(dealt * specSum(targetSpecs, "contactDamage") / 100)
		if reflect > 0 then
			attacker:addHealth(-reflect)
		end
		for _, spec in ipairs(targetSpecs) do
			if spec.contactInflict then
				inflictAll(creature, attacker, spec.contactInflict, Pokemon.damageBase(targetEntry.data.species), true)
			end
		end
	end
	return primaryDamage, primaryType, secondaryDamage, secondaryType
end

-- ---------------------------------------------------------------- morte

function Pokemon.onDeath(creature, corpse)
	local creatureId = creature:getId()
	-- clone (Double Team/Team): some sem deixar corpo
	if Pokemon.isClone(creatureId) then
		forgetClone(creatureId)
		if corpse and corpse:isItem() then
			corpse:remove()
		end
		return
	end
	local playerId = Pokemon.bySummon[creatureId]
	if playerId then
		-- criatura domada desmaiou
		local entry = Pokemon.active[playerId]
		local player = Player(playerId)
		local blast = specSum(Pokemon.abilitySpecs(entry.data), "deathBlast")
		local killer = blast > 0 and entry.lastAttackerId and Creature(entry.lastAttackerId)
		if killer and killer:getHealth() > 0 then
			killer:addHealth(-math.floor(creature:getMaxHealth() * blast / 100))
			killer:getPosition():sendMagicEffect(CONST_ME_EXPLOSIONHIT)
		end
		entry.data.hp = 0
		entry.data.recall = os.time()
		if player then
			local ball = Pokemon.findBall(player, entry.data.uid)
			if ball then
				Pokemon.write(ball, entry.data)
			end
			player:sendToast("Pokémon desmaiou", string.format("%s desmaiou!", Pokemon.displayName(entry.data)), "error")
		end
		clearEntry(playerId)
		if player then
			Pokemon.sendParty(player)
		end
		return
	end

	-- monstro selvagem: experiencia e EV para as criaturas domadas que causaram dano
	local mtype = creature:getType()
	local yieldSpecies = Pokemon.getSpecies(creature:getName())
	local wild = Pokemon.wildInfo(creature)
	Pokemon.wildCache[creatureId] = nil
	if yieldSpecies and corpse and corpse:isItem() then
		corpse:setCustomAttribute(PREFIX .. "corpse", creature:getName():lower())
		corpse:setCustomAttribute(PREFIX .. "died", os.time())
		if wild then
			corpse:setCustomAttribute(PREFIX .. "level", wild.level)
		end
		-- peças de set que caem pelo tier (lib/pokemon_build.lua)
		if Pokemon.rollSetDrop then
			Pokemon.rollSetDrop(creature, corpse, yieldSpecies)
		end
		-- Faro de Tesouro e Saque Duplo do tipo Ouro (lib/pokemon_clans.lua)
		if Clans and Clans.onWildCorpse then
			Clans.onWildCorpse(creature, corpse)
		end
	end
	local experience = (mtype and mtype:experience() or 0) * POKEMON.expRate
	-- o dano dos clones conta para a criatura original (uma vez por dono)
	local credited = {}
	for attackerId in pairs(creature:getDamageMap() or {}) do
		local ownerId = Pokemon.bySummon[attackerId] or Pokemon.cloneOwner[attackerId]
		local entry = ownerId and not credited[ownerId] and Pokemon.active[ownerId]
		local player = ownerId and Player(ownerId)
		if entry and player then
			credited[ownerId] = true
			if yieldSpecies then
				Pokemon.addEvs(entry.data, yieldSpecies.evYield)
				local summon = Creature(entry.cid)
				if summon then
					applyStats(summon, entry)
				end
			end
			if experience > 0 and entry.data.level < POKEMON.maxLevel then
				Pokemon.message(player, string.format("%s ganhou %d de experiência.", Pokemon.displayName(entry.data), math.floor(experience)), MESSAGE_STATUS_SMALL)
				Pokemon.addExperience(player, entry.data, experience, entry)
			else
				Pokemon.save(player, entry)
			end
		end
	end
end

-- ---------------------------------------------------------------- ciclo (vida, regeneracao, esfera)

-- habilidades que agem com o tempo (a cada POKEMON.thinkInterval): cura, perda de vida, status, Moody, Emergency Exit
function Pokemon.abilityThink(player, entry, summon)
	local specs = Pokemon.abilitySpecs(entry.data)
	local maxHealth = summon:getMaxHealth()
	local regen = 0
	for _, spec in ipairs(specs) do
		if spec.regen then
			regen = regen + (spec.regen < 0 and POKEMON.regenAbilityPercent or spec.regen)
		end
	end
	-- Despertar da Floresta do dono: a criatura e o treinador regeneram vida
	if forestActive(player) then
		regen = regen + POKEMON.forestHpRegenPercent
		if player:getHealth() < player:getMaxHealth() then
			player:addHealth(math.max(1, math.floor(player:getMaxHealth() * POKEMON.forestHpRegenPercent / 100)))
		end
	end
	if regen > 0 and summon:getHealth() < maxHealth then
		summon:addHealth(math.max(1, math.floor(maxHealth * regen / 100)))
	end
	-- Clãs: Fotossíntese e Mente Blindada (lib/pokemon_clans.lua)
	if Pokemon.clanThink then
		Pokemon.clanThink(player, entry, summon)
	end
	local drain = specSum(specs, "selfDrain")
	if drain > 0 and summon:getHealth() > maxHealth * drain / 100 then
		summon:addHealth(-math.max(1, math.floor(maxHealth * drain / 100)))
	end
	for _, spec in ipairs(specs) do
		for _, name in ipairs(spec.statusImmune or {}) do
			summon:removeCondition(STATUS_CONDITIONS[name])
		end
	end
	local cure = specSum(specs, "selfCure")
	if cure > 0 and hasStatus(summon) and math.random(100) <= cure then
		for _, name in ipairs(ALL_STATUS) do
			summon:removeCondition(STATUS_CONDITIONS[name])
		end
		summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
	end
	local ownerCure = specSum(specs, "ownerCure")
	if ownerCure > 0 and hasStatus(player, { "poison", "burn" }) and math.random(100) <= ownerCure then
		player:removeCondition(CONDITION_POISON)
		player:removeCondition(CONDITION_FIRE)
		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
	end
	if specAny(specs, "moody") and math.random(100) <= 15 then
		setAbilityBuff(entry, math.random(2) == 1 and "moodyDmg" or "moodyDef", 1.2)
	end
	local autoRecall = specAny(specs, "autoRecall")
	if autoRecall and summon:getHealth() < maxHealth * autoRecall then
		Pokemon.message(player, string.format("%s voltou sozinha para a esfera.", Pokemon.displayName(entry.data)))
		Pokemon.recall(player)
		return false
	end
	return true
end

function Pokemon.think()
	for playerId, entry in pairs(Pokemon.active) do
		local player = Player(playerId)
		local summon = Creature(entry.cid)
		if not player then
			clearEntry(playerId)
		elseif not summon then
			-- sumiu sem morrer (ex.: removida pelo servidor num teleporte): reaparece do lado do jogador com a vida que
			-- tinha; sem a esfera ou sem espaço, volta para a esfera
			local ball = Pokemon.findBall(player, entry.data.uid)
			local respawned = ball and entry.data.hp > 0 and spawnSummon(player, entry.data, nil, entry.data.hp)
			if respawned then
				respawned:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
			else
				entry.data.recall = os.time()
				if ball then
					Pokemon.write(ball, entry.data)
				end
				clearEntry(playerId)
			end
			Pokemon.sendParty(player)
		else
			local ball = Pokemon.findBall(player, entry.data.uid)
			if not ball then
				-- a esfera saiu do inventario (chao, troca, deposito): a criatura volta sem gravar
				clearEntry(playerId)
				summon:getPosition():sendMagicEffect(CONST_ME_POFF)
				summon:remove()
				Pokemon.message(player, string.format("A esfera de %s saiu do seu inventário e ela voltou para dentro.", Pokemon.displayName(entry.data)))
				Pokemon.sendParty(player)
			elseif Pokemon.abilityThink(player, entry, summon) then
				-- (abilityThink devolve false quando a criatura voltou para a esfera: Emergency Exit)
				entry.data.hp = summon:getHealth() / math.max(1, summon:getMaxHealth())
				ball:setCustomAttribute(PREFIX .. "hp", entry.data.hp)
				-- MP: regenera e enche na Enfermeira Joy (o NPC marca a storage; ele roda em outro ambiente Lua)
				local maxMp = Pokemon.maxMp(entry.data)
				local refill = player:getStorageValue(POKEMON.mpRefillStorage)
				if refill ~= entry.mpRefill then
					entry.mpRefill = refill
					entry.mp = maxMp
				end
				local before = math.floor(entry.mp or 0)
				local mpRegen = POKEMON.mpRegenPercent + (forestActive(player) and POKEMON.forestMpRegenPercent or 0)
				entry.mp = math.min(maxMp, (entry.mp or 0) + maxMp * mpRegen / 100 * POKEMON.thinkInterval / 1000)
				syncMpUsed(entry)
				ball:setCustomAttribute(PREFIX .. "mpUsed", entry.data.mpUsed)
				if math.floor(entry.mp) ~= before then
					Pokemon.sendMp(player, entry)
				end
				Pokemon.send(player, { action = "status", uid = entry.data.uid, health = summon:getHealth(), maxHealth = summon:getMaxHealth() })
			end
		end
	end
end

-- ---------------------------------------------------------------- itens usados na criatura

-- alvo: esfera cheia ou a criatura que esta fora; devolve data, entry (se fora), ball
function Pokemon.resolveTarget(player, target)
	if not target then
		return nil
	end
	if target:isItem() then
		local data = Pokemon.read(target)
		if not data then
			return nil
		end
		local entry = Pokemon.getEntry(player)
		if entry and entry.data.uid == data.uid then
			return entry.data, entry, target
		end
		return data, nil, target
	end
	if target:isCreature() then
		local entry = Pokemon.entryBySummon(target:getId())
		if entry and Pokemon.bySummon[target:getId()] == player:getId() then
			return entry.data, entry, Pokemon.findBall(player, entry.data.uid)
		end
	end
	return nil
end

function Pokemon.useItem(player, item, target)
	local info = POKEMON.items[item:getId()]
	local data, entry, ball = Pokemon.resolveTarget(player, target)
	if not data then
		Pokemon.message(player, string.format("Use %s em uma esfera com criatura ou na sua criatura.", info.name), "warning")
		return false
	end
	local name = Pokemon.displayName(data)
	local summon = entry and Creature(entry.cid)
	local effectPos = summon and summon:getPosition() or player:getPosition()

	if info.kind == "heal" then
		if data.hp <= 0 then
			Pokemon.message(player, string.format("%s está desmaiada; cure com um Revive.", name), "warning")
			return false
		end
		if summon then
			if summon:getHealth() >= summon:getMaxHealth() then
				Pokemon.message(player, string.format("%s já está com a vida cheia.", name), "warning")
				return false
			end
			summon:addHealth(math.floor(summon:getMaxHealth() * info.percent / 100))
		else
			if data.hp >= 1 then
				Pokemon.message(player, string.format("%s já está com a vida cheia.", name), "warning")
				return false
			end
			data.hp = math.min(1, data.hp + info.percent / 100)
		end
		effectPos:sendMagicEffect(CONST_ME_MAGIC_GREEN)
	elseif info.kind == "revive" then
		if data.hp > 0 then
			Pokemon.message(player, string.format("%s não está desmaiada.", name), "warning")
			return false
		end
		data.hp = info.percent / 100
		effectPos:sendMagicEffect(CONST_ME_HOLYAREA)
		Pokemon.message(player, string.format("%s se recuperou!", name), "success")
	elseif info.kind == "level" then
		if data.level >= POKEMON.maxLevel then
			Pokemon.message(player, string.format("%s já está no nível máximo.", name), "warning")
			return false
		end
		item:remove(1)
		Pokemon.addExperience(player, data, Pokemon.expForLevel(data.level + 1) - data.exp, entry, ball)
		return true
	elseif info.kind == "vitamin" then
		if not Pokemon.addEvs(data, { [info.stat] = info.amount }) then
			Pokemon.message(player, string.format("%s não pode mais treinar %s.", name, POKEMON_STAT_NAMES[info.stat]), "warning")
			return false
		end
		if summon then
			applyStats(summon, entry)
		end
		effectPos:sendMagicEffect(CONST_ME_MAGIC_BLUE)
		Pokemon.message(player, string.format("%s: %s +%d EV (agora %d).", name, POKEMON_STAT_NAMES[info.stat], info.amount, data.ev[info.stat]))
	elseif info.kind == "stone" then
		if entry and entry.evolving then
			return false
		end
		local species = Pokemon.getSpecies(data.species)
		local to
		for _, evolution in ipairs(species.evolutions or {}) do
			if evolution.item == item:getId() and Pokemon.getSpecies(evolution.to) then
				to = evolution.to
				break
			end
		end
		if not to then
			Pokemon.message(player, string.format("%s não tem efeito em %s.", info.name, name), "warning")
			return false
		end
		item:remove(1)
		if entry and Creature(entry.cid) then
			Pokemon.evolveAnimated(player, data, entry, to)
			return true
		end
		Pokemon.evolve(player, data, entry, to)
		if entry then
			Pokemon.save(player, entry)
		elseif ball then
			Pokemon.write(ball, data)
		end
		Pokemon.sendParty(player)
		return true
	end

	item:remove(1)
	if entry then
		Pokemon.save(player, entry)
	elseif ball then
		Pokemon.write(ball, data)
	end
	Pokemon.sendParty(player)
	return true
end

-- botão Evoluir do Poke Inventário (nada evolui sozinho): evolui a criatura que está fora se ela tiver o nível da
-- evolução (ou mais) ou se o jogador tiver a pedra na mochila (a pedra é gasta). Com mais de uma evolução possível, o
-- client mostra um menu ({"action":"evolvechoice"}) e manda de volta a espécie escolhida (to)
function Pokemon.evolveActive(player, to)
	local entry = Pokemon.getEntry(player)
	if not entry or not Creature(entry.cid) then
		Pokemon.message(player, "Chame a criatura para fora para evoluir.", "warning")
		return false
	end
	if entry.evolving then
		return false
	end
	local data = entry.data
	local name = Pokemon.displayName(data)
	local species = Pokemon.getSpecies(data.species)
	local options, missing, levelNeeded = {}, {}, nil
	for _, evolution in ipairs(species and species.evolutions or {}) do
		if Pokemon.getSpecies(evolution.to) then
			if evolution.item then
				local stone = POKEMON.items[evolution.item]
				local stoneName = stone and stone.name or ItemType(evolution.item):getName()
				if player:getItemCount(evolution.item) > 0 then
					options[#options + 1] = { to = evolution.to, item = evolution.item, stone = stoneName }
				else
					missing[#missing + 1] = stoneName
				end
			elseif evolution.level then
				if data.level >= evolution.level then
					options[#options + 1] = { to = evolution.to, level = evolution.level }
				else
					levelNeeded = levelNeeded and math.min(levelNeeded, evolution.level) or evolution.level
				end
			end
		end
	end

	if to then
		for _, option in ipairs(options) do
			if option.to == to then
				options = { option }
				break
			end
		end
		if #options ~= 1 or options[1].to ~= to then
			Pokemon.message(player, string.format("%s não pode evoluir para essa forma agora.", name), "warning")
			return false
		end
	end

	if #options == 0 then
		if #missing > 0 then
			Pokemon.message(player, string.format("%s precisa de %s para evoluir.", name, table.concat(missing, " ou ")),
				"warning")
		elseif levelNeeded then
			Pokemon.message(player, string.format("%s evolui no nível %d (está no %d).", name, levelNeeded, data.level),
				"info")
		else
			Pokemon.message(player, string.format("%s não evolui.", name), "info")
		end
		return false
	end

	if #options > 1 then
		local list = {}
		for i, option in ipairs(options) do
			list[i] = { to = option.to, name = Pokemon.speciesName(option.to),
				stone = option.stone or string.format("nível %d", option.level) }
		end
		Pokemon.send(player, { action = "evolvechoice", name = name, options = list })
		return false
	end

	local option = options[1]
	if option.item and not player:removeItem(option.item, 1) then
		return false
	end
	Pokemon.evolveAnimated(player, data, entry, option.to)
	return true
end

function Pokemon.rename(player, uid, name)
	name = (name or ""):gsub("^%s+", ""):gsub("%s+$", ""):gsub("%s+", " ")
	if name ~= "" and (#name > 16 or not name:match("^[%a][%a ]*$")) then
		Pokemon.message(player, "Apelido inválido: use só letras sem acento e espaços (até 16).", "warning")
		return false
	end
	local ball = Pokemon.findBall(player, uid)
	local data = ball and Pokemon.read(ball)
	if not data then
		return false
	end
	local entry = Pokemon.getEntry(player)
	if entry and entry.data.uid == uid then
		data = entry.data
	end
	if data.ot ~= "" and data.ot ~= player:getName() then
		Pokemon.message(player, "Só quem capturou a criatura pode dar apelido.", "warning")
		return false
	end
	data.nick = name
	Pokemon.write(ball, data)
	if entry and entry.data.uid == uid then
		respawn(player, entry)
	end
	Pokemon.message(player, name == "" and "Apelido removido." or string.format("Agora ela se chama %s.", name))
	Pokemon.sendParty(player)
	return true
end

-- ---------------------------------------------------------------- interface (client)

local function moveInfo(id, slot)
	local move = POKEMON_MOVES[id]
	local typeInfo = POKEMON_TYPES[move.type] or POKEMON_TYPES.normal
	return {
		slot = slot, id = id, name = move.name, type = typeInfo.name, color = typeInfo.color, icon = move.icon or "",
		power = move.power or 0, range = move.range or 0, area = move.area or 0,
		cooldown = math.floor((move.cooldown or 0) * POKEMON.moveCooldownMult),
		shape = move.shape or "", length = move.length or 0, radius = move.radius or 0,
		heal = move.heal or 0, drain = move.drain or 0, clones = move.clones or 0, cloneDuration = move.cloneDuration or 0,
		buff = move.buff and (move.buff.stat == "def" and "Defesa" or "Dano") or "",
	}
end

function Pokemon.describe(data, player)
	local species = Pokemon.getSpecies(data.species)
	local stats = Pokemon.calcStats(data, player)
	local nature = Pokemon.getNature(data)
	local abilityId = Pokemon.getAbilityId(data)
	local ability = POKEMON_ABILITIES[abilityId] or { name = abilityId or "-", description = "" }
	local passives = {}
	for _, id in ipairs(Pokemon.getAbilities(data)) do
		local info = POKEMON_ABILITIES[id] or { name = id, description = "" }
		passives[#passives + 1] = { name = info.name, description = info.description }
	end
	local mtype = MonsterType(data.species)
	local outfit = mtype and mtype:outfit() or {}
	local ballInfo = Pokemon.ballByKey(data.ball)

	local types = {}
	for _, t in ipairs(species.types) do
		local info = POKEMON_TYPES[t]
		types[#types + 1] = { name = info.name, color = info.color }
	end
	local statList = {}
	for _, stat in ipairs(POKEMON_STATS) do
		statList[#statList + 1] = {
			id = stat, name = POKEMON_STAT_NAMES[stat], base = species.base[stat], iv = data.iv[stat], ev = data.ev[stat], value = stats[stat],
			nature = (nature.up == stat and 1) or (nature.down == stat and -1) or 0,
		}
	end
	local moves = {}
	for slot, id in ipairs(Pokemon.getMoves(data)) do
		moves[#moves + 1] = moveInfo(id, slot)
	end
	-- ícones distintos na barra: um ícone repetido no mesmo Pokémon vira o próximo livre do tipo do golpe
	local usedIcons = {}
	local function uniqueIcon(info, moveId)
		local move = POKEMON_MOVES[moveId]
		local pool = POKEMON_ICON_POOLS and move and POKEMON_ICON_POOLS[move.type]
		if usedIcons[info.icon] and pool then
			for _, icon in ipairs(pool) do
				if not usedIcons[icon] then
					info.icon = icon
					break
				end
			end
		end
		usedIcons[info.icon] = true
	end
	for slot, id in ipairs(Pokemon.getMoves(data)) do
		uniqueIcon(moves[slot], id)
		moves[slot].mpCost = Pokemon.moveMpCost(data, POKEMON_MOVES[id])
	end
	local attackPassives = {}
	for _, passive in ipairs(species.passives or {}) do
		local move = POKEMON_MOVES[passive.move]
		if move then
			local info = moveInfo(passive.move, 0)
			info.trigger = passive.trigger
			info.chance = passive.chance
			info.power = math.floor((move.power or 0) * POKEMON.passivePower)
			info.cooldown = POKEMON.passiveCooldown
			uniqueIcon(info, passive.move)
			attackPassives[#attackPassives + 1] = info
		end
	end
	local nextMoves = {}
	for _, entry in ipairs(species.moves) do
		if entry[1] > data.level and POKEMON_MOVES[entry[2]] then
			nextMoves[#nextMoves + 1] = { level = entry[1], name = POKEMON_MOVES[entry[2]].name }
		end
	end
	local evolutions = {}
	for _, evolution in ipairs(species.evolutions or {}) do
		local item = evolution.item and POKEMON.items[evolution.item]
		evolutions[#evolutions + 1] = { to = Pokemon.speciesName(evolution.to), level = evolution.level or 0, item = item and item.name or "" }
	end
	local evTotal = 0
	for _, stat in ipairs(POKEMON_STATS) do
		evTotal = evTotal + data.ev[stat]
	end

	local entry = player and Pokemon.getEntry(player)
	local out = entry and entry.data.uid == data.uid
	local summon = out and Creature(entry.cid)
	return {
		uid = data.uid, species = Pokemon.speciesName(data.species), nick = data.nick, name = Pokemon.displayName(data),
		level = data.level, exp = data.exp, expLevel = Pokemon.expForLevel(data.level),
		expNext = data.level < POKEMON.maxLevel and Pokemon.expForLevel(data.level + 1) or data.exp,
		hp = data.hp, fainted = data.hp <= 0, out = out and true or false, shiny = data.shiny, ot = data.ot,
		health = summon and summon:getHealth() or math.floor(stats.hp * math.max(0, data.hp) + 0.5),
		maxHealth = summon and summon:getMaxHealth() or stats.hp,
		mp = out and math.floor(entry.mp or 0) or Pokemon.ballMp(data), maxMp = Pokemon.maxMp(data),
		nature = { name = nature.name, up = nature.up and POKEMON_STAT_NAMES[nature.up] or "", down = nature.down and POKEMON_STAT_NAMES[nature.down] or "" },
		ability = { name = ability.name, description = ability.description }, abilities = passives,
		passives = attackPassives,
		types = types, stats = statList, evTotal = evTotal, evMax = POKEMON.maxEvTotal,
		moves = moves, nextMoves = nextMoves, evolutions = evolutions,
		catchRate = species.catchRate,
		ball = ballInfo and ballInfo.name or "", lookType = Pokemon.addonLook(data) or outfit.lookType or 0,
		addons = Pokemon.addonLooks(data), addon = data.addon or 0,
		lookHead = outfit.lookHead or 0, lookBody = outfit.lookBody or 0, lookLegs = outfit.lookLegs or 0,
		lookFeet = outfit.lookFeet or 0, lookAddons = outfit.lookAddons or 0,
	}
end

-- ids (do client) das esferas cheias: na mochila o client troca o desenho delas pelo Pokémon parado (balllooks)
function Pokemon.filledClientIds()
	if not Pokemon.filledIds then
		local ids, seen = {}, {}
		for _, ball in pairs(POKEMON.balls) do
			local clientId = ItemType(ball.filled):getClientId()
			if not seen[clientId] then
				seen[clientId] = true
				ids[#ids + 1] = clientId
			end
		end
		Pokemon.filledIds = ids
	end
	return Pokemon.filledIds
end

-- aparência do Pokémon de cada esfera pedida pelo client: items = { { cid, slot, id }, ... } (slot do container)
function Pokemon.sendBallLooks(player, items)
	local list = {}
	for _, entry in ipairs(items) do
		local container = player:getContainerById(entry.cid)
		local item = container and container:getItem(entry.slot)
		if item and item:getType():getClientId() == entry.id and Pokemon.isFilledBall(item) then
			local data = Pokemon.read(item)
			local mtype = data and MonsterType(data.species)
			local outfit = mtype and mtype:outfit() or {}
			if data then
				list[#list + 1] = { cid = entry.cid, slot = entry.slot, id = entry.id,
					lookType = Pokemon.addonLook(data) or outfit.lookType or 0, fainted = data.hp <= 0, shiny = data.shiny }
			end
		end
	end
	Pokemon.send(player, { action = "balllooks", list = list })
end

-- ids (do client) dos itens que precisam de alvo: o client passa a oferecer "Usar com" neles
function Pokemon.useWithClientIds()
	if not Pokemon.clientIds then
		local ids = {}
		for id in pairs(POKEMON.balls) do
			ids[#ids + 1] = ItemType(id):getClientId()
		end
		for id in pairs(POKEMON.items) do
			ids[#ids + 1] = ItemType(id):getClientId()
		end
		Pokemon.clientIds = ids
	end
	return Pokemon.clientIds
end

function Pokemon.sendParty(player)
	local creatures = {}
	for _, ball in ipairs(Pokemon.listBalls(player)) do
		local data = Pokemon.read(ball)
		if data then
			local entry = Pokemon.getEntry(player)
			if entry and entry.data.uid == data.uid then
				data = entry.data
			end
			local info = Pokemon.describe(data, player)
			info.clientId = ball:getType():getClientId()
			-- shader escolhido (creaturescripts/outfitshaders.lua): o Poke Inventário desenha o Pokémon com ele
			info.shader = data.shader or ""
			creatures[#creatures + 1] = info
		end
	end
	local entry = Pokemon.getEntry(player)
	local summon = entry and Creature(entry.cid)
	Pokemon.send(player, { action = "party", creatures = creatures, active = entry and entry.data.uid or "",
		activeCid = summon and summon:getId() or 0, useWith = Pokemon.useWithClientIds(), filledIds = Pokemon.filledClientIds(),
		directUse = Pokemon.directUseClientIds and Pokemon.directUseClientIds() or {},
		auto = Pokemon.isAuto(player), autoMega = Pokemon.isAutoMega(player), autoTarget = Pokemon.isAutoTarget(player), hold = summon and summon:isHoldingPosition() or false })
end
