# Gerador de temas da UI

Gera as imagens de `images/ui/`, os ícones de `images/topbuttons/`, os de `images/game/` (slots,
`combatmodes`, `battle`, `minimap`) e os estilos recoloridos a partir
de uma paleta. As imagens mantêm o tamanho e a grade de recortes (`image-clip`) das originais, então os
`.otui` dos módulos continuam funcionando.

Requer Python 3 com Pillow (`pip install pillow`). Rode na raiz do projeto:

```sh
python tools/modern-ui/generate_ui.py              # tema moderno em data/images/ui
python tools/modern-ui/generate_icons.py           # ícones em data/images/topbuttons
python tools/modern-ui/generate_game.py            # slots, combate, batalha e minimapa em data/images/game
python tools/modern-ui/generate_layout.py pirate   # layout completo em layouts/pirate
python tools/modern-ui/generate_layout.py trainer  # layout completo em layouts/trainer
```

| Tema | Onde fica | Visual |
| --- | --- | --- |
| `modern` | `data/` | escuro neutro, acento azul |
| `pirate` | `layouts/pirate/` | madeira escura com veios, latão dourado, rebites, fundo de mar à noite |
| `trainer` | `layouts/trainer/` | cabeçalhos vermelhos com brilho, acento amarelo, fundo de campo ensolarado |

Os layouts aparecem em Opções → Interface → Layout (é preciso reiniciar o cliente) e no seletor do preview.

## Criar outro tema

1. Adicione um dicionário em `themes.py` com:
   - `palette`: as cores que mudam (as que faltarem usam as do tema moderno);
   - `styles`: a troca das cores do tema moderno nos `.otui` de `data/styles`;
   - `options`: `grain`, `rivets` e `gloss`.
2. Registre o tema em `THEMES`.
3. Rode `generate_layout.py <nome>`. Para ter um fundo de login próprio, adicione uma função em
   `BACKGROUNDS` no `generate_layout.py`.

Os ícones de `data/images/topbuttons` são brancos e servem para todos os temas, porque a cor vem do
`icon-color` dos estilos.
