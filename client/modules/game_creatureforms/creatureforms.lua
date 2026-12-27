-- Formas das criaturas, ligadas pelo servidor (server/data/scripts/creaturescripts/creatureforms.lua):
--   baby = criatura menor (Creature:setScale, BABY_SCALE)
--   aura = chama em volta da criatura: um nome de AURA_PRESETS ou uma cor ("#rrggbb", ver auraShaderName)
-- As duas funcionam juntas: com a criatura menor o shader desenha num framebuffer com margem para a aura caber
-- (DrawQueueItemOutfitWithShader no C++).
-- Protocolo: opcode estendido OPCODE com JSON.
--   client -> servidor: {"action":"get","data":{"cids":[n,...]}} (criaturas que apareceram na tela)
--   servidor -> client: {"action":"forms","list":[{"cid":n,"baby":bool,"aura":"ssj"},...]} (resposta e mudanças;
--   aura "" = sem aura. "ultra":true, do formato antigo, vale como aura "ultra"; shader = id escolhido no
--   modules/game_outfitshaders, desenhado como "outfit_" .. id quando não há aura, "" = nenhum; title/titleColor =
--   título escolhido no modules/game_titles, desenhado acima do nome, "" = nenhum)

local OPCODE = 218
local BABY_SCALE = 0.8
local GHOST_OPACITY = 0.55 -- Pokémon do tipo fantasma (ghost do servidor): translúcido
-- todas as auras são o mesmo shader (outfit_aura) com parâmetros no nome:
--   #MEIO#PONTAS/pulsação,intensidade da pulsação,finura das línguas,velocidade da chama,tom do personagem
-- a aura também pode chegar do servidor como esse texto direto ("#33ccff", "#ff00ff#550055/12,0.2"): só MEIO é
-- obrigatório, o resto tem padrão no C++ (DrawQueueItemOutfitWithShader)
local AURA_SHADER = 'outfit_aura'
local AURA_PRESETS = {
  ultra = '#8cc7ff#6b61ff/9,0.12,1.0,1.0,0.5',     -- Instinto Superior (prata e azul)
  ssj = '#ffd12e#ff850d/11,0.14,1.5,1.35,0.45',    -- Super Saiyajin (dourada, chama espetada)
  kaioken = '#ff2414#9e000a/14,0.25,1.2,1.5,0.6',  -- Kaio-ken (vermelha, pulsa forte)
  black = '#f247b8#6b0a6b/8,0.12,1.1,1.1,0.45',    -- Goku Black (rosa)
}

local function isCustomAura(aura)
  return aura:match('^#%x%x%x%x%x%x') ~= nil and aura:match('^#%x%x%x%x%x%x[#%x/%d%.,]*$') ~= nil
end

local function auraShaderName(aura)
  if type(aura) ~= 'string' or aura == '' then return nil end
  if AURA_PRESETS[aura] then return AURA_SHADER .. AURA_PRESETS[aura] end
  if isCustomAura(aura) then return AURA_SHADER .. aura end
  return nil
end
local REQUEST_INTERVAL = 150 -- ms juntando criaturas novas antes de perguntar
local MAX_CIDS = 50

local forms = {} -- cid -> {baby, aura}
local queue = {}
local flushEvent = nil

local function sendAction(action, data)
  local protocolGame = g_game.getProtocolGame()
  if not protocolGame or not g_game.getFeature(GameExtendedOpcode) then
    return false
  end
  protocolGame:sendExtendedJSONOpcode(OPCODE, {action = action, data = data or {}})
  return true
end

-- o shader fica no outfit, mas o getOutfit só devolve o campo shader com o GameOutfitShaders do protocolo (desligado
-- aqui): o módulo guarda qual shader ele pôs (creature.auraShader). force: o outfit mudou e perdeu o shader
local function applyShader(creature, shader, force)
  if not shader and not creature.auraShader then return end
  if shader and creature.auraShader == shader and not force then return end
  local outfit = creature:getOutfit()
  if not outfit then return end
  -- invisível (/ghost ou magia): o servidor manda o outfit vazio, que vira o efeito 13. Sem shader nem aura, senão
  -- eles continuam desenhados; quando o outfit de verdade volta, o onOutfitChange põe o shader de novo
  if outfit.type == 0 and outfit.auxType == 13 then
    creature.auraShader = nil
    return
  end
  outfit.shader = shader or ''
  creature.auraShader = shader
  creature.applyingForm = true
  creature:setOutfit(outfit)
  creature.applyingForm = nil
end

-- shaders com uma variante por direção (modules/game_shaders): "outfit_<id>_<direção>". Nas diagonais o client
-- desenha a criatura de lado (leste/oeste), então a variante também é a de lado
local DIRECTIONAL_SHADERS = { flash = true, reverseflash = true, zoom = true, savitar = true }
local DIRECTION_NAMES = {
  [North] = 'north', [East] = 'east', [South] = 'south', [West] = 'west',
  [NorthEast] = 'east', [SouthEast] = 'east', [SouthWest] = 'west', [NorthWest] = 'west',
}

-- a aura ocupa o shader do outfit: com aura o shader escolhido fica guardado e volta quando ela acaba
local function auraShader(form, creature)
  if not form then return nil end
  local aura = auraShaderName(form.aura)
  if aura then return aura end
  if type(form.shader) == 'string' and form.shader:match('^[a-z]+$') then
    if DIRECTIONAL_SHADERS[form.shader] and creature then
      return 'outfit_' .. form.shader .. '_' .. (DIRECTION_NAMES[creature:getDirection()] or 'south')
    end
    return 'outfit_' .. form.shader
  end
  return nil
