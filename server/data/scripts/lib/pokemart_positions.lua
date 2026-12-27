-- Posições do PokéMart do Centro. GERADO por tools/mapgen/pokemart.py: não edite à mão.

POKEMART_POSITIONS = {
	clerk = { x = 181, y = 116, z = 7 },
	-- porta automática larga: as 3 peças com os quadros da animação e os sqm que fazem ela abrir
	doors = {
		{ pos = { x = 176, y = 123, z = 7 }, stages = { 30326, 30327, 30328, 30329 } },
		{ pos = { x = 177, y = 123, z = 7 }, stages = { 30330, 30331, 30332, 30333 } },
		{ pos = { x = 178, y = 123, z = 7 }, stages = { 30334, 30335, 30336, 30337 } },
	},
	doorSensors = {
		{ x = 176, y = 122, z = 7 },
		{ x = 176, y = 123, z = 7 },
		{ x = 176, y = 124, z = 7 },
		{ x = 177, y = 122, z = 7 },
		{ x = 177, y = 123, z = 7 },
		{ x = 177, y = 124, z = 7 },
		{ x = 178, y = 122, z = 7 },
		{ x = 178, y = 123, z = 7 },
		{ x = 178, y = 124, z = 7 },
	},
	-- canto de cima à esquerda da escada 2x2 no térreo (a abertura fica nos mesmos x/y no andar de cima)
	stairs = { x = 171, y = 116, z = 7 },
}
