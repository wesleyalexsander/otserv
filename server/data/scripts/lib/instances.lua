-- Instâncias: cada grupo (o jogador sozinho ou o líder com a party) ganha uma cópia só sua de uma área modelo do mapa.
-- O modelo (INSTANCE_TEMPLATES, gerado por tools/mapgen/instances.py) é copiado pelo C++ (Game.cloneArea) para uma vaga
-- livre na região reservada (a partir de INSTANCES.slotOrigin, fora do mapa normal) e apagado (Game.clearArea) quando
-- a instância fecha. Os eventos, o protocolo com o client e o comando de GM ficam em creaturescripts/instances.lua.
--
-- kind = "dungeon": grupos de Pokémon nos pontos do modelo; quando todos caem, o boss aparece. Boss derrotado: cada
--                   membro dentro recebe as recompensas e o grupo sai sozinho closeAfterBoss segundos depois (sem portal).
-- kind = "hunt":    caça privada; os Pokémon nascem em sqm livres sorteados e renascem respawn segundos depois.
-- kind = "raid":    caminho com Pokémon e trechos de trap até a arena; boss com fases de vida em que fica invulnerável
--                   no centro enquanto a arena dispara traps (lib/instances_raid.lua). O fim é igual ao da dungeon.
-- Membro que desloga lá dentro continua no grupo e volta para a instância ao logar (se ela ainda existir); quem morre
-- ou sai pelo client deixa o grupo. Sem ninguém no grupo, ou no fim do tempo, a instância fecha.

