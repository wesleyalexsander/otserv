-- Janela solta do chat: ícones, posição/tamanho salvos (g_settings 'game_chat'), mover (cabeçalho, barra de abas,
-- mensagens) e redimensionar (borda de cima, da direita e o canto entre elas) com encaixe nas bordas do mapa e da
-- tela, recolher e o painel de baixo do game_interface, que fica só com a barra de ações.

local HEADER_HEIGHT = 24
local DEFAULT_WIDTH, DEFAULT_HEIGHT = 520, 230
-- o chat só cresce: o tamanho padrão é o menor possível (um tamanho salvo menor volta ao padrão no clampWindow)
local MIN_WIDTH, MIN_HEIGHT = DEFAULT_WIDTH, DEFAULT_HEIGHT

local PADDING = 8 -- margem interna (a janela tem padding 0: o OTCv8 só acha filhos dentro do padding, e as bordas
                  -- de redimensionar ficam nessa faixa)
local EDGE = 5 -- espessura das bordas de redimensionar (dentro da janela)
local CORNER = 10 -- lado dos cantos
local SNAP = 10 -- distância em que a janela gruda nas bordas do mapa e da tela

local collapsed = false
local expandedHeight = nil
local bottomActionPanel = nil

local function setIcon(id, path)
  local button = consolePanel:getChildById(id)
  button.icon:setImageSource(path)
  return button
end

function updateToggleChat()
  if not consoleToggleChat then return end
  if consoleToggleChat:isChecked() then
    consoleToggleChat.icon:setImageSource('/images/game/chat/icon_chat_off')
    consoleToggleChat.icon:setImageColor('#8a91a3')
    consoleToggleChat:setTooltip('Chat desligado: WASD anda. Clique (ou Enter) para escrever')
  else
    consoleToggleChat.icon:setImageSource('/images/game/chat/icon_chat_on')
    consoleToggleChat.icon:setImageColor('#4aa3ff')
    consoleToggleChat:setTooltip('Desligar o chat para andar com WASD')
  end
  -- com o chat desligado (WASD anda) o campo some e fica só a dica; recolhido, nada aparece
  local typing = consoleTextEdit and consoleTextEdit:isVisible()
  consolePanel:getChildById('emojiButton'):setVisible(typing and not collapsed)
  consolePanel:getChildById('chatHint'):setVisible(not typing and not collapsed)
end

-- mantém a janela inteira dentro da área do jogo
local function clampWindow()
  if not consolePanel then return end
  local parent = consolePanel:getParent()
  if not parent then return end
  local area = parent:getRect()
  if area.width <= 0 or area.height <= 0 then return end
  local width = math.max(MIN_WIDTH, math.min(consolePanel:getWidth(), area.width))
  local height = consolePanel:getHeight()
  if not collapsed then
    height = math.max(MIN_HEIGHT, math.min(height, area.height))
  end
  consolePanel:resize(width, height)
  local pos = consolePanel:getPosition()
  pos.x = math.max(area.x, math.min(pos.x, area.x + area.width - width))
  pos.y = math.max(area.y, math.min(pos.y, area.y + area.height - height))
  consolePanel:setPosition(pos)
end

-- posição padrão: canto de baixo à esquerda do mapa
local function defaultPlace()
  local map = modules.game_interface.getMapPanel()
  if not map then return end
  local rect = map:getRect()
  consolePanel:resize(DEFAULT_WIDTH, DEFAULT_HEIGHT)
  consolePanel:setPosition({x = rect.x + 8, y = rect.y + rect.height - DEFAULT_HEIGHT - 8})
  clampWindow()
end

-- bordas em que a janela gruda: as da área do jogo e as do mapa
local function snapLines()
  local xs, ys = {}, {}
  local function add(rect)
    if rect and rect.width > 0 and rect.height > 0 then
      table.insert(xs, rect.x)
      table.insert(xs, rect.x + rect.width)
      table.insert(ys, rect.y)
      table.insert(ys, rect.y + rect.height)
    end
  end
  add(consolePanel:getParent():getRect())
  local map = modules.game_interface.getMapPanel()
  add(map and map:getRect())
  return xs, ys
