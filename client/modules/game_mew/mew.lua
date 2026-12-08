-- Altar do Mew: só interface. Saldo, meta, doações e bônus são decididos pelo servidor
-- (server/data/scripts/creaturescripts/mew.lua), que responde pelo mesmo opcode.
local OPCODE = 213
local COIN_ICON = '/images/game/mew/coin'
local KK_ICON = '/images/game/gacha/coin'
-- ícones dos chips do cabeçalho no tamanho nativo de cada imagem
local CHIP_COINS = {COIN_ICON, 20}
local CHIP_KK = {KK_ICON, 16}
local WAIT_TIMEOUT = 5000

-- bônus ao completar a meta (modal de info); tag: etiqueta ao lado do título
local BONUSES = {
  {title = 'Fast Spawn', desc = 'Os monstros renascem mais rápido.', icon = 'bolt', color = '#ffb020', tag = '24 horas corridas'},
  {title = 'Daily Mewtwo e World Boss', desc = 'Dobro de chance de New em Daily Mewtwo e 2x World Boss Reward.',
   icon = 'star', color = '#c07bff', tag = 'Fim de semana'},
  {title = '+3 Profit Hunts', desc = 'Mantendo as hunts atuais.', icon = 'target', color = '#4ec9a0'},
}

mewWindow = nil
local mewButton = nil
local info = nil
local waiting = false
local waitEvent = nil
local noticeEvent = nil
local countdownEvent = nil
local bonusEnd = nil -- g_clock.millis() em que os bônus acabam (nil = meta não completada)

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

-- gold em kk com até uma casa (12,5kk); abaixo de 1kk mostra o gold inteiro
local function formatGold(gold, kk)
  if gold < kk then
    return formatNumber(gold) .. ' gp'
  end
  local tenths = math.floor(gold * 10 / kk)
  local s = formatNumber(math.floor(tenths / 10))
  if tenths % 10 > 0 then
    s = s .. ',' .. (tenths % 10)
  end
  return s .. 'kk'
end

-- kk com até uma casa (as doações em coins deixam fração)
local function formatKk(value)
  local tenths = math.floor(value * 10 + 0.5)
  local s = formatNumber(math.floor(tenths / 10))
  if tenths % 10 > 0 then
    s = s .. ',' .. (tenths % 10)
  end
  return s .. 'kk'
end

-- valor em kk mostrado em coins, com até duas casas (1kk = 0,02 coins). Arredonda para baixo, assim o progresso
-- só mostra 70 com a meta completa; up = true arredonda para cima (o que falta nunca aparece como 0)
local function coinNumber(kkValue, up)
  local hundredths = kkValue * 100 / info.kkPerCoin
  hundredths = up and math.ceil(hundredths - 1e-9) or math.floor(hundredths + 1e-9)
  local s = formatNumber(math.floor(hundredths / 100))
  local cents = hundredths % 100
  if cents > 0 then
    s = s .. (string.format(',%02d', cents):gsub('0$', ''))
  end
  return s
end

local function formatCoins(kkValue, up)
  return coinNumber(kkValue, up) .. ' coins'
end

-- contagem regressiva dos bônus: 23:59:59
local function formatCountdown(seconds)
  return string.format('%02d:%02d:%02d', math.floor(seconds / 3600), math.floor(seconds % 3600 / 60), seconds % 60)
end

-- icon = {caminho, tamanho nativo}
local function setChip(chip, icon, caption, value, unit)
  chip.icon:setImageSource(icon[1])
  chip.icon:setSize({width = icon[2], height = icon[2]})
  chip:setTooltip(caption)
  chip.value:setText(value)
  chip.unit:setText(unit or '')
  -- ícone + número + unidade centralizados no chip, com largura mínima para números curtos
  local content = icon[2] + 7 + chip.value:getTextSize().width + (unit and (4 + chip.unit:getTextSize().width) or 0)
  local width = math.max(72, content + 26)
  chip:setWidth(width)
  chip.icon:setMarginLeft(math.floor((width - content) / 2))
end

