-- Conversa com NPC por clique: clicar no NPC (ou "Conversar" no menu) abre esta janela, diz "hi" e mostra a fala
-- do NPC aparecendo aos poucos, com as palavras-chave ({assim} nos scripts dos NPCs) destacadas e listadas como
-- opções. Clicar numa opção fala a palavra com o NPC; X ou Esc se despede.
-- Longe do NPC, o personagem anda até ele e a janela abre quando chega perto. Afastar-se ou o NPC sumir fecha a
-- janela. Dá para arrastar a janela; o lugar fica salvo para as próximas conversas.

local TALK_RANGE = 3 -- sqm para falar com o NPC (o mesmo alcance dos NPCs do servidor)
local CLOSE_RANGE = 5 -- se afastar mais que isso fecha a conversa
local FOLLOW_TIMEOUT = 15000 -- ms seguindo o NPC até desistir
local BLOCK_GAP = 400 -- ms: falas do NPC mais próximas que isso aparecem juntas
local TYPE_STEP = 25 -- ms entre cada passo do texto aparecendo
local TYPE_CHARS = 2 -- letras por passo
local TEXT_COLOR = '#d5d9e3'
local ACCENT_COLOR = '#4aa3ff' -- o mesmo azul da barra de rolagem: palavras-chave na fala e marcador das opções
local KEYWORD_COLOR = ACCENT_COLOR
local MARK_COLOR = ACCENT_COLOR
local MARK_IDLE_COLOR = '#5b6478'
local POSITION_KEY = 'npcDialogPosition'

local window = nil
local npc = nil -- criatura com quem está conversando
local greeted = false
local lastLine = 0 -- g_clock.millis() da última fala do NPC
local pending = nil -- NPC que o personagem está seguindo para conversar
local pendingSince = 0
local pendingEvent = nil
local typeEvent = nil
local answered = false -- o NPC já respondeu nesta conversa
local greetEvent = nil

-- ---------- utilidades ----------

local function distanceTo(creature)
  local player = g_game.getLocalPlayer()
  local a, b = player and player:getPosition(), creature and creature:getPosition()
  if not a or not b or a.z ~= b.z then
    return 999
  end
  return math.max(math.abs(a.x - b.x), math.abs(a.y - b.y))
end

local function isGone(creature)
  return not creature or not g_map.getCreatureById(creature:getId())
end

local function savedPosition()
  local value = g_settings.getString(POSITION_KEY)
  local x, y = value:match('^(%-?%d+),(%-?%d+)$')
  if x then
    return {x = tonumber(x), y = tonumber(y)}
  end
  return nil
end

-- lugar da janela: onde o jogador deixou da última vez; senão centralizada logo acima do chat
local function place()
  if not window then
    return
  end
  local saved = savedPosition()
  if saved then
    window:setPosition(saved)
    window:bindRectToParent()
    return
  end
  local root = modules.game_interface.getRootPanel():getRect()
  local bottom = modules.game_interface.getBottomPanel()
  local x = math.floor(root.x + (root.width - window:getWidth()) / 2)
  local y
  if bottom and bottom:isVisible() then
    y = bottom:getRect().y - window:getHeight() - 12
  else
    y = root.y + root.height - window:getHeight() - 12
  end
  window:setPosition({x = x, y = y})
end

local ROW_HEIGHT = 26
local ROW_GAP = 2

-- altura da janela: calculada uma vez por fala (com o texto inteiro), não muda enquanto as letras aparecem
local function fitHeight()
  if not window then
    return
  end
  local content = 14 + 2 + window.name:getHeight() + 6 + window.speech:getHeight() + 10 + window.options:getHeight() + 14
  local side = 14 - 6 + 96 + 14
  local height = math.max(content, side)
  if height ~= window:getHeight() then
    window:setHeight(height)
    if savedPosition() then
      window:bindRectToParent()
    else
      place()
    end
  end
end

-- opções uma abaixo da outra, com um marcador redondo que se preenche com o mouse em cima. A área mostra no
-- máximo VISIBLE_OPTIONS linhas; com mais, rola (roda do mouse ou a barra) em vez de esticar a janela
local VISIBLE_OPTIONS = 2

