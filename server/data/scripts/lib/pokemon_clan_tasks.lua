-- Tasks diárias dos Clãs: a única fonte dos pontos para subir os clãs (lib/pokemon_clans.lua).
-- Todo dia (meia-noite do servidor) cada um dos 18 tipos oferece uma task de cada dificuldade (CLAN_TASKS.order), sorteada
-- do pool. No módulo o jogador escolhe o clã e as tasks dele que quer fazer, até CLAN_TASKS.maxActive no dia (de
-- qualquer clã); só as escolhidas contam progresso. Desistir de uma escolhida (ainda não completa) perde o progresso e
-- libera a vaga. Uma task é identificada pelo id = (tipo - 1) * 3 + dificuldade (1..54 com os 18 tipos).
-- Completar entrega os pontos na hora, só para o tipo da task. Completar maxActive tasks em streakDays dias seguidos dá
-- streakBonus pontos (para o tipo da task que fechou a sequência);
-- um dia sem completar todas zera a sequência. Dia que passou não acumula.
-- Progresso (ClanTasks.add*): mortes de selvagens (onKill em creaturescripts/clans.lua), capturas
-- (lib/pokemon.lua) e boss de instância (lib/instances.lua).
--   kind "kill":     derrotar selvagens com algum tipo do clã
--   kind "killWith": derrotar selvagens (qualquer tipo) com um Pokémon do jogador que tenha algum tipo do clã
--   kind "capture":  capturar Pokémon com algum tipo do clã
--   kind "boss":     derrotar o boss de uma dungeon ou raid com um Pokémon do jogador que tenha algum tipo do clã fora

CLAN_TASKS = {
	maxActive = 3,
	order = { "easy", "medium", "hard" },
	difficulties = {
		easy = { name = "Fácil", points = 1 },
		medium = { name = "Média", points = 2 },
		hard = { name = "Difícil", points = 3 },
	},
	-- scale = true: a meta sobe com o nível do treinador (levelStep níveis = +levelMult, até maxMult)
	pool = {
		easy = {
			{ kind = "kill", target = 120, scale = true, text = "Derrote %d Pokémon selvagens de %s." },
		},
		medium = {
			{ kind = "capture", target = 4, text = "Capture %d Pokémon de %s." },
			{ kind = "killWith", target = 250, scale = true, text = "Derrote %d selvagens com um Pokémon de %s." },
		},
		hard = {
			{ kind = "kill", target = 500, scale = true, text = "Derrote %d Pokémon selvagens de %s." },
			{ kind = "boss", target = 1, text = "Vença %d boss de dungeon ou raid com um Pokémon de %s." },
		},
	},
	-- tipo próprio (clã com custom = true): as variantes não nascem no mapa, então só valem tasks com o próprio
	-- Pokémon (derrotar selvagens usando um Pokémon do tipo, e boss)
	customPool = {
		easy = {
			{ kind = "killWith", target = 100, scale = true, text = "Derrote %d selvagens com um Pokémon de %s." },
		},
		medium = {
			{ kind = "killWith", target = 250, scale = true, text = "Derrote %d selvagens com um Pokémon de %s." },
		},
		hard = {
			{ kind = "killWith", target = 500, scale = true, text = "Derrote %d selvagens com um Pokémon de %s." },
			{ kind = "boss", target = 1, text = "Vença %d boss de dungeon ou raid com um Pokémon de %s." },
		},
	},
	levelStep = 50,
	levelMult = 0.25,
	maxMult = 2,
	streakDays = 7,
	streakBonus = 5,

	storageDay = 47857, -- dia (ClanTasks.dayNumber) em que as tasks foram sorteadas
	storageStreak = 47858, -- dias seguidos com todas as escolhidas completas
	storageLastFull = 47859, -- último dia com todas as escolhidas completas
	storageAccepted = 47860, -- + vaga (1..maxActive): id da task escolhida na vaga (0 = livre)
	storageTask = 48200, -- + id (1..300, 3 por tipo): meta * 100 + índice no pool
	storageProgress = 48500, -- + id (1..300)
}

ClanTasks = ClanTasks or {}

local function getStorage(player, key)
	return math.max(0, player:getStorageValue(key))
end

-- número do dia local (muda à meia-noite do servidor)
function ClanTasks.dayNumber(time)
	local t = os.date("*t", time or os.time())
	return math.floor(os.time({ year = t.year, month = t.month, day = t.day, hour = 12 }) / 86400)
end

function ClanTasks.endsIn()
	local now = os.date("*t")
	return os.time({ year = now.year, month = now.month, day = now.day + 1, hour = 0, min = 0, sec = 0 }) - os.time()
