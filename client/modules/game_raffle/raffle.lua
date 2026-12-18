-- Sorteio: só interface. Um sorteio por vez no servidor, mostrado num ticket dourado (com o light sweep do Battle Pass):
--   * com sorteio aberto: o item na janela do ticket, nome, tier/nível, quem criou, início e fim; no canhoto os seus
--     tickets, os vendidos e a sua chance; embaixo os detalhes do item (o card da mochila), os participantes e a compra
--   * sem sorteio aberto: a janela do ticket recebe o item arrastado da mochila e o botão cria o sorteio (paga a taxa)
-- Preço do ticket, duração, taxa e o sorteio em si ficam no servidor (server/data/scripts/creaturescripts/raffle.lua),
-- que responde sempre com o estado inteiro.

local OPCODE = 226
local REFRESH_AFTER_END = 12 -- s depois do fim do sorteio para pedir o estado de novo (o servidor confere a cada 10s)
-- linhas do card que vão para a coluna da esquerda dos detalhes (status do Pokémon); Tier e Level ficam no ticket
local LEFT_ROWS = { Hp = true, Atk = true, Def = true, ['Sp.Atk'] = true, ['Sp.Def'] = true, Speed = true }
local TICKET_ROWS = { Tier = true, Level = true }

local window = nil
local topButton = nil
local data = nil
local receivedAt = 0 -- g_clock.seconds() do último estado
local tickEvent = nil
local refreshPending = false
local selected = nil -- item escolhido para criar o sorteio: {pos, itemId, stackpos, count}

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

