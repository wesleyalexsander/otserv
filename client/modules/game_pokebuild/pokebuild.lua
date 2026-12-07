-- Build do Pokémon: sortear IVs (gasta um IV Reroll Ticket), distribuir os pontos de EV que ele ganha por nível e
-- equipar o set (helmet, armor, weapon, shield, boots). Botão no menu do topo.
-- Servidor: data/scripts/creaturescripts/pokebuild.lua (regras, sets e tiers em data/scripts/lib/tamer_build.lua).
-- O servidor sempre responde com a lista inteira ({action="list"}); o client só mostra e manda as ações.

local OPCODE = 221
local SLOTS = { 'helmet', 'armor', 'weapon', 'shield', 'boots' }
local SLOT_NAMES = { helmet = 'Helmet', armor = 'Armor', weapon = 'Weapon', shield = 'Shield', boots = 'Boots' }
local STAT_ORDER = { 'hp', 'atk', 'def', 'spatk', 'spdef', 'speed' }
local IV_MAX = 31
local EV_COLOR = '#4a8cf0'
local PENDING_COLOR = '#4cd964'
-- degradê da perfeição, o mesmo do servidor (Tamer.perfectionColor) e do olhar (game_textmessage)
local PERFECTION_STOPS = { { 232, 72, 72 }, { 240, 200, 60 }, { 76, 217, 100 } }

local window = nil
local topButton = nil
local data = nil        -- última lista do servidor
local selected = nil    -- uid do Pokémon escolhido
local currentTab = 'iv'
local pending = {}      -- EV a distribuir ainda não confirmado: { stat = pontos }
local rowsBuilt = false
local refreshEvent = nil
local REFRESH_DELAY = 250 -- ms: várias mudanças seguidas na mochila viram um pedido só

local function perfectionColor(percent)
  local t = math.max(0, math.min(100, percent)) / 50
  local from = PERFECTION_STOPS[t < 1 and 1 or 2]
  local to = PERFECTION_STOPS[t < 1 and 2 or 3]
  local k = t < 1 and t or t - 1
  return string.format('#%02x%02x%02x', math.floor(from[1] + (to[1] - from[1]) * k + 0.5),
    math.floor(from[2] + (to[2] - from[2]) * k + 0.5), math.floor(from[3] + (to[3] - from[3]) * k + 0.5))
end

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

local function currentCreature()
  if not data then return nil end
  for _, creature in ipairs(data.creatures or {}) do
    if creature.uid == selected then
      return creature
    end
  end
  return nil
end

local function pendingTotal()
  local total = 0
  for _, value in pairs(pending) do total = total + value end
  return total
end

-- barra: ratio no preenchimento (na cor da barra) e, opcional, extraRatio logo depois (verde: EV ainda não
-- confirmado). A largura só existe depois do layout, então refaz quando a barra muda de tamanho
local function applyBar(bar)
  local width = bar:getWidth()
  local fillWidth = math.floor(width * math.max(0, math.min(1, bar.ratio or 0)))
  bar.fill:setWidth(fillWidth)
  bar.fill:setVisible(fillWidth >= 8)
  local extraWidth = math.floor(width * math.max(0, math.min(1, bar.extraRatio or 0)))
  bar.extra:setWidth(extraWidth)
  bar.extra:setVisible(extraWidth >= 8)
end

local function setBar(bar, ratio, color, extraRatio)
  bar.ratio, bar.extraRatio = ratio, extraRatio
  bar.fill:setImageColor(color)
  if not bar.watching then
    bar.watching = true
    bar.onGeometryChange = applyBar
  end
  applyBar(bar)
end

-- pílula que desenha o próprio texto (largura pelo texto)
local function setChip(chip, text, color)
  chip:setText(text)
  chip:setColor(color or '#c9d1e2')
  chip:setWidth(chip:getTextSize().width + 20)
end

