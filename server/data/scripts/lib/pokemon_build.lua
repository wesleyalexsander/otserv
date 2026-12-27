-- Build do Pokémon (módulo game_pokebuild no client, opcode POKEMON_BUILD.opcode em creaturescripts/pokebuild.lua):
--   * IV: sortear de novo gasta 1 IV Reroll Ticket (POKEMON_BUILD.ticket)
--   * EV: o Pokémon ganha POKEMON_BUILD.evPerLevel pontos por nível (até POKEMON.maxEvTotal) e o jogador distribui; as
--     vitaminas e os EVs de batalha continuam entrando direto (tudo divide o mesmo limite de 510 / 252 por atributo)
--   * Set: 5 slots (helmet, armor, weapon, shield, boots). Os sets e tesouros são os da base de origem, com os status reais,
--     gerados em lib/pokemon_sets.lua (POKEMON_SETS, POKEMON_EQUIP_ITEMS, POKEMON_SET_PIECES) por tools/equipments/generate_equipments.py
-- Os itens equipados ficam guardados na esfera (campos eq_<slot>, lidos por Pokemon.read) e saem da mochila.

POKEMON_BUILD = {
	opcode = 221,
	ticket = 25377,      -- IV Reroll Ticket (gold token do Tibia, empilhável)
	evPerLevel = 5,
	debugStorage = 47150, -- /passivas: avisa no console cada passiva de peça que dispara
	-- chance de cair uma peça do set ao derrotar um Pokémon que o solta, em %, pelo tier do set
	dropChance = { [1] = 2, [2] = 1, [3] = 0.5, [4] = 0.25, [5] = 2, [6] = 1 },
	slots = { "helmet", "armor", "weapon", "shield", "boots" },
	slotNames = { helmet = "Helmet", armor = "Armor", weapon = "Weapon", shield = "Shield", boots = "Boots" },
	-- status da base de origem -> atributos do Domador (os valores são %)
	statTargets = { atk = { "atk", "spatk" }, def = { "def", "spdef" }, hp = { "hp" }, speed = { "speed" } },
	statLabels = { atk = "ATK", def = "DEF", hp = "HP", speed = "Speed" },
	statOrder = { "atk", "def", "hp", "speed" },
}

