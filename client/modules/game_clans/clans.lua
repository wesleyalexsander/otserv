-- Tipos: só interface. Cada um dos 18 tipos é um "clã" com trilha de níveis; as regras (níveis, custos, bônus, tasks)
-- são do servidor (server/data/scripts/lib/pokemon_clans.lua e pokemon_clan_tasks.lua). No padrão do Battle Pass:
-- lista dos tipos à esquerda (com rolagem: o servidor pode ter tipos próprios além dos 18); à direita, o banner do tipo
-- escolhido com o nível em hexágono e a barra, e as abas Progresso (trilha de níveis, bônus e passivas) e Tasks.
-- Imagens em data/images/game/clans (generate_clans.py): badge_<icon>, emblem_<icon>_22 e banner_<id> (738x150).
-- Tipo sem imagem própria usa o medalhão e o banner genéricos pintados na cor dele, com a inicial.
local OPCODE = 231
local IMAGES = '/images/game/clans/'
local WAIT_TIMEOUT = 5000
local GREEN = '#5fd38a'
local RED = '#ff6b6b'
local MUTED = '#8a91a3'
local WHITE = '#f1f3f8'
local DIFFICULTY_COLOR = {easy = '#5fd38a', medium = '#ffcb05', hard = '#ff6b6b'}

clansWindow = nil
local topButton = nil
local info = nil
local current = 1 -- tipo escolhido no seletor
local page = 'progress'
local waiting = false
local waitEvent = nil
local timerEvent = nil
local levelTarget = nil -- nível escolhido na trilha (modal de confirmação aberto)
local endsAt = 0

-- ---------- utilidades ----------

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  local payload = data or {}
  payload.action = action
  protocolGame:sendExtendedJSONOpcode(OPCODE, payload)
  return true
end

