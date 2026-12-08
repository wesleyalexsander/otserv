-- /coins                     mostra o saldo de coins da sua conta
-- /coins <qtd>               soma qtd coins na sua conta (use negativo para tirar)
-- /coins <qtd>, <personagem> soma na conta do personagem (online ou offline)
-- So conta god. O saldo fica na account storage 1 (a mesma do Altar do Mew e do Battle Pass). Precisa ser feito
-- pelo servidor rodando: as account storages ficam em memoria e cada save apaga e regrava a tabela inteira.

local COINS_STORAGE = 1

local function balance(accountId)
	return math.max(0, Game.getAccountStorageValue(accountId, COINS_STORAGE))
end

local talk = TalkAction("/coins")

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local amount, name = param:match("^%s*(-?%d+)%s*,?%s*(.-)%s*$")
	amount = tonumber(amount)
	if not amount then
		player:sendTextMessage(MESSAGE_INFO_DESCR, string.format("Sua conta tem %d coins. Use: /coins <qtd>[, personagem]",
			balance(player:getAccountId())))
		return false
	end

	local accountId, targetName = player:getAccountId(), player:getName()
	if name ~= "" then
		local target = Player(name)
		if target then
			accountId, targetName = target:getAccountId(), target:getName()
		else
			local resultId = db.storeQuery("SELECT `account_id`, `name` FROM `players` WHERE `name` = " .. db.escapeString(name))
			if not resultId then
				player:sendCancelMessage("Personagem não encontrado.")
				return false
			end
			accountId, targetName = result.getNumber(resultId, "account_id"), result.getString(resultId, "name")
			result.free(resultId)
		end
	end

	local value = math.max(0, balance(accountId) + amount)
	Game.setAccountStorageValue(accountId, COINS_STORAGE, value)
	Game.saveAccountStorageValues()
	player:sendTextMessage(MESSAGE_INFO_DESCR, string.format("Conta de %s: %d coins.", targetName, value))
	return false
end

talk:separator(" ")
talk:register()
