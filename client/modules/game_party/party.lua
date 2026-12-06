-- Party: só interface. Membros, líder, convites e XP dividida são decididos pelo servidor
-- (server/data/scripts/creaturescripts/party.lua), que responde pelo mesmo opcode. A party fica salva no servidor:
-- quem desloga continua nela (aparece offline) e ela não se desfaz com 1 jogador só.
-- Botão do topo abre o painel: à esquerda a party (resumo, configurações, sair/desfazer), à direita as abas Membros e
-- Pedidos; sem party, criar party, convites e a lista das parties recrutando. A janela lateral (HUD) mostra a lista
-- compacta para acompanhar no jogo. Os membros online também aparecem no minimapa
-- (bolinha na cor do membro, com o nome no tooltip).
local OPCODE = 215
local IMAGES = '/images/game/party/'
-- cor de cada membro (o servidor guarda o índice; acima disso as cores repetem)
local COLORS = {
  '#4aa3ff', '#ff6b6b', '#4ec9a0', '#ffcb05', '#c07bff', '#ff9f43',
  '#2ee6d6', '#ff7ac6', '#a3e048', '#8c9eff', '#f4a261', '#e9e9e9',
}
local OFFLINE_COLOR = '#8a909c'

partyWindow = nil -- HUD lateral
partyPanel = nil -- painel grande
local partyButton = nil
local lines = {} -- [guid] = linha do membro no painel
local openEvent = nil
local listEvent = nil -- atualiza a lista de recrutamento enquanto o painel está aberto
local LIST_INTERVAL = 5000
local state = nil -- última mensagem "state" do servidor
local live = {} -- [guid] = { x, y, z, hp, mp, level } dos membros online
local rows = {} -- [guid] = linha da janela
local minimapDots = {} -- [guid] = bolinha no minimapa
local updatingShared = false

-- ---------- utilidades ----------

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

-- Texto e cursor no meio do campo: o UITextEdit desenha em top + padding-top (ignora text-align/text-offset).
-- A Poppins (gacha-body) desenha as letras mais para baixo dentro da linha de 14px: sobe 2px (medido no print).
local function centerInput(field)
  field:setPaddingTop(math.max(0, math.floor((field:getHeight() - 14) / 2) - 2))
end

