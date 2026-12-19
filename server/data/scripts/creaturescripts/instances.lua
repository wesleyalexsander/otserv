-- Instâncias pelo módulo game_instances do client (OTCv8). A lógica e a lista de instâncias ficam em
-- data/scripts/lib/instances.lua; aqui ficam os eventos, o protocolo e o comando de GM.
-- Protocolo: opcode estendido INSTANCES.opcode com JSON.
--   client -> servidor: {"action":"open"} | {"action":"enter","data":{"id":"caverna"}} | {"action":"leave"}
--   servidor -> client: {"action":"state","list":[...],"current":{...}|nil,"leader":bool,"group":n}
--                       {"action":"status","current":{...}|nil} (algo mudou na instância: tempo, monstros, boss)
--                       {"action":"error","message":"..."}
-- GM: /instance list | /instance close <uid|all>

local lastAction = {}
local COOLDOWN = 500 -- ms entre ações do mesmo jogador

local function send(player, data)
	player:sendExtendedOpcode(INSTANCES.opcode, Pokemon.encode(data))
end

local function look(species)
	local mtype = MonsterType(species)
	local outfit = mtype and mtype:outfit() or {}
	return { name = species, look = outfit.lookType or 0, head = outfit.lookHead or 0, body = outfit.lookBody or 0,
		legs = outfit.lookLegs or 0, feet = outfit.lookFeet or 0 }
end

