-- Login Diário: só interface. Os dias resgatados, a recuperação dos perdidos e a entrega das recompensas são decididos
-- pelo servidor (server/data/scripts/creaturescripts/dailylogin.lua), que responde pelo mesmo opcode.
local OPCODE = 227
local IMAGES = '/images/game/dailylogin/'
local WAIT_TIMEOUT = 5000
local MODAL_REWARDS = 7 -- recompensas mostradas no modal de recuperar; o resto vira "+N"
-- posição (x, y) de cada recompensa dentro do dia, pela quantidade: juntas e sobrepostas (cada uma tem 32x32).
-- Com 2, na diagonal: a primeira em cima à esquerda e a segunda embaixo à direita. Com 3, triângulo: a primeira em
-- cima e as outras duas embaixo, à esquerda e à direita
local CLUSTER = {
  {{0, 0}},
  {{0, 0}, {18, 14}},
  {{11, 0}, {0, 14}, {22, 14}},
}
-- ajuste (x, y) do grupo no meio do dia, medido no print: a diagonal ficava 6px à esquerda e 5px acima dos dias de
-- 1 item (o desenho dos itens não ocupa o quadrado de 32px inteiro)
local CLUSTER_SHIFT = {[2] = {6, 5}}

dailyLoginWindow = nil
local topButton = nil
local info = nil
local waiting = false
local waitEvent = nil
local noticeEvent = nil
local clockEvent = nil
local sweepEvent = nil
local received = 0 -- g_clock.millis() da última info: os relógios descontam o tempo desde então
local recoverDay = nil -- dia clicado no modal de recuperar (nil = todos os perdidos)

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

-- 17d 16h 01m / 5h 03m / 12m
local function formatTime(seconds)
  seconds = math.max(0, seconds)
  local days = math.floor(seconds / 86400)
  local hours = math.floor(seconds % 86400 / 3600)
  local minutes = math.floor(seconds % 3600 / 60)
  if days > 0 then
    return string.format('%dd %02dh %02dm', days, hours, minutes)
  elseif hours > 0 then
    return string.format('%dh %02dm', hours, minutes)
  end
  return string.format('%dm', minutes)
end

local function elapsed()
  return math.floor((g_clock.millis() - received) / 1000)
end

local function plural(count, one, many)
  return count == 1 and one or string.format(many, count)
end

-- mesmo preenchimento das barras do Battle Pass: só refaz quando a largura ou o progresso mudam
local function fillBar(bar)
  local width = bar:getWidth()
  local ratio = bar.ratio or 0
  if bar.filledWidth == width and bar.filledRatio == ratio then
    return
  end
  bar.filledWidth, bar.filledRatio = width, ratio
  bar.fill:setWidth(ratio > 0 and width > 0 and math.min(width, math.max(10, math.floor(width * ratio))) or 0)
end

local function setBar(bar, ratio)
  bar.ratio = math.max(0, math.min(1, ratio))
  if not bar.onGeometryChange then
    bar.onGeometryChange = fillBar
  end
  fillBar(bar)
end

local function setTimeChip(chip, text)
  chip.text:setText(text)
  chip:setWidth(10 + 14 + 6 + chip.text:getTextSize().width + 12)
end

local function setWaiting(value)
  waiting = value
  removeEvent(waitEvent)
  if value then
    waitEvent = scheduleEvent(function()
      waiting = false
    end, WAIT_TIMEOUT)
  end
end

-- contorno preto em textos sobre a arte (igual ao banner do Battle Pass): 8 cópias pretas deslocadas 1px
local OUTLINE = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}}

local function addOutline(label)
  label.outline = {}
  for _, d in ipairs(OUTLINE) do
    local copy = g_ui.createWidget('Label', label:getParent())
    copy:setFont(label:getFont())
    copy:setColor('#000000')
    copy:setTextAutoResize(true)
    copy:setPhantom(true)
    copy:addAnchor(AnchorLeft, label:getId(), AnchorLeft)
    copy:addAnchor(AnchorTop, label:getId(), AnchorTop)
    copy:setMarginLeft(d[1])
    copy:setMarginTop(d[2])
    table.insert(label.outline, copy)
  end
  label:raise()
