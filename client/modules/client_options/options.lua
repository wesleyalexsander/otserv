-- Janela de opcoes. As paginas sao montadas a partir da tabela PAGES: cada pagina tem secoes e cada
-- secao tem linhas (caixa de marcar, controle deslizante, lista ou botao). Os valores continuam
-- salvos no g_settings com as mesmas chaves do modulo original.

local defaultOptions = {
  layout = DEFAULT_LAYOUT, -- set in init.lua
  vsync = true,
  showFps = true,
  showPing = true,
  fullscreen = false,
  classicView = not g_app.isMobile(),
  cacheMap = g_app.isMobile(),
  classicControl = not g_app.isMobile(),
  smartWalk = false,
  dash = false,
  autoChaseOverride = true,
  showStatusMessagesInConsole = true,
  showEventMessagesInConsole = true,
  showInfoMessagesInConsole = true,
  showTimestampsInConsole = true,
  showLevelsInConsole = true,
  showPrivateMessagesInConsole = true,
  showPrivateMessagesOnScreen = true,
  npcDialogAnimation = true, -- fala do NPC aparecendo letra por letra (game_npcdialog)
  -- avisos no canto da tela (game_toast)
  toastEnabled = true,
  toastMax = 3,
  toastDuration = 5,
  toastPosition = 1,
  toastInConsole = true,
  rightPanels = 1,
  leftPanels = g_app.isMobile() and 1 or 2,
  containerPanel = 8,
  backgroundFrameRate = 60,
  enableAudio = true,
  enableMusicSound = false,
  musicSoundVolume = 100,
  botSoundVolume = 100,
  enableLights = false,
  enableShadows = true,
  floorFading = 500,
  crosshair = 2,
  ambientLight = 100,
  optimizationLevel = 1,
  displayNames = true,
  displayHealth = true,
  displayMana = true,
  displayHealthOnTop = false,
  showHealthManaCircle = false,
  hidePlayerBars = false,
  highlightThingsUnderCursor = true,
  displayText = true,
  showMoveNames = true, -- nome do golpe subindo em cima do Pokémon (game_pokemon)
  dontStretchShrink = false,
  turnDelay = 30,
  hotkeyDelay = 30,

  wsadWalking = false,
  walkFirstStepDelay = 200,
  walkTurnDelay = 100,
  walkStairsDelay = 50,
  walkTeleportDelay = 200,
  walkCtrlTurnDelay = 150,


  actionbar1 = true,
  actionbar2 = false,
  actionbar3 = false,
  actionbar4 = false,
  actionbar5 = false,
  actionbar6 = false,
  actionbar7 = false,
  actionbar8 = false,
  actionbar9 = false,

  actionbarLock = false,
  actionbarSlots = 50,

  profile = 1,

  mapQuality = 4
}

-- o codigo-fonte e UTF-8, mas o client desenha bytes Latin-1
local function L(text)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

local function ms(value) return value .. ' ms' end
local function percent(value) return value .. '%' end

-- texto do valor mostrado a direita dos controles deslizantes
local actionbarSlotsEvent = nil

local VALUE_FORMAT = {
  hotkeyDelay = ms,
  walkFirstStepDelay = ms,
  walkTurnDelay = ms,
  walkCtrlTurnDelay = ms,
  walkStairsDelay = ms,
  walkTeleportDelay = ms,
  floorFading = ms,
  toastDuration = function(value) return value .. ' s' end,
  actionbarSlots = function(value) return value .. ' slots' end,
  ambientLight = percent,
  musicSoundVolume = percent,
  botSoundVolume = percent,
  backgroundFrameRate = function(value)
    if value <= 0 or value >= 201 then return L('sem limite') end
    return value .. ' fps'
  end
}

local function layoutOptions()
  local result = {'Default'}
  for _, file in ipairs(g_resources.listDirectoryFiles('/layouts', false, true)) do
    if g_resources.directoryExists('/layouts/' .. file) then
      table.insert(result, (file:gsub('^%l', string.upper)))
    end
  end
  return result
end