local function formatNumber(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

local function plural(n, one, many)
  return formatNumber(n) .. ' ' .. (n == 1 and one or many)
end

local function percent(part, total)
  if total <= 0 then return '0%' end
  local p = part * 100 / total
  if p >= 10 or p == math.floor(p) then return string.format('%d%%', math.floor(p + 0.5)) end
  return (string.format('%.1f%%', p):gsub('%.', ','))
end

local function formatTime(seconds)
  seconds = math.max(0, math.floor(seconds))
  if seconds <= 0 then return 'sorteando...' end
  local h, m = math.floor(seconds / 3600), math.floor(seconds % 3600 / 60)
  if h > 0 then return string.format('em %dh %02dmin', h, m) end
  if m > 0 then return string.format('em %dmin %02ds', m, seconds % 60) end
  return string.format('em %ds', seconds)
end

local function config()
  return data and data.config or { fee = 15, cut = 10, price = 1, hours = 48, maxBuy = 10000 }
end

local function current()
  return data and data.active and data.active[1]
end

local function remaining(raffle)
  return raffle.endsIn - (g_clock.seconds() - receivedAt)
end

local function amount()
  return tonumber(window.footer.stepper.amount:getText()) or 0
end

local function setPair(widget, label, value)
  widget.label:setText(label)
  widget.value:setText(value)
end

-- janela do item no ticket: Pokémon (esfera cheia) mostra a criatura, o resto o item
local function setSlot(clientId, count, lookType)
  local slot = window.ticket.slot
  local isPokemon = (lookType or 0) > 0
  slot.creature:setVisible(isPokemon)
  slot.item:setVisible(not isPokemon)
  if isPokemon then
    slot.creature:setOutfit({ type = lookType })
    if OutfitCenter and OutfitCenter.apply then OutfitCenter.apply(slot.creature, lookType) end
  elseif clientId then
    slot.item:setItem(Item.create(clientId, math.max(1, count or 1)))
  else
    slot.item:setItem(nil)
  end
end

-- etiquetas abaixo do nome: Tier (na cor do tier) e Level do card, ou o texto do sorteio
local function setBadges(raffle)
  local badges = window.ticket.badges
  badges:destroyChildren()
  local rows = data and data.tooltip and data.tooltip.rows or {}
  local added = false
  for _, row in ipairs(rows) do
    if TICKET_ROWS[row[1]] then
      local label = g_ui.createWidget('RfTicketText', badges)
      label:setText(row[1] == 'Level' and ('Level ' .. row[2]) or row[2])
      if row[3] and row[1] == 'Tier' then
        label:setColor(row[3])
        label:setFont('gacha-bold')
      end
      added = true
    end
  end
  if not added and raffle and raffle.info ~= '' then
    local label = g_ui.createWidget('RfTicketText', badges)
    label:setText(raffle.info)
  end
end

-- painel Detalhes: as linhas do card do item em duas colunas, a descrição e as notas embaixo
local function setDetails(rows, text)
  local panel = window.details
  panel.left:destroyChildren()
  panel.right:destroyChildren()
  local hasRows = false
  local list = {}
  for _, row in ipairs(rows or {}) do
    if not TICKET_ROWS[row[1]] then table.insert(list, row) end
  end
  local stats = 0
  for _, row in ipairs(list) do
    if LEFT_ROWS[row[1]] then stats = stats + 1 end
  end
  for i, row in ipairs(list) do
    local left = stats > 0 and LEFT_ROWS[row[1]] or (stats == 0 and i <= math.ceil(#list / 2))
    local widget = g_ui.createWidget('RfDetail', left and panel.left or panel.right)
    widget.label:setText(row[1] .. ':')
    widget.value:setText(row[2])
    if row[3] then widget.value:setColor(row[3]) end
    hasRows = true
  end
  panel.text:setVisible(not hasRows and text ~= nil)
  panel.text:setText(text or '')
end

-- painel Participantes: quem comprou tickets (o servidor manda os primeiros), você em destaque
local function setParticipants(raffle)
  local panel = window.participants
  panel.list:destroyChildren()
  local rank = data and data.ranking or { top = {}, participants = 0 }
  local me = g_game.getCharacterName()
  for _, entry in ipairs(rank.top or {}) do
    local row = g_ui.createWidget('RfRankRow', panel.list)
    row.name:setText(entry.name)
    row.tickets:setText(formatNumber(entry.tickets))
    row.name:setOn(entry.name == me)
    row:setTooltip(string.format('%s  ·  %s de chance', plural(entry.tickets, 'ticket', 'tickets'),
      percent(entry.tickets, raffle and raffle.tickets or 0)))
  end
  local count = rank.participants or #(rank.top or {})
  panel.count:setText(raffle and formatNumber(count) or '')
  panel.empty:setText(raffle and 'Ninguém comprou tickets ainda.' or 'Nenhum sorteio em andamento.')
  panel.empty:setVisible(#(rank.top or {}) == 0)
end

local function updateBuy(raffle)
  local footer = window.footer
  local n = amount()
  local cost = n * raffle.price
  local coins = data.coins or 0
  footer.costLabel:setText('Custo:')
  footer.costValue:setText(formatNumber(cost))
  footer.costValue:setColor(cost > coins and '#ff6b6b' or '#ffffff')
  footer.mainButton:setText('Comprar')
  footer.mainButton:setEnabled(n > 0 and cost <= coins)
  if cost > coins then
    footer.mainButton:setTooltip(string.format('Você tem %s.', plural(coins, 'coin', 'coins')))
  elseif n > 0 then
    footer.mainButton:setTooltip(string.format('Comprando mais %s você fica com %s de chance.',
      plural(n, 'ticket', 'tickets'), percent(raffle.myTickets + n, raffle.tickets + n)))
  else
    footer.mainButton:removeTooltip()
  end
  setPair(window.ticket.stub.chance, 'Sua chance:', percent(raffle.myTickets, raffle.tickets))
end

-- custo no rodapé (texto, moeda e valor): some no próprio sorteio
local function setCost(visible)
  local footer = window.footer
  for _, id in ipairs({ 'costLabel', 'costIcon', 'costValue' }) do
    footer[id]:setVisible(visible)
  end
end

local function setBuyControls(enabled)
  local footer = window.footer
  for _, id in ipairs({ 'stepper', 'plus5', 'plus10' }) do
    footer[id]:setVisible(enabled)
  end
end

local function showRaffle(raffle)
  local t = window.ticket
  setSlot(raffle.clientId, raffle.count, raffle.lookType)
  t.slot:setImageSource('/images/game/raffle/window')
  t.name:setText(raffle.name)
  setBadges(raffle)
  t.ownerLabel:setText('Criado por:')
  t.owner:setText(raffle.owner)
  t.startLabel:setText('Início:')
  t.startLabel:setVisible(raffle.created ~= nil)
  t.start:setVisible(raffle.created ~= nil)
  if raffle.created then t.start:setText(os.date('%d/%m/%Y %H:%M', raffle.created)) end
  t.endLabel:setText('Fim:')
  t.ends:setText(formatTime(remaining(raffle)))
  window.subtitle:setText('')

  setPair(t.stub.mine, 'Seus tickets:', formatNumber(raffle.myTickets))
  setPair(t.stub.sold, 'Tickets vendidos:', formatNumber(raffle.tickets))

  local tooltip = data.tooltip
  local text = tooltip and (tooltip.desc ~= '' and tooltip.desc or nil)
  setDetails(tooltip and tooltip.rows, text or 'Sem detalhes para este item.')
  setParticipants(raffle)

  local own = raffle.mine or raffle.sameAccount
  setBuyControls(not own)
  if own then
    local footer = window.footer
    footer.mainButton:setEnabled(false)
    footer.mainButton:setText('Seu sorteio')
    footer.mainButton:removeTooltip()
    setCost(false)
    t.stub.chance:hide()
  else
    setCost(true)
    t.stub.chance:show()
    updateBuy(raffle)
  end
end

local function showCreate()
  local cfg = config()
  local t = window.ticket
  window.subtitle:setText('Nenhum sorteio em andamento')
  t.slot:setImageSource('/images/game/raffle/window_hover')
  if selected then
    setSlot(selected.itemId, selected.count, 0)
    t.name:setText(selected.count > 1 and string.format('%s unidades', formatNumber(selected.count)) or 'Item escolhido')
  else
    setSlot(nil)
    t.name:setText('Arraste um item')
  end
  t.badges:destroyChildren()
  local hint = g_ui.createWidget('RfTicketSmall', t.badges)
  hint:setText(selected and 'Arraste outro item para trocar.' or 'Crie o próximo sorteio com um item da mochila.')
  t.ownerLabel:setText('Taxa para criar:')
  t.owner:setText(plural(cfg.fee, 'coin', 'coins'))
  t.startLabel:setVisible(true)
  t.start:setVisible(true)
  t.startLabel:setText('Duração:')
  t.start:setText(cfg.hours .. ' horas')
  t.endLabel:setText('Ticket:')
  t.ends:setText(plural(cfg.price, 'coin', 'coins'))
  setPair(t.stub.mine, 'Seus tickets:', '-')
  setPair(t.stub.sold, 'Tickets vendidos:', '-')
  setPair(t.stub.chance, 'Prêmio do criador:', (100 - cfg.cut) .. '%')

  setDetails(nil, 'Arraste um item da mochila para a janela do ticket e clique em Criar sorteio. ' ..
    'Depois de criado, o sorteio não pode ser cancelado.')
  setParticipants(nil)

  setBuyControls(false)
  setCost(true)
  t.stub.chance:show()
  local coins = data and data.coins or 0
  local footer = window.footer
  footer.costLabel:setText('Taxa:')
  footer.costValue:setText(formatNumber(cfg.fee))
  footer.costValue:setColor(coins < cfg.fee and '#ff6b6b' or '#ffffff')
  footer.mainButton:setText('Criar sorteio')
  footer.mainButton:setEnabled(selected ~= nil and coins >= cfg.fee)
  if coins < cfg.fee then
    footer.mainButton:setTooltip(string.format('Você precisa de %d coins.', cfg.fee))
  else
    footer.mainButton:removeTooltip()
  end
end

local function refresh()
  if not window or not data then return end
  local raffle = current()
  if raffle then showRaffle(raffle) else showCreate() end
  window.coinChip.count:setText(formatNumber(data.coins or 0))
  window.coinChip:setWidth(window.coinChip.count:getTextSize().width + 22)
  local pending = #(data.pending or {})
  window.footer.claimButton:setVisible(pending > 0)
  window.footer.claimButton:setText(pending > 1 and string.format('Resgatar (%d)', pending) or 'Resgatar prêmio')
end

local function updateInfo()
  local cfg = config()
  local example = cfg.price * 100
  local payout = example - math.ceil(example * cfg.cut / 100)
  window.infoPanel.infoText:setText(string.format(
    '• Só existe um sorteio por vez.\n\n' ..
    '• Para criar, arraste um item da mochila para a janela do ticket e pague %d coins (a taxa não volta). ' ..
    'Depois de criado, o sorteio não pode ser cancelado. ' ..
    'Esferas com Pokémon valem, com ele recolhido.\n\n' ..
    '• Cada ticket custa %s e qualquer jogador compra quantos quiser durante as %d horas. ' ..
    'Quem criou não compra tickets do próprio sorteio.\n\n' ..
    '• No fim sai um ticket ao acaso: o dono dele leva o item. Quanto mais tickets, maior a chance.\n\n' ..
    '• Quem criou recebe o total dos tickets menos %d%%. Ex.: 100 tickets = %s coins, recebe %s.\n\n' ..
    '• Se ninguém comprar, o item volta para quem criou. Sem espaço na mochila, o prêmio espera no botão Resgatar.',
    cfg.fee, plural(cfg.price, 'coin', 'coins'), cfg.hours, cfg.cut, formatNumber(example), formatNumber(payout)))
end

local function tick()
  tickEvent = scheduleEvent(tick, 1000)
  if not window or not window:isVisible() then return end
  local raffle = current()
  if not raffle then return end
  local left = remaining(raffle)
  window.ticket.ends:setText(formatTime(left))
  if left <= -REFRESH_AFTER_END and not refreshPending then
    refreshPending = true
    send('open')
  end
end

-- ---------------------------------------------------------------- ações

function mainAction()
  local raffle = current()
  if raffle then
    local n = amount()
    if n <= 0 or raffle.mine or raffle.sameAccount then return end
    send('buy', { id = raffle.id, amount = n })
    window.footer.stepper.amount:setText('1')
  elseif selected then
    send('create', { pos = selected.pos, itemId = selected.itemId, stackpos = selected.stackpos })
  end
end

function stepAmount(delta)
  local max = config().maxBuy or 10000
  window.footer.stepper.amount:setText(tostring(math.max(1, math.min(max, amount() + delta))))
end

function claim()
  send('claim')
end

function toggleInfo()
  local panel = window.infoPanel
  if panel:isVisible() then
    panel:hide()
  else
    updateInfo()
    panel:show()
    panel:raise()
  end
end

-- card do item do sorteio (o mesmo da mochila, modules/game_containers/itemtooltip.lua)
local function onSlotHover(slot, hovered)
  local tooltips = modules.game_containers
  if not tooltips or not tooltips.showItemTooltip then return end
  local raffle = current()
  if not hovered or not raffle or not data.tooltip then
    tooltips.hideItemTooltip()
    return
  end
  tooltips.showItemTooltip(data.tooltip, Item.create(raffle.clientId, math.max(1, raffle.count or 1)), function()
    return window and window:isVisible() and slot:isHovered() and current() ~= nil
  end)
end

local function onDropItem(self, widget)
  if current() then return true end
  local item = widget and widget.currentDragThing
  if not item or not item:isItem() then return false end
  local pos = item:getPosition()
  if not pos or pos.x ~= 65535 then
    if modules.game_toast and modules.game_toast.show then
      modules.game_toast.show({ title = 'Sorteio', text = 'Arraste o item da mochila ou do equipamento.', icon = 'warning' })
    end
    return true
  end
  selected = { pos = { x = pos.x, y = pos.y, z = pos.z }, itemId = item:getId(), stackpos = item:getStackPos(),
    count = math.max(1, item:getCount()) }
  refresh()
  return true
end

-- ---------------------------------------------------------------- light sweep do ticket
-- a faixa atravessa em SWEEP_TIME ms a cada SWEEP_EVERY ms (igual ao card Premium do Battle Pass)
local SWEEP_TIME = 900
local SWEEP_EVERY = 3500
local SWEEP_FRAMES = 18 -- quadros sweep_00..17 do generate_raffle.py
local sweepEvent = nil

local function sweepTick()
  if not window or not window:isVisible() then return end
  local sweep = window.ticket.sweep
  local now = g_clock.millis() % SWEEP_EVERY
  if now >= SWEEP_TIME then
    sweep:hide()
    return
  end
  local frame = math.min(SWEEP_FRAMES - 1, math.floor(now / SWEEP_TIME * SWEEP_FRAMES))
  sweep:setImageSource(string.format('/images/game/raffle/sweep_%02d', frame))
  sweep:show()
end

local function startSweep()
  if not sweepEvent then
    sweepEvent = cycleEvent(sweepTick, 30)
  end
end

local function stopSweep()
  removeEvent(sweepEvent)
  sweepEvent = nil
end

-- ---------------------------------------------------------------- janela

local function onData(protocol, opcode, payload)
  if type(payload) ~= 'table' then return end
  if payload.action == 'data' then
    data = payload
    receivedAt = g_clock.seconds()
    refreshPending = false
    refresh()
  elseif payload.action == 'created' then
    selected = nil
  end
end

function show()
  if not g_game.isOnline() then return end
  window:show()
  window:raise()
  window:focus()
  if topButton then topButton:setOn(true) end
  startSweep()
  refresh()
  send('open')
end

function hide()
  stopSweep()
  if window then
    window.infoPanel:hide()
    window:hide()
  end
  if topButton then topButton:setOn(false) end
end

function toggle()
  if window:isVisible() then hide() else show() end
end

local function onGameEnd()
  hide()
  data = nil
  selected = nil
end

function init()
  window = g_ui.displayUI('raffle')
  window:hide()
  window.onEscape = function()
    if window.infoPanel:isVisible() then
      window.infoPanel:hide()
    else
      hide()
    end
  end
  window.ticket.slot.onDrop = onDropItem
  window.ticket.slot.onHoverChange = onSlotHover
  local edit = window.footer.stepper.amount
  edit:setText('1')
  edit.onTextChange = function(self, text)
    local digits = text:gsub('%D', ''):sub(1, 5)
    if digits ~= text then
      self:setText(digits)
      return
    end
    local raffle = current()
    if raffle and not (raffle.mine or raffle.sameAccount) then updateBuy(raffle) end
  end
  edit.onKeyPress = function(self, keyCode)
    if keyCode == KeyEnter then mainAction() return true end
    return false
  end
  -- texto e cursor centralizados na vertical (o UITextEdit desenha o cursor em top + padding-top)
  edit:setPaddingTop(math.floor((edit:getHeight() - 16) / 2))
  topButton = modules.client_topmenu.addRightGameToggleButton('raffleButton', 'Sorteio',
    '/images/topbuttons/raffle', toggle, false, 16)
  topButton:setOn(false)
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onData)
  connect(g_game, { onGameEnd = onGameEnd })
  tickEvent = scheduleEvent(tick, 1000)
end

function terminate()
  stopSweep()
  removeEvent(tickEvent)
  tickEvent = nil
  disconnect(g_game, { onGameEnd = onGameEnd })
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
