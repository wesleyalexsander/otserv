-- Altar do Mew: meta da comunidade pelo módulo game_mew do client (OTCv8).
-- Uma meta só, em pkmd (coins): os jogadores pagam com kks (gold da mochila, o banco não conta) ou coins (da conta), e cada coin
-- vale `kkPerCoin` kks. Quando a meta enche, os bônus ficam ativos por `bonusDuration` e ela recomeça do zero.
-- Protocolo: opcode estendido MEW.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"ranking"} | {"action":"donate","data":{"currency":"kks"|"coins","amount":n}}
--     (amount: quantidade que o jogador digitou, de 1 a maxAmount)
--   servidor -> client: {"action":"info",...} | {"action":"ranking",...} | {"action":"error","message":...}
--
-- Os outros sistemas perguntam pelos bônus com MewAltar.isActive() (Fast Spawn, Daily Mewtwo, World Boss,
-- Profit Hunts); MewAltar.isWeekend() ajuda nos bônus que valem só no fim de semana.

local MEW = {
	opcode = 213,
	kk = 1000000, -- gold em 1 kk
	coinsStorage = 1, -- chave da account storage com o saldo de coins da conta
	storageDonated = 45301, -- storage do jogador: quanto doou na meta atual, em kk (somando kks e pkmd convertidos)
	storageCycle = 45302, -- storage do jogador: em qual meta (ciclo) foi a doação acima; outra meta = começa do zero
	rankingSize = 10,
	goal = 70, -- em pkmd (coins); os kks entram convertidos
	kkPerCoin = 35, -- quantos kks 1 pkmd vale na meta
	maxAmount = 999999, -- maior quantidade por doação (o client aceita até 6 dígitos)
	bonusDuration = 24 * 60 * 60,
	cooldown = 1000, -- ms entre doações, evita spam
	-- progresso salvo na tabela server_config (sobrevive a reinícios)
	keys = { points = "mew_progress", completed = "mew_completed", cycle = "mew_cycle" },
}

-- por dentro tudo é contado em kk (a menor unidade), para kks e pkmd somarem sem fração
local function goalKk()
	return MEW.goal * MEW.kkPerCoin
end

local progress = nil -- {points (em kk), completed}: carregado do banco no primeiro uso
local lastAction = {}

local function readConfig(key)
	local resultId = db.storeQuery("SELECT `value` FROM `server_config` WHERE `config` = " .. db.escapeString(key))
	if not resultId then
		return 0
	end
	local value = tonumber(result.getString(resultId, "value")) or 0
	result.free(resultId)
	return value
end

local function writeConfig(key, value)
	db.query(string.format("INSERT INTO `server_config` (`config`, `value`) VALUES (%s, %s) ON DUPLICATE KEY UPDATE `value` = VALUES(`value`)",
		db.escapeString(key), db.escapeString(tostring(value))))
end

local function save()
	for id, key in pairs(MEW.keys) do
		writeConfig(key, progress[id])
	end
end

-- carrega o progresso e, se o bônus já acabou, recomeça a meta
local function getProgress()
	if not progress then
		progress = {}
		for id, key in pairs(MEW.keys) do
			progress[id] = readConfig(key)
		end
	end
	if progress.completed > 0 and os.time() >= progress.completed + MEW.bonusDuration then
		-- meta nova: o ranking (doações da meta) zera junto
		progress.points, progress.completed = 0, 0
		progress.cycle = progress.cycle + 1
		save()
	end
	return progress
end

MewAltar = {}

-- fim do bônus (os.time) ou 0 se a meta ainda não foi completada
function MewAltar.activeUntil()
	local p = getProgress()
	return p.completed > 0 and p.completed + MEW.bonusDuration or 0
end

function MewAltar.isActive()
	return MewAltar.activeUntil() > os.time()
end

function MewAltar.isWeekend()
	local day = tonumber(os.date("%w"))
	return day == 0 or day == 6
end

local function getCoins(player)
	return math.max(0, Game.getAccountStorageValue(player:getAccountId(), MEW.coinsStorage))
end

local function setCoins(player, value)
	Game.setAccountStorageValue(player:getAccountId(), MEW.coinsStorage, value)
end

local function send(player, data)
	player:sendExtendedOpcode(MEW.opcode, Tamer.encode(data))
end

local function sendInfo(player, message)
	local p = getProgress()
	send(player, {
		action = "info",
		balance = { coins = getCoins(player), gold = player:getMoney() },
		kk = MEW.kk,
		goal = goalKk(), -- em kk, igual ao progresso; o client mostra em pkmd
		kkPerCoin = MEW.kkPerCoin,
		progress = p.points, -- em kk
		activeUntil = MewAltar.activeUntil(),
		now = os.time(),
		message = message,
	})
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

-- kind separa as esperas: abrir o ranking logo depois de doar não pode ser ignorado
local function throttled(player, kind)
	local key = player:getId() .. kind
	local now = os.mtime()
	local last = lastAction[key]
	if last and now - last < MEW.cooldown then
		return true
	end
	lastAction[key] = now
	return false
end

-- quanto o jogador doou na meta atual (doação de outra meta não conta)
local function donatedNow(player)
	if player:getStorageValue(MEW.storageCycle) ~= getProgress().cycle then
		return 0
	end
	return math.max(0, player:getStorageValue(MEW.storageDonated))
