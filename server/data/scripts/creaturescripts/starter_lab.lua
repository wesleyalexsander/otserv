-- Laboratório inicial (tools/mapgen/laboratorio.py, posições em lib/starter_lab_positions.lua): todo personagem novo
-- começa lá, na primeira vez que entra no jogo, e escolhe o primeiro Pokémon com o Professor Burst Unlimited
-- (npc/scripts/starter.lua), que depois o leva para o Centro. Ao lado do professor fica um Moltres parado e, na frente
-- dele, Bulbasaur, Charmander e Squirtle em cima dos pedestais (NPCs só de decoração). Todos são criados quando o
-- servidor sobe.

local STARTER_STORAGE = 47700 -- 1 = já escolheu o inicial (o mesmo do npc/scripts/starter.lua)

local loginEvent = CreatureEvent("StarterLabLogin")

function loginEvent.onLogin(player)
	if player:getLastLoginSaved() ~= 0 or player:getStorageValue(STARTER_STORAGE) == 1 or not STARTER_LAB_POSITIONS then
		return true
	end
	local spawn = Position(STARTER_LAB_POSITIONS.spawn)
	player:teleportTo(spawn)
	spawn:sendMagicEffect(CONST_ME_TELEPORT)
	local playerId = player:getId()
	addEvent(function()
		local target = Player(playerId)
		if target then
			target:sendToast("Bem-vindo!", "Fale com o Professor Burst Unlimited para escolher o seu primeiro Pokémon.",
				"info")
		end
	end, 1500)
	return true
end

loginEvent:register()

local startup = GlobalEvent("StarterLabStartup")

function startup.onStartup()
	if not STARTER_LAB_POSITIONS then
		print("[Laboratório] lib/starter_lab_positions.lua não carregou: rode tools/mapgen/laboratorio.py")
		return true
	end
	local list = {
		{ name = "Burst Unlimited", position = STARTER_LAB_POSITIONS.professor },
		{ name = "Moltres", position = STARTER_LAB_POSITIONS.moltres },
	}
	-- os três iniciais em cima dos pedestais
	for _, entry in ipairs(STARTER_LAB_POSITIONS.pedestals or {}) do
		list[#list + 1] = entry
	end
	for _, entry in ipairs(list) do
		local npc = Game.createNpc(entry.name, Position(entry.position), false, true)
		if not npc then
			print(string.format("[Laboratório] não deu para criar o NPC %s", entry.name))
		else
			npc:setDirection(DIRECTION_SOUTH)
		end
	end
	return true
end

startup:register()
