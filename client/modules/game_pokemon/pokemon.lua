-- Domador no client: barra de golpes da criatura que está fora da esfera (servidor em
-- server/data/scripts/lib/pokemon.lua e scripts/pokemon/pokemon.lua). A barra aparece quando a criatura sai e some quando
-- ela volta para a esfera.
-- Protocolo: opcode estendido OPCODE com JSON (mensagens grandes chegam em partes e o ProtocolGame junta).
--   servidor -> client: {"action":"party","creatures":[...],"active":uid,"auto":bool,"hold":bool}
--                       {"action":"status",...} (vida; a barra não mostra mais, ignorado)
--                       {"action":"cooldown","slot":n,"move":id,"ms":n}
--   (cada criatura do party traz moves, até 13, e passives: golpes que disparam sozinhos, com trigger e chance)
--   client -> servidor: {"action":"open"} | {"action":"move","data":{"slot":n}} | {"action":"recall"}
--                       {"action":"stop"} | {"action":"auto","data":{"on":bool}} | {"action":"automega","data":{"on":bool}}
--                       {"action":"autotarget","data":{"on":bool}}
--                       {"action":"addon","data":{"index":n}} (enviado pelo game_pokeaddon)
--                       {"action":"balllooks","data":{"items":[{cid,slot,id},...]}} -> {"action":"balllooks","list":[...]}
--   Nas mochilas abertas, a esfera cheia (ids em filledIds, que vêm no party) aparece como o Pokémon parado: o item
--   fica escondido e um UICreature (pokeLook) é desenhado no slot.
-- Layout (layoutBar): os golpes que a criatura tem (slots de 28, até 13), um divisor, as passivas (slots de 28, anel
-- dourado) e os 5 botões numa fila. Na horizontal fica tudo numa linha (botões lado a lado); na vertical, numa coluna
-- (botões um embaixo do outro); o botão de girar alterna e a escolha fica salva (g_settings 'game_pokemon', vertical). O tamanho
-- da barra acompanha a quantidade de golpes e passivas; ela começa no topo do mapa, centralizada.
-- Arrastando o fundo, ela muda de lugar (sempre dentro do mapa) e a posição fica salva (g_settings 'game_pokemon',
-- relativa ao canto do mapa); duplo clique no fundo volta ao lugar padrão.

local OPCODE = 211
local MAX_MOVES = 13
local TICK = 100 -- ms entre as atualizações da recarga
-- ícones e recarga redondos (tools/modern-ui/generate_pokemon_ui.py): a folha de magias recortada em círculo (mesmo
-- image-clip da defaultspells) e os quadros da recarga (pizza escura que some no sentido horário)
local ROUND_SPELLS = '/images/game/pokemon/spells_round_small' -- 24px, 12 por linha (a defaultspells reduzida)
local ICON_SIZE = 24
local SPELL_COLUMNS = 12
local COOLDOWN_FRAMES = 40
local COOLDOWN_COLUMNS = 8
local COOLDOWN_SIZE = 24

local bar = nil
local moveButtons = {}
local cooldowns = {} -- slot -> {finish, duration}
local tickEvent = nil
local active = nil -- criatura que está fora (como veio no party)
-- ordem dos golpes na barra: order[posição na barra] = slot do golpe no servidor. Arrastar um golpe sobre outro troca
-- os dois; a ordem fica salva por criatura (g_settings 'game_pokemon_order', uid -> "3,1,2,...")
local order = {}
local ORDER_NODE = 'game_pokemon_order'
local activeCid = 0 -- id dela no mapa (para o menu do clique direito, ver game_pokeaddon)
local autoOn = false
local autoMegaOn = false
local autoTargetOn = false

