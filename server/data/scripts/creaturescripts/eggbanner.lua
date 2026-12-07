-- Egg Banner: gacha de Pokémon do Domador pelo módulo game_eggbanner do client (OTCv8).
-- Cada giro gasta um egg da mochila e entrega uma criatura numa esfera cheia, igual à captura.
-- Tudo é decidido aqui no servidor; o client só mostra.
-- Protocolo: opcode estendido EGG_BANNER.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"pull","data":{"banner":id,"count":1|10}}
--                       {"action":"buy","data":{"banner":id,"species":nome}} | {"action":"pity","data":{"banner":id}}
--   servidor -> client: {"action":"info",...} | {"action":"result",...} | {"action":"error","message":...}
--
-- Regras:
--   garantido: um lendário ou melhor em até `pity` giros, contado por banner
--   Celebi: se os 10 de um giro x10 forem comuns, ele volta no tempo e sorteia uma nova lista (uma vez)
--   pontos: cada egg aberto dá `pointsPerEgg`; na loja do banner troca por uma criatura (1 por banner)
--   God Banner: banner com `god = true` usa a lista `godPool` (1 mítico, 4 lendários, 1 épico) e tem piedade;
--     os outros usam `pool` (1 lendário, 2 épicos) e não têm mítico nem piedade
--   piedade (só no God): a cada `pityGoal` eggs abertos nele o jogador tenta a sorte num dos míticos

local EGG_BANNER = {
	opcode = 212,
	eggItem = 2695, -- egg
	pointsPerEgg = 1,
	pity = 90,
	cooldown = 1000, -- ms entre ações, evita spam

	-- chance em porcentagem, soma 100 (da mais comum para a mais rara)
	rarities = {
		{ id = "common", name = "Comum", chance = 62 },
		{ id = "rare", name = "Raro", chance = 27 },
		{ id = "epic", name = "Épico", chance = 9 },
		{ id = "legendary", name = "Lendário", chance = 1.8 },
		{ id = "mythic", name = "Mítico", chance = 0.2 },
	},
	-- nível e esfera da criatura entregue (esfera = TAMER.balls, pelo id)
	reward = {
		common = { level = { 5, 10 }, ball = "simples" },
		rare = { level = { 10, 15 }, ball = "superior" },
		epic = { level = { 15, 20 }, ball = "suprema" },
		legendary = { level = { 30, 35 }, ball = "absoluta" },
		mythic = { level = { 40, 45 }, ball = "absoluta" },
	},

	pityGoal = 2000, -- eggs abertos no God Banner para liberar a piedade
	pityChance = 50, -- % de ganhar um mítico na piedade
	pityMythics = { "mew", "celebi", "jirachi" },

	storagePoints = 45201,
	storageEggsOpened = 45202,
	storageBestRarity = 45204,
	storageBestDex = 45205,
	storagePityBase = 45210, -- + índice do banner: giros desde o último lendário
	storageBoughtBase = 45230, -- + índice do banner: 1 se já usou a loja
	storageGodEggsBase = 45250, -- + índice do banner: eggs abertos no God Banner desde a última piedade

	-- a ordem dos banners define as storages acima: só acrescente no fim
	-- pool: lista normal (1 lendário, 2 épicos, raros e comuns), espécies do Domador (chave de TAMER_SPECIES)
	-- god = true liga o God Banner, que troca a lista pela godPool (1 mítico, 4 lendários, 1 épico) e tem piedade
	-- shop: preço em pontos; só aparecem na loja as espécies da lista em uso
	banners = {
		{
			id = "psiquico", name = "Banner Psíquico", ends = "2026-12-31 23:59",
			colors = { "#6a3fd6", "#ff3b78" },
			god = true,
			pool = {
				legendary = { "mewtwo" },
				epic = { "dragonite", "alakazam" },
				rare = { "growlithe", "abra", "eevee", "slowpoke", "drowzee" },
				common = { "caterpie", "pidgey", "rattata", "magikarp", "weedle", "spearow" },
			},
			godPool = {
				mythic = { "mew" },
				legendary = { "mewtwo", "lugia", "ho-oh", "rayquaza" },
				epic = { "dragonite" },
				rare = { "growlithe", "abra", "eevee", "slowpoke", "drowzee" },
				common = { "caterpie", "pidgey", "rattata", "magikarp", "weedle", "spearow" },
			},
			shop = { dragonite = 60, alakazam = 60, mewtwo = 200, lugia = 200, ["ho-oh"] = 200, rayquaza = 200, mew = 500 },
		},
		{
			id = "celestial", name = "Banner Celestial", ends = "2027-01-15 23:59",
			colors = { "#2f7fd6", "#28dcff" },
			pool = {
				legendary = { "lugia" },
				epic = { "lapras", "ninetales" },
				rare = { "pikachu", "clefairy", "vulpix", "ponyta", "staryu" },
				common = { "pidgey", "spearow", "zubat", "doduo", "oddish", "psyduck" },
			},
			shop = { lapras = 60, ninetales = 60, lugia = 200 },
		},
		{
			id = "dragao", name = "Banner Dragão", ends = "2027-01-31 23:59",
			colors = { "#e86a1c", "#ffb020" },
			pool = {
				legendary = { "rayquaza" },
				epic = { "dragonite", "gyarados" },
				rare = { "charmander", "dratini", "horsea", "growlithe", "onix" },
				common = { "magikarp", "rattata", "geodude", "sandshrew", "ekans", "caterpie" },
			},
			shop = { dragonite = 60, gyarados = 60, rayquaza = 200 },
		},
	},
}