INSTANCES = {
	opcode = 230,
	slotOrigin = { x = 3072, y = 3072, z = 7 }, -- canto da 1ª vaga (o mapa normal vai até 2048)
	slotSize = 256, -- cada vaga é um quadrado deste lado (o modelo precisa caber)
	slotsPerRow = 32,
	maxSlots = 512,
	gatherRange = 8, -- sqm do líder em que os membros da party precisam estar para entrar junto
	warnAt = { 300, 60 }, -- segundos restantes em que o grupo é avisado
	closeAfterBoss = 3, -- segundos entre a morte do boss e o grupo sair (só para ver o boss cair)
	deathEvent = "InstanceMonsterDeath",
	bossHealthEvent = "InstanceBossHealth",
	-- efeitos novos do client (tools/pokesprites/import_effects.py, effects.json): 176 = espiral roxa da faixa,
	-- 177 = triângulo de aviso das traps. effectCycle: ms que a animação de cada um dura (quadros x duração), para
	-- repetir sem sobrepor
	effectCycle = { [176] = 800, [177] = 1200 },

	list = {
		{
			id = "caverna", template = "caverna", kind = "dungeon",
			safeDeath = true, -- morrer aqui não tira level nem exp
			failOnDeath = true, -- qualquer membro derrotado: a dungeon falha e fecha para o grupo todo
			name = "Caverna Cerúlea",
			description = "Atravesse a caverna derrotando os grupos de Pokémon e enfrente o Mewtwo na última sala.",
			minLevel = 1, maxPlayers = 6, duration = 30 * 60,
			groups = {
				{ "Zubat", "Zubat", "Golbat" },
				{ "Kadabra", "Golbat", "Zubat" },
				{ "Kadabra", "Kadabra", "Golbat" },
			},
			boss = { species = "Mewtwo", health = 5 }, -- health: vida do boss multiplicada
			rewards = {},
		},
		{
			id = "bosque", template = "bosque", kind = "hunt",
			name = "Bosque dos Insetos",
			description = "Floresta só do seu grupo, sem disputar respawn com ninguém.",
			minLevel = 1, maxPlayers = 6, duration = 60 * 60,
			respawn = 20, -- segundos para cada Pokémon renascer
			monsters = {
				{ species = "Scyther", count = 6 },
				{ species = "Pinsir", count = 5 },
				{ species = "Beedrill", count = 8 },
				{ species = "Venomoth", count = 6 },
			},
		},
		{
			id = "cratera", template = "cratera", kind = "raid",
			safeDeath = true, -- morrer aqui não tira level nem exp
			failOnDeath = true, -- qualquer membro derrotado: a raid falha e fecha para o grupo todo
			name = "Cratera do Groudon",
			description = "Atravesse a cratera desviando das armadilhas e derrote o Groudon. A cada parte da vida perdida "
				.. "ele fica invulnerável no centro enquanto a arena explode.",
			minLevel = 1, maxPlayers = 2, duration = 10 * 60,
			groups = { -- um grupo por ponto do modelo (template.groups)
				{ "Slugma", "Slugma", "Numel" },
				{ "Magmar", "Numel", "Torkoal" },
				{ "Camerupt", "Magmar", "Magcargo" },
			},
			-- trechos de trap do caminho, na ordem do modelo (template.traps): "pulse" = o trecho todo,
			-- "stripes" = metade das colunas por vez, alternando. interval em ms entre uma queda e a próxima
			traps = {
				{ pattern = "pulse", interval = 3000 },
				{ pattern = "stripes", interval = 2200 },
				{ pattern = "pulse", interval = 2600 },
			},
			-- telegraph: ms de aviso (o efeito pisca nos sqm) antes de cair; damage: fração da vida máxima
			-- damage: fração da vida máxima sorteada entre { mínimo, máximo } (dano preto, sem resistência)
			trap = { telegraph = 1200, damage = { 0.25, 0.30 }, warnEffect = 177, hitEffect = CONST_ME_FIREAREA },
			boss = {
				species = "Groudon", health = 8,
				phases = { 75, 50, 25 }, -- % da vida em que a mecânica começa
				mechanic = {
					waves = { 2, 3, 4 }, -- ondas em cada fase (a faixa sozinha leva uns 22s)
					interval = 2600, -- ms entre o começo de uma onda e o da próxima
					pause = 900, -- ms livres depois de uma onda antes da próxima
					damage = { 0.25, 0.30 }, -- fração da vida máxima sorteada (dano preto, sem resistência)
					-- sorteado a cada onda: "band" é a faixa de traps com buracos andando pela arena (direção sorteada),
					-- "burst" os anéis saindo do boss até os cantos e "random" traps em sqm sorteados da arena
					patterns = { "band", "random" },
					randomDensity = 0.4, -- parte da arena que cai na onda aleatória
					randomTelegraph = 1200, -- aviso antes das traps aleatórias caírem (1 animação do triângulo)
					randomMissile = CONST_ANI_LARGEROCK, -- pedra caindo do céu em cada sqm da onda aleatória
					randomHitEffect = CONST_ME_STONES, -- onde a pedra cai
					randomJitter = 250, -- ms de atraso sorteado por sqm (chuva de pedras, não todas juntas)
					bandDirections = { "down" }, -- de onde a faixa vem: só de cima para baixo
					-- ms para o desenho descer 1 fileira: igual à animação da espiral (effectCycle[176]), para cada
					-- espiral sumir na hora em que o desenho sai do sqm
					bandStep = 800,
					bandDepth = 6, -- fileiras do desenho (sorteado 1 vez e descendo inteiro)
					bandCheck = 100, -- ms entre as conferências de quem está numa espiral
					bandGrace = 500, -- ms para sair quando a espiral aparece debaixo de você (reflexo); pisar numa que
					-- já estava no chão dá o dano na hora
					bandDamage = { 0.25, 0.30 }, -- fração da vida máxima ao pisar numa espiral (uma vez por espiral)
					bandDensity = 0.55, -- chance de cada sqm da fileira ser marcado (1 = só os buracos ficam livres)
					bandMinHoles = 2, -- buracos do desenho (mudam no máximo 1 sqm de lado por fileira)
					bandEffect = 176, -- marca da faixa: espiral roxa girando enquanto o sqm está marcado
					burstStep = 700, -- ms entre um anel e o próximo (a janela para pisar no anel que já caiu)
					burstTelegraph = 1200, -- aviso de cada anel antes de cair (1 animação do triângulo)
					warnEffect = 177, hitEffect = CONST_ME_EXPLOSIONAREA, -- 177: triângulo de aviso
					shieldEffect = CONST_ME_MAGIC_BLUE,
				},
			},
			rewards = {},
		},
	},
}