function send(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then return end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
end

-- detalhes do golpe no cartão do hover (o nome e a linha "Tipo:" ficam à parte, com o tipo na cor dele). As passivas
-- (golpes que disparam sozinhos) dizem quando disparam e a chance
local PASSIVE_TRIGGER = {hit = 'Passiva: ao ser atingido', attack = 'Passiva: ao atacar'}

local function moveDetails(move)
  local lines = {}
  if move.trigger then
    table.insert(lines, PASSIVE_TRIGGER[move.trigger] or 'Passiva')
    table.insert(lines, string.format('Chance: %d%%', move.chance or 0))
  end
  if move.power and move.power > 0 then table.insert(lines, 'Poder: ' .. move.power) end
  if move.heal and move.heal > 0 then table.insert(lines, 'Cura: ' .. move.heal .. '%') end
  if move.drain and move.drain > 0 then table.insert(lines, 'Dreno: ' .. move.drain .. '%') end
  if move.buff and move.buff ~= '' then table.insert(lines, 'Aumenta: ' .. move.buff) end
  if move.clones and move.clones > 0 then
    table.insert(lines, string.format('Clones: %d · %d s', move.clones, math.floor((move.cloneDuration or 0) / 1000)))
  end
  -- forma do golpe (como ele acerta)
  local shape = move.shape or ''
  if shape == 'beam' then
    table.insert(lines, string.format('Raio em linha · %d quadros', move.length or 0))
  elseif shape == 'wave' then
    table.insert(lines, string.format('Onda em cone · %d quadros', move.length or 0))
  elseif shape == 'circle' or (shape == '' and move.area and move.area > 0) then
    table.insert(lines, string.format('Em volta · raio %d', move.area or 1))
  elseif shape == 'burst' then
    table.insert(lines, string.format('Explode no alvo · raio %d · alcance %d', move.radius or 1, move.range or 0))
  elseif shape == 'rain' then
    table.insert(lines, string.format('Chuva no alvo · raio %d · alcance %d', move.radius or 1, move.range or 0))
  elseif move.range and move.range > 0 then
    table.insert(lines, move.range <= 1 and 'Corpo a corpo' or ('Alcance: ' .. move.range))
  end
  table.insert(lines, string.format('Recarga: %.1fs', (move.cooldown or 0) / 1000))
  if move.mpCost and move.mpCost > 0 then table.insert(lines, 'MP: ' .. move.mpCost) end
  return table.concat(lines, '\n')
end

local card = nil
local currentMp = nil -- MP da criatura que está fora (party e {"action":"mp"}); golpe sem MP fica apagado
local vertical = false -- barra em pé (g_settings 'game_pokemon', vertical)

local function hideCard()
  if card then card:hide() end
end

-- cartão do golpe acima do slot (dentro da tela): nome, "Tipo:" com o tipo na cor dele e os detalhes
local function showCard(button, move)
  if not card then return end
  card.name:setText(move.name or '')
  card.typeLine:setColoredText({'Tipo: ', '#aab1c2', move.type or '', move.color or '#9aa5bd'})
  card.details:setText(moveDetails(move))
  card:show()
  card:raise()
  addEvent(function()
    if not card:isVisible() then return end
    local textHeight = math.max(card.details:getHeight(), card.details:getTextSize().height)
    card.details:setHeight(textHeight)
    card:setHeight(card.details:getY() - card:getY() + textHeight + 10)
    local root = card:getParent():getRect()
    local x, y
    if vertical then
      -- barra em pé: o cartão fica ao lado do golpe (à direita; sem espaço, à esquerda)
      x = button:getX() + button:getWidth() + 8
      if x + card:getWidth() > root.x + root.width then x = button:getX() - card:getWidth() - 8 end
      y = button:getY() + math.floor(button:getHeight() / 2) - math.floor(card:getHeight() / 2)
    else
      x = button:getX() + math.floor(button:getWidth() / 2) - math.floor(card:getWidth() / 2)
      y = button:getY() - card:getHeight() - 6
      if y < root.y then y = button:getY() + button:getHeight() + 6 end
    end
    x = math.max(root.x, math.min(x, root.x + root.width - card:getWidth()))
    y = math.max(root.y, math.min(y, root.y + root.height - card:getHeight()))
    card:setPosition({x = x, y = y})
  end)
end

-- ícone do golpe: o nome de uma magia do Tibia (o mesmo ícone do game_cooldown), na versão redonda
local function setMoveIcon(widget, spellName)
  widget:setImageSource('')
  if not spellName or spellName == '' then return end
  local ok, clientId = pcall(Spells.getClientId, spellName)
  local profile = ok and clientId and Spells.getSpellProfileByName(spellName)
  if profile and SpelllistSettings[profile] then
    widget:setImageSource(ROUND_SPELLS)
    widget:setImageClip(string.format('%d %d %d %d', ((clientId - 1) % SPELL_COLUMNS) * ICON_SIZE,
      math.floor((clientId - 1) / SPELL_COLUMNS) * ICON_SIZE, ICON_SIZE, ICON_SIZE))
  end
end

local function setCooldownFrame(button, left, duration)
  local frame = math.max(0, math.min(COOLDOWN_FRAMES - 1, math.floor((1 - left / duration) * COOLDOWN_FRAMES)))
  button.cooldown:setImageClip(string.format('%d %d %d %d', (frame % COOLDOWN_COLUMNS) * COOLDOWN_SIZE,
    math.floor(frame / COOLDOWN_COLUMNS) * COOLDOWN_SIZE, COOLDOWN_SIZE, COOLDOWN_SIZE))
  button.cooldown:show()
end

local passiveWidgets = {} -- id do golpe da passiva -> widget na barra
local passiveCooldowns = {} -- id do golpe da passiva -> {finish, duration}

local function cooldownLabel(left)
  return left >= 10000 and tostring(math.ceil(left / 1000)) or string.format('%.1f', left / 1000)
end

-- golpe que custa mais MP do que a criatura tem fica apagado
function updateMpState()
  local moves = active and active.moves or {}
  for position = 1, MAX_MOVES do
    local button = moveButtons[position]
    local move = order[position] and moves[order[position]]
    if button and move then
      local enough = currentMp == nil or currentMp >= (move.mpCost or 0)
      button.icon:setOpacity(enough and 1 or 0.35)
    end
  end
end

local function updateCooldowns()
  tickEvent = nil
  local now = g_clock.millis()
  local running = false
  for moveId, widget in pairs(passiveWidgets) do
    local cd = passiveCooldowns[moveId]
    if cd and cd.finish > now then
      setCooldownFrame(widget, cd.finish - now, cd.duration)
      widget.cooldownText:setText(cooldownLabel(cd.finish - now))
      running = true
    else
      passiveCooldowns[moveId] = nil
      widget.cooldown:hide()
      widget.cooldownText:setText('')
    end
  end
  for position = 1, MAX_MOVES do
    local button = moveButtons[position]
    local slot = order[position]
    local cd = slot and cooldowns[slot]
    if button then
      if cd and cd.finish > now then
        local left = cd.finish - now
        setCooldownFrame(button, left, cd.duration)
        button.cooldownText:setText(cooldownLabel(left))
        running = true
      else
        if slot then cooldowns[slot] = nil end
        button.cooldown:hide()
        button.cooldownText:setText('')
      end
    end
  end
  if running then
    tickEvent = scheduleEvent(updateCooldowns, TICK)
  end
end

-- ---------------------------------------------------------------- posição (arrastar)

-- topo útil do mapa: a barra do topo do client (FPS, ping, ícones) fica por cima do mapa e cobre o começo dele
local function mapTop()
  local top = bar:getParent():getY()
  local topMenu = modules.client_topmenu and modules.client_topmenu.getTopMenu and modules.client_topmenu.getTopMenu()
  if topMenu and topMenu:isVisible() then
    top = math.max(top, topMenu:getY() + topMenu:getHeight())
  end
  return top
end

local function clampToMap(x, y)
  local area = bar:getParent():getRect()
  x = math.max(area.x, math.min(x, area.x + area.width - bar:getWidth()))
  y = math.max(mapTop(), math.min(y, area.y + area.height - bar:getHeight()))
  return x, y
end

-- lugar padrão: no topo do mapa (abaixo da barra do topo do client), centralizada
local function defaultPlace()
  bar:breakAnchors()
  bar:addAnchor(AnchorTop, 'parent', AnchorTop)
  bar:addAnchor(AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
  bar:setMarginTop(mapTop() - bar:getParent():getY() + 8)
end

local function restorePlace()
  local settings = g_settings.getNode('game_pokemon')
  if not settings or not settings.x then return defaultPlace() end
  local area = bar:getParent():getRect()
  bar:breakAnchors()
  local x, y = clampToMap(area.x + tonumber(settings.x), area.y + tonumber(settings.y))
  bar:setPosition({x = x, y = y})
end

local function onDragEnter(self, mousePos)
  bar:breakAnchors()
  bar.moveReference = {x = mousePos.x - bar:getX(), y = mousePos.y - bar:getY()}
  return true
end

local function onDragMove(self, mousePos)
  local ref = bar.moveReference
  if not ref then return true end
  local x, y = clampToMap(mousePos.x - ref.x, mousePos.y - ref.y)
  bar:setPosition({x = x, y = y})
  return true
end

local function onDragLeave()
  bar.moveReference = nil
  local area = bar:getParent():getRect()
  g_settings.mergeNode('game_pokemon', {x = bar:getX() - area.x, y = bar:getY() - area.y})
  return true
end

local function onDoubleClick()
  g_settings.setNode('game_pokemon', {vertical = vertical})
  defaultPlace()
  return true
end

-- ---------------------------------------------------------------- ordem dos golpes

local function defaultOrder(count)
  local list = {}
  for slot = 1, count do list[slot] = slot end
  return list
end

-- ordem salva da criatura, se ainda for uma permutação dos golpes que ela tem
local function loadOrder(uid, count)
  -- a chave antiga (antes do módulo virar game_pokemon) passa para a nova uma vez
  if not g_settings.getNode(ORDER_NODE) and g_settings.getNode('game_tamer_order') then
    g_settings.setNode(ORDER_NODE, g_settings.getNode('game_tamer_order'))
    g_settings.remove('game_tamer_order')
  end
  local saved = g_settings.getNode(ORDER_NODE)
  local text = saved and saved[tostring(uid)]
  if type(text) ~= 'string' then return defaultOrder(count) end
  local list, seen = {}, {}
  for value in text:gmatch('%d+') do
    local slot = tonumber(value)
    if slot < 1 or slot > count or seen[slot] then return defaultOrder(count) end
    seen[slot] = true
    list[#list + 1] = slot
  end
  if #list ~= count then return defaultOrder(count) end
  return list
end

local function saveOrder()
  if not active then return end
  local saved = g_settings.getNode(ORDER_NODE) or {}
  local isDefault = true
  for position, slot in ipairs(order) do
    if position ~= slot then isDefault = false end
  end
  saved[tostring(active.uid)] = not isDefault and table.concat(order, ',') or nil
  g_settings.setNode(ORDER_NODE, saved)
end

local SLOT, SPACING = 28, 4 -- golpes e passivas
local PAD = 8 -- borda da barra
local GAP = 10 -- espaço até o divisor
local TOOL, TOOL_COUNT = 22, 5 -- botões numa fila (lado a lado deitada, um embaixo do outro em pé)
local TOOLS_LONG, TOOLS_SHORT = TOOL_COUNT * TOOL + (TOOL_COUNT - 1) * SPACING, TOOL

local function lineLength(count)
  return count > 0 and count * SLOT + (count - 1) * SPACING or 0
end

local function boxLayout(panel, inColumn)
  local layout = inColumn and UIVerticalLayout.create(panel) or UIHorizontalLayout.create(panel)
  layout:setSpacing(SPACING)
  panel:setLayout(layout)
end

local function anchor(widget, edge, target, targetEdge, margin)
  widget:addAnchor(edge, target, targetEdge)
  if edge == AnchorLeft then widget:setMarginLeft(margin or 0)
  elseif edge == AnchorRight then widget:setMarginRight(margin or 0)
  elseif edge == AnchorTop then widget:setMarginTop(margin or 0)
  elseif edge == AnchorBottom then widget:setMarginBottom(margin or 0) end
end

-- golpes | divisor | passivas | botões, numa linha (horizontal) ou numa coluna (vertical)
local function layoutBar()
  local movesCount = active and #(active.moves or {}) or 0
  local passivesCount = math.min(4, active and #(active.passives or {}) or 0)
  local hasPassives = passivesCount > 0
  local movesLen, passivesLen = math.max(SLOT, lineLength(movesCount)), lineLength(passivesCount)
  -- as margens da outra orientação ficariam presas (e a margem desloca até as âncoras centrais): zera antes
  for _, widget in ipairs({bar.moves, bar.divider, bar.passives, bar.tools}) do
    widget:breakAnchors()
    widget:setMargin(0)
  end
  bar.divider:setVisible(hasPassives)
  bar.passives:setVisible(hasPassives)
  boxLayout(bar.moves, vertical)
  boxLayout(bar.passives, vertical)
  boxLayout(bar.tools, vertical)
  if vertical then
    bar.moves:setSize({width = SLOT, height = movesLen})
    bar.passives:setSize({width = SLOT, height = math.max(1, passivesLen)})
    bar.divider:setSize({width = 34, height = 1})
    bar.tools:setSize({width = TOOLS_SHORT, height = TOOLS_LONG})
    anchor(bar.moves, AnchorTop, 'parent', AnchorTop, PAD)
    anchor(bar.moves, AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
    anchor(bar.divider, AnchorTop, 'moves', AnchorBottom, GAP)
    anchor(bar.divider, AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
    anchor(bar.passives, AnchorTop, 'divider', AnchorBottom, GAP)
    anchor(bar.passives, AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
    anchor(bar.tools, AnchorBottom, 'parent', AnchorBottom, PAD)
    anchor(bar.tools, AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
    local height = PAD + movesLen + (hasPassives and (GAP + 1 + GAP + passivesLen) or 0) + 12 + TOOLS_LONG + PAD
    bar:setSize({width = math.max(SLOT, TOOLS_SHORT) + PAD * 2, height = height})
  else
    bar.moves:setSize({width = movesLen, height = SLOT})
    bar.passives:setSize({width = math.max(1, passivesLen), height = SLOT})
    bar.divider:setSize({width = 1, height = 34})
    bar.tools:setSize({width = TOOLS_LONG, height = TOOLS_SHORT})
    anchor(bar.moves, AnchorLeft, 'parent', AnchorLeft, PAD)
    anchor(bar.moves, AnchorVerticalCenter, 'parent', AnchorVerticalCenter)
    anchor(bar.divider, AnchorLeft, 'moves', AnchorRight, GAP)
    anchor(bar.divider, AnchorVerticalCenter, 'parent', AnchorVerticalCenter)
    anchor(bar.passives, AnchorLeft, 'divider', AnchorRight, GAP)
    anchor(bar.passives, AnchorVerticalCenter, 'parent', AnchorVerticalCenter)
    anchor(bar.tools, AnchorRight, 'parent', AnchorRight, PAD)
    anchor(bar.tools, AnchorVerticalCenter, 'parent', AnchorVerticalCenter)
    local width = PAD + movesLen + (hasPassives and (GAP + 1 + GAP + passivesLen) or 0) + 12 + TOOLS_LONG + PAD
    bar:setSize({width = width, height = math.max(SLOT, TOOLS_SHORT) + PAD * 2})
  end
end

function toggleOrientation()
  vertical = not vertical
  g_settings.mergeNode('game_pokemon', {vertical = vertical})
  hideCard()
  layoutBar()
  -- a barra muda de tamanho: se estava num lugar salvo, continua dentro do mapa
  local settings = g_settings.getNode('game_pokemon')
  if settings and settings.x then
    local x, y = clampToMap(bar:getX(), bar:getY())
    bar:setPosition({x = x, y = y})
  end
end

local function renderMoves()
  local moves = active and active.moves or {}
  for position = 1, MAX_MOVES do
    local button = moveButtons[position]
    local move = order[position] and moves[order[position]]
    button:setVisible(move ~= nil)
    if move then
      setMoveIcon(button.icon, move.icon)
      button.typeRing:show()
      button.move = move
      button:setEnabled(true)
    else
      button.icon:setImageSource('')
      button.typeRing:hide()
      button.move = nil
      button:setEnabled(false)
    end
  end
  layoutBar()
  removeEvent(tickEvent)
  updateCooldowns()
  updateMpState()
end

-- golpe arrastado (posição from) solto sobre outro (posição to): os dois trocam de lugar
local function swapMoves(from, to)
  if from == to or not order[from] or not order[to] then return end
  order[from], order[to] = order[to], order[from]
  saveOrder()
  renderMoves()
end

function resetOrder()
  if not active then return end
  order = defaultOrder(#(active.moves or {}))
  saveOrder()
  renderMoves()
end

-- passivas na linha de cima (só o ícone; o cartão do hover explica)
local function renderPassives(creature)
  bar.passives:destroyChildren()
  passiveWidgets = {}
  for _, passive in ipairs(creature.passives or {}) do
    if #bar.passives:getChildren() >= 4 then break end
    local widget = g_ui.createWidget('PokemonPassive', bar.passives)
    setMoveIcon(widget.icon, passive.icon)
    passiveWidgets[passive.id] = widget
    widget.onHoverChange = function(self, hovered)
      if hovered then showCard(self, passive) else hideCard() end
    end
  end
end

local function show(creature)
  local sameCreature = active and active.uid == creature.uid and #order == #(creature.moves or {})
  active = creature
  currentMp = tonumber(creature.mp)
  if not sameCreature then
    order = loadOrder(creature.uid, #(creature.moves or {}))
  end
  renderPassives(creature)
  renderMoves()
  if not bar:isVisible() then
    bar:show()
    restorePlace()
  end
end

-- ---------------------------------------------------------------- condições de status (embaixo da barra)
-- {"action":"conditions","list":[{id,ms}]} do servidor (Pokemon.sendConditions): um ícone com os segundos que faltam
-- para cada condição da criatura que está fora, logo abaixo da barra a partir da borda esquerda (segue a barra arrastada)
local STATUS_INFO = {
  burn = {icon = '/images/game/states/burning', name = 'Queimado'},
  poison = {icon = '/images/game/states/poisoned', name = 'Envenenado'},
  slow = {icon = '/images/game/states/slowed', name = 'Lento'},
  -- em combate (o servidor manda junto com o tempo do treinador, que não desloga enquanto durar)
  combat = {icon = '/images/game/states/logout_block', name = 'Em combate'},
}
local statusRow = nil
local statusList = {}
local statusEvent = nil

-- barra deitada: fileira embaixo, da esquerda para a direita; barra em pé: coluna do lado direito, de cima para baixo
local statusVertical = nil

local function placeStatus()
  if not statusRow or not bar then return end
  if statusVertical ~= vertical then
    statusVertical = vertical
    local layout = vertical and UIVerticalLayout.create(statusRow) or UIHorizontalLayout.create(statusRow)
    layout:setSpacing(3)
    layout:setFitChildren(true)
    statusRow:setLayout(layout)
    if vertical then statusRow:setWidth(18) else statusRow:setHeight(18) end
  end
  if vertical then
    statusRow:setPosition({x = bar:getX() + bar:getWidth() + 4, y = bar:getY() + 4})
  else
    statusRow:setPosition({x = bar:getX() + 4, y = bar:getY() + bar:getHeight() + 4})
  end
end

-- os ícones são reaproveitados (só o tempo muda a cada 250 ms): recriar fazia o tooltip piscar
local statusWidgets = {}

local function updateStatus()
  statusEvent = nil
  if not statusRow then return end
  local now = g_clock.millis()
  local visible, wanted = {}, {}
  for _, status in ipairs(statusList) do
    if (STATUS_INFO[status.id] or status.icon) and (not status.finish or status.finish > now) then
      visible[#visible + 1] = status
      wanted[status.id] = true
    end
  end
  statusList = visible
  for id, widget in pairs(statusWidgets) do
    if not wanted[id] then
      widget:destroy()
      statusWidgets[id] = nil
    end
  end
  for _, status in ipairs(statusList) do
    local widget = statusWidgets[status.id]
    if not widget then
      widget = g_ui.createWidget('PokemonStatus', statusRow)
      statusWidgets[status.id] = widget
    end
    -- condição (STATUS_INFO) ou passiva dos tipos (ícone, nome e texto vindos do servidor)
    local info = STATUS_INFO[status.id] or status
    if widget.iconSource ~= info.icon then
      widget.iconSource = info.icon
      widget.icon:setImageSource(info.icon)
    end
    local tooltip = info.desc and info.desc ~= '' and (info.name .. '\n' .. info.desc) or info.name
    if widget.tooltipText ~= tooltip then
      widget.tooltipText = tooltip
      widget:setTooltip(tooltip)
    end
    widget.icon:setOpacity(status.dim and 0.4 or 1)
    widget.time:setText(status.finish and tostring(math.ceil((status.finish - now) / 1000)) or (status.text or ''))
  end
  statusRow:setVisible(#statusList > 0 and bar:isVisible())
  placeStatus()
  if #statusList > 0 then
    statusEvent = scheduleEvent(updateStatus, 250)
  end
end

local function onConditions(list)
  local now = g_clock.millis()
  statusList = {}
  for _, entry in ipairs(list or {}) do
    -- ms -1: condição sem fim (só o ícone, sem contagem)
    local ms = tonumber(entry.ms) or 0
    local status = {id = entry.id, icon = entry.icon, name = entry.name, desc = entry.desc, text = entry.text,
      dim = entry.dim == true}
    if ms > 0 then
      status.finish = now + ms
      statusList[#statusList + 1] = status
    elseif ms < 0 then
      statusList[#statusList + 1] = status
    end
  end
  removeEvent(statusEvent)
  updateStatus()
end

local function hide()
  hideCard()
  statusList = {}
  removeEvent(statusEvent)
  statusEvent = nil
  if statusRow then statusRow:hide() end
  passiveCooldowns = {}
  active = nil
  order = {}
  activeCid = 0
  cooldowns = {}
  if bar then bar:hide() end
end

local function onParty(data)
  autoOn = data.auto == true
  bar.tools.autoButton:setOn(autoOn)
  autoMegaOn = data.autoMega == true
  bar.tools.megaButton:setOn(autoMegaOn)
  autoTargetOn = data.autoTarget == true
  bar.tools.targetButton:setOn(autoTargetOn)
  local activeUid = tostring(data.active or '')
  local oldCid = activeCid
  activeCid = activeUid ~= '' and (tonumber(data.activeCid) or 0) or 0
  -- a Battle esconde a criatura que está fora (game_battle): atualiza quando ela muda
  if activeCid ~= oldCid and modules.game_battle and modules.game_battle.checkCreatures then
    modules.game_battle.checkCreatures()
  end
  if activeUid == '' then return hide() end
  for _, creature in ipairs(data.creatures or {}) do
    if tostring(creature.uid) == activeUid then
      return show(creature)
    end
  end
  hide()
end

-- ---------------------------------------------------------------- esferas na mochila

local filledIds = {}
local ballEvents = {}
-- último Pokémon visto em cada slot ([cid][slot] = {id, lookType, fainted}): ao reabrir a mochila ele aparece na hora,
-- sem esperar o servidor (que confirma logo depois e corrige se a esfera mudou de lugar)
local ballCache = {}

local function clearBallLook(widget)
  if widget.pokeLook then
    widget.pokeLook:destroy()
    widget.pokeLook = nil
  end
  widget:setItemVisible(true)
  widget:setOpacity(1)
end

local function setBallLook(widget, lookType, fainted)
  if not widget.pokeLook then
    widget.pokeLook = g_ui.createWidget('PokemonBallLook', widget)
  end
  widget.pokeLook:setOutfit({type = lookType})
  widget:setItemVisible(false)
  widget.pokeLook:setOpacity(fainted and 0.45 or 1)
end

-- desenha o que está no cache para as esferas do container (antes da resposta do servidor)
local function applyCachedLooks(container)
  local cache = ballCache[container:getId()]
  if not cache or not container.itemsPanel then return end
  local first = container.getFirstIndex and container:getFirstIndex() or 0
  for _, widget in ipairs(container.itemsPanel:getChildren()) do
    local slot = tonumber((widget:getId() or ''):match('^item(%d+)$'))
    local item = widget:getItem()
    local cached = slot and cache[first + slot]
    if cached and item and item:getId() == cached.id and not widget.pokeLook then
      setBallLook(widget, cached.lookType, cached.fainted)
    end
  end
end

-- pergunta ao servidor o Pokémon das esferas do container (e limpa os slots que não têm mais esfera)
local function requestBallLooks(container)
  if not container.itemsPanel then return end
  local first = container.getFirstIndex and container:getFirstIndex() or 0
  local cache = ballCache[container:getId()]
  local items = {}
  for _, widget in ipairs(container.itemsPanel:getChildren()) do
    local slot = tonumber((widget:getId() or ''):match('^item(%d+)$'))
    local item = widget:getItem()
    if slot and item and filledIds[item:getId()] then
      table.insert(items, {cid = container:getId(), slot = first + slot, id = item:getId()})
    else
      if slot and cache then cache[first + slot] = nil end
      if widget.pokeLook then clearBallLook(widget) end
    end
  end
  if #items > 0 then
    send('balllooks', {items = items})
  end
end

-- cada mudança no container reagenda o pedido (fechar e reabrir rápido não perde a abertura nova) e o pedido usa o
-- container aberto na hora, não o objeto antigo
local function scheduleBallLooks(container)
  if not container or next(filledIds) == nil then return end
  local id = container:getId()
  removeEvent(ballEvents[id])
  ballEvents[id] = scheduleEvent(function()
    ballEvents[id] = nil
    local current = g_game.getContainer(id)
    if current then
      applyCachedLooks(current)
      requestBallLooks(current)
    end
  end, 30)
end

local function onBallContainerOpen(container)
  if not container then return end
  -- o game_containers monta os slots no mesmo onOpen: o cache entra no próximo ciclo, antes do próximo quadro
  scheduleEvent(function()
    local current = g_game.getContainer(container:getId())
    if current then applyCachedLooks(current) end
  end, 0)
  scheduleBallLooks(container)
end

local function onBallLooks(list)
  for _, entry in ipairs(list or {}) do
    local container = g_game.getContainer(tonumber(entry.cid))
    if container and container.itemsPanel then
      local first = container.getFirstIndex and container:getFirstIndex() or 0
      local widget = container.itemsPanel:getChildById('item' .. (tonumber(entry.slot) - first))
      local item = widget and widget:getItem()
      if item and item:getId() == tonumber(entry.id) and tonumber(entry.lookType) and tonumber(entry.lookType) > 0 then
        setBallLook(widget, tonumber(entry.lookType), entry.fainted)
        ballCache[container:getId()] = ballCache[container:getId()] or {}
        ballCache[container:getId()][tonumber(entry.slot)] = {id = item:getId(), lookType = tonumber(entry.lookType),
          fainted = entry.fainted and true or false}
      end
    end
  end
end

local function refreshAllBallLooks()
  for _, container in pairs(g_game.getContainers()) do
    scheduleBallLooks(container)
  end
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if type(data) ~= 'table' or not bar then return end
  if data.action == 'party' then
    local hadIds = next(filledIds) ~= nil
    filledIds = {}
    for _, id in ipairs(data.filledIds or {}) do filledIds[tonumber(id)] = true end
    -- peças de set do Build: clique direito usa direto (game_interface)
    if modules.game_interface.setDirectUseIds then
      modules.game_interface.setDirectUseIds(data.directUse or {}, data.activeCid)
    end
    onParty(data)
    -- Poke Inventário mostra a mesma equipe
    if modules.game_pokeinventory and modules.game_pokeinventory.onParty then
      modules.game_pokeinventory.onParty(data)
    end
    -- Set Addon aberto acompanha a troca de Pokémon
    if modules.game_pokeaddon and modules.game_pokeaddon.onParty then
      modules.game_pokeaddon.onParty()
    end
    if not hadIds then refreshAllBallLooks() end
  elseif data.action == 'passivecd' then
    local ms = tonumber(data.ms) or 0
    if data.move and ms > 0 then
      passiveCooldowns[data.move] = {finish = g_clock.millis() + ms, duration = ms}
      if not tickEvent then updateCooldowns() end
    end
  elseif data.action == 'status' then
    -- vida da criatura que está fora (a cada ciclo do servidor): o Poke Inventário mostra
    if modules.game_pokeinventory and modules.game_pokeinventory.onStatus then
      modules.game_pokeinventory.onStatus(data)
    end
  elseif data.action == 'refresh' then
    -- algo mudou a equipe por fora do Domador (Enfermeira Joy curou): pede o party de novo
    send('open')
  elseif data.action == 'conditions' then
    onConditions(data.list)
  elseif data.action == 'mp' then
    if active and tostring(data.uid) == tostring(active.uid) then
      currentMp = tonumber(data.mp)
      active.mp, active.maxMp = data.mp, data.maxMp
      updateMpState()
    end
    -- barra de MP embaixo da vida do Pokémon no mapa (Creature::drawInformation)
    local summon = data.cid and g_map.getCreatureById(tonumber(data.cid))
    local maxMp = tonumber(data.maxMp) or 0
    if summon and maxMp > 0 then
      summon:setManaPercent(math.floor(math.max(0, math.min(1, (tonumber(data.mp) or 0) / maxMp)) * 100 + 0.5))
    end
    if modules.game_pokeinventory and modules.game_pokeinventory.onMp then
      modules.game_pokeinventory.onMp(data)
    end
  elseif data.action == 'movetext' then
    -- nome do golpe subindo em cima da criatura, na cor do tipo (desliga nas opções: showMoveNames)
    local options = modules.client_options
    if options and options.getOption and options.getOption('showMoveNames') == false then return end
    local creature = data.cid and g_map.getCreatureById(tonumber(data.cid))
    if creature and AnimatedText then
      local text = AnimatedText.create()
      text:setFont('creature-name')
      text:setText(tostring(data.name or ''))
      text:setRGBColor(data.color or '#ffffff')
      g_map.addThing(text, creature:getPosition(), -1)
    end
  elseif data.action == 'balllooks' then
    onBallLooks(data.list)
  elseif data.action == 'evolvechoice' then
    -- mais de uma evolução possível com as pedras da mochila: menu para escolher (manda {"to":"especie"})
    local menu = g_ui.createWidget('PopupMenu')
    menu:setGameMenu(true)
    for _, option in ipairs(data.options or {}) do
      menu:addOption(string.format('%s (%s)', option.name, option.stone), function() send('evolve', {to = option.to}) end)
    end
    menu:display(g_window.getMousePosition())
  elseif data.action == 'cooldown' then
    local slot = tonumber(data.slot)
    local ms = tonumber(data.ms) or 0
    if slot and ms > 0 then
      cooldowns[slot] = {finish = g_clock.millis() + ms, duration = ms}
      if not tickEvent then updateCooldowns() end
    end
  end
end

-- criatura que está fora (como veio no party: name, lookType, addons, addon...) e o id dela no mapa
function getActive()
  return active, activeCid
end

function useMove(position)
  local slot = order[position]
  if not active or not slot then return end
  local cd = cooldowns[slot]
  if cd and cd.finish > g_clock.millis() then return end
  send('move', {slot = slot})
end

function recall()
  send('recall')
end

function toggleHold()
  send('stop')
end

function toggleAuto()
  send('auto', {on = not autoOn})
end

function toggleAutoMega()
  send('automega', {on = not autoMegaOn})
end

function toggleAutoTarget()
  send('autotarget', {on = not autoTargetOn})
end

-- sqm visíveis para cada lado (o mapa muda de largura com a janela): o servidor usa para puxar a criatura que sai da
-- tela e para limitar o Order. Confere a cada 2 s e só manda quando muda
local VIEW_CHECK = 2000
local viewEvent = nil
local sentView = nil

local function checkView()
  local map = modules.game_interface.getMapPanel()
  if not map or not g_game.isOnline() then return end
  local dimension = map:getVisibleDimension()
  local x, y = math.floor(dimension.width / 2), math.floor(dimension.height / 2)
  local key = x .. 'x' .. y
  if key ~= sentView then
    sentView = key
    send('view', {x = x, y = y})
  end
end

local function onGameStart()
  send('open')
  ballCache = {}
  sentView = nil
  removeEvent(viewEvent)
  viewEvent = cycleEvent(checkView, VIEW_CHECK)
  checkView()
end

function init()
  bar = g_ui.loadUI('pokemon', modules.game_interface.getMapPanel())
  local settings = g_settings.getNode('game_pokemon')
  vertical = settings and (settings.vertical == true or settings.vertical == 'true') or false
  card = g_ui.createWidget('PokemonMoveCard', rootWidget)
  statusRow = g_ui.createWidget('PokemonStatusRow', bar:getParent())
  -- a fileira de status anda junto com a barra (arrastar, girar, mudar de tamanho)
  bar.onGeometryChange = placeStatus
  bar.onDragEnter = onDragEnter
  bar.onDragMove = onDragMove
  bar.onDragLeave = onDragLeave
  bar.onDoubleClick = onDoubleClick
  for position = 1, MAX_MOVES do
    local button = g_ui.createWidget('PokemonMove', bar.moves)
    button:setId('move' .. position)
    button.movePosition = position
    button.onClick = function() useMove(position) end
    button.onHoverChange = function(self, hovered)
      if hovered and self.move and not self.moveReference then
        showCard(self, self.move)
      else
        hideCard()
      end
    end
    -- arrastar um golpe e soltar sobre outro troca os dois de lugar
    button.onDragEnter = function(self)
      if not self:isEnabled() then return false end
      hideCard()
      self:setOpacity(0.5)
      return true
    end
    button.onDragLeave = function(self)
      self:setOpacity(1)
      return true
    end
    button.onDrop = function(self, dragged)
      if dragged and dragged.movePosition and dragged ~= self then
        swapMoves(dragged.movePosition, self.movePosition)
      end
      return true
    end
    moveButtons[position] = button
  end
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
  connect(g_game, {onGameStart = onGameStart, onGameEnd = hide})
  connect(Container, {onOpen = onBallContainerOpen, onUpdateItem = scheduleBallLooks, onAddItem = scheduleBallLooks,
    onRemoveItem = scheduleBallLooks, onSizeChange = scheduleBallLooks})
  if g_game.isOnline() then onGameStart() end
end

function terminate()
  removeEvent(viewEvent)
  viewEvent = nil
  removeEvent(statusEvent)
  statusEvent = nil
  if statusRow then
    statusRow:destroy()
    statusRow = nil
    statusWidgets = {}
  end
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  disconnect(g_game, {onGameStart = onGameStart, onGameEnd = hide})
  disconnect(Container, {onOpen = onBallContainerOpen, onUpdateItem = scheduleBallLooks, onAddItem = scheduleBallLooks,
    onRemoveItem = scheduleBallLooks, onSizeChange = scheduleBallLooks})
  for _, event in pairs(ballEvents) do removeEvent(event) end
  ballEvents = {}
  removeEvent(tickEvent)
  tickEvent = nil
  moveButtons = {}
  if card then
    card:destroy()
    card = nil
  end
  if bar then
    bar:destroy()
    bar = nil
  end
end
