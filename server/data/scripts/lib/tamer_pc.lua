-- PC Pokémon e limite da equipe:
--   * o treinador carrega no máximo TAMER_PC.teamMax esferas cheias (equipamento e mochilas, Tamer.listBalls)
--   * o resto fica no PC: um depósito só para todas as cidades, guardado no depot chest TAMER_PC.depotId do jogador
--   * o PC abre falando "pc" com a Enfermeira Joy ou pelo botão do Poke Inventário perto dela (creaturescripts/pokepc.lua)
--   * esfera nova (captura, Egg Banner, GM) com a equipe cheia vai direto para o PC (Tamer.giveBall)

TAMER_PC = {
	opcode = 222,
	teamMax = 6,
	depotId = 1,          -- depot chest que guarda o PC (o da cidade 1, Centro)
	nurse = "Enfermeira Joy",
	range = 7,            -- distância máxima da Enfermeira Joy para usar o PC
}

function Tamer.teamCount(player)
	return #Tamer.listBalls(player)
end

function Tamer.pcChest(player)
	return player:getDepotChest(TAMER_PC.depotId, true)
end

-- esferas cheias guardadas no PC
function Tamer.pcBalls(player)
	local out = {}
	local chest = Tamer.pcChest(player)
	if chest then
		for _, item in ipairs(chest:getItems(true)) do
			if Tamer.isFilledBall(item) then
				out[#out + 1] = item
			end
		end
	end
	return out
end

-- perto de um Centro Pokémon (da Enfermeira Joy)?
function Tamer.nearCenter(player)
	local pos = player:getPosition()
	for _, creature in ipairs(Game.getSpectators(pos, false, false, TAMER_PC.range, TAMER_PC.range, TAMER_PC.range, TAMER_PC.range)) do
		if creature:isNpc() and creature:getName() == TAMER_PC.nurse then
			return true
		end
	end
	return false
end

-- entrega uma esfera cheia nova (ballItemId) com os dados data: na mochila se a equipe tiver vaga, senão no PC.
-- Devolve o item e onde ficou ("team" ou "pc"), ou nil
function Tamer.giveBall(player, ballItemId, data)
	local item, where
	if Tamer.teamCount(player) < TAMER_PC.teamMax then
		item = player:addItem(ballItemId, 1, false)
		where = "team"
	end
	if not item then
		local chest = Tamer.pcChest(player)
		item = chest and chest:addItem(ballItemId, 1, INDEX_WHEREEVER, FLAG_NOLIMIT)
		where = "pc"
	end
	if not item then
		return nil
	end
	Tamer.write(item, data)
	if where == "pc" then
		player:sendToast("Enviado para o PC", string.format("%s foi para o PC: a equipe está cheia (%d/%d).",
			Tamer.displayName(data), TAMER_PC.teamMax, TAMER_PC.teamMax), "info")
	end
	return item, where
end
