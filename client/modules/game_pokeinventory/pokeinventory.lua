-- Poke Inventário, no modelo do inventário da base de origem. Funciona com o party do Domador (game_pokemon chama onParty): o
-- cartão mostra o Pokémon que está fora (vida ao vivo pelo "status" do servidor, MP), a equipe tem um slot por esfera
-- carregada (máximo 6; clicar chama ou troca), o AVG é o nível médio da equipe, o relógio e o fundo dia/noite seguem a
-- hora do jogo, o PC abre perto da Enfermeira Joy e a pokébola recolhe. O que ainda é de exemplo (clima, TM,
-- evoluir, voar, Pokédex, chave, cabeça, autoball) continua pelos ids do otui. O Stop (luva) é o mesmo da barra de
-- golpes; o Order mira um sqm (game_interface.startPositionTarget) e manda a ordem ao Domador (Pokemon.order):
--   hero (image-source hero_day / hero_night pelo horário), name, level, portrait.creature, portrait.sleep (Zz),
--   hpValue, hpMax, hpBar.fill, mpBar.fill (energia), clock, avg
--   barra de atalhos (tools): climatic (ícone weather_<clima>), mochilaCap, avgInfo, tmButton, evolveButton, up, down
--   equipe (team): cada slot tem creature, a barrinha de vida (fill, bar_mini_hp ou bar_mini_low), o selo assist (P2)
--   e o desmaiado: creature apagada sob uma camada escura (faintShade), moldura avermelhada e sem a barra de vida
--   ações: slots de chave, cabeça, pokébola e autoball (item de exemplo); Pokédex, PokéStop e Order. O slot da mochila
--   (bagSlot) é de verdade: mostra a mochila do personagem e abre ela no clique (o inventário do treinador,
--   game_inventory, fica escondido). Sem depender desta janela: a mochila abre sozinha ao entrar no jogo e no Alt+B
-- Layout do card: tudo preso ao topo e à esquerda do próprio card (sem âncora entre irmãos que volte), barras com
-- o preenchimento em "fill" (largura = valor), chips desenham o próprio texto (text-offset com o ícone à esquerda).

local window = nil
local button = nil

function toggle()
  if not window then return end
  if button:isOn() then
    window:close()
  else
    window:open()
  end
end

-- criaturas e itens de exemplo (&exampleOutfit / &exampleItem no otui, ids do client): só valem depois que o .dat é
-- carregado, no login (antes disso o Creature::setOutfit descarta o looktype), então são aplicados ao entrar no jogo
local function applyExampleOutfits()
  if not window then return end
  for _, widget in ipairs(window:recursiveGetChildren()) do
    if widget.exampleOutfit then
      widget:setOutfit({type = tonumber(widget.exampleOutfit)})
    end
    if widget.exampleItem then
      local item = widget:getChildById('item')
      if item then item:setItemId(tonumber(widget.exampleItem)) end
    end
  end
end

local TEAM_MAX = 6
local MINI_BAR = 40
local party = nil

-- centraliza o conteúdo de um PokeInvChip (ícone de 12px + 4px de espaço + texto) na largura do chip, já que o texto
-- muda de largura (horário, AVG)
local CHIP_ICON, CHIP_GAP = 12, 4

local function centerChip(chip, hasIcon)
  local content = chip:getTextSize().width + (hasIcon and CHIP_ICON + CHIP_GAP or 0)
  local left = math.floor((chip:getWidth() - content) / 2)
  if hasIcon then
    chip:setIconOffsetX(left)
    left = left + CHIP_ICON + CHIP_GAP
  end
  chip:setTextOffset({x = left, y = 1})
end

local function setFill(bar, ratio, width)
  local fill = bar:getChildById('fill')
  if not fill then return end
  local w = math.floor((width or bar:getWidth()) * math.max(0, math.min(1, ratio)))
  fill:setWidth(w)
  fill:setVisible(w >= 4)
end

