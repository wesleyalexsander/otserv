-- /passivas   liga ou desliga o aviso no console (Server Log, azul) de cada passiva de peça de set que dispara:
--             peça, golpe, gatilho, chance e recarga. Para testar com o /dummy (ou /dummy bate). So conta god.

local talk = TalkAction("/passivas")

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local on = player:getStorageValue(POKEMON_BUILD.debugStorage) ~= 1
	player:setStorageValue(POKEMON_BUILD.debugStorage, on and 1 or 0)
	player:sendToast("Passivas", on and "Aviso das passivas ligado: veja o console." or "Aviso das passivas desligado.", "info")
	return false
end

talk:register()
