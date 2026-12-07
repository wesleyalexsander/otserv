minimapWidget = nil
minimapButton = nil
minimapWindow = nil
fullmapView = false
loaded = false
oldZoom = nil
oldPos = nil

-- mapa grande (Ctrl+M): janela no estilo dos módulos novos (MapFullWindow). À esquerda, os locais (as cidades do
-- mapa: o Centro e o centro de cada geração), a busca de Pokémon (nome ou número da Pokédex) e as opções; à direita,
-- o mapa. Os locais e as hunts vêm do servidor uma vez (o "atlas", opcode RADAR_OPCODE,
-- server/data/scripts/creaturescripts/minimap_radar.lua). Com "Mostrar Pokémon no mapa", cada hunt aparece no mapa
-- com a sprite do Pokémon dela no centro.
-- Portais: o servidor manda o destino de cada portal e o client escreve em cima dele (Tile:setText) quando ele aparece
-- na tela.
local RADAR_OPCODE = 219
local CYCLE_MS = 400
local MAX_RESULTS = 60
local HIGHLIGHT_MS = 2500
local PORTAL_COLOR = '#9fd8ff'
local fullWindow = nil
local windowWasOpen = true
local pokemonOn = false
local spawnMarks = {}
local cycleEvent = nil
local atlas = nil -- {towns = {...}, hunts = {...}, complete = bool}
local atlasRequested = false
local portals = {}

function init()
  minimapWindow = g_ui.loadUI('minimap', modules.game_interface.getRightPanel())
  minimapWindow:setContentMinimumHeight(64)

  if not minimapWindow.forceOpen then
    minimapButton = modules.client_topmenu.addRightGameToggleButton('minimapButton', 
      tr('Minimap') .. ' (Ctrl+Shift+M)', '/images/topbuttons/minimap', toggle)
    minimapButton:setOn(true)
  end

  minimapWidget = minimapWindow:recursiveGetChildById('minimap')

  local gameRootPanel = modules.game_interface.getRootPanel()
  g_keyboard.bindKeyPress('Alt+Left', function() minimapWidget:move(1,0) end, gameRootPanel)
  g_keyboard.bindKeyPress('Alt+Right', function() minimapWidget:move(-1,0) end, gameRootPanel)
  g_keyboard.bindKeyPress('Alt+Up', function() minimapWidget:move(0,1) end, gameRootPanel)
  g_keyboard.bindKeyPress('Alt+Down', function() minimapWidget:move(0,-1) end, gameRootPanel)
  -- Ctrl+M abre o mapa grande; Ctrl+Shift+M mostra/esconde a janela do minimapa
  g_keyboard.bindKeyDown('Ctrl+M', toggleFullMap)
  g_keyboard.bindKeyDown('Ctrl+Shift+M', toggle)
  pokemonOn = g_settings.getBoolean('minimap_pokemon', false)
  ProtocolGame.registerExtendedJSONOpcode(RADAR_OPCODE, onRadar)
  connect(LocalPlayer, {onPositionChange = applyPortals})

  minimapWindow:setup()

  connect(g_game, {
    onGameStart = online,
    onGameEnd = offline,
  })

  connect(LocalPlayer, {
    onPositionChange = updateCameraPosition
  })

  if g_game.isOnline() then
    online()
  end
end

function terminate()
  if g_game.isOnline() then
    saveMap()
  end
  if fullmapView then
    toggleFullMap()
  end
  ProtocolGame.unregisterExtendedJSONOpcode(RADAR_OPCODE)
  disconnect(LocalPlayer, {onPositionChange = applyPortals})

  disconnect(g_game, {
    onGameStart = online,
    onGameEnd = offline,
  })

  disconnect(LocalPlayer, {
    onPositionChange = updateCameraPosition
  })

  local gameRootPanel = modules.game_interface.getRootPanel()
  g_keyboard.unbindKeyPress('Alt+Left', gameRootPanel)
  g_keyboard.unbindKeyPress('Alt+Right', gameRootPanel)
  g_keyboard.unbindKeyPress('Alt+Up', gameRootPanel)
  g_keyboard.unbindKeyPress('Alt+Down', gameRootPanel)
  g_keyboard.unbindKeyDown('Ctrl+M')
  g_keyboard.unbindKeyDown('Ctrl+Shift+M')

  minimapWindow:destroy()
  if minimapButton then
    minimapButton:destroy()
  end
end

