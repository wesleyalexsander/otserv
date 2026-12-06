-- Modais reutilizáveis no visual moderno do client (mesmo painel, fontes e botões dos módulos novos).
-- Uso em qualquer módulo:
--   modules.client_dialogs.confirm({
--     title = 'Remover da party', text = 'Remover Fulano da party?',
--     confirmText = 'Remover', cancelText = 'Cancelar', -- opcionais (padrão: Confirmar / Cancelar)
--     danger = true, -- vermelho com ícone de aviso, para ações que tiram/apagam algo
--     icon = '/images/...', -- opcional: troca o ícone do círculo (branco, tingido pela cor do modal)
--     highlight = 'Fulano', -- opcional: trecho do texto (ou lista de trechos) destacado na cor do modal
--     onConfirm = function() ... end, onCancel = function() ... end, -- opcionais
--   })
--   modules.client_dialogs.alert({ title = 'Aviso', text = '...', buttonText = 'Entendi', danger = true,
--     highlight = 'trecho', onClose = function() ... end }) -- aviso com um botão só
-- Só um modal fica aberto por vez: abrir outro fecha o anterior (como Cancelar). Enter confirma, Esc cancela.
-- O fundo escurecido cobre a tela toda e segura os cliques até o modal fechar.

local IMAGES = '/images/ui/dialog/'
local COLOR = '#4aa3ff'
local DANGER_COLOR = '#f07064'

local TEXT_COLOR = '#aab1c2'

local current = nil

-- texto com os trechos de highlight na cor do modal (highlightText fica no corelib, junto do tooltip)
local function setText(label, text, highlight, color)
  if not highlight or highlight == '' then
    label:setText(text)
    return
  end
  label:setColoredText(highlightText(text, highlight, color, TEXT_COLOR))
end

local function close(confirmed)
  local dialog = current
  if not dialog then
    return
  end
  current = nil
  dialog.widget:destroy()
  local callback = confirmed and dialog.onConfirm or dialog.onCancel
  if callback then
    callback()
  end
end

-- a altura acompanha o texto: espera o layout calcular a quebra de linha e soma o resto do modal
local function fitHeight(window)
  if window:isDestroyed() then
    return
  end
  local text = window.text
  local height = 26 + 64 + 14 + window.title:getHeight() + 8 + text:getHeight() + 26 + 30 + 24
  window:setHeight(math.max(220, height))
end

local function open(opts, alertMode)
  close(false)
  opts = opts or {}
  local color = opts.danger and DANGER_COLOR or COLOR
  local widget = g_ui.createWidget('DialogConfirm', rootWidget)
  local window = widget.window
  window.accent:setBackgroundColor(color)
  window.badge:setImageColor(color .. '26')
  window.badge.icon:setImageSource(opts.icon or (IMAGES .. ((opts.danger or alertMode) and 'icon_warning' or 'icon_question')))
  window.badge.icon:setImageColor(color)
  window.title:setText(opts.title or '')
  setText(window.text, opts.text or '', opts.highlight, color)

  local confirmButton = window.confirmButton
  confirmButton:setText(opts.confirmText or tr('Confirmar'))
  -- no aviso o botão só fecha: fica azul mesmo com danger (o vermelho fica no ícone)
  if opts.danger and not alertMode then
    -- só as cores do DialogDangerButton (trocar o estilo inteiro perderia as âncoras do botão)
    confirmButton:mergeStyle({['image-color'] = '#f07064', ['$hover !disabled'] = {['image-color'] = '#ff8577'},
      ['$pressed'] = {['image-color'] = '#d45c52'}})
  end
  window.cancelButton:setText(opts.cancelText or tr('Cancelar'))
  if alertMode then
    -- aviso: um botão só, centralizado; fechar de qualquer jeito chama o onClose
    window.cancelButton:hide()
    confirmButton:breakAnchors()
    confirmButton:addAnchor(AnchorBottom, 'parent', AnchorBottom)
    confirmButton:addAnchor(AnchorHorizontalCenter, 'parent', AnchorHorizontalCenter)
    confirmButton:setMarginLeft(0)
    confirmButton:setText(opts.buttonText or tr('Entendi'))
    opts.onConfirm = opts.onClose
    opts.onCancel = opts.onClose
  end

  current = {widget = widget, onConfirm = opts.onConfirm, onCancel = opts.onCancel}
  confirmButton.onClick = function() close(true) end
  window.cancelButton.onClick = function() close(false) end
  -- o fundo é um UIWidget comum (sem o onEnter/onEscape do UIWindow): as teclas vêm pelo onKeyDown
  widget.onKeyDown = function(_, keyCode)
    if keyCode == KeyEnter then
      close(true)
      return true
    elseif keyCode == KeyEscape then
      close(false)
      return true
    end
    return false
  end
  -- clicar fora da janela cancela
  widget.onMouseRelease = function(self, mousePos, button)
    if not window:containsPoint(mousePos) then
      close(false)
    end
    return true
  end
  widget:raise()
  widget:focus()
  addEvent(function() fitHeight(window) end)
  return widget
end

function confirm(opts)
  return open(opts, false)
end

function alert(opts)
  return open(opts, true)
end

-- fecha o modal aberto sem chamar nenhum callback (ex.: o módulo que abriu está saindo do jogo)
function dismiss()
  if current then
    current.onConfirm = nil
    current.onCancel = nil
    close(false)
  end
end

function isOpen()
  return current ~= nil
end

function init()
  g_ui.importStyle('dialogs')
end

function terminate()
  dismiss()
end
