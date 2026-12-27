-- Shaders do personagem e do Pokémon: o lado do servidor do módulo game_outfitshaders (opcode OUTFIT_SHADERS.opcode).
-- O jogador escolhe um shader da lista para ele e outro para o Pokémon que está fora da esfera. Quem desenha e
-- sincroniza com quem está vendo é o CreatureForms (creatureforms.lua, campo shader); a aura, quando existe, tem
-- prioridade no client e o shader volta quando ela acaba.
-- Salvo: o do personagem na storage OUTFIT_SHADERS.storage (posição na lista), o do Pokémon na esfera (campo
-- shader do Pokemon, volta quando ele sai).
-- Protocolo (JSON):
--   client -> servidor: {"action":"open"}                                   pede o estado
--                       {"action":"set","target":"player"|"pokemon","shader":"gold"}   "" = sem shader
--   servidor -> client: {"action":"state","shaders":[{id,name,desc,unlocked}],"player":"gold",
--                        "pokemon":{"cid":n,"name":"Pikachu","shader":""} ou false}
-- Liberar: shaders com locked = true só aparecem liberados depois de OutfitShaders.unlock(player, id) (bits na
-- storage OUTFIT_SHADERS.unlockStorage). Os outros são livres.
-- GM: /shader <id|normal> [eu|pokemon]

