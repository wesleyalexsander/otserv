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
└── iniciar-client.bat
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
3. Compile o client (uma vez) e rode `iniciar-client.bat`.
   Escolha o servidor **OTServ Local** e entre com:

| Conta | Senha | Personagens |
|---|---|---|
| `admin` | `admin` | **Admin** (god, nível 100), **Knight Teste** (nível 8) |

O phpMyAdmin fica em http://127.0.0.1:8080.

## Compilar

| Script | O que faz |
|---|---|
| `compilar-client.bat` | Compila o OTCv8 (OpenGL) e gera `client\otclient_gl.exe`. Use `compilar-client.bat dx` para a versão DirectX. |
| `compilar-servidor.bat` | Instala as dependências do TFS no vcpkg (só demora na primeira vez), compila Release x64 e copia o `.exe` e as DLLs para `server\`. O executável oficial da release fica guardado como `theforgottenserver-x64.release.exe`. |

Os dois usam o vcpkg em `C:\vcpkg` e compilam com pouco paralelismo, para não esgotar a memória.
Se o PC tiver bastante RAM, adicione `rapido` no final (`compilar-servidor.bat rapido`, `compilar-client.bat gl rapido`).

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

## Liberar para outras pessoas

Por padrão tudo roda só em `127.0.0.1`. Para outros jogarem:

1. Em `server/config.lua`, troque `ip = "127.0.0.1"` pelo seu IP público.
2. Libere as portas **7171** e **7172** (TCP) no roteador e no firewall do Windows.
3. No `client/init.lua`, troque o IP do servidor **OTServ Local**.

O banco (3307) e o phpMyAdmin (8080) **não** devem ser expostos.
