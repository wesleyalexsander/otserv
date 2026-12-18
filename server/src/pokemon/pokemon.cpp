// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

// Regras do Domador (Pokémon) no motor. O motor chama daqui em poucos pontos (monster.cpp, creature.cpp, tile.cpp) e o
// resto do sistema fica em Lua (data/scripts/lib/pokemon.lua).

#include "../otpch.h"

#include "pokemon.h"

#include "../game.h"
#include "../monster.h"
#include "../player.h"

extern Game g_game;

namespace pokemon {

bool followMasterTeleport(Creature* master, Creature* summon, const Position& newPos)
{
	if (!master->getPlayer() || g_game.internalTeleport(summon, newPos, true, FLAG_NOLIMIT) != RETURNVALUE_NOERROR) {
		return false;
	}
	g_game.addMagicEffect(summon->getPosition(), CONST_ME_TELEPORT);
	return true;
}

bool wildIgnoresTrainer(const Monster& monster, const Creature& creature)
{
	const Player* player = creature.getPlayer();
	return !monster.isSummon() && player && player->getSummonCount() > 0;
}

void holdPositionThink(Monster& monster)
{
	if (monster.getFollowCreature()) {
		monster.setFollowCreature(nullptr);
	}
	Creature* master = monster.getMaster();
	if (!monster.getAttackedCreature() && master && master->getAttackedCreature()) {
		Creature* target = master->getAttackedCreature();
		if (monster.isTarget(target)) {
			monster.setAttackedCreature(target);
		}
	}
}

bool canEnterProtectionZone(const Monster& monster)
{
	const Creature* master = monster.getMaster();
	return master && master->getPlayer();
}

} // namespace pokemon

// ---------------------------------------------------------------- Stop/ordem (Monster, declarado em monster.h)

void Monster::setHoldPosition(bool hold)
{
	holdPosition = hold;
	if (hold) {
		setFollowCreature(nullptr);
	} else {
		listWalkDir.clear();
	}
}

bool Monster::walkTo(const Position& pos)
{
	listWalkDir.clear();
	if (pos == position) {
		return true;
	}
	if (!getPathTo(pos, listWalkDir, 0, 0, true, false, 15)) {
		return false;
	}
	startAutoWalk();
	return true;
}
