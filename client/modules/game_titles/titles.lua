-- Títulos do treinador e do Pokémon: o jogador escolhe um título para ele e outro para o Pokémon que está fora da
-- esfera. Botão no menu do topo.
-- Servidor: data/scripts/creaturescripts/titles.lua (lista, requisitos e onde fica salvo). Quem desenha acima do nome
-- é o game_creatureforms (campo title das formas, opcode 218), para todo mundo que está vendo.
-- Protocolo: {action="open"} e {action="set", target="player"|"pokemon", title=id ou ""}; o servidor sempre
-- responde com {action="state", ...}.

local OPCODE = 225
local NAME_COLOR = '#4cdc6a' -- cor do nome no mapa (Creature::drawInformation)
-- primeira linha: tira o título
local NONE = { id = '', name = 'Nenhum', desc = 'Sem título acima do nome.', color = '#8a91a3', target = 'both',
  unlocked = true, need = '' }

local EFFECT_NAMES = {
  glitch = 'Glitch', rainbow = 'Arco-íris', gold = 'Dourado', fire = 'Fogo', wave = 'Onda', neon = 'Neon',
  ice = 'Gelo', shadow = 'Sombra',
}
local ANIMATION_INTERVAL = 60 -- ms entre quadros da prévia animada

local window = nil
local topButton = nil
local state = nil        -- último estado do servidor
local target = 'player'  -- aba: 'player' ou 'pokemon'
local selected = {}      -- título escolhido na lista e ainda não usado, por aba
local animation = nil    -- evento da prévia animada
local previewTitle = nil -- título na prévia (para a animação)

-- ------------------------------------------------------------------ prévia do efeito
-- As mesmas contas do C++ (drawTitleEffect em creature.cpp), letra por letra com setColoredText. A onda e o
-- tremor do glitch mexem o rótulo inteiro, porque o rótulo não desloca letras separadas.

local function rgb(r, g, b)
  return string.format('#%02x%02x%02x', math.floor(math.max(0, math.min(255, r)) + 0.5),
    math.floor(math.max(0, math.min(255, g)) + 0.5), math.floor(math.max(0, math.min(255, b)) + 0.5))
end

local function mix(a, b, t)
  t = math.max(0, math.min(1, t))
  return { a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t, a[3] + (b[3] - a[3]) * t }
end

local function hue(h)
  h = h - math.floor(h)
  local r = math.max(0, math.min(1, math.abs(h * 6 - 3) - 1))
  local g = math.max(0, math.min(1, 2 - math.abs(h * 6 - 2)))
  local b = math.max(0, math.min(1, 2 - math.abs(h * 6 - 4)))
  return { (0.25 + r * 0.75) * 255, (0.25 + g * 0.75) * 255, (0.25 + b * 0.75) * 255 }
end

local function hash1(x)
  local v = math.sin(x * 12.9898) * 43758.5453
  return v - math.floor(v)
end

local EFFECT_COLOR = {
  rainbow = function(i, t) return hue(t * 0.35 + i * 0.07) end,
  gold = function(i, t, count)
    local sheen = math.fmod(t * 9, count + 8) - 4
    local gold = mix({ 215, 140, 30 }, { 255, 210, 80 }, 0.5 + 0.5 * math.sin(i * 0.9 + t * 2))
    return mix(gold, { 255, 252, 225 }, 1 - math.abs(i - sheen) / 1.6)
  end,
  fire = function(i, t)
    local n = 0.5 + 0.5 * math.sin(t * 9 + i * 1.7 + math.sin(t * 13 + i) * 1.3)
    if n < 0.5 then return mix({ 255, 55, 20 }, { 255, 150, 30 }, n * 2) end
    return mix({ 255, 150, 30 }, { 255, 235, 100 }, (n - 0.5) * 2)
  end,
  ice = function(i, t)
    if hash1(i * 7 + math.floor(t * 3)) > 0.86 then return { 255, 255, 255 } end
    return mix({ 110, 195, 255 }, { 225, 248, 255 }, 0.5 + 0.5 * math.sin(i * 0.6 - t * 2))
  end,
  neon = function(i, t)
    local dim = hash1(math.floor(t * 10)) > 0.93 and 0.45 or 1
    local c = mix({ 255, 60, 200 }, { 40, 230, 255 }, 0.5 + 0.5 * math.sin(t * 1.5 + i * 0.25))
    return { c[1] * dim, c[2] * dim, c[3] * dim }
  end,
  shadow = function(i, t) return mix({ 95, 35, 145 }, { 200, 130, 255 }, 0.5 + 0.5 * math.sin(t * 2 - i * 0.35)) end,
}

