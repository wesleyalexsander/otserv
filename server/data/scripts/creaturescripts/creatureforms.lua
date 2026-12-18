-- Formas das criaturas para o client (modules/game_creatureforms): baby (criatura menor) e aura (chama em volta da
-- criatura: um dos nomes de CREATURE_FORMS.auras ou uma cor livre, ver CreatureForms.isAura). As duas podem estar juntas.
-- Protocolo: opcode estendido CREATURE_FORMS.opcode com JSON.
--   client -> servidor: {"action":"get","data":{"cids":[n,...]}} (criaturas que apareceram na tela do jogador)
--   servidor -> client: {"action":"forms","list":[{"cid":n,"baby":bool,"aura":"ssj","shader":"gold","ghost":bool,
--   "title":"Mestre","titleColor":"#ffd24a","titleEffect":"gold","boss":bool},...]} (aura "" = sem aura; shader = escolhido pelo jogador
--   em outfitshaders.lua, "" = nenhum, e o client só desenha quando não há aura; title = texto do título escolhido em
--   titles.lua, desenhado acima do nome, "" = nenhum; ghost = Pokémon do tipo fantasma, translúcido no client;
--   boss = barra de boss)
--
-- Outros sistemas ligam a forma com CreatureForms.set(creature, {baby = true, aura = "kaioken"}) e desligam com
-- CreatureForms.set(creature, nil). {ultra = true}, do formato antigo, ainda vale como aura "ultra".
-- O shader e o título são separados (CreatureForms.setShader / setTitle, quem salva é o outfitshaders.lua e o
-- titles.lua): CreatureForms.set não mexe neles.
-- Quem está vendo a criatura recebe na hora; quem chegar depois pergunta ao ver.
-- A forma de um player fica salva (storage CREATURE_FORMS.storage) e volta no login; a da criatura do Domador fica na
-- esfera (campo form do Pokemon) e volta quando ela sai.
-- GM: /forma [baby] [ultra|ssj|kaioken|black|#rrggbb] | ambos | normal [eu|pokemon]
--   cor livre: "#rrggbb" (meio da chama; as pontas saem dela) ou "#rrggbb#rrggbb/pulsação,intensidade,pontas,
--   velocidade,tom", por exemplo /forma #33ccff ou /forma #ff00ff#440044/14,0.25
--   vale para o alvo atual; sem alvo, para a criatura do Domador que está fora e, sem ela, para o próprio personagem.
--   "eu" ou "pokemon" no fim escolhem direto.

local CREATURE_FORMS = {
	opcode = 218,
	maxCids = 50, -- criaturas por pedido
	cooldown = 100, -- ms entre pedidos do mesmo jogador
	range = {x = 9, y = 7}, -- quem recebe a mudança (a tela do client, com sobra)
	auras = {
		ultra = "Instinto Superior",
		ssj = "Super Saiyajin",
		kaioken = "Kaio-ken",
		black = "Goku Black",
	},
	-- forma salva do player: indice da aura em auraOrder * 2 + 1 se baby (-1 = normal). Só acrescente no fim da
	-- lista, senão as formas salvas mudam de aura
	storage = 46400,
	auraOrder = {"ultra", "ssj", "kaioken", "black"},
	-- aura de cor livre salva: customBase + cor do meio (rgb) * 2 + 1 se baby (as pontas e a pulsação não são salvas)
	customBase = 1000,
}

local forms = {} -- id da criatura -> {baby, aura}
local lastRequest = {}

CreatureForms = {}

local function encodeList(list)
	return Pokemon.encode({action = "forms", list = list})
end

-- Pokémon do tipo fantasma: o client desenha translúcido (e o monstro atravessa parede, flag passwalls do XML).
-- A espécie vem da esfera (criatura domada, que tem apelido) ou do nome (selvagem)
local function speciesOf(cid)
	local creature = Creature(cid)
	if not creature or not creature:isMonster() or not POKEMON_SPECIES then
		return nil
	end
	local pokemonEntry = Pokemon and Pokemon.entryBySummon and Pokemon.entryBySummon(cid)
	return pokemonEntry and POKEMON_SPECIES[pokemonEntry.data.species] or POKEMON_SPECIES[creature:getName():lower()]
end

local function isGhost(cid)
	local species = speciesOf(cid)
	for _, t in ipairs(species and species.types or {}) do
		if t == "ghost" then
			return true
		end
	end
	return false
end

-- boss (lendários e míticos, boss = true na espécie): o client mostra a barra de boss (modules/game_bossbar)
local function isBoss(cid)
	local species = speciesOf(cid)
	return species ~= nil and species.boss == true
end

local function entry(cid, form)
	local title = form and form.title and Titles and Titles.info(form.title)
	return {cid = cid, baby = form and form.baby or false, aura = form and form.aura or "",
		shader = form and form.shader or "", title = title and title.name or "", titleColor = title and title.color or "",
		titleEffect = title and title.effect or "",
		ghost = isGhost(cid), boss = isBoss(cid)}
end

-- sem baby, aura, shader nem título a criatura volta a não ter forma
local function isEmpty(form)
	return not form.baby and not form.aura and not form.shader and not form.title
end

local function broadcast(creature)
	local buffer = encodeList({entry(creature:getId(), forms[creature:getId()])})
	local range = CREATURE_FORMS.range
	for _, spectator in ipairs(Game.getSpectators(creature:getPosition(), false, true, range.x, range.x, range.y, range.y)) do
		spectator:sendExtendedOpcode(CREATURE_FORMS.opcode, buffer)
	end
end

function CreatureForms.get(creature)
	return forms[creature:getId()]
end

-- aura de cor livre: "#rrggbb", com "#rrggbb" das pontas e "/números" (pulsação, intensidade, pontas, velocidade, tom)
-- opcionais
local function isCustomAura(aura)
	if type(aura) ~= "string" then
		return false
	end
	local rest = aura:match("^#%x%x%x%x%x%x(.*)$")
	if not rest then
		return false
	end
	local outer, params = rest:match("^(#?%x*)(.*)$")
	if outer ~= "" and not outer:match("^#%x%x%x%x%x%x$") then
		return false
	end
	return params == "" or params:match("^/[%d%.,]*$") ~= nil
end

function CreatureForms.isAura(aura)
	return CREATURE_FORMS.auras[aura] ~= nil or isCustomAura(aura)
end

local function encodeForm(form)
	if not form then
		return -1
	end
	if isCustomAura(form.aura) then
		return CREATURE_FORMS.customBase + tonumber(form.aura:sub(2, 7), 16) * 2 + (form.baby and 1 or 0)
	end
	local index = 0
	for i, name in ipairs(CREATURE_FORMS.auraOrder) do
		if name == form.aura then
			index = i
			break
		end
	end
	return index * 2 + (form.baby and 1 or 0)
end

local function decodeForm(value)
	if not value or value <= 0 then
		return nil
	end
	if value >= CREATURE_FORMS.customBase then
		value = value - CREATURE_FORMS.customBase
		return {baby = value % 2 == 1, aura = string.format("#%06x", math.floor(value / 2))}
	end
	local aura = CREATURE_FORMS.auraOrder[math.floor(value / 2)]
	local baby = value % 2 == 1
	if not baby and not aura then
		return nil
	end
	return {baby = baby, aura = aura}
end

CreatureForms.encode = encodeForm
CreatureForms.decode = decodeForm

-- form: {baby = bool, aura = nome de CREATURE_FORMS.auras ou cor livre "#rrggbb..."} ou nil para voltar ao normal
function CreatureForms.set(creature, form)
	local cid = creature:getId()
	local aura = form and form.aura
	if form and not aura and form.ultra then
		aura = "ultra"
	end
	if aura and not CreatureForms.isAura(aura) then
		aura = nil
	end
	local old = forms[cid]
	local kept = {baby = form and form.baby == true or false, aura = aura, shader = old and old.shader,
		title = old and old.title}
	forms[cid] = not isEmpty(kept) and kept or nil
	if creature:isPlayer() then
		creature:setStorageValue(CREATURE_FORMS.storage, encodeForm(forms[cid]))
	elseif Pokemon and Pokemon.entryBySummon then
		-- criatura do Domador: a forma vai para a esfera
		local pokemonEntry = Pokemon.entryBySummon(cid)
		local master = creature:getMaster()
		if pokemonEntry and master and master:isPlayer() then
			pokemonEntry.data.form = math.max(0, encodeForm(forms[cid]))
			Pokemon.save(master, pokemonEntry)
		end
	end
	broadcast(creature)
end

-- campo separado da forma (shader, title): muda só o que os clients desenham, sem salvar
local function setField(creature, key, value)
	local cid = creature:getId()
	if value == "" then
		value = nil
	end
	local form = forms[cid] or {baby = false}
	form[key] = value
	forms[cid] = not isEmpty(form) and form or nil
	broadcast(creature)
end

-- shader escolhido (id da lista de outfitshaders.lua) ou nil
function CreatureForms.setShader(creature, shader)
	setField(creature, "shader", shader)
end

-- título escolhido (id da lista de titles.lua) ou nil
function CreatureForms.setTitle(creature, title)
	setField(creature, "title", title)
end

-- ---------------------------------------------------------------- eventos

local opcodeEvent = CreatureEvent("CreatureFormsOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= CREATURE_FORMS.opcode then
		return
	end
	local now = os.mtime()
	local guid = player:getGuid()
	if lastRequest[guid] and now - lastRequest[guid] < CREATURE_FORMS.cooldown then
		return
	end
	lastRequest[guid] = now

	-- só responde as criaturas que têm forma (o resto continua normal no client)
	local list = {}
	local cids = buffer:match('"cids"%s*:%s*%[([^%]]*)%]') or ""
	local count = 0
	for cid in cids:gmatch("%d+") do
		count = count + 1
		if count > CREATURE_FORMS.maxCids then
			break
		end
		cid = tonumber(cid)
		local form = forms[cid]
		if form and not Creature(cid) then
			forms[cid] = nil -- a criatura já não existe
			form = nil
		end
		if form or isGhost(cid) or isBoss(cid) then
			table.insert(list, entry(cid, form))
		end
	end
	if #list > 0 then
		player:sendExtendedOpcode(CREATURE_FORMS.opcode, encodeList(list))
	end
end

opcodeEvent:register()

local loginEvent = CreatureEvent("CreatureFormsLogin")

function loginEvent.onLogin(player)
	player:registerEvent("CreatureFormsOpcode")
	-- a forma salva volta: o client de quem vê o player (e o dele) pergunta ao ver a criatura aparecer
	forms[player:getId()] = decodeForm(player:getStorageValue(CREATURE_FORMS.storage))
	local form = forms[player:getId()] or {baby = false}
	form.shader = OutfitShaders and OutfitShaders.saved(player) or nil
	form.title = Titles and Titles.saved(player) or nil
	forms[player:getId()] = not isEmpty(form) and form or nil
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("CreatureFormsLogout")

function logoutEvent.onLogout(player)
	lastRequest[player:getGuid()] = nil
	forms[player:getId()] = nil
	return true
end

logoutEvent:register()

-- ---------------------------------------------------------------- comando de GM (teste)

-- "/forma baby ssj" junta as duas; "ambos" e o atalho antigo para baby + ultra
local function parseForm(param)
	if param == "normal" then
		return nil, true
	end
	if param == "ambos" then
		return {baby = true, aura = "ultra"}, true
	end
	local form = {}
	for word in param:gmatch("%S+") do
		if word == "baby" then
			form.baby = true
		elseif CreatureForms.isAura(word) and not form.aura then
			form.aura = word
		else
			return nil, false
		end
	end
	return form, form.baby or form.aura ~= nil
end

local formaTalk = TalkAction("/forma")

function formaTalk.onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end
	param = param:lower():gsub("^%s+", ""):gsub("%s+$", "")
	local who = param:match("%s(eu)$") or param:match("%s(pokemon)$")
	if who then
		param = param:gsub("%s+" .. who .. "$", "")
	end
	local form, valid = parseForm(param)
	if not valid then
		player:sendCancelMessage("Use: /forma [baby] [ultra | ssj | kaioken | black | #rrggbb] | ambos | normal [eu | pokemon]")
		return false
	end
	local summon = Pokemon and Pokemon.activeSummon(player) or player:getSummons()[1]
	local target
	if who == "eu" then
		target = player
	elseif who == "pokemon" then
		target = summon
		if not target then
			player:sendCancelMessage("Você não tem uma criatura fora da esfera.")
			return false
		end
	else
		target = player:getTarget() or summon or player
	end
	CreatureForms.set(target, form)
	player:sendToast("Formas", string.format("%s agora: %s.", target:getName(), param))
	return false
end

formaTalk:separator(" ")
formaTalk:register()
