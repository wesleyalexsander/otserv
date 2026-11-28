-- acoes especiais que uma hotkey pode executar (alem de mensagem e item)
extraHotkeys = {}

function addExtraHotkey(name, description, callback)
  table.insert(extraHotkeys, {
    name = name:lower(),
    description = description,
    callback = callback
  })
end

local function attackFromBattleList(step)
  if not modules.game_battle then return end
  local creatures = {}
  local current = nil
  for _, child in ipairs(modules.game_battle.battlePanel:getChildren()) do
    if not child.creature or not child:isOn() then
      break
    end
    table.insert(creatures, child.creature)
    if child.creature == g_game.getAttackingCreature() then
      current = #creatures
    end
  end
  if #creatures == 0 then return end

  local index
  if current then
    index = (current - 1 + step) % #creatures + 1
  else
    index = step > 0 and 1 or #creatures
  end
  if creatures[index] ~= g_game.getAttackingCreature() then
    g_game.attack(creatures[index])
  end
end

function setupExtraHotkeys(combobox)
  extraHotkeys = {}

  addExtraHotkey("cancelAttack", "Parar de atacar", function(repeated)
    if not repeated then
      g_game.attack(nil)
    end
  end)

  addExtraHotkey("attackNext", "Atacar o próximo da lista de batalha", function(repeated)
    if not repeated then attackFromBattleList(1) end
  end)

  addExtraHotkey("attackPrevious", "Atacar o anterior da lista de batalha", function(repeated)
    if not repeated then attackFromBattleList(-1) end
  end)

  addExtraHotkey("toogleWsad", "Ligar/desligar andar com WASD", function(repeated)
    if repeated or not modules.game_console then
      return
    end
    if not modules.game_console.consoleToggleChat:isChecked() then
      modules.game_console.disableChat(true)
    else
      modules.game_console.enableChat(true)
    end
  end)

  for _, actionDetails in ipairs(extraHotkeys) do
    combobox:addOption(L(actionDetails.description))
  end
end

local function findExtraHotkey(action)
  if not action then return nil end
  action = action:lower()
  for index, actionDetails in ipairs(extraHotkeys) do
    if actionDetails.name == action then
      return index, actionDetails
    end
  end
  return nil
end

function executeExtraHotkey(action, repeated)
  local _, actionDetails = findExtraHotkey(action)
  if actionDetails and actionDetails.callback then
    actionDetails.callback(repeated)
  end
end

-- posicao da acao no combobox (1 se desconhecida)
function translateActionToActionComboboxIndex(action)
  return findExtraHotkey(action) or 1
end

function translateActionComboboxIndexToAction(index)
  local actionDetails = extraHotkeys[index]
  return actionDetails and actionDetails.name or nil
end

function getActionDescription(action)
  local _, actionDetails = findExtraHotkey(action)
  return actionDetails and L(actionDetails.description) or L("Ação inválida")
end