-- saldo de gold do chip: número e unidade separados (12,5 + KK, ou 900 + GP abaixo de 1kk)
local function goldParts(gold, kk)
  local text = formatGold(gold, kk)
  local number, unit = text:match('^(.-)%s*(%a+)$')
  return number, unit:upper()
end

local function setBar(bar, ratio)
  ratio = math.max(0, math.min(1, ratio))
  local width = bar:getWidth()
  if width <= 0 then
    -- ainda sem layout: tenta de novo no próximo quadro
    addEvent(function() if not bar:isDestroyed() then setBar(bar, ratio) end end)
    return
  end
  bar.fill:setWidth(ratio > 0 and math.max(10, math.floor(width * ratio)) or 0)
end

local function setNotice(text, color)
  removeEvent(noticeEvent)
  mewWindow.notice:setText(text or '')
  mewWindow.notice:setColor(color or '#ff6b6b')
  if text then
    noticeEvent = scheduleEvent(function() mewWindow.notice:setText('') end, 5000)
  end
end

-- segundos de bônus que faltam; conta pelo relógio do client a partir do que o servidor mandou
local function remaining()
  if not bonusEnd then
    return 0
  end
  return math.max(0, math.ceil((bonusEnd - g_clock.millis()) / 1000))
end

local function active()
  return remaining() > 0
end

-- ---------- tela ----------

local MAX_DIGITS = 6
local currency = 'kks'

local function balanceOf(kind)
  return kind == 'kks' and math.floor(info.balance.gold / info.kk) or info.balance.coins
end

-- quanto da moeda ainda cabe na meta (coin não se divide: arredonda para cima)
local function missingIn(kind)
  local missing = info.goal - info.progress
  return kind == 'kks' and missing or math.ceil(missing / info.kkPerCoin)
end

local function maxAmount(kind)
  return math.max(0, math.min(balanceOf(kind), missingIn(kind)))
end

local function canDonate()
  return info and not waiting and not active() and info.progress < info.goal
end

local function coinsText(amount)
  return formatNumber(amount) .. ' coins'
end

local function amountText(kind, amount)
  return kind == 'kks' and (formatNumber(amount) .. 'kk') or coinsText(amount)
end

local function refreshDonate()
  local m = mewWindow.overlay.donate
  if not info then
    return
  end
  m.kks:setOn(currency == 'kks')
  m.coins:setOn(currency == 'coins')
  m.kks.balance:setText('Na mochila: ' .. formatGold(info.balance.gold, info.kk))
  m.coins.balance:setText('Na conta: ' .. coinsText(info.balance.coins))

  local amount = tonumber(m.amount:getText()) or 0
  local value = currency == 'kks' and amount or amount * info.kkPerCoin
  local ok = canDonate() and amount > 0
  if not canDonate() then
    m.summary:setText(active() and 'A meta já foi completada.' or 'Aguarde...')
    m.summary:setColor('#8a91a3')
  elseif amount <= 0 then
    m.summary:setText(currency == 'kks' and 'Digite quantos kks quer doar.'
      or string.format('Digite quantas coins quer doar (1 coin = %s).', formatKk(info.kkPerCoin)))
    m.summary:setColor('#8a91a3')
  elseif amount > balanceOf(currency) then
    m.summary:setText(currency == 'kks' and 'Você não tem isso na mochila.' or 'Você não tem tantas coins.')
    m.summary:setColor('#ff6b6b')
    ok = false
  elseif amount > missingIn(currency) then
    m.summary:setText(string.format('Faltam só %s para a meta.', amountText(currency, missingIn(currency))))
    m.summary:setColor('#ff6b6b')
    ok = false
  else
    local percent = math.floor(value / info.goal * 1000) / 10
    m.summary:setText(string.format('Vale %s na meta (%s%%).', formatCoins(value), (tostring(percent):gsub("%.", ","))))
    m.summary:setColor('#4ec9a0')
  end
  m.confirm:setEnabled(ok)
  m.confirm:setText(ok and ('Doar ' .. amountText(currency, amount)) or 'Confirmar')
end

local function updateButtons()
  mewWindow.donateButton:setEnabled(canDonate() and true or false)
  refreshDonate()
end

