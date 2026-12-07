-- Poke Inventário: só a interface (pokeinventory.otui), sem back-end, no modelo do inventário do PKMD. Os valores são
-- de exemplo; quem ligar no servidor preenche pelos ids do otui:
--   hero (image-source hero_day / hero_night pelo horário), name, level, portrait.creature, portrait.sleep (Zz),
--   hpValue, hpMax, hpBar.fill, mpBar.fill (energia), clock, avg
--   barra de atalhos (tools): climatic (ícone weather_<clima>), mochilaCap, avgInfo, tmButton, evolveButton, up, down
--   equipe (team): cada slot tem creature, a barrinha de vida (fill, bar_mini_hp ou bar_mini_low), o selo assist (P2)
--   e o desmaiado: creature com opacity 0.35, barra sem fill e o selo fainted (KO)
--   ações: slots de chave, cabeça, mochila, pokébola e autoball (item de exemplo); Pokédex, PokéStop e Order
-- Layout do card: tudo preso ao topo e à esquerda do próprio card (sem âncora entre irmãos que volte), barras com
-- o preenchimento em "fill" (largura = valor), chips desenham o próprio texto (text-offset com o ícone à esquerda).

local window = nil
local button = nil

function toggle()
  if not window then return end
  if button:isOn() then
    window:close()
  else
    window:open()
  end
end

-- criaturas e itens de exemplo (&exampleOutfit / &exampleItem no otui, ids do client): só valem depois que o .dat é
-- carregado, no login (antes disso o Creature::setOutfit descarta o looktype), então são aplicados ao entrar no jogo
local function applyExampleOutfits()
  if not window then return end
  for _, widget in ipairs(window:recursiveGetChildren()) do
    if widget.exampleOutfit then
      widget:setOutfit({type = tonumber(widget.exampleOutfit)})
    end
    if widget.exampleItem then
      local item = widget:getChildById('item')
      if item then item:setItemId(tonumber(widget.exampleItem)) end
    end
  end
end

function onMiniWindowOpen()
  if button then button:setOn(true) end
end

function onMiniWindowClose()
  if button then button:setOn(false) end
end

function init()
  window = g_ui.loadUI('pokeinventory', modules.game_interface.getRightPanel())
  window.onOpen = onMiniWindowOpen
  window.onClose = onMiniWindowClose
  window:disableResize()
  button = modules.client_topmenu.addRightGameToggleButton('pokeInventoryButton', tr('Poke Inventário'),
    '/images/game/pokeinventory/ball_icon', toggle)
  window:setup()
  button:setOn(window:isVisible())
  connect(g_game, {onGameStart = applyExampleOutfits})
  if g_game.isOnline() then
    applyExampleOutfits()
  end
end

function terminate()
  disconnect(g_game, {onGameStart = applyExampleOutfits})
  if window then
    window:destroy()
    window = nil
  end
  if button then
    button:destroy()
    button = nil
  end
end