function toggle()
  if not minimapButton then return end
  if minimapButton:isOn() then
    minimapWindow:close()
    minimapButton:setOn(false)
  else
    minimapWindow:open()
    minimapButton:setOn(true)
  end
end

function onMiniWindowClose()
  if minimapButton then
    minimapButton:setOn(false)
  end
end

function online()
  loadMap()
  updateCameraPosition()
  atlas = nil
  atlasRequested = false
  portals = {}
  local protocolGame = g_game.getProtocolGame()
  if protocolGame then
    protocolGame:sendExtendedJSONOpcode(RADAR_OPCODE, {action = 'portals'})
  end
end

function offline()
  if fullmapView then
    toggleFullMap()
  end
  saveMap()
end

function loadMap()
  local clientVersion = g_game.getClientVersion()

  g_minimap.clean()
  loaded = false

  local minimapFile = '/minimap.otmm'
  local dataMinimapFile = '/data' .. minimapFile
  local versionedMinimapFile = '/minimap' .. clientVersion .. '.otmm'
  if g_resources.fileExists(dataMinimapFile) then
    loaded = g_minimap.loadOtmm(dataMinimapFile)
  end
  if not loaded and g_resources.fileExists(versionedMinimapFile) then
    loaded = g_minimap.loadOtmm(versionedMinimapFile)
  end
  if not loaded and g_resources.fileExists(minimapFile) then
    loaded = g_minimap.loadOtmm(minimapFile)
  end
  if not loaded then
    print("Minimap couldn't be loaded, file missing?")
  end
  minimapWidget:load()
end

function saveMap()
  local clientVersion = g_game.getClientVersion()
  local minimapFile = '/minimap' .. clientVersion .. '.otmm' 
  g_minimap.saveOtmm(minimapFile)
  minimapWidget:save()
end

-- por cima do minimapa da miniwindow: X, Y e andar do jogador (canto de baixo) e o botão do mapa grande
local function updateCoords(pos)
  local coords = minimapWidget.coords
  if not coords then return end -- layouts retro/mobile não têm as coordenadas
  coords.x:setText(pos and tostring(pos.x) or '-')
  coords.y:setText(pos and tostring(pos.y) or '-')
  coords.z:setText(pos and tostring(pos.z) or '-')
end

-- clique nas coordenadas: copia "x, y, z" para o jogador colar no report de bug (o GM usa com /pos x, y, z)
function copyPosition()
  local player = g_game.getLocalPlayer()
  local pos = player and player:getPosition()
  if not pos then return end
  local text = string.format('%d, %d, %d', pos.x, pos.y, pos.z)
  g_window.setClipboardText(text)
  modules.game_textmessage.displayStatusMessage('Posição copiada: ' .. text)
end

-- coordenadas e botão do mapa grande só na miniwindow (o mapa grande tem o próprio cabeçalho)
local function setOverlayVisible(visible)
  for _, id in ipairs({'coords', 'fullMapButton'}) do
    local widget = minimapWidget[id]
    if widget then widget:setVisible(visible) end
  end
end

function updateCameraPosition()
  local player = g_game.getLocalPlayer()
  if not player then return end
  local pos = player:getPosition()
  updateCoords(pos)
  if not pos then return end
  if not minimapWidget:isDragging() then
    if not fullmapView then
      minimapWidget:setCameraPosition(player:getPosition())
    end
    minimapWidget:setCrossPosition(player:getPosition())
  end
end

function toggleFullMap()
  if not g_game.isOnline() and not fullmapView then return end
  if not fullmapView then
    fullmapView = true
    windowWasOpen = minimapWindow:isVisible()
    minimapWindow:hide()
    openFullWindow()
    minimapWidget:setParent(fullWindow.mapPanel)
    minimapWidget:fill('parent')
    minimapWidget:setAlternativeWidgetsVisible(true)
    minimapWidget:hideFloor()
    setOverlayVisible(false)
  else
    fullmapView = false
    -- o minimapa sai da janela antes dela ser destruída (senão é destruído junto, como filho do mapPanel)
    minimapWidget:setParent(minimapWindow:getChildById('contentsPanel'))
    minimapWidget:fill('parent')
    setOverlayVisible(true)
    closeFullWindow()
    minimapWidget.floorUpWidget:show()
    minimapWidget.floorDownWidget:show()
    if windowWasOpen then
      minimapWindow:show()
    end
    minimapWidget:setAlternativeWidgetsVisible(false)
  end

  local zoom = oldZoom or 0
  local pos = oldPos or minimapWidget:getCameraPosition()
  oldZoom = minimapWidget:getZoom()
  oldPos = minimapWidget:getCameraPosition()
  minimapWidget:setZoom(zoom)
  minimapWidget:setCameraPosition(pos)