local function refreshGoal()
  local goal = mewWindow.goal
  goal.bar.value:setText(string.format('%s / %s', coinNumber(info.progress), coinNumber(info.goal)))
  setBar(goal.bar.bar, info.progress / info.goal)
  -- arredonda para baixo: só mostra 100% com a meta completa
  goal.bar.percent:setText(math.min(100, math.floor(info.progress / info.goal * 100)) .. '%')
  if active() then
    goal.bar.label:setText('Meta completa! Bônus ativos')
    goal.status:setText('Termina em ' .. formatCountdown(remaining()))
    goal.status:setFont('gacha-bold')
    goal.status:setColor('#4ec9a0')
  else
    goal.bar.label:setText('Pague com kks ou coins')
    goal.status:setFont('gacha-small')
    goal.status:setText(string.format('Faltam %s · 1 coin = %s', formatCoins(info.goal - info.progress, true),
      formatKk(info.kkPerCoin)))
    goal.status:setColor('#8a91a3')
  end
end

local function stopCountdown()
  removeEvent(countdownEvent)
  countdownEvent = nil
end

-- atualiza o relógio a cada segundo enquanto a janela está aberta; no zero o servidor recomeça a meta
local function tickCountdown()
  countdownEvent = nil
  if not mewWindow or not mewWindow:isVisible() or not info then
    return
  end
  refreshGoal()
  if active() then
    countdownEvent = scheduleEvent(tickCountdown, 1000)
  else
    bonusEnd = nil
    updateButtons()
    sendAction('open')
  end
end

local function onInfo(data)
  info = data
  local left = info.activeUntil - info.now
  bonusEnd = left > 0 and (g_clock.millis() + left * 1000) or nil
  stopCountdown()
  if bonusEnd then
    countdownEvent = scheduleEvent(tickCountdown, 1000)
  end
  setChip(mewWindow.header.coinsChip, CHIP_COINS, 'Suas coins', formatNumber(info.balance.coins), 'Coins')
  local gold, unit = goldParts(info.balance.gold, info.kk)
  setChip(mewWindow.header.kksChip, CHIP_KK, 'Seus kks na mochila', gold, unit)
  refreshGoal()
  updateButtons()
end

local function showModal(name)
  local overlay = mewWindow.overlay
  overlay.info:hide()
  overlay.donate:hide()
  overlay.ranking:hide()
  overlay:show()
  overlay:raise()
  overlay[name]:show()
end

function openInfo()
  showModal('info')
  -- a descrição quebra linha: a altura de cada card segue a dela depois do layout
  addEvent(function()
    if mewWindow then
      for _, card in ipairs(mewWindow.overlay.info.rows:getChildren()) do
        card:setHeight(math.max(58, 10 + card.title:getHeight() + 2 + card.desc:getHeight() + 10))
      end
    end
  end)
end

function openDonate()
  if not canDonate() then
    return
  end
  local m = mewWindow.overlay.donate
  m.amount:setText('')
  showModal('donate')
  m.amount:focus()
  refreshDonate()
end

function selectCurrency(kind)
  currency = kind
  mewWindow.overlay.donate.amount:setText('')
  mewWindow.overlay.donate.amount:focus()
  refreshDonate()
end

function fillMax()
  if info then
    local max = maxAmount(currency)
    mewWindow.overlay.donate.amount:setText(max > 0 and tostring(max) or '')
  end
end

function confirmDonate()
  local m = mewWindow.overlay.donate
  local amount = tonumber(m.amount:getText())
  if not m.confirm:isEnabled() or not amount then
    return
  end
  if sendAction('donate', {currency = currency, amount = amount}) then
    waiting = true
    updateButtons()
    removeEvent(waitEvent)
    waitEvent = scheduleEvent(function()
      waiting = false
      updateButtons()
    end, WAIT_TIMEOUT)
  end
end

local MEDALS = {'#ffcb05', '#c3c7d0', '#d08a4e'} -- ouro, prata e bronze
local PODIUM = {'first', 'second', 'third'}

