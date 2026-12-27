-- Avisos no canto da tela do client (modules/game_toast), no lugar das mensagens brancas no meio da tela.
-- player:sendToast(title, text, icon, color, test)
--   icon: nome de um ícone do client (data/images/game/toast/icon_<nome>.png), ex.: "battlepass"; padrão "info"
--         genéricos: "info", "success", "warning", "error"
--   color: cor da linha no Server Log (ex.: "#f2c94c"); sem ela, usa a cor padrão do ícone (TOAST_COLORS)
--   test: aviso de teste (/toast): aparece mesmo acima do limite de avisos do jogador e não vai para o Server Log
-- Ex.: player:sendToast("Pronto!", "Sua esfera foi consertada.", "success")
-- O tempo na tela, quantos aparecem juntos e a posição o jogador escolhe nas opções do client.
TOAST_OPCODE = 220

TOAST_COLORS = {
	info = "#288cff",
	success = "#16cc68",
	warning = "#ffba00",
	error = "#ff3840",
}

local function escape(value)
	return '"' .. tostring(value):gsub('[%z\1-\31"\\]', function(c)
		return string.format("\\u%04x", c:byte())
	end) .. '"'
end

function Player.sendToast(self, title, text, icon, color, test)
	local parts = {
		'"title":' .. escape(title or ""),
		'"text":' .. escape(text or ""),
		'"icon":' .. escape(icon or "info"),
	}
	color = color or TOAST_COLORS[icon or "info"]
	if color then
		parts[#parts + 1] = '"color":' .. escape(color)
	end
	if test then
		parts[#parts + 1] = '"test":true'
	end
	self:sendExtendedOpcode(TOAST_OPCODE, "{" .. table.concat(parts, ",") .. "}")
end