local function formatNumber(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

-- 1.5 -> "1,5"; 2.0 -> "2"
local function percent(value)
  local text = string.format('%.1f', value):gsub('%.0$', ''):gsub('%.', ',')
  return text
end

local function setWaiting(value)
  waiting = value
  removeEvent(waitEvent)
  if value then
    waitEvent = scheduleEvent(function()
      waiting = false
      modules.game_clans.refresh()
    end, WAIT_TIMEOUT)
  end
end

-- maiúsculas com acento: o upper() do Lua só conhece A-Z ("Execução" virava "EXECUçãO")
local ACCENT_UPPER = {['á'] = 'Á', ['à'] = 'À', ['â'] = 'Â', ['ã'] = 'Ã', ['é'] = 'É', ['ê'] = 'Ê', ['í'] = 'Í',
  ['ó'] = 'Ó', ['ô'] = 'Ô', ['õ'] = 'Õ', ['ú'] = 'Ú', ['ç'] = 'Ç'}

local function upper(text)
  text = text:upper()
  for lower, up in pairs(ACCENT_UPPER) do
    text = text:gsub(lower, up)
  end
  return text
end

local function setMessage(text, color)
  local w = clansWindow
  -- sem mensagem, o rodapé da aba Progresso lembra como subir
  local hint = not text or text == ''
  w.progressPage.actions.message:setText(hint and 'Clique num nível da trilha para subir até ele.' or text)
  w.progressPage.actions.message:setColor(hint and MUTED or (color or GREEN))
  w.tasksPage.taskMessage:setText(text or '')
  w.tasksPage.taskMessage:setColor(color or GREEN)
end

local function fillBar(bar, ratio, color)
  if color then
    bar.fill:setImageColor(color)
  end
  -- a barra só tem largura depois do layout
  addEvent(function()
    if clansWindow and not bar:isDestroyed() then
      bar.fill:setWidth(math.floor(bar:getWidth() * math.max(0, math.min(1, ratio)) + 0.5))
    end
  end)
end

local function pointsOf(clan)
  return info.points and info.points[clan] or 0
end

local function levelOf(clan)
  return info.levels[clan] or 0
end

local function nextCost(clan)
  local level = levelOf(clan)
  local def = info.clans[clan]
  return level < info.maxLevel and def.track[level + 1].cost or nil
end

-- ---------- imagens (com o genérico para tipo sem desenho) ----------

-- primeira letra inteira: um caractere UTF-8 pode ter mais de um byte (o "Á" de "Água")
local function firstLetter(text)
  return text:match('^[\1-\127\194-\244][\128-\191]*') or ''
end

local function hasImage(name)
  return g_resources.fileExists(IMAGES .. name .. '.png')
end

-- medalhão do tipo num widget (badge = 32px, emblem = 22px); o genérico leva a cor do tipo e a inicial no filho letter
local function setTypeIcon(widget, def, kind)
  local name = kind == 'badge' and ('badge_' .. (def.icon or '')) or ('emblem_' .. (def.icon or '') .. '_22')
  local own = def.icon and hasImage(name)
  widget:setImageSource(IMAGES .. (own and name or (kind == 'badge' and 'badge_generic' or 'emblem_generic_22')))
  widget:setImageColor(own and '#ffffff' or def.color)
  if widget.letter then
    widget.letter:setText(own and '' or firstLetter(def.name))
  end
end

-- ---------- topo: banner e nível ----------

local function refreshHeader()
  local w = clansWindow
  local def = info.clans[current]
  local level = levelOf(current)
  local own = hasImage('banner_' .. def.id)
  w.banner:setImageSource(IMAGES .. (own and ('banner_' .. def.id) or 'banner_generic'))
  w.banner:setImageColor(own and '#ffffff' or def.color)
  w.tag:setText('TIPO  ·  ' .. upper(def.role))
  w.clanName:setText(def.name)
  w.theme:setText(def.theme)
  w.levelBadge.fill:setImageColor(level > 0 and def.color or '#2a3040')
  w.levelBadge.fill:setText(tostring(level))
  w.levelText:setText(string.format('Nível %d / %d', level, info.maxLevel))
  local cost = nextCost(current)
  w.levelHint:setText(cost and string.format('próximo: %d pontos', cost) or 'nível máximo')
  fillBar(w.levelBar, level / info.maxLevel, def.color)

  local chip = w.pointsChip
  local points = pointsOf(current)
  chip.count:setText(tostring(points))
  chip.unit:setText(points == 1 and 'ponto livre' or 'pontos livres')
  chip:setWidth(12 + chip.count:getTextSize().width + 5 + chip.unit:getTextSize().width + 12)
end

-- lista dos tipos: medalhão, nome, nível e uma barrinha do nível; o escolhido fica marcado na cor dele
local function refreshList()
  local list = clansWindow.sidebar.list
  local rows = list:getChildren()
  for clan, def in ipairs(info.clans) do
    local row = rows[clan]
    if not row then
      row = g_ui.createWidget('ClTypeRow', list)
      row.onClick = function()
        current = clan
        setMessage('')
        refresh()
      end
    end
    local level = levelOf(clan)
    local open = clan == current
    setTypeIcon(row.icon, def, 'badge')
    row.icon:setOpacity((open or level > 0) and 1 or 0.7)
    row:setOn(open)
    -- fundo do escolhido num filho próprio: a cor posta direto na linha some quando o hover termina (o estilo volta a cor dele)
    row.selection:setVisible(open)
    row.selection:setImageColor(def.color .. '33')
    row.accent:setVisible(open)
    row.accent:setBackgroundColor(def.color)
    row.name:setText(def.name)
    row.name:setColor(open and '#ffffff' or (level > 0 and '#e6e9ef' or '#aab0bf'))
    local cost = level < info.maxLevel and def.track[level + 1].cost or nil
    local canLevel = cost and pointsOf(clan) >= cost
    row.level:setText(level >= info.maxLevel and 'Máx' or (level .. '/' .. info.maxLevel))
    row.level:setColor(canLevel and GREEN or (level > 0 and '#c9cedb' or '#6b7285'))
    row.track.fill:setBackgroundColor(def.color)
    row:setTooltip(string.format('%s  ·  %s\n%d pontos de %s%s', def.name, def.role, pointsOf(clan), def.name,
      canLevel and '  ·  dá para subir' or ''))
    local ratio = level / info.maxLevel
    addEvent(function()
      if clansWindow and not row:isDestroyed() then
        row.track.fill:setWidth(math.floor(row.track:getWidth() * ratio + 0.5))
      end
    end)
  end
end

-- ---------- aba Progresso ----------

-- trilha de níveis do clã em hexágonos (como a do Battle Pass): os níveis já comprados na cor do clã, o próximo
-- destacado e os outros apagados; o tooltip de cada hexágono diz o que ele dá
local function refreshTrack()
  local track = clansWindow.progressPage.track
  local def = info.clans[current]
  local level = levelOf(current)
  local nodes = track.nodes:getChildren()
  for i, step in ipairs(def.track) do
    local node = nodes[i]
    if not node then
      node = g_ui.createWidget('ClHexNode', track.nodes)
    end
    local reached = i <= level
    local isNext = i == level + 1
    node.onClick = function()
      modules.game_clans.openLevelModal(i)
    end
    node.hex.fill:setText(tostring(i))
    node.hex.fill:setImageColor(reached and def.color or (isNext and '#3a4358' or '#1b202c'))
    node.hex.fill:setColor(reached and '#ffffff' or (isNext and WHITE or '#5f6779'))
    if step.kind == 'passive' then
      node.label:setText('Passiva')
      node.label:setColor(reached and def.color or (isNext and WHITE or '#6b7285'))
      node:setTooltip(string.format('Nível %d  ·  %d pontos\nPassiva: %s\n%s%s', i, step.cost, step.name, step.text,
        reached and '' or '\nClique para subir até aqui.'))
    else
      node.label:setText(def.lines[step.line].short)
      node.label:setColor(reached and '#c9cedb' or (isNext and WHITE or '#6b7285'))
      node:setTooltip(string.format('Nível %d  ·  %d pontos\n%s%s', i, step.cost, step.text,
        reached and '' or '\nClique para subir até aqui.'))
    end
  end
  -- posições: um hexágono a cada largura/níveis; a linha liga o primeiro ao último e enche até o nível atual
  addEvent(function()
    if not clansWindow or not info then
      return
    end
    local width = track:getWidth()
    local count = #def.track
    local spacing = width / count
    for i, node in ipairs(track.nodes:getChildren()) do
      node:setMarginLeft(math.floor(spacing * (i - 0.5) - node:getWidth() / 2 + 0.5))
    end
    local first = math.floor(spacing * 0.5 + 0.5)
    local last = math.floor(spacing * (count - 0.5) + 0.5)
    track.line:setMarginLeft(first)
    track.line:setWidth(last - first)
    track.lineFill:setBackgroundColor(def.color)
    local done = level > 0 and math.floor(spacing * (math.min(level, count) - 0.5) + 0.5) - first or 0
    track.lineFill:setWidth(math.max(0, done))
    track.lineFill:setVisible(done > 0)
  end)
end

local function refreshLines()
  local card = clansWindow.progressPage.linesCard
  local def = info.clans[current]
  local level = levelOf(current)
  card.title:setText('Bônus do tipo')
  card.hint:setText('')
  local rows = card.list:getChildren()
  for i, line in ipairs(def.lines) do
    local row = rows[i] or g_ui.createWidget('ClLineRow', card.list)
    -- como a barra de vida do jogador: valor atual / máximo em cima e a barra enchendo na cor do tipo
    local levels, steps = {}, 0
    for l, step in ipairs(def.track) do
      if step.kind == 'line' and step.line == i then
        levels[#levels + 1] = l
        if l <= level then
          steps = steps + 1
        end
      end
    end
    local max = #levels
    row.name:setText(line.name)
    -- o que a linha dá, com o valor do nível máximo (Garimpo, Coletor... não se explicam pelo nome)
    row.desc:setText(line.total or '')
    row.name:setColor(steps > 0 and WHITE or MUTED)
    -- unidade da linha: % (a maioria) ou gold (Garimpo do Ouro)
    local gold = line.unit == 'gold'
    row.value:setText('+' .. percent(line.step * steps) .. (gold and '' or '%'))
    row.value:setColor(steps > 0 and WHITE or '#6b7285')
    row.max:setText('/ ' .. percent(line.step * max) .. (gold and ' gold' or '%'))
    row.bar.fill:setImageColor(def.color)
    local ratio = max > 0 and steps / max or 0
    addEvent(function()
      if clansWindow and not row:isDestroyed() then
        row.bar.fill:setWidth(ratio > 0 and math.max(8, math.floor(row.bar:getWidth() * ratio + 0.5)) or 0)
      end
    end)
    local where = {}
    for _, l in ipairs(levels) do
      where[#where + 1] = tostring(l)
    end
    row:setTooltip(string.format('%s\nSobe nos níveis %s da trilha.\n%s', line.total, table.concat(where, ', '),
      line.kind == 'moveDamage' and 'Vale para os golpes desse tipo de qualquer Pokémon seu.'
      or 'Vale para os seus Pokémon desse tipo.'))
  end
end

local function refreshPassives()
  local card = clansWindow.progressPage.passivesCard
  local def = info.clans[current]
  local level = levelOf(current)
  card.title:setText('Passivas')
  card.hint:setText('Pokémon desse tipo')
  local rows = card.list:getChildren()
  for i, passive in ipairs(def.passives) do
    local row = rows[i] or g_ui.createWidget('ClPassiveRow', card.list)
    local reached = level >= passive.level
    row.pill:setText('Nv ' .. passive.level)
    row.pill:setWidth(row.pill:getTextSize().width + 14)
    -- liberada: fundo na cor do tipo meio transparente e texto branco (o preto em cima da cor cheia ficava ruim)
    row.pill:setImageColor(reached and def.color .. '59' or '#2e3547')
    row.pill:setColor(reached and '#ffffff' or '#aab0bf')
    row.name:setText(passive.name)
    row.name:setColor(reached and WHITE or MUTED)
    row.state:setText(reached and 'ativa' or string.format('faltam %d níveis', passive.level - level))
    row.state:setColor(reached and GREEN or '#6b7285')
    row.text:setText(passive.text)
    row.text:setColor(reached and '#c9cedb' or '#6b7285')
  end
  addEvent(function()
    if not clansWindow then
      return
    end
    for _, row in ipairs(card.list:getChildren()) do
      row:setHeight(row.name:getHeight() + 2 + row.text:getHeight())
    end
  end)
  clansWindow.progressPage.passivesCard:setTooltip(string.format('No nível %d o tipo libera o título "%s".',
    info.maxLevel, def.title))
end

-- ---------- aba Tasks ----------

-- "5h 12min", "12min 30s" ou "30s": sem os segundos quando ainda falta mais de uma hora
local function formatTime(seconds)
  seconds = math.max(0, seconds)
  local hours, minutes = math.floor(seconds / 3600), math.floor(seconds / 60) % 60
  if hours > 0 then
    return string.format('%dh %02dmin', hours, minutes)
  elseif minutes > 0 then
    return string.format('%dmin %02ds', minutes, seconds % 60)
  end
  return string.format('%ds', seconds)
end

local function refreshTimer()
  if not clansWindow or not info then
    return
  end
  local left = endsAt - os.time()
  -- no banner (as duas abas mostram): chip com relógio, como o tempo da temporada no Battle Pass
  local chip = clansWindow.taskTimer
  chip.text:setText('Tasks renovam em ' .. formatTime(left))
  chip:setTooltip('As tasks de todos os tipos são sorteadas de novo à meia-noite (horário do servidor).')
  chip:setWidth(10 + 14 + 6 + chip.text:getTextSize().width + 12)
  if left <= 0 and not waiting then
    -- dia novo: o servidor sorteia as tasks quando perguntam
    endsAt = os.time() + 60
    sendAction('open')
  end
end

local function taskAction(action, task)
  if waiting then
    return
  end
  setWaiting(true)
  refreshButtons()
  sendAction(action, {id = task.id})
end

local function tasksOf(clan)
  local out = {}
  for _, task in ipairs(info.tasks) do
    if task.clan == clan then
      out[#out + 1] = task
    end
  end
  return out
end

local function acceptedTasks()
  local out = {}
  for _, task in ipairs(info.tasks) do
    if task.accepted then
      out[#out + 1] = task
    end
  end
  return out
end

local function refreshTasks()
  local tasksPage = clansWindow.tasksPage
  local def = info.clans[current]
  local free = info.maxActive - info.active
  tasksPage.hint:setText(free > 0
    and string.format('As tasks de %s dão pontos só para %s. Escolha até %d por dia, de qualquer tipo.',
      def.name, def.name, info.maxActive)
    or 'Você já escolheu as tasks de hoje. Desista de uma para trocar.')

  local rows = tasksPage.list:getChildren()
  for i, task in ipairs(tasksOf(current)) do
    local row = rows[i] or g_ui.createWidget('ClTaskRow', tasksPage.list)
    row.pill:setText(task.difficultyName)
    row.pill:setWidth(row.pill:getTextSize().width + 18)
    row.pill:setImageColor(DIFFICULTY_COLOR[task.difficulty] or MUTED)
    row.points:setText(task.points == 1 and '+1 ponto' or string.format('+%d pontos', task.points))
    row.text:setText(task.text)
    fillBar(row.bar, task.progress / math.max(1, task.target), task.done and GREEN or def.color)
    row.progress:setText(formatNumber(task.progress) .. ' / ' .. formatNumber(task.target))
    row:setOpacity((task.accepted or free > 0) and 1 or 0.5)
    row.choose:setVisible(not task.accepted)
    row.abandon:setVisible(task.accepted and not task.done)
    row.done:setVisible(task.done)
    row.choose:setText('Escolher')
    row.abandon:setText('Desistir')
    row.done:setText('Completa')
    row.abandon:setTooltip('O progresso desta task é perdido e a vaga volta.')
    row.choose.onClick = function() taskAction('accept', task) end
    row.abandon.onClick = function() taskAction('abandon', task) end
  end
  -- texto que quebra em duas linhas aumenta a linha da task (senão a barra cobre a segunda linha)
  addEvent(function()
    if not clansWindow or not info then
      return
    end
    if not tasksPage.lineProbe then
      tasksPage.lineProbe = g_ui.createWidget('Label', tasksPage)
      tasksPage.lineProbe:setFont('gacha-body')
      tasksPage.lineProbe:setTextAutoResize(true)
      tasksPage.lineProbe:setText('A')
      tasksPage.lineProbe:setVisible(false)
    end
    local line = tasksPage.lineProbe:getHeight()
    local total = 0
    for _, row in ipairs(tasksPage.list:getChildren()) do
      row:setHeight(76 + math.max(0, row.text:getHeight() - line))
      total = total + row:getHeight()
    end
    tasksPage.list:setHeight(total + 8 * math.max(0, #tasksPage.list:getChildren() - 1))
  end)

  tasksPage.activeTitle:setText(string.format('Suas tasks de hoje  ·  %d / %d', info.active, info.maxActive))
  local chosen = acceptedTasks()
  local slots = tasksPage.active:getChildren()
  for i = 1, info.maxActive do
    local slot = slots[i] or g_ui.createWidget('ClActiveSlot', tasksPage.active)
    local task = chosen[i]
    for _, id in ipairs({'icon', 'name', 'points', 'bar', 'progress'}) do
      slot[id]:setVisible(task ~= nil)
    end
    slot.empty:setVisible(task == nil)
    slot.empty:setText('Vaga livre')
    if task then
      local clan = info.clans[task.clan]
      setTypeIcon(slot.icon, clan, 'emblem')
      slot.name:setText(clan.name)
      slot.name:setColor(clan.color)
      slot.points:setText(task.difficultyName .. '  +' .. task.points)
      fillBar(slot.bar, task.progress / math.max(1, task.target), task.done and GREEN or clan.color)
      slot.progress:setText(task.done and 'completa' or (formatNumber(task.progress) .. '/' .. formatNumber(task.target)))
      slot:setTooltip(task.text)
      slot.onClick = function()
        current = task.clan
        refresh()
      end
    else
      slot:setTooltip('Escolha uma task em qualquer tipo.')
      slot.onClick = nil
    end
  end

  local inWeek = info.streak > 0 and ((info.streak - 1) % info.streakDays + 1) or 0
  tasksPage.streakLabel:setText(info.streak == 1 and 'Sequência: 1 dia' or string.format('Sequência: %d dias', info.streak))
  fillBar(tasksPage.streakBar, inWeek / info.streakDays)
  tasksPage.streakText:setText(string.format('%d/%d  ·  +%d pontos no %dº dia', inWeek, info.streakDays, info.streakBonus,
    info.streakDays))
  tasksPage.streakLabel:setTooltip(string.format('Complete as %d tasks escolhidas por %d dias seguidos para ganhar +%d pontos.',
    info.maxActive, info.streakDays, info.streakBonus))
  endsAt = os.time() + info.endsIn
  refreshTimer()
end

-- ---------- modal de subir nível ----------

local function plural(count, one, many)
  return count == 1 and one or string.format(many, count)
end

-- pontos para ir do nível atual do tipo até target, e o maior nível que os pontos livres alcançam
local function costTo(clan, target)
  local def, total = info.clans[clan], 0
  for l = levelOf(clan) + 1, target do
    total = total + def.track[l].cost
  end
  return total
end

local function reachable(clan)
  local def, total, level = info.clans[clan], 0, levelOf(clan)
  for l = levelOf(clan) + 1, info.maxLevel do
    total = total + def.track[l].cost
    if total > pointsOf(clan) then
      break
    end
    level = l
  end
  return level
end

-- o que os níveis de from+1 até to liberam: os degraus somados por linha e as passivas
local function gainsText(def, from, to)
  local steps, passives, order = {}, {}, {}
  for l = from + 1, to do
    local step = def.track[l]
    if step.kind == 'passive' then
      passives[#passives + 1] = step.name
    else
      if not steps[step.line] then
        order[#order + 1] = step.line
      end
      steps[step.line] = (steps[step.line] or 0) + 1
    end
  end
  local lines = {}
  for _, index in ipairs(order) do
    local line = def.lines[index]
    lines[#lines + 1] = string.format(line.template, percent(line.step * steps[index]))
  end
  for _, name in ipairs(passives) do
    lines[#lines + 1] = 'Passiva: ' .. name
  end
  return table.concat(lines, '\n')
end

local function refreshLevelModal()
  local m = clansWindow.overlay.levelModal
  if not info or not levelTarget then
    return
  end
  local def = info.clans[current]
  local level = levelOf(current)
  local count = levelTarget - level
  local cost = costTo(current, levelTarget)
  local available = pointsOf(current)
  local after = available - cost
  m.title:setText('Subir ' .. def.name)
  m.subtitle:setText('Usa só os pontos das tasks de ' .. def.name)
  m.from.fill:setText(tostring(level))
  m.from.fill:setImageColor(level > 0 and def.color or '#2a3040')
  m.to.fill:setText(tostring(levelTarget))
  m.to.fill:setImageColor(def.color)
  m.rail:setBackgroundColor(def.color)
  m.fromLabel:setText('Nível ' .. level)
  m.toLabel:setText('Nível ' .. levelTarget)
  -- o que libera fica numa lista com rolagem (o modal não muda de tamanho); volta para o topo a cada nível escolhido
  m.gains.list.text:setText(gainsText(def, level, levelTarget))
  m.gains.scroll:setValue(0)
  -- a soma só cabe com poucos níveis; com muitos, só a faixa
  local parts = {}
  for l = level + 1, levelTarget do
    parts[#parts + 1] = tostring(def.track[l].cost)
  end
  m.total.accent:setBackgroundColor(def.color)
  m.total.label:setText(plural(count, '1 nível', '%d níveis'))
  m.total.math:setText(count <= 4 and (table.concat(parts, ' + ') .. ' pontos')
    or string.format('do nível %d ao %d', level + 1, levelTarget))
  m.total.cost:setText(plural(cost, '1 ponto', '%d pontos'))
  if after >= 0 then
    m.balance:setText(string.format('Você tem %d pontos de %s  ·  %s', available, def.name,
      plural(after, 'sobra 1', 'sobram %d')))
    m.balance:setColor(MUTED)
    m.confirm:setText('Confirmar')
  else
    local best = reachable(current)
    m.balance:setText(string.format('Você tem %d pontos de %s  ·  faltam %d', available, def.name, -after))
    m.balance:setColor(RED)
    m.confirm:setText(best > level and string.format('Seus pontos chegam até o nível %d', best) or 'Pontos insuficientes')
  end
  m.confirm:setEnabled(after >= 0 and not waiting)
end

-- abre a confirmação para subir o tipo escolhido até o nível clicado na trilha
function openLevelModal(target)
  if not info or waiting or target <= levelOf(current) or target > info.maxLevel then
    return
  end
  levelTarget = target
  setMessage('')
  clansWindow.overlay:show()
  clansWindow.overlay:raise()
  refreshLevelModal()
end

function closeModal()
  levelTarget = nil
  if clansWindow then
    clansWindow.overlay:hide()
  end
end

function confirmLevel()
  if not info or waiting or not levelTarget or costTo(current, levelTarget) > pointsOf(current) then
    return
  end
  setWaiting(true)
  clansWindow.overlay.levelModal.confirm:setEnabled(false)
  sendAction('levelto', {clan = current, level = levelTarget})
end

-- ---------- botões ----------

function refreshButtons()
  if not clansWindow or not info then
    return
  end
  for _, row in ipairs(clansWindow.tasksPage.list:getChildren()) do
    row.choose:setEnabled(not waiting and info.active < info.maxActive)
    row.abandon:setEnabled(not waiting)
  end
  if levelTarget then
    refreshLevelModal()
  end
end

-- ---------- tela ----------

function refresh()
  if not clansWindow or not info then
    return
  end
  refreshHeader()
  refreshList()
  refreshTrack()
  refreshLines()
  refreshPassives()
  refreshTasks()
  refreshButtons()
end

function setPage(name)
  page = name
  local w = clansWindow
  w.progressPage:setVisible(name == 'progress')
  w.tasksPage:setVisible(name == 'tasks')
  w.progressTab:setOn(name == 'progress')
  w.tasksTab:setOn(name == 'tasks')
  w.progressTab.bar:setVisible(name == 'progress')
  w.tasksTab.bar:setVisible(name == 'tasks')
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if opcode ~= OPCODE or type(data) ~= 'table' then
    return
  end
  if data.action == 'error' then
    setWaiting(false)
    setMessage(data.message, RED)
    if levelTarget then
      local m = clansWindow.overlay.levelModal
      m.balance:setText(data.message)
      m.balance:setColor(RED)
    end
    refreshButtons()
    return
  end
  if data.action ~= 'info' then
    return
  end
  local leveled = waiting and levelTarget
  info = data
  current = math.max(1, math.min(current, #info.clans))
  setWaiting(false)
  if leveled and levelOf(current) >= levelTarget then
    closeModal()
  end
  refresh()
  if data.message then
    setMessage(data.message, GREEN)
  end
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  clansWindow = g_ui.displayUI('clans')
  clansWindow.onEscape = function()
    if clansWindow.overlay:isVisible() then
      closeModal()
    else
      hide()
    end
  end
  clansWindow:hide()

  local w = clansWindow
  w.closeButton:setTooltip('Fechar')
  w.pointsChip:setTooltip('Pontos livres deste tipo: só as tasks dele dão pontos para ele')
  w.sidebar.title:setText('Tipos')
  w.sidebar.subtitle:setText('Cada tipo sobe com os pontos das tasks dele.')
  w.progressTab:setText('Progresso')
  w.tasksTab:setText('Tasks')
  setPage('progress')

  topButton = modules.client_topmenu.addRightGameToggleButton('clansButton', 'Tipos',
    '/images/topbuttons/clans', toggle, false, 21)
  topButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  removeEvent(waitEvent)
  removeEvent(timerEvent)
  if topButton then
    topButton:destroy()
    topButton = nil
  end
  if clansWindow then
    clansWindow:destroy()
    clansWindow = nil
  end
end

function onGameStart()
  info = nil
  waiting = false
  levelTarget = nil
end

function toggle()
  if clansWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  clansWindow:show()
  clansWindow:raise()
  clansWindow:focus()
  topButton:setOn(true)
  setMessage('')
  if not sendAction('open') then
    setMessage('Servidor sem suporte aos Tipos (extended opcode).', RED)
  end
  removeEvent(timerEvent)
  timerEvent = cycleEvent(refreshTimer, 1000)
end

function hide()
  if not clansWindow then
    return
  end
  removeEvent(timerEvent)
  timerEvent = nil
  closeModal()
  if clansWindow:isVisible() and g_game.isOnline() then
    sendAction('close')
  end
  clansWindow:hide()
  if topButton then
    topButton:setOn(false)
  end
end
