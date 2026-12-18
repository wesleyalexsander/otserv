function init()
  scheduleEvent(function()
    EnterGame.doLogin('admin', 'admin', nil, Servers['OTServ Local'])
    local function tryLogin(n) if not pcall(CharacterList.doLogin) and n > 0 then scheduleEvent(function() tryLogin(n - 1) end, 1500) end end
    scheduleEvent(function() tryLogin(10) end, 2500)
  end, 2000)
end
