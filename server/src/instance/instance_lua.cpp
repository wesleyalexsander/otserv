// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

// Funções Lua das instâncias; registradas em LuaScriptInterface::registerFunctions (luascript.cpp)

#include "../otpch.h"

#include "../game.h"
#include "../luascript.h"
#include "../monster.h"

extern Game g_game;

int LuaScriptInterface::luaGameCloneArea(lua_State* L)
{
	// Game.cloneArea(from, to, dest) -- copia os sqm de [from, to] para dest; devolve quantos sqm copiou
	const Position from = getPosition(L, 1);
	const Position to = getPosition(L, 2);
	const Position dest = getPosition(L, 3);
	if (from.x > to.x || from.y > to.y || from.z > to.z) {
		lua_pushnil(L);
		return 1;
	}
	lua_pushnumber(L, g_game.map.cloneArea(from, to, dest));
	return 1;
}

int LuaScriptInterface::luaGameClearArea(lua_State* L)
{
	// Game.clearArea(from, to) -- tira chão, itens e criaturas (jogadores vão para o templo)
	const Position from = getPosition(L, 1);
	const Position to = getPosition(L, 2);
	if (from.x > to.x || from.y > to.y || from.z > to.z) {
		pushBoolean(L, false);
		return 1;
	}
	g_game.map.clearArea(from, to);
	pushBoolean(L, true);
	return 1;
}

int LuaScriptInterface::luaGameIsAreaEmpty(lua_State* L)
{
	// Game.isAreaEmpty(from, to) -- nenhum sqm com chão, item ou criatura
	pushBoolean(L, g_game.map.isAreaEmpty(getPosition(L, 1), getPosition(L, 2)));
	return 1;
}

int LuaScriptInterface::luaMonsterSetPassive(lua_State* L)
{
	// monster:setPassive(passive) -- passivo não ataca, não usa golpes nem defesas (boss invulnerável na mecânica)
	Monster* monster = getUserdata<Monster>(L, 1);
	if (monster) {
		monster->setPassive(getBoolean(L, 2));
		pushBoolean(L, true);
	} else {
		lua_pushnil(L);
	}
	return 1;
}
