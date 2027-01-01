# OTServ Local

Client (OTCv8), servidor (TFS 1.4.2, protocolo 10.98) e banco de dados juntos numa pasta.

```
otserv/
├── client/               OTCv8 (repositório git, com as fontes TTF e as sombras)
├── server/               The Forgotten Server 1.4.2 (código-fonte + executável Windows)
│   ├── config.lua        configuração do servidor (já aponta para o banco do Docker)
│   ├── data/             scripts, monstros, NPCs, itens, mapa (data/world/forgotten.otbm)
│   └── schema.sql        estrutura do banco
├── database/
│   └── 02-seed.sql       conta e personagens de teste
├── docker-compose.yml    MariaDB + phpMyAdmin
├── iniciar-banco.bat
├── iniciar-servidor.bat
├── iniciar-client-32.bat
└── iniciar-client-64.bat
```

## Requisitos

- **Docker Desktop**: para o banco de dados.
- **Visual Studio 2019/2022 + vcpkg**: para compilar o client (`client/vc16/otclient.sln`).
- **Arquivos do Tibia 10.98**: `Tibia.dat` e `Tibia.spr`. Eles não vêm junto (são da CipSoft). Coloque em
  `client/data/things/1098/`.

## Como rodar

1. Abra o Docker Desktop e rode `iniciar-banco.bat`.
   Na primeira vez, o banco é criado com o `schema.sql` e o `02-seed.sql`.
2. Rode `iniciar-servidor.bat` e espere aparecer `Forgotten Server Online!`.
3. Compile o client (uma vez) e rode `iniciar-client-64.bat` (ou `iniciar-client-32.bat` para o de 32 bits).
   Escolha o servidor **OTServ Local** e entre com:

| Conta | Senha | Personagens |
|---|---|---|
| `admin` | `admin` | **Admin** (god, nível 100), **Knight Teste** (nível 8) |

O phpMyAdmin fica em http://127.0.0.1:8080.

## Compilar

