-- Status do jogador em cima da barra de ações, no mesmo modelo dos status do Pokémon (game_pokemon): ícone de 18 px com
-- os segundos que faltam dentro. Quais ícones: os estados do jogador que o client já recebe (PlayerStates). Quanto
-- falta: o servidor manda pelo opcode PLAYER_STATUS_OPCODE (server/data/scripts/creaturescripts/playerstatus.lua);
-- estado sem tempo (PZ, em combate, fome, buff de party) fica só com o ícone.

local PLAYER_STATUS_OPCODE = 223

-- ordem em que aparecem; id = o mesmo do servidor
local STATES = {
  {state = PlayerStates.Poison, id = 'poison', icon = 'poisoned', name = 'Envenenado'},
  {state = PlayerStates.Burn, id = 'burn', icon = 'burning', name = 'Queimando'},
  {state = PlayerStates.Energy, id = 'energy', icon = 'electrified', name = 'Eletrificado'},
  {state = PlayerStates.Bleeding, id = 'bleeding', icon = 'bleeding', name = 'Sangrando'},
  {state = PlayerStates.Freezing, id = 'freezing', icon = 'freezing', name = 'Congelando'},
  {state = PlayerStates.Dazzled, id = 'dazzled', icon = 'dazzled', name = 'Ofuscado'},
  {state = PlayerStates.Cursed, id = 'cursed', icon = 'cursed', name = 'Amaldiçoado'},
  {state = PlayerStates.Drowning, id = 'drowning', icon = 'drowning', name = 'Afogando'},
  {state = PlayerStates.Drunk, id = 'drunk', icon = 'drunk', name = 'Bêbado'},
  {state = PlayerStates.Paralyze, id = 'paralyze', icon = 'slowed', name = 'Lento'},
  {state = PlayerStates.Haste, id = 'haste', icon = 'haste', name = 'Veloz'},
  {state = PlayerStates.ManaShield, id = 'manashield', icon = 'magic_shield', name = 'Escudo de mana'},
  {state = PlayerStates.PartyBuff, id = 'partybuff', icon = 'strengthened', name = 'Fortalecido pelo grupo'},
  {state = PlayerStates.Swords, id = 'swords', icon = 'logout_block', name = 'Em combate'},
  {state = PlayerStates.PzBlock, id = 'pzblock', icon = 'protection_zone_block', name = 'Não pode entrar em zona de proteção'},
  {state = PlayerStates.Pz, id = 'pz', icon = 'protection_zone', name = 'Zona de proteção'},
  {state = PlayerStates.Hungry, id = 'hungry', icon = 'hungry', name = 'Com fome'},
  -- status próprios do jogo (não são PlayerStates): aparecem quando o servidor manda o id na lista
  -- description: os bônus passivos, na linha de baixo do tooltip (valores em server/data/scripts/lib/pokemon_data.lua)
  {custom = true, id = 'forest', icon = 'forest_awakening', name = 'Despertar da Floresta',
   description = 'Com um Shiny Torterra na equipe:\n' ..
                 '+2% de vida a cada 2s (Pokémon e treinador)\n' ..
                 '+5% de MP por segundo do Pokémon\n' ..
                 'Golpes precisos: o alvo não esquiva'},
}

local statusRow = nil
local statusWidgets = {}
local finishes = {} -- [id] = g_clock.millis() em que acaba (do servidor)
local customActive = {} -- [id] = true para os status próprios que o servidor mandou
local tickEvent = nil

-- em cima da barra de ações de baixo mais alta, começando da borda esquerda dela (os novos entram à direita); sem
-- barra ligada, no canto de baixo à esquerda do mapa
function placePlayerStatus()
  if not statusRow then return end
  local bar = getTopBottomBar and getTopBottomBar()
  if bar and bar.background then
    statusRow:setPosition({x = bar.background:getX() + 6, y = bar.background:getY() - statusRow:getHeight() - 4})
  else
    local map = modules.game_interface.getMapPanel()
    statusRow:setPosition({x = map:getX() + 6, y = map:getY() + map:getHeight() - statusRow:getHeight() - 6})
  end
