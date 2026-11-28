-- Janela "Personalizar personagem".
-- Coluna esquerda: preview, opcoes de visualizacao, cores e addons. Coluna direita: catalogo em abas
-- (roupa, montaria, asas, aura, shader, barras e presets). As abas sem suporte no protocolo ficam ocultas.
-- As configuracoes e os presets ficam em /settings/outfit.json, no mesmo formato do modulo original.

local window = nil
local ui = {}
local tabGroup = nil
local colorModeGroup = nil
local colorBoxGroup = nil
local colorBoxes = {}
local currentCategory = nil
local updating = false

ignoreNextOutfitWindow = 0
previewCreature = nil

local floorTiles = 7
local settingsFile = "/settings/outfit.json"
local settings = {}

local tempOutfit = {}
local ServerData = {}

local COLOR_TEXT = '#f1f3f8'
local COLOR_MUTED = '#969ead'

-- o codigo-fonte e UTF-8, mas o client desenha bytes Latin-1
local function L(text)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

-- field: campo do outfit; data: lista do servidor; valueIndex: posicao do valor em cada item da lista
local CATEGORIES = {
  { id = 'outfit', label = 'Roupa', field = 'type', data = 'outfits', valueIndex = 1, kind = 'outfit' },
  { id = 'mount', label = 'Montaria', field = 'mount', data = 'mounts', valueIndex = 1, kind = 'creature',
    none = 0, feature = GamePlayerMounts },
  { id = 'wings', label = 'Asas', field = 'wings', data = 'wings', valueIndex = 1, kind = 'creature', animate = true,
    none = 0, feature = GameWingsAndAura },
  { id = 'aura', label = 'Aura', field = 'aura', data = 'auras', valueIndex = 1, kind = 'creature', animate = true,
    none = 0, feature = GameWingsAndAura },
  { id = 'shader', label = 'Shader', field = 'shader', data = 'shaders', valueIndex = 2, kind = 'shader',
    none = 'outfit_default', feature = GameOutfitShaders },
  { id = 'healthBar', label = 'Barra de vida', field = 'healthBar', data = 'healthBars', valueIndex = 1, kind = 'bar',
    none = 0, feature = GameHealthInfoBackground, barPath = function(id) return g_healthBars.getHealthBarPath(id) end },
  { id = 'manaBar', label = 'Barra de mana', field = 'manaBar', data = 'manaBars', valueIndex = 1, kind = 'bar',
    none = 0, feature = GameHealthInfoBackground, barPath = function(id) return g_healthBars.getManaBarPath(id) end },
  { id = 'preset', label = 'Presets' }
}

local PREVIEW_OPTIONS = {
  { id = 'movement', label = 'Andar' },
  { id = 'showFloor', label = 'Chão' },
  { id = 'showMount', label = 'Montaria', feature = GamePlayerMounts },
  { id = 'showWings', label = 'Asas', feature = GameWingsAndAura },
  { id = 'showAura', label = 'Aura', feature = GameWingsAndAura },
  { id = 'showShader', label = 'Shader', feature = GameOutfitShaders },
  { id = 'showBars', label = 'Barras' }
}

local COLOR_PARTS = {
  { id = 'head', label = 'Cabeça', field = 'head' },
  { id = 'primary', label = 'Primária', field = 'body' },
  { id = 'secondary', label = 'Secundária', field = 'legs' },
  { id = 'detail', label = 'Detalhe', field = 'feet' }
}

local function hasFeature(feature)
  return feature == nil or g_game.getFeature(feature)
end

local function getCategory(id)
  for _, category in ipairs(CATEGORIES) do
    if category.id == id then return category end
  end
end

local function hasAddon(addons, addon)
  return addons == addon or addons == 3
end

local function availableAddons()
  for _, data in ipairs(ServerData.outfits) do
    if data[1] == tempOutfit.type then return data[3] or 0 end
  end
  return 0
end