local function setPodium(card, place, entry)
  local color = MEDALS[place]
  card.medal:setText(tostring(place))
  card.medal:setImageColor(color .. (entry and '' or '40'))
  card.medal:setColor(entry and '#161923' or '#8a91a3')
  card.crown:setVisible(place == 1 and entry ~= nil)
  card.name:setText(entry and entry.name or '-')
  card.name:setColor(entry and '#f1f3f8' or '#6f7689')
  card.value:setText(entry and coinNumber(entry.value) or '')
  card.coin:setVisible(entry ~= nil)
end

-- sua linha: medalha com a posição, seu nome com a etiqueta "Você", o total e quanto falta para subir
local function setMe(me)
  local row = mewWindow.overlay.ranking.me
  local player = g_game.getLocalPlayer()
  local position = me and me.position or 0
  local color = MEDALS[position]
  row.medal:setText(position > 0 and tostring(position) or '-')
  row.medal:setImageColor(color or '#2c3242')
  row.medal:setColor(color and '#161923' or '#aab1c2')
  row.name:setText(player and player:getName() or 'Você')
  row.tag:setText('Você')
  row.tag:setWidth(row.tag:getTextSize().width + 12)
  row.value:setText(me and coinNumber(me.value or 0) or '')
  row.coin:setVisible(me ~= nil)

  local hint, hintColor = '', '#8a91a3'
  if not me then
    hint = 'Carregando...'
  elseif position == 1 then
    hint, hintColor = 'Você é o maior doador do altar!', '#ffcb05'
  elseif me.ahead then
    -- empate não passa: precisa de um pouco mais que o da frente
    local missing = me.ahead.value - (me.value or 0) + 1
    hint = string.format('Faltam %s para passar %s (%dº)', formatCoins(missing, true), me.ahead.name, me.ahead.position)
  else
    hint = 'Doe qualquer valor para entrar no ranking'
  end
  row.hint:setText(hint)
  row.hint:setColor(hintColor)
end