end

local function snap(value, lines)
  for _, line in ipairs(lines) do
    if math.abs(value - line) <= SNAP then
      return line, true
    end
  end
  return value, false
end

local function clampValue(value, low, high)
  return math.max(low, math.min(value, high))
end

-- mover: a janela segue o mouse e gruda pelas bordas (esquerda/direita, cima/baixo) nas linhas do snapLines
-- cadeado do cabeçalho: travado, a janela não move nem muda de tamanho; fica salvo em g_settings 'game_chat'.locked
chatLocked = false

local function onMoveStart(self, mousePos)
  if chatLocked then return false end
  consolePanel:breakAnchors()
  consolePanel.moveReference = {x = mousePos.x - consolePanel:getX(), y = mousePos.y - consolePanel:getY()}
  consolePanel.snapX, consolePanel.snapY = snapLines()
  return true
end

local function onMove(self, mousePos)
  local ref = consolePanel.moveReference
  if not ref then return true end
  local area = consolePanel:getParent():getRect()
  local width, height = consolePanel:getWidth(), consolePanel:getHeight()
  local x, y = mousePos.x - ref.x, mousePos.y - ref.y
  local snapped
  x, snapped = snap(x, consolePanel.snapX)
  if not snapped then x = snap(x + width, consolePanel.snapX) - width end
  y, snapped = snap(y, consolePanel.snapY)
  if not snapped then y = snap(y + height, consolePanel.snapY) - height end
  x = clampValue(x, area.x, area.x + area.width - width)
  y = clampValue(y, area.y, area.y + area.height - height)
  consolePanel:setPosition({x = x, y = y})
  return true
end

local function onMoveEnd()
  consolePanel.moveReference = nil
  clampWindow()
  saveWindow()
  return true
end

-- redimensionar: cada zona move as bordas dela (de cima e/ou da direita); a de baixo e a da esquerda ficam paradas
local ZONES = {
  -- o chat fica no canto de baixo à esquerda: só cresce para cima e para a direita
  {id = 'resizeTop', cursor = 'vertical', top = true},
  {id = 'resizeRight', cursor = 'horizontal', right = true},
  {id = 'resizeTopRight', top = true, right = true}, -- canto: sem cursor próprio
}

local function onResizeStart(zone, mousePos)
  if chatLocked then return false end
  zone.startMouse = mousePos
  zone.startRect = consolePanel:getRect()
  zone.snapX, zone.snapY = snapLines()
  consolePanel:breakAnchors()
  return true
end

local function onResize(zone, mousePos)
  local spec, start = zone.spec, zone.startRect
  if not start then return true end
  local area = consolePanel:getParent():getRect()
  local dx, dy = mousePos.x - zone.startMouse.x, mousePos.y - zone.startMouse.y
  local left, top = start.x, start.y
  local right, bottom = start.x + start.width, start.y + start.height
  if spec.left then
    left = clampValue(snap(left + dx, zone.snapX), area.x, right - MIN_WIDTH)
  elseif spec.right then
    right = clampValue(snap(right + dx, zone.snapX), left + MIN_WIDTH, area.x + area.width)
  end
  -- recolhido só muda a largura
  if not collapsed then
    if spec.top then
      top = clampValue(snap(top + dy, zone.snapY), area.y, bottom - MIN_HEIGHT)
    elseif spec.bottom then
      bottom = clampValue(snap(bottom + dy, zone.snapY), top + MIN_HEIGHT, area.y + area.height)
    end
  end
  consolePanel:resize(right - left, bottom - top)
  consolePanel:setPosition({x = left, y = top})
  return true
end

local function onResizeEnd(zone)
  zone.startRect = nil
  saveWindow()
  return true