end

local function donate(player, currency, amount)
	if (currency ~= "kks" and currency ~= "coins") or not amount or amount < 1 or amount > MEW.maxAmount then
		return
	end
	local p = getProgress()
	if MewAltar.isActive() then
		sendError(player, "A meta já foi completada. Aguarde o fim dos bônus para doar de novo.")
		return
	end
	-- não deixa doar além do que falta (o resto ficaria perdido)
	local rate = currency == "coins" and MEW.kkPerCoin or 1
	local missing = goalKk() - p.points
	amount = math.min(amount, math.ceil(missing / rate))
	if amount <= 0 then
		sendError(player, "A meta já está completa.")
		return
	end

	if currency == "kks" then
		if player:getMoney() < amount * MEW.kk or not player:removeMoney(amount * MEW.kk) then
			sendError(player, string.format("Você precisa de %dkk na mochila.", amount))
			return
		end
	else
		local coins = getCoins(player)
		if coins < amount then
			sendError(player, string.format("Você precisa de %d pkmd.", amount))
			return
		end
		setCoins(player, coins - amount)
	end

	player:setStorageValue(MEW.storageDonated, donatedNow(player) + amount * rate)
	player:setStorageValue(MEW.storageCycle, p.cycle)
	-- missões "doar no Altar" do Battle Pass contam em kk (creaturescripts/battlepass.lua)
	if BattlePass then
		BattlePass.addProgress(player, "donate", amount * rate)
	end
	p.points = math.min(p.points + amount * rate, goalKk())
	local done = p.points >= goalKk()
	if done then
		p.completed = os.time()
	end
	save()

	local text = currency == "kks" and string.format("%dkk", amount) or string.format("%d pkmd", amount)
	sendInfo(player, string.format("Você doou %s ao altar do Mew. Obrigado!", text))
	if done then
		Game.broadcastMessage(string.format("%s completou a meta do altar do Mew! Os bônus estão ativos por 24 horas.",
			player:getName()), MESSAGE_STATUS_WARNING)
	end
end

-- ranking de quem mais doou na meta atual (zera quando a meta recomeça). O banco tem o valor salvo de todos; os que
-- estão online podem ter doado depois do último save, então o valor deles vem da storage em memória
local function sendRanking(player)
	local totals = {}
	local cycle = getProgress().cycle
	local resultId = db.storeQuery(string.format("SELECT `p`.`id`, `p`.`name`, `s`.`value` FROM `player_storage` `s` " ..
		"INNER JOIN `players` `p` ON `p`.`id` = `s`.`player_id` " ..
		"INNER JOIN `player_storage` `c` ON `c`.`player_id` = `s`.`player_id` AND `c`.`key` = %d AND `c`.`value` = %d " ..
		"WHERE `s`.`key` = %d AND `s`.`value` > 0", MEW.storageCycle, cycle, MEW.storageDonated))
	if resultId then
		repeat
			totals[result.getNumber(resultId, "id")] = { name = result.getString(resultId, "name"), value = result.getNumber(resultId, "value") }
		until not result.next(resultId)
		result.free(resultId)
	end
	for _, online in ipairs(Game.getPlayers()) do
		local value = donatedNow(online)
		if value > 0 then
			totals[online:getGuid()] = { name = online:getName(), value = value }
		else
			totals[online:getGuid()] = nil
		end
	end

	local list = {}
	for guid, entry in pairs(totals) do
		entry.guid = guid
		list[#list + 1] = entry
	end
	table.sort(list, function(a, b)
		if a.value ~= b.value then
			return a.value > b.value
		end
		return a.name < b.name
	end)

	local top, position = {}, 0
	for i, entry in ipairs(list) do
		if i <= MEW.rankingSize then
			top[#top + 1] = { name = entry.name, value = entry.value }
		end
		if entry.guid == player:getGuid() then
			position = i
		end
	end
	-- quem está logo acima do jogador (ou o último do top, se ele ainda não está no ranking), para o client mostrar
	-- quanto falta para passar
	local ahead = list[position > 0 and position - 1 or MEW.rankingSize]
	send(player, {
		action = "ranking",
		top = top,
		me = {
			position = position,
			value = donatedNow(player),
			ahead = ahead and { name = ahead.name, value = ahead.value, position = position > 0 and position - 1 or MEW.rankingSize } or nil,
		},
	})
end

local opcodeEvent = CreatureEvent("MewAltarOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= MEW.opcode then
		return
	end
	-- o client manda JSON simples; basta ler os campos usados
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendInfo(player)
	elseif action == "ranking" and not throttled(player, "ranking") then
		sendRanking(player)
	elseif action == "donate" and not throttled(player, "donate") then
		donate(player, buffer:match('"currency"%s*:%s*"(%w+)"'), tonumber(buffer:match('"amount"%s*:%s*(%d+)')))
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("MewAltarLogin")

function loginEvent.onLogin(player)
	player:registerEvent("MewAltarOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("MewAltarLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId() .. "donate"] = nil
	lastAction[player:getId() .. "ranking"] = nil
	return true
end

logoutEvent:register()