OUTFIT_SHADERS = {
	opcode = 224,
	storage = 46401, -- posição na lista do shader do personagem (0 ou -1 = nenhum)
	unlockStorage = 46402,
	cooldown = 400, -- ms entre trocas
	-- só acrescente no fim: a posição é o que fica salvo no personagem. O id é o nome do shader no client sem o
	-- "outfit_" (client/modules/game_shaders/shaders.lua e client/data/shaders/outfit_<id>.frag)
	list = {
		{id = "gold", name = "Ouro", desc = "Ouro polido com um brilho passando."},
		{id = "chrome", name = "Cromado", desc = "Prata espelhada com reflexos."},
		{id = "shadow", name = "Sombra", desc = "Corpo sombrio com fumaça roxa."},
		{id = "frost", name = "Gelo", desc = "Geada e cristais piscando."},
		{id = "spectral", name = "Espectral", desc = "Translúcido como um fantasma."},
		{id = "prism", name = "Prisma", desc = "Arco-íris correndo pelo corpo."},
		{id = "stardust", name = "Poeira Estelar", desc = "Estrelinhas brilhando em volta."},
		{id = "glitch", name = "Glitch", desc = "Falha digital com cores separadas."},
		{id = "stone", name = "Pedra", desc = "Petrificado, com rachaduras."},
		{id = "neon", name = "Neon", desc = "Contorno de neon rosa e ciano."},
		-- anime
		{id = "kyuubi", name = "Chakra da Kyuubi", desc = "Naruto: manto de chakra laranja borbulhando."},
		{id = "susanoo", name = "Susanoo", desc = "Naruto: chama etérea roxa em volta do corpo."},
		{id = "gearfive", name = "Gear 5", desc = "One Piece: corpo branco quicando entre nuvens."},
		{id = "geartwo", name = "Gear 2", desc = "One Piece: pele avermelhada soltando vapor."},
		{id = "hollow", name = "Hollow", desc = "Bleach: pressão espiritual negra e vermelha."},
		{id = "blackflash", name = "Black Flash", desc = "Jujutsu Kaisen: raios negros em rajadas."},
		{id = "waterbreath", name = "Resp. da Água", desc = "Demon Slayer (Respiração da Água): ondas azuis com espuma."},
		{id = "thunderbreath", name = "Resp. do Trovão", desc = "Demon Slayer (Respiração do Trovão): raios amarelos estalando."},
		{id = "flash", name = "Raios do Flash", desc = "Raios amarelos saltando do corpo e rastro de velocidade."},
		{id = "reverseflash", name = "Reverse-Flash", desc = "Raios vermelhos e rastro amarelo de velocidade."},
		{id = "zoom", name = "Zoom", desc = "Raios azuis e rastro escuro de velocidade."},
		{id = "savitar", name = "Savitar", desc = "Raios branco-azulados e rastro prateado."},
		-- Naruto
		{id = "sage", name = "Modo Sábio", desc = "Naruto: energia natural laranja e calma em volta."},
		{id = "sharingan", name = "Sharingan", desc = "Naruto: tom vermelho e contorno carmesim pulsando."},
		{id = "rinnegan", name = "Rinnegan", desc = "Naruto: anéis roxos se espalhando do centro."},
		{id = "chidori", name = "Chidori", desc = "Naruto: raios azuis curtos chiando em volta."},
		{id = "rasengan", name = "Rasengan", desc = "Naruto: espiral de vento azul girando."},
		{id = "eightgates", name = "Oito Portões", desc = "Naruto: pele vermelha e chama verde-água."},
		{id = "cursemark", name = "Selo Amaldiçoado", desc = "Naruto: marcas escuras e aura roxa."},
		{id = "amaterasu", name = "Amaterasu", desc = "Naruto: chamas negras com bordas roxas."},
		-- Dragon Ball
		{id = "ssjtwo", name = "Super Saiyajin 2", desc = "Dragon Ball: chama dourada e raios azuis."},
		{id = "ssjfour", name = "Super Saiyajin 4", desc = "Dragon Ball: corpo avermelhado e chama dourada."},
		{id = "ssjgod", name = "SSJ God", desc = "Dragon Ball: chama vermelha e rosada, suave."},
		{id = "ssjblue", name = "SSJ Blue", desc = "Dragon Ball: chama azul-ciano calma."},
		{id = "ultrainstinct", name = "Instinto Superior", desc = "Dragon Ball: corpo prateado e brilho calmo."},
		{id = "ultraego", name = "Ultra Ego", desc = "Dragon Ball: chama magenta e roxa forte."},
		{id = "legendary", name = "Lendário", desc = "Dragon Ball: chama verde brutal com raios."},
		{id = "kamehameha", name = "Kamehameha", desc = "Dragon Ball: energia azul pulsando em volta."},
		-- novos entram sempre no fim (a storage guarda a posição na lista)
		{id = "flashvibrate", name = "Vibração", desc = "O corpo vibrando rápido, com borrão de movimento."},
		-- datas comemorativas
		{id = "halloween", name = "Halloween", desc = "Morcegos, fantasminhas e névoa roxa e laranja."},
		{id = "natal", name = "Natal", desc = "Neve caindo e luzinhas coloridas piscando no contorno."},
		{id = "anonovo", name = "Ano Novo", desc = "Fogos de artifício estourando e purpurina dourada."},
		{id = "pascoa", name = "Páscoa", desc = "Ovos pintados flutuando e contorno em tons pastel."},
		{id = "namorados", name = "Dia dos Namorados", desc = "Corações subindo e brilho rosa pulsando."},
		{id = "carnaval", name = "Carnaval", desc = "Confete colorido caindo e contorno arco-íris."},
		{id = "festajunina", name = "Festa Junina", desc = "Bandeirinhas, brasas da fogueira e luz quente."},
		{id = "crystal", name = "Cristal", desc = "Cristal lapidado com um feixe de prisma passando."},
	},
}

OutfitShaders = {}

local lastChange = {}

local function indexOf(id)
	for i, shader in ipairs(OUTFIT_SHADERS.list) do
		if shader.id == id then
			return i
		end
	end
	return nil
end

function OutfitShaders.isUnlocked(player, id)
	local index = indexOf(id)
	if not index then
		return false
	end
	if not OUTFIT_SHADERS.list[index].locked then
		return true
	end
	local bits = math.max(0, player:getStorageValue(OUTFIT_SHADERS.unlockStorage))
	return bit.band(bits, bit.lshift(1, index - 1)) ~= 0
end

function OutfitShaders.unlock(player, id)
	local index = indexOf(id)
	if not index then
		return false
	end
	local bits = math.max(0, player:getStorageValue(OUTFIT_SHADERS.unlockStorage))
	player:setStorageValue(OUTFIT_SHADERS.unlockStorage, bit.bor(bits, bit.lshift(1, index - 1)))
	return true
end

-- shader salvo no personagem (id) ou nil
function OutfitShaders.saved(player)
	local shader = OUTFIT_SHADERS.list[player:getStorageValue(OUTFIT_SHADERS.storage)]
	return shader and shader.id or nil
end