end

local function createResizeZones()
  local pad = consolePanel:getPaddingTop() -- 0: as zonas ficam encostadas na borda da janela
  for _, spec in ipairs(ZONES) do
    local horizontal = spec.left or spec.right
    local vertical = spec.top or spec.bottom
    -- canto não acende (só o cursor muda); as bordas acendem uma faixa azul
    local zone = g_ui.createWidget((horizontal and vertical) and 'ChatResizeCorner' or 'ChatResizeZone', consolePanel)
    zone:setId(spec.id)
    zone.spec = spec
    if spec.cursor then
      zone:setCursor(spec.cursor)
    end
    -- as âncoras 'parent' usam a área de dentro (padding): margem negativa leva até a borda da janela
    if spec.left then
      zone:addAnchor(AnchorLeft, 'parent', AnchorLeft)
      zone:setMarginLeft(-pad)
    elseif spec.right then
      zone:addAnchor(AnchorRight, 'parent', AnchorRight)
      zone:setMarginRight(-pad)
    else
      zone:addAnchor(AnchorLeft, 'parent', AnchorLeft)
      zone:addAnchor(AnchorRight, 'parent', AnchorRight)
      zone:setMarginLeft(CORNER - pad)
      zone:setMarginRight(CORNER - pad)
    end
    if spec.top then
      zone:addAnchor(AnchorTop, 'parent', AnchorTop)
      zone:setMarginTop(-pad)
    elseif spec.bottom then
      zone:addAnchor(AnchorBottom, 'parent', AnchorBottom)
      zone:setMarginBottom(-pad)
    else
      zone:addAnchor(AnchorTop, 'parent', AnchorTop)
      zone:addAnchor(AnchorBottom, 'parent', AnchorBottom)
      zone:setMarginTop(CORNER - pad)
      zone:setMarginBottom(CORNER - pad)
    end
    if horizontal and vertical then
      zone:setSize({width = CORNER, height = CORNER})
    elseif horizontal then
      zone:setWidth(EDGE)
    else
      zone:setHeight(EDGE)
    end
    zone.onDragEnter = onResizeStart
    zone.onDragMove = onResize
    zone.onDragLeave = onResizeEnd
  end
end

local function onParentGeometryChange()
  addEvent(clampWindow)
end

function setupWindow()
  setIcon('prevChannelButton', '/images/game/chat/icon_left')
  setIcon('nextChannelButton', '/images/game/chat/icon_right')
  setIcon('channelsButton', '/images/game/chat/icon_channels'):setTooltip('Abrir canal (Ctrl+O)')
  setIcon('ignoreButton', '/images/game/chat/icon_ignore'):setTooltip('Ignorar jogadores')
  setIcon('clearChannelButton', '/images/game/chat/icon_clear'):setTooltip('Limpar as mensagens desta aba')
  setIcon('closeChannelButton', '/images/game/chat/icon_close'):setTooltip('Fechar esta aba (Ctrl+E)')
  setIcon('collapseButton', '/images/game/chat/icon_collapse'):setTooltip('Recolher o chat')
  setIcon('resetButton', '/images/game/chat/icon_reset'):setTooltip('Voltar o chat para a posição e o tamanho padrão')
  updateLockButton()
  local emojiButton = setIcon('emojiButton', '/images/game/chat/icon_emoji')
  emojiButton:setTooltip('Emojis')
  emojiButton.icon:setSize({width = 16, height = 16})
  sayModeChange(2)
  updateToggleChat()

  -- texto e cursor no meio do campo: o UITextEdit desenha em top + padding-top (ignora text-align)
  local edit = consoleTextEdit
  local text = edit:getText()
  edit:setText('A')
  edit:setPaddingTop(math.floor((edit:getHeight() - edit:getTextSize().height) / 2))
  edit:setText(text)

  -- mover: pelo cabeçalho e pelo espaço vazio da barra de abas; a área das mensagens não move (arrastar ali seleciona
  -- texto, chat.lua). Redimensionar: pelas bordas e cantos
  consolePanel:getChildById('consoleContentPanel').onDragEnter = function() return true end
  consolePanel.onDragEnter = onMoveStart
  consolePanel.onDragMove = onMove
  consolePanel.onDragLeave = onMoveEnd
  consoleTabBar.onDragEnter = onMoveStart
  consoleTabBar.onDragMove = onMove
  consoleTabBar.onDragLeave = onMoveEnd
  createResizeZones()

  -- Esc com o chat ligado desliga (o WASD volta a andar); Enter liga de novo
  consolePanel.onEscape = function()
    if not g_game.isOnline() or not consoleTextEdit:isVisible() then
      return
    end
    if consoleToggleChat:isChecked() then
      disableChat(true) -- estava ligado só por um momento (modo WASD)
    else
      consoleToggleChat:setChecked(true)
    end
  end

  connect(consolePanel:getParent(), {onGeometryChange = onParentGeometryChange})
