-- Sets de equipamento do Pokémon com sprites nossas (fora da base de origem). Os itens vêm do
-- client/tools/pokesprites/import_items.py (items.json: server id 30162 em diante) e entram aqui nas mesmas tabelas do
-- lib/pokemon_sets.lua (gerado), que carrega antes deste. Mesmos campos de lá; chance = % de cair uma peça por boss derrotado.

local ITEMS = {
	-- Mimic (boss Mimic, monsters/mimic.xml)
	[30162] = { name = "Mimic Helmet", slot = "helmet", stats = { def = 28 }, elemental = { type = "ghost", value = 6 }, elementalText = "+6% Ghost" },
	[30163] = { name = "Mimic Armor", slot = "armor", stats = { def = 28 }, elemental = { type = "ghost", value = 6 }, elementalText = "+6% Ghost", passive = "Lick (30% ao receber dano, recarga 3s)", passiveCast = { moves = { "pk_lick" }, trigger = "hit", chance = 30, cooldown = 3000 } },
	[30164] = { name = "Mimic Boots", slot = "boots", stats = { atk = 26, hp = 8 }, elemental = { type = "ghost", value = 7 }, elementalText = "+7% Ghost" },
	[30165] = { name = "Mimic Shield", slot = "shield", stats = { def = 28, hp = 6 }, elemental = { type = "dark", value = 5 }, elementalText = "+5% Dark" },
	[30166] = { name = "Mimic Sword", slot = "weapon", stats = { atk = 28 }, elemental = { type = "ghost", value = 7 }, elementalText = "+7% Ghost", passive = "Crunch (25% ao causar dano, recarga 3s)", passiveCast = { moves = { "pk_crunch" }, trigger = "attack", chance = 25, cooldown = 3000 } },
	-- Shiny Mimic: o mesmo set, mais forte e mais raro
	[30167] = { name = "Shiny Mimic Helmet", slot = "helmet", stats = { def = 40 }, elemental = { type = "ghost", value = 9 }, elementalText = "+9% Ghost" },
	[30168] = { name = "Shiny Mimic Armor", slot = "armor", stats = { def = 40 }, elemental = { type = "ghost", value = 9 }, elementalText = "+9% Ghost", passive = "Hex (35% ao receber dano, recarga 3s)", passiveCast = { moves = { "pk_hex" }, trigger = "hit", chance = 35, cooldown = 3000 } },
	[30169] = { name = "Shiny Mimic Boots", slot = "boots", stats = { atk = 38, hp = 10 }, elemental = { type = "ghost", value = 10 }, elementalText = "+10% Ghost" },
	[30170] = { name = "Shiny Mimic Shield", slot = "shield", stats = { def = 40, hp = 8 }, elemental = { type = "dark", value = 8 }, elementalText = "+8% Dark" },
	[30171] = { name = "Shiny Mimic Sword", slot = "weapon", stats = { atk = 40 }, elemental = { type = "ghost", value = 10 }, elementalText = "+10% Ghost", passive = "Shadow Ball (30% ao causar dano, recarga 3s)", passiveCast = { moves = { "pk_shadow_ball" }, trigger = "attack", chance = 30, cooldown = 3000 } },
}

local SETS = {
	{ id = "mimic", name = "Mimic", category = "set", level = 165, tier = 3, chance = 20, source = "Boss Mimic", fullText = "Concede 10% de Dano GHOST", full = { { kind = "type", type = "ghost", value = 10 } }, drop = { species = { "mimic" } }, pieces = { 30162, 30163, 30164, 30165, 30166 } },
	{ id = "shiny_mimic", name = "Shiny Mimic", category = "set", level = 200, tier = 4, chance = 2, source = "Boss Mimic (raro)", fullText = "Concede 15% de Dano GHOST\nConcede 10% DMG em golpes Super Efetivos", full = { { kind = "type", type = "ghost", value = 15 }, { kind = "superEffective", value = 10 } }, drop = { species = { "mimic" } }, pieces = { 30167, 30168, 30169, 30170, 30171 } },
}

for itemId, piece in pairs(ITEMS) do
	POKEMON_EQUIP_ITEMS[itemId] = piece
end
for _, set in ipairs(SETS) do
	POKEMON_SETS[#POKEMON_SETS + 1] = set
	for _, itemId in ipairs(set.pieces) do
		if not POKEMON_SET_PIECES[itemId] then
			POKEMON_SET_PIECES[itemId] = { set = set, piece = POKEMON_EQUIP_ITEMS[itemId], slot = POKEMON_EQUIP_ITEMS[itemId].slot }
		end
	end
end
