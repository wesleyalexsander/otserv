-- Gerenciador de hotkeys (Ctrl+K).
-- As hotkeys ficam em /hotkeys_<perfil>.otml no mesmo formato do modulo original, entao as configs
-- antigas continuam valendo. A janela edita uma copia (draft): nada muda no jogo ate clicar em Ok.

HOTKEY_MANAGER_USE = nil
HOTKEY_MANAGER_USEONSELF = 1
HOTKEY_MANAGER_USEONTARGET = 2
HOTKEY_MANAGER_USEWITH = 3

HotkeyColors = {
  text = '#8a91a3',
  textAutoSend = '#f1f3f8',
  empty = '#5c6270',
  itemUse = '#8fa8ff',
  itemUseSelf = '#5fd38a',
  itemUseTarget = '#ff6b6b',
  itemUseWith = '#f5b325',
  extraAction = '#ffaa44'
}

local PROFILE_COUNT = 5
local KIND_TEXT, KIND_ITEM, KIND_ACTION = 'text', 'item', 'action'

-- botoes do mouse aceitos como hotkey (esquerdo e direito ficam para o jogo)
local MOUSE_BUTTON_NAMES = {
  [MouseMidButton] = 'Mouse3',
  [MouseButton4] = 'Mouse4',
  [MouseButton5] = 'Mouse5'
}

-- o codigo-fonte e UTF-8, mas o client desenha bytes Latin-1
function L(text)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

hotkeysWindow = nil
local hotkeysButton = nil
local ui = {}
local typeGroup = nil
local useGroup = nil
local mouseGrabberWidget = nil
local profiles = {}
local defaultComboKeys = nil

-- hotkeys em uso no jogo
local activeProfile = 1
local hotkeyList = {}
local boundCombosCallback = {}

-- copia editada pela janela
local draftProfile = 1
local draft = {}
local rows = {}
local selectedCombo = nil
local updating = false

-- utilitarios

local function isMouseCombo(keyCombo)
  return keyCombo:find('Mouse%d$') ~= nil
end

-- mesmo formato de determineKeyComboDesc: Ctrl+Alt+Shift+Mouse4
function getMouseComboDesc(mouseButton)
  local name = MOUSE_BUTTON_NAMES[mouseButton]
  if not name then return nil end
  local parts = {}
  if g_window.isKeyPressed(KeyCtrl) then table.insert(parts, 'Ctrl') end
  if g_window.isKeyPressed(KeyAlt) then table.insert(parts, 'Alt') end
  if g_window.isKeyPressed(KeyShift) then table.insert(parts, 'Shift') end
  table.insert(parts, name)
  return table.concat(parts, '+')
end

local function characterIndex()
  return g_game.getCharacterName() .. "_" .. g_game.getClientVersion()
end

local function normalize(settings)
  settings = settings or {}
  local entry = {
    autoSend = toboolean(settings.autoSend),
    action = settings.action,
    itemId = tonumber(settings.itemId),
    subType = tonumber(settings.subType),
    useType = tonumber(settings.useType),
    value = settings.value and tostring(settings.value) or ''
  }
  if entry.action and translateActionComboboxIndexToAction(translateActionToActionComboboxIndex(entry.action)) ~= entry.action:lower() then
    entry.action = nil
  end
  return entry
end

local function entryKind(entry)
  if entry.kind then return entry.kind end
  if entry.action then return KIND_ACTION end
  if entry.itemId then return KIND_ITEM end
  return KIND_TEXT
end

local function copyEntries(source)
  local result = {}
  for keyCombo, entry in pairs(source) do
    result[keyCombo] = normalize(entry)
  end
  return result
end

local function defaultEntries()
  local result = {}
  if defaultComboKeys then
    for keyCombo, settings in pairs(defaultComboKeys) do
      result[keyCombo] = normalize(settings)
    end
  else
    for i = 1, 12 do result['F' .. i] = normalize() end
    for i = 1, 4 do result['Shift+F' .. i] = normalize() end
  end
  return result
