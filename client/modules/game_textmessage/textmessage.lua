MessageSettings = {
  none            = {},
  consoleRed      = { color = TextColors.red,    consoleTab='Default' },
  consoleOrange   = { color = TextColors.orange, consoleTab='Default' },
  consoleBlue     = { color = TextColors.blue,   consoleTab='Default' },
  centerRed       = { color = TextColors.red,    consoleTab='Server Log', screenTarget='lowCenterLabel' },
  centerGreen     = { color = TextColors.green,  consoleTab='Server Log', screenTarget='highCenterLabel',   consoleOption='showInfoMessagesInConsole' },
  centerWhite     = { color = TextColors.white,  consoleTab='Server Log', screenTarget='middleCenterLabel', consoleOption='showEventMessagesInConsole' },
  bottomWhite     = { color = TextColors.white,  consoleTab='Server Log', screenTarget='statusLabel',       consoleOption='showEventMessagesInConsole' },
  status          = { color = TextColors.white,  consoleTab='Server Log', screenTarget='statusLabel',       consoleOption='showStatusMessagesInConsole' },
  statusSmall     = { color = TextColors.white,                           screenTarget='statusLabel' },
  private         = { color = TextColors.lightblue,                       screenTarget='privateLabel' }
}

MessageTypes = {
  [MessageModes.MonsterSay] = MessageSettings.consoleOrange,
  [MessageModes.MonsterYell] = MessageSettings.consoleOrange,
  [MessageModes.BarkLow] = MessageSettings.consoleOrange,
  [MessageModes.BarkLoud] = MessageSettings.consoleOrange,
  [MessageModes.Failure] = MessageSettings.statusSmall,
  [MessageModes.Login] = MessageSettings.bottomWhite,
  [MessageModes.Game] = MessageSettings.centerWhite,
  [MessageModes.Status] = MessageSettings.status,
  [MessageModes.Warning] = MessageSettings.centerRed,
  [MessageModes.Look] = MessageSettings.centerGreen,
  [MessageModes.Loot] = MessageSettings.centerGreen,
  [MessageModes.Red] = MessageSettings.consoleRed,
  [MessageModes.Blue] = MessageSettings.consoleBlue,
  [MessageModes.PrivateFrom] = MessageSettings.consoleBlue,

  [MessageModes.GamemasterBroadcast] = MessageSettings.consoleRed,

  [MessageModes.DamageDealed] = MessageSettings.status,
  [MessageModes.DamageReceived] = MessageSettings.status,
  [MessageModes.Heal] = MessageSettings.status,
  [MessageModes.Exp] = MessageSettings.status,

  [MessageModes.DamageOthers] = MessageSettings.none,
  [MessageModes.HealOthers] = MessageSettings.none,
  [MessageModes.ExpOthers] = MessageSettings.none,

  [MessageModes.TradeNpc] = MessageSettings.centerWhite,
  [MessageModes.Guild] = MessageSettings.centerWhite,
  [MessageModes.Party] = MessageSettings.centerGreen,
  [MessageModes.PartyManagement] = MessageSettings.centerWhite,
  [MessageModes.TutorialHint] = MessageSettings.centerWhite,
  [MessageModes.BeyondLast] = MessageSettings.centerWhite,
  [MessageModes.Report] = MessageSettings.consoleRed,
  [MessageModes.HotkeyUse] = MessageSettings.centerGreen,

  [254] = MessageSettings.private
}

messagesPanel = nil

function init()
  for messageMode, _ in pairs(MessageTypes) do
    registerMessageMode(messageMode, displayMessage)
  end

  connect(g_game, 'onGameEnd', clearMessages)
  messagesPanel = g_ui.loadUI('textmessage', modules.game_interface.getRootPanel())
end

function terminate()
  for messageMode, _ in pairs(MessageTypes) do
    unregisterMessageMode(messageMode, displayMessage)
  end

  disconnect(g_game, 'onGameEnd', clearMessages)
  clearMessages()
  messagesPanel:destroy()
end

