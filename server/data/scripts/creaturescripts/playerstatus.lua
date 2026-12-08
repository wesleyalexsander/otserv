-- Tempo das condições do jogador para os ícones de status em cima da barra de ações (client: game_actionbar).
-- Os ícones em si vêm dos estados do jogador que o client já recebe (PlayerStates); aqui vai só quanto falta de cada um,
-- com condition:getRemainingTime() (C++: a de dano conta pelos danos que faltam). Opcode PLAYER_STATUS_OPCODE:
--   servidor -> client: {"list":[{"id":"poison","ms":7400},...]} (ms -1 = sem fim), só quando muda
local PLAYER_STATUS_OPCODE = 223
local INTERVAL = 500

-- id do client (o mesmo nome do PlayerStates em minúsculo) -> condição do servidor
local CONDITIONS = {
	{ id = "poison", type = CONDITION_POISON },
	{ id = "burn", type = CONDITION_FIRE },
	{ id = "energy", type = CONDITION_ENERGY },
	{ id = "drunk", type = CONDITION_DRUNK },
	{ id = "manashield", type = CONDITION_MANASHIELD },
	{ id = "paralyze", type = CONDITION_PARALYZE },
	{ id = "haste", type = CONDITION_HASTE },
	{ id = "drowning", type = CONDITION_DROWN },
	{ id = "freezing", type = CONDITION_FREEZING },
	{ id = "dazzled", type = CONDITION_DAZZLED },
	{ id = "cursed", type = CONDITION_CURSED },
	{ id = "bleeding", type = CONDITION_BLEEDING },
}

local sent = {} -- [playerId] = { [id] = fim em ms (-1 sem fim) }

local function sync(player)
	local now = os.mtime()
	local before = sent[player:getId()] or {}
	local current, parts, changed = {}, {}, false
	for _, info in ipairs(CONDITIONS) do
		local condition = player:getCondition(info.type)
		if condition then
			local ms = condition:getRemainingTime()
			if ms ~= 0 then
				local finish = ms < 0 and -1 or now + ms
				current[info.id] = finish
				parts[#parts + 1] = string.format('{"id":"%s","ms":%d}', info.id, ms)
				local old = before[info.id]
				if not old or (finish < 0) ~= (old < 0) or (finish > 0 and math.abs(finish - old) > 1500) then
					changed = true
				end
			end
		end
	end
	for id in pairs(before) do
		if not current[id] then
			changed = true
		end
	end
	if changed then
		sent[player:getId()] = current
		player:sendExtendedOpcode(PLAYER_STATUS_OPCODE, '{"list":[' .. table.concat(parts, ",") .. ']}')
	end
end

local think = GlobalEvent("PlayerStatusThink")

function think.onThink(interval)
	for _, player in ipairs(Game.getPlayers()) do
		sync(player)
	end
	return true
end

think:interval(INTERVAL)
think:register()

local logout = CreatureEvent("PlayerStatusLogout")

function logout.onLogout(player)
	sent[player:getId()] = nil
	return true
end

logout:register()

local login = CreatureEvent("PlayerStatusLogin")

function login.onLogin(player)
	sent[player:getId()] = nil
	player:registerEvent("PlayerStatusLogout")
	return true
end

login:register()
