-- Sorteio: só interface, numa janela pequena. Um sorteio por vez no servidor:
--   * com sorteio aberto: o item, os tickets vendidos, os seus tickets e o botão de comprar (com a quantidade)
--   * sem sorteio aberto: o quadrado recebe o item arrastado da mochila e o botão cria o sorteio (paga a taxa)
-- Preço do ticket, duração, taxa e o sorteio em si ficam no servidor (server/data/scripts/creaturescripts/raffle.lua),
-- que responde sempre com o estado inteiro.

local OPCODE = 226
local REFRESH_AFTER_END = 12 -- s depois do fim do sorteio para pedir o estado de novo (o servidor confere a cada 10s)

local window = nil
local topButton = nil
local data = nil
local receivedAt = 0 -- g_clock.seconds() do último estado
local tickEvent = nil
local refreshPending = false
local selected = nil -- item escolhido para criar o sorteio: {pos, itemId, stackpos, count}
local fillRanking -- definida mais abaixo (o refresh atualiza o ranking aberto)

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
  if seconds <= 0 then return 'Sorteando...' end
  local h, m = math.floor(seconds / 3600), math.floor(seconds % 3600 / 60)
  if h > 0 then return string.format('Termina em %dh %02dmin', h, m) end
  if m > 0 then return string.format('Termina em %dmin %02ds', m, seconds % 60) end
  return string.format('Termina em %ds', seconds)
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
  return tonumber(window.amountRow.amount:getText()) or 0
end

-- quadrado do item: Pokémon (esfera cheia) mostra a criatura, o resto o item
local function setSlot(raffle)
  local slot = window.slot
  local isPokemon = raffle and (raffle.lookType or 0) > 0
  slot.creature:setVisible(isPokemon and true or false)
  slot.item:setVisible(not isPokemon)
  if isPokemon then
    slot.creature:setOutfit({ type = raffle.lookType })
    if OutfitCenter and OutfitCenter.apply then OutfitCenter.apply(slot.creature, raffle.lookType) end
  elseif raffle then
    slot.item:setItem(Item.create(raffle.clientId, math.max(1, raffle.count or 1)))
  else
    slot.item:setItem(nil)
  end
end

local FULL_HEIGHT = 458 -- altura com a linha da quantidade; o info e o ranking abrem sempre nela

-- a linha da quantidade só existe para quem compra: escondida, ela também deixa de ocupar espaço
local function setAmountRow(visible)
  local row = window.amountRow
  row:setVisible(visible)
  row:setHeight(visible and 36 or 0)
  row:setMarginTop(visible and 10 or 0)
end

-- a janela acaba logo abaixo do rodapé (saldo/resgatar); com o info ou o ranking aberto fica na altura cheia
local function fitHeight()
  if window.infoPanel:isVisible() or window.rankingPanel:isVisible() then
    window:setHeight(FULL_HEIGHT)
    return
  end
  addEvent(function()
    if not window or window:isDestroyed() then return end
    local footer = window.footer
    window:setHeight(footer:getY() + footer:getHeight() + 12 - window:getY())
  end)
end

local function setStat(stat, value, caption)
  stat.value:setText(value)
  stat.caption:setText(caption)
end

local function updateBuyButton(raffle)
  local cfg = config()
  local n = amount()
  local cost = n * raffle.price
  local coins = data.coins or 0
  local button = window.mainButton
  button:setEnabled(n > 0 and cost <= coins)
  if n <= 0 then
    button:setText('Comprar tickets')
  else
    button:setText(string.format('Comprar %s  ·  %s', plural(n, 'ticket', 'tickets'), plural(cost, 'coin', 'coins')))
  end
  if cost > coins then
    button:setTooltip(string.format('Você tem %s.', plural(coins, 'coin', 'coins')))
  else
    button:removeTooltip()
  end
  local mine = raffle.myTickets + n
  local total = raffle.tickets + n
  setStat(window.mineStat, formatNumber(raffle.myTickets),
    raffle.myTickets > 0 and string.format('seus tickets · %s', percent(raffle.myTickets, raffle.tickets)) or 'seus tickets')
  if n > 0 then
    window.mineStat:setTooltip(string.format('Comprando mais %s você fica com %s de chance.', formatNumber(n), percent(mine, total)))
  else
    window.mineStat:removeTooltip()
  end
end

local function showRaffle(raffle)
  setSlot(raffle)
  window.slot:setImageSource('/images/game/pokebuild/slot')
  window.name:setText(raffle.name)
  window.info:setText((raffle.info ~= '' and raffle.info .. '  ·  ' or '') .. 'por ' .. raffle.owner)
  window.subtitle:setText(formatTime(remaining(raffle)))
  setStat(window.totalStat, formatNumber(raffle.tickets), 'tickets no sorteio')

  local own = raffle.mine or raffle.sameAccount
  setAmountRow(not own)
  if own then
    window.mainButton:setEnabled(false)
    window.mainButton:setText('Seu sorteio')
    window.mainButton:removeTooltip()
    setStat(window.mineStat, plural(raffle.tickets * raffle.price, 'coin', 'coins'), 'arrecadado')
  else
    updateBuyButton(raffle)
  end
end

