// Copyright 2022 The Forgotten Server Authors. All rights reserved.
// Use of this source code is governed by the GPL-2.0 License that can be found in the LICENSE file.

#ifndef FS_POKEMON_H
#define FS_POKEMON_H

// Regras do Domador (Pokémon) usadas pelo motor; a lógica do sistema fica em Lua (data/scripts/lib/pokemon.lua)

class Creature;
class Monster;
struct Position;

namespace pokemon {

// summon de jogador (criatura do Domador) vai junto com ele num teleporte (/goto, /t, portal); falso: some como os outros
bool followMasterTeleport(Creature* master, Creature* summon, const Position& newPos);

// monstro selvagem não mira o jogador que tem criatura fora (a criatura do Domador vira o alvo dele)
bool wildIgnoresTrainer(const Monster& monster, const Creature& creature);

// summon parado no lugar (Stop/ordem): ataca o alvo do dono (ou o que já tinha) sem sair do lugar
void holdPositionThink(Monster& monster);

// zona de proteção: só summon de jogador (criatura do Domador) entra; monstro selvagem não
bool canEnterProtectionZone(const Monster& monster);

} // namespace pokemon

#endif
