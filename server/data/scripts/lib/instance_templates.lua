-- Modelos das instâncias no mapa: área copiada a cada grupo (from/to absolutos) e os pontos dentro dela
-- (relativos ao canto from). GERADO por tools/mapgen/instances.py: não edite à mão.

INSTANCE_TEMPLATES = {
	caverna = {
		from = { x = 100, y = 1400, z = 7 }, to = { x = 157, y = 1429, z = 7 },
		entry = { x = 3, y = 14 },
		groups = { { x = 8, y = 14 }, { x = 25, y = 11 }, { x = 30, y = 18 } },
		boss = { x = 50, y = 14 },
	},
	bosque = {
		from = { x = 200, y = 1400, z = 7 }, to = { x = 237, y = 1437, z = 7 },
		entry = { x = 19, y = 2 },
	},
	cratera = {
		from = { x = 300, y = 1400, z = 7 }, to = { x = 386, y = 1434, z = 7 },
		entry = { x = 3, y = 17 },
		groups = { { x = 25, y = 14 }, { x = 30, y = 20 }, { x = 53, y = 17 } },
		traps = { { from = { x = 12, y = 16 }, to = { x = 17, y = 18 } }, { from = { x = 38, y = 16 }, to = { x = 45, y = 18 } }, { from = { x = 60, y = 16 }, to = { x = 63, y = 18 } } },
		arena = { from = { x = 65, y = 7 }, to = { x = 85, y = 27 } },
		boss = { x = 75, y = 17 },
	},
}
