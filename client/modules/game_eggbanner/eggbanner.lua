-- Egg Banner: só interface. Sorteio, garantido, Celebi, pontos, loja e piedade são decididos pelo servidor
-- (server/data/scripts/creaturescripts/eggbanner.lua), que responde pelo mesmo opcode.
local OPCODE = 212
local IMAGES = '/images/game/eggbanner/'
local FAST_SETTING = 'eggbanner-fast'

local RARITY_ORDER = {common = 1, rare = 2, epic = 3, legendary = 4, mythic = 5}
-- ball: pokébola de cada raridade; pause: espera extra (ms) tremendo antes de abrir
local RARITY = {
  common = {name = 'Comum', label = 'COMUM', color = '#c3c7d0', ball = 'poke', ballName = 'Poké Ball', pause = 0},
  rare = {name = 'Raro', label = 'RARO', color = '#4aa3ff', ball = 'great', ballName = 'Great Ball', pause = 150},
  epic = {name = 'Épico', label = 'ÉPICO', color = '#c07bff', ball = 'ultra', ballName = 'Ultra Ball', pause = 300},
  legendary = {name = 'Lendário', label = 'LENDÁRIO', color = '#ffb020', ball = 'master', ballName = 'Master Ball', pause = 600},
  mythic = {name = 'Mítico', label = 'MÍTICO', color = '#ff3b78', ball = 'premier', ballName = 'Premier Ball', pause = 900},
}
local SINGULAR = {common = 'comum', rare = 'raro', epic = 'épico', legendary = 'lendário', mythic = 'mítico'}
local PLURAL = {common = 'comuns', rare = 'raros', epic = 'épicos', legendary = 'lendários', mythic = 'míticos'}
local CELEBI_GREEN = '#7cf0a0'

-- tempos da animação em ms (giro rápido: sem egg, sem pausa por raridade e tudo mais curto)
local TIMING = {
  normal = {egg = 1300, crack = 850, cascade = 70, settle = 500, shake = 300, open = 280, grow = 260, gap = 140,
            celebi = 1700, rewind = 1400, push = 450},
  fast = {egg = 0, crack = 0, cascade = 25, settle = 150, shake = 0, open = 110, grow = 120, gap = 40,
          celebi = 900, rewind = 700, push = 220},
}
local TICK = 30
-- light sweep: a faixa de luz atravessa a arte em SWEEP_TIME ms a cada SWEEP_EVERY ms
local SWEEP_TIME = 900
local SWEEP_EVERY = 3500

eggWindow = nil
local eggButton = nil
local info = nil
local state = nil
local selected = nil
local waiting = false
local fast = false
local anim = nil
local modal = nil
local noticeEvent = nil
local waitEvent = nil
local sweepEvent = nil
local WAIT_TIMEOUT = 5000

-- ---------- utilidades ----------

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

-- Centraliza o desenho da criatura no widget. O UICreature mapeia um quadro de 64px (de -32 a +32 em volta do
-- ponto da criatura) para o tamanho do widget, e os monstros do Tibia ficam no canto de baixo/direita desse quadro
-- (o setCenter do client só vale para outfits com cores, não para monstros). A parte visível do sprite é um
-- quadrado de getExactSize colado no canto de baixo/direita, que fica em 32 - displacement; o desvio do centro
-- dela é compensado no padding, que move o desenho sem mexer no layout.
local SOUTH = 2 -- xPattern da criatura virada para baixo

local function centerCreature(widget)
  local look = widget.eggLook
  local thing = look and g_things.getThingType(look, ThingCategoryCreature)
  if not thing then
    return
  end
  if widget:getWidth() <= 0 then
    -- ainda sem layout (widget ancorado recém-criado): tenta no próximo quadro
    addEvent(function() if not widget:isDestroyed() then centerCreature(widget) end end)
    return
  end
  local exact = thing:getExactSize(0, SOUTH, 0, 0, 0)
  local scale = math.min(widget:getWidth(), widget:getHeight()) / 64
  local cx = 32 - thing:getDisplacementX() - exact / 2
  local cy = 32 - thing:getDisplacementY() - exact / 2
  widget:setPaddingLeft(math.floor(-cx * scale + 0.5))
  widget:setPaddingTop(math.floor(-cy * scale + 0.5))
end

local function setOutfit(widget, creature)
  if not creature or not creature.look or creature.look == 0 then
    widget:setVisible(false)
    return
  end
  widget:setVisible(true)
  widget:setOutfit({type = creature.look, head = creature.head or 0, body = creature.body or 0,
                    legs = creature.legs or 0, feet = creature.feet or 0})
  widget.eggLook = creature.look
  centerCreature(widget)
end