Instances = Instances or {
	active = {}, -- [uid] = instância
	bySlot = {}, -- [vaga] = uid
	byPlayer = {}, -- [guid] = uid
	byMonster = {}, -- [cid] = uid
	nextUid = 1,
}

function Instances.getDef(id)
	for _, def in ipairs(INSTANCES.list) do
		if def.id == id then
			return def
		end
	end
	return nil
end

local function slotOrigin(slot)
	local index = slot - 1
	return Position(INSTANCES.slotOrigin.x + (index % INSTANCES.slotsPerRow) * INSTANCES.slotSize,
		INSTANCES.slotOrigin.y + math.floor(index / INSTANCES.slotsPerRow) * INSTANCES.slotSize, INSTANCES.slotOrigin.z)
end

local function inReservedRegion(pos)
	return pos.x >= INSTANCES.slotOrigin.x and pos.y >= INSTANCES.slotOrigin.y
end

local function inside(instance, pos)
	return pos.x >= instance.from.x and pos.x <= instance.to.x and pos.y >= instance.from.y and pos.y <= instance.to.y
		and pos.z >= instance.from.z and pos.z <= instance.to.z
end

-- posição do modelo (relativa ao canto) na cópia
local function at(instance, rel)
	return Position(instance.from.x + rel.x, instance.from.y + rel.y, instance.from.z)
end

function Instances.byPosition(pos)
	if not inReservedRegion(pos) then
		return nil
	end
	for _, instance in pairs(Instances.active) do
		if inside(instance, pos) then
			return instance
		end
	end
	return nil
end

function Instances.ofPlayer(player)
	local uid = Instances.byPlayer[player:getGuid()]
	return uid and Instances.active[uid] or nil
end

function Instances.inReservedRegion(pos)
	return inReservedRegion(pos)
end

