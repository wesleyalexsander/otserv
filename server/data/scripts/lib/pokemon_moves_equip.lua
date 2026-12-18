-- Golpes próprios das passivas das peças de set da base de origem (nomes que não existem como golpe Pokémon: Hakai, Articuno
-- Glacie, Reflect da base de origem...). Mesmos campos dos golpes de pokemon_moves.lua; o tools/equipments/generate_equipments.py
-- liga cada passiva a eles pelo nome. Disparam sozinhos (Pokemon.triggerPassives) com a chance e a recarga da peça; os de
-- dano causam POKEMON.passivePower do golpe, os de status (buff/heal) valem inteiros.

local M = POKEMON_MOVES

-- ---------------------------------------------------------------- ao causar dano

-- Mewtwo Sword: golpe psíquico que "apaga" o alvo e o que está colado nele
M["eq_hakai"] = { name = "Hakai", type = "psychic", power = 140, icon = "Divine Missile", shape = "burst", radius = 1, range = 6,
	cooldown = 2000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
-- Articuno Scythe: chuva de gelo que deixa lento
M["eq_articuno_glacie"] = { name = "Articuno Glacie", type = "ice", power = 95, icon = "Icicle", shape = "rain", radius = 2, range = 6,
	cooldown = 2000, shoot = CONST_ANI_SNOWBALL, effect = CONST_ME_ICEAREA, condition = { type = "slow", chance = 35, power = 20, ticks = 3 } }
-- gelo em volta, congelando quem está perto
M["eq_ancient_frost"] = { name = "Ancient Frost", type = "ice", power = 110, icon = "Strong Ice Wave", shape = "circle", area = 2,
	cooldown = 2000, effect = CONST_ME_ICETORNADO, condition = { type = "slow", chance = 45, power = 30, ticks = 3 } }
-- Moltres Sword: chuva de fogo que queima
M["eq_moltres_incinerate"] = { name = "Moltres Incinerate", type = "fire", power = 100, icon = "Great Fireball", shape = "rain", radius = 2,
	range = 6, cooldown = 2000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREAREA, condition = { type = "burn", chance = 40, power = 15, ticks = 5 } }
-- onda de fogo à frente
M["eq_inferno_wave"] = { name = "Inferno Wave", type = "fire", power = 95, icon = "Ultimate Flame Strike", shape = "wave", length = 5, spread = 2,
	cooldown = 2000, effect = CONST_ME_FIREAREA, condition = { type = "burn", chance = 25, power = 10, ticks = 4 } }
-- Zapdos Staff: raio elétrico em linha
M["eq_zapdos_electron"] = { name = "Zapdos Electron", type = "electric", power = 100, icon = "Energy Beam", shape = "beam", length = 6,
	cooldown = 2000, effect = CONST_ME_ENERGYAREA, condition = { type = "slow", chance = 25, power = 25, ticks = 2 } }
M["eq_electron"] = { name = "Electron", type = "electric", power = 75, icon = "Electrify", shape = "single", range = 5, cooldown = 2000,
	shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT }
-- Cerberution: mordida de fogo que rouba vida
M["eq_cerberus_claw"] = { name = "Cerberus Claw", type = "fire", power = 110, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 2000,
	effect = CONST_ME_HITBYFIRE, drain = 25 }
M["eq_dark_charge"] = { name = "Dark Charge", type = "dark", power = 90, icon = "Death Strike", shape = "burst", radius = 1, range = 5, cooldown = 2000,
	shoot = CONST_ANI_DEATH, effect = CONST_ME_MORTAREA }
M["eq_golden_cannon"] = { name = "Golden Cannon", type = "steel", power = 120, icon = "Great Energy Beam", shape = "beam", length = 6, cooldown = 2000,
	effect = CONST_ME_YELLOWENERGY }
M["eq_helice"] = { name = "Helice", type = "flying", power = 80, icon = "Front Sweep", shape = "wave", length = 4, spread = 2, cooldown = 2000,
	effect = CONST_ME_BIGCLOUDS }
M["eq_helice_rock"] = { name = "Helice Rock", type = "rock", power = 90, icon = "Stone Shower", shape = "wave", length = 4, spread = 2, cooldown = 2000,
	effect = CONST_ME_STONES }
-- golpes giratórios em volta (lâminas de Kratos, Massacration)
M["eq_kratos_slash"] = { name = "Kratos Slash", type = "dark", power = 120, icon = "Blood Rage", shape = "circle", area = 1, cooldown = 2000,
	effect = CONST_ME_DRAWBLOOD, drain = 15 }
M["eq_massacration"] = { name = "Massacration", type = "fighting", power = 130, icon = "Annihilation", shape = "circle", area = 2, cooldown = 2000,
	effect = CONST_ME_GROUNDSHAKER }
-- raio de um tipo qualquer (o tipo muda a cada disparo, Pokemon.triggerPassives)
M["eq_random_beam"] = { name = "Random Beam", type = "normal", power = 100, icon = "Energy Beam", shape = "beam", length = 6, cooldown = 2000,
	effect = CONST_ME_PURPLEENERGY, randomType = true }
M["eq_surprise_present"] = { name = "Surprise Present", type = "fairy", power = 80, icon = "Holy Flash", shape = "burst", radius = 1, range = 5,
	cooldown = 2000, shoot = CONST_ANI_HOLY, effect = CONST_ME_GIFT_WRAPS, drain = 30 }
M["eq_movez"] = { name = "Movez", type = "psychic", power = 70, icon = "Divine Missile", shape = "circle", area = 2, cooldown = 2000,
	effect = CONST_ME_PURPLEENERGY }
M["eq_ancient_fury"] = { name = "Ancient Fury", type = "dragon", power = 120, icon = "Rage of the Skies", shape = "circle", area = 2, cooldown = 2000,
	effect = CONST_ME_EXPLOSIONAREA }
-- magias do Tibia (set Tibia)
M["eq_exori"] = { name = "Exori", type = "fighting", power = 90, icon = "Berserk", shape = "circle", area = 1, cooldown = 2000,
	effect = CONST_ME_HITAREA }
M["eq_exevo_gran_mas_flam"] = { name = "Exevo Gran Mas Flam", type = "fire", power = 110, icon = "Ultimate Flame Strike", shape = "circle", area = 3,
	cooldown = 2000, effect = CONST_ME_FIREAREA }
M["eq_exevo_gran_mas_vis"] = { name = "Exevo Gran Mas Vis", type = "electric", power = 110, icon = "Rage of the Skies", shape = "circle", area = 3,
	cooldown = 2000, effect = CONST_ME_ENERGYAREA }

-- ---------------------------------------------------------------- ao receber dano (status: buff na criatura ou cura)

-- Glalie (magic plate armor): estoura gelo em volta de quem bate
M["eq_glalie"] = { name = "Glalie", type = "ice", power = 70, icon = "Ice Strike", shape = "circle", area = 1, cooldown = 2000,
	effect = CONST_ME_ICEAREA, condition = { type = "slow", chance = 60, power = 30, ticks = 3 } }
-- barreiras: menos dano recebido por alguns segundos (buff "def" multiplica o dano recebido)
M["eq_reflect"] = { name = "Reflect", type = "psychic", icon = "Magic Shield", buff = { stat = "def", value = 0.65, duration = 5000 },
	cooldown = 2000, effect = CONST_ME_MAGIC_BLUE }
M["eq_light_screen"] = { name = "Light Screen", type = "psychic", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 6000 },
	cooldown = 2000, effect = CONST_ME_HOLYAREA }
