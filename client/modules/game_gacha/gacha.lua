-- Gacha: so interface. Custo, sorteio, pity e entrega sao decididos pelo servidor
-- (server/data/scripts/creaturescripts/gacha.lua), que responde pelo mesmo opcode.
local GACHA_OPCODE = 210

-- animacao: todos os cartoes "rolam" itens do pool e param um a um no premio
local ROLL_TICK = 70    -- ms entre trocas de item enquanto rola
local ROLL_FIRST = 600  -- ms ate o primeiro cartao parar
local ROLL_STEP = 140   -- ms entre a parada de um cartao e o proximo

local CARD_WIDTH = 140
local RESULTS_WIDTH = 740

local IMAGES = '/images/game/gacha/'
local RARITY_ORDER = {common = 1, rare = 2, epic = 3, legendary = 4, mythic = 5}
local RARITY_COLORS = {
  common = '#c3c7d0',
  rare = '#4aa3ff',
  epic = '#c07bff',
  legendary = '#ffb020',
  mythic = '#ff3b78'
}

-- explosoes ao revelar (o sistema de particulas do OTCv8 e desativado, entao e feito aqui em Lua)
local FX_TICK = 16
local FX_SPARK = IMAGES .. 'spark'
local FX_RING = IMAGES .. 'ring'
-- todo premio explode; quanto mais raro, maior (comum precisa explodir tambem: e 70% dos premios)
local EXPLOSIONS = {
  common = {sparks = 10, speed = 120, size = {6, 10}, life = {450, 750}},
  rare = {sparks = 22, speed = 180, size = {8, 14}, life = {600, 1000}, ring = true, glow = 44},
  epic = {sparks = 40, speed = 230, size = {9, 15}, life = {700, 1200}, ring = true, glow = 64},
  legendary = {sparks = 70, speed = 300, size = {10, 16}, life = {800, 1400}, ring = true, glow = 96, flash = true},
  -- mitico: a maior, com faiscas de varias cores e clarao rosado
  mythic = {sparks = 110, speed = 360, size = {10, 18}, life = {900, 1700}, ring = true, glow = 130, flash = true,
            flashColor = '#ff6fa8', palette = {'#ff3b78', '#b45cff', '#28dcff', '#ffd27a'}},
}
local AUTOSKIP_SETTING = 'gacha-autoskip'

gachaWindow = nil
local gachaButton = nil
local info = nil
local waiting = false
local animation = nil
local autoSkip = false
local particles = {}
local particleEvent = nil
-- camada das particulas: a janela sobe para o topo ao ganhar foco (ex.: quando os botoes sao
-- desabilitados) e cobria as faiscas, entao a camada e levantada de novo a cada quadro
local fxLayer = nil

-- o codigo-fonte e UTF-8, mas o client desenha bytes Latin-1 (as fontes gacha-* tem esses glifos)
local CP1252 = {['\226\128\148'] = '\151', ['\226\128\162'] = '\149', ['\226\128\166'] = '\133'} -- — • …
local function L(text)
  text = text:gsub('\226\128[\128-\191]', function(c) return CP1252[c] or '?' end)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

local function keepFxLayerOnTop()
  if fxLayer and rootWidget:getLastChild() ~= fxLayer then
    fxLayer:raise()
  end
end

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(GACHA_OPCODE, {action = action, data = data or {}})
  return true
end

local function getRarity(id)
  if info then
    for _, rarity in ipairs(info.rarities) do
      if rarity.id == id then
        return rarity
      end
    end
  end
  return {id = id, name = id, chance = 0}
end

