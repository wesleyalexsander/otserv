-- Tipos: o lado do servidor do módulo game_clans (opcode CLANS.opcode). Regras dos tipos em lib/pokemon_clans.lua e das
-- tasks diárias em lib/pokemon_clan_tasks.lua. O client manda JSON simples:
--   {action="open"}                         manda tudo ({action="info", ...})
--   {action="levelto", clan=n, level=m}     sobe o tipo n direto até o nível m (paga a soma com os pontos livres)
--   {action="accept", id=n}                 escolhe a task n (até CLAN_TASKS.maxActive por dia; ClanTasks.taskId)
--   {action="abandon", id=n}                desiste da task escolhida n (perde o progresso)
-- Toda resposta é o info inteiro; erros vão em {action="error", message}.
-- GM: /clan points <n> <tipo|todos> [nome] (soma pontos no tipo, pelo id: fire, water...) | /clan reset [nome]
--     /clan task <id 1-54> [nome] (completa a task; id = (tipo - 1) * 3 + dificuldade) | /clan newday [nome]

local lastAction = {}
local windowOpen = {} -- [playerId] = true com a janela aberta: o progresso das tasks atualiza ela

local function send(player, data)
	local json = Pokemon.encode(data)
	local CHUNK = 8000
	if #json <= CHUNK then
		player:sendExtendedOpcode(CLANS.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(CLANS.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

-- 1.5 -> "1,5"; 2.0 -> "2"
local function percent(value)
	return (string.format("%.1f", value):gsub("%.0$", ""):gsub("%.", ","))
end

-- texto da linha com o valor (o bônus de dano leva os tipos do clã)
local function lineText(clan, line, value)
	if line.kind == "moveDamage" or line.kind == "damage" then
		return string.format(line.text, percent(value), ClanTasks.typesText(clan))
	end
	return string.format(line.text, percent(value))
end

local function clanInfo()
	local out = {}
	for index, clan in ipairs(CLANS.list) do
		local types = {}
		for _, t in ipairs(clan.types) do
			local info = POKEMON_TYPES[t]
			types[#types + 1] = { id = t, name = info and info.name or t, color = info and info.color or "#ffffff" }
		end
		local lines, passives, track = {}, {}, {}
		for i, line in ipairs(clan.lines) do
			local step = line.value / Clans.lineMaxSteps(i)
			-- template: o texto com o valor ainda por preencher (%s), para o client mostrar o total do nível atual
			local template = (line.kind == "moveDamage" or line.kind == "damage") and (line.text:gsub("%%s$", ClanTasks.typesText(clan))) or line.text
			lines[i] = { name = line.name, kind = line.kind, short = line.short, step = step, template = template,
				unit = line.unit or "%",
				total = lineText(clan, line, line.value), stepText = lineText(clan, line, step) }
		end
		for i, passive in ipairs(clan.passives) do
			passives[i] = { name = passive.name, level = passive.level, text = passive.text }
		end
		-- o que cada nível da trilha dá (para o hexágono e o tooltip)
		for level = 1, CLANS.maxLevel do
			local reward = Clans.levelReward(index, level)
			if reward.kind == "passive" then
				track[level] = { kind = "passive", name = reward.def.name, text = reward.def.text,
					cost = CLANS.levelCosts[level] }
			else
				local info = lines[reward.line]
				track[level] = { kind = "line", line = reward.line, name = info.name,
					short = "+" .. percent(info.step) .. (info.unit == "%" and "% " or " ") .. info.short, text = info.stepText,
					cost = CLANS.levelCosts[level] }
			end
		end
		out[index] = { id = clan.id, name = clan.name, color = clan.color, theme = clan.theme, role = clan.role,
			icon = clan.icon, title = clan.title.name, types = types, lines = lines, passives = passives, track = track }
	end
	return out
end

local function taskInfo(task)
	local difficulty = CLAN_TASKS.difficulties[task.difficulty]
	return { id = task.id, difficulty = task.difficulty, difficultyName = difficulty.name, points = difficulty.points,
		text = ClanTasks.text(task), clan = task.clan, progress = task.progress, target = task.target, done = task.done,
		accepted = task.accepted }
end

local function sendInfo(player, message)
	-- pontos livres de cada tipo (na ordem de CLANS.list)
	local points = {}
	for clan = 1, #CLANS.list do
		points[clan] = Clans.getAvailable(player, clan)
	end
	local tasks = {}
	local active = 0
	for i, task in ipairs(ClanTasks.list(player)) do
		tasks[i] = taskInfo(task)
		if task.accepted then
			active = active + 1
		end
	end
	send(player, {
		action = "info",
		clans = clanInfo(), levels = Clans.getLevels(player), maxLevel = CLANS.maxLevel,
		points = points,
		levelCosts = CLANS.levelCosts,
		tasks = tasks, streak = ClanTasks.streak(player), streakDays = CLAN_TASKS.streakDays,
		streakBonus = CLAN_TASKS.streakBonus, maxActive = CLAN_TASKS.maxActive, active = active,
		endsIn = ClanTasks.endsIn(),
		message = message,
	})
end

local function sendError(player, message)
	send(player, { action = "error", message = message })
end

-- a janela aberta acompanha o progresso das tasks
function ClanTasks.onChange(player)
	if windowOpen[player:getId()] then
		sendInfo(player)
	end
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < CLANS.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

local opcodeEvent = CreatureEvent("ClansOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= CLANS.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		windowOpen[player:getId()] = true
		sendInfo(player)
		return
	end
	if action == "close" then
		windowOpen[player:getId()] = nil
		return
	end
	if throttled(player) then
		-- responde mesmo assim: o client trava os botões até receber algo
		sendInfo(player)
		return
	end
	local clan = tonumber(buffer:match('"clan"%s*:%s*(%d+)'))
	if action == "levelto" then
		local level, err = Clans.levelTo(player, clan, buffer:match('"level"%s*:%s*(%d+)'))
		if level then
			local def = CLANS.list[clan]
			player:getPosition():sendMagicEffect(CONST_ME_MAGIC_BLUE)
			player:sendToast(def.name, string.format("Subiu para o nível %d.", level), "success", def.color)
			sendInfo(player)
		else
			sendError(player, err)
		end
	elseif action == "accept" or action == "abandon" then
		local id = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
		local ok, err = ClanTasks[action](player, id)
		if ok then
			sendInfo(player, action == "accept" and "Task escolhida." or "Você desistiu da task.")
		else
			sendError(player, err)
		end
	end
end

opcodeEvent:register()

local killEvent = CreatureEvent("ClansKill")

-- a morte causada pelo Pokémon do jogador também chega aqui (Creature::onKilledCreature avisa o dono)
function killEvent.onKill(player, target)
	if Pokemon.isWildPokemon(target) then
		ClanTasks.addKill(player, Pokemon.creatureTypes(target))
		Clans.onKill(player, target)
	end
	return true
end

killEvent:register()

local loginEvent = CreatureEvent("ClansLogin")

function loginEvent.onLogin(player)
	player:registerEvent("ClansOpcode")
	player:registerEvent("ClansKill")
	ClanTasks.refresh(player)
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("ClansLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	windowOpen[player:getId()] = nil
	Clans.cache[player:getId()] = nil
	return true
end

logoutEvent:register()

local gm = TalkAction("/clan")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local cmd, value, name = param:match("^(%a+)%s*(%d*)%s*(.-)%s*$")
	if cmd ~= "points" and cmd ~= "reset" and cmd ~= "task" and cmd ~= "newday" then
		player:sendCancelMessage("Use: /clan points <n> <tipo|todos> [nome] | /clan reset [nome] | /clan task <id 1-54> [nome] | /clan newday [nome]")
		return false
	end
	-- /clan points: o primeiro nome depois do número é o tipo (id) ou "todos"
	local pointsTo
	if cmd == "points" then
		local which, rest = name:match("^(%S+)%s*(.-)$")
		if which == "todos" then
			pointsTo = "all"
		else
			for clan, def in ipairs(CLANS.list) do
				if def.id == which then
					pointsTo = clan
				end
			end
		end
		if not pointsTo then
			player:sendCancelMessage("Use: /clan points <n> <tipo|todos> [nome] (tipo pelo id: normal, fire, water...)")
			return false
		end
		name = rest
	end
	local target = player
	if name and name ~= "" then
		target = Player(name)
		if not target then
			player:sendCancelMessage("Personagem não encontrado ou offline.")
			return false
		end
	end
	if cmd == "points" then
		for clan = 1, #CLANS.list do
			if pointsTo == "all" or pointsTo == clan then
				Clans.addPoints(target, clan, tonumber(value) or 0)
			end
		end
	elseif cmd == "reset" then
		for clan = 1, #CLANS.list do
			target:setStorageValue(CLANS.storageLevel + clan, 0)
		end
		Clans.cache[target:getId()] = nil
		Clans.refreshSummon(target)
		for clan = 1, #CLANS.list do
			target:setStorageValue(CLANS.storagePoints + clan, 0)
		end
		for _, key in ipairs({ CLAN_TASKS.storageDay, CLAN_TASKS.storageStreak, CLAN_TASKS.storageLastFull }) do
			target:setStorageValue(key, -1)
		end
		ClanTasks.refresh(target)
	elseif cmd == "task" then
		ClanTasks.finish(target, tonumber(value) or 1)
	elseif cmd == "newday" then
		target:setStorageValue(CLAN_TASKS.storageDay, -1)
		ClanTasks.refresh(target)
	end
	local other = target:getGuid() ~= player:getGuid()
	if other then
		sendInfo(target)
	end
	player:sendToast("Tipos (GM)", "/clan " .. cmd .. (value ~= "" and (" " .. value) or "") .. " aplicado" ..
		(other and (" em " .. target:getName()) or "") .. ".", "info")
	sendInfo(player)
	return false
end

gm:separator(" ")
gm:register()
