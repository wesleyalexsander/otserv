-- Golpes de clone (lógica em lib/pokemon.lua, "clones"). Carrega depois de pokemon_moves.lua e pokemon_species.lua
-- (gerados): troca o Double Team, que lá é um buff de defesa, e ensina o Team a quem aprende o Double Team.
--   clones: quantas cópias da criatura aparecem; cloneDuration: ms que elas ficam em campo

POKEMON_MOVES["pk_double_team"] = { name = "Double Team", type = "normal", icon = "Creature Illusion", clones = 1,
	cloneDuration = 15000, cooldown = 25000, effect = CONST_ME_TELEPORT }
POKEMON_MOVES["pk_team"] = { name = "Team", type = "normal", icon = "Summon Creature", clones = 3,
	cloneDuration = 15000, cooldown = 45000, effect = CONST_ME_TELEPORT }

-- Team: TEAM_LEVEL_GAP níveis depois do Double Team (no máximo no nível máximo)
local TEAM_LEVEL_GAP = 20

for _, species in pairs(POKEMON_SPECIES) do
	local moves = species.moves
	if moves then
		local doubleTeam, hasTeam
		for _, move in ipairs(moves) do
			if move[2] == "pk_double_team" then
				doubleTeam = move[1]
			elseif move[2] == "pk_team" then
				hasTeam = true
			end
		end
		if doubleTeam and not hasTeam then
			local level = math.min(POKEMON.maxLevel, doubleTeam + TEAM_LEVEL_GAP)
			local index = #moves + 1
			for i, move in ipairs(moves) do
				if move[1] > level then
					index = i
					break
				end
			end
			table.insert(moves, index, { level, "pk_team" })
		end
	end
end
