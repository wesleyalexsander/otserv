-- Avisos num canto do mapa (fora dos painéis laterais), no lugar das mensagens no meio da tela (que atrapalham o jogo).
-- Cada aviso tem ícone, título e texto; entra com fade, mostra uma barrinha encolhendo e some sozinho.
-- Uso no client:  modules.game_toast.show({title = 'Battle Pass', text = '...', icon = 'battlepass', color = '#f2c94c'})
-- O servidor manda pelo opcode TOAST_OPCODE (server/data/scripts/lib/toast.lua: player:sendToast(...)).
-- icon: um nome de /images/game/toast/icon_<nome> ou um caminho completo de imagem.
--   genéricos: info, success, warning, error (cada um com a sua cor padrão em ICON_COLORS)
-- color: só pinta a linha no Server Log; o título do aviso fica sempre branco.
-- O jogador escolhe em Opções > Console > Avisos no canto: ligar/desligar, quantos ao mesmo tempo, tempo na tela,
-- posição e se o aviso também vai para o Server Log (client_options, chaves toast*).

local TOAST_OPCODE = 220
local FADE_IN_MS = 180
local FADE_OUT_MS = 300
local TICK_MS = 40
local GAP = 8
local DEFAULT_COLOR = '#288cff'
local MAX_PREVIEW = 8
-- cor da linha no Server Log dos ícones genéricos quando o aviso não traz cor
local ICON_COLORS = {
  info = '#288cff',
  success = '#16cc68',
  warning = '#ffba00',
  error = '#ff3840',
}

-- posições da opção toastPosition: âncora vertical e horizontal do container
local POSITIONS = {
  {vertical = 'top', side = 'right'},
  {vertical = 'bottom', side = 'right'},
  {vertical = 'top', side = 'left'},
}

local container = nil
local toasts = {}
local tickEvent = nil

local function iconPath(icon)
  if not icon or icon == '' then icon = 'info' end
  if icon:find('/', 1, true) then return icon end
  return '/images/game/toast/icon_' .. icon
end

local function option(key, default)
  local value = modules.client_options and modules.client_options.getOption(key)
  if value == nil then return default end
  return value
end

local function position()
  return POSITIONS[tonumber(option('toastPosition', 1))] or POSITIONS[1]
end

-- encosta o container no canto escolhido, sem ficar atrás dos painéis laterais nem do menu do alto
local function place()
  local pos = position()
  container:breakAnchors()
  if pos.side == 'right' then
    container:addAnchor(AnchorRight, 'gameRightActionPanel', AnchorLeft)
    container:setMarginRight(GAP)
  else
    container:addAnchor(AnchorLeft, 'gameLeftActionPanel', AnchorRight)
    container:setMarginLeft(GAP)
  end
  if pos.vertical == 'bottom' then
    container:addAnchor(AnchorBottom, 'gameBottomActionPanel', AnchorTop)
    container:setMarginBottom(GAP)
    container:setMarginTop(0)
    return
  end
  container:addAnchor(AnchorTop, 'parent', AnchorTop)
  local parent = container:getParent()
  local top = parent:getY()
  local topMenu = modules.client_topmenu and modules.client_topmenu.getTopMenu and modules.client_topmenu.getTopMenu()
  if topMenu and topMenu:isVisible() then
    top = math.max(top, topMenu:getY() + topMenu:getHeight())
  end
  container:setMarginTop(top - parent:getY() + GAP)
end

local function fitHeight(widget)
  if widget:isDestroyed() then return end
  local height = widget.text:getY() + widget.text:getHeight() - widget:getY() + 15
  widget:setHeight(math.max(58, height))
end

local function removeToast(entry)
  for i, other in ipairs(toasts) do
    if other == entry then
      table.remove(toasts, i)
      break
    end
  end
  if not entry.widget:isDestroyed() then
    entry.widget:destroy()
  end
end

