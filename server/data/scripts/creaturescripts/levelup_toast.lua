-- Aviso de nível do personagem como toast no canto da tela (player:sendToast, data/scripts/lib/toast.lua).
-- A mensagem "You advanced from Level X to Level Y." no meio da tela saiu do src/player.cpp.
local TOAST_COLOR = "#4ec9a0"

local advanceEvent = CreatureEvent("LevelUpToast")

function advanceEvent.onAdvance(player, skill, oldLevel, newLevel)
	if skill == SKILL_LEVEL and newLevel > oldLevel then
		player:sendToast(string.format("Nível %d!", newLevel),
			string.format("Você subiu do nível %d para o %d.", oldLevel, newLevel), "levelup", TOAST_COLOR)
	end
	return true
end

advanceEvent:register()

local loginEvent = CreatureEvent("LevelUpToastLogin")

function loginEvent.onLogin(player)
	player:registerEvent("LevelUpToast")
	return true
end

loginEvent:register()
