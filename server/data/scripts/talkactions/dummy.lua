-- /dummy           coloca um Boneco de Treino na sua frente e grava no spawn do mapa (volta ao reiniciar); ele devolve
--                  um pouco do dano a quem bate, para testar o que dispara ao receber dano
-- /dummy remover   tira os bonecos em volta de voce e do spawn do mapa
-- So conta god. O boneco nao fica em zona de protecao (o Tibia nao deixa monstros la).

local NAME = "Boneco de Treino"
local NAMES = { [NAME] = true }
local SPAWN_FILE = "data/world/forgotten-spawn.xml"

local function readFile()
	local file = io.open(SPAWN_FILE, "rb")
	if not file then
		return nil
	end
	local content = file:read("*a")
	file:close()
	return content
end

local function writeFile(content)
	local file = io.open(SPAWN_FILE, "wb")
	if not file then
		return false
	end
	file:write(content)
	file:close()
	return true
end

local function addToSpawn(pos, name)
	local content = readFile()
	if not content then
		return false
	end
	local nl = content:find("\r\n", 1, true) and "\r\n" or "\n"
	local entry = string.format('\t<spawn centerx="%d" centery="%d" centerz="%d" radius="1">%s\t\t<monster name="%s" x="0" y="0" z="%d" spawntime="10" />%s\t</spawn>%s',
		pos.x, pos.y, pos.z, nl, name, pos.z, nl, nl)
	local updated, count = content:gsub("</spawns>", function() return entry .. "</spawns>" end)
	return count == 1 and writeFile(updated)
end

-- tira do arquivo os spawns de boneco a ate 1 quadrado de pos
local function removeFromSpawn(pos)
	local content = readFile()
	if not content then
		return 0
	end
	local removed = 0
	local updated = content:gsub('\t<spawn centerx="(%d+)" centery="(%d+)" centerz="(%d+)" radius="1">\r?\n\t\t<monster name="(' .. NAME .. '[^"]*)"[^\n]*\n\t</spawn>\r?\n',
		function(x, y, z, name)
			if not NAMES[name] then
				return nil
			end
			if tonumber(z) == pos.z and math.abs(tonumber(x) - pos.x) <= 1 and math.abs(tonumber(y) - pos.y) <= 1 then
				removed = removed + 1
				return ""
			end
		end)
	if removed > 0 then
		writeFile(updated)
	end
	return removed
end

local talk = TalkAction("/dummy")

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local pos = player:getPosition()

	if param:lower():find("remov") then
		local count = 0
		for _, creature in ipairs(Game.getSpectators(pos, false, false, 1, 1, 1, 1)) do
			if creature:isMonster() and NAMES[creature:getName()] then
				creature:getPosition():sendMagicEffect(CONST_ME_POFF)
				creature:remove()
				count = count + 1
			end
		end
		local fromFile = removeFromSpawn(pos)
		player:sendToast("Boneco", string.format("Bonecos removidos: %d (spawn do mapa: %d).", count, fromFile))
		return false
	end

	local target = Position(pos.x, pos.y, pos.z)
	target:getNextPosition(player:getDirection())
	local tile = Tile(target)
	if not tile or tile:hasFlag(TILESTATE_PROTECTIONZONE) then
		player:sendToast("Boneco", "Não dá para colocar o boneco em zona de proteção. Saia do templo/depot e vire para um piso livre.")
		return false
	end
	local name = NAME
	local dummy = Game.createMonster(name, target, false, true)
	if not dummy then
		player:sendToast("Boneco", "Não há espaço na sua frente para o boneco.")
		return false
	end
	target = dummy:getPosition()
	target:sendMagicEffect(CONST_ME_MAGIC_GREEN)
	local saved = addToSpawn(target, name)
	player:sendToast("Boneco", string.format("%s em %d, %d, %d%s", name, target.x, target.y, target.z,
		saved and " (gravado no spawn do mapa)." or " (não foi possível gravar no spawn; some ao reiniciar)."))
	return false
end

talk:separator(" ")
talk:register()
