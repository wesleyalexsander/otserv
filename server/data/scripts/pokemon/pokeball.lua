-- Domador: comando de GM (conta god) que passa todas as esferas cheias da mochila para Poké Ball.
--
--   /pokeball             as suas
--   /pokeball <jogador>   as de outro jogador online
-- Troca o item pela Poké Ball cheia e o campo ball da criatura; o resto (nível, golpes, IV/EV...) fica igual. A criatura
-- que está fora também é atualizada na memória, senão a esfera voltaria a ser a antiga quando ela fosse recolhida.

local TARGET_KEY = "simples" -- id interno da Poké Ball em POKEMON.balls

local talk = TalkAction("/pokeball")

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local target = player
	local name = param:gsub("^%s+", ""):gsub("%s+$", "")
	if name ~= "" then
		target = Player(name)
		if not target then
			player:sendToast("Poké Ball", "Jogador " .. name .. " não está online.", "error")
			return false
		end
	end

	local pokeBall = Pokemon.ballByKey(TARGET_KEY)
	local entry = Pokemon.getEntry(target)
	local changed = 0
	for _, item in ipairs(Pokemon.listBalls(target)) do
		local data = Pokemon.read(item)
		if data and (data.ball ~= TARGET_KEY or item:getId() ~= pokeBall.filled) then
			if item:getId() ~= pokeBall.filled then
				item:transform(pokeBall.filled)
			end
			data.ball = TARGET_KEY
			Pokemon.write(item, data)
			if entry and entry.data.uid == data.uid then
				entry.data.ball = TARGET_KEY
			end
			changed = changed + 1
		end
	end
	Pokemon.sendParty(target)

	local whose = target == player and "da sua mochila" or ("de " .. target:getName())
	if changed == 0 then
		player:sendToast("Poké Ball", "Todas as esferas " .. whose .. " já são Poké Ball.", "info")
	else
		player:sendToast("Poké Ball", string.format("%d esfera%s %s agora %s Poké Ball.", changed,
			changed == 1 and "" or "s", whose, changed == 1 and "é" or "são"), "success")
		if target ~= player then
			target:sendToast("Poké Ball", "Um GM trocou as suas esferas para Poké Ball.", "info")
		end
	end
	return false
end

talk:separator(" ")
talk:register()
