-- Domador: logica das criaturas capturaveis (dados em tamer_data.lua).
--
-- A criatura vive na esfera cheia (atributos customizados do item, salvos com o personagem). Ao soltar,
-- vira um summon do jogador; a entrada em Tamer.active guarda o estado enquanto ela esta fora e e
-- gravada de volta na esfera ao ganhar experiencia, a cada ciclo (vida) e ao recolher/deslogar/morrer.

Tamer = Tamer or {}
Tamer.active = Tamer.active or {} -- [playerId] = entrada da criatura que esta fora
Tamer.bySummon = Tamer.bySummon or {} -- [summonId] = playerId
Tamer.capturing = Tamer.capturing or {} -- [monsterId] = true enquanto a esfera balanca

local PREFIX = "t_"
-- form: forma da criatura fora da esfera (baby e aura, creaturescripts/creatureforms.lua; 0 = normal)
-- addon: aparência escolhida no Set Addon (posição em TAMER_LOOKS[espécie]; 0 = forma normal)
local FIELDS_NUMBER = { "level", "exp", "hp", "nature", "abilitySlot", "recall", "form", "addon" }
local FIELDS_STRING = { "uid", "species", "nick", "ball", "ot" }

-- ---------------------------------------------------------------- utilidades

-- textos que aparecem no mapa (fala de criatura) sao desenhados sem conversao: so ASCII
local ASCII = {
	["á"] = "a", ["à"] = "a", ["â"] = "a", ["ã"] = "a", ["é"] = "e", ["ê"] = "e", ["í"] = "i",
	["ó"] = "o", ["ô"] = "o", ["õ"] = "o", ["ú"] = "u", ["ç"] = "c",
	["Á"] = "A", ["É"] = "E", ["Í"] = "I", ["Ó"] = "O", ["Ú"] = "U", ["Ç"] = "C",
}
function Tamer.ascii(text)
	return (text:gsub("[\195][\128-\191]", function(c) return ASCII[c] or "" end))
end

