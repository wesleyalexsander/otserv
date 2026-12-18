-- Set Addon: no menu do clique direito (Ctrl + clique direito no controle clássico) da criatura do Domador que está
-- fora da esfera, escolhe a aparência dela: a forma normal ou um dos addons. As aparências e o addon atual vêm do
-- party do Domador (modules/game_pokemon, campos addons e addon); a escolha vai para o servidor
-- ({"action":"addon","data":{"index":n}}, Pokemon.setAddon), que troca o outfit e guarda na esfera.
-- Layout (pokeaddon.otui): opções de 64x82 numa grade de 4 colunas; a janela cresce uma linha (88) por linha.

local MENU_CATEGORY = 'pokeaddon'
local MENU_OPTION = 'Set Addon'
local COLUMNS = 4
local ROW_HEIGHT = 88
local BASE_HEIGHT = 200 -- janela com uma linha de opções

local window = nil

function hide()
  if window then window:hide() end
end

local function isOwnCreature(creature)
  if not creature or not modules.game_pokemon then return false end
  local active, cid = modules.game_pokemon.getActive()
  return active ~= nil and cid ~= 0 and creature:getId() == cid
end

-- a janela continua aberta depois de escolher: o destaque passa para a escolhida na hora (o party do servidor
-- confirma em seguida)
local function choose(index)
  modules.game_pokemon.send('addon', {index = index})
  local active = modules.game_pokemon.getActive()
  if active then
    active.addon = index
    show()
  end
end

-- monta a lista da criatura que está fora; sem nenhuma, fecha
local function fill()
  local active = modules.game_pokemon and modules.game_pokemon.getActive()
  if not active then
    hide()
    return false
  end
  local looks = active.addons or {}
  if #looks == 0 then
    looks = {active.lookType}
  end
  local current = tonumber(active.addon) or 0

  window.subtitle:setText(string.format('%s - %d aparência%s', active.name or '', #looks, #looks == 1 and '' or 's'))
  window.options:destroyChildren()
  for i, look in ipairs(looks) do
    local index = i - 1
    local option = g_ui.createWidget('PokeAddonOption', window.options)
    option.frame.creature:setOutfit({type = look})
    option.caption:setText(index == 0 and tr('Normal') or tr('Addon') .. ' ' .. index)
    if index == current then
      option.frame:setImageSource('/images/game/pokeinventory/slot_active')
      option.caption:setColor('#f1f3f8')
    end
    option.onClick = function() choose(index) end
    option.onHoverChange = function(widget, hovered)
      if index ~= current then
        widget.frame:setImageSource(hovered and '/images/game/pokeinventory/slot_hover' or '/images/game/pokeinventory/slot')
      end
    end
  end
  local rows = math.max(1, math.ceil(#looks / COLUMNS))
  window.options:setHeight(rows * ROW_HEIGHT - 6)
  window:setHeight(BASE_HEIGHT + (rows - 1) * ROW_HEIGHT)
  return true
end

function show()
  if not fill() then return end
  window:show()
  window:raise()
  window:focus()
end

-- chamado pelo game_pokemon a cada party: com a janela aberta, atualiza a lista sem roubar o foco. Trocar de Pokémon
-- fecha a janela: o servidor recolhe o que está fora antes de soltar o outro (Pokemon.release -> Pokemon.recall), e o party
-- do meio, sem ninguém fora, faz o fill() fechar
function onParty()
  if window and window:isVisible() then
    fill()
  end
end

function init()
  window = g_ui.displayUI('pokeaddon')
  window:hide()
  modules.game_interface.addMenuHook(MENU_CATEGORY, tr(MENU_OPTION), function(menuPosition, lookThing, useThing, creatureThing)
    show()
  end, function(menuPosition, lookThing, useThing, creatureThing)
    return isOwnCreature(creatureThing)
  end)
  connect(g_game, {onGameEnd = hide})
end

function terminate()
  modules.game_interface.removeMenuHook(MENU_CATEGORY, tr(MENU_OPTION))
  disconnect(g_game, {onGameEnd = hide})
  if window then
    window:destroy()
    window = nil
  end
end
