function init()
  -- add manually your shaders from /data/shaders

  -- map shaders
  g_shaders.createShader("map_default", "/shaders/map_default_vertex", "/shaders/map_default_fragment")  

  -- qualidade "HD xBR" (opção Gráficos > Qualidade do mapa): o C++ usa este shader quando o mapa não tem outro
  g_shaders.createShader("map_xbr", "/shaders/map_default_vertex", "/shaders/map_xbr_fragment")

  g_shaders.createShader("map_rainbow", "/shaders/map_rainbow_vertex", "/shaders/map_rainbow_fragment")
  g_shaders.addTexture("map_rainbow", "/images/shaders/rainbow.png")

  -- use modules.game_interface.gameMapPanel:setShader("map_rainbow") to set shader

  -- outfit shaders
  g_shaders.createOutfitShader("outfit_default", "/shaders/outfit_default_vertex", "/shaders/outfit_default_fragment")
  -- sem o contorno preto da arte (retrato do NPC no game_npcdialog)
  g_shaders.createOutfitShader("outfit_nooutline", "/shaders/outfit_default_vertex", "/shaders/outfit_nooutline_fragment")

  g_shaders.createOutfitShader("outfit_rainbow", "/shaders/outfit_rainbow_vertex", "/shaders/outfit_rainbow_fragment")
  g_shaders.addTexture("outfit_rainbow", "/images/shaders/rainbow.png")

  -- auras das formas (modules/game_creatureforms): chama em volta da criatura, desenhada na margem que o client deixa
  -- em volta da sprite; funcionam junto com a escala da criatura (baby). Todas usam o mesmo vertex
  -- aura com a cor por parametro: o outfit usa "outfit_aura#rrggbb..." (ver game_creatureforms)
  g_shaders.createOutfitShader("outfit_aura", "/shaders/outfit_outline_ultra", "/shaders/outfit_aura")

  -- you can use creature:setOutfitShader("outfit_rainbow") to set shader

end

function terminate()
end