local function setOptions(words)
  local options = window.options
  local list = options.list
  list:destroyChildren()
  for _, word in ipairs(words) do
    local row = g_ui.createWidget('NpcDialogChoice', list)
    row:setText(word)
    row.onHoverChange = function(widget, hovered)
      widget.mark:setImageSource(hovered and '/images/ui/radio_on' or '/images/ui/radio_off')
      widget.mark:setImageColor(hovered and MARK_COLOR or MARK_IDLE_COLOR)
    end
    row.onClick = function() say(word) end
  end
  local shown = math.min(#words, VISIBLE_OPTIONS)
  -- fundo em volta da lista (4px de respiro em cima e embaixo); sem opções o painel some
  options:setHeight(shown > 0 and (shown * (ROW_HEIGHT + ROW_GAP) - ROW_GAP + 8) or 0)
  options:setVisible(shown > 0)
  local scrolls = #words > VISIBLE_OPTIONS
  options.scroll:setVisible(scrolls)
  list:setMarginRight(scrolls and 4 or -6)
  options.scroll:setValue(0)
end

local function stopTyping()
  removeEvent(typeEvent)
  typeEvent = nil
end

-- texto completo, com as palavras-chave destacadas
local function showFull()
  stopTyping()
  if not window or not window.lineText then
    return
  end
  local words = window.lineWords or {}
  if #words > 0 then
    window.speech.text:setColoredText(highlightText(window.lineText, words, KEYWORD_COLOR, TEXT_COLOR))
  else
    window.speech.text:setText(window.lineText)
    window.speech.text:setColor(TEXT_COLOR)
  end
end

-- os primeiros n bytes do texto colorido ({trecho, cor, trecho, cor...} do highlightText)
local function sliceColored(parts, n)
  local out = {}
  for i = 1, #parts, 2 do
    if n <= 0 then
      break
    end
    local piece = parts[i]
    out[#out + 1] = piece:sub(1, n)
    out[#out + 1] = parts[i + 1]
    n = n - #piece
  end
  if #out == 0 then
    -- o setColoredText do client não aceita lista vazia
    out = {'', TEXT_COLOR}
  end
  return out
end

-- a fala aparece aos poucos (em UTF-8: só corta no começo de uma letra); o espaço dela já está reservado e as
-- palavras-chave já saem destacadas enquanto aparecem
local function typeLine(from)
  stopTyping()
  -- mede o texto inteiro para fixar a altura antes de começar
  window.speech.text:setText(window.lineText)
  window.speech:setHeight(math.max(18, window.speech.text:getHeight()))
  fitHeight()
  local full = window.lineText
  local words = window.lineWords or {}
  local parts = #words > 0 and highlightText(full, words, KEYWORD_COLOR, TEXT_COLOR) or {full, TEXT_COLOR}
  -- animação desligada nas configurações (Console > Conversa com NPC): a fala aparece inteira
  local options = modules.client_options
  if options and options.getOption('npcDialogAnimation') == false then
    showFull()
    return
  end
  local pos = from or 0
  window.speech.text:setColoredText(sliceColored(parts, pos))
  typeEvent = cycleEvent(function()
    if not window then
      stopTyping()
      return
    end
    local added = 0
    while pos < #full and added < TYPE_CHARS do
      pos = pos + 1
      while pos < #full do
        local byte = full:byte(pos + 1)
        if byte < 128 or byte >= 192 then
          break
        end
        pos = pos + 1
      end
      added = added + 1
    end
    if pos >= #full then
      showFull()
      return
    end
    window.speech.text:setColoredText(sliceColored(parts, pos))
  end, TYPE_STEP)
end

-- fala do NPC: tira as chaves, guarda as palavras-chave e vira cada uma em opção
local function showLine(message, append)
  local words, seen = {}, {}
  if append then
    for _, word in ipairs(window.lineWords or {}) do
      seen[word:lower()] = true
      words[#words + 1] = word
    end
  end
  for word in message:gmatch('{(.-)}') do
    if word ~= '' and not seen[word:lower()] then
      seen[word:lower()] = true
      words[#words + 1] = word
    end
  end
  local clean = message:gsub('{(.-)}', '%1')
  local from = 0
  if append and window.lineText then
    from = #window.lineText + 1
    clean = window.lineText .. '\n' .. clean
  end
  window.lineText = clean
  window.lineWords = words
  setOptions(words)
  typeLine(from)
end

-- ---------- conversa ----------

-- a fala do jogador também vai para a aba NPCs do chat, igual a quando se digita lá
local function echo(text)
  local console = modules.game_console
  if not console or not console.addPrivateText then
    return
  end
  local player = g_game.getLocalPlayer()
  local name = g_game.getCharacterName()
  local message = console.applyMessagePrefixies(name, player and player:getLevel() or 0, text)
  console.addPrivateText(message, console.SpeakTypesSettings.privatePlayerToNpc, 'NPCs', false, name)
end

function say(text)
  if not npc or not text or text == '' then
    return
  end
  if greeted then
    g_game.talkChannel(MessageModes.NpcTo, 0, text)
    echo(text)
  else
    -- a primeira fala vai no chat normal: é ela que abre a conversa com o NPC
    g_game.talk(text)
    greeted = true
  end
end

local function open(creature)
  if window and npc and npc:getId() == creature:getId() then
    window:raise()
    return
  end
  close(true)
  npc = creature
  greeted = false
  window = g_ui.createWidget('NpcDialog', rootWidget)
  window.name:setText(creature:getName())
  -- shader que tira o contorno preto da arte (fica feio ampliado sobre o painel)
  local outfit = creature:getOutfit()
  if not outfit.shader or outfit.shader == '' or outfit.shader == 'outfit_default' then
    outfit.shader = 'outfit_nooutline'
  end
  window.creature:setOutfit(outfit)
  window.creature:setCenter(true)
  -- a rolagem das opções encaixa sempre numa linha inteira (arrastando a barra parava com uma opção cortada)
  connect(window.options.scroll, {
    onValueChange = function(scroll, value)
      -- no próximo quadro: dentro deste evento o painel ainda aplicaria o valor antigo depois
      addEvent(function()
        if scroll:isDestroyed() then
          return
        end
        local step = ROW_HEIGHT + ROW_GAP
        local current = scroll:getValue()
        local snapped = math.min(scroll:getMaximum(), math.floor(current / step + 0.5) * step)
        if snapped ~= current then
          scroll:setValue(snapped)
        end
      end)
    end
  })
  window.speech.text:setText('...')
  window.speech.text:setColor('#6c7484')
  setOptions({})
  -- arrastar: depois de mover, o lugar vale para as próximas conversas
  window.onDragMove = function(self, mousePos, mouseMoved)
    UIWindow.onDragMove(self, mousePos, mouseMoved)
    local pos = self:getPosition()
    g_settings.set(POSITION_KEY, string.format('%d,%d', pos.x, pos.y))
  end
  -- clicar na janela enquanto a fala aparece mostra tudo de uma vez
  window.onMousePress = function(self, mousePos, button)
    if typeEvent then
      showFull()
    end
    return false
  end
  window.onKeyDown = function(self, keyCode, modifiers)
    if modifiers ~= KeyboardNoModifier then
      return false
    end
    if keyCode == KeyEscape then
      close()
      return true
    end
    return false
  end
  addEvent(function()
    fitHeight()
    place()
  end)
  window:show()
  window:raise()
  window:focus()
  answered = false
  say('hi')
  -- o NPC não respondeu (ocupado ou o "hi" chegou antes do passo): tenta de novo algumas vezes
  local tries = 0
  removeEvent(greetEvent)
  greetEvent = cycleEvent(function()
    tries = tries + 1
    if answered or not window or not npc or tries > 3 then
      removeEvent(greetEvent)
      greetEvent = nil
      if not answered and window and npc then
        window.speech.text:setText(tr('%s não respondeu. Chegue mais perto e clique nele de novo.', npc:getName()))
        window.speech.text:setColor('#8a93a6')
        window.speech:setHeight(math.max(18, window.speech.text:getHeight()))
        fitHeight()
      end
      return
    end
    if distanceTo(npc) <= TALK_RANGE then
      g_game.talk('hi')
    end
  end, 1500)
end

-- fecha a janela; sem silent, despede do NPC
function close(silent)
  removeEvent(greetEvent)
  greetEvent = nil
  stopTyping()
  if window then
    if not silent and greeted and npc and not isGone(npc) and distanceTo(npc) <= TALK_RANGE then
      g_game.talkChannel(MessageModes.NpcTo, 0, 'bye')
      echo('bye')
    end
    window:destroy()
    window = nil
  end
  npc = nil
  greeted = false
end

local function stopPending()
  removeEvent(pendingEvent)
  pendingEvent = nil
  pending = nil
end

-- anda até o piso livre mais perto do jogador a até 2 sqm do NPC (seguir o NPC não serve: atrás de balcão não
-- tem caminho até ele). Devolve false se nenhum piso perto dele tem caminho.
local function approach(creature)
  local player = g_game.getLocalPlayer()
  local from, to = player:getPosition(), creature:getPosition()
  if not from or not to or from.z ~= to.z then
    return false
  end
  local spots = {}
  for dx = -2, 2 do
    for dy = -2, 2 do
      local pos = {x = to.x + dx, y = to.y + dy, z = to.z}
      if (dx ~= 0 or dy ~= 0) and g_map.isWalkable(pos, false) then
        spots[#spots + 1] = {pos = pos, dist = math.max(math.abs(pos.x - from.x), math.abs(pos.y - from.y)) * 10 + math.abs(dx) + math.abs(dy)}
      end
    end
  end
  table.sort(spots, function(a, b) return a.dist < b.dist end)
  for i = 1, math.min(#spots, 8) do
    local dirs, result = g_map.findPath(from, spots[i].pos, 10000, 0)
    if result == 0 and dirs and #dirs > 0 then
      return player:autoWalk(spots[i].pos)
    end
  end
  return false
end

-- clique no NPC (ou "Conversar" no menu): perto abre na hora; longe anda até ele e abre ao chegar
function talkTo(creature)
  if not creature or not creature:isNpc() then
    return
  end
  stopPending()
  if distanceTo(creature) <= TALK_RANGE then
    open(creature)
    return
  end
  if not approach(creature) then
    modules.game_textmessage.displayFailureMessage(tr('Não há caminho até %s.', creature:getName()))
    return
  end
  pending = creature
  pendingSince = g_clock.millis()
  local lastPlan = g_clock.millis()
  pendingEvent = cycleEvent(function()
    if not pending or isGone(pending) or g_clock.millis() - pendingSince > FOLLOW_TIMEOUT then
      stopPending()
      return
    end
    local walker = g_game.getLocalPlayer()
    if distanceTo(pending) <= TALK_RANGE and walker and not walker:isWalking() then
      -- com o passo terminado: no meio dele o servidor ainda vê o personagem um sqm mais longe e ignora o "hi"
      local target = pending
      stopPending()
      local player = g_game.getLocalPlayer()
      if player and player:isAutoWalking() then
        player:stopAutoWalk()
      end
      open(target)
      return
    end
    -- o NPC anda: refaz o caminho quando o personagem parou
    local player = g_game.getLocalPlayer()
    if player and not player:isAutoWalking() and not player:isWalking() and g_clock.millis() - lastPlan > 500 then
      lastPlan = g_clock.millis()
      approach(pending)
    end
  end, 150)
end

-- ---------- eventos ----------

local function onTalk(name, level, mode, message, channelId, creaturePos)
  if not window or not npc then
    return
  end
  if mode ~= MessageModes.NpcFrom and mode ~= MessageModes.NpcFromStartBlock then
    return
  end
  if name ~= npc:getName() then
    return
  end
  local now = g_clock.millis()
  answered = true
  showLine(message, now - lastLine < BLOCK_GAP)
  lastLine = now
end

local function onPositionChange()
  if npc and (isGone(npc) or distanceTo(npc) > CLOSE_RANGE) then
    close(true)
  end
end

local function onGameEnd()
  stopPending()
  close(true)
end

function init()
  g_ui.importStyle('npcdialog')
  connect(g_game, {
    onTalk = onTalk,
    onGameEnd = onGameEnd,
  })
  connect(LocalPlayer, {
    onPositionChange = onPositionChange,
  })
end

function terminate()
  disconnect(g_game, {
    onTalk = onTalk,
    onGameEnd = onGameEnd,
  })
  disconnect(LocalPlayer, {
    onPositionChange = onPositionChange,
  })
  stopPending()
  close(true)
end
