-- Build do Pokémon: o lado do servidor do módulo game_pokebuild (opcode TAMER_BUILD.opcode). Regras e sets em
-- lib/tamer_build.lua. O client manda JSON simples:
--   {action="list"}                                  lista as esferas da mochila
--   {action="reroll", uid}                           sorteia os IVs de novo (gasta 1 IV Reroll Ticket)
--   {action="ev", uid, hp, atk, def, spatk, spdef, speed}   distribui pontos de EV livres
--   {action="equip", uid, item}                      equipa a peça (id do item) que está na mochila, no slot dela
--   {action="unequip", uid, slot}                    devolve a peça para a mochila
-- Toda resposta é a lista atualizada ({action="list", ...}); avisos vão por toast.
-- Clique direito (usar) numa peça de set na mochila: equipa no Pokémon que está fora da esfera.

local CHUNK = 8000
local COOLDOWN = 400 -- ms entre ações de um jogador
local lastAction = {}

local function send(player, data)
	local json = Tamer.encode(data)
	if #json <= CHUNK then
		player:sendExtendedOpcode(TAMER_BUILD.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(TAMER_BUILD.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

-- status no formato do PKMD: { { stat = "ATK", value = 80 }, ... } (valores em %)
local function statList(stats)
	local out = {}
	for _, key in ipairs(TAMER_BUILD.statOrder) do
		if stats[key] and stats[key] > 0 then
			out[#out + 1] = { stat = TAMER_BUILD.statLabels[key], value = stats[key] }
		end
	end
	return out
end

local function pieceInfo(itemId)
	local info = TAMER_SET_PIECES[itemId]
	if not info then
		return nil
	end
	local piece = info.piece
	local tier = Tamer.setTier(info.set)
	-- golpe(s) que a passiva dispara de verdade (o nome do PKMD pode ser outro)
	local castNames, seenMove = {}, {}
	for _, moveId in ipairs(piece.passiveCast and piece.passiveCast.moves or {}) do
		local move = TAMER_MOVES[moveId]
		if move and not seenMove[move.name] then
			seenMove[move.name] = true
			castNames[#castNames + 1] = move.name
		end
	end
	return { id = itemId, clientId = ItemType(itemId):getClientId(), name = piece.name, slot = piece.slot,
		set = info.set.name, category = info.set.category, source = info.set.source or "",
		bonus = statList(piece.stats), elemental = piece.elementalText or "", passive = piece.passive or "",
		passiveCast = table.concat(castNames, ", "),
		extra = piece.extra or "", tier = tier.name, tierColor = tier.color, tierIndex = info.set.tier,
		chance = Tamer.setChance(info.set) }
end

local function creatureInfo(player, data)
	local info = Tamer.describe(data, player)
	local equip = {}
	for _, slot in ipairs(TAMER_BUILD.slots) do
		equip[slot] = pieceInfo(data["eq_" .. slot] or 0) or false
	end
	local elemental = {}
	for typeId, value in pairs(Tamer.equipElemental(data)) do
		elemental[#elemental + 1] = { stat = TAMER_TYPES[typeId] and TAMER_TYPES[typeId].name or typeId, value = value }
	end
	table.sort(elemental, function(a, b) return a.value > b.value end)
	local set = Tamer.fullSet(data)
	local ivs, evs = {}, {}
	local ivTotal = 0
	for _, stat in ipairs(TAMER_STATS) do
		ivs[#ivs + 1] = { id = stat, name = TAMER_STAT_SHORT[stat], value = data.iv[stat] }
		evs[#evs + 1] = { id = stat, name = TAMER_STAT_SHORT[stat], value = data.ev[stat] }
		ivTotal = ivTotal + data.iv[stat]
	end
	return {
		uid = data.uid, name = info.name, species = info.species, level = data.level, shiny = data.shiny,
		lookType = info.lookType, tier = Tamer.getTier(data).name, tierColor = Tamer.getTier(data).color,
		ivs = ivs, perfection = math.floor(ivTotal * 100 / (#TAMER_STATS * TAMER.maxIv) + 0.5),
		evs = evs, evFree = Tamer.evFree(data), evTotal = info.evTotal,
		equip = equip, totals = statList(Tamer.equipStats(data)), elemental = elemental,
		fullSet = set and { name = set.name, text = set.fullText or "Sem bônus de set completo.",
			tier = Tamer.setTier(set).name, tierColor = Tamer.setTier(set).color } or false,
	}
end

-- peças de set que o jogador carrega (equipamento do treinador e mochilas)
local function ownedPieces(player)
	local counts = {}
	local function count(item)
		if TAMER_SET_PIECES[item:getId()] then
			counts[item:getId()] = (counts[item:getId()] or 0) + math.max(1, item:getCount())
		end
	end
	for slot = CONST_SLOT_HEAD, CONST_SLOT_AMMO do
		local item = player:getSlotItem(slot)
		if item then
			count(item)
			if item:isContainer() then
				for _, inner in ipairs(item:getItems(true)) do
					count(inner)
				end
			end
		end
	end
	local out = {}
	for itemId, amount in pairs(counts) do
		local info = pieceInfo(itemId)
		info.count = amount
		out[#out + 1] = info
	end
	table.sort(out, function(a, b) return a.id < b.id end)
	return out
end

local function sendList(player, selected)
	local list = {}
	local entry = Tamer.getEntry(player)
	for _, ball in ipairs(Tamer.listBalls(player)) do
		local data = Tamer.read(ball)
		if data then
			if entry and entry.data.uid == data.uid then
				data = entry.data
			end
			list[#list + 1] = creatureInfo(player, data)
		end
	end
	send(player, {
		action = "list", creatures = list, selected = selected or "", tickets = player:getItemCount(TAMER_BUILD.ticket),
		ticketClientId = ItemType(TAMER_BUILD.ticket):getClientId(), evMaxStat = TAMER.maxEv, evMaxTotal = TAMER.maxEvTotal,
		pieces = ownedPieces(player),
	})
end

local function fail(player, text)
	player:sendToast("Build", text, "error")
end

local function reroll(player, uid)
	if player:getItemCount(TAMER_BUILD.ticket) < 1 then
		return fail(player, "Você precisa de um IV Reroll Ticket.")
	end
	local ok, err = Tamer.modify(player, uid, function(data)
		for _, stat in ipairs(TAMER_STATS) do
			data.iv[stat] = math.random(0, TAMER.maxIv)
		end
		return true
	end)
	if not ok then
		return fail(player, err or "Não foi possível sortear.")
	end
	player:removeItem(TAMER_BUILD.ticket, 1)
	player:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
	player:sendToast("IVs sorteados", "Os IVs do Pokémon foram sorteados de novo.", "success")
end

local function distribute(player, uid, wanted)
	local ok, err = Tamer.modify(player, uid, function(data)
		local free = Tamer.evFree(data)
		local asked = 0
		for _, stat in ipairs(TAMER_STATS) do
			asked = asked + (wanted[stat] or 0)
		end
		if asked <= 0 then
			return nil, "Escolha onde colocar os pontos."
		end
		if asked > free then
			return nil, string.format("Só há %d pontos livres.", free)
		end
		for _, stat in ipairs(TAMER_STATS) do
			if data.ev[stat] + (wanted[stat] or 0) > TAMER.maxEv then
				return nil, string.format("%s passaria de %d.", TAMER_STAT_SHORT[stat], TAMER.maxEv)
			end
		end
		for _, stat in ipairs(TAMER_STATS) do
			data.ev[stat] = data.ev[stat] + (wanted[stat] or 0)
		end
		data.evSpent = (data.evSpent or 0) + asked
		return asked
	end)
	if not ok then
		return fail(player, err or "Não foi possível distribuir.")
	end
	player:sendToast("EVs distribuídos", string.format("%d ponto%s de EV aplicado%s.", ok, ok == 1 and "" or "s",
		ok == 1 and "" or "s"), "success")
end

local function validSlot(slot)
	for _, s in ipairs(TAMER_BUILD.slots) do
		if s == slot then
			return true
		end
	end
	return false
end

local function equip(player, uid, itemId)
	local item = TAMER_SET_PIECES[itemId] and player:getItemById(itemId, true)
	if not item then
		return fail(player, "A peça precisa estar na sua mochila.")
	end
	local ok, err = Tamer.equipPiece(player, uid, item)
	if not ok then
		fail(player, err)
	end
end

local function unequip(player, uid, slot)
	if not validSlot(slot) then
		return
	end
	local old
	local ok, err = Tamer.modify(player, uid, function(data)
		old = data["eq_" .. slot] or 0
		if old == 0 then
			return nil, "Esse slot está vazio."
		end
		data["eq_" .. slot] = 0
		return true
	end)
	if not ok then
		return fail(player, err or "Não foi possível desequipar.")
	end
	player:addItem(old, 1)
end

local opcodeEvent = CreatureEvent("PokeBuildOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= TAMER_BUILD.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	local uid = buffer:match('"uid"%s*:%s*"([^"]+)"')
	if action ~= "list" then
		local now = os.mtime()
		if lastAction[player:getId()] and now - lastAction[player:getId()] < COOLDOWN then
			return sendList(player, uid)
		end
		lastAction[player:getId()] = now
	end
	if action == "reroll" and uid then
		reroll(player, uid)
	elseif action == "ev" and uid then
		local wanted = {}
		for _, stat in ipairs(TAMER_STATS) do
			wanted[stat] = math.max(0, tonumber(buffer:match('"' .. stat .. '"%s*:%s*(%d+)')) or 0)
		end
		distribute(player, uid, wanted)
	elseif action == "equip" and uid then
		equip(player, uid, tonumber(buffer:match('"item"%s*:%s*(%d+)')) or 0)
	elseif action == "unequip" and uid then
		unequip(player, uid, buffer:match('"slot"%s*:%s*"(%w+)"'))
	end
	sendList(player, uid)
	Tamer.sendParty(player)
end

opcodeEvent:register()

-- clique direito na peça: vai direto para o Pokémon que está fora da esfera
local useAction = Action()

function useAction.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	local entry = Tamer.getEntry(player)
	if not entry then
		fail(player, "Chame o seu Pokémon para fora da esfera para equipar a peça.")
		return true
	end
	local ok, err = Tamer.equipPiece(player, entry.data.uid, item)
	if not ok then
		fail(player, err)
		return true
	end
	sendList(player, entry.data.uid)
	Tamer.sendParty(player)
	return true
end

for itemId in pairs(TAMER_SET_PIECES) do
	useAction:id(itemId)
end
useAction:register()

local loginEvent = CreatureEvent("PokeBuildLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PokeBuildOpcode")
	return true
end

loginEvent:register()