local function onRanking(data)
  local m = mewWindow.overlay.ranking
  local top = data.top or {}
  for place, id in ipairs(PODIUM) do
    setPodium(m.podium[id], place, top[place])
  end
  m.rows:destroyChildren()
  for i = 4, #top do
    local row = g_ui.createWidget('MewRankRow', m.rows)
    row.position:setText(i .. 'º')
    row.position:setColor('#8a91a3')
    row.name:setText(top[i].name)
    row.value:setText(coinNumber(top[i].value))
  end
  m.empty:setText(#top == 0 and 'Ninguém doou ainda. Seja o primeiro!' or '')
  setMe(data.me or {position = 0, value = 0})
end

function openRanking()
  if not info then
    return
  end
  local m = mewWindow.overlay.ranking
  for place, id in ipairs(PODIUM) do
    setPodium(m.podium[id], place, nil)
  end
  m.rows:destroyChildren()
  m.empty:setText('Carregando...')
  setMe(nil)
  showModal('ranking')
  sendAction('ranking')
end

function closeModal()
  if mewWindow then
    mewWindow.overlay:hide()
  end
end

-- ---------- respostas do servidor ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not mewWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    waiting = false
    removeEvent(waitEvent)
    onInfo(data)
    if data.message then
      closeModal()
      setNotice(data.message, '#4ec9a0')
    end
  elseif data.action == 'ranking' then
    onRanking(data)
  elseif data.action == 'error' then
    waiting = false
    removeEvent(waitEvent)
    updateButtons()
    if mewWindow.overlay.donate:isVisible() then
      mewWindow.overlay.donate.summary:setText(data.message)
      mewWindow.overlay.donate.summary:setColor('#ff6b6b')
    else
      setNotice(data.message)
    end
  end
end

-- ---------- ciclo de vida ----------

local function applyStaticTexts()
  local header = mewWindow.header
  header.infoButton:setTooltip('Bônus')
  header.closeButton:setTooltip('Fechar')
  setChip(header.coinsChip, CHIP_COINS, 'Suas coins', '-', 'Coins')
  setChip(header.kksChip, CHIP_KK, 'Seus kks na mochila', '-', 'KK')

  local goal = mewWindow.goal
  goal.title:setText('Meta da comunidade')
  goal.bar.label:setText('Pague com kks ou coins')

  mewWindow.donateButton:setText('Doar')
  mewWindow.rankingButton:setText('Ranking')
  mewWindow.rankingButton:setTooltip('Quem mais doou ao altar')

  local ranking = mewWindow.overlay.ranking
  ranking.header.title:setText('Ranking de doações')
  ranking.header.subtitle:setText('Doações desta meta, em coins: zera quando a meta recomeça')

  local donate = mewWindow.overlay.donate
  donate.header.title:setText('Doar para o altar')
  donate.header.subtitle:setText('Escolha a moeda e a quantidade')
  donate.currencyLabel:setText('Moeda')
  -- ícones no tamanho nativo, como nos chips
  donate.kks.icon:setImageSource(KK_ICON)
  donate.kks.icon:setSize({width = 16, height = 16})
  donate.coins.icon:setSize({width = 20, height = 20})
  donate.kks.name:setText('KKs')
  donate.coins.icon:setImageSource(COIN_ICON)
  donate.coins.name:setText('Coins')
  donate.amountLabel:setText('Quantidade')
  donate.maxButton:setText('Máx')
  donate.maxButton:setTooltip('Tudo o que você tem, até completar a meta')
  -- centraliza texto e cursor: padding-top = (altura do campo - altura da linha) / 2
  local edit = donate.amount
  edit:setText('0')
  edit:setPaddingTop(math.floor((edit:getHeight() - edit:getTextSize().height) / 2))
  edit:setText('')
  -- só números, até MAX_DIGITS
  donate.amount.onTextChange = function(widget, text)
    local digits = text:gsub('%D', ''):sub(1, MAX_DIGITS):gsub('^0+', '')
    if digits ~= text then
      widget:setText(digits)
      return
    end
    refreshDonate()
  end
  donate.amount.onKeyPress = function(widget, keyCode)
    if keyCode == KeyEnter then
      confirmDonate()
      return true
    end
    return false
  end

  local modal = mewWindow.overlay.info
  modal.title:setText('Bônus do altar')
  modal.subtitle:setText('Para todos os jogadores quando a meta for completada')
  modal.close:setTooltip('Fechar')
  modal.footer:setText('Quando os bônus acabam, a meta recomeça do zero.')
  for _, bonus in ipairs(BONUSES) do
    local card = g_ui.createWidget('MewBonusCard', modal.rows)
    card.tile:setImageColor(bonus.color .. '33')
    card.glyph:setImageSource('/images/game/mew/icon_' .. bonus.icon)
    card.glyph:setImageColor(bonus.color)
    card.title:setText(bonus.title)
    card.desc:setText(bonus.desc)
    if bonus.tag then
      card.tag:setImageColor(bonus.color .. '2e')
      card.tag:setText(bonus.tag)
      card.tag:setColor(bonus.color)
      card.tag:setWidth(card.tag:getTextSize().width + 16)
    else
      card.tag:hide()
    end
  end
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  mewWindow = g_ui.displayUI('mew')
  mewWindow:hide()
  applyStaticTexts()

  mewButton = modules.client_topmenu.addRightGameToggleButton('mewButton', tr('Altar do Mew'),
    '/images/topbuttons/mew', toggle, false, 11)
  mewButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  removeEvent(noticeEvent)
  removeEvent(waitEvent)
  stopCountdown()
  if mewButton then
    mewButton:destroy()
    mewButton = nil
  end
  if mewWindow then
    mewWindow:destroy()
    mewWindow = nil
  end
end

function onGameStart()
  -- outro personagem: os botões são recriados com a config do servidor
  info = nil
  bonusEnd = nil
  waiting = false
end

function toggle()
  if mewWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  mewWindow:show()
  mewWindow:raise()
  mewWindow:focus()
  mewButton:setOn(true)
  setNotice()
  updateButtons()
  if not sendAction('open') then
    setNotice('Servidor sem suporte ao Altar do Mew (extended opcode).')
  end
end

function hide()
  if not mewWindow then
    return
  end
  closeModal()
  stopCountdown()
  mewWindow:hide()
  if mewButton then
    mewButton:setOn(false)
  end
end

function onEscape()
  if mewWindow.overlay:isVisible() then
    closeModal()
  else
    hide()
  end
end
