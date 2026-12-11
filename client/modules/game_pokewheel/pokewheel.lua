-- Pokémon Wheel: só interface. O sorteio, os tickets e a entrega dos prêmios são decididos pelo servidor
-- (server/data/scripts/creaturescripts/pokewheel.lua), que responde pelo mesmo opcode. O servidor já entregou o prêmio
-- quando a resposta do giro chega; o client só anima o ponteiro até ele e mostra o resultado no fim.
local OPCODE = 229
local IMAGES = '/images/game/pokewheel/'
local WAIT_TIMEOUT = 5000
local SLOT_RADIUS = 110 -- distância do centro até o círculo de cada prêmio (SLOT_RADIUS no generate_pokewheel.py)
local WHEEL_CENTER = 170 -- centro da roleta (CENTER no generate_pokewheel.py; a roleta tem 341px)
local SPIN_TIME = 4600 -- ms do giro
local SPIN_TURNS = 5 -- voltas inteiras antes de parar
local TIER_STYLE = {
  hard = {wedge = 'wedge_gold', color = '#ffcb05'},
  mythic = {wedge = 'wedge_mythic', color = '#d97bff'},
}

pokeWheelWindow = nil
local topButton = nil
local info = nil
local waiting = false
local waitEvent = nil
local spinEvent = nil
local angle = 0 -- ângulo atual da roleta (horário); a seta fica parada apontando para cima
local highlight = nil
local current = 1 -- roleta escolhida no seletor (índice em info.wheels)

local function currentWheel()
  return info and info.wheels and info.wheels[current]
end

-- prêmios da roleta escolhida
local function prizes()
  local wheel = currentWheel()
  return wheel and wheel.prizes or {}
end

-- ---------- utilidades ----------

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

