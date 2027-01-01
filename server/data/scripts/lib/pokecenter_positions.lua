-- Posições do Centro Pokémon do Centro. GERADO por tools/mapgen/pokecenter.py: não edite à mão.

POKECENTER_POSITIONS = {
	nurse = { x = 160, y = 116, z = 7 },
	-- porta automática larga: as 3 peças com os quadros da animação e os sqm que fazem ela abrir
	doors = {
		{ pos = { x = 159, y = 123, z = 7 }, stages = { 30190, 30191, 30192, 30193 } },
		{ pos = { x = 160, y = 123, z = 7 }, stages = { 30194, 30195, 30196, 30197 } },
		{ pos = { x = 161, y = 123, z = 7 }, stages = { 30198, 30199, 30200, 30201 } },
	},
	doorSensors = {
		{ x = 159, y = 122, z = 7 },
		{ x = 159, y = 123, z = 7 },
		{ x = 159, y = 124, z = 7 },
		{ x = 160, y = 122, z = 7 },
		{ x = 160, y = 123, z = 7 },
		{ x = 160, y = 124, z = 7 },
		{ x = 161, y = 122, z = 7 },
		{ x = 161, y = 123, z = 7 },
		{ x = 161, y = 124, z = 7 },
	},
	-- o PC gira (4 direções): qualquer uma abre o PC Pokémon
	pcItems = { 30318, 30319, 30320, 30321 },
	pcs = { { x = 166, y = 118, z = 7 } },
	-- máquina de cura (3 peças): ids do modelo com 0 a 6 pokébolas; a Enfermeira Joy troca na cura
	healMachineItems = {
		left = { 30294, 30297, 30300, 30303, 30306, 30309, 30312 },
		mid = { 30295, 30298, 30301, 30304, 30307, 30310, 30313 },
		right = { 30296, 30299, 30302, 30305, 30308, 30311, 30314 },
	},
	-- canto de cima à esquerda da escada 2x2 no térreo (a abertura fica nos mesmos x/y no andar de cima)
	stairs = { x = 154, y = 116, z = 7 },
	televisions = {  },
	-- TV de tela plana da parede (as duas peças): também abre os canais do Spectate (lib/spectate_config.lua)
	wallTvItems = { 30335, 30336, 30337, 30338 },
}
