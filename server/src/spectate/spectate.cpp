// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

#include "../otpch.h"

#include "spectate.h"

#include "../game.h"
#include "../luascript.h"

extern Game g_game;

Spectate g_spectate;

void Spectate::unlink(uint32_t spectatorId)
{
	auto it = targets.find(spectatorId);
	if (it == targets.end()) {
		return;
	}

	auto list = spectators.find(it->second);
	if (list != spectators.end()) {
		auto& ids = list->second;
		ids.erase(std::remove(ids.begin(), ids.end(), spectatorId), ids.end());
		if (ids.empty()) {
			spectators.erase(list);
		}
	}
	targets.erase(it);
}

bool Spectate::setTarget(Player* spectator, Player* target)
{
	if (!spectator || spectator == target) {
		return false;
	}

	const bool wasSpectator = isSpectator(spectator);
	unlink(spectator->getID());
	if (!target) {
		// volta a aparecer para quem pode vê-lo agora (ex.: GM vendo o modo fantasma; o resto o setGhostMode avisa)
		if (wasSpectator) {
			showToOthers(spectator, true);
		}
		return true;
	}

	// some da tela de quem o via (GM enxerga modo fantasma); depois de ligado ninguém mais o vê
	if (!wasSpectator) {
		showToOthers(spectator, false);
	}
	targets[spectator->getID()] = target->getID();
	spectators[target->getID()].push_back(spectator->getID());
	if (Tile* tile = target->getTile()) {
		g_game.map.moveCreature(*spectator, *tile, true);
	}
	return true;
}

void Spectate::showToOthers(Player* spectator, bool visible)
{
	Tile* tile = spectator->getTile();
	if (!tile) {
		return;
	}

	const Position& pos = spectator->getPosition();
	SpectatorVec list;
	g_game.map.getSpectators(list, pos, true, true);
	for (Creature* creature : list) {
		Player* player = creature->getPlayer();
		if (player == spectator || !player->canSeeCreature(spectator)) {
			continue;
		}
		if (visible) {
			player->sendCreatureAppear(spectator, pos, false);
		} else {
			player->sendRemoveTileCreature(spectator, pos, tile->getClientIndexOfCreature(player, spectator));
		}
	}
}

uint32_t Spectate::getTarget(uint32_t spectatorId) const
{
	auto it = targets.find(spectatorId);
	return it != targets.end() ? it->second : 0;
}

bool Spectate::isSpectator(const Creature* creature) const
{
	if (targets.empty() || !creature || !creature->getPlayer()) {
		return false;
	}
	return targets.find(creature->getID()) != targets.end();
}

void Spectate::onCreatureMove(Creature* creature)
{
	if (spectators.empty() || !creature->getPlayer() || creature->isRemoved()) {
		return;
	}

	auto it = spectators.find(creature->getID());
	Tile* tile = creature->getTile();
	if (it == spectators.end() || !tile) {
		return;
	}

	// cópia: mover um espectador chama este gancho de novo
	const std::vector<uint32_t> ids = it->second;
	for (uint32_t id : ids) {
		Player* spectator = g_game.getPlayerByID(id);
		if (spectator && !spectator->isRemoved() && spectator->getTile() != tile) {
			g_game.map.moveCreature(*spectator, *tile);
		}
	}
}

void Spectate::onCreatureRemove(Creature* creature)
{
	if (!creature->getPlayer()) {
		return;
	}

	const uint32_t id = creature->getID();
	unlink(id);

	// quem assistia este jogador fica solto; o Lua devolve cada um para onde estava
	auto it = spectators.find(id);
	if (it != spectators.end()) {
		for (uint32_t spectatorId : it->second) {
			targets.erase(spectatorId);
		}
		spectators.erase(it);
	}
}

// ---------- Lua ----------

static int luaPlayerSetSpectating(lua_State* L)
{
	// player:setSpectating(target or nil) -- passa a assistir target (vai para o sqm dele) ou para de assistir
	Player* player = LuaScriptInterface::getUserdata<Player>(L, 1);
	if (!player) {
		lua_pushnil(L);
		return 1;
	}

	Player* target = lua_isuserdata(L, 2) ? LuaScriptInterface::getUserdata<Player>(L, 2) : nullptr;
	LuaScriptInterface::pushBoolean(L, g_spectate.setTarget(player, target));
	return 1;
}

static int luaPlayerGetSpectating(lua_State* L)
{
	// player:getSpectating() -- id de quem este jogador assiste (0 = ninguém)
	Player* player = LuaScriptInterface::getUserdata<Player>(L, 1);
	if (player) {
		lua_pushnumber(L, g_spectate.getTarget(player->getID()));
	} else {
		lua_pushnil(L);
	}
	return 1;
}

static int luaPlayerIsSpectating(lua_State* L)
{
	// player:isSpectating()
	Player* player = LuaScriptInterface::getUserdata<Player>(L, 1);
	LuaScriptInterface::pushBoolean(L, player && g_spectate.isSpectator(player));
	return 1;
}

void Spectate::registerLua(lua_State* L)
{
	static const luaL_Reg methods[] = {
		{"setSpectating", luaPlayerSetSpectating},
		{"getSpectating", luaPlayerGetSpectating},
		{"isSpectating", luaPlayerIsSpectating},
		{nullptr, nullptr},
	};

	lua_getglobal(L, "Player");
	for (const luaL_Reg* method = methods; method->name; ++method) {
		lua_pushcfunction(L, method->func);
		lua_setfield(L, -2, method->name);
	}
	lua_pop(L, 1);
}
