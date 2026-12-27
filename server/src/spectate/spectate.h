// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

// Spectate: um jogador assiste outro como fantasma no sqm dele e anda junto a cada passo/teleporte.
// Módulo independente (ver README.md): o núcleo só chama os ganchos abaixo; canais, senha e protocolo ficam no Lua
// (data/scripts/spectate).

#ifndef FS_SPECTATE_H
#define FS_SPECTATE_H

#include <cstdint>
#include <unordered_map>
#include <vector>

class Creature;
class Player;
struct lua_State;

class Spectate
{
	public:
		// target nullptr = para de assistir. Assistir leva o espectador para o sqm do alvo
		bool setTarget(Player* spectator, Player* target);
		uint32_t getTarget(uint32_t spectatorId) const;

		// jogador assistindo alguém: não age no mapa, não leva dano, não dispara scripts de passo
		bool isSpectator(const Creature* creature) const;

		// ganchos do núcleo
		void onCreatureMove(Creature* creature); // fim do Map::moveCreature
		void onCreatureRemove(Creature* creature); // Game::removeCreature

		// player:setSpectating(target|nil), player:getSpectating(), player:isSpectating()
		static void registerLua(lua_State* L);

	private:
		void unlink(uint32_t spectatorId);
		void showToOthers(Player* spectator, bool visible);

		std::unordered_map<uint32_t, uint32_t> targets; // espectador -> alvo
		std::unordered_map<uint32_t, std::vector<uint32_t>> spectators; // alvo -> espectadores
};

extern Spectate g_spectate;

#endif
