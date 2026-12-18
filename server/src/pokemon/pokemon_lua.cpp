// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

// Funções Lua do Domador (Pokémon); registradas em LuaScriptInterface::registerFunctions (luascript.cpp)

#include "../otpch.h"

#include "../luascript.h"
#include "../monster.h"

int LuaScriptInterface::luaMonsterIsHoldingPosition(lua_State* L)
{
	// monster:isHoldingPosition()
	Monster* monster = getUserdata<Monster>(L, 1);
	if (monster) {
		pushBoolean(L, monster->isHoldingPosition());
	} else {
		lua_pushnil(L);
	}
	return 1;
}

int LuaScriptInterface::luaMonsterSetHoldPosition(lua_State* L)
{
	// monster:setHoldPosition(hold)
	Monster* monster = getUserdata<Monster>(L, 1);
	if (monster) {
		monster->setHoldPosition(getBoolean(L, 2));
		pushBoolean(L, true);
	} else {
		lua_pushnil(L);
	}
	return 1;
}

int LuaScriptInterface::luaMonsterWalkTo(lua_State* L)
{
	// monster:walkTo(position)
	Monster* monster = getUserdata<Monster>(L, 1);
	if (monster) {
		pushBoolean(L, monster->walkTo(getPosition(L, 2)));
	} else {
		lua_pushnil(L);
	}
	return 1;
}
