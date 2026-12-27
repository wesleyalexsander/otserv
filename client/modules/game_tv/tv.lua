-- TV ao vivo: front-end do Spectate. A lógica dos canais fica no servidor (server/data/scripts/spectate, C++ em src/spectate).
--   * câmera (item): a janela "Transmitir" pede título e senha opcional; no ar mostra o canal, o tempo e quem assiste
--   * televisão (item fixo no mapa): a janela "TV ao vivo" lista os canais com filtro Todos / Sem senha / Com senha e
--     busca por título ou jogador; canal com senha abre o pedido de senha antes de assistir
--   * assistindo: o personagem fica escondido e a câmera do mapa segue quem transmite (o servidor leva o fantasma junto);
--     o painel em cima do mapa mostra o canal com os botões Canais e Sair. Transmitindo, o mesmo painel mostra o canal
--     no ar com Canal e Encerrar

local OPCODE = 232
local LIST_REFRESH = 10 -- s entre atualizações da lista com a janela aberta
local FILTER_TEXT = { all = 'Todos', open = 'Sem senha', locked = 'Com senha' }

local window = nil
local setupWindow = nil
local hud = nil
local channels = {}
local filter = 'all'
local timeOffset = 0 -- os.time() do servidor menos o local
local pending = nil -- canal esperando a senha
local watching = nil -- {id, title, name, viewers, started}
local live = nil -- {title, locked, viewers, started}
local followEvent = nil
local tickEvent = nil
local listAge = 0
local limits = { title = 32, password = 16 }

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

local function syncClock(now)
  if now then timeOffset = now - os.time() end
end

local function elapsed(started)
  return math.max(0, os.time() + timeOffset - (started or 0))
end

local function formatDuration(seconds)
  local m = math.floor(seconds / 60)
  if m < 1 then return 'agora' end
  if m < 60 then return m .. ' min' end
  return string.format('%dh %02dmin', math.floor(m / 60), m % 60)
end

local function formatClock(seconds)
  local h, m, s = math.floor(seconds / 3600), math.floor(seconds % 3600 / 60), seconds % 60
  if h > 0 then return string.format('%d:%02d:%02d', h, m, s) end
  return string.format('%02d:%02d', m, s)
end

-- o UITextEdit guarda o texto na codificação da fonte (Latin-1); o servidor e os outros textos usam UTF-8
local function isUtf8(text)
  local i, n = 1, #text
  while i <= n do
    local c = text:byte(i)
    local len = c < 0x80 and 1 or (c >= 0xC2 and c <= 0xDF) and 2 or (c >= 0xE0 and c <= 0xEF) and 3 or 0
    if len == 0 then return false end
    for k = 1, len - 1 do
      local b = text:byte(i + k)
      if not b or b < 0x80 or b > 0xBF then return false end
    end
    i = i + len
  end
  return true
end

local function editText(edit)
  local text = edit:getText()
  if isUtf8(text) then return text end
  return (text:gsub('[\128-\255]', function(c)
    local b = c:byte()
    return string.char(0xC0 + math.floor(b / 64), 0x80 + b % 64)
  end))
end

local function plural(n, one, many)
  return n .. ' ' .. (n == 1 and one or many)
end

-- texto e cursor centralizados na vertical (o UITextEdit desenha o cursor em top + padding-top)
-- os filhos ancoram na área de padding: o texto de exemplo fica no topo dela (onde o texto digitado é desenhado) e o
-- ícone volta para o centro do campo inteiro
local function centerEdit(edit)
  local text = edit:getText()
  edit:setText('0')
  local lineHeight = edit:getTextSize().height
  local paddingTop = math.floor((edit:getHeight() - lineHeight) / 2)
  edit:setPaddingTop(paddingTop)
  edit:setText(text)
  if edit.placeholder then edit.placeholder:setHeight(lineHeight) end
  if edit.icon then
    edit.icon:setMarginTop(math.floor((edit:getHeight() - edit.icon:getHeight()) / 2) - paddingTop)
  end
end

local function bindPlaceholder(edit, onChange)
  edit.onTextChange = function(widget, text)
    widget.placeholder:setVisible(text == '')
    if onChange then onChange(widget, text) end
  end
end

-- ---------- painel em cima do mapa ----------

