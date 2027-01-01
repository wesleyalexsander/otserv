-- Posições do PokéMart do Centro. GERADO por tools/mapgen/pokemart.py: não edite à mão.

POKEMART_POSITIONS = {
	clerk = { x = 121, y = 158, z = 7 },
	-- porta automática larga: as 3 peças com os quadros da animação e os sqm que fazem ela abrir
	doors = {
		{ pos = { x = 116, y = 165, z = 7 }, stages = { 30390, 30391, 30392, 30393 } },
		{ pos = { x = 117, y = 165, z = 7 }, stages = { 30394, 30395, 30396, 30397 } },
		{ pos = { x = 118, y = 165, z = 7 }, stages = { 30398, 30399, 30400, 30401 } },
	},
	doorSensors = {
		{ x = 116, y = 164, z = 7 },
		{ x = 116, y = 165, z = 7 },
		{ x = 116, y = 166, z = 7 },
		{ x = 117, y = 164, z = 7 },
		{ x = 117, y = 165, z = 7 },
		{ x = 117, y = 166, z = 7 },
		{ x = 118, y = 164, z = 7 },
		{ x = 118, y = 165, z = 7 },
		{ x = 118, y = 166, z = 7 },
	},
	-- canto de cima à esquerda da escada 2x2 no térreo (a abertura fica nos mesmos x/y no andar de cima)
	stairs = { x = 111, y = 158, z = 7 },
	-- TVs de tela plana (as peças das duas paredes): abrem os canais do Spectate (lib/spectate_config.lua)
	tvItems = { 30428, 30429, 30430, 30431 },
}