| Script | O que faz |
|---|---|
| `compilar-client.bat` | Compila o OTCv8 (OpenGL) em 32 e 64 bits: `client\otclient_gl.exe` e `client\otclient_gl64.exe`. Use `compilar-client.bat 32` ou `64` para só um deles e `compilar-client.bat dx` para a versão DirectX (32 bits). O 64 bits usa as dependências `x64-windows-static` do vcpkg. |
| `compilar-servidor.bat` | Instala as dependências do TFS no vcpkg (só demora na primeira vez), compila Release x64 e copia o `.exe` e as DLLs para `server\`. O executável oficial da release fica guardado como `theforgottenserver-x64.release.exe`. |

Os dois usam o vcpkg em `C:\vcpkg` e compilam com pouco paralelismo, para não esgotar a memória.
Se o PC tiver bastante RAM, adicione `rapido` no final (`compilar-servidor.bat rapido`, `compilar-client.bat rapido`).

## Dados de acesso do banco

| | |
|---|---|
| Host | `127.0.0.1:3307` (só acessível deste computador; a 3306 já é do MySQL instalado no Windows) |
| Banco | `forgottenserver` |
| Usuário / senha | `forgottenserver` / `otserv123` |
| Root | `root` / `otserv123` |

Se trocar a senha, mude em `docker-compose.yml` e `server/config.lua`. A troca só vale para um banco novo
(`docker compose down -v` apaga tudo e recria).

## Onde mexer

| O que | Onde |
|---|---|
| IP, portas, nome do servidor, rates (exp, skill, loot) | `server/config.lua` |
| Mapa | `server/data/world/` (edite com o Remere's Map Editor 10.98) |
| Monstros / NPCs / spells | `server/data/monster`, `server/data/npc`, `server/data/spells` |
| Itens | `server/data/items/items.xml` |
| Lista de servidores do client | `client/init.lua` (`Servers`) |
| Interface do client | `client/modules/`, `client/data/` |
| Domador (criaturas, golpes, esferas, itens) | `server/data/scripts/lib/pokemon_data.lua` |
| Login Diário, Donate Goal, Sorteio, Battle Pass (valores e recompensas) | config no topo de cada script em `server/data/scripts/creaturescripts/` |
| Imagens das janelas novas | geradores em `client/tools/modern-ui/generate_*.py` (rodar na pasta `client`) |

## Domador (criaturas capturáveis)

Monstros do jogo podem ser capturados, treinados e evoluídos. Cada criatura tem nível e experiência,
IV (0–31) e EV (até 252 por atributo, 510 no total), natureza (+10% / −10%), uma habilidade passiva,
até 4 golpes aprendidos por nível e evoluções por nível ou por pedra. A força vem do próprio monstro:
no nível 50, com IV médio e sem EV, a criatura domada tem a força do monstro selvagem.

- **Capturar**: derrote a criatura e use uma esfera vazia no corpo dela (até 2 minutos depois; o corpo
  conta como vida mínima). Também dá para usar na criatura viva e enfraquecida. Olhar o monstro ou o
  corpo mostra a chance.
- **Soltar / recolher**: use a esfera cheia.
- **Golpes**: `!m1` … `!m4` (dá para pôr em hotkey). Golpe vai no alvo atual.
- **Comandos**: `!voltar`, `!apelido <nome>`, `!criaturas`.
- **Curandeira Lia**: cura todas as criaturas e vende esferas. Coloque com `/s Curandeira Lia` ou pelo
  editor de mapa.

| Item | ID | Efeito |
|---|---|---|
| Poké Ball / Great Ball / Ultra Ball / Master Ball | 2143 / 2144 / 5022 / 12410 | captura (×1 / ×1,5 / ×2 / garantida) |
| Potion / Revive | 4839 / 5885 | cura 50% / reanima desmaiada |
| Rare Candy | 7281 | +1 nível |
| HP Up / Protein / Iron / Calcium / Zinc / Carbos | 6550 / 6547 / 6551 / 6548 / 6549 / 4849 | +10 EV em PV, Atq, Def, AtE, DfE, Vel |
| Fire / Thunder / Water / Leaf / Moon Stone | 9980 / 9941 / 9942 / 2155 / 2150 | evolução por pedra |
| Sun / Shiny / Dusk / Dawn / Ice Stone | 9970 / 2145 / 2153 / 2158 / 2146 | evolução por pedra |

Os itens usam sprites do Tibia, com os nomes oficiais no `items.xml`; trocar IDs e preços é só no
`pokemon_data.lua`. A lógica fica em `server/data/scripts/lib/pokemon.lua`.

## Coins, eventos e recompensas

As coins ficam na account storage 1 (a mesma em todos os sistemas). R$ 1 = 1 coin. Cada sistema tem um botão no
menu do topo do client e responde por um opcode estendido próprio. Os avisos aparecem no canto da tela (toast).

| Sistema | Script do servidor | Módulo do client | Comandos de GM |
|---|---|---|---|
| Coins | `talkactions/coins.lua` | — | `/coins <qtd>[, personagem]` |
| Battle Pass | `creaturescripts/battlepass.lua` | `game_battlepass` | `/bp xp <n> [nome]`, `/bp premium [tipo] [nome]`, `/bp reset [nome]` |
| Login Diário | `creaturescripts/dailylogin.lua` | `game_dailylogin` | `/daily reset [nome]`, `/daily day <n> [nome]` |
| Donate Goal | `creaturescripts/donategoal.lua` | `game_donategoal` | `/goal start`, `/goal desc`, `/goal end`, `/goal add`, `/donate` |
| Sorteio | `creaturescripts/raffle.lua` | `game_raffle` | — |
| Pokémon Wheel | `creaturescripts/pokewheel.lua` | `game_pokewheel` | `/wheel tickets <n> [nome]` |

### Login Diário

Calendário do mês com as recompensas de cada dia (de 1 a 3 itens ou coins por dia). No dia 11 o jogador resgata
o dia 11; os dias que passaram sem resgate podem ser recuperados com coins (`recoverPrice` por dia). Mês com
menos de 31 dias usa as primeiras recompensas e a última da lista fica sempre no último dia. Os dias ficam em
`DAILY_LOGIN.rewards` (`highlight = true` deixa o dia dourado).

### Donate Goal

Meta de doação da comunidade, aberta por `duration` (2 dias). Conta só dinheiro doado ao servidor, nunca as coins
que o jogador já tem. Tem duas metas:

- **Global**: a soma das doações de todos (ex.: R$ 1.000).
- **Pessoal**: quanto cada personagem precisa doar (ex.: R$ 10).

Batida a global, todo personagem que bateu a pessoal resgata as recompensas (de 1 a 3) uma vez. As doações contam
até o fim do prazo, então dá para bater a pessoal depois da global.

| Comando | O que faz |
|---|---|
| `/goal start` | Abre a meta pela config (`DONATE_GOAL.default`): mudar a config e reiniciar o servidor muda a meta aberta e os textos. |
| `/goal start <global> <pessoal> <id:qtd> [id:qtd] [id:qtd]` | Abre a meta com esses valores (`coins:qtd` dá coins). |
| `/goal desc <texto>` | Descrição da meta mostrada na janela. Sem texto, volta para a automática. |
| `/donate <qtd>, <personagem>` | Registra uma doação: credita as coins e soma nas duas metas. |
| `/goal end` / `/goal add <n>` | Encerra a meta / soma na global (teste). |

Um sistema de pagamento pode registrar doações chamando `DonateGoal.registerDonation(playerId, accountId, nome, qtd)`
(as coins são creditadas por quem chama).

### Pokémon Wheel

Roletas de 8 prêmios (itens, coins ou criaturas). O jogador escolhe a roleta no seletor da janela e cada giro gasta
1 ticket; os tickets valem para todas e são comprados só com kks da mochila (`ticketKk`, 15kk). O prêmio sai pelo
peso de cada um e é entregue quando a roleta para (deslogou no meio: recebe no próximo login). `tier = "hard"` e
`"mythic"` pintam a fatia de dourado e roxo e avisam o servidor todo. As roletas ficam em `POKE_WHEEL.wheels`: para
criar outra, basta um bloco novo com `id`, `name` e 8 prêmios somando 100%.

## Liberar para outras pessoas

Por padrão tudo roda só em `127.0.0.1`. Para outros jogarem:

1. Em `server/config.lua`, troque `ip = "127.0.0.1"` pelo seu IP público.
2. Libere as portas **7171** e **7172** (TCP) no roteador e no firewall do Windows.
3. No `client/init.lua`, troque o IP do servidor **OTServ Local**.

O banco (3307) e o phpMyAdmin (8080) **não** devem ser expostos.
