-- PC Pokémon: o lado do servidor do módulo game_pokepc (opcode POKEMON_PC.opcode). Regras em lib/pokemon_pc.lua.
-- Abre falando "pc" com a Enfermeira Joy (npc/scripts/enfermeira.lua) ou pelo Poke Inventário perto dela.
--   client -> servidor: {action="open"} | {action="deposit", uid} | {action="withdraw", uid}
--   servidor -> client: {action="list", team={...}, stored={...}, teamMax} | {action="close"}
-- Toda ação confere se o jogador ainda está perto da Enfermeira Joy; avisos vão por toast.

local CHUNK = 8000

local function send(player, data)
	local json = Pokemon.encode(data)
	if #json <= CHUNK then
		player:sendExtendedOpcode(POKEMON_PC.opcode, json)
		return
	end
	for i = 1, #json, CHUNK do
		local prefix = (i == 1 and "S") or (i + CHUNK > #json and "E") or "P"
		player:sendExtendedOpcode(POKEMON_PC.opcode, prefix .. json:sub(i, i + CHUNK - 1))
	end
end

local function creatureInfo(data, out)
	local mtype = MonsterType(data.species)
	local outfit = mtype and mtype:outfit() or {}
	local tier = Pokemon.getTier(data)
	local ivTotal = 0
	for _, stat in ipairs(POKEMON_STATS) do
		ivTotal = ivTotal + data.iv[stat]
	end
	return {
		uid = data.uid, name = Pokemon.displayName(data), species = Pokemon.speciesName(data.species), level = data.level,
		lookType = Pokemon.addonLook(data) or outfit.lookType or 0, shiny = data.shiny, fainted = data.hp <= 0,
		tier = tier.name, tierColor = tier.color, out = out or false,
		perfection = math.floor(ivTotal * 100 / (#POKEMON_STATS * POKEMON.maxIv) + 0.5),
	}
end

local function sendList(player)
	local entry = Pokemon.getEntry(player)
	local team, stored = {}, {}
	for _, ball in ipairs(Pokemon.listBalls(player)) do
		local data = Pokemon.read(ball)
		if data then
			local out = entry and entry.data.uid == data.uid
			team[#team + 1] = creatureInfo(out and entry.data or data, out)
		end
	end
	for _, ball in ipairs(Pokemon.pcBalls(player)) do
		local data = Pokemon.read(ball)
		if data then
			stored[#stored + 1] = creatureInfo(data)
		end
	end
	table.sort(stored, function(a, b)
		if a.level ~= b.level then
			return a.level > b.level
		end
		return a.name < b.name
	end)
	send(player, { action = "list", team = team, stored = stored, teamMax = POKEMON_PC.teamMax })
end

local function fail(player, text)
	player:sendToast("PC Pokémon", text, "error")
end

-- abre o PC (também chamado pela Enfermeira Joy)
function Pokemon.openPC(player)
	if not Pokemon.nearCenter(player) then
		fail(player, "O PC fica no Centro Pokémon: fale com a Enfermeira Joy.")
		send(player, { action = "close" })
		return false
	end
	sendList(player)
	return true
end

local function findIn(list, uid)
	for _, item in ipairs(list) do
		local data = Pokemon.read(item)
		if data and data.uid == uid then
			return item
		end
	end
	return nil
end

local function deposit(player, uid)
	local entry = Pokemon.getEntry(player)
	if entry and entry.data.uid == uid then
		-- a criatura que está fora volta para a esfera antes de ir para o PC
		Pokemon.recall(player)
	end
	local ball = findIn(Pokemon.listBalls(player), uid)
	local chest = Pokemon.pcChest(player)
	if not ball or not chest then
		return fail(player, "Pokémon não encontrado na equipe.")
	end
	if not ball:moveTo(chest) then
		return fail(player, "Não foi possível guardar no PC.")
	end
	local data = Pokemon.read(ball)
	player:sendToast("PC Pokémon", (data and Pokemon.displayName(data) or "Pokémon") .. " foi guardado no PC.", "success")
end

local function withdraw(player, uid)
	if Pokemon.teamCount(player) >= POKEMON_PC.teamMax then
		return fail(player, string.format("A equipe está cheia (%d/%d). Guarde um Pokémon antes.", POKEMON_PC.teamMax,
			POKEMON_PC.teamMax))
	end
	local ball = findIn(Pokemon.pcBalls(player), uid)
	if not ball then
		return fail(player, "Pokémon não encontrado no PC.")
	end
	-- cópia entra pelo caminho normal (qualquer mochila com espaço, peso); só depois a do PC é apagada
	local copy = ball:clone()
	local ret = copy and player:addItemEx(copy, false) or RETURNVALUE_NOTPOSSIBLE
	if ret ~= RETURNVALUE_NOERROR then
		print(string.format("[PC] retirar %s falhou: %s (%d)", uid, Game.getReturnMessage(ret), ret))
		return fail(player, ret == RETURNVALUE_NOTENOUGHCAPACITY and "Você não tem capacidade para carregar." or
			"Não há espaço livre na mochila.")
	end
	ball:remove()
	local data = Pokemon.read(copy)
	player:sendToast("PC Pokémon", (data and Pokemon.displayName(data) or "Pokémon") .. " voltou para a equipe.", "success")
end

local opcodeEvent = CreatureEvent("PokePCOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= POKEMON_PC.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	local uid = buffer:match('"uid"%s*:%s*"([^"]+)"')
	if action == "open" then
		Pokemon.openPC(player)
		return
	end
	if not Pokemon.nearCenter(player) then
		fail(player, "Você se afastou do Centro Pokémon.")
		send(player, { action = "close" })
		return
	end
	if action == "deposit" and uid then
		deposit(player, uid)
	elseif action == "withdraw" and uid then
		withdraw(player, uid)
	end
	sendList(player)
	Pokemon.sendParty(player)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("PokePCLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PokePCOpcode")
	return true
end

loginEvent:register()