function calculateVisibleTime(text)
  return math.max(#text * 50, 3000)
end

-- no olhar da esfera do Domador, alguns valores saem coloridos, nas mesmas cores do tooltip (servidor, lib/pokemon.lua):
-- o sexo (POKEMON_GENDER_COLORS) e a perfeição num degradê do vermelho (0%) pelo amarelo (50%) até o verde (100%),
-- a mesma conta de Pokemon.perfectionColor; o resto fica na cor da mensagem
local GENDER_COLORS = { ['Male'] = '#4aa3ff', ['Female'] = '#ff7eb6', ['Sexless'] = '#aab1c2' }
-- "[Mítico]" na linha do Pokémon: as cores de POKEMON_TIERS (servidor, lib/pokemon_data.lua)
local TIER_COLORS = {
  ['Comum'] = '#c8c8c8', ['Incomum'] = '#4cd964', ['Raro'] = '#3ea8ff',
  ['Épico'] = '#b45cff', ['Lendário'] = '#ffa31a', ['Mítico'] = '#ff3d6e',
}
local PERFECTION_STOPS = { { 232, 72, 72 }, { 240, 200, 60 }, { 76, 217, 100 } }

local function perfectionColor(percent)
  local t = math.max(0, math.min(100, percent)) / 50
  local from = PERFECTION_STOPS[t < 1 and 1 or 2]
  local to = PERFECTION_STOPS[t < 1 and 2 or 3]
  local k = t < 1 and t or t - 1
  return string.format('#%02x%02x%02x', math.floor(from[1] + (to[1] - from[1]) * k + 0.5),
    math.floor(from[2] + (to[2] - from[2]) * k + 0.5), math.floor(from[3] + (to[3] - from[3]) * k + 0.5))
end

-- trechos a pintar: { início, fim, cor }
local function lookHighlights(text)
  local spans = {}
  for name, color in pairs(GENDER_COLORS) do
    local a, b = text:find('Sex: ' .. name, 1, true)
    if a then
      spans[#spans + 1] = { a + #'Sex: ', b, color }
      break
    end
  end
  for name, color in pairs(TIER_COLORS) do
    local a, b = text:find('[' .. name .. ']', 1, true)
    if a then
      spans[#spans + 1] = { a + 1, b - 1, color }
      break
    end
  end
  local a, b, percent = text:find('Perfection: (%d+)%%')
  if a then
    spans[#spans + 1] = { a + #'Perfection: ', b, perfectionColor(tonumber(percent)) }
  end
  return spans
end

-- texto no formato do setColoredText (texto, cor, texto, cor...) ou nil se não houver o que pintar
local function lookColored(text, baseColor)
  local spans = lookHighlights(text)
  if #spans == 0 then return nil end
  table.sort(spans, function(x, y) return x[1] < y[1] end)
  local parts, pos = {}, 1
  for _, span in ipairs(spans) do
    if span[1] > pos then
      parts[#parts + 1] = text:sub(pos, span[1] - 1)
      parts[#parts + 1] = baseColor
    end
    parts[#parts + 1] = text:sub(span[1], span[2])
    parts[#parts + 1] = span[3]
    pos = span[2] + 1
  end
  if pos <= #text then
    parts[#parts + 1] = text:sub(pos)
    parts[#parts + 1] = baseColor
  end
  return parts
end

function displayMessage(mode, text)
  if not g_game.isOnline() then return end

  local msgtype = MessageTypes[mode]
  if not msgtype then
    return
  end

  if msgtype == MessageSettings.none then return end

  if msgtype.consoleTab ~= nil and (msgtype.consoleOption == nil or modules.client_options.getOption(msgtype.consoleOption)) then
    modules.game_chat.addText(text, msgtype, tr(msgtype.consoleTab))
    --TODO move to game_chat
  end

  if msgtype.screenTarget then
    local label = messagesPanel:recursiveGetChildById(msgtype.screenTarget)
    if msgtype.screenTarget == 'statusLabel' then
      placeStatusLabel(label)
    end
    local colored = mode == MessageModes.Look and lookColored(text, msgtype.color)
    if colored then
      label:setColoredText(colored)
    else
      label:setText(text)
    end
    label:setColor(msgtype.color)
    label:setVisible(true)
    removeEvent(label.hideEvent)
    label.hideEvent = scheduleEvent(function() label:setVisible(false) end, calculateVisibleTime(text))
  end
end

-- a mensagem de status (avisos, "/forma ..." errado, boas-vindas) fica presa em cima do chat, centralizada nele; o
-- chat e uma janela solta (modules/game_chat), entao a posicao acompanha a janela quando ela muda. Sem chat visivel,
-- fica no pe do mapa, no centro
local STATUS_CHAT_GAP = 6
local STATUS_MIN_TOP_SPACE = 40
local followingChat = nil

function placeStatusLabel(label)
  label = label or (messagesPanel and messagesPanel:recursiveGetChildById('statusLabel'))
  if not label then return end
  local parent = label:getParent()
  local mapBottom = parent:getY() + parent:getHeight()
  local centerX = parent:getX() + parent:getWidth() / 2
  local margin = 4
  local chat = modules.game_chat and modules.game_chat.consolePanel
  if chat and chat:isVisible() then
    centerX = chat:getX() + chat:getWidth() / 2
    margin = mapBottom - chat:getY() + STATUS_CHAT_GAP
    -- acompanha o chat enquanto o aviso estiver na tela
    if followingChat ~= chat then
      followingChat = chat
      connect(chat, {onGeometryChange = function()
        if label:isVisible() then placeStatusLabel(label) end
      end})
    end
  end
  local left = math.floor(centerX - label:getWidth() / 2) - parent:getX()
  label:setMarginLeft(math.max(0, math.min(left, parent:getWidth() - label:getWidth())))
  label:setMarginBottom(math.max(4, math.min(margin, parent:getHeight() - STATUS_MIN_TOP_SPACE)))
end

function displayPrivateMessage(text)
  displayMessage(254, text)
end

function displayStatusMessage(text)
  displayMessage(MessageModes.Status, text)
end

function displayFailureMessage(text)
  displayMessage(MessageModes.Failure, text)
end

function displayGameMessage(text)
  displayMessage(MessageModes.Game, text)
end

function displayBroadcastMessage(text)
  displayMessage(MessageModes.Warning, text)
end

function clearMessages()
  for _i,child in pairs(messagesPanel:recursiveGetChildren()) do
    if child:getId():match('Label') then
      child:hide()
      removeEvent(child.hideEvent)
    end
  end
end

function LocalPlayer:onAutoWalkFail(player)
  modules.game_textmessage.displayFailureMessage(tr('There is no way.'))
end