end

-- ---------------------------------------------------------------- mapa grande: janela, locais, busca e hunts

local function sameTile(a, b)
  return a and b and a.x == b.x and a.y == b.y and a.z == b.z
end

local function clearSpawnMarks()
  for _, mark in ipairs(spawnMarks) do
    mark:destroy()
  end
  spawnMarks = {}
end

-- local mais perto da câmera (para o subtítulo do cabeçalho)
local function placeAt(pos)
  if not atlas or not pos then return nil end
  local best, bestDistance
  for _, town in ipairs(atlas.towns) do
    if town.z == pos.z then
      local distance = math.max(math.abs(town.x - pos.x), math.abs(town.y - pos.y))
      if not bestDistance or distance < bestDistance then
        best, bestDistance = town, distance
      end
    end
  end
  return best
end

local function drawSpawnMarks()
  clearSpawnMarks()
  if not pokemonOn or not atlas or not fullmapView then return end
  local z = (minimapWidget:getCameraPosition() or {}).z
  for _, hunt in ipairs(atlas.hunts) do
    if hunt.z == z then
      local mark = g_ui.createWidget('MapSpawnMark')
      minimapWidget:insertChild(1, mark)
      mark:setOutfit({type = hunt.l})
      mark:setTooltip(string.format('#%03d %s', hunt.d, hunt.n))
      minimapWidget:centerInPosition(mark, {x = hunt.x, y = hunt.y, z = hunt.z})
      mark.hunt = hunt
      table.insert(spawnMarks, mark)
    end
  end
end

local function goTo(pos)
  if not pos then return end
  minimapWidget:setCameraPosition({x = pos.x, y = pos.y, z = pos.z})
end

-- destaca a hunt no mapa por alguns segundos (a marca dela cresce; sem as marcas ligadas, uma marca temporária)
local function highlight(hunt)
  local mark
  for _, m in ipairs(spawnMarks) do
    if m.hunt == hunt then mark = m end
  end
  local temporary = false
  if not mark then
    mark = g_ui.createWidget('MapSpawnMark')
    minimapWidget:insertChild(1, mark)
    mark:setOutfit({type = hunt.l})
    temporary = true
  end
  mark:setSize({width = 48, height = 48})
  minimapWidget:centerInPosition(mark, {x = hunt.x, y = hunt.y, z = hunt.z})
  scheduleEvent(function()
    if mark:isDestroyed() then return end
    if temporary then
      mark:destroy()
    else
      mark:setSize({width = 30, height = 30})
      minimapWidget:centerInPosition(mark, {x = hunt.x, y = hunt.y, z = hunt.z})
    end
  end, HIGHLIGHT_MS)
end

local function fillPlaces()
  if not fullWindow or not atlas then return end
  local list = fullWindow.sidebar.places
  list:destroyChildren()
  for _, town in ipairs(atlas.towns) do
    local button = g_ui.createWidget('MapPlaceButton', list)
    button:setText(town.n)
    button.onClick = function() goTo(town) end
  end
end