end

local function readProfile(index)
  local settings = profiles[index]:getNode('hotkeys')
  if table.empty(settings) then
    return defaultEntries()
  end
  local result = {}
  for keyCombo, entry in pairs(settings) do
    result[tostring(keyCombo)] = normalize(entry)
  end
  return result
end

local MODIFIER_RANK = { [''] = 0, ['Shift'] = 1, ['Ctrl'] = 2, ['Ctrl+Shift'] = 3, ['Alt'] = 4, ['Alt+Shift'] = 5, ['Ctrl+Alt'] = 6, ['Ctrl+Alt+Shift'] = 7 }

local function sortKey(keyCombo)
  local modifiers, key = keyCombo:match('^(.*)%+(.+)$')
  if not key then modifiers, key = '', keyCombo end
  local rank = MODIFIER_RANK[modifiers] or 8
  local fkey = tonumber(key:match('^F(%d+)$'))
  -- teclas F primeiro, em ordem numerica; depois o resto em ordem alfabetica
  return string.format('%d%s%s', rank, fkey and string.format('0%03d', fkey) or '1', fkey and '' or key)
end

local function sortedCombos(entries)
  local combos = {}
  for keyCombo in pairs(entries) do table.insert(combos, keyCombo) end
  table.sort(combos, function(a, b) return sortKey(a) < sortKey(b) end)
  return combos
end

local function describe(entry)
  local kind = entryKind(entry)
  if kind == KIND_ACTION then
    return getActionDescription(entry.action), HotkeyColors.extraAction
  elseif kind == KIND_ITEM then
    if not entry.itemId then
      return L('Nenhum item escolhido'), HotkeyColors.empty
    elseif entry.useType == HOTKEY_MANAGER_USEONSELF then
      return L('Usar em mim'), HotkeyColors.itemUseSelf
    elseif entry.useType == HOTKEY_MANAGER_USEONTARGET then
      return L('Usar no alvo'), HotkeyColors.itemUseTarget
    elseif entry.useType == HOTKEY_MANAGER_USEWITH then
      return L('Usar com mira'), HotkeyColors.itemUseWith
    end
    return L('Usar item'), HotkeyColors.itemUse
  end
  if #entry.value == 0 then
    return L('(vazia)'), HotkeyColors.empty
  end
  return entry.value, entry.autoSend and HotkeyColors.textAutoSend or HotkeyColors.text
end

-- atalhos no jogo

local function unbindAll()
  local gameRootPanel = modules.game_interface.getRootPanel()
  for keyCombo, callback in pairs(boundCombosCallback) do
    g_keyboard.unbindKeyPress(keyCombo, callback, gameRootPanel)
  end
  boundCombosCallback = {}
end

local function bindCombo(keyCombo)
  if boundCombosCallback[keyCombo] then return end
  boundCombosCallback[keyCombo] = function(k, c, ticks) prepareKeyCombo(keyCombo, ticks) end
  g_keyboard.bindKeyPress(keyCombo, boundCombosCallback[keyCombo], modules.game_interface.getRootPanel())
end

local function bindAll()
  unbindAll()
  for keyCombo in pairs(hotkeyList) do
    -- botoes do mouse sao tratados em onGlobalMousePress
    if not isMouseCombo(keyCombo) then
      bindCombo(keyCombo)
      -- Ctrl+tecla tambem dispara a hotkey da tecla, se nao tiver uma propria
      if not keyCombo:lower():find('ctrl') then
        bindCombo('Ctrl+' .. keyCombo)
      end
    end
  end
end

local function onGlobalMousePress(mousePos, mouseButton)
  if not MOUSE_BUTTON_NAMES[mouseButton] or not g_game.isOnline() then return end
  if g_ui.isMouseGrabbed() or hotkeysWindow:isVisible() then return end
  if rootWidget:recursiveGetChildById('assignWindow') or rootWidget:recursiveGetChildById('assignHotkeyWindow') then return end
  prepareKeyCombo(getMouseComboDesc(mouseButton), 0)