-- ids do client das peças: o client usa direto no clique direito, sem a mira de "usar com"
-- (vai no party, Pokemon.sendParty -> game_interface.setDirectUseIds)
function Pokemon.directUseClientIds()
	if not POKEMON_BUILD.clientIds then
		local ids = {}
		for itemId in pairs(POKEMON_SET_PIECES) do
			ids[#ids + 1] = ItemType(itemId):getClientId()
		end
		POKEMON_BUILD.clientIds = ids
	end
	return POKEMON_BUILD.clientIds
end

-- nome da peça ("Articuno Helmet")
-- texto da passiva de uma peça para tooltip e janela do Build: o da base de origem ("Articuno Glacie (28% ao causar dano...)") e,
-- só quando o golpe que ela solta de verdade tem outro nome (passiveCast), "(usa X)". Sem setas: a fonte do client
-- não tem "→" e mostra "?"
function Pokemon.passiveText(piece)
	if not piece or not piece.passive then
		return ""
	end
	local text = piece.passive
	local lower, extra, seen = text:lower(), {}, {}
	for _, moveId in ipairs(piece.passiveCast and piece.passiveCast.moves or {}) do
		local move = POKEMON_MOVES[moveId]
		if move and not seen[move.name] and not lower:find(move.name:lower(), 1, true) then
			seen[move.name] = true
			extra[#extra + 1] = move.name
		end
	end
	if #extra > 0 then
		text = text .. " (usa " .. table.concat(extra, ", ") .. ")"
	end
	return text
end

function Pokemon.pieceName(itemId)
	local piece = POKEMON_EQUIP_ITEMS[itemId]
	return piece and piece.name or ItemType(itemId):getName()
end

-- status da peça como na base de origem: { atk = %, def = %, hp = %, speed = % }
function Pokemon.pieceStats(itemId)
	local piece = POKEMON_EQUIP_ITEMS[itemId]
	return piece and piece.stats or {}
end

-- bônus da peça nos atributos do Domador: { stat = % }
function Pokemon.pieceBonus(itemId)
	local out = {}
	for key, value in pairs(Pokemon.pieceStats(itemId)) do
		for _, stat in ipairs(POKEMON_BUILD.statTargets[key] or {}) do
			out[stat] = (out[stat] or 0) + value
		end
	end
	return out
end

-- set completo vestido: um set (não tesouro) com uma peça dele em cada slot que o set tem; ou nil
function Pokemon.fullSet(data)
	local candidates = {}
	for _, slot in ipairs(POKEMON_BUILD.slots) do
		local info = POKEMON_SET_PIECES[data["eq_" .. slot] or 0]
		if info and info.set.category == "set" then
			candidates[info.set] = true
		end
	end
	for set in pairs(candidates) do
		local complete = true
		local needed = {}
		for _, itemId in ipairs(set.pieces) do
			needed[POKEMON_EQUIP_ITEMS[itemId].slot] = true
		end
		for slot in pairs(needed) do
			local info = POKEMON_SET_PIECES[data["eq_" .. slot] or 0]
			if not info or info.set ~= set then
				complete = false
				break
			end
		end
		if complete then
			return set
		end
	end
	return nil
end

-- soma dos status das peças equipadas, como na base de origem: { atk = %, def = %, hp = %, speed = % }
function Pokemon.equipStats(data)
	local total = {}
	for _, slot in ipairs(POKEMON_BUILD.slots) do
		for key, value in pairs(Pokemon.pieceStats(data["eq_" .. slot] or 0)) do
			total[key] = (total[key] or 0) + value
		end
	end
	return total
end

-- soma dos bônus de atributo do equipamento: { stat = % } (Pokemon.calcStats aplica)
function Pokemon.equipBonus(data)
	local total = {}
	for _, slot in ipairs(POKEMON_BUILD.slots) do
		for stat, value in pairs(Pokemon.pieceBonus(data["eq_" .. slot] or 0)) do
			total[stat] = (total[stat] or 0) + value
		end
	end
	return total
end

-- bônus elemental das peças equipadas: { type = % }
function Pokemon.equipElemental(data)
	local total = {}
	for _, slot in ipairs(POKEMON_BUILD.slots) do
		local piece = POKEMON_EQUIP_ITEMS[data["eq_" .. slot] or 0]
		if piece and piece.elemental then
			total[piece.elemental.type] = (total[piece.elemental.type] or 0) + piece.elemental.value
		end
	end
	return total
end

-- multiplicador de dano do golpe: elemental das peças no tipo do golpe e, com o set completo, "type" e
-- "superEffective" (effect = efetividade do golpe no alvo)
function Pokemon.equipDamageMult(data, moveType, effect)
	local mult = 1 + (Pokemon.equipElemental(data)[moveType] or 0) / 100
	local set = Pokemon.fullSet(data)
	for _, full in ipairs(set and set.full or {}) do
		if full.kind == "type" and full.type == moveType then
			mult = mult * (1 + full.value / 100)
		elseif full.kind == "superEffective" and (effect or 1) > 1 then
			mult = mult * (1 + full.value / 100)
		end
	end
	return mult
end

-- multiplicador do dano recebido pelo set completo ("guard" físico ou especial)
function Pokemon.equipGuardMult(data, physical)
	local set = Pokemon.fullSet(data)
	local mult = 1
	for _, full in ipairs(set and set.full or {}) do
		if full.kind == "guard" and (full.category == "physical") == (physical and true or false) then
			mult = mult * (1 - full.value / 100)
		end
	end
	return mult
end

-- % do dano recebido que volta para quem atacou (nenhum set da base de origem tem isso em número; fica 0)
function Pokemon.equipReflect(data)
	return 0
end

-- pontos de EV livres: os ganhos por nível menos os já distribuídos, sem passar do que ainda cabe no total
function Pokemon.evFree(data)
	local total = 0
	for _, stat in ipairs(POKEMON_STATS) do
		total = total + data.ev[stat]
	end
	local earned = math.min(data.level * POKEMON_BUILD.evPerLevel, POKEMON.maxEvTotal)
	return math.max(0, math.min(earned - (data.evSpent or 0), POKEMON.maxEvTotal - total))
end

-- equipa a peça item (um item da mochila do jogador) no Pokémon uid; a peça que estava no slot volta para a mochila.
-- Usado pela janela (creaturescripts/pokebuild.lua) e pelo clique direito na peça (actions, mesmo arquivo).
-- Devolve true ou nil e o motivo
function Pokemon.equipPiece(player, uid, item)
	local itemId = item:getId()
	local info = POKEMON_SET_PIECES[itemId]
	if not info then
		return nil, "Isso não é uma peça de set."
	end
	local slot = info.slot
	local old
	local ok, err = Pokemon.modify(player, uid, function(data)
		old = data["eq_" .. slot] or 0
		data["eq_" .. slot] = itemId
		return true
	end)
	if not ok then
		return nil, err or "Não foi possível equipar."
	end
	item:remove(1)
	if old and old ~= 0 then
		player:addItem(old, 1)
	end
	player:sendToast("Equipado", Pokemon.pieceName(itemId) .. " foi equipado.", "success")
	return true
end

function Pokemon.setTier(set)
	return POKEMON_TIERS[set.tier] or POKEMON_TIERS[1]
end

-- chance de drop em %: a do set (chance) ou a do tier (POKEMON_BUILD.dropChance)
function Pokemon.setChance(set)
	return set.chance or POKEMON_BUILD.dropChance[set.tier] or 0
end

-- sets que um Pokémon selvagem pode soltar (pelo tipo dele ou pela espécie); os de evento, loja e raid não caem
local function dropsFrom(set, species, name)
	if not set.drop then
		return false
	end
	for _, wanted in ipairs(set.drop.species or {}) do
		if wanted == name then
			return true
		end
	end
	for _, wanted in ipairs(set.drop.types or {}) do
		for _, t in ipairs(species.types or {}) do
			if t == wanted then
				return true
			end
		end
	end
	return false
end

-- quem derrotou: o dono da criatura (ou o jogador) que mais causou dano
local function killerOf(creature)
	local best, bestDamage
	for attackerId, info in pairs(creature:getDamageMap() or {}) do
		local ownerId = Pokemon.bySummon[attackerId] or Pokemon.cloneOwner[attackerId]
		local player = Player(ownerId or attackerId)
		local total = type(info) == "table" and (info.total or 0) or 0
		if player and (not bestDamage or total > bestDamage) then
			best, bestDamage = player, total
		end
	end
	return best
end

-- ao derrotar um Pokémon selvagem: cada set que ele solta tem a chance do tier de cair uma peça (sorteada) no corpo
function Pokemon.rollSetDrop(creature, corpse, species)
	if not corpse or not corpse:isContainer() then
		return
	end
	local player = killerOf(creature)
	-- Achado Raro do tipo Ouro (lib/pokemon_clans.lua): a chance de cada set sobe em %
	local luck = 1 + ((player and Clans and Clans.setDropBonus) and Clans.setDropBonus(player) or 0) / 100
	for _, set in ipairs(POKEMON_SETS) do
		local chance = Pokemon.setChance(set) * luck
		if chance > 0 and dropsFrom(set, species, creature:getName():lower()) and math.random() * 100 < chance then
			local itemId = set.pieces[math.random(#set.pieces)]
			corpse:addItem(itemId, 1)
			local tier = Pokemon.setTier(set)
			if player then
				player:sendToast("Drop: " .. Pokemon.pieceName(itemId),
					string.format("[%s] caiu de %s.", tier.name, Pokemon.speciesName(creature:getName())), "success", tier.color)
			end
		end
	end
end
