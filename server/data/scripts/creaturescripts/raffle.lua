-- Sorteios entre jogadores: o lado do servidor do módulo game_raffle do client (opcode RAFFLE.opcode).
--   * só um sorteio por vez no servidor: quem cria deposita um item da mochila (arrasta para a janela) e paga
--     RAFFLE.createFee coins; o item sai da mochila e fica guardado no banco (tabela raffles, item:serialize()).
--     Depois de criado o sorteio não pode ser cancelado: o item só sai dele pelo sorteio no fim do tempo
--   * o sorteio dura RAFFLE.hours horas e cada ticket custa RAFFLE.ticketPrice coin (quem cria não escolhe o valor);
--     qualquer jogador de outra conta compra quantos tickets quiser até o fim do tempo
--   * no fim do tempo sai um ticket ao acaso: o dono do ticket ganha o item e quem criou recebe o total dos tickets
--     menos RAFFLE.houseCut %. Sem nenhum ticket vendido o item volta para quem criou (a taxa não volta)
--   * o prêmio é entregue na hora se a pessoa estiver online e tiver espaço; senão fica pendente e sai no login ou
--     pelo botão "Resgatar" da janela. Esfera de Pokémon com a equipe cheia vai para o PC
-- Coins = account storage 1 (a mesma do Altar do Mew e do Battle Pass). Avisos vão por toast.
--   client -> servidor: {action="open"} | {action="create", pos={x,y,z}, itemId, stackpos}
--                       | {action="buy", id, amount} | {action="claim"}
--   servidor -> client: {action="data", coins, active={...}, mine={...}, pending={...}, recent={...}, config={...},
--                       ranking={top={{name, tickets}...}, position, tickets, participants}, tooltip={...dados do card do item}}
--                       | {action="created"}

RAFFLE = {
	opcode = 226,
	coinsStorage = 1,
	createFee = 15, -- coins para criar um sorteio
	houseCut = 10, -- % do total dos tickets que fica com o servidor no sorteio
	ticketPrice = 1, -- coins por ticket, igual para todos os sorteios
	hours = 48, -- duração de cada sorteio
	maxBuy = 10000, -- tickets numa compra só
	listLimit = 60,
	recentLimit = 10,
	rankingSize = 30, -- jogadores na lista de participantes da janela
	checkInterval = 10000, -- ms entre as conferências de sorteios vencidos
	cooldown = 400, -- ms entre ações do mesmo jogador
	-- status na tabela
	active = 0, drawn = 1, returned = 2,
}

local lastAction = {}

local function getCoins(accountId)
	return math.max(0, Game.getAccountStorageValue(accountId, RAFFLE.coinsStorage))
end

local function addCoins(accountId, amount)
	Game.setAccountStorageValue(accountId, RAFFLE.coinsStorage, getCoins(accountId) + amount)
end

local function send(player, data)
	player:sendExtendedOpcode(RAFFLE.opcode, Pokemon.encode(data))
end

local function toast(player, text, icon)
	player:sendToast("Sorteio", text, icon or "info")
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < RAFFLE.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

-- parte do total que fica com o servidor e o que vai para quem criou
local function split(pot)
	local cut = math.ceil(pot * RAFFLE.houseCut / 100)
	return pot - cut, cut
end

local function createTables()
	db.query([[
		CREATE TABLE IF NOT EXISTS `raffles` (
		  `id` int NOT NULL AUTO_INCREMENT,
		  `owner_id` int NOT NULL,
		  `owner_account` int NOT NULL,
		  `owner_name` varchar(255) NOT NULL,
		  `item_client_id` int NOT NULL,
		  `item_count` int NOT NULL DEFAULT 1,
		  `item_name` varchar(255) NOT NULL,
		  `item_info` varchar(255) NOT NULL DEFAULT '',
		  `look_type` int NOT NULL DEFAULT 0,
		  `item_data` blob NOT NULL,
		  `price` int NOT NULL,
		  `created` bigint NOT NULL,
		  `ends_at` bigint NOT NULL,
		  `status` tinyint NOT NULL DEFAULT 0,
		  `tickets` int NOT NULL DEFAULT 0,
		  `winner_id` int NOT NULL DEFAULT 0,
		  `winner_name` varchar(255) NOT NULL DEFAULT '',
		  `payout` int NOT NULL DEFAULT 0,
		  `deliver_to` int NOT NULL DEFAULT 0,
		  `delivered` tinyint NOT NULL DEFAULT 0,
		  PRIMARY KEY (`id`),
		  KEY `status` (`status`, `ends_at`),
		  KEY `deliver` (`deliver_to`, `delivered`)
		) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8;
	]])
	db.query([[
		CREATE TABLE IF NOT EXISTS `raffle_tickets` (
		  `raffle_id` int NOT NULL,
		  `player_id` int NOT NULL,
		  `player_name` varchar(255) NOT NULL,
		  `count` int NOT NULL DEFAULT 0,
		  PRIMARY KEY (`raffle_id`, `player_id`),
		  FOREIGN KEY (`raffle_id`) REFERENCES `raffles`(`id`) ON DELETE CASCADE
		) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8;
	]])