end

-- "Fogo", "Água ou Gelo", "Lutador, Normal ou Fada"
function ClanTasks.typesText(clan)
	local names = {}
	for _, t in ipairs(clan.types) do
		names[#names + 1] = POKEMON_TYPES[t] and POKEMON_TYPES[t].name or t
	end
	if #names <= 1 then
		return names[1] or ""
	end
	return table.concat(names, ", ", 1, #names - 1) .. " ou " .. names[#names]
end

local function scaledTarget(player, def)
	if not def.scale then
		return def.target
	end
	local mult = math.min(CLAN_TASKS.maxMult, 1 + math.floor(player:getLevel() / CLAN_TASKS.levelStep) * CLAN_TASKS.levelMult)
	return math.floor(def.target * mult / 10 + 0.5) * 10
end

local DIFFICULTIES = #CLAN_TASKS.order

-- pool de tasks do tipo: o normal, ou customPool para tipo próprio
function ClanTasks.poolOf(clan)
	local def = CLANS.list[clan]
	return def and def.custom and CLAN_TASKS.customPool or CLAN_TASKS.pool
end

function ClanTasks.taskId(clan, difficultyIndex)
	return (clan - 1) * DIFFICULTIES + difficultyIndex
end

-- vaga (1..maxActive) em que a task está escolhida, ou nil
local function acceptedSlot(player, id)
	for slot = 1, CLAN_TASKS.maxActive do
		if getStorage(player, CLAN_TASKS.storageAccepted + slot) == id then
			return slot
		end
	end
	return nil
end

local function isAccepted(player, id)
	return acceptedSlot(player, id) ~= nil
end

local function setAccepted(player, id, value)
	local slot = acceptedSlot(player, id)
	if value and not slot then
		for free = 1, CLAN_TASKS.maxActive do
			if getStorage(player, CLAN_TASKS.storageAccepted + free) == 0 then
				player:setStorageValue(CLAN_TASKS.storageAccepted + free, id)
				return
			end
		end
	elseif not value and slot then
		player:setStorageValue(CLAN_TASKS.storageAccepted + slot, 0)
	end
end

-- task do dia: { id, clan, difficulty, def, target, progress, done, accepted }
function ClanTasks.get(player, id)
	local clan = math.floor((id - 1) / DIFFICULTIES) + 1
	local difficulty = CLAN_TASKS.order[(id - 1) % DIFFICULTIES + 1]
	local code = getStorage(player, CLAN_TASKS.storageTask + id)
	local def = ClanTasks.poolOf(clan)[difficulty][code % 100]
	if not def then
		return nil
	end
	local target = math.floor(code / 100)
	local progress = math.min(target, getStorage(player, CLAN_TASKS.storageProgress + id))
	return { id = id, clan = clan, difficulty = difficulty, def = def, target = target, progress = progress,
		done = progress >= target, accepted = isAccepted(player, id) }
end

-- dia novo: sorteia a task de cada clã e zera a sequência se ontem não teve todas as escolhidas completas
function ClanTasks.refresh(player)
	local today = ClanTasks.dayNumber()
	if getStorage(player, CLAN_TASKS.storageDay) == today then
		return
	end
	player:setStorageValue(CLAN_TASKS.storageDay, today)
	for slot = 1, CLAN_TASKS.maxActive do
		player:setStorageValue(CLAN_TASKS.storageAccepted + slot, 0)
	end
	for clan = 1, #CLANS.list do
		for index, difficulty in ipairs(CLAN_TASKS.order) do
			local id = ClanTasks.taskId(clan, index)
			local pool = ClanTasks.poolOf(clan)[difficulty]
			local poolIndex = math.random(#pool)
			player:setStorageValue(CLAN_TASKS.storageTask + id, scaledTarget(player, pool[poolIndex]) * 100 + poolIndex)
			player:setStorageValue(CLAN_TASKS.storageProgress + id, 0)
		end
	end
	if getStorage(player, CLAN_TASKS.storageLastFull) < today - 1 then
		player:setStorageValue(CLAN_TASKS.storageStreak, 0)
	end
end

function ClanTasks.list(player)
	ClanTasks.refresh(player)
	local out = {}
	for id = 1, #CLANS.list * DIFFICULTIES do
		out[id] = ClanTasks.get(player, id)
	end
	return out
end

-- quantas tasks o jogador escolheu hoje (completas ou não)
function ClanTasks.activeCount(player)
	local count = 0
	for _, task in ipairs(ClanTasks.list(player)) do
		if task.accepted then
			count = count + 1
		end
	end
	return count
end

function ClanTasks.text(task)
	return string.format(task.def.text, task.target, ClanTasks.typesText(CLANS.list[task.clan]))
end

function ClanTasks.streak(player)
	return getStorage(player, CLAN_TASKS.storageStreak)
end

local function completed(player, task)
	local points = CLAN_TASKS.difficulties[task.difficulty].points
	-- os pontos vão só para o tipo da task
	Clans.addPoints(player, task.clan, points)
	local clan = CLANS.list[task.clan]
	player:sendToast("Task completa!", string.format("%s  ·  +%d ponto%s de %s", ClanTasks.text(task), points,
		points == 1 and "" or "s", clan.name), "success", clan.color)
	-- todas as vagas do dia completas: conta a sequência
	local done = 0
	for _, other in ipairs(ClanTasks.list(player)) do
		if other.accepted and other.done then
			done = done + 1
		end
	end
	if done < CLAN_TASKS.maxActive then
		return
	end
	local streak = ClanTasks.streak(player) + 1
	player:setStorageValue(CLAN_TASKS.storageStreak, streak)
	player:setStorageValue(CLAN_TASKS.storageLastFull, ClanTasks.dayNumber())
	-- bônus da sequência: para o tipo da task que fechou o dia
	if streak % CLAN_TASKS.streakDays == 0 then
		Clans.addPoints(player, task.clan, CLAN_TASKS.streakBonus)
		player:sendToast("Sequência de " .. streak .. " dias!", string.format("+%d pontos bônus de %s.",
			CLAN_TASKS.streakBonus, clan.name), "success", clan.color)
	end
end

local function hasClanType(types, clan)
	for _, t in ipairs(types or {}) do
		if Clans.clanOfType[t] == clan then
			return true
		end
	end
	return false
end

-- soma progresso nas tasks escolhidas do tipo; match(task) diz se a task conta
local function progress(player, kind, amount, match)
	if not player or not player:isPlayer() then
		return
	end
	local changed = false
	for _, task in ipairs(ClanTasks.list(player)) do
		if task.accepted and not task.done and task.def.kind == kind and match(task) then
			local after = math.min(task.target, task.progress + amount)
			player:setStorageValue(CLAN_TASKS.storageProgress + task.id, after)
			changed = true
			if after >= task.target then
				task.progress, task.done = after, true
				completed(player, task)
			end
		end
	end
	if changed and ClanTasks.onChange then
		ClanTasks.onChange(player)
	end
end

local function activeTypes(player)
	local entry = Pokemon.getEntry(player)
	local species = entry and Pokemon.getSpecies(entry.data.species)
	return species and species.types or nil
end

-- selvagem derrotado (types = tipos dele)
function ClanTasks.addKill(player, types)
	local mine = activeTypes(player)
	progress(player, "kill", 1, function(task) return hasClanType(types, task.clan) end)
	progress(player, "killWith", 1, function(task) return hasClanType(mine, task.clan) end)
end

function ClanTasks.addCapture(player, types)
	progress(player, "capture", 1, function(task) return hasClanType(types, task.clan) end)
end

function ClanTasks.addBoss(player)
	local mine = activeTypes(player)
	progress(player, "boss", 1, function(task) return hasClanType(mine, task.clan) end)
end

-- escolhe a task id (até maxActive por dia, de qualquer clã). Devolve true ou nil e o motivo
function ClanTasks.accept(player, id)
	local task = id and ClanTasks.list(player)[id]
	if not task then
		return nil, "Task inválida."
	end
	if task.accepted then
		return nil, "Você já escolheu essa task."
	end
	if ClanTasks.activeCount(player) >= CLAN_TASKS.maxActive then
		return nil, string.format("Você já escolheu as %d tasks de hoje.", CLAN_TASKS.maxActive)
	end
	setAccepted(player, id, true)
	return true
end

-- desiste da task escolhida (não completa): perde o progresso e libera a vaga
function ClanTasks.abandon(player, id)
	local task = id and ClanTasks.list(player)[id]
	if not task or not task.accepted then
		return nil, "Essa task não está escolhida."
	end
	if task.done then
		return nil, "Essa task já foi completada."
	end
	setAccepted(player, id, false)
	player:setStorageValue(CLAN_TASKS.storageProgress + id, 0)
	return true
end

-- completa a task id na hora (GM /clan task): escolhe antes se ainda não foi
function ClanTasks.finish(player, id)
	local task = id and ClanTasks.list(player)[id]
	if not task or task.done then
		return
	end
	setAccepted(player, id, true)
	task.accepted = true
	player:setStorageValue(CLAN_TASKS.storageProgress + id, task.target)
	task.progress, task.done = task.target, true
	completed(player, task)
end
