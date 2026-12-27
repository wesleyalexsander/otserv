local ec = EventCallback

-- esferas cheias que vêm junto (a própria ou as de dentro de uma mochila)
local function filledBallsIn(item)
	if not Pokemon then
		return 0
	end
	local count = Pokemon.isFilledBall(item) and 1 or 0
	if item:isContainer() then
		for _, inner in ipairs(item:getItems(true)) do
			if Pokemon.isFilledBall(inner) then
				count = count + 1
			end
		end
	end
	return count
end

-- itens expostos na vitrine dos sets (tools/mapgen/vitrine.py): ninguém tira do lugar nem guarda nada na mochila exposta
local VITRINE_ACTION_ID = 47950

local function inVitrine(thing)
	return thing and thing.isItem and thing:isItem() and thing:getActionId() == VITRINE_ACTION_ID
end

ec.onMoveItem = function(self, item, count, fromPosition, toPosition, fromCylinder, toCylinder)
	if not self:getGroup():getAccess() and (inVitrine(item) or inVitrine(toCylinder)) then
		self:sendToast("Vitrine", "Os itens da vitrine são só para ver.", "warning")
		return RETURNVALUE_NOTPOSSIBLE
	end

	-- equipe de no máximo POKEMON_PC.teamMax Pokémon (lib/pokemon_pc.lua): esfera de fora (chão, depot) não entra no
	-- inventário do treinador se passar do limite; o resto fica no PC
	if POKEMON_PC and toCylinder and item:getTopParent() ~= self then
		local top
		if toCylinder.isPlayer and toCylinder:isPlayer() then
			top = toCylinder
		elseif toCylinder.getTopParent then
			top = toCylinder:getTopParent()
		end
		local moving = top == self and filledBallsIn(item) or 0
		if moving > 0 and Pokemon.teamCount(self) + moving > POKEMON_PC.teamMax then
			self:sendToast("Equipe cheia", string.format("Você só pode carregar %d Pokémon. Guarde algum no PC.",
				POKEMON_PC.teamMax), "warning")
			return RETURNVALUE_NOTPOSSIBLE
		end
	end

	if item:getAttribute("wrapid") ~= 0 then
		local tile = Tile(toPosition)
		if (fromPosition.x ~= CONTAINER_POSITION and toPosition.x ~= CONTAINER_POSITION) or tile and not tile:getHouse() then
			if tile and not tile:getHouse() then
				return RETURNVALUE_NOTPOSSIBLE
			end
		end
	end

	if toPosition.x ~= CONTAINER_POSITION then
		return RETURNVALUE_NOERROR
	end

	if item:getTopParent() == self and bit.band(toPosition.y, 0x40) == 0 then
		local itemType, moveItem = ItemType(item:getId())
		if bit.band(itemType:getSlotPosition(), SLOTP_TWO_HAND) ~= 0 and toPosition.y == CONST_SLOT_LEFT then
			moveItem = self:getSlotItem(CONST_SLOT_RIGHT)
		elseif itemType:getWeaponType() == WEAPON_SHIELD and toPosition.y == CONST_SLOT_RIGHT then
			moveItem = self:getSlotItem(CONST_SLOT_LEFT)
			if moveItem and bit.band(ItemType(moveItem:getId()):getSlotPosition(), SLOTP_TWO_HAND) == 0 then
				return RETURNVALUE_NOERROR
			end
		end

		if moveItem then
			local parent = item:getParent()
			if parent:isContainer() and parent:getSize() == parent:getCapacity() then
				return RETURNVALUE_CONTAINERNOTENOUGHROOM
			else
				return moveItem:moveTo(parent) and RETURNVALUE_NOERROR or RETURNVALUE_NOTPOSSIBLE
			end
		end
	end

	return RETURNVALUE_NOERROR
end

ec:register()
