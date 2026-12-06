-- Party pelo módulo game_party do client (OTCv8). Substitui a party nativa do TFS.
-- A party fica salva no banco (tabelas `parties` e `party_members`, criadas no startup): quem desloga continua
-- nela (aparece offline), o líder continua líder mesmo offline e a party não se desfaz com 1 jogador só. Ela só
-- acaba quando o líder desfaz ou quando o último membro sai.
-- Com a XP dividida ligada, a experiência de monstro é dividida entre os membros online perto de quem ganhou
-- (PARTY.shareRange sqm, até 1 andar de diferença), com bônus por membro a mais.
-- Protocolo: opcode estendido PARTY.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"create"} | {"action":"invite","data":{"name":"Fulano"}}
--                       {"action":"accept","data":{"id":n}} | {"action":"decline","data":{"id":n}}
--                       {"action":"kick","data":{"id":guid}} | {"action":"leader","data":{"id":guid}}
--                       {"action":"leave"} | {"action":"disband"} | {"action":"shared","data":{"on":true|false}}
--                       {"action":"rename","data":{"name":"...","description":"..."}} (líder)
--                       {"action":"recruit","data":{"on":true|false}} (líder: abre/fecha o recrutamento)
--                       {"action":"request","data":{"id":n}} | {"action":"cancelRequest","data":{"id":n}} (sem party)
--                       {"action":"approve","data":{"id":guid}} | {"action":"reject","data":{"id":guid}} (líder)
--   servidor -> client: {"action":"state",...} membros, líder, convites recebidos, pedidos para entrar (líder) e,
--                       para quem está sem party, a lista das parties recrutando
--                       {"action":"live","members":[...]} posição, vida e mana dos membros online (tempo real)

local PARTY = {
	opcode = 215,
	liveInterval = 500, -- ms entre os envios de posição/vida dos membros
	inviteTimeout = 120, -- segundos que um convite vale
	shareRange = 30, -- sqm de distância para dividir a XP
	shareBonus = 0.10, -- bônus de XP por membro a mais na divisão (3 membros = +20%)
	cooldown = 300, -- ms entre ações, evita spam
	nameMax = 24, -- caracteres do nome da party
	descriptionMax = 80, -- caracteres da descrição
	requestTimeout = 600, -- segundos que um pedido para entrar fica esperando o líder
	recruitingList = 50, -- máximo de parties na lista de recrutamento
	maxMembers = 12, -- jogadores por party
}

PartySystem = PartySystem or {}
local parties = {} -- [partyId] = { id, leader = guid, sharedExp, members = { guid, ... }, info = { [guid] = {...} } }
local byPlayer = {} -- [guid] = partyId
local invites = {} -- [guid convidado] = { [partyId] = os.time() de expiração }
local lastLive = {} -- [partyId] = último JSON "live" enviado (só manda de novo se mudou)
-- pedidos para entrar em party recrutando (só na memória): [partyId] = { [guid] = { name, level, ..., expires } }
local requests = {}
local lastAction = {}

-- ---------------------------------------------------------------- envio

