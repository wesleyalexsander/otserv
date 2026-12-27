-- Títulos do treinador e do Pokémon: o lado do servidor do módulo game_titles (opcode TITLES.opcode). O título
-- aparece acima do nome, para todo mundo que está vendo: quem sincroniza é o CreatureForms (creatureforms.lua, campo
-- title, que manda o texto e a cor prontos).
-- Salvo: o do treinador na storage TITLES.storage (posição na lista), o do Pokémon na esfera (campo title do Pokemon,
-- volta quando ele sai).
-- Protocolo (JSON):
--   client -> servidor: {"action":"open"}                                         pede o estado
--                       {"action":"set","target":"player"|"pokemon","title":"champion"}   "" = sem título
--   servidor -> client: {"action":"state","titles":[{id,name,color,effect,desc,target,unlocked,need}],"player":"champion",
--                        "pokemon":{"cid":n,"name":"Pikachu","title":""} ou false}
--   need = o que falta para liberar ("Nível 100"), "" quando está liberado.
-- Efeito: effect = animação do texto no client (glitch, rainbow, gold, fire, wave, neon, ice, shadow e um
-- type_<tipo> para cada título dos tipos do game_clans), desenhada no
-- C++ (Creature::setTitleEffect); sem effect o título fica na cor fixa.
-- Liberar: level = nível de quem vai usar (do treinador ou do Pokémon); locked = só depois de
-- Titles.unlock(player, id) (bits na storage TITLES.unlockStorage, até 31 títulos travados). Sem nada = livre.
-- GM: /titulo <id|nenhum> [eu|pokemon] (ignora o que falta para liberar)

