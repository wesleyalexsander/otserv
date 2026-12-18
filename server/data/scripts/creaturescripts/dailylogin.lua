-- Login Diário pelo módulo game_dailylogin do client (OTCv8).
-- Cada mês tem um calendário com as recompensas de cada dia (de 1 a 3 itens/coins por dia, MAX_PER_DAY): no dia 11
-- o jogador resgata as recompensas do dia 11, até o fim
-- do mês; o mês novo recomeça do zero. Dias que passaram sem resgate ficam perdidos e podem ser recuperados com coins
-- (recoverPrice por dia, a mesma account storage do Battle Pass e do Altar do Mew): recuperar entrega na hora.
-- Mês com menos de 31 dias: usa as primeiras (dias - 1) recompensas e a última da lista fica sempre no último dia.
-- Protocolo: opcode estendido DAILY_LOGIN.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"claim"} (o dia de hoje)
--                       {"action":"recover","data":{"day":n}} (um dia perdido) | {"action":"recover"} (todos)
--   servidor -> client: {"action":"info",...} | {"action":"error","message":...}
-- GM: /daily reset [nome] | /daily day <n> [nome] (tira o resgate do dia n, para testar perdidos e o de hoje)

local function item(id, count, name)
	return { kind = "item", id = id, count = count or 1, name = name }
end

local function coins(count)
	return { kind = "coins", count = count, name = "coins" }
end

-- até MAX_PER_DAY recompensas por dia (o dia no client tem espaço para 3 itens lado a lado)
local MAX_PER_DAY = 3

-- cor dos avisos no canto da tela (player:sendToast, data/scripts/lib/toast.lua): o dourado das moedas
local TOAST_COLOR = "#ffcb05"

local MONTHS = { "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho", "Julho", "Agosto", "Setembro", "Outubro",
	"Novembro", "Dezembro" }

local DAILY_LOGIN = {
	opcode = 227,
	recoverPrice = 2, -- coins por dia perdido recuperado (nil desliga a recuperação)
	coinsStorage = 1, -- account storage com o saldo de coins (igual ao Battle Pass)
	cooldown = 500, -- ms entre ações, evita spam

	storageMonth = 47400, -- mês do calendário atual (202612): mês diferente zera os resgates
	-- dias resgatados em bits (dia n = 2^(n-1)). A storage é int32, então guarda 30 dias: o dia 31 fica na seguinte
	storageClaimed = 47401,

	-- um dia por linha: { recompensa, recompensa, recompensa, highlight = true } (highlight = card dourado, usado no
	-- fim de cada semana e no último dia)
	rewards = {
		{ item(2143, 5, "Poké Ball") },
		{ item(4839, 2, "Potion") },
		{ item(2160, 1, "Crystal Coin") },
		{ item(2144, 3, "Great Ball") },
		{ item(5885, 1, "Revive") },
		{ item(2695, 1, "Egg") },
		{ coins(2), item(2144, 3, "Great Ball"), highlight = true },
		{ item(2143, 10, "Poké Ball") },
		{ item(4839, 3, "Potion") },
		{ item(2160, 2, "Crystal Coin") },
		{ item(2144, 5, "Great Ball") },
		{ item(5885, 2, "Revive") },
		{ item(2695, 2, "Egg") },
		{ item(7281, 1, "Rare Candy"), item(4839, 5, "Potion"), coins(2), highlight = true },
		{ item(5022, 2, "Ultra Ball") },
		{ item(4839, 5, "Potion") },
		{ item(2160, 3, "Crystal Coin") },
		{ item(6550, 1, "HP Up") },
		{ item(5885, 3, "Revive") },
		{ item(2695, 3, "Egg") },
		{ coins(5), item(5022, 3, "Ultra Ball"), highlight = true },
		{ item(5022, 3, "Ultra Ball") },
		{ item(4839, 6, "Potion") },
		{ item(2160, 4, "Crystal Coin") },
		{ item(6547, 2, "Protein") },
		{ item(7281, 2, "Rare Candy") },
		{ item(2695, 4, "Egg") },
		{ item(9941, 1, "Thunder Stone"), item(7281, 2, "Rare Candy"), coins(3), highlight = true },
		{ item(5022, 5, "Ultra Ball") },
		{ item(2160, 5, "Crystal Coin") },
		{ item(12410, 1, "Master Ball"), item(5022, 5, "Ultra Ball"), coins(5), highlight = true },
	},
}

local lastAction = {}

local function getStorage(player, key)
	return math.max(0, player:getStorageValue(key))
end

local function getCoins(player)
	return math.max(0, Game.getAccountStorageValue(player:getAccountId(), DAILY_LOGIN.coinsStorage))