local function send(player, data)
	local json = Tamer.encode(data)
	local CHUNK = 8000
	if #json <= CHUNK then
		player:sendExtendedOpcode(PARTY.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(PARTY.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function message(player, text)
	player:sendTextMessage(MESSAGE_INFO_DESCR, text)
end

-- Texto de um campo do JSON do client: o json.lua do OTCv8 manda UTF-8 cru e escapa só aspas, barra e controle
local ESCAPES = { ['"'] = '"', ["\\"] = "\\", ["/"] = "/", n = " ", r = " ", t = " ", b = "", f = "" }
local function jsonString(buffer, key)
	local start = buffer:find('"' .. key .. '"%s*:%s*"')
	if not start then
		return nil
	end
	local i = buffer:find('"', buffer:find(":", start) + 1, true) + 1
	local out = {}
	while i <= #buffer do
		local c = buffer:sub(i, i)
		if c == '"' then
			return table.concat(out)
		elseif c == "\\" then
			local nextChar = buffer:sub(i + 1, i + 1)
			if nextChar == "u" then
				local code = tonumber(buffer:sub(i + 2, i + 5), 16)
				out[#out + 1] = (code and code >= 32 and code < 128) and string.char(code) or ""
				i = i + 6
			else
				out[#out + 1] = ESCAPES[nextChar] or ""
				i = i + 2
			end
		else
			out[#out + 1] = c
			i = i + 1
		end
	end
	return nil
end

-- tira controle e espaços repetidos e corta em max caracteres (UTF-8: conta só o primeiro byte de cada letra)
local function cleanText(text, max)
	text = (text or ""):gsub("%c", " "):gsub("%s+", " "):gsub("^%s+", ""):gsub("%s+$", "")
	local count, cut = 0, #text
	for pos = 1, #text do
		local byte = text:byte(pos)
		if byte < 0x80 or byte >= 0xC0 then
			count = count + 1
			if count > max then
				cut = pos - 1
				break
			end
		end
	end
	return text:sub(1, cut)
end

local function onlinePlayer(guid)
	local player = Player(guid)
	if player and player:getGuid() == guid then
		return player
	end
	return nil
end

-- ---------------------------------------------------------------- banco

local function createTables()
	db.query([[CREATE TABLE IF NOT EXISTS `parties` (
		`id` int NOT NULL AUTO_INCREMENT,
		`leader_id` int NOT NULL,
		`name` varchar(64) NOT NULL DEFAULT '',
		`description` varchar(255) NOT NULL DEFAULT '',
		`shared_exp` tinyint NOT NULL DEFAULT '1',
		`recruiting` tinyint NOT NULL DEFAULT '0',
		`created` bigint NOT NULL DEFAULT '0',
		PRIMARY KEY (`id`),
		FOREIGN KEY (`leader_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
	) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8]])
	db.query([[CREATE TABLE IF NOT EXISTS `party_members` (
		`player_id` int NOT NULL,
		`party_id` int NOT NULL,
		`color` tinyint NOT NULL DEFAULT '0',
		`joined` bigint NOT NULL DEFAULT '0',
		PRIMARY KEY (`player_id`),
		FOREIGN KEY (`party_id`) REFERENCES `parties` (`id`) ON DELETE CASCADE,
		FOREIGN KEY (`player_id`) REFERENCES `players` (`id`) ON DELETE CASCADE
	) ENGINE=InnoDB DEFAULT CHARACTER SET=utf8]])
	-- nome e descrição vieram depois: bancos com a tabela antiga ganham as colunas aqui
	db.query("ALTER TABLE `parties` ADD COLUMN IF NOT EXISTS `name` varchar(64) NOT NULL DEFAULT '' AFTER `leader_id`, " ..
		"ADD COLUMN IF NOT EXISTS `description` varchar(255) NOT NULL DEFAULT '' AFTER `name`, " ..
		"ADD COLUMN IF NOT EXISTS `recruiting` tinyint NOT NULL DEFAULT '0' AFTER `shared_exp`")
end

local function vocationName(id)
	local vocation = Vocation(id)
	return vocation and vocation:getName() or ""
end

local function outfitOf(player)
	local outfit = player:getOutfit()
	return { type = outfit.lookType, head = outfit.lookHead, body = outfit.lookBody, legs = outfit.lookLegs,
		feet = outfit.lookFeet, addons = outfit.lookAddons }
end

local function loadAll()
	parties, byPlayer = {}, {}
	local resultId = db.storeQuery("SELECT `id`, `leader_id`, `name`, `description`, `shared_exp`, `recruiting` FROM `parties`")
	if resultId then
		repeat
			local id = result.getNumber(resultId, "id")
			parties[id] = {
				id = id, leader = result.getNumber(resultId, "leader_id"),
				name = result.getString(resultId, "name"), description = result.getString(resultId, "description"),
				sharedExp = result.getNumber(resultId, "shared_exp") == 1,
				recruiting = result.getNumber(resultId, "recruiting") == 1, members = {}, info = {},
			}
		until not result.next(resultId)
		result.free(resultId)
	end
	resultId = db.storeQuery("SELECT `m`.`player_id`, `m`.`party_id`, `m`.`color`, `p`.`name`, `p`.`level`, `p`.`vocation`, `p`.`lastlogout`, " ..
		"`p`.`looktype`, `p`.`lookhead`, `p`.`lookbody`, `p`.`looklegs`, `p`.`lookfeet`, `p`.`lookaddons` " ..
		"FROM `party_members` `m` INNER JOIN `players` `p` ON `p`.`id` = `m`.`player_id` ORDER BY `m`.`joined`, `m`.`player_id`")
	if resultId then
		repeat
			local party = parties[result.getNumber(resultId, "party_id")]
			if party then
				local guid = result.getNumber(resultId, "player_id")
				party.members[#party.members + 1] = guid
				party.info[guid] = {
					name = result.getString(resultId, "name"), level = result.getNumber(resultId, "level"),
					vocation = vocationName(result.getNumber(resultId, "vocation")), color = result.getNumber(resultId, "color"),
					lastLogout = result.getNumber(resultId, "lastlogout"),
					look = {
						type = result.getNumber(resultId, "looktype"), head = result.getNumber(resultId, "lookhead"),
						body = result.getNumber(resultId, "lookbody"), legs = result.getNumber(resultId, "looklegs"),
						feet = result.getNumber(resultId, "lookfeet"), addons = result.getNumber(resultId, "lookaddons"),
					},
				}
				byPlayer[guid] = party.id
			end
		until not result.next(resultId)
		result.free(resultId)
	end
	-- party sem membros (sobrou de algum erro) não tem como ser usada
	for id, party in pairs(parties) do
		if #party.members == 0 then
			db.query("DELETE FROM `parties` WHERE `id` = " .. id)
			parties[id] = nil
		end
	end
end

-- ---------------------------------------------------------------- estado

local function freeColor(party)
	local used = {}
	for _, guid in ipairs(party.members) do
		used[party.info[guid].color] = true
	end
	local color = 0
	while used[color] do
		color = color + 1
	end
	return color
end

local function refreshInfo(party, player)
	local info = party.info[player:getGuid()]
	if info then
		info.name = player:getName()
		info.level = player:getLevel()
		info.vocation = player:getVocation():getName()
		info.look = outfitOf(player)
	end
end

local function pendingInvites(guid)
	local list, now = {}, os.time()
	for partyId, expires in pairs(invites[guid] or {}) do
		local party = parties[partyId]
		if party and expires > now then
			list[#list + 1] = {
				id = partyId, from = party.info[party.leader] and party.info[party.leader].name or "", size = #party.members,
				name = party.name, remaining = expires - now, -- segundos até o convite vencer
			}
		else
			invites[guid][partyId] = nil
		end
	end
	return list
end

-- pedidos ainda válidos para a party, do mais antigo ao mais novo
local function pendingRequests(party)
	local list, now = {}, os.time()
	for guid, req in pairs(requests[party.id] or {}) do
		if req.expires > now and not byPlayer[guid] then
			list[#list + 1] = {
				id = guid, name = req.name, level = req.level, vocation = req.vocation, look = req.look,
				online = onlinePlayer(guid) ~= nil, ago = now - req.created,
				remaining = req.expires - now, -- segundos até o pedido vencer
			}
		else
			requests[party.id][guid] = nil
		end
	end
	table.sort(list, function(a, b) return a.ago > b.ago end)
	return list
end

local function recruitingList(guid)
	local list, now = {}, os.time()
	for _, party in pairs(parties) do
		if party.recruiting then
			local online = 0
			for _, memberGuid in ipairs(party.members) do
				if onlinePlayer(memberGuid) then
					online = online + 1
				end
			end
			local req = requests[party.id] and requests[party.id][guid]
			local leader = party.info[party.leader]
			list[#list + 1] = {
				id = party.id, name = party.name, description = party.description,
				leader = leader and leader.name or "", leaderOnline = onlinePlayer(party.leader) ~= nil,
				size = #party.members, online = online, requested = req ~= nil and req.expires > now,
				full = #party.members >= PARTY.maxMembers,
			}
		end
	end
	table.sort(list, function(a, b)
		if a.online ~= b.online then
			return a.online > b.online
		end
		return a.id < b.id
	end)
	while #list > PARTY.recruitingList do
		table.remove(list)
	end
	return list
end

local function stateFor(player)
	local guid = player:getGuid()
	local party = parties[byPlayer[guid]]
	local data = {
		action = "state", me = guid, party = false, invites = pendingInvites(guid),
		shareBonus = math.floor(PARTY.shareBonus * 100 + 0.5), shareRange = PARTY.shareRange,
		nameMax = PARTY.nameMax, descriptionMax = PARTY.descriptionMax, maxMembers = PARTY.maxMembers,
	}
	if party then
		local members = {}
		for _, memberGuid in ipairs(party.members) do
			local info = party.info[memberGuid]
			local online = onlinePlayer(memberGuid) ~= nil
			members[#members + 1] = {
				id = memberGuid, name = info.name, level = info.level, vocation = info.vocation, color = info.color,
				online = online, leader = memberGuid == party.leader, look = info.look,
				-- segundos desde que saiu do jogo (0 = online ou nunca saiu)
				lastSeen = (not online and (info.lastLogout or 0) > 0) and math.max(0, os.time() - info.lastLogout) or 0,
			}
		end
		data.party = {
			id = party.id, leader = party.leader, sharedExp = party.sharedExp, members = members,
			name = party.name, description = party.description, recruiting = party.recruiting,
		}
		if party.leader == guid then
			data.party.requests = pendingRequests(party)
		end
	else
		data.recruiting = recruitingList(guid)
	end
	return data
end

local function sendState(player)
	send(player, stateFor(player))
end

local function broadcastState(party)
	lastLive[party.id] = nil
	for _, guid in ipairs(party.members) do
		local member = onlinePlayer(guid)
		if member then
			sendState(member)
		end
	end
end

local function percent(value, max)
	if max <= 0 then
		return 0
	end
	return math.floor(value * 100 / max + 0.5)
end

local function sendLive(party)
	local members, online = {}, {}
	for _, guid in ipairs(party.members) do
		local member = onlinePlayer(guid)
		if member then
			local pos = member:getPosition()
			members[#members + 1] = {
				id = guid, x = pos.x, y = pos.y, z = pos.z, level = member:getLevel(),
				hp = percent(member:getHealth(), member:getMaxHealth()), mp = percent(member:getMana(), member:getMaxMana()),
				look = outfitOf(member),
			}
			online[#online + 1] = member
		end
	end
	if #online == 0 then
		lastLive[party.id] = nil
		return
	end
	local json = Tamer.encode({ action = "live", members = members })
	if lastLive[party.id] == json then
		return
	end
	lastLive[party.id] = json
	for _, member in ipairs(online) do
		member:sendExtendedOpcode(PARTY.opcode, json)
	end
end

-- ---------------------------------------------------------------- operações

-- info = { name, level, vocation, look, lastLogout }: do jogador online ou do pedido guardado (aprovado offline)
local function addMemberInfo(party, guid, info)
	local color = freeColor(party)
	info.color = color
	party.members[#party.members + 1] = guid
	party.info[guid] = info
	byPlayer[guid] = party.id
	invites[guid] = nil
	for _, list in pairs(requests) do
		list[guid] = nil
	end
	db.query(string.format("INSERT INTO `party_members` (`player_id`, `party_id`, `color`, `joined`) VALUES (%d, %d, %d, %d)",
		guid, party.id, color, os.time()))
end

local function addMember(party, player)
	addMemberInfo(party, player:getGuid(), {
		name = player:getName(), level = player:getLevel(), vocation = player:getVocation():getName(),
		look = outfitOf(player), lastLogout = 0,
	})
end

local function createParty(player)
	db.query(string.format("INSERT INTO `parties` (`leader_id`, `shared_exp`, `created`) VALUES (%d, 1, %d)", player:getGuid(), os.time()))
	local id = db.lastInsertId()
	local party = {
		id = id, leader = player:getGuid(), name = "", description = "", sharedExp = true, recruiting = false,
		members = {}, info = {},
	}
	parties[id] = party
	addMember(party, player)
	return party
end

local function deleteParty(party)
	for _, guid in ipairs(party.members) do
		byPlayer[guid] = nil
	end
	for _, list in pairs(invites) do
		list[party.id] = nil
	end
	parties[party.id] = nil
	lastLive[party.id] = nil
	requests[party.id] = nil
	db.query("DELETE FROM `parties` WHERE `id` = " .. party.id)
end

local function setLeader(party, guid)
	party.leader = guid
	db.query(string.format("UPDATE `parties` SET `leader_id` = %d WHERE `id` = %d", guid, party.id))
end

-- tira o membro da party; se era o líder, passa para o próximo membro (online primeiro). Sem ninguém, a party acaba.
local function removeMember(party, guid)
	for i, memberGuid in ipairs(party.members) do
		if memberGuid == guid then
			table.remove(party.members, i)
			break
		end
	end
	party.info[guid] = nil
	byPlayer[guid] = nil
	db.query("DELETE FROM `party_members` WHERE `player_id` = " .. guid)
	if #party.members == 0 then
		deleteParty(party)
		return false
	end
	if party.leader == guid then
		local nextLeader = party.members[1]
		for _, memberGuid in ipairs(party.members) do
			if onlinePlayer(memberGuid) then
				nextLeader = memberGuid
				break
			end
		end
		setLeader(party, nextLeader)
	end
	return true
end

local function notifyParty(party, text, except)
	for _, guid in ipairs(party.members) do
		local member = onlinePlayer(guid)
		if member and guid ~= except then
			message(member, text)
		end
	end
end

-- líderes online das parties onde o jogador tem pedido pendente recebem o estado de novo (status online/offline)
local function refreshRequestLeaders(guid)
	for partyId, list in pairs(requests) do
		local party = parties[partyId]
		if list[guid] and party then
			local leader = onlinePlayer(party.leader)
			if leader then
				sendState(leader)
			end
		end
	end
end

local function isFull(party)
	return #party.members >= PARTY.maxMembers
end

local function partyOf(player)
	return parties[byPlayer[player:getGuid()]]
end

local actions = {}

function actions.create(player)
	if partyOf(player) then
		message(player, "Você já está em uma party.")
		sendState(player)
		return
	end
	createParty(player)
	message(player, "Party criada. Convide outros jogadores pela janela da party.")
	sendState(player)
end

function actions.invite(player, buffer)
	local name = buffer:match('"name"%s*:%s*"([^"]*)"')
	local target = name and name ~= "" and Player(name)
	if not target then
		message(player, "Jogador não encontrado ou offline.")
		return
	end
	if target:getGuid() == player:getGuid() then
		message(player, "Você não pode convidar a si mesmo.")
		return
	end
	local party = partyOf(player)
	if party and party.leader ~= player:getGuid() then
		message(player, "Só o líder pode convidar para a party.")
		return
	end
	if byPlayer[target:getGuid()] then
		message(player, target:getName() .. " já está em uma party.")
		return
	end
	if party and isFull(party) then
		message(player, string.format("A party está cheia (%d jogadores).", PARTY.maxMembers))
		return
	end
	if not party then
		party = createParty(player)
		broadcastState(party)
	end
	invites[target:getGuid()] = invites[target:getGuid()] or {}
	invites[target:getGuid()][party.id] = os.time() + PARTY.inviteTimeout
	message(player, target:getName() .. " foi convidado para a party.")
	local partyName = party.name ~= "" and (" " .. party.name) or ""
	message(target, string.format("%s convidou você para a party%s. Abra o painel da Party (Ctrl+Shift+P) para responder.",
		player:getName(), partyName))
	sendState(target)
end

function actions.accept(player, buffer)
	local id = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	local party = parties[id]
	local list = invites[player:getGuid()]
	if not party or not list or not list[id] or list[id] < os.time() then
		if list and id then
			list[id] = nil
		end
		message(player, "Esse convite não vale mais.")
		sendState(player)
		return
	end
	if partyOf(player) then
		message(player, "Saia da sua party antes de entrar em outra.")
		return
	end
	if isFull(party) then
		list[id] = nil
		message(player, string.format("A party está cheia (%d jogadores).", PARTY.maxMembers))
		sendState(player)
		return
	end
	addMember(party, player)
	notifyParty(party, player:getName() .. " entrou na party.", player:getGuid())
	message(player, "Você entrou na party.")
	broadcastState(party)
end

function actions.decline(player, buffer)
	local id = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	local list = invites[player:getGuid()]
	if list and id then
		local party = parties[id]
		list[id] = nil
		local leader = party and onlinePlayer(party.leader)
		if leader then
			message(leader, player:getName() .. " recusou o convite da party.")
		end
	end
	sendState(player)
end

function actions.kick(player, buffer)
	local party = partyOf(player)
	local guid = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	if not party or party.leader ~= player:getGuid() or not guid or not party.info[guid] or guid == player:getGuid() then
		return
	end
	local name = party.info[guid].name
	removeMember(party, guid)
	local target = onlinePlayer(guid)
	if target then
		message(target, "Você foi removido da party.")
		sendState(target)
	end
	notifyParty(party, name .. " foi removido da party.")
	broadcastState(party)
end

function actions.leader(player, buffer)
	local party = partyOf(player)
	local guid = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	if not party or party.leader ~= player:getGuid() or not guid or not party.info[guid] or guid == player:getGuid() then
		return
	end
	setLeader(party, guid)
	notifyParty(party, party.info[guid].name .. " agora é o líder da party.")
	broadcastState(party)
end

function actions.leave(player)
	local party = partyOf(player)
	if not party then
		return
	end
	local stillExists = removeMember(party, player:getGuid())
	message(player, "Você saiu da party.")
	sendState(player)
	if stillExists then
		notifyParty(party, player:getName() .. " saiu da party.")
		broadcastState(party)
	end
end

function actions.disband(player)
	local party = partyOf(player)
	if not party or party.leader ~= player:getGuid() then
		return
	end
	local members = party.members
	deleteParty(party)
	for _, guid in ipairs(members) do
		local member = onlinePlayer(guid)
		if member then
			message(member, "A party foi desfeita.")
			sendState(member)
		end
	end
end

function actions.shared(player, buffer)
	local party = partyOf(player)
	if not party or party.leader ~= player:getGuid() then
		return
	end
	party.sharedExp = buffer:match('"on"%s*:%s*true') ~= nil
	db.query(string.format("UPDATE `parties` SET `shared_exp` = %d WHERE `id` = %d", party.sharedExp and 1 or 0, party.id))
	notifyParty(party, party.sharedExp and "XP dividida ligada." or "XP dividida desligada.")
	broadcastState(party)
end

function actions.rename(player, buffer)
	local party = partyOf(player)
	if not party or party.leader ~= player:getGuid() then
		message(player, "Só o líder pode editar a party.")
		sendState(player)
		return
	end
	local name = cleanText(jsonString(buffer, "name"), PARTY.nameMax)
	local description = cleanText(jsonString(buffer, "description"), PARTY.descriptionMax)
	local renamed = name ~= party.name
	party.name, party.description = name, description
	db.query(string.format("UPDATE `parties` SET `name` = %s, `description` = %s WHERE `id` = %d",
		db.escapeString(name), db.escapeString(description), party.id))
	if renamed then
		notifyParty(party, name ~= "" and ("A party agora se chama " .. name .. ".") or "O nome da party foi removido.")
	end
	broadcastState(party)
end

function actions.recruit(player, buffer)
	local party = partyOf(player)
	if not party or party.leader ~= player:getGuid() then
		sendState(player)
		return
	end
	local recruiting = buffer:match('"on"%s*:%s*true') ~= nil
	if recruiting == party.recruiting then
		sendState(player)
		return
	end
	party.recruiting = recruiting
	if not recruiting then
		requests[party.id] = nil
	end
	db.query(string.format("UPDATE `parties` SET `recruiting` = %d WHERE `id` = %d", recruiting and 1 or 0, party.id))
	notifyParty(party, recruiting and "A party está recrutando: aparece na lista para quem está sem party."
		or "A party foi fechada: não aparece mais na lista de recrutamento.")
	broadcastState(party)
end

function actions.request(player, buffer)
	local id = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	local party = parties[id]
	local guid = player:getGuid()
	if partyOf(player) then
		message(player, "Saia da sua party antes de pedir para entrar em outra.")
	elseif not party or not party.recruiting then
		message(player, "Essa party não está mais recrutando.")
	elseif isFull(party) then
		message(player, string.format("Essa party está cheia (%d jogadores).", PARTY.maxMembers))
	else
		requests[id] = requests[id] or {}
		local now = os.time()
		requests[id][guid] = {
			name = player:getName(), level = player:getLevel(), vocation = player:getVocation():getName(),
			look = outfitOf(player), lastLogout = 0, created = now, expires = now + PARTY.requestTimeout,
		}
		message(player, "Pedido enviado. O líder da party vai aceitar ou recusar.")
		local leader = onlinePlayer(party.leader)
		if leader then
			message(leader, player:getName() .. " pediu para entrar na party. Responda no painel da Party.")
			sendState(leader)
		end
	end
	sendState(player)
end

function actions.cancelRequest(player, buffer)
	local id = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	local party = parties[id]
	if id and requests[id] then
		requests[id][player:getGuid()] = nil
		local leader = party and onlinePlayer(party.leader)
		if leader then
			sendState(leader)
		end
	end
	sendState(player)
end

function actions.approve(player, buffer)
	local party = partyOf(player)
	local guid = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	if not party or party.leader ~= player:getGuid() or not guid then
		return
	end
	local req = requests[party.id] and requests[party.id][guid]
	if not req or req.expires < os.time() then
		message(player, "Esse pedido não vale mais.")
	elseif byPlayer[guid] then
		message(player, req.name .. " já entrou em outra party.")
	elseif isFull(party) then
		message(player, string.format("A party está cheia (%d jogadores).", PARTY.maxMembers))
		broadcastState(party)
		return
	else
		local target = onlinePlayer(guid)
		if target then
			addMember(party, target)
			message(target, "Seu pedido foi aceito: você entrou na party.")
			sendState(target)
		else
			addMemberInfo(party, guid, {
				name = req.name, level = req.level, vocation = req.vocation, look = req.look, lastLogout = req.lastLogout or 0,
			})
		end
		notifyParty(party, req.name .. " entrou na party.", guid)
	end
	if requests[party.id] then
		requests[party.id][guid] = nil
	end
	broadcastState(party)
end

function actions.reject(player, buffer)
	local party = partyOf(player)
	local guid = tonumber(buffer:match('"id"%s*:%s*(%d+)'))
	if not party or party.leader ~= player:getGuid() or not guid then
		return
	end
	local req = requests[party.id] and requests[party.id][guid]
	if req then
		requests[party.id][guid] = nil
		local target = onlinePlayer(guid)
		if target then
			message(target, "Seu pedido para entrar na party foi recusado.")
			sendState(target)
		end
	end
	sendState(player)
end

-- ---------------------------------------------------------------- API para outros scripts

function PartySystem.getMembers(player, onlyOnline)
	local party = partyOf(player)
	local list = {}
	if party then
		for _, guid in ipairs(party.members) do
			local member = onlinePlayer(guid)
			if member or not onlyOnline then
				list[#list + 1] = member or guid
			end
		end
	end
	return list
end

function PartySystem.isLeader(player)
	local party = partyOf(player)
	return party ~= nil and party.leader == player:getGuid()
end

-- ---------------------------------------------------------------- eventos

local opcodeEvent = CreatureEvent("PartyOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= PARTY.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendState(player)
		local party = partyOf(player)
		if party then
			lastLive[party.id] = nil
			sendLive(party)
		end
		return
	end
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < PARTY.cooldown then
		sendState(player)
		return
	end
	lastAction[player:getId()] = now
	local handler = actions[action]
	if handler then
		handler(player, buffer)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("PartyLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PartyOpcode")
	-- o client só aceita opcode estendido depois do handshake do login: manda o estado um pouco depois
	local playerId = player:getId()
	addEvent(function()
		local target = Player(playerId)
		if target then
			sendState(target)
			local current = partyOf(target)
			if current then
				lastLive[current.id] = nil
				sendLive(current)
			end
		end
	end, 1000)
	refreshRequestLeaders(player:getGuid())
	local party = partyOf(player)
	if party then
		refreshInfo(party, player)
		notifyParty(party, player:getName() .. " entrou no jogo.", player:getGuid())
		for _, guid in ipairs(party.members) do
			local member = onlinePlayer(guid)
			if member and guid ~= player:getGuid() then
				sendState(member)
			end
		end
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("PartyLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	-- ainda online durante o onLogout: avisa os líderes depois
	local guid = player:getGuid()
	addEvent(refreshRequestLeaders, 100, guid)
	local party = partyOf(player)
	if party then
		refreshInfo(party, player)
		party.info[player:getGuid()].lastLogout = os.time()
		local guid = player:getGuid()
		-- o jogador ainda está online durante o onLogout: manda o estado sem ele depois
		addEvent(function(partyId)
			local current = parties[partyId]
			if current then
				broadcastState(current)
			end
		end, 100, party.id)
		notifyParty(party, player:getName() .. " saiu do jogo.", guid)
	end
	return true
end

logoutEvent:register()

local liveEvent = GlobalEvent("PartyLive")

function liveEvent.onThink(interval)
	for _, party in pairs(parties) do
		sendLive(party)
	end
	return true
end

liveEvent:interval(PARTY.liveInterval)
liveEvent:register()

local startupEvent = GlobalEvent("PartyStartup")

function startupEvent.onStartup()
	createTables()
	loadAll()
	local count = 0
	for _ in pairs(parties) do
		count = count + 1
	end
	print(string.format(">> Party: %d parties carregadas", count))
	return true
end

startupEvent:register()

-- XP dividida: roda depois dos outros bônus (índice alto), com a XP já multiplicada para quem matou
local shareExp = EventCallback

shareExp.onGainExperience = function(self, source, exp, rawExp)
	if not source or not source:isMonster() or exp <= 0 then
		return exp
	end
	local party = partyOf(self)
	if not party or not party.sharedExp or #party.members < 2 then
		return exp
	end
	local pos = self:getPosition()
	local others = {}
	for _, guid in ipairs(party.members) do
		local member = guid ~= self:getGuid() and onlinePlayer(guid)
		if member then
			local memberPos = member:getPosition()
			if math.abs(memberPos.x - pos.x) <= PARTY.shareRange and math.abs(memberPos.y - pos.y) <= PARTY.shareRange
					and math.abs(memberPos.z - pos.z) <= 1 then
				others[#others + 1] = member
			end
		end
	end
	if #others == 0 then
		return exp
	end
	local count = #others + 1
	local share = math.floor(exp * (1 + PARTY.shareBonus * (count - 1)) / count)
	-- addExperience sem origem não passa por este evento de novo
	for _, member in ipairs(others) do
		member:addExperience(share, true)
	end
	return share
end

shareExp:register(100)

-- a party nativa do TFS fica desligada: tudo passa pelo módulo game_party
local nativeJoin = EventCallback

nativeJoin.onJoin = function(self, player)
	player:sendCancelMessage("Use a janela da Party para entrar em uma party.")
	return false
end

nativeJoin:register()