function updateSearch()
  if not fullWindow then return end
  local results = fullWindow.sidebar.results
  results:destroyChildren()
  if not atlas then
    fullWindow.sidebar.resultsInfo:setText('Carregando o mapa...')
    return
  end
  local text = fullWindow.sidebar.searchEdit:getText():lower():gsub('^%s+', ''):gsub('%s+$', '')
  local number = tonumber((text:gsub('^#', '')))
  local found = {}
  for _, hunt in ipairs(atlas.hunts) do
    if text == '' or (number and hunt.d == number) or (not number and hunt.n:lower():find(text, 1, true)) then
      table.insert(found, hunt)
    end
  end
  table.sort(found, function(a, b) return a.d < b.d or (a.d == b.d and a.n < b.n) end)
  for i = 1, math.min(#found, MAX_RESULTS) do
    local hunt = found[i]
    local row = g_ui.createWidget('MapHuntRow', results)
    row.creature:setOutfit({type = hunt.l})
    row.name:setText(hunt.n)
    local place = placeAt(hunt)
    row.info:setText(string.format('#%03d%s', hunt.d, place and ('  ·  ' .. place.n) or ''))
    row.onClick = function()
      goTo(hunt)
      highlight(hunt)
    end
  end
  if #found == 0 then
    fullWindow.sidebar.resultsInfo:setText('Nenhum Pokémon encontrado.')
  elseif #found > MAX_RESULTS then
    fullWindow.sidebar.resultsInfo:setText(string.format('%d hunts: mostrando as %d primeiras.', #found, MAX_RESULTS))
  else
    fullWindow.sidebar.resultsInfo:setText(string.format('%d hunt%s.', #found, #found == 1 and '' or 's'))
  end
end

local function requestAtlas()
  if atlasRequested then return end
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame then return end
  atlasRequested = true
  protocolGame:sendExtendedJSONOpcode(RADAR_OPCODE, {action = 'atlas'})
end

local function cycle()
  cycleEvent = nil
  if not fullmapView or not fullWindow then return end
  local pos = minimapWidget:getCameraPosition()
  if pos then
    local place = placeAt(pos)
    fullWindow.header.placeLabel:setText((place and (place.n .. '  ·  ') or '') .. pos.x .. ', ' .. pos.y)
  end
  cycleEvent = scheduleEvent(cycle, CYCLE_MS)
end

function openFullWindow()
  if fullWindow then fullWindow:destroy() end
  local root = modules.game_interface.getRootPanel()
  fullWindow = g_ui.createWidget('MapFullWindow', root)
  local size = root:getSize()
  fullWindow:setSize({width = math.max(760, math.floor(size.width * 0.86)), height = math.max(500, math.floor(size.height * 0.86))})
  fullWindow.sidebar.pokemonCheck:setChecked(pokemonOn)
  fullWindow.sidebar.searchEdit.onTextChange = updateSearch
  fullWindow:raise()
  fullWindow:focus()
  fullWindow.sidebar.searchEdit:focus()
  requestAtlas()
  fillPlaces()
  updateSearch()
  cycle()
end

function closeFullWindow()
  if cycleEvent then
    removeEvent(cycleEvent)
    cycleEvent = nil
  end
  clearSpawnMarks()
  if fullWindow then
    fullWindow:destroy()
    fullWindow = nil
  end
end

function setPokemonVisible(on)
  if pokemonOn == on then return end
  pokemonOn = on
  g_settings.set('minimap_pokemon', pokemonOn)
  drawSpawnMarks()
end

function centerOnPlayer()
  local player = g_game.getLocalPlayer()
  if player then goTo(player:getPosition()) end
end

-- ---------------------------------------------------------------- portais (destino escrito em cima de cada um)

function applyPortals()
  local player = g_game.getLocalPlayer()
  local pos = player and player:getPosition()
  if not pos then return end
  for _, portal in ipairs(portals) do
    if portal.z == pos.z and math.abs(portal.x - pos.x) <= 12 and math.abs(portal.y - pos.y) <= 10 then
      local tile = g_map.getTile({x = portal.x, y = portal.y, z = portal.z})
      if tile and tile:getText() == '' then
        tile:setText(portal.t, PORTAL_COLOR)
      end
    end
  end
end

-- ---------------------------------------------------------------- servidor

function onRadar(protocol, opcode, data)
  if type(data) ~= 'table' then return end
  if data.action == 'portals' then
    portals = {}
    for _, entry in ipairs(data.list or {}) do
      table.insert(portals, {x = tonumber(entry.x), y = tonumber(entry.y), z = tonumber(entry.z), t = tostring(entry.t or '')})
    end
    applyPortals()
    scheduleEvent(applyPortals, 1000)
    return
  end
  if data.action ~= 'atlas' then return end
  -- o atlas chega em partes (o servidor divide para caber numa mensagem): a primeira traz os locais e recomeça
  if tonumber(data.part) == 1 or not atlas then
    atlas = {towns = {}, hunts = {}, complete = false}
    for _, entry in ipairs(data.towns or {}) do
      table.insert(atlas.towns, {n = tostring(entry.n), x = tonumber(entry.x), y = tonumber(entry.y), z = tonumber(entry.z)})
    end
  end
  for _, entry in ipairs(data.hunts or {}) do
    table.insert(atlas.hunts, {n = tostring(entry.n), d = tonumber(entry.d) or 0, l = tonumber(entry.l) or 0,
      x = tonumber(entry.x), y = tonumber(entry.y), z = tonumber(entry.z)})
  end
  if data.last then
    atlas.complete = true
    fillPlaces()
    updateSearch()
    drawSpawnMarks()
  end
end