M["eq_spiky_shield"] = { name = "Spiky Shield", type = "grass", icon = "Protector", buff = { stat = "def", value = 0.6, duration = 4000 },
	cooldown = 2000, effect = CONST_ME_GREENSMOKE }
M["eq_detect"] = { name = "Detect", type = "fighting", icon = "Protector", buff = { stat = "def", value = 0.35, duration = 2000 },
	cooldown = 2000, effect = CONST_ME_BLOCKHIT }
M["eq_camouflage"] = { name = "Camouflage", type = "normal", icon = "Magic Shield", buff = { stat = "def", value = 0.75, duration = 8000 },
	cooldown = 2000, effect = CONST_ME_GREENSMOKE }
-- aura dourada: mais dano por alguns segundos
M["eq_golden"] = { name = "Golden", type = "steel", icon = "Charge", buff = { stat = "dmg", value = 1.25, duration = 6000 },
	cooldown = 2000, effect = CONST_ME_FIREWORK_YELLOW }
-- curas
M["eq_heal_bell"] = { name = "Heal Bell", type = "normal", icon = "Ultimate Healing", heal = 15, cooldown = 2000, effect = CONST_ME_MAGIC_GREEN }
M["eq_ingrain"] = { name = "Ingrain", type = "grass", icon = "Wild Growth", heal = 10, cooldown = 2000, effect = CONST_ME_MAGIC_GREEN }
