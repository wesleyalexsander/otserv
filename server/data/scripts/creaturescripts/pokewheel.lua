-- Pokémon Wheel pelo módulo game_pokewheel do client (OTCv8).
-- Várias roletas (POKE_WHEEL.wheels), cada uma com 8 prêmios; o jogador escolhe no client qual girar e os tickets
-- valem para qualquer uma. Cada giro gasta 1 ticket e o servidor sorteia o prêmio pelo peso (chance) de cada um; o
-- prêmio fica pendente (storagePending) e só é entregue depois de spinTime, quando a roleta do client para. Deslogou
-- antes disso: recebe no próximo login. Tickets são comprados só com kks (gold da mochila, o banco não
-- conta), ticketKk cada.
-- Prêmio pode ser item, coins ou criatura (esfera cheia com a espécie no nível dado: vai para a mochila, para o PC com a
-- equipe cheia ou para o inbox, igual ao Egg Banner).
-- Os prêmios ficam na roleta na ordem da lista (o 1º em cima, os outros no sentido horário). tier: "common",
-- "hard" (muito difícil, fatia dourada) e "mythic" (quase impossível, fatia roxa); hard e mythic avisam o servidor todo.
-- Protocolo: opcode estendido POKE_WHEEL.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"spin","data":{"wheel":"id"}}
--                       {"action":"buy","data":{"amount":n}} (paga amount * ticketKk em kks)
--   servidor -> client: {"action":"info",...} | {"action":"spin","slot":n,...} | {"action":"error","message":...}
-- GM: /wheel tickets <n> [nome] (soma tickets; negativo tira)

local function item(id, count, name, chance, tier)
	return { kind = "item", id = id, count = count, name = name, chance = chance, tier = tier or "common" }
end

local function coins(count, chance, tier)
	return { kind = "coins", count = count, name = "coins", chance = chance, tier = tier or "common" }
end

-- species = nome do monstro (como em POKEMON_SPECIES); ball = id interno da esfera (simples, superior, suprema, absoluta)
local function creature(species, level, ball, chance, tier)
	return { kind = "creature", species = species, level = level, ball = ball, count = 1, chance = chance,
		tier = tier or "common" }
end

local POKE_WHEEL = {
	opcode = 229,
	ticketKk = 15, -- preço de 1 ticket em kks
	maxBuy = 100, -- tickets por compra
	kk = 1000000, -- gold em 1 kk
	coinsStorage = 1,
	storageTickets = 47500,
	storagePending = 47501, -- prêmio sorteado e ainda não entregue: índice da roleta * 100 + posição (0 = nenhum)
	spinTime = 4700, -- ms até entregar o prêmio (o giro do client leva 4600)
	cooldown = 400, -- ms entre ações do mesmo jogador

	-- roletas na ordem do seletor do client. Em cada uma: chance em porcentagem (a soma precisa dar 100) e a ordem é a
	-- posição na roleta (o 1º em cima, horário)
	wheels = {
		{
			id = "lickilicky", name = "Lickilicky",
			prizes = {
				item(2143, 20, "Poké Ball", 24),
				item(4839, 10, "Potion", 20),
				creature("lickilicky", 30, "suprema", 1.45, "hard"),
				item(2144, 10, "Great Ball", 17),
				item(5885, 5, "Revive", 14),
				item(5022, 10, "Ultra Ball", 13),
				creature("shiny lickilicky", 40, "absoluta", 0.05, "mythic"),
				item(7281, 3, "Rare Candy", 10.5),
			},
		},
		{
			id = "porygonz", name = "Porygon-Z",
			prizes = {
				item(5022, 10, "Ultra Ball", 22),
				item(7281, 2, "Rare Candy", 18),
				creature("porygon2", 30, "suprema", 1.45, "hard"),
				item(5885, 5, "Revive", 18),
				creature("porygon", 15, "superior", 10),
				item(2144, 15, "Great Ball", 16),
				creature("porygon-z", 40, "absoluta", 0.05, "mythic"),
				item(6550, 3, "HP Up", 14.5),
			},
		},
	},
}

local lastAction = {}

local function getCoins(player)
	return math.max(0, Game.getAccountStorageValue(player:getAccountId(), POKE_WHEEL.coinsStorage))
