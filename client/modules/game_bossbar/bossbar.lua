-- Barra de boss: quando um boss (lendário ou mítico, marcado pelo servidor em game_creatureforms) está na tela, mostra
-- no alto do mapa a sprite, o nome e a vida dele. Mostra o boss que você está atacando; sem ele, o mais perto.
-- Fica embaixo da barra de golpes do Domador quando ela também está no alto.

local CYCLE_MS = 200
local HEALTH_COLOR = '#e5484d'
local GAP = 6

local bar = nil
local currentId = nil
local cycleEvent = nil

local function forms()
  local module = modules.game_creatureforms
  return module and module.isBoss and module or nil
end

-- boss selvagem: o Pokémon de um jogador (summon, seu ou de outro) não mostra a barra
local function isWildBoss(creature, creatureForms)
  if creature:getHealthPercent() <= 0 or not creatureForms.isBoss(creature:getId()) then
    return false
  end
  local creatureType = creature:getType()
  return creatureType ~= CreatureTypeSummonOwn and creatureType ~= CreatureTypeSummonOther
end

-- o boss que a barra mostra: o alvo, se for boss; senão o boss mais perto na tela
local function pickBoss()
  local player = g_game.getLocalPlayer()
  local creatureForms = forms()
  if not player or not creatureForms then return nil end
  local attacking = g_game.getAttackingCreature()
  if attacking and isWildBoss(attacking, creatureForms) then
    return attacking
  end
  local pos = player:getPosition()
  if not pos then return nil end
  local best, bestDistance
  for _, creature in ipairs(g_map.getSpectatorsInRangeEx(pos, false, 9, 9, 7, 7)) do
    if isWildBoss(creature, creatureForms) then
      local cpos = creature:getPosition()
      local distance = math.max(math.abs(cpos.x - pos.x), math.abs(cpos.y - pos.y))
      if not bestDistance or distance < bestDistance then
        best, bestDistance = creature, distance
      end
    end
  end
  return best
end

-- abaixo do menu do alto e, se a barra de golpes do Domador estiver no alto, abaixo dela
local function place()
  local parent = bar:getParent()
  local top = parent:getY()
  local topMenu = modules.client_topmenu and modules.client_topmenu.getTopMenu and modules.client_topmenu.getTopMenu()
  if topMenu and topMenu:isVisible() then
    top = math.max(top, topMenu:getY() + topMenu:getHeight())
  end
  local pokemonBar = parent:getChildById('pokemonBar')
  if pokemonBar and pokemonBar:isVisible() and pokemonBar:getY() < top + 120 then
    top = math.max(top, pokemonBar:getY() + pokemonBar:getHeight())
  end
  bar:setMarginTop(top - parent:getY() + GAP)
end

local function update()
  local boss = pickBoss()
  if not boss then
    currentId = nil
    bar:hide()
    return
  end
  if currentId ~= boss:getId() then
    currentId = boss:getId()
    bar.portrait:setOutfit(boss:getOutfit())
    bar.name:setText(boss:getName())
  end
  local percent = boss:getHealthPercent()
  local fillWidth = math.floor(bar.health:getWidth() * percent / 100)
  bar.health.fill:setWidth(fillWidth)
  bar.health.fill:setVisible(fillWidth >= 10)
  bar.percent:setText(percent .. '%')
  place()
  bar:show()
  bar:raise()
end

local function cycle()
  cycleEvent = nil
  if g_game.isOnline() then
    update()
  end
  cycleEvent = scheduleEvent(cycle, CYCLE_MS)
end

local function onGameEnd()
  currentId = nil
  if bar then bar:hide() end
end

function init()
  bar = g_ui.loadUI('bossbar', modules.game_interface.getMapPanel())
  bar.health.fill:setImageColor(HEALTH_COLOR)
  connect(g_game, {onGameEnd = onGameEnd})
  cycle()
end

function terminate()
  disconnect(g_game, {onGameEnd = onGameEnd})
  if cycleEvent then
    removeEvent(cycleEvent)
    cycleEvent = nil
  end
  if bar then
    bar:destroy()
    bar = nil
  end
end