local function normalizeOutfit(outfit)
  outfit.addons = outfit.addons or 0
  outfit.mount = outfit.mount or 0
  outfit.wings = outfit.wings or 0
  outfit.aura = outfit.aura or 0
  outfit.healthBar = outfit.healthBar or 0
  outfit.manaBar = outfit.manaBar or 0
  if not outfit.shader or outfit.shader == '' then
    outfit.shader = 'outfit_default'
  end
  return outfit
end

-- nome legivel do valor de uma categoria
local function valueName(category, value)
  if category.none ~= nil and value == category.none then
    return L('Nenhuma')
  end
  for _, data in ipairs(ServerData[category.data] or {}) do
    if data[category.valueIndex] == value then return data[2] end
  end
  return '-'
end

-- ------------------------------------------------------------------ preview

local function animateFloor()
  local floor = ui.floor
  local delay = 50
  periodicalEvent(function()
    if settings.movement then
      local direction = previewCreature:getDirection()
      if direction == Directions.North then
        local newMargin = floor:getMarginTop() + 8
        floor:setMarginTop(newMargin)
        if newMargin >= 96 then
          for i = 1, floorTiles do
            floor:moveChildToIndex(floor:getChildByIndex(floorTiles * floorTiles), 1)
          end
          floor:setMarginTop(32)
        end
      elseif direction == Directions.South then
        local newMargin = floor:getMarginBottom() + 8
        floor:setMarginBottom(newMargin)
        if newMargin >= 64 then
          for i = 1, floorTiles do
            floor:moveChildToIndex(floor:getChildByIndex(1), floorTiles * floorTiles)
          end
          floor:setMarginBottom(0)
        end
      elseif direction == Directions.East then
        local newMargin = floor:getMarginRight() + 8
        floor:setMarginRight(newMargin)
        if newMargin >= 64 then floor:setMarginRight(0) end
      elseif direction == Directions.West then
        local newMargin = floor:getMarginLeft() + 8
        floor:setMarginLeft(newMargin)
        if newMargin >= 64 then floor:setMarginLeft(0) end
      end
    else
      floor:setMargin(0)
    end
  end, function()
    return window and ui.floor == floor and settings.showFloor
  end, delay, delay)
end

local function updateBars(previewOutfit)
  local bars = ui.bars
  if not settings.showBars then
    bars:hide()
    return
  end

  if g_game.getFeature(GamePlayerMounts) and settings.showMount and previewOutfit.mount > 0 then
    bars:setMarginTop(45)
    bars:setMarginLeft(25)
  else
    bars:setMarginTop(30)
    bars:setMarginLeft(15)
  end
  local name = g_game.getCharacterName()
  bars.name:setText(name)
  bars.name:setHeight(name:find('[gjpqy]') and 14 or 11)

  local healthBar = bars.healthBar
  local manaBar = bars.manaBar
  if not g_game.getFeature(GameHealthInfoBackground) then
    manaBar:setMarginTop(0)
    healthBar:setMarginTop(1)
    healthBar.image:setMargin(0)
    healthBar.image:hide()
    manaBar.image:setMargin(0)
    manaBar.image:hide()
  else
    local healthOffset = g_healthBars.getHealthBarOffset(previewOutfit.healthBar)
    local healthBarOffset = g_healthBars.getHealthBarOffsetBar(previewOutfit.healthBar)
    local manaOffset = g_healthBars.getHealthBarOffset(previewOutfit.manaBar)

    if previewOutfit.healthBar > 0 then
      healthBar.image:setImageSource(g_healthBars.getHealthBarPath(previewOutfit.healthBar))
      healthBar:setMarginTop(-healthOffset.y + 1)
      healthBar.image:setMarginTop(-healthOffset.y)
      healthBar.image:setMarginBottom(-healthOffset.y)
      healthBar.image:setMarginLeft(-healthOffset.x)
      healthBar.image:setMarginRight(-healthOffset.x)
      healthBar.image:show()
      manaBar:setMarginTop(healthBarOffset.y + 1 - manaOffset.y)
    else
      manaBar:setMarginTop(0)
      healthBar:setMarginTop(1)
      healthBar.image:setMargin(0)
      healthBar.image:hide()
    end

    if previewOutfit.manaBar > 0 then
      manaBar.image:setImageSource(g_healthBars.getManaBarPath(previewOutfit.manaBar))
      manaBar:setMarginTop(healthBarOffset.y + 1 - manaOffset.y)
      manaBar.image:setMarginTop(-manaOffset.y)
      manaBar.image:setMarginBottom(-manaOffset.y)
      manaBar.image:setMarginLeft(-manaOffset.x)
      manaBar.image:setMarginRight(-manaOffset.x)
      manaBar.image:show()
    else
      manaBar.image:setMargin(0)
      manaBar.image:hide()
    end
  end
  bars:show()