end

local function setCoins(player, value)
	Game.setAccountStorageValue(player:getAccountId(), POKE_WHEEL.coinsStorage, value)
end

local function getTickets(player)
	return math.max(0, player:getStorageValue(POKE_WHEEL.storageTickets))
end

local function setTickets(player, value)
	player:setStorageValue(POKE_WHEEL.storageTickets, math.max(0, value))
end

local function send(player, data)
	player:sendExtendedOpcode(POKE_WHEEL.opcode, Pokemon.encode(data))
end

local function prizeName(prize)
	if prize.kind == "creature" then
		return Pokemon.speciesName(prize.species)
	end
	return prize.name
end

local function prizeText(prize)
	if prize.kind == "coins" then
		return string.format("%d coins", prize.count)
	elseif prize.kind == "creature" then
		return string.format("%s (nível %d)", prizeName(prize), prize.level)
	end
	return string.format("%dx %s", prize.count, prize.name)
end

local function wheelById(id)
	for _, wheel in ipairs(POKE_WHEEL.wheels) do
		if wheel.id == id then
			return wheel
		end
	end
	return nil
end

local function prizesInfo(wheel)
	local list = {}
	for i, prize in ipairs(wheel.prizes) do
		local entry = { kind = prize.kind, count = prize.count, name = prizeName(prize), text = prizeText(prize),
			chance = prize.chance, tier = prize.tier }
		if prize.kind == "item" then
			entry.clientId = ItemType(prize.id):getClientId()
		elseif prize.kind == "creature" then
			-- aparência para o client desenhar a criatura (UICreature)
			local mtype = MonsterType(prize.species)
			local outfit = mtype and mtype:outfit() or {}
			entry.look, entry.head, entry.body = outfit.lookType or 0, outfit.lookHead or 0, outfit.lookBody or 0
			entry.legs, entry.feet = outfit.lookLegs or 0, outfit.lookFeet or 0
		end
		list[i] = entry
	end
	return list
end

local function wheelsInfo()
	local list = {}
	for i, wheel in ipairs(POKE_WHEEL.wheels) do
		list[i] = { id = wheel.id, name = wheel.name, prizes = prizesInfo(wheel) }
	end
	return list
end

local function sendInfo(player, message)
	send(player, {
		action = "info", tickets = getTickets(player), gold = math.floor(player:getMoney() / POKE_WHEEL.kk),
		ticketKk = POKE_WHEEL.ticketKk, maxBuy = POKE_WHEEL.maxBuy, wheels = wheelsInfo(), message = message,
	})
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

local function buy(player, amount)
	if not amount or amount < 1 or amount > POKE_WHEEL.maxBuy then
		sendError(player, "Quantidade inválida.")
		return
	end
	local cost = amount * POKE_WHEEL.ticketKk
	if player:getMoney() < cost * POKE_WHEEL.kk or not player:removeMoney(cost * POKE_WHEEL.kk) then
		sendError(player, string.format("Você precisa de %dkk na mochila.", cost))
		return
	end
	setTickets(player, getTickets(player) + amount)
	sendInfo(player, amount == 1 and "Você comprou 1 ticket." or string.format("Você comprou %d tickets.", amount))
end

-- sorteia a posição pelo peso (chance) de cada prêmio
local function roll(wheel)
	local total = 0
	for _, prize in ipairs(wheel.prizes) do
		total = total + prize.chance
	end
	local value = math.random() * total
	for i, prize in ipairs(wheel.prizes) do
		value = value - prize.chance
		if value < 0 then
			return i
		end
	end
	return 1
end

local function deliver(player, prize)
	if prize.kind == "coins" then
		setCoins(player, getCoins(player) + prize.count)
		return true
	end
	if prize.kind == "creature" then
		local ball = Pokemon.ballByKey(prize.ball)
		local data = ball and Pokemon.newCreature(prize.species, prize.level, ball.id, player:getName())
		if not data then
			return false
		end
		if Pokemon.giveBall(player, ball.filled, data) then
			return true
		end
		local inbox = player:getInbox()
		local item = inbox and inbox:addItem(ball.filled, 1, -1, FLAG_NOLIMIT)
		if item then
			Pokemon.write(item, data)
		end
		return item ~= nil
	end
	if player:addItem(prize.id, prize.count, false) then
		return true
	end
	local inbox = player:getInbox()
	return inbox and inbox:addItem(prize.id, prize.count, -1, FLAG_NOLIMIT) ~= nil
