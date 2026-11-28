-- Gacha: sorteio de itens pelo modulo game_gacha do client (OTCv8).
-- Tudo e decidido aqui no servidor: custo, sorteio, pity e entrega. O client so mostra.
-- Protocolo: opcode estendido GACHA_OPCODE com JSON.
--   client -> servidor: {"action":"open"} | {"action":"pull","data":{"count":1|10}}
--   servidor -> client: {"action":"info",...} | {"action":"result",...} | {"action":"error","message":...}

local GACHA_OPCODE = 210

local config = {
	name = "Banner do Aventureiro",
	pullCost = 1000,   -- gold por giro
	tenPullCost = 9000, -- x10 com desconto
	-- pity no padrao atual de gacha (Genshin Impact / Honkai: Star Rail / Zenless Zone Zero):
	-- lendario = "5 estrelas", epico = "4 estrelas"
	pity = 90,           -- hard pity: lendario garantido neste giro
	softPityStart = 74,  -- soft pity: a partir deste giro a chance do lendario sobe...
	softPityStep = 6,    -- ...6% a cada giro (74: 6.6%, 75: 12.6%, ...)
	epicPity = 10,       -- epico ou melhor garantido a cada 10 giros (conta entre giros)
	cooldown = 1000,     -- ms entre giros, evita spam
	storagePity = 45001, -- giros desde o ultimo lendario
	storageTotal = 45002, -- total de giros
	storageEpicPity = 45003, -- giros desde o ultimo epico ou melhor

	-- chance base em porcentagem, a soma deve dar 100 (ordem: da mais comum para a mais rara)
	rarities = {
		{ id = "common", name = "Comum", chance = 74.29 },
		{ id = "rare", name = "Raro", chance = 20 },
		{ id = "epic", name = "Épico", chance = 5.1 },
		{ id = "legendary", name = "Lendário", chance = 0.6 },
		{ id = "mythic", name = "Mítico", chance = 0.01 }, -- acima do lendario, sem pity
	},

	-- itemId, count; dentro de cada raridade todos tem a mesma chance
	pool = {
		common = {
			{ itemId = 7618, count = 10 }, -- health potion
			{ itemId = 7620, count = 10 }, -- mana potion
			{ itemId = 2152, count = 5 }, -- platinum coin
			{ itemId = 2645, count = 1 }, -- steel boots
			{ itemId = 2476, count = 1 }, -- knight armor
		},
		rare = {
			{ itemId = 7591, count = 10 }, -- great health potion
			{ itemId = 7590, count = 10 }, -- great mana potion
			{ itemId = 2498, count = 1 }, -- royal helmet
			{ itemId = 2492, count = 1 }, -- dragon scale mail
			{ itemId = 2195, count = 1 }, -- boots of haste
		},
		epic = {
			{ itemId = 2472, count = 1 }, -- magic plate armor
			{ itemId = 2400, count = 1 }, -- magic sword
			{ itemId = 2514, count = 1 }, -- mastermind shield
			{ itemId = 2160, count = 5 }, -- crystal coin
		},
		legendary = {
			{ itemId = 2471, count = 1 }, -- golden helmet
			{ itemId = 2646, count = 1 }, -- golden boots
			{ itemId = 2466, count = 1 }, -- golden armor
		},
		mythic = {
			{ itemId = 5903, count = 1 }, -- Ferumbras' hat
			{ itemId = 2494, count = 1 }, -- demon armor
			{ itemId = 2522, count = 1 }, -- great shield
			{ itemId = 2421, count = 1 }, -- thunder hammer
		},
	},
}

local lastPull = {}
local consolidated = {} -- taxa real de cada raridade, calculada mais abaixo (consolidatedOdds)

-- JSON minimo (o TFS 1.4.2 nao traz biblioteca de JSON)
local function encode(value)
	local t = type(value)
	if t == "table" then
		local isArray = #value > 0 or next(value) == nil
		local parts = {}
		if isArray then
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
	elseif t == "number" or t == "boolean" then
		return tostring(value)
	end
	return "null"
end

local function send(player, data)
	player:sendExtendedOpcode(GACHA_OPCODE, encode(data))
end

-- so administrador (conta god) gira de graca; gamemaster e community manager pagam
local function isFree(player)
	return player:getAccountType() >= ACCOUNT_TYPE_GOD
end

local function getPity(player)
	return math.max(0, player:getStorageValue(config.storagePity))
end

local function getEpicPity(player)
	return math.max(0, player:getStorageValue(config.storageEpicPity))