end

function isChatLocked()
  return chatLocked
end

function updateLockButton()
  local button = consolePanel and consolePanel:getChildById('lockButton')
  if not button then return end
  button.icon:setImageSource(chatLocked and '/images/game/actionbar/icon_lock' or '/images/game/actionbar/icon_unlock')
  button.icon:setImageColor(chatLocked and '#4aa3ff' or '#b5bdcf')
  button:setTooltip(chatLocked and 'Chat travado: não move nem muda de tamanho (clique para destravar)'
    or 'Travar o chat na posição e no tamanho')
  -- travado, as bordas de redimensionar nem mudam o cursor
  for _, spec in ipairs(ZONES) do
    local zone = consolePanel:getChildById(spec.id)
    -- (recolhido, a borda de cima continua escondida como no toggleCollapse)
    if zone then zone:setVisible(not chatLocked and not (collapsed and spec.id == 'resizeTop')) end
  end
end

function toggleLock()
  chatLocked = not chatLocked
  updateLockButton()
  saveWindow()
end

function teardownWindow()
  if consolePanel and consolePanel:getParent() then
    disconnect(consolePanel:getParent(), {onGeometryChange = onParentGeometryChange})
  end
end

function isChatCollapsed()
  return collapsed
end

function toggleCollapse()
  local content = {'consoleContentPanel', 'sayModeButton', 'resizeTop'}
  collapsed = not collapsed
  for _, id in ipairs(content) do
    consolePanel:getChildById(id):setVisible(not collapsed)
  end
  -- travado, a borda de cima não volta ao abrir
  if chatLocked then consolePanel:getChildById('resizeTop'):hide() end
  -- recolhido o chat fica desligado: o campo some, o WASD anda e o botão de ligar não funciona; ao abrir, o campo
  -- volta se estava ligado (no modo WASD ele continua escondido)
  consoleToggleChat:setEnabled(not collapsed)
  if collapsed then
    consolePanel.wasTyping = consoleTextEdit:isExplicitlyVisible()
    if consolePanel.wasTyping then
      consoleTextEdit:setVisible(false)
      if modules.game_walking then modules.game_walking.enableWSAD() end
    end
  elseif consolePanel.wasTyping then
    consoleTextEdit:setVisible(true)
    consoleTextEdit:focus()
    if modules.game_walking then modules.game_walking.disableWSAD() end
  end
  local button = consolePanel:getChildById('collapseButton')
  local pos = consolePanel:getPosition()
  if collapsed then
    expandedHeight = consolePanel:getHeight()
    closeEmojiPicker()
    local height = HEADER_HEIGHT + 2 * PADDING
    -- recolhe para baixo: a barra de abas fica onde estava o rodapé
    consolePanel:resize(consolePanel:getWidth(), height)
    consolePanel:setPosition({x = pos.x, y = pos.y + expandedHeight - height})
    button.icon:setImageSource('/images/game/chat/icon_expand')
    button:setTooltip('Abrir o chat')
  else
    local height = expandedHeight or DEFAULT_HEIGHT
    local current = consolePanel:getHeight()
    consolePanel:resize(consolePanel:getWidth(), height)
    consolePanel:setPosition({x = pos.x, y = pos.y + current - height})
    button.icon:setImageSource('/images/game/chat/icon_collapse')
    button:setTooltip('Recolher o chat')
  end
  updateToggleChat()
  clampWindow()
  saveWindow()