-- tipos de linha: check, slider, combo, button, hint, inline (varias caixas lado a lado)
-- mobile = false esconde a linha no celular
local PAGES = {
  {
    id = 'game', title = 'Jogo', description = 'Controles, atalhos e movimentação.',
    sections = {
      { title = 'Controles', rows = {
        { type = 'check', id = 'classicControl', text = 'Controle clássico', mobile = false,
          tooltip = 'Clique esquerdo anda e clique direito usa/olha, como no cliente antigo' },
        { type = 'check', id = 'autoChaseOverride', text = 'Trocar o modo de perseguição automaticamente ao andar' },
        { type = 'check', id = 'wsadWalking', text = 'Andar com W, A, S e D', mobile = false,
          tooltip = 'Desliga o chat e usa W, A, S e D para andar' },
        { type = 'check', id = 'smartWalk', text = 'Andar inteligente',
          tooltip = 'Dá o passo na diagonal conforme as teclas que você estiver apertando' },
        { type = 'check', id = 'dash', text = 'Andar rápido (DASH)',
          tooltip = 'Dá o próximo passo sem esperar o servidor confirmar o anterior' },
      }},
      { title = 'Atalhos', rows = {
        { type = 'slider', id = 'hotkeyDelay', text = 'Atraso das hotkeys', min = 5, max = 50,
          tooltip = 'Dá tempo de virar enquanto anda se você apertar várias teclas ao mesmo tempo' },
        { type = 'check', id = 'actionbarLock', text = 'Desativar os atalhos da action bar com o chat ligado' },
      }},
      { title = 'Atrasos de movimento', mobile = false, rows = {
        { type = 'hint', text = 'Tempo de espera antes do próximo passo. Valores menores deixam o personagem mais rápido de responder.' },
        { type = 'slider', id = 'walkFirstStepDelay', text = 'Depois do primeiro passo', min = 50, max = 300 },
        { type = 'slider', id = 'walkTurnDelay', text = 'Depois de virar', min = 0, max = 300 },
        { type = 'slider', id = 'walkCtrlTurnDelay', text = 'Depois de virar com Ctrl', min = 0, max = 300 },
        { type = 'slider', id = 'walkStairsDelay', text = 'Depois de trocar de andar', min = 0, max = 300 },
        { type = 'slider', id = 'walkTeleportDelay', text = 'Depois de um teleporte', min = 0, max = 300 },
      }},
      { title = 'Idioma', rows = {
        { type = 'button', text = 'Trocar idioma', onClick = function() modules.client_locales.createWindow() end },
      }},
    }
  },
  {
    id = 'interface', title = 'Interface', description = 'Layout, painéis e barras da tela.',
    sections = {
      { title = 'Layout', mobile = false, rows = {
        { type = 'combo', id = 'layout', text = 'Tema da interface', options = layoutOptions, byText = true },
        { type = 'hint', text = 'A troca de tema só vale depois de reiniciar o cliente.' },
      }},
      { title = 'Visão do jogo', mobile = false, rows = {
        { type = 'check', id = 'classicView', text = 'Visão clássica' },
        { type = 'check', id = 'cacheMap', text = 'Guardar o mapa em cache (fora da visão clássica)' },
      }},
      { title = 'Painéis laterais', rows = {
        { type = 'combo', id = 'leftPanels', text = 'Painéis à esquerda', options = {'0', '1', '2', '3', '4'} },
        { type = 'combo', id = 'rightPanels', text = 'Painéis à direita', options = {'1', '2', '3', '4'} },
        { type = 'combo', id = 'containerPanel', text = 'Abrir containers no', tooltip = 'Painel onde os containers novos são abertos',
          options = {'1º painel esquerdo', '2º painel esquerdo', '3º painel esquerdo', '4º painel esquerdo',
                     '1º painel direito', '2º painel direito', '3º painel direito', '4º painel direito'} },
      }},
      { title = 'Barras de ação', rows = {
        { type = 'inline', text = 'Embaixo', ids = {'actionbar1', 'actionbar2', 'actionbar3'} },
        { type = 'inline', text = 'À esquerda', ids = {'actionbar4', 'actionbar5', 'actionbar6'}, mobile = false },
        { type = 'inline', text = 'À direita', ids = {'actionbar7', 'actionbar8', 'actionbar9'}, mobile = false },
        { type = 'slider', id = 'actionbarSlots', text = 'Slots por barra', min = 10, max = 50 },
      }},
      { title = 'Barras de status', rows = {
        { type = 'check', id = 'showHealthManaCircle', text = 'Círculos de vida e mana', mobile = false },
      }},
    }
  },
  {
    id = 'map', title = 'Mapa', description = 'O que aparece sobre o mapa e as criaturas.',
    sections = {
      { title = 'Criaturas', rows = {
        { type = 'check', id = 'displayNames', text = 'Nomes das criaturas' },
        { type = 'check', id = 'displayHealth', text = 'Barras de vida das criaturas' },
        { type = 'check', id = 'displayHealthOnTop', text = 'Barras de vida acima dos textos', mobile = false },
        { type = 'check', id = 'hidePlayerBars', text = 'Barra de vida do seu personagem' },
        { type = 'check', id = 'displayMana', text = 'Barra de mana do seu personagem', mobile = false },
        { type = 'hint', text = 'Ctrl+N alterna entre mostrar nomes, barras ou nada.' },
      }},
      { title = 'Mapa', rows = {
        { type = 'check', id = 'displayText', text = 'Mensagens de texto sobre o mapa' },
        { type = 'check', id = 'showMoveNames', text = 'Nome dos golpes em cima do Pokémon',
          tooltip = 'O nome do golpe sobe na cor do tipo quando um Pokémon usa um golpe' },
        { type = 'check', id = 'highlightThingsUnderCursor', text = 'Destacar o que estiver sob o cursor' },
        { type = 'combo', id = 'crosshair', text = 'Mira', options = {'Nenhuma', 'Padrão', 'Completa'} },
      }},
      { title = 'Andares', rows = {
        { type = 'slider', id = 'floorFading', text = 'Transição entre andares', min = 0, max = 2000 },
        { type = 'hint', id = 'floorFadingHint', text = 'A transição não funciona com a iluminação ligada.' },
      }},
    }
  },
  {
    id = 'console', title = 'Console', description = 'Mensagens que aparecem no chat e na tela.',
    sections = {
      { title = 'Mostrar no console', rows = {
        { type = 'check', id = 'showInfoMessagesInConsole', text = 'Mensagens de informação' },
        { type = 'check', id = 'showEventMessagesInConsole', text = 'Mensagens de evento' },
        { type = 'check', id = 'showStatusMessagesInConsole', text = 'Mensagens de status' },
        { type = 'check', id = 'showPrivateMessagesInConsole', text = 'Mensagens privadas' },
      }},
      { title = 'Formato', rows = {
        { type = 'check', id = 'showTimestampsInConsole', text = 'Horário de cada mensagem' },
        { type = 'check', id = 'showLevelsInConsole', text = 'Level de quem fala' },
      }},
      { title = 'Na tela', rows = {
        { type = 'check', id = 'showPrivateMessagesOnScreen', text = 'Mensagens privadas no meio da tela' },
      }},
      { title = 'Avisos no canto', rows = {
        { type = 'check', id = 'toastEnabled', text = 'Mostrar avisos no canto da tela',
          tooltip = 'Missões, níveis do passe e outros avisos. Desligado, eles vão só para o Server Log' },
        { type = 'combo', id = 'toastMax', text = 'Avisos ao mesmo tempo', options = {'1', '2', '3', '4', '5', '6'},
          tooltip = 'Quando chega um a mais, o mais antigo sai' },
        { type = 'slider', id = 'toastDuration', text = 'Tempo na tela', min = 2, max = 15 },
        { type = 'combo', id = 'toastPosition', text = 'Posição',
          options = {'Em cima, à direita', 'Embaixo, à direita', 'Em cima, à esquerda'} },
        { type = 'check', id = 'toastInConsole', text = 'Também guardar os avisos no Server Log' },
        { type = 'button', text = 'Testar aviso', onClick = function()
          if modules.game_toast then modules.game_toast.preview() end
        end },
      }},
      { title = 'Conversa com NPC', rows = {
        { type = 'check', id = 'npcDialogAnimation', text = 'Animar a fala dos NPCs', tooltip = 'A fala aparece letra por letra; desligado, aparece inteira na hora' },
      }},
    }
  },
  {
    id = 'graphics', title = 'Gráficos', description = 'Tela, desempenho e iluminação.',
    sections = {
      { title = 'Placa de vídeo', rows = {
        { type = 'hint', id = 'gpuInfo', text = '' },
      }},
      { title = 'Tela', rows = {
        { type = 'check', id = 'fullscreen', text = 'Tela cheia', tooltip = 'Ctrl+Shift+F' },
        { type = 'check', id = 'vsync', text = 'Sincronização vertical (VSync)', tooltip = 'Limita o FPS, normalmente a 60' },
        { type = 'combo', id = 'mapQuality', text = 'Qualidade do mapa',
          tooltip = 'Pixelado: pixels duros. Suavizado: filtro comum (fica borrado). Retro nítido: amplia por inteiro e só suaviza a sobra. HD (padrão): filtro xBR que arredonda as bordas do pixel art',
          options = {'Pixelado', 'Suavizado', 'Retro nítido', 'HD'} },
        { type = 'check', id = 'showFps', text = 'Mostrar FPS' },
        { type = 'check', id = 'showPing', text = 'Mostrar ping', tooltip = 'Tempo de resposta do servidor, em milissegundos' },
      }},
      { title = 'Desempenho', rows = {
        { type = 'combo', id = 'optimizationLevel', text = 'Nível de otimização',
          options = {'Automático', 'Nenhum', 'Baixo', 'Médio', 'Alto', 'Máximo'} },
        { type = 'hint', text = 'Os níveis Alto e Máximo podem causar defeitos visuais.' },
        { type = 'slider', id = 'backgroundFrameRate', text = 'Limite de FPS', min = 10, max = 201 },
      }},
      { title = 'Iluminação', rows = {
        { type = 'check', id = 'enableLights', text = 'Iluminação' },
        { type = 'check', id = 'enableShadows', text = 'Sombras' },
        { type = 'slider', id = 'ambientLight', text = 'Luz ambiente', min = 0, max = 100 },
      }},
      { title = 'FPS baixo?', mobile = false, rows = {
        { type = 'hint', text = 'Use a versão OpenGL (_gl), desligue o VSync, aumente o nível de otimização ou diminua a resolução da tela.' },
      }},
    }
  },
  {
    id = 'audio', title = 'Áudio', description = 'Som, música e volumes.',
    sections = {
      { title = 'Som', rows = {
        { type = 'check', id = 'enableAudio', text = 'Ativar áudio' },
        { type = 'check', id = 'enableMusicSound', text = 'Música' },
      }},
      { title = 'Volume', rows = {
        { type = 'slider', id = 'musicSoundVolume', text = 'Música', min = 0, max = 100 },
        { type = 'slider', id = 'botSoundVolume', text = 'Sons do bot', min = 0, max = 100 },
      }},
    }
  },
  {
    id = 'advanced', title = 'Avançado', description = 'Perfil de configurações e opções de depuração.',
    sections = {
      { title = 'Perfil', rows = {
        { type = 'combo', id = 'profile', text = 'Perfil de configurações',
          options = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '10'} },
        { type = 'hint', text = 'Cada perfil guarda as próprias configurações dos módulos, como action bars e bot.' },
      }},
      { title = 'Depuração', id = 'extras', rows = {} },
    }
  },
}

