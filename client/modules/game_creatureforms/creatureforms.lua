-- Formas das criaturas, ligadas pelo servidor (server/data/scripts/creaturescripts/creatureforms.lua):
--   baby = criatura menor (Creature:setScale, BABY_SCALE)
--   aura = chama em volta da criatura, um dos shaders de AURA_SHADERS (modules/game_shaders)
-- As duas funcionam juntas: com a criatura menor o shader desenha num framebuffer com margem para a aura caber
-- (DrawQueueItemOutfitWithShader no C++).
-- Protocolo: opcode estendido OPCODE com JSON.
--   client -> servidor: {"action":"get","data":{"cids":[n,...]}} (criaturas que apareceram na tela)
--   servidor -> client: {"action":"forms","list":[{"cid":n,"baby":bool,"aura":"ssj"},...]} (resposta e mudanças;
--   aura "" = sem aura. "ultra":true, do formato antigo, vale como aura "ultra")

local OPCODE = 218
local BABY_SCALE = 0.8
local AURA_SHADERS = {
  ultra = 'outfit_ultra',     -- Instinto Superior (prata e azul)
  ssj = 'outfit_ssj',         -- Super Saiyajin (dourada)
  kaioken = 'outfit_kaioken', -- Kaio-ken (vermelha)
  black = 'outfit_black',     -- Goku Black (rosa)
}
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
  outfit.shader = shader or ''
  creature.auraShader = shader
  creature.applyingForm = true
  creature:setOutfit(outfit)
  creature.applyingForm = nil
end

local function auraShader(form)
  return form and form.aura and AURA_SHADERS[form.aura] or nil
end

local function apply(creature)
  local form = forms[creature:getId()]
  creature:setScale(form and form.baby and BABY_SCALE or 1)
  applyShader(creature, auraShader(form))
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
  local shader = auraShader(forms[creature:getId()])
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
      local aura = type(entry.aura) == 'string' and AURA_SHADERS[entry.aura] and entry.aura or nil
      if not aura and entry.ultra == true then aura = 'ultra' end
      if entry.baby or aura then
        forms[cid] = {baby = entry.baby == true, aura = aura}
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
  connect(Creature, {onAppear = onAppear, onOutfitChange = onOutfitChange})
  -- o game_inventory liga o onOutfitChange no LocalPlayer, que esconde o do Creature para o próprio personagem
  connect(LocalPlayer, {onOutfitChange = onOutfitChange})
  connect(g_game, {onGameStart = onGameStart, onGameEnd = clear})
end

function terminate()
  ProtocolGame.unregisterExtendedJSONOpcode(OPCODE)
  disconnect(Creature, {onAppear = onAppear, onOutfitChange = onOutfitChange})
  disconnect(LocalPlayer, {onOutfitChange = onOutfitChange})
  disconnect(g_game, {onGameStart = onGameStart, onGameEnd = clear})
  clear()
end
