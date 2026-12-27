-- Spectate: transmissões ao vivo entre jogadores (back-end). Módulo independente: copie esta pasta, src/spectate
-- (C++) e os ganchos do src/spectate/README.md para outro servidor; o front-end atual é o modules/game_tv do client.
--   * quem transmite abre um canal com título e senha opcional (sem senha qualquer jogador assiste; com senha só quem
--     digitar a mesma)
--   * quem assiste vira um fantasma no sqm de quem transmite; o C++ (player:setSpectating) leva o fantasma junto a cada
--     passo/teleporte e bloqueia andar, usar itens, atacar, falar no mapa e levar dano
--   * ao sair (botão, fim da transmissão ou logout) o jogador volta para onde estava; se o servidor cair com alguém
--     assistindo, as storages config.storage devolvem o jogador no próximo login
-- Canais só na memória. Nada aqui depende do projeto: a config e os ganchos vêm das globais SPECTATE_CONFIG e
-- SPECTATE_HOOKS (opcionais, ex.: data/scripts/lib/spectate_config.lua), que são lidas na hora em que este arquivo carrega.
--
-- Protocolo (extended opcode config.opcode, JSON):
--   client -> servidor: {action="list"} | {action="start", title, password} | {action="stop"}
--                       | {action="watch", id, password} | {action="leave"}
--   servidor -> client: {action="list", channels={{id, title, name, level, viewers, locked, started, outfit}...},
--                         live, watching, open, now} | {action="setup", live, title, locked, viewers, started, now,
--                         titleMax, passwordMax} | {action="live", title, locked, viewers, started, now}
--                       | {action="liveEnd"} | {action="watching", id, title, name, viewers, started, now}
--                       | {action="stopped"} | {action="viewers", count} | {action="badPassword", id}
--
-- Ganchos (SPECTATE_HOOKS, todos opcionais):
--   notify(player, text, kind)   aviso ao jogador (kind = info|success|warning|error); padrão: mensagem de status
--   canBroadcast(player)         devolve false, "motivo" para impedir a transmissão
--   canWatch(player, owner)      devolve false, "motivo" para impedir de assistir
--   beforeWatch(player)          antes de virar fantasma (ex.: recolher o summon)
--   afterLeave(player)           depois de voltar para onde estava
--
-- GM: config.gmSpecCommand nome assiste qualquer jogador sem câmera nem canal (quem é assistido não fica sabendo e não
-- aparece na contagem); sem nome para de assistir. config.gmCommand lista/encerra canais.

local defaults = {
	opcode = 232,
	broadcastItems = {}, -- itens que abrem a janela de transmitir
	screenItems = {}, -- itens que abrem a lista de canais
	screens = {}, -- posições onde um screenItems[1] é criado ao ligar o servidor
	titleMin = 3,
	titleMax = 32,
	passwordMax = 16,
	maxViewers = 50,
	listLimit = 100,
	cooldown = 400, -- ms entre ações do mesmo jogador
	cleanupInterval = 2000,
	storage = { x = 47520, y = 47521, z = 47522 }, -- onde o espectador estava antes de assistir
	gmCommand = "/spectate",
	gmSpecCommand = "/spec", -- GM assiste qualquer jogador sem canal: /spec nome (sem nome para parar)
}

local config = {}
for k, v in pairs(defaults) do
	config[k] = v
end
for k, v in pairs(SPECTATE_CONFIG or {}) do
	config[k] = v
end

Spectate = { config = config }

local channels = {} -- [id de quem transmite] = {id, name, title, password, started, viewers = {[id] = true}, count}
local watching = {} -- [id de quem assiste] = id de quem transmite
local private = {} -- [id de quem assiste] = true quando é o /spec do GM (sem canal, não conta como espectador)
local lastAction = {}
local cleanup -- definida mais abaixo (usa leave e stopBroadcast)

-- ---------- ganchos ----------

local defaultHooks = {
	notify = function(player, text)
		player:sendTextMessage(MESSAGE_STATUS_SMALL, text)
	end,
	canBroadcast = function()
		return true
	end,
	canWatch = function(player)
		if player:getCondition(CONDITION_INFIGHT, CONDITIONID_DEFAULT) then
			return false, "Você não pode assistir em combate."
		end
		return true
	end,
	beforeWatch = function()
	end,
	afterLeave = function()
	end,
}