local function showCreate()
  local cfg = config()
  window.subtitle:setText('Nenhum sorteio em andamento')
  setAmountRow(false)
  window.slot:setImageSource('/images/game/pokebuild/slot_hover')
  if selected then
    window.slot.creature:setVisible(false)
    window.slot.item:setVisible(true)
    window.slot.item:setItem(Item.create(selected.itemId, selected.count))
    window.name:setText(selected.count > 1 and string.format('%s unidades', formatNumber(selected.count)) or 'Item escolhido')
    window.info:setText('Arraste outro item para trocar.')
  else
    setSlot(nil)
    window.name:setText('Arraste um item para cá')
    window.info:setText('Crie o próximo sorteio com um item da mochila.')
  end
  setStat(window.totalStat, plural(cfg.price, 'coin', 'coins'), 'por ticket')
  setStat(window.mineStat, cfg.hours .. ' horas', 'de duração')
  window.mineStat:removeTooltip()
  local coins = data and data.coins or 0
  window.mainButton:setText(string.format('Criar sorteio  ·  %d coins', cfg.fee))
  window.mainButton:setEnabled(selected ~= nil and coins >= cfg.fee)
  if coins < cfg.fee then
    window.mainButton:setTooltip(string.format('Você precisa de %d coins.', cfg.fee))
  else
    window.mainButton:removeTooltip()
  end
end

local function refresh()
  if not window or not data then return end
  local raffle = current()
  if raffle then showRaffle(raffle) else showCreate() end
  window.footer.balance:setText('Saldo: ' .. plural(data.coins or 0, 'coin', 'coins'))
  window.rankingButton:setEnabled(raffle ~= nil)
  window.rankingButton:setOpacity(raffle and 1 or 0.4)
  if window.rankingPanel:isVisible() then fillRanking() end
  local pending = #(data.pending or {})
  window.footer.claimButton:setVisible(pending > 0)
  window.footer.claimButton:setText(pending > 1 and string.format('Resgatar (%d)', pending) or 'Resgatar prêmio')
  fitHeight()
end

local function updateInfo()
  local cfg = config()
  local example = cfg.price * 100
  local payout = example - math.ceil(example * cfg.cut / 100)
  window.infoPanel.infoText:setText(string.format(
    '• Só existe um sorteio por vez.\n\n' ..
    '• Para criar, arraste um item da mochila para o quadrado e pague %d coins (a taxa não volta). ' ..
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
  window.subtitle:setText(formatTime(left))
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
    window.amountRow.amount:setText('1')
  elseif selected then
    send('create', { pos = selected.pos, itemId = selected.itemId, stackpos = selected.stackpos })
  end
end

function stepAmount(delta)
  window.amountRow.amount:setText(tostring(math.max(1, amount() + delta)))
end

function maxAmount()
  local raffle = current()
  if not raffle then return end
  local max = math.floor((data.coins or 0) / raffle.price)
  max = math.min(max, config().maxBuy or max)
  window.amountRow.amount:setText(tostring(math.max(1, max)))
end

function claim()
  send('claim')
end

function toggleInfo()
  local panel = window.infoPanel
  if panel:isVisible() then
    panel:hide()
  else
    window.rankingPanel:hide()
    updateInfo()
    panel:show()
    panel:raise()
  end
  fitHeight()
end

local function fillRankRow(row, position, name, tickets, total)
  row.position:setText(position > 0 and position .. 'º' or '-')
  row.position:setColor(position == 1 and '#ffcb05' or position == 2 and '#d5d9e3' or position == 3 and '#e8a948' or '#8a91a3')
  row.name:setText(name)
  row.tickets:setText(string.format('%s  ·  %s', plural(tickets, 'ticket', 'tickets'), percent(tickets, total)))
end

fillRanking = function()
  local panel = window.rankingPanel
  panel.list:destroyChildren()
  local raffle = current()
  local rank = data and data.ranking or { top = {}, position = 0, tickets = 0 }
  local total = raffle and raffle.tickets or 0
  panel.rankingSubtitle:setText(raffle and string.format('%s  ·  %s no sorteio', raffle.name,
    plural(total, 'ticket', 'tickets')) or 'Nenhum sorteio em andamento')
  local me = g_game.getCharacterName()
  for i, entry in ipairs(rank.top or {}) do
    local row = g_ui.createWidget('RfRankRow', panel.list)
    fillRankRow(row, i, entry.name, entry.tickets, total)
    row:setOn(entry.name == me)
  end
  panel.rankingEmpty:setVisible(#(rank.top or {}) == 0)
  -- a sua linha fica embaixo quando você não está no top
  local outside = (rank.position or 0) > #(rank.top or {})
  panel.me:setVisible(outside)
  panel.me:setOn(true)
  if outside then
    fillRankRow(panel.me, rank.position, me, rank.tickets, total)
  end
end

function toggleRanking()
  local panel = window.rankingPanel
  if panel:isVisible() then
    panel:hide()
  else
    window.infoPanel:hide()
    fillRanking()
    panel:show()
    panel:raise()
  end
  fitHeight()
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
  refresh()
  send('open')
end

function hide()
  if window then
    window.infoPanel:hide()
    window.rankingPanel:hide()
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
    elseif window.rankingPanel:isVisible() then
      window.rankingPanel:hide()
    else
      hide()
    end
    fitHeight()
  end
  window.slot.onDrop = onDropItem
  window.slot.onHoverChange = onSlotHover
  local edit = window.amountRow.amount
  edit:setText('1')
  edit.onTextChange = function(self, text)
    local digits = text:gsub('%D', ''):sub(1, 5)
    if digits ~= text then
      self:setText(digits)
      return
    end
    local raffle = current()
    if raffle and not (raffle.mine or raffle.sameAccount) then updateBuyButton(raffle) end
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
