-- Quantidade dos itens da actionbar (módulo game_actionbar do client).
-- O client só enxerga o que está equipado e nas mochilas abertas; aqui o servidor conta o inventário inteiro
-- (mochilas fechadas também) com player:getItemCount e manda o total de cada item que está nas barras.
-- Protocolo: opcode estendido ACTIONBAR.opcode com JSON.
--   client -> servidor: {"action":"watch","data":{"ids":[clientId, ...]}}  itens que estão nas barras
--   servidor -> client: {"action":"counts","items":[{"id":clientId,"count":n}, ...]}  só quando algum total muda

local ACTIONBAR = {
	opcode = 216,
	interval = 1000, -- ms entre as contagens
	maxIds = 100, -- itens observados por jogador
}

local clientToServer = nil -- [clientId] = { serverId, ... } (mais de um id do servidor pode usar o mesmo sprite)
local watched = {} -- [playerId] = { clientId, ... }
local lastSent = {} -- [playerId] = último JSON enviado

-- o client fala em clientId; ItemType só abre por id do servidor, então monta o mapa uma vez
local function buildMap()
	clientToServer = {}
	for id = 100, 65535 do
		local itemType = ItemType(id)
		if itemType:getId() ~= 0 then
			local clientId = itemType:getClientId()
			if clientId ~= 0 then
				local list = clientToServer[clientId]
				if not list then
					list = {}
					clientToServer[clientId] = list
				end
				list[#list + 1] = id
			end
		end
	end
end

local function countFor(player, clientId)
	local total = 0
	for _, serverId in ipairs(clientToServer[clientId] or {}) do
		total = total + player:getItemCount(serverId)
	end
	return total
end

local function sendCounts(player, force)
	local ids = watched[player:getId()]
	if not ids or #ids == 0 then
		return
	end
	local items = {}
	for _, clientId in ipairs(ids) do
		items[#items + 1] = { id = clientId, count = countFor(player, clientId) }
	end
	local json = Pokemon.encode({ action = "counts", items = items })
	if not force and lastSent[player:getId()] == json then
		return
	end
	lastSent[player:getId()] = json
	player:sendExtendedOpcode(ACTIONBAR.opcode, json)
end

local opcodeEvent = CreatureEvent("ActionBarCountsOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= ACTIONBAR.opcode then
		return
	end
	if not buffer:match('"action"%s*:%s*"watch"') then
		return
	end
	if not clientToServer then
		buildMap()
	end
	local ids, seen = {}, {}
	local list = buffer:match('"ids"%s*:%s*%[([^%]]*)%]') or ""
	for value in list:gmatch("%d+") do
		local clientId = tonumber(value)
		if clientId and not seen[clientId] and #ids < ACTIONBAR.maxIds then
			seen[clientId] = true
			ids[#ids + 1] = clientId
		end
	end
	watched[player:getId()] = ids
	sendCounts(player, true)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("ActionBarCountsLogin")

function loginEvent.onLogin(player)
	player:registerEvent("ActionBarCountsOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("ActionBarCountsLogout")

function logoutEvent.onLogout(player)
	watched[player:getId()] = nil
	lastSent[player:getId()] = nil
	return true
end

logoutEvent:register()

local think = GlobalEvent("ActionBarCounts")

function think.onThink(interval)
	for playerId in pairs(watched) do
		local player = Player(playerId)
		if player then
			sendCounts(player, false)
		else
			watched[playerId] = nil
			lastSent[playerId] = nil
		end
	end
	return true
end

think:interval(ACTIONBAR.interval)
think:register()

local startup = GlobalEvent("ActionBarCountsMap")

function startup.onStartup()
	buildMap()
	return true
end

startup:register()