local function colorOf(member)
  return COLORS[(member.color or 0) % #COLORS + 1]
end

local function members()
  return state and state.party and state.party.members or {}
end

local function memberById(guid)
  for _, member in ipairs(members()) do
    if member.id == guid then
      return member
    end
  end
  return nil
end

local function memberByName(name)
  for _, member in ipairs(members()) do
    if member.name:lower() == name:lower() then
      return member
    end
  end
  return nil
end

local function isLeader()
  return state and state.party and state.party.leader == state.me
end

local function fillBar(bar)
  local width = bar:getWidth()
  local ratio = bar.ratio or 0
  if bar.filledWidth == width and bar.filledRatio == ratio then
    return
  end
  bar.filledWidth, bar.filledRatio = width, ratio
  bar.fill:setWidth(width > 0 and math.floor(width * ratio) or 0)
end

-- a largura da barra só é conhecida depois do layout: o preenchimento é refeito a cada mudança de tamanho
local function setBar(bar, percent, color)
  bar.ratio = math.max(0, math.min(100, percent or 0)) / 100
  bar.fill:setBackgroundColor(color)
  if not bar.onGeometryChange then
    bar.onGeometryChange = fillBar
  end
  fillBar(bar)
end

-- ---------- minimapa ----------

local function minimap()
  return modules.game_minimap and modules.game_minimap.minimapWidget
end

local function clearMinimapDots()
  for guid, dot in pairs(minimapDots) do
    dot:destroy()
  end
  minimapDots = {}
end

local function updateMinimapDots()
  local widget = minimap()
  local player = g_game.getLocalPlayer()
  if not widget or not player then
    clearMinimapDots()
    return
  end
  -- logo no onGameStart o mapa ainda não tem posição
  local camera, myPos = widget:getCameraPosition(), player:getPosition()
  if not camera or not myPos then
    return
  end
  local cameraZ = camera.z
  -- a posição do próprio jogador no minimapa também é uma bolinha, na cor dele na party
  if widget.cross then
    local me = state and state.party and memberById(state.me)
    widget.cross:setImageColor(me and colorOf(me) or '#ffffff')
  end
  local seen = {}
  for _, member in ipairs(members()) do
    local pos = live[member.id]
    if member.online and member.id ~= state.me and pos then
      seen[member.id] = true
      local dot = minimapDots[member.id]
      if not dot then
        dot = g_ui.createWidget('PartyMinimapDot', widget)
        minimapDots[member.id] = dot
      end
      dot:setImageColor(colorOf(member))
      dot:setOpacity(pos.z == cameraZ and 1 or 0.55)
      dot:setTooltip(member.name)
      widget:centerInPosition(dot, {x = pos.x, y = pos.y, z = cameraZ})
    end
  end
  for guid, dot in pairs(minimapDots) do
    if not seen[guid] then
      dot:destroy()
      minimapDots[guid] = nil
    end
  end
end

local function updateMapMarkers()
  updateMinimapDots()
end

-- ---------- textos ----------

local function vocationText(member, level)
  local text = 'Nv ' .. tostring(level or member.level or 0)
  if member.vocation and member.vocation ~= '' and member.vocation ~= 'None' then
    text = text .. ' · ' .. member.vocation
  end
  return text
end

-- "agora", "há 5 min", "há 3 h", "há 2 dias"
local function agoText(seconds)
  if not seconds or seconds <= 0 then
    return ''
  end
  if seconds < 60 then
    return 'agora'
  elseif seconds < 3600 then
    return string.format('há %d min', math.floor(seconds / 60))
  elseif seconds < 86400 then
    return string.format('há %d h', math.floor(seconds / 3600))
  end
  local days = math.floor(seconds / 86400)
  return string.format('há %d %s', days, days == 1 and 'dia' or 'dias')
end

local function setChip(chip, icon, color, text)
  chip.icon:setImageSource(icon)
  chip.icon:setImageColor(color)
  chip.text:setText(text)
  chip:setWidth(10 + 14 + 6 + chip.text:getTextSize().width + 12)
end

local function onlineCount()
  local online = 0
  for _, member in ipairs(members()) do
    if member.online then
      online = online + 1
    end
  end
  return online, #members()
end

-- ---------- confirmação ----------

-- modal de confirmação do módulo client_dialogs (o mesmo visual em todo o client)
local function confirm(title, text, yesText, onYes, danger, highlight)
  modules.client_dialogs.confirm({title = title, text = text, confirmText = yesText, danger = danger, onConfirm = onYes,
    highlight = highlight})
end

local function closeConfirm()
  modules.client_dialogs.dismiss()
end

local function promoteMember(id, name)
  confirm(tr('Passar liderança'), tr('%s vai virar o líder da party e você perde as opções de líder. Continuar?', name),
    tr('Passar'), function() sendAction('leader', {id = id}) end, false, name)
end

local function kickMember(id, name)
  confirm(tr('Remover da party'), tr('Remover %s da party?', name), tr('Remover'),
    function() sendAction('kick', {id = id}) end, true, name)
end

local function memberMenu(member, mousePos)
  local menu = g_ui.createWidget('PopupMenu')
  menu:setGameMenu(true)
  if member.id == state.me then
    menu:addOption(tr('Sair da party'), leaveParty)
  else
    menu:addOption(tr('Mensagem para %s', member.name), function() g_game.openPrivateChannel(member.name) end)
    if isLeader() then
      menu:addSeparator()
      menu:addOption(tr('Passar liderança'), function() promoteMember(member.id, member.name) end)
      menu:addOption(tr('Remover da party'), function() kickMember(member.id, member.name) end)
    end
  end
  menu:display(mousePos)
end

-- líder primeiro, depois a ordem de entrada
local function sortedMembers()
  local list = {}
  for _, member in ipairs(members()) do
    if member.leader then
      table.insert(list, 1, member)
    else
      list[#list + 1] = member
    end
  end
  return list
end

-- ---------- painel (janela grande) ----------
-- Coluna da esquerda: a party (nome, descrição, resumo, configurações, sair/desfazer) ou, sem party, criar party e
-- os convites recebidos. Área da direita: abas Membros/Pedidos (na party) ou Parties recrutando (sem party).

local activeTab = 'members'
local refreshMain
-- contagem regressiva de convites e pedidos: { label, expiresAt (g_clock.millis), prefix }
local timers = {}
local timerEvent = nil
local stateAt = 0 -- g_clock.millis() da última mensagem "state"

local function countdownText(ms)
  local seconds = math.max(0, math.ceil(ms / 1000))
  return string.format('%d:%02d', math.floor(seconds / 60), seconds % 60)
end

local function addTimer(label, remaining, prefix)
  if not remaining then
    label:setText('')
    return
  end
  local entry = {label = label, expiresAt = stateAt + remaining * 1000, prefix = prefix or ''}
  timers[#timers + 1] = entry
  label:setText(entry.prefix .. countdownText(entry.expiresAt - g_clock.millis()))
  return entry
end

-- a cada segundo: atualiza os textos; quando algum vence, pede o estado de novo (o servidor já tira o vencido)
local function tickTimers()
  timerEvent = nil
  if not partyPanel or not partyPanel:isVisible() then
    return
  end
  local now, expired = g_clock.millis(), false
  for _, entry in ipairs(timers) do
    if not entry.label:isDestroyed() then
      local left = entry.expiresAt - now
      entry.label:setText(entry.prefix .. countdownText(left))
      if left <= 0 then
        expired = true
      end
    end
  end
  if expired then
    sendAction('open')
  end
  timerEvent = scheduleEvent(tickTimers, 1000)
end


local function setLook(widget, look)
  if look and look.type and look.type > 0 then
    -- sem fundo atrás da skin: o shader tira o contorno preto da arte, que ficava aparente no painel
    widget:setOutfit({type = look.type, head = look.head or 0, body = look.body or 0,
      legs = look.legs or 0, feet = look.feet or 0, addons = look.addons or 0, shader = 'outfit_nooutline'})
    widget:setCenter(true)
    widget:setVisible(true)
  else
    widget:setVisible(false)
  end
end

local function maxMembers()
  return state and state.maxMembers or 12
end

local function isFull()
  return state and state.party and #members() >= maxMembers()
end

local function partyTitle()
  local party = state and state.party
  return party and party.name and party.name ~= '' and party.name or tr('Party')
end

local function leaderName()
  for _, member in ipairs(members()) do
    if member.leader then
      return member.name
    end
  end
  return ''
end

local function updateLine(line, member)
  local online = member.online
  local pos = live[member.id]
  local color = colorOf(member)
  local isMe = member.id == state.me
  line.strip:setBackgroundColor(online and color or '#3a3f4b')
  line.dot:setImageSource(IMAGES .. (online and 'dot' or 'offline'))
  line.dot:setImageColor(online and color or OFFLINE_COLOR)
  setLook(line.portrait.creature, (pos and pos.look) or member.look)
  line.portrait.creature:setOpacity(online and 1 or 0.4)
  -- a própria linha fica destacada: fundo e nick na cor do jogador
  line.highlight:setVisible(isMe)
  line.highlight:setBackgroundColor(color .. '1f')
  line.name:setColor(isMe and color or (online and '#f1f3f8' or OFFLINE_COLOR))
  line.info:setText(vocationText(member, pos and pos.level))
  if online then
    line.status:setText(tr('Online'))
    line.status:setColor('#4ec9a0')
  else
    local ago = agoText(member.lastSeen)
    line.status:setText(ago ~= '' and tr('Offline · %s', ago) or tr('Offline'))
    line.status:setColor(OFFLINE_COLOR)
  end
end

local function fillMembers(list)
  local leader = isLeader()
  for _, member in ipairs(sortedMembers()) do
    local line = g_ui.createWidget('PartyMemberLine', list)
    line.name:setText(member.name)
    line.crown:setVisible(member.leader)
    line.crown:setTooltip(tr('Líder da party'))
    line.crown:setWidth(member.leader and 14 or 0)
    line.crown:setMarginLeft(member.leader and 6 or 0)
    local manage = leader and member.id ~= state.me
    local actions = line.actions
    actions.kick:setVisible(manage)
    actions.promote:setVisible(manage)
    -- sem botões de líder, a coluna das ações some e o resto encosta na direita
    actions:setWidth(manage and 54 or 0)
    actions:setMarginRight(manage and 12 or 4)
    if manage then
      actions.kick.glyph:setImageSource('/images/game/eggbanner/icon_close')
      actions.kick:setTooltip(tr('Remover %s da party', member.name), {highlight = member.name, color = '#f07064'})
      actions.kick.onClick = function() kickMember(member.id, member.name) end
      actions.promote.glyph:setImageSource(IMAGES .. 'crown')
      actions.promote.glyph:setImageColor('#b5bdcf')
      actions.promote.glyph:setSize({width = 14, height = 14})
      actions.promote:setTooltip(tr('Passar liderança para %s', member.name), {highlight = member.name})
      actions.promote.onClick = function() promoteMember(member.id, member.name) end
    end
    line.onMouseRelease = function(widget, mousePos, button)
      if button == MouseRightButton then
        memberMenu(member, mousePos)
        return true
      end
      return false
    end
    lines[member.id] = line
    updateLine(line, member)
  end
end

local function fillRequests(list)
  local full = isFull()
  for _, req in ipairs(state.party.requests or {}) do
    local line = g_ui.createWidget('PartyRequestLine', list)
    setLook(line.portrait.creature, req.look)
    line.portrait.creature:setOpacity(req.online and 1 or 0.4)
    line.name:setText(req.name)
    line.info:setText(vocationText(req, req.level) .. ' ·')
    line.status:setText(req.online and tr('Online') or tr('Offline'))
    line.status:setColor(req.online and '#4ec9a0' or OFFLINE_COLOR)
    addTimer(line.timer, req.remaining, '· ' .. tr('expira em '))
    line.approve:setEnabled(not full)
    line.approve:setTooltip(full and tr('A party está cheia (%d jogadores)', maxMembers()) or '')
    line.approve.onClick = function() sendAction('approve', {id = req.id}) end
    line.reject.onClick = function() sendAction('reject', {id = req.id}) end
  end
  return #(state.party.requests or {})
end

local function matchesSearch(party, query)
  if query == '' then
    return true
  end
  for _, text in ipairs({party.name or '', party.leader or '', party.description or ''}) do
    if text:lower():find(query, 1, true) then
      return true
    end
  end
  return false
end

local function fillRecruiting(list, query)
  local parties = {}
  for _, party in ipairs(state and state.recruiting or {}) do
    if matchesSearch(party, query) then
      parties[#parties + 1] = party
    end
  end
  for _, party in ipairs(parties) do
    local line = g_ui.createWidget('PartyRecruitLine', list)
    line.title:setText(party.name ~= '' and party.name or tr('Party de %s', party.leader))
    line.meta:setText(string.format('%d/%d · %d online', party.size, maxMembers(), party.online))
    local about = party.description ~= '' and party.description or tr('Sem descrição')
    line.description:setText(tr('Líder: %s', party.leader) .. '  ·  ' .. about)
    line.messageButton:setTooltip(party.leaderOnline and tr('Mandar mensagem para %s', party.leader)
      or tr('%s está offline: a mensagem fica no canal privado', party.leader), {highlight = party.leader})
    line.messageButton.onClick = function() g_game.openPrivateChannel(party.leader) end
    if party.requested then
      line.action:setText(tr('Cancelar'))
      line.action:setTooltip(tr('Pedido enviado: esperando o líder'))
      line.action.onClick = function() sendAction('cancelRequest', {id = party.id}) end
    elseif party.full then
      line.action:setText(tr('Cheia'))
      line.action:setEnabled(false)
    else
      line.action:setText(tr('Pedir entrada'))
      line.action:setTooltip(tr('Pedir para entrar na party: o líder aceita ou recusa'))
      line.action.onClick = function()
        line.action:setEnabled(false)
        sendAction('request', {id = party.id})
      end
    end
  end
  return #parties
end

local function setTabs(defs)
  local tabs = partyPanel.main.tabs
  tabs:destroyChildren()
  for _, def in ipairs(defs) do
    local tab = g_ui.createWidget('PartyTab', tabs)
    tab:setText(def.text)
    tab:setWidth(tab:getTextSize().width)
    tab:setOn(def.id == activeTab)
    tab.underline:setVisible(def.id == activeTab)
    tab.onClick = function()
      activeTab = def.id
      refreshMain()
    end
  end
end

local function showEmpty(text, hint)
  local empty = partyPanel.main.emptyHint
  empty:setVisible(true)
  empty.text:setText(text)
  empty.hint:setText(hint)
end

refreshMain = function()
  local main = partyPanel.main
  local list = main.list
  list:destroyChildren()
  lines = {}
  -- os contadores da coluna (convites) são refeitos no refreshSide, que roda antes
  local kept = {}
  for _, entry in ipairs(timers) do
    if not entry.label:isDestroyed() and entry.side then
      kept[#kept + 1] = entry
    end
  end
  timers = kept
  main.emptyHint:setVisible(false)
  local inParty = state and state.party
  local leader = isLeader()
  if inParty then
    if activeTab ~= 'members' and not (activeTab == 'requests' and leader) then
      activeTab = 'members'
    end
    local defs = {{id = 'members', text = tr('Membros')}}
    if leader then
      local count = #(state.party.requests or {})
      defs[2] = {id = 'requests', text = count > 0 and string.format('%s (%d)', tr('Pedidos'), count) or tr('Pedidos')}
    end
    setTabs(defs)
  else
    activeTab = 'recruiting'
    setTabs({{id = 'recruiting', text = tr('Parties recrutando')}})
  end

  local search = main.searchBar.search
  local showSearch = not inParty
  main.searchBar:setVisible(showSearch)
  main.searchBar:setHeight(showSearch and 30 or 0)
  main.searchBar.searchHint:setVisible(showSearch and search:getText() == '')
  -- a linha de convidar fica fixa entre as abas e a lista; escondida, ocupa 0 px e a lista sobe
  local showInvite = inParty and leader and activeTab == 'members' and not isFull()
  main.inviteBar:setVisible(showInvite and true or false)
  main.inviteBar:setHeight(showInvite and 56 or 0)
  local bar = showInvite or showSearch
  main.list:setMarginTop(bar and 8 or 0)
  main.listScroll:setMarginTop(bar and 8 or 0)

  if activeTab == 'members' then
    fillMembers(list)
  elseif activeTab == 'requests' then
    if fillRequests(list) == 0 then
      showEmpty(tr('Nenhum pedido no momento.'), state.party.recruiting
        and tr('Quem pedir para entrar aparece aqui.')
        or tr('Ligue "Recrutando" na coluna ao lado para receber pedidos.'))
    end
  else
    local query = search:getText():trim():lower()
    if fillRecruiting(list, query) == 0 then
      if query ~= '' and #(state and state.recruiting or {}) > 0 then
        showEmpty(tr('Nenhuma party encontrada.'), tr('Busque pelo nome da party, do líder ou pela descrição.'))
      else
        showEmpty(tr('Nenhuma party recrutando agora.'), tr('Crie a sua e ligue "Recrutando" para aparecer aqui.'))
      end
    end
  end
end

local function setStat(row, label, value, color)
  row.label:setText(label)
  row.value:setText(value)
  row.value:setColor(color or '#e6e9ef')
end

local function setSetting(row, title, hint, checked, enabled, tooltip)
  row.title:setText(title)
  row.hint:setText(hint)
  updatingShared = true
  row.switch:setChecked(checked and true or false)
  updatingShared = false
  row.switch:setEnabled(enabled and true or false)
  row:setTooltip(enabled and tooltip or (tooltip .. '\n' .. tr('Só o líder muda')))
end

local function refreshSide()
  local side = partyPanel.side
  local inParty = state and state.party
  side.info:setVisible(inParty and true or false)
  side.solo:setVisible(not inParty)
  if not inParty then
    local solo = side.solo
    solo.createButton:setEnabled(true)
    solo.invites:destroyChildren()
    timers = {}
    local invites = state and state.invites or {}
    solo.noInvites:setVisible(#invites == 0)
    for _, invite in ipairs(invites) do
      local line = g_ui.createWidget('PartyInviteLine', solo.invites)
      line.title:setText(tr('%s convidou você', invite.from))
      local size = invite.size == 1 and tr('1 membro') or tr('%d membros', invite.size)
      line.subtitle:setText(invite.name and invite.name ~= '' and (invite.name .. ' · ' .. size) or size)
      local entry = addTimer(line.timer, invite.remaining)
      if entry then
        entry.side = true
      end
      line.accept.onClick = function() acceptInvite(invite.id) end
      line.decline.onClick = function() declineInvite(invite.id) end
    end
    return
  end
  timers = {}

  local info = side.info
  local leader = isLeader()
  local party = state.party
  info.name:setText(partyTitle())
  info.editButton:setVisible(leader and true or false)
  local description = party.description or ''
  if description ~= '' then
    info.description:setText(description)
    info.description:setColor('#aab1c2')
  else
    info.description:setText(leader and tr('Sem descrição. Use o lápis para dar um nome e uma descrição.')
      or tr('Sem descrição.'))
    info.description:setColor('#6c7484')
  end
  local online, total = onlineCount()
  setStat(info.statMembers, tr('Membros'), string.format('%d/%d', total, maxMembers()), isFull() and '#ffcb05' or nil)
  setStat(info.statOnline, tr('Online'), tostring(online), '#4ec9a0')
  setStat(info.statLeader, tr('Líder'), leader and tr('Você') or leaderName())
  setStat(info.statStatus, tr('Status'), party.recruiting and tr('Recrutando') or tr('Fechada'),
    party.recruiting and '#4ec9a0' or OFFLINE_COLOR)
  setSetting(info.sharedRow, tr('XP dividida'), tr('+%d%% por membro perto', state.shareBonus or 10),
    party.sharedExp, leader,
    tr('XP de monstro dividida entre os membros online a até %d sqm', state.shareRange or 30))
  setSetting(info.recruitRow, tr('Recrutando'), tr('Visível na lista pública'),
    party.recruiting, leader, tr('Jogadores sem party podem pedir para entrar'))
  info.disbandButton:setVisible(leader and true or false)
  info.disbandButton:setHeight(leader and 30 or 0)
  info.leaveButton:setMarginBottom(leader and 8 or 0)
end

local function refreshPanel()
  if not partyPanel then
    return
  end
  refreshSide()
  refreshMain()
end

local function refreshPanelLive()
  if not partyPanel or not partyPanel:isVisible() then
    return
  end
  for guid, line in pairs(lines) do
    local member = memberById(guid)
    if member then
      updateLine(line, member)
    end
  end
end


-- ---------- HUD (janela lateral) ----------

local function setHudBar(bar, percent, color)
  bar.ratio = math.max(0, math.min(100, percent or 0)) / 100
  bar.fill:setBackgroundColor(color)
  if not bar.onGeometryChange then
    -- arrastar a janela também dispara onGeometryChange: só refaz com largura/progresso novos
    bar.onGeometryChange = function(widget)
      local width = widget:getWidth()
      if widget.filledWidth == width and widget.filledRatio == widget.ratio then
        return
      end
      widget.filledWidth, widget.filledRatio = width, widget.ratio
      widget.fill:setWidth(width > 0 and math.floor(width * (widget.ratio or 0)) or 0)
    end
  end
  bar.onGeometryChange(bar)
end

local function updateRow(row, member)
  local online = member.online
  local pos = live[member.id]
  row.dot:setImageSource(IMAGES .. (online and 'dot' or 'offline'))
  row.dot:setImageColor(online and colorOf(member) or OFFLINE_COLOR)
  row.name:setColor(online and '#e6e9ef' or OFFLINE_COLOR)
  -- offline não ganha texto: o nome e a bolinha ficam em cinza
  row.status:setText('')
  row.hp:setVisible(online)
  row.mp:setVisible(online)
  if online then
    setHudBar(row.hp, pos and pos.hp or 100, '#e0524a')
    setHudBar(row.mp, pos and pos.mp or 100, '#4a8ef0')
  end
  local tooltip = member.name .. '\n' .. vocationText(member, pos and pos.level)
  if member.leader then
    tooltip = tooltip .. '\n' .. tr('Líder da party')
  end
  row:setTooltip(tooltip)
end

local function refreshHud()
  if not partyWindow then
    return
  end
  local panel = partyWindow:recursiveGetChildById('members')
  local summary = partyWindow:recursiveGetChildById('summary')
  panel:destroyChildren()
  rows = {}
  partyWindow:setText(partyTitle())
  if not state or not state.party then
    summary.text:setText(tr('Sem party'))
    return
  end
  summary.text:setText(string.format('%s %d/%d', tr('Membros'), #members(), maxMembers()))
  for _, member in ipairs(sortedMembers()) do
    local row = g_ui.createWidget('PartyMemberRow', panel)
    row.guid = member.id
    row.name:setText(member.name)
    row.crown:setVisible(member.leader)
    row.crown:setWidth(member.leader and 14 or 0)
    row.crown:setMarginLeft(member.leader and 4 or 0)
    row.onMouseRelease = function(widget, mousePos, button)
      if button == MouseRightButton then
        memberMenu(member, mousePos)
        return true
      end
      return false
    end
    rows[member.id] = row
    updateRow(row, member)
  end
end

local function refreshHudLive()
  for guid, row in pairs(rows) do
    local member = memberById(guid)
    if member then
      updateRow(row, member)
    end
  end
end

local function refreshAll()
  refreshPanel()
  refreshHud()
  updateMapMarkers()
end

local function refreshLive()
  refreshPanelLive()
  refreshHudLive()
  updateMapMarkers()
end

-- ---------- convites ----------

-- os convites recebidos aparecem só no painel (coluna da esquerda); o servidor avisa no chat
function acceptInvite(partyId)
  sendAction('accept', {id = partyId})
end

function declineInvite(partyId)
  sendAction('decline', {id = partyId})
end

function createParty()
  -- trava o botão até o servidor responder (o estado novo reconstrói o painel)
  if sendAction('create') and partyPanel then
    partyPanel.side.solo.createButton:setEnabled(false)
  end
end

function invite(name)
  sendAction('invite', {name = name})
end

function inviteFromPanel()
  local input = partyPanel.main.inviteBar.inviteInput
  local name = input:getText():trim()
  if name == '' then
    input:focus()
    return
  end
  input:setText('')
  invite(name)
end

-- ---------- editar nome e descrição ----------

local function updateCounter(label, input, max)
  local count = 0
  -- conta letras, não bytes: em UTF-8 só o primeiro byte de cada letra fica fora de 0x80-0xBF
  local text = input:getText()
  for i = 1, #text do
    local byte = text:byte(i)
    if byte < 128 or byte >= 192 then
      count = count + 1
    end
  end
  label:setText(string.format('%d/%d', count, max))
end

function openEdit()
  if not isLeader() then
    return
  end
  local modal = partyPanel.editOverlay.modal
  local nameMax, descMax = state.nameMax or 24, state.descriptionMax or 80
  modal.nameInput:setMaxLength(nameMax)
  modal.descInput:setMaxLength(descMax)
  modal.nameInput:setText(state.party.name or '')
  modal.descInput:setText(state.party.description or '')
  modal.nameInput.onTextChange = function() updateCounter(modal.nameCount, modal.nameInput, nameMax) end
  modal.descInput.onTextChange = function() updateCounter(modal.descCount, modal.descInput, descMax) end
  updateCounter(modal.nameCount, modal.nameInput, nameMax)
  updateCounter(modal.descCount, modal.descInput, descMax)
  partyPanel.editOverlay:show()
  partyPanel.editOverlay:raise()
  modal.nameInput:focus()
end

function closeEdit()
  if partyPanel and partyPanel.editOverlay then
    partyPanel.editOverlay:hide()
  end
end

function saveEdit()
  local modal = partyPanel.editOverlay.modal
  sendAction('rename', {name = modal.nameInput:getText(), description = modal.descInput:getText()})
  closeEdit()
end

-- ---------- ações ----------


function leaveParty()
  if not state or not state.party then
    return
  end
  if #members() == 1 then
    confirm(tr('Sair da party'), tr('Você é o único membro. Sair desfaz a party.'), tr('Sair'),
      function() sendAction('leave') end)
    return
  end
  if isLeader() then
    confirm(tr('Sair da party'), tr('A liderança passa para outro membro. Sair da party?'), tr('Sair'),
      function() sendAction('leave') end)
    return
  end
  sendAction('leave')
end

function disbandParty()
  if not isLeader() then
    return
  end
  confirm(tr('Desfazer party'), tr('Todos os membros saem da party. Desfazer?'), tr('Desfazer'),
    function() sendAction('disband') end, true)
end

function onSharedChange(widget)
  if updatingShared then
    return
  end
  sendAction('shared', {on = widget:isChecked()})
end

function onRecruitChange(widget)
  if updatingShared then
    return
  end
  sendAction('recruit', {on = widget:isChecked()})
end

-- Opções da party no menu de contexto de um jogador no mapa ou na battle (chamado pelo game_interface)
function addCreatureMenu(menu, creature)
  if not creature or not creature:isPlayer() then
    return
  end
  if creature:isLocalPlayer() then
    if state and state.party then
      menu:addOption(tr('Sair da party'), leaveParty)
    end
    return
  end
  local name = creature:getName()
  local member = memberByName(name)
  if member then
    if isLeader() then
      menu:addOption(tr('Passar liderança para %s', name), function() promoteMember(member.id, member.name) end)
      menu:addOption(tr('Remover %s da party', name), function() kickMember(member.id, member.name) end)
    end
  elseif not state or not state.party or isLeader() then
    menu:addOption(tr('Convidar para a party'), function() invite(name) end)
  end
end

-- ---------- protocolo ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if type(data) ~= 'table' then
    return
  end
  if data.action == 'state' then
    state = data
    stateAt = g_clock.millis()
    -- membros que saíram ou ficaram offline não têm mais posição
    local keep = {}
    for _, member in ipairs(members()) do
      if member.online and live[member.id] then
        keep[member.id] = live[member.id]
      end
    end
    live = keep
    refreshAll()
  elseif data.action == 'live' then
    live = {}
    for _, member in ipairs(data.members or {}) do
      live[member.id] = member
    end
    refreshLive()
  end
end

-- ---------- ciclo de vida ----------

local function clearAll()
  state = nil
  live = {}
  clearMinimapDots()
  if partyWindow then
    partyWindow:recursiveGetChildById('members'):destroyChildren()
  end
  if partyPanel then
    partyPanel.main.list:destroyChildren()
    partyPanel.side.solo.invites:destroyChildren()
  end
  rows = {}
  lines = {}
end

-- No onGameStart o opcode estendido ainda pode não estar liberado (o servidor libera logo depois do login):
-- tenta de novo até conseguir mandar o pedido. O servidor também manda o estado sozinho após o login.
local function requestState(tries)
  removeEvent(openEvent)
  openEvent = nil
  if not g_game.isOnline() then
    return
  end
  if not sendAction('open') and tries > 0 then
    openEvent = scheduleEvent(function() requestState(tries - 1) end, 500)
  end
end

function onGameStart()
  clearAll()
  refreshAll()
  requestState(10)
end

function onGameEnd()
  removeEvent(openEvent)
  openEvent = nil
  closeConfirm()
  clearAll()
  hide()
end

-- sem party, a lista das parties recrutando muda com o que os outros fazem: pede de novo de tempos em tempos
local function scheduleListRefresh()
  removeEvent(listEvent)
  listEvent = scheduleEvent(function()
    listEvent = nil
    if not partyPanel or not partyPanel:isVisible() or not g_game.isOnline() then
      return
    end
    if not (state and state.party) then
      sendAction('open')
    end
    scheduleListRefresh()
  end, LIST_INTERVAL)
end

function show()
  if not g_game.isOnline() then
    return
  end
  removeEvent(timerEvent)
  timerEvent = scheduleEvent(tickTimers, 1000)
  scheduleListRefresh()
  partyPanel:show()
  partyPanel:raise()
  partyPanel:focus()
  partyButton:setOn(true)
  refreshPanel()
  sendAction('open')
end

function hide()
  if not partyPanel then
    return
  end
  closeEdit()
  removeEvent(listEvent)
  listEvent = nil
  removeEvent(timerEvent)
  timerEvent = nil
  partyPanel:hide()
  if partyButton then
    partyButton:setOn(false)
  end
end

function toggle()
  if partyPanel:isVisible() then
    hide()
  else
    show()
  end
end

function toggleHud()
  if partyWindow:isVisible() then
    partyWindow:close()
  else
    partyWindow:open()
  end
end

function onMiniWindowClose()
end

function init()
  partyWindow = g_ui.loadUI('party', modules.game_interface.getRightPanel())
  partyWindow:setContentMinimumHeight(60)
  partyWindow:setup()

  partyPanel = g_ui.createWidget('PartyPanel', rootWidget)
  partyPanel:hide()
  partyPanel.onEscape = function()
    if partyPanel.editOverlay:isVisible() then
      closeEdit()
    else
      hide()
    end
  end
  partyPanel.editOverlay = g_ui.createWidget('PartyEditOverlay', partyPanel)
  partyPanel.editOverlay:hide()
  partyPanel.editOverlay.modal.closeButton.glyph:setImageSource('/images/game/eggbanner/icon_close')
  local info, main = partyPanel.side.info, partyPanel.main
  info.editButton.glyph:setImageSource(IMAGES .. 'icon_edit')
  info.editButton:setTooltip(tr('Editar nome e descrição'))
  info.sharedRow.switch.onCheckChange = onSharedChange
  info.recruitRow.switch.onCheckChange = onRecruitChange
  local search = main.searchBar.search
  centerInput(search)
  search.onTextChange = function(widget, text)
    main.searchBar.searchHint:setVisible(text == '')
    refreshMain()
  end
  local bar = main.inviteBar
  local input = bar.inviteInput
  -- texto e cursor centralizados na vertical (o UITextEdit desenha o cursor em top + padding-top)
  centerInput(input)
  input.onTextChange = function(widget, text) bar.inviteHint:setVisible(text == '') end
  input.onKeyPress = function(widget, keyCode)
    if keyCode == KeyEnter then
      inviteFromPanel()
      return true
    end
    return false
  end
  bar.inviteButton.onClick = inviteFromPanel
  for _, field in ipairs({partyPanel.editOverlay.modal.nameInput, partyPanel.editOverlay.modal.descInput}) do
    centerInput(field)
    field.onKeyPress = function(widget, keyCode)
      if keyCode == KeyEnter then
        saveEdit()
        return true
      end
      return false
    end
  end
  partyPanel.hudButton.glyph:setImageSource(IMAGES .. 'icon_hud')
  partyPanel.hudButton:setTooltip(tr('Mostrar/esconder a party na lateral'))
  partyPanel.closeButton.glyph:setImageSource('/images/game/eggbanner/icon_close')

  partyButton = modules.client_topmenu.addRightGameToggleButton('partyButton', tr('Party') .. ' (Ctrl+Shift+P)',
    '/images/topbuttons/party', toggle, false, 4)
  partyButton:setOn(false)
  g_keyboard.bindKeyDown('Ctrl+Shift+P', toggle)

  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = onGameEnd,
  })
  connect(LocalPlayer, {
    onPositionChange = refreshLive,
  })
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)

  if g_game.isOnline() then
    onGameStart()
  end
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = onGameEnd,
  })
  disconnect(LocalPlayer, {
    onPositionChange = refreshLive,
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  g_keyboard.unbindKeyDown('Ctrl+Shift+P')
  clearAll()
  partyPanel:destroy()
  partyWindow:destroy()
  partyButton:destroy()
end