end

-- a criatura é um boss (o servidor marca; usado pela barra de boss, modules/game_bossbar)
function isBoss(cid)
  local form = forms[cid]
  return form ~= nil and form.boss == true
end

local TITLE_FONT = 'creature-name'

-- o client desenha bytes Latin-1 no mapa: o texto chega em UTF-8
local function latin1(text)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

-- título acima do nome (Creature:setTitle no C++) com o efeito animado (Creature:setTitleEffect: glitch, rainbow,
-- gold, fire, wave, neon, ice, shadow); só mexe quando muda
local function applyTitle(creature, form)
  local title = form and form.title or nil
  local effect = form and form.titleEffect or ''
  local key = title and (title .. '|' .. effect) or nil
  if creature.formTitle == key then return end
  creature.formTitle = key
  if title then
    creature:setTitle(latin1(title), TITLE_FONT, form.titleColor or '#ffffff')
  else
    creature:clearTitle()
  end
  creature:setTitleEffect(title and effect or '')
end

local function apply(creature)
  local form = forms[creature:getId()]
  applyTitle(creature, form)
  creature:setScale(form and form.baby and BABY_SCALE or 1)
  creature:setOpacity(form and form.ghost and GHOST_OPACITY or 1)
  applyShader(creature, auraShader(form, creature))
end

-- virou ou começou a andar para outro lado: troca a variante do shader por direção (só quando muda, porque o
-- setOutfit zera o passo da animação de andar)
local function onDirection(creature)
  local form = forms[creature:getId()]
  if not form or not DIRECTIONAL_SHADERS[form.shader] then return end
  applyShader(creature, auraShader(form, creature))
end

local function flush()
  flushEvent = nil
  local cids = {}
  for cid in pairs(queue) do
    if #cids >= MAX_CIDS then break end
    table.insert(cids, cid)
    queue[cid] = nil
  end
  if #cids > 0 then
    sendAction('get', {cids = cids})
  end
  if next(queue) then
    flushEvent = scheduleEvent(flush, REQUEST_INTERVAL)
  end
end

local function onAppear(creature)
  if forms[creature:getId()] then
    apply(creature)
  end
  queue[creature:getId()] = true
  if not flushEvent then
    flushEvent = scheduleEvent(flush, REQUEST_INTERVAL)
  end
end

-- o servidor manda o outfit sem o shader quando ele muda (troca de roupa, transformação): põe de volta
local function onOutfitChange(creature)
  if creature.applyingForm then return end
  local shader = auraShader(forms[creature:getId()], creature)
  if shader then
    applyShader(creature, shader, true)
  else
    creature.auraShader = nil
  end
end

local function onExtendedJSONOpcode(protocol, opcode, data)
  if type(data) ~= 'table' or data.action ~= 'forms' or type(data.list) ~= 'table' then return end
  for _, entry in ipairs(data.list) do
    local cid = tonumber(entry.cid)
    if cid then
      local aura = auraShaderName(entry.aura) and entry.aura or nil
      if not aura and entry.ultra == true then aura = 'ultra' end
      local shader = type(entry.shader) == 'string' and entry.shader ~= '' and entry.shader or nil
      local title = type(entry.title) == 'string' and entry.title ~= '' and entry.title or nil
      local titleColor = type(entry.titleColor) == 'string' and entry.titleColor:match('^#%x%x%x%x%x%x$') or nil
      local titleEffect = type(entry.titleEffect) == 'string' and entry.titleEffect:match('^[a-z_]+$') or ''
      if entry.baby or aura or shader or title or entry.ghost or entry.boss then
        forms[cid] = {baby = entry.baby == true, aura = aura, shader = shader, title = title, titleColor = titleColor,
          titleEffect = titleEffect,
          ghost = entry.ghost == true, boss = entry.boss == true}
      else
        forms[cid] = nil
      end
      local creature = g_map.getCreatureById(cid)
      if creature then
        apply(creature)
      end
    end
  end
end

-- a forma do próprio personagem fica salva no servidor: pede ao entrar no jogo (o onAppear do LocalPlayer pode estar
-- escondido por callbacks da classe, como no onOutfitChange)
local function onGameStart()
  local player = g_game.getLocalPlayer()
  if player then
    onAppear(player)
  end
end

local function clear()
  forms = {}
  queue = {}
  removeEvent(flushEvent)
  flushEvent = nil
end

function init()
  ProtocolGame.registerExtendedJSONOpcode(OPCODE, onExtendedJSONOpcode)
  connect(Creature, {onAppear = onAppear, onOutfitChange = onOutfitChange, onTurn = onDirection, onWalk = onDirection})
  -- o game_inventory liga o onOutfitChange no LocalPlayer, que esconde o do Creature para o próprio personagem
  connect(LocalPlayer, {onOutfitChange = onOutfitChange, onTurn = onDirection, onWalk = onDirection})
  connect(g_game, {onGameStart = onGameStart, onGameEnd = clear})
end

function terminate()
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  disconnect(Creature, {onAppear = onAppear, onOutfitChange = onOutfitChange, onTurn = onDirection, onWalk = onDirection})
  disconnect(LocalPlayer, {onOutfitChange = onOutfitChange, onTurn = onDirection, onWalk = onDirection})
  disconnect(g_game, {onGameStart = onGameStart, onGameEnd = clear})
  clear()
end