end

local function update()
  tickEvent = nil
  if not statusRow then return end
  local player = g_game.getLocalPlayer()
  local states = player and player:getStates() or 0
  local now = g_clock.millis()
  local wanted, count, timed = {}, 0, false
  for _, info in ipairs(STATES) do
    local active
    if info.custom then
      active = customActive[info.id]
    else
      active = bit32.band(states, info.state) > 0
    end
    -- com um Pokémon fora, o "em combate" aparece nos status dele (game_pokemon), não aqui
    if active and info.id == 'swords' and modules.game_pokemon and modules.game_pokemon.getActive
       and modules.game_pokemon.getActive() then
      active = false
    end
    if active then
      wanted[info.id] = true
      count = count + 1
      local widget = statusWidgets[info.id]
      if not widget then
        widget = g_ui.createWidget('PlayerStatus', statusRow)
        widget.icon:setImageSource('/images/game/states/' .. info.icon)
        widget:setTooltip(info.description and (info.name .. '\n' .. info.description) or info.name)
        statusWidgets[info.id] = widget
      end
      -- a fileira segue a ordem de STATES mesmo quando um ícone aparece depois
      statusRow:moveChildToIndex(widget, count)
      local finish = finishes[info.id]
      if finish and finish > now then
        widget.time:setText(tostring(math.ceil((finish - now) / 1000)))
        timed = true
      else
        widget.time:setText('')
      end
    end
  end
  for id, widget in pairs(statusWidgets) do
    if not wanted[id] then
      widget:destroy()
      statusWidgets[id] = nil
    end
  end
  statusRow:setVisible(count > 0)
  -- a largura muda com a quantidade de ícones: recentraliza (depois do layout da fileira)
  scheduleEvent(placePlayerStatus, 1)
  if timed then
    tickEvent = scheduleEvent(update, 250)
  end
end

local function onStatesChange()
  removeEvent(tickEvent)
  update()
end

local function onStatusTimes(protocol, opcode, data)
  if type(data) ~= 'table' then return end
  local now = g_clock.millis()
  finishes = {}
  customActive = {}
  for _, entry in ipairs(data.list or {}) do
    local ms = tonumber(entry.ms) or 0
    if ms > 0 then finishes[entry.id] = now + ms end
    customActive[entry.id] = true
  end
  removeEvent(tickEvent)
  update()
end

local function onGameEnd()
  finishes = {}
  customActive = {}
  removeEvent(tickEvent)
  tickEvent = nil
  if statusRow then
    statusRow:destroyChildren()
    statusRow:hide()
  end
  statusWidgets = {}
end

-- chamados pelo init/terminate do actionbar.lua
function initPlayerStatus()
  g_ui.importStyle('playerstatus')
  -- por cima de tudo da tela do jogo; a posição vem de placePlayerStatus (em cima da barra de ações)
  statusRow = g_ui.createWidget('PlayerStatusRow', modules.game_interface.getRootPanel())
  ProtocolGame.registerExtendedJSONOpcode(PLAYER_STATUS_OPCODE, onStatusTimes)
  connect(LocalPlayer, {onStatesChange = onStatesChange})
  connect(g_game, {onGameStart = onStatesChange, onGameEnd = onGameEnd})
  if g_game.isOnline() then update() end
end

function terminatePlayerStatus()
  ProtocolGame.unregisterExtendedJSONOpcode(PLAYER_STATUS_OPCODE)
  disconnect(LocalPlayer, {onStatesChange = onStatesChange})
  disconnect(g_game, {onGameStart = onStatesChange, onGameEnd = onGameEnd})
  removeEvent(tickEvent)
  tickEvent = nil
  if statusRow then
    statusRow:destroy()
    statusRow = nil
  end
  statusWidgets = {}
end
