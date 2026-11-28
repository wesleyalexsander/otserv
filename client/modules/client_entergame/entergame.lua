-- Tela de login. Os servidores vem da tabela Servers do init.lua, no formato ip:porta:versao[:recursos].
-- A lista so aparece quando ha mais de um servidor; com um so, o nome dele fica no topo da janela.
EnterGame = { }

-- private variables
local loadBox
local enterGame
local protocolLogin
local serverSelector
local rememberPasswordBox
local accountEdit
local passwordEdit
local passwordPlainEdit

local checkedByUpdater = {}

-- o codigo-fonte e UTF-8, mas o client desenha bytes Latin-1
local function L(text)
  return (text:gsub('([\194\195])([\128-\191])', function(a, b)
    return string.char((a:byte() - 192) * 64 + (b:byte() - 128))
  end))
end

-- private functions
-- campo de senha em uso (o com asteriscos ou o com o texto visivel)
local function activePasswordEdit()
  return passwordPlainEdit:isVisible() and passwordPlainEdit or passwordEdit
end

local function onProtocolError(protocol, message, errorCode)
  if errorCode then
    return EnterGame.onError(message)
  end
  return EnterGame.onLoginError(message)
end

local function onSessionKey(protocol, sessionKey)
  G.sessionKey = sessionKey
end

local function onCharacterList(protocol, characters, account, otui)
  if rememberPasswordBox:isChecked() then
    g_settings.set('account', g_crypt.encrypt(G.account))
    g_settings.set('password', g_crypt.encrypt(G.password))
  else
    EnterGame.clearAccountFields()
  end

  for _, characterInfo in pairs(characters) do
    if characterInfo.previewState and characterInfo.previewState ~= PreviewState.Default then
      characterInfo.worldName = characterInfo.worldName .. ', Preview'
    end
  end

  if loadBox then
    loadBox:destroy()
    loadBox = nil
  end

  CharacterList.create(characters, account, otui)
  CharacterList.show()

  g_settings.save()
end

local function onUpdateNeeded(protocol, signature)
  return EnterGame.onError(L('O client precisa ser atualizado. Baixe a versão mais recente.'))
end

local function onProxyList(protocol, proxies)
  for _, proxy in ipairs(proxies) do
    g_proxy.addProxy(proxy["host"], proxy["port"], proxy["priority"])
  end
end

-- confere se os arquivos do Tibia (dat/spr) da versao existem em data/things
local function validateThings(things)
  local incorrectThings = ""
  local missingFiles = false
  local versionForMissingFiles = 0
  if things ~= nil then
    local thingsNode = {}
    for thingtype, thingdata in pairs(things) do
      thingsNode[thingtype] = thingdata[1]
      if not g_resources.fileExists("/things/" .. thingdata[1]) then
        incorrectThings = incorrectThings .. "Missing file: " .. thingdata[1] .. "\n"
        missingFiles = true
        versionForMissingFiles = thingdata[1]:split("/")[1]
      else
        local localChecksum = g_resources.fileChecksum("/things/" .. thingdata[1]):lower()
        if localChecksum ~= thingdata[2]:lower() and #thingdata[2] > 1 then
          if g_resources.isLoadedFromArchive() then -- ignore checksum if it's test/debug version
            incorrectThings = incorrectThings .. "Invalid checksum of file: " .. thingdata[1] .. " (is " .. localChecksum .. ", should be " .. thingdata[2]:lower() .. ")\n"
          end
        end
      end
    end
    g_settings.setNode("things", thingsNode)
  else
    g_settings.setNode("things", {})
  end
  if missingFiles then
    incorrectThings = incorrectThings .. "\nYou should open data/things and create directory " .. versionForMissingFiles ..
    ".\nIn this directory (data/things/" .. versionForMissingFiles .. ") you should put missing\nfiles (Tibia.dat and Tibia.spr/Tibia.cwm) " ..
    "from correct Tibia version."
  end
  return incorrectThings
end

local function serverNames()
  local names = {}
  for name in pairs(Servers or {}) do
    table.insert(names, name)
  end
  table.sort(names)
  return names
end

local function currentServer()
  if serverSelector:getOptionsCount() > 0 then
    return serverSelector:getText()
  end
  return serverNames()[1]
end