TITLES = {
	opcode = 225,
	storage = 46403, -- posição na lista do título do treinador (0 ou -1 = nenhum)
	unlockStorage = 46404,
	cooldown = 400, -- ms entre trocas
	-- só acrescente no fim: a posição é o que fica salvo no treinador. target: quem pode usar ("player", "pokemon"
	-- ou "both")
	list = {
		-- treinador
		{id = "rookie", name = "Treinador Novato", color = "#9cc2ff", target = "player",
			desc = "Todo mundo começa em algum lugar."},
		{id = "explorer", name = "Explorador", color = "#7fd48a", target = "player", level = 20,
			desc = "Já rodou boa parte do mapa."},
		{id = "veteran", name = "Veterano", color = "#c9a2ff", target = "player", level = 50,
			desc = "Muitas batalhas nas costas."},
		{id = "master", name = "Mestre Pokémon", color = "#ffd24a", effect = "gold", target = "player", level = 100,
			desc = "Chegou ao nível 100."},
		{id = "legend", name = "Lenda Viva", color = "#ff7a45", effect = "fire", target = "player", level = 150,
			desc = "Chegou ao nível 150."},
		{id = "shinyhunter", name = "Caçador de Shiny", color = "#ffe680", effect = "rainbow", target = "player", locked = true,
			desc = "Liberado por eventos de captura."},
		{id = "champion", name = "Campeão", color = "#ff4d6d", effect = "gold", target = "player", locked = true,
			desc = "Liberado vencendo um torneio."},
		{id = "dragontamer", name = "Domador de Dragões", color = "#5fd1ff", effect = "wave", target = "player", locked = true,
			desc = "Liberado por missões especiais."},
		-- Pokémon
		{id = "partner", name = "Parceiro Fiel", color = "#9cc2ff", target = "pokemon",
			desc = "Sempre ao lado do treinador."},
		{id = "fighter", name = "Lutador", color = "#ff9b5e", target = "pokemon", level = 30,
			desc = "Pokémon de nível 30 ou mais."},
		{id = "alpha", name = "Alfa", color = "#ff4d6d", target = "pokemon", level = 70,
			desc = "Pokémon de nível 70 ou mais."},
		{id = "unbeatable", name = "Invicto", color = "#ffd24a", effect = "gold", target = "pokemon", level = 100,
			desc = "Pokémon de nível 100."},
		{id = "chosen", name = "O Escolhido", color = "#c9a2ff", effect = "shadow", target = "pokemon", locked = true,
			desc = "Liberado por eventos."},
		-- os dois
		{id = "star", name = "Estrela", color = "#ffe680", effect = "rainbow", target = "both", locked = true,
			desc = "Liberado em eventos da comunidade."},
		-- com efeito animado
		{id = "glitched", name = "Erro 404", color = "#e8ecf4", effect = "glitch", target = "both", locked = true,
			desc = "Alguma coisa deu errado aqui."},
		{id = "neonnight", name = "Noite Neon", color = "#ff5fd2", effect = "neon", target = "both", locked = true,
			desc = "Brilha mais que a cidade."},
		{id = "frozen", name = "Coração de Gelo", color = "#8fd8ff", effect = "ice", target = "both", locked = true,
			desc = "Frio como o topo da montanha."},
		{id = "inferno", name = "Inferno", color = "#ff7a45", effect = "fire", target = "both", locked = true,
			desc = "Onde passa, esquenta."},
		{id = "abyss", name = "Abismo", color = "#a070ff", effect = "shadow", target = "both", locked = true,
			desc = "Veio das sombras."},
		{id = "tide", name = "Maré", color = "#5fd1ff", effect = "wave", target = "both", locked = true,
			desc = "Vai e volta como as ondas."},
		-- Tipos: liberados no nível máximo do tipo (lib/pokemon_clans.lua, Clans.setLevel)
		{id = "clan_normal", name = "Mestre Normal", color = "#9ca0a2", effect = "type_normal", target = "player", locked = true,
			desc = "Levou o tipo Normal ao nível máximo."},
		{id = "clan_fire", name = "Mestre do Fogo", color = "#fea654", effect = "type_fire", target = "player", locked = true,
			desc = "Levou o tipo Fogo ao nível máximo."},
		{id = "clan_water", name = "Mestre da Água", color = "#61a9dd", effect = "type_water", target = "player", locked = true,
			desc = "Levou o tipo Água ao nível máximo."},
		{id = "clan_grass", name = "Mestre da Planta", color = "#63bf69", effect = "type_grass", target = "player", locked = true,
			desc = "Levou o tipo Planta ao nível máximo."},
		{id = "clan_electric", name = "Mestre Elétrico", color = "#f6d957", effect = "type_electric", target = "player", locked = true,
			desc = "Levou o tipo Elétrico ao nível máximo."},
		{id = "clan_ice", name = "Mestre do Gelo", color = "#85d5cb", effect = "type_ice", target = "player", locked = true,
			desc = "Levou o tipo Gelo ao nível máximo."},
		{id = "clan_fighting", name = "Mestre Lutador", color = "#d84660", effect = "type_fighting", target = "player", locked = true,
			desc = "Levou o tipo Lutador ao nível máximo."},
		{id = "clan_poison", name = "Mestre Venenoso", color = "#b667ce", effect = "type_poison", target = "player", locked = true,
			desc = "Levou o tipo Venenoso ao nível máximo."},
		{id = "clan_ground", name = "Mestre da Terra", color = "#d78859", effect = "type_ground", target = "player", locked = true,
			desc = "Levou o tipo Terrestre ao nível máximo."},
		{id = "clan_flying", name = "Mestre dos Céus", color = "#9bb4e5", effect = "type_flying", target = "player", locked = true,
			desc = "Levou o tipo Voador ao nível máximo."},
		{id = "clan_psychic", name = "Mestre Psíquico", color = "#fa8a89", effect = "type_psychic", target = "player", locked = true,
			desc = "Levou o tipo Psíquico ao nível máximo."},
		{id = "clan_bug", name = "Mestre dos Insetos", color = "#9ec536", effect = "type_bug", target = "player", locked = true,
			desc = "Levou o tipo Inseto ao nível máximo."},
		{id = "clan_rock", name = "Mestre da Pedra", color = "#cec190", effect = "type_rock", target = "player", locked = true,
			desc = "Levou o tipo Pedra ao nível máximo."},
		{id = "clan_ghost", name = "Mestre Fantasma", color = "#6770c1", effect = "type_ghost", target = "player", locked = true,
			desc = "Levou o tipo Fantasma ao nível máximo."},
		{id = "clan_dragon", name = "Mestre Dragão", color = "#1079c1", effect = "type_dragon", target = "player", locked = true,
			desc = "Levou o tipo Dragão ao nível máximo."},
		{id = "clan_dark", name = "Mestre das Sombras", color = "#676677", effect = "type_dark", target = "player", locked = true,
			desc = "Levou o tipo Sombrio ao nível máximo."},
		{id = "clan_steel", name = "Mestre do Aço", color = "#599aa5", effect = "type_steel", target = "player", locked = true,
			desc = "Levou o tipo Aço ao nível máximo."},
		{id = "clan_fairy", name = "Mestre das Fadas", color = "#ef9be3", effect = "type_fairy", target = "player", locked = true,
			desc = "Levou o tipo Fada ao nível máximo."},
		{id = "clan_crystal", name = "Mestre do Cristal", color = "#7fd8e8", effect = "type_crystal", target = "player", locked = true,
			desc = "Levou o tipo Cristal ao nível máximo."},
		{id = "clan_gold", name = "Mestre do Ouro", color = "#d4a24c", effect = "type_gold", target = "player", locked = true,
			desc = "Levou o tipo Ouro ao nível máximo."},
	},
}

