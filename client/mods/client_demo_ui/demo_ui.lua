demoWindow = nil

function init()
  demoWindow = g_ui.displayUI('demo_ui')
  demoWindow.healthCard.bar:setPercent(72)
  demoWindow.manaCard.bar:setPercent(45)
  demoWindow:hide()
  g_keyboard.bindKeyDown('Ctrl+Shift+D', toggle)
end

function terminate()
  g_keyboard.unbindKeyDown('Ctrl+Shift+D')
  if demoWindow then
    demoWindow:destroy()
    demoWindow = nil
  end
end

function toggle()
  if demoWindow:isVisible() then
    demoWindow:hide()
  else
    demoWindow:show()
    demoWindow:raise()
    demoWindow:focus()
  end
end
