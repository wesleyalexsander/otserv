-- Tooltip dos itens da mochila (módulo game_containers do client, OTCv8).
-- O servidor monta os dados já em pt-BR: nome, categoria, peso, atributos, dados do Domador e os preços dos NPCs.
-- Protocolo: opcode estendido ITEM_TOOLTIP.opcode com JSON.
--   client -> servidor: {"action":"info","data":{"cid":n,"slot":n,"id":n}} (slot = índice do item no container,
--     id = id do client do item, para conferir que o slot não mudou)
--   servidor -> client: {"action":"info","cid":n,"slot":n,"id":n,"name":"...","category":"...","count":n,
--     "desc":"...","rows":[["Peso","1,50 oz"],...],"notes":["..."],"buy":{"price":n,"npc":"..."},
--     "sell":{"price":n,"npc":"..."},"worth":n,"gm":"..."} (buy/sell/worth/gm só quando existem; worth = valor da moeda)
-- Links no chat: o client pede um link de um item seu e escreve "[Nome#código]" na mensagem; quem lê pede os dados pelo código.
--   client -> servidor: {"action":"link","data":{"x":n,"y":n,"z":n,"id":n}} (posição do item no inventário/container)
--                       {"action":"linkinfo","data":{"keys":[n,...]}} (até maxKeys códigos por pedido)
--   servidor -> client: {"action":"link","key":n,"name":"..."} | {"action":"linkinfo","key":n,...dados do item,"clientId":n}
--                       {"action":"linkinfo","key":n,"expired":true} quando o link não existe mais

local ITEM_TOOLTIP = {
	opcode = 217,
	cooldown = 50, -- ms entre pedidos, o client pede ao passar o mouse
	linkCooldown = 1000, -- ms entre links criados pelo mesmo jogador
	maxKeys = 20, -- códigos por pedido de dados de links
	maxLinks = 5000, -- links guardados na memória (os mais antigos expiram; todos somem ao reiniciar o servidor)
	npcDir = "data/npc/",
}

local lastRequest = {}

-- ---------------------------------------------------------------- preços dos NPCs

-- buy[id] = {price, npc} com o menor preço de compra; sell[id] = {price, npc} com o maior preço de venda (ids do servidor)
local prices = nil

local function addPrice(kind, id, price, npc)
	local list = prices[kind]
	local current = list[id]
	if price <= 0 then
		return
	end
	if not current or (kind == "buy" and price < current.price) or (kind == "sell" and price > current.price) then
		list[id] = { price = price, npc = npc }
	end
end

local function readFile(path)
	local file = io.open(path, "r")
	if not file then
		return nil
	end
	local content = file:read("*a")
	file:close()
	return content
end

