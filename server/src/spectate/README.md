# Spectate

Transmissões ao vivo entre jogadores no TFS 1.4: quem assiste vira um fantasma no sqm de quem transmite e anda junto
com ele a cada passo/teleporte. Canais com título e senha opcional.

## Arquivos do módulo

| Onde | O quê |
| --- | --- |
| `src/spectate/spectate.h`, `spectate.cpp` | vínculo espectador → alvo, acompanhamento e as funções Lua |
| `data/scripts/spectate/spectate.lua` | canais, senha, entrar/sair, protocolo (extended opcode), eventos |
| `data/scripts/lib/spectate_config.lua` | opcional: config e ganchos do projeto (`SPECTATE_CONFIG`, `SPECTATE_HOOKS`) |
| client `modules/game_tv` | front-end (lista de canais, transmitir, painel em cima do mapa, câmera seguindo) |

## Ganchos no núcleo do TFS

Inclua `#include "spectate/spectate.h"` em cada arquivo abaixo e coloque `spectate.cpp` no CMakeLists/vcxproj.

- `map.cpp`, no fim de `Map::moveCreature`: `g_spectate.onCreatureMove(&creature);`
- `game.cpp`, no começo de `Game::removeCreature` (depois do `isRemoved`): `g_spectate.onCreatureRemove(creature);`
- `luascript.cpp`, no fim de `LuaScriptInterface::registerFunctions`: `Spectate::registerLua(luaState);`
- `tile.cpp`:
  - `postAddNotification`: `if (link == LINK_OWNER && !g_spectate.isSpectator(creature))` (sem teleporte, mailbox, lixeira nem scripts de passo)
  - `postRemoveNotification`: `if (creature && !g_spectate.isSpectator(creature))` antes do `MOVE_EVENT_STEP_OUT`
- `player.cpp`, em `Player::canSeeCreature` logo depois do `creature == this`: `if (g_spectate.isSpectator(creature)) return false;`
  (ninguém vê o espectador, nem GM)
- `combat.cpp`, começo de `Combat::canDoCombat`: `if (g_spectate.isSpectator(target)) return RETURNVALUE_NOTPOSSIBLE;`
- `game.cpp`, começo de `Game::combatChangeHealth`: `if (damage.primary.value < 0 && g_spectate.isSpectator(target)) return false;`
- `game.cpp`, ações bloqueadas para o espectador (depois do `if (!player) return;` de cada uma):
  - `playerMoveThing` (só quando `fromPos` ou `toPos` é do mapa), `playerUseItemEx`, `playerUseItem`,
    `playerUseWithCreature`, `playerRotateItem`, `playerRequestTrade`: `sendCancelMessage(RETURNVALUE_NOTPOSSIBLE)` e sai
  - `playerSetAttackedCreature`, `playerFollowCreature`: `sendCancelTarget()` e sai
  - `playerSaySpell`, antes das magias: devolve `true` para `TALKTYPE_SAY`, `WHISPER`, `YELL` e `PRIVATE_PN`
    (talkactions continuam funcionando)

## Lua

- `player:setSpectating(target)` passa a assistir (leva o jogador para o sqm do alvo); `player:setSpectating(nil)` para
- `player:getSpectating()` devolve o id do alvo (0 = ninguém); `player:isSpectating()`
- `Spectate.isWatching(player)`, `Spectate.isLive(player)`, `Spectate.openList(player, true)`,
  `Spectate.openSetup(player)`, `Spectate.leave(player, motivo)`, `Spectate.stopBroadcast(player, motivo)`

Comandos de GM (nomes na config): `/spec nome` assiste qualquer jogador sem câmera nem canal (quem é assistido não
fica sabendo e não entra na contagem; o client mostra o painel "SPEC"), `/spec` sozinho para de assistir;
`/spectate` lista os canais e `/spectate fechar, nome` encerra um canal (neste projeto o `/spectate` virou `/tv`).

A config padrão e os ganchos (`notify`, `canBroadcast`, `canWatch`, `beforeWatch`, `afterLeave`) estão descritos no topo
de `data/scripts/spectate/spectate.lua`.
