-- Atlas do mapa grande (client: modules/game_minimap, Ctrl+M): os locais (as cidades do mapa: o Centro e o centro de
-- cada geração) e as hunts (um Pokémon por área, no centro dela), para a lista de locais, a busca de Pokémon e as
-- marcas no mapa.
-- As hunts vêm do arquivo de spawns do mapa (lido uma vez; só os que têm Pokémon). Spawns vizinhos com o mesmo
-- Pokémon principal (até MINIMAP_RADAR.groupDistance sqm do primeiro do grupo) viram uma hunt só, no centro do grupo.
-- Protocolo: opcode estendido MINIMAP_RADAR.opcode com JSON.
--   client -> servidor: {"action":"portals"} -> {"action":"portals","list":[{"x":n,"y":n,"z":n,"t":texto},...]}
--                       (o texto que o client escreve em cima de cada portal; data/scripts/lib/map_portals.lua)
--   client -> servidor: {"action":"atlas"}
--   servidor -> client: {"action":"atlas","part":n,"last":bool,"towns":[{"n":nome,"x":n,"y":n,"z":n},...],
--                        "hunts":[{"n":nome,"d":número da Pokédex,"l":lookType,"x":n,"y":n,"z":n},...]}
--   (em partes de até MINIMAP_RADAR.partBytes: o TFS não manda texto com mais de 8192 bytes e, maior que isso, o
--   client recebe o opcode vazio; os locais vão na parte 1, que também limpa o atlas no client)

local MINIMAP_RADAR = {
	opcode = 219,
	spawnFile = "data/world/forgotten-spawn.xml",
	cooldown = 2000, -- ms entre pedidos do mesmo jogador
	-- tamanho máximo das hunts de cada parte: o TFS não manda texto com mais de 8192 bytes (NetworkMessage::addString
	-- recusa e o client recebe o opcode vazio); sobra espaço para os locais (parte 1) e o resto do JSON
	partBytes = 6000,
	partDelay = 100, -- ms entre uma parte e a próxima (cada uma num pacote)
	groupDistance = 30, -- spawns do mesmo Pokémon até esta distância viram uma hunt só
}

local lastRequest = {}
local hunts = nil -- { {x, y, z, look, name, dex}, ... }

local function loadHunts()
	if hunts then
		return hunts
	end
	hunts = {}
	local file = io.open(MINIMAP_RADAR.spawnFile, "rb")
	if not file then
		return hunts
	end
	local content = file:read("*a")
	file:close()
	local looks = {}
	for head, body in content:gmatch("<spawn ([^>]*)>(.-)</spawn>") do
		local x = tonumber(head:match('centerx="(%d+)"'))
		local y = tonumber(head:match('centery="(%d+)"'))
		local z = tonumber(head:match('centerz="(%d+)"'))
		local count, order = {}, {}
		for name in body:gmatch('<monster name="([^"]+)"') do
			local species = POKEMON_SPECIES[name:lower()]
			if species and species.pokemon then
				if not count[name] then
					order[#order + 1] = name
				end
				count[name] = (count[name] or 0) + 1
			end
		end
		if x and y and z and #order > 0 then
			-- o Pokémon da hunt é o que mais aparece no spawn
			local main = order[1]
			for _, name in ipairs(order) do
				if count[name] > count[main] then
					main = name
				end
			end
			if looks[main] == nil then
				local mtype = MonsterType(main)
				looks[main] = mtype and mtype:outfit().lookType or 0
			end
			-- junta no grupo do mesmo Pokémon que estiver perto (o centro do grupo é a média dos spawns)
			local group
			for _, other in ipairs(hunts) do
				if other.name == main and other.z == z and math.abs(other.firstX - x) <= MINIMAP_RADAR.groupDistance
						and math.abs(other.firstY - y) <= MINIMAP_RADAR.groupDistance then
					group = other
					break
				end
			end
			if group then
				group.sumX, group.sumY, group.count = group.sumX + x, group.sumY + y, group.count + 1
				group.x = math.floor(group.sumX / group.count + 0.5)
				group.y = math.floor(group.sumY / group.count + 0.5)
			else
				local species = POKEMON_SPECIES[main:lower()]
				hunts[#hunts + 1] = { x = x, y = y, z = z, look = looks[main], name = main, dex = species.dex or 0,
					firstX = x, firstY = y, sumX = x, sumY = y, count = 1 }
			end
		end
	end
	return hunts
end

local opcodeEvent = CreatureEvent("MinimapRadarOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= MINIMAP_RADAR.opcode then
		return
	end
	-- portais: o texto que aparece em cima de cada um (data/scripts/lib/map_portals.lua)
	if buffer:find('"action"%s*:%s*"portals"') then
		local list = {}
		for _, portal in ipairs(MAP_PORTALS or {}) do
			list[#list + 1] = { x = portal.x, y = portal.y, z = portal.z, t = portal.text }
		end
		player:sendExtendedOpcode(MINIMAP_RADAR.opcode, Pokemon.encode({ action = "portals", list = list }))
		return
	end
	local now = os.mtime()
	local guid = player:getGuid()
	if lastRequest[guid] and now - lastRequest[guid] < MINIMAP_RADAR.cooldown then
		return
	end
	lastRequest[guid] = now

	local towns = {}
	for _, town in ipairs(Game.getTowns()) do
		local pos = town:getTemplePosition()
		towns[#towns + 1] = { id = town:getId(), n = town:getName(), x = pos.x, y = pos.y, z = pos.z }
	end
	table.sort(towns, function(a, b) return a.id < b.id end)

	-- cada parte sai com um intervalo: partes mandadas juntas caem no mesmo pacote de saída do TFS e, passando de
	-- ~24 KB somados, a que não coube chega vazia no client
	local playerId = player:getId()
	local part, list, size = 1, {}, 0
	local function flush(last)
		local buffer = Pokemon.encode({ action = "atlas", part = part, last = last, towns = part == 1 and towns or {},
			hunts = list })
		addEvent(function()
			local target = Player(playerId)
			if target then
				target:sendExtendedOpcode(MINIMAP_RADAR.opcode, buffer)
			end
		end, (part - 1) * MINIMAP_RADAR.partDelay)
		part, list, size = part + 1, {}, 0
	end
	for _, hunt in ipairs(loadHunts()) do
		if hunt.look > 0 then
			local entry = { n = hunt.name, d = hunt.dex, l = hunt.look, x = hunt.x, y = hunt.y, z = hunt.z }
			local bytes = #Pokemon.encode(entry) + 1
			if size + bytes > MINIMAP_RADAR.partBytes then
				flush(false)
			end
			list[#list + 1] = entry
			size = size + bytes
		end
	end
	flush(true)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("MinimapRadarLogin")

function loginEvent.onLogin(player)
	player:registerEvent("MinimapRadarOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("MinimapRadarLogout")

function logoutEvent.onLogout(player)
	lastRequest[player:getGuid()] = nil
	return true
end

logoutEvent:register()
