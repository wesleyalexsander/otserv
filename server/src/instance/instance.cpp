// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

// Instâncias: cópia de uma área modelo do mapa para uma região livre, uma por grupo, e a limpeza dela quando a
// instância fecha. A lógica (vagas, party, tempo, monstros) fica em Lua (data/scripts/lib/instances.lua).

#include "../otpch.h"

#include "../game.h"
#include "../map.h"
#include "../teleport.h"

extern Game g_game;

namespace {

// zonas marcadas no mapa (o resto das flags do sqm vem dos itens e é refeito ao adicionar cada um)
constexpr uint32_t ZONE_FLAGS = TILESTATE_PROTECTIONZONE | TILESTATE_NOPVPZONE | TILESTATE_PVPZONE | TILESTATE_NOLOGOUT;

bool inArea(const Position& pos, const Position& from, const Position& to)
{
	return pos.x >= from.x && pos.x <= to.x && pos.y >= from.y && pos.y <= to.y && pos.z >= from.z && pos.z <= to.z;
}

Item* cloneItem(const Item* item, const Position& from, const Position& to, const Position& dest)
{
	Item* copy = item->clone();
	// o unique id é do original: na cópia ele tiraria o registro do original ao ser removido (Item::onRemoved)
	copy->removeAttribute(ITEM_ATTRIBUTE_UNIQUEID);

	// o destino do teleporte não é atributo (Item::clone não copia); se aponta para dentro do modelo, vai junto
	const Teleport* teleport = item->getTeleport();
	Teleport* teleportCopy = copy->getTeleport();
	if (teleport && teleportCopy) {
		Position destPos = teleport->getDestPos();
		if (inArea(destPos, from, to)) {
			destPos = Position(dest.x + (destPos.x - from.x), dest.y + (destPos.y - from.y), dest.z + (destPos.z - from.z));
		}
		teleportCopy->setDestPos(destPos);
	}
	return copy;
}

void addClonedItem(Tile* tile, Item* item)
{
	tile->internalAddThing(item);
	item->setLoadedFromMap(true);
	item->startDecaying();
}

// tira tudo do sqm: jogadores vão para o templo (a Lua já tira antes; isto é só a garantia), o resto some
void clearTile(Tile* tile)
{
	if (const CreatureVector* creatures = tile->getCreatures()) {
		const CreatureVector list = *creatures;
		for (Creature* creature : list) {
			if (Player* player = creature->getPlayer()) {
				g_game.internalTeleport(player, player->getTown()->getTemplePosition(), false, FLAG_NOLIMIT);
			}
		}
	}

	if (const CreatureVector* creatures = tile->getCreatures()) {
		const CreatureVector list = *creatures;
		for (Creature* creature : list) {
			if (!creature->getPlayer()) {
				g_game.removeCreature(creature, false);
			}
		}
	}

	if (const TileItemVector* items = tile->getItemList()) {
		const std::vector<Item*> list(items->begin(), items->end());
		for (Item* item : list) {
			g_game.internalRemoveItem(item, -1, false, FLAG_NOLIMIT);
		}
	}

	if (Item* ground = tile->getGround()) {
		g_game.internalRemoveItem(ground, -1, false, FLAG_NOLIMIT);
		tile->setGround(nullptr);
	}

	tile->resetFlag(std::numeric_limits<uint32_t>::max());
}

} // namespace

uint32_t Map::cloneArea(const Position& from, const Position& to, const Position& dest)
{
	uint32_t count = 0;
	for (int32_t z = from.z; z <= to.z; ++z) {
		for (int32_t y = from.y; y <= to.y; ++y) {
			for (int32_t x = from.x; x <= to.x; ++x) {
				const Tile* src = getTile(x, y, z);
				if (!src) {
					continue;
				}

				const Position pos(dest.x + (x - from.x), dest.y + (y - from.y), dest.z + (z - from.z));
				if (pos.z >= MAP_MAX_LAYERS) {
					continue;
				}

				Tile* tile = getTile(pos);
				if (tile) {
					clearTile(tile);
				} else {
					bool blocking = !src->getGround() || src->getGround()->isBlocking();
					if (const TileItemVector* items = src->getItemList()) {
						for (const Item* item : *items) {
							blocking = blocking || item->isBlocking();
						}
					}
					if (blocking) {
						tile = new StaticTile(pos.x, pos.y, pos.z);
					} else {
						tile = new DynamicTile(pos.x, pos.y, pos.z);
					}
					setTile(pos, tile);
				}

				if (const Item* ground = src->getGround()) {
					addClonedItem(tile, cloneItem(ground, from, to, dest));
				}

				// mesma ordem da pilha do modelo: Tile::internalAddThing põe cada item de baixo no topo deles (então
				// vão do último para o primeiro) e os do topo pela ordem de topo
				if (const TileItemVector* items = src->getItemList()) {
					for (auto it = items->getEndDownItem(); it != items->getBeginDownItem();) {
						--it;
						addClonedItem(tile, cloneItem(*it, from, to, dest));
					}
					for (auto it = items->getBeginTopItem(), end = items->getEndTopItem(); it != end; ++it) {
						addClonedItem(tile, cloneItem(*it, from, to, dest));
					}
				}

				tile->setFlag(src->getFlags() & ZONE_FLAGS);
				++count;
			}
		}
	}

	clearSpectatorCache();
	clearPlayersSpectatorCache();
	return count;
}

void Map::clearArea(const Position& from, const Position& to)
{
	for (int32_t z = from.z; z <= to.z; ++z) {
		for (int32_t y = from.y; y <= to.y; ++y) {
			for (int32_t x = from.x; x <= to.x; ++x) {
				if (Tile* tile = getTile(x, y, z)) {
					clearTile(tile);
				}
			}
		}
	}

	clearSpectatorCache();
	clearPlayersSpectatorCache();
}

bool Map::isAreaEmpty(const Position& from, const Position& to) const
{
	for (int32_t z = from.z; z <= to.z; ++z) {
		for (int32_t y = from.y; y <= to.y; ++y) {
			for (int32_t x = from.x; x <= to.x; ++x) {
				const Tile* tile = getTile(x, y, z);
				if (tile && (tile->getGround() || tile->getThingCount() > 0)) {
					return false;
				}
			}
		}
	}
	return true;
}
