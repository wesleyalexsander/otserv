-- Tooltip dos itens: um card com a foto, o nome em destaque, categoria, descrição, atributos, peso e preços dos NPCs.
-- Os dados vêm do servidor pelo opcode TOOLTIP_OPCODE (server/data/scripts/creaturescripts/itemtooltip.lua):
--   * mochila: ao passar o mouse no slot; a resposta fica guardada no slot até o item mudar
--   * links no chat: "Linkar no chat" no menu do item pede um código ao servidor e escreve "[Nome#código]" na mensagem;
--     o chat (game_chat) mostra "[Nome]" em destaque e, com o mouse em cima, o card com a foto do item tirada na hora
--     do link

local TOOLTIP_OPCODE = 217
local MOUSE_OFFSET = 12

local tooltip = nil
local isOwnerHovered = nil -- função: o card some quando ela deixa de ser verdadeira (mouse saiu do slot ou do link)
local hoveredWidget = nil

local linkCache = {} -- key -> dados do link (ou {expired = true})
local linkPending = {}

-- 1234567 -> "1.234.567"
local function formatNumber(value)
  local text = tostring(math.floor(value))
  local result = text:reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (result:gsub('^%.', ''))
end

local function formatPrice(price, count)
  local text = formatNumber(price) .. ' gp'
  if count > 1 then
    text = text .. ' · ' .. formatNumber(price * count) .. ' no total'
  end
  return text
end

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(TOOLTIP_OPCODE, {action = action, data = data})
  return true
end

local function addRow(panel, label, value, valueColor)
  local row = g_ui.createWidget('ItemTooltipRow', panel)
  row.label:setText(label)
  row.value:setText(value)
  if valueColor then
    row.value:setColor(valueColor)
  end
end

local hide

local function move()
  if not tooltip or not tooltip:isVisible() then
    return
  end
  if not isOwnerHovered or not isOwnerHovered() then
    hide()
    return
  end
  local pos = g_window.getMousePosition()
  local windowSize = g_window.getSize()
  local size = tooltip:getSize()
  local x, y = pos.x + MOUSE_OFFSET, pos.y + MOUSE_OFFSET
  if x + size.width > windowSize.width - 4 then
    x = pos.x - size.width - MOUSE_OFFSET
  end
  if y + size.height > windowSize.height - 4 then
    y = math.max(4, pos.y - size.height - MOUSE_OFFSET)
  end
  tooltip:setPosition({x = x, y = y})
end

hide = function()
  if tooltip then
    tooltip:hide()
  end
  isOwnerHovered = nil
end

-- info: dados do servidor; item: o que aparece na foto; ownerHovered: função que diz se o mouse ainda está no dono
local function show(info, item, ownerHovered)
  if not info or g_mouse.isPressed() then
    return
  end
  if not tooltip then
    tooltip = g_ui.createWidget('ItemTooltip', rootWidget)
    tooltip:setId('itemTooltip')
  end
  isOwnerHovered = ownerHovered

  -- esfera do Domador: o servidor manda o Pokémon (lookType) e a foto vira a criatura parada
  local lookType = tonumber(info.lookType) or 0
  tooltip.header.frame.item:setItem(item)
  tooltip.header.frame.item:setVisible(lookType <= 0)
  tooltip.header.frame.creature:setVisible(lookType > 0)
  if lookType > 0 then
    tooltip.header.frame.creature:setOutfit({type = lookType})
  end
  tooltip.header.name:setText(info.name or '')
  local category = info.category or ''
  if (info.count or 1) > 1 then
    category = string.format('%s · %sx', category, formatNumber(info.count))
  end
  tooltip.header.category:setText(category)

  local desc = info.desc or ''
  tooltip.desc:setText(desc)
  tooltip.desc:setVisible(desc ~= '')
  tooltip.descSeparator:setVisible(desc ~= '')

  tooltip.rows:destroyChildren()
  for _, row in ipairs(info.rows or {}) do
    addRow(tooltip.rows, row[1], row[2], row[3])
  end
  local notes = table.concat(info.notes or {}, '\n')
  tooltip.notes:setText(notes)
  tooltip.notes:setVisible(notes ~= '')

  tooltip.prices:destroyChildren()
  local count = info.count or 1
  if info.buy then
    addRow(tooltip.prices, 'Compra · ' .. info.buy.npc, formatPrice(info.buy.price, 1), '#f1f3f8')
  end
  if info.sell then
    addRow(tooltip.prices, 'Venda · ' .. info.sell.npc, formatPrice(info.sell.price, count), '#ffcb05')
  end
  if info.worth then
    addRow(tooltip.prices, 'Valor', formatPrice(info.worth, count), '#ffcb05')
  elseif not info.buy and not info.sell then
    addRow(tooltip.prices, 'Preço', 'Nenhum NPC compra', '#5b6478')
  end

  tooltip.gm:setText(info.gm or '')
  tooltip.gm:setVisible(info.gm ~= nil)

  tooltip:show()
  tooltip:raise()
  move()
  -- a altura vem do fit-children depois do layout (em mais de um passo); reposiciona quando ela já valer
  addEvent(move)
  scheduleEvent(move, 50)
