-- Donate Goal: só interface. A meta, as doações (feitas ao servidor, não com as coins da conta), o prazo e a entrega das
-- recompensas são decididos pelo servidor (server/data/scripts/creaturescripts/donategoal.lua), pelo mesmo opcode.
local OPCODE = 228
local WAIT_TIMEOUT = 5000
local POLL = 15000 -- com a janela aberta, pede o progresso de novo (as doações chegam enquanto isso)

-- modal "Como funciona" (botão de informações do banner); %global%, %personal% e %duration% viram os valores da
-- meta aberta, que vêm do servidor (mudou a config, muda aqui)
local HOW_IT_WORKS = {
  'Toda doação ao servidor durante a meta conta para as duas metas',
  'Meta global: %global% somando as doações de todos, em %duration%',
  'Meta pessoal: doe pelo menos %personal% para garantir as recompensas',
  'Batida a meta global, quem bateu a pessoal resgata as recompensas',
}

-- posição (x, y) de cada recompensa dentro do card dourado, pela quantidade (igual ao Login Diário): juntas e
-- sobrepostas. Com 2, na diagonal (a primeira em cima à esquerda); com 3, triângulo com a primeira em cima
local CLUSTER = {
  {{0, 0}},
  {{0, 0}, {18, 14}},
  {{11, 0}, {0, 14}, {22, 14}},
}
-- ajuste (x, y) do grupo no meio do card, medido no Login Diário: o desenho dos itens não ocupa os 32px inteiros
local CLUSTER_SHIFT = {[2] = {6, 5}}

donateGoalWindow = nil
local topButton = nil
local info = nil
local waiting = false
local waitEvent = nil
local noticeEvent = nil
local clockEvent = nil
local pollEvent = nil
local received = 0 -- g_clock.millis() da última info: o relógio desconta o tempo desde então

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

-- 1d 16h 01m / 5h 03m / 12m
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

-- valor em reais (R$ 1 = 1 coin)
local function money(value)
  return 'R$ ' .. formatNumber(value)
end

-- duração da meta: "2 dias" / "1 dia" / "36 horas"
local function durationText(seconds)
  seconds = seconds or 0
  if seconds > 0 and seconds % 86400 == 0 then
    local days = seconds / 86400
    return days == 1 and '1 dia' or string.format('%d dias', days)
  end
  local hours = math.max(1, math.floor(seconds / 3600))
  return hours == 1 and '1 hora' or string.format('%d horas', hours)
end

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

local function refreshClock()
  if not info then
    return
  end
  local goal = info.goal
  local w = donateGoalWindow
  w.timeChip:setVisible(goal ~= nil)
  if not goal then
    return
  end
  local left = goal.endsIn - elapsed()
  if goal.open and left > 0 then
    setTimeChip(w.timeChip, 'Termina em ' .. formatTime(left))
  else
    setTimeChip(w.timeChip, 'Meta encerrada')
  end
end

local function refreshBanner()
  local w = donateGoalWindow
  local goal = info.goal
  setOutlined(w.tag, 'DONATE GOAL')
  if not goal then
    setOutlined(w.title, 'Nenhuma meta no momento')
    setOutlined(w.progressText, '')
    setOutlined(w.progressLabel, '')
    w.progressBar:hide()
    return
  end
  w.progressBar:show()
  setOutlined(w.title, goal.reached and 'Meta batida!' or 'Meta da comunidade')
  setOutlined(w.progressText, string.format('%s / %s', formatNumber(goal.total), formatNumber(goal.target)))
  setOutlined(w.progressLabel, string.format('%d%%', math.min(100, math.floor(goal.total * 100 / goal.target))))
  setBar(w.progressBar, goal.total / goal.target)
end

local function rewardName(reward)
  return reward.kind == 'coins' and 'Coins' or reward.name
end

local function rewardCount(reward)
  return reward.kind == 'coins' and formatNumber(reward.count) or ('x' .. formatNumber(reward.count))
end

