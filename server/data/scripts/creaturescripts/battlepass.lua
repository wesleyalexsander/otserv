-- Battle Pass pelo módulo game_battlepass do client (OTCv8).
-- Cada temporada tem uma trilha de níveis com uma recompensa grátis e uma premium por nível. O XP do passe vem das
-- missões: as da temporada (só com o Passe Premium) e as diárias (todos), que zeram toda meia-noite (hora do servidor).
-- O Passe Premium tem dois tipos (premiumTiers: Elite e Elite+), comprados com pkmd (a mesma account storage do Altar
-- do Mew), para si ou de presente para outro personagem (online ou offline). Quem tem Elite melhora pagando a diferença.
-- Protocolo: opcode estendido BATTLE_PASS.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"claimAll"} | {"action":"buy","data":{"tier":n}}
--                       {"action":"gift","data":{"tier":n,"name":"Personagem"}}
--                       {"action":"buyLevels","data":{"level":n}} (sobe até o nível n pagando levelPrice por nível)
--                       {"action":"claim","data":{"level":n,"track":"free"|"premium"}}
--   servidor -> client: {"action":"info",...} | {"action":"error","message":...}
--
-- Outros sistemas somam progresso nas missões com BattlePass.addProgress(player, tipo, quantidade):
--   "kill" (monstro derrotado, aqui mesmo), "capture" (lib/tamer.lua), "egg" (eggbanner.lua), "donate" (mew.lua, em kk)
-- GM: /bp xp <n> [nome] | /bp premium [tipo] [nome] | /bp reset [nome] (sem nome: no próprio personagem; reset
-- também funciona com o personagem offline)

local function item(id, count, name)
	return { kind = "item", id = id, count = count or 1, name = name }
end

local function pkmd(count)
	return { kind = "pkmd", count = count, name = "pkmd" }
end

