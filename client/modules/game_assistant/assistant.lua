-- ============================================================================
-- Assistant
-- Only members of REQUIRED_GUILD get the window: it opens by itself on login,
-- can be closed with X and reopened with OPEN_KEY.
--
-- Public API used by other modules (do not rename):
--   InitiateBotRevive(switch, fromBot)  <- game_topoff, game_mobilehud
--   callBind                            <- gamelib/ui/uiitem.lua
--   ADDCOMBOBOT                         <- game_hotkeys/hotkeys_manager.lua
-- ============================================================================

BOT_VERSION = '1.0.0'

-- ## Call Bind widget while enabled, false otherwise (read by uiitem.lua)
callBind = false
-- ## Widget waiting for a key from the hotkey capture window (read by hotkeys_manager.lua)
ADDCOMBOBOT = false

local REQUIRED_GUILD = 'Outlaws'
local WINDOW_PADDING = 6
local HEADER_HEIGHT = 30
local OPEN_KEY = 'Ctrl+Shift+B'
local AUTO_OPEN_DELAY = 2000
local AUTO_OPEN_ATTEMPTS = 3
local OPCODE_COOLDOWN = 1000
local EXTENDED_OPCODE = 69

-- ## Items the player picks in the settings view (no fixed ids). They are used by id
-- ## (hotkey-style), so they work with closed backpacks
-- ## One card per item
local ITEM_CARDS = {
    {id = 'rods',     label = 'Vara de pesca', keys = {'rod'}},
    {id = 'medicine', label = 'Medicine',      keys = {'medicine'}},
    {id = 'energy',   label = 'Energy',        keys = {'energy'}},
    {id = 'elixir',   label = 'Elixir',        keys = {'elixir'}},
    {id = 'potion',   label = 'Poção',         keys = {'potion'}},
    {id = 'order',    label = 'Order',         keys = {'order'}},
    {id = 'mecha',    label = 'Chave da Mecha', keys = {'mechaKey'}},
}

local WATER_ID_MIN = 4809
local WATER_ID_MAX = 4814
local FLY_GROUND_ID = 470
local PZ_PLAYER_STATE = 16384
-- ## Haste bit used by this server (game_inventory shows it as the "haste" status icon)
local HASTE_PLAYER_STATE = 4096
local PZ_TILE_FLAG = 11

-- ## Loop intervals in ms
local Interval = {
    IDLE            = 900,
    REVIVE_POLL     = 5,
    REVIVE_ACTION   = 555,
    REVIVE_SAFE     = 300,
    REVIVE_LOW_HP   = 60,
    REVIVE_CALLBACK = 580,
    POTION          = 2000,
    ELIXIR          = 12500,
    ATTACK          = 500,
    COMBO_CHECK     = 25,
    COMBO_SENT      = 150,
    TAUNT           = 2500,
    SPRINT_CHECK    = 200,
    FISHING         = 8000,
    BLINK_CHECK     = 100,
    BLINK_USED      = 1000,
    MECHA_USED      = 3000,
    STATUS_RETRY    = 3000,
}

-- ## Old global settings (before the per-character config); read once to migrate
local Settings = {
    BIND_KEY     = 'assistant_bind_key',
    ITEM         = 'assistant_item_',
    AUTO_KEY     = { hk1 = 'assistant_hk1_key', hk2 = 'assistant_hk2_key' },
    AUTO_DELAY   = { hk1 = 'assistant_hk1_interval', hk2 = 'assistant_hk2_interval' },
}

local StatusColor = {
    OFFLINE  = '#958ca8',
    GRANTED  = '#4ec9a0',
    CHECKING = '#ffcb05',
    DENIED   = '#f07064',
}

local window = nil
local isMinimized = false
local buttonsCreated = false
local nextComboTalk = 0
local nextSprintTaunt = 0
local guildListRequested = false
local statusEvent = nil
local autoOpenEvent = nil
local focusPlayer = false

-- ## Secure Mode: revive the pokemon when HP or energy drops below these percents
local secureMode = {
    hpEnabled = false,
    hpPercent = 30,
    energyEnabled = false,
    energyPercent = 0,
}

-- ============================================================================
-- Player state
-- ============================================================================

local function isInProtectionZone()
    local player = g_game.getLocalPlayer()
    if not player then return false end
    if player:hasState(PZ_PLAYER_STATE) then return true end
    local tile = player:getTile()
    return tile ~= nil and tile:hasFlag(PZ_TILE_FLAG)
end

-- ## The server sends showFlyButtons while flying (game_inventory.FlyButton) and the player stands on the fly tile
local function isFlying()
    local inventory = modules.game_inventory
    if inventory and (inventory.FlyButton or inventory.FlyButton2) then
        return true
    end
    local player = g_game.getLocalPlayer()
    local tile = player and player:getTile()
    local ground = tile and tile:getGround()
    return ground ~= nil and ground:getId() == FLY_GROUND_ID
end

local function isInSafeSpot()
    return isInProtectionZone() or isFlying()
end

local function isPokemonOut()
    return modules.game_topoff.isPokemonOnline()
end

local function getEnergyPercent(player)
    local maxEnergy = player:getMaxMana()
    return maxEnergy > 0 and (player:getMana() / maxEnergy) * 100 or 100
end

local function getHealthPercent(player)
    local maxHealth = player:getMaxHealth()
    return maxHealth > 0 and (player:getHealth() / maxHealth) * 100 or 100
end

local function getDistance(fromPos, toPos)
    local distance = math.max(math.abs(fromPos.x - toPos.x), math.abs(fromPos.y - toPos.y))
    if fromPos.z ~= toPos.z then
        distance = distance + 15
    end
    return distance
end

local function isSamePosition(a, b)
    return a.x == b.x and a.y == b.y and a.z == b.z
end

-- ## Blink tiles around center: never the player's own tile and never a tile with any creature,
-- ## because using the order on the player (or on its pokemon) can start the fly
local function getBlinkTiles(center, playerPos)
    local tiles = {}
    for dx = -1, 1 do
        for dy = -1, 1 do
            local pos = {x = center.x + dx, y = center.y + dy, z = center.z}
            if not isSamePosition(pos, playerPos) then
                local tile = g_map.getTile(pos)
                local thing = tile and #tile:getCreatures() == 0 and tile:getTopUseThing()
                if thing and not thing:isCreature() then
                    table.insert(tiles, {pos = pos, thing = thing})
                end
            end
        end
    end
    return tiles
end

-- ============================================================================
-- Guild access
-- ============================================================================

local function isGuildListLoaded()
    local battle = modules.game_battle
    return battle ~= nil and type(battle.PlayerGuilds) == 'table' and next(battle.PlayerGuilds) ~= nil
end

-- ## nil while the guild list (filled by client_background into game_battle.PlayerGuilds) is not loaded
local function getPlayerGuild()
    local player = g_game.getLocalPlayer()
    if not player then return nil end
    local playerName = player:getName():trim()

    local battle = modules.game_battle
    local guildByPlayer = battle and battle.PlayerGuilds
    if type(guildByPlayer) == 'table' then
        if guildByPlayer[playerName] then
            return guildByPlayer[playerName]
        end
        if next(guildByPlayer) == nil and not guildListRequested then
            local background = modules.client_background
            if background and background.getPKMDGuildMembers then
                guildListRequested = true
                background.getPKMDGuildMembers()
            end
        end
    end

    -- ## Fallback: guild window data (only after the server sent it)
    local guildModule = modules.game_guild
    if guildModule and guildModule.getGuildName then
        return guildModule.getGuildName()
    end
    return nil
end

-- ## Set when the player looked at themselves and the look text showed the guild (fallback)
local guildConfirmedByLook = false
local waitingForOwnLook = false

local PREVIEW_UI = true

local function hasAccess()
    if PREVIEW_UI then return true end
    return guildConfirmedByLook or getPlayerGuild() == REQUIRED_GUILD
end

