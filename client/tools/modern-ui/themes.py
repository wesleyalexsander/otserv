# Temas do gerador. "modern" escreve em data/; os outros viram pastas em layouts/<nome>/.
#
# palette: sobrescreve as cores de common.py (as que faltarem usam o valor do tema moderno).
# styles:  troca de cores nos .otui de data/styles (cor do tema moderno -> cor do tema). Só os
#          arquivos que mudarem são gravados em layouts/<nome>/styles/.
# options: grain (veios de madeira), rivets (rebites nos cantos das janelas), gloss (brilho no cabeçalho).

MODERN = {
    'palette': {},
    'styles': {},
    'options': {},
}

# Náutico/pirata: madeira escura, latão dourado e texto cor de pergaminho.
PIRATE = {
    'palette': {
        'BG_DEEP': (16, 11, 8, 255),
        'BG_BAR': (46, 31, 20, 255),
        'BG_HEAD': (62, 41, 26, 255),
        'BG_WIN': (34, 25, 18, 255),
        'BG_PANEL': (28, 21, 15, 255),
        'BG_PANEL_L': (46, 34, 24, 255),
        'BG_FIELD': (21, 15, 11, 255),
        'BG_BTN': (78, 53, 33, 255),
        'BG_BTN_H': (98, 67, 42, 255),
        'BG_BTN_P': (54, 36, 23, 255),
        'BORDER': (118, 88, 50, 255),
        'BORDER_SOFT': (72, 53, 35, 255),
        'BORDER_H': (204, 160, 74, 255),
        'ACCENT': (201, 152, 56, 255),
        'ACCENT_H': (232, 188, 92, 255),
        'ACCENT_DIM': (98, 72, 30, 255),
        'TEXT': (240, 228, 204, 255),
        'MUTED': (180, 160, 126, 255),
        'DANGER': (190, 62, 46, 255),
        'GOLD': (222, 176, 76, 255),
        'HEAD_LINE': (150, 112, 52, 255),
        'BAR_TOP': (52, 35, 22, 255),
        'BAR_TOP_LINE': (150, 112, 52, 255),
        'ON_ACCENT': (36, 23, 12, 255),
        'SLIDER': (118, 88, 50, 255),
        'SLIDER_H': (150, 112, 60, 255),
    },
    'styles': {
        '#e6e9ef': '#f0e4cc',  # texto
        '#4c7fe0': '#9a6b1f',  # seleção / hover (escuro o bastante para texto branco)
        '#2d4a82': '#6b4a1a',  # linha selecionada em tabelas
        '#6a98f0': '#e8bc5c',  # aba vertical selecionada
        '#969eae': '#b4a07e',  # texto secundário
        '#c8cdd6': '#e0d2b4',  # itens de menu
        '#5c6372': '#6e5c44',  # desabilitado
        '#191c22': '#1c140e',  # fundo de listas
        '#2a2f39': '#48352a',  # borda de listas
        '#e5534b': '#c0402e',  # vida
        '#3f78e6': '#2f7f9a',  # mana (azul-mar)
    },
    'options': {'grain': True, 'rivets': True},
}

# Aventura de treinador: cabeçalhos vermelhos vivos, acento amarelo e azul, fundo azul-noite.
TRAINER = {
    'palette': {
        'BG_DEEP': (13, 17, 29, 255),
        'BG_BAR': (24, 30, 47, 255),
        'BG_HEAD': (206, 44, 52, 255),
        'BG_WIN': (30, 37, 57, 255),
        'BG_PANEL': (24, 30, 47, 255),
        'BG_PANEL_L': (38, 47, 71, 255),
        'BG_FIELD': (17, 22, 36, 255),
        'BG_BTN': (50, 63, 97, 255),
        'BG_BTN_H': (64, 81, 124, 255),
        'BG_BTN_P': (37, 47, 74, 255),
        'BORDER': (72, 88, 130, 255),
        'BORDER_SOFT': (45, 56, 86, 255),
        'BORDER_H': (255, 203, 5, 255),
        'ACCENT': (255, 203, 5, 255),
        'ACCENT_H': (255, 222, 90, 255),
        'ACCENT_DIM': (120, 96, 12, 255),
        'TEXT': (241, 245, 252, 255),
        'MUTED': (160, 172, 202, 255),
        'DANGER': (232, 62, 62, 255),
        'GOLD': (255, 203, 5, 255),
        'HEAD_LINE': (150, 24, 32, 255),
        'BAR_TOP': (206, 44, 52, 255),
        'BAR_TOP_LINE': (150, 24, 32, 255),
        'ON_ACCENT': (30, 32, 44, 255),
        'MW_FG': (255, 226, 226, 255),
        'CLOSE_H': (24, 30, 47, 255),
        'SLIDER': (72, 88, 130, 255),
        'SLIDER_H': (98, 118, 170, 255),
    },
    'styles': {
        '#e6e9ef': '#f1f5fc',
        '#4c7fe0': '#3466d6',
        '#2d4a82': '#2c4f9e',
        '#6a98f0': '#ffcb05',
        '#969eae': '#a0acca',
        '#c8cdd6': '#d6deef',
        '#5c6372': '#56627e',
        '#191c22': '#161c2d',
        '#2a2f39': '#2e3957',
        '#e5534b': '#e83e3e',
        '#3f78e6': '#3466d6',
    },
    'options': {'gloss': True},
}

THEMES = {'modern': MODERN, 'pirate': PIRATE, 'trainer': TRAINER}