local optionsWindow
local optionsButton
local audioButton
local ui = {}
local navGroup = nil
local pages = {}          -- id -> {nav, panel, scrollbar, page}
local pageOrder = {}
local optionWidgets = {}  -- chave da opcao -> widget que mostra o valor
local optionRows = {}     -- chave da opcao -> linha inteira (para habilitar/desabilitar)
local options = {}
local extraOptions = {}

-- ------------------------------------------------------------------ montagem das paginas

local function visibleOnThisDevice(entry)
  return not (g_app.isMobile() and entry.mobile == false)
end

-- slider: clique ou arraste no trilho, roda do mouse muda de 1 em 1
local KNOB_CLIP = { normal = {x = 0, y = 0, width = 16, height = 16},
                    hover = {x = 0, y = 16, width = 16, height = 16},
                    pressed = {x = 0, y = 32, width = 16, height = 16} }

local function createSlider(section, row)
  local widget = g_ui.createWidget('OptSlider', section)
  widget.title:setText(L(row.text))
  widget.isSlider = true
  widget.minimum, widget.maximum = row.min, row.max
  widget.current = row.min
  local area, knob, fill, track = widget.area, widget.area.knob, widget.area.fill, widget.area.track

  -- desenha o valor atual (sem avisar o setOption)
  function widget.setSliderValue(self, value)
    value = math.max(self.minimum, math.min(self.maximum, math.floor(value + 0.5)))
    self.current = value
    -- o trilho ocupa a largura toda; o centro do botao anda de uma ponta a outra
    local ratio = (value - self.minimum) / math.max(1, self.maximum - self.minimum)
    local offset = math.floor(ratio * track:getWidth() + 0.5)
    knob:setMarginLeft(offset - math.floor(knob:getWidth() / 2))
    fill:setWidth(offset)
    if VALUE_FORMAT[row.id] then
      self.value:setText(VALUE_FORMAT[row.id](value))
    end
  end

  local function valueAt(mouseX)
    local ratio = (mouseX - track:getX()) / math.max(1, track:getWidth())
    ratio = math.max(0, math.min(1, ratio))
    return widget.minimum + ratio * (widget.maximum - widget.minimum)
  end

  local function change(value)
    local before = widget.current
    widget:setSliderValue(value)
    if widget.current ~= before then
      setOption(row.id, widget.current)
    end
  end

  local function refreshKnob()
    local state = area:isPressed() and 'pressed' or (area:isHovered() and 'hover' or 'normal')
    knob:setImageClip(KNOB_CLIP[state])
  end

  area.onMousePress = function(self, mousePos, button)
    if button ~= MouseLeftButton or not self:isEnabled() then return false end
    change(valueAt(mousePos.x))
    addEvent(refreshKnob)
    return true
  end
  area.onMouseMove = function(self, mousePos)
    if self:isPressed() then change(valueAt(mousePos.x)) end
  end
  area.onMouseRelease = function() addEvent(refreshKnob) end
  area.onHoverChange = refreshKnob
  area.onMouseWheel = function(self, mousePos, direction)
    if not self:isEnabled() then return false end
    change(widget.current + (direction == MouseWheelUp and 1 or -1))
    return true
  end
  -- a largura so existe depois do layout; redesenha quando ela muda
  area.onGeometryChange = function() widget:setSliderValue(widget.current) end
  return widget