-- texto embaixo do nome do servidor: endereco e versao
local function updateServerInfo()
  local name = currentServer()
  local host = name and Servers[name]
  enterGame:getChildById('serverName'):setText(name or L('Nenhum servidor'))
  if type(host) == 'string' then
    local params = host:split(':')
    local text = params[1] .. ':' .. (params[2] or '7171')
    if params[3] then text = text .. L('  ·  versão ') .. params[3] end
    enterGame:getChildById('serverInfo'):setText(L(text))
  else
    enterGame:getChildById('serverInfo'):setText(L('Configure os servidores no init.lua'))
  end
end

-- public functions
function EnterGame.init()
  if USE_NEW_ENERGAME then return end
  enterGame = g_ui.displayUI('entergame')

  local fields = enterGame:getChildById('fields')
  accountEdit = fields:getChildById('accountNameTextEdit')
  passwordEdit = fields:getChildById('accountPasswordTextEdit')
  passwordPlainEdit = fields:getChildById('accountPasswordPlainEdit')
  fields:getChildById('showPassword'):raise()
  rememberPasswordBox = enterGame:getChildById('rememberPasswordBox')
  local selectorPanel = enterGame:getChildById('serverSelectorPanel')
  serverSelector = selectorPanel:getChildById('serverSelector')

  enterGame:setText(L('Entrar no jogo'))
  fields:getChildById('accountLabel'):setText(L('Conta'))
  fields:getChildById('passwordLabel'):setText(L('Senha'))
  accountEdit:setPlaceholder(L('Nome da conta'))
  passwordEdit:setPlaceholder(L('Senha'))
  passwordPlainEdit:setPlaceholder(L('Senha'))
  fields:getChildById('showPassword'):setText(L('Mostrar'))
  rememberPasswordBox:setText(L('Lembrar conta e senha'))
  rememberPasswordBox:setTooltip(L('Preenche a conta e a senha quando o client abrir'))
  enterGame:getChildById('loginButton'):setText(L('Entrar'))
  selectorPanel:getChildById('serverLabel'):setText(L('Servidor'))

  -- com mais de um servidor, mostra a lista acima dos campos
  local names = serverNames()
  if #names > 1 then
    for _, name in ipairs(names) do
      serverSelector:addOption(name)
    end
    selectorPanel:show()
    fields:setMarginTop(fields:getMarginTop() + selectorPanel:getHeight() + 14)
    enterGame:setHeight(enterGame:getHeight() + selectorPanel:getHeight() + 14)
    local saved = g_settings.get('server')
    if serverSelector:isOption(saved) then
      serverSelector:setCurrentOption(saved, false)
    end
  end
  updateServerInfo()

  local account = g_crypt.decrypt(g_settings.get('account'))
  local password = g_crypt.decrypt(g_settings.get('password'))
  passwordEdit:setText(password)
  accountEdit:setText(account)
  rememberPasswordBox:setChecked(#account > 0)

  g_keyboard.bindKeyDown('Ctrl+G', EnterGame.openWindow)

  if g_game.isOnline() then
    return EnterGame.hide()
  end

  scheduleEvent(function()
    EnterGame.show()
  end, 100)
end

function EnterGame.terminate()
  if not enterGame then return end
  g_keyboard.unbindKeyDown('Ctrl+G')

  enterGame:destroy()
  if loadBox then
    loadBox:destroy()
    loadBox = nil
  end
  if protocolLogin then
    protocolLogin:cancelLogin()
    protocolLogin = nil
  end
  EnterGame = nil
end

function EnterGame.show()
  if not enterGame then return end
  enterGame:show()
  enterGame:raise()
  enterGame:focus()
  if #accountEdit:getText() > 0 then
    activePasswordEdit():focus()
  else
    accountEdit:focus()
  end
end

function EnterGame.hide()
  if not enterGame then return end
  enterGame:hide()
end

function EnterGame.openWindow()
  if g_game.isOnline() then
    CharacterList.show()
  elseif not g_game.isLogging() and not CharacterList.isVisible() then
    EnterGame.show()
  end
end

function EnterGame.clearAccountFields()
  accountEdit:clearText()
  passwordEdit:clearText()
  passwordPlainEdit:clearText()
  accountEdit:focus()
  g_settings.remove('account')
  g_settings.remove('password')
end

function EnterGame.onServerChange()
  updateServerInfo()
end

function EnterGame.togglePassword()
  local showing = not passwordPlainEdit:isVisible()
  local from, to = activePasswordEdit(), showing and passwordPlainEdit or passwordEdit
  to:setText(from:getText())
  from:hide()
  to:show()
  to:focus()
  to:setCursorPos(-1)
  enterGame:getChildById('fields'):getChildById('showPassword'):setText(L(showing and 'Ocultar' or 'Mostrar'))
end

function EnterGame.doLogin(account, password, token, host)
  if g_game.isOnline() then
    local errorBox = displayErrorBox(L('Erro de login'), L('Você já está no jogo.'))
    connect(errorBox, { onOk = EnterGame.show })
    return
  end

  local server = currentServer()
  G.account = account or accountEdit:getText()
  G.password = password or activePasswordEdit():getText()
  G.authenticatorToken = token or ''
  G.stayLogged = true
  G.server = server
  G.host = host or (server and Servers[server]) or ''

  if #G.account == 0 or #G.password == 0 then
    return EnterGame.onError(L('Preencha a conta e a senha.'))
  end

  if not rememberPasswordBox:isChecked() then
    g_settings.set('account', G.account)
    g_settings.set('password', G.password)
  end
  g_settings.set('host', G.host)
  g_settings.set('server', G.server)
  g_settings.save()

  local server_params = G.host:split(":")
  local server_ip = server_params[1]
  local server_port = tonumber(server_params[2]) or 7171
  G.clientVersion = tonumber(server_params[3])
  g_settings.set('client-version', G.clientVersion)
  if type(server_ip) ~= 'string' or server_ip:len() <= 3 or not G.clientVersion then
    return EnterGame.onError(L('Servidor inválido: use o formato IP:PORTA:VERSÃO no init.lua.'))
  end

  local things = {
    data = {G.clientVersion .. "/Tibia.dat", ""},
    sprites = {G.clientVersion .. "/Tibia.cwm", ""},
  }

  local incorrectThings = validateThings(things)
  if #incorrectThings > 0 then
    things = {
      data = {G.clientVersion .. "/Tibia.dat", ""},
      sprites = {G.clientVersion .. "/Tibia.spr", ""},
    }
    incorrectThings = validateThings(things)
  end
  if #incorrectThings > 0 then
    g_logger.error(incorrectThings)
    if Updater and not checkedByUpdater[G.clientVersion] then
      checkedByUpdater[G.clientVersion] = true
      return Updater.check({
        version = G.clientVersion,
        host = G.host
      })
    else
      return EnterGame.onError(incorrectThings)
    end
  end

  protocolLogin = ProtocolLogin.create()
  protocolLogin.onLoginError = onProtocolError
  protocolLogin.onSessionKey = onSessionKey
  protocolLogin.onCharacterList = onCharacterList
  protocolLogin.onUpdateNeeded = onUpdateNeeded
  protocolLogin.onProxyList = onProxyList

  EnterGame.hide()
  loadBox = displayCancelBox(L('Aguarde'), L('Conectando ao servidor de login...'))
  connect(loadBox, { onCancel = function(msgbox)
                                  loadBox = nil
                                  protocolLogin:cancelLogin()
                                  EnterGame.show()
                                end })

  g_game.setClientVersion(G.clientVersion)
  g_game.setProtocolVersion(g_game.getClientProtocolVersion(G.clientVersion))
  g_game.setCustomProtocolVersion(0)
  g_game.setCustomOs(-1) -- disable
  g_game.chooseRsa(G.host)
  if #server_params <= 3 and not g_game.getFeature(GameExtendedOpcode) then
    g_game.setCustomOs(2) -- set os to windows if opcodes are disabled
  end

  -- recursos extras do init.lua (ip:porta:versao:recurso:recurso...)
  for i = 4, #server_params do
    g_game.enableFeature(tonumber(server_params[i]))
  end

  if g_proxy then
    g_proxy.clear()
  end

  if modules.game_things.isLoaded() then
    g_logger.info("Connecting to: " .. server_ip .. ":" .. server_port)
    protocolLogin:login(server_ip, server_port, G.account, G.password, G.authenticatorToken, G.stayLogged)
  else
    loadBox:destroy()
    loadBox = nil
    EnterGame.show()
  end
end

function EnterGame.onError(err)
  if loadBox then
    loadBox:destroy()
    loadBox = nil
  end
  local errorBox = displayErrorBox(L('Erro de login'), err)
  errorBox.onOk = EnterGame.show
end

function EnterGame.onLoginError(err)
  if loadBox then
    loadBox:destroy()
    loadBox = nil
  end
  local errorBox = displayErrorBox(L('Erro de login'), err)
  errorBox.onOk = EnterGame.show
  if err:lower():find("invalid") or err:lower():find("not correct") or err:lower():find("or password") then
    EnterGame.clearAccountFields()
  end
end