local function bonusList(list)
  local parts = {}
  for _, bonus in ipairs(list or {}) do
    parts[#parts + 1] = string.format('%s +%d%%', bonus.stat, bonus.value)
  end
  return parts
end

local ELEMENT_COLOR = '#9cc2ff'

-- tooltip da peça: set, status, elemental, passiva, de onde vem e a chance de cair
local function pieceTooltip(piece)
  local lines = { string.format('%s  [%s]', piece.name, piece.tier), piece.set }
  local stats = bonusList(piece.bonus)
  if #stats > 0 then lines[#lines + 1] = table.concat(stats, '  ·  ') end
  if (piece.elemental or '') ~= '' then lines[#lines + 1] = 'Elemental: ' .. piece.elemental end
  if (piece.passive or '') ~= '' then
    local cast = (piece.passiveCast or '') ~= '' and ('  →  ' .. piece.passiveCast) or ''
    lines[#lines + 1] = 'Passiva: ' .. piece.passive .. cast
  end
  if (piece.source or '') ~= '' then lines[#lines + 1] = 'Onde conseguir: ' .. piece.source end
  if (piece.chance or 0) > 0 then
    lines[#lines + 1] = 'Chance de drop: ' .. (tostring(piece.chance):gsub('%.', ',')) .. '%'
  end
  return table.concat(lines, '\n')
end

-- ------------------------------------------------------------------ abas

local function buildRows()
  if rowsBuilt then return end
  rowsBuilt = true
  local content = window.content
  for _, stat in ipairs(STAT_ORDER) do
    local ivRow = g_ui.createWidget('PbStatRow', content.ivPage.rows)
    ivRow:setId(stat)
    ivRow.max:setText('/' .. IV_MAX)
    local evRow = g_ui.createWidget('PbEvRow', content.evPage.rows)
    evRow:setId(stat)
    evRow.minus.onClick = function() modules.game_pokebuild.changeEv(stat, -1) end
    evRow.plus.onClick = function() modules.game_pokebuild.changeEv(stat, 1) end
    evRow.plusTen.onClick = function() modules.game_pokebuild.changeEv(stat, 10) end
  end
  for _, slot in ipairs(SLOTS) do
    local widget = content.setPage.doll.slots[slot]
    widget.ghost:setImageSource('/images/game/pokebuild/slot_' .. slot)
    widget.onClick = function() modules.game_pokebuild.unequip(slot) end
  end
end

local function updateHeader(creature)
  local header = window.content.header
  header.portraitFrame.portrait:setOutfit({ type = creature.lookType })
  header.name:setText((creature.shiny and 'Shiny ' or '') .. creature.name)
  local chips = header.chips
  setChip(chips.tier, creature.tier, creature.tierColor)
  setChip(chips.level, 'Level ' .. creature.level)
  setChip(chips.perfection, 'Perfection ' .. creature.perfection .. '%', perfectionColor(creature.perfection))
  local free = creature.evFree or 0
  setChip(chips.evFree, free > 0 and (free .. ' EV livres') or 'EV completo', free > 0 and PENDING_COLOR or '#8a91a3')
end

local function updateIv(creature)
  local page = window.content.ivPage
  for _, iv in ipairs(creature.ivs or {}) do
    local row = page.rows[iv.id]
    if row then
      local color = perfectionColor(iv.value * 100 / IV_MAX)
      row.name:setText(iv.name)
      row.value:setText(tostring(iv.value))
      row.value:setColor(color)
      setBar(row.bar, iv.value / IV_MAX, color)
    end
  end
  local footer = page.footer
  footer.perfection:setText(creature.perfection .. '%')
  footer.perfection:setColor(perfectionColor(creature.perfection))
  footer.ticketItem:setItemId(data.ticketClientId or 0)
  local tickets = data.tickets or 0
  footer.tickets:setText(string.format('%d ticket%s', tickets, tickets == 1 and '' or 's'))
  footer.tickets:setColor(tickets > 0 and '#f1f3f8' or '#e84848')
  footer.rerollButton:setEnabled(tickets > 0)
  footer.rerollButton:setTooltip(tickets > 0 and 'Sorteia os 6 IVs de novo (gasta 1 IV Reroll Ticket)' or
    'Sem IV Reroll Ticket: compre no Mercador')
end

local function updateEv(creature)
  local page = window.content.evPage
  local maxStat = data.evMaxStat or 252
  local free = (creature.evFree or 0) - pendingTotal()
  for _, ev in ipairs(creature.evs or {}) do
    local row = page.rows[ev.id]
    if row then
      local add = pending[ev.id] or 0
      row.name:setText(ev.name)
      if add > 0 then
        row.value:setColoredText({ tostring(ev.value), '#f1f3f8', ' +' .. add, PENDING_COLOR })
      else
        row.value:setText(tostring(ev.value))
        row.value:setColor('#f1f3f8')
      end
      setBar(row.bar, ev.value / maxStat, EV_COLOR, add / maxStat)
      row.minus:setEnabled(add > 0)
      row.plus:setEnabled(free > 0 and ev.value + add < maxStat)
      row.plusTen:setEnabled(free > 0 and ev.value + add < maxStat)
    end
  end
  page.evTotal:setText(string.format('TOTAL %d / %d', (creature.evTotal or 0) + pendingTotal(), data.evMaxTotal or 510))
  local footer = page.footer
  footer.free:setText(tostring(free))
  footer.free:setColor(free > 0 and PENDING_COLOR or '#8a91a3')
  footer.hint:setText(string.format('+5 por nível. Máx. %d por atributo e %d no total.', maxStat, data.evMaxTotal or 510))
  footer.confirmButton:setEnabled(pendingTotal() > 0)
  footer.clearButton:setEnabled(pendingTotal() > 0)
end

local function updateSet(creature)
  local doll = window.content.setPage.doll
  for _, slot in ipairs(SLOTS) do
    local widget = doll.slots[slot]
    local piece = creature.equip and creature.equip[slot]
    widget:setOn(piece and true or false)
    if piece then
      widget.item:setItemId(piece.clientId)
      widget.item:show()
      widget.ghost:hide()
      widget:setTooltip(pieceTooltip(piece) .. '\nClique para tirar')
    else
      widget.item:hide()
      widget.ghost:show()
      widget:setTooltip(SLOT_NAMES[slot] .. ' vazio')
    end
  end

  doll.bonus:destroyChildren()
  local totals = bonusList(creature.totals)
  for _, text in ipairs(totals) do
    local chip = g_ui.createWidget('PbChip', doll.bonus)
    chip:setText(text)
    chip:setColor(PENDING_COLOR)
  end
  -- bônus elemental: % a mais nos golpes do tipo
  local elemental = bonusList(creature.elemental)
  for _, text in ipairs(elemental) do
    local chip = g_ui.createWidget('PbChip', doll.bonus)
    chip:setText(text)
    chip:setColor(ELEMENT_COLOR)
  end
  doll.noBonus:setVisible(#totals == 0 and #elemental == 0)
  doll.fullSet:setVisible(creature.fullSet and true or false)
  if creature.fullSet then
    doll.fullSet.fullSetName:setText(string.format('%s completo [%s]', creature.fullSet.name, creature.fullSet.tier))
    doll.fullSet.fullSetName:setColor(creature.fullSet.tierColor)
    doll.fullSet.fullSetText:setText(creature.fullSet.text)
  end

  local inventory = window.content.setPage.inventory
  inventory.pieces:destroyChildren()
  local pieces = {}
  for _, piece in ipairs(data.pieces or {}) do pieces[#pieces + 1] = piece end
  -- tier mais alto primeiro
  table.sort(pieces, function(a, b)
    if (a.tierIndex or 0) ~= (b.tierIndex or 0) then return (a.tierIndex or 0) > (b.tierIndex or 0) end
    return a.name < b.name
  end)
  for _, piece in ipairs(pieces) do
    local row = g_ui.createWidget('PbPieceRow', inventory.pieces)
    row.frame.item:setItemId(piece.clientId)
    row.name:setText(piece.count > 1 and string.format('%s  x%d', piece.name, piece.count) or piece.name)
    local info = { '[' .. piece.tier .. ']  ', piece.tierColor, table.concat(bonusList(piece.bonus), '  ·  '), PENDING_COLOR }
    if (piece.elemental or '') ~= '' then
      info[#info + 1] = '  ·  ' .. piece.elemental
      info[#info + 1] = ELEMENT_COLOR
    end
    row.info:setColoredText(info)
    row:setTooltip(pieceTooltip(piece))
    row.equipButton.onClick = function() modules.game_pokebuild.equip(piece.id) end
  end
  inventory.noPieces:setVisible(#pieces == 0)
end

local function updateContent()
  local creature = currentCreature()
  window.content:setVisible(creature ~= nil)
  if not creature then return end
  updateHeader(creature)
  updateIv(creature)
  updateEv(creature)
  updateSet(creature)
end

local function updateList()
  local list = window.list
  list:destroyChildren()
  local creatures = data and data.creatures or {}
  for _, creature in ipairs(creatures) do
    local row = g_ui.createWidget('PbCreatureRow', list)
    row.creature:setOutfit({ type = creature.lookType })
    row.name:setText((creature.shiny and 'Shiny ' or '') .. creature.name)
    row.info:setText('Level ' .. creature.level)
    row.perfection:setText(creature.perfection .. '%')
    row.perfection:setColor(perfectionColor(creature.perfection))
    row:setOn(creature.uid == selected)
    row.onClick = function() modules.game_pokebuild.selectCreature(creature.uid) end
  end
  window.listCount:setText(#creatures > 0 and ('(' .. #creatures .. ')') or '')
  window.empty:setVisible(#creatures == 0)
end

function showTab(name)
  currentTab = name
  local content = window.content
  for _, tab in ipairs({ 'iv', 'ev', 'set' }) do
    content[tab .. 'Tab']:setOn(tab == name)
    content[tab .. 'Page']:setVisible(tab == name)
  end
end

-- ------------------------------------------------------------------ ações

function selectCreature(uid)
  if selected ~= uid then
    pending = {}
  end
  selected = uid
  updateList()
  updateContent()
end

function reroll()
  if selected then send('reroll', { uid = selected }) end
end

function changeEv(stat, amount)
  local creature = currentCreature()
  if not creature then return end
  local current = 0
  for _, ev in ipairs(creature.evs or {}) do
    if ev.id == stat then current = ev.value end
  end
  local maxStat = data.evMaxStat or 252
  local free = (creature.evFree or 0) - pendingTotal()
  local add = pending[stat] or 0
  if amount > 0 then
    amount = math.min(amount, free, maxStat - current - add)
  else
    amount = math.max(amount, -add)
  end
  pending[stat] = add + amount
  updateEv(creature)
end

function clearPending()
  pending = {}
  local creature = currentCreature()
  if creature then updateEv(creature) end
end

function confirmEvs()
  if not selected or pendingTotal() <= 0 then return end
  local payload = { uid = selected }
  for _, stat in ipairs(STAT_ORDER) do
    payload[stat] = pending[stat] or 0
  end
  pending = {}
  send('ev', payload)
end

function equip(itemId)
  if selected then send('equip', { uid = selected, item = itemId }) end
end

function unequip(slot)
  local creature = currentCreature()
  if creature and creature.equip and creature.equip[slot] then
    send('unequip', { uid = selected, slot = slot })
  end
end

-- ------------------------------------------------------------------ servidor

local function onBuild(protocol, opcode, payload)
  if type(payload) ~= 'table' or payload.action ~= 'list' then return end
  data = payload
  local exists = false
  for _, creature in ipairs(data.creatures or {}) do
    if creature.uid == selected then exists = true end
  end
  if not exists then
    selected = data.creatures and data.creatures[1] and data.creatures[1].uid or nil
    pending = {}
  end
  if not window:isVisible() then return end
  updateList()
  updateContent()
end

-- com a janela aberta, qualquer mudança na mochila (peça nova, ticket, esfera) pede a lista de novo ao servidor
local function scheduleRefresh()
  if not window or not window:isVisible() then return end
  removeEvent(refreshEvent)
  refreshEvent = scheduleEvent(function()
    refreshEvent = nil
    if window and window:isVisible() then send('list') end
  end, REFRESH_DELAY)
end

local function onInventoryChange()
  scheduleRefresh()
end

-- ------------------------------------------------------------------ janela

function show()
  if not g_game.isOnline() then return end
  buildRows()
  window:show()
  window:raise()
  window:focus()
  if topButton then topButton:setOn(true) end
  showTab(currentTab)
  updateList()
  updateContent()
  send('list')
end

function hide()
  if window then window:hide() end
  if topButton then topButton:setOn(false) end
end

function toggle()
  if window:isVisible() then hide() else show() end
end

function init()
  window = g_ui.displayUI('pokebuild')
  window:hide()
  window.onEscape = hide
  topButton = modules.client_topmenu.addRightGameToggleButton('pokeBuildButton', 'Build do Pokémon',
    '/images/topbuttons/pokebuild', toggle, false, 13)
  topButton:setOn(false)
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onBuild)
  connect(g_game, { onGameEnd = hide })
  connect(Container, { onOpen = scheduleRefresh, onAddItem = scheduleRefresh, onRemoveItem = scheduleRefresh,
    onUpdateItem = scheduleRefresh, onSizeChange = scheduleRefresh })
  connect(LocalPlayer, { onInventoryChange = onInventoryChange })
end

function terminate()
  disconnect(g_game, { onGameEnd = hide })
  disconnect(Container, { onOpen = scheduleRefresh, onAddItem = scheduleRefresh, onRemoveItem = scheduleRefresh,
    onUpdateItem = scheduleRefresh, onSizeChange = scheduleRefresh })
  disconnect(LocalPlayer, { onInventoryChange = onInventoryChange })
  removeEvent(refreshEvent)
  refreshEvent = nil
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if window then
    window:destroy()
    window = nil
  end
end
