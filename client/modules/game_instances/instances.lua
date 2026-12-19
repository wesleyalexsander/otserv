-- Instâncias: só interface. A lista, as regras (party, nível, vagas) e a cópia da área são do servidor
-- (server/data/scripts/lib/instances.lua e creaturescripts/instances.lua), que responde pelo mesmo opcode.
-- A janela lista as instâncias e entra/sai; o painel em cima do mapa (hud.otui) mostra o tempo e o progresso de quem
-- está dentro de uma.
local OPCODE = 230
local WAIT_TIMEOUT = 5000
local KIND = {
  dungeon = {text = 'DUNGEON', color = '#ff7a59'},
  hunt = {text = 'CAÇA PRIVADA', color = '#4cd68a'},
  raid = {text = 'RAID', color = '#c77dff'},
}

instancesWindow = nil
local hud = nil
local topButton = nil
local state = nil -- última resposta "state" do servidor
local current = nil -- instância em que o jogador está (status do servidor) ou nil
local currentAt = 0 -- g_clock.seconds() em que o status chegou (o tempo restante é contado aqui)
local selected = nil -- id da instância escolhida na lista
local waiting = false
local waitEvent = nil
local tickEvent = nil

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

local function toast(text, icon)
  if modules.game_toast and modules.game_toast.show then
    modules.game_toast.show({title = 'Instâncias', text = text, icon = icon or 'info'})
  end
end

local function setWaiting(value)
  waiting = value
  removeEvent(waitEvent)
  if value then
    waitEvent = scheduleEvent(function()
      waiting = false
      modules.game_instances.refresh()
    end, WAIT_TIMEOUT)
  end
end

local function formatTime(seconds)
  seconds = math.max(0, math.floor(seconds))
  return string.format('%02d:%02d', math.floor(seconds / 60), seconds % 60)
end

local function remaining()
  if not current then
    return 0
  end
  return current.remaining - (g_clock.seconds() - currentAt)
end

local function setOutfit(widget, look)
  if look and (look.look or 0) > 0 then
    widget:setOutfit({type = look.look, head = look.head or 0, body = look.body or 0, legs = look.legs or 0,
      feet = look.feet or 0})
  end
end

local function findDef(id)
  for _, def in ipairs(state and state.list or {}) do
    if def.id == id then
      return def
    end
  end
  return nil
end

local function progressText(status)
  if status.kind == 'dungeon' then
    if status.bossState == 'dead' then
      return 'Boss derrotado!'
    elseif status.bossState == 'alive' then
      return status.boss .. ' apareceu!'
    end
    return string.format('Pokémon restantes: %d/%d', status.mobsLeft or 0, status.mobsTotal or 0)
  end
  if status.kind == 'raid' then
    if status.bossState == 'dead' then
      return 'Boss derrotado!'
    elseif status.bossState == 'waiting' then
      if (status.mobsLeft or 0) > 0 then
        return string.format('Pokémon restantes: %d/%d', status.mobsLeft, status.mobsTotal or 0)
      end
      return 'Caminho livre! Entre na arena'
    elseif status.shielded then
      return status.boss .. ' invulnerável! Desvie das traps'
    end
    return string.format('%s · fase %d/%d', status.boss, status.phase or 1, status.phases or 1)
  end
  return string.format('Pokémon na área: %d', status.alive or 0)
end

-- ---------- painel em cima do mapa ----------

-- no alto do mapa, abaixo do menu do topo, da barra de golpes (se estiver no alto) e da barra do boss (game_bossbar)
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
  local bossBar = parent:getChildById('bossBar')
  if bossBar and bossBar:isVisible() then
    top = math.max(top, bossBar:getY() + bossBar:getHeight())
  end
  hud:setMarginTop(top - parent:getY() + 8)
end

local function refreshHud()
  if not hud then
    return
  end
  if not current then
    hud:hide()
    return
  end
  hud.name:setText(current.name)
  hud.time:setText(formatTime(remaining()))
  hud.time:setColor(remaining() <= 60 and '#ff6b6b' or '#f1f3f8')
  hud.progress:setText(progressText(current))
  placeHud()
  hud:show()
  hud:raise()
end

local function tick()
  removeEvent(tickEvent)
  tickEvent = nil
  if not current then
    return
  end
  refreshHud()
  if instancesWindow:isVisible() then
    modules.game_instances.refreshFooter()
  end
  tickEvent = scheduleEvent(tick, 1000)
end

local function setCurrent(status)
  current = status
  currentAt = g_clock.seconds()
  if current then
    selected = current.id
  end
  tick()
  refreshHud()
end

-- ---------- janela ----------

function refreshFooter()
  local w = instancesWindow
  local button = w.actionButton
  if current then
    button:setOn(true)
    button:setEnabled(not waiting)
    button:setText('Sair da instância')
    w.groupInfo:setText(string.format('Você está em %s · %s', current.name, formatTime(remaining())))
    w.groupInfo:setColor('#c9cedb')
    return
  end
  button:setOn(false)
  button:setText('Entrar')
  local def = findDef(selected)
  local info, color, enabled = '', '#8a91a3', def ~= nil and not waiting
  if state and not state.leader then
    info, color, enabled = 'Só o líder da party pode abrir a instância.', '#ff6b6b', false
  elseif state and state.inParty then
    info = state.group == 1 and 'Nenhum membro da party perto de você: você entra sozinho.'
      or string.format('Entram você e mais %d da party (quem estiver perto).', state.group - 1)
  elseif state then
    info = 'Você entra sozinho. Em party, o líder leva o grupo junto.'
  end
  if def and state and state.group > def.maxPlayers then
    info, color, enabled = string.format('Esta instância aceita até %d jogadores.', def.maxPlayers), '#ff6b6b', false
  end
  w.groupInfo:setText(info)
  w.groupInfo:setColor(color)
  button:setEnabled(enabled)