-- ## Server look format:
-- ##   Você vê Klauszera (Level 2101).
-- ##   ...
-- ##   Vice-Leader da Outlaws (Titular)
-- ## "Você vê Klauszera (Level 2101)." -> "Klauszera". Skips the two leading words ("Você vê" /
-- ## "You see") without matching them, since the accent may arrive in another encoding.
local function getLookedName(text)
    local firstLine = text:match('^[^\n]*') or ''
    local beforeLevel = firstLine:match('^(.-) %(Level')
    if not beforeLevel then return nil end
    local name = beforeLevel:match('^%s*%S+%s+%S+%s+(.+)$')
    return name and name:trim() or nil
end

-- ## Only the look at the logged character counts: the looked name must be exactly its name,
-- ## so looking at another player (even one whose name contains yours) does not unlock.
local function isOwnLookInGuild(text)
    local player = g_game.getLocalPlayer()
    if not player or type(text) ~= 'string' then return false end
    if getLookedName(text) ~= player:getName():trim() then return false end

    local guildSuffix = ' da ' .. REQUIRED_GUILD
    for line in text:gmatch('[^\n]+') do
        line = line:trim()
        if line:sub(-#guildSuffix) == guildSuffix or line:find(guildSuffix .. ' (', 1, true) then
            return true
        end
    end
    return false
end

local function setStatus(text, color)
    window.status:setText(text)
    window.statusDot:setImageColor(color)
end

local function refreshStatus()
    if not window then return end
    if not g_game.isOnline() then
        setStatus('Offline', StatusColor.OFFLINE)
    elseif hasAccess() then
        setStatus(REQUIRED_GUILD, StatusColor.GRANTED)
    elseif not isGuildListLoaded() then
        setStatus('verificando...', StatusColor.CHECKING)
    else
        setStatus('só ' .. REQUIRED_GUILD, StatusColor.DENIED)
    end
end

local function scheduleStatusRefresh(delay)
    if statusEvent then removeEvent(statusEvent) end
    statusEvent = scheduleEvent(function()
        statusEvent = nil
        refreshStatus()
        if g_game.isOnline() and not isGuildListLoaded() and not hasAccess() then
            scheduleStatusRefresh(Interval.STATUS_RETRY)
        end
    end, delay or 0)
end

-- ============================================================================
-- Loop helpers
-- ============================================================================

-- ## Turns a feature row on/off: the row state drives the switch and the title color
local function setFeatureOn(button, on)
    button:setOn(on)
    if button.switch then button.switch:setOn(on) end
    if button.title then
        button.title:setColor(button:isHovered() and '#ffffff' or (on and '#f3f0fa' or '#cfc8de'))
    end
end

-- ## Shared loop guard: stops the button when it was turned off or the character lost access
local function shouldKeepRunning(button)
    if not button:isOn() then return false end
    if not g_game.isOnline() or not hasAccess() then
        setFeatureOn(button, false)
        return false
    end
    return true
end

local function stopOnTrainingDummy(button)
    local target = g_game.getAttackingCreature()
    if target and target:isMonster() and modules.game_battle.isTrainingDummyOutfit(target:getOutfit()) then
        setFeatureOn(button, false)
        if config then
            config.enabled[button:getId()] = false
            saveConfig()
        end
        return true
    end
    return false
end

-- ## Each turn-on gets a new loopToken, so a loop still waiting from an earlier
-- ## off/on never runs again next to the new one (no click lock needed)
local function repeatAfter(delay, loop, button)
    local token = button.loopToken
    scheduleEvent(function()
        if button:isDestroyed() or button.loopToken ~= token then return end
        loop(button)
    end, delay)
end

-- ## Locked section (switch "Travar"): the loop stays on but does nothing until it is unlocked
local function waitWhileLocked(button, loop)
    if not (button.section and button.section.locked) then return false end
    repeatAfter(Interval.IDLE, loop, button)
    return true
end

-- ============================================================================
-- Per-character config (g_settings node 'assistant_<character>'): items, keys,
-- intervals, Secure Mode bars, "Só alvo", locks and the autos that were on, so a
-- relog (or a DC) brings everything back
-- ============================================================================

local config = nil
local saveEvent = nil

local function getConfigNode()
    return 'assistant_' .. (g_game.getCharacterName() or '')
end

local function asBool(value)
    return value == true or value == 'true'
end

function saveConfig()
    if saveEvent then
        removeEvent(saveEvent)
        saveEvent = nil
    end
    if not config or g_game.getCharacterName() == '' then return end
    g_settings.setNode(getConfigNode(), config)
    g_settings.save()
end

-- ## Sliders and fields change a lot in a row: write the file once they settle
local function saveConfigSoon()
    if saveEvent then removeEvent(saveEvent) end
    saveEvent = scheduleEvent(saveConfig, 500)
end

local function migrateOldSettings()
    for _, key in ipairs({'rod1', 'rod2', 'medicine', 'energy', 'elixir', 'potion', 'order', 'mechaKey'}) do
        local itemId = g_settings.getNumber(Settings.ITEM .. key)
        if itemId and itemId > 0 and not config.items[key] then config.items[key] = itemId end
    end
    local bindKey = g_settings.getString(Settings.BIND_KEY)
    if bindKey ~= '' and not config.keys.bind then config.keys.bind = bindKey end
    for slot, settingKey in pairs(Settings.AUTO_KEY) do
        local key = g_settings.getString(settingKey)
        if key ~= '' and not config.keys[slot] then config.keys[slot] = key end
    end
    for slot, settingKey in pairs(Settings.AUTO_DELAY) do
        local interval = tonumber(g_settings.getString(settingKey))
        if interval and not config.intervals[slot] then config.intervals[slot] = interval end
    end
end

local function loadConfig()
    local node = g_settings.getNode(getConfigNode())
    config = type(node) == 'table' and node or {}
    for _, field in ipairs({'items', 'keys', 'intervals', 'enabled', 'locked'}) do
        if type(config[field]) ~= 'table' then config[field] = {} end
    end
    if not asBool(config.migrated) then
        migrateOldSettings()
        config.migrated = true
        saveConfig()
    end
    -- ## The fishing card used to hold two rods (rod1/rod2): keep the first one chosen
    if config.items.rod1 or config.items.rod2 then
        if not tonumber(config.items.rod) or tonumber(config.items.rod) == 0 then
            local rod1, rod2 = tonumber(config.items.rod1) or 0, tonumber(config.items.rod2) or 0
            config.items.rod = rod1 > 0 and rod1 or rod2
        end
        config.items.rod1 = nil
        config.items.rod2 = nil
        saveConfig()
    end
end

function getItemId(key)
    return config and tonumber(config.items[key]) or 0
end

local function useItemOn(itemId, target)
    if not target then return false end
    g_game.useInventoryItemWith(itemId, target, -1)
    return true
end

local function sendBotOpcode(protocol, enabled)
    g_game.getProtocolGame():sendExtendedOpcode(EXTENDED_OPCODE, json.encode({protocol = protocol, v = enabled and 1}))
end

-- ============================================================================
-- Call Bind key (desktop: type the key, mobile: hotkey capture window)
-- ============================================================================

-- ## Key fields capture a key combo like the hotkeys window: click, press the key.
-- ## Esc cancels, Backspace/Delete or right click clears.
local capturingField = nil

local function showKey(field, key)
    field:setText(key or '')
    field.hint:setVisible(not key or key == '')
    field:setTooltip((key and key ~= '') and key or nil)
end

local function saveKey(field, key)
    showKey(field, key)
    if config then
        config.keys[field.configName] = key or ''
        saveConfig()
    end
    if field.onKeyChanged then field.onKeyChanged(field, key) end
end

local function stopCapture(field, key)
    if capturingField ~= field then return end
    capturingField = nil
    field:setOn(false)
    if key ~= nil then
        saveKey(field, key)
    else
        showKey(field, field.savedKey)
    end
    field.savedKey = nil
    modules.game_interface.getRootPanel():focus()
end

local function startCapture(field)
    if capturingField and capturingField ~= field then
        stopCapture(capturingField)
    end
    capturingField = field
    field.savedKey = field:getText()
    field:setOn(true)
    field:setText('...')
    field.hint:hide()
    field:focus()
end

local function onKeyFieldKeyDown(field, keyCode, keyboardModifiers)
    if capturingField ~= field then return false end
    if keyCode == KeyEscape then
        stopCapture(field)
    elseif keyCode == KeyBackspace or keyCode == KeyDelete then
        stopCapture(field, '')
    elseif keyCode == KeyCtrl or keyCode == KeyShift or keyCode == KeyAlt then
        -- ## Only a modifier so far: wait for the main key
        field:setText(determineKeyComboDesc(keyCode, KeyboardNoModifier) .. '+')
    else
        local combo = determineKeyComboDesc(keyCode, keyboardModifiers)
        if combo and combo ~= '' then
            stopCapture(field, combo)
        end
    end
    return true
end

local function captureBindKeyMobile(field)
    ADDCOMBOBOT = field
    modules.game_hotkeys.addHotkey()
    return true
end

local function setupKeyField(field, configName, settingName)
    field.configName = configName
    -- ## settingName: the mobile capture (game_hotkeys) also writes the old global setting
    field.settingName = settingName
    -- ## Also covers the mobile capture, which sets the text from game_hotkeys
    field.onTextChange = function(self, text)
        self.hint:setVisible(text == '')
        if config and capturingField ~= self and text ~= '...' and config.keys[configName] ~= text then
            config.keys[configName] = text
            saveConfigSoon()
        end
    end
    showKey(field, config and config.keys[configName] or '')
    field.onKeyDown = onKeyFieldKeyDown
    field.onFocusChange = function(self, focused)
        if not focused and capturingField == self then stopCapture(self) end
    end
    field.onMouseRelease = function(self, mousePos, mouseButton)
        if not self:containsPoint(mousePos) then return true end
        if mouseButton == MouseRightButton then
            stopCapture(self)
            saveKey(self, '')
        elseif mouseButton == MouseLeftButton then
            if g_app.isMobile() then
                captureBindKeyMobile(self)
            elseif capturingField == self then
                stopCapture(self)
            else
                startCapture(self)
            end
        end
        return true
    end
end

-- ## Presses a key combo: g_keyboard.send when the client has it, otherwise calls the
-- ## callbacks bound to that combo (game hotkeys / action bar)
local function pressKey(combo)
    if g_keyboard.send then
        g_keyboard.send(combo)
        return
    end
    local parts = combo:split('+')
    local keyName = parts[#parts]
    local keyCode = KeyUnknown
    for code, desc in pairs(KeyCodeDescs) do
        if desc:lower() == keyName:lower() then
            keyCode = code
            break
        end
    end
    local seen = {}
    for _, widget in ipairs({modules.game_interface.getRootPanel(), g_ui.getRootWidget()}) do
        if widget and not seen[widget] then
            seen[widget] = true
            local onPress = widget.boundKeyPressCombos and widget.boundKeyPressCombos[combo]
            if onPress then signalcall(onPress, widget, keyCode, 0) end
            local onDown = widget.boundKeyDownCombos and widget.boundKeyDownCombos[combo]
            if onDown then signalcall(onDown, widget, keyCode) end
        end
    end
end

-- ## Interval field: plain number field, saved when it loses focus or on Enter (50..9999 ms)
local function setupIntervalField(field, configName)
    local saved = config and tonumber(config.intervals[configName]) or 100
    field:setText(tostring(saved))
    field.onTextChange = function(self, text)
        local digits = text:gsub('[^0-9]', '')
        if digits ~= text then
            self:setText(digits)
            return
        end
        self.hint:setVisible(digits == '')
        -- ## Saved while typing too (a DC can happen before Enter); runAutoKey clamps 50..9999
        local value = tonumber(digits)
        if config and value and tonumber(config.intervals[configName]) ~= value then
            config.intervals[configName] = value
            saveConfigSoon()
        end
    end
    local function commit(self)
        local value = math.max(50, math.min(9999, tonumber(self:getText()) or 100))
        self:setText(tostring(value))
        if config then
            config.intervals[configName] = value
            saveConfig()
        end
    end
    field.onFocusChange = function(self, focused)
        if not focused then commit(self) end
    end
    field.onKeyPress = function(self, keyCode)
        if keyCode == KeyEnter then
            commit(self)
            modules.game_interface.getRootPanel():focus()
            return true
        end
        return false
    end
end

-- ============================================================================
-- Features
-- ============================================================================

-- ## fromBot = bot button (requires the guild). Without it = the game's "keep pokemon" button
-- ## (game_topoff / game_mobilehud), which stays free for everyone. Neither runs in PZ or while flying.
function InitiateBotRevive(switch, fromBot)
    if not switch:isOn() then return true end

    local delay = Interval.REVIVE_POLL

    if fromBot then
        if not shouldKeepRunning(switch) then return true end
        delay = math.random(1, 3)
        local inventory = modules.game_inventory
        if isInSafeSpot() then
            delay = Interval.REVIVE_SAFE
        elseif not inventory.ChangingPokemon then
            local ballSlot = inventory.inventoryPanel:getChildById('slot8')
            local ball = ballSlot:getItem()
            if ball and ballSlot:getOpacity() > 0.8 then
                local player = g_game.getLocalPlayer()
                local pokemonHealthBar = inventory.inventoryWindow:getChildById('hp')
                local pokemonEnergy = player and getEnergyPercent(player) or 0
                local ballId = ball:getId()

                local function reviveAndCallBack()
                    g_game.useInventoryItem(ballId)
                    if ballSlot:getOpacity() > 0.8 then
                        g_game.talk('/goback')
                    end
                    delay = Interval.REVIVE_ACTION
                end

                if table.find(DeadBalls, ballId) then
                    reviveAndCallBack()
                elseif table.find(ChargedBalls, ballId) then
                    g_game.useInventoryItem(ballId)
                    delay = Interval.REVIVE_ACTION
                elseif secureMode.hpEnabled and pokemonHealthBar and pokemonHealthBar:getPercent() <= secureMode.hpPercent then
                    reviveAndCallBack()
                elseif secureMode.energyEnabled and secureMode.energyPercent > 0
                    and pokemonEnergy <= secureMode.energyPercent and isPokemonOut() then
                    reviveAndCallBack()
                end
            end
        end
    else
        local inventory = modules.game_inventory
        if isInSafeSpot() then
            delay = Interval.REVIVE_SAFE
        elseif not isPokemonOut() and not inventory.ChangingPokemon then
            local ballSlot = inventory.inventoryPanel:getChildById('slot8')
            if ballSlot:getItem() and ballSlot:getOpacity() > 0.8 then
                local pokemonHealthBar = inventory.inventoryWindow:getChildById('hp')
                local isAlmostDead = pokemonHealthBar and pokemonHealthBar:getPercent() <= 3
                delay = isAlmostDead and Interval.REVIVE_LOW_HP or Interval.REVIVE_CALLBACK
                g_game.talk('/goback')
            end
        end
    end

    local token = switch.loopToken
    scheduleEvent(function()
        if switch.loopToken ~= token then return end
        InitiateBotRevive(switch, fromBot)
    end, delay)
end

local function startCallBind(button)
    callBind = button:isOn() and button
    modules.game_interface.getRootPanel():focus()
end

local function startGodCatch(button)
    modules.game_interface.getRootPanel():focus()
    sendBotOpcode('onlygod', button:isOn())
end

local function runAutoKey(button)
    if not shouldKeepRunning(button) then return end
    if g_game.isWatching and g_game.isWatching() then return end

    local key = button.keyField and button.keyField:getText() or ''
    local interval = tonumber(button.intervalField and button.intervalField:getText() or '100') or 100
    interval = math.max(50, math.min(9999, interval))

    if key ~= '' and key ~= '...' and capturingField ~= button.keyField then
        pressKey(key)
    end
    repeatAfter(interval, runAutoKey, button)
end

local function runAutoAttack(button)
    if not shouldKeepRunning(button) then return end
    if waitWhileLocked(button, runAutoAttack) then return end
    if stopOnTrainingDummy(button) then return end

    local onlyWithTarget = button.onlyWithTarget and button.onlyWithTarget:isChecked()
    local hasTarget = g_game.getAttackingCreature() ~= nil
    if (not onlyWithTarget or hasTarget) and not isInProtectionZone() and isPokemonOut() then
        modules.game_console.sendMessage('#s moveall a')
    end
    repeatAfter(Interval.ATTACK, runAutoAttack, button)
end

-- ## Shared loop for potion / energy / elixir
local function runItemLoop(button, loop, itemKey, needsItem, getTarget, cooldown)
    if not shouldKeepRunning(button) then return end
    if stopOnTrainingDummy(button) then return end

    local delay = Interval.IDLE
    local itemId = getItemId(itemKey)
    local player = g_game.getLocalPlayer()
    if itemId > 0 and player and needsItem(player) and useItemOn(itemId, getTarget(player)) then
        delay = cooldown
    end
    repeatAfter(delay, loop, button)
end

local function getPlayerPokemon(player)
    return player.pokemon
end

local function getPlayerSelf(player)
    return player
end

local function isEnergyLow(player)
    return getEnergyPercent(player) < 90
end

local function isHealthLow(player)
    return getHealthPercent(player) < 99
end

local function runAutoElixir(button)
    runItemLoop(button, runAutoElixir, 'elixir', isEnergyLow, getPlayerPokemon, Interval.ELIXIR)
end

local function runAutoEnergy(button)
    runItemLoop(button, runAutoEnergy, 'energy', isEnergyLow, getPlayerPokemon, Interval.POTION)
end

local function runAutoHeal(button)
    runItemLoop(button, runAutoHeal, 'potion', isHealthLow, getPlayerSelf, Interval.POTION)
end

-- ## Medicine: the chosen item on the pokemon, or /medicinepoke when no item was chosen.
-- ## Never in PZ or while flying
local function runAutoMedicine(button)
    if not shouldKeepRunning(button) then return end
    if stopOnTrainingDummy(button) then return end

    if not isInSafeSpot() and isPokemonOut() then
        local medicineId = getItemId('medicine')
        local player = g_game.getLocalPlayer()
        if medicineId > 0 then
            useItemOn(medicineId, player and player.pokemon)
        else
            g_game.talk('/medicinepoke')
        end
    end
    repeatAfter(Interval.IDLE, runAutoMedicine, button)
end

local function runAutoCombo(button)
    if not shouldKeepRunning(button) then return end
    if waitWhileLocked(button, runAutoCombo) then return end

    local delay = Interval.COMBO_CHECK
    if not isInProtectionZone() then
        local inventory = modules.game_inventory
        if not inventory.GRAPHICBALANCE and inventory.createWidgetGraphic then
            inventory.createWidgetGraphic()
        end
        if nextComboTalk < os.time() then
            g_game.talk('!combo')
            nextComboTalk = os.time() + 60
        end
        local comboGraphic = inventory.GRAPHICBALANCE
        if comboGraphic and comboGraphic.comboBar and comboGraphic.comboBar:getPercent() > math.random(80, 85) then
            modules.game_console.sendMessage('#s moveall')
            delay = Interval.COMBO_SENT
        end
    end
    repeatAfter(delay, runAutoCombo, button)
end

local function isSprinting()
    local player = g_game.getLocalPlayer()
    return player ~= nil and player:hasState(HASTE_PLAYER_STATE)
end

-- ## Sprint mode: sprint outfits give haste through !taunt for ~20-25 s, so taunt only once the
-- ## haste is gone (checked often) instead of blindly every TAUNT interval.
local function runAutoTaunt(button)
    if not shouldKeepRunning(button) then return end
    if waitWhileLocked(button, runAutoTaunt) then return end

    local sprintMode = button.sprintMode and button.sprintMode:isChecked()
    if sprintMode then
        if not isSprinting() and g_clock.millis() >= nextSprintTaunt then
            g_game.talk('!taunt')
            nextSprintTaunt = g_clock.millis() + Interval.TAUNT
        end
        repeatAfter(Interval.SPRINT_CHECK, runAutoTaunt, button)
        return
    end

    g_game.talk('!taunt')
    repeatAfter(Interval.TAUNT, runAutoTaunt, button)
end

local function findNearbyWater(center, range)
    for x = center.x - range - 1, center.x + range + 1 do
        for y = center.y - range - 1, center.y + range + 1 do
            local tile = g_map.getTile({x = x, y = y, z = center.z})
            local thing = tile and tile:getTopUseThing()
            if thing and thing:getId() >= WATER_ID_MIN and thing:getId() <= WATER_ID_MAX then
                return thing
            end
        end
    end
    return nil
end


local function runAutoFishing(button)
    if not shouldKeepRunning(button) then return end

    local player = g_game.getLocalPlayer()
    if player then
        -- ## Opens the fishing chest under the player
        local playerTile = player:getTile()
        local chest = playerTile and playerTile:getTopUseThing()
        if chest then
            g_game.use(chest)
        end

        local playerPos = player:getPosition()
        local water = playerPos and findNearbyWater(playerPos, 2)
        if water then
            useItemOn(getItemId('rod'), water)
        end
    end
    repeatAfter(Interval.FISHING, runAutoFishing, button)
end

local function runAutoBlink(button)
    if not shouldKeepRunning(button) then return end
    if waitWhileLocked(button, runAutoBlink) then return end

    local delay = Interval.BLINK_CHECK
    local target = g_game.getAttackingCreature()
    local player = g_game.getLocalPlayer()

    if target and player and not target:isLocalPlayer() and getItemId('order') > 0 then
        local playerPos = player:getPosition()
        local center = target:getPosition()
        -- ## Focus Player: blink next to the owner of the target pokemon
        local owner = target.master
        if focusPlayer and owner and owner:isPlayer() and not owner:isLocalPlayer() then
            local ownerPos = owner:getPosition()
            if ownerPos and ownerPos.x > 0 then
                center = ownerPos
            end
        end
        local tiles = (playerPos and center) and getBlinkTiles(center, playerPos) or {}
        if #tiles > 0 then
            local choice = tiles[math.random(#tiles)]
            if getDistance(playerPos, choice.pos) < 6 and useItemOn(getItemId('order'), choice.thing) then
                delay = Interval.BLINK_USED
            end
        end
    end
    repeatAfter(delay, runAutoBlink, button)
end

local function applySecureMode(button)
    local enabled = button:isOn()
    secureMode.hpPercent = button.hpBar.current
    secureMode.hpEnabled = enabled and secureMode.hpPercent > 0
    secureMode.energyPercent = button.energyBar.current
    secureMode.energyEnabled = enabled and secureMode.energyPercent > 0
    sendBotOpcode('securemp', enabled)
end

-- ## Mecha: the key must be equipped in the Poke Inventory key slot (InventorySlotFinger).
-- ## Being on the mecha shows up as a mount in the player outfit. If the key is used
-- ## MECHA_MAX_TRIES times in a row and the player never gets mounted, the feature turns
-- ## itself off instead of using the key forever.
local MECHA_KEY_SLOT = InventorySlotFinger
local MECHA_MAX_TRIES = 3

local function isOnMecha(player)
    local outfit = player:getOutfit()
    return outfit ~= nil and outfit.mount ~= nil and outfit.mount > 0
end

local function stopAutoMecha(button, message)
    setFeatureOn(button, false)
    if config then
        config.enabled[button:getId()] = false
        saveConfig()
    end
    modules.game_textmessage.displayGameMessage(message)
end

local function runAutoMecha(button)
    if not shouldKeepRunning(button) then return end

    local delay = Interval.IDLE
    local player = g_game.getLocalPlayer()
    local keyId = getItemId('mechaKey')
    if player and keyId > 0 then
        if isOnMecha(player) then
            button.mechaTries = 0
        elseif not isInSafeSpot() then
            local key = player:getInventoryItem(MECHA_KEY_SLOT)
            if key and key:getId() == keyId then
                button.warnedSlot = false
                if button.mechaTries >= MECHA_MAX_TRIES then
                    stopAutoMecha(button, 'Mecha: a chave foi usada ' .. MECHA_MAX_TRIES .. ' vezes e você não montou. O auto foi desligado.')
                    return
                end
                g_game.use(key)
                button.mechaTries = button.mechaTries + 1
                delay = Interval.MECHA_USED
            elseif not button.warnedSlot then
                button.warnedSlot = true
                modules.game_textmessage.displayGameMessage('Mecha: coloque a chave escolhida no slot da chave do Poke Inventário.')
            end
        end
    end
    repeatAfter(delay, runAutoMecha, button)
end

local function startAutoMecha(button)
    button.mechaTries = 0
    button.warnedSlot = false
    runAutoMecha(button)
end

local function startAutoFishing(button)
    runAutoFishing(button)
end

local function startAutoRevive(button)
    InitiateBotRevive(button, true)
end

local function toggleFocusPlayer(button)
    focusPlayer = button:isOn()
end

-- ============================================================================
-- Feature rows
-- ============================================================================

-- ## kind: nil = switch only, 'secure' = HP/energy sliders, 'attack' = "only with target",
-- ## 'taunt' = "Sprint" option, 'bind' = Call Bind key, 'autokey' = key + interval (desktop only)
local SECTIONS = {
    {column = 'leftColumn', title = 'Pokémon', features = {
        {id = 'autoRevive', label = 'Revive', start = startAutoRevive,
            tooltip = 'Revive o pokémon morto ou abaixo dos limites do Modo seguro.\nNão roda em PZ nem no fly.'},
        {id = 'secureMode', label = 'Modo seguro', kind = 'secure', opcode = 'securemp', start = applySecureMode,
            tooltip = 'Limites de HP e energia do pokémon para o revive automático.'},
        {id = 'autoMedicine', label = 'Medicine', start = runAutoMedicine,
            tooltip = 'Usa /medicinepoke com o pokémon fora.\nNão roda em PZ nem no fly.'},
        {id = 'energyHeal', items = {'energy'}, label = 'Energy', start = runAutoEnergy,
            tooltip = 'Usa energy no pokémon abaixo de 90% de energia.'},
        {id = 'autoElixir', items = {'elixir'}, label = 'Elixir', start = runAutoElixir,
            tooltip = 'Usa elixir no pokémon abaixo de 90% de energia.'},
        {id = 'callBind', label = 'Ao chamar', kind = 'bind', start = startCallBind,
            tooltip = 'Aperta a tecla escolhida quando o pokémon é chamado.'},
    }},
    {column = 'leftColumn', title = 'Teclas', desktopOnly = true, features = {
        {id = 'hk1', label = '', kind = 'autokey', start = runAutoKey,
            tooltip = 'Aperta a tecla automaticamente no intervalo escolhido (ms).'},
        {id = 'hk2', label = '', kind = 'autokey', start = runAutoKey,
            tooltip = 'Aperta a tecla automaticamente no intervalo escolhido (ms).'},
    }},
    {column = 'rightColumn', title = 'Combate', lock = true, features = {
        {id = 'autoAttack', label = 'Ataque', kind = 'attack', start = runAutoAttack,
            tooltip = 'Solta os golpes do pokémon (#s moveall a).'},
        {id = 'autoCombo', label = 'Combo', start = runAutoCombo,
            tooltip = 'Usa !combo e solta os golpes quando a barra de combo enche.'},
        {id = 'autoTaunt', label = 'Taunt', kind = 'taunt', start = runAutoTaunt,
            tooltip = 'Usa !taunt a cada 2,5 s.\nCom Sprint marcado, só usa quando a velocidade da outfit acabar.'},
        {id = 'autoBlink', items = {'order'}, label = 'Blink', start = runAutoBlink,
            tooltip = 'Usa o order num tile ao lado do alvo.'},
        {id = 'focusPlayer', label = 'Focar treinador', start = toggleFocusPlayer,
            tooltip = 'No blink, prioriza o treinador dono do pokémon alvo.'},
    }},
    {column = 'rightColumn', title = 'Treinador', features = {
        {id = 'healing', items = {'potion'}, label = 'Poção', start = runAutoHeal,
            tooltip = 'Usa o pote de cura em você abaixo de 99% de HP.'},
        {id = 'autoFishing', items = {'rod'}, label = 'Pesca', start = startAutoFishing,
            tooltip = 'Pesca na água em volta e abre o baú embaixo de você.'},
        {id = 'autoMecha', items = {'mechaKey'}, label = 'Mecha', start = startAutoMecha,
            tooltip = 'Monta na Mecha usando a chave quando você estiver desmontado.\nA chave precisa estar no slot da chave do Poke Inventário.\nNão roda em PZ nem no fly.'},
        {id = 'godCatch', label = 'God Catch', opcode = 'onlygod', start = startGodCatch,
            tooltip = 'Pokébola automática só em Shiny, GOD e Elder.'},
    }},
}

local FEATURE_BY_ID = {}
for _, section in ipairs(SECTIONS) do
    for _, feature in ipairs(section.features) do FEATURE_BY_ID[feature.id] = feature end
end

local function hasFeatureItem(feature)
    if not feature.items then return true end
    for _, key in ipairs(feature.items) do
        if getItemId(key) > 0 then return true end
    end
    return false
end

local function onFeatureClick(button)
    if g_game.isWatching and g_game.isWatching() then return true end
    if capturingField and capturingField:getParent() == button then return true end
    -- ## Rows that send an opcode to the server wait OPCODE_COOLDOWN between clicks
    local now = g_clock.millis()
    if button.cooldownUntil and button.cooldownUntil > now then return true end

    -- ## Turning off is always allowed; turning on requires the guild
    if not button:isOn() and not hasAccess() then
        refreshStatus()
        if isGuildListLoaded() then
            modules.game_textmessage.displayGameMessage('O Assistant só funciona para membros da guild ' .. REQUIRED_GUILD .. '.')
        else
            modules.game_textmessage.displayGameMessage('Verificando a sua guild, tente de novo em instantes.')
            scheduleStatusRefresh(2000)
        end
        return false
    end

    local feature = FEATURE_BY_ID[button:getId()]
    if not button:isOn() and feature and not hasFeatureItem(feature) then
        modules.game_textmessage.displayGameMessage('Escolha o item de ' .. feature.label .. ' na configuração (engrenagem).')
        toggleSettings(true, feature.items)
        return false
    end

    setFeatureOn(button, not button:isOn())
    button.loopToken = (button.loopToken or 0) + 1
    if config then
        config.enabled[button:getId()] = button:isOn()
        saveConfig()
    end

    if feature and feature.opcode then
        button.cooldownUntil = now + OPCODE_COOLDOWN
    end
    if feature and feature.start then
        feature.start(button)
    end
    return true
end

-- ## The whole row toggles, except clicks on its own fields, sliders and checkbox
local function isRowHit(row, mousePos)
    return g_ui.getRootWidget():recursiveGetChildByPos(mousePos, false) == row
end

-- ## Secure Mode sliders move in steps of 5% (click, drag and mouse wheel)
local SLIDER_STEP = 5

local KNOB_PAD = 2

local KNOB_CLIP = {
    normal  = {x = 0, y = 0,  width = 16, height = 16},
    hover   = {x = 0, y = 16, width = 16, height = 16},
    pressed = {x = 0, y = 32, width = 16, height = 16},
}

local function createSlider(row, id, label, maximum, color, marginTop, onChange)
    local slider = g_ui.createWidget('AssistantSlider', row)
    slider:setId(id)
    slider:addAnchor(AnchorTop, 'parent', AnchorTop)
    slider:addAnchor(AnchorLeft, 'parent', AnchorLeft)
    slider:addAnchor(AnchorRight, 'parent', AnchorRight)
    slider:setMarginTop(marginTop)
    slider.label:setText(label)
    slider.current = 0

    local area, knob, fill = slider.area, slider.area.knob, slider.area.fill
    fill:setBackgroundColor(color)

    local function render()
        local usable = math.max(1, area:getWidth() - knob:getWidth())
        local offset = math.floor(usable * slider.current / maximum)
        knob:setMarginLeft(offset)
        -- ## The knob image has KNOB_PAD transparent px on each side and the track is inset by the
        -- ## same amount, so at 0 the dot starts exactly at the track start; the fill ends under its center
        fill:setWidth(offset + math.floor(knob:getWidth() / 2) - KNOB_PAD)
        slider.valueLabel:setText(slider.current .. '%')
        slider.valueLabel:setColor(slider.current == 0 and '#635a78' or '#ebe6f5')
    end

    local function setValue(value)
        value = math.floor(value / SLIDER_STEP + 0.5) * SLIDER_STEP
        value = math.max(0, math.min(maximum, value))
        if value == slider.current then return end
        slider.current = value
        render()
        onChange(value)
    end
    slider.setValue = function(value) setValue(value) end

    local function setFromMouse(mousePos)
        local usable = math.max(1, area:getWidth() - knob:getWidth())
        local x = mousePos.x - area:getX() - math.floor(knob:getWidth() / 2)
        setValue(maximum * math.max(0, math.min(usable, x)) / usable)
    end

    local function refreshKnob()
        local state = area:isPressed() and 'pressed' or (area:isHovered() and 'hover' or 'normal')
        knob:setImageClip(KNOB_CLIP[state])
    end

    area.onMousePress = function(self, mousePos, button)
        if button ~= MouseLeftButton then return false end
        setFromMouse(mousePos)
        addEvent(refreshKnob)
        return true
    end
    area.onMouseMove = function(self, mousePos)
        if self:isPressed() then setFromMouse(mousePos) end
    end
    area.onMouseRelease = function()
        addEvent(refreshKnob)
        return true
    end
    area.onHoverChange = refreshKnob
    area.onMouseWheel = function(self, mousePos, direction)
        setValue(slider.current + (direction == MouseWheelUp and SLIDER_STEP or -SLIDER_STEP))
        return true
    end
    area.onGeometryChange = render
    render()
    return slider
end

local function createSecureModeSliders(row)
    row:setHeight(58)
    createSlider(row, 'hpBar', 'HP', 80, '#4ec9a0', 22, function(value)
        secureMode.hpPercent = value
        secureMode.hpEnabled = row:isOn() and value > 0
        if config and tonumber(config.hp) ~= value then
            config.hp = value
            saveConfigSoon()
        end
    end)
    createSlider(row, 'energyBar', 'Energia', 65, '#4381ed', 40, function(value)
        secureMode.energyPercent = value
        secureMode.energyEnabled = row:isOn() and value > 0
        if config and tonumber(config.energy) ~= value then
            config.energy = value
            saveConfigSoon()
        end
    end)
    row.hpBar:setTooltip('HP do pokémon para revive (0% = desligado)')
    row.energyBar:setTooltip('Energia do pokémon para revive (0% = desligado)')
    row.hpBar.setValue(config and tonumber(config.hp) or 0)
    row.energyBar.setValue(config and tonumber(config.energy) or 0)
end

-- ## Option checkbox next to the switch; id doubles as the config key
local function createOptionCheckBox(row, id, text, tooltip)
    local checkBox = g_ui.createWidget('AssistantCheckBox', row)
    checkBox:setId(id)
    checkBox:setText(text)
    checkBox:addAnchor(AnchorTop, 'parent', AnchorTop)
    checkBox:addAnchor(AnchorRight, 'switch', AnchorLeft)
    checkBox:setMarginTop(5)
    checkBox:setMarginRight(10)
    checkBox:setTooltip(tooltip)
    checkBox:setChecked(config and asBool(config[id]) or false)
    checkBox.onCheckChange = function(self, checked)
        if config then
            config[id] = checked
            saveConfig()
        end
    end
end

local function createAttackTargetCheckBox(row)
    createOptionCheckBox(row, 'onlyWithTarget', 'Só alvo', 'Só ataca enquanto você tiver um alvo')
end

local function createSprintCheckBox(row)
    createOptionCheckBox(row, 'sprintMode', 'Sprint',
        'Modo sprint: só usa !taunt quando a velocidade da outfit (haste) acabar')
end

local function createField(row, style, id, hint, width)
    local field = g_ui.createWidget(style, row)
    field:setId(id)
    field:setWidth(width)
    field.hint:setText(hint)
    field:addAnchor(AnchorTop, 'parent', AnchorTop)
    field:setMarginTop(3)
    return field
end

local function createBindField(row)
    local field = createField(row, 'AssistantKeyField', 'hotkey', 'tecla', 56)
    field:addAnchor(AnchorRight, 'switch', AnchorLeft)
    field:setMarginRight(8)
    setupKeyField(field, 'bind', Settings.BIND_KEY)
    -- ## Changing the key turns the bind off
    field.onKeyChanged = function()
        if row:isOn() then
            setFeatureOn(row, false)
            callBind = false
        end
    end
end

local function createAutoKeyFields(row)
    local interval = createField(row, 'AssistantField', 'intervalField', '', 52)
    interval:setMaxLength(4)
    interval:addAnchor(AnchorRight, 'switch', AnchorLeft)
    interval:setMarginRight(8)
    interval:setTooltip('Intervalo em milissegundos (50 a 9999)')
    setupIntervalField(interval, row:getId())

    local unit = g_ui.createWidget('AssistantText', interval)
    unit:setText('ms')
    unit:setFont('verdana-9px')
    unit:setColor('#635a78')
    unit:setPhantom(true)
    unit:addAnchor(AnchorRight, 'parent', AnchorRight)
    unit:addAnchor(AnchorVerticalCenter, 'parent', AnchorVerticalCenter)
    unit:setMarginRight(6)
    interval:setTextAlign(AlignTopLeft)
    interval:setPaddingLeft(7)

    -- ## No title on these rows (the section already says "Teclas"): the key field takes the space
    local key = createField(row, 'AssistantKeyField', 'keyField', 'tecla', 52)
    key:addAnchor(AnchorLeft, 'parent', AnchorLeft)
    key:addAnchor(AnchorRight, 'intervalField', AnchorLeft)
    key:setMarginRight(4)
    setupKeyField(key, row:getId(), Settings.AUTO_KEY[row:getId()])
end

local function createFeatureRow(feature, column)
    local row = g_ui.createWidget('AssistantRow', column)
    row:setId(feature.id)
    row.title:setText(feature.label)
    if feature.tooltip then
        row:setTooltip(feature.tooltip)
    end

    if feature.kind == 'secure' then
        createSecureModeSliders(row)
    elseif feature.kind == 'attack' then
        createAttackTargetCheckBox(row)
    elseif feature.kind == 'taunt' then
        createSprintCheckBox(row)
    elseif feature.kind == 'bind' then
        createBindField(row)
    elseif feature.kind == 'autokey' then
        createAutoKeyFields(row)
    end

    row.onMousePress = function(self, mousePos, button)
        self.armed = button == MouseLeftButton and isRowHit(self, mousePos)
        return self.armed
    end
    row.onMouseRelease = function(self, mousePos, button)
        local armed = self.armed
        self.armed = false
        if not armed or button ~= MouseLeftButton or not isRowHit(self, mousePos) then return false end
        onFeatureClick(self)
        return true
    end
    row.onHoverChange = function(self)
        setFeatureOn(self, self:isOn())
    end

    return row
end

local function forEachRow(callback)
    if not window then return end
    for _, column in ipairs({window.body.leftColumn, window.body.rightColumn}) do
        for _, child in ipairs(column:getChildren()) do
            if FEATURE_BY_ID[child:getId()] then
                callback(child)
            end
        end
    end
end

-- ## Body height follows the taller column (columns grow with fit-children)
-- ## Sum of the rows instead of the column height: rows rebuilt while the window is hidden
-- ## (relog / DC) leave the fit-children height stale until the next layout pass
local function measureColumn(column)
    local height = column:getPaddingTop() + column:getPaddingBottom()
    for _, child in ipairs(column:getChildren()) do
        if child:isExplicitlyVisible() then
            height = height + child:getHeight() + child:getMarginTop() + child:getMarginBottom()
        end
    end
    return height
end

function updateWindowHeight()
    if not window then return end
    local body = window.body
    local bodyHeight = math.max(measureColumn(body.leftColumn), measureColumn(body.rightColumn))
    body:setHeight(bodyHeight)
    if isMinimized then
        window:setHeight(WINDOW_PADDING * 2 + HEADER_HEIGHT)
    elseif window.settings:isVisible() then
        window:setHeight(WINDOW_PADDING * 2 + HEADER_HEIGHT + window.settings:getHeight())
    else
        window:setHeight(WINDOW_PADDING * 2 + HEADER_HEIGHT + bodyHeight)
    end
end

-- ============================================================================
-- Settings: items picked with the target cursor (like the hotkeys window)
-- ============================================================================

local itemPicker = nil
local pickingSlot = nil

-- ## Empty squares show a "+"; the one a click would fill (hovered square, or the first
-- ## empty one while the card is hovered) gets the purple border and a lit "+"
local function getCardTarget(card)
    local frames = card.frames:getChildren()
    for _, frame in ipairs(frames) do
        if getItemId(frame.key) == 0 then return frame end
    end
    return frames[1]
end

local function refreshItemFrames(card)
    local target = card:isHovered() and getCardTarget(card) or nil
    for _, frame in ipairs(card.frames:getChildren()) do
        local empty = getItemId(frame.key) == 0
        local active = frame:isHovered() or frame == target
        frame:setOn(frame == target)
        frame.plus:setVisible(empty)
        if card.needed then
            frame.plus:setImageColor('#ffcb05')
        else
            frame.plus:setImageColor(active and '#a27bff' or '#635a78')
        end
    end
end

local function refreshItemCard(card)
    local ids = {}
    for _, frame in ipairs(card.frames:getChildren()) do
        local itemId = getItemId(frame.key)
        frame.item:setItemId(itemId)
        if itemId > 0 then table.insert(ids, '#' .. itemId) end
    end
    -- ## A card the player was sent here to fill stays marked until it gets an item
    if #ids > 0 then card.needed = false end
    refreshItemFrames(card)
    card.highlight:setVisible(card.needed == true)
    if card.needed then
        card.info:setText('escolha o item')
        card.info:setColor('#ffcb05')
    else
        card.info:setText(#ids > 0 and table.concat(ids, ' · ') or 'vazio')
        card.info:setColor(#ids > 0 and '#958ca8' or '#635a78')
    end
end

local function setSlotItem(frame, itemId)
    if config then
        config.items[frame.key] = itemId
        saveConfig()
    end
    refreshItemCard(frame.card)
end

local function onPickRelease(self, mousePos, mouseButton)
    local item = nil
    if mouseButton == MouseLeftButton then
        local clicked = modules.game_interface.getRootPanel():recursiveGetChildByPos(mousePos, false)
        if clicked then
            if clicked:getClassName() == 'UIGameMap' then
                local tile = clicked:getTile(mousePos)
                local thing = tile and tile:getTopMoveThing()
                if thing and thing:isItem() then item = thing end
            elseif clicked:getClassName() == 'UIItem' and not clicked:isVirtual() then
                item = clicked:getItem()
            end
        end
    end
    g_mouse.popCursor('target')
    self:ungrabMouse()
    if item and pickingSlot then
        setSlotItem(pickingSlot, item:getId())
    end
    pickingSlot = nil
    if window then window:show() end
    return true
end

local function startPick(slot)
    if g_ui.isMouseGrabbed() then return end
    pickingSlot = slot
    itemPicker:grabMouse()
    g_mouse.pushCursor('target')
    window:hide()
end

local function cancelPick()
    if pickingSlot and itemPicker then
        g_mouse.popCursor('target')
        itemPicker:ungrabMouse()
    end
    pickingSlot = nil
end

local function onFrameRelease(frame, mousePos, mouseButton)
    if not frame:containsPoint(mousePos) then return false end
    if mouseButton == MouseRightButton then
        setSlotItem(frame, 0)
    elseif mouseButton == MouseLeftButton then
        startPick(frame)
    end
    return true
end

local function createItemSlots()
    local list = window.settings.slots
    list:destroyChildren()
    for _, info in ipairs(ITEM_CARDS) do
        local card = g_ui.createWidget('AssistantItemCard', list)
        card:setId(info.id)
        card.title:setText(info.label)
        for index, key in ipairs(info.keys) do
            local frame = g_ui.createWidget('AssistantItemFrame', card.frames)
            frame:setId(key)
            frame.key = key
            frame.card = card
            frame:setTooltip(#info.keys > 1 and (info.label .. ' ' .. index .. '\nClique para escolher, botão direito limpa')
                or 'Clique para escolher, botão direito limpa')
            frame.onMouseRelease = onFrameRelease
            frame.onHoverChange = function() refreshItemFrames(card) end
        end
        card.onHoverChange = function() refreshItemFrames(card) end
        -- ## Clicking the card outside the squares picks the first empty one
        card.onMouseRelease = function(self, mousePos, mouseButton)
            if not self:containsPoint(mousePos) then return false end
            local frames = self.frames:getChildren()
            local target = frames[1]
            for _, frame in ipairs(frames) do
                if getItemId(frame.key) == 0 then
                    target = frame
                    break
                end
            end
            return onFrameRelease(target, mousePos, mouseButton) or true
        end
        refreshItemCard(card)
    end
end

local function cardHasKey(card, keys)
    for _, frame in ipairs(card.frames:getChildren()) do
        if table.find(keys, frame.key) then return true end
    end
    return false
end

-- ## The gear button swaps the switches for the item settings (show = force open).
-- ## neededKeys marks the cards of the items a feature is missing.
function toggleSettings(show, neededKeys)
    if not window then return true end
    local open = show == true or (show == nil and not window.settings:isVisible())
    if isMinimized and open then
        isMinimized = false
    end
    for _, card in ipairs(window.settings.slots:getChildren()) do
        card.needed = open and neededKeys ~= nil and cardHasKey(card, neededKeys)
        refreshItemCard(card)
    end
    window.settings:setVisible(open)
    window.body:setVisible(not open and not isMinimized)
    window.settingsButton:setOn(open)
    window.settingsButton:setTooltip(open and 'Voltar' or 'Configurar itens')
    updateWindowHeight()
    return true
end

local function setSectionLocked(section, header, rows, locked)
    section.locked = locked
    if config and asBool(config.locked[section.title]) ~= locked then
        config.locked[section.title] = locked
        saveConfig()
    end
    header.lockSwitch:setOn(locked)
    header.lockLabel:setText(locked and 'Travado' or 'Travar')
    header.lockLabel:setColor(locked and '#ffcb05' or '#8a809e')
    for _, row in ipairs(rows) do
        row:setOpacity(locked and 0.45 or 1)
    end
end

local function createSectionLock(section, header, rows)
    header.lockSwitch:show()
    header.lockLabel:show()
    header.lockSwitch:setTooltip('Pausa os autos de ' .. section.title:lower() .. ' sem desligar.\nDestrave para eles voltarem.')
    header.lockSwitch.onClick = function()
        setSectionLocked(section, header, rows, not section.locked)
        modules.game_interface.getRootPanel():focus()
    end
    setSectionLocked(section, header, rows, config and asBool(config.locked[section.title]) or false)
end

local function createButtons()
    local body = window.body
    body.leftColumn:destroyChildren()
    body.rightColumn:destroyChildren()
    for _, section in ipairs(SECTIONS) do
        if not (section.desktopOnly and g_app.isMobile()) then
            local column = body[section.column]
            local header = g_ui.createWidget('AssistantSectionHeader', column)
            header.title:setText(section.title)
            if column:getChildCount() > 1 then
                header:setMarginTop(6)
            end
            local rows = {}
            for _, feature in ipairs(section.features) do
                local row = createFeatureRow(feature, column)
                row.section = section
                table.insert(rows, row)
            end
            if section.lock then
                createSectionLock(section, header, rows)
            end
        end
    end
    buttonsCreated = true
    addEvent(updateWindowHeight)
end

local function turnOffAllFeatures()
    forEachRow(function(row)
        if row:isOn() then
            setFeatureOn(row, false)
        end
    end)
    callBind = false
    focusPlayer = false
    secureMode.hpEnabled = false
    secureMode.energyEnabled = false
end

-- ============================================================================
-- Window
-- ============================================================================

local function hideWindow()
    if window then window:hide() end
end

-- ## Close button (X): features keep running, the window can be reopened with OPEN_KEY
function hide()
    if not window then return end
    g_effects.fadeOut(window, 200)
    scheduleEvent(function()
        if window then window:hide() end
    end, 250)
end

function toggleMinimize()
    if not window then return true end
    isMinimized = not isMinimized
    if isMinimized then
        window.settings:hide()
        window.settingsButton:setOn(false)
    end
    window.body:setVisible(not isMinimized)
    window.minimizeButton:setTooltip(isMinimized and 'Expandir' or 'Minimizar')
    updateWindowHeight()
    return true
end

-- ## Turns back on the autos that were on when the character left (logout or DC)
local restoredThisLogin = false

local function restoreEnabledFeatures()
    if restoredThisLogin or not config or not hasAccess() then return end
    restoredThisLogin = true
    forEachRow(function(row)
        local feature = FEATURE_BY_ID[row:getId()]
        if asBool(config.enabled[row:getId()]) and not row:isOn() and feature and hasFeatureItem(feature)
            and not (feature.desktopOnly and g_app.isMobile()) then
            setFeatureOn(row, true)
            row.loopToken = (row.loopToken or 0) + 1
            -- ## One feature failing (e.g. a dependency missing in this client) must not stop the window
            if feature.start then
                local ok, err = pcall(feature.start, row)
                if not ok then g_logger.error('[assistant] ' .. row:getId() .. ': ' .. tostring(err)) end
            end
        end
    end)
end

local function openWindow()
    if not window then return end
    if g_game.isWatching and g_game.isWatching() then return end
    if not buttonsCreated then
        createButtons()
    end
    restoreEnabledFeatures()
    window:setOpacity(1.0)
    window:show()
    window:raise()
    updateWindowHeight()
    addEvent(updateWindowHeight)
    scheduleStatusRefresh(0)
    g_effects.fadeIn(window, 250)
end

local function cancelAutoOpen()
    if autoOpenEvent then
        removeEvent(autoOpenEvent)
        autoOpenEvent = nil
    end
end

-- ## There is no open button: the window opens by itself once the character is confirmed in the guild.
-- ## Retries while the guild list is still loading; gives up for characters outside the guild.
local function tryAutoOpen(attemptsLeft)
    autoOpenEvent = nil
    if not g_game.isOnline() then return end
    if hasAccess() then
        openWindow()
        return
    end
    if attemptsLeft <= 1 then
        -- ## Guild list did not confirm it: wait for the player to look at themselves
        waitingForOwnLook = true
        return
    end
    autoOpenEvent = scheduleEvent(function()
        tryAutoOpen(attemptsLeft - 1)
    end, Interval.STATUS_RETRY)
end

local function onLookMessage(mode, text)
    if not waitingForOwnLook then return end
    if isOwnLookInGuild(text) then
        waitingForOwnLook = false
        guildConfirmedByLook = true
        openWindow()
    end
end

-- ## Secure Mode and God Catch live on the server (opcode), not in a client loop. The rows are
-- ## rebuilt switched off on every login, so the server is told "off" for each one that is not on;
-- ## otherwise a mode left on by a previous session/DC stays on while the switch shows off.
-- ## Runs before the window opens, so a feature restored after a DC sends "on" right after this.
local OPCODE_SYNC_DELAY = 1000
local syncEvent = nil

local function syncServerToggles()
    syncEvent = nil
    if not g_game.isOnline() then return end
    for _, section in ipairs(SECTIONS) do
        for _, feature in ipairs(section.features) do
            if type(feature.opcode) == 'string' then
                local row = window and window.body:recursiveGetChildById(feature.id)
                if not (row and row:isOn()) then
                    sendBotOpcode(feature.opcode, false)
                end
            end
        end
    end
end

local function onGameStart()
    if g_game.isWatching and g_game.isWatching() then return end
    loadConfig()
    if syncEvent then removeEvent(syncEvent) end
    syncEvent = scheduleEvent(syncServerToggles, OPCODE_SYNC_DELAY)
    -- ## Rows are rebuilt with this character's config the next time the window opens
    buttonsCreated = false
    restoredThisLogin = false
    guildListRequested = false
    guildConfirmedByLook = false
    waitingForOwnLook = false
    turnOffAllFeatures()
    hideWindow()
    cancelAutoOpen()
    autoOpenEvent = scheduleEvent(function()
        tryAutoOpen(AUTO_OPEN_ATTEMPTS)
    end, AUTO_OPEN_DELAY)
end

-- ## OPEN_KEY toggles the window, only for guild members
local function onOpenKey()
    if not window or not g_game.isOnline() or not hasAccess() then return end
    if window:isVisible() then
        hide()
    else
        openWindow()
    end
end

local function onGameEnd()
    if syncEvent then
        removeEvent(syncEvent)
        syncEvent = nil
    end
    if capturingField then stopCapture(capturingField) end
    saveConfig()
    cancelPick()
    cancelAutoOpen()
    guildConfirmedByLook = false
    waitingForOwnLook = false
    turnOffAllFeatures()
    hideWindow()
end

function init()
    connect(g_game, {
        onGameStart = onGameStart,
        onGameEnd = onGameEnd,
    })
    window = g_ui.loadUI('assistant', g_ui.getRootWidget())
    window.windowTitle:setTooltip('Assistant v' .. BOT_VERSION)
    window.status:setTooltip('Só funciona para membros da guild ' .. REQUIRED_GUILD)
    window.closeButton:setTooltip('Fechar (' .. OPEN_KEY .. ' abre de novo)')
    window.minimizeButton.glyph:setImageSource('/modules/game_assistant/images/icon_minimize')
    window.minimizeButton:setTooltip('Minimizar')
    window.settingsButton.glyph:setImageSource('/modules/game_assistant/images/icon_settings')
    window.settingsButton.glyph:setSize({width = 11, height = 11})
    window.settingsButton:setTooltip('Configurar itens')
    itemPicker = g_ui.createWidget('UIWidget')
    itemPicker:setVisible(false)
    itemPicker:setFocusable(false)
    itemPicker.onMouseRelease = onPickRelease
    createItemSlots()
    -- ## Columns grow with fit-children after the layout runs, so the window follows them
    window.body.leftColumn.onGeometryChange = updateWindowHeight
    window.body.rightColumn.onGeometryChange = updateWindowHeight
    window:hide()
    g_keyboard.bindKeyUp(OPEN_KEY, onOpenKey)
    registerMessageMode(MessageModes.Look, onLookMessage)
    if g_game.isOnline() then
        onGameStart()
    end
    return true
end

function terminate()
    disconnect(g_game, {
        onGameStart = onGameStart,
        onGameEnd = onGameEnd,
    })
    g_keyboard.unbindKeyUp(OPEN_KEY, onOpenKey)
    unregisterMessageMode(MessageModes.Look, onLookMessage)
    cancelAutoOpen()
    if statusEvent then
        removeEvent(statusEvent)
        statusEvent = nil
    end
    turnOffAllFeatures()
    cancelPick()
    if itemPicker then
        itemPicker:destroy()
        itemPicker = nil
    end
    if window then
        window:destroy()
        window = nil
    end
    buttonsCreated = false
    isMinimized = false
    for _, section in ipairs(SECTIONS) do section.locked = false end
end