Titles = {}

local lastChange = {}

local function indexOf(id)
	for i, title in ipairs(TITLES.list) do
		if title.id == id then
			return i
		end
	end
	return nil
end

function Titles.info(id)
	local index = indexOf(id)
	return index and TITLES.list[index] or nil
end

local function unlockBit(index)
	local count = 0
	for i = 1, index - 1 do
		if TITLES.list[i].locked then
			count = count + 1
		end
	end
	return bit.lshift(1, count)
end

function Titles.unlock(player, id)
	local index = indexOf(id)
	if not index or not TITLES.list[index].locked then
		return false
	end
	local bits = math.max(0, player:getStorageValue(TITLES.unlockStorage))
	player:setStorageValue(TITLES.unlockStorage, bit.bor(bits, unlockBit(index)))
	return true
end

local function fits(title, target)
	return title.target == "both" or title.target == target
end

-- o que falta para o jogador usar o título em target ("" = pode usar). level = nível de quem vai usar
function Titles.missing(player, id, target, level)
	local index = indexOf(id)
	if not index then
		return "Esse título não existe."
	end
	local title = TITLES.list[index]
	if not fits(title, target) then
		return target == "pokemon" and "Esse título é só do treinador." or "Esse título é só do Pokémon."
	end
	if title.locked then
		local bits = math.max(0, player:getStorageValue(TITLES.unlockStorage))
		if bit.band(bits, unlockBit(index)) == 0 then
			return "Bloqueado"
		end
	end
	if title.level and (level or 0) < title.level then
		return "Nível " .. title.level
	end
	return ""
end

-- título salvo no treinador (id) ou nil
function Titles.saved(player)
	local title = TITLES.list[player:getStorageValue(TITLES.storage)]
	return title and title.id or nil
end

-- criatura que acabou de sair da esfera com o título guardado nela (lib/pokemon.lua)
function Titles.restore(creature, id)
	if indexOf(id) then
		CreatureForms.setTitle(creature, id)
	end
end

local function pokemonSummon(player)
	for _, summon in ipairs(player:getSummons()) do
		local entry = Pokemon and Pokemon.entryBySummon and Pokemon.entryBySummon(summon:getId())
		if entry then
			return summon, entry
		end
	end
	return nil
end