local function formatNumber(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

local function formatChance(value)
  local s = value >= 1 and string.format('%.1f', value) or string.format('%.2f', value)
  s = s:gsub('0+$', ''):gsub('%.$', '')
  return (s:gsub('%.', ',')) .. '%'
end

local function formatEnds(seconds)
  if not seconds or seconds <= 0 then
    return 'Encerrado'
  end
  local days = math.floor(seconds / 86400)
  local hours = math.floor(seconds % 86400 / 3600)
  if days > 0 then
    return string.format('Termina em %dd %02dh', days, hours)
  elseif hours > 0 then
    return string.format('Termina em %dh %02dmin', hours, math.floor(seconds % 3600 / 60))
  end
  return string.format('Termina em %d min', math.max(1, math.floor(seconds / 60)))
end

local function eggsText(count)
  return count == 1 and '1 egg' or string.format('%d eggs', count)
end

local function pointsText(count)
  return count == 1 and '1 ponto' or string.format('%d pontos', count)
end

local function currentBanner()
  if not info then
    return nil
  end
  for _, banner in ipairs(info.banners) do
    if banner.id == selected then
      return banner
    end
  end
  return info.banners[1]
end

local function bannerById(id)
  for _, banner in ipairs(info and info.banners or {}) do
    if banner.id == id then
      return banner
    end
  end
  return nil
end

-- molduras de raridade já no tamanho de cada lugar (o OTCv8 repete o miolo com image-border e faz faixas)
local function frameImage(rarity, size)
  return IMAGES .. 'frame_' .. rarity .. '_' .. size
end

local function setBar(bar, ratio)
  ratio = math.max(0, math.min(1, ratio))
  local width = bar:getWidth()
  if width <= 0 then
    -- ainda sem layout: tenta de novo no próximo quadro
    addEvent(function() if not bar:isDestroyed() then setBar(bar, ratio) end end)
    return
  end
  bar.fill:setWidth(ratio > 0 and math.max(10, math.floor(width * ratio)) or 0)
end

local function setArt(art, colors)
  art:setBackgroundColor(colors[1])
  art.fade:setImageColor(colors[2])
end

local function setTag(tag, text, color, textColor)
  tag:setImageColor(color)
  tag.text:setText(text)
  tag.text:setColor(textColor or '#ffffff')
  tag:setWidth(tag.text:getTextSize().width + 16)
end

local function setChip(chip, icon, caption, value, color)
  chip.icon:setImageSource(icon)
  chip:setTooltip(caption)
  chip.value:setText(value)
  chip.value:setColor(color or '#f1f3f8')
  -- ícone -> número centralizados no chip, com largura mínima para números curtos
  local content = 14 + 6 + chip.value:getTextSize().width
  local width = math.max(60, content + 24)
  chip:setWidth(width)
  chip.icon:setMarginLeft(math.floor((width - content) / 2))
end

local function setNotice(text)
  removeEvent(noticeEvent)
  eggWindow.left.notice:setText(text or '')
  if text then
    noticeEvent = scheduleEvent(function() eggWindow.left.notice:setText('') end, 5000)
  end
end

local function deliveryText(where)
  return ({bag = 'na mochila', depot = 'no depot', inbox = 'no inbox'})[where] or 'sem espaço: não entregue'
end

-- ---------- janela principal ----------

local function updateButtons()
  local busy = waiting or anim ~= nil or not info
  -- admin gira sem egg (o servidor manda state.free); nada disso aparece na janela
  local eggs = (state and state.free) and math.huge or (state and state.eggs or 0)
  local left = eggWindow.left
  left.pullOne:setEnabled(not busy and eggs >= 1)
  left.pullTen:setEnabled(not busy and eggs >= 10)
  left.pullOne:setTooltip((not busy and eggs < 1) and 'Você não tem eggs na mochila' or '')
  left.pullTen:setTooltip((not busy and eggs < 10) and 'Você precisa de 10 eggs na mochila' or '')
end

local function refreshHeader()
  local header = eggWindow.header
  setChip(header.eggsChip, IMAGES .. 'egg_icon', 'Eggs na mochila', formatNumber(state and state.eggs or 0))
  setChip(header.pointsChip, IMAGES .. 'star_icon', 'Seus pontos', formatNumber(state and state.points or 0),
          '#ffcb05')
end

local function refreshBanners()
  local row = eggWindow.left.banners
  row:destroyChildren()
  for _, banner in ipairs(info.banners) do
    local card = g_ui.createWidget('EggBannerCard', row)
    setArt(card.art, banner.colors)
    setOutfit(card.creature, banner.featured)
    card.title:setText(banner.name)
    card.ends:setText(formatEnds(banner.endsIn))
    local on = banner.id == selected
    card:setOn(on)
    card.ends:setColor(on and '#ffcb05' or '#8a91a3')
    -- os não selecionados ficam apagados para o selecionado se destacar
    card.art:setOpacity(on and 1 or 0.6)
    card.creature:setOpacity(on and 1 or 0.75)
    card.title:setColor(on and '#ffffff' or '#aab1c2')
    -- cantos da arte na cor do painel (o selecionado e o hover são mais claros)
    card.corners:setImageColor(on and '#1d2232' or '#161923')
    card.onHoverChange = function(widget, hovered)
      if not widget:isOn() then
        widget.corners:setImageColor(hovered and '#1a1e2a' or '#161923')
      end
    end
    card.onClick = function() modules.game_eggbanner.selectBanner(banner.id) end
  end
end

local function refreshSelected()
  local banner = currentBanner()
  if not banner then
    return
  end
  local left, right = eggWindow.left, eggWindow.right

  -- garantido
  local pity = state.pity[banner.id] or 0
  local remaining = math.max(0, info.pityMax - pity)
  left.pityCard.pityValue:setText(string.format('%d / %d giros', pity, info.pityMax))
  setBar(left.pityCard.pityBar, pity / math.max(1, info.pityMax))
  left.pityCard.pityHint:setText(remaining <= 1 and 'O próximo giro é Lendário garantido!'
    or string.format('Faltam %d giros para um Lendário garantido', remaining))
  left.pityCard.pityHint:setColor(remaining <= 1 and RARITY.legendary.color or '#8a91a3')

  -- Pokémon do banner
  left.pool:destroyChildren()
  local counts, order = {}, {}
  for _, creature in ipairs(banner.display) do
    local r = RARITY[creature.rarity]
    local slot = g_ui.createWidget('EggPoolSlot', left.pool)
    slot:setImageSource(frameImage(creature.rarity, '84x96'))
    setOutfit(slot.creature, creature)
    slot.name:setText(creature.name)
    slot.rarity:setText(r.label)
    slot.rarity:setColor(r.color)
    slot:setTooltip(string.format('%s (%s)', creature.name, r.name))
    if not counts[creature.rarity] then
      order[#order + 1] = creature.rarity
    end
    counts[creature.rarity] = (counts[creature.rarity] or 0) + 1
  end
  local parts = {}
  for _, rarity in ipairs(order) do
    local n = counts[rarity]
    parts[#parts + 1] = string.format('%d %s', n, n == 1 and SINGULAR[rarity] or PLURAL[rarity])
  end
  left.poolSummary:setText(table.concat(parts, ' · '))

  -- arte do banner
  local hero = right.hero
  setArt(hero.art, banner.colors)
  hero.glow:setImageColor(banner.colors[2])
  setOutfit(hero.creature, banner.featured)
  hero.name:setText(banner.name)
  hero.ends:setText(formatEnds(banner.endsIn))
  local tag = (banner.god and 'GOD BANNER · DESTAQUE: ' or 'EM DESTAQUE: ') .. banner.featured.name:upper()
  setTag(hero.tag, tag, banner.colors[2])

  -- piedade só existe no God Banner
  local best = right.bestCard
  best.pityRow:setVisible(banner.god == true)
  if banner.god then
    local opened = state.godEggs[banner.id] or 0
    best.pityRow.value:setText(string.format('%s / %s', formatNumber(math.min(opened, info.pityGoal)),
                                             formatNumber(info.pityGoal)))
    best.pityRow.value:setColor('#ffcb05')
  end
  left.pityButton:setEnabled(banner.god == true)
  left.pityButton:setTooltip(banner.god and '' or 'A piedade só existe no God Banner')
end

local function refreshState()
  refreshHeader()
  local best = eggWindow.right.bestCard
  if state.best then
    local r = RARITY[state.best.rarity] or RARITY.common
    best.bestFrame:setImageSource(frameImage(state.best.rarity, '72x72'))
    setOutfit(best.bestFrame.creature, state.best)
    best.bestName:setText(state.best.name)
    best.bestTier:setVisible(true)
    setTag(best.bestTier, r.label, r.color, '#1a1c22')
  else
    best.bestFrame:setImageSource(frameImage('empty', '72x72'))
    best.bestFrame.creature:setVisible(false)
    best.bestName:setText('Nenhuma ainda')
    best.bestTier:setVisible(false)
  end
  best.eggsOpened.value:setText(formatNumber(state.eggsOpened))
  refreshSelected()
  updateButtons()
  if modal then
    modules.game_eggbanner.refreshModal(modal)
  end
end

function selectBanner(id)
  if anim or id == selected then
    return
  end
  selected = id
  refreshBanners()
  refreshSelected()
end

local function onInfo(data)
  info = data
  state = data.state
  if not bannerById(selected) then
    selected = info.banners[1] and info.banners[1].id
  end
  local empty = #info.banners == 0
  eggWindow.left:setVisible(not empty)
  eggWindow.right:setVisible(not empty)
  if empty then
    setNotice('Nenhum banner aberto no momento.')
    return
  end
  refreshBanners()
  refreshState()
end

-- ---------- light sweep ----------

local function sweepArt(art, offset)
  local now = (g_clock.millis() + offset) % SWEEP_EVERY
  if now >= SWEEP_TIME then
    art.sweep:setMarginLeft(-art.sweep:getWidth() - 10)
    return
  end
  local width = art.sweep:getWidth()
  local travel = art:getWidth() + width + 20
  art.sweep:setMarginLeft(math.floor(-width - 10 + travel * now / SWEEP_TIME))
end

local function sweepTick()
  if not eggWindow or not eggWindow:isVisible() then
    return
  end
  sweepArt(eggWindow.right.hero.art, 0)
  for _, card in ipairs(eggWindow.left.banners:getChildren()) do
    if card:isOn() then
      sweepArt(card.art, -SWEEP_TIME / 2)
    end
  end
end

local function startSweep()
  if not sweepEvent then
    sweepEvent = cycleEvent(sweepTick, TICK)
  end
end

local function stopSweep()
  removeEvent(sweepEvent)
  sweepEvent = nil
end

-- ---------- tela de giro ----------

local function later(ms, fn)
  if not anim then
    return
  end
  anim.events[#anim.events + 1] = scheduleEvent(function()
    if anim then
      fn()
    end
  end, math.max(0, ms))
end

local function cancelEvents()
  if not anim then
    return
  end
  for _, event in ipairs(anim.events) do
    removeEvent(event)
  end
  anim.events = {}
end

local function flashScreen(color, alpha)
  local flash = eggWindow.spin.flash
  flash:setImageColor(color)
  flash:setOpacity(alpha)
  for i = 1, 8 do
    later(i * 40, function() flash:setOpacity(alpha * (1 - i / 8)) end)
  end
end

local function setMessage(text, color, hint)
  local spin = eggWindow.spin
  spin.message:setText(text or '')
  spin.message:setColor(color or '#f1f3f8')
  spin.hint:setText(hint or '')
end

local function spinTick()
  if not anim then
    return
  end
  local spin = eggWindow.spin
  anim.angle = (anim.angle + 0.5) % 360
  if spin.rays:isVisible() then
    spin.rays:setRotation(anim.angle)
  end
  if spin.clock:isVisible() then
    spin.clock:setRotation(-anim.angle * 8)
  end
  if anim.shaking and not anim.shaking:isDestroyed() then
    anim.shakeStep = (anim.shakeStep or 0) + 1
    anim.shaking:setRotation(anim.shakeStep % 4 < 2 and -14 or 14)
  end
end

local function resetStage()
  local spin = eggWindow.spin
  spin.rays:hide()
  spin.egg:hide()
  spin.eggGlow:hide()
  spin.clock:hide()
  spin.celebi:hide()
  spin.tint:hide()
  spin.grid:setOpacity(1)
end

-- monta o grid com as pokébolas fechadas; cascade = ms entre uma e outra aparecer (0 = todas de uma vez)
local function showBalls(list, cascade)
  local grid = eggWindow.spin.grid
  grid:destroyChildren()
  grid:setOpacity(1)
  local single = #list == 1
  grid:setWidth(single and 120 or 664)
  grid:setHeight(single and 150 or 316)
  grid:getLayout():setNumColumns(single and 1 or 5)
  local slots = {}
  for i, entry in ipairs(list) do
    local r = RARITY[entry.rarity]
    local slot = g_ui.createWidget('EggSpinSlot', grid)
    slot.ball:setImageSource(IMAGES .. 'ball_' .. r.ball)
    slot.glow:setImageColor(r.color)
    slot.glow:setOpacity(0.35)
    slot.name:setText('') -- a pokébola aparece sem nome; o nome do Pokémon entra ao revelar
    slot.rarity:setText('')
    slots[i] = slot
    if cascade > 0 then
      slot:setOpacity(0)
      later(i * cascade, function() slot:setOpacity(1) end)
    end
  end
  return slots
end

local GLOW_SIZE = 90      -- brilho em volta da pokébola fechada
local GLOW_BURST = 170    -- tamanho do brilho no auge, quando a pokébola some

local function setGlow(slot, size, opacity)
  slot.glow:setSize({width = size, height = size})
  slot.glow:setOpacity(opacity)
end

local function revealSlot(slot, entry, grow)
  local r = RARITY[entry.rarity]
  slot.ball:hide()
  slot.ball:setOpacity(1)
  setGlow(slot, GLOW_SIZE, 0.5)
  setOutfit(slot.creature, entry)
  slot.name:setText(entry.name)
  slot.name:setColor('#f1f3f8')
  slot.rarity:setText(entry.shiny and (r.label .. ' · BRILHANTE') or r.label)
  slot.rarity:setColor(r.color)
  slot:setTooltip(string.format('%s · Nv. %d\n%s (%s)', entry.name, entry.level or 0, r.name,
                                deliveryText(entry.delivered)))
  slot.revealed = true
  if grow and grow > 0 then
    -- o Pokémon cresce de 60% até o tamanho normal enquanto o brilho volta ao tamanho de antes
    local steps = math.max(1, math.floor(grow / TICK))
    setGlow(slot, GLOW_BURST, 1)
    for i = 0, steps do
      later(i * TICK, function()
        local t = i / steps
        local size = math.floor(64 * (0.6 + 0.4 * t))
        slot.creature:setSize({width = size, height = size})
        slot.creature:setMarginTop(22 + math.floor((64 - size) / 2))
        centerCreature(slot.creature)
        setGlow(slot, math.floor(GLOW_BURST - (GLOW_BURST - GLOW_SIZE) * t), 1 - 0.5 * t)
      end)
    end
  end
end

local function bestRarity(results)
  local best = 'common'
  for _, entry in ipairs(results) do
    if RARITY_ORDER[entry.rarity] > RARITY_ORDER[best] then
      best = entry.rarity
    end
  end
  return best
end

local function finishSpin()
  if not anim or anim.done then
    return
  end
  cancelEvents()
  anim.shaking = nil
  anim.done = true
  local data = anim.data
  local spin = eggWindow.spin
  resetStage()
  spin.flash:setOpacity(0)
  if not anim.slots or #anim.slots ~= #data.results or anim.celebiPhase then
    anim.slots = showBalls(data.results, 0)
  end
  for i, slot in ipairs(anim.slots) do
    slot.ball:setRotation(0)
    if not slot.revealed then
      revealSlot(slot, data.results[i])
    end
  end
  spin.skipButton:hide()

  local best = bestRarity(data.results)
  local stored, lost = 0, 0
  for _, entry in ipairs(data.results) do
    if entry.delivered == 'depot' or entry.delivered == 'inbox' then
      stored = stored + 1
    elseif entry.delivered == 'lost' then
      lost = lost + 1
    end
  end
  local hint = '+' .. pointsText(data.points or 0) .. ' de egg'
  if data.celebi then
    hint = 'Celebi voltou no tempo!  ·  ' .. hint
  end
  if stored > 0 then
    hint = hint .. string.format('  ·  %d enviado(s) ao depot (mochila cheia)', stored)
  end
  if lost > 0 then
    setMessage(string.format('Sem espaço: %d não foram entregues!', lost), '#ff5a5a', hint)
  elseif RARITY_ORDER[best] >= RARITY_ORDER.epic then
    setMessage(RARITY[best].label .. '!', RARITY[best].color, hint)
  else
    setMessage('', nil, hint)
  end

  local count = #data.results
  local actions = spin.actions
  spin.backButton:setText('Voltar ao banner')
  spin.backButton:show()
  actions.again:setText(string.format('Girar %dx novamente', count))
  actions.again.cost:setText(eggsText(count))
  actions.again:setEnabled(state and (state.free or (state.eggs or 0) >= count) or false)
  actions:show()
end

local function revealNext(i)
  local data = anim.data
  local spin = eggWindow.spin
  if i > #data.results then
    finishSpin()
    return
  end
  local T = anim.timing
  local entry = data.results[i]
  local r = RARITY[entry.rarity]
  local slot = anim.slots[i]
  if i == 1 then
    setMessage('') -- tira o "Celebi trouxe uma nova lista!" quando a revelação começa
  end

  local shake = T.shake + (anim.fast and 0 or r.pause)
  anim.shaking = shake > 0 and slot.ball or nil
  anim.shakeStep = 0
  later(shake, function()
    anim.shaking = nil
    slot.ball:setRotation(0)
    -- em vez de abrir: o brilho na cor da raridade cresce e a pokébola some dentro dele
    local steps = math.max(1, math.floor(T.open / TICK))
    for k = 1, steps do
      later(k * TICK, function()
        local t = k / steps
        setGlow(slot, math.floor(GLOW_SIZE + (GLOW_BURST - GLOW_SIZE) * t), 0.35 + 0.65 * t)
        slot.ball:setOpacity(1 - t)
      end)
    end
    if entry.rarity == 'mythic' then
      flashScreen('#ff6fa8', 0.55)
    elseif entry.rarity == 'legendary' then
      flashScreen('#ffd27a', 0.4)
    end
    later(T.open, function()
      revealSlot(slot, entry, T.grow)
      later(T.grow + T.gap, function() revealNext(i + 1) end)
    end)
  end)
end

-- ---------- pokébolas puxadas pelo Celebi ----------

local BALL_SIZE, BALL_TOP = 96, 14 -- tamanho e margem de cima da pokébola no slot (EggSpinSlot)
local PUSH_STAGGER = 25            -- ms entre uma pokébola nova e a próxima saírem do centro

-- desenha a pokébola do slot deslocada (dx, dy) do lugar dela, encolhida em size e com opacidade alpha
local function placeBall(slot, dx, dy, size, alpha, rotation)
  slot.ball:setSize({width = size, height = size})
  slot.ball:setMarginLeft(math.floor(dx + 0.5))
  slot.ball:setMarginTop(BALL_TOP + math.floor(dy + (BALL_SIZE - size) / 2 + 0.5))
  slot.ball:setOpacity(alpha)
  slot.ball:setRotation(rotation or 0)
end

-- vetor do centro da pokébola do slot até o centro do grid
local function towardCenter(slot)
  local grid, rect = eggWindow.spin.grid:getRect(), slot:getRect()
  return grid.x + grid.width / 2 - (rect.x + rect.width / 2), grid.y + grid.height / 2 - (rect.y + BALL_TOP + BALL_SIZE / 2)
end

-- as pokébolas giram e são puxadas para o centro, encolhendo e sumindo (duration ms)
local function pullBallsIn(slots, duration)
  local vectors = {}
  for i, slot in ipairs(slots) do
    vectors[i] = {towardCenter(slot)}
  end
  local steps = math.max(1, math.floor(duration / TICK))
  for k = 1, steps do
    later(k * TICK, function()
      local e = (k / steps) ^ 2 -- acelera no fim, como sendo sugada
      for i, slot in ipairs(slots) do
        placeBall(slot, vectors[i][1] * e, vectors[i][2] * e, math.floor(BALL_SIZE * (1 - 0.75 * e)), 1 - e, 540 * e)
        slot.glow:setOpacity(0.35 * (1 - e))
      end
    end)
  end
  return vectors
end

-- as pokébolas novas saem do centro e vão para o lugar delas, uma logo depois da outra
local function pushBallsOut(slots, vectors, duration)
  for i, slot in ipairs(slots) do
    local v = vectors[i] or vectors[#vectors] or {0, 0}
    placeBall(slot, v[1], v[2], math.floor(BALL_SIZE * 0.25), 0, 0)
    slot.glow:setOpacity(0)
    local steps = math.max(1, math.floor(duration / TICK))
    for k = 1, steps do
      later((i - 1) * PUSH_STAGGER + k * TICK, function()
        local e = 1 - (1 - k / steps) ^ 2 -- desacelera chegando no lugar
        local back = 1 - e
        placeBall(slot, v[1] * back, v[2] * back, math.floor(BALL_SIZE * (0.25 + 0.75 * e)), e, -360 * back)
        slot.glow:setOpacity(0.35 * e)
      end)
    end
  end
end

local function startSpin(data)
  local spin = eggWindow.spin
  local banner = bannerById(data.banner) or currentBanner()
  modules.game_eggbanner.closeModal()
  anim = {data = data, events = {}, angle = 0, fast = fast, timing = fast and TIMING.fast or TIMING.normal}
  local T = anim.timing
  local best = bestRarity(data.results)

  spin:show()
  spin:raise()
  spin.title:setText(string.format('Girando %dx · %s', #data.results, banner and banner.name or ''))
  spin.skipButton:setText('Pular animação')
  spin.skipButton:show()
  spin.backButton:hide()
  spin.actions:hide()
  spin.flash:setOpacity(0)
  spin.backGlow:setImageColor(banner and banner.colors[1] or '#2a1650')
  spin.grid:destroyChildren()
  resetStage()
  setMessage('')
  anim.ticker = cycleEvent(spinTick, TICK)

  local t = 0
  if not anim.fast then
    spin.rays:show()
    spin.eggGlow:show()
    spin.eggGlow:setImageColor(RARITY[best].color)
    spin.egg:setImageSource(IMAGES .. 'egg')
    spin.egg:show()
    setMessage('Chocando o egg...', '#f1f3f8', 'Use "Pular animação" para ver tudo de uma vez')
    later(T.crack, function() spin.egg:setImageSource(IMAGES .. 'egg_crack') end)
    later(T.egg, function()
      flashScreen('#ffffff', 0.9)
      resetStage()
    end)
    t = T.egg
  end

  local balls = function(list, message, color)
    anim.slots = showBalls(list, T.cascade)
    setMessage(message, color)
  end

  if data.celebi then
    -- primeira lista (tudo Poké Ball), Celebi aparece, volta no tempo e traz a lista nova
    later(t, function()
      anim.celebiPhase = true
      balls(data.celebi)
    end)
    t = t + T.cascade * #data.celebi + T.settle
    later(t, function()
      spin.grid:setOpacity(0.3)
      spin.tint:show()
      local celebi
      for _, creature in ipairs(info.pityMythics or {}) do
        if creature.species == 'celebi' then
          celebi = creature
        end
      end
      setOutfit(spin.celebi.creature, celebi)
      spin.celebi:show()
      setMessage('Celebi apareceu!', CELEBI_GREEN, 'Todas as pokébolas eram Poké Ball... ele vai voltar no tempo!')
    end)
    t = t + T.celebi
    later(t, function()
      spin.clock:show()
      spin.grid:setOpacity(1)
      setMessage('Voltando no tempo...', CELEBI_GREEN, 'Celebi está trazendo uma nova lista de pokébolas')
      -- as pokébolas são sugadas para o centro em 70% do tempo; no resto só o relógio gira
      anim.vectors = pullBallsIn(anim.slots, T.rewind * 0.7)
    end)
    t = t + T.rewind
    later(t, function()
      anim.celebiPhase = false
      resetStage()
      anim.slots = showBalls(data.results, 0)
      setMessage('Celebi trouxe uma nova lista!', CELEBI_GREEN)
      pushBallsOut(anim.slots, anim.vectors or {}, T.push)
    end)
    t = t + T.push + PUSH_STAGGER * #data.results
  else
    later(t, function() balls(data.results) end)
    t = t + T.cascade * #data.results
  end
  t = t + T.settle
  later(t, function() revealNext(1) end)
end

function skip()
  finishSpin()
end

function closeSpin()
  if not anim then
    eggWindow.spin:hide()
    return
  end
  finishSpin()
  removeEvent(anim.ticker)
  cancelEvents()
  anim = nil
  eggWindow.spin:hide()
  eggWindow.spin.grid:destroyChildren()
  updateButtons()
end

function pullAgain()
  local count = anim and #anim.data.results or 1
  closeSpin()
  pull(count)
end

function pull(count)
  if waiting or anim or not info or not selected then
    return
  end
  if not state.free and (state.eggs or 0) < count then
    setNotice(string.format('Você precisa de %s na mochila.', eggsText(count)))
    return
  end
  waiting = true
  setNotice()
  updateButtons()
  if not sendAction('pull', {banner = selected, count = count}) then
    waiting = false
    updateButtons()
    return
  end
  -- sem resposta do servidor: libera os botões de novo
  removeEvent(waitEvent)
  waitEvent = scheduleEvent(function()
    if waiting then
      waiting = false
      updateButtons()
      setNotice('O servidor não respondeu. Tente de novo.')
    end
  end, WAIT_TIMEOUT)
end

-- ---------- modais ----------

local MODAL_BODY = {shop = 'EggShopBody', details = 'EggDetailsBody', pity = 'EggPityBody'}

local function shopBuy(species)
  sendAction('buy', {banner = selected, species = species})
end

local function refreshShop(m)
  local banner = currentBanner()
  local c = m.content
  m.header.title:setText('Loja de pontos')
  m.header.subtitle:setText('Troque seus pontos de egg por um Pokémon do ' .. banner.name)
  c.balance.caption:setText('Seus pontos')
  c.balance.value:setText(formatNumber(state.points))
  c.balance.hint:setText(string.format('+%s por egg aberto', pointsText(info.pointsPerEgg)))
  local bought = state.bought[banner.id]
  c.items:destroyChildren()
  for _, item in ipairs(banner.shop) do
    local r = RARITY[item.rarity]
    local w = g_ui.createWidget('EggShopItem', c.items)
    w:setImageSource(frameImage(item.rarity, '160x168'))
    setOutfit(w.creature, item)
    w.name:setText(item.name)
    w.rarity:setText(r.label)
    w.rarity:setColor(r.color)
    w.price.value:setText(formatNumber(item.price))
    w.price:setWidth(16 + w.price.value:getTextSize().width)
    local affordable = state.points >= item.price
    w.redeem:setVisible(bought or affordable)
    w.progress:setVisible(not bought and not affordable)
    w.missing:setVisible(not bought and not affordable)
    if bought then
      w.redeem:setText('Já resgatado')
      w.redeem:setEnabled(false)
    elseif affordable then
      w.redeem:setText('Resgatar')
      w.redeem.onClick = function() shopBuy(item.species) end
    else
      setBar(w.progress, state.points / item.price)
      w.missing:setText('Faltam ' .. formatNumber(item.price - state.points))
    end
  end
  if not m.keepNote then
    c.note:setText('Limite de 1 resgate por banner. Os pontos valem em todos os banners.')
    c.note:setColor('#6f7689')
  end
end

local function refreshDetails(m)
  local banner = currentBanner()
  local c = m.content
  m.header.title:setText('Como funciona')
  m.header.subtitle:setText('Taxas e regras do ' .. banner.name)
  c.ratesTitle:setText('Taxas de drop')
  c.rates:destroyChildren()
  for _, rate in ipairs(banner.rates) do
    local r = RARITY[rate.id]
    local row = g_ui.createWidget('EggRateRow', c.rates)
    row.ball:setImageSource(IMAGES .. 'ball_' .. r.ball)
    row.name:setText(string.format('%s · %s', r.ballName, r.name))
    row.name:setColor(r.color)
    row.species:setText(table.concat(rate.species, ', '))
    row.chance:setText(formatChance(rate.chance))
  end
  c.rulesTitle:setText('Regras')
  local rules = {
    string.format('• Cada giro usa 1 egg da mochila e dá +%s de egg.', pointsText(info.pointsPerEgg)),
    string.format('• Garantido: um Lendário ou melhor em até %d giros neste banner.', info.pityMax),
    '• Celebi: se os 10 de um giro x10 forem Poké Ball, ele volta no tempo e sorteia outra lista.',
  }
  if banner.god then
    rules[#rules + 1] = string.format('• Piedade (God Banner): a cada %s eggs abertos aqui você tenta a sorte (%d%%) '
      .. 'por um mítico.', formatNumber(info.pityGoal), info.pityChance)
  end
  rules[#rules + 1] = '• Loja de pontos: troque pontos por um Pokémon do banner (1 por banner).'
  rules[#rules + 1] = '• Os Pokémon chegam numa esfera na mochila; com ela cheia, vão para o depot.'
  c.rules:setText(table.concat(rules, '\n'))
  c.ok:setText('Entendi')
end

local function refreshPity(m)
  local c = m.content
  local banner = currentBanner()
  local opened, goal = state.godEggs[banner.id] or 0, info.pityGoal
  m.header.title:setText('Piedade')
  m.header.subtitle:setText('Bata a meta do ' .. banner.name .. ' e concorra a um Pokémon mítico')
  c.intro:setText(string.format('A cada %s eggs abertos neste God Banner você pode tentar a sorte: %d%% de chance '
    .. 'de ganhar um destes míticos.', formatNumber(goal), info.pityChance))
  c.goal.title:setText('Meta')
  c.goal.value:setText(string.format('%s / %s eggs', formatNumber(math.min(opened, goal)), formatNumber(goal)))
  setBar(c.goal.bar, opened / math.max(1, goal))
  c.mythics:destroyChildren()
  local count = #info.pityMythics
  for _, creature in ipairs(info.pityMythics) do
    local card = g_ui.createWidget('EggMythicCard', c.mythics)
    setOutfit(card.creature, creature)
    card.name:setText(creature.name)
    card.chance:setText(formatChance(info.pityChance / math.max(1, count)))
  end
  c.mythics:setWidth(count * 120 + math.max(0, count - 1) * 16)
  c.note:setText('A meta reinicia depois de cada tentativa.')
  local ready = opened >= goal
  c.claim:setText('Tentar a sorte')
  c.claim.cost:setText(ready and 'Meta batida!' or string.format('Faltam %s eggs', formatNumber(goal - opened)))
  c.claim:setEnabled(ready)
  if not m.keepResult then
    c.result:setText('')
  end
end

function refreshModal(name)
  local m = eggWindow.overlay[name]
  if not m or not m.content or not info or not currentBanner() then
    return
  end
  if name == 'shop' then
    refreshShop(m)
  elseif name == 'details' then
    refreshDetails(m)
  elseif name == 'pity' then
    refreshPity(m)
  end
end

function openModal(name)
  if not info or anim or not currentBanner() then
    return
  end
  if name == 'pity' and not currentBanner().god then
    return
  end
  local overlay = eggWindow.overlay
  for id in pairs(MODAL_BODY) do
    overlay[id]:hide()
    overlay[id].keepNote = nil
    overlay[id].keepResult = nil
  end
  local m = overlay[name]
  if not m.content then
    m.content = g_ui.createWidget(MODAL_BODY[name], m.body)
    m.header.close.onClick = function() modules.game_eggbanner.closeModal() end
  end
  overlay:show()
  overlay:raise()
  m:show()
  modal = name
  refreshModal(name)
end

function closeModal()
  if not eggWindow then
    return
  end
  eggWindow.overlay:hide()
  modal = nil
end

function claimPity()
  sendAction('pity', {banner = selected})
end

-- ---------- respostas do servidor ----------

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not eggWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    onInfo(data)
  elseif data.action == 'result' then
    waiting = false
    removeEvent(waitEvent)
    state = data.state
    refreshState()
    startSpin(data)
    updateButtons()
  elseif data.action == 'bought' then
    state = data.state
    local r = data.reward
    local m = eggWindow.overlay.shop
    refreshState()
    if m.content then
      m.content.note:setText(string.format('Você resgatou %s! Entregue %s.', r.name, deliveryText(r.delivered)))
      m.content.note:setColor('#4ec9a0')
      m.keepNote = true
    end
  elseif data.action == 'pity' then
    state = data.state
    local m = eggWindow.overlay.pity
    m.keepResult = true
    refreshState()
    if m.content then
      if data.won then
        m.content.result:setText(string.format('Você ganhou %s!', data.reward.name))
        m.content.result:setColor(RARITY.mythic.color)
      else
        m.content.result:setText('Não foi desta vez. A meta recomeçou.')
        m.content.result:setColor('#aab1c2')
      end
    end
  elseif data.action == 'error' then
    waiting = false
    removeEvent(waitEvent)
    updateButtons()
    if modal == 'shop' and eggWindow.overlay.shop.content then
      eggWindow.overlay.shop.content.note:setText(data.message)
      eggWindow.overlay.shop.content.note:setColor('#ff6b6b')
      eggWindow.overlay.shop.keepNote = true
    elseif modal == 'pity' and eggWindow.overlay.pity.content then
      eggWindow.overlay.pity.content.result:setText(data.message)
      eggWindow.overlay.pity.content.result:setColor('#ff6b6b')
      eggWindow.overlay.pity.keepResult = true
    else
      setNotice(data.message)
    end
  end
end

-- ---------- ciclo de vida ----------

local function applyStaticTexts()
  local header = eggWindow.header
  header.title:setText('Egg Banner')
  header.subtitle:setText('Choque eggs e encontre Pokémon raros')
  header.infoButton:setTooltip('Como funciona')
  header.closeButton:setTooltip('Fechar')
  local left = eggWindow.left
  left.pityCard.pityTitle:setText('Garantido do banner')
  left.poolTitle:setText('Pokémon disponíveis')
  left.shopButton:setText('Loja de pontos')
  left.detailsButton:setText('Como funciona')
  left.pityButton:setText('Piedade')
  left.pullOne:setText('Girar 1x')
  left.pullOne.cost:setText('1 egg')
  left.pullTen:setText('Girar 10x')
  left.pullTen.cost:setText('10 eggs')
  left.pullTen.cost:setColor('#6b3d00')
  local right = eggWindow.right
  right.fastCard.fastTitle:setText('Giro rápido')
  right.fastCard.fastHint:setText('Pula a animação de abertura')
  right.bestCard.bestTitle:setText('MELHOR TIRADA RECENTE')
  right.bestCard.eggsOpened.label:setText('Eggs abertos')
  right.bestCard.pityRow.label:setText('Piedade')
  eggWindow.spin.actions.again.cost:setColor('#6b3d00')
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  eggWindow = g_ui.displayUI('eggbanner')
  eggWindow:hide()
  applyStaticTexts()

  fast = g_settings.getBoolean(FAST_SETTING, false)
  local switch = eggWindow.right.fastCard.fastSwitch
  switch:setChecked(fast)
  switch.onCheckChange = function(widget, checked)
    fast = checked
    g_settings.set(FAST_SETTING, checked)
  end
  updateButtons()

  eggButton = modules.client_topmenu.addRightGameToggleButton('eggBannerButton', tr('Egg Banner'),
    '/images/topbuttons/eggbanner', toggle, false, 10)
  eggButton:setOn(false)

  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
end

function terminate()
  disconnect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  removeEvent(noticeEvent)
  removeEvent(waitEvent)
  stopSweep()
  if anim then
    removeEvent(anim.ticker)
    cancelEvents()
    anim = nil
  end
  if eggButton then
    eggButton:destroy()
    eggButton = nil
  end
  if eggWindow then
    eggWindow:destroy()
    eggWindow = nil
  end
end

function onGameStart()
  info = nil
  state = nil
  waiting = false
end

function toggle()
  if eggWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  eggWindow:show()
  eggWindow:raise()
  eggWindow:focus()
  eggButton:setOn(true)
  startSweep()
  setNotice()
  if not sendAction('open') then
    setNotice('Servidor sem suporte ao Egg Banner (extended opcode).')
  end
end

function hide()
  if not eggWindow then
    return
  end
  -- fechar no meio da animação: os Pokémon já foram entregues
  closeSpin()
  closeModal()
  stopSweep()
  eggWindow:hide()
  if eggButton then
    eggButton:setOn(false)
  end
end

function onEscape()
  if eggWindow.overlay:isVisible() then
    closeModal()
  elseif eggWindow.spin:isVisible() then
    if anim and not anim.done then
      skip()
    else
      closeSpin()
    end
  else
    hide()
  end
end