local function formatGold(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

local function formatChance(value)
  local s
  if value >= 0.01 then
    -- ate 2 casas sem zeros sobrando: 69,99% (comum) nao pode virar 70%
    s = string.format('%.2f', value):gsub('0+$', ''):gsub('%.$', '')
  else
    -- chances minusculas (item mitico: 0,01% / 4) com dois digitos significativos
    s = string.format('%.2g', value)
  end
  -- virgula decimal (pt-BR), igual ao resto da janela
  return (s:gsub('%.', ',')) .. '%'
end

-- chance de um item = chance da raridade dividida entre os itens dela
local function rarityItemCount(rarityId)
  local count = 0
  for _, item in ipairs(info and info.pool or {}) do
    if item.rarity == rarityId then
      count = count + 1
    end
  end
  return math.max(1, count)
end

-- chance base e real (com o pity, calculada pelo servidor) da raridade e de um item dela
local function rarityChances(rarityId)
  local rarity = getRarity(rarityId)
  return rarity.chance, rarity.consolidated or rarity.chance
end

local function itemChances(rarityId)
  local base, real = rarityChances(rarityId)
  local count = rarityItemCount(rarityId)
  return base / count, real / count
end

-- "0,6%" ou "0,6% (real ~1,6%)" quando o pity muda bastante a taxa
local function chanceText(base, real)
  if math.abs(real - base) / math.max(base, 1e-9) < 0.05 then
    return formatChance(base)
  end
  return string.format('%s (real ~%s)', formatChance(base), formatChance(real))
end

local function setFrame(frame, rarity)
  frame:setImageSource(IMAGES .. 'frame_' .. (RARITY_COLORS[rarity] and rarity or 'empty'))
end

-- ---------- tooltip proprio (card que segue o mouse) ----------

local tooltipWidget = nil

local function moveTooltip()
  if not tooltipWidget or not tooltipWidget:isVisible() then
    return
  end
  -- mesma regra do tooltip padrao: ao lado do mouse, virando quando encosta na borda da tela
  local pos = g_window.getMousePosition()
  local screen = g_window.getSize()
  local size = tooltipWidget:getSize()
  pos.x = (screen.width - (pos.x + 16 + size.width) < 10) and (pos.x - size.width - 8) or (pos.x + 16)
  pos.y = (screen.height - (pos.y + 16 + size.height) < 10) and (pos.y - size.height - 8) or (pos.y + 16)
  tooltipWidget:setPosition(pos)
end

local function hideItemTooltip()
  if tooltipWidget then
    tooltipWidget:hide()
  end
end

local function showItemTooltip(data)
  if not tooltipWidget or not data then
    return
  end
  local t = tooltipWidget
  local rarity = getRarity(data.rarity)
  local color = RARITY_COLORS[data.rarity] or '#f1f3f8'
  local itemBase, itemReal = itemChances(data.rarity)
  local rarityBase, rarityReal = rarityChances(data.rarity)
  local count = rarityItemCount(data.rarity)

  setFrame(t.frame, data.rarity)
  t.frame.item:setItemId(data.clientId)
  t.frame.item:setItemCount(data.count)
  t.name:setText(data.count > 1 and string.format('%dx %s', data.count, data.name) or data.name)
  t.name:setColor(color)
  t.rarity:setText(L(rarity.name))
  t.rarity:setColor(color)

  t.baseHeader:setText(L('Base'))
  t.realHeader:setText(L('Com pity'))
  t.itemRow.label:setText(L('Este item'))
  t.itemRow.base:setText(L(formatChance(itemBase)))
  t.itemRow.real:setText(L(formatChance(itemReal)))
  t.rarityRow.label:setText(L('Qualquer ' .. rarity.name))
  t.rarityRow.base:setText(L(formatChance(rarityBase)))
  t.rarityRow.real:setText(L(formatChance(rarityReal)))
  t.rarityRow.real:setColor(color)

  -- notas curtas, uma por linha
  local notes = {}
  if count > 1 then
    notes[#notes + 1] = string.format('%d itens dividem a chance da raridade', count)
  end
  notes[#notes + 1] = 'Com pity = média real a longo prazo'
  t.note:setText(L(table.concat(notes, '\n')))

  local delivery = {
    bag = {'Entregue na mochila', '#4ec9a0'},
    depot = {'Mochila cheia: enviado ao depot', '#ffb020'},
    inbox = {'Mochila cheia: enviado ao inbox', '#ffb020'},
    lost = {'Não foi entregue (sem espaço)', '#ff5a5a'},
  }
  local d = delivery[data.delivered]
  t.delivery:setVisible(d ~= nil)
  if d then
    t.delivery:setText(L(d[1]))
    t.delivery:setColor(d[2])
  end

  -- altura: padding + cabecalho + linha + colunas + 2 linhas + notas + entrega
  local height = 12 + 46 + 10 + 1 + 6 + 16 + 2 + 20 + 20 + 6 + #notes * 16 + (d and 22 or 0) + 12
  t:setHeight(height)
  t:show()
  t:raise()
  moveTooltip()
end

-- liga o tooltip do card a um widget; data = nil desliga (ex.: cartao rolando)
local function attachTooltip(widget, data)
  widget.gachaData = data
  widget.tooltip = nil -- sem o tooltip de texto padrao
  widget.onHoverChange = function(w, hovered)
    if hovered and w.gachaData then
      showItemTooltip(w.gachaData)
    else
      hideItemTooltip()
    end
  end
  widget.onMouseMove = function()
    moveTooltip()
  end
end


-- espaco do pool / vitrine
local function setupSlot(slot, data)
  setFrame(slot, data.rarity)
  slot.item:setItemId(data.clientId)
  slot.item:setItemCount(data.count)
  attachTooltip(slot, data)
end

-- cartao do resultado
local function setupCard(card, data)
  setFrame(card.frame, data.rarity)
  card.frame.item:setItemId(data.clientId)
  card.frame.item:setItemCount(data.count)
  card.name:setText(data.count > 1 and string.format('%dx %s', data.count, data.name) or data.name)
  card.name:setColor(RARITY_COLORS[data.rarity] or '#8a91a3')
  attachTooltip(card, data)
end

local function setBar(bar, ratio, rarity)
  ratio = math.max(0, math.min(1, ratio))
  if rarity then
    bar.fill:setImageSource(IMAGES .. 'bar_' .. rarity)
  end
  local width = bar:getWidth()
  if width <= 0 then
    -- ainda sem layout: tenta de novo no proximo quadro
    addEvent(function() if not bar:isDestroyed() then setBar(bar, ratio) end end)
    return
  end
  -- minimo visivel para porcentagens pequenas (1%)
  bar.fill:setWidth(ratio > 0 and math.max(10, math.floor(width * ratio)) or 0)
end

-- ---------- particulas ----------

local function clearParticles()
  for _, particle in ipairs(particles) do
    particle.widget:destroy()
  end
  particles = {}
  removeEvent(particleEvent)
  particleEvent = nil
end

local function particleTick()
  keepFxLayerOnTop()
  local now = g_clock.millis()
  local alive = {}
  for _, p in ipairs(particles) do
    local t = (now - p.born) / p.life
    if t >= 1 or p.widget:isDestroyed() then
      p.widget:destroy()
    else
      local dt = (now - p.last) / 1000
      p.last = now
      p.vx = p.vx * (1 - 1.5 * dt) -- atrito
      p.vy = p.vy * (1 - 1.5 * dt) + p.gravity * dt
      p.x = p.x + p.vx * dt
      p.y = p.y + p.vy * dt
      local size = math.max(1, p.size * (1 + t * p.grow))
      if p.fullRect then
        p.widget:setOpacity(p.alpha * (1 - t))
      else
        p.widget:setSize({width = size, height = size})
        p.widget:setPosition({x = math.floor(p.x - size / 2), y = math.floor(p.y - size / 2)})
        -- forte ate a metade da vida e depois some
        p.widget:setOpacity(p.alpha * math.min(1, 2 * (1 - t)))
      end
      alive[#alive + 1] = p
    end
  end
  particles = alive
  if #particles == 0 then
    removeEvent(particleEvent)
    particleEvent = nil
  end
end

-- opts: image, size, color, life (ms), vx, vy (px/s), gravity, grow (fator de crescimento ate o fim), rect
local function spawnParticle(x, y, opts)
  local widget = g_ui.createWidget('UIWidget', fxLayer)
  widget:setPhantom(true)
  widget:setFocusable(false)
  if opts.rect then
    widget:setRect(opts.rect)
    widget:setBackgroundColor(opts.color)
  else
    widget:setImageSource(opts.image)
    widget:setImageColor(opts.color)
    widget:setSize({width = opts.size, height = opts.size})
    widget:setPosition({x = math.floor(x - opts.size / 2), y = math.floor(y - opts.size / 2)})
  end
  local now = g_clock.millis()
  particles[#particles + 1] = {
    widget = widget, x = x, y = y, vx = opts.vx or 0, vy = opts.vy or 0, gravity = opts.gravity or 0,
    size = opts.size or 0, grow = opts.grow or -0.3, life = opts.life, born = now, last = now,
    alpha = opts.alpha or 1, fullRect = opts.rect ~= nil
  }
  keepFxLayerOnTop()
  if not particleEvent then
    particleEvent = cycleEvent(particleTick, FX_TICK)
  end
end

local function explode(target, rarity)
  local fx = EXPLOSIONS[rarity]
  if not fx then
    return
  end
  -- espera o layout posicionar o cartao recem criado
  addEvent(function()
    if not gachaWindow or target:isDestroyed() or not gachaWindow:isVisible() then
      return
    end
    local rect = target:getRect()
    local cx, cy = rect.x + rect.width / 2, rect.y + rect.height / 2
    local color = RARITY_COLORS[rarity]
    if fx.flash then
      spawnParticle(0, 0, {rect = gachaWindow:getRect(), color = fx.flashColor or '#ffd27a', life = 600, alpha = 0.5})
    end
    if fx.glow then
      -- brilho no centro, cresce e some
      spawnParticle(cx, cy, {image = FX_SPARK, size = fx.glow, color = color, life = 500, grow = 0.8, alpha = 0.9})
    end
    if fx.ring then
      spawnParticle(cx, cy, {image = FX_RING, size = 36, color = color, life = 550, grow = 3})
      if fx.flash then
        spawnParticle(cx, cy, {image = FX_RING, size = 24, color = '#ffffff', life = 800, grow = 5})
      end
    end
    for i = 1, fx.sparks do
      local angle = math.random() * math.pi * 2
      local speed = fx.speed * (0.4 + math.random() * 0.9)
      spawnParticle(cx, cy, {
        image = FX_SPARK,
        size = math.random(fx.size[1], fx.size[2]),
        color = math.random() < 0.25 and '#ffffff' or (fx.palette and fx.palette[math.random(#fx.palette)] or color),
        life = math.random(fx.life[1], fx.life[2]),
        vx = math.cos(angle) * speed,
        vy = math.sin(angle) * speed - 60,
        gravity = 260,
      })
    end
  end)
end

-- ---------- estado da janela ----------

local function setMessage(text, color)
  gachaWindow.stage.message:setText(text and L(text) or '')
  gachaWindow.stage.message:setColor(color or '#d5d9e3')
end

local function setSummary(text)
  gachaWindow.stage.summary:setText(text and L(text) or '')
end

-- botoes: travados enquanto gira e sem gold suficiente
local function updateButtons()
  local busy = waiting or animation ~= nil or not info
  local free = info and info.free
  local balance = info and info.balance or 0
  local function setup(button, cost)
    local affordable = free or balance >= cost
    button:setEnabled(not busy and affordable)
    button:setTooltip((not busy and not affordable) and L('Gold insuficiente') or '')
    -- giro gratis do admin nao e mostrado: so mantem os botoes habilitados sem gold
    if info then
      button.cost:setText(formatGold(cost) .. ' gp')
    end
  end
  setup(gachaWindow.pullOne, info and info.pullCost or 0)
  setup(gachaWindow.pullTen, info and info.tenPullCost or 0)
end

local function updateStatus()
  if not info then
    return
  end
  local status = gachaWindow.statusCard
  local remaining = math.max(0, info.pityMax - info.pity)
  status.pityValue:setText(string.format('%d / %d', info.pity, info.pityMax))
  setBar(status.pityBar, info.pity / math.max(1, info.pityMax), 'legendary')
  if remaining <= 1 then
    status.pityHint:setText(L('O próximo giro é lendário garantido!'))
    status.pityHint:setColor(RARITY_COLORS.legendary)
  elseif info.softPityStart and info.pity + 1 >= info.softPityStart then
    -- soft pity: a chance do lendario esta subindo a cada giro
    status.pityHint:setText(L(string.format('Chance de lendário aumentada! Faltam %d', remaining)))
    status.pityHint:setColor(RARITY_COLORS.legendary)
  else
    status.pityHint:setText(L(string.format('Faltam %d giros para o lendário garantido', remaining)))
    status.pityHint:setColor('#8a91a3')
  end
  local epicMax = info.epicPityMax or 10
  local epicPity = info.epicPity or 0
  status.epicTitle:setText(L('Épico garantido'))
  status.epicValue:setText(string.format('%d / %d', epicPity, epicMax))
  setBar(status.epicBar, epicPity / math.max(1, epicMax), 'epic')
  status.balance:setText(formatGold(info.balance) .. ' gp')
  updateButtons()
end

local function onInfo(data)
  info = data
  local banner = gachaWindow.banner
  banner.bannerName:setText(L(data.name))
  banner.bannerSubtitle:setText(L(string.format('Lendário garantido em até %d giros', data.pityMax)))

  -- vitrine: miticos e depois lendarios do banner
  banner.featured:destroyChildren()
  local featured = 0
  for _, rarityId in ipairs({'mythic', 'legendary'}) do
    for _, item in ipairs(data.pool) do
      if item.rarity == rarityId then
        local slot = g_ui.createWidget('GachaSlot', banner.featured)
        slot:setSize({width = 56, height = 56})
        setupSlot(slot, item)
        featured = featured + 1
      end
    end
  end
  banner.featured:setWidth(math.max(56, featured * 56 + (featured - 1) * 8))

  -- premios agrupados da raridade mais alta para a mais comum
  local pool = gachaWindow.poolCard.pool
  pool:destroyChildren()
  for i = #data.rarities, 1, -1 do
    local rarity = data.rarities[i]
    local color = RARITY_COLORS[rarity.id] or 'white'

    local header = g_ui.createWidget('GachaRarityHeader', pool)
    header.name:setText(L(rarity.name))
    header.name:setColor(color)
    header.chance:setText(L(chanceText(rarityChances(rarity.id))))
    header:setTooltip(L(string.format('%s: %s por giro', rarity.name, chanceText(rarityChances(rarity.id)))))
    local group = g_ui.createWidget('GachaRarityGroup', pool)
    for _, item in ipairs(data.pool) do
      if item.rarity == rarity.id then
        setupSlot(g_ui.createWidget('GachaSlot', group), item)
      end
    end

  end

  updateRules()
  updateStatus()
end

local function revealCard(card, data)
  setupCard(card, data)
  card.revealed = true
  explode(card.frame, data.rarity)
end

local function finishAnimation()
  if not animation then
    return
  end
  removeEvent(animation.event)
  local data = animation.data
  for i, card in ipairs(animation.cards) do
    if not card.revealed then
      revealCard(card, data.results[i])
    end
  end
  animation = nil

  -- resumo por raridade e destaque do melhor premio
  local counts, best, problems = {}, 'common', {depot = 0, inbox = 0, lost = 0}
  for _, item in ipairs(data.results) do
    counts[item.rarity] = (counts[item.rarity] or 0) + 1
    if (RARITY_ORDER[item.rarity] or 0) > RARITY_ORDER[best] then
      best = item.rarity
    end
    if problems[item.delivered] then
      problems[item.delivered] = problems[item.delivered] + 1
    end
  end
  local parts = {}
  for i = #info.rarities, 1, -1 do
    local rarity = info.rarities[i]
    if counts[rarity.id] then
      parts[#parts + 1] = string.format('%dx %s', counts[rarity.id], rarity.name)
    end
  end
  local summary = table.concat(parts, '   ·   ')
  local stored = problems.depot + problems.inbox
  if stored > 0 then
    summary = summary .. string.format('   —   %d enviado(s) para o depot', stored)
  end
  setSummary(summary)

  if problems.lost > 0 then
    setMessage(string.format('Sem espaço: %d prêmio(s) não foram entregues!', problems.lost), '#ff5a5a')
  elseif best == 'mythic' then
    setMessage('MÍTICO!', RARITY_COLORS.mythic)
  elseif best == 'legendary' then
    setMessage('LENDÁRIO!', RARITY_COLORS.legendary)
  elseif best == 'epic' then
    setMessage('Épico!', RARITY_COLORS.epic)
  end

  info.pity = data.pity
  info.pityMax = data.pityMax
  info.epicPity = data.epicPity
  info.epicPityMax = data.epicPityMax
  info.balance = data.balance
  updateStatus()
end

local function animationTick()
  if not animation then
    return
  end
  local elapsed = g_clock.millis() - animation.start
  local pending = false
  for i, card in ipairs(animation.cards) do
    if not card.revealed then
      if elapsed >= ROLL_FIRST + (i - 1) * ROLL_STEP then
        revealCard(card, animation.data.results[i])
      else
        local item = info.pool[math.random(#info.pool)]
        setFrame(card.frame, nil)
        card.frame.item:setItemId(item.clientId)
        card.frame.item:setItemCount(1)
        card.name:setText('...')
        attachTooltip(card, nil)
        card.name:setColor('#5c6274')
        pending = true
      end
    end
  end
  if not pending then
    finishAnimation()
  end
end

local function onResult(data)
  waiting = false
  finishAnimation()
  local stage = gachaWindow.stage
  stage.results:destroyChildren()
  stage.emptyHint:setVisible(false)
  setSummary()
  setMessage()

  local cards = {}
  for i = 1, #data.results do
    cards[i] = g_ui.createWidget('GachaCard', stage.results)
  end
  -- x1 fica centralizado
  stage.results:setWidth(#data.results == 1 and CARD_WIDTH or RESULTS_WIDTH)
  animation = {data = data, cards = cards, start = g_clock.millis()}
  if autoSkip then
    finishAnimation()
    return
  end
  updateButtons()
  animationTick()
  if animation then
    animation.event = cycleEvent(animationTick, ROLL_TICK)
  end
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not gachaWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    onInfo(data)
  elseif data.action == 'result' then
    onResult(data)
  elseif data.action == 'error' then
    waiting = false
    updateButtons()
    setSummary()
    setMessage(data.message, '#ff5a5a')
  end
end

-- ---------- ciclo de vida ----------

-- regras com os numeros do servidor (taxa real calculada por ele), uma linha cada:
-- com quebra o texto passava por cima do saldo
function updateRules()
  local base, real = rarityChances('legendary')
  local legendaryLine = info and string.format('• Lendário %s (real ~%s)', formatChance(base), formatChance(real))
    or '• Lendário garantido pelo pity'
  local softLine = info and info.softPityStart and string.format('• Chance sobe a partir do giro %d', info.softPityStart)
    or '• Chance de lendário sobe com o pity'
  gachaWindow.statusCard.rules:setText(L(table.concat({
    legendaryLine,
    softLine,
    '• Mochila cheia? Vai para o depot',
    '• Mouse no item mostra a chance',
  }, '\n')))
end

local function applyStaticTexts()
  gachaWindow:setText(L('Gacha'))
  gachaWindow.banner.bannerHint:setText(L('Gire, colecione e acompanhe o pity ao lado'))
  gachaWindow.banner.featuredLabel:setText(L('DESTAQUES'))
  gachaWindow.poolCard.poolTitle:setText(L('Prêmios possíveis'))
  gachaWindow.statusCard.pityTitle:setText(L('Lendário garantido'))
  gachaWindow.statusCard.rulesTitle:setText(L('Como funciona'))
  updateRules()
  gachaWindow.statusCard.balance:setText('-')
  gachaWindow.stage.resultTitle:setText(L('Resultado'))
  gachaWindow.stage.emptyHint:setText(L('Gire para revelar seus prêmios'))
  gachaWindow.stage.autoSkip:setText(L('Pular animação'))
  gachaWindow.stage.autoSkip:setTooltip(L('Revela os prêmios na hora (as explosões continuam)'))
  gachaWindow.pullOne:setText(L('Girar x1'))
  gachaWindow.pullTen:setText(L('Girar x10'))
  -- custo legivel sobre o dourado
  gachaWindow.pullTen.cost:setColor('#6b3d00')
  gachaWindow.closeButton:setText(L('Fechar'))
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  gachaWindow = g_ui.displayUI('gacha')
  gachaWindow:hide()
  applyStaticTexts()

  fxLayer = g_ui.createWidget('UIWidget', rootWidget)
  fxLayer:setId('gachaFxLayer')
  fxLayer:setPhantom(true)
  fxLayer:setFocusable(false)
  fxLayer:fill('parent')

  tooltipWidget = g_ui.createWidget('GachaTooltip', rootWidget)
  tooltipWidget:setId('gachaTooltip')
  tooltipWidget:hide()

  autoSkip = g_settings.getBoolean(AUTOSKIP_SETTING, false)
  gachaWindow.stage.autoSkip:setChecked(autoSkip)
  gachaWindow.stage.autoSkip.onCheckChange = function(widget, checked) setAutoSkip(checked) end
  updateButtons()

  gachaButton = modules.client_topmenu.addRightGameToggleButton('gachaButton', tr('Gacha'), '/images/topbuttons/gacha', toggle, false, 9)
  gachaButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(GACHA_OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })
  ProtocolGame.unregisterExtendedJSONOpcode(GACHA_OPCODE)
  if animation then
    removeEvent(animation.event)
    animation = nil
  end
  clearParticles()
  if tooltipWidget then
    tooltipWidget:destroy()
    tooltipWidget = nil
  end
  if fxLayer then
    fxLayer:destroy()
    fxLayer = nil
  end
  if gachaButton then
    gachaButton:destroy()
    gachaButton = nil
  end
  if gachaWindow then
    gachaWindow:destroy()
    gachaWindow = nil
  end
end

function onGameStart()
  info = nil
end

function toggle()
  if gachaWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  gachaWindow:show()
  gachaWindow:raise()
  gachaWindow:focus()
  gachaButton:setOn(true)
  setMessage()
  if not sendAction('open') then
    setMessage('Servidor sem suporte ao gacha (extended opcode).', '#ff5a5a')
  end
end

function hide()
  if not gachaWindow then
    return
  end
  -- fechar no meio da animacao revela tudo, o premio ja foi entregue
  finishAnimation()
  clearParticles()
  hideItemTooltip()
  gachaWindow:hide()
  if gachaButton then
    gachaButton:setOn(false)
  end
end

function skip()
  finishAnimation()
end

function setAutoSkip(enabled)
  autoSkip = enabled
  g_settings.set(AUTOSKIP_SETTING, enabled)
end

function pull(count)
  if waiting or animation or not info then
    return
  end
  waiting = true
  updateButtons()
  setMessage()
  setSummary('Girando...')
  if not sendAction('pull', {count = count}) then
    waiting = false
    updateButtons()
  end
end
