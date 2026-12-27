-- Config e ganchos do Spectate (data/scripts/spectate) para este servidor. O módulo funciona sem este arquivo; aqui ficam
-- só as partes do projeto: itens da TV, posições das televisões, avisos por toast e o Pokémon recolhido antes de assistir.

SPECTATE_CONFIG = {
	opcode = 232, -- modules/game_tv do client
	broadcastItems = { 30172 }, -- câmera
	screenItems = { 30173 }, -- televisão (fixa no mapa)
	-- televisões colocadas ao ligar o servidor: dos lados do templo do Centro (160,130)
	screens = {
		{ x = 157, y = 129, z = 7 },
		{ x = 163, y = 129, z = 7 },
	},
	storage = { x = 47520, y = 47521, z = 47522 },
	gmCommand = "/tv",
}

SPECTATE_HOOKS = {
	notify = function(player, text, kind)
		player:sendToast("TV", text, kind)
	end,
	beforeWatch = function(player)
		if Pokemon.getEntry(player) then
			Pokemon.recall(player)
		end
	end,
}
