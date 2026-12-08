-- /toast <tipo>   mostra um aviso de exemplo no canto da tela (modules/game_toast) para testar o visual
--   tipos: battlepass, levelup, capture, pvp, info, success, warning, error, todos (sem tipo, mostra a lista)
-- So conta god. Usa os mesmos textos, ícones e cores dos avisos de verdade.

local EXAMPLES = {
	battlepass = { "Missão completa!", "Derrotar 50 Pokémon  ·  +100 XP", "battlepass", "#ffcb05" },
	levelup = { "Nível 25!", "Você subiu do nível 24 para o 25.", "levelup", "#4ec9a0" },
	pvp = { "PvP", "Ash matou Gary com Pikachu", "pvp", "#ff6b6b" },
	capture = { "Pokémon capturado!", "Pikachu, nível 12, com a Poké Ball.", "capture", "#ff3c48" },
	info = { "Informação", "O servidor reinicia às 06:00.", "info" },
	success = { "Pronto!", "Sua esfera foi consertada.", "success" },
	warning = { "Atenção", "Sua mochila está quase cheia.", "warning" },
	error = { "Não deu certo", "Você não tem coins suficientes.", "error" },
}
local ORDER = { "battlepass", "levelup", "capture", "pvp", "info", "success", "warning", "error" }

local talk = TalkAction("/toast")

function talk.onSay(player, words, param)
	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return true
	end
	local kind = param:lower():match("^%s*(%S*)")
	if kind == "todos" or kind == "all" then
		for _, name in ipairs(ORDER) do
			local e = EXAMPLES[name]
			player:sendToast(e[1], e[2], e[3], e[4], true)
		end
		return false
	end
	local example = EXAMPLES[kind]
	if not example then
		player:sendCancelMessage("Use /toast " .. table.concat(ORDER, ", ") .. " ou todos.")
		return false
	end
	player:sendToast(example[1], example[2], example[3], example[4], true)
	return false
end

talk:separator(" ")
talk:register()
