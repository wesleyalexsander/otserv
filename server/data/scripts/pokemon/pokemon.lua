-- Domador: eventos, itens, comandos e protocolo com o client (logica em data/scripts/lib/pokemon.lua).
--
-- Comandos:
--   !m1 .. !m15         usa o golpe 1..15 da criatura que esta fora (no alvo atual; 14 e 15 = Mega Evolução)
--   !stop               a criatura fica parada no lugar (continua atacando); de novo, volta a seguir
--   !voltar             recolhe a criatura
--   !apelido <nome>     apelido da criatura que esta fora (vazio remove)
--   !criaturas          lista as criaturas que voce carrega
-- Protocolo (opcode POKEMON.opcode, JSON):
--   client -> servidor: {"action":"open"} | {"action":"release","data":{"uid":"..."}} | {"action":"recall"}
--                       {"action":"move","data":{"slot":n}} | {"action":"rename","data":{"uid":"...","name":"..."}}
--                       {"action":"addon","data":{"index":n}} (Set Addon da criatura que está fora; 0 = forma normal)
--                       {"action":"evolve","data":{"to":"especie"?}} (botão Evoluir do Poke Inventário: pedra da mochila)
--                       {"action":"balllooks","data":{"items":[{"cid":n,"slot":n,"id":n},...]}} (Pokémon das esferas
--                       nas mochilas abertas: o client desenha o Pokémon parado no lugar da esfera)
--   servidor -> client: party, status, cooldown, passivecd (passiva disparou e entrou em recarga), balllooks,
--                       evolvechoice (mais de uma evolução possível: o client mostra o menu para escolher)

-- ---------------------------------------------------------------- eventos de criatura

local spawnCallback = EventCallback

spawnCallback.onSpawn = function(monster, position, startup, artificial)
	monster:registerEvent("PokemonHealth")
	monster:registerEvent("PokemonDeath")
	-- selvagem do mapa nasce num nível do wildLevel da espécie (vida, dano e defesa: Pokemon.applyWildLevel). Os criados
	-- por script (artificial: instâncias, captura que falhou) cuidam do próprio nível
	if not artificial and not monster:getMaster() then
		Pokemon.applyWildLevel(monster)
	end
	return true
end

spawnCallback:register()

-- o jogador não ataca nem escolhe como alvo a própria criatura (o servidor recusa e o client cancela o alvo); e o
-- Pokémon selvagem não ataca o jogador que tem uma criatura fora:
-- Combat::canTargetCreature e canDoCombat chamam Creature:onTargetCombat (ligado em data/events/events.xml)
local targetCallback = EventCallback

targetCallback.onTargetCombat = function(creature, target)
	-- boss de raid invulnerável na mecânica não ataca ninguém (data/scripts/lib/instances_raid.lua)
	if creature and InstanceRaid and creature:isMonster() and InstanceRaid.isShielded(creature) then
		return RETURNVALUE_NOTPOSSIBLE
	end
	if creature and target and creature:isPlayer() then
		local master = target:getMaster()
		if master and master:getId() == creature:getId() then
			return RETURNVALUE_YOUMAYNOTATTACKTHISCREATURE
		end
	end
	-- criatura com dono (Pokémon e clones do Double Team/Team) não acerta o dono nem outra criatura do mesmo dono:
	-- os ataques em área do XML do monstro pegariam os clones e a criatura original
	local master = creature and target and creature:getMaster()
	if master then
		local targetMaster = target:getMaster()
		if target:getId() == master:getId() or (targetMaster and targetMaster:getId() == master:getId()) then
			return RETURNVALUE_YOUMAYNOTATTACKTHISCREATURE
		end
	end
	-- Pokémon selvagem só ataca o jogador sem criatura fora (com ela fora, ataca a criatura: Pokemon.combatThink) e
	-- fora do modo paz (/paz)
	if creature and target and target:isPlayer() and Pokemon.isWildPokemon(creature)
			and (Pokemon.activeSummon(target) or Pokemon.isPeaceful(target)) then
		return RETURNVALUE_YOUMAYNOTATTACKTHISPLAYER
	end
	return RETURNVALUE_NOERROR