end

function updatePreview()
  local direction = previewCreature:getDirection()
  local previewOutfit = table.copy(tempOutfit)
  if not settings.showMount then previewOutfit.mount = 0 end
  if not settings.showAura then previewOutfit.aura = 0 end
  if not settings.showWings then previewOutfit.wings = 0 end
  if not settings.showShader then previewOutfit.shader = 'outfit_default' end
  if not settings.showBars then
    previewOutfit.healthBar = 0
    previewOutfit.manaBar = 0
  end
  updateBars(previewOutfit)
  previewCreature:setOutfit(previewOutfit)
  previewCreature:setDirection(direction)
end

function rotate(value)
  local direction = previewCreature:getDirection() + value
  if direction < Directions.North then
    direction = Directions.West
  elseif direction > Directions.West then
    direction = Directions.North
  end
  previewCreature:setDirection(direction)
  ui.floor:setMargin(0)
end

local function onPreviewOptionChange(widget, checked)
  local id = widget:getId()
  settings[id] = checked
  if id == 'movement' then
    previewCreature:setAnimate(checked)
  elseif id == 'showFloor' then
    ui.floor:setVisible(checked)
    if checked then animateFloor() end
  else
    updatePreview()
  end
end

-- ------------------------------------------------------------------ resumo, addons, montaria, cores

local function selectedPresetTitle()
  local preset = settings.presets[settings.currentPreset]
  return preset and preset.title or nil
end

local function updateSummary()
  local parts = {}
  for _, category in ipairs(CATEGORIES) do
    if category.field and hasFeature(category.feature) then
      local value = tempOutfit[category.field]
      if category.id == 'outfit' or value ~= category.none then
        table.insert(parts, L(category.label) .. ': ' .. valueName(category, value))
      end
    end
  end
  local title = selectedPresetTitle()
  if title then
    table.insert(parts, 'Preset: ' .. title)
  end
  ui.summary:setText(table.concat(parts, '   ' .. L('·') .. '   '))
end

local function refreshAddons()
  local available = availableAddons()
  updating = true
  ui.addon1:setEnabled(hasAddon(available, 1))
  ui.addon2:setEnabled(hasAddon(available, 2))
  ui.addon1:setChecked(hasAddon(tempOutfit.addons, 1))
  ui.addon2:setChecked(hasAddon(tempOutfit.addons, 2))
  updating = false
end

local function refreshMounted(mounted)
  if not g_game.getFeature(GamePlayerMounts) then return end
  local hasMount = tempOutfit.mount > 0
  ui.mounted:setEnabled(hasMount)
  if mounted ~= nil then
    ui.mounted:setChecked(hasMount and mounted)
  elseif not hasMount then
    ui.mounted:setChecked(false)
  end
end

local function currentColorPart()
  local selected = colorModeGroup:getSelectedWidget()
  for _, part in ipairs(COLOR_PARTS) do
    if selected and part.id == selected:getId() then return part end
  end
  return COLOR_PARTS[1]
end