-- títulos dos tipos (type_<tipo>): só as cores por letra; no mapa (C++) as letras também sobem, descem e tremem
local function wave01(x) return 0.5 + 0.5 * math.sin(x) end
local function near(i, pos, width) return 1 - math.abs(i - pos) / width end
local WHITE = { 255, 255, 255 }

-- Cristal e Ouro: cores do tipo com um feixe de luz passando (no mapa ainda tem o brilho em volta das letras)
local SHINE = {
  crystal = { { 80, 185, 215 }, { 165, 232, 248 }, { 240, 253, 255 } },
  gold = { { 185, 120, 30 }, { 240, 190, 75 }, { 255, 246, 205 } },
}
local function shine(colors, i, t, n)
  local k = math.max(0, 1 - math.abs(i - (math.fmod(t * 9, n + 24) - 6)) / 3)
  return mix(mix(colors[1], colors[2], wave01(i * 0.7 - t * 1.5)), colors[3], k * k * (3 - 2 * k))
end

local TYPE_COLOR = {
  normal = function(i, t, n)
    return mix(mix({ 150, 155, 160 }, { 225, 228, 232 }, wave01(i * 0.5 - t * 1.5)), WHITE,
      near(i, math.fmod(t * 6, n + 10) - 5, 1.5))
  end,
  fire = function(i, t)
    local k = wave01(t * 8 + i * 1.9 + math.sin(t * 11 + i) * 1.5)
    if k < 0.5 then return mix({ 235, 60, 25 }, { 255, 140, 40 }, k * 2) end
    return mix({ 255, 140, 40 }, { 255, 220, 120 }, (k - 0.5) * 2)
  end,
  water = function(i, t)
    local s = math.sin(t * 4 - i * 0.5)
    if s > 0.85 then return { 235, 248, 255 } end
    return mix({ 55, 135, 225 }, { 150, 215, 255 }, 0.5 + 0.5 * s)
  end,
  grass = function(i, t) return mix({ 70, 170, 80 }, { 175, 235, 120 }, wave01(t * 1.3 + i * 0.4)) end,
  electric = function(i, t, n)
    if math.abs(i - (math.fmod(t * 25, n + 35) - 2)) < 1.2 then return { 235, 250, 255 } end
    if hash1(i * 3 + math.floor(t * 14)) > 0.9 then return WHITE end
    return mix({ 250, 215, 80 }, { 255, 240, 170 }, wave01(t * 3 + i))
  end,
  ice = function(i, t, n)
    if hash1(i * 7 + math.floor(t * 4)) > 0.9 then return WHITE end
    if i < math.fmod(t * 0.45, 1.4) * (n + 4) - 2 then return { 215, 245, 255 } end
    return mix({ 95, 190, 225 }, { 150, 220, 240 }, wave01(t * 2 + i))
  end,
  fighting = function(i, t)
    if math.fmod(t, 1.3) < 0.14 then return { 255, 205, 205 } end
    return mix({ 195, 45, 70 }, { 255, 115, 115 }, wave01(t * 4 + i * 0.2))
  end,
  poison = function(i, t)
    local b = math.max(0, math.sin(t * 3 + hash1(i + 1) * 6.283)) ^ 6
    if b > 0.5 then return { 165, 240, 120 } end
    return mix({ 145, 80, 200 }, { 205, 145, 235 }, wave01(t * 1.5 + i * 0.5))
  end,
  ground = function(i, t)
    return mix({ 165, 105, 60 }, { 230, 175, 115 }, hash1(i * 2.3 + 4) * 0.7 + 0.3 * wave01(t + i))
  end,
  flying = function(i, t, n)
    return mix({ 140, 175, 235 }, { 240, 247, 255 }, near(i, math.fmod(t * 7, n + 12) - 6, 2.5))
  end,
  psychic = function(i, t) return mix({ 250, 120, 150 }, { 215, 140, 255 }, wave01(t * 2 + i * 0.3)) end,
  bug = function(i, t)
    return mix({ 120, 165, 40 }, { 230, 255, 125 }, math.max(0, math.sin(t * 2.5 + hash1(i + 3) * 20)) ^ 3)
  end,
  rock = function(i, t, n)
    local c = mix({ 145, 135, 105 }, { 215, 205, 160 }, hash1(i * 2.1 + 1))
    return mix(c, { 240, 235, 210 }, math.max(0, near(i, math.fmod(t * 3, n + 10) - 5, 2)) * 0.7)
  end,
  ghost = function(i, t)
    -- no C++ a letra fica transparente; aqui escurece no lugar
    local a = 0.35 + 0.65 * wave01(t * 1.6 - i * 0.45)
    return mix({ 45, 45, 70 }, mix({ 140, 145, 230 }, { 220, 215, 255 }, wave01(t * 0.8 + i * 0.2)), a)
  end,
  dragon = function(i, t, n)
    local p = math.fmod(t, 2.6) / 2.6
    local k = p < 0.65 and p / 0.65 or 1 - (p - 0.65) / 0.35
    local c = mix({ 30, 85, 185 }, { 70, 140, 235 }, 0.35 + 0.65 * k * k * (3 - 2 * k))
    local s = math.max(0, 1 - math.abs(i - (math.fmod(t * 4, n + 14) - 5)) / 4)
    return mix(c, { 185, 215, 255 }, s * s * 0.75)
  end,
  dark = function(i, t, n) return mix({ 75, 72, 90 }, { 210, 205, 235 }, near(i, wave01(t * 1.2) * (n - 1), 3)) end,
  steel = function(i, t, n)
    return mix(mix({ 105, 145, 155 }, { 180, 205, 215 }, wave01(i * 0.8)), WHITE, near(i, math.fmod(t * 14, n + 22) - 4, 1))
  end,
  fairy = function(i, t)
    if hash1(i * 11 + math.floor(t * 5)) > 0.85 then return WHITE end
    return mix({ 240, 145, 215 }, { 255, 205, 240 }, wave01(t * 2 - i * 0.4))
  end,
  crystal = function(i, t, n) return shine(SHINE.crystal, i, t, n) end,
  gold = function(i, t, n) return shine(SHINE.gold, i, t, n) end,
}
local TYPE_EFFECT_NAMES = {
  normal = 'Prata', fire = 'Brasas', water = 'Maré', grass = 'Folhagem', electric = 'Faísca', ice = 'Congelando',
  fighting = 'Impacto', poison = 'Bolhas', ground = 'Tremor', flying = 'Vento', psychic = 'Aura Psíquica',
  bug = 'Vagalumes', rock = 'Rocha', ghost = 'Assombração', dragon = 'Fôlego do Dragão', dark = 'Penumbra',
  steel = 'Metal', fairy = 'Estrelinhas', crystal = 'Brilho de Cristal', gold = 'Brilho de Ouro',
}
for type, colorAt in pairs(TYPE_COLOR) do
  EFFECT_COLOR['type_' .. type] = colorAt
  EFFECT_NAMES['type_' .. type] = TYPE_EFFECT_NAMES[type]