-- aparência do Pokémon da equipe com o shader escolhido para ele (game_outfitshaders, registrados no game_shaders)
local function creatureOutfit(creature)
  local outfit = {type = creature.lookType}
  if creature.shader and creature.shader ~= '' then
    outfit.shader = 'outfit_' .. creature.shader
  end
  return outfit
end

local function activeCreature()
  for _, creature in ipairs(party and party.creatures or {}) do
    if creature.out then return creature end
  end
  return nil
end

-- cartão do alto: o Pokémon que está fora; sem nenhum, o próprio treinador
local function updateHero()
  if not window then return end
  local hero = window:recursiveGetChildById('hero')
  if not hero then return end
  local creature = activeCreature()
  local player = g_game.getLocalPlayer()
  local hpBar, mpBar = hero:getChildById('hpBar'), hero:getChildById('mpBar')
  if creature then
    hero.name:setText((creature.shiny and 'Shiny ' or '') .. creature.name)
    hero.level:setText('Nv. ' .. creature.level)
    hero.portrait.creature:setOutfit(creatureOutfit(creature))
    OutfitCenter.apply(hero.portrait.creature, creature.lookType)
    local health, maxHealth = creature.health or 0, math.max(1, creature.maxHealth or 1)
    hero.hpValue:setText(tostring(health))
    hero.hpMax:setText('/ ' .. maxHealth)
    setFill(hpBar, health / maxHealth, 85)
    hpBar:setTooltip(string.format('Vida: %d / %d', health, maxHealth))
    local mp, maxMp = tonumber(creature.mp) or 0, math.max(1, tonumber(creature.maxMp) or 1)
    setFill(mpBar, mp / maxMp, 85)
    mpBar:setTooltip(string.format('MP: %d / %d', mp, maxMp))
  elseif player then
    hero.name:setText(player:getName())
    hero.level:setText('Nv. ' .. player:getLevel())
    hero.portrait.creature:setOutfit(player:getOutfit())
    OutfitCenter.apply(hero.portrait.creature, 0)
    hero.hpValue:setText(tostring(player:getHealth()))
    hero.hpMax:setText('/ ' .. player:getMaxHealth())
    setFill(hpBar, player:getHealth() / math.max(1, player:getMaxHealth()), 85)
    hpBar:setTooltip('Nenhum Pokémon fora')
    setFill(mpBar, 0, 85)
    mpBar:setTooltip('Chame um Pokémon da equipe')
  end
end