local function refreshColors()
  for _, part in ipairs(COLOR_PARTS) do
    ui.colorMode[part.id].swatch:setBackgroundColor(getOutfitColor(tempOutfit[part.field] or 0))
  end
  updating = true
  colorBoxGroup:selectWidget(colorBoxes[tempOutfit[currentColorPart().field] or 0], true)
  updating = false
end

-- as miniaturas de roupa e shader mostram as cores e addons escolhidos
local function refreshCardOutfits()
  if not currentCategory or (currentCategory.kind ~= 'outfit' and currentCategory.kind ~= 'shader') then
    return
  end
  for _, card in ipairs(ui.list:getChildren()) do
    if card.outfit:isVisible() then
      local outfit = card.outfit:getOutfit()
      outfit.head, outfit.body, outfit.legs, outfit.feet = tempOutfit.head, tempOutfit.body, tempOutfit.legs, tempOutfit.feet
      if currentCategory.kind == 'shader' then
        outfit.type, outfit.addons = tempOutfit.type, tempOutfit.addons
      end
      card.outfit:setOutfit(outfit)
    end
  end
end

local function changed()
  updatePreview()
  updateSummary()
end

local function onAddonChange()
  if updating then return end
  local available = availableAddons()
  local addons = 0
  if ui.addon1:isChecked() and hasAddon(available, 1) then addons = addons + 1 end
  if ui.addon2:isChecked() and hasAddon(available, 2) then addons = addons + 2 end
  tempOutfit.addons = addons
  settings.currentPreset = 0
  changed()
end

local function onColorModeChange()
  refreshColors()
end

local function onColorCheckChange(group, selectedWidget)
  if updating or not selectedWidget then return end
  tempOutfit[currentColorPart().field] = selectedWidget.colorId
  settings.currentPreset = 0
  refreshColors()
  refreshCardOutfits()
  changed()
end

-- ------------------------------------------------------------------ catalogo