local function tick()
  tickEvent = nil
  local now = g_clock.millis()
  for _, entry in ipairs({unpack(toasts)}) do
    local elapsed = now - entry.start
    local widget = entry.widget
    if widget:isDestroyed() or elapsed >= entry.duration + FADE_OUT_MS then
      removeToast(entry)
    else
      local opacity = 1
      if elapsed < FADE_IN_MS then
        opacity = elapsed / FADE_IN_MS
      elseif elapsed > entry.duration then
        opacity = 1 - (elapsed - entry.duration) / FADE_OUT_MS
      end
      widget:setOpacity(math.max(0, math.min(1, opacity)))
      -- a barra cheia tem a largura do aviso (com os dois cantos de baixo arredondados) e o widget timer recorta a
      -- ponta direita reta enquanto ela encolhe
      local full = widget:getWidth()
      local width = math.floor(full * math.max(0, 1 - elapsed / entry.duration))
      widget.timer.fill:setWidth(full)
      widget.timer:setWidth(math.max(1, width))
      widget.timer:setVisible(width >= 1)
    end
  end
  if #toasts > 0 then
    tickEvent = scheduleEvent(tick, TICK_MS)
  end
end

local function toConsole(options, color)
  if not option('toastInConsole', true) or not modules.game_chat or not modules.game_chat.addText then return end
  local title, text = options.title or '', options.text or ''
  local line = title ~= '' and text ~= '' and (title .. ' ' .. text) or (title .. text)
  if line ~= '' then
    modules.game_chat.addText(line, {color = color}, tr('Server Log'))
  end
end

function show(options)
  if not container then return end
  options = options or {}
  local color = options.color or ICON_COLORS[options.icon or 'info'] or DEFAULT_COLOR
  if not options.preview then
    toConsole(options, color)
    if not option('toastEnabled', true) then return end
  end
  -- os de teste (/toast e o botão das opções) passam do limite do jogador, até MAX_PREVIEW
  local maxToasts = options.preview and MAX_PREVIEW or math.max(1, tonumber(option('toastMax', 3)) or 3)
  while #toasts >= maxToasts do
    removeToast(toasts[1])
  end
  local widget = g_ui.createWidget('Toast', container)
  widget.iconFrame.icon:setImageSource(iconPath(options.icon))
  widget.title:setText(options.title or '')
  widget.text:setText(options.text or '')
  widget:setOpacity(0)
  local seconds = tonumber(options.duration) or tonumber(option('toastDuration', 5)) or 5
  local entry = {widget = widget, start = g_clock.millis(), duration = seconds * 1000}
  table.insert(toasts, entry)
  place()
  container:raise()
  addEvent(function() fitHeight(widget) end)
  if not tickEvent then
    tick()
  end
  return widget
end

function clear()
  for _, entry in ipairs({unpack(toasts)}) do
    removeToast(entry)
  end
end

-- o tempo na tela é sempre o que o jogador escolheu nas opções (o servidor não manda duração)
local function onToast(protocol, opcode, data)
  if type(data) ~= 'table' then return end
  show({
    title = data.title and tostring(data.title),
    text = data.text and tostring(data.text),
    icon = data.icon and tostring(data.icon),
    color = data.color and tostring(data.color),
    preview = data.test == true,
  })
end

-- chamado pelo client_options quando uma opção toast* muda
function onOptionChange(key)
  if not container then return end
  if key == 'toastEnabled' and not option('toastEnabled', true) then
    clear()
  elseif key == 'toastMax' then
    local maxToasts = math.max(1, tonumber(option('toastMax', 3)) or 3)
    while #toasts > maxToasts do
      removeToast(toasts[1])
    end
  elseif key == 'toastPosition' then
    place()
  end
end

-- botão "Testar aviso" das opções: aparece mesmo com os avisos desligados e não vai para o Server Log
function preview()
  show({title = 'Missão completa!', text = 'Derrotar 50 Pokémon  ·  +100 XP', icon = 'battlepass', color = '#ffcb05',
    preview = true})
end

function init()
  -- no painel raiz e não no mapa: com a interface sem bordas o mapa ocupa a tela toda e os painéis laterais ficam por
  -- cima dele, então o aviso dentro do mapa ficava atrás dos painéis
  container = g_ui.loadUI('toast', modules.game_interface.getRootPanel())
  ProtocolGame.registerExtendedJSONOpcode(TOAST_OPCODE, onToast)
  connect(g_game, {onGameEnd = clear})
end

function terminate()
  disconnect(g_game, {onGameEnd = clear})
  ProtocolGame.unregisterExtendedJSONOpcode(TOAST_OPCODE)
  if tickEvent then
    removeEvent(tickEvent)
    tickEvent = nil
  end
  toasts = {}
  if container then
    container:destroy()
    container = nil
  end
end