local function formatNumber(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

local function setWaiting(value)
  waiting = value
  removeEvent(waitEvent)
  if value then
    waitEvent = scheduleEvent(function()
      waiting = false
      modules.game_pokewheel.refreshButtons()
    end, WAIT_TIMEOUT)
  end
end

local function spinning()
  return spinEvent ~= nil
end

local function prizeText(prize)
  return prize.text or prize.name
end

-- criatura centralizada pelo desenho real (o sprite tem deslocamento e sobra), igual ao Egg Banner
local SOUTH = 2
local function centerCreature(widget, look)
  local thing = g_things.getThingType(look, ThingCategoryCreature)
  if not thing then
    return
  end
  if widget:getWidth() <= 0 then
    addEvent(function() if not widget:isDestroyed() then centerCreature(widget, look) end end)
    return
  end
  local exact = thing:getExactSize(0, SOUTH, 0, 0, 0)
  local scale = math.min(widget:getWidth(), widget:getHeight()) / 64
  local cx = 32 - thing:getDisplacementX() - exact / 2
  local cy = 32 - thing:getDisplacementY() - exact / 2
  widget:setPaddingLeft(math.floor(-cx * scale + 0.5))
  widget:setPaddingTop(math.floor(-cy * scale + 0.5))
end

local function setPrizeIcon(widget, prize)
  widget.item:setVisible(prize.kind == 'item')
  widget.coin:setVisible(prize.kind == 'coins')
  widget.creature:setVisible(prize.kind == 'creature')
  if prize.kind == 'item' then
    widget.item:setItemId(prize.clientId)
  elseif prize.kind == 'creature' and (prize.look or 0) > 0 then
    widget.creature:setOutfit({type = prize.look, head = prize.head or 0, body = prize.body or 0, legs = prize.legs or 0,
      feet = prize.feet or 0})
    centerCreature(widget.creature, prize.look)
  end
end

-- quantidade escolhida no slider do modal de comprar (de 1 até o que o gold da mochila paga, no máximo maxBuy)
local quantity = 1

local function amount()
  return quantity
end

local function maxQuantity()
  if not info then
    return 1
  end
  return math.max(1, math.min(info.maxBuy, math.floor(info.gold / info.ticketKk)))
end

-- ---------- tela ----------

function refreshButtons()
  if not pokeWheelWindow or not info then
    return
  end
  local w = pokeWheelWindow
  local busy = waiting or spinning()
  local n = amount()
  local m = w.overlay.buy
  w.spinButton:setEnabled(not busy and info.tickets > 0)
  w.shopButton:setEnabled(not spinning())
  m.confirm:setEnabled(not busy and info.gold >= n * info.ticketKk)
  m.confirm:setText(n == 1 and 'Comprar 1 ticket' or string.format('Comprar %d tickets', n))
  -- as setas do seletor de roleta travam durante o giro
  refreshSelector()
end

-- quantidade, custo e posição do slider (o preenchimento e o botão redondo seguem a proporção no trilho)
local function refreshSlider()
  if not pokeWheelWindow or not info then
    return
  end
  local m = pokeWheelWindow.overlay.buy
  local max = maxQuantity()
  quantity = math.max(1, math.min(max, quantity))
  m.quantity:setText(quantity == 1 and '1 ticket' or string.format('%d tickets', quantity))
  m.costRow.cost:setText(formatNumber(quantity * info.ticketKk) .. 'kk')
  m.costRow:setWidth(16 + 6 + m.costRow.cost:getTextSize().width)
  m.minLabel:setText('1')
  m.maxLabel:setText(tostring(max))
  local slider = m.slider
  local width = slider.track:getWidth()
  local ratio = max > 1 and (quantity - 1) / (max - 1) or 0
  slider.fill:setWidth(math.floor(width * ratio + 0.5))
  slider.knob:setMarginLeft(math.floor(width * ratio + 0.5) - 10)
  m.minus:setEnabled(quantity > 1)
  m.plus:setEnabled(quantity < max)
  refreshButtons()
end

local function setQuantity(value)
  quantity = value
  refreshSlider()
end

local function refreshBalance()
  local w = pokeWheelWindow
  w.ticketChip.count:setText(formatNumber(info.tickets))
  w.ticketChip:setWidth(10 + 16 + 6 + w.ticketChip.count:getTextSize().width + 12)
  w.overlay.buy.gold:setText(string.format('Você tem %skk na mochila', formatNumber(info.gold)))
  w.overlay.buy.subtitle:setText(string.format('Cada ticket custa %skk e vale 1 giro', formatNumber(info.ticketKk)))
  w.spinButton:setText(info.tickets > 0 and 'Girar' or 'Sem tickets')
  refreshSlider()
end

-- a roleta gira: a imagem e as fatias coloridas por setRotation; os prêmios não (o widget girado continua com o
-- clique e o tooltip no lugar antigo), cada um é reposicionado no círculo dele e fica sempre em pé
local function placePrizes()
  local cells = pokeWheelWindow.wheel.prizes:getChildren()
  for i, cell in ipairs(cells) do
    local rad = math.rad((i - 1) * 360 / #cells + angle)
    cell:setMarginLeft(math.floor(WHEEL_CENTER + SLOT_RADIUS * math.sin(rad) - 16 + 0.5))
    cell:setMarginTop(math.floor(WHEEL_CENTER - SLOT_RADIUS * math.cos(rad) - 16 + 0.5))
  end
end

-- cada fatia colorida gira sozinha (a posição dela na roleta + o ângulo da roleta): girar o container das fatias
-- por cima da rotação de cada uma não soma direito no client e elas saíam do lugar
local function setWheelAngle(value)
  angle = value
  local wheel = pokeWheelWindow.wheel
  wheel.disc:setRotation(angle)
  for _, wedge in ipairs(wheel.wedges:getChildren()) do
    wedge:setRotation((wedge.baseAngle or 0) + angle)
  end
  placePrizes()
end

-- os prêmios ficam nos círculos da roleta (o 1º em cima, horário), sem quantidade: o tooltip mostra o prêmio.
-- As fatias dos prêmios muito difíceis/quase impossíveis ganham cor
local function buildWheel()
  local wheel = pokeWheelWindow.wheel
  wheel.prizes:destroyChildren()
  wheel.wedges:destroyChildren()
  highlight = nil
  for i, prize in ipairs(prizes()) do
    local deg = (i - 1) * 360 / #prizes()
    local cell = g_ui.createWidget('PwPrize', wheel.prizes)
    setPrizeIcon(cell, prize)
    local style = TIER_STYLE[prize.tier]
    cell:setTooltip(prizeText(prize))
    if style then
      local wedge = g_ui.createWidget('PwWedge', wheel.wedges)
      wedge:setImageSource(IMAGES .. style.wedge)
      wedge.baseAngle = deg
    end
  end
  setWheelAngle(angle)
end

local function refreshInfoModal()
  local list = pokeWheelWindow.overlay.info.list
  list:destroyChildren()
  for _, prize in ipairs(prizes()) do
    local row = g_ui.createWidget('PwRateRow', list)
    setPrizeIcon(row.box, prize)
    row.name:setText(prizeText(prize))
    local style = TIER_STYLE[prize.tier]
    -- os raros só mudam a cor do nome (sem texto de raridade)
    row.name:setColor(style and style.color or '#d5d9e3')
    -- chance com até 2 casas, sem zeros sobrando (24%, 1,45%, 0,05%)
    local chance = string.format('%.2f', prize.chance):gsub('0+$', ''):gsub('%.$', ''):gsub('%.', ',')
    row.chance:setText(chance .. '%')
  end
end

local function setResult(text, color)
  local result = pokeWheelWindow.result
  result:setText(text or '')
  result:setColor(color or '#d5d9e3')
end

-- ---------- giro ----------

local function easeOut(t)
  return 1 - (1 - t) ^ 3
end

local function stopSpin()
  removeEvent(spinEvent)
  spinEvent = nil
end

-- gira a roleta (horário) do ângulo atual até a fatia `slot` parar centralizada embaixo da seta, com SPIN_TURNS
-- voltas (sem desvio dentro da fatia: parando fora do centro as fatias ficavam tortas)
local function animateTo(slot, done)
  stopSpin()
  if highlight then
    highlight:destroy()
    highlight = nil
  end
  local step = 360 / #prizes()
  local from = angle % 360
  local target = -(slot - 1) * step
  local delta = (target - from) % 360 + 360 * SPIN_TURNS
  local start = g_clock.millis()
  spinEvent = cycleEvent(function()
    if not pokeWheelWindow then
      stopSpin()
      return
    end
    local t = math.min(1, (g_clock.millis() - start) / SPIN_TIME)
    setWheelAngle(from + delta * easeOut(t))
    if t >= 1 then
      setWheelAngle(target % 360)
      stopSpin()
      done()
    end
  end, 16)
end

local function onSpinResult(data)
  animateTo(data.slot, function()
    if not pokeWheelWindow then
      return
    end
    local step = 360 / #prizes()
    highlight = g_ui.createWidget('PwWedge', pokeWheelWindow.wheel.wedges)
    highlight:setImageSource(IMAGES .. 'wedge_light')
    highlight.baseAngle = (data.slot - 1) * step
    highlight:setRotation(highlight.baseAngle + angle)
    -- o prêmio vai no toast do canto (modules/game_toast), como os outros avisos; a linha embaixo da roleta fica livre
    local style = TIER_STYLE[data.tier]
    setResult('')
    if modules.game_toast and modules.game_toast.show then
      modules.game_toast.show({title = 'Pokémon Wheel',
        text = 'Você ganhou ' .. data.prize .. '.', icon = 'success', color = style and style.color or nil})
    else
      setResult('Você ganhou ' .. data.prize, style and style.color or '#4ec9a0')
    end
    info.tickets, info.gold = data.tickets, data.gold
    refreshBalance()
  end)
  refreshButtons()
end

-- seletor de roleta: nome do melhor prêmio e as setas (sem trocar no meio do giro)
function refreshSelector()
  if not pokeWheelWindow or not info then
    return
  end
  local selector = pokeWheelWindow.selector
  local wheel = currentWheel()
  -- o seletor mostra o melhor prêmio da roleta (o quase impossível; sem ele, o muito difícil; sem os dois, o 1º)
  local best = nil
  for _, tier in ipairs({'mythic', 'hard'}) do
    for _, prize in ipairs(wheel and wheel.prizes or {}) do
      if not best and prize.tier == tier then
        best = prize
      end
    end
  end
  best = best or (wheel and wheel.prizes[1])
  selector.name:setText(best and best.name or '')
  selector.name:setColor(best and best.tier == 'mythic' and '#d97bff' or '#ffcb05')
  local many = #info.wheels > 1
  selector.prev:setVisible(many)
  selector.next:setVisible(many)
  selector.prev:setEnabled(not spinning())
  selector.next:setEnabled(not spinning())
end

-- troca de roleta (dá a volta nas pontas); a nova começa parada com o 1º prêmio em cima
function switchWheel(delta)
  if not info or spinning() or #info.wheels < 2 then
    return
  end
  current = (current - 1 + delta) % #info.wheels + 1
  angle = 0
  buildWheel()
  refreshInfoModal()
  refreshSelector()
  setResult('')
end

function spin()
  if not info or waiting or spinning() or info.tickets < 1 then
    return
  end
  if sendAction('spin', {wheel = currentWheel().id}) then
    setWaiting(true)
    setResult('Girando...', '#8a91a3')
    refreshButtons()
  end
end

function buy()
  if info and not waiting and not spinning() and sendAction('buy', {amount = amount()}) then
    setWaiting(true)
    refreshButtons()
  end
end

function step(delta)
  setQuantity(quantity + delta)
end

local function showModal(name)
  local overlay = pokeWheelWindow.overlay
  overlay.buy:setVisible(name == 'buy')
  overlay.info:setVisible(name == 'info')
  overlay:show()
  overlay:raise()
end

function openInfo()
  showModal('info')
end

function openBuy()
  if spinning() then
    return
  end
  pokeWheelWindow.overlay.buy.status:setText('')
  showModal('buy')
  -- o trilho só tem largura depois do layout do modal
  addEvent(refreshSlider)
end

function closeModal()
  if pokeWheelWindow then
    pokeWheelWindow.overlay:hide()
  end
end

-- aviso do modal de comprar (compra feita ou erro)
local function setBuyStatus(text, color)
  local status = pokeWheelWindow.overlay.buy.status
  status:setText(text or '')
  status:setColor(color or '#8a91a3')
end

-- ---------- respostas do servidor ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not pokeWheelWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    setWaiting(false)
    local first = info == nil
    info = data
    if first then
      current = math.max(1, math.min(#info.wheels, current))
      buildWheel()
      refreshSelector()
    end
    refreshInfoModal()
    refreshBalance()
    if data.message then
      setBuyStatus(data.message, '#4ec9a0')
    end
  elseif data.action == 'spin' then
    setWaiting(false)
    setResult('Girando...', '#8a91a3')
    onSpinResult(data)
  elseif data.action == 'error' then
    setWaiting(false)
    if pokeWheelWindow.overlay.buy:isVisible() then
      setBuyStatus(data.message, '#ff6b6b')
    else
      setResult(data.message, '#ff6b6b')
    end
    refreshButtons()
  end
end

-- ---------- ciclo de vida ----------

local function setupBuyCard()
  local card = pokeWheelWindow.overlay.buy
  card.title:setText('Comprar tickets')
  card.close:setTooltip('Fechar')
  card.minus.glyph:setImageSource(IMAGES .. 'icon_minus')
  card.plus.glyph:setImageSource(IMAGES .. 'icon_plus')
  card.minus:setTooltip('Menos 1')
  card.plus:setTooltip('Mais 1')
  card.goldIcon:setTooltip('kks na mochila')

  -- slider: clicar no trilho pula para o valor, arrastar ajusta, a rodinha do mouse soma/tira 1
  local slider = card.slider
  local dragging = false
  local function setFromX(x)
    local track = slider.track
    local width = math.max(1, track:getWidth())
    local ratio = math.max(0, math.min(1, (x - track:getX()) / width))
    setQuantity(1 + math.floor(ratio * (maxQuantity() - 1) + 0.5))
  end
  slider.onMousePress = function(widget, mousePos, button)
    if button ~= MouseLeftButton then
      return false
    end
    dragging = true
    setFromX(mousePos.x)
    return true
  end
  slider.onMouseMove = function(widget, mousePos)
    if dragging then
      setFromX(mousePos.x)
    end
    return dragging
  end
  slider.onMouseRelease = function()
    dragging = false
    return true
  end
  slider.onMouseWheel = function(widget, mousePos, direction)
    step(direction == MouseWheelUp and 1 or -1)
    return true
  end
  slider.onGeometryChange = function()
    refreshSlider()
  end
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  pokeWheelWindow = g_ui.displayUI('pokewheel')
  pokeWheelWindow.onEscape = function()
    if pokeWheelWindow.overlay:isVisible() then
      closeModal()
    else
      hide()
    end
  end
  pokeWheelWindow:hide()

  local w = pokeWheelWindow
  w.title:setText('Pokémon Wheel')
  w.subtitle:setText('Gire e ganhe um dos 8 prêmios')
  w.closeButton:setTooltip('Fechar')
  w.infoButton:setTooltip('Prêmios e chances')
  w.ticketChip:setTooltip('Seus tickets')
  w.shopButton:setText('Comprar tickets')
  w.overlay.info.title:setText('Prêmios e chances')
  w.overlay.info.subtitle:setText('Cada giro gasta 1 ticket')
  w.overlay.info.close:setTooltip('Fechar')
  setupBuyCard()

  topButton = modules.client_topmenu.addRightGameToggleButton('pokeWheelButton', 'Pokémon Wheel',
    '/images/topbuttons/pokewheel', toggle, false, 19)
  topButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  removeEvent(waitEvent)
  stopSpin()
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if pokeWheelWindow then
    pokeWheelWindow:destroy()
    pokeWheelWindow = nil
  end
end

function onGameStart()
  info = nil
  waiting = false
end

function toggle()
  if pokeWheelWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  pokeWheelWindow:show()
  pokeWheelWindow:raise()
  pokeWheelWindow:focus()
  topButton:setOn(true)
  setResult('')
  if not sendAction('open') then
    setResult('Servidor sem suporte à Pokémon Wheel (extended opcode).', '#ff6b6b')
  end
end

function hide()
  if not pokeWheelWindow then
    return
  end
  -- fechar no meio do giro: o prêmio já foi entregue, só pula a animação
  if spinning() then
    stopSpin()
    setWheelAngle(angle % 360)
  end
  closeModal()
  pokeWheelWindow:hide()
  if topButton then
    topButton:setOn(false)
  end
end
