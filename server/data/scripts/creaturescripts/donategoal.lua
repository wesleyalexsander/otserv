-- Donate Goal pelo módulo game_donategoal do client (OTCv8).
-- Meta da comunidade: um GM abre a meta com dois valores em coins (R$ 1 = 1 coin) e de 1 a 3 recompensas (itens ou
-- coins): a meta global (soma das doações de todos, ex.: 1.000) e a meta pessoal (quanto cada personagem precisa doar,
-- ex.: 10). Ela fica aberta por DONATE_GOAL.duration (2 dias). Conta toda doação feita ao servidor nesse tempo (compra
-- de coins), não as coins que o jogador já tem: quem registra a doação é o /donate do GM ou o sistema de pagamento,
-- chamando DonateGoal.registerDonation. Batida a meta global, todo personagem que bateu a meta pessoal resgata as
-- recompensas uma vez. Doações seguem contando até o fim do prazo, então dá para bater a pessoal depois da global.
-- Só existe uma meta por vez (a última aberta).
-- Protocolo: opcode estendido DONATE_GOAL.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"claim"}
--   servidor -> client: {"action":"info",...} | {"action":"error","message":...}
-- GM: /goal start <global> <pessoal> <id:qtd> [id:qtd] [id:qtd]  (coins:qtd dá coins). Sem argumentos a meta segue
--     DONATE_GOAL.default: valores e recompensas são lidos da config a cada consulta, então mudar a config (e
--     reiniciar o servidor) muda a meta aberta e os textos da janela
--     /goal desc <texto> (descrição da meta aberta, mostrada na janela; sem texto, o client monta uma automática)
--     /goal end (encerra a meta aberta) | /goal add <n> (soma n coins no progresso, para testar)
--     /donate <qtd>, <personagem>  doação feita ao servidor: credita as coins compradas e soma na meta aberta

-- cor dos avisos no canto da tela (player:sendToast, data/scripts/lib/toast.lua)
local TOAST_COLOR = "#ffcb05"

local DONATE_GOAL = {
	opcode = 228,
	duration = 2 * 24 * 60 * 60, -- segundos que a meta fica aberta
	maxRewards = 3,
	coinsStorage = 1, -- account storage com o saldo de coins (as coins compradas entram aqui, igual ao /coins)
	checkInterval = 10000, -- ms entre as checagens de prazo
	cooldown = 500, -- ms entre ações do mesmo jogador
	-- meta usada pelo /goal start sem argumentos: global, pessoal e recompensas "id:qtd" (coins:qtd para coins).
	-- Essa meta guarda 0 no banco e lê estes valores sempre que é consultada (mudou aqui, muda na meta aberta)
	default = { target = 1000, personal = 10, rewards = { "12410:1", "5022:10", "coins:5" } },
	-- status na tabela
	active = 0, reached = 1, failed = 2,
}

local lastAction = {}

local function getCoins(accountId)
	return math.max(0, Game.getAccountStorageValue(accountId, DONATE_GOAL.coinsStorage))
end

local function addCoins(accountId, amount)
	Game.setAccountStorageValue(accountId, DONATE_GOAL.coinsStorage, getCoins(accountId) + amount)
end

local function createTables()
	db.query([[
		CREATE TABLE IF NOT EXISTS `donate_goals` (
		  `id` int NOT NULL AUTO_INCREMENT,
		  `target` int NOT NULL,
		  `personal` int NOT NULL DEFAULT 0,
		  `description` varchar(255) NOT NULL DEFAULT '',
		  `rewards` varchar(255) NOT NULL,
		  `started` bigint NOT NULL,
		  `ends_at` bigint NOT NULL,
		  `total` int NOT NULL DEFAULT 0,
		  `status` tinyint NOT NULL DEFAULT 0,
		  PRIMARY KEY (`id`)
		) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8;
	]])
	-- tabela criada antes da meta pessoal existir
	db.query("ALTER TABLE `donate_goals` ADD COLUMN IF NOT EXISTS `personal` int NOT NULL DEFAULT 0 AFTER `target`")
	db.query("ALTER TABLE `donate_goals` ADD COLUMN IF NOT EXISTS `description` varchar(255) NOT NULL DEFAULT '' AFTER `personal`")
	db.query([[
		CREATE TABLE IF NOT EXISTS `donate_goal_donors` (
		  `goal_id` int NOT NULL,
		  `player_id` int NOT NULL,
		  `account_id` int NOT NULL,
		  `player_name` varchar(255) NOT NULL,
		  `amount` int NOT NULL DEFAULT 0,
		  `claimed` tinyint NOT NULL DEFAULT 0,
		  PRIMARY KEY (`goal_id`, `player_id`),
		  KEY `player` (`player_id`, `claimed`),
		  FOREIGN KEY (`goal_id`) REFERENCES `donate_goals`(`id`) ON DELETE CASCADE
		) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8;
	]])
