function Monster:onDropLoot(corpse)
	if hasEventCallback(EVENT_CALLBACK_ONDROPLOOT) then
		EventCallback(EVENT_CALLBACK_ONDROPLOOT, self, corpse)
	end
end

-- o selvagem soltou um golpe do Domador (atributo move="pk_..." do ataque no XML): FX do golpe no client
function Monster:onCastMove(target, move)
	if Tamer and Tamer.wildMoveFx then
		Tamer.wildMoveFx(self, target, move)
	end
end

function Monster:onSpawn(position, startup, artificial)
	if hasEventCallback(EVENT_CALLBACK_ONSPAWN) then
		return EventCallback(EVENT_CALLBACK_ONSPAWN, self, position, startup, artificial)
	else
		return true
	end
end
