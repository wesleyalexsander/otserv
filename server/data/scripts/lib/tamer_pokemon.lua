-- Pokémon do Domador. GERADO por tools/pokeapi/generate_pokemon.py a partir da PokeAPI: não edite à mão,
-- mude o gerador e rode de novo. Os campos são os mesmos de TAMER_SPECIES (ver tamer_data.lua);
-- dex = número da Pokédex, pokemon = true separa estas espécies dos monstros do Tibia.
-- O monstro base de cada um fica em data/monster/pokemon/.

local POKEMON = {
	-- #001 Bulbasaur (grass/poison)
	["bulbasaur"] = {
		dex = 1, pokemon = true,
		types = { "terra" }, base = { hp = 45, atk = 49, def = 49, spatk = 65, spdef = 65, speed = 45 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "ivysaur", level = 16 } },
	},
	-- #002 Ivysaur (grass/poison)
	["ivysaur"] = {
		dex = 2, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 62, def = 63, spatk = 80, spdef = 80, speed = 60 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 1, spdef = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "venusaur", level = 32 } },
	},
	-- #003 Venusaur (grass/poison)
	["venusaur"] = {
		dex = 3, pokemon = true,
		types = { "terra" }, base = { hp = 80, atk = 82, def = 83, spatk = 100, spdef = 100, speed = 80 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 2, spdef = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
	},
	-- #004 Charmander (fire)
	["charmander"] = {
		dex = 4, pokemon = true,
		types = { "fogo" }, base = { hp = 39, atk = 52, def = 43, spatk = 60, spdef = 50, speed = 65 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "corpo_igneo", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" } },
		evolutions = { { to = "charmeleon", level = 16 } },
	},
	-- #005 Charmeleon (fire)
	["charmeleon"] = {
		dex = 5, pokemon = true,
		types = { "fogo" }, base = { hp = 58, atk = 64, def = 58, spatk = 80, spdef = 65, speed = 80 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "corpo_igneo", "olho_critico" }, evYield = { spatk = 1, speed = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" } },
		evolutions = { { to = "charizard", level = 36 } },
	},
	-- #006 Charizard (fire/flying)
	["charizard"] = {
		dex = 6, pokemon = true,
		types = { "fogo", "normal" }, base = { hp = 78, atk = 84, def = 78, spatk = 109, spdef = 85, speed = 100 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "garra_feroz" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "erupcao" }, { 48, "tempestade" } },
	},
	-- #007 Squirtle (water)
	["squirtle"] = {
		dex = 7, pokemon = true,
		types = { "gelo" }, base = { hp = 44, atk = 48, def = 65, spatk = 50, spdef = 64, speed = 43 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "wartortle", level = 16 } },
	},
	-- #008 Wartortle (water)
	["wartortle"] = {
		dex = 8, pokemon = true,
		types = { "gelo" }, base = { hp = 59, atk = 63, def = 80, spatk = 65, spdef = 80, speed = 58 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 1, spdef = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "blastoise", level = 36 } },
	},
	-- #009 Blastoise (water)
	["blastoise"] = {
		dex = 9, pokemon = true,
		types = { "gelo" }, base = { hp = 79, atk = 83, def = 100, spatk = 85, spdef = 105, speed = 78 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 3 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 38, "nevasca" } },
	},
	-- #010 Caterpie (bug)
	["caterpie"] = {
		dex = 10, pokemon = true,
		types = { "terra" }, base = { hp = 45, atk = 30, def = 35, spatk = 20, spdef = 20, speed = 45 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "toxina", "regeneracao" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "mordida" }, { 16, "ferroada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "pedra_afiada" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "metapod", level = 7 } },
	},
	-- #011 Metapod (bug)
	["metapod"] = {
		dex = 11, pokemon = true,
		types = { "terra" }, base = { hp = 50, atk = 20, def = 55, spatk = 25, spdef = 25, speed = 30 },
		catchRate = 120, wildLevel = { 3, 10 }, abilities = { "toxina", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "mordida" }, { 16, "ferroada" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "pedra_afiada" } },
		evolutions = { { to = "butterfree", level = 10 } },
	},
	-- #012 Butterfree (bug/flying)
	["butterfree"] = {
		dex = 12, pokemon = true,
		types = { "terra", "normal" }, base = { hp = 60, atk = 45, def = 50, spatk = 90, spdef = 80, speed = 70 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "toxina", "olho_critico" }, evYield = { spatk = 2, spdef = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "garra_feroz" }, { 16, "ferroada" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "pedra_afiada" }, { 48, "tempestade" } },
	},
	-- #013 Weedle (bug/poison)
	["weedle"] = {
		dex = 13, pokemon = true,
		types = { "terra" }, base = { hp = 40, atk = 35, def = 30, spatk = 20, spdef = 20, speed = 50 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "toxina", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "recuperar" }, { 30, "pedra_afiada" }, { 48, "terremoto" } },
		evolutions = { { to = "kakuna", level = 7 } },
	},
	-- #014 Kakuna (bug/poison)
	["kakuna"] = {
		dex = 14, pokemon = true,
		types = { "terra" }, base = { hp = 45, atk = 25, def = 50, spatk = 25, spdef = 25, speed = 35 },
		catchRate = 120, wildLevel = { 3, 10 }, abilities = { "toxina", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "endurecer" }, { 30, "pedra_afiada" }, { 48, "terremoto" } },
		evolutions = { { to = "beedrill", level = 10 } },
	},
	-- #015 Beedrill (bug/poison)
	["beedrill"] = {
		dex = 15, pokemon = true,
		types = { "terra" }, base = { hp = 65, atk = 90, def = 40, spatk = 45, spdef = 80, speed = 75 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "toxina", "furia" }, evYield = { atk = 2, spdef = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 48, "terremoto" } },
	},
	-- #016 Pidgey (normal/flying)
	["pidgey"] = {
		dex = 16, pokemon = true,
		types = { "normal" }, base = { hp = 40, atk = 45, def = 40, spatk = 35, spdef = 35, speed = 56 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
		evolutions = { { to = "pidgeotto", level = 18 } },
	},
	-- #017 Pidgeotto (normal/flying)
	["pidgeotto"] = {
		dex = 17, pokemon = true,
		types = { "normal" }, base = { hp = 63, atk = 60, def = 55, spatk = 50, spdef = 50, speed = 71 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
		evolutions = { { to = "pidgeot", level = 36 } },
	},
	-- #018 Pidgeot (normal/flying)
	["pidgeot"] = {
		dex = 18, pokemon = true,
		types = { "normal" }, base = { hp = 83, atk = 80, def = 75, spatk = 70, spdef = 70, speed = 101 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 3 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
	},
	-- #019 Rattata (normal)
	["rattata"] = {
		dex = 19, pokemon = true,
		types = { "normal" }, base = { hp = 30, atk = 56, def = 35, spatk = 25, spdef = 35, speed = 72 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "endurecer" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "raticate", level = 20 } },
	},
	-- #020 Raticate (normal)
	["raticate"] = {
		dex = 20, pokemon = true,
		types = { "normal" }, base = { hp = 55, atk = 81, def = 60, spatk = 50, spdef = 70, speed = 97 },
		catchRate = 127, wildLevel = { 20, 32 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #021 Spearow (normal/flying)
	["spearow"] = {
		dex = 21, pokemon = true,
		types = { "normal" }, base = { hp = 40, atk = 60, def = 30, spatk = 31, spdef = 31, speed = 70 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
		evolutions = { { to = "fearow", level = 20 } },
	},
	-- #022 Fearow (normal/flying)
	["fearow"] = {
		dex = 22, pokemon = true,
		types = { "normal" }, base = { hp = 65, atk = 90, def = 65, spatk = 61, spdef = 61, speed = 100 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
	},
	-- #023 Ekans (poison)
	["ekans"] = {
		dex = 23, pokemon = true,
		types = { "terra" }, base = { hp = 35, atk = 60, def = 44, spatk = 40, spdef = 54, speed = 55 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "toxina", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "arbok", level = 22 } },
	},
	-- #024 Arbok (poison)
	["arbok"] = {
		dex = 24, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 95, def = 69, spatk = 65, spdef = 79, speed = 80 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "toxina", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #025 Pikachu (electric)
	["pikachu"] = {
		dex = 25, pokemon = true,
		types = { "energia" }, base = { hp = 35, atk = 55, def = 40, spatk = 50, spdef = 50, speed = 90 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "tempestade" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "raichu", item = 9941 } },
	},
	-- #026 Raichu (electric)
	["raichu"] = {
		dex = 26, pokemon = true,
		types = { "energia" }, base = { hp = 60, atk = 90, def = 55, spatk = 90, spdef = 80, speed = 110 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 3 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "tempestade" }, { 48, "furia_selvagem" } },
	},
	-- #027 Sandshrew (ground)
	["sandshrew"] = {
		dex = 27, pokemon = true,
		types = { "terra" }, base = { hp = 50, atk = 75, def = 85, spatk = 20, spdef = 30, speed = 40 },
		catchRate = 255, wildLevel = { 10, 20 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "sandslash", level = 22 } },
	},
	-- #028 Sandslash (ground)
	["sandslash"] = {
		dex = 28, pokemon = true,
		types = { "terra" }, base = { hp = 75, atk = 100, def = 110, spatk = 45, spdef = 55, speed = 65 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #029 Nidoran F (poison)
	["nidoran f"] = {
		dex = 29, pokemon = true,
		types = { "terra" }, base = { hp = 55, atk = 47, def = 52, spatk = 40, spdef = 40, speed = 41 },
		catchRate = 235, wildLevel = { 3, 10 }, abilities = { "toxina", "regeneracao" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "nidorina", level = 16 } },
	},
	-- #030 Nidorina (poison)
	["nidorina"] = {
		dex = 30, pokemon = true,
		types = { "terra" }, base = { hp = 70, atk = 62, def = 67, spatk = 55, spdef = 55, speed = 56 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "toxina", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "nidoqueen", item = 9941 } },
	},
	-- #031 Nidoqueen (poison/ground)
	["nidoqueen"] = {
		dex = 31, pokemon = true,
		types = { "terra" }, base = { hp = 90, atk = 92, def = 87, spatk = 75, spdef = 85, speed = 76 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "toxina", "furia" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "pedra_afiada" }, { 22, "recuperar" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
	},
	-- #032 Nidoran M (poison)
	["nidoran m"] = {
		dex = 32, pokemon = true,
		types = { "terra" }, base = { hp = 46, atk = 57, def = 40, spatk = 40, spdef = 40, speed = 50 },
		catchRate = 235, wildLevel = { 3, 10 }, abilities = { "toxina", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "nidorino", level = 16 } },
	},
	-- #033 Nidorino (poison)
	["nidorino"] = {
		dex = 33, pokemon = true,
		types = { "terra" }, base = { hp = 61, atk = 72, def = 57, spatk = 55, spdef = 55, speed = 65 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "toxina", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "nidoking", item = 9941 } },
	},
	-- #034 Nidoking (poison/ground)
	["nidoking"] = {
		dex = 34, pokemon = true,
		types = { "terra" }, base = { hp = 81, atk = 102, def = 77, spatk = 85, spdef = 75, speed = 85 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "toxina", "furia" }, evYield = { atk = 3 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "pedra_afiada" }, { 22, "recuperar" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
	},
	-- #035 Clefairy (fairy)
	["clefairy"] = {
		dex = 35, pokemon = true,
		types = { "sagrado" }, base = { hp = 70, atk = 45, def = 48, spatk = 60, spdef = 65, speed = 35 },
		catchRate = 150, wildLevel = { 10, 20 }, abilities = { "aura_sagrada", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "recuperar" }, { 30, "concentracao" }, { 38, "julgamento" } },
		evolutions = { { to = "clefable", item = 9941 } },
	},
	-- #036 Clefable (fairy)
	["clefable"] = {
		dex = 36, pokemon = true,
		types = { "sagrado" }, base = { hp = 95, atk = 70, def = 73, spatk = 95, spdef = 90, speed = 60 },
		catchRate = 25, wildLevel = { 30, 45 }, abilities = { "aura_sagrada", "regeneracao" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "recuperar" }, { 30, "concentracao" }, { 38, "julgamento" } },
	},
	-- #037 Vulpix (fire)
	["vulpix"] = {
		dex = 37, pokemon = true,
		types = { "fogo" }, base = { hp = 38, atk = 41, def = 40, spatk = 50, spdef = 65, speed = 65 },
		catchRate = 190, wildLevel = { 3, 10 }, abilities = { "corpo_igneo", "carapaca" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" } },
		evolutions = { { to = "ninetales", item = 9980 } },
	},
	-- #038 Ninetales (fire)
	["ninetales"] = {
		dex = 38, pokemon = true,
		types = { "fogo" }, base = { hp = 73, atk = 76, def = 75, spatk = 81, spdef = 100, speed = 100 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "carapaca" }, evYield = { spdef = 1, speed = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" } },
	},
	-- #039 Jigglypuff (normal/fairy)
	["jigglypuff"] = {
		dex = 39, pokemon = true,
		types = { "normal", "sagrado" }, base = { hp = 115, atk = 45, def = 20, spatk = 45, spdef = 25, speed = 20 },
		catchRate = 170, wildLevel = { 3, 10 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "luz_sagrada" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" }, { 48, "julgamento" } },
		evolutions = { { to = "wigglytuff", item = 9941 } },
	},
	-- #040 Wigglytuff (normal/fairy)
	["wigglytuff"] = {
		dex = 40, pokemon = true,
		types = { "normal", "sagrado" }, base = { hp = 140, atk = 70, def = 45, spatk = 85, spdef = 50, speed = 45 },
		catchRate = 50, wildLevel = { 20, 32 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "luz_sagrada" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" }, { 48, "julgamento" } },
	},
	-- #041 Zubat (poison/flying)
	["zubat"] = {
		dex = 41, pokemon = true,
		types = { "terra", "normal" }, base = { hp = 40, atk = 45, def = 35, spatk = 30, spdef = 40, speed = 55 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "toxina", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "garra_feroz" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "terremoto" }, { 48, "tempestade" } },
		evolutions = { { to = "golbat", level = 22 } },
	},
	-- #042 Golbat (poison/flying)
	["golbat"] = {
		dex = 42, pokemon = true,
		types = { "terra", "normal" }, base = { hp = 75, atk = 80, def = 70, spatk = 65, spdef = 75, speed = 90 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "toxina", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "garra_feroz" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "terremoto" }, { 48, "tempestade" } },
	},
	-- #043 Oddish (grass/poison)
	["oddish"] = {
		dex = 43, pokemon = true,
		types = { "terra" }, base = { hp = 45, atk = 50, def = 55, spatk = 75, spdef = 65, speed = 30 },
		catchRate = 255, wildLevel = { 10, 20 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "gloom", level = 21 } },
	},
	-- #044 Gloom (grass/poison)
	["gloom"] = {
		dex = 44, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 65, def = 70, spatk = 85, spdef = 75, speed = 40 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "vileplume", item = 9942 } },
	},
	-- #045 Vileplume (grass/poison)
	["vileplume"] = {
		dex = 45, pokemon = true,
		types = { "terra" }, base = { hp = 75, atk = 80, def = 85, spatk = 110, spdef = 90, speed = 50 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
	},
	-- #046 Paras (bug/grass)
	["paras"] = {
		dex = 46, pokemon = true,
		types = { "terra" }, base = { hp = 35, atk = 70, def = 55, spatk = 45, spdef = 55, speed = 25 },
		catchRate = 190, wildLevel = { 3, 10 }, abilities = { "toxina", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 16, "ferroada" }, { 22, "endurecer" }, { 38, "pedra_afiada" }, { 48, "terremoto" } },
		evolutions = { { to = "parasect", level = 24 } },
	},
	-- #047 Parasect (bug/grass)
	["parasect"] = {
		dex = 47, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 95, def = 80, spatk = 60, spdef = 80, speed = 30 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "toxina", "furia" }, evYield = { atk = 2, def = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 16, "ferroada" }, { 22, "endurecer" }, { 38, "pedra_afiada" }, { 48, "terremoto" } },
	},
	-- #048 Venonat (bug/poison)
	["venonat"] = {
		dex = 48, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 55, def = 50, spatk = 40, spdef = 55, speed = 45 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "toxina", "regeneracao" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "recuperar" }, { 30, "pedra_afiada" }, { 48, "terremoto" } },
		evolutions = { { to = "venomoth", level = 31 } },
	},
	-- #049 Venomoth (bug/poison)
	["venomoth"] = {
		dex = 49, pokemon = true,
		types = { "terra" }, base = { hp = 70, atk = 65, def = 60, spatk = 90, spdef = 75, speed = 90 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "toxina", "olho_critico" }, evYield = { spatk = 1, speed = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 48, "terremoto" } },
	},
	-- #050 Diglett (ground)
	["diglett"] = {
		dex = 50, pokemon = true,
		types = { "terra" }, base = { hp = 10, atk = 55, def = 25, spatk = 35, spdef = 45, speed = 95 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "raizes", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "dugtrio", level = 26 } },
	},
	-- #051 Dugtrio (ground)
	["dugtrio"] = {
		dex = 51, pokemon = true,
		types = { "terra" }, base = { hp = 35, atk = 100, def = 50, spatk = 50, spdef = 70, speed = 120 },
		catchRate = 50, wildLevel = { 20, 32 }, abilities = { "raizes", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #052 Meowth (normal)
	["meowth"] = {
		dex = 52, pokemon = true,
		types = { "normal" }, base = { hp = 40, atk = 45, def = 35, spatk = 40, spdef = 40, speed = 90 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "persian", level = 28 } },
	},
	-- #053 Persian (normal)
	["persian"] = {
		dex = 53, pokemon = true,
		types = { "normal" }, base = { hp = 65, atk = 70, def = 60, spatk = 65, spdef = 65, speed = 115 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
	},
	-- #054 Psyduck (water)
	["psyduck"] = {
		dex = 54, pokemon = true,
		types = { "gelo" }, base = { hp = 50, atk = 52, def = 48, spatk = 65, spdef = 50, speed = 55 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "golduck", level = 33 } },
	},
	-- #055 Golduck (water)
	["golduck"] = {
		dex = 55, pokemon = true,
		types = { "gelo" }, base = { hp = 80, atk = 82, def = 78, spatk = 95, spdef = 80, speed = 85 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "nevasca" } },
	},
	-- #056 Mankey (fighting)
	["mankey"] = {
		dex = 56, pokemon = true,
		types = { "normal" }, base = { hp = 40, atk = 80, def = 35, spatk = 35, spdef = 45, speed = 70 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "primeape", level = 28 } },
	},
	-- #057 Primeape (fighting)
	["primeape"] = {
		dex = 57, pokemon = true,
		types = { "normal" }, base = { hp = 65, atk = 105, def = 60, spatk = 60, spdef = 70, speed = 95 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #058 Growlithe (fire)
	["growlithe"] = {
		dex = 58, pokemon = true,
		types = { "fogo" }, base = { hp = 55, atk = 70, def = 45, spatk = 70, spdef = 50, speed = 60 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_igneo", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "arcanine", item = 9980 } },
	},
	-- #059 Arcanine (fire)
	["arcanine"] = {
		dex = 59, pokemon = true,
		types = { "fogo" }, base = { hp = 90, atk = 110, def = 80, spatk = 100, spdef = 80, speed = 95 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
	},
	-- #060 Poliwag (water)
	["poliwag"] = {
		dex = 60, pokemon = true,
		types = { "gelo" }, base = { hp = 40, atk = 50, def = 40, spatk = 40, spdef = 40, speed = 90 },
		catchRate = 255, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "poliwhirl", level = 25 } },
	},
	-- #061 Poliwhirl (water)
	["poliwhirl"] = {
		dex = 61, pokemon = true,
		types = { "gelo" }, base = { hp = 65, atk = 65, def = 65, spatk = 50, spdef = 50, speed = 90 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "poliwrath", item = 9942 } },
	},
	-- #062 Poliwrath (water/fighting)
	["poliwrath"] = {
		dex = 62, pokemon = true,
		types = { "gelo", "normal" }, base = { hp = 90, atk = 95, def = 95, spatk = 70, spdef = 90, speed = 70 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "furia" }, evYield = { def = 3 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "pancada_sismica" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
	},
	-- #063 Abra (psychic)
	["abra"] = {
		dex = 63, pokemon = true,
		types = { "sagrado" }, base = { hp = 25, atk = 20, def = 15, spatk = 105, spdef = 55, speed = 90 },
		catchRate = 200, wildLevel = { 10, 20 }, abilities = { "aura_sagrada", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "concentracao" }, { 38, "julgamento" } },
		evolutions = { { to = "kadabra", level = 16 } },
	},
	-- #064 Kadabra (psychic)
	["kadabra"] = {
		dex = 64, pokemon = true,
		types = { "sagrado" }, base = { hp = 40, atk = 35, def = 30, spatk = 120, spdef = 70, speed = 105 },
		catchRate = 100, wildLevel = { 20, 32 }, abilities = { "aura_sagrada", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "concentracao" }, { 38, "julgamento" } },
		evolutions = { { to = "alakazam", level = 38 } },
	},
	-- #065 Alakazam (psychic)
	["alakazam"] = {
		dex = 65, pokemon = true,
		types = { "sagrado" }, base = { hp = 55, atk = 50, def = 45, spatk = 135, spdef = 95, speed = 120 },
		catchRate = 50, wildLevel = { 30, 45 }, abilities = { "aura_sagrada", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "concentracao" }, { 38, "julgamento" } },
	},
	-- #066 Machop (fighting)
	["machop"] = {
		dex = 66, pokemon = true,
		types = { "normal" }, base = { hp = 70, atk = 80, def = 50, spatk = 35, spdef = 35, speed = 35 },
		catchRate = 180, wildLevel = { 10, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "machoke", level = 28 } },
	},
	-- #067 Machoke (fighting)
	["machoke"] = {
		dex = 67, pokemon = true,
		types = { "normal" }, base = { hp = 80, atk = 100, def = 70, spatk = 50, spdef = 60, speed = 45 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "machamp", level = 38 } },
	},
	-- #068 Machamp (fighting)
	["machamp"] = {
		dex = 68, pokemon = true,
		types = { "normal" }, base = { hp = 90, atk = 130, def = 80, spatk = 65, spdef = 85, speed = 55 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 3 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
	},
	-- #069 Bellsprout (grass/poison)
	["bellsprout"] = {
		dex = 69, pokemon = true,
		types = { "terra" }, base = { hp = 50, atk = 75, def = 35, spatk = 70, spdef = 30, speed = 40 },
		catchRate = 255, wildLevel = { 10, 20 }, abilities = { "raizes", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "recuperar" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "weepinbell", level = 21 } },
	},
	-- #070 Weepinbell (grass/poison)
	["weepinbell"] = {
		dex = 70, pokemon = true,
		types = { "terra" }, base = { hp = 65, atk = 90, def = 50, spatk = 85, spdef = 45, speed = 55 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "raizes", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "recuperar" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
		evolutions = { { to = "victreebel", item = 9942 } },
	},
	-- #071 Victreebel (grass/poison)
	["victreebel"] = {
		dex = 71, pokemon = true,
		types = { "terra" }, base = { hp = 80, atk = 105, def = 65, spatk = 100, spdef = 70, speed = 70 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "raizes", "furia" }, evYield = { atk = 3 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "ferroada" }, { 22, "recuperar" }, { 30, "pedra_afiada" }, { 38, "terremoto" } },
	},
	-- #072 Tentacool (water/poison)
	["tentacool"] = {
		dex = 72, pokemon = true,
		types = { "gelo", "terra" }, base = { hp = 40, atk = 40, def = 35, spatk = 50, spdef = 100, speed = 70 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "ferroada" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "nevasca" }, { 48, "terremoto" } },
		evolutions = { { to = "tentacruel", level = 30 } },
	},
	-- #073 Tentacruel (water/poison)
	["tentacruel"] = {
		dex = 73, pokemon = true,
		types = { "gelo", "terra" }, base = { hp = 80, atk = 70, def = 65, spatk = 80, spdef = 120, speed = 100 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "ferroada" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "nevasca" }, { 48, "terremoto" } },
	},
	-- #074 Geodude (rock/ground)
	["geodude"] = {
		dex = 74, pokemon = true,
		types = { "terra" }, base = { hp = 40, atk = 80, def = 100, spatk = 30, spdef = 30, speed = 20 },
		catchRate = 255, wildLevel = { 10, 20 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "pedra_afiada" }, { 22, "endurecer" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
		evolutions = { { to = "graveler", level = 25 } },
	},
	-- #075 Graveler (rock/ground)
	["graveler"] = {
		dex = 75, pokemon = true,
		types = { "terra" }, base = { hp = 55, atk = 95, def = 115, spatk = 45, spdef = 45, speed = 35 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "pedra_afiada" }, { 22, "endurecer" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
		evolutions = { { to = "golem", level = 38 } },
	},
	-- #076 Golem (rock/ground)
	["golem"] = {
		dex = 76, pokemon = true,
		types = { "terra" }, base = { hp = 80, atk = 120, def = 130, spatk = 55, spdef = 65, speed = 45 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 3 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "pedra_afiada" }, { 22, "endurecer" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
	},
	-- #077 Ponyta (fire)
	["ponyta"] = {
		dex = 77, pokemon = true,
		types = { "fogo" }, base = { hp = 50, atk = 85, def = 55, spatk = 65, spdef = 65, speed = 90 },
		catchRate = 190, wildLevel = { 20, 32 }, abilities = { "corpo_igneo", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "rapidash", level = 40 } },
	},
	-- #078 Rapidash (fire)
	["rapidash"] = {
		dex = 78, pokemon = true,
		types = { "fogo" }, base = { hp = 65, atk = 100, def = 70, spatk = 80, spdef = 80, speed = 105 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
	},
	-- #079 Slowpoke (water/psychic)
	["slowpoke"] = {
		dex = 79, pokemon = true,
		types = { "gelo", "sagrado" }, base = { hp = 90, atk = 65, def = 65, spatk = 40, spdef = 40, speed = 15 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "regeneracao" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "luz_sagrada" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 30, "faisca" }, { 38, "nevasca" }, { 48, "julgamento" } },
		evolutions = { { to = "slowbro", level = 37 } },
	},
	-- #080 Slowbro (water/psychic)
	["slowbro"] = {
		dex = 80, pokemon = true,
		types = { "gelo", "sagrado" }, base = { hp = 95, atk = 75, def = 110, spatk = 100, spdef = 80, speed = 30 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "luz_sagrada" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "faisca" }, { 38, "nevasca" }, { 48, "julgamento" } },
	},
	-- #081 Magnemite (electric/steel)
	["magnemite"] = {
		dex = 81, pokemon = true,
		types = { "energia", "normal" }, base = { hp = 25, atk = 35, def = 70, spatk = 95, spdef = 55, speed = 45 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "condutor", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "endurecer" }, { 16, "trovao" }, { 30, "pedra_afiada" }, { 38, "tempestade" }, { 48, "pancada_sismica" } },
		evolutions = { { to = "magneton", level = 30 } },
	},
	-- #082 Magneton (electric/steel)
	["magneton"] = {
		dex = 82, pokemon = true,
		types = { "energia", "normal" }, base = { hp = 50, atk = 60, def = 95, spatk = 120, spdef = 70, speed = 70 },
		catchRate = 60, wildLevel = { 20, 32 }, abilities = { "condutor", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "endurecer" }, { 16, "trovao" }, { 30, "pedra_afiada" }, { 38, "tempestade" }, { 48, "pancada_sismica" } },
	},
	-- #083 Farfetch'd (normal/flying)
	["farfetch'd"] = {
		dex = 83, pokemon = true,
		types = { "normal" }, base = { hp = 52, atk = 90, def = 55, spatk = 58, spdef = 62, speed = 60 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
	},
	-- #084 Doduo (normal/flying)
	["doduo"] = {
		dex = 84, pokemon = true,
		types = { "normal" }, base = { hp = 35, atk = 85, def = 45, spatk = 35, spdef = 35, speed = 75 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
		evolutions = { { to = "dodrio", level = 31 } },
	},
	-- #085 Dodrio (normal/flying)
	["dodrio"] = {
		dex = 85, pokemon = true,
		types = { "normal" }, base = { hp = 60, atk = 110, def = 70, spatk = 60, spdef = 60, speed = 110 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 9, "garra_feroz" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "furia_selvagem" }, { 48, "tempestade" } },
	},
	-- #086 Seel (water)
	["seel"] = {
		dex = 86, pokemon = true,
		types = { "gelo" }, base = { hp = 65, atk = 45, def = 55, spatk = 45, spdef = 70, speed = 45 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "dewgong", level = 34 } },
	},
	-- #087 Dewgong (water/ice)
	["dewgong"] = {
		dex = 87, pokemon = true,
		types = { "gelo" }, base = { hp = 90, atk = 70, def = 80, spatk = 70, spdef = 95, speed = 70 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 38, "nevasca" } },
	},
	-- #088 Grimer (poison)
	["grimer"] = {
		dex = 88, pokemon = true,
		types = { "terra" }, base = { hp = 80, atk = 80, def = 50, spatk = 40, spdef = 50, speed = 25 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "toxina", "regeneracao" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "muk", level = 38 } },
	},
	-- #089 Muk (poison)
	["muk"] = {
		dex = 89, pokemon = true,
		types = { "terra" }, base = { hp = 105, atk = 105, def = 75, spatk = 65, spdef = 100, speed = 50 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "toxina", "regeneracao" }, evYield = { hp = 1, atk = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #090 Shellder (water)
	["shellder"] = {
		dex = 90, pokemon = true,
		types = { "gelo" }, base = { hp = 30, atk = 65, def = 100, spatk = 45, spdef = 25, speed = 40 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "cloyster", item = 9942 } },
	},
	-- #091 Cloyster (water/ice)
	["cloyster"] = {
		dex = 91, pokemon = true,
		types = { "gelo" }, base = { hp = 50, atk = 95, def = 180, spatk = 85, spdef = 45, speed = 70 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 38, "nevasca" } },
	},
	-- #092 Gastly (ghost/poison)
	["gastly"] = {
		dex = 92, pokemon = true,
		types = { "trevas", "terra" }, base = { hp = 30, atk = 35, def = 30, spatk = 100, spdef = 35, speed = 80 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "sanguessuga", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "toque_sombrio" }, { 9, "ferroada" }, { 16, "drenar_vida" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "ceifar" }, { 48, "terremoto" } },
		evolutions = { { to = "haunter", level = 25 } },
	},
	-- #093 Haunter (ghost/poison)
	["haunter"] = {
		dex = 93, pokemon = true,
		types = { "trevas", "terra" }, base = { hp = 45, atk = 50, def = 45, spatk = 115, spdef = 55, speed = 95 },
		catchRate = 90, wildLevel = { 20, 32 }, abilities = { "sanguessuga", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "toque_sombrio" }, { 9, "ferroada" }, { 16, "drenar_vida" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "ceifar" }, { 48, "terremoto" } },
		evolutions = { { to = "gengar", level = 38 } },
	},
	-- #094 Gengar (ghost/poison)
	["gengar"] = {
		dex = 94, pokemon = true,
		types = { "trevas", "terra" }, base = { hp = 60, atk = 65, def = 60, spatk = 130, spdef = 75, speed = 110 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "sanguessuga", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "toque_sombrio" }, { 9, "ferroada" }, { 16, "drenar_vida" }, { 22, "concentracao" }, { 30, "pedra_afiada" }, { 38, "ceifar" }, { 48, "terremoto" } },
	},
	-- #095 Onix (rock/ground)
	["onix"] = {
		dex = 95, pokemon = true,
		types = { "terra" }, base = { hp = 35, atk = 45, def = 160, spatk = 30, spdef = 45, speed = 70 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "pedra_afiada" }, { 22, "endurecer" }, { 30, "pancada_sismica" }, { 38, "terremoto" } },
	},
	-- #096 Drowzee (psychic)
	["drowzee"] = {
		dex = 96, pokemon = true,
		types = { "sagrado" }, base = { hp = 60, atk = 48, def = 45, spatk = 43, spdef = 90, speed = 42 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "aura_sagrada", "carapaca" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "julgamento" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "hypno", level = 26 } },
	},
	-- #097 Hypno (psychic)
	["hypno"] = {
		dex = 97, pokemon = true,
		types = { "sagrado" }, base = { hp = 85, atk = 73, def = 70, spatk = 73, spdef = 115, speed = 67 },
		catchRate = 75, wildLevel = { 30, 45 }, abilities = { "aura_sagrada", "carapaca" }, evYield = { spdef = 2 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "julgamento" }, { 48, "furia_selvagem" } },
	},
	-- #098 Krabby (water)
	["krabby"] = {
		dex = 98, pokemon = true,
		types = { "gelo" }, base = { hp = 30, atk = 105, def = 90, spatk = 25, spdef = 25, speed = 50 },
		catchRate = 225, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "kingler", level = 28 } },
	},
	-- #099 Kingler (water)
	["kingler"] = {
		dex = 99, pokemon = true,
		types = { "gelo" }, base = { hp = 55, atk = 130, def = 115, spatk = 50, spdef = 50, speed = 75 },
		catchRate = 60, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
	},
	-- #100 Voltorb (electric)
	["voltorb"] = {
		dex = 100, pokemon = true,
		types = { "energia" }, base = { hp = 40, atk = 30, def = 50, spatk = 55, spdef = 55, speed = 100 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 38, "tempestade" } },
		evolutions = { { to = "electrode", level = 30 } },
	},
	-- #101 Electrode (electric)
	["electrode"] = {
		dex = 101, pokemon = true,
		types = { "energia" }, base = { hp = 60, atk = 50, def = 70, spatk = 80, spdef = 80, speed = 150 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 38, "tempestade" } },
	},
	-- #102 Exeggcute (grass/psychic)
	["exeggcute"] = {
		dex = 102, pokemon = true,
		types = { "terra", "sagrado" }, base = { hp = 60, atk = 40, def = 80, spatk = 60, spdef = 45, speed = 40 },
		catchRate = 90, wildLevel = { 10, 20 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "luz_sagrada" }, { 16, "ferroada" }, { 22, "endurecer" }, { 30, "faisca" }, { 38, "terremoto" }, { 48, "julgamento" } },
		evolutions = { { to = "exeggutor", item = 9942 } },
	},
	-- #103 Exeggutor (grass/psychic)
	["exeggutor"] = {
		dex = 103, pokemon = true,
		types = { "terra", "sagrado" }, base = { hp = 95, atk = 95, def = 85, spatk = 125, spdef = 75, speed = 55 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "raizes", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "luz_sagrada" }, { 16, "ferroada" }, { 22, "recuperar" }, { 30, "faisca" }, { 38, "terremoto" }, { 48, "julgamento" } },
	},
	-- #104 Cubone (ground)
	["cubone"] = {
		dex = 104, pokemon = true,
		types = { "terra" }, base = { hp = 50, atk = 50, def = 95, spatk = 40, spdef = 50, speed = 35 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "marowak", level = 28 } },
	},
	-- #105 Marowak (ground)
	["marowak"] = {
		dex = 105, pokemon = true,
		types = { "terra" }, base = { hp = 60, atk = 80, def = 110, spatk = 50, spdef = 80, speed = 45 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "mordida" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #106 Hitmonlee (fighting)
	["hitmonlee"] = {
		dex = 106, pokemon = true,
		types = { "normal" }, base = { hp = 50, atk = 120, def = 53, spatk = 35, spdef = 110, speed = 87 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #107 Hitmonchan (fighting)
	["hitmonchan"] = {
		dex = 107, pokemon = true,
		types = { "normal" }, base = { hp = 50, atk = 105, def = 79, spatk = 35, spdef = 110, speed = 76 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "ferocidade", "carapaca" }, evYield = { spdef = 2 },
		moves = { { 1, "investida" }, { 5, "pancada_sismica" }, { 9, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #108 Lickitung (normal)
	["lickitung"] = {
		dex = 108, pokemon = true,
		types = { "normal" }, base = { hp = 90, atk = 55, def = 75, spatk = 60, spdef = 75, speed = 30 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #109 Koffing (poison)
	["koffing"] = {
		dex = 109, pokemon = true,
		types = { "terra" }, base = { hp = 40, atk = 65, def = 95, spatk = 60, spdef = 45, speed = 35 },
		catchRate = 190, wildLevel = { 10, 20 }, abilities = { "toxina", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "weezing", level = 35 } },
	},
	-- #110 Weezing (poison)
	["weezing"] = {
		dex = 110, pokemon = true,
		types = { "terra" }, base = { hp = 65, atk = 90, def = 120, spatk = 85, spdef = 70, speed = 60 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "toxina", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "ferroada" }, { 9, "mordida" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "terremoto" }, { 48, "furia_selvagem" } },
	},
	-- #111 Rhyhorn (ground/rock)
	["rhyhorn"] = {
		dex = 111, pokemon = true,
		types = { "terra" }, base = { hp = 80, atk = 85, def = 95, spatk = 30, spdef = 30, speed = 25 },
		catchRate = 120, wildLevel = { 10, 20 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "pedrada" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 38, "terremoto" } },
		evolutions = { { to = "rhydon", level = 42 } },
	},
	-- #112 Rhydon (ground/rock)
	["rhydon"] = {
		dex = 112, pokemon = true,
		types = { "terra" }, base = { hp = 105, atk = 130, def = 120, spatk = 45, spdef = 45, speed = 40 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "raizes", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "pedra_afiada" }, { 9, "pedrada" }, { 16, "pancada_sismica" }, { 22, "endurecer" }, { 38, "terremoto" } },
	},
	-- #113 Chansey (normal)
	["chansey"] = {
		dex = 113, pokemon = true,
		types = { "normal" }, base = { hp = 250, atk = 5, def = 5, spatk = 35, spdef = 105, speed = 50 },
		catchRate = 30, wildLevel = { 20, 32 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #114 Tangela (grass)
	["tangela"] = {
		dex = 114, pokemon = true,
		types = { "terra" }, base = { hp = 65, atk = 55, def = 115, spatk = 100, spdef = 40, speed = 60 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "raizes", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "mordida" }, { 16, "ferroada" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "terremoto" } },
	},
	-- #115 Kangaskhan (normal)
	["kangaskhan"] = {
		dex = 115, pokemon = true,
		types = { "normal" }, base = { hp = 105, atk = 95, def = 80, spatk = 40, spdef = 80, speed = 90 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
	},
	-- #116 Horsea (water)
	["horsea"] = {
		dex = 116, pokemon = true,
		types = { "gelo" }, base = { hp = 30, atk = 40, def = 70, spatk = 70, spdef = 25, speed = 60 },
		catchRate = 225, wildLevel = { 3, 10 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "seadra", level = 32 } },
	},
	-- #117 Seadra (water)
	["seadra"] = {
		dex = 117, pokemon = true,
		types = { "gelo" }, base = { hp = 55, atk = 65, def = 95, spatk = 95, spdef = 45, speed = 85 },
		catchRate = 75, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "couro_grosso" }, evYield = { def = 1, spatk = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
	},
	-- #118 Goldeen (water)
	["goldeen"] = {
		dex = 118, pokemon = true,
		types = { "gelo" }, base = { hp = 45, atk = 67, def = 60, spatk = 35, spdef = 50, speed = 63 },
		catchRate = 225, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "seaking", level = 33 } },
	},
	-- #119 Seaking (water)
	["seaking"] = {
		dex = 119, pokemon = true,
		types = { "gelo" }, base = { hp = 80, atk = 92, def = 65, spatk = 65, spdef = 80, speed = 68 },
		catchRate = 60, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 30, "garra_feroz" }, { 38, "nevasca" }, { 48, "furia_selvagem" } },
	},
	-- #120 Staryu (water)
	["staryu"] = {
		dex = 120, pokemon = true,
		types = { "gelo" }, base = { hp = 30, atk = 45, def = 55, spatk = 70, spdef = 55, speed = 85 },
		catchRate = 225, wildLevel = { 10, 20 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "starmie", item = 9942 } },
	},
	-- #121 Starmie (water/psychic)
	["starmie"] = {
		dex = 121, pokemon = true,
		types = { "gelo", "sagrado" }, base = { hp = 60, atk = 75, def = 85, spatk = 100, spdef = 85, speed = 115 },
		catchRate = 60, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "luz_sagrada" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "faisca" }, { 38, "nevasca" }, { 48, "julgamento" } },
	},
	-- #122 Mr. Mime (psychic/fairy)
	["mr. mime"] = {
		dex = 122, pokemon = true,
		types = { "sagrado" }, base = { hp = 40, atk = 45, def = 65, spatk = 100, spdef = 120, speed = 90 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "aura_sagrada", "carapaca" }, evYield = { spdef = 2 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 16, "faisca" }, { 22, "concentracao" }, { 30, "recuperar" }, { 38, "julgamento" } },
	},
	-- #123 Scyther (bug/flying)
	["scyther"] = {
		dex = 123, pokemon = true,
		types = { "terra", "normal" }, base = { hp = 70, atk = 110, def = 80, spatk = 55, spdef = 80, speed = 105 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "toxina", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "garra_feroz" }, { 16, "ferroada" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "pedra_afiada" }, { 48, "tempestade" } },
	},
	-- #124 Jynx (ice/psychic)
	["jynx"] = {
		dex = 124, pokemon = true,
		types = { "gelo", "sagrado" }, base = { hp = 65, atk = 50, def = 35, spatk = 115, spdef = 95, speed = 95 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "corpo_gelido", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "luz_sagrada" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "faisca" }, { 38, "nevasca" }, { 48, "julgamento" } },
	},
	-- #125 Electabuzz (electric)
	["electabuzz"] = {
		dex = 125, pokemon = true,
		types = { "energia" }, base = { hp = 65, atk = 83, def = 57, spatk = 95, spdef = 85, speed = 105 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 38, "tempestade" } },
	},
	-- #126 Magmar (fire)
	["magmar"] = {
		dex = 126, pokemon = true,
		types = { "fogo" }, base = { hp = 65, atk = 95, def = 57, spatk = 100, spdef = 85, speed = 93 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "olho_critico" }, evYield = { spatk = 2 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" } },
	},
	-- #127 Pinsir (bug)
	["pinsir"] = {
		dex = 127, pokemon = true,
		types = { "terra" }, base = { hp = 65, atk = 125, def = 100, spatk = 55, spdef = 70, speed = 85 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "toxina", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "teia" }, { 9, "mordida" }, { 16, "ferroada" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "pedra_afiada" }, { 48, "furia_selvagem" } },
	},
	-- #128 Tauros (normal)
	["tauros"] = {
		dex = 128, pokemon = true,
		types = { "normal" }, base = { hp = 75, atk = 100, def = 95, spatk = 40, spdef = 70, speed = 110 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "ferocidade", "pes_ligeiros" }, evYield = { atk = 1, speed = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "endurecer" }, { 38, "furia_selvagem" } },
	},
	-- #129 Magikarp (water)
	["magikarp"] = {
		dex = 129, pokemon = true,
		types = { "gelo" }, base = { hp = 20, atk = 10, def = 55, spatk = 15, spdef = 20, speed = 80 },
		catchRate = 255, wildLevel = { 3, 10 }, abilities = { "corpo_gelido", "pes_ligeiros" }, evYield = { speed = 1 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "endurecer" }, { 30, "concentracao" }, { 38, "nevasca" } },
		evolutions = { { to = "gyarados", level = 20 } },
	},
	-- #130 Gyarados (water/flying)
	["gyarados"] = {
		dex = 130, pokemon = true,
		types = { "gelo", "normal" }, base = { hp = 95, atk = 125, def = 79, spatk = 60, spdef = 100, speed = 81 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "garra_feroz" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "nevasca" }, { 48, "tempestade" } },
	},
	-- #131 Lapras (water/ice)
	["lapras"] = {
		dex = 131, pokemon = true,
		types = { "gelo" }, base = { hp = 130, atk = 85, def = 80, spatk = 85, spdef = 95, speed = 60 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 38, "nevasca" } },
	},
	-- #132 Ditto (normal)
	["ditto"] = {
		dex = 132, pokemon = true,
		types = { "normal" }, base = { hp = 48, atk = 48, def = 48, spatk = 48, spdef = 48, speed = 48 },
		catchRate = 35, wildLevel = { 3, 10 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "endurecer" }, { 38, "furia_selvagem" } },
	},
	-- #133 Eevee (normal)
	["eevee"] = {
		dex = 133, pokemon = true,
		types = { "normal" }, base = { hp = 55, atk = 55, def = 50, spatk = 45, spdef = 65, speed = 55 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "ferocidade", "carapaca" }, evYield = { spdef = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
		evolutions = { { to = "vaporeon", item = 9942 }, { to = "jolteon", item = 9941 }, { to = "flareon", item = 9980 } },
	},
	-- #134 Vaporeon (water)
	["vaporeon"] = {
		dex = 134, pokemon = true,
		types = { "gelo" }, base = { hp = 130, atk = 65, def = 60, spatk = 110, spdef = 95, speed = 65 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_gelido", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "mordida" }, { 16, "sopro_glacial" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "nevasca" } },
	},
	-- #135 Jolteon (electric)
	["jolteon"] = {
		dex = 135, pokemon = true,
		types = { "energia" }, base = { hp = 65, atk = 65, def = 60, spatk = 110, spdef = 95, speed = 130 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "condutor", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "mordida" }, { 16, "trovao" }, { 22, "concentracao" }, { 38, "tempestade" } },
	},
	-- #136 Flareon (fire)
	["flareon"] = {
		dex = 136, pokemon = true,
		types = { "fogo" }, base = { hp = 65, atk = 130, def = 60, spatk = 95, spdef = 110, speed = 65 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "corpo_igneo", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "garra_feroz" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
	},
	-- #137 Porygon (normal)
	["porygon"] = {
		dex = 137, pokemon = true,
		types = { "normal" }, base = { hp = 65, atk = 60, def = 70, spatk = 85, spdef = 75, speed = 40 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "ferocidade", "olho_critico" }, evYield = { spatk = 1 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "concentracao" }, { 38, "furia_selvagem" } },
	},
	-- #138 Omanyte (rock/water)
	["omanyte"] = {
		dex = 138, pokemon = true,
		types = { "terra", "gelo" }, base = { hp = 35, atk = 40, def = 100, spatk = 90, spdef = 55, speed = 35 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "estilhaco_de_gelo" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "sopro_glacial" }, { 38, "terremoto" }, { 48, "nevasca" } },
		evolutions = { { to = "omastar", level = 40 } },
	},
	-- #139 Omastar (rock/water)
	["omastar"] = {
		dex = 139, pokemon = true,
		types = { "terra", "gelo" }, base = { hp = 70, atk = 60, def = 125, spatk = 115, spdef = 70, speed = 55 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 2 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "estilhaco_de_gelo" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "sopro_glacial" }, { 38, "terremoto" }, { 48, "nevasca" } },
	},
	-- #140 Kabuto (rock/water)
	["kabuto"] = {
		dex = 140, pokemon = true,
		types = { "terra", "gelo" }, base = { hp = 30, atk = 80, def = 90, spatk = 55, spdef = 45, speed = 55 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "carapaca", "couro_grosso" }, evYield = { def = 1 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "estilhaco_de_gelo" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "sopro_glacial" }, { 38, "terremoto" }, { 48, "nevasca" } },
		evolutions = { { to = "kabutops", level = 40 } },
	},
	-- #141 Kabutops (rock/water)
	["kabutops"] = {
		dex = 141, pokemon = true,
		types = { "terra", "gelo" }, base = { hp = 60, atk = 115, def = 105, spatk = 65, spdef = 70, speed = 80 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "carapaca", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "estilhaco_de_gelo" }, { 16, "pedra_afiada" }, { 22, "endurecer" }, { 30, "sopro_glacial" }, { 38, "terremoto" }, { 48, "nevasca" } },
	},
	-- #142 Aerodactyl (rock/flying)
	["aerodactyl"] = {
		dex = 142, pokemon = true,
		types = { "terra", "normal" }, base = { hp = 80, atk = 105, def = 65, spatk = 60, spdef = 75, speed = 130 },
		catchRate = 45, wildLevel = { 30, 45 }, abilities = { "carapaca", "pes_ligeiros" }, evYield = { speed = 2 },
		moves = { { 1, "investida" }, { 5, "pedrada" }, { 9, "garra_feroz" }, { 16, "pedra_afiada" }, { 22, "recuperar" }, { 38, "terremoto" }, { 48, "tempestade" } },
	},
	-- #143 Snorlax (normal)
	["snorlax"] = {
		dex = 143, pokemon = true,
		types = { "normal" }, base = { hp = 160, atk = 110, def = 65, spatk = 65, spdef = 110, speed = 30 },
		catchRate = 25, wildLevel = { 30, 45 }, abilities = { "ferocidade", "regeneracao" }, evYield = { hp = 2 },
		moves = { { 1, "investida" }, { 5, "mordida" }, { 16, "garra_feroz" }, { 22, "recuperar" }, { 38, "furia_selvagem" } },
	},
	-- #144 Articuno (ice/flying) lendário
	["articuno"] = {
		dex = 144, pokemon = true,
		types = { "gelo", "normal" }, base = { hp = 90, atk = 85, def = 100, spatk = 95, spdef = 125, speed = 85 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "corpo_gelido", "carapaca" }, evYield = { spdef = 3 },
		moves = { { 1, "investida" }, { 5, "estilhaco_de_gelo" }, { 9, "garra_feroz" }, { 16, "sopro_glacial" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "nevasca" }, { 48, "tempestade" } },
	},
	-- #145 Zapdos (electric/flying) lendário
	["zapdos"] = {
		dex = 145, pokemon = true,
		types = { "energia", "normal" }, base = { hp = 90, atk = 90, def = 85, spatk = 125, spdef = 90, speed = 100 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "condutor", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "faisca" }, { 9, "garra_feroz" }, { 16, "trovao" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "tempestade" } },
	},
	-- #146 Moltres (fire/flying) lendário
	["moltres"] = {
		dex = 146, pokemon = true,
		types = { "fogo", "normal" }, base = { hp = 90, atk = 100, def = 90, spatk = 125, spdef = 85, speed = 90 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "corpo_igneo", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "garra_feroz" }, { 16, "sopro_de_fogo" }, { 22, "endurecer" }, { 30, "pedrada" }, { 38, "erupcao" }, { 48, "tempestade" } },
	},
	-- #147 Dratini (dragon)
	["dratini"] = {
		dex = 147, pokemon = true,
		types = { "fogo" }, base = { hp = 41, atk = 64, def = 45, spatk = 50, spdef = 50, speed = 50 },
		catchRate = 45, wildLevel = { 10, 20 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 1 },
		moves = { { 1, "investida" }, { 5, "garra_feroz" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "dragonair", level = 30 } },
	},
	-- #148 Dragonair (dragon)
	["dragonair"] = {
		dex = 148, pokemon = true,
		types = { "fogo" }, base = { hp = 61, atk = 84, def = 65, spatk = 70, spdef = 70, speed = 70 },
		catchRate = 45, wildLevel = { 20, 32 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2 },
		moves = { { 1, "investida" }, { 5, "garra_feroz" }, { 9, "mordida" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 38, "erupcao" }, { 48, "furia_selvagem" } },
		evolutions = { { to = "dragonite", level = 55 } },
	},
	-- #149 Dragonite (dragon/flying)
	["dragonite"] = {
		dex = 149, pokemon = true,
		types = { "fogo", "normal" }, base = { hp = 91, atk = 134, def = 95, spatk = 100, spdef = 100, speed = 80 },
		catchRate = 45, wildLevel = { 45, 60 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 3 },
		moves = { { 1, "investida" }, { 5, "garra_feroz" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "erupcao" }, { 48, "tempestade" } },
	},
	-- #150 Mewtwo (psychic) lendário
	["mewtwo"] = {
		dex = 150, pokemon = true,
		types = { "sagrado" }, base = { hp = 106, atk = 110, def = 90, spatk = 154, spdef = 90, speed = 130 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "aura_sagrada", "olho_critico" }, evYield = { spatk = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "recuperar" }, { 30, "concentracao" }, { 38, "julgamento" } },
	},
	-- #151 Mew (psychic) lendário
	["mew"] = {
		dex = 151, pokemon = true,
		types = { "sagrado" }, base = { hp = 100, atk = 100, def = 100, spatk = 100, spdef = 100, speed = 100 },
		catchRate = 45, wildLevel = { 50, 60 }, abilities = { "aura_sagrada", "regeneracao" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "mordida" }, { 16, "faisca" }, { 22, "endurecer" }, { 30, "garra_feroz" }, { 38, "julgamento" }, { 48, "furia_selvagem" } },
	},
	-- #249 Lugia (psychic/flying) lendário
	["lugia"] = {
		dex = 249, pokemon = true,
		types = { "sagrado", "normal" }, base = { hp = 106, atk = 90, def = 130, spatk = 90, spdef = 154, speed = 110 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "aura_sagrada", "carapaca" }, evYield = { spdef = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "garra_feroz" }, { 16, "faisca" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "julgamento" }, { 48, "tempestade" } },
	},
	-- #250 Ho-Oh (fire/flying) lendário
	["ho-oh"] = {
		dex = 250, pokemon = true,
		types = { "fogo", "normal" }, base = { hp = 106, atk = 130, def = 90, spatk = 110, spdef = 154, speed = 90 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "corpo_igneo", "carapaca" }, evYield = { spdef = 3 },
		moves = { { 1, "investida" }, { 5, "brasa" }, { 9, "garra_feroz" }, { 16, "sopro_de_fogo" }, { 22, "concentracao" }, { 30, "pedrada" }, { 38, "erupcao" }, { 48, "tempestade" } },
	},
	-- #251 Celebi (psychic/grass) lendário
	["celebi"] = {
		dex = 251, pokemon = true,
		types = { "sagrado", "terra" }, base = { hp = 100, atk = 100, def = 100, spatk = 100, spdef = 100, speed = 100 },
		catchRate = 45, wildLevel = { 50, 60 }, abilities = { "aura_sagrada", "regeneracao" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "luz_sagrada" }, { 9, "teia" }, { 16, "faisca" }, { 22, "endurecer" }, { 30, "ferroada" }, { 38, "julgamento" }, { 48, "terremoto" } },
	},
	-- #384 Rayquaza (dragon/flying) lendário
	["rayquaza"] = {
		dex = 384, pokemon = true,
		types = { "fogo", "normal" }, base = { hp = 105, atk = 150, def = 90, spatk = 150, spdef = 90, speed = 95 },
		catchRate = 45, wildLevel = { 50, 60 }, abilities = { "ferocidade", "furia" }, evYield = { atk = 2, spatk = 1 },
		moves = { { 1, "investida" }, { 5, "garra_feroz" }, { 16, "sopro_de_fogo" }, { 22, "recuperar" }, { 30, "pedrada" }, { 38, "erupcao" }, { 48, "tempestade" } },
	},
	-- #385 Jirachi (steel/psychic) lendário
	["jirachi"] = {
		dex = 385, pokemon = true,
		types = { "normal", "sagrado" }, base = { hp = 100, atk = 100, def = 100, spatk = 100, spdef = 100, speed = 100 },
		catchRate = 3, wildLevel = { 50, 60 }, abilities = { "carapaca", "regeneracao" }, evYield = { hp = 3 },
		moves = { { 1, "investida" }, { 5, "endurecer" }, { 9, "luz_sagrada" }, { 16, "pedra_afiada" }, { 30, "faisca" }, { 38, "pancada_sismica" }, { 48, "julgamento" } },
	},
}

for key, species in pairs(POKEMON) do
	TAMER_SPECIES[key] = species
end