end

local function loadActive()
  activeProfile = 1
  local hotkeysNode = g_settings.getNode('hotkeys') or {}
  local saved = tonumber(hotkeysNode[characterIndex()])
  if saved and saved >= 1 and saved <= PROFILE_COUNT then
    activeProfile = saved
  end
  hotkeyList = readProfile(activeProfile)
  bindAll()
end

function prepareKeyCombo(keyCombo, ticks)
  local hotKey = hotkeyList[keyCombo]
  local isEmpty = hotKey and hotKey.itemId == nil and #hotKey.value == 0 and not hotKey.action
  if keyCombo:lower():find('ctrl') and (not hotKey or isEmpty) then
    keyCombo = keyCombo:gsub('[Cc]trl%+', '')
    hotKey = hotkeyList[keyCombo]
  end
  if not hotKey then return end

  if hotKey.itemId == nil and hotKey.action == nil then -- mensagem
    scheduleEvent(function() doKeyCombo(keyCombo, ticks >= 5) end, g_settings.getNumber('hotkeyDelay'))
  else
    doKeyCombo(keyCombo, ticks >= 5)
  end
end

local function findItem(hotKey)
  if g_game.getClientVersion() < 780 then
    return g_game.findPlayerItem(hotKey.itemId, hotKey.subType or -1)
  end
  return Item.create(hotKey.itemId)
end

function doKeyCombo(keyCombo, repeated)
  if not g_game.isOnline() then return end
  if modules.game_console and modules.game_console.isChatEnabled() and keyCombo:len() == 1 then
    return
  end
  if modules.game_walking then
    modules.game_walking.checkTurn()
  end

  local hotKey = hotkeyList[keyCombo]
  if not hotKey then return end

  local now = g_clock.millis()
  if hotKey.hotkeyDelayTo and now < hotKey.hotkeyDelayTo then
    return
  end
  -- o primeiro uso espera mais, para segurar a tecla nao disparar duas vezes
  local hotkeyDelay = (hotKey.hotkeyDelayTo == nil or now > hotKey.hotkeyDelayTo + 100) and 200 or 100
  local oldClient = g_game.getClientVersion() < 780

  if hotKey.action then
    executeExtraHotkey(hotKey.action, repeated)
    return
  elseif hotKey.itemId == nil then
    if #hotKey.value == 0 then return end
    if hotKey.autoSend then
      modules.game_console.sendMessage(hotKey.value)
    else
      modules.game_console.setTextEditText(hotKey.value)
    end
  elseif hotKey.useType == HOTKEY_MANAGER_USE then
    if oldClient then
      local item = findItem(hotKey)
      if item then g_game.use(item) end
    else
      g_game.useInventoryItem(hotKey.itemId)
    end
  elseif hotKey.useType == HOTKEY_MANAGER_USEONSELF then
    if oldClient then
      local item = findItem(hotKey)
      if item then g_game.useWith(item, g_game.getLocalPlayer()) end
    else
      g_game.useInventoryItemWith(hotKey.itemId, g_game.getLocalPlayer(), hotKey.subType or -1)
    end
  elseif hotKey.useType == HOTKEY_MANAGER_USEONTARGET then
    local target = g_game.getAttackingCreature()
    if not target then
      local item = findItem(hotKey)
      if item then modules.game_interface.startUseWith(item, hotKey.subType or -1) end
      return
    end
    if not target:getTile() then return end
    if oldClient then
      local item = findItem(hotKey)
      if item then g_game.useWith(item, target, hotKey.subType or -1) end
    else
      g_game.useInventoryItemWith(hotKey.itemId, target, hotKey.subType or -1)
    end
  elseif hotKey.useType == HOTKEY_MANAGER_USEWITH then
    local item = findItem(hotKey)
    if item then modules.game_interface.startUseWith(item, hotKey.subType or -1) end
    return
  end
  hotKey.hotkeyDelayTo = now + hotkeyDelay