-- estado da janela (também mandado pelo lib/pokemon.lua quando o Pokémon sai ou volta para a esfera)
function Titles.sendState(player)
	local summon, entry = pokemonSummon(player)
	local titles = {}
	for _, title in ipairs(TITLES.list) do
		-- o que falta é calculado para quem usaria: o treinador ou, nos títulos de Pokémon, o que está fora
		local target = title.target == "pokemon" and "pokemon" or "player"
		local level = target == "pokemon" and (entry and entry.data.level or 0) or player:getLevel()
		local need = Titles.missing(player, title.id, target, level)
		titles[#titles + 1] = {id = title.id, name = title.name, color = title.color, effect = title.effect or "",
			desc = title.desc,
			target = title.target, unlocked = need == "", need = need}
	end
	local pokemon = false
	if summon then
		pokemon = {cid = summon:getId(), name = Pokemon.displayName(entry.data), title = entry.data.title or "",
			level = entry.data.level}
	end
	player:sendExtendedOpcode(TITLES.opcode, Pokemon.encode({action = "state", titles = titles,
		player = Titles.saved(player) or "", pokemon = pokemon}))
end

-- id "" tira o título. force = sem checar requisitos (GM). Devolve falso com o motivo
function Titles.apply(player, target, id, force)
	local summon, entry
	if target == "pokemon" then
		summon, entry = pokemonSummon(player)
		if not summon then
			return false, "Solte um Pokémon da esfera para dar um título a ele."
		end
	end
	if id ~= "" and not force then
		local level = target == "pokemon" and entry.data.level or player:getLevel()
		local need = Titles.missing(player, id, target, level)
		if need == "Bloqueado" then
			return false, "Você ainda não liberou esse título."
		elseif need:find("^Nível") then
			return false, "Esse título precisa de " .. need:lower() .. "."
		elseif need ~= "" then
			return false, need
		end
	elseif id ~= "" and not indexOf(id) then
		return false, "Esse título não existe."
	end
	if target == "pokemon" then
		entry.data.title = id
		Pokemon.save(player, entry)
		CreatureForms.setTitle(summon, id)
		return true, Pokemon.displayName(entry.data)
	end
	player:setStorageValue(TITLES.storage, id ~= "" and indexOf(id) or 0)
	CreatureForms.setTitle(player, id)
	return true, player:getName()
end

local function nameOf(id)
	local title = Titles.info(id)
	return title and title.name or "Nenhum"
end

-- ---------------------------------------------------------------- eventos

local opcodeEvent = CreatureEvent("TitlesOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= TITLES.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "set" then
		local now = os.mtime()
		if lastChange[player:getId()] and now - lastChange[player:getId()] < TITLES.cooldown then
			return Titles.sendState(player)
		end
		lastChange[player:getId()] = now
		local target = buffer:match('"target"%s*:%s*"(%w+)"') == "pokemon" and "pokemon" or "player"
		local id = buffer:match('"title"%s*:%s*"([%w_]*)"') or ""
		local ok, result = Titles.apply(player, target, id)
		if ok then
			player:sendToast("Título", id ~= "" and string.format("%s agora é %s.", result, nameOf(id))
				or string.format("%s ficou sem título.", result), "success")
		else
			player:sendToast("Título", result, "warning")
		end
	end
	Titles.sendState(player)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("TitlesLogin")

function loginEvent.onLogin(player)
	player:registerEvent("TitlesOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("TitlesLogout")

function logoutEvent.onLogout(player)
	lastChange[player:getId()] = nil
	return true
end

logoutEvent:register()

-- ---------------------------------------------------------------- comando de GM (teste)

local titleTalk = TalkAction("/titulo")

function titleTalk.onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end
	local id, who = param:lower():match("^%s*([%w_]+)%s*(%w*)%s*$")
	if not id or (id ~= "nenhum" and not indexOf(id)) then
		local ids = {}
		for _, title in ipairs(TITLES.list) do
			ids[#ids + 1] = title.id
		end
		player:sendToast("Título", "Use: /titulo <" .. table.concat(ids, " | ") .. " | nenhum> [eu | pokemon]", "info")
		return false
	end
	local ok, result = Titles.apply(player, who == "pokemon" and "pokemon" or "player", id == "nenhum" and "" or id, true)
	player:sendToast("Título", ok and string.format("%s: %s.", result, nameOf(id)) or result, ok and "success" or "warning")
	return false
end

titleTalk:separator(" ")
titleTalk:register()