function applyFilter()
  if not window then return end
  local filter = ui.search:getText():lower():trim()
  local visible = 0
  for _, card in ipairs(ui.list:getChildren()) do
    local show = currentCategory.id == 'preset' or #filter == 0
      or card.name:getText():lower():find(filter, 1, true) ~= nil
    card:setVisible(show)
    if show then visible = visible + 1 end
  end

  if currentCategory.id == 'preset' then
    ui.emptyLabel:setText(L('Nenhum preset salvo.\nClique em "Novo" para guardar o visual atual.'))
  else
    ui.emptyLabel:setText(#filter > 0 and L('Nada encontrado.') or L('Nenhuma opção disponível.'))
  end
  ui.emptyLabel:setVisible(visible == 0)
end

local function focusCard(card)
  if not card then return end
  ui.list:focusChild(card, KeyboardFocusReason)
  card.name:setColor(COLOR_TEXT)
  ui.list:ensureChildVisible(card, {x = 0, y = 196})
end

local function createCard(category, value, name, style)
  local card = g_ui.createWidget(style or 'OwCard', ui.list)
  card:setId('card_' .. tostring(value))
  card.value = value
  card.name:setText(name)
  return card
end

local function buildCards(category)
  local cards = {}
  if category.none ~= nil then
    local card = createCard(category, category.none, L('Nenhuma'))
    if category.kind == 'shader' then
      card.outfit:setOutfit({type = tempOutfit.type, addons = tempOutfit.addons, head = tempOutfit.head,
        body = tempOutfit.body, legs = tempOutfit.legs, feet = tempOutfit.feet, shader = 'outfit_default'})
      card.outfit:setCenter(true)
    else
      card.outfit:hide()
    end
    table.insert(cards, card)
  end

  for _, data in ipairs(ServerData[category.data] or {}) do
    local value = data[category.valueIndex]
    local card = createCard(category, value, data[2])
    if category.kind == 'outfit' then
      local outfit = table.copy(tempOutfit)
      outfit.type, outfit.addons = value, data[3]
      outfit.mount, outfit.wings, outfit.aura, outfit.healthBar, outfit.manaBar = 0, 0, 0, 0, 0
      outfit.shader = 'outfit_default'
      card.outfit:setOutfit(outfit)
      card.outfit:setCenter(true)
    elseif category.kind == 'shader' then
      card.outfit:setOutfit({type = tempOutfit.type, addons = tempOutfit.addons, head = tempOutfit.head,
        body = tempOutfit.body, legs = tempOutfit.legs, feet = tempOutfit.feet, shader = value})
      card.outfit:setCenter(true)
    elseif category.kind == 'bar' then
      card.outfit:hide()
      card.bar:setImageSource(category.barPath(value))
      card.bar:show()
    else
      card.outfit:setOutfit({type = value})
      card.outfit:setCenter(true)
      if category.animate then card.outfit:setAnimate(true) end
    end
    table.insert(cards, card)
  end
  return cards
end

local function buildPresetCards()
  for presetId, preset in ipairs(settings.presets) do
    local card = createCard(nil, presetId, preset.title, 'OwPresetCard')
    card.presetId = presetId
    card.outfit:setOutfit(preset.outfit)
    card.outfit:setCenter(true)
  end
end

local function selectedPresetId()
  local focused = ui.list:getFocusedChild()
  if currentCategory.id == 'preset' and focused and focused.presetId then
    return focused.presetId
  end
  if settings.currentPreset > 0 and settings.presets[settings.currentPreset] then
    return settings.currentPreset
  end
end

local function updatePresetButtons()
  local hasSelection = selectedPresetId() ~= nil
  ui.presetButtons.savePreset:setEnabled(hasSelection)
  ui.presetButtons.renamePreset:setEnabled(hasSelection)
  ui.presetButtons.deletePreset:setEnabled(hasSelection)
end

local function applyPreset(presetId)
  local preset = settings.presets[presetId]
  if not preset then return end
  tempOutfit = normalizeOutfit(table.copy(preset.outfit))
  settings.currentPreset = presetId
  refreshAddons()
  refreshMounted(preset.mounted)
  refreshColors()
  changed()
end

local function onCardFocus(list, focused, unfocused)
  if unfocused and unfocused.name then unfocused.name:setColor(COLOR_MUTED) end
  if not focused then return end
  focused.name:setColor(COLOR_TEXT)

  if currentCategory.id == 'preset' then
    applyPreset(focused.presetId)
    updatePresetButtons()
    return
  end

  tempOutfit[currentCategory.field] = focused.value
  settings.currentPreset = 0
  if currentCategory.id == 'outfit' then
    -- mantem os addons marcados que a roupa nova tambem tem
    local available = availableAddons()
    local addons = 0
    if hasAddon(tempOutfit.addons, 1) and hasAddon(available, 1) then addons = addons + 1 end
    if hasAddon(tempOutfit.addons, 2) and hasAddon(available, 2) then addons = addons + 2 end
    tempOutfit.addons = addons
    refreshAddons()
  elseif currentCategory.id == 'mount' then
    refreshMounted()
  end
  changed()
end

local function showCategory(category)
  currentCategory = category
  ui.list.onChildFocusChange = nil
  ui.list:destroyChildren()

  local isPreset = category.id == 'preset'
  ui.search:setVisible(not isPreset)
  ui.presetButtons:setVisible(isPreset)

  local selected = nil
  if isPreset then
    buildPresetCards()
    selected = settings.currentPreset > 0 and ui.list['card_' .. settings.currentPreset] or nil
  else
    buildCards(category)
    selected = ui.list['card_' .. tostring(tempOutfit[category.field])]
  end

  if not isPreset then
    local total = ui.list:getChildCount()
    ui.search:setPlaceholder(total == 1 and L('Buscar entre 1 item') or L('Buscar entre ' .. total .. ' itens'))
  end
  applyFilter()
  focusCard(selected)
  ui.list.onChildFocusChange = onCardFocus
  if isPreset then updatePresetButtons() end
end

local function onTabChange(group, selected)
  if selected then showCategory(getCategory(selected:getId())) end
end

-- ------------------------------------------------------------------ presets

local function stopRename(card, apply)
  if not card or not card.rename:isVisible() then return end
  local title = card.rename:getText():trim()
  card.rename:hide()
  card.name:show()
  if apply and #title > 0 then
    settings.presets[card.presetId].title = title
    card.name:setText(title)
    updateSummary()
  end
end

local function startRename(card)
  card.name:hide()
  card.rename:setText(card.name:getText())
  card.rename:setCursorPos(-1)
  card.rename:show()
  card.rename:focus()
  card.rename.onKeyDown = function(self, keyCode)
    if keyCode == KeyEnter or keyCode == KeyEscape then
      stopRename(card, keyCode == KeyEnter)
      return true
    end
    return false
  end
  card.rename.onFocusChange = function(self, focused)
    if not focused then stopRename(card, true) end
  end
end

function newPreset()
  local presetId = #settings.presets + 1
  settings.presets[presetId] = {
    title = L('Preset ') .. presetId,
    outfit = table.copy(tempOutfit),
    mounted = g_game.getFeature(GamePlayerMounts) and ui.mounted:isChecked() or false
  }
  settings.currentPreset = presetId
  if currentCategory.id ~= 'preset' then
    tabGroup:selectWidget(ui.tabs.preset)
  else
    showCategory(currentCategory)
  end
  local card = ui.list['card_' .. presetId]
  if card then startRename(card) end
  updateSummary()
end

function savePreset()
  local presetId = selectedPresetId()
  if not presetId then return end
  local preset = settings.presets[presetId]
  preset.outfit = table.copy(tempOutfit)
  preset.mounted = g_game.getFeature(GamePlayerMounts) and ui.mounted:isChecked() or false
  settings.currentPreset = presetId
  local card = ui.list['card_' .. presetId]
  if card then
    card.outfit:setOutfit(preset.outfit)
    card.outfit:setCenter(true)
  end
  updateSummary()
end

function renamePreset()
  local presetId = selectedPresetId()
  local card = presetId and ui.list['card_' .. presetId]
  if card then startRename(card) end
end

function deletePreset()
  local presetId = selectedPresetId()
  if not presetId then return end
  table.remove(settings.presets, presetId)
  if settings.currentPreset == presetId then
    settings.currentPreset = 0
  elseif settings.currentPreset > presetId then
    settings.currentPreset = settings.currentPreset - 1
  end
  showCategory(currentCategory)
  updatePresetButtons()
  updateSummary()
end

-- ------------------------------------------------------------------ janela

local function collectWidgets()
  ui = {}
  for _, id in ipairs({'preview', 'floor', 'creature', 'bars', 'previewOptions', 'colorsLabel', 'colorMode',
      'colorBoxPanel', 'addon1', 'addon2', 'mounted', 'tabs', 'search', 'presetButtons', 'list',
      'emptyLabel', 'summary', 'okButton', 'cancelButton'}) do
    ui[id] = window:recursiveGetChildById(id)
  end
end

local function setupTexts()
  window:setText(L('Personalizar personagem'))
  ui.colorsLabel:setText(L('Cores'))
  ui.addon1:setText(L('Addon 1'))
  ui.addon2:setText(L('Addon 2'))
  ui.mounted:setText(L('Montado'))
  ui.presetButtons.newPreset:setText(L('Novo'))
  ui.presetButtons.savePreset:setText(L('Atualizar'))
  ui.presetButtons.renamePreset:setText(L('Renomear'))
  ui.presetButtons.deletePreset:setText(L('Excluir'))
  ui.presetButtons.newPreset:setTooltip(L('Salva o visual atual como um preset novo'))
  ui.presetButtons.savePreset:setTooltip(L('Substitui o preset selecionado pelo visual atual'))
  ui.okButton:setText(L('Aplicar'))
  ui.cancelButton:setText(L('Cancelar'))
  ui.preview:getChildById('rotateLeft'):setTooltip(L('Girar'))
  ui.preview:getChildById('rotateRight'):setTooltip(L('Girar'))
end

local function setupPreviewOptions()
  for _, option in ipairs(PREVIEW_OPTIONS) do
    local chip = ui.previewOptions[option.id]
    chip:setText(L(option.label))
    chip:setVisible(hasFeature(option.feature))
    chip:setChecked(settings[option.id] == true)
    chip.onCheckChange = onPreviewOptionChange
  end
  previewCreature:setAnimate(settings.movement == true)
  ui.floor:setVisible(settings.showFloor == true)
  if settings.showFloor then animateFloor() end
end

local function setupColors()
  colorBoxes = {}
  colorBoxGroup = UIRadioGroup.create()
  for colorId = 0, 19 * 7 - 1 do
    local colorBox = g_ui.createWidget('ColorBox', ui.colorBoxPanel)
    colorBox:setImageColor(getOutfitColor(colorId))
    colorBox:setId('colorBox' .. colorId)
    colorBox.colorId = colorId
    colorBoxes[colorId] = colorBox
    colorBoxGroup:addWidget(colorBox)
  end
  colorBoxGroup.onSelectionChange = onColorCheckChange

  -- cada botao ganha a largura do proprio nome e o que sobra da linha e dividido entre eles
  colorModeGroup = UIRadioGroup.create()
  local textWidth = 0
  for _, part in ipairs(COLOR_PARTS) do
    local widget = ui.colorMode[part.id]
    widget:setText(L(part.label))
    textWidth = textWidth + widget:getTextSize().width
    colorModeGroup:addWidget(widget)
  end
  local spacing = 3 * (#COLOR_PARTS - 1)
  local extra = math.max(0, math.floor((ui.preview:getWidth() - spacing - textWidth) / #COLOR_PARTS))
  for _, part in ipairs(COLOR_PARTS) do
    local widget = ui.colorMode[part.id]
    widget:setWidth(widget:getTextSize().width + extra)
  end
  colorModeGroup.onSelectionChange = onColorModeChange
  colorModeGroup:selectWidget(ui.colorMode.head)
end

local function setupTabs()
  tabGroup = UIRadioGroup.create()
  for _, category in ipairs(CATEGORIES) do
    local tab = ui.tabs[category.id]
    tab:setText(L(category.label))
    tab:setWidth(math.max(64, tab:getTextSize().width + 22))
    tab:setVisible(hasFeature(category.feature))
    tabGroup:addWidget(tab)
  end
  tabGroup.onSelectionChange = onTabChange

  -- as abas ocupam so a largura delas; a busca e os botoes de preset ficam com o resto da linha
  local tabsWidth = 0
  local visibleTabs = 0
  for _, tab in ipairs(ui.tabs:getChildren()) do
    if tab:isExplicitlyVisible() then
      tabsWidth = tabsWidth + tab:getWidth()
      visibleTabs = visibleTabs + 1
    end
  end
  tabsWidth = tabsWidth + 4 * math.max(0, visibleTabs - 1)
  local rowWidth = window:getWidth() - window:getPaddingLeft() - window:getPaddingRight()
    - ui.preview:getWidth() - 12 - tabsWidth - 12
  local buttons = ui.presetButtons:getChildren()
  local buttonWidth = math.floor((rowWidth - 4 * (#buttons - 1)) / #buttons)
  for _, button in ipairs(buttons) do
    button:setWidth(buttonWidth)
  end

  tabGroup:selectWidget(ui.tabs.outfit)
end

function create(currentOutfit, outfitList, mountList, wingList, auraList, shaderList, healthBarList, manaBarList)
  if ignoreNextOutfitWindow and g_clock.millis() < ignoreNextOutfitWindow + 1000 then
    return
  end
  if window then
    destroy()
  end

  loadSettings()

  ServerData = {
    currentOutfit = currentOutfit,
    outfits = outfitList or {},
    mounts = mountList or {},
    wings = wingList or {},
    auras = auraList or {},
    shaders = shaderList or {},
    healthBars = healthBarList or {},
    manaBars = manaBarList or {}
  }
  tempOutfit = normalizeOutfit(table.copy(currentOutfit))
  -- a janela abre com o visual atual; o preset so continua marcado se for igual a ele
  local preset = settings.presets[settings.currentPreset]
  if not preset or not table.equals(normalizeOutfit(table.copy(preset.outfit)), tempOutfit) then
    settings.currentPreset = 0
  end

  window = g_ui.displayUI('outfitwindow')
  collectWidgets()
  previewCreature = ui.creature
  for i = 1, floorTiles * floorTiles do
    g_ui.createWidget('FloorTile', ui.floor)
  end

  setupTexts()
  setupPreviewOptions()
  setupColors()

  ui.addon1.onCheckChange = onAddonChange
  ui.addon2.onCheckChange = onAddonChange
  refreshAddons()
  ui.mounted:setVisible(g_game.getFeature(GamePlayerMounts))
  refreshMounted(g_game.getFeature(GamePlayerMounts) and g_game.getLocalPlayer():isMounted())

  ui.search.onTextChange = applyFilter
  setupTabs()

  updatePreview()
  updateSummary()
  window:raise()
  window:focus()
end

function destroy()
  if not window then return end
  saveSettings()
  if tabGroup then tabGroup:destroy() end
  if colorModeGroup then colorModeGroup:destroy() end
  if colorBoxGroup then colorBoxGroup:destroy() end
  tabGroup, colorModeGroup, colorBoxGroup = nil, nil, nil
  window:destroy()
  window = nil
  ui = {}
  colorBoxes = {}
  currentCategory = nil
  previewCreature = nil
  ServerData = {}
  settings = {}
end

function accept()
  if not window then return end
  if g_game.getFeature(GamePlayerMounts) then
    local player = g_game.getLocalPlayer()
    local mounted = ui.mounted:isChecked()
    if not player:isMounted() and mounted then
      player:mount()
    elseif player:isMounted() and not mounted then
      player:dismount()
    end
    local preset = settings.presets[settings.currentPreset]
    if preset then preset.mounted = mounted end
  end

  g_game.changeOutfit(tempOutfit)
  destroy()
end

function init()
  connect(g_game, { onOpenOutfitWindow = create, onGameEnd = destroy })
end

function terminate()
  disconnect(g_game, { onOpenOutfitWindow = create, onGameEnd = destroy })
  destroy()
end

-- ------------------------------------------------------------------ configuracoes

local function defaultSettings()
  return {
    movement = false,
    showFloor = false,
    showOutfit = true,
    showMount = false,
    showWings = false,
    showAura = false,
    showShader = false,
    showBars = false,
    presets = {},
    currentPreset = 0
  }
end

local function readSettingsFile()
  if not g_resources.fileExists(settingsFile) then
    return {}
  end
  local ok, data = pcall(function() return json.decode(g_resources.readFileContents(settingsFile)) end)
  if not ok then
    g_logger.error('[game_outfit] Couldn\'t load JSON: ' .. data)
    return nil
  end
  return type(data) == 'table' and data or {}
end

function loadSettings()
  local data = readSettingsFile() or {}
  settings = data[g_game.getCharacterName()] or defaultSettings()
  for key, value in pairs(defaultSettings()) do
    if settings[key] == nil then settings[key] = value end
  end
  settings.currentPreset = tonumber(settings.currentPreset) or 0
end

function saveSettings()
  local data = readSettingsFile()
  if not data then return end
  data[g_game.getCharacterName()] = settings
  local ok, encoded = pcall(function() return json.encode(data) end)
  if not ok then
    g_logger.error('[game_outfit] Couldn\'t save JSON: ' .. encoded)
    return
  end
  g_resources.makeDir('/settings')
  g_resources.writeFileContents(settingsFile, encoded)
end