end

-- ---------------------------------------------------------------- mochila

local function slotHovered()
  return hoveredWidget and not hoveredWidget:isDestroyed() and hoveredWidget:isHovered()
end

local function showSlot(itemWidget)
  show(itemWidget.tooltipInfo, itemWidget:getItem(), slotHovered)
end

local function onHoverChange(itemWidget, hovered)
  if not hovered then
    if hoveredWidget == itemWidget then
      hoveredWidget = nil
      hide()
    end
    return
  end
  hoveredWidget = itemWidget
  local item = itemWidget:getItem()
  if not item then
    return
  end
  if itemWidget.tooltipInfo and itemWidget.tooltipItem == item then
    showSlot(itemWidget)
    return
  end
  itemWidget.tooltipInfo = nil
  local container = itemWidget.container
  if container then
    sendAction('info', {cid = container:getId(), slot = container:getFirstIndex() + itemWidget.slot, id = item:getId()})
  end
end

local function onInfo(data)
  local container = g_game.getContainer(data.cid)
  if not container or not container.itemsPanel then return end
  local itemWidget = container.itemsPanel:getChildById('item' .. (data.slot - container:getFirstIndex()))
  local item = itemWidget and itemWidget:getItem()
  if not item or item:getId() ~= data.id then return end

  itemWidget.tooltipInfo = data
  itemWidget.tooltipItem = item
  if hoveredWidget == itemWidget and itemWidget:isHovered() then
    showSlot(itemWidget)
  end
end

-- card com dados que já vieram do servidor (ex.: o item do sorteio, modules/game_raffle); ownerHovered diz se o
-- mouse ainda está em cima de quem abriu o card
function showItemTooltip(info, item, ownerHovered)
  show(info, item, ownerHovered)
end

function hideItemTooltip()
  hide()
end

function attachItemTooltip(itemWidget, container, slot)
  itemWidget.container = container
  itemWidget.slot = slot
  itemWidget.onHoverChange = onHoverChange
end

-- ---------------------------------------------------------------- links no chat

-- pede ao servidor um link do item (só itens do inventário ou de containers abertos)
function linkItem(item)
  local pos = item and item:getPosition()
  if not pos or pos.x ~= 0xFFFF then
    modules.game_textmessage.displayFailureMessage('Só dá para linkar itens que estão com você.')
    return
  end
  sendAction('link', {x = pos.x, y = pos.y, z = pos.z, id = item:getId()})
end

local function onLink(data)
  local console = modules.game_chat
  if not console or not console.consoleTextEdit then return end
  if not console.isChatEnabled() then
    console.enableChat(true)
  end
  local edit = console.consoleTextEdit
  local text = edit:getText()
  if text ~= '' and not text:find('%s$') then
    text = text .. ' '
  end
  edit:setText(text .. string.format('[%s#%d] ', data.name, data.key))
  edit:setCursorPos(-1)
  edit:focus()
end

-- os dados dos links são buscados assim que a mensagem chega (em lote), para o card abrir na hora do hover
local LINK_RETRY = 2000 -- ms sem resposta até pedir de novo
local MAX_KEYS = 20 -- códigos por pedido
local LINK_INTERVAL = 120 -- ms entre pedidos (o servidor ignora pedidos a menos de 50ms um do outro)
local linkQueue = {}
local flushScheduled = false
local lastFlush = 0

local function flushLinks()
  flushScheduled = false
  local wait = LINK_INTERVAL - (g_clock.millis() - lastFlush)
  if wait > 0 then
    flushScheduled = true
    scheduleEvent(flushLinks, wait)
    return
  end
  local keys = {}
  for key in pairs(linkQueue) do
    if #keys < MAX_KEYS then
      table.insert(keys, key)
      linkQueue[key] = nil
    end
  end
  if #keys == 0 then return end
  if sendAction('linkinfo', {keys = keys}) then
    local now = g_clock.millis()
    lastFlush = now
    for _, key in ipairs(keys) do
      linkPending[key] = now
    end
  end
  if next(linkQueue) then
    flushScheduled = true
    scheduleEvent(flushLinks, LINK_INTERVAL)
  end
end

