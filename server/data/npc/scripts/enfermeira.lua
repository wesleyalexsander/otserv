-- Enfermeira Joy: cura as criaturas do Domador (Centro Pokémon das cidades da Região Pokémon,
-- tools/mapgen/pokemon_region.py). Quem vende os itens é o Mercador.
-- usa as funcoes de esfera do Domador (carrega se o NPC subir antes dos scripts);
-- a criatura que esta fora e curada direto no summon e o ciclo do servidor grava a vida na esfera
if not Pokemon then
	dofile("data/scripts/lib/pokemon_data.lua")
	dofile("data/scripts/lib/pokemon.lua")
end

local keywordHandler = KeywordHandler:new()
local npcHandler = NpcHandler:new(keywordHandler)
NpcSystem.parseParameters(npcHandler)

function onCreatureAppear(cid)              npcHandler:onCreatureAppear(cid)            end
function onCreatureDisappear(cid)           npcHandler:onCreatureDisappear(cid)         end
function onCreatureSay(cid, type, msg)      npcHandler:onCreatureSay(cid, type, msg)    end
function onThink()                          npcHandler:onThink()                        end

-- as falas passam por Pokemon.latin1: o client desenha as mensagens em Latin-1 (os scripts são UTF-8)
npcHandler:setMessage(MESSAGE_GREET, Pokemon.latin1("Bem-vindo ao Centro Pokémon, |PLAYERNAME|! Quer que eu {cure} você e suas criaturas? O {pc} guarda os Pokémon que não cabem na equipe."))
npcHandler:setMessage(MESSAGE_FAREWELL, "Volte sempre!")

-- máquina de cura do Centro (lib/pokecenter_positions.lua, healMachineItems): na cura, as peças perto da enfermeira
-- trocam para o modelo com n pokébolas (animado) e depois de HEAL_SHOW ms voltam para a vazia
local HEAL_SHOW = 3500
local healToken = 0
local function showHealing(n)
	if not POKECENTER_POSITIONS then
		pcall(dofile, "data/scripts/lib/pokecenter_positions.lua")
	end
	local models = POKECENTER_POSITIONS and POKECENTER_POSITIONS.healMachineItems
	if not models or n <= 0 then
		return
	end
	local byId = {}
	for _, ids in pairs(models) do
		for _, id in ipairs(ids) do
			byId[id] = ids
		end
	end
	local center = Npc():getPosition()
	local found = {}
	for dx = -3, 3 do
		for dy = -3, 3 do
			local pos = Position(center.x + dx, center.y + dy, center.z)
			local tile = Tile(pos)
			for _, item in ipairs(tile and tile:getItems() or {}) do
				local ids = byId[item:getId()]
				if ids then
					item:transform(ids[math.min(n, 6) + 1])
					found[#found + 1] = pos
				end
			end
		end
	end
	if #found == 0 then
		return
	end
	healToken = healToken + 1
	local token = healToken
	addEvent(function()
		if token ~= healToken then
			return
		end
		for _, pos in ipairs(found) do
			local tile = Tile(pos)
			for _, item in ipairs(tile and tile:getItems() or {}) do
				local ids = byId[item:getId()]
				if ids then
					item:transform(ids[1])
				end
			end
		end
	end, HEAL_SHOW)
end

-- cura o treinador (vida e mana cheias, sem veneno, queimadura e lentidão) e todas as criaturas que ele carrega
local function heal(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	local player = Player(cid)
	player:addHealth(player:getMaxHealth() - player:getHealth())
	player:addMana(player:getMaxMana() - player:getMana())
	player:removeCondition(CONDITION_POISON)
	player:removeCondition(CONDITION_FIRE)
	player:removeCondition(CONDITION_PARALYZE)
	local count = 0
	for _, ball in ipairs(Pokemon.listBalls(player)) do
		local data = Pokemon.read(ball)
		if data then
			data.hp = 1
			data.mpUsed = 0
			Pokemon.write(ball, data)
			count = count + 1
		end
	end
	for _, summon in ipairs(player:getSummons()) do
		summon:addHealth(summon:getMaxHealth())
	end
	-- MP do Pokémon que está fora: o ciclo do Domador enche quando esta storage muda (lib/pokemon.lua, Pokemon.think)
	player:setStorageValue(POKEMON.mpRefillStorage, os.time())
	-- o NPC roda em outro ambiente Lua (não conhece a criatura que está fora): pede ao client para buscar a equipe de
	-- novo, e o Domador responde com as vidas curadas (Poke Inventário e barra de golpes)
	player:sendExtendedOpcode(POKEMON.opcode, '{"action":"refresh"}')
	player:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
	showHealing(count)
	if count == 0 then
		npcHandler:say(Pokemon.latin1("Pronto! Você está totalmente recuperado."), cid)
	else
		npcHandler:say(Pokemon.latin1("Pronto! Você e suas criaturas estão totalmente recuperados."), cid)
	end
	return true
end

-- PC Pokémon: o NPC roda em outro ambiente Lua, então só avisa o client (opcode do PC, creaturescripts/pokepc.lua) e o
-- client pede para abrir; o servidor confere a distância da Enfermeira Joy
local PC_OPCODE = 222
local function openPC(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	local player = Player(cid)
	player:sendExtendedOpcode(PC_OPCODE, '{"action":"openrequest"}')
	npcHandler:say(Pokemon.latin1("Aqui está o PC. Guarde ou retire seus Pokémon."), cid)
	return true
end

keywordHandler:addKeyword({ "pc" }, openPC)
keywordHandler:addKeyword({ "depot" }, openPC)
keywordHandler:addKeyword({ "cure" }, heal)
keywordHandler:addKeyword({ "curar" }, heal)
keywordHandler:addKeyword({ "heal" }, heal)

npcHandler:addModule(FocusModule:new())