end

local function setOutlined(label, text)
  label:setText(text)
  for _, copy in ipairs(label.outline or {}) do
    copy:setText(text)
  end
end

-- ---------- estado ----------

-- dias que passaram sem resgate (podem ser recuperados com coins)
local function missedDays()
  local list = {}
  for day = 1, info.today - 1 do
    if not info.rewards[day].claimed then
      list[#list + 1] = day
    end
  end
  return list
end

local function claimedCount()
  local count = 0
  for _, reward in ipairs(info.rewards) do
    if reward.claimed then
      count = count + 1
    end
  end
  return count
end

local function canRecover()
  return info.recoverPrice ~= nil
end

-- "5x Poké Ball" / "2 coins", uma linha por recompensa do dia (até 3)
local function rewardLines(rewards)
  local lines = {}
  for _, reward in ipairs(rewards.items) do
    lines[#lines + 1] = reward.kind == 'coins' and string.format('%s coins', formatNumber(reward.count))
      or string.format('%sx %s', formatNumber(reward.count), reward.name)
  end
  return table.concat(lines, '\n')
end

-- item ou moeda num widget com os filhos item/coin (o dia e o modal de recuperar usam o mesmo formato)
local function setRewardIcon(widget, reward)
  if reward.kind == 'coins' then
    widget.item:hide()
    widget.coin:show()
  else
    widget.coin:hide()
    widget.item:show()
    widget.item:setItemId(reward.clientId)
  end
end

-- ---------- tela ----------

local function refreshClocks()
  if not info then
    return
  end
  local w = dailyLoginWindow
  setTimeChip(w.monthTime, 'Termina em ' .. formatTime(info.month.endsIn - elapsed()))
  if not info.canClaim then
    w.claimButton:setText('Volte em ' .. formatTime(info.nextIn - elapsed()))
  end
end

local function setSlot(slot, day, rewards)
  local today = day == info.today
  local claimable = today and info.canClaim
  local missed = day < info.today and not rewards.claimed
  local recoverable = missed and canRecover()

  slot.day:setText('Dia ' .. day)
  -- de 1 a 3 recompensas juntas no meio do dia, sem quantidade: o tooltip do dia mostra o que cada uma dá
  local count = #rewards.items
  if #slot.items:getChildren() ~= count then
    slot.items:destroyChildren()
    -- guardadas na ordem das recompensas: o raise() abaixo muda a ordem dos filhos
    slot.cells = {}
    for i = 1, count do
      slot.cells[i] = g_ui.createWidget('DlRewardCell', slot.items)
    end
    local width, height = 0, 0
    for i, pos in ipairs(CLUSTER[count] or {}) do
      local cell = slot.cells[i]
      cell:setMarginLeft(pos[1])
      cell:setMarginTop(pos[2])
      width, height = math.max(width, pos[1] + 32), math.max(height, pos[2] + 32)
    end
    slot.items:setSize({width = width, height = height})
    local shift = CLUSTER_SHIFT[count] or {0, 0}
    slot.items:setMarginLeft(shift[1])
    slot.items:setMarginTop(9 + shift[2])
    -- no triângulo, o de cima é desenhado por último: senão a moeda de baixo (32px cheios) o cobre
    if count == 3 then
      slot.cells[1]:raise()
    end
  end
  for i, reward in ipairs(rewards.items) do
    setRewardIcon(slot.cells[i], reward)
  end

  if rewards.highlight then
    slot:setImageSource(IMAGES .. (claimable and 'slot_special_today' or 'slot_special'))
    slot:setImageBorder(0)
  else
    slot:setImageSource(claimable and IMAGES .. 'slot_today' or '/images/game/eggbanner/panel')
    slot:setImageBorder(8)
  end
  slot.day:setColor(claimable and '#ffcb05' or (today and '#f1f3f8' or '#8a91a3'))
  slot:setOpacity((rewards.claimed or day > info.today) and 0.55 or (missed and 0.8 or 1))

  if rewards.claimed then
    slot.status:setImageSource(IMAGES .. 'icon_check')
    slot.status:setImageColor('#4ec9a0')
  elseif missed then
    slot.status:setImageSource(IMAGES .. 'icon_clock')
    slot.status:setImageColor('#ff6b6b')
  elseif day > info.today then
    slot.status:setImageSource(IMAGES .. 'icon_lock')
    slot.status:setImageColor('#aab1c2')
  else
    slot.status:setImageSource('')
  end
  slot.status:setVisible(rewards.claimed or missed or day > info.today)

  local tooltip = string.format('Dia %d · você ganha:\n%s', day, rewardLines(rewards))
  if rewards.claimed then
    tooltip = tooltip .. '\nJá resgatado'
  elseif claimable then
    tooltip = tooltip .. '\nClique para resgatar'
  elseif recoverable then
    tooltip = tooltip .. string.format('\nDia perdido: recupere por %s coins', formatNumber(info.recoverPrice))
  elseif missed then
    tooltip = tooltip .. '\nDia perdido'
  else
    tooltip = tooltip .. '\nLibera no dia ' .. day
  end
  slot:setTooltip(tooltip)

  slot.claimable = claimable
  local clickable = claimable or recoverable
  slot:setChangeCursorImage(clickable)
  slot:setCursor(clickable and 'pointer' or '')
  slot.onClick = (claimable and function() modules.game_dailylogin.claim() end)
    or (recoverable and function() modules.game_dailylogin.openRecover(day) end) or nil
end

local function refreshCalendar()
  local calendar = dailyLoginWindow.calendar
  if #calendar:getChildren() ~= #info.rewards then
    calendar:destroyChildren()
    for _ = 1, #info.rewards do
      g_ui.createWidget('DlDaySlot', calendar)
    end
  end
  for day, rewards in ipairs(info.rewards) do
    setSlot(calendar:getChildByIndex(day), day, rewards)
  end
end

local function refreshBanner()
  local w = dailyLoginWindow
  setOutlined(w.tag, 'LOGIN DIÁRIO · ' .. info.month.year)
  setOutlined(w.monthName, 'Recompensas de ' .. info.month.name)
  local claimed = claimedCount()
  setOutlined(w.progressText, string.format('%d / %d dias', claimed, #info.rewards))
  setOutlined(w.progressLabel, 'Resgatados')
  setBar(w.progressBar, claimed / #info.rewards)
end

local function setHint(text, color)
  local hint = dailyLoginWindow.hint
  hint:setText(text)
  hint:setColor(color or '#8a91a3')
end

local function refreshFooter()
  local w = dailyLoginWindow
  local missed = #missedDays()
  w.claimButton:setEnabled(info.canClaim and not waiting)
  if info.canClaim then
    w.claimButton:setText('Resgatar dia ' .. info.today)
  end
  w.recoverButton:setVisible(canRecover() and missed > 0)
  w.recoverButton:setText(plural(missed, 'Recuperar 1 dia', 'Recuperar %d dias'))
  w.recoverButton:setEnabled(not waiting)

  w.status:setText(info.canClaim and 'A recompensa de hoje está esperando!' or 'Recompensa de hoje resgatada')
  w.status:setColor(info.canClaim and '#ffcb05' or '#4ec9a0')
  if noticeEvent then
    return
  end
  if missed > 0 and canRecover() then
    setHint(string.format('%s · %s coins por dia', plural(missed, '1 dia perdido', '%d dias perdidos'),
      formatNumber(info.recoverPrice)))
  elseif missed > 0 then
    setHint(plural(missed, '1 dia perdido', '%d dias perdidos'))
  else
    setHint('Entre todo dia para não perder nenhuma recompensa')
  end
end

local function setNotice(text, color)
  removeEvent(noticeEvent)
  noticeEvent = nil
  if not text then
    return
  end
  setHint(text, color or '#ff6b6b')
  noticeEvent = scheduleEvent(function()
    noticeEvent = nil
    if dailyLoginWindow and info then
      refreshFooter()
    end
  end, 5000)
end

local function refresh()
  if not info then
    return
  end
  refreshBanner()
  refreshCalendar()
  refreshFooter()
  refreshClocks()
end

-- ---------- light sweep no dia de hoje (igual ao card dourado do Battle Pass) ----------

local SWEEP_TIME = 900
local SWEEP_EVERY = 3500
local SWEEP_FRAMES = 18 -- quadros sweep_00..17 do generate_dailylogin.py

local function sweepTick()
  if not dailyLoginWindow or not dailyLoginWindow:isVisible() or not info then
    return
  end
  local slot = dailyLoginWindow.calendar:getChildByIndex(info.today)
  for _, child in ipairs(dailyLoginWindow.calendar:getChildren()) do
    if child ~= slot then
      child.sweep:hide()
    end
  end
  if not slot then
    return
  end
  local now = g_clock.millis() % SWEEP_EVERY
  if not slot.claimable or now >= SWEEP_TIME then
    slot.sweep:hide()
    return
  end
  local frame = math.min(SWEEP_FRAMES - 1, math.floor(now / SWEEP_TIME * SWEEP_FRAMES))
  slot.sweep:setImageSource(string.format('%ssweep_%02d', IMAGES, frame))
  slot.sweep:show()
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

local function tickClock()
  clockEvent = nil
  if not dailyLoginWindow or not dailyLoginWindow:isVisible() then
    return
  end
  refreshClocks()
  -- virou o dia ou o mês: pede o calendário de novo
  if info and (info.nextIn - elapsed() <= 0) then
    sendAction('open')
  end
  clockEvent = scheduleEvent(tickClock, 30000)
end

-- ---------- recuperar dias perdidos ----------

local function recoverList()
  if recoverDay then
    return {recoverDay}
  end
  return missedDays()
end

local function refreshRecover()
  local m = dailyLoginWindow.overlay.recover
  if not info or not dailyLoginWindow.overlay:isVisible() then
    return
  end
  local days = recoverList()
  local count = #days
  if count == 0 then
    closeModal()
    return
  end
  local cost = count * info.recoverPrice
  local after = info.coins - cost

  m.title:setText(recoverDay and ('Recuperar o dia ' .. recoverDay) or 'Recuperar dias perdidos')
  m.subtitle:setText(plural(count, 'Resgate agora a recompensa do dia que você perdeu',
    'Resgate agora as recompensas dos %d dias que você perdeu'))

  -- todas as recompensas dos dias, em ordem; passando de MODAL_REWARDS, a última vira "+N"
  local list = {}
  for _, day in ipairs(days) do
    for _, reward in ipairs(info.rewards[day].items) do
      list[#list + 1] = {day = day, reward = reward}
    end
  end
  m.rewards:destroyChildren()
  local shown = #list > MODAL_REWARDS and MODAL_REWARDS - 1 or #list
  for i = 1, shown do
    local entry = list[i]
    local mini = g_ui.createWidget('DlMiniReward', m.rewards)
    setRewardIcon(mini, entry.reward)
    mini:setTooltip(string.format('Dia %d\n%s', entry.day, rewardLines({items = {entry.reward}})))
  end
  if shown < #list then
    local more = g_ui.createWidget('DlMiniReward', m.rewards)
    more.item:hide()
    more.more:setText('+' .. (#list - shown))
    more:setTooltip(plural(#list - shown, 'Mais 1 recompensa', 'Mais %d recompensas'))
  end
  local cells = #m.rewards:getChildren()
  m.rewards:setWidth(cells * 44 + (cells - 1) * 6)

  m.total.label:setText('Total a pagar')
  m.total.math:setText(string.format('%s × %s coins', plural(count, '1 dia', '%d dias'), formatNumber(info.recoverPrice)))
  m.total.cost:setText(formatNumber(cost) .. ' coins')
  if after >= 0 then
    m.balance:setText(string.format('Você tem %s coins · sobra %s', formatNumber(info.coins), formatNumber(after)))
    m.balance:setColor('#8a91a3')
  else
    m.balance:setText(string.format('Você tem %s coins · faltam %s', formatNumber(info.coins), formatNumber(-after)))
    m.balance:setColor('#ff6b6b')
  end
  m.confirm:setText('Recuperar')
  m.confirm:setEnabled(after >= 0 and not waiting)
end

function openRecover(day)
  if not info or not canRecover() or #missedDays() == 0 then
    return
  end
  recoverDay = day
  dailyLoginWindow.overlay:show()
  dailyLoginWindow.overlay:raise()
  refreshRecover()
end

function confirmRecover()
  if info and not waiting and sendAction('recover', recoverDay and {day = recoverDay} or {}) then
    setWaiting(true)
    dailyLoginWindow.overlay.recover.confirm:setEnabled(false)
  end
end

function closeModal()
  recoverDay = nil
  if dailyLoginWindow then
    dailyLoginWindow.overlay:hide()
  end
end

function claim()
  if info and info.canClaim and not waiting and sendAction('claim') then
    setWaiting(true)
    dailyLoginWindow.claimButton:setEnabled(false)
  end
end

-- ---------- respostas do servidor ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not dailyLoginWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    setWaiting(false)
    info = data
    received = g_clock.millis()
    if data.message then
      closeModal()
      setNotice(data.message, '#4ec9a0')
    end
    refresh()
    refreshRecover()
  elseif data.action == 'error' then
    setWaiting(false)
    if dailyLoginWindow.overlay:isVisible() then
      refreshRecover()
      local m = dailyLoginWindow.overlay.recover
      m.balance:setText(data.message)
      m.balance:setColor('#ff6b6b')
    else
      setNotice(data.message)
    end
    if info then
      refreshFooter()
    end
  end
end

-- ---------- ciclo de vida ----------

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  dailyLoginWindow = g_ui.displayUI('dailylogin')
  dailyLoginWindow.onEscape = function()
    if dailyLoginWindow.overlay:isVisible() then
      closeModal()
    else
      hide()
    end
  end
  dailyLoginWindow:hide()

  local w = dailyLoginWindow
  w.closeButton:setTooltip('Fechar')
  w.overlay.recover.close:setTooltip('Fechar')
  w.recoverButton:setTooltip('Pagar coins para resgatar os dias que você perdeu')
  addOutline(w.tag)
  addOutline(w.monthName)
  addOutline(w.progressText)
  addOutline(w.progressLabel)
  -- o overlay do modal precisa continuar por cima das cópias criadas agora
  w.overlay:raise()

  topButton = modules.client_topmenu.addRightGameToggleButton('dailyLoginButton', 'Login Diário',
    '/images/topbuttons/dailylogin', toggle, false, 17)
  topButton:setOn(false)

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
  removeEvent(clockEvent)
  stopSweep()
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if dailyLoginWindow then
    dailyLoginWindow:destroy()
    dailyLoginWindow = nil
  end
end

function onGameStart()
  -- outro personagem: o calendário é recriado com os dados dele
  info = nil
  waiting = false
  if dailyLoginWindow then
    dailyLoginWindow.calendar:destroyChildren()
  end
end

function toggle()
  if dailyLoginWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  dailyLoginWindow:show()
  dailyLoginWindow:raise()
  dailyLoginWindow:focus()
  topButton:setOn(true)
  setNotice()
  if not sendAction('open') then
    setNotice('Servidor sem suporte ao Login Diário (extended opcode).')
  end
  removeEvent(clockEvent)
  clockEvent = scheduleEvent(tickClock, 30000)
  startSweep()
end

function hide()
  if not dailyLoginWindow then
    return
  end
  removeEvent(clockEvent)
  clockEvent = nil
  stopSweep()
  closeModal()
  dailyLoginWindow:hide()
  if topButton then
    topButton:setOn(false)
  end
end
