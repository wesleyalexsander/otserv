function init()
  -- add manually your shaders from /data/shaders

  -- map shaders
  g_shaders.createShader("map_default", "/shaders/map_default_vertex", "/shaders/map_default_fragment")  

  -- qualidade "HD" (opção Gráficos > Qualidade do mapa): o C++ usa este shader quando o mapa não tem outro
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

  -- shaders que o jogador escolhe para o personagem e o Pokémon (modules/game_outfitshaders); o nome é "outfit_" + id
  for _, id in ipairs({ "gold", "chrome", "shadow", "frost", "spectral", "prism", "stardust", "glitch", "stone", "neon",
      "kyuubi", "susanoo", "gearfive", "geartwo", "hollow", "blackflash", "waterbreath", "thunderbreath",
      "flash", "reverseflash", "zoom", "savitar",
      "sage", "sharingan", "rinnegan", "chidori", "rasengan", "eightgates", "cursemark", "amaterasu",
      "ssjtwo", "ssjfour", "ssjgod", "ssjblue", "ultrainstinct", "ultraego", "legendary", "kamehameha",
      "flashvibrate",
      "halloween", "natal", "anonovo", "pascoa", "namorados", "carnaval", "festajunina", "crystal" }) do
    g_shaders.createOutfitShader("outfit_" .. id, "/shaders/outfit_outline_ultra", "/shaders/outfit_" .. id)
  end
  -- silhueta branca da animação de evoluir (servidor: Pokemon.evolveAnimated); não é escolhido pelo jogador
  g_shaders.createOutfitShader("outfit_evolve", "/shaders/outfit_outline_ultra", "/shaders/outfit_evolve")
  -- variantes por direção (o rastro fica atrás de quem anda): o game_creatureforms usa "outfit_<id>_<direção>"
  for _, id in ipairs({ "flash", "reverseflash", "zoom", "savitar" }) do
    for _, dir in ipairs({ "north", "east", "south", "west" }) do
      local name = "outfit_" .. id .. "_" .. dir
      g_shaders.createOutfitShader(name, "/shaders/outfit_outline_ultra", "/shaders/" .. name)
    end
  end

  -- you can use creature:setOutfitShader("outfit_rainbow") to set shader

end

function terminate()
end


