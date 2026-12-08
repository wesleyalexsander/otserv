-- Battle Pass: só interface. XP, níveis, missões, compra do premium e entrega das recompensas são decididos pelo
-- servidor (server/data/scripts/creaturescripts/battlepass.lua), que responde pelo mesmo opcode.
local OPCODE = 214
local IMAGES = '/images/game/battlepass/'
local WAIT_TIMEOUT = 5000

-- ícone e cor de cada tipo de missão (a recompensa em coins usa a moeda colorida, sem tingir)
local MISSION_STYLE = {
  kill = {glyph = IMAGES .. 'icon_sword', color = '#ff6b6b'},
  capture = {glyph = IMAGES .. 'icon_ball', color = '#4aa3ff'},
  egg = {glyph = IMAGES .. 'icon_egg', color = '#c07bff'},
  donate = {glyph = IMAGES .. 'coin_small', color = '#ffcb05', raw = true},
}

battlePassWindow = nil
local bpButton = nil
local info = nil
local tab = 'rewards'
local waiting = false
local waitEvent = nil
local noticeEvent = nil
local clockEvent = nil
local sweepEvent = nil
local received = 0 -- g_clock.millis() da última info: os relógios descontam o tempo desde então

-- ---------- utilidades ----------

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

local function formatNumber(value)
  local s = tostring(math.floor(value or 0)):reverse():gsub('(%d%d%d)', '%1.'):reverse()
  return (s:gsub('^%.', ''))
end

-- 17d 16h 01m / 5h 03m / 12m
local function formatTime(seconds)
  seconds = math.max(0, seconds)
  local days = math.floor(seconds / 86400)
  local hours = math.floor(seconds % 86400 / 3600)
  local minutes = math.floor(seconds % 3600 / 60)
  if days > 0 then
    return string.format('%dd %02dh %02dm', days, hours, minutes)
  elseif hours > 0 then
    return string.format('%dh %02dm', hours, minutes)
  end
  return string.format('%dm', minutes)
end

local function elapsed()
  return math.floor((g_clock.millis() - received) / 1000)
end

-- o onGeometryChange também dispara quando a janela só muda de lugar (arrastar): sem largura/progresso novos,
-- não refaz o preenchimento (com várias barras, refazer a cada passo do arrasto deixava o arrasto travando)
local function fillBar(bar)
  local width = bar:getWidth()
  local ratio = bar.ratio or 0
  if bar.filledWidth == width and bar.filledRatio == ratio then
    return
  end
  bar.filledWidth, bar.filledRatio = width, ratio
  bar.fill:setWidth(ratio > 0 and width > 0 and math.min(width, math.max(8, math.floor(width * ratio))) or 0)
end

-- a largura da barra pode mudar depois (o texto do lado, como "Completa", empurra a âncora), então o
-- preenchimento é refeito a cada mudança de tamanho, não só quando o progresso chega
local function setBar(bar, ratio)
  bar.ratio = math.max(0, math.min(1, ratio))
  if not bar.onGeometryChange then
    bar.onGeometryChange = fillBar
  end
  fillBar(bar)
end

local function setTimeChip(chip, text)
  chip.text:setText(text)
  chip:setWidth(10 + 14 + 6 + chip.text:getTextSize().width + 12)
end

local function setNotice(text, color)
  removeEvent(noticeEvent)
  local notice = battlePassWindow.content.notice
  notice:setText(text or '')
  notice:setColor(color or '#ff6b6b')
  if text then
    noticeEvent = scheduleEvent(function() notice:setText('') end, 5000)
  end
end

local function setWaiting(value)
  waiting = value
  removeEvent(waitEvent)
  if value then
    waitEvent = scheduleEvent(function()
      waiting = false
    end, WAIT_TIMEOUT)
  end
end

-- ---------- banner ----------

-- contorno preto em textos sobre a arte: a fonte TTF do client não tem contorno (só sombra de 1px para um lado),
-- então 8 cópias pretas deslocadas 1px em volta ficam atrás do texto
local OUTLINE = {{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1}}