end

local function setCoins(player, value)
	Game.setAccountStorageValue(player:getAccountId(), DAILY_LOGIN.coinsStorage, value)
end

local function currentMonth()
	return tonumber(os.date("%Y%m"))
end

local function today()
	return os.date("*t").day
end

local function daysInMonth()
	local now = os.date("*t")
	return os.date("*t", os.time({ year = now.year, month = now.month + 1, day = 0, hour = 12 })).day
end

-- segundos até a meia-noite seguinte e até o fim do mês
local function dayEndsIn()
	local now = os.date("*t")
	return os.time({ year = now.year, month = now.month, day = now.day + 1, hour = 0, min = 0, sec = 0 }) - os.time()
end

local function monthEndsIn()
	local now = os.date("*t")
	return os.time({ year = now.year, month = now.month + 1, day = 1, hour = 0, min = 0, sec = 0 }) - os.time()
end

-- trilha do mês: as primeiras (dias - 1) recompensas e a última da lista no último dia
local function monthRewards()
	local days = daysInMonth()
	local list = {}
	for i = 1, days - 1 do
		list[i] = DAILY_LOGIN.rewards[i]
	end
	list[days] = DAILY_LOGIN.rewards[#DAILY_LOGIN.rewards]
	return list
end

local CLAIM_BITS = 30

local function claimKey(day)
	return DAILY_LOGIN.storageClaimed + math.floor((day - 1) / CLAIM_BITS)
end

local function isClaimed(player, day)
	return math.floor(getStorage(player, claimKey(day)) / 2 ^ ((day - 1) % CLAIM_BITS)) % 2 == 1
end

local function setClaimed(player, day, claimed)
	if isClaimed(player, day) == claimed then
		return
	end
	local bit = 2 ^ ((day - 1) % CLAIM_BITS)
	player:setStorageValue(claimKey(day), getStorage(player, claimKey(day)) + (claimed and bit or -bit))
end

-- mês novo zera os resgates
local function refresh(player)
	if player:getStorageValue(DAILY_LOGIN.storageMonth) ~= currentMonth() then
		player:setStorageValue(DAILY_LOGIN.storageMonth, currentMonth())
		player:setStorageValue(claimKey(1), 0)
		player:setStorageValue(claimKey(31), 0)
	end
end

local function canClaim(player)
	return not isClaimed(player, today())
end

-- dias que já passaram sem resgate
local function missedDays(player)
	local list = {}
	for day = 1, today() - 1 do
		if not isClaimed(player, day) then
			list[#list + 1] = day
		end
	end
	return list
end

local function rewardInfo(reward)
	if reward.kind == "coins" then
		return { kind = "coins", count = reward.count, name = reward.name }
	end
	local itemType = ItemType(reward.id)
	return { kind = "item", clientId = itemType:getClientId(), count = reward.count, name = reward.name or itemType:getName() }
end

local function dayInfo(day)
	local items = {}
	for i = 1, math.min(#day, MAX_PER_DAY) do
		items[i] = rewardInfo(day[i])
	end
	return { items = items, highlight = day.highlight or false }
end

-- "5x Poké Ball, 2 coins"
local function dayText(day)
	local parts = {}
	for i = 1, math.min(#day, MAX_PER_DAY) do
		local reward = day[i]
		parts[i] = reward.kind == "coins" and string.format("%d coins", reward.count)
			or string.format("%dx %s", reward.count, reward.name)
	end
	return table.concat(parts, ", ")
end

local function send(player, data)
	local json = Pokemon.encode(data)
	local CHUNK = 8000
	if #json <= CHUNK then
		player:sendExtendedOpcode(DAILY_LOGIN.opcode, json)
		return
	end
	-- partes com os prefixos S/P/E que o ProtocolGame do OTCv8 junta
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(DAILY_LOGIN.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function sendInfo(player, message)
	refresh(player)
	local rewards = {}
	for i, reward in ipairs(monthRewards()) do
		rewards[i] = dayInfo(reward)
		rewards[i].claimed = isClaimed(player, i)
	end
	local month = tonumber(os.date("%m"))
	send(player, {
		action = "info",
		month = { name = MONTHS[month], year = tonumber(os.date("%Y")), endsIn = monthEndsIn() },
		today = today(),
		canClaim = canClaim(player),
		recoverPrice = DAILY_LOGIN.recoverPrice,
		coins = getCoins(player),
		nextIn = dayEndsIn(),
		rewards = rewards,
		message = message,
	})
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

local function deliver(player, reward)
	if reward.kind == "coins" then
		setCoins(player, getCoins(player) + reward.count)
		return true
	end
	if player:addItem(reward.id, reward.count, false) then
		return true
	end
	local inbox = player:getInbox()
	return inbox and inbox:addItem(reward.id, reward.count, -1, FLAG_NOLIMIT) ~= nil
end

-- entrega as recompensas do dia e marca como resgatado; devolve o texto delas ou nil. O que não cabe na mochila vai
-- para o inbox, então só falha sem inbox; se a primeira não sair, nada é entregue e o dia continua livre
local function deliverDay(player, day)
	local rewards = monthRewards()[day]
	if not rewards or isClaimed(player, day) or not deliver(player, rewards[1]) then
		return nil
	end
	setClaimed(player, day, true)
	for i = 2, math.min(#rewards, MAX_PER_DAY) do
		if not deliver(player, rewards[i]) then
			print(string.format("[Login diário] %s não recebeu %dx %s do dia %d", player:getName(), rewards[i].count,
				rewards[i].name, day))
		end
	end
	return dayText(rewards)
end

local function claim(player)
	if not canClaim(player) then
		sendError(player, "Você já resgatou a recompensa de hoje.")
		return
	end
	local name = deliverDay(player, today())
	if not name then
		sendError(player, "Sem espaço para receber a recompensa.")
		return
	end
	player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	sendInfo(player, string.format("Dia %d resgatado: %s.", today(), name))
end

-- paga e resgata dias perdidos na hora: um dia (day) ou todos (cobra só os que foram entregues)
local function recover(player, day)
	local price = DAILY_LOGIN.recoverPrice
	local days = missedDays(player)
	if day then
		days = (day < today() and not isClaimed(player, day)) and { day } or {}
	end
	if not price or #days == 0 then
		sendError(player, "Não há dias perdidos para recuperar.")
		return
	end
	local coins = getCoins(player)
	if coins < #days * price then
		sendError(player, string.format("Você precisa de %d coins.", #days * price))
		return
	end
	local count = 0
	for _, missed in ipairs(days) do
		if not deliverDay(player, missed) then
			break
		end
		count = count + 1
	end
	if count == 0 then
		sendError(player, "Sem espaço para receber as recompensas.")
		return
	end
	setCoins(player, getCoins(player) - count * price)
	player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	sendInfo(player, count == 1 and "Você recuperou 1 dia." or string.format("Você recuperou %d dias.", count))
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < DAILY_LOGIN.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

local opcodeEvent = CreatureEvent("DailyLoginOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= DAILY_LOGIN.opcode then
		return
	end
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
		claim(player)
	elseif action == "recover" then
		recover(player, tonumber(buffer:match('"day"%s*:%s*(%d+)')))
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("DailyLoginLogin")

function loginEvent.onLogin(player)
	player:registerEvent("DailyLoginOpcode")
	refresh(player)
	if canClaim(player) then
		-- espera o client terminar de entrar no jogo para o aviso não se perder
		local playerId = player:getId()
		addEvent(function()
			local target = Player(playerId)
			if target and canClaim(target) then
				target:sendToast("Login diário", string.format("A recompensa do dia %d já pode ser resgatada.", today()),
					"info", TOAST_COLOR)
			end
		end, 2000)
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("DailyLoginLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local gm = TalkAction("/daily")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	-- /daily <comando> [número] [personagem]: sem nome, vale para quem digitou
	local cmd, value, name = param:match("^(%a+)%s*(%d*)%s*(.-)%s*$")
	if cmd ~= "reset" and cmd ~= "day" then
		player:sendCancelMessage("Use: /daily reset [nome] | /daily day <n> [nome]")
		return false
	end
	local target = player
	if name and name ~= "" then
		target = Player(name)
		if not target then
			player:sendCancelMessage("Personagem não encontrado ou offline.")
			return false
		end
	end
	refresh(target)
	if cmd == "reset" then
		target:setStorageValue(DAILY_LOGIN.storageMonth, -1)
		refresh(target)
	else
		local day = tonumber(value) or today()
		if day < 1 or day > daysInMonth() then
			player:sendCancelMessage(string.format("Dia entre 1 e %d.", daysInMonth()))
			return false
		end
		setClaimed(target, day, false)
	end
	local other = target:getGuid() ~= player:getGuid()
	if other then
		sendInfo(target)
	end
	player:sendToast("Login diário (GM)", "/daily " .. cmd .. (value ~= "" and (" " .. value) or "") .. " aplicado" ..
		(other and (" em " .. target:getName()) or "") .. ".", "info", TOAST_COLOR)
	sendInfo(player)
	return false
end

gm:separator(" ")
gm:register()