end

local function refreshDetails()
  local w = instancesWindow
  local def = findDef(selected)
  local hasDef = def ~= nil
  for _, id in ipairs({'detailsTitle', 'description', 'monstersTitle', 'monsters'}) do
    w[id]:setVisible(hasDef)
  end
  local hasRewards = hasDef and #(def.rewards or {}) > 0
  w.rewardsTitle:setVisible(hasRewards)
  w.rewards:setVisible(hasRewards)
  w.monsters:destroyChildren()
  w.rewards:destroyChildren()
  if not hasDef then
    return
  end
  w.detailsTitle:setText(def.name)
  w.description:setText(def.description or '')
  w.monstersTitle:setText(def.boss and 'Pokémon e boss' or 'Pokémon')
  for _, monster in ipairs(def.monsters or {}) do
    local widget = g_ui.createWidget('InMonster', w.monsters)
    setOutfit(widget, monster)
    widget:setTooltip(monster.name)
  end
  if def.boss then
    local widget = g_ui.createWidget('InMonster', w.monsters)
    setOutfit(widget, def.boss)
    widget:setImageColor('#ff7a59')
    widget:setTooltip('Boss: ' .. def.boss.name)
  end
  w.rewardsTitle:setText('Recompensas do boss')
  for _, reward in ipairs(def.rewards or {}) do
    local widget = g_ui.createWidget('InReward', w.rewards)
    widget:setItemId(reward.clientId)
    -- a quantidade num rótulo próprio: o UIItem só desenha a contagem de item empilhável
    widget.count:setText(reward.count > 1 and tostring(reward.count) or '')
    widget:setTooltip(string.format('%dx %s', reward.count, reward.name))
  end
end

local function refreshList()
  local w = instancesWindow
  w.list:destroyChildren()
  for _, def in ipairs(state and state.list or {}) do
    local card = g_ui.createWidget('InCard', w.list)
    card:setOn(def.id == selected)
    card.name:setText(def.name)
    local kind = KIND[def.kind] or KIND.hunt
    card.tag:setText(kind.text)
    card.tag:setColor(kind.color)
    card.info:setText(string.format('Nível %d+  ·  até %d jogadores  ·  %d min', def.minLevel, def.maxPlayers,
      math.floor(def.duration / 60)))
    setOutfit(card.creature, def.boss or def.monsters[1])
    card.onClick = function()
      selected = def.id
      refresh()
    end
  end
end

function refresh()
  if not instancesWindow then
    return
  end
  if state and not findDef(selected) and state.list[1] then
    selected = state.list[1].id
  end
  refreshList()
  refreshDetails()
  refreshFooter()
end

function onAction()
  if waiting then
    return
  end
  if current then
    leave()
    return
  end
  if not selected then
    return
  end
  if sendAction('enter', {id = selected}) then
    setWaiting(true)
    refreshFooter()
  end
end

function leave()
  if waiting or not current then
    return
  end
  if sendAction('leave') then
    setWaiting(true)
    if instancesWindow:isVisible() then
      refreshFooter()
    end
  end
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not instancesWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'state' then
    setWaiting(false)
    state = data
    setCurrent(data.current)
    refresh()
  elseif data.action == 'status' then
    -- entrou agora: fecha a janela, o painel em cima do mapa fica no lugar dela
    local entered = current == nil and data.current ~= nil
    setWaiting(false)
    setCurrent(data.current)
    if entered and instancesWindow:isVisible() then
      hide()
    elseif instancesWindow:isVisible() then
      refresh()
    end
  elseif data.action == 'error' then
    setWaiting(false)
    toast(data.message or 'Não foi possível entrar.', 'warning')
    refresh()
  end
end

-- ---------- ciclo de vida ----------

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = onGameEnd
  })

  instancesWindow = g_ui.displayUI('instances')
  instancesWindow.onEscape = hide
  instancesWindow:hide()
  instancesWindow.header.title:setText('Instâncias')
  instancesWindow.header.subtitle:setText('Dungeons e caças só do seu grupo')
  instancesWindow.header.closeButton:setTooltip('Fechar')

  hud = g_ui.loadUI('hud', modules.game_interface.getMapPanel())
  hud.leave:setTooltip('Sair da instância')

  topButton = modules.client_topmenu.addRightGameToggleButton('instancesButton', 'Instâncias',
    '/images/topbuttons/instances', toggle, false, 20)
  topButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = onGameEnd
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  removeEvent(waitEvent)
  removeEvent(tickEvent)
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if hud then
    hud:destroy()
    hud = nil
  end
  if instancesWindow then
    instancesWindow:destroy()
    instancesWindow = nil
  end
end

function onGameStart()
  state = nil
  waiting = false
  setCurrent(nil)
end

function onGameEnd()
  hide()
  setCurrent(nil)
end

function toggle()
  if instancesWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  instancesWindow:show()
  instancesWindow:raise()
  instancesWindow:focus()
  topButton:setOn(true)
  refresh()
  if not sendAction('open') then
    toast('Servidor sem suporte a instâncias (extended opcode).', 'error')
  end
end

function hide()
  if not instancesWindow then
    return
  end
  instancesWindow:hide()
  if topButton then
    topButton:setOn(false)
  end
end