end

local function createRow(section, row)
  local widget
  if row.type == 'check' then
    widget = g_ui.createWidget('OptCheck', section)
    widget:setId(row.id)
    widget:setText(L(row.text))
    widget.onCheckChange = function(self, checked) setOption(row.id, checked) end
    optionWidgets[row.id] = widget
    optionRows[row.id] = widget
  elseif row.type == 'slider' then
    widget = createSlider(section, row)
    optionWidgets[row.id] = widget
    optionRows[row.id] = widget
  elseif row.type == 'combo' then
    widget = g_ui.createWidget('OptCombo', section)
    widget.title:setText(L(row.text))
    local combo = widget.combo
    combo:setId(row.id)
    -- o handler entra depois das opcoes: o primeiro addOption ja dispara onOptionChange
    local list = type(row.options) == 'function' and row.options() or row.options
    for _, option in ipairs(list) do
      combo:addOption(L(option))
    end
    combo.byText = row.byText
    combo.onOptionChange = function(self)
      if self.byText then
        setOption(row.id, self:getCurrentOption().text)
      else
        setOption(row.id, self.currentIndex)
      end
    end
    optionWidgets[row.id] = combo
    optionRows[row.id] = widget
  elseif row.type == 'inline' then
    widget = g_ui.createWidget('OptInline', section)
    widget.title:setText(L(row.text))
    for index, id in ipairs(row.ids) do
      local check = g_ui.createWidget('OptCheck', widget.items)
      check:setId(id)
      check:setWidth(80)
      check:setText(L('Barra ') .. index)
      check.onCheckChange = function(self, checked) setOption(id, checked) end
      optionWidgets[id] = check
      optionRows[id] = check
    end
  elseif row.type == 'button' then
    widget = g_ui.createWidget('OptButtonRow', section)
    widget.button:setText(L(row.text))
    widget.button.onClick = row.onClick
  elseif row.type == 'hint' then
    widget = g_ui.createWidget('OptHint', section)
    widget:setText(L(row.text))
    if row.id then widget:setId(row.id) end
  end
  if row.tooltip then
    widget:setTooltip(L(row.tooltip))
  end
  widget:setVisible(visibleOnThisDevice(row))
  return widget