end

-- recompensas guardadas como "id:qtd;coins:qtd" -> lista {kind, id, count, name}
local function parseRewards(text)
	local list = {}
	for id, count in text:gmatch("(%w+):(%d+)") do
		count = tonumber(count)
		if id == "coins" then
			list[#list + 1] = { kind = "coins", count = count, name = "coins" }
		else
			local itemType = ItemType(tonumber(id) or 0)
			if itemType and itemType:getId() ~= 0 then
				local name = itemType:getName()
				-- "master ball" -> "Master Ball"
				list[#list + 1] = { kind = "item", id = itemType:getId(), count = count,
					name = (name:gsub("(%a)([%w']*)", function(first, rest) return first:upper() .. rest end)) }
			end
		end
		if #list >= DONATE_GOAL.maxRewards then
			break
		end
	end
	return list
end

local function readGoal(where)
	local resultId = db.storeQuery("SELECT `id`, `target`, `personal`, `description`, `rewards`, `started`, `ends_at`, `total`, `status` FROM " ..
		"`donate_goals` " .. (where or "") .. " ORDER BY `id` DESC LIMIT 1")
	if not resultId then
		return nil
	end
	local goal = {
		id = result.getNumber(resultId, "id"), target = result.getNumber(resultId, "target"),
		personal = result.getNumber(resultId, "personal"), description = result.getString(resultId, "description"),
		rewards = result.getString(resultId, "rewards"), started = result.getNumber(resultId, "started"),
		ends = result.getNumber(resultId, "ends_at"), total = result.getNumber(resultId, "total"),
		status = result.getNumber(resultId, "status"),
	}
	result.free(resultId)
	-- meta aberta pelo /goal start sem argumentos: segue a config (0 / vazio no banco)
	local default = DONATE_GOAL.default
	if goal.target <= 0 then
		goal.target = default.target
	end
	if goal.personal <= 0 then
		goal.personal = default.personal
	end
	if goal.rewards == "" then
		goal.rewards = table.concat(default.rewards, ";")
	end
	goal.rewards = parseRewards(goal.rewards)
	return goal
end

-- a meta atual é sempre a última aberta (ativa, batida ou não)
local function currentGoal()
	return readGoal()
end

local function isOpen(goal)
	return goal and goal.status ~= DONATE_GOAL.failed and os.time() < goal.ends
end

local function donorRow(goalId, playerId)
	local resultId = db.storeQuery(string.format("SELECT `amount`, `claimed` FROM `donate_goal_donors` WHERE " ..
		"`goal_id` = %d AND `player_id` = %d", goalId, playerId))
	if not resultId then
		return nil
	end
	local row = { amount = result.getNumber(resultId, "amount"), claimed = result.getNumber(resultId, "claimed") == 1 }
	result.free(resultId)
	return row
end

local function rewardInfo(reward)
	if reward.kind == "coins" then
		return { kind = "coins", count = reward.count, name = reward.name }
	end
	return { kind = "item", clientId = ItemType(reward.id):getClientId(), count = reward.count, name = reward.name }
end

local function rewardText(rewards)
	local parts = {}
	for i, reward in ipairs(rewards) do
		parts[i] = reward.kind == "coins" and string.format("%d coins", reward.count)
			or string.format("%dx %s", reward.count, reward.name)
	end
	return table.concat(parts, ", ")
end

local function send(player, data)
	player:sendExtendedOpcode(DONATE_GOAL.opcode, Pokemon.encode(data))
end

local function sendInfo(player, message)
	local goal = currentGoal()
	local data = { action = "info", message = message }
	if goal then
		local you = donorRow(goal.id, player:getGuid())
		local rewards = {}
		for i, reward in ipairs(goal.rewards) do
			rewards[i] = rewardInfo(reward)
		end
		data.goal = {
			target = goal.target, personal = goal.personal, total = goal.total, reached = goal.status == DONATE_GOAL.reached,
			failed = goal.status == DONATE_GOAL.failed, open = isOpen(goal), endsIn = math.max(0, goal.ends - os.time()),
			rewards = rewards, description = goal.description, duration = goal.ends - goal.started,
		}
		data.you = { donated = you and you.amount or 0, claimed = you and you.claimed or false }
	end
	send(player, data)
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

local function deliver(player, reward)
	if reward.kind == "coins" then
		addCoins(player:getAccountId(), reward.count)
		return true
	end
	if player:addItem(reward.id, reward.count, false) then
		return true
	end
	local inbox = player:getInbox()
	return inbox and inbox:addItem(reward.id, reward.count, -1, FLAG_NOLIMIT) ~= nil
end

-- entrega as recompensas de uma meta batida e marca como resgatado; o que não cabe vai para o inbox
local function deliverGoal(player, goal)
	db.query(string.format("UPDATE `donate_goal_donors` SET `claimed` = 1 WHERE `goal_id` = %d AND `player_id` = %d",
		goal.id, player:getGuid()))
	for _, reward in ipairs(goal.rewards) do
		if not deliver(player, reward) then
			print(string.format("[Donate Goal] %s não recebeu %dx %s da meta %d", player:getName(), reward.count,
				reward.name, goal.id))
		end
	end
	player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
end

local function toastAll(title, text, filter)
	for _, target in ipairs(Game.getPlayers()) do
		if not filter or filter(target) then
			target:sendToast(title, text, "info", TOAST_COLOR)
		end
	end
end

local function markReached(goal)
	db.query(string.format("UPDATE `donate_goals` SET `status` = %d WHERE `id` = %d", DONATE_GOAL.reached, goal.id))
	toastAll("Meta batida!", "A meta de doação foi batida. Quem bateu a meta pessoal já pode resgatar as recompensas.")
end

DonateGoal = {}

-- doação feita ao servidor (compra de coins) por um personagem: soma na meta aberta. Devolve true se contou.
-- As coins em si são creditadas por quem chama (o /donate credita antes de chamar).
function DonateGoal.registerDonation(playerId, accountId, playerName, amount)
	local goal = currentGoal()
	if not isOpen(goal) or (amount or 0) <= 0 then
		return false
	end
	db.query(string.format("INSERT INTO `donate_goal_donors` (`goal_id`, `player_id`, `account_id`, `player_name`, " ..
		"`amount`) VALUES (%d, %d, %d, %s, %d) ON DUPLICATE KEY UPDATE `amount` = `amount` + VALUES(`amount`)",
		goal.id, playerId, accountId, db.escapeString(playerName), amount))
	db.query(string.format("UPDATE `donate_goals` SET `total` = `total` + %d WHERE `id` = %d", amount, goal.id))
	local player = Player(playerName)
	if player then
		local donated = donorRow(goal.id, playerId).amount
		local personal = donated >= goal.personal and "Meta pessoal batida!"
			or string.format("Faltam R$ %d para a sua meta pessoal.", goal.personal - donated)
		player:sendToast("Donate Goal", string.format("Sua doação de R$ %d contou para a meta. %s", amount, personal),
			"success")
		player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	end
	if goal.status == DONATE_GOAL.active and goal.total + amount >= goal.target then
		markReached(goal)
	end
	return true
end

local function claim(player)
	local goal = currentGoal()
	if not goal or goal.status ~= DONATE_GOAL.reached then
		sendError(player, "A meta ainda não foi batida.")
		return
	end
	local you = donorRow(goal.id, player:getGuid())
	if not you or you.amount < goal.personal then
		sendError(player, string.format("Só quem doou pelo menos R$ %d nesta meta pode resgatar.", goal.personal))
		return
	end
	if you.claimed then
		sendError(player, "Você já resgatou as recompensas desta meta.")
		return
	end
	deliverGoal(player, goal)
	sendInfo(player, "Você resgatou " .. rewardText(goal.rewards) .. ".")
end

-- metas batidas que já não são a atual: quem bateu a meta pessoal e não resgatou recebe no login
local function deliverOld(player)
	local current = currentGoal()
	local resultId = db.storeQuery(string.format("SELECT d.`goal_id` FROM `donate_goal_donors` d JOIN `donate_goals` g " ..
		"ON g.`id` = d.`goal_id` WHERE d.`player_id` = %d AND d.`claimed` = 0 AND d.`amount` >= g.`personal` AND " ..
		"g.`status` = %d AND g.`id` <> %d",
		player:getGuid(), DONATE_GOAL.reached, current and current.id or 0))
	if not resultId then
		return
	end
	local ids = {}
	repeat
		ids[#ids + 1] = result.getNumber(resultId, "goal_id")
	until not result.next(resultId)
	result.free(resultId)
	for _, id in ipairs(ids) do
		local goal = readGoal("WHERE `id` = " .. id)
		if goal then
			deliverGoal(player, goal)
			player:sendToast("Donate Goal", "Você recebeu " .. rewardText(goal.rewards) .. " de uma meta batida.",
				"success")
		end
	end
end

-- fim do prazo sem bater a meta: só encerra (as doações já viraram coins na conta de quem doou)
local function failGoal(goal)
	db.query(string.format("UPDATE `donate_goals` SET `status` = %d WHERE `id` = %d", DONATE_GOAL.failed, goal.id))
	toastAll("Donate Goal", "A meta de doação terminou sem ser batida. Fique de olho na próxima!", function(target)
		return donorRow(goal.id, target:getGuid()) ~= nil
	end)
end

local function checkExpired()
	local goal = currentGoal()
	if not goal or goal.status ~= DONATE_GOAL.active then
		return
	end
	-- a global pode ter baixado na config para menos do que já foi doado
	if goal.total >= goal.target then
		markReached(goal)
	elseif os.time() >= goal.ends then
		failGoal(goal)
	end
end

-- "2 dias" / "1 dia" / "36 horas"
local function durationText(seconds)
	if seconds % 86400 == 0 then
		local days = seconds / 86400
		return days == 1 and "1 dia" or string.format("%d dias", days)
	end
	local hours = math.max(1, math.floor(seconds / 3600))
	return hours == 1 and "1 hora" or string.format("%d horas", hours)
end

-- sem target/personal/rewards a meta segue a config (DONATE_GOAL.default); com eles, fica com esses valores
local function startGoal(target, personal, rewardsText)
	local goal = currentGoal()
	if goal and goal.status == DONATE_GOAL.active and os.time() < goal.ends then
		return false, "Já existe uma meta aberta. Use /goal end antes."
	end
	local fromConfig = not target
	local default = DONATE_GOAL.default
	local checkTarget, checkPersonal = target or default.target, personal or default.personal
	if checkTarget < 1 or checkPersonal < 1 or checkPersonal > checkTarget then
		return false, "Valores inválidos: a meta pessoal precisa ser maior que 0 e até a global."
	end
	if #parseRewards(rewardsText or table.concat(default.rewards, ";")) == 0 then
		return false, "Recompensas inválidas. Use id:qtd (ou coins:qtd), até 3."
	end
	local now = os.time()
	db.query(string.format("INSERT INTO `donate_goals` (`target`, `personal`, `rewards`, `started`, `ends_at`) VALUES " ..
		"(%d, %d, %s, %d, %d)", fromConfig and 0 or target, fromConfig and 0 or personal,
		db.escapeString(fromConfig and "" or rewardsText), now, now + DONATE_GOAL.duration))
	toastAll("Donate Goal", string.format("Nova meta de doação: R$ %d em %s. Doe R$ %d ao servidor e ganhe as " ..
		"recompensas!", checkTarget, durationText(DONATE_GOAL.duration), checkPersonal))
	return true
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < DONATE_GOAL.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

local opcodeEvent = CreatureEvent("DonateGoalOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= DONATE_GOAL.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	checkExpired()
	if action == "open" then
		sendInfo(player)
		return
	end
	if throttled(player) then
		-- responde mesmo assim: o client trava os botões até receber algo
		sendInfo(player)
		return
	end
	if action == "claim" then
		claim(player)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("DonateGoalLogin")

function loginEvent.onLogin(player)
	player:registerEvent("DonateGoalOpcode")
	-- espera o client terminar de entrar no jogo para os avisos não se perderem
	local playerId = player:getId()
	addEvent(function()
		local target = Player(playerId)
		if not target then
			return
		end
		deliverOld(target)
		local goal = currentGoal()
		local you = goal and donorRow(goal.id, target:getGuid())
		if goal and goal.status == DONATE_GOAL.reached and you and you.amount >= goal.personal and not you.claimed then
			target:sendToast("Donate Goal", "A meta foi batida! Resgate suas recompensas na janela do Donate Goal.",
				"success")
		end
	end, 2000)
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("DonateGoalLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local think = GlobalEvent("DonateGoalCheck")

function think.onThink(interval)
	checkExpired()
	return true
end

think:interval(DONATE_GOAL.checkInterval)
think:register()

local startup = GlobalEvent("DonateGoalTables")

function startup.onStartup()
	createTables()
	return true
end

startup:register()

local gm = TalkAction("/goal")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local cmd, rest = param:match("^(%a+)%s*(.-)%s*$")
	local ok, message = true, nil
	if cmd == "start" then
		local target, personal, rewards = rest:match("^(%d+)%s+(%d+)%s*(.*)$")
		if target then
			rewards = rewards:gsub("%s+", ";")
		end
		ok, message = startGoal(tonumber(target), tonumber(personal), rewards)
		message = message or "Meta aberta."
	elseif cmd == "end" then
		local goal = currentGoal()
		if goal and goal.status == DONATE_GOAL.active then
			failGoal(goal)
			message = "Meta encerrada."
		else
			ok, message = false, "Não há meta aberta sem bater."
		end
	elseif cmd == "desc" then
		local goal = currentGoal()
		if isOpen(goal) then
			db.query(string.format("UPDATE `donate_goals` SET `description` = %s WHERE `id` = %d",
				db.escapeString(rest:sub(1, 255)), goal.id))
			message = rest == "" and "Descrição apagada (o client mostra a automática)." or "Descrição atualizada."
		else
			ok, message = false, "Não há meta aberta."
		end
	elseif cmd == "add" then
		local goal = currentGoal()
		local amount = tonumber(rest) or 0
		if isOpen(goal) and amount > 0 then
			db.query(string.format("UPDATE `donate_goals` SET `total` = `total` + %d WHERE `id` = %d", amount, goal.id))
			if goal.status == DONATE_GOAL.active and goal.total + amount >= goal.target then
				markReached(goal)
			end
			message = string.format("+%d na meta.", amount)
		else
			ok, message = false, "Use /goal add <n> com uma meta aberta."
		end
	else
		ok, message = false, "Use: /goal start <global> <pessoal> <id:qtd>... | /goal desc <texto> | /goal end | /goal add <n>"
	end
	player:sendToast("Donate Goal (GM)", message, ok and "info" or "warning", ok and TOAST_COLOR or nil)
	sendInfo(player)
	return false
end

gm:separator(" ")
gm:register()

local donateTalk = TalkAction("/donate")

-- /donate <qtd>, <personagem>: registra uma doação feita ao servidor (credita as coins e soma na meta aberta)
function donateTalk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local amount, name = param:match("^%s*(%d+)%s*,?%s*(.-)%s*$")
	amount = tonumber(amount)
	if not amount or amount <= 0 then
		player:sendToast("Donate Goal (GM)", "Use: /donate <qtd>, <personagem>", "warning")
		return false
	end
	local playerId, accountId, targetName = player:getGuid(), player:getAccountId(), player:getName()
	if name ~= "" then
		local target = Player(name)
		if target then
			playerId, accountId, targetName = target:getGuid(), target:getAccountId(), target:getName()
		else
			local resultId = db.storeQuery("SELECT `id`, `account_id`, `name` FROM `players` WHERE `name` = " ..
				db.escapeString(name) .. " AND `deletion` = 0")
			if not resultId then
				player:sendToast("Donate Goal (GM)", "Personagem não encontrado.", "warning")
				return false
			end
			playerId, accountId = result.getNumber(resultId, "id"), result.getNumber(resultId, "account_id")
			targetName = result.getString(resultId, "name")
			result.free(resultId)
		end
	end
	addCoins(accountId, amount)
	Game.saveAccountStorageValues()
	local counted = DonateGoal.registerDonation(playerId, accountId, targetName, amount)
	player:sendToast("Donate Goal (GM)", string.format("%d coins para %s%s.", amount, targetName,
		counted and " (contou para a meta)" or " (sem meta aberta)"), "info", TOAST_COLOR)
	sendInfo(player)
	return false
end

donateTalk:separator(" ")
donateTalk:register()