end

local function itemInfo(entry)
	local itemType = ItemType(entry.itemId)
	return {
		itemId = entry.itemId,
		clientId = itemType:getClientId(),
		count = entry.count,
		name = itemType:getName(),
	}
end

local function sendInfo(player)
	local rarities, pool = {}, {}
	for _, rarity in ipairs(config.rarities) do
		rarities[#rarities + 1] = {
			id = rarity.id, name = rarity.name, chance = rarity.chance,
			consolidated = consolidated[rarity.id], -- taxa real a longo prazo, com o pity
		}
		for _, entry in ipairs(config.pool[rarity.id]) do
			local info = itemInfo(entry)
			info.rarity = rarity.id
			pool[#pool + 1] = info
		end
	end
	send(player, {
		action = "info",
		name = config.name,
		pullCost = config.pullCost,
		tenPullCost = config.tenPullCost,
		pity = getPity(player),
		pityMax = config.pity,
		softPityStart = config.softPityStart,
		epicPity = getEpicPity(player),
		epicPityMax = config.epicPity,
		balance = player:getTotalMoney(),
		free = isFree(player),
		rarities = rarities,
		pool = pool,
	})
end

-- posicao de cada raridade (1 = mais comum), para comparar "no minimo X"
local rank = {}
for i, rarity in ipairs(config.rarities) do
	rank[rarity.id] = i
end

-- pity = giros desde o ultimo lendario, epicPity = giros desde o ultimo epico ou melhor
local function rollRarity(pity, epicPity)
	local pull = pity + 1
	-- soft pity: a chance extra do lendario sai do comum
	local bonus = math.max(0, pull - config.softPityStart + 1) * config.softPityStep
	local roll = math.random() * 100
	local chosen = config.rarities[1].id
	for _, rarity in ipairs(config.rarities) do
		local chance = rarity.chance
		if rarity.id == "legendary" then
			chance = chance + bonus
		elseif rarity.id == "common" then
			chance = math.max(0, chance - bonus)
		end
		if roll < chance then
			chosen = rarity.id
			break
		end
		roll = roll - chance
	end
	-- hard pity garante no minimo lendario (o giro ainda pode virar mitico)
	local minimum = nil
	if pull >= config.pity then
		minimum = "legendary"
	elseif epicPity + 1 >= config.epicPity then
		minimum = "epic"
	end
	if minimum and rank[chosen] < rank[minimum] then
		chosen = minimum
	end
	return chosen
end

-- probabilidade exata de cada raridade num giro, dado o estado do pity (mesma regra do rollRarity)
local function rarityOdds(pity, epicPity)
	local pull = pity + 1
	local bonus = math.max(0, pull - config.softPityStart + 1) * config.softPityStep
	local odds, start = {}, 0
	for _, rarity in ipairs(config.rarities) do
		local chance = rarity.chance
		if rarity.id == "legendary" then
			chance = chance + bonus
		elseif rarity.id == "common" then
			chance = math.max(0, chance - bonus)
		end
		-- o sorteio e math.random() * 100: so conta a parte do intervalo que fica abaixo de 100
		odds[rarity.id] = math.max(0, math.min(100, start + chance) - start) / 100
		start = start + chance
	end
	local minimum = (pull >= config.pity and "legendary") or (epicPity + 1 >= config.epicPity and "epic") or nil
	if minimum then
		for _, rarity in ipairs(config.rarities) do
			if rank[rarity.id] < rank[minimum] then
				odds[minimum] = odds[minimum] + odds[rarity.id]
				odds[rarity.id] = 0
			end
		end
	end
	return odds
end

-- taxa real (consolidada) de cada raridade a longo prazo, contando soft/hard pity e a garantia do epico:
-- distribuicao estacionaria da cadeia de Markov (pity do lendario x pity do epico), feita na carga do script
local function consolidatedOdds()
	local E = config.epicPity
	local count = config.pity * E
	-- transicoes pre-calculadas em arrays: estado i -> (destino, probabilidade, raridade)
	local fromOdds, nextState, prob = {}, {}, {}
	for p = 0, config.pity - 1 do
		for e = 0, E - 1 do
			local i = p * E + e + 1
			local odds = rarityOdds(p, e)
			fromOdds[i] = odds
			local targets, probs = {}, {}
			for id, chance in pairs(odds) do
				if chance > 0 then
					local np = rank[id] >= rank.legendary and 0 or math.min(p + 1, config.pity - 1)
					local ne = rank[id] >= rank.epic and 0 or math.min(e + 1, E - 1)
					targets[#targets + 1] = np * E + ne + 1
					probs[#probs + 1] = chance
				end
			end
			nextState[i], prob[i] = targets, probs
		end
	end
	local dist = {}
	for i = 1, count do
		dist[i] = 0
	end
	dist[1] = 1
	for _ = 1, 5000 do
		local nextDist = {}
		for i = 1, count do
			nextDist[i] = 0
		end
		for i = 1, count do
			local mass = dist[i]
			if mass > 0 then
				local targets, probs = nextState[i], prob[i]
				for k = 1, #targets do
					nextDist[targets[k]] = nextDist[targets[k]] + mass * probs[k]
				end
			end
		end
		-- para quando a distribuicao parar de mudar
		local delta = 0
		for i = 1, count do
			delta = math.max(delta, math.abs(nextDist[i] - dist[i]))
		end
		dist = nextDist
		if delta < 1e-12 then
			break
		end
	end
	local total = {}
	for i = 1, count do
		for id, chance in pairs(fromOdds[i]) do
			total[id] = (total[id] or 0) + dist[i] * chance * 100
		end
	end
	return total
end

consolidated = consolidatedOdds()

-- mochila; sem espaco/capacidade vai para o depot da cidade do jogador (o id do depot e o da cidade)
-- e, se nao houver depot, para o inbox. FLAG_NOLIMIT: o depot tem limite de itens e o inbox recusa
-- tudo sem ela (Inbox::queryAdd); -1 = INDEX_WHEREEVER, que nao e exportado para o Lua
local function deliver(player, entry)
	if player:addItem(entry.itemId, entry.count, false) then
		return "bag"
	end
	local town = player:getTown()
	local depot = town and player:getDepotChest(town:getId(), true)
	if depot and depot:addItem(entry.itemId, entry.count, -1, FLAG_NOLIMIT) then
		return "depot"
	end
	local inbox = player:getInbox()
	if inbox and inbox:addItem(entry.itemId, entry.count, -1, FLAG_NOLIMIT) then
		return "inbox"
	end
	return nil
end

local function pull(player, count)
	local now = os.mtime()
	local id = player:getId()
	if lastPull[id] and now - lastPull[id] < config.cooldown then
		-- precisa responder: o client trava os botoes ate receber algo
		send(player, { action = "error", message = "Aguarde um instante antes de girar de novo." })
		return
	end
	lastPull[id] = now

	local cost = count == 10 and config.tenPullCost or config.pullCost
	if not isFree(player) then
		if player:getTotalMoney() < cost then
			send(player, { action = "error", message = "Você precisa de " .. cost .. " gold para girar." })
			return
		end
		if not player:removeTotalMoney(cost) then
			send(player, { action = "error", message = "Não foi possível cobrar o giro." })
			return
		end
	end

	local pity = getPity(player)
	local epicPity = getEpicPity(player)
	local results = {}
	for i = 1, count do
		local rarity = rollRarity(pity, epicPity)
		-- lendario ou melhor (mitico) zera o pity; epico ou melhor zera o pity do epico
		pity = rank[rarity] >= rank.legendary and 0 or pity + 1
		epicPity = rank[rarity] >= rank.epic and 0 or epicPity + 1

		local list = config.pool[rarity]
		local entry = list[math.random(#list)]
		local info = itemInfo(entry)
		info.rarity = rarity
		info.delivered = deliver(player, entry) or "lost"
		results[#results + 1] = info
	end

	player:setStorageValue(config.storagePity, pity)
	player:setStorageValue(config.storageEpicPity, epicPity)
	player:setStorageValue(config.storageTotal, math.max(0, player:getStorageValue(config.storageTotal)) + count)

	send(player, {
		action = "result",
		results = results,
		pity = pity,
		pityMax = config.pity,
		epicPity = epicPity,
		epicPityMax = config.epicPity,
		balance = player:getTotalMoney(),
	})
end

local opcodeEvent = CreatureEvent("GachaOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= GACHA_OPCODE then
		return
	end
	-- o client manda JSON simples; basta ler os dois campos usados
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendInfo(player)
	elseif action == "pull" then
		local count = tonumber(buffer:match('"count"%s*:%s*(%d+)'))
		pull(player, count == 10 and 10 or 1)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("GachaLogin")

function loginEvent.onLogin(player)
	player:registerEvent("GachaOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("GachaLogout")

function logoutEvent.onLogout(player)
	lastPull[player:getId()] = nil
	return true
end

logoutEvent:register()