end

local function createSection(page, section)
  local widget = g_ui.createWidget('OptSection', page)
  if section.id then widget:setId(section.id) end
  local title = g_ui.createWidget('OptSectionTitle', widget)
  title:setText(L(section.title))
  for _, row in ipairs(section.rows) do
    createRow(widget, row)
  end
  widget:setVisible(visibleOnThisDevice(section))
  return widget
end

local function selectPage(id)
  for pageId, entry in pairs(pages) do
    local active = pageId == id
    entry.panel:setVisible(active)
    entry.scrollbar:setVisible(active)
    entry.nav.marker:setVisible(active)
  end
  local entry = pages[id]
  if entry then
    ui.pageTitle:setText(entry.title)
    ui.pageDescription:setText(entry.description or '')
  end
end

-- cria a entrada do menu e a area rolavel de uma pagina
local function addPage(id, title, description)
  local nav = g_ui.createWidget('OptNavButton', ui.nav)
  nav:setId('nav_' .. id)
  nav:setText(title)
  nav.pageId = id
  navGroup:addWidget(nav)

  local panel = g_ui.createWidget('OptPage', ui.pages)
  panel:setId('page_' .. id)
  panel:fill('parent')
  local scrollbar = g_ui.createWidget('OptPageScroll', ui.pages)
  panel:setVerticalScrollBar(scrollbar)

  pages[id] = {nav = nav, panel = panel, scrollbar = scrollbar, title = title, description = description}
  table.insert(pageOrder, id)
  return panel