end

local ROW_FIELDS = "`id`, `owner_id`, `owner_account`, `owner_name`, `item_client_id`, `item_count`, `item_name`, " ..
	"`item_info`, `look_type`, `price`, `created`, `ends_at`, `status`, `tickets`, `winner_id`, `winner_name`, `payout`, " ..
	"`deliver_to`, `delivered`"
local NUMBER_FIELDS = { "id", "owner_id", "owner_account", "item_client_id", "item_count", "look_type", "price", "created",
	"ends_at", "status", "tickets", "winner_id", "payout", "deliver_to", "delivered" }
local STRING_FIELDS = { "owner_name", "item_name", "item_info", "winner_name" }

local function readRows(query)
	local rows = {}
	local resultId = db.storeQuery(query)
	if not resultId then
		return rows
	end
	repeat
		local row = {}
		for _, k in ipairs(NUMBER_FIELDS) do
			row[k] = result.getNumber(resultId, k)
		end
		for _, k in ipairs(STRING_FIELDS) do
			row[k] = result.getString(resultId, k)
		end
		rows[#rows + 1] = row
	until not result.next(resultId)
	result.free(resultId)
	return rows
end

-- tickets de cada jogador nos sorteios da lista: {[raffleId] = {[playerId] = count}}
local function ticketsOf(playerGuid)
	local out = {}
	local resultId = db.storeQuery("SELECT `raffle_id`, `count` FROM `raffle_tickets` WHERE `player_id` = " .. playerGuid)
	if resultId then
		repeat
			out[result.getNumber(resultId, "raffle_id")] = result.getNumber(resultId, "count")
		until not result.next(resultId)
		result.free(resultId)
	end
	return out
end

local function rowInfo(row, myTickets, now)
	return {
		id = row.id, owner = row.owner_name, clientId = row.item_client_id, count = row.item_count, name = row.item_name,
		info = row.item_info, lookType = row.look_type, price = row.price, tickets = row.tickets,
		myTickets = myTickets or 0, endsIn = math.max(0, row.ends_at - now), status = row.status,
		winner = row.winner_name, payout = row.payout, pot = row.tickets * row.price,
		delivered = row.delivered == 1, created = row.created,
	}
end

-- quem mais comprou tickets no sorteio e a posição do jogador (0 = sem tickets)
local function ranking(raffleId, guid)
	local top, position, mine, participants = {}, 0, 0, 0
	local resultId = db.storeQuery(string.format("SELECT `player_id`, `player_name`, `count` FROM `raffle_tickets` " ..
		"WHERE `raffle_id` = %d AND `count` > 0 ORDER BY `count` DESC, `player_name` ASC", raffleId))
	if resultId then
		local i = 0
		repeat
			i = i + 1
			local count = result.getNumber(resultId, "count")
			if i <= RAFFLE.rankingSize then
				top[#top + 1] = { name = result.getString(resultId, "player_name"), tickets = count }
			end
			if result.getNumber(resultId, "player_id") == guid then
				position, mine = i, count
			end
		until not result.next(resultId)
		result.free(resultId)
		participants = i
	end
	return { top = top, position = position, tickets = mine, participants = participants }
end

-- dados do card do item (os mesmos do tooltip da mochila, creaturescripts/itemtooltip.lua)
local function itemTooltip(player, raffleId)
	if not ItemTooltip then
		return nil
	end
	local resultId = db.storeQuery("SELECT `item_data` FROM `raffles` WHERE `id` = " .. raffleId)
	if not resultId then
		return nil
	end
	local blob = result.getStream(resultId, "item_data")
	result.free(resultId)
	local item = Game.unserializeItem(blob)
	if not item then
		return nil
	end
	local info = ItemTooltip.buildInfo(player, item)
	item:remove()
	return info
end

local function sendData(player)
	local now = os.time()
	local guid = player:getGuid()
	local mineTickets = ticketsOf(guid)

	local active = {}
	for _, row in ipairs(readRows(string.format("SELECT %s FROM `raffles` WHERE `status` = %d ORDER BY `ends_at` ASC LIMIT %d",
			ROW_FIELDS, RAFFLE.active, RAFFLE.listLimit))) do
		local entry = rowInfo(row, mineTickets[row.id], now)
		entry.mine = row.owner_id == guid
		entry.sameAccount = row.owner_account == player:getAccountId()
		active[#active + 1] = entry
	end

	-- meus: os que eu criei (ativos e os encerrados dos últimos 7 dias) e os que participei e já terminaram
	local mine = {}
	for _, row in ipairs(readRows(string.format("SELECT %s FROM `raffles` WHERE `owner_id` = %d AND (`status` = %d OR `ends_at` > %d) " ..
			"ORDER BY `ends_at` DESC LIMIT %d", ROW_FIELDS, guid, RAFFLE.active, now - 7 * 86400, RAFFLE.listLimit))) do
		local entry = rowInfo(row, mineTickets[row.id], now)
		entry.mine = true
		mine[#mine + 1] = entry
	end

	local pending = {}
	for _, row in ipairs(readRows(string.format("SELECT %s FROM `raffles` WHERE `deliver_to` = %d AND `status` <> %d AND `delivered` = 0",
			ROW_FIELDS, guid, RAFFLE.active))) do
		pending[#pending + 1] = rowInfo(row, mineTickets[row.id], now)
	end

	local recent = {}
	for _, row in ipairs(readRows(string.format("SELECT %s FROM `raffles` WHERE `status` = %d ORDER BY `ends_at` DESC LIMIT %d",
			ROW_FIELDS, RAFFLE.drawn, RAFFLE.recentLimit))) do
		recent[#recent + 1] = rowInfo(row, mineTickets[row.id], now)
	end

	local current = active[1]
	send(player, {
		action = "data", coins = getCoins(player:getAccountId()), active = active, mine = mine, pending = pending,
		recent = recent, ranking = current and ranking(current.id, guid) or nil,
		tooltip = current and itemTooltip(player, current.id) or nil,
		config = { fee = RAFFLE.createFee, cut = RAFFLE.houseCut, hours = RAFFLE.hours, price = RAFFLE.ticketPrice,
			maxBuy = RAFFLE.maxBuy, busy = #active > 0 },
	})
end

-- ---------------------------------------------------------------- entrega

-- tenta entregar um prêmio pendente; devolve true se entregou
local function deliver(player, raffleId)
	local resultId = db.storeQuery(string.format("SELECT `item_data`, `item_name`, `status` FROM `raffles` WHERE `id` = %d " ..
		"AND `deliver_to` = %d AND `delivered` = 0 AND `status` <> %d", raffleId, player:getGuid(), RAFFLE.active))
	if not resultId then
		return false
	end
	local blob = result.getStream(resultId, "item_data")
	local name = result.getString(resultId, "item_name")
	local status = result.getNumber(resultId, "status")
	result.free(resultId)

	local item = Game.unserializeItem(blob)
	if not item then
		print(string.format("[Sorteio] item do sorteio %d não pôde ser lido", raffleId))
		return false
	end
	local ret
	local toPc = Pokemon and Pokemon.isFilledBall(item) and Pokemon.teamCount(player) >= POKEMON_PC.teamMax
	if toPc then
		local chest = Pokemon.pcChest(player)
		ret = chest and chest:addItemEx(item, INDEX_WHEREEVER, FLAG_NOLIMIT) or RETURNVALUE_NOTPOSSIBLE
	else
		ret = player:addItemEx(item, false)
	end
	if ret ~= RETURNVALUE_NOERROR then
		item:remove()
		toast(player, ret == RETURNVALUE_NOTENOUGHCAPACITY and
			string.format("Sem capacidade para receber %s. Libere peso e use Resgatar na janela de sorteios.", name) or
			string.format("Sem espaço para receber %s. Libere a mochila e use Resgatar na janela de sorteios.", name), "warning")
		return false
	end
	db.query(string.format("UPDATE `raffles` SET `delivered` = 1 WHERE `id` = %d", raffleId))
	if status == RAFFLE.returned then
		toast(player, string.format("%s voltou para você%s.", name, toPc and " (no PC)" or ""), "info")
	else
		toast(player, string.format("Você recebeu %s do sorteio%s!", name, toPc and " (no PC: a equipe está cheia)" or ""),
			"success")
	end
	if Pokemon and Pokemon.sendParty then
		Pokemon.sendParty(player)
	end
	return true
end

local function deliverPending(player)
	local resultId = db.storeQuery(string.format("SELECT `id` FROM `raffles` WHERE `deliver_to` = %d AND `delivered` = 0 " ..
		"AND `status` <> %d", player:getGuid(), RAFFLE.active))
	if not resultId then
		return
	end
	local ids = {}
	repeat
		ids[#ids + 1] = result.getNumber(resultId, "id")
	until not result.next(resultId)
	result.free(resultId)
	for _, id in ipairs(ids) do
		if not deliver(player, id) then
			break
		end
	end
end

-- ---------------------------------------------------------------- sorteio

local function draw(row)
	local entries, total = {}, 0
	local resultId = db.storeQuery("SELECT `player_id`, `player_name`, `count` FROM `raffle_tickets` WHERE `raffle_id` = " .. row.id ..
		" AND `count` > 0 ORDER BY `player_id`")
	if resultId then
		repeat
			local count = result.getNumber(resultId, "count")
			entries[#entries + 1] = { guid = result.getNumber(resultId, "player_id"), name = result.getString(resultId, "player_name"),
				count = count }
			total = total + count
		until not result.next(resultId)
		result.free(resultId)
	end

	local owner = Player(row.owner_name)
	if total == 0 then
		db.query(string.format("UPDATE `raffles` SET `status` = %d, `deliver_to` = %d WHERE `id` = %d AND `status` = %d",
			RAFFLE.returned, row.owner_id, row.id, RAFFLE.active))
		if owner then
			toast(owner, string.format("Ninguém comprou tickets do sorteio de %s.", row.item_name), "warning")
			deliver(owner, row.id)
		end
		return
	end

	local roll, winner = math.random(1, total), nil
	for _, entry in ipairs(entries) do
		roll = roll - entry.count
		if roll <= 0 then
			winner = entry
			break
		end
	end
	local pot = total * row.price
	local payout = split(pot)
	db.query(string.format("UPDATE `raffles` SET `status` = %d, `tickets` = %d, `winner_id` = %d, `winner_name` = %s, " ..
		"`payout` = %d, `deliver_to` = %d WHERE `id` = %d AND `status` = %d", RAFFLE.drawn, total, winner.guid,
		db.escapeString(winner.name), payout, winner.guid, row.id, RAFFLE.active))
	addCoins(row.owner_account, payout)

	if owner then
		toast(owner, string.format("Seu sorteio de %s terminou: %s ganhou. Você recebeu %d coins (%d vendidos, -%d%%).",
			row.item_name, winner.name, payout, pot, RAFFLE.houseCut), "success")
	end
	for _, entry in ipairs(entries) do
		local participant = Player(entry.guid)
		if participant and entry.guid ~= winner.guid then
			toast(participant, string.format("%s ganhou o sorteio de %s. Não foi desta vez!", winner.name, row.item_name))
		end
	end
	local winnerPlayer = Player(winner.guid)
	if winnerPlayer then
		deliver(winnerPlayer, row.id)
	end
	print(string.format("[Sorteio] %d (%s de %s): %s ganhou com %d de %d tickets; %d coins para o dono", row.id, row.item_name,
		row.owner_name, winner.name, winner.count, total, payout))
end

local function drawExpired()
	for _, row in ipairs(readRows(string.format("SELECT %s FROM `raffles` WHERE `status` = %d AND `ends_at` <= %d",
			ROW_FIELDS, RAFFLE.active, os.time()))) do
		draw(row)
	end
end

-- ---------------------------------------------------------------- ações

-- item na posição que o client mandou (mochila ou equipamento), conferindo o id
local function itemAt(player, x, y, z, clientId)
	if x ~= CONTAINER_POSITION then
		return nil
	end
	local item
	if bit.band(y, 0x40) ~= 0 then
		local container = player:getContainerById(y - 0x40)
		item = container and container:getItem(z)
	else
		item = player:getSlotItem(y)
	end
	if not item or item:getType():getClientId() ~= clientId then
		return nil
	end
	return item
end

-- sorteios abertos no servidor (só pode haver um)
local function activeCount()
	local resultId = db.storeQuery(string.format("SELECT COUNT(*) AS `n` FROM `raffles` WHERE `status` = %d", RAFFLE.active))
	if not resultId then
		return 0
	end
	local n = result.getNumber(resultId, "n")
	result.free(resultId)
	return n
end

local function create(player, item)
	if activeCount() > 0 then
		return toast(player, "Já existe um sorteio em andamento. Espere ele terminar para criar outro.", "error")
	end
	if not item then
		return toast(player, "Item não encontrado. Arraste de novo da mochila.", "error")
	end
	local itemType = item:getType()
	if not itemType:isMovable() or not itemType:isPickupable() or item:hasAttribute(ITEM_ATTRIBUTE_UNIQUEID) then
		return toast(player, "Este item não pode ser sorteado.", "error")
	end
	if item:isContainer() and item:getSize() > 0 then
		return toast(player, "Esvazie a mochila antes de sorteá-la.", "error")
	end
	local data = Pokemon and Pokemon.read(item)
	local entry = data and Pokemon.getEntry(player)
	if entry and entry.data.uid == data.uid then
		return toast(player, "Recolha o Pokémon antes de sorteá-lo.", "error")
	end
	local accountId = player:getAccountId()
	if getCoins(accountId) < RAFFLE.createFee then
		return toast(player, string.format("Criar um sorteio custa %d coins.", RAFFLE.createFee), "error")
	end

	local name, info, lookType = itemType:getName(), "", 0
	local count = item:getCount()
	if data then
		name = Pokemon.displayName(data)
		local tier = Pokemon.getTier(data)
		info = string.format("%sLevel %d · %s", data.shiny and "Shiny · " or "", data.level, tier.name)
		local mtype = MonsterType(data.species)
		lookType = Pokemon.addonLook(data) or (mtype and mtype:outfit().lookType) or 0
	elseif count > 1 then
		name = string.format("%dx %s", count, itemType:getPluralName() ~= "" and itemType:getPluralName() or name)
	end

	local blob = item:serialize()
	if not blob then
		return toast(player, "Este item não pode ser sorteado.", "error")
	end
	local now = os.time()
	if not db.query(string.format("INSERT INTO `raffles` (`owner_id`, `owner_account`, `owner_name`, `item_client_id`, `item_count`, " ..
			"`item_name`, `item_info`, `look_type`, `item_data`, `price`, `created`, `ends_at`) VALUES " ..
			"(%d, %d, %s, %d, %d, %s, %s, %d, %s, %d, %d, %d)", player:getGuid(), accountId, db.escapeString(player:getName()),
			itemType:getClientId(), count, db.escapeString(name), db.escapeString(info), lookType, db.escapeBlob(blob, #blob),
			RAFFLE.ticketPrice, now, now + RAFFLE.hours * 3600)) then
		return toast(player, "Não foi possível criar o sorteio.", "error")
	end
	item:remove()
	addCoins(accountId, -RAFFLE.createFee)
	if data and Pokemon.sendParty then
		Pokemon.sendParty(player)
	end
	toast(player, string.format("Sorteio de %s criado! Termina em %dh.", name, RAFFLE.hours), "success")
	send(player, { action = "created" })
end

local function buy(player, raffleId, amount)
	if not raffleId or not amount or amount < 1 or amount > RAFFLE.maxBuy then
		return
	end
	local row = readRows(string.format("SELECT %s FROM `raffles` WHERE `id` = %d", ROW_FIELDS, raffleId))[1]
	if not row or row.status ~= RAFFLE.active or row.ends_at <= os.time() then
		return toast(player, "Este sorteio já terminou.", "error")
	end
	local accountId = player:getAccountId()
	if row.owner_account == accountId then
		return toast(player, "Você não pode comprar tickets do seu próprio sorteio.", "error")
	end
	local cost = amount * row.price
	if getCoins(accountId) < cost then
		return toast(player, string.format("Você precisa de %d coins para %d ticket%s.", cost, amount, amount > 1 and "s" or ""), "error")
	end
	addCoins(accountId, -cost)
	db.query(string.format("INSERT INTO `raffle_tickets` (`raffle_id`, `player_id`, `player_name`, `count`) VALUES (%d, %d, %s, %d) " ..
		"ON DUPLICATE KEY UPDATE `count` = `count` + VALUES(`count`), `player_name` = VALUES(`player_name`)", raffleId,
		player:getGuid(), db.escapeString(player:getName()), amount))
	db.query(string.format("UPDATE `raffles` SET `tickets` = `tickets` + %d WHERE `id` = %d", amount, raffleId))
	toast(player, string.format("Você comprou %d ticket%s do sorteio de %s.", amount, amount > 1 and "s" or "", row.item_name), "success")
end

local opcodeEvent = CreatureEvent("RaffleOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= RAFFLE.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	local function number(key)
		return tonumber(buffer:match('"' .. key .. '"%s*:%s*(-?%d+)'))
	end
	if action ~= "open" and throttled(player) then
		return
	end
	if action == "create" then
		local x, y, z = number("x"), number("y"), number("z")
		local item = x and y and z and itemAt(player, x, y, z, number("itemId"))
		create(player, item)
	elseif action == "buy" then
		buy(player, number("id"), number("amount"))
	elseif action == "claim" then
		deliverPending(player)
	elseif action ~= "open" then
		return
	end
	sendData(player)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("RaffleLogin")

function loginEvent.onLogin(player)
	player:registerEvent("RaffleOpcode")
	-- espera o login terminar (mochilas abertas) antes de entregar
	local guid = player:getGuid()
	addEvent(function()
		local target = Player(guid)
		if target then
			deliverPending(target)
		end
	end, 2000)
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("RaffleLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local think = GlobalEvent("RaffleDraw")

function think.onThink(interval)
	drawExpired()
	return true
end

think:interval(RAFFLE.checkInterval)
think:register()

local startup = GlobalEvent("RaffleTables")

function startup.onStartup()
	createTables()
	return true
end

startup:register()

-- ---------------------------------------------------------------- GM: sorteio simulado (para testar a janela)
-- /sorteio simular[, espécie ou item][, participantes]: sorteio aberto com uma esfera de Pokémon (espécie sorteada se não
--   vier) ou com um item pelo nome (ex.: moltres sword), dono de mentira (id 0) e participantes de mentira (ids
--   negativos, ninguém recebe o prêmio nem coins deles)
-- /sorteio limpar: apaga os sorteios simulados (e os tickets deles)
-- /sorteio terminar: encerra agora o sorteio aberto (simulado ou não) e sorteia o vencedor como no fim do tempo
local SIMULATED_OWNER = "Kowalski"
local SIMULATED_NAMES = { "Kiyotaka", "Cesinha", "Newzz", "MediT", "Ash", "Misty", "Brock", "Gary", "Dawn", "Serena",
	"Iris", "Cilan", "May", "Max", "Tracey", "Lillie", "Gladion", "Hau", "Mallow", "Lana" }

-- grava o sorteio simulado e os tickets de mentira; devolve o texto para o GM
local function insertSimulated(clientId, count, name, info, lookType, blob, participants)
	local now = os.time()
	db.query(string.format("INSERT INTO `raffles` (`owner_id`, `owner_account`, `owner_name`, `item_client_id`, `item_count`, " ..
		"`item_name`, `item_info`, `look_type`, `item_data`, `price`, `created`, `ends_at`) VALUES " ..
		"(0, 0, %s, %d, %d, %s, %s, %d, %s, %d, %d, %d)", db.escapeString(SIMULATED_OWNER), clientId, count,
		db.escapeString(name), db.escapeString(info), lookType, db.escapeBlob(blob, #blob), RAFFLE.ticketPrice,
		now - math.random(600, 7200), now + RAFFLE.hours * 3600))
	local resultId = db.storeQuery("SELECT MAX(`id`) AS `id` FROM `raffles` WHERE `owner_id` = 0")
	if not resultId then
		return "Não foi possível criar o sorteio."
	end
	local raffleId = result.getNumber(resultId, "id")
	result.free(resultId)

	local people = math.max(0, math.min(participants, #SIMULATED_NAMES))
	local total = 0
	for i = 1, people do
		local tickets = math.random(1, 250)
		total = total + tickets
		db.query(string.format("INSERT INTO `raffle_tickets` (`raffle_id`, `player_id`, `player_name`, `count`) VALUES (%d, %d, %s, %d)",
			raffleId, -i, db.escapeString(SIMULATED_NAMES[i]), tickets))
	end
	db.query(string.format("UPDATE `raffles` SET `tickets` = %d WHERE `id` = %d", total, raffleId))
	return string.format("Sorteio simulado: %s, %d participantes, %d tickets.", name, people, total)
end

-- item pelo nome (o do items.xml, ex.: moltres sword); peça de set usa o nome do Build
local function simulateItem(name, participants)
	local itemType = ItemType(name)
	if not itemType or itemType:getId() == 0 then
		return "Não achei Pokémon nem item com o nome: " .. name
	end
	if not itemType:isMovable() or not itemType:isPickupable() then
		return "Este item não pode ser sorteado: " .. name
	end
	local item = Game.createItem(itemType:getId(), 1)
	if not item then
		return "Não foi possível criar o item."
	end
	local blob = item:serialize()
	item:remove()
	local piece = POKEMON_EQUIP_ITEMS and POKEMON_EQUIP_ITEMS[itemType:getId()]
	local display = piece and piece.name or (itemType:getName():gsub("^%l", string.upper))
	local setInfo = POKEMON_SET_PIECES and POKEMON_SET_PIECES[itemType:getId()]
	local info = setInfo and Pokemon.setTier and Pokemon.setTier(setInfo.set).name or ""
	return insertSimulated(itemType:getClientId(), 1, display, info, 0, blob, participants)
end

local function simulate(player, speciesName, participants)
	if activeCount() > 0 then
		return "Já existe um sorteio em andamento. Use /sorteio limpar (só apaga os simulados) ou espere ele terminar."
	end
	if speciesName == "" then
		local names = {}
		for name, species in pairs(POKEMON_SPECIES) do
			if species.pokemon then
				names[#names + 1] = name
			end
		end
		speciesName = names[math.random(#names)]
	end
	local species = Pokemon.getSpecies(speciesName)
	if not species then
		return simulateItem(speciesName, participants)
	end
	local ball = Pokemon.ballByKey("ultra")
	local data = Pokemon.newCreature(speciesName, math.random(30, POKEMON.maxLevel), ball.id, SIMULATED_OWNER)
	local item = Game.createItem(ball.filled, 1)
	if not item then
		return "Não foi possível criar a esfera."
	end
	Pokemon.write(item, data)
	local blob = item:serialize()
	local itemType = item:getType()
	item:remove()

	local tier = Pokemon.getTier(data)
	local mtype = MonsterType(data.species)
	local lookType = Pokemon.addonLook(data) or (mtype and mtype:outfit().lookType) or 0
	return insertSimulated(itemType:getClientId(), 1, Pokemon.displayName(data),
		string.format("%sLevel %d · %s", data.shiny and "Shiny · " or "", data.level, tier.name), lookType, blob, participants)
end

local gm = TalkAction("/sorteio")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local args = {}
	for part in param:gmatch("[^,]+") do
		args[#args + 1] = (part:gsub("^%s+", ""):gsub("%s+$", ""):gsub('^"(.*)"$', "%1"):gsub("^'(.*)'$", "%1"))
	end
	local action = (args[1] or ""):lower()
	local text
	if action == "simular" then
		text = simulate(player, (args[2] or ""):lower(), tonumber(args[3]) or 12)
	elseif action == "terminar" then
		if activeCount() == 0 then
			text = "Nenhum sorteio em andamento."
		else
			db.query(string.format("UPDATE `raffles` SET `ends_at` = %d WHERE `status` = %d", os.time(), RAFFLE.active))
			drawExpired()
			text = "Sorteio encerrado."
		end
	elseif action == "limpar" then
		db.query("DELETE FROM `raffles` WHERE `owner_id` = 0")
		text = "Sorteios simulados apagados."
	else
		player:sendToast("Sorteio (GM)", "Use: /sorteio simular[, espécie ou item][, participantes], /sorteio terminar ou /sorteio limpar",
			"warning")
		return false
	end
	player:sendToast("Sorteio (GM)", text, "info")
	sendData(player)
	return false
end

gm:separator(" ")
gm:register()