-- no alto do mapa, abaixo do menu do topo, da barra de golpes (se estiver no alto), do boss e das instâncias
local function placeHud()
  local parent = hud:getParent()
  local top = parent:getY()
  local topMenu = modules.client_topmenu and modules.client_topmenu.getTopMenu and modules.client_topmenu.getTopMenu()
  if topMenu and topMenu:isVisible() then
    top = math.max(top, topMenu:getY() + topMenu:getHeight())
  end
  local pokemonBar = parent:getChildById('pokemonBar')
  if pokemonBar and pokemonBar:isVisible() and pokemonBar:getY() < top + 120 then
    top = math.max(top, pokemonBar:getY() + pokemonBar:getHeight())
  end
  for _, id in ipairs({ 'bossBar', 'instanceHud' }) do
    local widget = parent:getChildById(id)
    if widget and widget:isVisible() then
      top = math.max(top, widget:getY() + widget:getHeight())
    end
  end
  hud:setMarginTop(top - parent:getY() + 8)
end

local function refreshHud()
  if not hud then return end
  hud.eye:setVisible(not (watching and watching.private))
  if watching and watching.private then
    -- /spec do GM: sem canal, ninguém sabe que está sendo assistido
    hud.state:setText('SPEC')
    hud.title:setText(watching.name)
    hud.info:setText(string.format('Lv %d  ·  invisível para todos  ·  %s', watching.level or 0,
      formatDuration(elapsed(watching.started))))
    hud.info:setMarginLeft(-14)
    hud.primary:setText('Sair')
    hud.primary:setTooltip('Parar de assistir e voltar para onde você estava')
    hud.secondary:setText('Canais')
    hud.secondary:setTooltip('Ver os canais ao vivo')
  elseif watching then
    hud.info:setMarginLeft(6)
    hud.state:setText('ASSISTINDO')
    hud.title:setText(watching.title)
    hud.info:setText(string.format('%d  ·  %s  ·  %s', watching.viewers, watching.name,
      formatDuration(elapsed(watching.started))))
    hud.primary:setText('Sair')
    hud.primary:setTooltip('Parar de assistir e voltar para onde você estava')
    hud.secondary:setText('Canais')
    hud.secondary:setTooltip('Ver os outros canais ao vivo')
  elseif live then
    hud.info:setMarginLeft(6)
    hud.state:setText('AO VIVO')
    hud.title:setText(live.title)
    hud.info:setText(string.format('%s  ·  %s%s', plural(live.viewers, 'assistindo', 'assistindo'),
      formatClock(elapsed(live.started)), live.locked and '  ·  com senha' or ''))
    hud.primary:setText('Encerrar')
    hud.primary:setTooltip('Encerrar a transmissão')
    hud.secondary:setText('Canal')
    hud.secondary:setTooltip('Ver o seu canal')
  else
    hud:hide()
    return
  end
  if not hud:isVisible() then
    hud:show()
    hud:raise()
  end
  placeHud()
end

function hudPrimary()
  if watching then
    send('leave')
  elseif live then
    send('stop')
  end
end

function hudSecondary()
  if watching then
    show()
  elseif live then
    showSetup()
  end
end

-- ---------- câmera seguindo quem transmite ----------

local function followTarget()
  local player = g_game.getLocalPlayer()
  local mapPanel = modules.game_interface.getMapPanel()
  if not watching or not player or not mapPanel then return end
  local creature = g_map.getCreatureById(watching.id)
  if creature and mapPanel:getFollowingCreature() ~= creature then
    mapPanel:followCreature(creature)
  end
  if not player:isHidden() then player:hide() end
end

local function stopFollowing()
  if followEvent then
    removeEvent(followEvent)
    followEvent = nil
  end
  local player = g_game.getLocalPlayer()
  local mapPanel = modules.game_interface.getMapPanel()
  if player then
    player:show()
    if mapPanel then mapPanel:followCreature(player) end
  end
end

local function startFollowing()
  if not followEvent then
    followEvent = cycleEvent(followTarget, 200)
  end
  followTarget()
end

-- ---------- lista de canais ----------

local function matches(channel, query)
  if filter == 'open' and channel.locked then return false end
  if filter == 'locked' and not channel.locked then return false end
  if query == '' then return true end
  return channel.title:lower():find(query, 1, true) or channel.name:lower():find(query, 1, true)
end

local function setOutfit(widget, outfit)
  if not outfit or not outfit.type then
    widget:setOutfit({ type = 128 })
    return
  end
  widget:setOutfit(outfit)
  if OutfitCenter and OutfitCenter.apply then OutfitCenter.apply(widget, outfit.type) end
end