end

-- letras do texto em UTF-8 (acentos contam como uma letra)
local function letters(text)
  local list = {}
  for letter in text:gmatch('[%z\1-\127\194-\244][\128-\191]*') do
    list[#list + 1] = letter
  end
  return list
end

local function animatePreview()
  local tag = window and window.preview.titleTag
  if not tag or not previewTitle then return end
  local t = g_clock.millis() / 1000
  local effect = previewTitle.effect or ''
  local colorAt = EFFECT_COLOR[effect]
  tag:setMarginBottom(1)
  tag:setMarginLeft(0)
  if colorAt then
    local parts = {}
    local list = letters(previewTitle.name)
    for i, letter in ipairs(list) do
      local c = colorAt(i - 1, t, #list)
      parts[#parts + 1] = letter
      parts[#parts + 1] = rgb(c[1], c[2], c[3])
    end
    tag:setColoredText(parts)
  elseif effect == 'wave' then
    tag:setText(previewTitle.name)
    tag:setColor(previewTitle.color)
    tag:setMarginBottom(1 + math.floor(math.sin(t * 6) * 2 + 0.5))
  elseif effect == 'glitch' then
    local burst = math.fmod(t, 1.7) < 0.28
    tag:setText(previewTitle.name)
    tag:setColor(burst and (hash1(math.floor(t * 20)) > 0.5 and '#ff2846' or '#28e6ff') or previewTitle.color)
    if burst then
      tag:setMarginLeft(math.floor((hash1(math.floor(t * 20)) - 0.5) * 8 + 0.5))
    end
  end
end

local function stopAnimation()
  removeEvent(animation)
  animation = nil
end

local function startAnimation(title)
  previewTitle = title
  if title.effect and title.effect ~= '' then
    if not animation then
      animation = cycleEvent(animatePreview, ANIMATION_INTERVAL)
    end
    animatePreview()
  else
    stopAnimation()
  end
end

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

-- títulos que servem para a aba atual
local function titleList()
  local list = { NONE }
  for _, title in ipairs(state and state.titles or {}) do
    if title.target == 'both' or title.target == target then
      list[#list + 1] = title
    end
  end
  return list
end

local function findTitle(id)
  for _, title in ipairs(titleList()) do
    if title.id == id then return title end
  end
  return NONE
end

local function currentTitle()
  if not state then return '' end
  if target == 'pokemon' then
    return state.pokemon and state.pokemon.title or ''
  end
  return state.player or ''
end

-- quem está na aba (nil se o Pokémon não está fora ou não está na tela)
local function targetCreature()
  if target == 'pokemon' then
    if not state or not state.pokemon then return nil end
    return g_map.getCreatureById(state.pokemon.cid)
  end
  return g_game.getLocalPlayer()
end

-- pílula que desenha o próprio texto (largura pelo texto)
local function setBadge(badge, text, color)
  badge:setText(text)
  badge:setColor(color)
  badge:setWidth(badge:getTextSize().width + 16)
  badge:setVisible(true)
end

local function updatePreview()
  local preview = window.preview
  local creature = targetCreature()
  local id = selected[target] or currentTitle()
  local title = findTitle(id)
  preview.creature:setVisible(creature ~= nil)
  preview.nameTag:setVisible(creature ~= nil)
  preview.titleTag:setVisible(creature ~= nil and id ~= '')
  preview.emptyText:setVisible(creature == nil)
  if creature then
    local outfit = creature:getOutfit()
    outfit.mount = 0
    outfit.shader = ''
    preview.creature:setOutfit(outfit)
    preview.nameTag:setText(creature:getName())
    preview.titleTag:setText(title.name)
    preview.titleTag:setColor(title.color)
    startAnimation(title)
  else
    stopAnimation()
  end
  preview.titleName:setText(title.name)
  preview.titleName:setColor(id ~= '' and title.color or '#f1f3f8')
  local effectName = EFFECT_NAMES[title.effect or '']
  preview.titleDesc:setText((title.desc or '') .. (effectName and ('\nEfeito: ' .. effectName) or ''))

  local using = id == currentTitle()
  local button = preview.applyButton
  button:setEnabled(creature ~= nil and title.unlocked and not using)
  if not title.unlocked then
    button:setText(title.need ~= '' and title.need or 'Bloqueado')
  elseif using then
    button:setText(id == '' and 'Sem título' or 'Em uso')
  else
    button:setText(id == '' and 'Tirar' or 'Usar')
  end
end

local function updateList()
  local list = window.gallery.list
  local current = currentTitle()
  local chosen = selected[target] or current
  list:destroyChildren()
  local titles = titleList()
  local unlocked = 0
  for _, title in ipairs(titles) do
    if title.id ~= '' and title.unlocked then unlocked = unlocked + 1 end
    local row = g_ui.createWidget('TtRow', list)
    row.titleId = title.id
    row.name:setText(title.name)
    row.name:setColor(title.unlocked and title.color or '#6f7890')
    local effectName = EFFECT_NAMES[title.effect or '']
    row.desc:setText((title.desc or '') .. (effectName and ('  ·  Efeito: ' .. effectName) or ''))
    row:setOn(title.id == chosen)
    if title.id == current then
      setBadge(row.badge, 'EM USO', '#4cd964')
    elseif not title.unlocked then
      setBadge(row.badge, title.need ~= '' and title.need or 'Bloqueado', '#8a91a3')
    end
    row.onClick = function() modules.game_titles.choose(title.id) end
  end
  window.gallery.galleryCount:setText(string.format('%d de %d liberados', unlocked, #titles - 1))
end

local function refresh()
  if not window or not window:isVisible() then return end
  window.playerTab:setOn(target == 'player')
  window.pokemonTab:setOn(target == 'pokemon')
  updateList()
  updatePreview()
end

function choose(id)
  selected[target] = id
  for _, row in ipairs(window.gallery.list:getChildren()) do
    row:setOn(row.titleId == id)
  end
  updatePreview()
end

function showTarget(name)
  target = name
  refresh()
end

function apply()
  local id = selected[target]
  if id == nil or id == currentTitle() then return end
  send('set', { target = target, title = id })
end

local function onState(protocol, opcode, data)
  if type(data) ~= 'table' or data.action ~= 'state' then return end
  state = data
  -- o que já está em uso deixa de ser escolha pendente
  for key in pairs(selected) do
    local current = key == 'pokemon' and (state.pokemon and state.pokemon.title or '') or (state.player or '')
    if selected[key] == current then selected[key] = nil end
  end
  refresh()
end

function show()
  if not g_game.isOnline() then return end
  window:show()
  window:raise()
  window:focus()
  if topButton then topButton:setOn(true) end
  selected = {}
  refresh()
  send('open')
end

function hide()
  stopAnimation()
  if window then window:hide() end
  if topButton then topButton:setOn(false) end
end

function toggle()
  if window:isVisible() then hide() else show() end
end

-- o servidor manda o estado quando o Pokémon sai da esfera, antes de ele aparecer no mapa: atualiza quando aparece
local function onCreatureAppear(creature)
  if state and state.pokemon and creature:getId() == state.pokemon.cid then
    refresh()
  end
end

local function onGameEnd()
  hide()
  state = nil
  selected = {}
end

function init()
  window = g_ui.displayUI('titles')
  window:hide()
  window.onEscape = hide
  window.preview.nameTag:setColor(NAME_COLOR)
  topButton = modules.client_topmenu.addRightGameToggleButton('titlesButton', 'Títulos',
    '/images/topbuttons/titles', toggle, false, 15)
  topButton:setOn(false)
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onState)
  connect(g_game, { onGameEnd = onGameEnd })
  connect(Creature, { onAppear = onCreatureAppear })
end

function terminate()
  disconnect(g_game, { onGameEnd = onGameEnd })
  disconnect(Creature, { onAppear = onCreatureAppear })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if window then
    window:destroy()
    window = nil
  end
end
