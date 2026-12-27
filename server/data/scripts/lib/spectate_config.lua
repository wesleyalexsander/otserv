-- Config e ganchos do Spectate (data/scripts/spectate) para este servidor. O módulo funciona sem este arquivo; aqui ficam
-- só as partes do projeto: itens da TV, posições das televisões, avisos por toast e o Pokémon recolhido antes de assistir.

SPECTATE_CONFIG = {
	opcode = 232, -- modules/game_tv do client
	broadcastItems = { 30172 }, -- câmera
	-- televisão (fixa no mapa) e a TV de tela plana da parede do Centro Pokémon (lib/pokecenter_positions.lua)
	screenItems = { 30173, unpack(POKECENTER_POSITIONS and POKECENTER_POSITIONS.wallTvItems or {}) },
	-- as televisões ficam no mapa, dentro do Centro Pokémon (tools/mapgen/pokecenter.py)
	screens = {},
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