local rank, rarityById = {}, {}
for i, rarity in ipairs(EGG_BANNER.rarities) do
	rank[rarity.id] = i
	rarityById[rarity.id] = rarity
end
local SHOP_ORDER = { "epic", "legendary", "mythic", "rare", "common" }
local SHOWN = { "mythic", "legendary", "epic" } -- raridades que aparecem na janela

local lastAction = {}
local forceCelebi = {} -- [playerId] = true: próximo giro x10 cai no Celebi e traz uma Premier Ball (/eggcelebi)
local speciesByDex = {}

local function getStorage(player, key)
	return math.max(0, player:getStorageValue(key))
end

local function bannerIndex(id)
	for i, banner in ipairs(EGG_BANNER.banners) do
		if banner.id == id then
			return i, banner
		end
	end
	return nil
end

local function endsAt(banner)
	local y, m, d, h, min = banner.ends:match("^(%d+)-(%d+)-(%d+) (%d+):(%d+)$")
	return os.time({ year = tonumber(y), month = tonumber(m), day = tonumber(d), hour = tonumber(h), min = tonumber(min) })
end

local function isOpen(banner)
	return endsAt(banner) > os.time()
end

-- nome e aparência de uma espécie para o client
local function describe(species)
	local mtype = MonsterType(species)
	local outfit = mtype and mtype:outfit() or {}
	local data = TAMER_SPECIES[species] or {}
	return {
		species = species,
		name = mtype and mtype:name() or species,
		look = outfit.lookType or 0,
		head = outfit.lookHead or 0, body = outfit.lookBody or 0, legs = outfit.lookLegs or 0, feet = outfit.lookFeet or 0,
		dex = data.dex,
	}
end

-- lista em uso: a do God Banner quando a flag está ligada
local function activePool(banner)
	return banner.god and banner.godPool or banner.pool
end

local function rarityOf(banner, species)
	for id, list in pairs(activePool(banner)) do
		for _, name in ipairs(list) do
			if name == species then
				return id
			end
		end
	end
	return nil
end