end

-- janela

local function setTexts()
  hotkeysWindow:setText(L('Hotkeys'))
  ui.profileLabel:setText(L('Perfil'))
  ui.searchEdit:setPlaceholder(L('Buscar tecla ou texto'))
  ui.addHotkeyButton:setText(L('Nova tecla'))
  ui.removeHotkeyButton:setText(L('Remover'))
  ui.resetButton:setText(L('Restaurar'))
  ui.emptyLabel:setText(L('Selecione uma tecla na lista'))
  ui.changeKeyButton:setText(L('Trocar tecla'))
  ui.typeLabel:setText(L('O que a tecla faz'))
  ui.textTypeButton:setText(L('Mensagem'))
  ui.itemTypeButton:setText(L('Item'))
  ui.actionTypeButton:setText(L('Ação'))
  ui.textLabel:setText(L('Texto'))
  ui.sendAutomatically:setText(L('Enviar automaticamente'))
  ui.textHint:setText(L('Sem envio automático, o texto só é colocado no chat para você completar.'))
  ui.selectObjectButton:setText(L('Escolher item'))
  ui.clearObjectButton:setText(L('Limpar'))
  ui.useLabel:setText(L('Como usar'))
  ui.useDefault:setText(L('Usar'))
  ui.useOnSelf:setText(L('Em mim'))
  ui.useOnTarget:setText(L('No alvo'))
  ui.useWith:setText(L('Com mira'))
  ui.itemHint:setText(L('Clique em "Escolher item" e depois num item da mochila, do equipamento ou do mapa.'))
  ui.actionLabel:setText(L('Ação'))
  ui.okButton:setText(L('Ok'))
  ui.cancelButton:setText(L('Cancelar'))
end

local function updateRow(keyCombo)
  local row = rows[keyCombo]
  local entry = draft[keyCombo]
  if not row or not entry then return end
  row.key:setText(keyCombo)
  local text, color = describe(entry)
  row.desc:setText(text)
  row.desc:setColor(color)
  if entryKind(entry) == KIND_ITEM and entry.itemId then
    row.item:setItemId(entry.itemId)
    if entry.subType then row.item:setItemSubType(entry.subType) end
    row.item:setVisible(true)
    row.desc:setMarginLeft(30)
  else
    row.item:clearItem()
    row.item:setVisible(false)
    row.desc:setMarginLeft(6)
  end
end

