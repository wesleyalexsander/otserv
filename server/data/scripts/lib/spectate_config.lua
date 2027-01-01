-- Config e ganchos do Spectate (data/scripts/spectate) para este servidor. O módulo funciona sem este arquivo; aqui ficam
-- só as partes do projeto: itens da TV, posições das televisões, avisos por toast e o Pokémon recolhido antes de assistir.

SPECTATE_CONFIG = {
	opcode = 232, -- modules/game_tv do client
	broadcastItems = { 30172 }, -- câmera
	-- televisão (fixa no mapa) e as TVs de tela plana das paredes do Centro Pokémon e do PokéMart
	-- (lib/pokecenter_positions.lua e lib/pokemart_positions.lua)
	screenItems = (function()
		local items = { 30173 }
		for _, list in ipairs({
			POKECENTER_POSITIONS and POKECENTER_POSITIONS.wallTvItems or {},
			POKEMART_POSITIONS and POKEMART_POSITIONS.tvItems or {},
		}) do
			for _, id in ipairs(list) do
				items[#items + 1] = id
			end
		end
		return items
	end)(),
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