end

targetCallback:register()

-- /paz (conta GM/admin): liga/desliga o modo em que Pokémon selvagem não ataca o jogador. Fica salvo no personagem.
local peaceTalk = TalkAction("/paz")

function peaceTalk.onSay(player, words, param)
	-- conta GM/admin (qualquer personagem dela) ou grupo com acesso de GM
	if player:getAccountType() < ACCOUNT_TYPE_GAMEMASTER and not player:getGroup():getAccess() then
		return true
	end
	-- personagem god: o grupo god (6) já é ignorado pelos monstros (flags ignoredbymonsters e cannotbeattacked);
	-- para testar, o /paz troca para o "god (atacavel)" (7, igual mas sem essas flags) e volta
	local groupId = player:getGroup():getId()
	local on
	if groupId == 6 or groupId == 7 then
		on = groupId == 7
		player:setGroup(Group(on and 6 or 7))
		player:setStorageValue(POKEMON.peaceStorage, 0)
	else
		on = not Pokemon.isPeaceful(player)
		player:setStorageValue(POKEMON.peaceStorage, on and 1 or 0)
	end
	player:getPosition():sendMagicEffect(on and CONST_ME_MAGIC_GREEN or CONST_ME_MAGIC_RED)
	Pokemon.message(player, on and "Modo paz ligado: os Pokémon selvagens não te atacam."
		or "Modo paz desligado: os Pokémon selvagens te atacam.")
	return false
end

peaceTalk:register()

-- no modo paz, os selvagens em volta que estiverem mirando no jogador soltam o alvo
local peaceThink = GlobalEvent("PokemonPeace")

function peaceThink.onThink(interval)
	for _, player in ipairs(Game.getPlayers()) do
		if Pokemon.isPeaceful(player) then
			local playerId = player:getId()
			for _, wild in ipairs(Game.getSpectators(player:getPosition(), false, false, 9, 9, 7, 7)) do
				if Pokemon.isWildPokemon(wild) then
					local current = wild:getTarget()
					if current and current:getId() == playerId then
						wild:removeTarget(player)
						wild:searchTarget()
					end
				end
			end
		end
	end
	return true
end

peaceThink:interval(1000)
peaceThink:register()

local healthEvent = CreatureEvent("PokemonHealth")

function healthEvent.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
	return Pokemon.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
end

healthEvent:register()

local deathEvent = CreatureEvent("PokemonDeath")

function deathEvent.onDeath(creature, corpse, killer, mostDamageKiller, lastHitUnjustified, mostDamageUnjustified)
	Pokemon.onDeath(creature, corpse)
	return true
end

deathEvent:register()

local loginEvent = CreatureEvent("PokemonLogin")

function loginEvent.onLogin(player)
	player:registerEvent("PokemonHealth")
	player:registerEvent("PokemonOpcode")
	player:registerEvent("PokemonLogout")
	player:registerEvent("PokemonPlayerDeath")
	return true
end

loginEvent:register()

local logoutEvent = CreatureEvent("PokemonLogout")

function logoutEvent.onLogout(player)
	Pokemon.recall(player, true)
	return true
end

logoutEvent:register()

local playerDeathEvent = CreatureEvent("PokemonPlayerDeath")

function playerDeathEvent.onDeath(player)
	Pokemon.recall(player, true)
	return true
end

playerDeathEvent:register()

local think = GlobalEvent("PokemonThink")

function think.onThink(interval)
	Pokemon.think()
	return true
end

think:interval(POKEMON.thinkInterval)
think:register()

local combat = GlobalEvent("PokemonCombat")

function combat.onThink(interval)
	Pokemon.combatThink()
	return true
end

combat:interval(POKEMON.combatInterval)
combat:register()

-- ---------------------------------------------------------------- esferas e itens

local emptyBall = Action()

-- "Usar" sem alvo (o client so mostra "Usar com" para itens multiuso do Tibia.dat) chega com target
-- vazio: uma tabela, nao um userdata
local function realTarget(item, target)
	if type(target) ~= "userdata" then
		return nil
	end
	return target
