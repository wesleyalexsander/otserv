-- Professor Burst Unlimited (laboratório inicial, tools/mapgen/laboratorio.py): todo personagem novo começa no
-- laboratório e escolhe aqui um dos iniciais de Kanto. Depois da escolha o professor leva o jogador ao Centro.
-- O NPC roda em outro ambiente Lua: carrega as funções de esfera do Pokémon e pede ao client para buscar a equipe de
-- novo (o Pokémon aparece no Poke Inventário). Quem manda o personagem novo para cá é creaturescripts/starter_lab.lua.
if not Pokemon then
	dofile("data/scripts/lib/pokemon_data.lua")
	dofile("data/scripts/lib/pokemon.lua")
end
if not Pokemon.giveBall then
	dofile("data/scripts/lib/pokemon_pc.lua")
end
if not Player.sendToast then
	dofile("data/scripts/lib/toast.lua")
end

local STARTER = {
	storage = 47700, -- 1 = já escolheu o inicial
	level = 5,
	ball = "simples", -- Poké Ball
	town = 1, -- Centro: para onde o professor leva o jogador depois da escolha
	choices = { "bulbasaur", "charmander", "squirtle" },
}

local keywordHandler = KeywordHandler:new()
local npcHandler = NpcHandler:new(keywordHandler)
NpcSystem.parseParameters(npcHandler)

function onCreatureAppear(cid)              npcHandler:onCreatureAppear(cid)            end
function onCreatureDisappear(cid)           npcHandler:onCreatureDisappear(cid)         end
function onCreatureSay(cid, type, msg)      npcHandler:onCreatureSay(cid, type, msg)    end
function onThink()                          npcHandler:onThink()                        end

local chosen = {} -- [cid] = espécie escolhida, esperando o {sim}

local function say(cid, text)
	npcHandler:say(Pokemon.latin1(text), cid)
end

local function hasStarter(player)
	return player:getStorageValue(STARTER.storage) == 1
end

-- leva ao Centro (cidade STARTER.town) e passa a ser a cidade do jogador
local function sendToCenter(cid)
	local player = Player(cid)
	local town = Town(STARTER.town)
	if not player or not town then
		return
	end
	player:setTown(town)
	player:getPosition():sendMagicEffect(CONST_ME_TELEPORT)
	player:teleportTo(town:getTemplePosition())
	town:getTemplePosition():sendMagicEffect(CONST_ME_TELEPORT)
end

npcHandler:setCallback(CALLBACK_GREET, function(cid)
	local player = Player(cid)
	if hasStarter(player) then
		say(cid, string.format("Olá de novo, %s! Seu Pokémon já está com você. Quer ir para o {centro}?", player:getName()))
	else
		say(cid, string.format("Olá, %s! Eu sou o Professor Burst Unlimited. Todo treinador começa com um Pokémon: "
			.. "escolha o seu. {bulbasaur}, {charmander} ou {squirtle}?", player:getName()))
	end
	npcHandler:addFocus(cid)
	return false
end)

local DESCRIPTIONS = {
	bulbasaur = "Bulbasaur, do tipo planta e veneno: resistente e paciente",
	charmander = "Charmander, do tipo fogo: forte no ataque",
	squirtle = "Squirtle, do tipo água: firme na defesa",
}

local function pick(species)
	return function(cid, message, keywords, parameters, node)
		if not npcHandler:isFocused(cid) then
			return false
		end
		if hasStarter(Player(cid)) then
			say(cid, "Você já tem o seu inicial. Quer ir para o {centro}?")
			return true
		end
		chosen[cid] = species
		say(cid, string.format("%s. É esse o seu primeiro Pokémon? {sim} ou {nao}", DESCRIPTIONS[species]))
		return true
	end
end

local function confirm(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	local player = Player(cid)
	local species = chosen[cid]
	if not species then
		say(cid, "Escolha primeiro: {bulbasaur}, {charmander} ou {squirtle}?")
		return true
	end
	chosen[cid] = nil
	if hasStarter(player) then
		return true
	end
	local ball = Pokemon.ballByKey(STARTER.ball)
	local data = ball and Pokemon.newCreature(species, STARTER.level, ball.id, player:getName())
	local item = data and Pokemon.giveBall(player, ball.filled, data)
	if not item then
		say(cid, "Algo deu errado ao preparar a esfera. Tente de novo.")
		return true
	end
	player:setStorageValue(STARTER.storage, 1)
	-- o Pokémon aparece no Poke Inventário: o client pede a equipe de novo ao Pokémon (outro ambiente Lua)
	player:sendExtendedOpcode(POKEMON.opcode, '{"action":"refresh"}')
	player:getPosition():sendMagicEffect(CONST_ME_FIREWORK_YELLOW)
	local name = Pokemon.speciesName(species)
	player:sendToast("Seu primeiro Pokémon!", string.format("%s está na sua Poké Ball. Boa jornada!", name), "success")
	say(cid, string.format("Ótima escolha! Cuide bem do %s. Agora vou te levar para o Centro. Boa jornada!", name))
	local playerId = player:getId()
	addEvent(sendToCenter, 3000, playerId)
	return true
end

local function decline(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	chosen[cid] = nil
	say(cid, "Sem pressa. {bulbasaur}, {charmander} ou {squirtle}?")
	return true
end

local function center(cid, message, keywords, parameters, node)
	if not npcHandler:isFocused(cid) then
		return false
	end
	if not hasStarter(Player(cid)) then
		say(cid, "Primeiro escolha o seu Pokémon: {bulbasaur}, {charmander} ou {squirtle}?")
		return true
	end
	say(cid, "Boa jornada!")
	addEvent(sendToCenter, 1500, cid)
	return true
end

for _, species in ipairs(STARTER.choices) do
	keywordHandler:addKeyword({ species }, pick(species))
end
keywordHandler:addKeyword({ "sim" }, confirm)
keywordHandler:addKeyword({ "yes" }, confirm)
keywordHandler:addKeyword({ "nao" }, decline)
keywordHandler:addKeyword({ "no" }, decline)
keywordHandler:addKeyword({ "centro" }, center)

npcHandler:setMessage(MESSAGE_FAREWELL, "Até logo!")
npcHandler:addModule(FocusModule:new())
