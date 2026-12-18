-- Domador: comando de GM (conta god) para criar uma criatura editada direto na mochila.
--
--   /criatura <especie>[, nivel][, opcoes...]
-- opcoes (em qualquer ordem, separadas por virgula):
--   perfeita            IV 31 em tudo, 252 EV no ataque mais forte e no PV, 6 na velocidade e natureza a favor
--   brilhante           criatura rara
--   iv=<0-31>           o mesmo IV em todos os atributos
--   natureza=<nome>     ex.: natureza=Bruta (veja POKEMON_NATURES)
--   apelido=<nome>      so letras e espacos, ate 16
--   esfera=<tipo>       poke, great, ultra ou master (padrao: poke; os nomes antigos simples...absoluta tambem valem)
--   para=<jogador>      entrega para outro jogador online
-- Exemplo: /criatura dragon, 100, perfeita, brilhante, apelido=Rex

local talk = TalkAction("/criatura")

local function trim(text)
	return (text:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function findNature(name)
	for index, nature in ipairs(POKEMON_NATURES) do
		if Pokemon.ascii(nature.name):lower() == Pokemon.ascii(name):lower() then
			return index
		end
	end
	return nil
end

local function natureIndex(up, down)
	for index, nature in ipairs(POKEMON_NATURES) do
		if nature.up == up and nature.down == down then
			return index
		end
	end
	return 1
end

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local args = {}
	for part in param:gmatch("[^,]+") do
		args[#args + 1] = trim(part)
	end
	local speciesName = (args[1] or ""):lower()
	local species = Pokemon.getSpecies(speciesName)
	if not species then
		local names = {}
		for name in pairs(POKEMON_SPECIES) do
			names[#names + 1] = name
		end
		table.sort(names)
		player:sendToast("GM", "Uso: /criatura <especie>[, nivel][, perfeita][, brilhante][, iv=31][, natureza=Bruta]"
			.. "[, habilidade=furia][, apelido=Rex][, esfera=poke][, para=Jogador]\nEspécies: " .. table.concat(names, ", "))
		return false
	end

	local level = species.wildLevel[2]
	local options = {}
	for i = 2, #args do
		local key, value = args[i]:match("^(%w+)%s*=%s*(.+)$")
		if key then
			options[key:lower()] = value
		elseif tonumber(args[i]) then
			level = tonumber(args[i])
		elseif args[i] ~= "" then
			options[args[i]:lower()] = true
		end
	end

	local ballKey = options.esfera and options.esfera:lower() or "poke"
	local ball = Pokemon.ballByKey(ballKey)
	if not ball then
		player:sendToast("GM", "Esfera inválida: use poke, great, ultra ou master.")
		return false
	end

	local receiver = player
	if options.para then
		receiver = Player(options.para)
		if not receiver then
			player:sendToast("GM", "Jogador não encontrado (precisa estar online).")
			return false
		end
	end

	local data = Pokemon.newCreature(speciesName, math.max(1, math.min(POKEMON.maxLevel, level)), ball.id, receiver:getName())
	data.shiny = options.brilhante == true

	if options.perfeita then
		local attack = species.base.atk >= species.base.spatk and "atk" or "spatk"
		local other = attack == "atk" and "spatk" or "atk"
		for _, stat in ipairs(POKEMON_STATS) do
			data.iv[stat] = POKEMON.maxIv
			data.ev[stat] = 0
		end
		data.ev[attack] = POKEMON.maxEv
		data.ev.hp = POKEMON.maxEv
		data.ev.speed = POKEMON.maxEvTotal - 2 * POKEMON.maxEv
		data.nature = natureIndex(attack, other)
	end
	if options.iv then
		local iv = math.max(0, math.min(POKEMON.maxIv, tonumber(options.iv) or POKEMON.maxIv))
		for _, stat in ipairs(POKEMON_STATS) do
			data.iv[stat] = iv
		end
	end
	if options.natureza then
		local index = findNature(options.natureza)
		if not index then
			player:sendToast("GM", "Natureza não encontrada: " .. options.natureza)
			return false
		end
		data.nature = index
	end
	if options.apelido then
		local nick = trim(options.apelido)
		if #nick > 16 or not nick:match("^[%a][%a ]*$") then
			player:sendToast("GM", "Apelido inválido: só letras sem acento e espaços (até 16).")
			return false
		end
		data.nick = nick
	end

	-- equipe cheia (6): vai para o PC (Pokemon.giveBall)
	local item = Pokemon.giveBall(receiver, ball.filled, data)
	if not item then
		item = Game.createItem(ball.filled, 1, receiver:getPosition())
		if item then
			Pokemon.write(item, data)
		end
	end
	if not item then
		player:sendToast("GM", "Não foi possível criar a esfera.")
		return false
	end
	receiver:getPosition():sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_MAGIC_GREEN)
	Pokemon.sendParty(receiver)

	local stats = Pokemon.calcStats(data)
	player:sendToast("GM", string.format(
		"Criada: %s%s nível %d para %s. Habilidade %s.\nPV %d | Atq %d | Def %d | AtE %d | DfE %d | Vel %d",
		Pokemon.displayName(data), data.shiny and " (brilhante)" or "", data.level, receiver:getName(),
		Pokemon.abilityNames(data), stats.hp, stats.atk, stats.def, stats.spatk, stats.spdef, stats.speed))
	return false
end

talk:separator(" ")
talk:register()

-- /tier <comum|incomum|raro|epico|lendario|mitico>[, jogador]: muda o tier de todas as criaturas que o jogador carrega (padrão: você)
local tierTalk = TalkAction("/tier")

function tierTalk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local tierName, targetName = param:match("^%s*([^,]-)%s*,%s*(.-)%s*$")
	if not tierName then
		tierName = trim(param)
	end
	local index = Pokemon.tierIndex(tierName)
	if not index then
		player:sendCancelMessage("Use: /tier <comum|incomum|raro|epico|lendario|mitico>[, jogador]")
		return false
	end
	local target = player
	if targetName and targetName ~= "" then
		target = Player(targetName)
		if not target then
			player:sendCancelMessage("Jogador não está online: " .. targetName)
			return false
		end
	end
	local count = 0
	for _, item in ipairs(Pokemon.listBalls(target)) do
		item:setCustomAttribute("t_tier", index)
		count = count + 1
	end
	player:sendToast("GM", string.format("%d criatura(s) de %s agora são Tier %s.", count,
		target:getName(), POKEMON_TIERS[index].name))
	return false
end

tierTalk:separator(" ")
tierTalk:register()
