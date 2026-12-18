-- Golpes reais dos Pokémon (PokeAPI) convertidos para o Domador. GERADO por tools/pokeapi/generate_pokemon.py:
-- não edite à mão. Mesmos campos de POKEMON_MOVES (ver pokemon_data.lua).

POKEMON_MOVES["pk_absorb"] = { name = "Absorb", type = "grass", power = 35, icon = "Ultimate Terra Strike", shape = "burst", radius = 1, range = 5, cooldown = 4000, effect = CONST_ME_PLANTATTACK, shoot = CONST_ANI_SMALLEARTH, drain = 50 }
POKEMON_MOVES["pk_accelerock"] = { name = "Accelerock", type = "rock", power = 46, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_acid"] = { name = "Acid", type = "poison", power = 46, icon = "Envenom", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_GREEN_RINGS }
POKEMON_MOVES["pk_acid_armor"] = { name = "Acid Armor", type = "poison", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_acid_spray"] = { name = "Acid Spray", type = "poison", power = 46, icon = "Strong Terra Strike", shape = "beam", length = 5, cooldown = 5000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_acrobatics"] = { name = "Acrobatics", type = "flying", power = 63, icon = "Rage of the Skies", shape = "single", range = 1, cooldown = 5000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_aerial_ace"] = { name = "Aerial Ace", type = "flying", power = 69, icon = "Rage of the Skies", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_aeroblast"] = { name = "Aeroblast", type = "flying", power = 115, icon = "Whirlwind Throw", shape = "burst", radius = 2, range = 5, cooldown = 12000, effect = CONST_ME_BIGCLOUDS, shoot = CONST_ANI_WHIRLWINDSWORD }
POKEMON_MOVES["pk_agility"] = { name = "Agility", type = "psychic", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_air_cutter"] = { name = "Air Cutter", type = "flying", power = 69, icon = "Front Sweep", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_BIGCLOUDS }
POKEMON_MOVES["pk_air_slash"] = { name = "Air Slash", type = "flying", power = 86, icon = "Ethereal Spear", shape = "single", range = 4, cooldown = 7000, shoot = CONST_ANI_WHIRLWINDSWORD, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_alluring_voice"] = { name = "Alluring Voice", type = "fairy", power = 92, icon = "Salvation", shape = "wave", length = 4, spread = 2, cooldown = 9500, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_amnesia"] = { name = "Amnesia", type = "psychic", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_anchor_shot"] = { name = "Anchor Shot", type = "steel", power = 92, icon = "Groundshaker", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_ancient_power"] = { name = "Ancient Power", type = "rock", power = 69, icon = "Stone Shower", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_aqua_cutter"] = { name = "Aqua Cutter", type = "water", power = 80, icon = "Ice Strike", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_aqua_jet"] = { name = "Aqua Jet", type = "water", power = 46, icon = "Ice Strike", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_aqua_tail"] = { name = "Aqua Tail", type = "water", power = 103, icon = "Eternal Winter", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_arm_thrust"] = { name = "Arm Thrust", type = "fighting", power = 35, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_armor_cannon"] = { name = "Armor Cannon", type = "fire", power = 138, icon = "Explosion", shape = "beam", length = 6, cooldown = 14500, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_aromatic_mist"] = { name = "Aromatic Mist", type = "fairy", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_assurance"] = { name = "Assurance", type = "dark", power = 69, icon = "Soulfire", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_astonish"] = { name = "Astonish", type = "ghost", power = 35, icon = "Death Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_attract"] = { name = "Attract", type = "normal", icon = "Paralyze", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_aura_sphere"] = { name = "Aura Sphere", type = "fighting", power = 92, icon = "Groundshaker", shape = "burst", radius = 1, range = 5, cooldown = 9500, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_WHIRLWINDSWORD }
POKEMON_MOVES["pk_aurora_beam"] = { name = "Aurora Beam", type = "ice", power = 75, icon = "Icicle", shape = "beam", length = 5, cooldown = 8000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_autotomize"] = { name = "Autotomize", type = "steel", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_avalanche"] = { name = "Avalanche", type = "ice", power = 69, icon = "Ice Wave", shape = "rain", radius = 2, range = 6, cooldown = 7000, effect = CONST_ME_ICETORNADO, shoot = CONST_ANI_SMALLICE }
POKEMON_MOVES["pk_axe_kick"] = { name = "Axe Kick", type = "fighting", power = 138, icon = "Blood Rage", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_barb_barrage"] = { name = "Barb Barrage", type = "poison", power = 69, icon = "Poison Bomb", shape = "rain", radius = 2, range = 6, cooldown = 7000, effect = CONST_ME_GREEN_RINGS, shoot = CONST_ANI_POISON }
POKEMON_MOVES["pk_barrage"] = { name = "Barrage", type = "normal", power = 35, icon = "Berserk", shape = "rain", radius = 2, range = 6, cooldown = 4000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_barrier"] = { name = "Barrier", type = "psychic", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_beat_up"] = { name = "Beat Up", type = "dark", power = 69, icon = "Death Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_belch"] = { name = "Belch", type = "poison", power = 138, icon = "Envenom", shape = "single", range = 5, cooldown = 11000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_bide"] = { name = "Bide", type = "normal", power = 69, icon = "Berserk", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_bind"] = { name = "Bind", type = "normal", power = 35, icon = "Groundshaker", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_bite"] = { name = "Bite", type = "dark", power = 69, icon = "Annihilation", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_bitter_blade"] = { name = "Bitter Blade", type = "fire", power = 103, icon = "Fire Wave", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_blast_burn"] = { name = "Blast Burn", type = "fire", power = 172, icon = "Ultimate Flame Strike", shape = "burst", radius = 2, range = 5, cooldown = 18000, effect = CONST_ME_FIREAREA, shoot = CONST_ANI_FIRE }
POKEMON_MOVES["pk_blaze_kick"] = { name = "Blaze Kick", type = "fire", power = 98, icon = "Flame Strike", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_blizzard"] = { name = "Blizzard", type = "ice", power = 126, icon = "Ice Wave", shape = "rain", radius = 3, range = 6, cooldown = 13000, effect = CONST_ME_ICETORNADO, shoot = CONST_ANI_SMALLICE, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_blue_flare"] = { name = "Blue Flare", type = "fire", power = 150, icon = "Ultimate Flame Strike", shape = "single", range = 5, cooldown = 11500, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 20, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_body_press"] = { name = "Body Press", type = "fighting", power = 92, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_body_slam"] = { name = "Body Slam", type = "normal", power = 98, icon = "Berserk", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_bolt_strike"] = { name = "Bolt Strike", type = "electric", power = 150, icon = "Energy Beam", shape = "single", range = 1, cooldown = 11500, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 20, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_bone_club"] = { name = "Bone Club", type = "ground", power = 75, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_bone_rush"] = { name = "Bone Rush", type = "ground", power = 35, icon = "Terra Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_bonemerang"] = { name = "Bonemerang", type = "ground", power = 57, icon = "Stone Shower", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_boomburst"] = { name = "Boomburst", type = "normal", power = 161, icon = "Whirlwind Throw", shape = "circle", area = 3, cooldown = 17000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_bounce"] = { name = "Bounce", type = "flying", power = 98, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_SMALLCLOUDS, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_brave_bird"] = { name = "Brave Bird", type = "flying", power = 138, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_breaking_swipe"] = { name = "Breaking Swipe", type = "dragon", power = 69, icon = "Great Fireball", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_EXPLOSIONAREA }
POKEMON_MOVES["pk_brick_break"] = { name = "Brick Break", type = "fighting", power = 86, icon = "Physical Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_brine"] = { name = "Brine", type = "water", power = 75, icon = "Ice Wave", shape = "single", range = 4, cooldown = 6000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_brutal_swing"] = { name = "Brutal Swing", type = "dark", power = 69, icon = "Death Strike", shape = "circle", area = 2, cooldown = 7000, effect = CONST_ME_BLACKSMOKE }
POKEMON_MOVES["pk_bubble"] = { name = "Bubble", type = "water", power = 46, icon = "Eternal Winter", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_bubble_beam"] = { name = "Bubble Beam", type = "water", power = 75, icon = "Icicle", shape = "beam", length = 5, cooldown = 8000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_bug_bite"] = { name = "Bug Bite", type = "bug", power = 69, icon = "Poison Bomb", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_bug_buzz"] = { name = "Bug Buzz", type = "bug", power = 103, icon = "Wrath of Nature", shape = "single", range = 5, cooldown = 8000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_bulk_up"] = { name = "Bulk Up", type = "fighting", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_bulldoze"] = { name = "Bulldoze", type = "ground", power = 69, icon = "Stalagmite", shape = "circle", area = 2, cooldown = 7000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_bullet_punch"] = { name = "Bullet Punch", type = "steel", power = 46, icon = "Groundshaker", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_bullet_seed"] = { name = "Bullet Seed", type = "grass", power = 35, icon = "Terra Wave", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_burn_up"] = { name = "Burn Up", type = "fire", power = 150, icon = "Explosion", shape = "single", range = 5, cooldown = 11500, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_burning_jealousy"] = { name = "Burning Jealousy", type = "fire", power = 80, icon = "Great Fireball", shape = "wave", length = 4, spread = 2, cooldown = 8500, effect = CONST_ME_FIREAREA, condition = { type = "burn", chance = 100, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_calm_mind"] = { name = "Calm Mind", type = "psychic", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_charge"] = { name = "Charge", type = "electric", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_charge_beam"] = { name = "Charge Beam", type = "electric", power = 57, icon = "Ultimate Energy Strike", shape = "beam", length = 5, cooldown = 6000, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_chilling_water"] = { name = "Chilling Water", type = "water", power = 57, icon = "Icicle", shape = "single", range = 4, cooldown = 4500, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_chip_away"] = { name = "Chip Away", type = "normal", power = 80, icon = "Charge", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_circle_throw"] = { name = "Circle Throw", type = "fighting", power = 69, icon = "Blood Rage", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_clamp"] = { name = "Clamp", type = "water", power = 40, icon = "Ice Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_WATERSPLASH, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_clear_smog"] = { name = "Clear Smog", type = "poison", power = 57, icon = "Poison Field", shape = "wave", length = 4, spread = 2, cooldown = 6000, effect = CONST_ME_GREEN_RINGS }
POKEMON_MOVES["pk_close_combat"] = { name = "Close Combat", type = "fighting", power = 138, icon = "Berserk", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_coaching"] = { name = "Coaching", type = "fighting", icon = "Blood Rage", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_coil"] = { name = "Coil", type = "poison", icon = "Blood Rage", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_comet_punch"] = { name = "Comet Punch", type = "normal", power = 35, icon = "Front Sweep", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_comeuppance"] = { name = "Comeuppance", type = "dark", power = 35, icon = "Death Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_confuse_ray"] = { name = "Confuse Ray", type = "ghost", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_DEATH, effect = CONST_ME_MORTAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_confusion"] = { name = "Confusion", type = "psychic", power = 57, icon = "Great Energy Beam", shape = "single", range = 4, cooldown = 4500, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY, condition = { type = "slow", chance = 10, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_constrict"] = { name = "Constrict", type = "normal", power = 35, icon = "Front Sweep", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_cosmic_power"] = { name = "Cosmic Power", type = "psychic", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_cotton_guard"] = { name = "Cotton Guard", type = "grass", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_counter"] = { name = "Counter", type = "fighting", power = 69, icon = "Berserk", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_covet"] = { name = "Covet", type = "normal", power = 69, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_crabhammer"] = { name = "Crabhammer", type = "water", power = 115, icon = "Ice Strike", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_cross_chop"] = { name = "Cross Chop", type = "fighting", power = 115, icon = "Berserk", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_cross_poison"] = { name = "Cross Poison", type = "poison", power = 80, icon = "Terra Wave", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 10, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_crunch"] = { name = "Crunch", type = "dark", power = 92, icon = "Soulfire", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_crush_claw"] = { name = "Crush Claw", type = "normal", power = 86, icon = "Berserk", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_cut"] = { name = "Cut", type = "normal", power = 57, icon = "Physical Strike", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_dark_pulse"] = { name = "Dark Pulse", type = "dark", power = 92, icon = "Sudden Death", shape = "beam", length = 5, cooldown = 9500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_darkest_lariat"] = { name = "Darkest Lariat", type = "dark", power = 98, icon = "Curse", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_dazzling_gleam"] = { name = "Dazzling Gleam", type = "fairy", power = 92, icon = "Salvation", shape = "wave", length = 4, spread = 2, cooldown = 9500, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_decorate"] = { name = "Decorate", type = "fairy", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_defense_curl"] = { name = "Defense Curl", type = "normal", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_dig"] = { name = "Dig", type = "ground", power = 92, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_disarming_voice"] = { name = "Disarming Voice", type = "fairy", power = 46, icon = "Divine Healing", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_discharge"] = { name = "Discharge", type = "electric", power = 92, icon = "Great Energy Beam", shape = "circle", area = 2, cooldown = 9500, effect = CONST_ME_ENERGYAREA, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_dive"] = { name = "Dive", type = "water", power = 92, icon = "Ice Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_dizzy_punch"] = { name = "Dizzy Punch", type = "normal", power = 80, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 20, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_doom_desire"] = { name = "Doom Desire", type = "steel", power = 161, icon = "Strong Ethereal Spear", shape = "single", range = 5, cooldown = 12500, shoot = CONST_ANI_SPEAR, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_double_edge"] = { name = "Double-Edge", type = "normal", power = 138, icon = "Charge", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_double_hit"] = { name = "Double Hit", type = "normal", power = 40, icon = "Charge", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_double_kick"] = { name = "Double Kick", type = "fighting", power = 35, icon = "Charge", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_double_slap"] = { name = "Double Slap", type = "normal", power = 35, icon = "Berserk", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_double_team"] = { name = "Double Team", type = "normal", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_draco_meteor"] = { name = "Draco Meteor", type = "dragon", power = 150, icon = "Explosion", shape = "rain", radius = 3, range = 6, cooldown = 15500, effect = CONST_ME_EXPLOSIONAREA, shoot = CONST_ANI_FIRE }
POKEMON_MOVES["pk_dragon_ascent"] = { name = "Dragon Ascent", type = "flying", power = 138, icon = "Front Sweep", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_dragon_breath"] = { name = "Dragon Breath", type = "dragon", power = 69, icon = "Great Fireball", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_EXPLOSIONAREA, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_dragon_claw"] = { name = "Dragon Claw", type = "dragon", power = 92, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_dance"] = { name = "Dragon Dance", type = "dragon", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_dragon_darts"] = { name = "Dragon Darts", type = "dragon", power = 57, icon = "Explosion", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_hammer"] = { name = "Dragon Hammer", type = "dragon", power = 103, icon = "Ultimate Flame Strike", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_pulse"] = { name = "Dragon Pulse", type = "dragon", power = 98, icon = "Ultimate Flame Strike", shape = "beam", length = 5, cooldown = 10000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_rage"] = { name = "Dragon Rage", type = "dragon", power = 69, icon = "Hells Core", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_FIRE, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_rush"] = { name = "Dragon Rush", type = "dragon", power = 115, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dragon_tail"] = { name = "Dragon Tail", type = "dragon", power = 69, icon = "Great Fireball", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_drain_punch"] = { name = "Drain Punch", type = "fighting", power = 86, icon = "Groundshaker", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT, drain = 50 }
POKEMON_MOVES["pk_draining_kiss"] = { name = "Draining Kiss", type = "fairy", power = 57, icon = "Holy Flash", shape = "single", range = 4, cooldown = 4500, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_HOLYDAMAGE, drain = 75 }
POKEMON_MOVES["pk_dream_eater"] = { name = "Dream Eater", type = "psychic", power = 115, icon = "Divine Caldera", shape = "single", range = 5, cooldown = 9000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY, drain = 50 }
POKEMON_MOVES["pk_drill_peck"] = { name = "Drill Peck", type = "flying", power = 92, icon = "Rage of the Skies", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_drill_run"] = { name = "Drill Run", type = "ground", power = 92, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_dual_chop"] = { name = "Dual Chop", type = "dragon", power = 46, icon = "Great Fireball", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_dual_wingbeat"] = { name = "Dual Wingbeat", type = "flying", power = 46, icon = "Front Sweep", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_dynamic_punch"] = { name = "Dynamic Punch", type = "fighting", power = 115, icon = "Groundshaker", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_earth_power"] = { name = "Earth Power", type = "ground", power = 103, icon = "Stalagmite", shape = "single", range = 5, cooldown = 8000, shoot = CONST_ANI_SMALLSTONE, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_earthquake"] = { name = "Earthquake", type = "ground", power = 115, icon = "Avalanche", shape = "circle", area = 3, cooldown = 12000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_echoed_voice"] = { name = "Echoed Voice", type = "normal", power = 46, icon = "Physical Strike", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_egg_bomb"] = { name = "Egg Bomb", type = "normal", power = 115, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_electro_ball"] = { name = "Electro Ball", type = "electric", power = 69, icon = "Energy Beam", shape = "burst", radius = 1, range = 5, cooldown = 7000, effect = CONST_ME_ENERGYAREA, shoot = CONST_ANI_ENERGY }
POKEMON_MOVES["pk_electroweb"] = { name = "Electroweb", type = "electric", power = 63, icon = "Rage of the Skies", shape = "wave", length = 4, spread = 2, cooldown = 6500, effect = CONST_ME_ENERGYAREA }
POKEMON_MOVES["pk_ember"] = { name = "Ember", type = "fire", power = 46, icon = "Fire Wave", shape = "single", range = 4, cooldown = 3500, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_endeavor"] = { name = "Endeavor", type = "normal", power = 69, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_energy_ball"] = { name = "Energy Ball", type = "grass", power = 103, icon = "Terra Wave", shape = "burst", radius = 1, range = 5, cooldown = 11000, effect = CONST_ME_PLANTATTACK, shoot = CONST_ANI_SMALLEARTH }
POKEMON_MOVES["pk_eruption"] = { name = "Eruption", type = "fire", power = 172, icon = "Explosion", shape = "circle", area = 3, cooldown = 18000, effect = CONST_ME_FIREAREA }
POKEMON_MOVES["pk_expanding_force"] = { name = "Expanding Force", type = "psychic", power = 92, icon = "Energy Beam", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_explosion"] = { name = "Explosion", type = "normal", power = 200, icon = "Charge", shape = "circle", area = 3, cooldown = 30000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_extrasensory"] = { name = "Extrasensory", type = "psychic", power = 92, icon = "Divine Missile", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_extreme_speed"] = { name = "Extreme Speed", type = "normal", power = 92, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_facade"] = { name = "Facade", type = "normal", power = 80, icon = "Charge", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_fairy_wind"] = { name = "Fairy Wind", type = "fairy", power = 46, icon = "Divine Missile", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_fake_out"] = { name = "Fake Out", type = "normal", power = 46, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_false_surrender"] = { name = "False Surrender", type = "dark", power = 92, icon = "Soulfire", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_false_swipe"] = { name = "False Swipe", type = "normal", power = 46, icon = "Berserk", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_feint"] = { name = "Feint", type = "normal", power = 35, icon = "Charge", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_feint_attack"] = { name = "Feint Attack", type = "dark", power = 69, icon = "Sudden Death", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_fell_stinger"] = { name = "Fell Stinger", type = "bug", power = 57, icon = "Poison Bomb", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_fiery_dance"] = { name = "Fiery Dance", type = "fire", power = 92, icon = "Firebomb", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_final_gambit"] = { name = "Final Gambit", type = "fighting", power = 69, icon = "Charge", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_WHIRLWINDSWORD, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_fire_blast"] = { name = "Fire Blast", type = "fire", power = 126, icon = "Flame Strike", shape = "burst", radius = 2, range = 5, cooldown = 13000, effect = CONST_ME_FIREAREA, shoot = CONST_ANI_FIRE, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_fire_fang"] = { name = "Fire Fang", type = "fire", power = 75, icon = "Hells Core", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_fire_lash"] = { name = "Fire Lash", type = "fire", power = 92, icon = "Ultimate Flame Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_fire_pledge"] = { name = "Fire Pledge", type = "fire", power = 92, icon = "Explosion", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_fire_punch"] = { name = "Fire Punch", type = "fire", power = 86, icon = "Fireball", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_fire_spin"] = { name = "Fire Spin", type = "fire", power = 40, icon = "Firebomb", shape = "single", range = 4, cooldown = 3000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_first_impression"] = { name = "First Impression", type = "bug", power = 103, icon = "Envenom", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_fissure"] = { name = "Fissure", type = "ground", power = 172, icon = "Stone Shower", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_flail"] = { name = "Flail", type = "normal", power = 69, icon = "Physical Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_flame_burst"] = { name = "Flame Burst", type = "fire", power = 80, icon = "Flame Strike", shape = "single", range = 4, cooldown = 6500, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_flame_charge"] = { name = "Flame Charge", type = "fire", power = 57, icon = "Explosion", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_flame_wheel"] = { name = "Flame Wheel", type = "fire", power = 69, icon = "Great Fireball", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_flamethrower"] = { name = "Flamethrower", type = "fire", power = 103, icon = "Great Fireball", shape = "beam", length = 5, cooldown = 11000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_flare_blitz"] = { name = "Flare Blitz", type = "fire", power = 138, icon = "Firebomb", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_flash_cannon"] = { name = "Flash Cannon", type = "steel", power = 92, icon = "Whirlwind Throw", shape = "beam", length = 5, cooldown = 9500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_fling"] = { name = "Fling", type = "dark", power = 69, icon = "Annihilation", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_flip_turn"] = { name = "Flip Turn", type = "water", power = 69, icon = "Strong Ice Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_fly"] = { name = "Fly", type = "flying", power = 103, icon = "Ethereal Spear", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_flying_press"] = { name = "Flying Press", type = "fighting", power = 115, icon = "Blood Rage", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_focus_blast"] = { name = "Focus Blast", type = "fighting", power = 138, icon = "Physical Strike", shape = "burst", radius = 2, range = 5, cooldown = 14500, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_WHIRLWINDSWORD }
POKEMON_MOVES["pk_focus_punch"] = { name = "Focus Punch", type = "fighting", power = 172, icon = "Berserk", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_force_palm"] = { name = "Force Palm", type = "fighting", power = 69, icon = "Blood Rage", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_foul_play"] = { name = "Foul Play", type = "dark", power = 109, icon = "Soulfire", shape = "single", range = 1, cooldown = 8500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_freeze_dry"] = { name = "Freeze-Dry", type = "ice", power = 80, icon = "Strong Ice Wave", shape = "single", range = 4, cooldown = 6500, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_ICEATTACK, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_frenzy_plant"] = { name = "Frenzy Plant", type = "grass", power = 172, icon = "Wrath of Nature", shape = "single", range = 5, cooldown = 13500, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_frost_breath"] = { name = "Frost Breath", type = "ice", power = 69, icon = "Icicle", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_ICETORNADO }
POKEMON_MOVES["pk_frustration"] = { name = "Frustration", type = "normal", power = 69, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_fury_attack"] = { name = "Fury Attack", type = "normal", power = 35, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_fury_cutter"] = { name = "Fury Cutter", type = "bug", power = 46, icon = "Poison Bomb", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_fury_swipes"] = { name = "Fury Swipes", type = "normal", power = 35, icon = "Physical Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_fusion_bolt"] = { name = "Fusion Bolt", type = "electric", power = 115, icon = "Energy Strike", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_fusion_flare"] = { name = "Fusion Flare", type = "fire", power = 115, icon = "Hells Core", shape = "single", range = 5, cooldown = 9000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_future_sight"] = { name = "Future Sight", type = "psychic", power = 138, icon = "Divine Caldera", shape = "single", range = 5, cooldown = 11000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_gear_grind"] = { name = "Gear Grind", type = "steel", power = 57, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_gear_up"] = { name = "Gear Up", type = "steel", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_giga_drain"] = { name = "Giga Drain", type = "grass", power = 86, icon = "Terra Strike", shape = "single", range = 4, cooldown = 7000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, drain = 50 }
POKEMON_MOVES["pk_giga_impact"] = { name = "Giga Impact", type = "normal", power = 172, icon = "Charge", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_glaive_rush"] = { name = "Glaive Rush", type = "dragon", power = 138, icon = "Explosion", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_glare"] = { name = "Glare", type = "normal", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_grass_knot"] = { name = "Grass Knot", type = "grass", power = 69, icon = "Terra Wave", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_grass_pledge"] = { name = "Grass Pledge", type = "grass", power = 92, icon = "Wild Growth", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_grass_whistle"] = { name = "Grass Whistle", type = "grass", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_grassy_glide"] = { name = "Grassy Glide", type = "grass", power = 63, icon = "Ultimate Terra Strike", shape = "single", range = 1, cooldown = 5000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_growth"] = { name = "Growth", type = "normal", icon = "Blood Rage", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_guillotine"] = { name = "Guillotine", type = "normal", power = 172, icon = "Groundshaker", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_gunk_shot"] = { name = "Gunk Shot", type = "poison", power = 138, icon = "Envenom", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 30, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_gust"] = { name = "Gust", type = "flying", power = 46, icon = "Whirlwind Throw", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_BIGCLOUDS }
POKEMON_MOVES["pk_gyro_ball"] = { name = "Gyro Ball", type = "steel", power = 69, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_hammer_arm"] = { name = "Hammer Arm", type = "fighting", power = 115, icon = "Groundshaker", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_hard_press"] = { name = "Hard Press", type = "steel", power = 69, icon = "Groundshaker", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_harden"] = { name = "Harden", type = "normal", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_head_smash"] = { name = "Head Smash", type = "rock", power = 172, icon = "Stone Shower", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_headbutt"] = { name = "Headbutt", type = "normal", power = 80, icon = "Physical Strike", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_headlong_rush"] = { name = "Headlong Rush", type = "ground", power = 138, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_heal_pulse"] = { name = "Heal Pulse", type = "psychic", icon = "Ultimate Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_heart_stamp"] = { name = "Heart Stamp", type = "psychic", power = 69, icon = "Heavy Magic Missile", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_heat_crash"] = { name = "Heat Crash", type = "fire", power = 69, icon = "Fire Wave", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_heat_wave"] = { name = "Heat Wave", type = "fire", power = 109, icon = "Fireball", shape = "wave", length = 4, spread = 2, cooldown = 11500, effect = CONST_ME_FIREAREA, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_heavy_slam"] = { name = "Heavy Slam", type = "steel", power = 69, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_hex"] = { name = "Hex", type = "ghost", power = 75, icon = "Death Strike", shape = "single", range = 4, cooldown = 6000, shoot = CONST_ANI_DEATH, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_hidden_power"] = { name = "Hidden Power", type = "normal", power = 69, icon = "Front Sweep", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_high_horsepower"] = { name = "High Horsepower", type = "ground", power = 109, icon = "Avalanche", shape = "single", range = 1, cooldown = 8500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_high_jump_kick"] = { name = "High Jump Kick", type = "fighting", power = 150, icon = "Berserk", shape = "single", range = 1, cooldown = 11500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_hone_claws"] = { name = "Hone Claws", type = "dark", icon = "Blood Rage", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_horn_attack"] = { name = "Horn Attack", type = "normal", power = 75, icon = "Charge", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_horn_drill"] = { name = "Horn Drill", type = "normal", power = 172, icon = "Charge", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_horn_leech"] = { name = "Horn Leech", type = "grass", power = 86, icon = "Terra Wave", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_SMALLPLANTS, drain = 50 }
POKEMON_MOVES["pk_howl"] = { name = "Howl", type = "normal", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_hurricane"] = { name = "Hurricane", type = "flying", power = 126, icon = "Front Sweep", shape = "wave", length = 5, spread = 3, cooldown = 13000, effect = CONST_ME_BIGCLOUDS, condition = { type = "slow", chance = 30, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_hydro_cannon"] = { name = "Hydro Cannon", type = "water", power = 172, icon = "Icicle", shape = "beam", length = 6, cooldown = 18000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_hydro_pump"] = { name = "Hydro Pump", type = "water", power = 126, icon = "Ice Strike", shape = "beam", length = 6, cooldown = 13000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_hyper_beam"] = { name = "Hyper Beam", type = "normal", power = 172, icon = "Charge", shape = "beam", length = 6, cooldown = 18000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_hyper_drill"] = { name = "Hyper Drill", type = "normal", power = 115, icon = "Charge", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_hyper_fang"] = { name = "Hyper Fang", type = "normal", power = 92, icon = "Berserk", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_hyper_voice"] = { name = "Hyper Voice", type = "normal", power = 103, icon = "Groundshaker", shape = "wave", length = 4, spread = 2, cooldown = 11000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_hypnosis"] = { name = "Hypnosis", type = "psychic", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_ice_ball"] = { name = "Ice Ball", type = "ice", power = 35, icon = "Icicle", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_ice_beam"] = { name = "Ice Beam", type = "ice", power = 103, icon = "Strong Ice Strike", shape = "beam", length = 5, cooldown = 11000, effect = CONST_ME_ICEATTACK, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_ice_fang"] = { name = "Ice Fang", type = "ice", power = 75, icon = "Ice Strike", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_ICEATTACK, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_ice_hammer"] = { name = "Ice Hammer", type = "ice", power = 115, icon = "Strong Ice Wave", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_ice_punch"] = { name = "Ice Punch", type = "ice", power = 86, icon = "Ultimate Ice Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_ICEATTACK, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_ice_shard"] = { name = "Ice Shard", type = "ice", power = 46, icon = "Strong Ice Wave", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_ice_spinner"] = { name = "Ice Spinner", type = "ice", power = 92, icon = "Icicle", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_icicle_crash"] = { name = "Icicle Crash", type = "ice", power = 98, icon = "Ice Strike", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_icicle_spear"] = { name = "Icicle Spear", type = "ice", power = 35, icon = "Ice Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_icy_wind"] = { name = "Icy Wind", type = "ice", power = 63, icon = "Strong Ice Strike", shape = "wave", length = 4, spread = 2, cooldown = 6500, effect = CONST_ME_ICETORNADO }
POKEMON_MOVES["pk_incinerate"] = { name = "Incinerate", type = "fire", power = 69, icon = "Fire Wave", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_FIREAREA }
POKEMON_MOVES["pk_inferno"] = { name = "Inferno", type = "fire", power = 115, icon = "Flame Strike", shape = "single", range = 5, cooldown = 9000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 100, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_infestation"] = { name = "Infestation", type = "bug", power = 35, icon = "Wrath of Nature", shape = "single", range = 4, cooldown = 3000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_iron_defense"] = { name = "Iron Defense", type = "steel", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_iron_head"] = { name = "Iron Head", type = "steel", power = 92, icon = "Ethereal Spear", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_iron_tail"] = { name = "Iron Tail", type = "steel", power = 115, icon = "Ethereal Spear", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_jaw_lock"] = { name = "Jaw Lock", type = "dark", power = 92, icon = "Annihilation", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_jet_punch"] = { name = "Jet Punch", type = "water", power = 69, icon = "Ice Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_jump_kick"] = { name = "Jump Kick", type = "fighting", power = 115, icon = "Blood Rage", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_jungle_healing"] = { name = "Jungle Healing", type = "grass", icon = "Ultimate Healing", heal = 25, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_karate_chop"] = { name = "Karate Chop", type = "fighting", power = 57, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_knock_off"] = { name = "Knock Off", type = "dark", power = 75, icon = "Annihilation", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_lash_out"] = { name = "Lash Out", type = "dark", power = 86, icon = "Soulfire", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_last_resort"] = { name = "Last Resort", type = "normal", power = 161, icon = "Groundshaker", shape = "single", range = 1, cooldown = 12500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_lava_plume"] = { name = "Lava Plume", type = "fire", power = 92, icon = "Explosion", shape = "circle", area = 2, cooldown = 9500, effect = CONST_ME_FIREAREA, condition = { type = "burn", chance = 30, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_leaf_blade"] = { name = "Leaf Blade", type = "grass", power = 103, icon = "Ultimate Terra Strike", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_leaf_storm"] = { name = "Leaf Storm", type = "grass", power = 150, icon = "Wrath of Nature", shape = "rain", radius = 3, range = 6, cooldown = 15500, effect = CONST_ME_PLANTATTACK, shoot = CONST_ANI_SMALLEARTH }
POKEMON_MOVES["pk_leaf_tornado"] = { name = "Leaf Tornado", type = "grass", power = 75, icon = "Strong Terra Strike", shape = "rain", radius = 2, range = 6, cooldown = 8000, effect = CONST_ME_PLANTATTACK, shoot = CONST_ANI_SMALLEARTH }
POKEMON_MOVES["pk_leafage"] = { name = "Leafage", type = "grass", power = 46, icon = "Wild Growth", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_leech_life"] = { name = "Leech Life", type = "bug", power = 92, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITBYPOISON, drain = 50 }
POKEMON_MOVES["pk_lick"] = { name = "Lick", type = "ghost", power = 35, icon = "Annihilation", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_MORTAREA, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_life_dew"] = { name = "Life Dew", type = "water", icon = "Ultimate Healing", heal = 25, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_liquidation"] = { name = "Liquidation", type = "water", power = 98, icon = "Ice Strike", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_lovely_kiss"] = { name = "Lovely Kiss", type = "normal", icon = "Paralyze", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_low_kick"] = { name = "Low Kick", type = "fighting", power = 69, icon = "Groundshaker", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_low_sweep"] = { name = "Low Sweep", type = "fighting", power = 75, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_lunge"] = { name = "Lunge", type = "bug", power = 92, icon = "Wild Growth", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_luster_purge"] = { name = "Luster Purge", type = "psychic", power = 109, icon = "Energy Beam", shape = "single", range = 5, cooldown = 8500, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_mach_punch"] = { name = "Mach Punch", type = "fighting", power = 46, icon = "Blood Rage", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_magical_leaf"] = { name = "Magical Leaf", type = "grass", power = 69, icon = "Wrath of Nature", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_magnet_bomb"] = { name = "Magnet Bomb", type = "steel", power = 69, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_magnetic_flux"] = { name = "Magnetic Flux", type = "electric", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_magnitude"] = { name = "Magnitude", type = "ground", power = 69, icon = "Strong Terra Strike", shape = "circle", area = 2, cooldown = 7000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_meditate"] = { name = "Meditate", type = "psychic", icon = "Berserk", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_mega_drain"] = { name = "Mega Drain", type = "grass", power = 46, icon = "Wrath of Nature", shape = "single", range = 4, cooldown = 3500, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, drain = 50 }
POKEMON_MOVES["pk_mega_kick"] = { name = "Mega Kick", type = "normal", power = 138, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_mega_punch"] = { name = "Mega Punch", type = "normal", power = 92, icon = "Charge", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_megahorn"] = { name = "Megahorn", type = "bug", power = 138, icon = "Terra Strike", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_metal_burst"] = { name = "Metal Burst", type = "steel", power = 69, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_metal_claw"] = { name = "Metal Claw", type = "steel", power = 57, icon = "Physical Strike", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_meteor_assault"] = { name = "Meteor Assault", type = "fighting", power = 172, icon = "Fierce Berserk", shape = "rain", radius = 3, range = 6, cooldown = 18000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_WHIRLWINDSWORD }
POKEMON_MOVES["pk_meteor_beam"] = { name = "Meteor Beam", type = "rock", power = 138, icon = "Whirlwind Throw", shape = "rain", radius = 3, range = 6, cooldown = 14500, effect = CONST_ME_STONES, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_meteor_mash"] = { name = "Meteor Mash", type = "steel", power = 103, icon = "Brutal Strike", shape = "rain", radius = 2, range = 6, cooldown = 11000, effect = CONST_ME_STONES, shoot = CONST_ANI_SPEAR }
POKEMON_MOVES["pk_milk_drink"] = { name = "Milk Drink", type = "normal", icon = "Ultimate Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_minimize"] = { name = "Minimize", type = "normal", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_mirror_coat"] = { name = "Mirror Coat", type = "psychic", power = 69, icon = "Holy Missile", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_mirror_shot"] = { name = "Mirror Shot", type = "steel", power = 75, icon = "Strong Ethereal Spear", shape = "single", range = 4, cooldown = 6000, shoot = CONST_ANI_SPEAR, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_mist_ball"] = { name = "Mist Ball", type = "psychic", power = 109, icon = "Energy Beam", shape = "burst", radius = 1, range = 5, cooldown = 11500, effect = CONST_ME_HOLYAREA, shoot = CONST_ANI_SMALLHOLY }
POKEMON_MOVES["pk_misty_explosion"] = { name = "Misty Explosion", type = "fairy", power = 115, icon = "Salvation", shape = "circle", area = 3, cooldown = 12000, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_moonblast"] = { name = "Moonblast", type = "fairy", power = 109, icon = "Divine Missile", shape = "burst", radius = 1, range = 5, cooldown = 11500, effect = CONST_ME_HOLYAREA, shoot = CONST_ANI_SMALLHOLY }
POKEMON_MOVES["pk_moonlight"] = { name = "Moonlight", type = "fairy", icon = "Divine Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_morning_sun"] = { name = "Morning Sun", type = "normal", icon = "Ultimate Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_mortal_spin"] = { name = "Mortal Spin", type = "poison", power = 35, icon = "Terra Wave", shape = "wave", length = 4, spread = 2, cooldown = 4000, effect = CONST_ME_GREEN_RINGS }
POKEMON_MOVES["pk_mud_bomb"] = { name = "Mud Bomb", type = "ground", power = 75, icon = "Stalagmite", shape = "burst", radius = 1, range = 5, cooldown = 8000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_SMALLSTONE }
POKEMON_MOVES["pk_mud_shot"] = { name = "Mud Shot", type = "ground", power = 63, icon = "Strong Terra Strike", shape = "single", range = 4, cooldown = 5000, shoot = CONST_ANI_SMALLSTONE, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_mud_slap"] = { name = "Mud-Slap", type = "ground", power = 35, icon = "Stone Shower", shape = "single", range = 4, cooldown = 3000, shoot = CONST_ANI_SMALLSTONE, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_muddy_water"] = { name = "Muddy Water", type = "water", power = 103, icon = "Strong Ice Strike", shape = "wave", length = 4, spread = 2, cooldown = 11000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_mystical_fire"] = { name = "Mystical Fire", type = "fire", power = 86, icon = "Ultimate Flame Strike", shape = "single", range = 4, cooldown = 7000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_nasty_plot"] = { name = "Nasty Plot", type = "dark", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_natural_gift"] = { name = "Natural Gift", type = "normal", power = 69, icon = "Charge", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_needle_arm"] = { name = "Needle Arm", type = "grass", power = 69, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_night_daze"] = { name = "Night Daze", type = "dark", power = 98, icon = "Sudden Death", shape = "single", range = 5, cooldown = 7500, shoot = CONST_ANI_SUDDENDEATH, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_night_shade"] = { name = "Night Shade", type = "ghost", power = 69, icon = "Death Strike", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_DEATH, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_night_slash"] = { name = "Night Slash", type = "dark", power = 80, icon = "Soulfire", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_no_retreat"] = { name = "No Retreat", type = "fighting", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_nuzzle"] = { name = "Nuzzle", type = "electric", power = 35, icon = "Great Energy Beam", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 100, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_octazooka"] = { name = "Octazooka", type = "water", power = 75, icon = "Strong Ice Wave", shape = "single", range = 4, cooldown = 6000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_ominous_wind"] = { name = "Ominous Wind", type = "ghost", power = 69, icon = "Curse", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_origin_pulse"] = { name = "Origin Pulse", type = "water", power = 126, icon = "Ice Wave", shape = "circle", area = 3, cooldown = 13000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_outrage"] = { name = "Outrage", type = "dragon", power = 138, icon = "Hells Core", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_overdrive"] = { name = "Overdrive", type = "electric", power = 92, icon = "Rage of the Skies", shape = "wave", length = 4, spread = 2, cooldown = 9500, effect = CONST_ME_ENERGYAREA }
POKEMON_MOVES["pk_overheat"] = { name = "Overheat", type = "fire", power = 150, icon = "Fireball", shape = "single", range = 5, cooldown = 11500, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_parabolic_charge"] = { name = "Parabolic Charge", type = "electric", power = 75, icon = "Great Energy Beam", shape = "circle", area = 2, cooldown = 8000, effect = CONST_ME_ENERGYAREA, drain = 50 }
POKEMON_MOVES["pk_pay_day"] = { name = "Pay Day", type = "normal", power = 46, icon = "Front Sweep", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_payback"] = { name = "Payback", type = "dark", power = 57, icon = "Inflict Wound", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_peck"] = { name = "Peck", type = "flying", power = 40, icon = "Front Sweep", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_perish_song"] = { name = "Perish Song", type = "normal", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_petal_blizzard"] = { name = "Petal Blizzard", type = "grass", power = 103, icon = "Strong Terra Strike", shape = "circle", area = 2, cooldown = 11000, effect = CONST_ME_PLANTATTACK }
POKEMON_MOVES["pk_petal_dance"] = { name = "Petal Dance", type = "grass", power = 138, icon = "Strong Terra Strike", shape = "single", range = 5, cooldown = 11000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_phantom_force"] = { name = "Phantom Force", type = "ghost", power = 103, icon = "Annihilation", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_pin_missile"] = { name = "Pin Missile", type = "bug", power = 35, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_play_rough"] = { name = "Play Rough", type = "fairy", power = 103, icon = "Salvation", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_HOLYDAMAGE }
POKEMON_MOVES["pk_pluck"] = { name = "Pluck", type = "flying", power = 69, icon = "Rage of the Skies", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_poison_fang"] = { name = "Poison Fang", type = "poison", power = 57, icon = "Poison Bomb", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 50, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_poison_gas"] = { name = "Poison Gas", type = "poison", icon = "Envenom", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 100, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_poison_jab"] = { name = "Poison Jab", type = "poison", power = 92, icon = "Envenom", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 30, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_poison_powder"] = { name = "Poison Powder", type = "poison", icon = "Envenom", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 100, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_poison_sting"] = { name = "Poison Sting", type = "poison", power = 35, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 30, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_poison_tail"] = { name = "Poison Tail", type = "poison", power = 57, icon = "Terra Wave", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 10, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_pollen_puff"] = { name = "Pollen Puff", type = "bug", power = 103, icon = "Poison Bomb", shape = "single", range = 5, cooldown = 8000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_poltergeist"] = { name = "Poltergeist", type = "ghost", power = 126, icon = "Annihilation", shape = "single", range = 1, cooldown = 10000, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_pounce"] = { name = "Pounce", type = "bug", power = 57, icon = "Poison Bomb", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_pound"] = { name = "Pound", type = "normal", power = 46, icon = "Physical Strike", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_powder_snow"] = { name = "Powder Snow", type = "ice", power = 46, icon = "Strong Ice Wave", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_ICETORNADO, condition = { type = "slow", chance = 10, power = 0, ticks = 5 } }
POKEMON_MOVES["pk_power_gem"] = { name = "Power Gem", type = "rock", power = 92, icon = "Whirlwind Throw", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_power_trip"] = { name = "Power Trip", type = "dark", power = 35, icon = "Death Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_power_up_punch"] = { name = "Power-Up Punch", type = "fighting", power = 46, icon = "Groundshaker", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_power_whip"] = { name = "Power Whip", type = "grass", power = 138, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_precipice_blades"] = { name = "Precipice Blades", type = "ground", power = 138, icon = "Terra Strike", shape = "wave", length = 5, spread = 3, cooldown = 14500, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_present"] = { name = "Present", type = "normal", power = 69, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_psybeam"] = { name = "Psybeam", type = "psychic", power = 75, icon = "Holy Flash", shape = "beam", length = 5, cooldown = 8000, effect = CONST_ME_PURPLEENERGY, condition = { type = "slow", chance = 10, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_psychic"] = { name = "Psychic", type = "psychic", power = 103, icon = "Energy Beam", shape = "single", range = 5, cooldown = 8000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psychic_fangs"] = { name = "Psychic Fangs", type = "psychic", power = 98, icon = "Great Energy Beam", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psychic_noise"] = { name = "Psychic Noise", type = "psychic", power = 86, icon = "Great Energy Beam", shape = "single", range = 4, cooldown = 7000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psycho_boost"] = { name = "Psycho Boost", type = "psychic", power = 161, icon = "Energy Beam", shape = "single", range = 5, cooldown = 12500, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psycho_cut"] = { name = "Psycho Cut", type = "psychic", power = 80, icon = "Holy Flash", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psyshield_bash"] = { name = "Psyshield Bash", type = "psychic", power = 80, icon = "Heavy Magic Missile", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psyshock"] = { name = "Psyshock", type = "psychic", power = 92, icon = "Divine Missile", shape = "beam", length = 5, cooldown = 9500, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psystrike"] = { name = "Psystrike", type = "psychic", power = 115, icon = "Divine Missile", shape = "single", range = 5, cooldown = 9000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_psywave"] = { name = "Psywave", type = "psychic", power = 69, icon = "Divine Missile", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_punishment"] = { name = "Punishment", type = "dark", power = 69, icon = "Annihilation", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_pursuit"] = { name = "Pursuit", type = "dark", power = 46, icon = "Sudden Death", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_pyro_ball"] = { name = "Pyro Ball", type = "fire", power = 138, icon = "Great Fireball", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 10, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_quick_attack"] = { name = "Quick Attack", type = "normal", power = 46, icon = "Physical Strike", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_quiver_dance"] = { name = "Quiver Dance", type = "bug", icon = "Blood Rage", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_rage"] = { name = "Rage", type = "normal", power = 35, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_rage_fist"] = { name = "Rage Fist", type = "ghost", power = 57, icon = "Curse", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_raging_bull"] = { name = "Raging Bull", type = "normal", power = 103, icon = "Physical Strike", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_raging_fury"] = { name = "Raging Fury", type = "fire", power = 138, icon = "Ultimate Flame Strike", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_rapid_spin"] = { name = "Rapid Spin", type = "normal", power = 57, icon = "Berserk", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_razor_leaf"] = { name = "Razor Leaf", type = "grass", power = 63, icon = "Terra Wave", shape = "wave", length = 4, spread = 2, cooldown = 6500, effect = CONST_ME_PLANTATTACK }
POKEMON_MOVES["pk_razor_shell"] = { name = "Razor Shell", type = "water", power = 86, icon = "Eternal Winter", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_razor_wind"] = { name = "Razor Wind", type = "normal", power = 92, icon = "Fierce Berserk", shape = "wave", length = 4, spread = 2, cooldown = 9500, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_recover"] = { name = "Recover", type = "normal", icon = "Heal Friend", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_retaliate"] = { name = "Retaliate", type = "normal", power = 80, icon = "Front Sweep", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_return"] = { name = "Return", type = "normal", power = 69, icon = "Front Sweep", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_revenge"] = { name = "Revenge", type = "fighting", power = 69, icon = "Berserk", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_reversal"] = { name = "Reversal", type = "fighting", power = 69, icon = "Blood Rage", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_rising_voltage"] = { name = "Rising Voltage", type = "electric", power = 80, icon = "Rage of the Skies", shape = "single", range = 4, cooldown = 6500, shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_rock_blast"] = { name = "Rock Blast", type = "rock", power = 35, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_rock_climb"] = { name = "Rock Climb", type = "normal", power = 103, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 20, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_rock_polish"] = { name = "Rock Polish", type = "rock", icon = "Magic Shield", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_rock_slide"] = { name = "Rock Slide", type = "rock", power = 86, icon = "Groundshaker", shape = "rain", radius = 2, range = 6, cooldown = 9000, effect = CONST_ME_STONES, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_rock_smash"] = { name = "Rock Smash", type = "fighting", power = 46, icon = "Groundshaker", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_rock_throw"] = { name = "Rock Throw", type = "rock", power = 57, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_rock_tomb"] = { name = "Rock Tomb", type = "rock", power = 69, icon = "Stalagmite", shape = "rain", radius = 2, range = 6, cooldown = 7000, effect = CONST_ME_STONES, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_rock_wrecker"] = { name = "Rock Wrecker", type = "rock", power = 172, icon = "Stone Shower", shape = "single", range = 1, cooldown = 13500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_rolling_kick"] = { name = "Rolling Kick", type = "fighting", power = 69, icon = "Berserk", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_rollout"] = { name = "Rollout", type = "rock", power = 35, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_roost"] = { name = "Roost", type = "flying", icon = "Divine Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_rototiller"] = { name = "Rototiller", type = "ground", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_round"] = { name = "Round", type = "normal", power = 69, icon = "Whirlwind Throw", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_sacred_fire"] = { name = "Sacred Fire", type = "fire", power = 115, icon = "Fireball", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 50, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_sacred_sword"] = { name = "Sacred Sword", type = "fighting", power = 103, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_sand_tomb"] = { name = "Sand Tomb", type = "ground", power = 40, icon = "Stone Shower", shape = "rain", radius = 2, range = 6, cooldown = 4000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_SMALLSTONE, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_scald"] = { name = "Scald", type = "water", power = 92, icon = "Ice Strike", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH, condition = { type = "burn", chance = 30, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_scale_shot"] = { name = "Scale Shot", type = "dragon", power = 35, icon = "Ultimate Flame Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_scorching_sands"] = { name = "Scorching Sands", type = "ground", power = 80, icon = "Avalanche", shape = "single", range = 4, cooldown = 6500, shoot = CONST_ANI_SMALLSTONE, effect = CONST_ME_STONES, condition = { type = "burn", chance = 30, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_scratch"] = { name = "Scratch", type = "normal", power = 46, icon = "Physical Strike", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_secret_power"] = { name = "Secret Power", type = "normal", power = 80, icon = "Groundshaker", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_seed_bomb"] = { name = "Seed Bomb", type = "grass", power = 92, icon = "Ultimate Terra Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_seismic_toss"] = { name = "Seismic Toss", type = "fighting", power = 69, icon = "Blood Rage", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_self_destruct"] = { name = "Self-Destruct", type = "normal", power = 200, icon = "Berserk", shape = "circle", area = 3, cooldown = 24000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_shadow_ball"] = { name = "Shadow Ball", type = "ghost", power = 92, icon = "Sudden Death", shape = "burst", radius = 1, range = 5, cooldown = 9500, effect = CONST_ME_MORTAREA, shoot = CONST_ANI_DEATH }
POKEMON_MOVES["pk_shadow_bone"] = { name = "Shadow Bone", type = "ghost", power = 98, icon = "Inflict Wound", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_shadow_claw"] = { name = "Shadow Claw", type = "ghost", power = 80, icon = "Annihilation", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_shadow_punch"] = { name = "Shadow Punch", type = "ghost", power = 69, icon = "Inflict Wound", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_shadow_sneak"] = { name = "Shadow Sneak", type = "ghost", power = 46, icon = "Curse", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_MORTAREA }
POKEMON_MOVES["pk_sharpen"] = { name = "Sharpen", type = "normal", icon = "Sharpshooter", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_sheer_cold"] = { name = "Sheer Cold", type = "ice", power = 172, icon = "Avalanche", shape = "single", range = 5, cooldown = 13500, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_shift_gear"] = { name = "Shift Gear", type = "steel", icon = "Sharpshooter", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_shock_wave"] = { name = "Shock Wave", type = "electric", power = 69, icon = "Rage of the Skies", shape = "beam", length = 5, cooldown = 7000, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_signal_beam"] = { name = "Signal Beam", type = "bug", power = 86, icon = "Wild Growth", shape = "beam", length = 5, cooldown = 9000, effect = CONST_ME_HITBYPOISON, condition = { type = "slow", chance = 10, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_silver_wind"] = { name = "Silver Wind", type = "bug", power = 69, icon = "Terra Strike", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_CARNIPHILA }
POKEMON_MOVES["pk_sing"] = { name = "Sing", type = "normal", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_skitter_smack"] = { name = "Skitter Smack", type = "bug", power = 80, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_skull_bash"] = { name = "Skull Bash", type = "normal", power = 150, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 11500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_sky_attack"] = { name = "Sky Attack", type = "flying", power = 161, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 12500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_sky_drop"] = { name = "Sky Drop", type = "flying", power = 69, icon = "Ethereal Spear", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_sky_uppercut"] = { name = "Sky Uppercut", type = "fighting", power = 98, icon = "Berserk", shape = "single", range = 1, cooldown = 7500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_slack_off"] = { name = "Slack Off", type = "normal", icon = "Ultimate Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_slam"] = { name = "Slam", type = "normal", power = 92, icon = "Front Sweep", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_slash"] = { name = "Slash", type = "normal", power = 80, icon = "Front Sweep", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_sleep_powder"] = { name = "Sleep Powder", type = "grass", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_sludge"] = { name = "Sludge", type = "poison", power = 75, icon = "Terra Wave", shape = "burst", radius = 1, range = 5, cooldown = 8000, effect = CONST_ME_GREEN_RINGS, shoot = CONST_ANI_POISON, condition = { type = "poison", chance = 30, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_sludge_bomb"] = { name = "Sludge Bomb", type = "poison", power = 103, icon = "Strong Terra Strike", shape = "burst", radius = 1, range = 5, cooldown = 11000, effect = CONST_ME_GREEN_RINGS, shoot = CONST_ANI_POISON, condition = { type = "poison", chance = 30, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_sludge_wave"] = { name = "Sludge Wave", type = "poison", power = 109, icon = "Strong Terra Strike", shape = "circle", area = 2, cooldown = 11500, effect = CONST_ME_GREEN_RINGS, condition = { type = "poison", chance = 10, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_smack_down"] = { name = "Smack Down", type = "rock", power = 57, icon = "Groundshaker", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_smart_strike"] = { name = "Smart Strike", type = "steel", power = 80, icon = "Groundshaker", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_smelling_salts"] = { name = "Smelling Salts", type = "normal", power = 80, icon = "Berserk", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_smog"] = { name = "Smog", type = "poison", power = 35, icon = "Terra Wave", shape = "wave", length = 4, spread = 2, cooldown = 4000, effect = CONST_ME_GREEN_RINGS, condition = { type = "poison", chance = 40, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_snarl"] = { name = "Snarl", type = "dark", power = 63, icon = "Curse", shape = "wave", length = 4, spread = 2, cooldown = 6500, effect = CONST_ME_BLACKSMOKE }
POKEMON_MOVES["pk_snore"] = { name = "Snore", type = "normal", power = 57, icon = "Fierce Berserk", shape = "single", range = 4, cooldown = 4500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_soft_boiled"] = { name = "Soft-Boiled", type = "normal", icon = "Light Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_solar_beam"] = { name = "Solar Beam", type = "grass", power = 138, icon = "Terra Strike", shape = "beam", length = 6, cooldown = 14500, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_solar_blade"] = { name = "Solar Blade", type = "grass", power = 144, icon = "Terra Wave", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_sonic_boom"] = { name = "Sonic Boom", type = "normal", power = 69, icon = "Whirlwind Throw", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_spark"] = { name = "Spark", type = "electric", power = 75, icon = "Strong Energy Strike", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_sparkling_aria"] = { name = "Sparkling Aria", type = "water", power = 103, icon = "Strong Ice Wave", shape = "circle", area = 2, cooldown = 11000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_spike_cannon"] = { name = "Spike Cannon", type = "normal", power = 35, icon = "Fierce Berserk", shape = "rain", radius = 2, range = 6, cooldown = 4000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_spirit_break"] = { name = "Spirit Break", type = "fairy", power = 86, icon = "Divine Healing", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HOLYDAMAGE }
POKEMON_MOVES["pk_spit_up"] = { name = "Spit Up", type = "normal", power = 69, icon = "Fierce Berserk", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_spore"] = { name = "Spore", type = "grass", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_steamroller"] = { name = "Steamroller", type = "bug", power = 75, icon = "Wild Growth", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_steel_beam"] = { name = "Steel Beam", type = "steel", power = 161, icon = "Physical Strike", shape = "beam", length = 6, cooldown = 17000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_steel_roller"] = { name = "Steel Roller", type = "steel", power = 150, icon = "Physical Strike", shape = "single", range = 1, cooldown = 11500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_steel_wing"] = { name = "Steel Wing", type = "steel", power = 80, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_stomp"] = { name = "Stomp", type = "normal", power = 75, icon = "Berserk", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_stomping_tantrum"] = { name = "Stomping Tantrum", type = "ground", power = 86, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_stone_axe"] = { name = "Stone Axe", type = "rock", power = 75, icon = "Strong Terra Strike", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_STONES }
POKEMON_MOVES["pk_stone_edge"] = { name = "Stone Edge", type = "rock", power = 115, icon = "Whirlwind Throw", shape = "rain", radius = 3, range = 6, cooldown = 12000, effect = CONST_ME_STONES, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_stored_power"] = { name = "Stored Power", type = "psychic", power = 35, icon = "Holy Flash", shape = "single", range = 4, cooldown = 3000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_storm_throw"] = { name = "Storm Throw", type = "fighting", power = 69, icon = "Charge", shape = "rain", radius = 2, range = 6, cooldown = 7000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_WHIRLWINDSWORD }
POKEMON_MOVES["pk_strength"] = { name = "Strength", type = "normal", power = 92, icon = "Physical Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_struggle_bug"] = { name = "Struggle Bug", type = "bug", power = 57, icon = "Terra Strike", shape = "wave", length = 4, spread = 2, cooldown = 6000, effect = CONST_ME_CARNIPHILA }
POKEMON_MOVES["pk_stuff_cheeks"] = { name = "Stuff Cheeks", type = "normal", icon = "Protector", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_stun_spore"] = { name = "Stun Spore", type = "grass", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLEARTH, effect = CONST_ME_SMALLPLANTS, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_submission"] = { name = "Submission", type = "fighting", power = 92, icon = "Groundshaker", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_sucker_punch"] = { name = "Sucker Punch", type = "dark", power = 80, icon = "Curse", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_super_fang"] = { name = "Super Fang", type = "normal", power = 69, icon = "Charge", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_supercell_slam"] = { name = "Supercell Slam", type = "electric", power = 115, icon = "Great Energy Beam", shape = "single", range = 1, cooldown = 9000, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_superpower"] = { name = "Superpower", type = "fighting", power = 138, icon = "Charge", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_supersonic"] = { name = "Supersonic", type = "normal", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_surf"] = { name = "Surf", type = "water", power = 103, icon = "Strong Ice Strike", shape = "circle", area = 2, cooldown = 11000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_swallow"] = { name = "Swallow", type = "normal", icon = "Light Healing", heal = 25, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_sweet_kiss"] = { name = "Sweet Kiss", type = "fairy", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_SMALLHOLY, effect = CONST_ME_HOLYDAMAGE, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_swift"] = { name = "Swift", type = "normal", power = 69, icon = "Brutal Strike", shape = "wave", length = 4, spread = 2, cooldown = 7000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_swords_dance"] = { name = "Swords Dance", type = "normal", icon = "Berserk", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_synchronoise"] = { name = "Synchronoise", type = "psychic", power = 138, icon = "Holy Flash", shape = "circle", area = 3, cooldown = 14500, effect = CONST_ME_HOLYAREA }
POKEMON_MOVES["pk_synthesis"] = { name = "Synthesis", type = "grass", icon = "Light Healing", heal = 50, cooldown = 25000, effect = CONST_ME_MAGIC_GREEN }
POKEMON_MOVES["pk_tackle"] = { name = "Tackle", type = "normal", power = 46, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 3500, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_tail_glow"] = { name = "Tail Glow", type = "bug", icon = "Charge", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_tail_slap"] = { name = "Tail Slap", type = "normal", power = 35, icon = "Brutal Strike", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_take_down"] = { name = "Take Down", type = "normal", power = 103, icon = "Whirlwind Throw", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_teeter_dance"] = { name = "Teeter Dance", type = "normal", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_temper_flare"] = { name = "Temper Flare", type = "fire", power = 86, icon = "Flame Strike", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_FIREATTACK }
POKEMON_MOVES["pk_tera_blast"] = { name = "Tera Blast", type = "normal", power = 92, icon = "Berserk", shape = "burst", radius = 1, range = 5, cooldown = 9500, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_terrain_pulse"] = { name = "Terrain Pulse", type = "normal", power = 57, icon = "Berserk", shape = "beam", length = 5, cooldown = 6000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_thief"] = { name = "Thief", type = "dark", power = 69, icon = "Soulfire", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_thrash"] = { name = "Thrash", type = "normal", power = 138, icon = "Fierce Berserk", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_throat_chop"] = { name = "Throat Chop", type = "dark", power = 92, icon = "Annihilation", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_MAGIC_RED }
POKEMON_MOVES["pk_thunder"] = { name = "Thunder", type = "electric", power = 126, icon = "Energybomb", shape = "single", range = 5, cooldown = 10000, shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 30, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_thunder_fang"] = { name = "Thunder Fang", type = "electric", power = 75, icon = "Energy Beam", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 10, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_thunder_punch"] = { name = "Thunder Punch", type = "electric", power = 86, icon = "Thunderstorm", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 10, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_thunder_shock"] = { name = "Thunder Shock", type = "electric", power = 46, icon = "Great Energy Beam", shape = "beam", length = 5, cooldown = 5000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 10, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_thunder_wave"] = { name = "Thunder Wave", type = "electric", icon = "Curse", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 100, power = 10, ticks = 4 } }
POKEMON_MOVES["pk_thunderbolt"] = { name = "Thunderbolt", type = "electric", power = 103, icon = "Rage of the Skies", shape = "beam", length = 5, cooldown = 11000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 10, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_toxic"] = { name = "Toxic", type = "poison", icon = "Poison Bomb", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_POISON, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 100, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_trailblaze"] = { name = "Trailblaze", type = "grass", power = 57, icon = "Terra Wave", shape = "single", range = 1, cooldown = 4500, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_tri_attack"] = { name = "Tri Attack", type = "normal", power = 92, icon = "Physical Strike", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_triple_axel"] = { name = "Triple Axel", type = "ice", power = 35, icon = "Icicle", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_ICEATTACK }
POKEMON_MOVES["pk_triple_kick"] = { name = "Triple Kick", type = "fighting", power = 35, icon = "Charge", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_trump_card"] = { name = "Trump Card", type = "normal", power = 69, icon = "Brutal Strike", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_twin_beam"] = { name = "Twin Beam", type = "psychic", power = 46, icon = "Energy Beam", shape = "beam", length = 5, cooldown = 5000, effect = CONST_ME_PURPLEENERGY }
POKEMON_MOVES["pk_twineedle"] = { name = "Twineedle", type = "bug", power = 35, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITBYPOISON, condition = { type = "poison", chance = 20, power = 8, ticks = 8 } }
POKEMON_MOVES["pk_twister"] = { name = "Twister", type = "dragon", power = 46, icon = "Annihilation", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_EXPLOSIONAREA }
POKEMON_MOVES["pk_u_turn"] = { name = "U-turn", type = "bug", power = 80, icon = "Wrath of Nature", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_upper_hand"] = { name = "Upper Hand", type = "fighting", power = 75, icon = "Groundshaker", shape = "single", range = 1, cooldown = 6000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_uproar"] = { name = "Uproar", type = "normal", power = 103, icon = "Brutal Strike", shape = "wave", length = 4, spread = 2, cooldown = 11000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_vacuum_wave"] = { name = "Vacuum Wave", type = "fighting", power = 46, icon = "Blood Rage", shape = "wave", length = 4, spread = 2, cooldown = 5000, effect = CONST_ME_GROUNDSHAKER }
POKEMON_MOVES["pk_venoshock"] = { name = "Venoshock", type = "poison", power = 75, icon = "Envenom", shape = "beam", length = 5, cooldown = 8000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_vice_grip"] = { name = "Vise Grip", type = "normal", power = 63, icon = "Groundshaker", shape = "single", range = 1, cooldown = 5000, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_vine_whip"] = { name = "Vine Whip", type = "grass", power = 52, icon = "Wild Growth", shape = "single", range = 1, cooldown = 4000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_vital_throw"] = { name = "Vital Throw", type = "fighting", power = 80, icon = "Charge", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_volt_switch"] = { name = "Volt Switch", type = "electric", power = 80, icon = "Great Energy Beam", shape = "single", range = 4, cooldown = 6500, shoot = CONST_ANI_ENERGY, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_volt_tackle"] = { name = "Volt Tackle", type = "electric", power = 138, icon = "Great Energy Beam", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 10, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_wake_up_slap"] = { name = "Wake-Up Slap", type = "fighting", power = 80, icon = "Charge", shape = "single", range = 1, cooldown = 6500, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_water_gun"] = { name = "Water Gun", type = "water", power = 46, icon = "Eternal Winter", shape = "beam", length = 5, cooldown = 5000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_water_pledge"] = { name = "Water Pledge", type = "water", power = 92, icon = "Strong Ice Strike", shape = "single", range = 5, cooldown = 7000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_water_pulse"] = { name = "Water Pulse", type = "water", power = 69, icon = "Ice Strike", shape = "beam", length = 5, cooldown = 7000, effect = CONST_ME_WATERSPLASH, condition = { type = "slow", chance = 20, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_water_shuriken"] = { name = "Water Shuriken", type = "water", power = 35, icon = "Icicle", shape = "single", range = 4, cooldown = 3000, shoot = CONST_ANI_SMALLICE, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_water_spout"] = { name = "Water Spout", type = "water", power = 172, icon = "Strong Ice Strike", shape = "wave", length = 5, spread = 3, cooldown = 18000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_waterfall"] = { name = "Waterfall", type = "water", power = 92, icon = "Eternal Winter", shape = "rain", radius = 2, range = 6, cooldown = 9500, effect = CONST_ME_WATERSPLASH, shoot = CONST_ANI_SMALLICE }
POKEMON_MOVES["pk_wave_crash"] = { name = "Wave Crash", type = "water", power = 138, icon = "Strong Ice Strike", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_WATERSPLASH }
POKEMON_MOVES["pk_weather_ball"] = { name = "Weather Ball", type = "normal", power = 57, icon = "Brutal Strike", shape = "burst", radius = 1, range = 5, cooldown = 6000, effect = CONST_ME_GROUNDSHAKER, shoot = CONST_ANI_LARGEROCK }
POKEMON_MOVES["pk_whirlpool"] = { name = "Whirlpool", type = "water", power = 40, icon = "Strong Ice Wave", shape = "wave", length = 4, spread = 2, cooldown = 4000, effect = CONST_ME_WATERSPLASH, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_wild_charge"] = { name = "Wild Charge", type = "electric", power = 103, icon = "Energy Beam", shape = "single", range = 1, cooldown = 8000, effect = CONST_ME_ENERGYHIT }
POKEMON_MOVES["pk_will_o_wisp"] = { name = "Will-O-Wisp", type = "fire", icon = "Ignite", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_FIRE, effect = CONST_ME_FIREATTACK, condition = { type = "burn", chance = 100, power = 10, ticks = 5 } }
POKEMON_MOVES["pk_wing_attack"] = { name = "Wing Attack", type = "flying", power = 69, icon = "Strong Ethereal Spear", shape = "single", range = 1, cooldown = 5500, effect = CONST_ME_SMALLCLOUDS }
POKEMON_MOVES["pk_withdraw"] = { name = "Withdraw", type = "water", icon = "Protect Party", buff = { stat = "def", value = 0.7, duration = 8000 }, cooldown = 22000, effect = CONST_ME_BLOCKHIT }
POKEMON_MOVES["pk_wood_hammer"] = { name = "Wood Hammer", type = "grass", power = 138, icon = "Wild Growth", shape = "single", range = 1, cooldown = 11000, effect = CONST_ME_SMALLPLANTS }
POKEMON_MOVES["pk_work_up"] = { name = "Work Up", type = "normal", icon = "Sharpshooter", buff = { stat = "dmg", value = 1.3, duration = 8000 }, cooldown = 22000, effect = CONST_ME_MAGIC_BLUE }
POKEMON_MOVES["pk_wrap"] = { name = "Wrap", type = "normal", power = 35, icon = "Groundshaker", shape = "single", range = 1, cooldown = 3000, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 0, ticks = 3 } }
POKEMON_MOVES["pk_wring_out"] = { name = "Wring Out", type = "normal", power = 69, icon = "Berserk", shape = "single", range = 4, cooldown = 5500, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA }
POKEMON_MOVES["pk_x_scissor"] = { name = "X-Scissor", type = "bug", power = 92, icon = "Envenom", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_HITBYPOISON }
POKEMON_MOVES["pk_yawn"] = { name = "Yawn", type = "normal", icon = "Electrify", power = 25, range = 4, cooldown = 15000, shoot = CONST_ANI_LARGEROCK, effect = CONST_ME_HITAREA, condition = { type = "slow", chance = 100, power = 10, ticks = 3 } }
POKEMON_MOVES["pk_zap_cannon"] = { name = "Zap Cannon", type = "electric", power = 138, icon = "Rage of the Skies", shape = "beam", length = 6, cooldown = 14500, effect = CONST_ME_ENERGYHIT, condition = { type = "slow", chance = 100, power = 0, ticks = 4 } }
POKEMON_MOVES["pk_zen_headbutt"] = { name = "Zen Headbutt", type = "psychic", power = 92, icon = "Energy Beam", shape = "single", range = 1, cooldown = 7000, effect = CONST_ME_PURPLEENERGY }

POKEMON_ICON_POOLS = {
	normal = { "Brutal Strike", "Physical Strike", "Front Sweep", "Whirlwind Throw", "Berserk", "Fierce Berserk", "Groundshaker", "Charge" },
	fighting = { "Physical Strike", "Brutal Strike", "Berserk", "Fierce Berserk", "Groundshaker", "Charge", "Blood Rage" },
	flying = { "Whirlwind Throw", "Front Sweep", "Rage of the Skies", "Ethereal Spear", "Strong Ethereal Spear", "Swift Foot" },
	steel = { "Ethereal Spear", "Strong Ethereal Spear", "Brutal Strike", "Whirlwind Throw", "Groundshaker", "Physical Strike" },
	fire = { "Flame Strike", "Strong Flame Strike", "Ultimate Flame Strike", "Fire Wave", "Great Fireball", "Fireball", "Firebomb", "Hells Core", "Explosion" },
	dragon = { "Great Fireball", "Hells Core", "Explosion", "Ultimate Flame Strike", "Fierce Berserk", "Annihilation" },
	water = { "Ice Strike", "Strong Ice Strike", "Ice Wave", "Strong Ice Wave", "Eternal Winter", "Icicle" },
	ice = { "Ice Strike", "Strong Ice Strike", "Ultimate Ice Strike", "Ice Wave", "Strong Ice Wave", "Eternal Winter", "Icicle", "Avalanche" },
	electric = { "Energy Strike", "Strong Energy Strike", "Ultimate Energy Strike", "Energy Beam", "Great Energy Beam", "Energy Wave", "Lightning", "Thunderstorm", "Rage of the Skies", "Energybomb" },
	grass = { "Terra Strike", "Strong Terra Strike", "Ultimate Terra Strike", "Terra Wave", "Wrath of Nature", "Wild Growth" },
	poison = { "Envenom", "Poison Bomb", "Poison Field", "Terra Wave", "Strong Terra Strike" },
	ground = { "Terra Strike", "Strong Terra Strike", "Groundshaker", "Stone Shower", "Stalagmite", "Avalanche" },
	rock = { "Stone Shower", "Stalagmite", "Terra Strike", "Strong Terra Strike", "Groundshaker", "Whirlwind Throw" },
	bug = { "Envenom", "Poison Bomb", "Terra Strike", "Wrath of Nature", "Wild Growth" },
	psychic = { "Holy Flash", "Divine Missile", "Holy Missile", "Divine Caldera", "Energy Beam", "Great Energy Beam", "Heavy Magic Missile" },
	fairy = { "Holy Flash", "Divine Missile", "Holy Missile", "Divine Caldera", "Salvation", "Divine Healing" },
	ghost = { "Death Strike", "Sudden Death", "Soulfire", "Curse", "Inflict Wound", "Annihilation" },
	dark = { "Death Strike", "Sudden Death", "Curse", "Inflict Wound", "Annihilation", "Soulfire" },
}
