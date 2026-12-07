-- Boneco de Treino devolve um pouco do dano para quem bate nele: o dano sai do boneco como atacante e passa pelo
-- combate normal, então a criatura que bateu "recebe dano" e dispara o que vale ao receber dano (passivas das peças de
-- set, habilidades de contato). Ligado no boneco_de_treino.xml (<event name="DummyReflect" />).

local MIN_DAMAGE, MAX_DAMAGE = 1, 1 -- só para a criatura "receber dano" e disparar as passivas
local INTERVAL = 500 -- ms: no máximo um retorno por atacante nesse tempo
local lastReturn = {}

local event = CreatureEvent("DummyReflect")

function event.onHealthChange(creature, attacker, primaryDamage, primaryType, secondaryDamage, secondaryType, origin)
	if attacker and attacker ~= creature and primaryType ~= COMBAT_HEALING and primaryDamage > 0 then
		local now = os.mtime()
		local attackerId = attacker:getId()
		if not lastReturn[attackerId] or now - lastReturn[attackerId] >= INTERVAL then
			lastReturn[attackerId] = now
			local dummyId = creature:getId()
			-- fora do evento: dano dentro do onHealthChange de outro dano dá recursão
			addEvent(function()
				local dummy, target = Creature(dummyId), Creature(attackerId)
				if dummy and target and target:getHealth() > 0 then
					doTargetCombat(dummy, target, COMBAT_PHYSICALDAMAGE, -MIN_DAMAGE, -MAX_DAMAGE, CONST_ME_BLOCKHIT)
				end
			end, 50)
		end
	end
	return primaryDamage, primaryType, secondaryDamage, secondaryType
end

event:register()