local function updateEditor()
  local entry = selectedCombo and draft[selectedCombo]
  ui.removeHotkeyButton:setEnabled(entry ~= nil)
  ui.content:setVisible(entry ~= nil)
  ui.emptyLabel:setVisible(entry == nil)
  if not entry then return end

  updating = true
  local kind = entryKind(entry)
  ui.keyTitle:setText(selectedCombo)
  typeGroup:selectWidget(kind == KIND_ITEM and ui.itemTypeButton or kind == KIND_ACTION and ui.actionTypeButton or ui.textTypeButton, true)
  ui.textPage:setVisible(kind == KIND_TEXT)
  ui.itemPage:setVisible(kind == KIND_ITEM)
  ui.actionPage:setVisible(kind == KIND_ACTION)

  if kind == KIND_TEXT then
    if ui.hotkeyText:getText() ~= entry.value then
      ui.hotkeyText:setText(entry.value)
      ui.hotkeyText:setCursorPos(-1)
    end
    ui.sendAutomatically:setChecked(entry.autoSend)
    ui.sendAutomatically:setEnabled(#entry.value > 0)
  elseif kind == KIND_ITEM then
    local hasItem = entry.itemId ~= nil
    if hasItem then
      ui.itemPreview:setItemId(entry.itemId)
      if entry.subType then ui.itemPreview:setItemSubType(entry.subType) end
    else
      ui.itemPreview:clearItem()
    end
    ui.clearObjectButton:setEnabled(hasItem)
    local multiUse = hasItem and ui.itemPreview:getItem():isMultiUse()
    ui.useDefault:setEnabled(hasItem and not multiUse)
    ui.useOnSelf:setEnabled(multiUse)
    ui.useOnTarget:setEnabled(multiUse)
    ui.useWith:setEnabled(multiUse)
    local useWidget = nil
    if hasItem then
      useWidget = entry.useType == HOTKEY_MANAGER_USEONSELF and ui.useOnSelf
        or entry.useType == HOTKEY_MANAGER_USEONTARGET and ui.useOnTarget
        or entry.useType == HOTKEY_MANAGER_USEWITH and ui.useWith
        or ui.useDefault
    end
    if useWidget then useGroup:selectWidget(useWidget, true) else useGroup:clearSelected() end
  else
    ui.action:setCurrentIndex(translateActionToActionComboboxIndex(entry.action), true)
  end
  updating = false
end

local function selectCombo(keyCombo)
  selectedCombo = keyCombo
  local row = keyCombo and rows[keyCombo]
  if row and not row:isFocused() then
    ui.currentHotkeys:focusChild(row, MouseFocusReason)
    ui.currentHotkeys:ensureChildVisible(row)
  end
  updateEditor()
end

function applyFilter()
  local filter = ui.searchEdit:getText():lower()
  for keyCombo, row in pairs(rows) do
    local visible = #filter == 0 or keyCombo:lower():find(filter, 1, true) ~= nil
      or row.desc:getText():lower():find(filter, 1, true) ~= nil
    row:setVisible(visible)
  end
end

local function rebuildList(focusCombo)
  ui.currentHotkeys:destroyChildren()
  rows = {}
  for _, keyCombo in ipairs(sortedCombos(draft)) do
    local row = g_ui.createWidget('HotkeyRow', ui.currentHotkeys)
    row:setId(keyCombo)
    row.keyCombo = keyCombo
    rows[keyCombo] = row
    updateRow(keyCombo)
  end
  applyFilter()
  selectedCombo = nil
  selectCombo(focusCombo and rows[focusCombo] and focusCombo or nil)
end

local function changed(keyCombo)
  updateRow(keyCombo)
  updateEditor()
end

local function openDraft()
  draftProfile = activeProfile
  draft = copyEntries(hotkeyList)
  updating = true
  ui.configSelector:setCurrentIndex(draftProfile, true)
  ui.searchEdit:clearText()
  updating = false
  rebuildList(sortedCombos(draft)[1])
end

local function showWindow()
  hotkeysWindow:show()
  hotkeysWindow:raise()
  hotkeysWindow:focus()
end

function show()
  if not g_game.isOnline() then return end
  openDraft()
  showWindow()
end

function hide()
  hotkeysWindow:hide()
  local assignWindow = rootWidget:recursiveGetChildById('assignWindow')
  if assignWindow then assignWindow:destroy() end
end

function toggle()
  if hotkeysWindow:isVisible() then
    cancel()
  else
    show()
  end
end

function save()
  local settings = {}
  for keyCombo, entry in pairs(draft) do
    local kind = entryKind(entry)
    -- autoSend sempre como booleano: o OTML le um no sem nenhum valor como nil e a tecla vazia sumiria
    settings[keyCombo] = {
      autoSend = entry.autoSend and kind == KIND_TEXT or false,
      value = kind == KIND_TEXT and entry.value or nil,
      itemId = kind == KIND_ITEM and entry.itemId or nil,
      subType = kind == KIND_ITEM and entry.subType or nil,
      useType = kind == KIND_ITEM and entry.useType or nil,
      action = kind == KIND_ACTION and entry.action or nil
    }
  end
  profiles[draftProfile]:setNode('hotkeys', settings)
  profiles[draftProfile]:save()

  local hotkeysNode = g_settings.getNode('hotkeys') or {}
  hotkeysNode[characterIndex()] = draftProfile
  g_settings.setNode('hotkeys', hotkeysNode)
  g_settings.save()

  activeProfile = draftProfile
  hotkeyList = copyEntries(settings)
  bindAll()
end

function ok()
  if rootWidget:recursiveGetChildById('assignWindow') then return end
  save()
  hide()
end

function cancel()
  hide()
end

function reset()
  draft = defaultEntries()
  rebuildList(sortedCombos(draft)[1])
end

-- compatibilidade com o modulo antigo
function reload()
  if hotkeysWindow:isVisible() then openDraft() end
end

function setDefaultComboKeys(combo)
  defaultComboKeys = combo
end

function onConfigChange()
  if updating then return end
  draftProfile = ui.configSelector.currentIndex
  draft = readProfile(draftProfile)
  rebuildList(sortedCombos(draft)[1])
end

-- edicao

local function captureKey(title, onConfirm, currentCombo)
  local assignWindow = g_ui.createWidget('HotkeyAssignWindow', rootWidget)
  assignWindow:setText(title)
  assignWindow:getChildById('instructions'):setText(L('Pressione a tecla ou combinação (Ctrl, Shift, Alt), ou clique aqui com o botão do meio ou um botão lateral do mouse. Esc cancela.'))
  local preview = assignWindow:getChildById('comboPreview')
  local conflict = assignWindow:getChildById('conflictLabel')
  local addButton = assignWindow:getChildById('addButton')
  addButton:setText(L('Confirmar'))
  assignWindow:getChildById('cancelButton'):setText(L('Cancelar'))
  preview:setText('...')

  local captured = nil
  addButton.onClick = function()
    if not captured then return end
    assignWindow:destroy()
    onConfirm(captured)
  end

  local function setCaptured(keyCombo)
    preview:setText(keyCombo)
    if draft[keyCombo] and keyCombo ~= currentCombo then
      conflict:setText(L('Essa tecla já existe; confirmar seleciona ela.'))
    else
      conflict:setText('')
    end
    captured = keyCombo
    addButton:enable()
  end

  assignWindow.onKeyDown = function(self, keyCode, keyboardModifiers)
    if keyCode == KeyEscape and keyboardModifiers == KeyboardNoModifier then
      self:destroy()
      return true
    end
    local keyCombo = determineKeyComboDesc(keyCode, keyboardModifiers)
    if keyCombo ~= 'Ctrl' and keyCombo ~= 'Shift' and keyCombo ~= 'Alt' and #keyCombo > 0 then
      setCaptured(keyCombo)
    end
    return true
  end

  assignWindow.onMousePress = function(self, mousePos, mouseButton)
    local keyCombo = getMouseComboDesc(mouseButton)
    if not keyCombo then return false end
    setCaptured(keyCombo)
    return true
  end
  assignWindow:grabKeyboard()
end

function addHotkey()
  captureKey(L('Nova tecla'), function(keyCombo)
    if not draft[keyCombo] then
      draft[keyCombo] = normalize()
      ui.searchEdit:clearText()
      rebuildList(keyCombo)
    else
      ui.searchEdit:clearText()
      selectCombo(keyCombo)
    end
  end)
end

function changeKey()
  local oldCombo = selectedCombo
  if not oldCombo then return end
  captureKey(L('Trocar tecla de ') .. oldCombo, function(keyCombo)
    if keyCombo == oldCombo then return end
    draft[keyCombo] = draft[oldCombo]
    draft[oldCombo] = nil
    rebuildList(keyCombo)
  end, oldCombo)
end

function removeHotkey()
  if not selectedCombo then return end
  local combos = sortedCombos(draft)
  local nextCombo = nil
  for i, keyCombo in ipairs(combos) do
    if keyCombo == selectedCombo then
      nextCombo = combos[i + 1] or combos[i - 1]
      break
    end
  end
  draft[selectedCombo] = nil
  rebuildList(nextCombo)
end

local function onTypeChange(widget)
  if updating or not selectedCombo then return end
  local entry = draft[selectedCombo]
  if widget == ui.itemTypeButton then
    entry.kind = KIND_ITEM
    entry.action = nil
  elseif widget == ui.actionTypeButton then
    entry.kind = KIND_ACTION
    entry.itemId, entry.subType, entry.useType = nil, nil, nil
    entry.action = entry.action or translateActionComboboxIndexToAction(1)
  else
    entry.kind = KIND_TEXT
    entry.itemId, entry.subType, entry.useType, entry.action = nil, nil, nil, nil
  end
  changed(selectedCombo)
  if entry.kind == KIND_TEXT then ui.hotkeyText:focus() end
end

local function onUseChange(widget)
  if updating or not selectedCombo then return end
  local entry = draft[selectedCombo]
  if widget == ui.useOnSelf then
    entry.useType = HOTKEY_MANAGER_USEONSELF
  elseif widget == ui.useOnTarget then
    entry.useType = HOTKEY_MANAGER_USEONTARGET
  elseif widget == ui.useWith then
    entry.useType = HOTKEY_MANAGER_USEWITH
  else
    entry.useType = HOTKEY_MANAGER_USE
  end
  changed(selectedCombo)
end

function onHotkeyTextChange(value)
  if updating or not selectedCombo then return end
  local entry = draft[selectedCombo]
  entry.value = value
  if #value == 0 then entry.autoSend = false end
  changed(selectedCombo)
end

function onSendAutomaticallyChange(autoSend)
  if updating or not selectedCombo then return end
  local entry = draft[selectedCombo]
  if #entry.value == 0 then return end
  entry.autoSend = autoSend
  changed(selectedCombo)
end

function updateHotkeyAction()
  if updating or not selectedCombo then return end
  draft[selectedCombo].action = translateActionComboboxIndexToAction(ui.action.currentIndex)
  changed(selectedCombo)
end

local function onChooseItemMouseRelease(self, mousePosition, mouseButton)
  local item = nil
  if mouseButton == MouseLeftButton then
    local clickedWidget = modules.game_interface.getRootPanel():recursiveGetChildByPos(mousePosition, false)
    if clickedWidget then
      if clickedWidget:getClassName() == 'UIGameMap' then
        local tile = clickedWidget:getTile(mousePosition)
        local thing = tile and tile:getTopMoveThing()
        if thing and thing:isItem() then item = thing end
      elseif clickedWidget:getClassName() == 'UIItem' and not clickedWidget:isVirtual() then
        item = clickedWidget:getItem()
      end
    end
  end

  local entry = selectedCombo and draft[selectedCombo]
  if item and entry then
    entry.kind = KIND_ITEM
    entry.itemId = item:getId()
    entry.subType = item:isFluidContainer() and item:getSubType() or nil
    entry.useType = item:isMultiUse() and HOTKEY_MANAGER_USEWITH or HOTKEY_MANAGER_USE
    entry.value, entry.autoSend, entry.action = '', false, nil
    changed(selectedCombo)
    applyFilter()
  end

  g_mouse.popCursor('target')
  self:ungrabMouse()
  showWindow()
  return true
end

function startChooseItem()
  if g_ui.isMouseGrabbed() then return end
  mouseGrabberWidget:grabMouse()
  g_mouse.pushCursor('target')
  hotkeysWindow:hide()
end

function clearObject()
  if not selectedCombo then return end
  local entry = draft[selectedCombo]
  entry.itemId, entry.subType, entry.useType = nil, nil, nil
  changed(selectedCombo)
end

-- ciclo de vida

local function online()
  loadActive()
  hide()
end

local function offline()
  unbindAll()
  hotkeyList = {}
  hide()
end

function init()
  if not g_app.isMobile() then
    hotkeysButton = modules.client_topmenu.addLeftGameButton('hotkeysButton', L('Hotkeys') .. ' (Ctrl+K)', '/images/topbuttons/hotkeys', toggle, false, 7)
  end
  g_keyboard.bindKeyDown('Ctrl+K', toggle)

  hotkeysWindow = g_ui.displayUI('hotkeys_manager')
  hotkeysWindow:setVisible(false)

  for _, id in ipairs({'profileLabel', 'configSelector', 'searchEdit', 'currentHotkeys', 'addHotkeyButton',
      'removeHotkeyButton', 'resetButton', 'okButton', 'cancelButton'}) do
    ui[id] = hotkeysWindow:getChildById(id)
  end
  for _, id in ipairs({'emptyLabel', 'content', 'keyTitle', 'changeKeyButton', 'typeLabel', 'textTypeButton',
      'itemTypeButton', 'actionTypeButton', 'textPage', 'textLabel', 'hotkeyText', 'sendAutomatically', 'textHint',
      'itemPage', 'itemPreview', 'selectObjectButton', 'clearObjectButton', 'useLabel', 'useDefault', 'useOnSelf',
      'useOnTarget', 'useWith', 'itemHint', 'actionPage', 'actionLabel', 'action'}) do
    ui[id] = hotkeysWindow:recursiveGetChildById(id)
  end
  setTexts()

  -- addOption dispara onOptionChange; os perfis tem que existir antes e a troca nao pode recarregar
  for i = 1, PROFILE_COUNT do
    profiles[i] = g_configs.create('/hotkeys_' .. i .. '.otml')
  end
  updating = true
  for i = 1, PROFILE_COUNT do
    ui.configSelector:addOption(L('Perfil ') .. i)
  end
  updating = false
  setupExtraHotkeys(ui.action)

  typeGroup = UIRadioGroup.create()
  for _, widget in ipairs({ui.textTypeButton, ui.itemTypeButton, ui.actionTypeButton}) do typeGroup:addWidget(widget) end
  typeGroup.onSelectionChange = function(self, selected) onTypeChange(selected) end

  useGroup = UIRadioGroup.create()
  for _, widget in ipairs({ui.useDefault, ui.useOnSelf, ui.useOnTarget, ui.useWith}) do useGroup:addWidget(widget) end
  useGroup.onSelectionChange = function(self, selected) onUseChange(selected) end

  mouseGrabberWidget = g_ui.createWidget('UIWidget')
  mouseGrabberWidget:setVisible(false)
  mouseGrabberWidget:setFocusable(false)
  mouseGrabberWidget.onMouseRelease = onChooseItemMouseRelease

  ui.currentHotkeys.onChildFocusChange = function(self, row)
    if row and row.keyCombo ~= selectedCombo then selectCombo(row.keyCombo) end
  end
  g_keyboard.bindKeyPress('Down', function() ui.currentHotkeys:focusNextChild(KeyboardFocusReason) end, hotkeysWindow)
  g_keyboard.bindKeyPress('Up', function() ui.currentHotkeys:focusPreviousChild(KeyboardFocusReason) end, hotkeysWindow)
  g_keyboard.bindKeyPress('Delete', function()
    if not ui.hotkeyText:isFocused() and not ui.searchEdit:isFocused() then removeHotkey() end
  end, hotkeysWindow)

  connect(g_game, { onGameStart = online, onGameEnd = offline })
  connect(g_ui, { onMousePress = onGlobalMousePress })
  if g_game.isOnline() then online() end
end

function terminate()
  disconnect(g_game, { onGameStart = online, onGameEnd = offline })
  disconnect(g_ui, { onMousePress = onGlobalMousePress })
  g_keyboard.unbindKeyDown('Ctrl+K')
  unbindAll()
  hide()
  typeGroup:destroy()
  useGroup:destroy()
  hotkeysWindow:destroy()
  if hotkeysButton then hotkeysButton:destroy() end
  mouseGrabberWidget:destroy()
end
