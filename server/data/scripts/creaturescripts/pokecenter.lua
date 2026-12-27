-- Centro Pokémon do Centro (prédio de 2 andares do tools/mapgen/pokecenter.py, posições em lib/pokecenter_positions.lua):
--   * porta de vidro automática larga (3 sqm): quando alguém pisa na frente, na porta ou logo atrás dela as folhas
--     deslizam para os lados em 4 quadros (STEP_MS cada) e voltam do mesmo jeito quando esses sqm ficam vazios
--   * Enfermeira Joy atrás do balcão (cura e PC, npc/scripts/enfermeira.lua), criada ao ligar o servidor
--   * o computador abre o PC Pokémon (Pokemon.openPC, creaturescripts/pokepc.lua)

local P = POKECENTER_POSITIONS
local STEP_MS = 200 -- tempo de cada quadro da animação da porta (4 quadros: fechada, 1/3, 2/3, aberta)
local CLOSE_DELAY = 700 -- ms depois que o último sai dos sensores até começar a fechar

local level = 1 -- quadro atual da porta (1 = fechada, #stages = aberta)
local target = 1
local stepEvent = nil
local closeEvent = nil

local function setLevel(newLevel)
	for _, door in ipairs(P.doors) do
		local tile = Tile(Position(door.pos))
		local item = tile and tile:getItemById(door.stages[level])
		if item then
			item:transform(door.stages[newLevel])
		end
	end
	level = newLevel
end

-- anda um quadro por vez até o alvo: as folhas deslizam aos poucos para os lados (e voltam)
local function animate()
	stepEvent = nil
	if level == target then
		return
	end
	setLevel(level + (target > level and 1 or -1))
	if level ~= target then
		stepEvent = addEvent(animate, STEP_MS)
	end
end

local function moveTo(newTarget)
	target = newTarget
	if not stepEvent and level ~= target then
		animate()
	end
end

local function sensorsEmpty()
	for _, pos in ipairs(P.doorSensors) do
		local tile = Tile(Position(pos))
		if tile then
			for _, creature in ipairs(tile:getCreatures() or {}) do
				-- quem assiste uma transmissão (spectate) é fantasma e não conta
				if not (creature:isPlayer() and creature:isSpectating()) then
					return false
				end
			end
		end
	end
	return true
end

local sensor = MoveEvent()

function sensor.onStepIn(creature, item, position, fromPosition)
	if closeEvent then
		stopEvent(closeEvent)
		closeEvent = nil
	end
	moveTo(#P.doors[1].stages)
	return true
end

sensor:type("stepin")
for _, pos in ipairs(P.doorSensors) do
	sensor:position(Position(pos))
end
sensor:register()

local sensorOut = MoveEvent()

function sensorOut.onStepOut(creature, item, position, fromPosition)
	if closeEvent then
		stopEvent(closeEvent)
	end
	closeEvent = addEvent(function()
		closeEvent = nil
		if sensorsEmpty() then
			moveTo(1)
		end
	end, CLOSE_DELAY)
	return true
end

sensorOut:type("stepout")
for _, pos in ipairs(P.doorSensors) do
	sensorOut:position(Position(pos))
end
sensorOut:register()

-- a abertura da escada no andar de cima só pode ser usada pelo norte (o resto tem guarda-corpo): quem desce por ela
-- sempre cai nos degraus de baixo do térreo; se veio de cima por outro lado (pulando o guarda-corpo), volta para onde
-- estava
local stairsGuard = MoveEvent()

function stairsGuard.onStepIn(creature, item, position, fromPosition)
	local s = P.stairs
	if fromPosition.z ~= s.z - 1 then
		return true
	end
	if fromPosition.y == s.y - 1 and fromPosition.x >= s.x and fromPosition.x <= s.x + 1 then
		return true
	end
	creature:teleportTo(fromPosition, true)
	return true
end

stairsGuard:type("stepin")
stairsGuard:position(Position(P.stairs.x, P.stairs.y + 1, P.stairs.z))
stairsGuard:position(Position(P.stairs.x + 1, P.stairs.y + 1, P.stairs.z))
stairsGuard:register()

-- degrau de cima da esquerda: em cima o sqm dele é a quina chanfrada (parede), então ele não tem floorchange; quem pisa
-- nele vindo do mesmo andar sobe pelo sqm da direita (quem desce e cai nele não volta a subir)
local stairsSide = MoveEvent()

function stairsSide.onStepIn(creature, item, position, fromPosition)
	if fromPosition.z ~= position.z then
		return true
	end
	creature:teleportTo(Position(position.x + 1, position.y - 1, position.z - 1))
	creature:setDirection(DIRECTION_NORTH)
	return true
end

stairsSide:type("stepin")
stairsSide:position(Position(P.stairs.x, P.stairs.y, P.stairs.z))
stairsSide:register()

local computer = Action()

function computer.onUse(player, item, fromPosition, target, toPosition, isHotkey)
	Pokemon.openPC(player)
	return true
end

computer:id(unpack(P.pcItems))
computer:register()

local startup = GlobalEvent("PokecenterStartup")

function startup.onStartup()
	local npc = Game.createNpc("Enfermeira Joy", Position(P.nurse), false, true)
	if npc then
		npc:setDirection(DIRECTION_SOUTH)
	end
	return true
end

startup:register()