local function members(instance)
	local list = {}
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player then
			list[#list + 1] = player
		end
	end
	return list
end

function Instances.notify(instance, title, text, icon, color)
	for _, player in ipairs(members(instance)) do
		player:sendToast(title, text, icon or "info", color)
	end
end

local function freeSlot()
	for slot = 1, INSTANCES.maxSlots do
		if not Instances.bySlot[slot] then
			return slot
		end
	end
	return nil
end

-- ---------------------------------------------------------------- monstros

local function spawn(instance, species, pos, extended)
	local monster = Game.createMonster(species, pos, extended ~= false, true)
	if not monster then
		print(string.format("[Instâncias] não deu para criar %s em %s (%s)", species, tostring(pos), instance.def.id))
		return nil
	end
	monster:registerEvent(INSTANCES.deathEvent)
	instance.monsters[monster:getId()] = species
	Instances.byMonster[monster:getId()] = instance.uid
	return monster
end

-- sqm onde Pokémon de caça podem nascer: andáveis, fora da zona de proteção e longe da entrada
local function huntSpots(instance)
	local entry = at(instance, instance.template.entry)
	local spots = {}
	for x = instance.from.x, instance.to.x do
		for y = instance.from.y, instance.to.y do
			local pos = Position(x, y, instance.from.z)
			local tile = Tile(pos)
			if tile and tile:isWalkable() and not tile:hasFlag(TILESTATE_PROTECTIONZONE) and entry:getDistance(pos) >= 6 then
				spots[#spots + 1] = pos
			end
		end
	end
	return spots
end

local function spawnHunt(instance, species)
	local spots = instance.spots
	for _ = 1, 20 do
		local pos = spots[math.random(#spots)]
		local tile = Tile(pos)
		if tile and not tile:getTopCreature() then
			return spawn(instance, species, pos, false)
		end
	end
	return nil
end

local function spawnBoss(instance)
	local boss = instance.def.boss
	local monster = spawn(instance, boss.species, at(instance, instance.template.boss))
	if not monster then
		return
	end
	instance.bossId = monster:getId()
	if instance.def.kind == "raid" then
		monster:registerEvent(INSTANCES.bossHealthEvent)
	end
	if boss.health and boss.health > 1 then
		monster:setMaxHealth(math.floor(monster:getMaxHealth() * boss.health))
		monster:addHealth(monster:getMaxHealth())
	end
	monster:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
	Instances.notify(instance, instance.def.name, string.format(instance.def.kind == "raid"
		and "%s despertou no centro da arena!" or "%s apareceu na última sala!", boss.species), "warning")
	Instances.changed(instance)
end

Instances.at = at
Instances.spawnBoss = spawnBoss

local function populate(instance)
	local def = instance.def
	if def.kind == "dungeon" or def.kind == "raid" then
		for i, group in ipairs(def.groups or {}) do
			local center = instance.template.groups[i]
			if center then
				for _, species in ipairs(group) do
					if spawn(instance, species, at(instance, center)) then
						instance.groupsLeft = instance.groupsLeft + 1
					end
				end
			end
		end
		if def.kind == "raid" then
			InstanceRaid.start(instance)
		elseif instance.groupsLeft == 0 then
			spawnBoss(instance)
		end
	else
		instance.spots = huntSpots(instance)
		if #instance.spots == 0 then
			return
		end
		for _, entry in ipairs(def.monsters or {}) do
			for _ = 1, entry.count do
				spawnHunt(instance, entry.species)
			end
		end
	end
end

-- ---------------------------------------------------------------- estado para o client

function Instances.status(instance)
	local def = instance.def
	local status = {
		id = def.id, name = def.name, kind = def.kind, remaining = math.max(0, instance.endsAt - os.time()),
		finished = instance.finished or false, players = 0,
	}
	for _ in pairs(instance.members) do
		status.players = status.players + 1
	end
	if def.kind == "dungeon" then
		local total = 0
		for _, group in ipairs(def.groups or {}) do
			total = total + #group
		end
		status.mobsTotal, status.mobsLeft = total, instance.groupsLeft
		status.boss = def.boss.species
		status.bossState = instance.finished and "dead" or (instance.bossId and "alive" or "waiting")
	elseif def.kind == "raid" then
		InstanceRaid.status(instance, status)
	else
		local alive = 0
		for _ in pairs(instance.monsters) do
			alive = alive + 1
		end
		status.alive = alive
	end
	return status
end

-- chamado quando algo muda lá dentro (creaturescripts/instances.lua manda o estado a cada membro online)
function Instances.changed(instance)
	if Instances.onChanged then
		Instances.onChanged(instance)
	end
end

-- ---------------------------------------------------------------- entrar, sair e fechar

local function placeAround(center, index)
	local offsets = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } }
	local offset = offsets[(index - 1) % #offsets + 1]
	return Position(center.x + offset[1], center.y + offset[2], center.z)
end

-- quem entra: o jogador sozinho ou, se for líder de party, os membros online perto dele. Devolve lista ou nil, erro.
function Instances.gather(player, def)
	local group = { player }
	if PartySystem and #PartySystem.getMembers(player, false) > 0 then
		if not PartySystem.isLeader(player) then
			return nil, "Só o líder da party pode abrir a instância."
		end
		local pos = player:getPosition()
		for _, member in ipairs(PartySystem.getMembers(player, true)) do
			if type(member) == "userdata" and member:getGuid() ~= player:getGuid() then
				local mpos = member:getPosition()
				if mpos.z == pos.z and pos:getDistance(mpos) <= INSTANCES.gatherRange then
					group[#group + 1] = member
				end
			end
		end
	end
	if #group > def.maxPlayers then
		return nil, string.format("Esta instância aceita até %d jogadores.", def.maxPlayers)
	end
	for _, member in ipairs(group) do
		if Instances.ofPlayer(member) then
			return nil, string.format("%s já está em uma instância.", member:getName())
		end
		if member:getLevel() < def.minLevel then
			return nil, string.format("%s precisa do nível %d.", member:getName(), def.minLevel)
		end
	end
	return group
end

function Instances.create(player, id)
	local def = Instances.getDef(id)
	local template = def and INSTANCE_TEMPLATES[def.template]
	if not template then
		return nil, "Instância desconhecida."
	end
	local group, err = Instances.gather(player, def)
	if not group then
		return nil, err
	end
	local slot = freeSlot()
	if not slot then
		return nil, "Todas as instâncias estão ocupadas. Tente de novo em alguns minutos."
	end

	local origin = slotOrigin(slot)
	local size = { x = template.to.x - template.from.x, y = template.to.y - template.from.y,
		z = template.to.z - template.from.z }
	local instance = {
		uid = Instances.nextUid, def = def, template = template, slot = slot,
		from = origin, to = Position(origin.x + size.x, origin.y + size.y, origin.z + size.z),
		members = {}, returns = {}, monsters = {}, groupsLeft = 0, warned = {}, respawns = {},
		endsAt = os.time() + def.duration,
	}
	Instances.nextUid = Instances.nextUid + 1

	local copied = Game.cloneArea(template.from, template.to, instance.from)
	if not copied or copied == 0 then
		return nil, "O modelo desta instância não existe no mapa."
	end
	Instances.active[instance.uid] = instance
	Instances.bySlot[slot] = instance.uid
	populate(instance)

	local entry = at(instance, template.entry)
	for i, member in ipairs(group) do
		local guid = member:getGuid()
		instance.members[guid] = true
		instance.returns[guid] = member:getPosition()
		Instances.byPlayer[guid] = instance.uid
		member:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
		member:teleportTo(placeAround(entry, i), false)
		Instances.applyDeathRule(member, instance)
		member:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
		member:sendToast(def.name, string.format("Você tem %d minutos.", math.floor(def.duration / 60)), "info")
	end
	Instances.changed(instance)
	return instance
end

-- morte sem perda de level/exp nas instâncias com safeDeath (dungeon e raid): o C++ só aplica a perda na morte com o
-- skillLoss ligado (Player::death). Os eventos onDeath rodam antes da perda (Creature::dropCorpse), então quem morre
-- lá dentro sai do grupo sem religar; ele volta ao login e o personagem é recriado com a perda ligada
function Instances.applyDeathRule(player, instance)
	player:setSkillLoss(not (instance and instance.def.safeDeath))
end

local function sendOut(player, instance)
	Instances.applyDeathRule(player, nil)
	local guid = player:getGuid()
	local back = instance.returns[guid]
	if not back or Instances.inReservedRegion(back) then
		back = player:getTown():getTemplePosition()
	end
	player:teleportTo(back, false)
	back:sendMagicEffect(CONST_ME_TELEPORT)
end

function Instances.close(instance, reason, icon)
	if not Instances.active[instance.uid] then
		return
	end
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player and inside(instance, player:getPosition()) then
			sendOut(player, instance)
			if reason then
				player:sendToast(instance.def.name, reason, icon or "info")
			end
		end
		Instances.byPlayer[guid] = nil
	end
	for cid in pairs(instance.monsters) do
		Instances.byMonster[cid] = nil
	end
	Instances.active[instance.uid] = nil
	Instances.bySlot[instance.slot] = nil
	instance.closed = true
	Game.clearArea(instance.from, instance.to)
	-- o client de quem estava dentro some com o painel da instância
	if Instances.onClosed then
		Instances.onClosed(instance)
	end
end

-- membro sai do grupo (pelo client, morte); o grupo vazio fecha a instância
function Instances.leave(player, teleport)
	local instance = Instances.ofPlayer(player)
	if not instance then
		return false
	end
	local guid = player:getGuid()
	if teleport and inside(instance, player:getPosition()) then
		sendOut(player, instance)
	end
	instance.members[guid] = nil
	instance.returns[guid] = nil
	Instances.byPlayer[guid] = nil
	-- quem saiu já não está no grupo: o aviso para o client dele (tirar o painel) vai à parte
	if Instances.onLeft then
		Instances.onLeft(player)
	end
	if next(instance.members) == nil then
		Instances.close(instance)
	else
		Instances.changed(instance)
	end
	return true
end

-- ---------------------------------------------------------------- mortes e tempo

function Instances.onMonsterDeath(cid)
	local uid = Instances.byMonster[cid]
	local instance = uid and Instances.active[uid]
	Instances.byMonster[cid] = nil
	if not instance then
		return
	end
	local species = instance.monsters[cid]
	instance.monsters[cid] = nil
	local def = instance.def

	if def.kind == "hunt" then
		instance.respawns[#instance.respawns + 1] = { at = os.time() + def.respawn, species = species }
		Instances.changed(instance)
		return
	end

	if cid == instance.bossId then
		instance.finished = true
		instance.shielded = false
		local rewards = {}
		for _, reward in ipairs(def.rewards or {}) do
			rewards[#rewards + 1] = string.format("%dx %s", reward.count, reward.name)
		end
		for _, player in ipairs(members(instance)) do
			if inside(instance, player:getPosition()) then
				for _, reward in ipairs(def.rewards or {}) do
					if not player:addItem(reward.id, reward.count, false) then
						local inbox = player:getInbox()
						if inbox then
							inbox:addItem(reward.id, reward.count, -1, FLAG_NOLIMIT)
						end
					end
				end
				player:sendToast(def.name, string.format("Boss derrotado! Recompensa: %s.", table.concat(rewards, ", ")),
					"success")
				-- task "boss" da Clãs (lib/pokemon_clan_tasks.lua)
				if ClanTasks then
					ClanTasks.addBoss(player)
				end
			end
		end
		-- dungeon concluída: o grupo sai sozinho (a recompensa já foi no aviso acima)
		addEvent(function()
			if Instances.active[instance.uid] == instance then
				Instances.close(instance)
			end
		end, INSTANCES.closeAfterBoss * 1000)
	else
		instance.groupsLeft = math.max(0, instance.groupsLeft - 1)
		if def.kind == "dungeon" and instance.groupsLeft == 0 and not instance.bossId then
			spawnBoss(instance)
		elseif def.kind == "raid" and instance.groupsLeft == 0 and not instance.bossId then
			Instances.notify(instance, def.name, "Caminho livre! Entre na arena para despertar o boss.", "info")
		end
	end
	Instances.changed(instance)
end

function Instances.think()
	local now = os.time()
	local expired = {}
	for _, instance in pairs(Instances.active) do
		-- monstro que sumiu sem morrer (capturado na esfera) conta como derrotado
		local gone = {}
		for cid in pairs(instance.monsters) do
			if not Creature(cid) and not (Pokemon and Pokemon.capturing and Pokemon.capturing[cid]) then
				gone[#gone + 1] = cid
			end
		end
		for _, cid in ipairs(gone) do
			Instances.onMonsterDeath(cid)
		end
		if instance.def.kind == "raid" then
			InstanceRaid.think(instance)
		end
		local remaining = instance.endsAt - now
		if remaining <= 0 then
			expired[#expired + 1] = instance
		else
			if not instance.finished then
				for _, seconds in ipairs(INSTANCES.warnAt) do
					if remaining <= seconds and not instance.warned[seconds] then
						instance.warned[seconds] = true
						Instances.notify(instance, instance.def.name, seconds >= 60
							and string.format("Faltam %d minutos.", math.floor(seconds / 60))
							or string.format("Faltam %d segundos.", seconds), "warning")
					end
				end
			end
			if #instance.respawns > 0 then
				local waiting = {}
				local spawned = false
				for _, entry in ipairs(instance.respawns) do
					if entry.at <= now and spawnHunt(instance, entry.species) then
						spawned = true
					else
						waiting[#waiting + 1] = entry
					end
				end
				instance.respawns = waiting
				if spawned then
					Instances.changed(instance)
				end
			end
		end
	end
	for _, instance in ipairs(expired) do
		Instances.close(instance, "O tempo da instância acabou.")
	end
end