-- JSON em partes, igual ao Domador (o ProtocolGame do OTCv8 junta os prefixos S/P/E)
local CHUNK = 8000
local function send(player, data)
	local json = Tamer.encode(data)
	if #json <= CHUNK then
		player:sendExtendedOpcode(EGG_BANNER.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(EGG_BANNER.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

-- só administrador (conta god) gira de graça, sem egg (como era no gacha de itens); o client não mostra isso
local function isFree(player)
	return player:getAccountType() >= ACCOUNT_TYPE_GOD
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

-- estado do jogador que muda a cada ação (vai junto de info e de cada resposta)
local function playerState(player)
	local best
	local bestDex = player:getStorageValue(EGG_BANNER.storageBestDex)
	if bestDex > 0 and speciesByDex[bestDex] then
		best = describe(speciesByDex[bestDex])
		best.rarity = EGG_BANNER.rarities[player:getStorageValue(EGG_BANNER.storageBestRarity)].id
	end
	local pity, bought, godEggs = {}, {}, {}
	for i, banner in ipairs(EGG_BANNER.banners) do
		pity[banner.id] = getStorage(player, EGG_BANNER.storagePityBase + i)
		bought[banner.id] = player:getStorageValue(EGG_BANNER.storageBoughtBase + i) == 1
		if banner.god then
			godEggs[banner.id] = getStorage(player, EGG_BANNER.storageGodEggsBase + i)
		end
	end
	return {
		eggs = player:getItemCount(EGG_BANNER.eggItem),
		free = isFree(player),
		points = getStorage(player, EGG_BANNER.storagePoints),
		eggsOpened = getStorage(player, EGG_BANNER.storageEggsOpened),
		godEggs = godEggs,
		pity = pity,
		bought = bought,
		best = best,
	}
end

local function sendInfo(player)
	local banners = {}
	for _, banner in ipairs(EGG_BANNER.banners) do
		if isOpen(banner) then
			local pool = activePool(banner)
			local featured, hero = {}, nil
			for _, rarityId in ipairs(SHOWN) do
				for _, species in ipairs(pool[rarityId] or {}) do
					local info = describe(species)
					info.rarity = rarityId
					featured[#featured + 1] = info
					hero = hero or info -- destaque: o mais raro da lista
				end
			end
			local shop = {}
			for _, rarityId in ipairs(SHOP_ORDER) do
				for _, species in ipairs(pool[rarityId] or {}) do
					if banner.shop[species] then
						local info = describe(species)
						info.rarity = rarityId
						info.price = banner.shop[species]
						shop[#shop + 1] = info
					end
				end
			end
			-- raridade sem espécie na lista (mítico fora do God): a chance dela vai para a raridade de baixo
			local rates, carry = {}, 0
			for i = #EGG_BANNER.rarities, 1, -1 do
				local rarity = EGG_BANNER.rarities[i]
				local names = {}
				for _, species in ipairs(pool[rarity.id] or {}) do
					names[#names + 1] = describe(species).name
				end
				if #names > 0 then
					rates[#rates + 1] = { id = rarity.id, name = rarity.name, chance = rarity.chance + carry, species = names }
					carry = 0
				else
					carry = carry + rarity.chance
				end
			end
			banners[#banners + 1] = {
				id = banner.id, name = banner.name, colors = banner.colors, endsIn = endsAt(banner) - os.time(),
				god = banner.god == true, featured = hero, display = featured, shop = shop, rates = rates,
			}
		end
	end
	local mythics = {}
	for _, species in ipairs(EGG_BANNER.pityMythics) do
		mythics[#mythics + 1] = describe(species)
	end
	send(player, {
		action = "info",
		banners = banners,
		pointsPerEgg = EGG_BANNER.pointsPerEgg,
		pityMax = EGG_BANNER.pity,
		pityGoal = EGG_BANNER.pityGoal,
		pityChance = EGG_BANNER.pityChance,
		pityMythics = mythics,
		state = playerState(player),
	})
end

local function rollRarity(pity)
	local roll = math.random() * 100
	local chosen = EGG_BANNER.rarities[1].id
	for _, rarity in ipairs(EGG_BANNER.rarities) do
		if roll < rarity.chance then
			chosen = rarity.id
			break
		end
		roll = roll - rarity.chance
	end
	-- garantido: no giro `pity` vem no mínimo lendário (ainda pode virar mítico)
	if pity + 1 >= EGG_BANNER.pity and rank[chosen] < rank.legendary then
		chosen = "legendary"
	end
	return chosen
end

-- sorteia `count` criaturas a partir do pity; não entrega nada
local function rollList(banner, count, pity)
	local list = {}
	for i = 1, count do
		local rarity = rollRarity(pity)
		local pools = activePool(banner)
		-- raridade sem espécie na lista (mítico fora do God): desce até uma que tenha
		while not pools[rarity] or #pools[rarity] == 0 do
			rarity = EGG_BANNER.rarities[rank[rarity] - 1].id
		end
		pity = rank[rarity] >= rank.legendary and 0 or pity + 1
		local pool = pools[rarity]
		list[i] = { species = pool[math.random(#pool)], rarity = rarity }
	end
	return list, pity
end

-- lista só de comuns, para forçar o Celebi no teste
local function commonList(banner, count)
	local pool = activePool(banner).common
	local list = {}
	for i = 1, count do
		list[i] = { species = pool[math.random(#pool)], rarity = "common" }
	end
	return list
end

-- troca o último da lista pelo mais raro que a lista em uso tiver (Premier Ball = mítico, só no God Banner)
local function forceTopRarity(banner, list)
	local pools = activePool(banner)
	for i = #EGG_BANNER.rarities, 1, -1 do
		local rarity = EGG_BANNER.rarities[i].id
		if pools[rarity] and #pools[rarity] > 0 then
			list[#list] = { species = pools[rarity][math.random(#pools[rarity])], rarity = rarity }
			return rarity
		end
	end
end

-- esfera cheia na mochila; sem espaço vai para o depot da cidade e depois para o inbox
local function deliver(player, species, rarityId)
	local reward = EGG_BANNER.reward[rarityId]
	local ball = Tamer.ballByKey(reward.ball)
	local data = Tamer.newCreature(species, math.random(reward.level[1], reward.level[2]), ball.id, player:getName())
	local where = "bag"
	local item = player:addItem(ball.filled, 1, false)
	if not item then
		local town = player:getTown()
		local depot = town and player:getDepotChest(town:getId(), true)
		item = depot and depot:addItem(ball.filled, 1, -1, FLAG_NOLIMIT)
		where = "depot"
		if not item then
			local inbox = player:getInbox()
			item = inbox and inbox:addItem(ball.filled, 1, -1, FLAG_NOLIMIT)
			where = "inbox"
		end
	end
	if not item then
		return nil, "lost"
	end
	Tamer.write(item, data)
	return data, where
end

local function updateBest(player, species, rarityId)
	local current = player:getStorageValue(EGG_BANNER.storageBestRarity)
	if rank[rarityId] >= current then
		player:setStorageValue(EGG_BANNER.storageBestRarity, rank[rarityId])
		player:setStorageValue(EGG_BANNER.storageBestDex, TAMER_SPECIES[species].dex or 0)
	end
end

local function rewardInfo(species, rarityId, data, where)
	local info = describe(species)
	info.rarity = rarityId
	info.level = data and data.level or 0
	info.shiny = data and data.shiny or false
	info.delivered = where
	return info
end

local function throttled(player)
	local now = os.mtime()
	local id = player:getId()
	if lastAction[id] and now - lastAction[id] < EGG_BANNER.cooldown then
		-- precisa responder: o client trava os botões até receber algo
		sendError(player, "Aguarde um instante.")
		return true
	end
	lastAction[id] = now
	return false
end

local function pull(player, bannerId, count)
	local index, banner = bannerIndex(bannerId)
	if not banner or not isOpen(banner) then
		sendError(player, "Este banner não está disponível.")
		return
	end
	if not isFree(player) then
		if player:getItemCount(EGG_BANNER.eggItem) < count then
			sendError(player, string.format("Você precisa de %d egg%s na mochila.", count, count > 1 and "s" or ""))
			return
		end
		if not player:removeItem(EGG_BANNER.eggItem, count) then
			sendError(player, "Não foi possível usar os eggs.")
			return
		end
	end
	-- missões "abrir eggs" do Battle Pass (creaturescripts/battlepass.lua)
	if BattlePass then
		BattlePass.addProgress(player, "egg", count)
	end

	local pityKey = EGG_BANNER.storagePityBase + index
	local list, pity = rollList(banner, count, getStorage(player, pityKey))
	local forced = count == 10 and forceCelebi[player:getId()]
	if forced then
		forceCelebi[player:getId()] = nil
		list = commonList(banner, count)
	end
	local celebi
	if count == 10 then
		local allCommon = true
		for _, entry in ipairs(list) do
			allCommon = allCommon and entry.rarity == "common"
		end
		if allCommon then
			-- a primeira lista não é entregue nem conta no garantido
			celebi = {}
			for i, entry in ipairs(list) do
				celebi[i] = describe(entry.species)
				celebi[i].rarity = entry.rarity
			end
			list, pity = rollList(banner, count, getStorage(player, pityKey))
			if forced then
				forceTopRarity(banner, list)
				pity = 0
			end
		end
	end
	if banner.god then
		local godKey = EGG_BANNER.storageGodEggsBase + index
		player:setStorageValue(godKey, getStorage(player, godKey) + count)
	end

	-- abre da menor raridade para a maior
	table.sort(list, function(a, b) return rank[a.rarity] < rank[b.rarity] end)
	local results = {}
	for i, entry in ipairs(list) do
		local data, where = deliver(player, entry.species, entry.rarity)
		results[i] = rewardInfo(entry.species, entry.rarity, data, where)
		updateBest(player, entry.species, entry.rarity)
	end

	player:setStorageValue(pityKey, pity)
	player:setStorageValue(EGG_BANNER.storagePoints, getStorage(player, EGG_BANNER.storagePoints) + count * EGG_BANNER.pointsPerEgg)
	player:setStorageValue(EGG_BANNER.storageEggsOpened, getStorage(player, EGG_BANNER.storageEggsOpened) + count)
	Tamer.sendParty(player)

	send(player, {
		action = "result",
		banner = banner.id,
		results = results,
		celebi = celebi,
		points = count * EGG_BANNER.pointsPerEgg,
		state = playerState(player),
	})
end

local function buy(player, bannerId, species)
	local index, banner = bannerIndex(bannerId)
	local price = banner and banner.shop[species]
	if not banner or not isOpen(banner) or not price then
		sendError(player, "Item da loja indisponível.")
		return
	end
	local boughtKey = EGG_BANNER.storageBoughtBase + index
	if player:getStorageValue(boughtKey) == 1 then
		sendError(player, "Você já resgatou um Pokémon deste banner.")
		return
	end
	local points = getStorage(player, EGG_BANNER.storagePoints)
	if points < price then
		sendError(player, "Pontos insuficientes.")
		return
	end
	local rarityId = rarityOf(banner, species)
	local data, where = deliver(player, species, rarityId)
	if not data then
		sendError(player, "Sem espaço para receber a criatura.")
		return
	end
	player:setStorageValue(EGG_BANNER.storagePoints, points - price)
	player:setStorageValue(boughtKey, 1)
	updateBest(player, species, rarityId)
	Tamer.sendParty(player)
	send(player, { action = "bought", reward = rewardInfo(species, rarityId, data, where), state = playerState(player) })
end

local function claimPity(player, bannerId)
	local index, banner = bannerIndex(bannerId)
	if not banner or not banner.god or not isOpen(banner) then
		sendError(player, "A piedade só existe no God Banner.")
		return
	end
	local godKey = EGG_BANNER.storageGodEggsBase + index
	local opened = getStorage(player, godKey)
	if opened < EGG_BANNER.pityGoal then
		sendError(player, string.format("Abra mais %d eggs neste banner para liberar a piedade.", EGG_BANNER.pityGoal - opened))
		return
	end
	player:setStorageValue(godKey, opened - EGG_BANNER.pityGoal)
	local reward
	if math.random() * 100 < EGG_BANNER.pityChance then
		local species = EGG_BANNER.pityMythics[math.random(#EGG_BANNER.pityMythics)]
		local data, where = deliver(player, species, "mythic")
		reward = rewardInfo(species, "mythic", data, where)
		updateBest(player, species, "mythic")
		Tamer.sendParty(player)
	end
	send(player, { action = "pity", won = reward ~= nil, reward = reward, state = playerState(player) })
end

local opcodeEvent = CreatureEvent("EggBannerOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= EGG_BANNER.opcode then
		return
	end
	-- o client manda JSON simples; basta ler os campos usados
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendInfo(player)
		return
	end
	if throttled(player) then
		return
	end
	local bannerId = buffer:match('"banner"%s*:%s*"([%w_]+)"')
	if action == "pull" then
		local count = tonumber(buffer:match('"count"%s*:%s*(%d+)'))
		pull(player, bannerId, count == 10 and 10 or 1)
	elseif action == "buy" then
		buy(player, bannerId, buffer:match('"species"%s*:%s*"([^"]+)"'))
	elseif action == "pity" then
		claimPity(player, bannerId)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("EggBannerLogin")

function loginEvent.onLogin(player)
	player:registerEvent("EggBannerOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("EggBannerLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	forceCelebi[player:getId()] = nil
	return true
end

logoutEvent:register()

-- confere o config quando o servidor termina de subir (os scripts carregam antes dos monstros):
-- toda espécie dos banners precisa existir no Domador
local startupEvent = GlobalEvent("EggBannerCheck")

function startupEvent.onStartup()
	for key, species in pairs(TAMER_SPECIES) do
		-- formas regionais e customizados repetem o número do Pokémon base: o número fica com a espécie original
		if species.dex and not species.variant then
			speciesByDex[species.dex] = key
		end
	end
	for _, banner in ipairs(EGG_BANNER.banners) do
		if banner.god and not banner.godPool then
			print(string.format("[EggBanner] %s: god = true mas não tem godPool (usa a lista normal)", banner.id))
		end
		local known = {}
		for _, pool in ipairs({ banner.pool, banner.godPool }) do -- sem godPool o ipairs para no primeiro
			for rarityId, list in pairs(pool) do
				for _, species in ipairs(list) do
					known[species] = true
					if not TAMER_SPECIES[species] or not MonsterType(species) then
						print(string.format("[EggBanner] %s: espécie '%s' (%s) não existe no Domador", banner.id, species, rarityId))
					end
				end
			end
			if not pool.common or #pool.common == 0 then
				print(string.format("[EggBanner] %s: lista sem comuns (o sorteio precisa de pelo menos um)", banner.id))
			end
		end
		for species in pairs(banner.shop) do
			if not known[species] then
				print(string.format("[EggBanner] %s: '%s' está na loja mas em nenhuma lista", banner.id, species))
			end
		end
	end
	for _, species in ipairs(EGG_BANNER.pityMythics) do
		if not TAMER_SPECIES[species] then
			print(string.format("[EggBanner] piedade: espécie '%s' não existe no Domador", species))
		end
	end
end

startupEvent:register()

-- /eggcelebi (só conta god): o próximo giro x10 do próprio admin sai todo em Poké Ball, o Celebi aparece e a
-- lista nova traz uma Premier Ball (mítico). Fora do God Banner não há mítico: vem a raridade mais alta da lista.
local celebiTest = TalkAction("/eggcelebi")

function celebiTest.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	forceCelebi[player:getId()] = true
	player:sendTextMessage(MESSAGE_INFO_DESCR, "[Egg Banner] Próximo giro x10: Celebi volta no tempo e traz uma Premier Ball "
		.. "(mítico só no God Banner).")
	return false
end

celebiTest:register()