end

local function buildPages()
  navGroup = UIRadioGroup.create()
  navGroup.onSelectionChange = function(group, selected)
    if selected then selectPage(selected.pageId) end
  end

  for _, page in ipairs(PAGES) do
    local panel = addPage(page.id, L(page.title), L(page.description))
    for _, section in ipairs(page.sections) do
      createSection(panel, section)
    end
  end

  -- opcoes de depuracao (g_extras); so aparecem fora do celular e se o servidor permitir
  local extrasSection = pages.advanced.panel:getChildById('extras')
  for _, v in ipairs(g_extras.getAll()) do
    local check = g_ui.createWidget('OptCheck', extrasSection)
    check:setId(v)
    check:setText(g_extras.getDescription(v))
    check.onCheckChange = function(self, checked) setOption(v, checked) end
  end
  extrasSection:setVisible(#g_extras.getAll() > 0 and not g_game.getFeature(GameNoDebug) and not g_app.isMobile())

  local gpuInfo = pages.graphics.panel:recursiveGetChildById('gpuInfo')
  gpuInfo:setText(g_graphics.getRenderer() .. '\n' .. L('Versão: ') .. g_graphics.getVersion())

  navGroup:selectWidget(pages[pageOrder[1]].nav)
end

-- ------------------------------------------------------------------ ciclo de vida

function init()
  -- quem tinha o Modo HD ligado (opção antiga, antes da Qualidade do mapa) começa em HD
  -- quem tinha o Modo HD antigo ou o "HD xBR" (5, quando eram 5 opções) fica no HD de agora
  if not g_settings.exists('mapQuality') and g_settings.exists('hdMode') and g_settings.getBoolean('hdMode') then
    g_settings.set('mapQuality', 4)
  elseif g_settings.getNumber('mapQuality') > 4 then
    g_settings.set('mapQuality', 4)
  end
  for k, v in pairs(defaultOptions) do
    g_settings.setDefault(k, v)
    options[k] = v
  end
  for _, v in ipairs(g_extras.getAll()) do
    extraOptions[v] = g_extras.get(v)
    g_settings.setDefault("extras_" .. v, extraOptions[v])
  end

  optionsWindow = g_ui.displayUI('options')
  optionsWindow:hide()
  for _, id in ipairs({'nav', 'pageTitle', 'pageDescription', 'pages', 'footerHint', 'closeButton'}) do
    ui[id] = optionsWindow:getChildById(id)
  end
  optionsWindow:setText(L('Opções'))
  ui.closeButton:setText(L('Fechar'))
  ui.footerHint:setText(L('As mudanças valem na hora.'))

  buildPages()

  g_keyboard.bindKeyDown('Ctrl+Shift+F', function() toggleOption('fullscreen') end)
  g_keyboard.bindKeyDown('Ctrl+N', toggleDisplays)

  optionsButton = modules.client_topmenu.addLeftButton('optionsButton', L('Opções'), '/images/topbuttons/options', toggle)
  audioButton = modules.client_topmenu.addLeftButton('audioButton', L('Áudio'), '/images/topbuttons/audio', function() toggleOption('enableAudio') end)
  if g_app.isMobile() then
    audioButton:hide()
  end

  addEvent(function() setup() end)

  connect(g_game, { onGameStart = online, onGameEnd = offline })
end

function terminate()
  disconnect(g_game, { onGameStart = online, onGameEnd = offline })

  g_keyboard.unbindKeyDown('Ctrl+Shift+F')
  g_keyboard.unbindKeyDown('Ctrl+N')
  if navGroup then navGroup:destroy() end
  optionsWindow:destroy()
  optionsButton:destroy()
  audioButton:destroy()
end

function setup()
  for k, v in pairs(defaultOptions) do
    if type(v) == 'boolean' then
      setOption(k, g_settings.getBoolean(k), true)
    elseif type(v) == 'number' then
      setOption(k, g_settings.getNumber(k), true)
    elseif type(v) == 'string' then
      setOption(k, g_settings.getString(k), true)
    end
  end

  for _, v in ipairs(g_extras.getAll()) do
    g_extras.set(v, g_settings.getBoolean("extras_" .. v))
    local widget = optionsWindow:recursiveGetChildById(v)
    if widget then
      widget:setChecked(g_extras.get(v))
    end
  end

  if g_game.isOnline() then
    online()
  end
end

function toggle()
  if optionsWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  optionsWindow:show()
  optionsWindow:raise()
  optionsWindow:focus()
end

function hide()
  optionsWindow:hide()
end

function toggleDisplays()
  if options['displayNames'] and options['displayHealth'] and options['displayMana'] then
    setOption('displayNames', false)
  elseif options['displayHealth'] then
    setOption('displayHealth', false)
    setOption('displayMana', false)
  else
    if not options['displayNames'] and not options['displayHealth'] then
      setOption('displayNames', true)
    else
      setOption('displayHealth', true)
      setOption('displayMana', true)
    end
  end
end

function toggleOption(key)
  setOption(key, not getOption(key))
end

-- ------------------------------------------------------------------ opcoes

local function setRowEnabled(key, enabled)
  local row = optionRows[key]
  if not row then return end
  row:setEnabled(enabled)
  for _, child in ipairs(row:getChildren()) do
    child:setEnabled(enabled)
  end
end

-- mostra o valor no widget da opcao sem disparar o setOption de novo
local function updateWidget(key, value)
  local widget = optionWidgets[key]
  if not widget then return end
  local class = widget:getStyle().__class
  if class == 'UICheckBox' then
    widget:setChecked(value)
  elseif widget.isSlider then
    widget:setSliderValue(value)
  elseif class == 'UIComboBox' then
    if type(value) == 'string' then
      widget:setCurrentOption(value, true)
    else
      if value == nil or value < 1 then value = 1 end
      if widget.currentIndex ~= value then
        widget:setCurrentIndex(value, true)
      end
    end
  end
end

function setOption(key, value, force)
  if extraOptions[key] ~= nil then
    g_extras.set(key, value)
    g_settings.set("extras_" .. key, value)
    if key == "debugProxy" and modules.game_proxy then
      if value then
        modules.game_proxy.show()
      else
        modules.game_proxy.hide()
      end
    end
    return
  end

  if modules.game_interface == nil then
    return
  end

  if not force and options[key] == value then return end
  local gameMapPanel = modules.game_interface.getMapPanel()

  if key == 'vsync' then
    g_window.setVerticalSync(value)
  elseif key == 'showFps' then
    modules.client_topmenu.setFpsVisible(value)
    if modules.game_stats and modules.game_stats.ui.fps then
      modules.game_stats.ui.fps:setVisible(value)
    end
  elseif key == 'showPing' then
    modules.client_topmenu.setPingVisible(value)
    if modules.game_stats and modules.game_stats.ui.ping then
      modules.game_stats.ui.ping:setVisible(value)
    end
  elseif key == 'fullscreen' then
    g_window.setFullscreen(value)
  elseif key == 'enableAudio' then
    if g_sounds ~= nil then
      g_sounds.setAudioEnabled(value)
    end
    if value then
      audioButton:setIcon('/images/topbuttons/audio')
    else
      audioButton:setIcon('/images/topbuttons/audio_mute')
    end
  elseif key == 'enableMusicSound' then
    if g_sounds ~= nil then
      g_sounds.getChannel(SoundChannels.Music):setEnabled(value)
    end
  elseif key == 'musicSoundVolume' then
    if g_sounds ~= nil then
      g_sounds.getChannel(SoundChannels.Music):setGain(value / 100)
    end
  elseif key == 'botSoundVolume' then
    if g_sounds ~= nil then
      g_sounds.getChannel(SoundChannels.Bot):setGain(value / 100)
    end
  elseif key == 'showHealthManaCircle' then
    modules.game_healthinfo.healthCircle:setVisible(value)
    modules.game_healthinfo.healthCircleFront:setVisible(value)
    modules.game_healthinfo.manaCircle:setVisible(value)
    modules.game_healthinfo.manaCircleFront:setVisible(value)
  elseif key == 'backgroundFrameRate' then
    local v = value
    if value <= 0 or value >= 201 then v = 0 end
    g_app.setMaxFps(v)
  elseif key == 'enableLights' then
    gameMapPanel:setDrawLights(value and options['ambientLight'] < 100)
    setRowEnabled('ambientLight', value)
  elseif key == 'enableShadows' then
    gameMapPanel:setDrawShadows(value)
  elseif key == 'floorFading' then
    gameMapPanel:setFloorFading(value)
  elseif key == 'crosshair' then
    if value == 1 then
      gameMapPanel:setCrosshair("")
    elseif value == 2 then
      gameMapPanel:setCrosshair("/images/crosshair/default.png")
    elseif value == 3 then
      gameMapPanel:setCrosshair("/images/crosshair/full.png")
    end
  elseif key == 'ambientLight' then
    gameMapPanel:setMinimumAmbientLight(value / 100)
    gameMapPanel:setDrawLights(options['enableLights'] and value < 100)
  elseif key == 'optimizationLevel' then
    g_adaptiveRenderer.setLevel(value - 2)
  elseif key == 'displayNames' then
    gameMapPanel:setDrawNames(value)
  elseif key == 'displayHealth' then
    gameMapPanel:setDrawHealthBars(value)
  elseif key == 'displayMana' then
    gameMapPanel:setDrawManaBar(value)
  elseif key == 'displayHealthOnTop' then
    gameMapPanel:setDrawHealthBarsOnTop(value)
  elseif key == 'hidePlayerBars' then
    gameMapPanel:setDrawPlayerBars(value)
  elseif key == 'displayText' then
    gameMapPanel:setDrawTexts(value)
  elseif key == 'dontStretchShrink' then
    addEvent(function()
      modules.game_interface.updateStretchShrink()
    end)
  elseif key == 'dash' then
    if value then
      g_game.setMaxPreWalkingSteps(2)
    else
      g_game.setMaxPreWalkingSteps(1)
    end
  elseif key == 'wsadWalking' then
    if modules.game_chat and modules.game_chat.consoleToggleChat:isChecked() ~= value then
      modules.game_chat.consoleToggleChat:setChecked(value)
    end
  elseif key == "mapQuality" then
    applyMapQuality(value)
  end

  -- o valor e guardado antes de atualizar o widget: o setChecked/setValue chama o setOption de
  -- novo, que entao sai cedo em vez de repetir tudo
  g_settings.set(key, value)
  options[key] = value
  updateWidget(key, value)

  if key == "profile" then
    modules.client_profiles.onProfileChange()
  end

  if key == 'classicView' or key == 'rightPanels' or key == 'leftPanels' or key == 'cacheMap' then
    modules.game_interface.refreshViewMode()
  elseif key == 'actionbarSlots' then
    -- arrastando o controle muda o valor várias vezes: remonta as barras só quando ele para
    removeEvent(actionbarSlotsEvent)
    actionbarSlotsEvent = scheduleEvent(function()
      actionbarSlotsEvent = nil
      modules.game_actionbar.show()
    end, 300)
  elseif key:find("actionbar") then
    modules.game_actionbar.show()
  elseif key:find('^toast') then
    for _, id in ipairs({'toastMax', 'toastDuration', 'toastPosition', 'toastInConsole'}) do
      setRowEnabled(id, options['toastEnabled'])
    end
    if modules.game_toast and modules.game_toast.onOptionChange then
      modules.game_toast.onOptionChange(key)
    end
  end
end

function getOption(key)
  return options[key]
end

-- outros modulos podem acrescentar paginas e botoes ao menu lateral (o icone e ignorado)
function addTab(name, panel, icon)
  local page = addPage('custom_' .. name, name, '')
  panel:setParent(page)
  pages['custom_' .. name].panel:setVisible(false)
  pages['custom_' .. name].scrollbar:setVisible(false)
end

function addButton(name, func, icon)
  local nav = g_ui.createWidget('OptNavButton', ui.nav)
  nav:setText(name)
  nav.onClick = function() func() end
end

-- ------------------------------------------------------------------ luz (o servidor pode forcar)

-- Gráficos > Qualidade do mapa (1 = Pixelado, 2 = Suavizado, 3 = Retro nítido, 4 = HD com xBR; o C++ conta de 0,
-- DrawQueue::MapQuality)
function applyMapQuality(value)
  local quality = (tonumber(value) or 4) - 1
  if g_app.setMapQuality then
    g_app.setMapQuality(quality)
  else
    -- executável antigo: só tinha a suavização
    g_app.setSmooth(quality ~= 0)
  end
end

function online()
  setLightOptionsVisibility(not g_game.getFeature(GameForceLight))
  applyMapQuality(g_settings.getNumber("mapQuality"))
end

function offline()
  setLightOptionsVisibility(true)
end

function setLightOptionsVisibility(value)
  setRowEnabled('enableLights', value)
  setRowEnabled('ambientLight', value and options['enableLights'])
  setRowEnabled('floorFading', value)
  local hint = pages.map and pages.map.panel:recursiveGetChildById('floorFadingHint')
  if hint then hint:setEnabled(value) end
end
