-- PC Pokémon: guarda os Pokémon que não cabem na equipe (máximo 6 carregados). Abre falando "pc" com a Enfermeira Joy
-- ou pelo botão do Poke Inventário perto dela. Servidor: data/scripts/creaturescripts/pokepc.lua (regras em
-- data/scripts/lib/pokemon_pc.lua); ele sempre responde com as duas listas inteiras.

local OPCODE = 222
local PERFECTION_STOPS = { { 232, 72, 72 }, { 240, 200, 60 }, { 76, 217, 100 } }

local PAGE_SIZE = 6
-- filtro de tier: o primeiro é "Todos", os outros com o nome que o servidor manda (POKEMON_TIERS)
local TIERS = { 'Todos', 'Comum', 'Incomum', 'Raro', 'Épico', 'Lendário', 'Mítico' }

local window = nil
local data = nil
local searchText = ''
local tierFilter = 'Todos'
local page = 1

local function perfectionColor(percent)
  local t = math.max(0, math.min(100, percent)) / 50
  local from = PERFECTION_STOPS[t < 1 and 1 or 2]
  local to = PERFECTION_STOPS[t < 1 and 2 or 3]
  local k = t < 1 and t or t - 1
  return string.format('#%02x%02x%02x', math.floor(from[1] + (to[1] - from[1]) * k + 0.5),
    math.floor(from[2] + (to[2] - from[2]) * k + 0.5), math.floor(from[3] + (to[3] - from[3]) * k + 0.5))
end

local function send(action, extra)
  local protocol = g_game.getProtocolGame()
  if not protocol then return end
  local payload = extra or {}
  payload.action = action
  protocol:sendExtendedJSONOpcode(OPCODE, payload)
end

local function fillRow(row, creature, buttonText, onClick, enabled)
  row.frame.creature:setOutfit({ type = creature.lookType })
  OutfitCenter.apply(row.frame.creature, creature.lookType)
  row.frame.creature:setOpacity(creature.fainted and 0.4 or 1)
  row.name:setText((creature.shiny and 'Shiny ' or '') .. creature.name .. (creature.out and '  (fora)' or ''))
  row.info:setColoredText({ string.format('Level %d  ·  ', creature.level), '#8a91a3', '[' .. creature.tier .. ']', creature.tierColor,
    '  ·  ', '#8a91a3', creature.perfection .. '%', perfectionColor(creature.perfection),
    creature.fainted and '  ·  desmaiado' or '', '#e84848' })
  row.button:setText(buttonText)
  row.button:setEnabled(enabled)
  row.button.onClick = onClick
end

local function update()
  if not window or not data then return end
  local teamMax = data.teamMax or 6
  local team = data.team or {}
  local full = #team >= teamMax
  local panel = window.teamPanel
  panel.team:destroyChildren()
  for _, creature in ipairs(team) do
    local row = g_ui.createWidget('PcRow', panel.team)
    fillRow(row, creature, 'Guardar', function() send('deposit', { uid = creature.uid }) end, true)
  end
  panel.teamCount:setText(string.format('%d/%d', #team, teamMax))
  panel.teamCount:setColor(full and '#ffca40' or '#8a91a3')

  -- PC: busca pelo nome/espécie e filtro de tier, PAGE_SIZE por página
  local stored = window.storedPanel
  stored.stored:destroyChildren()
  local wanted = searchText:lower()
  local list = {}
  for _, creature in ipairs(data.stored or {}) do
    local nameOk = wanted == '' or creature.name:lower():find(wanted, 1, true) or creature.species:lower():find(wanted, 1, true)
    local tierOk = tierFilter == 'Todos' or creature.tier == tierFilter
    if nameOk and tierOk then
      list[#list + 1] = creature
    end
  end
  local pages = math.max(1, math.ceil(#list / PAGE_SIZE))
  page = math.max(1, math.min(page, pages))
  for i = (page - 1) * PAGE_SIZE + 1, math.min(#list, page * PAGE_SIZE) do
    local creature = list[i]
    local row = g_ui.createWidget('PcRow', stored.stored)
    fillRow(row, creature, 'Retirar', function() send('withdraw', { uid = creature.uid }) end, not full)
    if full then row.button:setTooltip('Equipe cheia: guarde um Pokémon antes') end
  end
  local total = #(data.stored or {})
  stored.storedCount:setText(#list == total and tostring(total) or string.format('%d de %d', #list, total))
  stored.emptyStored:setVisible(#list == 0)
  stored.emptyStored:setText(total == 0 and 'Nenhum Pokémon guardado.' or 'Nenhum Pokémon com esse filtro.')
  stored.pageLabel:setText(string.format('Página %d/%d', page, pages))
  stored.prevPage:setEnabled(page > 1)
  stored.nextPage:setEnabled(page < pages)
end

local function onPc(protocol, opcode, payload)
  if type(payload) ~= 'table' then return end
  if payload.action == 'openrequest' then
    send('open')
  elseif payload.action == 'list' then
    data = payload
    window:show()
    window:raise()
    window:focus()
    update()
  elseif payload.action == 'close' then
    hide()
  end
end

-- pedido de abrir (botão do Poke Inventário): o servidor confere se está perto da Enfermeira Joy
function open()
  send('open')
end

function hide()
  if window then window:hide() end
end

function init()
  window = g_ui.displayUI('pokepc')
  window:hide()
  window.onEscape = hide
  local panel = window.storedPanel
  panel.search.onTextChange = function(self, text)
    searchText = text or ''
    page = 1
    update()
  end
  for _, name in ipairs(TIERS) do
    panel.tierFilter:addOption(name)
  end
  -- o handler entra depois das opções: o primeiro addOption já dispara onOptionChange
  panel.tierFilter.onOptionChange = function(self, text)
    tierFilter = text or 'Todos'
    page = 1
    update()
  end
  panel.prevPage.onClick = function() page = page - 1 update() end
  panel.nextPage.onClick = function() page = page + 1 update() end
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onPc)
  connect(g_game, { onGameEnd = hide })
end

function terminate()
  disconnect(g_game, { onGameEnd = hide })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  if window then
    window:destroy()
    window = nil
  end
end