end

-- botão do cabeçalho: tamanho e posição padrão (canto de baixo à esquerda do mapa), aberto
function resetWindow()
  if collapsed then
    toggleCollapse()
  end
  expandedHeight = nil
  defaultPlace()
  saveWindow()
end

function saveWindow()
  if not consolePanel or not consolePanel:getParent() then return end
  local parent = consolePanel:getParent():getRect()
  local pos = consolePanel:getPosition()
  g_settings.setNode('game_chat', {
    x = pos.x - parent.x,
    y = pos.y - parent.y,
    width = consolePanel:getWidth(),
    height = collapsed and (expandedHeight or DEFAULT_HEIGHT) or consolePanel:getHeight(),
    collapsed = collapsed,
    locked = chatLocked,
  })
end

-- a área do jogo só tem tamanho com o jogo aberto: a posição é aplicada quando ele começa
local function applyWindowSettings()
  if not consolePanel or not consolePanel:getParent() then return end
  local parent = consolePanel:getParent():getRect()
  if parent.width <= 0 or parent.height <= 0 then return end
  local settings = g_settings.getNode('game_chat')
  if not settings or not settings.x then
    defaultPlace()
    saveWindow()
    return
  end
  consolePanel:resize(tonumber(settings.width) or DEFAULT_WIDTH, tonumber(settings.height) or DEFAULT_HEIGHT)
  consolePanel:setPosition({x = parent.x + (tonumber(settings.x) or 0), y = parent.y + (tonumber(settings.y) or 0)})
  clampWindow()
  chatLocked = settings.locked == true or settings.locked == 'true'
  updateLockButton()
  local wantCollapsed = settings.collapsed == true or settings.collapsed == 'true'
  if wantCollapsed ~= collapsed then
    toggleCollapse()
  end
end

local function applyLater()
  scheduleEvent(applyWindowSettings, 300)
end

function loadWindow()
  connect(g_game, {onGameStart = applyLater})
  if g_game.isOnline() then
    applyLater()
  end
end

function unloadWindow()
  disconnect(g_game, {onGameStart = applyLater})
end

-- o console saiu de baixo do mapa: o painel de baixo fica só com a barra de ações e o mapa ganha o resto
local function fit()
  local splitter = modules.game_interface and modules.game_interface.bottomSplitter
  if splitter and bottomActionPanel then
    splitter:setMarginBottom(bottomActionPanel:getHeight() + 3)
  end
end

local function fitLater()
  scheduleEvent(fit, 100)
end

function fitBottomPanel()
  local gameInterface = modules.game_interface
  local splitter = gameInterface.bottomSplitter
  bottomActionPanel = gameInterface.getRootPanel():getChildById('gameBottomActionPanel')
  if not splitter or not bottomActionPanel then return end
  splitter:setVisible(false)
  fit()
  addEvent(fit)
  connect(bottomActionPanel, {onGeometryChange = fitLater})
  connect(g_game, {onGameStart = fitLater})
end

function restoreBottomPanel()
  disconnect(g_game, {onGameStart = fitLater})
  if bottomActionPanel then
    disconnect(bottomActionPanel, {onGeometryChange = fitLater})
    bottomActionPanel = nil
  end
  local splitter = modules.game_interface and modules.game_interface.bottomSplitter
  if splitter then
    splitter:setVisible(true)
    splitter:setMarginBottom(150)
  end
end
