-- Raid (kind = "raid" em INSTANCES.list): o caminho até o boss tem Pokémon (groups) e trechos de trap (template.traps,
-- comportamento em def.traps). O boss só desperta com o caminho limpo (todos os Pokémon dos grupos derrotados) e alguém
-- do grupo dentro da arena; aí o anel 1 sqm para fora da arena é fechado com muro e só abre quando a instância acaba.
-- Toda trap marca os sqm antes de cair: no caminho, no burst e nas aleatórias é o triângulo de aviso e, passados telegraph ms,
-- vem o dano. Na faixa ("band") a marca é a espiral roxa, sem aviso e sem explosão: o desenho desce inteiro pela
-- arena e machuca quem pisa nela (uma fração da vida máxima de quem estiver em cima: jogadores e os Pokémon deles;
-- selvagens não).
-- Boss: a cada fase de vida (boss.phases, em % da vida) ele volta ao centro invulnerável e passivo (não ataca:
-- monster:setPassive, C++) e a arena solta ondas sorteadas (boss.mechanic): a faixa com buracos andando ("band") e os
-- anéis saindo do boss ("burst"). Acabadas as ondas, ele volta a lutar.
-- A morte do boss e a saída do grupo são as da dungeon (Instances.onMonsterDeath em lib/instances.lua).

InstanceRaid = {}

local function alive(instance)
	return Instances.active[instance.uid] == instance
end