end

function emptyBall.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	target = realTarget(item, target) or Pokemon.takePendingTarget(player) or Pokemon.findCaptureTarget(player)
	if not target then
		Pokemon.message(player, "Nenhuma criatura para capturar por perto. Derrote uma e use a esfera no corpo dela.", "warning")
		return true
	end
	Pokemon.throwBall(player, item, target)
	return true
end

for id in pairs(POKEMON.balls) do
	emptyBall:id(id)
end
emptyBall:register()

local filledBall = Action()

function filledBall.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	if not Pokemon.isFilledBall(item) then
		return false
	end
	if item:getTopParent() ~= player then
		Pokemon.message(player, "Pegue a esfera antes de usar.", "warning")
		return true
	end
	Pokemon.release(player, item)
	return true
end

local filledIds = {}
for _, ball in pairs(POKEMON.balls) do
	if not filledIds[ball.filled] then
		filledIds[ball.filled] = true
		filledBall:id(ball.filled)
	end
end
filledBall:register()

local creatureItem = Action()

function creatureItem.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	target = realTarget(item, target) or Pokemon.takePendingTarget(player)
	if not target then
		-- sem alvo: vale para a criatura que esta fora
		local entry = Pokemon.getEntry(player)
		target = entry and Creature(entry.cid)
	end
	Pokemon.useItem(player, item, target)
	return true
end

for id in pairs(POKEMON.items) do
	creatureItem:id(id)
end
creatureItem:register()

-- ---------------------------------------------------------------- descricao ao olhar

local lookCallback = EventCallback

-- o olhar mostra uma informação por linha, logo depois da primeira ("You see a poke ball.") e antes do peso
local function withLines(description, lines, firstLine)
	local first, rest = description:match("^([^\n]*)(.*)$")
	return (firstLine or first) .. "\n" .. table.concat(lines, "\n") .. rest
end

-- "You see a poke ball." pelo nome do items.xml (esferas antigas ainda têm o nome trocado para o do Pokémon)
local function itemTypeLine(item)
	local itemType = ItemType(item:getId())
	local article = itemType:getArticle()
	return string.format("You see %s%s.", article ~= "" and (article .. " ") or "", itemType:getName())
end

-- "Shiny Mew [Mítico] [Level 100]": "Shiny" antes do nome, o tier e o nível entre colchetes depois dele
local function creatureLines(data, lines)
	lines[#lines + 1] = string.format("%s%s [%s] [Level %d]", data.shiny and "Shiny " or "", Pokemon.speciesName(data.species),
		Pokemon.getTier(data).name, data.level)
	return lines
end

-- nome da esfera sem acento, como o nome do item no items.xml ("Poke Ball")
local function ballName(data)
	local ball = Pokemon.ballByKey(data.ball)
	return ball and Pokemon.ascii(ball.name) or nil
end

