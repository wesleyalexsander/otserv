-- FX desenhados em C++ no client (client/src/client/spellfx.cpp) para todos os golpes, no lugar dos efeitos de sprite.
-- TAMER_MOVE_FX ajusta golpes famosos à mão; o resto sai de TamerMoveFx.auto pela forma, tipo e nome do golpe.
-- kind: bolt (raio elétrico até o alvo/fim do raio), thunder (raio caindo do céu no alvo), stream (jato de partículas;
-- size 2 abre em cone), flame (chamas com fumaça e brasas), water (jato d'água com gotas e respingo; size 2 = cone),
-- beam (feixe de energia), icebeam (feixe com cristais e chão congelado), orb (esfera que voa e explode; size = raio da
-- explosão), quake (ondas e rachaduras em volta da criatura; size = raio), psychic (anéis fechando no alvo),
-- meteor (chuva de meteoros em volta do alvo; size = raio).
-- color = brilho principal, color2 = núcleo (cor escura na esfera = núcleo escuro por cima do brilho).
-- Genéricos (mudam pelo material = tipo do golpe): impact (soco/investida), slash (garra/corte), bite (mordida),
-- projectile (pedaço do material voando; size = raio do estouro), rain (chuva do material em volta do alvo; size = raio),
-- nova (explosão em volta da criatura; size = raio; água vira surf, onda em anel), gust (cone de vento/gás/folhas; size 2 = cone), aura (buff), heal.
-- Golpes com FX não soltam o shoot nem os efeitos de sprite.

local FIRE = { color = "#ff8a1e", color2 = "#fff2a0" }
local WATER = { color = "#3ca0ff", color2 = "#e0faff" }
local ELECTRIC = { color = "#ffd83a", color2 = "#ffffff" }

local function fx(kind, palette, extra)
	local entry = { kind = kind, color = palette.color, color2 = palette.color2 }
	for k, v in pairs(extra or {}) do
		entry[k] = v
	end
	return entry
end

TAMER_MOVE_FX = {
	-- elétricos
	pk_thunderbolt = fx("bolt", ELECTRIC),
	pk_thunder = fx("thunder", ELECTRIC),
	pk_zap_cannon = fx("beam", ELECTRIC),
	pk_charge_beam = fx("beam", { color = "#ffe86a", color2 = "#fffbe0" }),
	pk_electro_ball = fx("orb", { color = "#ffe04a", color2 = "#ffffff" }),

	-- jatos
	pk_flamethrower = fx("flame", FIRE),
	pk_heat_wave = fx("flame", FIRE, { size = 2 }),
	pk_water_gun = fx("water", WATER),
	pk_hydro_pump = fx("water", WATER, { size = 3 }), -- size 3: jato grosso (canhão d'água)
	pk_hydro_cannon = fx("water", WATER, { size = 3 }),

	-- feixes
	pk_hyper_beam = fx("beam", { color = "#ffb040", color2 = "#fff3c0" }),
	pk_solar_beam = fx("beam", { color = "#b8ff5a", color2 = "#fffbd0" }),
	pk_ice_beam = fx("icebeam", { color = "#7fe6ff", color2 = "#ffffff" }),
	pk_aurora_beam = fx("beam", { color = "#8affd2", color2 = "#ffd0ff" }),
	pk_psybeam = fx("beam", { color = "#ff5ad2", color2 = "#ffd0f0" }),
	pk_psyshock = fx("beam", { color = "#ff5ad2", color2 = "#ffd0f0" }),
	pk_signal_beam = fx("beam", { color = "#b0ff40", color2 = "#ffffa0" }),
	pk_flash_cannon = fx("beam", { color = "#c8d8ea", color2 = "#ffffff" }),
	pk_dragon_pulse = fx("beam", { color = "#7a5aff", color2 = "#d0c0ff" }),
	pk_dark_pulse = fx("beam", { color = "#7a2ad0", color2 = "#e0b0ff" }),

	-- esferas
	pk_shadow_ball = fx("orb", { color = "#9a4aff", color2 = "#1a0028" }),
	pk_sludge_bomb = fx("orb", { color = "#b04aff", color2 = "#2a0a30" }),
	pk_energy_ball = fx("orb", { color = "#7aff5a", color2 = "#f0ffd0" }),
	pk_aura_sphere = fx("orb", { color = "#4aa8ff", color2 = "#e0f4ff" }),
	pk_focus_blast = fx("orb", { color = "#ffb84a", color2 = "#fff0c0" }),
	pk_fire_blast = fx("orb", FIRE),

	-- meteoros: esfera sobe da criatura e caem meteoros incandescentes em volta do alvo (color = aura, color2 = núcleo)
	pk_draco_meteor = fx("meteor", { color = "#7a4aff", color2 = "#ffb040" }),
	pk_meteor_beam = fx("meteor", { color = "#ff7a2a", color2 = "#ffd27a" }),

	-- chão
	pk_earthquake = fx("quake", { color = "#b08850", color2 = "#ffffff" }),
	pk_magnitude = fx("quake", { color = "#b08850", color2 = "#ffffff" }),
	pk_bulldoze = fx("quake", { color = "#9a7a50", color2 = "#ffffff" }),

	-- golpes com FX feito só para eles (um por vez)
	pk_tackle = fx("tackle", { color = "#ffffff", color2 = "#ffffff" }),
	pk_lick = fx("lick", { color = "#735797", color2 = "#ffffff" }),
	pk_karate_chop = fx("karatechop", { color = "#c22e28", color2 = "#ffffff" }),
	pk_wing_attack = fx("wingattack", { color = "#a98ff3", color2 = "#ffffff" }),
	pk_absorb = fx("absorb", { color = "#7ac74c", color2 = "#ffffff" }),
	pk_leech_life = fx("leechlife", { color = "#a6b91a", color2 = "#ffffff" }),
	pk_mud_slap = fx("mudslap", { color = "#e2bf65", color2 = "#ffffff" }),
	pk_rock_throw = { kind = "pk_rock_throw" }, -- pedra facetada (client/src/client/fxmoves/rock.inc)
	pk_bubble = fx("bubbles", { color = "#6390f0", color2 = "#ffffff" }),
	pk_poison_sting = fx("poisonsting", { color = "#a33ea1", color2 = "#ffffff" }),
	pk_peck = fx("peck", { color = "#a98ff3", color2 = "#ffffff" }),
	pk_razor_leaf = fx("razorleaf", { color = "#7ac74c", color2 = "#ffffff" }),
	pk_bite = fx("darkbite", { color = "#705746", color2 = "#ffffff" }),
	pk_confusion = fx("confusion", { color = "#c070ff", color2 = "#f0d0ff" }),
	pk_gust = fx("gusttornado", { color = "#a98ff3", color2 = "#ffffff" }),
	pk_quick_attack = fx("quickattack", { color = "#ffffff", color2 = "#ffffff" }),
	pk_scratch = fx("scratch", { color = "#ffffff", color2 = "#ffffff" }),
	pk_thunder_shock = fx("thundershock", ELECTRIC),
	pk_vine_whip = fx("vinewhip", { color = "#7ac74c", color2 = "#ffffff" }),
	pk_ember = fx("ember", FIRE),

	-- psíquicos
	pk_psychic = fx("psychic", { color = "#ff5ad2", color2 = "#ffc0f0" }),
}

-- ---------------------------------------------------------------- FX automático
TamerMoveFx = TamerMoveFx or {}

local SLASH_WORDS = { "slash", "claw", "cut", "scissor", "blade", "scratch", "swipe", "sword", "razor", "chop", "axe",
	"guillotine", "whip", "lash", "slice", "scythe" }
local BITE_WORDS = { "bite", "fang", "crunch", "jaw", "clamp", "vise", "leech life" }
-- soco e chute são impacto mesmo com palavra de corte no nome (Axe Kick)
local STRIKE_WORDS = { "kick", "punch" }

local function hasWord(name, words)
	name = name:lower()
	for _, word in ipairs(words) do
		if name:find(word, 1, true) then
			return true
		end
	end
	return false
end

-- tipos de energia viram esfera (Shadow Ball...); os "de matéria" viram projétil do material (pedra, gelo, folha...)
local ORB_TYPES = { psychic = true, ghost = true, dark = true, fairy = true, dragon = true, electric = true,
	normal = true, fighting = true, poison = true, fire = true }
-- núcleo escuro na esfera (fumaça escura em vez de luz)
local DARK_CORE = { ghost = "#1a0028", dark = "#14080f", poison = "#2a0a30" }

-- FX de um golpe sem entrada em TAMER_MOVE_FX (nil = sem FX, ex.: clones)
function TamerMoveFx.auto(move)
	local t = move.type or "normal"
	local info = TAMER_TYPES[t] or TAMER_TYPES.normal
	local color = info.color or "#ffffff"
	local entry = { color = color, color2 = "#ffffff", material = t }
	if move.heal then
		entry.kind = "heal"
		return entry
	elseif move.buff then
		entry.kind = "aura"
		return entry
	elseif move.clones then
		return nil
	end

	local shape = move.shape or (move.area and "circle") or "single"
	local name = move.name or ""
	if shape == "single" then
		if (move.range or 1) <= 1 then
			if hasWord(name, STRIKE_WORDS) then
				entry.kind = "impact"
			elseif hasWord(name, BITE_WORDS) then
				entry.kind = "bite"
			else
				entry.kind = hasWord(name, SLASH_WORDS) and "slash" or "impact"
			end
		elseif t == "electric" then
			entry.kind = "bolt"
		elseif t == "psychic" then
			entry.kind = "psychic"
		else
			entry.kind = "projectile"
		end
	elseif shape == "beam" then
		local byType = { electric = "bolt", fire = "flame", water = "water", ice = "icebeam" }
		entry.kind = byType[t] or "beam"
	elseif shape == "wave" then
		entry.kind = (t == "fire" and "flame") or (t == "water" and "water") or "gust"
		entry.size = 2
	elseif shape == "circle" then
		entry.kind = (t == "ground" or t == "rock") and "quake" or (t == "water" and "surf" or "nova")
	elseif shape == "burst" then
		entry.kind = ORB_TYPES[t] and "orb" or "projectile"
		entry.color2 = DARK_CORE[t] or "#ffffff"
	elseif shape == "rain" then
		entry.kind = "rain"
	else
		return nil
	end
	if t == "fire" and (entry.kind == "flame" or entry.kind == "orb") then
		entry.color, entry.color2 = FIRE.color, FIRE.color2
	elseif t == "water" and entry.kind == "water" then
		entry.color, entry.color2 = WATER.color, WATER.color2
	end
	return entry
end