local function renderList()
  if not window then return end
  local counts = { all = #channels, open = 0, locked = 0 }
  for _, channel in ipairs(channels) do
    if channel.locked then counts.locked = counts.locked + 1 else counts.open = counts.open + 1 end
  end
  for key, text in pairs(FILTER_TEXT) do
    local tab = window.tabs[key]
    tab:setText(text .. '  ' .. counts[key])
    tab:setOn(filter == key)
  end
  window.subtitle:setText(counts.all == 1 and '1 canal no ar' or (counts.all .. ' canais no ar'))

  local query = editText(window.search):lower()
  local list = window.list
  list:destroyChildren()
  local shown = 0
  for _, channel in ipairs(channels) do
    if matches(channel, query) then
      shown = shown + 1
      local row = g_ui.createWidget('TvRow', list)
      row.title:setText(channel.title)
      row.info:setText(string.format('%s  ·  Lv %d  ·  %s', channel.name, channel.level,
        formatDuration(elapsed(channel.started))))
      row.viewers:setText(tostring(channel.viewers))
      row.lock:setVisible(channel.locked)
      row.access:setText(channel.locked and 'Com senha' or 'Aberto')
      if not channel.locked then
        row.access:setMarginRight(-14)
      end
      setOutfit(row.slot.outfit, channel.outfit)
      row:setOn(watching ~= nil and watching.id == channel.id)
      row:setTooltip(channel.locked and 'Canal com senha: clique para digitar a senha' or 'Clique para assistir')
      row.onClick = function() modules.game_tv.choose(channel.id) end
    end
  end
  window.empty:setVisible(shown == 0)
  if shown == 0 then
    if #channels == 0 then
      window.empty:setText('Nenhum canal ao vivo agora.\nUse uma câmera para transmitir.')
    else
      window.empty:setText('Nenhum canal com esse filtro.')
    end
  end
end

function setFilter(key)
  filter = key
  renderList()
end

function refresh()
  listAge = 0
  send('list')
end

local function findChannel(id)
  for _, channel in ipairs(channels) do
    if channel.id == id then return channel end
  end
end

function closePassword()
  pending = nil
  if window then
    window.overlay:hide()
    window.overlay.modal.password:setText('')
    window.overlay.modal.error:hide()
  end
end

function confirmPassword()
  if not pending then return end
  local text = editText(window.overlay.modal.password)
  if text == '' then
    window.overlay.modal.error:setText('Digite a senha do canal.')
    window.overlay.modal.error:show()
    return
  end
  send('watch', { id = pending.id, password = text })
end

function choose(id)
  local channel = findChannel(id)
  if not channel then return end
  if watching and watching.id == id then return end
  if channel.locked then
    pending = channel
    local modal = window.overlay.modal
    modal.channel:setText(channel.title .. '  ·  ' .. channel.name)
    modal.password:setText('')
    modal.error:hide()
    window.overlay:show()
    window.overlay:raise()
    modal.password:focus()
  else
    send('watch', { id = id })
  end
end

function show()
  if not g_game.isOnline() then return end
  window:show()
  window:raise()
  window:focus()
  renderList()
end

function hide()
  closePassword()
  if window then window:hide() end
end

-- ---------- câmera (transmitir) ----------

local function refreshSetup()
  if not setupWindow then return end
  local form, panel = setupWindow.form, setupWindow.live
  form:setVisible(live == nil)
  panel:setVisible(live ~= nil)
  if live then
    setupWindow:setHeight(300)
    panel.title:setText(live.title)
    panel.time:setText(formatClock(elapsed(live.started)))
    panel.viewers.icon:setImageSource('/images/game/tv/icon_eye')
    panel.viewers.value:setText(tostring(live.viewers))
    panel.viewers.unit:setText('assistindo')
    panel.access.icon:setImageSource('/images/game/battlepass/icon_lock')
    panel.access.icon:setVisible(live.locked)
    panel.access.value:setText(live.locked and 'Com senha' or 'Aberto')
    panel.access.value:setMarginLeft(live.locked and 6 or -12)
    panel.access.unit:setText('')
    for _, chip in ipairs({ panel.viewers, panel.access }) do
      chip:setWidth(chip.value:getX() - chip:getX() + chip.value:getWidth() + chip.unit:getWidth() + 18)
    end
  else
    setupWindow:setHeight(330)
    local _, letters = editText(form.title):gsub('[^\128-\191]', '')
    form.counter:setText(string.format('%d/%d', letters, limits.title))
    form.start:setEnabled(editText(form.title):gsub('%s', '') ~= '')
  end
end

function showSetup()
  if not g_game.isOnline() then return end
  setupWindow:show()
  setupWindow:raise()
  setupWindow:focus()
  refreshSetup()
  -- largura dos chips depende do layout pronto
  addEvent(refreshSetup)
  if not live then setupWindow.form.title:focus() end
end

function hideSetup()
  if setupWindow then setupWindow:hide() end
end

function startBroadcast()
  local form = setupWindow.form
  send('start', { title = editText(form.title), password = editText(form.password) })
end

function stopBroadcast()
  send('stop')
end

-- ---------- servidor ----------

local function onData(protocol, opcode, payload)
  if type(payload) ~= 'table' then return end
  syncClock(payload.now)
  local action = payload.action
  if action == 'list' then
    channels = payload.channels or {}
    listAge = 0
    if payload.open then show() else renderList() end
  elseif action == 'setup' then
    limits.title = payload.titleMax or limits.title
    limits.password = payload.passwordMax or limits.password
    if payload.live then
      live = { title = payload.title, locked = payload.locked, viewers = payload.viewers, started = payload.started }
    else
      live = nil
    end
    showSetup()
    refreshHud()
  elseif action == 'live' then
    live = { title = payload.title, locked = payload.locked, viewers = payload.viewers or 0, started = payload.started }
    setupWindow.form.password:setText('')
    hideSetup()
    refreshSetup()
    refreshHud()
  elseif action == 'liveEnd' then
    live = nil
    refreshSetup()
    refreshHud()
  elseif action == 'watching' then
    watching = { id = payload.id, title = payload.title, name = payload.name, viewers = payload.viewers or 0,
      started = payload.started, private = payload.private, level = payload.level }
    hide()
    startFollowing()
    refreshHud()
  elseif action == 'stopped' then
    watching = nil
    stopFollowing()
    refreshHud()
    renderList()
  elseif action == 'viewers' then
    if watching and not watching.private then watching.viewers = payload.count or 0 end
    if live then live.viewers = payload.count or 0 end
    refreshHud()
    refreshSetup()
  elseif action == 'badPassword' then
    if window and window.overlay:isVisible() then
      local modal = window.overlay.modal
      modal.password:setText('')
      modal.error:setText('Senha incorreta.')
      modal.error:show()
      modal.password:focus()
    end
  end
end

local function tick()
  tickEvent = scheduleEvent(tick, 1000)
  if watching or live then refreshHud() end
  if live and setupWindow and setupWindow:isVisible() then
    setupWindow.live.time:setText(formatClock(elapsed(live.started)))
  end
  if window and window:isVisible() and not window.overlay:isVisible() then
    listAge = listAge + 1
    if listAge >= LIST_REFRESH then refresh() end
  end
end

local function onGameEnd()
  hide()
  hideSetup()
  stopFollowing()
  watching = nil
  live = nil
  channels = {}
  if hud then hud:hide() end
end

function init()
  window = g_ui.displayUI('tv')
  window:hide()
  window.onEscape = function()
    if window.overlay:isVisible() then closePassword() else hide() end
  end
  bindPlaceholder(window.search, function() renderList() end)
  centerEdit(window.search)
  local password = window.overlay.modal.password
  bindPlaceholder(password, function() window.overlay.modal.error:hide() end)
  centerEdit(password)
  password.onKeyPress = function(widget, keyCode)
    if keyCode == KeyEnter then confirmPassword() return true end
    return false
  end

  setupWindow = g_ui.displayUI('setup')
  setupWindow:hide()
  setupWindow.onEscape = hideSetup
  local form = setupWindow.form
  form.hint:setText('Sem senha, qualquer jogador pode assistir pela TV. Com senha, só quem souber.')
  bindPlaceholder(form.title, function() refreshSetup() end)
  bindPlaceholder(form.password)
  centerEdit(form.title)
  centerEdit(form.password)
  local function enter(widget, keyCode)
    if keyCode == KeyEnter then startBroadcast() return true end
    return false
  end
  form.title.onKeyPress = enter
  form.password.onKeyPress = enter

  hud = g_ui.loadUI('hud', modules.game_interface.getMapPanel())

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onData)
  connect(g_game, { onGameEnd = onGameEnd })
  tickEvent = scheduleEvent(tick, 1000)
end

function terminate()
  removeEvent(tickEvent)
  tickEvent = nil
  stopFollowing()
  disconnect(g_game, { onGameEnd = onGameEnd })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  if window then window:destroy() end
  if setupWindow then setupWindow:destroy() end
  if hud then hud:destroy() end
  window, setupWindow, hud = nil, nil, nil
end