-- "1x Master Ball, 10x Ultra Ball e 5 coins"
local function rewardsText(rewards)
  local parts = {}
  for i, reward in ipairs(rewards) do
    parts[i] = reward.kind == 'coins' and (formatNumber(reward.count) .. ' coins')
      or (formatNumber(reward.count) .. 'x ' .. reward.name)
  end
  if #parts <= 1 then
    return parts[1] or ''
  end
  return table.concat(parts, ', ', 1, #parts - 1) .. ' e ' .. parts[#parts]
end

-- as recompensas juntas dentro do card dourado (triângulo com 3, diagonal com 2), cada uma com tooltip; à direita a
-- descrição da meta (a do GM, pelo /goal desc, ou uma automática com os valores e os prêmios)
local function refreshRewards()
  local card = donateGoalWindow.rewardsCard
  local goal = info.goal
  card.title:setText('Recompensas')
  local cluster = card.main.cluster
  cluster:destroyChildren()
  local has = goal ~= nil and #goal.rewards > 0
  for _, id in ipairs({'main', 'aboutTag', 'about'}) do
    card[id]:setVisible(has)
  end
  card.empty:setText(has and '' or 'Aguarde a próxima meta')
  if not has then
    return
  end
  local count = math.min(3, #goal.rewards)
  local cells = {}
  local width, height = 0, 0
  for i = 1, count do
    local reward = goal.rewards[i]
    local cell = g_ui.createWidget('DgClusterCell', cluster)
    setRewardIcon(cell, reward)
    cell:setTooltip(rewardCount(reward) .. ' ' .. rewardName(reward))
    local pos = CLUSTER[count][i]
    cell:setMarginLeft(pos[1])
    cell:setMarginTop(pos[2])
    width, height = math.max(width, pos[1] + 32), math.max(height, pos[2] + 32)
    cells[i] = cell
  end
  cluster:setSize({width = width, height = height})
  local shift = CLUSTER_SHIFT[count] or {0, 0}
  cluster:setMarginLeft(shift[1])
  cluster:setMarginTop(shift[2])
  -- no triângulo, o de cima é desenhado por último: senão a moeda de baixo (32px cheios) o cobre
  if count == 3 then
    cells[1]:raise()
  end

  card.aboutTag:setText('Sobre esta meta')
  local text = goal.description or ''
  if text == '' then
    text = string.format('Junte-se à comunidade para bater %s em doações em %s. Quem doar pelo menos %s ' ..
      'garante %s.', money(goal.target), durationText(goal.duration), money(goal.personal), rewardsText(goal.rewards))
  end
  card.about:setText(text)
end

-- bateu a meta pessoal desta meta
local function personalDone()
  local goal = info.goal
  return goal ~= nil and info.you ~= nil and (info.you.donated or 0) >= goal.personal
end

local function canClaim()
  local goal = info.goal
  return goal ~= nil and goal.reached == true and personalDone() and not info.you.claimed
end

-- selo no card: se o jogador já está apto a resgatar (bateu a meta pessoal) ou quanto falta para ficar
local function refreshEligible()
  local chip = donateGoalWindow.rewardsCard.eligible
  local goal = info.goal
  chip:setVisible(goal ~= nil)
  if not goal then
    return
  end
  local donated = info.you and info.you.donated or 0
  local text, color, icon
  if personalDone() then
    text, color, icon = 'Você está apto a resgatar', '#4ec9a0', 'icon_check'
  elseif donated > 0 then
    text, color, icon = string.format('Doe mais %s para ficar apto', money(goal.personal - donated)), '#aab1c2', 'icon_clock'
  else
    text, color, icon = string.format('Doe %s para ficar apto', money(goal.personal)), '#aab1c2', 'icon_clock'
  end
  chip.text:setText(text)
  chip.text:setColor(color)
  chip.icon:setImageSource('/images/game/donategoal/' .. icon)
  chip.icon:setImageColor(color)
  chip:setWidth(9 + 14 + 6 + chip.text:getTextSize().width + 11)
end

local function refreshInfo()
  local goal = info.goal
  local rows = donateGoalWindow.overlay.info.list:getChildren()
  for i, text in ipairs(HOW_IT_WORKS) do
    text = text:gsub('%%global%%', goal and money(goal.target) or 'R$ X')
    text = text:gsub('%%personal%%', goal and money(goal.personal) or 'R$ X')
    text = text:gsub('%%duration%%', goal and durationText(goal.duration) or 'X dias')
    rows[i].text:setText(text)
  end
end

local function setHint(text, color)
  local hint = donateGoalWindow.hint
  hint:setText(text)
  hint:setColor(color or '#8a91a3')
end

local function refreshFooter()
  local w = donateGoalWindow
  local goal = info.goal
  local you = info.you or {}
  local donated = (you.donated or 0) > 0
  local missing = goal and math.max(0, goal.personal - (you.donated or 0)) or 0
  w.claimButton:setEnabled(canClaim() and not waiting)
  w.claimButton:setText(you.claimed and 'Resgatado' or 'Resgatar')

  local status, color, hint
  local yours = donated and string.format('Você doou %s nesta meta', money(you.donated)) or nil
  if not goal then
    status, color, hint = 'Nenhuma meta aberta', '#8a91a3', 'Fique de olho na próxima meta'
  elseif goal.reached then
    if you.claimed then
      status, color, hint = 'Recompensas resgatadas', '#4ec9a0', 'Obrigado por apoiar o servidor!'
    elseif missing == 0 then
      status, color, hint = 'Meta batida! Resgate suas recompensas', '#ffcb05', yours
    else
      status, color = 'Meta global batida!', '#4ec9a0'
      hint = goal.open and string.format('Doe mais %s antes do fim para também ganhar', money(missing))
        or 'Só quem bateu a meta pessoal resgata'
    end
  elseif goal.failed or not goal.open then
    status, color, hint = 'A meta não foi batida', '#ff6b6b', 'Fique de olho na próxima meta'
  else
    status, color = string.format('Faltam %s para a meta global', formatNumber(goal.target - goal.total)), '#f1f3f8'
    if missing == 0 then
      hint = 'Sua meta pessoal está batida: é só esperar a global'
    elseif donated then
      hint = string.format('Faltam %s para a sua meta pessoal', money(missing))
    else
      hint = string.format('Doe %s ao servidor para participar', money(goal.personal))
    end
  end
  w.status:setText(status)
  w.status:setColor(color)
  if not noticeEvent then
    setHint(hint)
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
    if donateGoalWindow and info then
      refreshFooter()
    end
  end, 5000)
end

local function refresh()
  if not info then
    return
  end
  refreshBanner()
  refreshRewards()
  refreshEligible()
  refreshInfo()
  refreshFooter()
  refreshClock()
end

local function tickClock()
  clockEvent = nil
  if not donateGoalWindow or not donateGoalWindow:isVisible() then
    return
  end
  refreshClock()
  clockEvent = scheduleEvent(tickClock, 30000)
end

local function poll()
  pollEvent = nil
  if not donateGoalWindow or not donateGoalWindow:isVisible() then
    return
  end
  if not waiting then
    sendAction('open')
  end
  pollEvent = scheduleEvent(poll, POLL)
end

function openInfo()
  local overlay = donateGoalWindow.overlay
  overlay:show()
  overlay:raise()
end

function closeInfo()
  if donateGoalWindow then
    donateGoalWindow.overlay:hide()
  end
end

function claim()
  if info and canClaim() and not waiting and sendAction('claim') then
    setWaiting(true)
    donateGoalWindow.claimButton:setEnabled(false)
  end
end

-- ---------- respostas do servidor ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not donateGoalWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    setWaiting(false)
    info = data
    received = g_clock.millis()
    if data.message then
      setNotice(data.message, '#4ec9a0')
    end
    refresh()
  elseif data.action == 'error' then
    setWaiting(false)
    setNotice(data.message)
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

  donateGoalWindow = g_ui.displayUI('donategoal')
  donateGoalWindow.onEscape = function()
    if donateGoalWindow.overlay:isVisible() then
      closeInfo()
    else
      hide()
    end
  end
  donateGoalWindow:hide()

  local w = donateGoalWindow
  w.closeButton:setTooltip('Fechar')
  w.infoButton:setTooltip('Como funciona')
  local modal = w.overlay.info
  modal.title:setText('Como funciona')
  modal.subtitle:setText('Meta da comunidade com recompensas para quem doar')
  modal.close:setTooltip('Fechar')
  for _ = 1, #HOW_IT_WORKS do
    g_ui.createWidget('DgInfoRow', modal.list)
  end
  addOutline(w.tag)
  addOutline(w.title)
  addOutline(w.progressText)
  addOutline(w.progressLabel)
  -- o overlay do modal precisa continuar por cima das cópias criadas agora
  w.overlay:raise()

  topButton = modules.client_topmenu.addRightGameToggleButton('donateGoalButton', 'Donate Goal',
    '/images/topbuttons/donategoal', toggle, false, 18)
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
  removeEvent(pollEvent)
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if donateGoalWindow then
    donateGoalWindow:destroy()
    -- posição (x, y) de cada recompensa dentro do card dourado, pela quantidade (igual ao Login Diário): juntas e
-- sobrepostas. Com 2, na diagonal (a primeira em cima à esquerda); com 3, triângulo com a primeira em cima
local CLUSTER = {
  {{0, 0}},
  {{0, 0}, {18, 14}},
  {{11, 0}, {0, 14}, {22, 14}},
}
-- ajuste (x, y) do grupo no meio do card, medido no Login Diário: o desenho dos itens não ocupa os 32px inteiros
local CLUSTER_SHIFT = {[2] = {6, 5}}

donateGoalWindow = nil
  end
end

function onGameStart()
  info = nil
  waiting = false
end

function toggle()
  if donateGoalWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  donateGoalWindow:show()
  donateGoalWindow:raise()
  donateGoalWindow:focus()
  topButton:setOn(true)
  setNotice()
  if not sendAction('open') then
    setNotice('Servidor sem suporte ao Donate Goal (extended opcode).')
  end
  removeEvent(clockEvent)
  clockEvent = scheduleEvent(tickClock, 30000)
  removeEvent(pollEvent)
  pollEvent = scheduleEvent(poll, POLL)
end

function hide()
  if not donateGoalWindow then
    return
  end
  removeEvent(clockEvent)
  clockEvent = nil
  removeEvent(pollEvent)
  pollEvent = nil
  closeInfo()
  donateGoalWindow:hide()
  if topButton then
    topButton:setOn(false)
  end
end
