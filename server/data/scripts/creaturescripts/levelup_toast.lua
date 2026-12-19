-- Aviso de nível do personagem como toast no canto da tela (player:sendToast, data/scripts/lib/toast.lua).
-- As mensagens "You advanced from Level X to Level Y." e "You were downgraded from Level X to Level Y." (morte) no meio
-- da tela saíram do src/player.cpp; a de descer vem pelo mesmo onAdvance, com o nível novo menor.
local TOAST_COLOR = "#4ec9a0"

local advanceEvent = CreatureEvent("LevelUpToast")

function advanceEvent.onAdvance(player, skill, oldLevel, newLevel)
	if skill == SKILL_LEVEL and newLevel > oldLevel then
		player:sendToast(string.format("Nível %d!", newLevel),
			string.format("Você subiu do nível %d para o %d.", oldLevel, newLevel), "levelup", TOAST_COLOR)
	elseif skill == SKILL_LEVEL and newLevel < oldLevel then
		player:sendToast("Caiu de nível!",
			string.format("Você foi do nível %d para o %d.", oldLevel, newLevel), "warning")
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