local function listNpcFiles()
	local windows = package.config:sub(1, 1) == "\\"
	local command = windows and ('dir /b "' .. ITEM_TOOLTIP.npcDir:gsub("/", "\\") .. '*.xml"')
		or ("ls -1 " .. ITEM_TOOLTIP.npcDir .. " | grep '\\.xml$'")
	local files = {}
	local pipe = io.popen(command)
	if pipe then
		for line in pipe:lines() do
			files[#files + 1] = line:gsub("%s+$", "")
		end
		pipe:close()
	end
	return files
end

-- lojas no XML (shop_buyable/shop_sellable: "nome,id,preço;...") e no script do NPC (addBuyableItem/addSellableItem
-- e a loja do Domador em POKEMON.shop)
local function loadPrices()
	prices = { buy = {}, sell = {} }
	for _, file in ipairs(listNpcFiles()) do
		local xml = readFile(ITEM_TOOLTIP.npcDir .. file) or ""
		local npc = xml:match('<npc[^>]-name="([^"]+)"') or file:gsub("%.xml$", "")
		for key, value in xml:gmatch('key="shop_(%a+)able"%s+value="([^"]*)"') do
			local kind = key == "buy" and "buy" or key == "sell" and "sell"
			for entry in value:gmatch("[^;]+") do
				local id, price = entry:match("^[^,]*,%s*(%d+)%s*,%s*(%d+)")
				if kind and id then
					addPrice(kind, tonumber(id), tonumber(price), npc)
				end
			end
		end
		local script = xml:match('script="([^"]+)"')
		local code = script and readFile(ITEM_TOOLTIP.npcDir .. "scripts/" .. script) or ""
		for key, id, price in code:gmatch("add(%a+)ableItem%(%s*%b{}%s*,%s*(%d+)%s*,%s*(%d+)") do
			addPrice(key == "Buy" and "buy" or "sell", tonumber(id), tonumber(price), npc)
		end
		if code:find("POKEMON.shop", 1, true) and POKEMON and POKEMON.shop then
			for _, offer in ipairs(POKEMON.shop) do
				addPrice("buy", offer.id, offer.price, npc)
			end
		end
	end
end

-- ---------------------------------------------------------------- dados do item

local WEAPON_NAMES = {
	[WEAPON_SWORD] = "Espada", [WEAPON_CLUB] = "Clava", [WEAPON_AXE] = "Machado", [WEAPON_SHIELD] = "Escudo",
	[WEAPON_DISTANCE] = "Arma à distância", [WEAPON_WAND] = "Varinha", [WEAPON_AMMO] = "Munição",
}

local SLOT_NAMES = {
	{ SLOTP_HEAD, "Capacete" }, { SLOTP_NECKLACE, "Amuleto" }, { SLOTP_ARMOR, "Armadura" }, { SLOTP_LEGS, "Calças" },
	{ SLOTP_FEET, "Botas" }, { SLOTP_RING, "Anel" }, { SLOTP_BACKPACK, "Mochila" },
}

local POKEMON_KINDS = {
	heal = "Remédio", revive = "Reanimação", level = "Doce de nível", vitamin = "Vitamina", stone = "Pedra de evolução",
}

-- quanto vale cada moeda, em gold
local COIN_VALUES = { [ITEM_GOLD_COIN] = 1, [ITEM_PLATINUM_COIN] = 100, [ITEM_CRYSTAL_COIN] = 10000 }

local function formatWeight(weight)
	return (string.format("%.2f oz", weight / 100):gsub("%.", ","))
end

local function capitalize(text)
	return text:sub(1, 1):upper() .. text:sub(2)
end

local function category(item, itemType)
	local id = item:getId()
	if POKEMON then
		if Pokemon.read(item) then
			return "Pokémon"
		elseif POKEMON.balls[id] then
			return "Esfera de captura"
		elseif POKEMON.items[id] then
			return POKEMON_KINDS[POKEMON.items[id].kind] or "Item do Domador"
		elseif Pokemon.corpseSpecies(item) then
			return "Pokémon derrotado"
		elseif POKEMON_SET_PIECES and POKEMON_SET_PIECES[id] then
			local slot = POKEMON_SET_PIECES[id].slot
			return "Equipamento de Pokémon · " .. (POKEMON_BUILD.slotNames[slot] or slot)
		end
	end
	if COIN_VALUES[id] then
		return "Dinheiro"
	end
	local weapon = WEAPON_NAMES[itemType:getWeaponType()]
	if weapon then
		return weapon
	end
	local slot = itemType:getSlotPosition()
	for _, entry in ipairs(SLOT_NAMES) do
		if bit.band(slot, entry[1]) ~= 0 then
			return entry[2]
		end
	end
	if itemType:isContainer() then
		return "Recipiente"
	elseif itemType:isRune() then
		return "Runa"
	elseif itemType:isFluidContainer() then
		return "Recipiente de líquido"
	elseif itemType:isCorpse() then
		return "Corpo"
	end
	return "Item"
end

-- linhas "rótulo: valor" e notas em texto corrido
local function details(item, itemType)
	local rows, notes = {}, {}
	local function row(label, value, color)
		rows[#rows + 1] = { label, tostring(value), color }
	end

	-- peça de set do Build (lib/pokemon_sets.lua): tier, set, status da base de origem, elemental e, nas notas, passiva e origem
	local setInfo = POKEMON_SET_PIECES and POKEMON_SET_PIECES[item:getId()]
	if setInfo then
		local piece, set = setInfo.piece, setInfo.set
		local tier = Pokemon.setTier(set)
		row("Tier", tier.name, tier.color)
		row(set.category == "set" and "Set" or "Tesouro", set.name)
		for _, key in ipairs(POKEMON_BUILD.statOrder) do
			local value = piece.stats[key]
			if value and value > 0 then
				row(POKEMON_BUILD.statLabels[key], string.format("+%d%%", value), "#4cd964")
			end
		end
		if piece.elementalText then
			row("Elemental", piece.elementalText, "#9cc2ff")
		end
		local chance = Pokemon.setChance(set)
		if set.drop and chance > 0 then
			row("Drop", (string.format("%s%%", tostring(chance)):gsub("%.", ",")))
		end
		if piece.passive then
			notes[#notes + 1] = "Passiva: " .. Pokemon.passiveText(piece)
		end
		if set.fullText then
			notes[#notes + 1] = "Set completo: " .. set.fullText
		end
		if set.source then
			notes[#notes + 1] = "Onde conseguir: " .. set.source
		end
		notes[#notes + 1] = "Botão direito: equipa no Pokémon que está fora."
		return rows, notes
	end

	local data = POKEMON and Pokemon.read(item)
	if data then
		-- esfera com criatura: as mesmas linhas do olhar (Pokemon.creatureRows). Espécie, vida, natureza e passivas ficam
		-- de fora (a barra do Domador mostra)
		for _, r in ipairs(Pokemon.creatureRows(data)) do
			row(r[1], r[2], r[3])
		end
		return rows, notes
	elseif POKEMON and POKEMON.balls[item:getId()] then
		local ball = POKEMON.balls[item:getId()]
		row("Captura", ball.guaranteed and "Garantida" or string.format("Bônus x%.1f", ball.bonus):gsub("%.", ","))
		notes[#notes + 1] = "Use em uma criatura selvagem derrotada para capturar."
	elseif POKEMON and POKEMON.items[item:getId()] then
		local info = POKEMON.items[item:getId()]
		local text = {
			heal = string.format("Cura %d%% da vida de uma criatura.", info.percent or 0),
			revive = string.format("Reanima uma criatura desmaiada com %d%% da vida.", info.percent or 0),
			level = "Sobe uma criatura de nível.",
			vitamin = info.stat and string.format("+%d EV em %s.", info.amount, POKEMON_STAT_NAMES[info.stat]) or "",
			stone = "Faz certas criaturas evoluírem.",
		}
		notes[#notes + 1] = (text[info.kind] or "") .. " Use na esfera ou na criatura."
	elseif POKEMON and Pokemon.corpseSpecies(item) then
		local species = Pokemon.corpseSpecies(item)
		local best = Pokemon.bestChance(0, Pokemon.getSpecies(species))
		row("Espécie", Pokemon.speciesName(species))
		if Pokemon.getSpecies(species).boss then
			notes[#notes + 1] = "Boss: não pode ser capturado."
		else
			notes[#notes + 1] = string.format("Use uma esfera para capturar (%.1f%% com %s).", best and best.chance or 0,
				best and best.name or "-"):gsub("(%d)%.(%d)", "%1,%2")
		end
	end

	local attack, defense, extra, armor = itemType:getAttack(), itemType:getDefense(), itemType:getExtraDefense(), itemType:getArmor()
	if attack > 0 then
		row("Ataque", attack)
	end
	if defense > 0 or extra ~= 0 then
		row("Defesa", extra ~= 0 and string.format("%d %+d", defense, extra) or defense)
	end
	if armor > 0 then
		row("Armadura", armor)
	end
	if itemType:getShootRange() > 1 and itemType:getWeaponType() == WEAPON_DISTANCE then
		row("Alcance", itemType:getShootRange())
	end
	if itemType:isContainer() then
		local container = Container(item:getUniqueId())
		row("Espaços", container and string.format("%d / %d", container:getSize(), container:getCapacity()) or itemType:getCapacity())
	end
	local charges = item:getCharges()
	if charges > 0 then
		row("Cargas", charges)
	end
	local level = itemType:getMinReqLevel()
	if level > 0 then
		row("Nível mínimo", level)
	end
	row("Peso", formatWeight(item:getWeight()))
	return rows, notes
end

local function description(item, itemType)
	local text = item:getAttribute(ITEM_ATTRIBUTE_DESCRIPTION)
	if type(text) ~= "string" or text == "" then
		text = itemType:getDescription()
	end
	return text or ""
end

local function itemName(item)
	local id = item:getId()
	local data = POKEMON and Pokemon.read(item)
	if data then
		return Pokemon.displayName(data)
	elseif POKEMON and POKEMON.balls[id] then
		return POKEMON.balls[id].name
	elseif POKEMON and POKEMON.items[id] then
		return POKEMON.items[id].name
	elseif POKEMON_EQUIP_ITEMS and POKEMON_EQUIP_ITEMS[id] then
		return POKEMON_EQUIP_ITEMS[id].name
	end
	return capitalize(item:getName())
end

local function buildInfo(player, item)
	local itemType = item:getType()
	local rows, notes = details(item, itemType)
	local info = {
		action = "info",
		name = itemName(item),
		category = category(item, itemType),
		count = itemType:isStackable() and item:getCount() or 1,
		desc = description(item, itemType),
		rows = rows,
		notes = notes,
	}
	-- esfera cheia: a foto do tooltip é o Pokémon parado (com o addon escolhido), como na mochila
	local data = POKEMON and Pokemon.read(item)
	if data then
		local mtype = MonsterType(data.species)
		local outfit = mtype and mtype:outfit() or {}
		info.lookType = Pokemon.addonLook(data) or outfit.lookType or 0
	end
	if not prices then
		loadPrices()
	end
	local coin = COIN_VALUES[item:getId()]
	if coin then
		info.worth = coin
	end
	local buy, sell = prices.buy[item:getId()], prices.sell[item:getId()]
	if buy then
		info.buy = buy
	end
	if sell then
		info.sell = sell
	end
	return info
end

local function gmText(item)
	return string.format("ID %d · client %d", item:getId(), item:getType():getClientId())
end

-- ---------------------------------------------------------------- links no chat

-- links[key] = {info, gm}: foto do item no momento em que foi linkado (o item pode mudar ou sumir depois)
local links = {}
local nextLink = 1

-- posição do item no client: x = 0xFFFF; y >= 0x40 é container (cid = y - 0x40, slot = z), senão é slot do inventário
local function itemAt(player, x, y, z)
	if x ~= 0xFFFF then
		return nil
	end
	if y >= 0x40 then
		local container = player:getContainerById(y - 0x40)
		return container and container:getItem(z)
	end
	return player:getSlotItem(y)
end

local function createLink(player, item)
	local info = buildInfo(player, item)
	info.clientId = item:getType():getClientId()
	local key = nextLink
	nextLink = nextLink + 1
	links[key] = { info = info, gm = gmText(item) }
	links[key - ITEM_TOOLTIP.maxLinks] = nil
	return key, info
end

-- ---------------------------------------------------------------- eventos

-- os mesmos dados do card para outros scripts (ex.: o item do sorteio, creaturescripts/raffle.lua)
ItemTooltip = { buildInfo = buildInfo }

local opcodeEvent = CreatureEvent("ItemTooltipOpcode")

local function number(buffer, field)
	return tonumber(buffer:match('"' .. field .. '"%s*:%s*(%d+)'))
end

local function send(player, data)
	player:sendExtendedOpcode(ITEM_TOOLTIP.opcode, Pokemon.encode(data))
end

local function throttled(player, kind, cooldown)
	local key = player:getGuid() .. kind
	local now = os.mtime()
	if lastRequest[key] and now - lastRequest[key] < cooldown then
		return true
	end
	lastRequest[key] = now
	return false
end

-- o client conhece o id do client (do .dat), não o do servidor
local function sameItem(item, clientId)
	return item and item:getType():getClientId() == clientId
end

local function sendLinkInfo(player, key)
	local link = links[key]
	if not link then
		send(player, { action = "linkinfo", key = key, expired = true })
		return
	end
	local info = {}
	for field, value in pairs(link.info) do
		info[field] = value
	end
	info.action, info.key = "linkinfo", key
	if player:getGroup():getAccess() then
		info.gm = link.gm
	end
	send(player, info)
end

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= ITEM_TOOLTIP.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')

	if action == "info" then
		if throttled(player, "info", ITEM_TOOLTIP.cooldown) then
			return
		end
		local cid, slot, id = number(buffer, "cid"), number(buffer, "slot"), number(buffer, "id")
		local container = cid and player:getContainerById(cid)
		local item = container and slot and container:getItem(slot)
		if not sameItem(item, id) then
			return
		end
		local info = buildInfo(player, item)
		info.cid, info.slot, info.id = cid, slot, id
		if player:getGroup():getAccess() then
			info.gm = gmText(item)
		end
		send(player, info)

	elseif action == "link" then
		local x, y, z, id = number(buffer, "x"), number(buffer, "y"), number(buffer, "z"), number(buffer, "id")
		local item = x and y and z and itemAt(player, x, y, z)
		if not sameItem(item, id) then
			return
		end
		if throttled(player, "link", ITEM_TOOLTIP.linkCooldown) then
			player:sendCancelMessage("Espere um pouco para linkar outro item.")
			return
		end
		local key, info = createLink(player, item)
		send(player, { action = "link", key = key, name = info.name })

	elseif action == "linkinfo" then
		if throttled(player, "linkinfo", ITEM_TOOLTIP.cooldown) then
			return
		end
		-- o client manda os códigos em lote ("keys"), assim que a mensagem com os links chega
		local keys = {}
		local list = buffer:match('"keys"%s*:%s*%[([^%]]*)%]')
		for key in (list or ""):gmatch("%d+") do
			if #keys < ITEM_TOOLTIP.maxKeys then
				keys[#keys + 1] = tonumber(key)
			end
		end
		for _, key in ipairs(keys) do
			sendLinkInfo(player, key)
		end
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("ItemTooltipLogin")

function loginEvent.onLogin(player)
	player:registerEvent("ItemTooltipOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("ItemTooltipLogout")

function logoutEvent.onLogout(player)
	local guid = player:getGuid()
	for _, kind in ipairs({ "info", "link", "linkinfo" }) do
		lastRequest[guid .. kind] = nil
	end
	return true
end

logoutEvent:register()