local function hook(name, ...)
	local fn = (SPECTATE_HOOKS or {})[name] or defaultHooks[name]
	return fn(...)
end

local function notify(player, text, kind)
	hook("notify", player, text, kind or "info")
end

-- ---------- JSON ----------

local function encode(value)
	local t = type(value)
	if t == "table" then
		local parts = {}
		if #value > 0 or next(value) == nil then
			for _, v in ipairs(value) do
				parts[#parts + 1] = encode(v)
			end
			return "[" .. table.concat(parts, ",") .. "]"
		end
		for k, v in pairs(value) do
			parts[#parts + 1] = encode(tostring(k)) .. ":" .. encode(v)
		end
		return "{" .. table.concat(parts, ",") .. "}"
	elseif t == "string" then
		-- só os controles ASCII: escapar bytes acima de 127 quebraria o UTF-8
		return '"' .. value:gsub('[%z\1-\31"\\]', function(c)
			return string.format("\\u%04x", c:byte())
		end) .. '"'
	elseif t == "number" then
		if value ~= value or value == math.huge or value == -math.huge then
			return "0"
		end
		if value == math.floor(value) then
			return string.format("%d", value)
		end
		return string.format("%.4f", value)
	elseif t == "boolean" then
		return tostring(value)
	end
	return "null"
end

-- texto de um campo string do JSON do client
local function jsonString(buffer, key)
	local start = buffer:find('"' .. key .. '"%s*:%s*"')
	if not start then
		return nil
	end
	local i = buffer:find('"', buffer:find(":", start + #key + 2) + 1) + 1
	local out = {}
	while i <= #buffer do
		local c = buffer:sub(i, i)
		if c == '"' then
			return table.concat(out)
		elseif c == "\\" then
			local e = buffer:sub(i + 1, i + 1)
			if e == "u" then
				local code = tonumber(buffer:sub(i + 2, i + 5), 16) or 32
				if code < 0x80 then
					out[#out + 1] = string.char(code)
				elseif code < 0x800 then
					out[#out + 1] = string.char(0xC0 + math.floor(code / 0x40), 0x80 + code % 0x40)
				else
					out[#out + 1] = string.char(0xE0 + math.floor(code / 0x1000), 0x80 + math.floor(code / 0x40) % 0x40,
						0x80 + code % 0x40)
				end
				i = i + 6
			else
				local map = { n = "\n", r = "\r", t = "\t", b = "\b", f = "\f" }
				out[#out + 1] = map[e] or e
				i = i + 2
			end
		else
			out[#out + 1] = c
			i = i + 1
		end
	end
	return nil
end

local function send(player, data)
	player:sendExtendedOpcode(config.opcode, encode(data))
end

local function throttled(player)
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < config.cooldown then
		return true
	end
	lastAction[player:getId()] = now
	return false
end

-- sem controles nem espaços sobrando, cortado em max caracteres (UTF-8)
local function clean(text, max)
	text = (text or ""):gsub("[%z\1-\31\127]", " "):gsub("%s+", " "):gsub("^ ", ""):gsub(" $", "")
	local count, cut = 0, #text
	for pos in text:gmatch("()[^\128-\191]") do
		count = count + 1
		if count > max then
			cut = pos - 1
			break
		end
	end
	return (text:sub(1, cut):gsub(" $", ""))
end

local function length(text)
	local _, count = text:gsub("[^\128-\191]", "")
	return count
end

-- ---------- canais ----------

local function outfitOf(player)
	local o = player:getOutfit()
	return { type = o.lookType, head = o.lookHead, body = o.lookBody, legs = o.lookLegs, feet = o.lookFeet,
		addons = o.lookAddons }
end

local function channelInfo(channel)
	local owner = Player(channel.id)
	return {
		id = channel.id,
		title = channel.title,
		name = channel.name,
		level = owner and owner:getLevel() or 0,
		viewers = channel.count,
		locked = channel.password ~= "",
		started = channel.started,
		outfit = owner and outfitOf(owner) or {},
	}
end

local function sendList(player, open)
	cleanup()
	local list = {}
	for _, channel in pairs(channels) do
		list[#list + 1] = channel
	end
	table.sort(list, function(a, b)
		if a.count ~= b.count then
			return a.count > b.count
		end
		return a.started < b.started
	end)
	local out = {}
	for i = 1, math.min(#list, config.listLimit) do
		out[i] = channelInfo(list[i])
	end
	send(player, {
		action = "list",
		channels = out,
		live = channels[player:getId()] ~= nil,
		watching = watching[player:getId()] or 0,
		open = open or false,
		now = os.time(),
	})
end

local function sendSetup(player)
	local channel = channels[player:getId()]
	send(player, {
		action = "setup",
		live = channel ~= nil,
		title = channel and channel.title or "",
		locked = channel and channel.password ~= "" or false,
		viewers = channel and channel.count or 0,
		started = channel and channel.started or 0,
		now = os.time(),
		titleMax = config.titleMax,
		passwordMax = config.passwordMax,
	})
end

-- avisa quem transmite e quem assiste quantos espectadores há
local function sendViewers(channel)
	local owner = Player(channel.id)
	if owner then
		send(owner, { action = "viewers", count = channel.count })
	end
	for id in pairs(channel.viewers) do
		local viewer = Player(id)
		if viewer then
			send(viewer, { action = "viewers", count = channel.count })
		end
	end
end

local function removeViewer(channel, id)
	if channel and channel.viewers[id] then
		channel.viewers[id] = nil
		channel.count = channel.count - 1
		sendViewers(channel)
	end
end

local function savedPosition(player)
	local x = player:getStorageValue(config.storage.x)
	if x <= 0 then
		return nil
	end
	return Position(x, player:getStorageValue(config.storage.y), player:getStorageValue(config.storage.z))
end

local function clearSavedPosition(player)
	player:setStorageValue(config.storage.x, -1)
	player:setStorageValue(config.storage.y, -1)
	player:setStorageValue(config.storage.z, -1)
end

-- volta para onde estava (ou o mais perto disso; em último caso o templo)
local function returnHome(player)
	local pos = savedPosition(player)
	clearSavedPosition(player)
	if pos and player:teleportTo(pos) then
		return
	end
	if pos then
		for dx = -1, 1 do
			for dy = -1, 1 do
				if player:teleportTo(Position(pos.x + dx, pos.y + dy, pos.z)) then
					return
				end
			end
		end
	end
	player:teleportTo(player:getTown():getTemplePosition())
end

local function leave(player, reason)
	local id = player:getId()
	local ownerId = watching[id]
	if not ownerId then
		return false
	end
	watching[id] = nil
	private[id] = nil
	-- volta para casa ainda ligado (invisível para todos) e só então solta o vínculo
	returnHome(player)
	player:setSpectating(nil)
	player:setGhostMode(false)
	player:setMovementBlocked(false)
	send(player, { action = "stopped" })
	if reason then
		notify(player, reason, "info")
	end
	removeViewer(channels[ownerId], id)
	hook("afterLeave", player)
	return true
end

-- encerra o canal do jogador com esse id (o jogador pode já ter saído: logout forçado não chama o onLogout)
local function stopBroadcast(ownerId, reason)
	local channel = channels[ownerId]
	if not channel then
		return false
	end
	channels[ownerId] = nil
	for id in pairs(channel.viewers) do
		local viewer = Player(id)
		if viewer then
			leave(viewer, reason)
		else
			watching[id] = nil
		end
	end
	local owner = Player(ownerId)
	if owner then
		send(owner, { action = "liveEnd" })
	end
	return true
end

-- canais e espectadores de quem saiu sem passar pelo onLogout (client fechado, kick, relogin)
cleanup = function()
	for ownerId, channel in pairs(channels) do
		if not Player(ownerId) then
			stopBroadcast(ownerId, string.format("%s saiu do jogo; a transmissão terminou.", channel.name))
		end
	end
	for id, ownerId in pairs(watching) do
		local viewer = Player(id)
		if not viewer then
			watching[id] = nil
			private[id] = nil
			removeViewer(channels[ownerId], id)
		elseif not Player(ownerId) then
			-- /spec do GM em alguém que saiu (os espectadores de canal saem pelo stopBroadcast)
			leave(viewer, "O jogador saiu do jogo.")
		end
	end
end

local function startBroadcast(player, title, password)
	if watching[player:getId()] then
		notify(player, "Saia da transmissão que você assiste antes de transmitir.", "warning")
		return
	end
	if channels[player:getId()] then
		notify(player, "Você já está transmitindo.", "warning")
		return
	end
	local ok, reason = hook("canBroadcast", player)
	if not ok then
		notify(player, reason or "Você não pode transmitir agora.", "warning")
		return
	end
	title = clean(title, config.titleMax)
	password = clean(password, config.passwordMax)
	if length(title) < config.titleMin then
		notify(player, string.format("O título precisa ter pelo menos %d letras.", config.titleMin), "warning")
		return
	end
	local channel = {
		id = player:getId(),
		name = player:getName(),
		title = title,
		password = password,
		started = os.time(),
		viewers = {},
		count = 0,
	}
	channels[channel.id] = channel
	send(player, { action = "live", title = title, locked = password ~= "", viewers = 0, started = channel.started,
		now = os.time() })
	notify(player, password ~= "" and "Você está ao vivo (canal com senha)." or "Você está ao vivo.", "success")
end

-- vira fantasma guardando onde estava (só na primeira vez; trocar de quem assiste não passa por aqui)
local function becomeGhost(player)
	hook("beforeWatch", player)
	local pos = player:getPosition()
	player:setStorageValue(config.storage.x, pos.x)
	player:setStorageValue(config.storage.y, pos.y)
	player:setStorageValue(config.storage.z, pos.z)
	player:setTarget(nil)
	player:setFollowCreature(nil)
	player:setGhostMode(true, false)
	player:setMovementBlocked(true)
end

local function watch(player, ownerId, password)
	local id = player:getId()
	local channel = ownerId and channels[ownerId]
	local owner = channel and Player(ownerId)
	if not owner then
		notify(player, "Esse canal saiu do ar.", "warning")
		return
	end
	if ownerId == id then
		notify(player, "Esse é o seu próprio canal.", "warning")
		return
	end
	if channels[id] then
		notify(player, "Encerre a sua transmissão antes de assistir.", "warning")
		return
	end
	if watching[id] == ownerId then
		return
	end
	if channel.password ~= "" and clean(password, config.passwordMax) ~= channel.password then
		send(player, { action = "badPassword", id = ownerId })
		notify(player, "Senha incorreta.", "error")
		return
	end
	if channel.count >= config.maxViewers then
		notify(player, "Esse canal está lotado.", "warning")
		return
	end

	if watching[id] then
		-- troca de canal: continua fantasma e só muda quem acompanha
		removeViewer(channels[watching[id]], id)
	else
		local ok, reason = hook("canWatch", player, owner)
		if not ok then
			notify(player, reason or "Você não pode assistir agora.", "warning")
			return
		end
		becomeGhost(player)
	end
	private[id] = nil
	watching[id] = ownerId
	player:setSpectating(owner)
	channel.viewers[id] = true
	channel.count = channel.count + 1
	send(player, { action = "watching", id = ownerId, title = channel.title, name = channel.name,
		viewers = channel.count, started = channel.started, now = os.time() })
	sendViewers(channel)
end

-- GM assistindo qualquer jogador sem canal: quem é assistido não fica sabendo e não conta como espectador
local function spec(player, target)
	local id = player:getId()
	local targetId = target:getId()
	if targetId == id then
		notify(player, "Você não pode assistir a si mesmo.", "warning")
		return
	end
	if channels[id] then
		notify(player, "Encerre a sua transmissão antes de assistir.", "warning")
		return
	end
	if watching[id] == targetId then
		return
	end
	if watching[id] then
		removeViewer(channels[watching[id]], id)
	else
		becomeGhost(player)
	end
	watching[id] = targetId
	private[id] = true
	player:setSpectating(target)
	send(player, { action = "watching", id = targetId, title = target:getName(), name = target:getName(),
		level = target:getLevel(), viewers = 0, started = os.time(), now = os.time(), private = true })
end

-- ---------- API para outros scripts ----------

function Spectate.isWatching(player)
	return watching[player:getId()] ~= nil
end

function Spectate.isLive(player)
	return channels[player:getId()] ~= nil
end

Spectate.openList = sendList
Spectate.openSetup = sendSetup
Spectate.leave = leave
Spectate.spec = spec
Spectate.stopBroadcast = function(player, reason)
	return stopBroadcast(player:getId(), reason)
end

-- ---------- eventos ----------

local opcodeEvent = CreatureEvent("SpectateOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= config.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action ~= "list" and throttled(player) then
		return
	end
	if action == "list" then
		sendList(player, false)
	elseif action == "start" then
		startBroadcast(player, jsonString(buffer, "title"), jsonString(buffer, "password"))
	elseif action == "stop" then
		if stopBroadcast(player:getId(), "A transmissão terminou.") then
			notify(player, "Transmissão encerrada.", "info")
		end
	elseif action == "watch" then
		watch(player, tonumber(buffer:match('"id"%s*:%s*(%d+)')), jsonString(buffer, "password"))
	elseif action == "leave" then
		leave(player)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("SpectateLogin")

function loginEvent.onLogin(player)
	player:registerEvent("SpectateOpcode")
	-- o mesmo personagem voltou depois de um logout forçado: o canal e a transmissão antigos não valem mais
	local id = player:getId()
	if channels[id] then
		stopBroadcast(id, string.format("%s saiu do jogo; a transmissão terminou.", player:getName()))
	end
	local ownerId = watching[id]
	if ownerId then
		watching[id] = nil
		private[id] = nil
		removeViewer(channels[ownerId], id)
	end
	-- caiu assistindo (servidor fechou): volta para onde estava
	if savedPosition(player) then
		returnHome(player)
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("SpectateLogout")

function logoutEvent.onLogout(player)
	stopBroadcast(player:getId(), string.format("%s saiu do jogo; a transmissão terminou.", player:getName()))
	leave(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

local think = GlobalEvent("SpectateCleanup")

function think.onThink(interval)
	cleanup()
	return true
end

think:interval(config.cleanupInterval)
think:register()

if #config.broadcastItems > 0 then
	local broadcastItem = Action()

	function broadcastItem.onUse(player, item, fromPosition, target, toPosition, isHotkey)
		if watching[player:getId()] then
			notify(player, "Saia da transmissão que você assiste antes de transmitir.", "warning")
			return true
		end
		sendSetup(player)
		return true
	end

	broadcastItem:id(unpack(config.broadcastItems))
	broadcastItem:register()
end

if #config.screenItems > 0 then
	local screenItem = Action()

	function screenItem.onUse(player, item, fromPosition, target, toPosition, isHotkey)
		sendList(player, true)
		return true
	end

	screenItem:id(unpack(config.screenItems))
	screenItem:register()

	local startup = GlobalEvent("SpectateScreens")

	function startup.onStartup()
		for _, p in ipairs(config.screens) do
			local pos = Position(p.x, p.y, p.z)
			local tile = Tile(pos)
			if tile and not tile:getItemById(config.screenItems[1]) then
				Game.createItem(config.screenItems[1], 1, pos)
			end
		end
		return true
	end

	startup:register()
end

-- GM: /spectate (lista os canais) | /spectate fechar, nome (encerra o canal de alguém)
local gm = TalkAction(config.gmCommand)

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local action, name = param:match("^%s*(%a*)%s*,?%s*(.-)%s*$")
	if (action or ""):lower() == "fechar" then
		local target = Player(name)
		if target and stopBroadcast(target:getId(), "A transmissão foi encerrada por um GM.") then
			notify(player, string.format("Canal de %s encerrado.", target:getName()), "info")
		else
			notify(player, "Esse jogador não está transmitindo.", "warning")
		end
		return false
	end
	local parts = {}
	for _, channel in pairs(channels) do
		parts[#parts + 1] = string.format("%s: \"%s\" (%d)%s", channel.name, channel.title, channel.count,
			channel.password ~= "" and " [senha]" or "")
	end
	notify(player, #parts > 0 and table.concat(parts, "\n") or
		string.format("Nenhum canal no ar. Use %s fechar, nome.", config.gmCommand), "info")
	return false
end

gm:separator(" ")
gm:register()

-- GM: /spec nome (assiste o jogador sem canal) | /spec (para de assistir)
local gmSpec = TalkAction(config.gmSpecCommand)

function gmSpec.onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end
	local name = param:gsub("^%s+", ""):gsub("%s+$", "")
	if name == "" then
		if not leave(player) then
			notify(player, string.format("Use %s nome para assistir um jogador.", config.gmSpecCommand), "info")
		end
		return false
	end
	local target = Player(name)
	if not target then
		notify(player, string.format("O jogador %s não está online.", name), "warning")
		return false
	end
	spec(player, target)
	return false
end

gmSpec:separator(" ")
gmSpec:register()