local function addOutline(label)
  label.outline = {}
  for _, d in ipairs(OUTLINE) do
    local copy = g_ui.createWidget('Label', label:getParent())
    copy:setFont(label:getFont())
    copy:setColor('#000000')
    copy:setTextAutoResize(true)
    copy:setPhantom(true)
    copy:addAnchor(AnchorLeft, label:getId(), AnchorLeft)
    copy:addAnchor(AnchorTop, label:getId(), AnchorTop)
    copy:setMarginLeft(d[1])
    copy:setMarginTop(d[2])
    table.insert(label.outline, copy)
  end
  label:raise()
end

local function setOutlined(label, text)
  label:setText(text)
  for _, copy in ipairs(label.outline or {}) do
    copy:setText(text)
  end
end


local function refreshClocks()
  if not info then
    return
  end
  setTimeChip(battlePassWindow.seasonTime, 'Fim da temporada: ' .. formatTime(info.season.endsIn - elapsed()))
  setTimeChip(battlePassWindow.content.missions.daily.timer, formatTime(info.dailyEndsIn - elapsed()))
end

local function refreshBanner()
  local w = battlePassWindow
  -- o banner faz o papel do título da janela
  setOutlined(w.seasonTag, 'BATTLE PASS · ' .. info.season.tag)
  setOutlined(w.seasonName, info.season.name)
  w.levelBadge.fill:setText(tostring(info.level))
  if info.level >= info.maxLevel then
    setOutlined(w.xpText, 'Nível máximo')
    setOutlined(w.levelText, '')
    setBar(w.xpBar, 1)
  else
    local current = info.xp % info.xpPerLevel
    setOutlined(w.xpText, string.format('%d / %d XP', current, info.xpPerLevel))
    setOutlined(w.levelText, 'Nível ' .. (info.level + 1))
    setBar(w.xpBar, current / info.xpPerLevel)
  end
  refreshClocks()
end

-- ---------- recompensas ----------

local function tierById(id)
  for _, tier in ipairs(info and info.tiers or {}) do
    if tier.id == id then
      return tier
    end
  end
  return nil
end

local function canClaim(level, track, entry)
  if level > info.level then
    return false
  end
  if track == 'premium' then
    return info.premium and not entry.premiumClaimed
  end
  return not entry.freeClaimed
end

local function setSlot(slot, level, track, entry)
  local reward = entry[track]
  local claimed = track == 'free' and entry.freeClaimed or track == 'premium' and entry.premiumClaimed
  local available = canClaim(level, track, entry)
  local locked = not claimed and not available

  if reward.kind == 'coins' then
    slot.item:hide()
    slot.coin:show()
  else
    slot.coin:hide()
    slot.item:show()
    slot.item:setItemId(reward.clientId)
  end
  slot.count:setText('x' .. formatNumber(reward.count))
  slot.name:setText(reward.name)

  slot:setOn(available)
  slot:setOpacity(locked and 0.55 or 1)
  slot.name:setColor(available and '#ffcb05' or '#d5d9e3')
  if claimed then
    slot.status:setImageSource(IMAGES .. 'icon_check')
    slot.status:setImageColor('#4ec9a0')
  elseif locked then
    slot.status:setImageSource(IMAGES .. 'icon_lock')
    slot.status:setImageColor('#aab1c2')
  else
    slot.status:setImageSource('')
  end
  slot.status:setVisible(claimed or locked)

  local tooltip = string.format('%sx %s', formatNumber(reward.count), reward.name)
  if available then
    tooltip = tooltip .. '\nClique para coletar'
  elseif claimed then
    tooltip = tooltip .. '\nJá coletado'
  elseif track == 'premium' and not info.premium then
    tooltip = tooltip .. '\nDo Passe Premium'
  else
    tooltip = tooltip .. string.format('\nLibera no nível %d', level)
  end
  slot:setTooltip(tooltip)
  slot:setPhantom(false)
  slot.onClick = available and function()
    if not waiting and sendAction('claim', {level = level, track = track}) then
      setWaiting(true)
    end
  end or nil
end

