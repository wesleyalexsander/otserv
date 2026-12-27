-- Tipos próprios do servidor (Cristal e Ouro, em POKEMON_TYPES de lib/pokemon_data.lua). Carrega depois de
-- pokemon_species.lua (gerado pela PokeAPI, que não conhece esses tipos) e troca os tipos das variantes Crystal/Gold
-- da base de origem: o tipo próprio entra no lugar do primeiro e fica o tipo principal que a espécie já tinha.
-- Para dar o tipo a outra espécie, acrescente aqui (nome da espécie em minúsculo, como em POKEMON_SPECIES).

local CUSTOM_SPECIES_TYPES = {
	["crystal onix"] = { "crystal", "rock" },
	["crystal steelix"] = { "crystal", "steel" },
	["gold magikarp"] = { "gold", "water" },
	["gold seaking"] = { "gold", "water" },
	["gold starmie"] = { "gold", "psychic" },
	["gold cloyster"] = { "gold", "ice" },
	["gold dewgong"] = { "gold", "ice" },
	["golden sudowoodo"] = { "gold", "rock" },
	["golden diggersby"] = { "gold", "ground" },
	["goldeon"] = { "gold" },
	["mega goldeon"] = { "gold" },
}

for name, types in pairs(CUSTOM_SPECIES_TYPES) do
	local species = POKEMON_SPECIES[name]
	if species then
		species.types = types
	else
		print(string.format("[Tipos próprios] espécie %s não existe", name))
	end
end
