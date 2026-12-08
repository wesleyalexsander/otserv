-- Shaders do personagem e do Pokémon: o jogador escolhe um efeito (ouro, gelo, neon...) para ele e outro para o
-- Pokémon que está fora da esfera. Botão no menu do topo.
-- Servidor: data/scripts/creaturescripts/outfitshaders.lua (lista, o que está liberado e onde fica salvo). Quem
-- desenha no mapa é o game_creatureforms (campo shader das formas, opcode 218), para todo mundo que está vendo.
-- Os arquivos dos shaders são client/data/shaders/outfit_<id>.frag, registrados no game_shaders.
-- Protocolo: {action="open"} e {action="set", target="player"|"pokemon", shader=id ou ""}; o servidor sempre
-- responde com {action="state", ...}.

local OPCODE = 224
local SHADER_PREFIX = 'outfit_'
-- primeiro card: tira o shader
local NONE = { id = '', name = 'Nenhum', desc = 'Aparência normal, sem efeito.', unlocked = true }

local window = nil
local topButton = nil
local state = nil        -- último estado do servidor
local target = 'player'  -- aba: 'player' ou 'pokemon'
local selected = {}      -- shader escolhido na galeria e ainda não aplicado, por aba

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

local function shaderList()
  local list = { NONE }
  for _, shader in ipairs(state and state.shaders or {}) do
    list[#list + 1] = shader
  end
  return list
end

local function findShader(id)
  for _, shader in ipairs(shaderList()) do
    if shader.id == id then return shader end
  end
  return NONE
end

-- shader aplicado hoje na aba atual
local function currentShader()
  if not state then return '' end
  if target == 'pokemon' then
    return state.pokemon and state.pokemon.shader or ''
  end
  return state.player or ''
end

-- outfit de quem está na aba, sem shader (nil se o Pokémon não está fora ou não está na tela)
local function targetOutfit()
  local creature
  if target == 'pokemon' then
    if not state or not state.pokemon then return nil end
    creature = g_map.getCreatureById(state.pokemon.cid)
  else
    creature = g_game.getLocalPlayer()
  end
  if not creature then return nil end
  local outfit = creature:getOutfit()
  outfit.mount = 0
  return outfit
end

local function setPreview(widget, outfit, id)
  local copy = {}
  for key, value in pairs(outfit) do copy[key] = value end
  copy.shader = id ~= '' and SHADER_PREFIX .. id or ''
  widget:setOutfit(copy)
end

-- pílula que desenha o próprio texto (largura pelo texto)
local function setBadge(badge, text, color)
  badge:setText(text)
  badge:setColor(color)
  badge:setWidth(badge:getTextSize().width + 14)
  badge:setVisible(true)
end

local function updatePreview()
  local preview = window.preview
  local outfit = targetOutfit()
  local id = selected[target] or currentShader()
  local shader = findShader(id)
  preview.creature:setVisible(outfit ~= nil)
  preview.emptyText:setVisible(outfit == nil)
  if outfit then
    setPreview(preview.creature, outfit, id)
  end
  if target == 'pokemon' then
    preview.targetName:setText(state and state.pokemon and state.pokemon.name or 'Nenhum Pokémon fora')
  else
    local player = g_game.getLocalPlayer()
    preview.targetName:setText(player and player:getName() or '')
  end
  preview.shaderName:setText(shader.name)
  preview.shaderDesc:setText(shader.desc or '')

  local applied = id == currentShader()
  local button = preview.applyButton
  button:setEnabled(outfit ~= nil and shader.unlocked and not applied)
  if not shader.unlocked then
    button:setText('Bloqueado')
  elseif applied then
    button:setText(id == '' and 'Sem shader' or 'Em uso')
  else
    button:setText(id == '' and 'Remover' or 'Aplicar')
  end
end

local function updateGallery()
  local list = window.gallery.list
  local outfit = targetOutfit()
  local current = currentShader()
  local chosen = selected[target] or current
  list:destroyChildren()
  for _, shader in ipairs(shaderList()) do
    local card = g_ui.createWidget('OsCard', list)
    card.name:setText(shader.name)
    card:setTooltip(shader.desc or '')
    card:setOn(shader.id == chosen)
    if outfit then
      setPreview(card.creature, outfit, shader.id)
    end
    card.creature:setVisible(outfit ~= nil)
    if shader.id == current then
      setBadge(card.badge, 'EM USO', '#4cd964')
    elseif not shader.unlocked then
      setBadge(card.badge, 'BLOQUEADO', '#8a91a3')
      card.creature:setOpacity(0.45)
      card.name:setColor('#6f7890')
    end
    card.shaderId = shader.id
    card.onClick = function() modules.game_outfitshaders.choose(shader.id) end
  end
end

local function refresh()
  if not window or not window:isVisible() then return end
  window.playerTab:setOn(target == 'player')
  window.pokemonTab:setOn(target == 'pokemon')
  updateGallery()
  updatePreview()
end

function choose(id)
  selected[target] = id
  for _, card in ipairs(window.gallery.list:getChildren()) do
    card:setOn(card.shaderId == id)
  end
  updatePreview()
end

function showTarget(name)
  target = name
  refresh()
end

function apply()
  local id = selected[target]
  if id == nil or id == currentShader() then return end
  send('set', { target = target, shader = id })
end

local function onState(protocol, opcode, data)
  if type(data) ~= 'table' or data.action ~= 'state' then return end
  state = data
  -- o que foi aplicado deixa de ser escolha pendente
  for key in pairs(selected) do
    local current = key == 'pokemon' and (state.pokemon and state.pokemon.shader or '') or (state.player or '')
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
  window = g_ui.displayUI('outfitshaders')
  window:hide()
  window.onEscape = hide
  topButton = modules.client_topmenu.addRightGameToggleButton('outfitShadersButton', 'Shaders',
    '/images/topbuttons/outfitshaders', toggle, false, 14)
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
