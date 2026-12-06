-- @docclass
g_tooltip = {}

-- Monta o formato do setColoredText (texto, cor, texto, cor...) destacando os trechos de words (string ou lista)
-- na cor color; o resto fica em baseColor. Usado pelo tooltip e pelos modais do client_dialogs.
function highlightText(text, words, color, baseColor)
  words = type(words) == 'table' and words or {words}
  local parts, pos = {}, 1
  while pos <= #text do
    local first, last
    for _, word in ipairs(words) do
      if word ~= '' then
        local a, b = text:find(word, pos, true)
        if a and (not first or a < first) then
          first, last = a, b
        end
      end
    end
    if not first then
      break
    end
    if first > pos then
      parts[#parts + 1] = text:sub(pos, first - 1)
      parts[#parts + 1] = baseColor
    end
    parts[#parts + 1] = text:sub(first, last)
    parts[#parts + 1] = color
    pos = last + 1
  end
  if pos <= #text then
    parts[#parts + 1] = text:sub(pos)
    parts[#parts + 1] = baseColor
  end
  return parts
end

-- private variables
local toolTipLabel
local currentHoveredWidget
local styled = false -- usando o estilo Tooltip (balão do tema moderno, data/styles/20-tooltip.otui)
local PADDING_X, PADDING_Y = 20, 14 -- respiro total do balão em volta do texto (text-offset 10 7 no estilo)
local HIGHLIGHT_COLOR = '#ffcb05' -- cor padrão dos trechos destacados

-- O estilo só existe depois que o client_styles carrega; o balão é criado (ou recriado) na primeira vez que aparece
local function ensureLabel()
  local hasStyle = g_ui.getStyle('Tooltip') ~= nil
  if toolTipLabel and (styled or not hasStyle) then
    return
  end
  if toolTipLabel then
    toolTipLabel:destroy()
  end
  if hasStyle then
    toolTipLabel = g_ui.createWidget('Tooltip', rootWidget)
    styled = true
  else
    toolTipLabel = g_ui.createWidget('UILabel', rootWidget)
    toolTipLabel:setBackgroundColor('#111111cc')
    toolTipLabel:setTextAlign(AlignCenter)
  end
  toolTipLabel:setId('toolTip')
  toolTipLabel:hide()
end

-- private functions
local function moveToolTip(first)
  if not first and (not toolTipLabel:isVisible() or toolTipLabel:getOpacity() < 0.1) then return end

  local pos = g_window.getMousePosition()
  local windowSize = g_window.getSize()
  local labelSize = toolTipLabel:getSize()

  pos.x = pos.x + 1
  pos.y = pos.y + 1

  if windowSize.width - (pos.x + labelSize.width) < 10 then
    pos.x = pos.x - labelSize.width - 3
  else
    pos.x = pos.x + 10
  end

  if windowSize.height - (pos.y + labelSize.height) < 10 then
    pos.y = pos.y - labelSize.height - 3
  else
    pos.y = pos.y + 10
  end

  toolTipLabel:setPosition(pos)
end

local function onWidgetHoverChange(widget, hovered)
  if hovered then
    if widget.tooltip and not g_mouse.isPressed() then
      g_tooltip.display(widget.tooltip, widget.tooltipOptions)
      currentHoveredWidget = widget
    end
  else
    if widget == currentHoveredWidget then
      g_tooltip.hide()
      currentHoveredWidget = nil
    end
  end
end

local function onWidgetStyleApply(widget, styleName, styleNode)
  if styleNode.tooltip then
    widget.tooltip = styleNode.tooltip
  end
end

-- public functions
function g_tooltip.init()
  connect(UIWidget, {  onStyleApply = onWidgetStyleApply,
                       onHoverChange = onWidgetHoverChange})

  addEvent(ensureLabel)
end

function g_tooltip.terminate()
  disconnect(UIWidget, { onStyleApply = onWidgetStyleApply,
                         onHoverChange = onWidgetHoverChange })

  currentHoveredWidget = nil
  if toolTipLabel then
    toolTipLabel:destroy()
    toolTipLabel = nil
  end

  g_tooltip = nil
end

-- text: string, ou já no formato do setColoredText ({texto, cor, texto, cor...})
-- options (opcional): { highlight = 'trecho' ou {'a', 'b'}, color = '#rrggbb' } destaca trechos de um texto simples
function g_tooltip.display(text, options)
  if text == nil then return end
  local colored = nil
  if type(text) == 'table' then
    colored = text
  elseif text:len() == 0 then
    return
  elseif options and options.highlight then
    local base = styled and '#d5d9e3' or '#ffffff'
    colored = highlightText(text, options.highlight, options.color or HIGHLIGHT_COLOR, base)
  end
  ensureLabel()
  if not toolTipLabel then return end

  if colored then
    toolTipLabel:setColoredText(colored)
  else
    toolTipLabel:setText(text)
  end
  if styled then
    local size = toolTipLabel:getTextSize()
    toolTipLabel:resize(size.width + PADDING_X, size.height + PADDING_Y)
  else
    toolTipLabel:resizeToText()
    toolTipLabel:resize(toolTipLabel:getWidth() + 4, toolTipLabel:getHeight() + 4)
  end
  toolTipLabel:show()
  toolTipLabel:raise()
  toolTipLabel:enable()
  g_effects.fadeIn(toolTipLabel, 100)
  moveToolTip(true)
  
  connect(rootWidget, {
    onMouseMove = moveToolTip,
  })  
end

function g_tooltip.hide()
  if not toolTipLabel then return end
  g_effects.fadeOut(toolTipLabel, 100)
  
  disconnect(rootWidget, {
    onMouseMove = moveToolTip,
  })  
end


-- @docclass UIWidget @{

-- UIWidget extensions
-- text: string ou lista no formato do setColoredText; options: { highlight = 'trecho' ou lista, color = '#rrggbb' }
function UIWidget:setTooltip(text, options)
  self.tooltip = text
  self.tooltipOptions = options
end

function UIWidget:removeTooltip()
  self.tooltip = nil
  self.tooltipOptions = nil
end

function UIWidget:getTooltip()
  return self.tooltip
end

-- @}

g_tooltip.init()
connect(g_app, { onTerminate = g_tooltip.terminate })