-- criatura que acabou de sair da esfera com o shader guardado nela (lib/pokemon.lua)
function OutfitShaders.restore(creature, id)
	if indexOf(id) then
		CreatureForms.setShader(creature, id)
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
function OutfitShaders.sendState(player)
	local shaders = {}
	for _, shader in ipairs(OUTFIT_SHADERS.list) do
		shaders[#shaders + 1] = {id = shader.id, name = shader.name, desc = shader.desc,
			unlocked = OutfitShaders.isUnlocked(player, shader.id)}
	end
	local pokemon = false
	local summon, entry = pokemonSummon(player)
	if summon then
		pokemon = {cid = summon:getId(), name = Pokemon.displayName(entry.data), shader = entry.data.shader or ""}
	end
	player:sendExtendedOpcode(OUTFIT_SHADERS.opcode, Pokemon.encode({action = "state", shaders = shaders,
		player = OutfitShaders.saved(player) or "", pokemon = pokemon}))
end

-- id "" tira o shader. Devolve falso com o motivo
function OutfitShaders.apply(player, target, id)
	if id ~= "" then
		local index = indexOf(id)
		if not index then
			return false, "Esse shader não existe."
		end
		if not OutfitShaders.isUnlocked(player, id) then
			return false, "Você ainda não liberou esse shader."
		end
	end
	if target == "pokemon" then
		local summon, entry = pokemonSummon(player)
		if not summon then
			return false, "Solte um Pokémon da esfera para aplicar o shader nele."
		end
		entry.data.shader = id
		Pokemon.save(player, entry)
		CreatureForms.setShader(summon, id)
		-- o Poke Inventário mostra o Pokémon com o shader
		Pokemon.sendParty(player)
		return true, Pokemon.displayName(entry.data)
	end
	player:setStorageValue(OUTFIT_SHADERS.storage, id ~= "" and indexOf(id) or 0)
	CreatureForms.setShader(player, id)
	return true, player:getName()
end

local function nameOf(id)
	local index = indexOf(id)
	return index and OUTFIT_SHADERS.list[index].name or "Nenhum"
end

-- ---------------------------------------------------------------- eventos

local opcodeEvent = CreatureEvent("OutfitShadersOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= OUTFIT_SHADERS.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	if action == "set" then
		local now = os.mtime()
		if lastChange[player:getId()] and now - lastChange[player:getId()] < OUTFIT_SHADERS.cooldown then
			return OutfitShaders.sendState(player)
		end
		lastChange[player:getId()] = now
		local target = buffer:match('"target"%s*:%s*"(%w+)"') == "pokemon" and "pokemon" or "player"
		local id = buffer:match('"shader"%s*:%s*"(%w*)"') or ""
		local ok, result = OutfitShaders.apply(player, target, id)
		if ok then
			player:sendToast("Shader", id ~= "" and string.format("%s agora está com %s.", result, nameOf(id))
				or string.format("%s voltou ao normal.", result), "success")
		else
			player:sendToast("Shader", result, "warning")
		end
	end
	OutfitShaders.sendState(player)
end

opcodeEvent:register()

local loginEvent = CreatureEvent("OutfitShadersLogin")

function loginEvent.onLogin(player)
	player:registerEvent("OutfitShadersOpcode")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("OutfitShadersLogout")

function logoutEvent.onLogout(player)
	lastChange[player:getId()] = nil
	return true
end

logoutEvent:register()

-- ---------------------------------------------------------------- comando de GM (teste)

local shaderTalk = TalkAction("/shader")

function shaderTalk.onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end
	local id, who = param:lower():match("^%s*(%w+)%s*(%w*)%s*$")
	if not id or (id ~= "normal" and not indexOf(id)) then
		local ids = {}
		for _, shader in ipairs(OUTFIT_SHADERS.list) do
			ids[#ids + 1] = shader.id
		end
		player:sendToast("Shader", "Use: /shader <" .. table.concat(ids, " | ") .. " | normal> [eu | pokemon]", "info")
		return false
	end
	local ok, result = OutfitShaders.apply(player, who == "pokemon" and "pokemon" or "player", id == "normal" and "" or id)
	player:sendToast("Shader", ok and string.format("%s: %s.", result, nameOf(id)) or result, ok and "success" or "warning")
	return false
end

shaderTalk:separator(" ")
shaderTalk:register()
