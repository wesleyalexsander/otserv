-- Aviso de PvP como toast no canto da tela (player:sendToast, data/scripts/lib/toast.lua):
-- "Fulano matou Ciclano com Pikachu" quando um jogador mata outro (com o Pokémon dele ou sem).
local KILL_FEED = {
	-- "all": todos os jogadores online veem; "involved": só quem matou e quem morreu
	scope = "all",
	color = "#ff6b6b",
	icon = "pvp",
}

-- quem matou (jogador) e o nome da espécie do Pokémon que deu o golpe final, se foi um Pokémon
local function resolveKiller(killer)
	if not killer then
		return nil
	end
	if killer:isPlayer() then
		return killer, nil
	end
	local master = killer:getMaster()
	if not master or not master:isPlayer() then
		return nil
	end
	local entry = Pokemon and Pokemon.entryBySummon(killer:getId())
	local pokemon = entry and entry.data and Pokemon.speciesName(entry.data.species) or killer:getName()
	return master, pokemon
end

local deathEvent = CreatureEvent("PvPKillFeed")

function deathEvent.onDeath(player, corpse, killer, mostDamageKiller)
	local killerPlayer, pokemon = resolveKiller(killer)
	if not killerPlayer then
		killerPlayer, pokemon = resolveKiller(mostDamageKiller)
	end
	if not killerPlayer or killerPlayer:getGuid() == player:getGuid() then
		return true
	end

	local text = pokemon and string.format("%s matou %s com %s", killerPlayer:getName(), player:getName(), pokemon)
		or string.format("%s matou %s", killerPlayer:getName(), player:getName())
	local receivers = KILL_FEED.scope == "all" and Game.getPlayers() or { killerPlayer, player }
	for _, receiver in ipairs(receivers) do
		receiver:sendToast("PvP", text, KILL_FEED.icon, KILL_FEED.color)
	end
	return true
end

deathEvent:register()

local loginEvent = CreatureEvent("PvPKillFeedLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PvPKillFeed")
	return true
end

loginEvent:register()