local function defInfo(def)
	local info = {
		id = def.id, name = def.name, kind = def.kind, description = def.description, minLevel = def.minLevel,
		maxPlayers = def.maxPlayers, duration = def.duration, monsters = {}, rewards = {},
	}
	local seen = {}
	local function add(species)
		if not seen[species] then
			seen[species] = true
			info.monsters[#info.monsters + 1] = look(species)
		end
	end
	if def.groups then
		for _, group in ipairs(def.groups) do
			for _, species in ipairs(group) do
				add(species)
			end
		end
		info.boss = look(def.boss.species)
	else
		for _, entry in ipairs(def.monsters or {}) do
			add(entry.species)
		end
	end
	for _, reward in ipairs(def.rewards or {}) do
		info.rewards[#info.rewards + 1] = { name = reward.name, count = reward.count,
			clientId = ItemType(reward.id):getClientId() }
	end
	return info
end

local function sendState(player)
	local list = {}
	for i, def in ipairs(INSTANCES.list) do
		list[i] = defInfo(def)
	end
	local instance = Instances.ofPlayer(player)
	local inParty = PartySystem and #PartySystem.getMembers(player, false) > 0
	local group = 1
	if inParty and PartySystem.isLeader(player) then
		local pos = player:getPosition()
		for _, member in ipairs(PartySystem.getMembers(player, true)) do
			if type(member) == "userdata" and member:getGuid() ~= player:getGuid() then
				local mpos = member:getPosition()
				if mpos.z == pos.z and pos:getDistance(mpos) <= INSTANCES.gatherRange then
					group = group + 1
				end
			end
		end
	end
	send(player, {
		action = "state", list = list, current = instance and Instances.status(instance) or nil,
		leader = not inParty or PartySystem.isLeader(player), inParty = inParty or false, group = group,
	})
end

local function sendStatus(player, instance)
	send(player, { action = "status", current = instance and Instances.status(instance) or nil })
end

function Instances.onChanged(instance)
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player then
			sendStatus(player, instance)
		end
	end
end

function Instances.onLeft(player)
	sendStatus(player, nil)
end

function Instances.onClosed(instance)
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player then
			sendStatus(player, nil)
		end
	end
end

local opcodeEvent = CreatureEvent("InstancesOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= INSTANCES.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "open" then
		sendState(player)
		return
	end
	local now = os.mtime()
	local last = lastAction[player:getId()]
	if last and now - last < COOLDOWN then
		sendState(player)
		return
	end
	lastAction[player:getId()] = now

	if action == "enter" then
		local instance, err = Instances.create(player, buffer:match('"id"%s*:%s*"([%w_%-]+)"'))
		if not instance then
			send(player, { action = "error", message = err })
			return
		end
		-- os outros membros recebem o status pelo Instances.onChanged
		sendState(player)
	elseif action == "leave" then
		local instance = Instances.ofPlayer(player)
		if instance then
			local name = instance.def.name
			Instances.leave(player, true)
			player:sendToast(name, "Você saiu da instância.", "info")
		end
		sendState(player)
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("InstancesLogin")

function loginEvent.onLogin(player)
	player:registerEvent("InstancesOpcode")
	player:registerEvent("InstancesPlayerDeath")
	player:registerEvent("InstancesPrepareDeath")
	local pos = player:getPosition()
	if Instances.inReservedRegion(pos) then
		local instance = Instances.byPosition(pos)
		if instance and instance.members[player:getGuid()] then
			Instances.applyDeathRule(player, instance)
			local playerId = player:getId()
			addEvent(function()
				local target = Player(playerId)
				if target then
					sendStatus(target, Instances.ofPlayer(target))
				end
			end, 1000)
		else
			-- deslogou dentro de uma instância que já fechou (ou o servidor reiniciou)
			local temple = player:getTown():getTemplePosition()
			player:teleportTo(temple, false)
			local playerId = player:getId()
			addEvent(function()
				local target = Player(playerId)
				if target then
					target:sendToast("Instância", "A instância em que você estava terminou.", "info")
				end
			end, 2000)
		end
	end
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("InstancesLogout")

function logoutEvent.onLogout(player)
	lastAction[player:getId()] = nil
	return true
end

logoutEvent:register()

-- dungeon e raid (safeDeath): o golpe que mataria o jogador não é aplicado (onPrepareDeath devolvendo false). Ele não
-- morre nem volta para a lista de personagens: fica com a vida e a mana cheias, sem condições de dano, e sai da
-- instância (volta para onde estava antes de entrar). Com failOnDeath (raid) a instância falha e fecha para todos
local DAMAGE_CONDITIONS = { CONDITION_POISON, CONDITION_FIRE, CONDITION_ENERGY, CONDITION_BLEEDING, CONDITION_DROWN,
	CONDITION_FREEZING, CONDITION_DAZZLED, CONDITION_CURSED, CONDITION_PARALYZE }

local prepareDeath = CreatureEvent("InstancesPrepareDeath")

function prepareDeath.onPrepareDeath(creature, killer)
	local player = creature:getPlayer()
	local instance = player and Instances.ofPlayer(player)
	if not instance or not instance.def.safeDeath then
		return true
	end
	if not instance.defeated then
		instance.defeated = {}
	end
	local guid = player:getGuid()
	if not instance.defeated[guid] then
		instance.defeated[guid] = true
		local playerId = player:getId()
		local name = instance.def.name
		addEvent(function()
			local target = Player(playerId)
			if not target then
				return
			end
			for _, condition in ipairs(DAMAGE_CONDITIONS) do
				target:removeCondition(condition)
			end
			target:addHealth(target:getMaxHealth())
			target:addMana(target:getMaxMana())
			-- failOnDeath (raid): qualquer membro derrotado faz a instância falhar para o grupo todo
			local current = Instances.ofPlayer(target)
			if current and current.def.failOnDeath then
				Instances.close(current, string.format("Falhou: %s foi derrotado.", target:getName()), "error")
				return
			end
			Instances.leave(target, true)
			target:sendToast(name, "Você foi derrotado e saiu da instância.", "warning")
		end, 0)
	end
	return false
end

prepareDeath:register()

local playerDeath = CreatureEvent("InstancesPlayerDeath")

function playerDeath.onDeath(player)
	if player:isPlayer() then
		Instances.leave(player, false)
	end
	return true
end

playerDeath:register()

local monsterDeath = CreatureEvent(INSTANCES.deathEvent)

function monsterDeath.onDeath(creature)
	Instances.onMonsterDeath(creature:getId())
	return true
end

monsterDeath:register()

local bossHealth = CreatureEvent(INSTANCES.bossHealthEvent)

function bossHealth.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
	return InstanceRaid.onBossHealth(creature, primaryDamage, primaryType, secondaryDamage, secondaryType)
end

bossHealth:register()

local think = GlobalEvent("InstancesThink")

function think.onThink(interval)
	Instances.think()
	return true
end

think:interval(1000)
think:register()

-- confere no início se os modelos existem e se a região das vagas está vazia
local startup = GlobalEvent("InstancesStartup")

function startup.onStartup()
	for _, def in ipairs(INSTANCES.list) do
		local template = INSTANCE_TEMPLATES[def.template]
		if not template then
			print(string.format("[Instâncias] %s: modelo %s não existe em INSTANCE_TEMPLATES", def.id, tostring(def.template)))
		elseif Game.isAreaEmpty(template.from, template.to) then
			print(string.format("[Instâncias] %s: o modelo %s está vazio no mapa", def.id, def.template))
		elseif template.to.x - template.from.x >= INSTANCES.slotSize or template.to.y - template.from.y >= INSTANCES.slotSize then
			print(string.format("[Instâncias] %s: o modelo %s não cabe numa vaga de %d sqm", def.id, def.template,
				INSTANCES.slotSize))
		end
		for _, species in ipairs(def.boss and { def.boss.species } or {}) do
			if not MonsterType(species) then
				print(string.format("[Instâncias] %s: monstro %s não existe", def.id, species))
			end
		end
	end
	local origin = INSTANCES.slotOrigin
	local last = Position(origin.x + INSTANCES.slotSize * 2 - 1, origin.y + INSTANCES.slotSize - 1, origin.z)
	if not Game.isAreaEmpty(Position(origin.x, origin.y, origin.z), last) then
		print("[Instâncias] a região das vagas tem sqm do mapa: mude INSTANCES.slotOrigin")
	end
	return true
end

startup:register()

local gm = TalkAction("/instance")

function gm.onSay(player, words, param)
	if player:getGroup():getAccess() == false or player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local command, arg = param:match("^(%w+)%s*(.-)%s*$")
	if command == "list" then
		local lines = {}
		for uid, instance in pairs(Instances.active) do
			local count = 0
			for _ in pairs(instance.members) do
				count = count + 1
			end
			lines[#lines + 1] = string.format("#%d %s (vaga %d, %d jogadores, %ds)", uid, instance.def.name, instance.slot,
				count, math.max(0, instance.endsAt - os.time()))
		end
		player:sendToast("Instâncias (GM)", #lines > 0 and table.concat(lines, "\n") or "Nenhuma instância aberta.", "info")
	elseif command == "close" then
		local closed = 0
		local list = {}
		for uid, instance in pairs(Instances.active) do
			if arg == "all" or tonumber(arg) == uid then
				list[#list + 1] = instance
			end
		end
		for _, instance in ipairs(list) do
			Instances.close(instance, "Instância fechada por um GM.")
			closed = closed + 1
		end
		player:sendToast("Instâncias (GM)", string.format("%d instância(s) fechada(s).", closed), "info")
	else
		player:sendToast("Instâncias (GM)", "Use: /instance list | /instance close <uid|all>", "warning")
	end
	return false
end

gm:separator(" ")
gm:register()