local function refreshRewards()
  local page = battlePassWindow.content.rewards
  local track = page.track
  local first = #track:getChildren() == 0
  if first then
    for i = 1, #info.levels do
      g_ui.createWidget('BpLevelColumn', track)
    end
  end
  for i, entry in ipairs(info.levels) do
    local column = track:getChildByIndex(i)
    setSlot(column.free, i, 'free', entry)
    setSlot(column.premium, i, 'premium', entry)
    local reached = i <= info.level
    column.marker.fill:setText(tostring(i))
    -- hexágono acima do nível atual abre a compra de níveis até ele (servidor sem levelPrice não vende níveis)
    local buyable = i > info.level and info.levelPrice ~= nil
    column.marker:setPhantom(not buyable)
    column.marker:setTooltip(buyable and string.format('Comprar até o nível %d', i) or '')
    column.marker.onClick = buyable and function() modules.game_battlepass.openBuyLevels(i) end or nil
    column.marker.fill:setImageColor(reached and '#4aa3ff' or '#2c3242')
    column.marker.fill:setColor(reached and '#ffffff' or '#8a91a3')
    -- a linha liga os hexágonos: começa no primeiro e termina no último; dourada até o nível atual
    column.railLeft:setVisible(i > 1)
    column.railRight:setVisible(i < #info.levels)
    column.railLeft:setBackgroundColor(reached and '#4aa3ff' or '#232838')
    column.railRight:setBackgroundColor(i + 1 <= info.level and '#4aa3ff' or '#232838')
  end

  local pending = false
  for i, entry in ipairs(info.levels) do
    pending = pending or canClaim(i, 'free', entry) or canClaim(i, 'premium', entry)
  end
  local free = page.freeCard
  free.action:setText('Coletar tudo')
  free.action:setEnabled(pending)

  -- card premium: Comprar (sem passe), Melhorar (Elite -> Elite+) ou Presentear (já tem o melhor); o botão de presente
  -- ao lado some quando o botão principal já é o Presentear
  local premium = page.premiumCard
  local owned = tierById(info.premiumTier)
  local best = info.tiers[#info.tiers]
  if owned then
    premium.title:setText('PASSE ' .. owned.name:upper())
    premium.priceRow.price:setText('Ativo')
    premium.priceRow.price:setColor('#1d6b43')
    premium.priceRow.coin:hide()
    premium.priceRow.price:setMarginLeft(0)
  else
    premium.title:setText('PASSE PREMIUM')
    premium.priceRow.price:setText('')
    premium.priceRow.coin:hide()
  end
  local hasBest = owned and owned.id == best.id
  premium.gift:setVisible(not hasBest)
  premium.action:setStyle(hasBest and 'BpButton' or 'BpButton76')
  premium.action:setMarginRight(hasBest and 0 or 16)
  if hasBest then
    premium.action:setText('Presentear')
    premium.action:setTooltip('Dar o Passe Premium para outro personagem')
    premium.action.onClick = function() modules.game_battlepass.openPremium('gift') end
  else
    premium.action:setText(owned and 'Melhorar' or 'Comprar')
    premium.action:setTooltip(owned and ('Melhorar para o ' .. best.name) or 'Escolher o Passe Premium')
    premium.action.onClick = function() modules.game_battlepass.openPremium('buy') end
  end
  premium.gift:setTooltip('Dar o Passe Premium de presente')

  -- na primeira abertura, rola até o primeiro nível com algo para coletar (ou o nível atual)
  if first then
    local target = info.level
    for i, entry in ipairs(info.levels) do
      if canClaim(i, 'free', entry) or canClaim(i, 'premium', entry) then
        target = i
        break
      end
    end
    addEvent(function()
      if battlePassWindow then
        page.trackScroll:setValue((target - 1) * 110)
      end
    end)
  end
end

-- ---------- missões ----------

local function setMission(row, mission, locked)
  local style = MISSION_STYLE[mission.type] or MISSION_STYLE.kill
  row.tile:setImageColor(style.color .. '33')
  row.glyph:setImageSource(style.glyph)
  row.glyph:setImageColor(style.raw and '#ffffff' or style.color)
  row.glyph:setSize(style.raw and {width = 16, height = 16} or {width = 18, height = 18})

  for _, id in ipairs({'text', 'xp', 'bar', 'progress'}) do
    row[id]:setVisible(not locked)
  end
  row.lock:setVisible(locked)
  row.lockText:setVisible(locked)
  if locked then
    row.lockText:setText('Libere com o Passe Premium')
    row:setOpacity(0.7)
    row:setTooltip(mission.text)
    return
  end
  row:setOpacity(1)
  row:setTooltip('')
  row.text:setText(mission.text)
  row.xp:setText('+' .. mission.xp .. ' XP')
  row.xp:setWidth(row.xp:getTextSize().width + 16)
  local done = mission.progress >= mission.target
  if done then
    row.progress:setText('Completa')
    row.progress:setColor('#4ec9a0')
    row.bar.fill:setImageColor('#5ef1b5') -- verde do bar_done (barra fina global, ModernBar8)
  else
    row.progress:setText(string.format('%s/%s', formatNumber(mission.progress), formatNumber(mission.target)))
    row.progress:setColor('#8a91a3')
    row.bar.fill:setImageColor('#4aa3ff') -- o azul dos níveis do passe
  end
  setBar(row.bar, mission.progress / mission.target)
end

-- busca da aba Missões: compara sem maiúsculas nem acentos
local ACCENTS = {['á'] = 'a', ['à'] = 'a', ['â'] = 'a', ['ã'] = 'a', ['é'] = 'e', ['ê'] = 'e', ['í'] = 'i',
  ['ó'] = 'o', ['ô'] = 'o', ['õ'] = 'o', ['ú'] = 'u', ['ü'] = 'u', ['ç'] = 'c', ['Á'] = 'a', ['À'] = 'a',
  ['Â'] = 'a', ['Ã'] = 'a', ['É'] = 'e', ['Ê'] = 'e', ['Í'] = 'i', ['Ó'] = 'o', ['Ô'] = 'o', ['Õ'] = 'o',
  ['Ú'] = 'u', ['Ç'] = 'c'}

local function normalize(text)
  text = (text or ''):gsub('[\195][\128-\191]', ACCENTS)
  return text:lower()
end

local function applySearch()
  local page = battlePassWindow.content.missions
  local query = normalize(battlePassWindow.content.search:getText():match('^%s*(.-)%s*$'))
  for _, column in ipairs({page.season, page.daily}) do
    local shown = 0
    for _, row in ipairs(column.list:getChildren()) do
      local match = query == '' or normalize(row.missionText):find(query, 1, true) ~= nil
      row:setVisible(match)
      if match then
        shown = shown + 1
      end
    end
    column.empty:setText(shown == 0 and #column.list:getChildren() > 0 and 'Nenhuma missão encontrada' or '')
  end
end

-- as linhas são criadas uma vez e depois só atualizadas: recriar a cada info do servidor fazia a rolagem pular
local function fillMissions(column, list, locked)
  local rows = column.list:getChildren()
  if #rows ~= #list then
    column.list:destroyChildren()
    for _ = 1, #list do
      g_ui.createWidget('BpMissionRow', column.list)
    end
    rows = column.list:getChildren()
  end
  for i, mission in ipairs(list) do
    setMission(rows[i], mission, locked)
    rows[i].missionText = mission.text
  end
end

local function refreshMissions()
  local page = battlePassWindow.content.missions
  fillMissions(page.season, info.seasonMissions, not info.premium)
  fillMissions(page.daily, info.dailyMissions, false)
  applySearch()
end

-- ---------- tela ----------

local function refresh()
  if not info then
    return
  end
  refreshBanner()
  refreshRewards()
  refreshMissions()
end

-- light sweep no card dourado: a faixa atravessa em SWEEP_TIME ms a cada SWEEP_EVERY ms (igual ao Egg Banner)
local SWEEP_TIME = 900
local SWEEP_EVERY = 3500
local SWEEP_FRAMES = 18 -- quadros sweep_00..17 do generate_battlepass.py

local function sweepTick()
  if not battlePassWindow or not battlePassWindow:isVisible() then
    return
  end
  -- a faixa é animada trocando quadros do tamanho do card (já recortados no formato dele): uma imagem estreita
  -- movida por cima cortava a diagonal e aparecia como um quadrado
  local sweep = battlePassWindow.content.rewards.premiumCard.sweep
  local now = g_clock.millis() % SWEEP_EVERY
  if now >= SWEEP_TIME then
    sweep:hide()
    return
  end
  local frame = math.min(SWEEP_FRAMES - 1, math.floor(now / SWEEP_TIME * SWEEP_FRAMES))
  sweep:setImageSource(string.format('%ssweep_%02d', IMAGES, frame))
  sweep:show()
end

local function startSweep()
  if not sweepEvent then
    sweepEvent = cycleEvent(sweepTick, 30)
  end
end

local function stopSweep()
  removeEvent(sweepEvent)
  sweepEvent = nil
end

local function tickClock()
  clockEvent = nil
  if not battlePassWindow or not battlePassWindow:isVisible() then
    return
  end
  refreshClocks()
  clockEvent = scheduleEvent(tickClock, 30000)
end

function showTab(name)
  tab = name
  local content = battlePassWindow.content
  content.rewards:setVisible(name == 'rewards')
  content.missions:setVisible(name == 'missions')
  content.rewardsTab:setOn(name == 'rewards')
  content.missionsTab:setOn(name == 'missions')
  content.rewardsTab.underline:setVisible(name == 'rewards')
  content.missionsTab.underline:setVisible(name == 'missions')
  content.search:setVisible(name == 'missions')
  content.searchIcon:setVisible(name == 'missions')
  content.searchHint:setVisible(name == 'missions' and content.search:getText() == '')
end

local buyTarget = nil

local function plural(count, one, many)
  return count == 1 and one or string.format(many, count)
end

local function refreshBuyLevels()
  local m = battlePassWindow.overlay.buyLevels
  if not info or not buyTarget then
    return
  end
  local count = buyTarget - info.level
  local cost = count * info.levelPrice
  local after = info.coins - cost

  m.from.fill:setText(tostring(info.level))
  m.to.fill:setText(tostring(buyTarget))

  m.unlock.freeText:setText(plural(count, 'Libera 1 recompensa grátis', 'Libera %d recompensas grátis'))
  if info.premium then
    m.unlock.premiumText:setText(plural(count, 'e 1 recompensa premium', 'e %d recompensas premium'))
    m.unlock.premiumText:setColor('#aab1c2')
  else
    m.unlock.premiumText:setText(plural(count, '+1 premium com o Passe Premium', '+%d premium com o Passe Premium'))
    m.unlock.premiumText:setColor('#8a7a4a')
  end

  m.total.math:setText(string.format('%s × %s coins', plural(count, '1 nível', '%d níveis'), formatNumber(info.levelPrice)))
  m.total.cost:setText(formatNumber(cost) .. ' coins')
  if after >= 0 then
    m.balance:setText(string.format('Você tem %s coins · sobra %s', formatNumber(info.coins), formatNumber(after)))
    m.balance:setColor('#8a91a3')
  else
    m.balance:setText(string.format('Você tem %s coins · faltam %s', formatNumber(info.coins), formatNumber(-after)))
    m.balance:setColor('#ff6b6b')
  end
  m.confirm:setEnabled(after >= 0 and not waiting)
end

local function showModal(name)
  local overlay = battlePassWindow.overlay
  overlay.buyLevels:setVisible(name == 'buyLevels')
  overlay.premium:setVisible(name == 'premium')
  overlay:show()
  overlay:raise()
end

function openBuyLevels(level)
  if not info or not info.levelPrice or level <= info.level or level > info.maxLevel then
    return
  end
  buyTarget = level
  showModal('buyLevels')
  refreshBuyLevels()
end

-- ---------- passe premium (comprar, melhorar ou presentear) ----------

local premiumMode = nil -- 'buy' | 'gift'
local selectedTier = nil

-- comprando para si, os tipos que já tem ficam travados e o preço é a diferença
local function premiumCost(tier)
  if premiumMode == 'buy' then
    local owned = tierById(info.premiumTier)
    return tier.price - (owned and owned.price or 0)
  end
  return tier.price
end

-- níveis de bônus que o tipo daria agora (Elite+ sobre o Elite dá só a diferença)
local function bonusFor(tier)
  local owned = premiumMode == 'buy' and tierById(info.premiumTier) or nil
  return tier.bonusLevels - (owned and owned.bonusLevels or 0)
end

-- comprar para si: o bônus precisa caber até o último nível (no presente quem confere é o servidor)
local function bonusBlocked(tier)
  local bonus = bonusFor(tier)
  return premiumMode == 'buy' and bonus > 0 and info.level + bonus > info.maxLevel
end

local function refreshPremium()
  local m = battlePassWindow.overlay.premium
  if not info or not premiumMode then
    return
  end
  for _, tier in ipairs(info.tiers) do
    local card = m['tier' .. tier.id]
    if card then
      local locked = premiumMode == 'buy' and tier.id <= info.premiumTier
      local blocked = not locked and bonusBlocked(tier)
      card:setOn(tier.id == selectedTier)
      card:setOpacity((locked or blocked) and 0.5 or 1)
      card:setTooltip(blocked and string.format('Dá +%d níveis e você está no nível %d de %d', bonusFor(tier),
        info.level, info.maxLevel) or '')
      card.name:setText(tier.name)
      card.price:setText(locked and 'Você já tem' or (blocked and 'Sem níveis' or (formatNumber(premiumCost(tier)) .. ' coins')))
      card.price:setColor(locked and '#4ec9a0' or (blocked and '#ff6b6b' or '#ffcb05'))
      card.coin:setVisible(not locked and not blocked)
      card.price:setMarginLeft((locked or blocked) and -16 or 5)
      local perks = {info.maxLevel .. ' recompensas premium', 'Missões da temporada'}
      if tier.bonusLevels > 0 then
        perks = {'Tudo do ' .. info.tiers[1].name, string.format('+%d níveis na hora', tier.bonusLevels)}
      end
      card.perks:destroyChildren()
      for _, text in ipairs(perks) do
        g_ui.createWidget('BpPerk', card.perks).text:setText(text)
      end
    end
  end

  local tier = tierById(selectedTier)
  local cost = tier and premiumCost(tier) or 0
  local after = info.coins - cost
  m.cost:setText(formatNumber(cost) .. ' coins')
  if after >= 0 then
    m.balance:setText(string.format('Saldo depois: %s coins', formatNumber(after)))
    m.balance:setColor('#8a91a3')
  else
    m.balance:setText(string.format('Faltam %s coins', formatNumber(-after)))
    m.balance:setColor('#ff6b6b')
  end
  local ready = tier ~= nil and after >= 0 and not waiting
  if premiumMode == 'gift' then
    ready = ready and m.name:getText():match('%S') ~= nil
  end
  m.confirm:setEnabled(ready)
end

function openPremium(mode)
  if not info or not info.tiers then
    return
  end
  premiumMode = mode
  selectedTier = nil
  for _, tier in ipairs(info.tiers) do
    if mode == 'gift' or (tier.id > info.premiumTier and not bonusBlocked(tier)) then
      selectedTier = tier.id
      break
    end
  end
  local m = battlePassWindow.overlay.premium
  local gift = mode == 'gift'
  m.title:setText(gift and 'Presentear Passe Premium' or 'Passe Premium')
  m.subtitle:setText(gift and 'Se o personagem já tiver o Elite, você paga só a diferença'
    or 'Libera as recompensas premium e as missões da temporada')
  m.nameLabel:setVisible(gift)
  m.name:setVisible(gift)
  m.name:setText('')
  m:setHeight(gift and 392 or 330)
  m.confirm:setText(gift and 'Presentear' or (info.premiumTier > 0 and 'Melhorar' or 'Comprar'))
  showModal('premium')
  if gift then
    m.name:focus()
  end
  refreshPremium()
end

function selectTier(id)
  if premiumMode == 'buy' and info and id <= info.premiumTier then
    return
  end
  local tier = info and tierById(id)
  if tier and bonusBlocked(tier) then
    return
  end
  selectedTier = id
  refreshPremium()
end

function confirmPremium()
  local m = battlePassWindow.overlay.premium
  if not info or not selectedTier or waiting or not m.confirm:isEnabled() then
    return
  end
  local sent
  if premiumMode == 'gift' then
    local name = m.name:getText():match('^%s*(.-)%s*$')
    sent = sendAction('gift', {tier = selectedTier, name = name})
  else
    sent = sendAction('buy', {tier = selectedTier})
  end
  if sent then
    setWaiting(true)
    m.confirm:setEnabled(false)
  end
end

function confirmBuyLevels()
  if info and buyTarget and not waiting and sendAction('buyLevels', {level = buyTarget}) then
    setWaiting(true)
    battlePassWindow.overlay.buyLevels.confirm:setEnabled(false)
  end
end

function closeModal()
  buyTarget = nil
  premiumMode = nil
  if battlePassWindow then
    battlePassWindow.overlay:hide()
  end
end

function claimAll()
  if info and not waiting and sendAction('claimAll') then
    setWaiting(true)
  end
end

-- ---------- respostas do servidor ----------

-- trechos do aviso do servidor que ganham destaque no modal: os passes (o nome mais longo primeiro, senão "Passe
-- Elite" pegaria o começo de "Passe Elite+"), os níveis de bônus, o nível atual e o personagem do presente
function warningHighlights(message, modal)
  local words = {}
  local tiers = {}
  for _, tier in ipairs(info and info.tiers or {}) do
    tiers[#tiers + 1] = 'Passe ' .. tier.name
  end
  table.sort(tiers, function(a, b) return #a > #b end)
  for _, word in ipairs(tiers) do
    words[#words + 1] = word
  end
  for _, pattern in ipairs({'%+%d+ níveis', 'nível %d+ de %d+'}) do
    local found = message:match(pattern)
    if found then
      words[#words + 1] = found
    end
  end
  local name = premiumMode == 'gift' and modal.name:getText():match('^%s*(.-)%s*$') or ''
  if name ~= '' then
    -- o servidor escreve o nome como está no banco: procura sem diferenciar maiúsculas
    local a, b = message:lower():find(name:lower(), 1, true)
    if a then
      words[#words + 1] = message:sub(a, b)
    end
  end
  return words
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if not battlePassWindow or type(data) ~= 'table' then
    return
  end
  if data.action == 'info' then
    setWaiting(false)
    info = data
    received = g_clock.millis()
    refresh()
    if data.message then
      closeModal()
      setNotice(data.message, '#4ec9a0')
    elseif buyTarget then
      refreshBuyLevels()
    elseif premiumMode then
      refreshPremium()
    end
  elseif data.action == 'error' then
    setWaiting(false)
    if battlePassWindow.overlay:isVisible() then
      local m = premiumMode and battlePassWindow.overlay.premium or battlePassWindow.overlay.buyLevels
      if premiumMode then
        refreshPremium()
      else
        refreshBuyLevels()
      end
      if premiumMode then
        -- avisos do Passe Premium/presente (ex.: Elite+ sem níveis) abrem o modal padrão do client
        modules.client_dialogs.alert({title = 'Passe Premium', text = data.message, danger = true,
          highlight = warningHighlights(data.message, m)})
      else
        m.balance:setText(data.message)
        m.balance:setColor('#ff6b6b')
      end
    else
      setNotice(data.message)
    end
  end
end

-- ---------- ciclo de vida ----------

local function applyStaticTexts()
  local w = battlePassWindow
  w.closeButton:setTooltip('Fechar')
  local content = w.content
  for id, text in pairs({rewardsTab = 'Recompensas', missionsTab = 'Missões'}) do
    content[id]:setText(text)
    content[id]:setWidth(content[id]:getTextSize().width + 8)
  end

  local free = content.rewards.freeCard
  free.ball:setImageSource(IMAGES .. 'ball_free')
  free.title:setText('PASSE GRÁTIS')
  free.title:setColor('#2b2f3a')
  free.priceRow.price:setText('')
  free.priceRow.coin:hide()
  free.action:setStyle('BpButton108')
  free.action:setText('Coletar tudo')
  free.action.onClick = claimAll

  local premium = content.rewards.premiumCard
  premium.ball:setImageSource(IMAGES .. 'ball_premium')
  premium.title:setText('PASSE PREMIUM')
  premium.title:setColor('#4a2c00')
  premium.action:setText('Comprar')

  local premiumModal = w.overlay.premium
  premiumModal.close:setTooltip('Fechar')
  premiumModal.nameLabel:setText('Personagem')
  -- texto e cursor centralizados no campo: padding-top = (altura do campo - altura da linha) / 2
  local edit = premiumModal.name
  edit:setText('A')
  edit:setPaddingTop(math.floor((edit:getHeight() - edit:getTextSize().height) / 2))
  edit:setText('')
  edit.onTextChange = function() refreshPremium() end
  edit.onKeyPress = function(widget, keyCode)
    if keyCode == KeyEnter then
      confirmPremium()
      return true
    end
    return false
  end

  addOutline(w.seasonTag)
  addOutline(w.seasonName)
  addOutline(w.xpText)
  addOutline(w.levelText)
  -- o overlay dos modais precisa continuar por cima das cópias criadas agora
  w.overlay:raise()

  local modal = w.overlay.buyLevels
  modal.title:setText('Comprar níveis')
  modal.subtitle:setText('Suba até o nível escolhido sem esperar as missões')
  modal.close:setTooltip('Fechar')
  modal.to.fill:setImageColor('#c07bff')
  modal.fromLabel:setText('Seu nível')
  modal.toLabel:setText('Novo nível')
  modal.total.label:setText('Total a pagar')
  modal.confirm:setText('Confirmar')

  -- campo de busca: texto e cursor centralizados (padding-top calculado), filtra enquanto digita
  local search = content.search
  search:setText('A')
  search:setPaddingTop(math.floor((search:getHeight() - search:getTextSize().height) / 2))
  search:setText('')
  search:setTooltip('Buscar missão pelo nome')
  -- texto de exemplo próprio: o placeholder do UITextEdit ignora o padding e ficava em cima da lupa
  -- a lupa e o texto de exemplo ficam fora do campo (irmãos dele): dentro, o client os posiciona a partir da área
  -- interna e o padding-left os empurrava para a direita do cursor
  content.searchHint:setText('Buscar missão pelo nome')
  search.onTextChange = function(widget, text)
    content.searchHint:setVisible(text == '' and widget:isVisible())
    applySearch()
  end

  local missions = content.missions
  -- barra de rolagem só quando a lista não cabe (o máximo muda no layout, inclusive ao trocar de aba)
  for _, column in ipairs({missions.season, missions.daily}) do
    column.scroll:hide()
    column.list.onScrollHeightChange = function(list)
      UIScrollArea.onScrollHeightChange(list)
      column.scroll:setVisible(column.scroll:getMaximum() > 0)
    end
  end
  missions.season.icon:setImageSource(IMAGES .. 'hex_small')
  missions.season.icon:setImageColor('#4aa3ff')
  missions.season.title:setText('Missões da temporada')
  missions.daily.icon:setImageSource(IMAGES .. 'icon_clock_big')
  missions.daily.icon:setImageColor('#4aa3ff')
  missions.daily.title:setText('Missões diárias')
  missions.daily.timer:show()
  missions.daily.timer:setTooltip('Tempo até as missões diárias recomeçarem')
end

function init()
  connect(g_game, {
    onGameStart = onGameStart,
    onGameEnd = hide
  })

  battlePassWindow = g_ui.displayUI('battlepass')
  battlePassWindow.onEscape = function()
    if battlePassWindow.overlay:isVisible() then
      closeModal()
    else
      hide()
    end
  end
  battlePassWindow:hide()
  applyStaticTexts()
  showTab('rewards')

  bpButton = modules.client_topmenu.addRightGameToggleButton('battlePassButton', tr('Battle Pass'),
    '/images/topbuttons/battlepass', toggle, false, 12)
  bpButton:setOn(false)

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
  removeEvent(clockEvent)
  stopSweep()
  if bpButton then
    bpButton:destroy()
    bpButton = nil
  end
  if battlePassWindow then
    battlePassWindow:destroy()
    battlePassWindow = nil
  end
end

function onGameStart()
  -- outro personagem: a trilha é recriada com os dados dele
  info = nil
  waiting = false
  if battlePassWindow then
    battlePassWindow.content.rewards.track:destroyChildren()
  end
end

function toggle()
  if battlePassWindow:isVisible() then
    hide()
  else
    show()
  end
end

function show()
  if not g_game.isOnline() then
    return
  end
  battlePassWindow:show()
  battlePassWindow:raise()
  battlePassWindow:focus()
  bpButton:setOn(true)
  setNotice()
  if not sendAction('open') then
    setNotice('Servidor sem suporte ao Battle Pass (extended opcode).')
  end
  removeEvent(clockEvent)
  clockEvent = scheduleEvent(tickClock, 30000)
  startSweep()
end

function hide()
  if not battlePassWindow then
    return
  end
  removeEvent(clockEvent)
  clockEvent = nil
  stopSweep()
  closeModal()
  battlePassWindow:hide()
  if bpButton then
    bpButton:setOn(false)
  end
end