lookCallback.onLook = function(player, thing, position, distance, description)
	if thing:isItem() then
		local data = Pokemon.read(thing)
		local corpseSpecies = Pokemon.corpseSpecies(thing)
		if corpseSpecies then
			local best = Pokemon.bestChance(0, Pokemon.getSpecies(corpseSpecies))
			if Pokemon.getSpecies(corpseSpecies).boss then
				description = string.format("%s\n%s derrotado: é um boss e não pode ser capturado.", description,
					Pokemon.speciesName(corpseSpecies))
			else
				description = string.format("%s\n%s derrotado: use uma esfera para capturar (%.1f%% com %s).", description,
					Pokemon.speciesName(corpseSpecies), best and best.chance or 0, best and best.name or "-")
			end
		elseif data then
			-- a primeira linha já é a esfera ("You see a poke ball."); embaixo, o Pokémon e as mesmas linhas do tooltip
			-- (Pokemon.creatureRows), sem vida nem peso; tier e nível já estão em "Mew [Mítico] [Level 100]"
			local lines = creatureLines(data, {})
			for _, r in ipairs(Pokemon.creatureRows(data)) do
				if r[1] ~= "Level" and r[1] ~= "Tier" then
					lines[#lines + 1] = r[1] .. ": " .. r[2]
				end
			end
			description = withLines(description, lines, itemTypeLine(thing)):gsub("\nIt weighs[^\n]*", "")
		elseif POKEMON.balls[thing:getId()] then
			local ball = POKEMON.balls[thing:getId()]
			description = string.format("%s\n%s: use em uma criatura selvagem para capturar%s.", description, ball.name,
				ball.guaranteed and " (captura garantida)" or string.format(" (bônus x%.1f)", ball.bonus))
		elseif POKEMON.items[thing:getId()] then
			local info = POKEMON.items[thing:getId()]
			local text = {
				heal = string.format("cura %d%% da vida de uma criatura", info.percent or 0),
				revive = string.format("reanima uma criatura desmaiada com %d%% da vida", info.percent or 0),
				level = "sobe uma criatura de nível",
				vitamin = info.stat and string.format("+%d EV em %s", info.amount, POKEMON_STAT_NAMES[info.stat]) or "",
				stone = "faz certas criaturas evoluírem",
			}
			description = string.format("%s\n%s: %s (use na esfera ou na criatura).", description, info.name, text[info.kind] or "")
		end
	elseif thing:isCreature() and thing:isMonster() then
		local entry = Pokemon.entryBySummon(thing:getId())
		if entry then
			-- a esfera vem antes do Pokémon, como no olhar da esfera
			local lines = {}
			lines[#lines + 1] = ballName(entry.data)
			description = withLines(description, creatureLines(entry.data, lines))
		elseif not thing:getMaster() then
			local species = Pokemon.getSpecies(thing:getName())
			if species and species.boss then
				-- lendários e míticos (boss = true): não podem ser capturados (Pokemon.throwBall)
				description = string.format("%s\nBoss: não pode ser capturado.", description)
			elseif species then
				local best = Pokemon.bestChance(thing:getHealth() / math.max(1, thing:getMaxHealth()), species)
				description = string.format("%s\nCapturável (nível %d a %d). Chance agora: %.1f%% com %s.", description,
					species.wildLevel[1], species.wildLevel[2], best and best.chance or 0, best and best.name or "-")
			end
		end
	end
	return description
end

lookCallback:register(1)

-- ---------------------------------------------------------------- comandos

local moveTalk = TalkAction("!m1", "!m2", "!m3", "!m4", "!m5", "!m6", "!m7", "!m8", "!m9", "!m10", "!m11", "!m12", "!m13",
	"!m14", "!m15")

function moveTalk.onSay(player, words, param)
	Pokemon.useMove(player, tonumber(words:sub(3)))
	return false
end

moveTalk:register()

local stopTalk = TalkAction("!stop")

function stopTalk.onSay(player, words, param)
	Pokemon.toggleStop(player)
	return false
end

stopTalk:register()

local recallTalk = TalkAction("!voltar")

function recallTalk.onSay(player, words, param)
	if not Pokemon.recall(player) then
		Pokemon.message(player, "Você não tem uma criatura fora da esfera.", "warning")
	end
	return false
end

recallTalk:register()

local renameTalk = TalkAction("!apelido")

function renameTalk.onSay(player, words, param)
	local entry = Pokemon.getEntry(player)
	if not entry then
		Pokemon.message(player, "Solte a criatura que vai ganhar o apelido.", "warning")
		return false
	end
	Pokemon.rename(player, entry.data.uid, param)
	return false
end

renameTalk:separator(" ")
renameTalk:register()

local listTalk = TalkAction("!criaturas")

function listTalk.onSay(player, words, param)
	local balls = Pokemon.listBalls(player)
	if #balls == 0 then
		Pokemon.message(player, "Você não carrega nenhuma criatura.", "warning")
		return false
	end
	local entry = Pokemon.getEntry(player)
	local lines = { "Suas criaturas:" }
	for _, ball in ipairs(balls) do
		local data = Pokemon.read(ball)
		if data then
			local out = entry and entry.data.uid == data.uid
			local moves = {}
			for i, id in ipairs(Pokemon.getMoves(data)) do
				moves[#moves + 1] = string.format("%d %s", i, POKEMON_MOVES[id].name)
			end
			lines[#lines + 1] = string.format("- %s (%s) Nv. %d%s | golpes: %s", Pokemon.displayName(data), Pokemon.speciesName(data.species),
				data.level, out and " [fora]" or (data.hp <= 0 and " [desmaiada]" or ""), table.concat(moves, ", "))
		end
	end
	-- lista longa: vai para o Server Log, não para um toast
	player:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, Pokemon.latin1(table.concat(lines, "\n")))
	return false
end

listTalk:register()

-- ---------------------------------------------------------------- protocolo com o client

local opcodeEvent = CreatureEvent("PokemonOpcode")

function opcodeEvent.onExtendedOpcode(player, opcode, buffer)
	if opcode ~= POKEMON.opcode then
		return
	end
	local action = buffer:match('"action"%s*:%s*"(%w+)"')
	local uid = buffer:match('"uid"%s*:%s*"(%d+)"')
	if action == "open" then
		Pokemon.sendParty(player)
	elseif action == "release" and uid then
		local ball = Pokemon.findBall(player, uid)
		if ball then
			Pokemon.release(player, ball)
		end
	elseif action == "recall" then
		Pokemon.recall(player)
	elseif action == "move" then
		local slot = tonumber(buffer:match('"slot"%s*:%s*(%d+)'))
		if slot then
			Pokemon.useMove(player, slot)
		end
	elseif action == "view" then
		local x = tonumber(buffer:match('"x"%s*:%s*(%d+)'))
		local y = tonumber(buffer:match('"y"%s*:%s*(%d+)'))
		if x and y then
			Pokemon.setViewRange(player, x, y)
		end
	elseif action == "stop" then
		Pokemon.toggleStop(player)
	elseif action == "order" then
		local function number(key)
			return tonumber(buffer:match('"' .. key .. '"%s*:%s*(%d+)'))
		end
		local x, y, z = number("x"), number("y"), number("z")
		if x and y and z then
			Pokemon.order(player, Position(x, y, z))
		end
	elseif action == "auto" then
		Pokemon.setAuto(player, buffer:match('"on"%s*:%s*true') ~= nil)
		Pokemon.sendParty(player)
	elseif action == "automega" then
		Pokemon.setAutoMega(player, buffer:match('"on"%s*:%s*true') ~= nil)
		Pokemon.sendParty(player)
	elseif action == "autotarget" then
		Pokemon.setAutoTarget(player, buffer:match('"on"%s*:%s*true') ~= nil)
		Pokemon.sendParty(player)
	elseif action == "target" then
		local function number(key)
			return tonumber(buffer:match('"' .. key .. '"%s*:%s*(%d+)')) or 0
		end
		Pokemon.setPendingTarget(player, { creature = number("creature"), x = number("x"), y = number("y"), z = number("z"),
			stack = number("stack"), clientId = number("clientId") })
	elseif action == "balllooks" then
		local items = {}
		local list = buffer:match('"items"%s*:%s*%[(.*)%]')
		for object in (list or ""):gmatch("%b{}") do
			local cid = tonumber(object:match('"cid"%s*:%s*(%d+)'))
			local slot = tonumber(object:match('"slot"%s*:%s*(%d+)'))
			local id = tonumber(object:match('"id"%s*:%s*(%d+)'))
			if cid and slot and id and #items < 64 then
				items[#items + 1] = { cid = cid, slot = slot, id = id }
			end
		end
		if #items > 0 then
			Pokemon.sendBallLooks(player, items)
		end
	elseif action == "addon" then
		local index = tonumber(buffer:match('"index"%s*:%s*(%d+)'))
		if index then
			Pokemon.setAddon(player, index)
		end
	elseif action == "evolve" then
		Pokemon.evolveActive(player, buffer:match('"to"%s*:%s*"([^"]+)"'))
	elseif action == "rename" and uid then
		Pokemon.rename(player, uid, buffer:match('"name"%s*:%s*"([^"]*)"') or "")
	end
end

opcodeEvent:register()
