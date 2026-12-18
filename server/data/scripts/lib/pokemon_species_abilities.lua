-- Habilidades reais dos Pokémon (PokeAPI). GERADO por tools/pokeapi/generate_pokemon.py: não edite à mão.
-- spec: o efeito no combate (tools/pokeapi/ability_specs.py, lido pelo motor de habilidades de pokemon.lua).
-- Sem spec, effect aponta para um dos efeitos antigos de POKEMON_ABILITIES (pokemon_data.lua).

POKEMON_ABILITIES["adaptability"] = { name = "Adaptability", description = "Golpes do mesmo tipo da criatura causam 2× em vez de 1,5×.", spec = { stab = 1.33 } }
POKEMON_ABILITIES["aerilate"] = { name = "Aerilate", description = "Golpes Normais viram Voadores e causam 20% a mais.", spec = { normalTo = { type = "flying", mult = 1.2 } } }
POKEMON_ABILITIES["aftermath"] = { name = "Aftermath", description = "Ao desmaiar, causa 25% da vida máxima dela em quem a derrubou.", spec = { deathBlast = 25 } }
POKEMON_ABILITIES["air-lock"] = { name = "Air Lock", description = "Anula o clima. Não há clima no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["analytic"] = { name = "Analytic", description = "Golpes causam 20% a mais em alvos que já estão feridos.", spec = { analytic = 1.2 } }
POKEMON_ABILITIES["anger-point"] = { name = "Anger Point", description = "Ao levar um golpe crítico, causa 50% a mais por 10 s.", spec = { critTakenBuff = 1.5 } }
POKEMON_ABILITIES["anticipation"] = { name = "Anticipation", description = "Pressente golpes perigosos. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["arena-trap"] = { name = "Arena Trap", description = "Impede a fuga do adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["aroma-veil"] = { name = "Aroma Veil", description = "Protege de efeitos mentais. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["battle-armor"] = { name = "Battle Armor", description = "Imune a golpes críticos.", spec = { critImmune = true } }
POKEMON_ABILITIES["big-pecks"] = { name = "Big Pecks", description = "Impede que a Defesa seja reduzida. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["blaze"] = { name = "Blaze", description = "Golpes de Fogo causam 50% a mais com 1/3 da vida ou menos.", spec = { typeBoost = { types = { "fire" }, mult = 1.5, lowHp = 0.34 } } }
POKEMON_ABILITIES["cheek-pouch"] = { name = "Cheek Pouch", description = "Cura ao comer frutas. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["chlorophyll"] = { name = "Chlorophyll", description = "Mais rápida no sol. Sem clima no jogo: anda 30% mais rápido.", spec = { speed = 1.3 } }
POKEMON_ABILITIES["clear-body"] = { name = "Clear Body", description = "Seus atributos não podem ser reduzidos: imune a lentidão.", spec = { statusImmune = { "slow" } } }
POKEMON_ABILITIES["cloud-nine"] = { name = "Cloud Nine", description = "Anula o clima. Não há clima no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["color-change"] = { name = "Color Change", description = "Muda de tipo ao ser atingida. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["competitive"] = { name = "Competitive", description = "Ao ficar lenta, golpes especiais causam 50% a mais.", spec = { slowedBoost = { special = 1.5 } } }
POKEMON_ABILITIES["compound-eyes"] = { name = "Compound Eyes", description = "Precisão maior: ignora a esquiva do alvo.", spec = { ignoreEvasion = true } }
POKEMON_ABILITIES["contrary"] = { name = "Contrary", description = "Inverte mudanças de atributo. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["cursed-body"] = { name = "Cursed Body", description = "Desativa golpes de quem a atinge. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["cute-charm"] = { name = "Cute Charm", description = "30% de chance de encantar (deixar lento) quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "slow", chance = 30 } } } }
POKEMON_ABILITIES["damp"] = { name = "Damp", description = "Impede explosões. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["defeatist"] = { name = "Defeatist", description = "Com metade da vida ou menos, causa metade do dano.", spec = { lowHpPenalty = 0.5 } }
POKEMON_ABILITIES["defiant"] = { name = "Defiant", description = "Ao ficar lenta, golpes físicos causam 50% a mais.", spec = { slowedBoost = { physical = 1.5 } } }
POKEMON_ABILITIES["disguise"] = { name = "Disguise", description = "O primeiro golpe recebido depois de sair da esfera não causa dano.", spec = { firstHit = true } }
POKEMON_ABILITIES["download"] = { name = "Download", description = "Causa 30% a mais nos primeiros 20 s depois de sair da esfera.", spec = { introDmg = { mult = 1.3, seconds = 20 } } }
POKEMON_ABILITIES["dragonize"] = { name = "Dragonize", description = "Golpes Normais viram Dragão e causam 20% a mais.", spec = { normalTo = { type = "dragon", mult = 1.2 } } }
POKEMON_ABILITIES["drizzle"] = { name = "Drizzle", description = "Chama a chuva. Sem clima no jogo: golpes de Água causam 25% a mais.", spec = { typeBoost = { types = { "water" }, mult = 1.25 } } }
POKEMON_ABILITIES["drought"] = { name = "Drought", description = "Chama o sol. Sem clima no jogo: golpes de Fogo causam 25% a mais.", spec = { typeBoost = { types = { "fire" }, mult = 1.25 } } }
POKEMON_ABILITIES["dry-skin"] = { name = "Dry Skin", description = "Golpes de Água curam 25% da vida; recebe 25% a mais de Fogo.", spec = { absorb = { types = { "water" }, heal = 25 }, resist = { types = { "fire" }, mult = 1.25 } } }
POKEMON_ABILITIES["early-bird"] = { name = "Early Bird", description = "Acorda mais rápido. Não há sono no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["eelevate"] = { name = "Eelevate", description = "Flutua: imune a golpes Terrestres. Ao derrubar um alvo, causa 20% a mais por 10 s.", spec = { immune = { "ground" }, killBuff = 1.2 } }
POKEMON_ABILITIES["effect-spore"] = { name = "Effect Spore", description = "30% de chance de envenenar ou deixar lento quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "poison", chance = 15 }, { type = "slow", chance = 15 } } } }
POKEMON_ABILITIES["electric-surge"] = { name = "Electric Surge", description = "Cria o Campo Elétrico. Sem terreno no jogo: golpes Elétricos causam 25% a mais.", spec = { typeBoost = { types = { "electric" }, mult = 1.25 } } }
POKEMON_ABILITIES["emergency-exit"] = { name = "Emergency Exit", description = "Volta sozinha para a esfera quando a vida cai abaixo da metade.", spec = { autoRecall = 0.5 } }
POKEMON_ABILITIES["filter"] = { name = "Filter", description = "Recebe 25% menos dano de golpes super efetivos.", spec = { superResist = 0.75 } }
POKEMON_ABILITIES["flame-body"] = { name = "Flame Body", description = "30% de chance de queimar quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "burn", chance = 30 } } } }
POKEMON_ABILITIES["flash-fire"] = { name = "Flash Fire", description = "Imune a Fogo; depois de absorver um golpe de Fogo, os dela causam 50% a mais.", spec = { immune = { "fire" }, flashFire = true } }
POKEMON_ABILITIES["forecast"] = { name = "Forecast", description = "Muda de forma com o clima. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["forewarn"] = { name = "Forewarn", description = "Revela o golpe mais forte do adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["friend-guard"] = { name = "Friend Guard", description = "Seu treinador recebe 25% menos dano enquanto ela está fora.", spec = { ownerGuard = 0.75 } }
POKEMON_ABILITIES["frisk"] = { name = "Frisk", description = "Revela o item do adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["fur-coat"] = { name = "Fur Coat", description = "Recebe metade do dano físico.", spec = { physicalResist = 0.5 } }
POKEMON_ABILITIES["galvanize"] = { name = "Galvanize", description = "Golpes Normais viram Elétricos e causam 20% a mais.", spec = { normalTo = { type = "electric", mult = 1.2 } } }
POKEMON_ABILITIES["gluttony"] = { name = "Gluttony", description = "Come frutas mais cedo. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["guts"] = { name = "Guts", description = "Envenenada, queimada ou lenta: golpes físicos causam 50% a mais.", spec = { statusBoost = { mult = 1.5, physical = true } } }
POKEMON_ABILITIES["harvest"] = { name = "Harvest", description = "Recupera frutas usadas. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["healer"] = { name = "Healer", description = "30% de chance, a cada instante, de curar veneno e queimadura do treinador.", spec = { ownerCure = 30 } }
POKEMON_ABILITIES["heatproof"] = { name = "Heatproof", description = "Recebe metade do dano de Fogo e de queimadura.", spec = { resist = { types = { "fire" }, mult = 0.5 } } }
POKEMON_ABILITIES["heavy-metal"] = { name = "Heavy Metal", description = "Dobra o peso. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["honey-gather"] = { name = "Honey Gather", description = "Pode achar mel depois da batalha. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["huge-power"] = { name = "Huge Power", description = "Golpes físicos causam 50% a mais.", spec = { physical = 1.5 } }
POKEMON_ABILITIES["hustle"] = { name = "Hustle", description = "Golpes físicos causam 50% a mais, mas erram 20% das vezes.", spec = { physical = 1.5, missPhysical = 20 } }
POKEMON_ABILITIES["hydration"] = { name = "Hydration", description = "Chance de se curar de veneno, queimadura e lentidão a cada instante.", spec = { selfCure = 20 } }
POKEMON_ABILITIES["hyper-cutter"] = { name = "Hyper Cutter", description = "Impede que o Ataque seja reduzido. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["ice-body"] = { name = "Ice Body", description = "Recupera um pouco de vida a cada instante.", spec = { regen = 1 } }
POKEMON_ABILITIES["illuminate"] = { name = "Illuminate", description = "Atrai criaturas selvagens. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["illusion"] = { name = "Illusion", description = "Se disfarça de outra criatura. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["immunity"] = { name = "Immunity", description = "Imune a veneno.", spec = { statusImmune = { "poison" } } }
POKEMON_ABILITIES["imposter"] = { name = "Imposter", description = "Se transforma no adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["infiltrator"] = { name = "Infiltrator", description = "Ignora as proteções (Defesa aumentada) do alvo.", spec = { ignoreBuffs = true } }
POKEMON_ABILITIES["innards-out"] = { name = "Innards Out", description = "Ao desmaiar, causa 30% da vida máxima dela em quem a derrubou.", spec = { deathBlast = 30 } }
POKEMON_ABILITIES["inner-focus"] = { name = "Inner Focus", description = "Não recua. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["insomnia"] = { name = "Insomnia", description = "Não dorme. Não há sono no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["intimidate"] = { name = "Intimidate", description = "Ao sair da esfera, intimida: recebe 25% menos dano por 20 s.", spec = { introResist = { mult = 0.75, seconds = 20 } } }
POKEMON_ABILITIES["iron-fist"] = { name = "Iron Fist", description = "Golpes de soco causam 20% a mais.", spec = { nameBoost = { words = { "punch" }, mult = 1.2 } } }
POKEMON_ABILITIES["justified"] = { name = "Justified", description = "Ao ser atingida por golpe Sombrio, causa 20% a mais por 10 s.", spec = { hitTypeBuff = { types = { "dark" }, mult = 1.2 } } }
POKEMON_ABILITIES["keen-eye"] = { name = "Keen Eye", description = "Sua precisão não cai: ignora a esquiva do alvo.", spec = { ignoreEvasion = true } }
POKEMON_ABILITIES["klutz"] = { name = "Klutz", description = "Não usa o item que segura. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["leaf-guard"] = { name = "Leaf Guard", description = "Chance de se curar de veneno, queimadura e lentidão a cada instante.", spec = { selfCure = 20 } }
POKEMON_ABILITIES["levitate"] = { name = "Levitate", description = "Flutua: imune a golpes Terrestres.", spec = { immune = { "ground" } } }
POKEMON_ABILITIES["libero"] = { name = "Libero", description = "Muda para o tipo do golpe: todo golpe ganha o bônus de mesmo tipo.", spec = { stabAll = true } }
POKEMON_ABILITIES["light-metal"] = { name = "Light Metal", description = "Diminui o peso. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["lightning-rod"] = { name = "Lightning Rod", description = "Atrai e absorve golpes Elétricos (cura 10%) e fica 30% mais forte por 10 s.", spec = { absorb = { types = { "electric" }, heal = 10 }, hitTypeBuff = { types = { "electric" }, mult = 1.3 } } }
POKEMON_ABILITIES["limber"] = { name = "Limber", description = "Imune a lentidão (paralisia).", spec = { statusImmune = { "slow" } } }
POKEMON_ABILITIES["liquid-ooze"] = { name = "Liquid Ooze", description = "Quem drena a vida dela perde vida em vez de curar.", spec = { oozeDrain = true } }
POKEMON_ABILITIES["magic-bounce"] = { name = "Magic Bounce", description = "Devolve golpes de status. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["magic-guard"] = { name = "Magic Guard", description = "Só recebe dano de golpes: imune ao dano de veneno e queimadura.", spec = { noIndirect = true } }
POKEMON_ABILITIES["magician"] = { name = "Magician", description = "Rouba o item do alvo. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["magma-armor"] = { name = "Magma Armor", description = "Não congela. Não há congelamento no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["magnet-pull"] = { name = "Magnet Pull", description = "Impede a fuga de criaturas de Aço. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["marvel-scale"] = { name = "Marvel Scale", description = "Envenenada, queimada ou lenta: recebe 1/3 menos dano.", spec = { statusDefense = 0.67 } }
POKEMON_ABILITIES["mega-launcher"] = { name = "Mega Launcher", description = "Golpes de pulso e de aura causam 50% a mais.", spec = { nameBoost = { words = { "pulse", "aura_sphere" }, mult = 1.5 } } }
POKEMON_ABILITIES["mega-sol"] = { name = "Mega Sol", description = "Age como se estivesse no sol: golpes de Fogo causam 25% a mais.", spec = { typeBoost = { types = { "fire" }, mult = 1.25 } } }
POKEMON_ABILITIES["minus"] = { name = "Minus", description = "Fica mais forte ao lado de Plus/Minus. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["mirror-armor"] = { name = "Mirror Armor", description = "Reflete reduções de atributo: imune a lentidão.", spec = { statusImmune = { "slow" } } }
POKEMON_ABILITIES["mold-breaker"] = { name = "Mold Breaker", description = "Ignora as habilidades de defesa do alvo.", spec = { ignoreAbilities = true } }
POKEMON_ABILITIES["moody"] = { name = "Moody", description = "De vez em quando fica 20% mais forte ou mais resistente por 10 s, ao acaso.", spec = { moody = true } }
POKEMON_ABILITIES["motor-drive"] = { name = "Motor Drive", description = "Absorve golpes Elétricos (cura 10%).", spec = { absorb = { types = { "electric" }, heal = 10 } } }
POKEMON_ABILITIES["moxie"] = { name = "Moxie", description = "Ao derrubar um alvo, causa 20% a mais por 10 s.", spec = { killBuff = 1.2 } }
POKEMON_ABILITIES["multiscale"] = { name = "Multiscale", description = "Com a vida cheia, recebe metade do dano.", spec = { fullHpResist = 0.5 } }
POKEMON_ABILITIES["mummy"] = { name = "Mummy", description = "Passa a habilidade para quem a toca. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["natural-cure"] = { name = "Natural Cure", description = "Cura veneno, queimadura e lentidão ao voltar para a esfera (já acontece no jogo).", spec = {} }
POKEMON_ABILITIES["neutralizing-gas"] = { name = "Neutralizing Gas", description = "Anula as habilidades: ignora as de defesa do alvo.", spec = { ignoreAbilities = true } }
POKEMON_ABILITIES["no-guard"] = { name = "No Guard", description = "Os golpes sempre acertam: ignora a esquiva do alvo.", spec = { ignoreEvasion = true } }
POKEMON_ABILITIES["normalize"] = { name = "Normalize", description = "Todos os golpes viram Normais e causam 20% a mais.", spec = { normalizeAll = 1.2 } }
POKEMON_ABILITIES["oblivious"] = { name = "Oblivious", description = "Imune a encanto e provocação. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["overcoat"] = { name = "Overcoat", description = "Imune a dano de clima e pós. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["overgrow"] = { name = "Overgrow", description = "Golpes de Planta causam 50% a mais com 1/3 da vida ou menos.", spec = { typeBoost = { types = { "grass" }, mult = 1.5, lowHp = 0.34 } } }
POKEMON_ABILITIES["own-tempo"] = { name = "Own Tempo", description = "Imune a confusão. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["parental-bond"] = { name = "Parental Bond", description = "Ataca duas vezes (a segunda mais fraca): golpes causam 25% a mais.", spec = { dmg = 1.25 } }
POKEMON_ABILITIES["pickpocket"] = { name = "Pickpocket", description = "Rouba itens de quem a toca. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["pickup"] = { name = "Pickup", description = "Pode achar itens depois da batalha. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["piercing-drill"] = { name = "Piercing Drill", description = "Atravessa proteções: ignora a Defesa aumentada do alvo.", spec = { ignoreBuffs = true } }
POKEMON_ABILITIES["pixilate"] = { name = "Pixilate", description = "Golpes Normais viram Fada e causam 20% a mais.", spec = { normalTo = { type = "fairy", mult = 1.2 } } }
POKEMON_ABILITIES["plus"] = { name = "Plus", description = "Fica mais forte ao lado de Plus/Minus. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["poison-heal"] = { name = "Poison Heal", description = "Envenenada, cura em vez de perder vida.", spec = { poisonHeal = true } }
POKEMON_ABILITIES["poison-point"] = { name = "Poison Point", description = "30% de chance de envenenar quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "poison", chance = 30 } } } }
POKEMON_ABILITIES["poison-touch"] = { name = "Poison Touch", description = "Golpes corpo a corpo têm 30% de chance de envenenar.", spec = { inflict = { { type = "poison", chance = 30, contact = true } } } }
POKEMON_ABILITIES["power-of-alchemy"] = { name = "Power of Alchemy", description = "Copia a habilidade de um aliado. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["prankster"] = { name = "Prankster", description = "Golpes de cura e de reforço recarregam 30% mais rápido.", spec = { supportCooldown = 0.7 } }
POKEMON_ABILITIES["pressure"] = { name = "Pressure", description = "Gasta mais PP do adversário. Não há PP no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["protean"] = { name = "Protean", description = "Muda para o tipo do golpe: todo golpe ganha o bônus de mesmo tipo.", spec = { stabAll = true } }
POKEMON_ABILITIES["protosynthesis"] = { name = "Protosynthesis", description = "Reforça o melhor atributo no sol. Sem clima no jogo: golpes causam 10% a mais.", spec = { dmg = 1.1 } }
POKEMON_ABILITIES["punk-rock"] = { name = "Punk Rock", description = "Golpes de som causam 30% a mais; recebe metade do dano de som.", spec = { nameBoost = { words = { "sound", "voice", "noise", "roar", "growl", "screech", "boomburst", "uproar", "bug_buzz", "snarl", "echoed", "sing", "clang", "chatter", "disarming", "overdrive", "perish", "supersonic", "snore", "round" }, mult = 1.3 }, nameResist = { words = { "sound", "voice", "noise", "roar", "growl", "screech", "boomburst", "uproar", "bug_buzz", "snarl", "echoed", "sing", "clang", "chatter", "disarming", "overdrive", "perish", "supersonic", "snore", "round" }, mult = 0.5 } } }
POKEMON_ABILITIES["pure-power"] = { name = "Pure Power", description = "Golpes físicos causam 50% a mais.", spec = { physical = 1.5 } }
POKEMON_ABILITIES["quark-drive"] = { name = "Quark Drive", description = "Reforça o melhor atributo no Campo Elétrico. Sem terreno no jogo: golpes causam 10% a mais.", spec = { dmg = 1.1 } }
POKEMON_ABILITIES["quick-feet"] = { name = "Quick Feet", description = "Mais rápida com status. No jogo: anda 20% mais rápido.", spec = { speed = 1.2 } }
POKEMON_ABILITIES["rain-dish"] = { name = "Rain Dish", description = "Recupera um pouco de vida a cada instante.", spec = { regen = 1 } }
POKEMON_ABILITIES["rattled"] = { name = "Rattled", description = "Fica mais rápida com medo. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["reckless"] = { name = "Reckless", description = "Golpes com recuo causam 20% a mais.", spec = { nameBoost = { words = { "double_edge", "brave_bird", "flare_blitz", "head_smash", "wood_hammer", "volt_tackle", "take_down", "submission", "wild_charge", "head_charge", "jump_kick", "wave_crash", "light_of_ruin", "chloroblast" }, mult = 1.2 } } }
POKEMON_ABILITIES["refrigerate"] = { name = "Refrigerate", description = "Golpes Normais viram Gelo e causam 20% a mais.", spec = { normalTo = { type = "ice", mult = 1.2 } } }
POKEMON_ABILITIES["regenerator"] = { name = "Regenerator", description = "Recupera 1/3 da vida ao voltar para a esfera.", spec = { recallHeal = 33 } }
POKEMON_ABILITIES["rivalry"] = { name = "Rivalry", description = "Causa 25% a mais em criaturas do mesmo sexo e 25% a menos nas do sexo oposto.", spec = { rivalry = true } }
POKEMON_ABILITIES["rock-head"] = { name = "Rock Head", description = "Não sofre recuo. Não há recuo no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["rough-skin"] = { name = "Rough Skin", description = "Quem a ataca corpo a corpo recebe 12% do dano causado.", spec = { contactDamage = 12 } }
POKEMON_ABILITIES["run-away"] = { name = "Run Away", description = "Sempre consegue fugir. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["sand-force"] = { name = "Sand Force", description = "Golpes de Pedra, Terrestres e de Aço causam 15% a mais.", spec = { typeBoost = { types = { "rock", "ground", "steel" }, mult = 1.15 } } }
POKEMON_ABILITIES["sand-rush"] = { name = "Sand Rush", description = "Mais rápida na tempestade de areia. Sem clima no jogo: anda 30% mais rápido.", spec = { speed = 1.3 } }
POKEMON_ABILITIES["sand-stream"] = { name = "Sand Stream", description = "Chama a tempestade de areia. Sem clima no jogo: recebe 15% menos dano especial.", spec = { specialResist = 0.85 } }
POKEMON_ABILITIES["sand-veil"] = { name = "Sand Veil", description = "Esquiva maior na areia. Sem clima no jogo: 8% de chance de desviar.", spec = { evasion = 8 } }
POKEMON_ABILITIES["sap-sipper"] = { name = "Sap Sipper", description = "Absorve golpes de Planta (cura 10%) e fica 30% mais forte por 10 s.", spec = { absorb = { types = { "grass" }, heal = 10 }, hitTypeBuff = { types = { "grass" }, mult = 1.3 } } }
POKEMON_ABILITIES["scrappy"] = { name = "Scrappy", description = "Golpes Normais e Lutadores atingem criaturas Fantasma.", spec = { scrappy = true } }
POKEMON_ABILITIES["serene-grace"] = { name = "Serene Grace", description = "Dobra a chance dos efeitos extras dos golpes (veneno, queimadura, lentidão).", spec = { conditionChance = 2 } }
POKEMON_ABILITIES["shadow-tag"] = { name = "Shadow Tag", description = "Impede a fuga do adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["sharpness"] = { name = "Sharpness", description = "Golpes cortantes causam 50% a mais.", spec = { nameBoost = { words = { "slash", "cut", "blade", "sword", "razor", "x_scissor", "aerial_ace", "cross_poison", "stone_axe", "ceaseless_edge", "kowtow", "population_bomb", "aqua_cutter" }, mult = 1.5 } } }
POKEMON_ABILITIES["shed-skin"] = { name = "Shed Skin", description = "33% de chance de se curar de veneno, queimadura e lentidão a cada instante.", spec = { selfCure = 33 } }
POKEMON_ABILITIES["sheer-force"] = { name = "Sheer Force", description = "Golpes com efeito extra causam 30% a mais, mas perdem o efeito.", spec = { sheerForce = 1.3 } }
POKEMON_ABILITIES["shell-armor"] = { name = "Shell Armor", description = "Imune a golpes críticos.", spec = { critImmune = true } }
POKEMON_ABILITIES["shield-dust"] = { name = "Shield Dust", description = "Imune aos efeitos extras dos golpes: não é envenenada, queimada nem fica lenta.", spec = { statusImmune = { "poison", "burn", "slow" } } }
POKEMON_ABILITIES["simple"] = { name = "Simple", description = "Dobra o efeito dos próprios reforços.", spec = { buffMult = 2 } }
POKEMON_ABILITIES["skill-link"] = { name = "Skill Link", description = "Golpes de vários acertos sempre acertam todos. Não há golpes assim no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["slush-rush"] = { name = "Slush Rush", description = "Mais rápida no granizo. Sem clima no jogo: anda 30% mais rápido.", spec = { speed = 1.3 } }
POKEMON_ABILITIES["sniper"] = { name = "Sniper", description = "Golpes críticos causam 2,25× em vez de 1,5×.", spec = { critMult = 2.25 } }
POKEMON_ABILITIES["snow-cloak"] = { name = "Snow Cloak", description = "Esquiva maior no granizo. Sem clima no jogo: 8% de chance de desviar.", spec = { evasion = 8 } }
POKEMON_ABILITIES["snow-warning"] = { name = "Snow Warning", description = "Chama o granizo. Sem clima no jogo: golpes de Gelo causam 25% a mais.", spec = { typeBoost = { types = { "ice" }, mult = 1.25 } } }
POKEMON_ABILITIES["solar-power"] = { name = "Solar Power", description = "Golpes especiais causam 30% a mais, mas perde um pouco de vida a cada instante.", spec = { special = 1.3, selfDrain = 1 } }
POKEMON_ABILITIES["solid-rock"] = { name = "Solid Rock", description = "Recebe 25% menos dano de golpes super efetivos.", spec = { superResist = 0.75 } }
POKEMON_ABILITIES["soundproof"] = { name = "Soundproof", description = "Imune a golpes de som.", spec = { nameImmune = { "sound", "voice", "noise", "roar", "growl", "screech", "boomburst", "uproar", "bug_buzz", "snarl", "echoed", "sing", "clang", "chatter", "disarming", "overdrive", "perish", "supersonic", "snore", "round" } } }
POKEMON_ABILITIES["speed-boost"] = { name = "Speed Boost", description = "Anda 25% mais rápido.", spec = { speed = 1.25 } }
POKEMON_ABILITIES["stall"] = { name = "Stall", description = "Age por último. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["stalwart"] = { name = "Stalwart", description = "Não é desviada por redirecionamento. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["stance-change"] = { name = "Stance Change", description = "Troca entre forma de escudo e de lâmina. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["static"] = { name = "Static", description = "30% de chance de paralisar (deixar lento) quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "slow", chance = 30 } } } }
POKEMON_ABILITIES["steadfast"] = { name = "Steadfast", description = "Fica mais rápida ao recuar. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["steelworker"] = { name = "Steelworker", description = "Golpes de Aço causam 50% a mais.", spec = { typeBoost = { types = { "steel" }, mult = 1.5 } } }
POKEMON_ABILITIES["stench"] = { name = "Stench", description = "Pode fazer o alvo recuar. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["sticky-hold"] = { name = "Sticky Hold", description = "O item não pode ser roubado. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["storm-drain"] = { name = "Storm Drain", description = "Atrai e absorve golpes de Água (cura 10%) e fica 30% mais forte por 10 s.", spec = { absorb = { types = { "water" }, heal = 10 }, hitTypeBuff = { types = { "water" }, mult = 1.3 } } }
POKEMON_ABILITIES["strong-jaw"] = { name = "Strong Jaw", description = "Golpes de mordida causam 50% a mais.", spec = { nameBoost = { words = { "bite", "fang", "crunch", "jaw", "fishious" }, mult = 1.5 } } }
POKEMON_ABILITIES["sturdy"] = { name = "Sturdy", description = "Com a vida cheia, não desmaia com um golpe só (fica com 1 de vida).", spec = { sturdy = true } }
POKEMON_ABILITIES["suction-cups"] = { name = "Suction Cups", description = "Não pode ser forçada a sair. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["super-luck"] = { name = "Super Luck", description = "Chance de golpe crítico 8% maior.", spec = { critChance = 8 } }
POKEMON_ABILITIES["surge-surfer"] = { name = "Surge Surfer", description = "Mais rápida no Campo Elétrico. Sem terreno no jogo: anda 30% mais rápido.", spec = { speed = 1.3 } }
POKEMON_ABILITIES["swarm"] = { name = "Swarm", description = "Golpes de Inseto causam 50% a mais com 1/3 da vida ou menos.", spec = { typeBoost = { types = { "bug" }, mult = 1.5, lowHp = 0.34 } } }
POKEMON_ABILITIES["sweet-veil"] = { name = "Sweet Veil", description = "Impede o sono dos aliados. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["swift-swim"] = { name = "Swift Swim", description = "Mais rápida na chuva. Sem clima no jogo: anda 30% mais rápido.", spec = { speed = 1.3 } }
POKEMON_ABILITIES["synchronize"] = { name = "Synchronize", description = "Passa o próprio status para quem o causou. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["tangled-feet"] = { name = "Tangled Feet", description = "Esquiva maior quando confusa. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["tangling-hair"] = { name = "Tangling Hair", description = "50% de chance de deixar lento quem a ataca corpo a corpo.", spec = { contactInflict = { { type = "slow", chance = 50 } } } }
POKEMON_ABILITIES["technician"] = { name = "Technician", description = "Golpes fracos (força 60 ou menos) causam 50% a mais.", spec = { weak = 1.5 } }
POKEMON_ABILITIES["telepathy"] = { name = "Telepathy", description = "Desvia dos golpes dos aliados. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["teravolt"] = { name = "Teravolt", description = "Ignora as habilidades de defesa do alvo.", spec = { ignoreAbilities = true } }
POKEMON_ABILITIES["thermal-exchange"] = { name = "Thermal Exchange", description = "Não é queimada; ao ser atingida por Fogo, causa 20% a mais por 10 s.", spec = { statusImmune = { "burn" }, hitTypeBuff = { types = { "fire" }, mult = 1.2 } } }
POKEMON_ABILITIES["thick-fat"] = { name = "Thick Fat", description = "Recebe metade do dano de Fogo e de Gelo.", spec = { resist = { types = { "fire", "ice" }, mult = 0.5 } } }
POKEMON_ABILITIES["tinted-lens"] = { name = "Tinted Lens", description = "Golpes pouco efetivos causam o dobro.", spec = { notVeryEffective = 2 } }
POKEMON_ABILITIES["torrent"] = { name = "Torrent", description = "Golpes de Água causam 50% a mais com 1/3 da vida ou menos.", spec = { typeBoost = { types = { "water" }, mult = 1.5, lowHp = 0.34 } } }
POKEMON_ABILITIES["tough-claws"] = { name = "Tough Claws", description = "Golpes corpo a corpo causam 30% a mais.", spec = { contact = 1.3 } }
POKEMON_ABILITIES["toxic-boost"] = { name = "Toxic Boost", description = "Envenenada, golpes físicos causam 50% a mais.", spec = { statusBoost = { mult = 1.5, physical = true, conditions = { "poison" } } } }
POKEMON_ABILITIES["trace"] = { name = "Trace", description = "Copia a habilidade do adversário. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["truant"] = { name = "Truant", description = "Descansa a cada golpe: os golpes recarregam 50% mais devagar.", spec = { cooldownMult = 1.5 } }
POKEMON_ABILITIES["turboblaze"] = { name = "Turboblaze", description = "Ignora as habilidades de defesa do alvo.", spec = { ignoreAbilities = true } }
POKEMON_ABILITIES["unaware"] = { name = "Unaware", description = "Ignora os reforços do alvo.", spec = { ignoreBuffs = true } }
POKEMON_ABILITIES["unburden"] = { name = "Unburden", description = "Mais rápida ao perder o item. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["unnerve"] = { name = "Unnerve", description = "Impede o adversário de comer frutas. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["unseen-fist"] = { name = "Unseen Fist", description = "Golpes corpo a corpo atravessam proteções: ignora os reforços do alvo.", spec = { ignoreBuffs = true } }
POKEMON_ABILITIES["vital-spirit"] = { name = "Vital Spirit", description = "Não dorme. Não há sono no jogo: sem efeito.", spec = {} }
POKEMON_ABILITIES["volt-absorb"] = { name = "Volt Absorb", description = "Absorve golpes Elétricos: cura 25% da vida.", spec = { absorb = { types = { "electric" }, heal = 25 } } }
POKEMON_ABILITIES["water-absorb"] = { name = "Water Absorb", description = "Absorve golpes de Água: cura 25% da vida.", spec = { absorb = { types = { "water" }, heal = 25 } } }
POKEMON_ABILITIES["water-veil"] = { name = "Water Veil", description = "Não é queimada.", spec = { statusImmune = { "burn" } } }
POKEMON_ABILITIES["weak-armor"] = { name = "Weak Armor", description = "Troca Defesa por velocidade ao ser atingida. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["white-smoke"] = { name = "White Smoke", description = "Seus atributos não podem ser reduzidos: imune a lentidão.", spec = { statusImmune = { "slow" } } }
POKEMON_ABILITIES["wind-rider"] = { name = "Wind Rider", description = "Imune a golpes de vento.", spec = { nameImmune = { "gust", "hurricane", "air_", "tailwind", "twister", "whirlwind", "bleakwind", "fairy_wind", "heat_wave", "icy_wind", "petal_blizzard", "sandsear", "springtide", "wildbolt", "blizzard", "razor_wind", "aeroblast" } } }
POKEMON_ABILITIES["wonder-guard"] = { name = "Wonder Guard", description = "Só recebe dano de golpes super efetivos.", spec = { wonderGuard = true } }
POKEMON_ABILITIES["wonder-skin"] = { name = "Wonder Skin", description = "Golpes de status erram mais. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["zen-mode"] = { name = "Zen Mode", description = "Muda de forma com pouca vida. Sem efeito no combate.", spec = {} }
POKEMON_ABILITIES["zero-to-hero"] = { name = "Zero to Hero", description = "Vira a forma de herói ao trocar. Sem efeito no combate.", spec = {} }