function Tamer.message(player, text, kind)
	player:sendTextMessage(kind or MESSAGE_INFO_DESCR, text)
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
		return '"' .. value:gsub('[%c"\\]', function(c)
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
Tamer.encode = encode

-- mensagens grandes vao em partes (prefixos S/P/E que o ProtocolGame do OTCv8 junta)
local CHUNK = 8000
function Tamer.send(player, data)
	local json = encode(data)
	if #json <= CHUNK then
		player:sendExtendedOpcode(TAMER.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(TAMER.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function clamp(v, lo, hi)
	return math.max(lo, math.min(hi, v))
end

-- ---------------------------------------------------------------- especies, golpes e atributos

function Tamer.getSpecies(name)
	return name and TAMER_SPECIES[name:lower()]
end

function Tamer.speciesName(name)
	local mtype = MonsterType(name)
	return mtype and mtype:name() or name
end

function Tamer.displayName(data)
	return data.nick ~= "" and data.nick or Tamer.speciesName(data.species)
end

function Tamer.expForLevel(level)
	if level <= 1 then
		return 0
	end
	return math.floor(TAMER.expCurve * level ^ 3)
end

function Tamer.getNature(data)
	return TAMER_NATURES[data.nature] or TAMER_NATURES[1]
end

-- passivas: todas as habilidades da espécie valem ao mesmo tempo (2 nos Pokémon, até 4 nos customizados) e não
-- ocupam os slots de golpe. abilitySlot ficou só por compatibilidade com as esferas antigas.
function Tamer.getAbilities(data)
	local species = Tamer.getSpecies(data.species)
	return species and species.abilities or {}
end

-- primeira passiva (para quem só mostra uma)
function Tamer.getAbilityId(data)
	return Tamer.getAbilities(data)[1]
end

function Tamer.hasAbility(data, id)
	for _, ability in ipairs(Tamer.getAbilities(data)) do
		if ability == id then
			return true
		end
	end
	return false
end

-- nomes das passivas separados por vírgula ("Fúria, Carapaça")
function Tamer.abilityNames(data)
	local names = {}
	for _, id in ipairs(Tamer.getAbilities(data)) do
		names[#names + 1] = TAMER_ABILITIES[id] and TAMER_ABILITIES[id].name or id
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

-- atributos calculados e o multiplicador de cada um contra o monstro selvagem (ver tamer_data.lua)
function Tamer.calcStats(data)
	local species = Tamer.getSpecies(data.species)
	local nature = Tamer.getNature(data)
	local stats, mult = {}, {}
	for _, stat in ipairs(TAMER_STATS) do
		local base = species.base[stat]
		local natureMult = (nature.up == stat and 1.1) or (nature.down == stat and 0.9) or 1
		local isHp = stat == "hp"
		stats[stat] = statFormula(base, data.iv[stat], data.ev[stat], data.level, natureMult, isHp)
		local ref = statFormula(base, 15, 0, TAMER.refLevel, 1, isHp)
		mult[stat] = stats[stat] / ref
	end
	return stats, mult
end

function Tamer.damageBase(speciesName)
	local species = Tamer.getSpecies(speciesName)
	if species and species.damage then
		return species.damage
	end
	local mtype = MonsterType(speciesName)
	return math.max(4, math.floor((mtype and mtype:maxHealth() or 100) * 0.12))
end

-- os ultimos TAMER.maxMoves golpes aprendidos ate o nivel atual
function Tamer.getMoves(data)
	local species = Tamer.getSpecies(data.species)
	local learned = {}
	for _, entry in ipairs(species.moves) do
		if entry[1] <= data.level and TAMER_MOVES[entry[2]] then
			for i = #learned, 1, -1 do
				if learned[i] == entry[2] then
					table.remove(learned, i)
				end
			end
			learned[#learned + 1] = entry[2]
		end
	end
	local moves = {}
	for i = math.max(1, #learned - TAMER.maxMoves + 1), #learned do
		moves[#moves + 1] = learned[i]
	end
	return moves
end

-- tipos de uma criatura para a efetividade: a criatura domada pela espécie dela; o monstro selvagem pela espécie de
-- mesmo nome (TAMER_SPECIES); jogador e monstro sem espécie não têm tipo (efetividade 1)
function Tamer.creatureTypes(creature)
	local entry = Tamer.entryBySummon(creature:getId())
	local species = entry and Tamer.getSpecies(entry.data.species)
	if not species and creature:isMonster() then
		species = TAMER_SPECIES[creature:getName():lower()]
	end
	return species and species.types or nil
end

function Tamer.effectiveness(moveType, types)
	local chart = TAMER_TYPE_CHART[moveType]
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

function Tamer.isStab(speciesName, moveType)
	local species = Tamer.getSpecies(speciesName)
	for _, t in ipairs(species.types) do
		if t == moveType then
			return true
		end
	end
	return false
end

-- ---------------------------------------------------------------- esfera (item)

function Tamer.isFilledBall(item)
	return item and item:isItem() and item:getCustomAttribute(PREFIX .. "species") ~= nil
end

function Tamer.read(item)
	if not Tamer.isFilledBall(item) then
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
	for _, stat in ipairs(TAMER_STATS) do
		data.iv[stat] = tonumber(item:getCustomAttribute(PREFIX .. "iv_" .. stat)) or 0
		data.ev[stat] = tonumber(item:getCustomAttribute(PREFIX .. "ev_" .. stat)) or 0
	end
	data.shiny = item:getCustomAttribute(PREFIX .. "shiny") == 1
	if not Tamer.getSpecies(data.species) then
		return nil
	end
	data.level = clamp(data.level, 1, TAMER.maxLevel)
	return data
end

function Tamer.write(item, data)
	for _, k in ipairs(FIELDS_NUMBER) do
		item:setCustomAttribute(PREFIX .. k, data[k] or 0)
	end
	for _, k in ipairs(FIELDS_STRING) do
		item:setCustomAttribute(PREFIX .. k, data[k] or "")
	end
	for _, stat in ipairs(TAMER_STATS) do
		item:setCustomAttribute(PREFIX .. "iv_" .. stat, data.iv[stat])
		item:setCustomAttribute(PREFIX .. "ev_" .. stat, data.ev[stat])
	end
	item:setCustomAttribute(PREFIX .. "shiny", data.shiny and 1 or 0)
	item:setAttribute(ITEM_ATTRIBUTE_ARTICLE, "a")
	item:setAttribute(ITEM_ATTRIBUTE_NAME, string.format("%s%s (Nv. %d)", data.shiny and "* " or "",
		Tamer.ascii(Tamer.displayName(data)), data.level))
end

function Tamer.newCreature(speciesName, level, ballKey, otName)
	local species = Tamer.getSpecies(speciesName)
	local data = {
		uid = string.format("%d%05d", os.time(), math.random(0, 99999)),
		species = speciesName:lower(),
		nick = "",
		level = clamp(level, 1, TAMER.maxLevel),
		hp = 1,
		nature = math.random(#TAMER_NATURES),
		abilitySlot = math.random(math.max(1, #species.abilities)),
		recall = os.time(),
		ball = ballKey,
		ot = otName or "",
		shiny = math.random() < TAMER.shinyChance,
		iv = {}, ev = {},
	}
	data.exp = Tamer.expForLevel(data.level)
	for _, stat in ipairs(TAMER_STATS) do
		data.iv[stat] = math.random(0, TAMER.maxIv)
		data.ev[stat] = 0
	end
	return data
end

-- todas as esferas cheias que o jogador carrega (equipamento e mochilas, com o que tem dentro)
function Tamer.listBalls(player)
	local balls = {}
	local function visit(item)
		if Tamer.isFilledBall(item) then
			balls[#balls + 1] = item
		end
		if item:isContainer() then
			for _, inner in ipairs(item:getItems(true)) do
				if Tamer.isFilledBall(inner) then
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

function Tamer.findBall(player, uid)
	for _, item in ipairs(Tamer.listBalls(player)) do
		if item:getCustomAttribute(PREFIX .. "uid") == uid then
			return item
		end
	end
	return nil
end

-- ---------------------------------------------------------------- criatura fora da esfera

function Tamer.getEntry(player)
	return Tamer.active[player:getId()]
end

function Tamer.entryBySummon(creatureId)
	local playerId = Tamer.bySummon[creatureId]
	return playerId and Tamer.active[playerId]
end

local function clearEntry(playerId)
	local entry = Tamer.active[playerId]
	if entry then
		Tamer.bySummon[entry.cid] = nil
		Tamer.active[playerId] = nil
	end
end

-- grava o estado da criatura que esta fora na esfera (falso se a esfera nao estiver com o jogador)
function Tamer.save(player, entry)
	local summon = Creature(entry.cid)
	if summon then
		entry.data.hp = summon:getHealth() / math.max(1, summon:getMaxHealth())
	end
	local ball = Tamer.findBall(player, entry.data.uid)
	if not ball then
		return false
	end
	Tamer.write(ball, entry.data)
	return true
end

-- aplica vida maxima e velocidade calculadas ao summon, mantendo a proporcao de vida
local function applyStats(summon, entry, ratio)
	local mtype = summon:getType()
	entry.stats, entry.mult = Tamer.calcStats(entry.data)
	local maxHealth = math.max(1, math.floor(mtype:maxHealth() * entry.mult.hp))
	ratio = ratio or summon:getHealth() / math.max(1, summon:getMaxHealth())
	summon:setMaxHealth(maxHealth)
	local wanted = clamp(math.floor(maxHealth * ratio + 0.5), 1, maxHealth)
	summon:addHealth(wanted - summon:getHealth())

	local speedMult = clamp(entry.mult.speed, 0.7, 1.5)
	if Tamer.hasAbility(entry.data, "pes_ligeiros") then
		speedMult = speedMult * 1.2
	end
	-- velocidade de combate; seguindo o jogador ela pode correr mais (Tamer.combatThink)
	entry.speed = math.floor(mtype:baseSpeed() * speedMult)
	summon:changeSpeed(entry.speed - summon:getSpeed())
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

-- fora de combate a criatura acompanha o jogador: anda pelo menos tao rapido quanto ele e, se ficar
-- longe demais ou em outro andar, aparece do lado dele
local function followMaster(player, summon, entry, fighting)
	local holding = summon:isHoldingPosition()
	local wanted = entry.speed or summon:getSpeed()
	if not fighting and not holding then
		wanted = math.max(wanted, player:getSpeed() + TAMER.followSpeedBonus)
	end
	if summon:getSpeed() ~= wanted then
		summon:changeSpeed(wanted - summon:getSpeed())
	end
	local playerPos, summonPos = player:getPosition(), summon:getPosition()
	local limit = holding and TAMER.holdMaxDistance or TAMER.followTeleportDistance
	if playerPos.z ~= summonPos.z or playerPos:getDistance(summonPos) > limit then
		-- longe demais (ou outro andar): volta para o lado do jogador e deixa de ficar parada
		if holding then
			summon:setHoldPosition(false)
			Tamer.sendParty(player)
		end
		summon:teleportTo(playerPos, true)
		summon:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
	end
end

-- Stop: a criatura fica parada no lugar (continua atacando o que estiver ao alcance); de novo, volta a seguir
function Tamer.toggleStop(player)
	local entry = Tamer.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Tamer.message(player, "Você não tem uma criatura fora da esfera.")
		return false
	end
	local hold = not summon:isHoldingPosition()
	summon:setHoldPosition(hold)
	summon:getPosition():sendMagicEffect(hold and CONST_ME_BLOCKHIT or CONST_ME_MAGIC_BLUE)
	player:sendCancelMessage(hold and string.format("%s vai ficar parada aqui.", Tamer.displayName(entry.data))
		or string.format("%s voltou a seguir você.", Tamer.displayName(entry.data)))
	Tamer.sendParty(player)
	return true
end

-- Ordem: num quadro vazio a criatura anda ate la e fica parada; num monstro, vai ataca-lo;
-- no proprio jogador, volta a segui-lo
function Tamer.order(player, position)
	local entry = Tamer.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Tamer.message(player, "Você não tem uma criatura fora da esfera.")
		return false
	end
	local playerPos = player:getPosition()
	if position.z ~= playerPos.z or playerPos:getDistance(position) > TAMER.orderRange then
		player:sendCancelMessage("Longe demais para dar essa ordem.")
		return false
	end
	local tile = Tile(position)
	if not tile then
		return false
	end
	local name = Tamer.displayName(entry.data)
	local creature = tile:getTopCreature()
	if creature and creature:getId() == player:getId() then
		summon:setHoldPosition(false)
		player:sendCancelMessage(string.format("%s voltou a seguir você.", name))
	elseif creature and creature:getId() ~= summon:getId() then
		if not creature:isMonster() or Tamer.bySummon[creature:getId()] == player:getId() or not canEngage(summon, creature) then
			player:sendCancelMessage(string.format("%s não pode atacar isso.", name))
			return false
		end
		summon:setHoldPosition(false)
		if not summon:selectTarget(creature) then
			summon:setTarget(creature)
			summon:setFollowCreature(creature)
		end
		creature:getPosition():sendMagicEffect(CONST_ME_HITAREA)
		player:sendCancelMessage(string.format("%s vai atacar %s.", name, creature:getName()))
	else
		summon:setHoldPosition(true)
		if not summon:walkTo(position) then
			player:sendCancelMessage(string.format("%s não encontrou caminho até lá.", name))
		else
			position:sendMagicEffect(CONST_ME_TUTORIALARROW)
		end
	end
	Tamer.sendParty(player)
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
	if tile and tile:hasFlag(TILESTATE_PROTECTIONZONE) then
		local free = freeTileNear(center)
		summon = free and Game.createMonster(data.species, free, false, true)
	else
		summon = Game.createMonster(data.species, center, true, false)
	end
	if not summon then
		return nil
	end
	summon:setMaster(player)
	summon:setDropLoot(false)
	summon:rename(Tamer.ascii(Tamer.displayName(data)), string.format("%s de %s", Tamer.ascii(Tamer.displayName(data)), player:getName()))

	local entry = Tamer.active[player:getId()] or { cooldowns = {}, buffs = {}, lastMove = 0 }
	entry.cid = summon:getId()
	entry.data = data
	Tamer.active[player:getId()] = entry
	Tamer.bySummon[summon:getId()] = player:getId()
	applyStats(summon, entry, ratio)
	-- addon e forma guardados na esfera voltam quando a criatura sai
	local addonLook = Tamer.addonLook(data)
	if addonLook then
		local outfit = summon:getOutfit()
		outfit.lookType = addonLook
		summon:setOutfit(outfit)
	end
	if CreatureForms and (data.form or 0) > 0 then
		CreatureForms.set(summon, CreatureForms.decode(data.form))
	end
	return summon, entry
end

-- ---------------------------------------------------------------- addon (aparência)

-- aparências da espécie: {forma normal, addon 1, ...} (data/scripts/lib/tamer_looks.lua)
function Tamer.addonLooks(data)
	return TAMER_LOOKS and TAMER_LOOKS[data.species] or {}
end

-- looktype do addon escolhido (nil na forma normal ou se o addon não existir mais)
function Tamer.addonLook(data)
	local index = data.addon or 0
	if index <= 0 then
		return nil
	end
	return Tamer.addonLooks(data)[index + 1]
end

-- Set Addon: troca a aparência da criatura que está fora (index 0 = forma normal) e guarda na esfera
function Tamer.setAddon(player, index)
	local entry = Tamer.getEntry(player)
	local summon = entry and Creature(entry.cid)
	if not summon then
		Tamer.message(player, "Coloque a criatura para fora da esfera para trocar o addon.")
		return false
	end
	local looks = Tamer.addonLooks(entry.data)
	local look = looks[index + 1]
	if index < 0 or not look then
		Tamer.message(player, "Essa criatura não tem esse addon.")
		return false
	end
	entry.data.addon = index
	local outfit = summon:getOutfit()
	outfit.lookType = look
	summon:setOutfit(outfit)
	summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	Tamer.save(player, entry)
	Tamer.sendParty(player)
	return true
end

function Tamer.release(player, ball)
	local data = Tamer.read(ball)
	if not data then
		return false
	end
	local entry = Tamer.getEntry(player)
	if entry then
		if entry.data.uid == data.uid then
			return Tamer.recall(player)
		end
		-- outra criatura fora: troca (recolhe a que está fora e solta esta), se esta não estiver desmaiada
		if data.hp > 0 then
			Tamer.recall(player)
		end
	end
	if data.hp <= 0 then
		Tamer.message(player, string.format("%s está desmaiada. Use uma %s ou visite a curandeira.",
			Tamer.displayName(data), "Essencia Revigorante"))
		player:getPosition():sendMagicEffect(CONST_ME_POFF)
		return false
	end
	if #player:getSummons() > 0 then
		Tamer.message(player, "Você já tem uma criatura invocada.")
		return false
	end

	-- descanso dentro da esfera
	if data.hp < 1 and data.recall > 0 then
		local minutes = (os.time() - data.recall) / 60
		data.hp = math.min(1, data.hp + minutes * TAMER.ballRegenPerMinute / 100)
	end

	local summon = spawnSummon(player, data, nil, data.hp)
	if not summon then
		Tamer.message(player, "Não há espaço para soltar a criatura aqui.")
		player:getPosition():sendMagicEffect(CONST_ME_POFF)
		return false
	end

	local ballInfo = Tamer.ballByKey(data.ball)
	player:getPosition():sendDistanceEffect(summon:getPosition(), ballInfo and ballInfo.effect or CONST_ANI_SMALLHOLY)
	summon:getPosition():sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_TELEPORT)
	player:say(string.format("Vai, %s!", Tamer.ascii(Tamer.displayName(data))), TALKTYPE_MONSTER_SAY)
	Tamer.write(ball, data)
	Tamer.sendParty(player)
	return true
end

function Tamer.recall(player, silent)
	local entry = Tamer.getEntry(player)
	if not entry then
		return false
	end
	local summon = Creature(entry.cid)
	entry.data.recall = os.time()
	Tamer.save(player, entry)
	clearEntry(player:getId())
	if summon then
		if not silent then
			player:getPosition():sendDistanceEffect(summon:getPosition(), CONST_ANI_SMALLHOLY)
			summon:getPosition():sendMagicEffect(CONST_ME_POFF)
			player:say(string.format("Volte, %s!", Tamer.ascii(Tamer.displayName(entry.data))), TALKTYPE_MONSTER_SAY)
		end
		summon:remove()
	end
	if not silent then
		Tamer.sendParty(player)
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
	Tamer.bySummon[entry.cid] = nil
	summon:remove()
	if not spawnSummon(player, entry.data, position, ratio) then
		clearEntry(player:getId())
		Tamer.message(player, string.format("%s voltou para a esfera.", Tamer.displayName(entry.data)))
	end
end

function Tamer.ballByKey(key)
	for _, ball in pairs(TAMER.balls) do
		if ball.id == key then
			return ball
		end
	end
	return nil
end

-- ---------------------------------------------------------------- experiencia, nivel e evolucao

-- entry: a entrada da criatura que esta fora (nil se estiver na esfera)
function Tamer.evolve(player, data, entry, toSpecies)
	local fromName = Tamer.speciesName(data.species)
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
	Tamer.message(player, string.format("%s evoluiu para %s!", wasDefaultName and fromName or data.nick,
		Tamer.speciesName(toSpecies)), MESSAGE_EVENT_ADVANCE)
end

local function levelEvolution(data)
	local species = Tamer.getSpecies(data.species)
	for _, evolution in ipairs(species.evolutions or {}) do
		if evolution.level and data.level >= evolution.level and Tamer.getSpecies(evolution.to) then
			return evolution.to
		end
	end
	return nil
end

-- soma experiencia; sobe de nivel, aprende golpes e evolui. Grava na esfera (ball) ou na entrada.
function Tamer.addExperience(player, data, amount, entry, ball)
	if data.level >= TAMER.maxLevel or amount <= 0 then
		return
	end
	data.exp = data.exp + math.floor(amount)
	local oldLevel = data.level
	local oldMoves = Tamer.getMoves(data)
	while data.level < TAMER.maxLevel and data.exp >= Tamer.expForLevel(data.level + 1) do
		data.level = data.level + 1
	end
	if data.level >= TAMER.maxLevel then
		data.exp = Tamer.expForLevel(TAMER.maxLevel)
	end

	if data.level > oldLevel then
		local name = Tamer.displayName(data)
		Tamer.message(player, string.format("%s subiu para o nível %d!", name, data.level), MESSAGE_EVENT_ADVANCE)
		local known = {}
		for _, id in ipairs(oldMoves) do
			known[id] = true
		end
		for _, id in ipairs(Tamer.getMoves(data)) do
			if not known[id] then
				Tamer.message(player, string.format("%s aprendeu %s!", name, TAMER_MOVES[id].name))
			end
		end
		local summon = entry and Creature(entry.cid)
		if summon then
			summon:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
			applyStats(summon, entry)
		end
		local evolution = levelEvolution(data)
		if evolution then
			Tamer.evolve(player, data, entry, evolution)
		end
	end

	if entry then
		Tamer.save(player, entry)
	elseif ball then
		Tamer.write(ball, data)
	end
	Tamer.sendParty(player)
end

function Tamer.addEvs(data, yield)
	local total = 0
	for _, stat in ipairs(TAMER_STATS) do
		total = total + data.ev[stat]
	end
	local changed = false
	for stat, amount in pairs(yield or {}) do
		local room = math.min(TAMER.maxEv - data.ev[stat], TAMER.maxEvTotal - total)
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
function Tamer.rollCapture(hpRatio, species, ball)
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

function Tamer.captureChance(hpRatio, species, ball)
	local a = catchValue(hpRatio, species, ball)
	if ball.guaranteed or a >= 255 then
		return 100
	end
	return ((65536 / (255 / math.max(a, 0.1)) ^ 0.25) / 65536) ^ 3 * 100
end

-- melhor chance entre as esferas comuns (para a descricao ao olhar)
function Tamer.bestChance(hpRatio, species)
	local best
	for _, ball in pairs(TAMER.balls) do
		if not ball.guaranteed then
			local chance = Tamer.captureChance(hpRatio, species, ball)
			if not best or chance > best.chance then
				best = { chance = chance, name = ball.name }
			end
		end
	end
	return best
end

-- o corpo do monstro derrotado guarda a especie por TAMER.corpseTime segundos (ou ate ser capturado)
function Tamer.corpseSpecies(item)
	local name = item and item:isItem() and item:getCustomAttribute(PREFIX .. "corpse")
	local died = name and tonumber(item:getCustomAttribute(PREFIX .. "died")) or 0
	if not name or os.time() - died > TAMER.corpseTime then
		return nil
	end
	return Tamer.getSpecies(name) and name or nil
end

-- alvo escolhido no client ("Usar com" em item do Domador): chega pelo opcode logo antes do "usar"
Tamer.pendingTarget = Tamer.pendingTarget or {}

function Tamer.setPendingTarget(player, info)
	info.time = os.mtime()
	Tamer.pendingTarget[player:getId()] = info
end

function Tamer.takePendingTarget(player)
	local info = Tamer.pendingTarget[player:getId()]
	Tamer.pendingTarget[player:getId()] = nil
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
function Tamer.findCaptureTarget(player)
	local attacked = player:getTarget()
	if attacked and attacked:isMonster() and not attacked:getMaster() and Tamer.getSpecies(attacked:getName()) then
		return attacked
	end
	local pos = player:getPosition()
	local best, bestDistance
	local r = TAMER.captureRange
	for dx = -r, r do
		for dy = -r, r do
			local tile = Tile(Position(pos.x + dx, pos.y + dy, pos.z))
			local items = tile and tile:getItems() or {}
			for _, item in ipairs(items) do
				if Tamer.corpseSpecies(item) then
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
function Tamer.throwBall(player, item, target)
	local ball = TAMER.balls[item:getId()]
	local corpse = target and Tamer.corpseSpecies(target) and target
	local speciesName, hpRatio
	if corpse then
		local owner = corpse:isContainer() and corpse:getCorpseOwner() or 0
		if owner ~= 0 and owner ~= player:getId() and Player(owner) then
			Tamer.message(player, "Só quem derrotou a criatura pode capturá-la agora.")
			return false
		end
		speciesName, hpRatio = Tamer.corpseSpecies(corpse), 0
	else
		if not target or not target:isCreature() or not target:isMonster() then
			Tamer.message(player, "Use a esfera em uma criatura selvagem ou no corpo dela.")
			return false
		end
		if target:getMaster() then
			Tamer.message(player, "Essa criatura já tem dono.")
			return false
		end
		if not Tamer.getSpecies(target:getName()) then
			Tamer.message(player, "Essa criatura não pode ser capturada.")
			return false
		end
		if Tamer.capturing[target:getId()] then
			return false
		end
		speciesName = target:getName():lower()
		hpRatio = target:getHealth() / math.max(1, target:getMaxHealth())
	end
	local species = Tamer.getSpecies(speciesName)
	local from, to = player:getPosition(), target:getPosition()
	if from.z ~= to.z or from:getDistance(to) > TAMER.captureRange or not from:isSightClear(to) then
		Tamer.message(player, "A criatura está longe demais.")
		return false
	end

	local captured, shakes = Tamer.rollCapture(hpRatio, species, ball)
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
		Tamer.capturing[monsterId] = true
		target:remove()
	end

	local function finish()
		if monsterId then
			Tamer.capturing[monsterId] = nil
		end
		local p = Player(playerId)
		if captured then
			local level = math.random(species.wildLevel[1], species.wildLevel[2])
			local data = Tamer.newCreature(speciesName, level, ball.id, p and p:getName() or "")
			local filled = p and p:addItem(ball.filled, 1) or nil
			if not filled then
				filled = Game.createItem(ball.filled, 1, p and p:getPosition() or to)
			end
			if filled then
				Tamer.write(filled, data)
			end
			to:sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_MAGIC_GREEN)
			if p then
				Tamer.message(p, string.format("Você capturou %s%s (nível %d)!", Tamer.speciesName(speciesName),
					data.shiny and " brilhante" or "", level), MESSAGE_EVENT_ADVANCE)
				Tamer.sendParty(p)
				-- missões "capturar" do Battle Pass (creaturescripts/battlepass.lua)
				if BattlePass then
					BattlePass.addProgress(p, "capture", 1)
				end
			end
		else
			if monsterId then
				local monster = Game.createMonster(speciesName, to, true, true)
				if monster then
					monster:addHealth(health - monster:getHealth())
				end
			end
			to:sendMagicEffect(CONST_ME_POFF)
			if p then
				local hints = { "Escapou na hora!", "Quase!", "Por pouco!" }
				Tamer.message(p, string.format("%s escapou da esfera. %s%s", Tamer.speciesName(speciesName), hints[shakes + 1] or "",
					corpse and " Tente de novo." or ""))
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

local function applyCondition(attacker, target, info, damageBase)
	if not target or not info or math.random(100) > (info.chance or 100) then
		return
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
	if target and (target:getId() == summon:getId() or Tamer.bySummon[target:getId()] == player:getId()) then
		return nil
	end
	return target
end

-- auto: golpe disparado pelo modo automatico (sem mensagens; so usa quando faz sentido)
-- ---------------------------------------------------------------- forma dos golpes
-- move.shape (tamer_moves_pokemon.lua): single (só o alvo), beam (raio em linha, length), wave (cone, length/spread),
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
	local typeInfo = TAMER_TYPES[move.type] or TAMER_TYPES.normal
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
		if auto and #victims == 0 then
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

	entry.pendingDrain = move.drain
	for _, creature in ipairs(victims) do
		doTargetCombat(summon, creature, typeInfo.combat, -maxDamage, -minDamage,
			shape == "single" and (move.effect or CONST_ME_NONE) or CONST_ME_NONE, ORIGIN_SPELL)
		applyCondition(summon, creature, move.condition, damageBase)
	end
	entry.pendingDrain = nil
	return true
end

function Tamer.useMove(player, slot, auto)
	local entry = Tamer.getEntry(player)
	local summon = entry and Creature(entry.cid)
	local function fail(text, cancel)
		if not auto and text then
			if cancel then
				player:sendCancelMessage(text)
			else
				Tamer.message(player, text)
			end
		end
		return false
	end
	if not summon then
		return fail("Você não tem uma criatura fora da esfera.")
	end
	local data = entry.data
	local moveId = Tamer.getMoves(data)[slot]
	local move = moveId and TAMER_MOVES[moveId]
	if not move then
		return fail(string.format("%s não conhece um golpe %d.", Tamer.displayName(data), slot))
	end

	local now = os.mtime()
	if now - entry.lastMove < TAMER.moveGlobalCooldown then
		return false
	end
	local ready = entry.cooldowns[moveId] or 0
	if ready > now then
		return fail(string.format("%s fica pronto em %d s.", move.name, math.ceil((ready - now) / 1000)), true)
	end

	local pos = summon:getPosition()
	if not move.heal and not move.buff and Tile(pos):hasFlag(TILESTATE_PROTECTIONZONE) then
		return fail(string.format("%s está em zona de proteção.", Tamer.displayName(data)), true)
	end
	local typeInfo = TAMER_TYPES[move.type] or TAMER_TYPES.normal
	local damageBase = Tamer.damageBase(data.species)
	local target = moveTarget(player, summon)

	if move.heal then
		if auto and summon:getHealth() > summon:getMaxHealth() * TAMER.autoHealBelow / 100 then
			return false
		end
		summon:addHealth(math.floor(summon:getMaxHealth() * move.heal / 100))
		pos:sendMagicEffect(move.effect or CONST_ME_MAGIC_GREEN)
	elseif move.buff then
		local active = entry.buffs[move.buff.stat]
		if auto and (not target or (active and active.untilTime > now)) then
			return false
		end
		entry.buffs[move.buff.stat] = { value = move.buff.value, untilTime = now + move.buff.duration }
		pos:sendMagicEffect(move.effect or CONST_ME_MAGIC_BLUE)
	else
		local stab = Tamer.isStab(data.species, move.type) and 1.5 or 1
		entry.pendingMoveType = move.type
		entry.effectivenessShown = false
		local maxDamage = math.max(1, math.floor(damageBase * move.power / 100 * stab))
		local minDamage = math.max(1, math.floor(maxDamage * 0.85))

		local ok, reason = executeMove(summon, player, entry, move, target, maxDamage, minDamage, damageBase, auto)
		if not ok then
			entry.pendingMoveType = nil
			return fail(reason, true)
		end
	end

	entry.pendingMoveType = nil
	summon:say(Tamer.ascii(move.name):upper() .. "!", TALKTYPE_MONSTER_SAY)
	entry.lastMove = now
	entry.cooldowns[moveId] = now + move.cooldown
	Tamer.send(player, { action = "cooldown", slot = slot, move = moveId, ms = move.cooldown })
	return true
end

-- ---------------------------------------------------------------- combate (ciclo rapido)


-- ---------------------------------------------------------------- passivas (golpes que disparam sozinhos)
-- species.passives = { { move = id, trigger = "hit"|"attack", chance = % }, ... }: "hit" dispara quando a criatura
-- domada é atingida (em área em volta dela ou no agressor), "attack" quando ela causa dano (golpe extra no alvo).
-- Causam TAMER.passivePower do dano normal, com STAB e efetividade; uma passiva não dispara outra (entry.inPassive).

local function castPassive(summonId, otherId, moveId)
	local summon = Creature(summonId)
	local entry = summon and Tamer.entryBySummon(summonId)
	local player = summon and summon:getMaster()
	local move = TAMER_MOVES[moveId]
	if not entry or not player or not move or not move.power then
		return
	end
	local pos = summon:getPosition()
	if Tile(pos):hasFlag(TILESTATE_PROTECTIONZONE) then
		return
	end
	local other = otherId and Creature(otherId)
	local data = entry.data
	local typeInfo = TAMER_TYPES[move.type] or TAMER_TYPES.normal
	local damageBase = Tamer.damageBase(data.species)
	local stab = Tamer.isStab(data.species, move.type) and 1.5 or 1
	local maxDamage = math.max(1, math.floor(damageBase * move.power / 100 * stab * TAMER.passivePower))
	local minDamage = math.max(1, math.floor(maxDamage * 0.85))

	entry.inPassive = true
	entry.pendingMoveType = move.type
	entry.effectivenessShown = false
	local ok = executeMove(summon, player, entry, move, other, maxDamage, minDamage, damageBase, true)
	if not ok then
		entry.pendingMoveType = nil
		entry.inPassive = false
		return
	end
	entry.pendingMoveType = nil
	entry.inPassive = false
	summon:say(Tamer.ascii(move.name):upper() .. "!", TALKTYPE_MONSTER_SAY)
end

-- sorteia as passivas do gatilho (no máximo uma por evento); o disparo vai para depois do dano atual
function Tamer.triggerPassives(entry, summon, trigger, other)
	local species = Tamer.getSpecies(entry.data.species)
	if not species or not species.passives or entry.inPassive then
		return
	end
	local now = os.mtime()
	entry.passiveReady = entry.passiveReady or {}
	for _, passive in ipairs(species.passives) do
		if passive.trigger == trigger and (entry.passiveReady[passive.move] or 0) <= now
				and math.random(100) <= (passive.chance or 15) then
			entry.passiveReady[passive.move] = now + TAMER.passiveCooldown
			addEvent(castPassive, 100, summon:getId(), other and other:getId() or nil, passive.move)
			-- o client mostra a passiva entrando em recarga
			local owner = summon:getMaster()
			if owner and owner:isPlayer() then
				Tamer.send(owner, { action = "passivecd", move = passive.move, ms = TAMER.passiveCooldown })
			end
			return
		end
	end
end

function Tamer.setAuto(player, enabled)
	player:setStorageValue(TAMER.autoStorage, enabled and 1 or 0)
end

function Tamer.isAuto(player)
	return player:getStorageValue(TAMER.autoStorage) == 1
end

-- a criatura vai ate o alvo do jogador e ataca; no modo automatico, solta os golpes sozinha
function Tamer.combatThink()
	for playerId, entry in pairs(Tamer.active) do
		local player = Player(playerId)
		local summon = player and Creature(entry.cid)
		if summon then
			local target = player:getTarget()
			local targetId = target and target:getId()
			local engage = target and targetId ~= summon:getId() and Tamer.bySummon[targetId] ~= playerId and canEngage(summon, target)
			followMaster(player, summon, entry, engage or summon:getTarget() ~= nil)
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
			if Tamer.isAuto(player) and moveTarget(player, summon) then
				-- do golpe mais forte para o mais fraco; cura primeiro (so usa com a vida baixa)
				local order = {}
				for slot, id in ipairs(Tamer.getMoves(entry.data)) do
					local move = TAMER_MOVES[id]
					order[#order + 1] = { slot = slot, power = move.heal and 10000 or (move.power or 0) }
				end
				table.sort(order, function(a, b) return a.power > b.power end)
				for _, option in ipairs(order) do
					if Tamer.useMove(player, option.slot, true) then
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

local ABSORB = { corpo_igneo = COMBAT_FIREDAMAGE, corpo_gelido = COMBAT_ICEDAMAGE, condutor = COMBAT_ENERGYDAMAGE, raizes = COMBAT_EARTHDAMAGE }

function Tamer.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
	if primaryType == COMBAT_HEALING then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	local mult = 1
	local physical = primaryType == COMBAT_PHYSICALDAMAGE

	-- quem ataca e uma criatura domada
	local attackerEntry = attacker and Tamer.entryBySummon(attacker:getId())
	if attackerEntry then
		local data = attackerEntry.data
		-- efetividade do tipo do golpe contra os tipos de quem recebe (o aviso vai para o dono, uma vez por golpe)
		if attackerEntry.pendingMoveType then
			local effect = Tamer.effectiveness(attackerEntry.pendingMoveType, Tamer.creatureTypes(creature))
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
				creature:getPosition():sendMagicEffect(CONST_ME_POFF)
				return 0, primaryType, 0, secondaryType
			end
			mult = mult * effect
		end
		mult = mult * (physical and attackerEntry.mult.atk or attackerEntry.mult.spatk) * buffValue(attackerEntry, "dmg")
		-- passivas de ataque (todas as da espécie, somam)
		if Tamer.hasAbility(data, "ferocidade") then
			mult = mult * 1.1
		end
		if Tamer.hasAbility(data, "furia") and attacker:getHealth() < attacker:getMaxHealth() * 0.35 then
			mult = mult * 1.3
		end
		if Tamer.hasAbility(data, "olho_critico") and math.random(100) <= 12 then
			mult = mult * 1.5
			creature:getPosition():sendMagicEffect(CONST_ME_CRAPS)
		end
		if Tamer.hasAbility(data, "toxina") and (physical or primaryType == COMBAT_EARTHDAMAGE) and math.random(100) <= 20
				and not creature:getCondition(CONDITION_POISON) then
			applyCondition(attacker, creature, { type = "poison", chance = 100, power = 6, ticks = 6 }, Tamer.damageBase(data.species))
		end
	end

	-- quem recebe e uma criatura domada
	local targetEntry = Tamer.entryBySummon(creature:getId())
	if targetEntry then
		local data = targetEntry.data
		mult = mult / (physical and targetEntry.mult.def or targetEntry.mult.spdef) * buffValue(targetEntry, "def")
		-- passivas de defesa (todas as da espécie, somam)
		for _, ability in ipairs(Tamer.getAbilities(data)) do
			if ABSORB[ability] == primaryType then
				creature:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
				return math.floor(math.abs(primaryDamage) * 0.5), COMBAT_HEALING, 0, COMBAT_NONE
			end
		end
		if Tamer.hasAbility(data, "esquiva") and math.random(100) <= 10 then
			creature:getPosition():sendMagicEffect(CONST_ME_BLOCKHIT)
			return 0, primaryType, 0, secondaryType
		end
		if Tamer.hasAbility(data, "couro_grosso") and physical then
			mult = mult * 0.75
		end
		if Tamer.hasAbility(data, "carapaca") then
			mult = mult * 0.85
		end
		if Tamer.hasAbility(data, "aura_sagrada") and primaryType == COMBAT_DEATHDAMAGE then
			mult = mult * 0.6
		end
	end

	if mult ~= 1 then
		primaryDamage = math.floor(primaryDamage * mult + 0.5)
		secondaryDamage = math.floor(secondaryDamage * mult + 0.5)
	end
	local dealt = math.abs(primaryDamage) + math.abs(secondaryDamage)

	if attackerEntry and dealt > 0 then
		local heal = 0
		if Tamer.hasAbility(attackerEntry.data, "sanguessuga") then
			heal = heal + dealt * 0.15
		end
		if attackerEntry.pendingDrain then
			heal = heal + dealt * attackerEntry.pendingDrain / 100
		end
		if heal >= 1 then
			attacker:addHealth(math.floor(heal))
		end
	end
	-- passivas de ataque: ao ser atingida e ao causar dano
	if dealt > 0 then
		if targetEntry and attacker and attacker ~= creature then
			Tamer.triggerPassives(targetEntry, creature, "hit", attacker)
		end
		if attackerEntry then
			Tamer.triggerPassives(attackerEntry, attacker, "attack", creature)
		end
	end
	if targetEntry and attacker and origin == ORIGIN_MELEE and dealt > 0 and Tamer.hasAbility(targetEntry.data, "espinhos") then
		local reflect = math.floor(dealt * 0.2)
		if reflect > 0 then
			attacker:addHealth(-reflect)
		end
	end
	return primaryDamage, primaryType, secondaryDamage, secondaryType
end

-- ---------------------------------------------------------------- morte

function Tamer.onDeath(creature, corpse)
	local creatureId = creature:getId()
	local playerId = Tamer.bySummon[creatureId]
	if playerId then
		-- criatura domada desmaiou
		local entry = Tamer.active[playerId]
		local player = Player(playerId)
		entry.data.hp = 0
		entry.data.recall = os.time()
		if player then
			local ball = Tamer.findBall(player, entry.data.uid)
			if ball then
				Tamer.write(ball, entry.data)
			end
			Tamer.message(player, string.format("%s desmaiou!", Tamer.displayName(entry.data)), MESSAGE_EVENT_ADVANCE)
		end
		clearEntry(playerId)
		if player then
			Tamer.sendParty(player)
		end
		return
	end

	-- monstro selvagem: experiencia e EV para as criaturas domadas que causaram dano
	local mtype = creature:getType()
	local yieldSpecies = Tamer.getSpecies(creature:getName())
	if yieldSpecies and corpse and corpse:isItem() then
		corpse:setCustomAttribute(PREFIX .. "corpse", creature:getName():lower())
		corpse:setCustomAttribute(PREFIX .. "died", os.time())
	end
	local experience = (mtype and mtype:experience() or 0) * TAMER.expRate
	for attackerId in pairs(creature:getDamageMap() or {}) do
		local ownerId = Tamer.bySummon[attackerId]
		local entry = ownerId and Tamer.active[ownerId]
		local player = ownerId and Player(ownerId)
		if entry and player then
			if yieldSpecies then
				Tamer.addEvs(entry.data, yieldSpecies.evYield)
				local summon = Creature(entry.cid)
				if summon then
					applyStats(summon, entry)
				end
			end
			if experience > 0 and entry.data.level < TAMER.maxLevel then
				Tamer.message(player, string.format("%s ganhou %d de experiência.", Tamer.displayName(entry.data), math.floor(experience)), MESSAGE_STATUS_SMALL)
				Tamer.addExperience(player, entry.data, experience, entry)
			else
				Tamer.save(player, entry)
			end
		end
	end
end

-- ---------------------------------------------------------------- ciclo (vida, regeneracao, esfera)

function Tamer.think()
	for playerId, entry in pairs(Tamer.active) do
		local player = Player(playerId)
		local summon = Creature(entry.cid)
		if not player then
			clearEntry(playerId)
		elseif not summon then
			-- sumiu sem morrer (ex.: removida pelo servidor): volta para a esfera com a vida que tinha
			entry.data.recall = os.time()
			local ball = Tamer.findBall(player, entry.data.uid)
			if ball then
				Tamer.write(ball, entry.data)
			end
			clearEntry(playerId)
			Tamer.sendParty(player)
		else
			local ball = Tamer.findBall(player, entry.data.uid)
			if not ball then
				-- a esfera saiu do inventario (chao, troca, deposito): a criatura volta sem gravar
				clearEntry(playerId)
				summon:getPosition():sendMagicEffect(CONST_ME_POFF)
				summon:remove()
				Tamer.message(player, string.format("A esfera de %s saiu do seu inventário e ela voltou para dentro.", Tamer.displayName(entry.data)))
				Tamer.sendParty(player)
			else
				if Tamer.hasAbility(entry.data, "regeneracao") and summon:getHealth() < summon:getMaxHealth() then
					summon:addHealth(math.max(1, math.floor(summon:getMaxHealth() * TAMER.regenAbilityPercent / 100)))
				end
				entry.data.hp = summon:getHealth() / math.max(1, summon:getMaxHealth())
				ball:setCustomAttribute(PREFIX .. "hp", entry.data.hp)
				Tamer.send(player, { action = "status", uid = entry.data.uid, health = summon:getHealth(), maxHealth = summon:getMaxHealth() })
			end
		end
	end
end

-- ---------------------------------------------------------------- itens usados na criatura

-- alvo: esfera cheia ou a criatura que esta fora; devolve data, entry (se fora), ball
function Tamer.resolveTarget(player, target)
	if not target then
		return nil
	end
	if target:isItem() then
		local data = Tamer.read(target)
		if not data then
			return nil
		end
		local entry = Tamer.getEntry(player)
		if entry and entry.data.uid == data.uid then
			return entry.data, entry, target
		end
		return data, nil, target
	end
	if target:isCreature() then
		local entry = Tamer.entryBySummon(target:getId())
		if entry and Tamer.bySummon[target:getId()] == player:getId() then
			return entry.data, entry, Tamer.findBall(player, entry.data.uid)
		end
	end
	return nil
end

function Tamer.useItem(player, item, target)
	local info = TAMER.items[item:getId()]
	local data, entry, ball = Tamer.resolveTarget(player, target)
	if not data then
		Tamer.message(player, string.format("Use %s em uma esfera com criatura ou na sua criatura.", info.name))
		return false
	end
	local name = Tamer.displayName(data)
	local summon = entry and Creature(entry.cid)
	local effectPos = summon and summon:getPosition() or player:getPosition()

	if info.kind == "heal" then
		if data.hp <= 0 then
			Tamer.message(player, string.format("%s está desmaiada; cure com uma Essencia Revigorante.", name))
			return false
		end
		if summon then
			if summon:getHealth() >= summon:getMaxHealth() then
				Tamer.message(player, string.format("%s já está com a vida cheia.", name))
				return false
			end
			summon:addHealth(math.floor(summon:getMaxHealth() * info.percent / 100))
		else
			if data.hp >= 1 then
				Tamer.message(player, string.format("%s já está com a vida cheia.", name))
				return false
			end
			data.hp = math.min(1, data.hp + info.percent / 100)
		end
		effectPos:sendMagicEffect(CONST_ME_MAGIC_GREEN)
	elseif info.kind == "revive" then
		if data.hp > 0 then
			Tamer.message(player, string.format("%s não está desmaiada.", name))
			return false
		end
		data.hp = info.percent / 100
		effectPos:sendMagicEffect(CONST_ME_HOLYAREA)
		Tamer.message(player, string.format("%s se recuperou!", name))
	elseif info.kind == "level" then
		if data.level >= TAMER.maxLevel then
			Tamer.message(player, string.format("%s já está no nível máximo.", name))
			return false
		end
		item:remove(1)
		Tamer.addExperience(player, data, Tamer.expForLevel(data.level + 1) - data.exp, entry, ball)
		return true
	elseif info.kind == "vitamin" then
		if not Tamer.addEvs(data, { [info.stat] = info.amount }) then
			Tamer.message(player, string.format("%s não pode mais treinar %s.", name, TAMER_STAT_NAMES[info.stat]))
			return false
		end
		if summon then
			applyStats(summon, entry)
		end
		effectPos:sendMagicEffect(CONST_ME_MAGIC_BLUE)
		Tamer.message(player, string.format("%s: %s +%d EV (agora %d).", name, TAMER_STAT_NAMES[info.stat], info.amount, data.ev[info.stat]))
	elseif info.kind == "stone" then
		local species = Tamer.getSpecies(data.species)
		local to
		for _, evolution in ipairs(species.evolutions or {}) do
			if evolution.item == item:getId() and Tamer.getSpecies(evolution.to) then
				to = evolution.to
				break
			end
		end
		if not to then
			Tamer.message(player, string.format("%s não tem efeito em %s.", info.name, name))
			return false
		end
		item:remove(1)
		Tamer.evolve(player, data, entry, to)
		if entry then
			Tamer.save(player, entry)
		elseif ball then
			Tamer.write(ball, data)
		end
		Tamer.sendParty(player)
		return true
	end

	item:remove(1)
	if entry then
		Tamer.save(player, entry)
	elseif ball then
		Tamer.write(ball, data)
	end
	Tamer.sendParty(player)
	return true
end

function Tamer.rename(player, uid, name)
	name = (name or ""):gsub("^%s+", ""):gsub("%s+$", ""):gsub("%s+", " ")
	if name ~= "" and (#name > 16 or not name:match("^[%a][%a ]*$")) then
		Tamer.message(player, "Apelido inválido: use só letras sem acento e espaços (até 16).")
		return false
	end
	local ball = Tamer.findBall(player, uid)
	local data = ball and Tamer.read(ball)
	if not data then
		return false
	end
	local entry = Tamer.getEntry(player)
	if entry and entry.data.uid == uid then
		data = entry.data
	end
	if data.ot ~= "" and data.ot ~= player:getName() then
		Tamer.message(player, "Só quem capturou a criatura pode dar apelido.")
		return false
	end
	data.nick = name
	Tamer.write(ball, data)
	if entry and entry.data.uid == uid then
		respawn(player, entry)
	end
	Tamer.message(player, name == "" and "Apelido removido." or string.format("Agora ela se chama %s.", name))
	Tamer.sendParty(player)
	return true
end

-- ---------------------------------------------------------------- interface (client)

local function moveInfo(id, slot)
	local move = TAMER_MOVES[id]
	local typeInfo = TAMER_TYPES[move.type] or TAMER_TYPES.normal
	return {
		slot = slot, id = id, name = move.name, type = typeInfo.name, color = typeInfo.color, icon = move.icon or "",
		power = move.power or 0, range = move.range or 0, area = move.area or 0, cooldown = move.cooldown,
		shape = move.shape or "", length = move.length or 0, radius = move.radius or 0,
		heal = move.heal or 0, drain = move.drain or 0,
		buff = move.buff and (move.buff.stat == "def" and "Defesa" or "Dano") or "",
	}
end

function Tamer.describe(data, player)
	local species = Tamer.getSpecies(data.species)
	local stats = Tamer.calcStats(data)
	local nature = Tamer.getNature(data)
	local abilityId = Tamer.getAbilityId(data)
	local ability = TAMER_ABILITIES[abilityId] or { name = abilityId or "-", description = "" }
	local passives = {}
	for _, id in ipairs(Tamer.getAbilities(data)) do
		local info = TAMER_ABILITIES[id] or { name = id, description = "" }
		passives[#passives + 1] = { name = info.name, description = info.description }
	end
	local mtype = MonsterType(data.species)
	local outfit = mtype and mtype:outfit() or {}
	local ballInfo = Tamer.ballByKey(data.ball)

	local types = {}
	for _, t in ipairs(species.types) do
		local info = TAMER_TYPES[t]
		types[#types + 1] = { name = info.name, color = info.color }
	end
	local statList = {}
	for _, stat in ipairs(TAMER_STATS) do
		statList[#statList + 1] = {
			id = stat, name = TAMER_STAT_NAMES[stat], base = species.base[stat], iv = data.iv[stat], ev = data.ev[stat], value = stats[stat],
			nature = (nature.up == stat and 1) or (nature.down == stat and -1) or 0,
		}
	end
	local moves = {}
	for slot, id in ipairs(Tamer.getMoves(data)) do
		moves[#moves + 1] = moveInfo(id, slot)
	end
	-- ícones distintos na barra: um ícone repetido no mesmo Pokémon vira o próximo livre do tipo do golpe
	local usedIcons = {}
	local function uniqueIcon(info, moveId)
		local move = TAMER_MOVES[moveId]
		local pool = TAMER_ICON_POOLS and move and TAMER_ICON_POOLS[move.type]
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
	for slot, id in ipairs(Tamer.getMoves(data)) do
		uniqueIcon(moves[slot], id)
	end
	local attackPassives = {}
	for _, passive in ipairs(species.passives or {}) do
		local move = TAMER_MOVES[passive.move]
		if move then
			local info = moveInfo(passive.move, 0)
			info.trigger = passive.trigger
			info.chance = passive.chance
			info.power = math.floor((move.power or 0) * TAMER.passivePower)
			info.cooldown = TAMER.passiveCooldown
			uniqueIcon(info, passive.move)
			attackPassives[#attackPassives + 1] = info
		end
	end
	local nextMoves = {}
	for _, entry in ipairs(species.moves) do
		if entry[1] > data.level and TAMER_MOVES[entry[2]] then
			nextMoves[#nextMoves + 1] = { level = entry[1], name = TAMER_MOVES[entry[2]].name }
		end
	end
	local evolutions = {}
	for _, evolution in ipairs(species.evolutions or {}) do
		local item = evolution.item and TAMER.items[evolution.item]
		evolutions[#evolutions + 1] = { to = Tamer.speciesName(evolution.to), level = evolution.level or 0, item = item and item.name or "" }
	end
	local evTotal = 0
	for _, stat in ipairs(TAMER_STATS) do
		evTotal = evTotal + data.ev[stat]
	end

	local entry = player and Tamer.getEntry(player)
	local out = entry and entry.data.uid == data.uid
	local summon = out and Creature(entry.cid)
	return {
		uid = data.uid, species = Tamer.speciesName(data.species), nick = data.nick, name = Tamer.displayName(data),
		level = data.level, exp = data.exp, expLevel = Tamer.expForLevel(data.level),
		expNext = data.level < TAMER.maxLevel and Tamer.expForLevel(data.level + 1) or data.exp,
		hp = data.hp, fainted = data.hp <= 0, out = out and true or false, shiny = data.shiny, ot = data.ot,
		health = summon and summon:getHealth() or math.floor(stats.hp * math.max(0, data.hp) + 0.5),
		maxHealth = summon and summon:getMaxHealth() or stats.hp,
		nature = { name = nature.name, up = nature.up and TAMER_STAT_NAMES[nature.up] or "", down = nature.down and TAMER_STAT_NAMES[nature.down] or "" },
		ability = { name = ability.name, description = ability.description }, abilities = passives,
		passives = attackPassives,
		types = types, stats = statList, evTotal = evTotal, evMax = TAMER.maxEvTotal,
		moves = moves, nextMoves = nextMoves, evolutions = evolutions,
		catchRate = species.catchRate,
		ball = ballInfo and ballInfo.name or "", lookType = Tamer.addonLook(data) or outfit.lookType or 0,
		addons = Tamer.addonLooks(data), addon = data.addon or 0,
		lookHead = outfit.lookHead or 0, lookBody = outfit.lookBody or 0, lookLegs = outfit.lookLegs or 0,
		lookFeet = outfit.lookFeet or 0, lookAddons = outfit.lookAddons or 0,
	}
end

-- ids (do client) das esferas cheias: na mochila o client troca o desenho delas pelo Pokémon parado (balllooks)
function Tamer.filledClientIds()
	if not Tamer.filledIds then
		local ids, seen = {}, {}
		for _, ball in pairs(TAMER.balls) do
			local clientId = ItemType(ball.filled):getClientId()
			if not seen[clientId] then
				seen[clientId] = true
				ids[#ids + 1] = clientId
			end
		end
		Tamer.filledIds = ids
	end
	return Tamer.filledIds
end

-- aparência do Pokémon de cada esfera pedida pelo client: items = { { cid, slot, id }, ... } (slot do container)
function Tamer.sendBallLooks(player, items)
	local list = {}
	for _, entry in ipairs(items) do
		local container = player:getContainerById(entry.cid)
		local item = container and container:getItem(entry.slot)
		if item and item:getType():getClientId() == entry.id and Tamer.isFilledBall(item) then
			local data = Tamer.read(item)
			local mtype = data and MonsterType(data.species)
			local outfit = mtype and mtype:outfit() or {}
			if data then
				list[#list + 1] = { cid = entry.cid, slot = entry.slot, id = entry.id,
					lookType = Tamer.addonLook(data) or outfit.lookType or 0, fainted = data.hp <= 0, shiny = data.shiny }
			end
		end
	end
	Tamer.send(player, { action = "balllooks", list = list })
end

-- ids (do client) dos itens que precisam de alvo: o client passa a oferecer "Usar com" neles
function Tamer.useWithClientIds()
	if not Tamer.clientIds then
		local ids = {}
		for id in pairs(TAMER.balls) do
			ids[#ids + 1] = ItemType(id):getClientId()
		end
		for id in pairs(TAMER.items) do
			ids[#ids + 1] = ItemType(id):getClientId()
		end
		Tamer.clientIds = ids
	end
	return Tamer.clientIds
end

function Tamer.sendParty(player)
	local creatures = {}
	for _, ball in ipairs(Tamer.listBalls(player)) do
		local data = Tamer.read(ball)
		if data then
			local entry = Tamer.getEntry(player)
			if entry and entry.data.uid == data.uid then
				data = entry.data
			end
			local info = Tamer.describe(data, player)
			info.clientId = ball:getType():getClientId()
			creatures[#creatures + 1] = info
		end
	end
	local entry = Tamer.getEntry(player)
	local summon = entry and Creature(entry.cid)
	Tamer.send(player, { action = "party", creatures = creatures, active = entry and entry.data.uid or "",
		activeCid = summon and summon:getId() or 0, useWith = Tamer.useWithClientIds(), filledIds = Tamer.filledClientIds(),
		auto = Tamer.isAuto(player), hold = summon and summon:isHoldingPosition() or false })
end