local function rectTiles(instance, rect)
	local tiles = {}
	for x = rect.from.x, rect.to.x do
		for y = rect.from.y, rect.to.y do
			local pos = Instances.at(instance, { x = x, y = y })
			local tile = Tile(pos)
			if tile and tile:isWalkable() then
				tiles[#tiles + 1] = pos
			end
		end
	end
	return tiles
end

local function hits(creature)
	if creature:isPlayer() then
		return true
	end
	local master = creature:getMaster()
	return master ~= nil and master:isPlayer()
end

-- dano das traps: uma fração sorteada da vida máxima (damage = { mínimo, máximo }, ex. 25% a 30%), sem elemento e sem
-- resistência (COMBAT_UNDEFINEDDAMAGE; o cálculo dos Pokémon não mexe nele) e com o número em preto (black no
-- doTargetCombat, C++). Pega jogadores e os Pokémon deles
local function trapDamage(creature, fraction)
	if type(fraction) == "table" then
		fraction = fraction[1] + math.random() * (fraction[2] - fraction[1])
	end
	local damage = math.max(1, math.floor(creature:getMaxHealth() * fraction))
	doTargetCombatHealth(0, creature, COMBAT_UNDEFINEDDAMAGE, -damage, -damage, CONST_ME_NONE, ORIGIN_SPELL, false,
		false, true, true)
end

local function damageTiles(positions, cfg)
	for _, pos in ipairs(positions) do
		pos:sendMagicEffect(cfg.hitEffect)
		local tile = Tile(pos)
		for _, creature in ipairs(tile and tile:getCreatures() or {}) do
			if hits(creature) then
				trapDamage(creature, cfg.damage)
			end
		end
	end
end

-- marca fixa nos sqm durante cfg.telegraph ms (o efeito é repetido a cada cfg.markEvery ms, parecendo uma marca
-- parada no chão) e depois o dano
local MARK_EVERY = 300
local FALL_FROM = { -3, -6 } -- de onde a pedra das traps aleatórias sai (sqm em relação ao alvo: em cima e à esquerda)

local function strike(instance, positions, cfg)
	if #positions == 0 then
		return
	end
	-- o aviso repete a cada ciclo do efeito (effectCycle), para não sobrepor a animação dele mesmo
	local every = cfg.markEvery or INSTANCES.effectCycle[cfg.warnEffect] or MARK_EVERY
	for elapsed = 0, cfg.telegraph - 1, every do
		addEvent(function()
			if alive(instance) then
				for _, pos in ipairs(positions) do
					pos:sendMagicEffect(cfg.warnEffect)
				end
			end
		end, elapsed)
	end
	if cfg.fallMissile then
		-- pedra caindo do céu em cada sqm: o projétil sai do alto (FALL_FROM) e chega no chão no instante do dano. O
		-- client leva 150 * raiz(distância em sqm) ms para o projétil chegar (Missile::setPath); cada sqm tem um atraso
		-- sorteado de até fallJitter ms para parecer uma chuva, não todas juntas
		local dx, dy = FALL_FROM[1], FALL_FROM[2]
		local travel = math.floor(150 * math.sqrt(math.sqrt(dx * dx + dy * dy)))
		for _, pos in ipairs(positions) do
			local jitter = math.random(0, cfg.fallJitter or 0)
			addEvent(function()
				if alive(instance) then
					Position(pos.x + dx, pos.y + dy, pos.z):sendDistanceEffect(pos, cfg.fallMissile)
				end
			end, math.max(0, cfg.telegraph - travel + jitter))
			addEvent(function()
				if alive(instance) then
					damageTiles({ pos }, cfg)
				end
			end, cfg.telegraph + jitter)
		end
		return
	end
	addEvent(function()
		if not alive(instance) then
			return
		end
		damageTiles(positions, cfg)
	end, cfg.telegraph)
end

local function playerNear(instance, center, range)
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player then
			local pos = player:getPosition()
			if pos.z == center.z and center:getDistance(pos) <= range then
				return true
			end
		end
	end
	return false
end

-- ---------------------------------------------------------------- traps do caminho

local function trapLoop(instance, trap, tick)
	-- arena fechada (instance.gate): ninguém passa mais pelo caminho, então as traps dele param de vez (menos efeito
	-- para o client de quem está lutando perto do corredor)
	if not alive(instance) or instance.gate then
		return
	end
	if playerNear(instance, trap.center, 12) then
		local positions = trap.tiles
		if trap.cfg.pattern == "stripes" then
			-- metade das colunas por vez, alternando: dá para passar no tempo certo
			positions = {}
			for _, pos in ipairs(trap.tiles) do
				if (pos.x - trap.from.x) % 2 == tick % 2 then
					positions[#positions + 1] = pos
				end
			end
		end
		strike(instance, positions, trap.strike)
	end
	addEvent(function() trapLoop(instance, trap, tick + 1) end, trap.cfg.interval)
end

function InstanceRaid.start(instance)
	local def = instance.def
	instance.phase = 0
	instance.arenaTiles = rectTiles(instance, instance.template.arena)
	for i, rect in ipairs(instance.template.traps or {}) do
		local cfg = def.traps and def.traps[i]
		if cfg then
			local from = Instances.at(instance, rect.from)
			local to = Instances.at(instance, rect.to)
			local trap = {
				cfg = cfg, from = from, tiles = rectTiles(instance, rect),
				center = Position(math.floor((from.x + to.x) / 2), math.floor((from.y + to.y) / 2), from.z),
				strike = {
					telegraph = cfg.telegraph or def.trap.telegraph, damage = cfg.damage or def.trap.damage,
					warnEffect = def.trap.warnEffect, hitEffect = def.trap.hitEffect,
				},
			}
			addEvent(function() trapLoop(instance, trap, 0) end, 1000 + i * 300)
		end
	end
end

-- ---------------------------------------------------------------- portão da arena

local GATE_ITEM = 1498 -- magic wall sem prazo: fecha a saída da arena enquanto o boss está vivo

-- o muro fica 1 sqm para fora da arena, em todo o redor: cada sqm andável desse anel (a saída para o corredor) é
-- fechado, então não sobra passagem nem na diagonal
local function gateTiles(instance)
	local arena = instance.template.arena
	local tiles = {}
	for x = arena.from.x - 1, arena.to.x + 1 do
		for y = arena.from.y - 1, arena.to.y + 1 do
			local ring = x < arena.from.x or x > arena.to.x or y < arena.from.y or y > arena.to.y
			if ring then
				local pos = Instances.at(instance, { x = x, y = y })
				local tile = Tile(pos)
				if tile and tile:isWalkable() then
					tiles[#tiles + 1] = pos
				end
			end
		end
	end
	return tiles
end

-- mecânica do boss

local function insideArena(instance, pos)
	local from = Instances.at(instance, instance.template.arena.from)
	local to = Instances.at(instance, instance.template.arena.to)
	return pos.z == from.z and pos.x >= from.x and pos.x <= to.x and pos.y >= from.y and pos.y <= to.y
end

-- faixa: um desenho de bandDepth fileiras de espirais roxas (sem aviso e sem explosão) é sorteado UMA vez e desce
-- inteiro pela arena, 1 fileira a cada bandStep ms (bandDirections: só de cima para baixo na cratera), entrando pela
-- borda e sumindo ao sair pela outra ponta. Em cada fileira uns sqm são marcados (bandDensity) e há bandMinHoles
-- buracos que mudam no máximo 1 sqm de lado de uma fileira para a outra. Pisar numa marca dá o dano na hora; a marca
-- que chega debaixo de alguém dá bandGrace ms para ele sair (hazardLoop)
local BAND_DIRECTIONS = { "down", "up", "right", "left" }

local function posKey(pos)
	return pos.x .. ":" .. pos.y .. ":" .. pos.z
end

-- dano da faixa:
--   * pisar numa espiral que já estava no chão: dano na hora;
--   * a espiral aparecer debaixo de quem já estava no sqm: o dano só vem depois de bandGrace ms. Quem tiver o reflexo de
--     sair antes disso não leva nada;
--   * parado na mesma espiral não leva de novo; passar para outra espiral conta outra vez.
-- Confere jogadores do grupo e os Pokémon deles a cada bandCheck ms, enquanto houver espiral no chão
local function hazardVictims(instance)
	local list = {}
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player then
			list[#list + 1] = player
			for _, summon in ipairs(player:getSummons()) do
				list[#list + 1] = summon
			end
		end
	end
	return list
end

local function hazardLoop(instance, mechanic)
	if not alive(instance) or not next(instance.hazard) then
		instance.hazardRunning = false
		instance.hazardOn = {}
		instance.hazardLast = {}
		return
	end
	instance.hazardOn = instance.hazardOn or {} -- [cid] = { key, since, hit }: a espiral em que está
	instance.hazardLast = instance.hazardLast or {} -- [cid] = sqm na conferência anterior
	local now = os.mtime()
	local seen = {}
	for _, creature in ipairs(hazardVictims(instance)) do
		local cid = creature:getId()
		local key = posKey(creature:getPosition())
		seen[cid] = true
		local entry = instance.hazardOn[cid]
		if instance.hazard[key] then
			if not entry or entry.key ~= key then
				-- já estava neste sqm (ou é a 1ª conferência): a espiral chegou nele, tem a janela de reação
				local arrived = instance.hazardLast[cid] == nil or instance.hazardLast[cid] == key
				entry = { key = key, since = now, hit = false }
				instance.hazardOn[cid] = entry
				if not arrived then
					entry.hit = true
					trapDamage(creature, mechanic.bandDamage)
				end
			end
			if not entry.hit and now - entry.since >= mechanic.bandGrace then
				entry.hit = true
				trapDamage(creature, mechanic.bandDamage)
			end
		else
			instance.hazardOn[cid] = nil
		end
		instance.hazardLast[cid] = key
	end
	for cid in pairs(instance.hazardOn) do
		if not seen[cid] then
			instance.hazardOn[cid] = nil
		end
	end
	for cid in pairs(instance.hazardLast) do
		if not seen[cid] then
			instance.hazardLast[cid] = nil
		end
	end
	addEvent(function() hazardLoop(instance, mechanic) end, mechanic.bandCheck)
end

local function band(instance, cfg, mechanic)
	local center = Instances.at(instance, instance.template.boss)
	local directions = mechanic.bandDirections or BAND_DIRECTIONS
	local direction = directions[math.random(#directions)]
	local vertical = direction == "down" or direction == "up" -- fileiras horizontais andando na vertical
	-- sqm da arena por (along, across): along é o eixo em que a faixa anda, across o da fileira
	local grid, alongs = {}, {}
	local across0, across1
	for _, pos in ipairs(instance.arenaTiles) do
		local along, across = vertical and pos.y or pos.x, vertical and pos.x or pos.y
		if not grid[along] then
			grid[along] = {}
			alongs[#alongs + 1] = along
		end
		grid[along][across] = pos
		across0 = math.min(across0 or across, across)
		across1 = math.max(across1 or across, across)
	end
	table.sort(alongs, function(x, y)
		if direction == "up" or direction == "left" then
			return x > y
		end
		return x < y
	end)

	-- o desenho: bandDepth fileiras sorteadas UMA vez; os bandMinHoles buracos mudam no máximo 1 sqm de lado de uma
	-- fileira para a outra (caminhos que dá para acompanhar)
	local holes = {}
	for i = 1, mechanic.bandMinHoles do
		holes[i] = math.random(across0, across1)
	end
	local pattern = {}
	for row = 1, mechanic.bandDepth do
		local free = {}
		for i, hole in ipairs(holes) do
			if row > 1 then
				hole = math.max(across0, math.min(across1, hole + math.random(-1, 1)))
				holes[i] = hole
			end
			free[hole] = true
		end
		local marked = {}
		for across = across0, across1 do
			if not free[across] and math.random() < mechanic.bandDensity then
				marked[#marked + 1] = across
			end
		end
		pattern[row] = marked
	end

	-- o desenho desce inteiro, 1 fileira por passo: a fileira 1 vai na frente (em alongs[step]) e a fileira r em
	-- alongs[step - r + 1]. A cada passo as marcas viram as do desenho na posição nova e todas as espirais são mandadas
	-- juntas; bandStep é o tempo da animação da espiral, então cada uma some na hora em que o desenho sai do sqm
	instance.hazard = instance.hazard or {}
	local current = {}
	local steps = #alongs + mechanic.bandDepth
	for step = 1, steps do
		addEvent(function()
			if not alive(instance) then
				return
			end
			local wanted = {}
			for row = 1, mechanic.bandDepth do
				local along = alongs[step - row + 1]
				if along then
					for _, across in ipairs(pattern[row]) do
						local pos = grid[along][across]
						if pos and pos ~= center then
							wanted[posKey(pos)] = pos
						end
					end
				end
			end
			for key in pairs(current) do
				if not wanted[key] then
					instance.hazard[key] = nil
				end
			end
			for key, pos in pairs(wanted) do
				instance.hazard[key] = pos
				pos:sendMagicEffect(mechanic.bandEffect)
			end
			current = wanted
			if not instance.hazardRunning and next(instance.hazard) then
				instance.hazardRunning = true
				hazardLoop(instance, mechanic)
			end
		end, (step - 1) * mechanic.bandStep)
	end
end

-- explosão do centro: anéis de trap saem do boss até os cantos, 1 sqm por vez (burstStep ms), sem buraco. Para
-- escapar o jogador pisa no anel de dentro logo depois que ele caiu e antes do anel dele cair
local function burst(instance, cfg, mechanic)
	local center = Instances.at(instance, instance.template.boss)
	local rings = {}
	local maxRing = 0
	for _, pos in ipairs(instance.arenaTiles) do
		local ring = math.max(math.abs(pos.x - center.x), math.abs(pos.y - center.y))
		if ring > 0 then
			rings[ring] = rings[ring] or {}
			table.insert(rings[ring], pos)
			maxRing = math.max(maxRing, ring)
		end
	end
	local ringCfg = { telegraph = mechanic.burstTelegraph, damage = cfg.damage, warnEffect = cfg.warnEffect,
		hitEffect = cfg.hitEffect }
	for ring = 1, maxRing do
		addEvent(function()
			if alive(instance) and instance.shielded then
				strike(instance, rings[ring], ringCfg)
			end
		end, (ring - 1) * mechanic.burstStep)
	end
end

-- traps aleatórias: uns sqm da arena sorteados (randomDensity), com a marca de aviso e, depois de randomTelegraph ms,
-- uma pedra caindo do céu em cada um (randomMissile) junto com o dano
local function randomTraps(instance, cfg, mechanic)
	local center = Instances.at(instance, instance.template.boss)
	local positions = {}
	for _, pos in ipairs(instance.arenaTiles) do
		if pos ~= center and math.random() < mechanic.randomDensity then
			positions[#positions + 1] = pos
		end
	end
	strike(instance, positions, { telegraph = mechanic.randomTelegraph, damage = cfg.damage,
		warnEffect = cfg.warnEffect, hitEffect = mechanic.randomHitEffect or cfg.hitEffect,
		fallMissile = mechanic.randomMissile, fallJitter = mechanic.randomJitter })
end

-- quanto cada onda dura (ms) até o último dano, para a próxima só começar depois
local function waveDuration(instance, name, mechanic)
	local arena = instance.template.arena
	local width, height = arena.to.x - arena.from.x, arena.to.y - arena.from.y
	if name == "band" then
		return (math.max(width, height) + 1 + mechanic.bandDepth) * mechanic.bandStep
	elseif name == "random" then
		return mechanic.randomTelegraph
	elseif name == "burst" then
		return math.ceil(math.max(width, height) / 2) * mechanic.burstStep + mechanic.burstTelegraph
	end
	return 0
end

local function endMechanic(instance)
	if not alive(instance) or not instance.shielded then
		return
	end
	instance.shielded = false
	local boss = Monster(instance.bossId)
	if boss then
		boss:setPassive(false)
		boss:setHoldPosition(false)
		boss:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
		Instances.notify(instance, instance.def.name, string.format("%s voltou a lutar!", instance.def.boss.species), "info")
	end
	Instances.changed(instance)
end

local function startMechanic(instance)
	local def = instance.def
	local mechanic = def.boss.mechanic
	local boss = Monster(instance.bossId)
	if not boss then
		return
	end
	local center = Instances.at(instance, instance.template.boss)
	boss:setPassive(true)
	boss:setHoldPosition(true)
	if boss:getPosition() ~= center then
		boss:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
		boss:teleportTo(center, true)
	end
	center:sendMagicEffect(CONST_ME_TELEPORT)
	Instances.notify(instance, def.name, string.format("%s está invulnerável no centro! Desvie das armadilhas.",
		def.boss.species), "warning")

	local waves = mechanic.waves[instance.phase] or mechanic.waves[#mechanic.waves]
	local cfg = { damage = mechanic.damage, warnEffect = mechanic.warnEffect,
		hitEffect = mechanic.hitEffect }
	-- cada onda sorteia um dos padrões (band, burst, random); a próxima só começa depois da anterior acabar
	local at = 1500 -- tempo para o grupo ver o boss voltar ao centro antes da 1ª onda
	for wave = 1, waves do
		local name = mechanic.patterns[math.random(#mechanic.patterns)]
		local duration = waveDuration(instance, name, mechanic)
		addEvent(function()
			if alive(instance) and instance.shielded then
				if name == "band" then
					band(instance, cfg, mechanic)
				elseif name == "burst" then
					burst(instance, cfg, mechanic)
				elseif name == "random" then
					randomTraps(instance, cfg, mechanic)
				end
			end
		end, at)
		at = at + math.max(mechanic.interval, duration + mechanic.pause)
	end
	addEvent(function() endMechanic(instance) end, at - mechanic.pause + 800)
	Instances.changed(instance)
end

-- onHealthChange do boss (creaturescripts/instances.lua): invulnerável na mecânica; ao cruzar uma fase, a vida para
-- exatamente nela e a mecânica começa
function InstanceRaid.onBossHealth(creature, primaryDamage, primaryType, secondaryDamage, secondaryType)
	local uid = Instances.byMonster[creature:getId()]
	local instance = uid and Instances.active[uid]
	if not instance or instance.def.kind ~= "raid" or creature:getId() ~= instance.bossId
			or primaryType == COMBAT_HEALING then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	if instance.shielded then
		creature:getPosition():sendMagicEffect(CONST_ME_BLOCKHIT)
		return 0, primaryType, 0, secondaryType
	end
	local percent = instance.def.boss.phases[instance.phase + 1]
	if not percent then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	-- o dano chega negativo neste servidor (pode vir positivo em outro caminho): a conta é no valor absoluto e volta
	-- com o mesmo sinal
	local primarySign = primaryDamage < 0 and -1 or 1
	local secondarySign = secondaryDamage < 0 and -1 or 1
	local primaryAbs, secondaryAbs = math.abs(primaryDamage), math.abs(secondaryDamage)
	local threshold = math.ceil(creature:getMaxHealth() * percent / 100)
	local health = creature:getHealth()
	if health - primaryAbs - secondaryAbs > threshold then
		return primaryDamage, primaryType, secondaryDamage, secondaryType
	end
	local allowed = math.max(0, health - threshold)
	primaryAbs = math.min(primaryAbs, allowed)
	secondaryAbs = math.max(0, math.min(secondaryAbs, allowed - primaryAbs))
	primaryDamage, secondaryDamage = primaryAbs * primarySign, secondaryAbs * secondarySign
	instance.phase = instance.phase + 1
	instance.shielded = true
	-- teleporte e ondas fora do meio do combate
	addEvent(function()
		if alive(instance) then
			startMechanic(instance)
		end
	end, 0)
	return primaryDamage, primaryType, secondaryDamage, secondaryType
end

-- boss invulnerável não mira ninguém (Creature:onTargetCombat, scripts/pokemon/pokemon.lua)
function InstanceRaid.isShielded(creature)
	local uid = Instances.byMonster[creature:getId()]
	local instance = uid and Instances.active[uid]
	return instance ~= nil and instance.shielded == true and creature:getId() == instance.bossId
end

-- a cada segundo (Instances.think): o boss aparece quando o caminho está limpo e alguém entra na arena; escudo
-- visível enquanto dura
-- leva a criatura para o sqm livre (sem criatura) da arena mais perto de "near"
local function pullInside(instance, creature, near)
	local center = Instances.at(instance, instance.template.boss)
	local best, bestDistance
	for _, pos in ipairs(instance.arenaTiles) do
		local tile = Tile(pos)
		if pos ~= center and tile and tile:isWalkable() and not tile:getTopCreature()
				and not tile:getItemById(GATE_ITEM) then
			local distance = near:getDistance(pos)
			if not bestDistance or distance < bestDistance then
				best, bestDistance = pos, distance
			end
		end
	end
	if best then
		creature:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
		creature:teleportTo(best, true)
		best:sendMagicEffect(CONST_ME_TELEPORT)
	end
end

-- muro no anel em volta da arena: onde faltar (alguém estava em cima quando fechou), quem está em cima (jogador ou
-- Pokémon dele) vai para dentro da arena e o muro é colocado. Roda ao fechar e a cada segundo enquanto o boss vive
local function ensureGate(instance)
	for _, pos in ipairs(instance.gate or {}) do
		local tile = Tile(pos)
		if tile and not tile:getItemById(GATE_ITEM) then
			for _, creature in ipairs(tile:getCreatures() or {}) do
				if hits(creature) then
					pullInside(instance, creature, pos)
				end
			end
			if not tile:getTopCreature() then
				Game.createItem(GATE_ITEM, 1, pos)
			end
		end
	end
end

-- membros do grupo que estão fora da arena (ou em cima do anel) vão para dentro
local function pullMembers(instance)
	local near = instance.gate and instance.gate[math.ceil(#instance.gate / 2)]
		or Instances.at(instance, instance.template.boss)
	for guid in pairs(instance.members) do
		local player = Player(guid)
		if player and not insideArena(instance, player:getPosition()) then
			pullInside(instance, player, near)
		end
	end
end

-- fecha a saída da arena: o anel 1 sqm para fora dela vira muro
local function closeGate(instance)
	instance.gate = gateTiles(instance)
	pullMembers(instance)
	ensureGate(instance)
	Instances.notify(instance, instance.def.name, "A arena foi fechada! Só sai quem derrotar o boss.", "warning")
end

function InstanceRaid.think(instance)
	-- o boss só desperta com o caminho limpo (todos os Pokémon dos grupos derrotados) e alguém dentro da arena
	if not instance.bossId and not instance.finished and instance.groupsLeft == 0 then
		for guid in pairs(instance.members) do
			local player = Player(guid)
			if player and insideArena(instance, player:getPosition()) then
				Instances.spawnBoss(instance)
				closeGate(instance)
				break
			end
		end
	else
		if instance.gate and not instance.finished then
			pullMembers(instance)
			ensureGate(instance)
		end
		if instance.shielded then
			local boss = Creature(instance.bossId)
			if boss then
				boss:getPosition():sendMagicEffect(instance.def.boss.mechanic.shieldEffect)
			end
		end
	end
end

function InstanceRaid.status(instance, status)
	local def = instance.def
	status.boss = def.boss.species
	status.bossState = instance.finished and "dead" or (instance.bossId and "alive" or "waiting")
	status.phase = (instance.phase or 0) + 1
	status.phases = #def.boss.phases + 1
	local total = 0
	for _, group in ipairs(def.groups or {}) do
		total = total + #group
	end
	status.mobsTotal, status.mobsLeft = total, instance.groupsLeft
	status.shielded = instance.shielded or false
end