local function requestLink(key)
  if linkCache[key] or linkQueue[key] then return end
  if linkPending[key] and g_clock.millis() - linkPending[key] < LINK_RETRY then return end
  linkQueue[key] = true
  if not flushScheduled then
    flushScheduled = true
    addEvent(flushLinks)
  end
end

local function onLinkInfo(data)
  local key = tonumber(data.key)
  if not key then return end
  linkPending[key] = nil
  if data.expired then
    data.name = 'Link expirado'
    data.category = 'O item não está mais disponível'
    data.rows = {}
  end
  data.item = Item.create(data.clientId or 0, math.max(1, data.count or 1))
  linkCache[key] = data
  if tooltip and isOwnerHovered and isOwnerHovered() then
    return
  end
  if hoveredWidget and hoveredWidget.hoveredLink == key and not hoveredWidget:isDestroyed() then
    local label = hoveredWidget
    show(data, data.item, function()
      return not label:isDestroyed() and label:isHovered() and label.hoveredLink == key
    end)
  end
end

local function linkAt(label, mousePos)
  local pos = label:getTextPos(mousePos)
  for _, link in ipairs(label.itemLinks or {}) do
    if pos >= link.first and pos < link.last then
      return link.key
    end
  end
  return nil
end

local function onLabelMouseMove(label, mousePos)
  local key = linkAt(label, mousePos)
  label.hoveredLink = key
  if not key then
    return false
  end
  hoveredWidget = label
  local data = linkCache[key]
  if not data then
    requestLink(key)
  elseif not (tooltip and tooltip:isVisible() and isOwnerHovered and isOwnerHovered()) then
    show(data, data.item, function()
      return not label:isDestroyed() and label:isHovered() and label.hoveredLink == key
    end)
  end
  return false
end

local linkLabel = nil -- linha com link que está embaixo do mouse

local function onLabelHoverChange(label, hovered)
  if hovered then
    linkLabel = label
    onLabelMouseMove(label, g_window.getMousePosition())
    return
  end
  if linkLabel == label then
    linkLabel = nil
  end
  label.hoveredLink = nil
  if hoveredWidget == label then
    hoveredWidget = nil
    hide()
  end
end

-- O OTCv8 entrega o movimento do mouse aos widgets embaixo dele na ordem da árvore e para no primeiro que aceita: o
-- mapa vem antes do chat (que fica solto por cima dele) e aceita. O g_ui.onMouseMove é chamado antes de todos.
local previousMouseMove = nil

local function onGlobalMouseMove(mousePos, mouseMoved)
  if previousMouseMove then
    previousMouseMove(mousePos, mouseMoved)
  end
  if linkLabel and not linkLabel:isDestroyed() and linkLabel:isHovered() then
    onLabelMouseMove(linkLabel, mousePos)
  end
  if tooltip and tooltip:isVisible() then
    move()
  end
end

-- chamado pelo chat (game_chat/emoji.lua) para cada linha já escrita: links = {{first, last, key}} com as posições
-- (em caracteres, como o getTextPos) de cada "[Nome]"; liga o card ao mouse e já busca os dados
function bindItemLinks(label, links)
  label.hoveredLink = nil
  if not links or #links == 0 then
    label.itemLinks = nil
    return
  end
  label.itemLinks = links
  label.onMouseMove = onLabelMouseMove
  label.onHoverChange = onLabelHoverChange
  for _, link in ipairs(links) do
    requestLink(link.key)
  end
end

-- ---------------------------------------------------------------- protocolo

local function onTooltipOpcode(protocol, opcode, data)
  if type(data) ~= 'table' then return end
  if data.action == 'info' then
    onInfo(data)
  elseif data.action == 'link' then
    onLink(data)
  elseif data.action == 'linkinfo' then
    onLinkInfo(data)
  end
end

local function clearLinks()
  linkCache = {}
  linkPending = {}
  linkQueue = {}
  hide()
end

function initItemTooltip()
  g_ui.importStyle('itemtooltip')
  ProtocolGame.registerExtendedJSONOpcode(TOOLTIP_OPCODE, onTooltipOpcode)
  connect(g_game, {onGameEnd = clearLinks})
  previousMouseMove = g_ui.onMouseMove
  g_ui.onMouseMove = onGlobalMouseMove
end

function terminateItemTooltip()
  ProtocolGame.unregisterExtendedJSONOpcode(TOOLTIP_OPCODE)
  disconnect(g_game, {onGameEnd = clearLinks})
  hide()
  if tooltip then
    tooltip:destroy()
    tooltip = nil
  end
  hoveredWidget = nil
  linkLabel = nil
  if g_ui.onMouseMove == onGlobalMouseMove then
    g_ui.onMouseMove = previousMouseMove
  end
  previousMouseMove = nil
end