local BATTLE_PASS = {
	opcode = 214,
	season = { id = 1, tag = "TEMPORADA 1", name = "Despertar do Mew", ends = "2026-12-31 23:59" },
	xpPerLevel = 100,
	-- tipos do Passe Premium, do mais simples ao mais completo (o id fica na storagePremium)
	premiumTiers = {
		{ id = 1, name = "Elite", price = 45, bonusLevels = 0 },
		{ id = 2, name = "Elite+", price = 60, bonusLevels = 5 }, -- sobe bonusLevels níveis na hora
	},
	levelPrice = 4, -- pkmd por nível comprado clicando no hexágono do nível
	minLevel = 1, -- nível do personagem para comprar o premium
	coinsStorage = 1, -- account storage com o saldo de pkmd (igual ao Altar do Mew)
	cooldown = 500, -- ms entre ações, evita spam

	storageSeason = 46000,
	storageXp = 46001,
	storagePremium = 46002,
	-- níveis coletados em bits (nível n = 2^(n-1)). A storage é int32, então cada uma guarda 30 níveis: 1-30 aqui,
	-- 31-60 em storage...ClaimedMore + 1, 61-90 em + 2 e assim por diante
	storageFreeClaimed = 46003,
	storagePremiumClaimed = 46004,
	storageFreeClaimedMore = 46300,
	storagePremiumClaimedMore = 46310,
	storageDay = 46005,
	storageGiftNotice = 46006, -- tipo do passe recebido de presente enquanto estava offline (avisa no login)
	storageSeasonMissionBase = 46100, -- + índice da missão: progresso
	storageDailyMissionBase = 46200,

	-- um nível por linha: recompensa grátis (em cima no client) e premium (embaixo)
	levels = {
		{ free = item(2143, 5, "Esfera Simples"), premium = item(2144, 5, "Esfera Superior") },
		{ free = item(4839, 2, "Tônico de Cura"), premium = item(2695, 2, "Egg") },
		{ free = item(2160, 1, "Crystal Coin"), premium = pkmd(3) },
		{ free = item(2143, 10, "Esfera Simples"), premium = item(5022, 3, "Esfera Suprema") },
		{ free = item(2695, 1, "Egg"), premium = item(7281, 1, "Cristal da Experiência") },
		{ free = item(4839, 3, "Tônico de Cura"), premium = item(5885, 2, "Essência Revigorante") },
		{ free = item(2144, 3, "Esfera Superior"), premium = item(6550, 2, "Pó Vital") },
		{ free = item(2160, 2, "Crystal Coin"), premium = item(2695, 3, "Egg") },
		{ free = item(5885, 1, "Essência Revigorante"), premium = item(6547, 2, "Pó da Força") },
		{ free = item(2695, 2, "Egg"), premium = pkmd(5) },
		{ free = item(2143, 15, "Esfera Simples"), premium = item(5022, 5, "Esfera Suprema") },
		{ free = item(4839, 4, "Tônico de Cura"), premium = item(6551, 2, "Pó da Resistência") },
		{ free = item(2160, 3, "Crystal Coin"), premium = item(7281, 2, "Cristal da Experiência") },
		{ free = item(2144, 5, "Esfera Superior"), premium = item(6548, 2, "Pó Arcano") },
		{ free = item(2695, 2, "Egg"), premium = item(12410, 1, "Esfera Absoluta") },
		{ free = item(5885, 2, "Essência Revigorante"), premium = item(6549, 2, "Pó da Mente") },
		{ free = item(2160, 3, "Crystal Coin"), premium = item(2695, 5, "Egg") },
		{ free = item(2144, 5, "Esfera Superior"), premium = item(4849, 2, "Pó do Vento") },
		{ free = item(4839, 5, "Tônico de Cura"), premium = item(9941, 1, "Cristal do Foco") },
		{ free = item(2695, 3, "Egg"), premium = pkmd(8) },
		{ free = item(5022, 2, "Esfera Suprema"), premium = item(9942, 1, "Cristal do Equilíbrio") },
		{ free = item(2160, 4, "Crystal Coin"), premium = item(7281, 3, "Cristal da Experiência") },
		{ free = item(5885, 3, "Essência Revigorante"), premium = item(9980, 1, "Cristal do Poder") },
		{ free = item(2695, 3, "Egg"), premium = item(5022, 10, "Esfera Suprema") },
		{ free = item(2144, 10, "Esfera Superior"), premium = pkmd(10) },
		{ free = item(2160, 5, "Crystal Coin"), premium = item(2695, 8, "Egg") },
		{ free = item(4839, 8, "Tônico de Cura"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(5022, 3, "Esfera Suprema"), premium = item(12410, 1, "Esfera Absoluta") },
		{ free = item(2695, 5, "Egg"), premium = pkmd(15) },
		{ free = item(2160, 10, "Crystal Coin"), premium = item(12410, 2, "Esfera Absoluta") },
		{ free = item(2143, 15, "Esfera Simples"), premium = item(2144, 8, "Esfera Superior") },
		{ free = item(4839, 6, "Tônico de Cura"), premium = item(2695, 3, "Egg") },
		{ free = item(2160, 4, "Crystal Coin"), premium = item(6550, 3, "Pó Vital") },
		{ free = item(2144, 6, "Esfera Superior"), premium = item(7281, 2, "Cristal da Experiência") },
		{ free = item(2695, 2, "Egg"), premium = item(5022, 3, "Esfera Suprema") },
		{ free = item(5885, 2, "Essência Revigorante"), premium = item(6547, 3, "Pó da Força") },
		{ free = item(2160, 5, "Crystal Coin"), premium = item(2695, 5, "Egg") },
		{ free = item(5022, 2, "Esfera Suprema"), premium = item(9941, 1, "Cristal do Foco") },
		{ free = item(4839, 8, "Tônico de Cura"), premium = item(7281, 3, "Cristal da Experiência") },
		{ free = item(2695, 4, "Egg"), premium = pkmd(12) },
		{ free = item(2143, 19, "Esfera Simples"), premium = item(2144, 10, "Esfera Superior") },
		{ free = item(4839, 8, "Tônico de Cura"), premium = item(2695, 4, "Egg") },
		{ free = item(2160, 5, "Crystal Coin"), premium = item(6551, 4, "Pó da Resistência") },
		{ free = item(2144, 8, "Esfera Superior"), premium = item(7281, 2, "Cristal da Experiência") },
		{ free = item(2695, 2, "Egg"), premium = item(5022, 4, "Esfera Suprema") },
		{ free = item(5885, 2, "Essência Revigorante"), premium = item(6548, 4, "Pó Arcano") },
		{ free = item(2160, 6, "Crystal Coin"), premium = item(2695, 6, "Egg") },
		{ free = item(5022, 2, "Esfera Suprema"), premium = item(9942, 1, "Cristal do Equilíbrio") },
		{ free = item(4839, 10, "Tônico de Cura"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(12410, 1, "Esfera Absoluta"), premium = pkmd(25) },
		{ free = item(2143, 22, "Esfera Simples"), premium = item(2144, 12, "Esfera Superior") },
		{ free = item(4839, 9, "Tônico de Cura"), premium = item(2695, 4, "Egg") },
		{ free = item(2160, 6, "Crystal Coin"), premium = item(6549, 4, "Pó da Mente") },
		{ free = item(2144, 9, "Esfera Superior"), premium = item(7281, 3, "Cristal da Experiência") },
		{ free = item(2695, 3, "Egg"), premium = item(12410, 1, "Esfera Absoluta") },
		{ free = item(5885, 3, "Essência Revigorante"), premium = item(4849, 4, "Pó do Vento") },
		{ free = item(2160, 8, "Crystal Coin"), premium = item(2695, 8, "Egg") },
		{ free = item(5022, 3, "Esfera Suprema"), premium = item(9980, 1, "Cristal do Poder") },
		{ free = item(4839, 12, "Tônico de Cura"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(2695, 6, "Egg"), premium = pkmd(18) },
		{ free = item(2143, 26, "Esfera Simples"), premium = item(2144, 14, "Esfera Superior") },
		{ free = item(4839, 10, "Tônico de Cura"), premium = item(2695, 5, "Egg") },
		{ free = item(2160, 7, "Crystal Coin"), premium = item(6550, 5, "Pó Vital") },
		{ free = item(2144, 10, "Esfera Superior"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(2695, 4, "Egg"), premium = item(5022, 5, "Esfera Suprema") },
		{ free = item(5885, 4, "Essência Revigorante"), premium = item(6547, 5, "Pó da Força") },
		{ free = item(2160, 9, "Crystal Coin"), premium = item(2695, 9, "Egg") },
		{ free = item(5022, 4, "Esfera Suprema"), premium = item(9941, 2, "Cristal do Foco") },
		{ free = item(4839, 14, "Tônico de Cura"), premium = item(7281, 5, "Cristal da Experiência") },
		{ free = item(2695, 7, "Egg"), premium = pkmd(21) },
		{ free = item(2143, 30, "Esfera Simples"), premium = item(2144, 16, "Esfera Superior") },
		{ free = item(4839, 12, "Tônico de Cura"), premium = item(2695, 6, "Egg") },
		{ free = item(2160, 8, "Crystal Coin"), premium = item(6551, 6, "Pó da Resistência") },
		{ free = item(2144, 12, "Esfera Superior"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(2695, 4, "Egg"), premium = item(12410, 1, "Esfera Absoluta") },
		{ free = item(5885, 4, "Essência Revigorante"), premium = item(6548, 6, "Pó Arcano") },
		{ free = item(2160, 10, "Crystal Coin"), premium = item(2695, 10, "Egg") },
		{ free = item(5022, 4, "Esfera Suprema"), premium = item(9942, 2, "Cristal do Equilíbrio") },
		{ free = item(4839, 16, "Tônico de Cura"), premium = item(7281, 6, "Cristal da Experiência") },
		{ free = item(2695, 8, "Egg"), premium = pkmd(24) },
		{ free = item(2143, 34, "Esfera Simples"), premium = item(2144, 18, "Esfera Superior") },
		{ free = item(4839, 14, "Tônico de Cura"), premium = item(2695, 7, "Egg") },
		{ free = item(2160, 9, "Crystal Coin"), premium = item(6549, 7, "Pó da Mente") },
		{ free = item(2144, 14, "Esfera Superior"), premium = item(7281, 4, "Cristal da Experiência") },
		{ free = item(2695, 4, "Egg"), premium = item(5022, 7, "Esfera Suprema") },
		{ free = item(5885, 4, "Essência Revigorante"), premium = item(4849, 7, "Pó do Vento") },
		{ free = item(2160, 11, "Crystal Coin"), premium = item(2695, 11, "Egg") },
		{ free = item(5022, 4, "Esfera Suprema"), premium = item(9980, 2, "Cristal do Poder") },
		{ free = item(4839, 18, "Tônico de Cura"), premium = item(7281, 7, "Cristal da Experiência") },
		{ free = item(2695, 9, "Egg"), premium = pkmd(27) },
		{ free = item(2143, 38, "Esfera Simples"), premium = item(2144, 20, "Esfera Superior") },
		{ free = item(4839, 15, "Tônico de Cura"), premium = item(2695, 8, "Egg") },
		{ free = item(2160, 10, "Crystal Coin"), premium = item(6550, 8, "Pó Vital") },
		{ free = item(2144, 15, "Esfera Superior"), premium = item(7281, 5, "Cristal da Experiência") },
		{ free = item(2695, 5, "Egg"), premium = item(12410, 1, "Esfera Absoluta") },
		{ free = item(5885, 5, "Essência Revigorante"), premium = item(6547, 8, "Pó da Força") },
		{ free = item(2160, 12, "Crystal Coin"), premium = item(2695, 12, "Egg") },
		{ free = item(5022, 5, "Esfera Suprema"), premium = item(9941, 2, "Cristal do Foco") },
		{ free = item(4839, 20, "Tônico de Cura"), premium = item(7281, 8, "Cristal da Experiência") },
		{ free = item(12410, 2, "Esfera Absoluta"), premium = pkmd(50) },
	},

	-- type: "kill" | "capture" | "egg" | "donate" (donate conta kk; 1 pkmd = 35kk no Altar)
	seasonMissions = {
		{ type = "kill", target = 500, xp = 300, text = "Derrote 500 monstros" },
		{ type = "capture", target = 30, xp = 300, text = "Capture 30 Pokémon" },
		{ type = "egg", target = 50, xp = 300, text = "Abra 50 eggs no Egg Banner" },
		{ type = "donate", target = 350, xp = 300, text = "Doe 350kk no Altar do Mew" },
		{ type = "kill", target = 2000, xp = 500, text = "Derrote 2.000 monstros" },
		{ type = "capture", target = 100, xp = 500, text = "Capture 100 Pokémon" },
	},
	dailyMissions = {
		{ type = "kill", target = 30, xp = 100, text = "Derrote 30 monstros" },
		{ type = "kill", target = 100, xp = 200, text = "Derrote 100 monstros" },
		{ type = "capture", target = 3, xp = 150, text = "Capture 3 Pokémon" },
		{ type = "egg", target = 3, xp = 200, text = "Abra 3 eggs no Egg Banner" },
		{ type = "donate", target = 35, xp = 300, text = "Doe 35kk no Altar do Mew" },
	},
}

local lastAction = {}

local function maxLevel()
	return #BATTLE_PASS.levels
end

local function seasonEnds()
	local y, m, d, h, min = BATTLE_PASS.season.ends:match("^(%d+)-(%d+)-(%d+) (%d+):(%d+)$")
	return os.time({ year = tonumber(y), month = tonumber(m), day = tonumber(d), hour = tonumber(h), min = tonumber(min), sec = 0 })
end

-- dia atual como número (20261202): muda à meia-noite do servidor
local function currentDay()
	return tonumber(os.date("%Y%m%d"))
end

-- segundos até a próxima meia-noite
local function dayEndsIn()
	local now = os.date("*t")
	return os.time({ year = now.year, month = now.month, day = now.day + 1, hour = 0, min = 0, sec = 0 }) - os.time()
end

local function getStorage(player, key)
	return math.max(0, player:getStorageValue(key))
end

-- bits de "já coletou" por nível, CLAIM_BITS níveis por storage
local CLAIM_BITS = 30

local function claimKey(track, level)
	local chunk = math.floor((level - 1) / CLAIM_BITS)
	if track == "free" then
		return chunk == 0 and BATTLE_PASS.storageFreeClaimed or BATTLE_PASS.storageFreeClaimedMore + chunk
	end
	return chunk == 0 and BATTLE_PASS.storagePremiumClaimed or BATTLE_PASS.storagePremiumClaimedMore + chunk
end

local function claimKeys()
	local keys = {}
	for chunk = 0, math.floor((#BATTLE_PASS.levels - 1) / CLAIM_BITS) do
		local level = chunk * CLAIM_BITS + 1
		keys[#keys + 1] = claimKey("free", level)
		keys[#keys + 1] = claimKey("premium", level)
	end
	return keys
end

local function isClaimed(player, track, level)
	local mask = math.max(0, player:getStorageValue(claimKey(track, level)))
	return math.floor(mask / 2 ^ ((level - 1) % CLAIM_BITS)) % 2 == 1
end

local function setClaimed(player, track, level)
	local key = claimKey(track, level)
	player:setStorageValue(key, math.max(0, player:getStorageValue(key)) + 2 ^ ((level - 1) % CLAIM_BITS))
end

local function getCoins(player)
	return math.max(0, Game.getAccountStorageValue(player:getAccountId(), BATTLE_PASS.coinsStorage))
end

local function setCoins(player, value)
	Game.setAccountStorageValue(player:getAccountId(), BATTLE_PASS.coinsStorage, value)
end

local function resetDaily(player)
	for i = 1, #BATTLE_PASS.dailyMissions do
		player:setStorageValue(BATTLE_PASS.storageDailyMissionBase + i, 0)
	end
	player:setStorageValue(BATTLE_PASS.storageDay, currentDay())
end

-- temporada nova ou dia novo zeram o que é deles
local function refresh(player)
	if player:getStorageValue(BATTLE_PASS.storageSeason) ~= BATTLE_PASS.season.id then
		player:setStorageValue(BATTLE_PASS.storageXp, 0)
		player:setStorageValue(BATTLE_PASS.storagePremium, 0)
		for _, key in ipairs(claimKeys()) do
			player:setStorageValue(key, 0)
		end
		for i = 1, #BATTLE_PASS.seasonMissions do
			player:setStorageValue(BATTLE_PASS.storageSeasonMissionBase + i, 0)
		end
		resetDaily(player)
		player:setStorageValue(BATTLE_PASS.storageSeason, BATTLE_PASS.season.id)
	end
	if player:getStorageValue(BATTLE_PASS.storageDay) ~= currentDay() then
		resetDaily(player)
	end
end

local function premiumTier(player)
	return getStorage(player, BATTLE_PASS.storagePremium)
end

local function isPremium(player)
	return premiumTier(player) > 0
end

local function tierById(id)
	for _, tier in ipairs(BATTLE_PASS.premiumTiers) do
		if tier.id == id then
			return tier
		end
	end
	return nil
end

-- nível 1 já começa liberado; cada xpPerLevel sobe um
local function passLevel(xp)
	return math.min(maxLevel(), 1 + math.floor(xp / BATTLE_PASS.xpPerLevel))
end

local function rewardInfo(reward)
	if reward.kind == "pkmd" then
		return { kind = "pkmd", count = reward.count, name = reward.name }
	end
	local itemType = ItemType(reward.id)
	return { kind = "item", clientId = itemType:getClientId(), count = reward.count, name = reward.name or itemType:getName() }
end

local function missionsInfo(player, list, base)
	local out = {}
	for i, mission in ipairs(list) do
		out[#out + 1] = {
			text = mission.text, type = mission.type, target = mission.target, xp = mission.xp,
			progress = math.min(mission.target, getStorage(player, base + i)),
		}
	end
	return out
end

local function send(player, data)
	local json = Tamer.encode(data)
	local CHUNK = 8000
	if #json <= CHUNK then
		player:sendExtendedOpcode(BATTLE_PASS.opcode, json)
		return
	end
	-- partes com os prefixos S/P/E que o ProtocolGame do OTCv8 junta
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(BATTLE_PASS.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function sendInfo(player, message)
	refresh(player)
	local xp = getStorage(player, BATTLE_PASS.storageXp)
	local levels = {}
	for i, level in ipairs(BATTLE_PASS.levels) do
		levels[i] = {
			free = rewardInfo(level.free), premium = rewardInfo(level.premium),
			freeClaimed = isClaimed(player, "free", i), premiumClaimed = isClaimed(player, "premium", i),
		}
	end
	send(player, {
		action = "info",
		season = { tag = BATTLE_PASS.season.tag, name = BATTLE_PASS.season.name, endsIn = math.max(0, seasonEnds() - os.time()) },
		level = passLevel(xp),
		xp = xp,
		xpPerLevel = BATTLE_PASS.xpPerLevel,
		maxLevel = maxLevel(),
		premium = isPremium(player),
		premiumTier = premiumTier(player),
		tiers = BATTLE_PASS.premiumTiers,
		levelPrice = BATTLE_PASS.levelPrice,
		minLevel = BATTLE_PASS.minLevel,
		coins = getCoins(player),
		levels = levels,
		seasonMissions = missionsInfo(player, BATTLE_PASS.seasonMissions, BATTLE_PASS.storageSeasonMissionBase),
		dailyMissions = missionsInfo(player, BATTLE_PASS.dailyMissions, BATTLE_PASS.storageDailyMissionBase),
		dailyEndsIn = dayEndsIn(),
		message = message,
	})
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

local function addXp(player, amount)
	local before = getStorage(player, BATTLE_PASS.storageXp)
	local after = before + amount
	player:setStorageValue(BATTLE_PASS.storageXp, after)
	local level = passLevel(after)
	if level > passLevel(before) then
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, string.format("Battle Pass: você chegou ao nível %d!", level))
		player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	end
end

local function deliver(player, reward)
	if reward.kind == "pkmd" then
		setCoins(player, getCoins(player) + reward.count)
		return true
	end
	if player:addItem(reward.id, reward.count, false) then
		return true
	end
	local inbox = player:getInbox()
	return inbox and inbox:addItem(reward.id, reward.count, -1, FLAG_NOLIMIT) ~= nil
end

-- tenta coletar; devolve o nome da recompensa ou nil e o motivo
local function claim(player, level, track)
	local entry = BATTLE_PASS.levels[level]
	if not entry or (track ~= "free" and track ~= "premium") then
		return nil
	end
	if level > passLevel(getStorage(player, BATTLE_PASS.storageXp)) then
		return nil, "Você ainda não chegou neste nível."
	end
	if track == "premium" and not isPremium(player) then
		return nil, "Esta recompensa é do Passe Premium."
	end
	if isClaimed(player, track, level) then
		return nil, "Você já coletou esta recompensa."
	end
	local reward = entry[track]
	if not deliver(player, reward) then
		return nil, "Sem espaço para receber a recompensa."
	end
	setClaimed(player, track, level)
	return string.format("%dx %s", reward.count, reward.name)
end

local function claimOne(player, level, track)
	local name, reason = claim(player, level, track)
	if not name then
		sendError(player, reason or "Recompensa inválida.")
		return
	end
	sendInfo(player, "Você coletou " .. name .. ".")
end

local function claimAll(player)
	local count = 0
	local level = passLevel(getStorage(player, BATTLE_PASS.storageXp))
	for i = 1, level do
		for _, track in ipairs({ "free", "premium" }) do
			if claim(player, i, track) then
				count = count + 1
			end
		end
	end
	if count == 0 then
		sendError(player, "Não há recompensas para coletar.")
		return
	end
	sendInfo(player, count == 1 and "Você coletou 1 recompensa." or string.format("Você coletou %d recompensas.", count))
end

-- quanto custa passar do tipo atual para o novo (quem tem Elite paga só a diferença para o Elite+)
local function tierCost(current, tier)
	local owned = tierById(current)
	return tier.price - (owned and owned.price or 0), tier.bonusLevels - (owned and owned.bonusLevels or 0)
end

-- os níveis de bônus (Elite+) precisam caber na temporada: no nível 98 de 100 o +5 passaria do fim
local function bonusFits(xp, bonus)
	return bonus <= 0 or 1 + math.floor(xp / BATTLE_PASS.xpPerLevel) + bonus <= maxLevel()
end

local function bonusError(tier, bonus, xp, who)
	local basic = BATTLE_PASS.premiumTiers[1]
	return string.format("O Passe %s dá +%d níveis e %s no nível %d de %d. Escolha o Passe %s.", tier.name, bonus,
		who, math.min(maxLevel(), 1 + math.floor(xp / BATTLE_PASS.xpPerLevel)), maxLevel(), basic.name)
end

-- liga o passe num personagem online (o que compra ou o que ganha de presente)
local function applyTier(target, tier, bonus)
	target:setStorageValue(BATTLE_PASS.storagePremium, tier.id)
	if bonus > 0 then
		addXp(target, bonus * BATTLE_PASS.xpPerLevel)
	end
	target:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
end

local function buy(player, tierId)
	local tier = tierById(tierId)
	if not tier then
		return
	end
	local current = premiumTier(player)
	if current >= tier.id then
		sendError(player, "Você já tem este passe.")
		return
	end
	if player:getLevel() < BATTLE_PASS.minLevel then
		sendError(player, string.format("Precisa de nível %d para comprar o Passe Premium.", BATTLE_PASS.minLevel))
		return
	end
	local cost, bonus = tierCost(current, tier)
	local xp = getStorage(player, BATTLE_PASS.storageXp)
	if not bonusFits(xp, bonus) then
		sendError(player, bonusError(tier, bonus, xp, "você está"))
		return
	end
	local coins = getCoins(player)
	if coins < cost then
		sendError(player, string.format("Você precisa de %d pkmd.", cost))
		return
	end
	setCoins(player, coins - cost)
	applyTier(player, tier, bonus)
	sendInfo(player, string.format("Passe %s ativado! As missões da temporada foram liberadas.", tier.name))
end

-- storages de um personagem offline, direto no banco
local function dbStorage(playerId, key)
	local resultId = db.storeQuery(string.format("SELECT `value` FROM `player_storage` WHERE `player_id` = %d AND `key` = %d", playerId, key))
	if not resultId then
		return -1
	end
	local value = result.getNumber(resultId, "value")
	result.free(resultId)
	return value
end

local function dbSetStorage(playerId, key, value)
	db.query(string.format("INSERT INTO `player_storage` (`player_id`, `key`, `value`) VALUES (%d, %d, %d) ON DUPLICATE KEY UPDATE `value` = VALUES(`value`)",
		playerId, key, value))
end

-- presente para quem está offline: faz no banco o mesmo que refresh + applyTier fariam
local function giftOffline(playerId, tier)
	if dbStorage(playerId, BATTLE_PASS.storageSeason) ~= BATTLE_PASS.season.id then
		db.query(string.format("DELETE FROM `player_storage` WHERE `player_id` = %d AND ((`key` BETWEEN %d AND %d) OR (`key` BETWEEN %d AND %d))",
			playerId, BATTLE_PASS.storageXp, BATTLE_PASS.storageDay, BATTLE_PASS.storageSeasonMissionBase, BATTLE_PASS.storagePremiumClaimedMore + 9))
		dbSetStorage(playerId, BATTLE_PASS.storageSeason, BATTLE_PASS.season.id)
	end
	local current = math.max(0, dbStorage(playerId, BATTLE_PASS.storagePremium))
	if current >= tier.id then
		return nil
	end
	local cost, bonus = tierCost(current, tier)
	local xp = math.max(0, dbStorage(playerId, BATTLE_PASS.storageXp))
	if not bonusFits(xp, bonus) then
		return nil, nil, { bonus = bonus, xp = xp }
	end
	return cost, function()
		dbSetStorage(playerId, BATTLE_PASS.storagePremium, tier.id)
		if bonus > 0 then
			local xp = math.max(0, dbStorage(playerId, BATTLE_PASS.storageXp))
			dbSetStorage(playerId, BATTLE_PASS.storageXp, xp + bonus * BATTLE_PASS.xpPerLevel)
		end
		dbSetStorage(playerId, BATTLE_PASS.storageGiftNotice, tier.id)
	end
end

local function gift(player, tierId, name)
	local tier = tierById(tierId)
	if not tier or not name or name == "" then
		sendError(player, "Digite o nome do personagem.")
		return
	end
	if name:lower() == player:getName():lower() then
		sendError(player, "Para você mesmo, use o botão Comprar.")
		return
	end
	local coins = getCoins(player)
	local target = Player(name)
	local cost, apply, targetName
	if target then
		refresh(target)
		local current = premiumTier(target)
		if current >= tier.id then
			sendError(player, string.format("%s já tem este passe.", target:getName()))
			return
		end
		local bonus
		cost, bonus = tierCost(current, tier)
		targetName = target:getName()
		local xp = getStorage(target, BATTLE_PASS.storageXp)
		if not bonusFits(xp, bonus) then
			sendError(player, bonusError(tier, bonus, xp, targetName .. " está"))
			return
		end
		apply = function()
			applyTier(target, tier, bonus)
			target:sendTextMessage(MESSAGE_EVENT_ADVANCE,
				string.format("%s te deu o Passe %s do Battle Pass de presente!", player:getName(), tier.name))
			sendInfo(target)
		end
	else
		local resultId = db.storeQuery("SELECT `id`, `name` FROM `players` WHERE `name` = " .. db.escapeString(name) .. " AND `deletion` = 0")
		if not resultId then
			sendError(player, "Personagem não encontrado.")
			return
		end
		local playerId = result.getNumber(resultId, "id")
		targetName = result.getString(resultId, "name")
		result.free(resultId)
		local full
		cost, apply, full = giftOffline(playerId, tier)
		if full then
			sendError(player, bonusError(tier, full.bonus, full.xp, targetName .. " está"))
			return
		end
		if not cost then
			sendError(player, string.format("%s já tem este passe.", targetName))
			return
		end
	end
	if coins < cost then
		sendError(player, string.format("Você precisa de %d pkmd.", cost))
		return
	end
	setCoins(player, coins - cost)
	apply()
	sendInfo(player, string.format("Você deu o Passe %s de presente para %s.", tier.name, targetName))
end

-- compra níveis até o alvo; o XP que já tinha no nível atual continua valendo
local function buyLevels(player, target)
	local xp = getStorage(player, BATTLE_PASS.storageXp)
	local current = passLevel(xp)
	if not target or target <= current or target > maxLevel() then
		sendError(player, "Escolha um nível acima do seu.")
		return
	end
	local count = target - current
	local cost = count * BATTLE_PASS.levelPrice
	local coins = getCoins(player)
	if coins < cost then
		sendError(player, string.format("Você precisa de %d pkmd.", cost))
		return
	end
	setCoins(player, coins - cost)
	addXp(player, count * BATTLE_PASS.xpPerLevel)
	sendInfo(player, string.format("Você subiu para o nível %d do Battle Pass.", passLevel(getStorage(player, BATTLE_PASS.storageXp))))
end

BattlePass = {}

-- soma progresso nas missões do tipo; quem completa ganha o XP na hora
function BattlePass.addProgress(player, kind, amount)
	if not player or not player:isPlayer() or (amount or 0) <= 0 then
		return
	end
	refresh(player)
	local lists = { { BATTLE_PASS.dailyMissions, BATTLE_PASS.storageDailyMissionBase } }
	if isPremium(player) then
		lists[2] = { BATTLE_PASS.seasonMissions, BATTLE_PASS.storageSeasonMissionBase }
	end
	for _, pair in ipairs(lists) do
		local list, base = pair[1], pair[2]
		for i, mission in ipairs(list) do
			if mission.type == kind then
				local before = getStorage(player, base + i)
				if before < mission.target then
					local after = math.min(mission.target, before + amount)
					player:setStorageValue(base + i, after)
					if after >= mission.target then
						addXp(player, mission.xp)
						player:sendTextMessage(MESSAGE_EVENT_ADVANCE,
							string.format("Battle Pass: missão completa (%s) +%d XP.", mission.text, mission.xp))
					end
				end
			end
		end
	end
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < BATTLE_PASS.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

local opcodeEvent = CreatureEvent("BattlePassOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= BATTLE_PASS.opcode then
		return
	end
	-- o client manda JSON simples; basta ler os campos usados
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendInfo(player)
		return
	end
	if throttled(player) then
		-- responde mesmo assim: o client trava os botões até receber algo
		sendInfo(player)
		return
	end
	refresh(player)
	if action == "claim" then
		claimOne(player, tonumber(buffer:match('"level"%s*:%s*(%d+)')), buffer:match('"track"%s*:%s*"(%w+)"'))
	elseif action == "claimAll" then
		claimAll(player)
	elseif action == "buy" then
		buy(player, tonumber(buffer:match('"tier"%s*:%s*(%d+)')))
	elseif action == "gift" then
		gift(player, tonumber(buffer:match('"tier"%s*:%s*(%d+)')), buffer:match('"name"%s*:%s*"([^"]*)"'))
	elseif action == "buyLevels" then
		buyLevels(player, tonumber(buffer:match('"level"%s*:%s*(%d+)')))
	end
end

opcodeEvent:register()

local killEvent = CreatureEvent("BattlePassKill")

-- a morte causada pelo Pokémon do jogador também chega aqui (Creature::onKilledCreature avisa o dono)
function killEvent.onKill(player, target)
	if target:isMonster() and not target:getMaster() then
		BattlePass.addProgress(player, "kill", 1)
	end
	return true
end

killEvent:register()

local loginEvent = CreatureEvent("BattlePassLogin")

function loginEvent.onLogin(player)
	player:registerEvent("BattlePassOpcode")
	player:registerEvent("BattlePassKill")
	-- presente recebido enquanto estava offline
	local tier = tierById(player:getStorageValue(BATTLE_PASS.storageGiftNotice))
	if tier then
		player:setStorageValue(BATTLE_PASS.storageGiftNotice, 0)
		player:sendTextMessage(MESSAGE_EVENT_ADVANCE, string.format("Você ganhou o Passe %s do Battle Pass de presente!", tier.name))
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("BattlePassLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local gm = TalkAction("/bp")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	-- /bp <comando> [número] [personagem]: sem nome, vale para quem digitou
	local cmd, value, name = param:match("^(%a+)%s*(%d*)%s*(.-)%s*$")
	if cmd ~= "xp" and cmd ~= "premium" and cmd ~= "reset" then
		player:sendCancelMessage("Use: /bp xp <n> [nome] | /bp premium [tipo] [nome] | /bp reset [nome]")
		return false
	end
	local target = player
	if name and name ~= "" then
		target = Player(name)
		if not target then
			-- offline: só o reset, direto no banco (o refresh do login zera o resto, porque a temporada não bate)
			local resultId = db.storeQuery("SELECT `id`, `name` FROM `players` WHERE `name` = " .. db.escapeString(name) ..
				" AND `deletion` = 0")
			if not resultId then
				player:sendCancelMessage("Personagem não encontrado.")
				return false
			end
			local playerId, playerName = result.getNumber(resultId, "id"), result.getString(resultId, "name")
			result.free(resultId)
			if cmd ~= "reset" then
				player:sendCancelMessage(playerName .. " está offline: com personagem offline só dá para usar o reset.")
				return false
			end
			dbSetStorage(playerId, BATTLE_PASS.storageSeason, -1)
			player:sendTextMessage(MESSAGE_INFO_DESCR, "Battle Pass de " .. playerName .. " resetado (vale no próximo login).")
			return false
		end
	end
	local other = target:getGuid() ~= player:getGuid()
	refresh(target)
	if cmd == "xp" then
		addXp(target, tonumber(value) or BATTLE_PASS.xpPerLevel)
	elseif cmd == "premium" then
		target:setStorageValue(BATTLE_PASS.storagePremium, tonumber(value) or 1)
	elseif cmd == "reset" then
		target:setStorageValue(BATTLE_PASS.storageSeason, -1)
		refresh(target)
	end
	if other then
		target:sendTextMessage(MESSAGE_INFO_DESCR, "Seu Battle Pass foi alterado por um GM (" .. cmd .. ").")
		sendInfo(target)
	end
	player:sendTextMessage(MESSAGE_INFO_DESCR, "Battle Pass: " .. cmd .. " ok" ..
		(other and (" em " .. target:getName()) or "") .. ".")
	sendInfo(player)
	return false
end

gm:separator(" ")
gm:register()