end

-- entrega o prêmio pendente (se houver) e avisa o servidor quando é raro
local function deliverPending(player)
	local pending = player:getStorageValue(POKE_WHEEL.storagePending)
	if pending <= 0 then
		return
	end
	player:setStorageValue(POKE_WHEEL.storagePending, 0)
	local wheel = POKE_WHEEL.wheels[math.floor(pending / 100)]
	local prize = wheel and wheel.prizes[pending % 100]
	if not prize then
		return
	end
	if not deliver(player, prize) then
		print(string.format("[Pokémon Wheel] %s não recebeu %s", player:getName(), prizeText(prize)))
	end
	if prize.tier == "hard" or prize.tier == "mythic" then
		local text = string.format("%s ganhou %s na roleta %s!", player:getName(), prizeText(prize), wheel.name)
		for _, target in ipairs(Game.getPlayers()) do
			if target:getGuid() ~= player:getGuid() then
				target:sendToast("Pokémon Wheel", text, "info", prize.tier == "mythic" and "#d97bff" or "#ffcb05")
			end
		end
	end
end

local function spin(player, wheelId)
	local wheel = wheelById(wheelId) or POKE_WHEEL.wheels[1]
	local tickets = getTickets(player)
	if tickets < 1 then
		sendError(player, "Você não tem tickets. Compre em Comprar tickets.")
		return
	end
	-- giro anterior ainda não entregue (pedido repetido): entrega antes de sortear outro
	deliverPending(player)
	local index = 1
	for i, w in ipairs(POKE_WHEEL.wheels) do
		if w == wheel then
			index = i
		end
	end
	local slot = roll(wheel)
	local prize = wheel.prizes[slot]
	setTickets(player, tickets - 1)
	player:setStorageValue(POKE_WHEEL.storagePending, index * 100 + slot)
	local playerId = player:getId()
	addEvent(function()
		local target = Player(playerId)
		if target then
			deliverPending(target)
		end
	end, POKE_WHEEL.spinTime)
	send(player, {
		action = "spin", wheel = wheel.id, slot = slot, prize = prizeText(prize), tier = prize.tier, tickets = getTickets(player),
		gold = math.floor(player:getMoney() / POKE_WHEEL.kk),
	})
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < POKE_WHEEL.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

local opcodeEvent = CreatureEvent("PokeWheelOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= POKE_WHEEL.opcode then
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
	if action == "buy" then
		buy(player, tonumber(buffer:match('"amount"%s*:%s*(%d+)')))
	elseif action == "spin" then
		spin(player, buffer:match('"wheel"%s*:%s*"([%w%-]+)"'))
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("PokeWheelLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PokeWheelOpcode")
	-- prêmio de um giro que não chegou a ser entregue (deslogou durante o giro)
	if player:getStorageValue(POKE_WHEEL.storagePending) > 0 then
		local playerId = player:getId()
		addEvent(function()
			local target = Player(playerId)
			if target then
				target:sendToast("Pokémon Wheel", "Você recebeu o prêmio do seu último giro.", "success")
				deliverPending(target)
			end
		end, 2000)
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("PokeWheelLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local gm = TalkAction("/wheel")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local value, name = param:match("^tickets%s+(-?%d+)%s*(.-)%s*$")
	value = tonumber(value)
	if not value then
		player:sendToast("Pokémon Wheel (GM)", "Use: /wheel tickets <n> [nome]", "warning")
		return false
	end
	local target = name ~= "" and Player(name) or player
	if not target then
		player:sendToast("Pokémon Wheel (GM)", "Personagem não encontrado ou offline.", "warning")
		return false
	end
	setTickets(target, getTickets(target) + value)
	if target:getGuid() ~= player:getGuid() then
		sendInfo(target)
	end
	player:sendToast("Pokémon Wheel (GM)", string.format("%s agora tem %d tickets.", target:getName(), getTickets(target)),
		"info", "#ffcb05")
	sendInfo(player)
	return false
end

gm:separator(" ")
gm:register()
