-- Domador: comando de GM (conta god) para criar uma criatura editada direto na mochila.
--
--   /criatura <especie>[, nivel][, opcoes...]
-- opcoes (em qualquer ordem, separadas por virgula):
--   perfeita            IV 31 em tudo, 252 EV no ataque mais forte e no PV, 6 na velocidade e natureza a favor
--   brilhante           criatura rara
--   iv=<0-31>           o mesmo IV em todos os atributos
--   natureza=<nome>     ex.: natureza=Bruta (veja TAMER_NATURES)
--   apelido=<nome>      so letras e espacos, ate 16
--   esfera=<tipo>       poke, great, ultra ou master (padrao: poke; os nomes antigos simples...absoluta tambem valem)
--   para=<jogador>      entrega para outro jogador online
-- Exemplo: /criatura dragon, 100, perfeita, brilhante, apelido=Rex

local talk = TalkAction("/criatura")

local function trim(text)
	return (text:gsub("^%s+", ""):gsub("%s+$", ""))
end

local function findNature(name)
	for index, nature in ipairs(TAMER_NATURES) do
		if Tamer.ascii(nature.name):lower() == Tamer.ascii(name):lower() then
			return index
		end
	end
	return nil
end

local function natureIndex(up, down)
	for index, nature in ipairs(TAMER_NATURES) do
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
	local species = Tamer.getSpecies(speciesName)
	if not species then
		local names = {}
		for name in pairs(TAMER_SPECIES) do
			names[#names + 1] = name
		end
		table.sort(names)
		player:sendTextMessage(MESSAGE_INFO_DESCR, "Uso: /criatura <especie>[, nivel][, perfeita][, brilhante][, iv=31][, natureza=Bruta]"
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
	local ball = Tamer.ballByKey(ballKey)
	if not ball then
		player:sendTextMessage(MESSAGE_INFO_DESCR, "Esfera inválida: use poke, great, ultra ou master.")
		return false
	end

	local receiver = player
	if options.para then
		receiver = Player(options.para)
		if not receiver then
			player:sendTextMessage(MESSAGE_INFO_DESCR, "Jogador não encontrado (precisa estar online).")
			return false
		end
	end

	local data = Tamer.newCreature(speciesName, math.max(1, math.min(TAMER.maxLevel, level)), ball.id, receiver:getName())
	data.shiny = options.brilhante == true

	if options.perfeita then
		local attack = species.base.atk >= species.base.spatk and "atk" or "spatk"
		local other = attack == "atk" and "spatk" or "atk"
		for _, stat in ipairs(TAMER_STATS) do
			data.iv[stat] = TAMER.maxIv
			data.ev[stat] = 0
		end
		data.ev[attack] = TAMER.maxEv
		data.ev.hp = TAMER.maxEv
		data.ev.speed = TAMER.maxEvTotal - 2 * TAMER.maxEv
		data.nature = natureIndex(attack, other)
	end
	if options.iv then
		local iv = math.max(0, math.min(TAMER.maxIv, tonumber(options.iv) or TAMER.maxIv))
		for _, stat in ipairs(TAMER_STATS) do
			data.iv[stat] = iv
		end
	end
	if options.natureza then
		local index = findNature(options.natureza)
		if not index then
			player:sendTextMessage(MESSAGE_INFO_DESCR, "Natureza não encontrada: " .. options.natureza)
			return false
		end
		data.nature = index
	end
	if options.apelido then
		local nick = trim(options.apelido)
		if #nick > 16 or not nick:match("^[%a][%a ]*$") then
			player:sendTextMessage(MESSAGE_INFO_DESCR, "Apelido inválido: só letras sem acento e espaços (até 16).")
			return false
		end
		data.nick = nick
	end

	-- equipe cheia (6): vai para o PC (Tamer.giveBall)
	local item = Tamer.giveBall(receiver, ball.filled, data)
	if not item then
		item = Game.createItem(ball.filled, 1, receiver:getPosition())
		if item then
			Tamer.write(item, data)
		end
	end
	if not item then
		player:sendTextMessage(MESSAGE_INFO_DESCR, "Não foi possível criar a esfera.")
		return false
	end
	receiver:getPosition():sendMagicEffect(data.shiny and CONST_ME_FIREWORK_YELLOW or CONST_ME_MAGIC_GREEN)
	Tamer.sendParty(receiver)

	local stats = Tamer.calcStats(data)
	player:sendTextMessage(MESSAGE_INFO_DESCR, string.format(
		"Criada: %s%s nível %d para %s. Habilidade %s.\nPV %d | Atq %d | Def %d | AtE %d | DfE %d | Vel %d",
		Tamer.displayName(data), data.shiny and " (brilhante)" or "", data.level, receiver:getName(),
		Tamer.abilityNames(data), stats.hp, stats.atk, stats.def, stats.spatk, stats.spdef, stats.speed))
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
	local index = Tamer.tierIndex(tierName)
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
	for _, item in ipairs(Tamer.listBalls(target)) do
		item:setCustomAttribute("t_tier", index)
		count = count + 1
	end
	player:sendTextMessage(MESSAGE_INFO_DESCR, string.format("%d criatura(s) de %s agora são Tier %s.", count,
		target:getName(), TAMER_TIERS[index].name))
	return false
end

tierTalk:separator(" ")
tierTalk:register()