-- equipe: um slot por esfera carregada (até 6), o que está fora com a moldura vermelha; clicar chama ou troca
local function updateTeam()
  if not window then return end
  local team = window:recursiveGetChildById('team')
  if not team then return end
  team:destroyChildren()
  local creatures = party and party.creatures or {}
  local total = 0
  for i = 1, TEAM_MAX do
    local creature = creatures[i]
    local slot = g_ui.createWidget('PokeInvTeamSlot', team)
    if creature then
      total = total + creature.level
      slot.creature:setOutfit(creatureOutfit(creature))
      -- corpo no centro mesmo com lança/cauda de um lado só (gamelib/outfitcenter.lua)
      OutfitCenter.apply(slot.creature, creature.lookType)
      -- desmaiado: apagado sob uma camada escura (o UICreature não tinge a outfit), moldura avermelhada e sem a barra
      slot.creature:setOpacity(creature.fainted and 0.6 or 1)
      slot.faintShade:setVisible(creature.fainted and true or false)
      if creature.fainted and not creature.out then slot:setImageColor('#ff9a9a') end
      slot.bar:setVisible(not creature.fainted)
      if creature.out then slot:setImageSource('/images/game/pokeinventory/slot_active') end
      local ratio = (creature.health or 0) / math.max(1, creature.maxHealth or 1)
      local fill = slot.bar:getChildById('fill')
      fill:setImageSource(ratio < 0.3 and '/images/game/pokeinventory/bar_mini_low' or '/images/game/pokeinventory/bar_mini_hp')
      setFill(slot.bar, creature.fainted and 0 or ratio, MINI_BAR)
      slot.onClick = function()
        if modules.game_pokemon and modules.game_pokemon.send then
          modules.game_pokemon.send('release', {uid = creature.uid})
        end
      end
    else
      slot.creature:hide()
      slot.bar:hide()
      slot:setOpacity(0.45)
    end
  end
  local count = math.min(#creatures, TEAM_MAX)
  local teamCount = window:recursiveGetChildById('teamCount')
  if teamCount then teamCount:setText(string.format('%d/%d', count, TEAM_MAX)) end
  local avg = window:recursiveGetChildById('avg')
  if avg then
    local value = count > 0 and math.floor(total / count + 0.5) or 0
    avg:setText('AVG ' .. value)
    centerChip(avg, false)
    avg:setTooltip(string.format('Nível médio da equipe: %d', value))
  end
end

-- vida do Pokémon que está fora ({"action":"status"} a cada ciclo do servidor, repassado pelo game_pokemon)
function onStatus(data)
  local creature = activeCreature()
  if creature and tostring(creature.uid) == tostring(data.uid) then
    creature.health, creature.maxHealth = tonumber(data.health) or creature.health, tonumber(data.maxHealth) or creature.maxHealth
    creature.fainted = (creature.health or 0) <= 0
    updateHero()
    updateTeam()
  end
end

-- relógio do cartão: a hora do jogo (a mesma do servidor, Game::updateWorldTime: um dia de jogo dura uma hora real e
-- cada minuto do jogo são 2,5 s, contados pelos minutos e segundos do relógio). Fundo de dia entre o nascer (6h) e o
-- pôr do sol (18h) do jogo, como a luz do servidor
local CLOCK_INTERVAL_MS = 1000
local clockEvent = nil

local function gameMinutes()
  local minute, second = tonumber(os.date('%M')), tonumber(os.date('%S'))
  return math.floor((second + minute * 60) / 2.5)
end

local function updateClock()
  if not window then return end
  local hero = window:recursiveGetChildById('hero')
  if not hero then return end
  local total = gameMinutes()
  local hour = math.floor(total / 60)
  hero.clock:setText(string.format('%02d:%02d', hour, total % 60))
  centerChip(hero.clock, true)
  hero:setImageSource(hour >= 6 and hour < 18 and '/images/game/pokeinventory/hero_day' or '/images/game/pokeinventory/hero_night')
end

-- capacidade livre do personagem no tooltip do ícone da mochila
local function updateCapacity()
  if not window then return end
  local cap = window:recursiveGetChildById('mochilaCap')
  local player = g_game.getLocalPlayer()
  if cap and player then
    cap:setTooltip(string.format('Capacidade livre: %d oz', math.floor(player:getFreeCapacity())))
  end
end

-- MP do Pokémon que está fora ({"action":"mp"} do Domador, repassado pelo game_pokemon)
function onMp(data)
  local creature = activeCreature()
  if creature and tostring(creature.uid) == tostring(data.uid) then
    creature.mp, creature.maxMp = data.mp, data.maxMp
    updateHero()
  end
end

-- chamado pelo game_pokemon a cada party (o servidor manda ao entrar, ao chamar/recolher e quando a vida muda)
function onParty(data)
  party = data
  updateHero()
  updateTeam()
end

-- slot da mochila: a mochila que o personagem carrega (slot de costas) e abrir no clique
local function updateBag()
  if not window then return end
  local slot = window:recursiveGetChildById('bagSlot')
  if not slot then return end
  local player = g_game.getLocalPlayer()
  local bag = player and player:getInventoryItem(InventorySlotBack)
  slot.item:setItemId(bag and bag:getId() or 0)
end

local function openBag()
  local player = g_game.getLocalPlayer()
  local bag = player and player:getInventoryItem(InventorySlotBack)
  if bag then
    g_game.open(bag)
  end
end

-- ao entrar no jogo a mochila abre sozinha (se nenhum container estiver aberto): o inventário do treinador, que era o
-- jeito de abrir, está escondido
local bagOpenedOnLogin = false

local function openBagOnLogin()
  if bagOpenedOnLogin then return end
  local player = g_game.getLocalPlayer()
  local bag = player and player:getInventoryItem(InventorySlotBack)
  if not bag then return end
  bagOpenedOnLogin = true
  if next(g_game.getContainers()) == nil then
    g_game.open(bag)
  end
end

local function onInventoryChange(player, slot)
  if slot == InventorySlotBack then
    updateBag()
    openBagOnLogin()
  end
end

local function onGameStart()
  bagOpenedOnLogin = false
  applyExampleOutfits()
  updateBag()
  updateClock()
  updateCapacity()
  removeEvent(clockEvent)
  clockEvent = cycleEvent(updateClock, CLOCK_INTERVAL_MS)
  scheduleEvent(openBagOnLogin, 300)
end

function onMiniWindowOpen()
  if button then button:setOn(true) end
end

function onMiniWindowClose()
  if button then button:setOn(false) end
end

function init()
  window = g_ui.loadUI('pokeinventory', modules.game_interface.getRightPanel())
  window.onOpen = onMiniWindowOpen
  window.onClose = onMiniWindowClose
  window:disableResize()
  button = modules.client_topmenu.addRightGameToggleButton('pokeInventoryButton', tr('Poke Inventário'),
    '/images/game/pokeinventory/ball_icon', toggle)
  window:setup()
  button:setOn(window:isVisible())
  local bagSlot = window:recursiveGetChildById('bagSlot')
  if bagSlot then bagSlot.onClick = openBag end
  local pcButton = window:recursiveGetChildById('pcButton')
  if pcButton then pcButton.onClick = function() if modules.game_pokepc then modules.game_pokepc.open() end end end
  local stopButton = window:recursiveGetChildById('stopButton')
  if stopButton then stopButton.onClick = function() if modules.game_pokemon then modules.game_pokemon.toggleHold() end end end
  local orderButton = window:recursiveGetChildById('orderButton')
  if orderButton then
    orderButton.onClick = function()
      modules.game_interface.startPositionTarget(function(pos)
        if modules.game_pokemon then modules.game_pokemon.send('order', {x = pos.x, y = pos.y, z = pos.z}) end
      end)
    end
  end
  local avgInfo = window:recursiveGetChildById('avgInfo')
  if avgInfo then avgInfo.onClick = function() if modules.game_pokemon then modules.game_pokemon.send('open') end end end
  -- evolui a criatura que está fora com uma pedra da mochila (servidor: Pokemon.evolveActive)
  local evolveButton = window:recursiveGetChildById('evolveButton')
  if evolveButton then evolveButton.onClick = function() if modules.game_pokemon then modules.game_pokemon.send('evolve') end end end
  local recallButton = window:recursiveGetChildById('recallButton')
  if recallButton then recallButton.onClick = function() if modules.game_pokemon then modules.game_pokemon.recall() end end end
  connect(g_game, {onGameStart = onGameStart})
  connect(LocalPlayer, {onInventoryChange = onInventoryChange, onFreeCapacityChange = updateCapacity})
  g_keyboard.bindKeyDown('Alt+B', openBag, modules.game_interface.getRootPanel())
  if g_game.isOnline() then
    onGameStart()
  end
end

function terminate()
  disconnect(g_game, {onGameStart = onGameStart})
  disconnect(LocalPlayer, {onInventoryChange = onInventoryChange, onFreeCapacityChange = updateCapacity})
  removeEvent(clockEvent)
  clockEvent = nil
  g_keyboard.unbindKeyDown('Alt+B', modules.game_interface.getRootPanel())
  if window then
    window:destroy()
    window = nil
  end
  if button then
    button:destroy()
    button = nil
  end
end
