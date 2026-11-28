# Gera as imagens de images/ui/ de um tema (ver themes.py).
# Cada imagem mantém exatamente o tamanho e a grade de recortes (image-clip) da original,
# então os .otui dos módulos continuam funcionando sem alterações.
#
# Uso (na raiz do projeto):
#   python tools/modern-ui/generate_ui.py            -> tema moderno em data/
#   python tools/modern-ui/generate_ui.py pirate     -> layouts/pirate/
import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import *  # noqa: E402,F403
from themes import THEMES  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
THEME_NAME = sys.argv[1] if len(sys.argv) > 1 else 'modern'
THEME = THEMES[THEME_NAME]
BASE = os.path.join(ROOT, 'data') if THEME_NAME == 'modern' else os.path.join(ROOT, 'layouts', THEME_NAME)
OUT = os.path.join(BASE, 'images', 'ui')
OPT = THEME['options']

# primeiro a paleta do tema; depois as cores extras que ele não definiu, derivadas dela
globals().update(THEME['palette'])
for _k, _v in {
    'HEAD_LINE': BORDER_SOFT, 'BAR_TOP': BG_BAR, 'BAR_TOP_LINE': BORDER_SOFT, 'ON_ACCENT': WHITE,
    'MW_FG': MUTED, 'CLOSE_H': DANGER, 'SLIDER': BORDER_H, 'SLIDER_H': (98, 110, 134, 255),
}.items():
    globals().setdefault(_k, THEME['palette'].get(_k, _v))

# imagens que recebem veios de madeira quando o tema pede (grain)
GRAIN = {'window', 'window_headless', 'miniwindow', 'minipanel', 'panel_top', 'panel_side', 'panel_bottom',
         'panel_bottom2', 'button', 'button_rounded', 'button_square', 'button_popupmenu', 'button_top',
         'button_topgame', 'tabbutton_rounded', 'dark_background', 'actionbar_background'}


def grain(img, seed):
    """Veios horizontais: cada linha clareia/escurece um pouco (aguenta o esticamento do 9-slice)."""
    rnd = random.Random(seed)
    px = img.load()
    w, h = img.size
    base = 0.0
    for y in range(h):
        base = base * 0.55 + rnd.uniform(-0.09, 0.09)
        k = 1 + base + (rnd.uniform(0.05, 0.1) if rnd.random() < 0.12 else 0)
        for x in range(w):
            p = px[x, y]
            if len(p) == 4 and p[3] == 0:
                continue
            px[x, y] = tuple(max(0, min(255, round(v * k))) for v in p[:3]) + tuple(p[3:])
    return img


def save(img, name):
    os.makedirs(OUT, exist_ok=True)
    if OPT.get('grain') and name in GRAIN:
        img = grain(img, name)
    img.save(os.path.join(OUT, name + '.png'))
    print('ui/' + name + '.png', img.size)


# ---------------------------------------------------------------- botões
def button_states():
    # fill, border, highlight
    return [
        (BG_BTN, BORDER, (255, 255, 255, 18)),
        (BG_BTN_H, BORDER_H, (255, 255, 255, 24)),
        (BG_BTN_P, ACCENT, None),
    ]


def button_tile(w, h, r, fill, border, hi):
    c = Canvas(w, h)
    c.frame(0, 0, w, h, r, fill, border)
    if hi:
        c.rect(r, 1, w - r, 2, hi)
    return c.result()


def button_sheet(name, w=22, h=23, r=3, states=None):
    states = states or button_states()
    img = sheet(w, h * len(states))
    for i, (fill, border, hi) in enumerate(states):
        paste(img, button_tile(w, h, r, fill, border, hi), 0, i * h)
    save(img, name)


def buttons():
    button_sheet('button')
    button_sheet('button_rounded', r=3)
    button_sheet('button_square', r=1)
    button_sheet('button_popupmenu', r=1)
    # abas: normal, hover, selecionada (ON)
    tab_states = [
        (BG_BTN, BORDER, (255, 255, 255, 14)),
        (BG_BTN_H, BORDER_H, (255, 255, 255, 20)),
        (ACCENT_DIM, ACCENT, (255, 255, 255, 30)),
    ]
    button_sheet('tabbutton_rounded', states=tab_states)

    # abas quadradas (image-border-bottom: 0): sem borda embaixo, cantos de cima arredondados
    w, h = 20, 21
    img = sheet(w, h * 3)
    for i, (fill, border, accent) in enumerate([
        (BG_PANEL, BORDER_SOFT, None),
        (BG_BTN, BORDER, None),
        (BG_WIN, BORDER, ACCENT),
    ]):
        c = Canvas(w, h)
        c.rrect(0, 0, w, h + 4, 3, border)
        c.rrect(1, 1, w - 1, h + 4, 2, fill)
        if accent:
            c.rrect(1, 1, w - 1, 3, 1, accent)
        paste(img, c.result(), 0, i * h)
    save(img, 'tabbutton_square')

    # botões da barra superior (26x26): normal, hover, pressionado
    def top_sheet(name, states):
        img = sheet(78, 26)
        for i, (fill, border) in enumerate(states):
            c = Canvas(26, 26)
            if border is not None:
                c.frame(0, 0, 26, 26, 4, fill, border)
            else:
                c.rrect(0, 0, 26, 26, 4, fill)
            paste(img, c.result(), i * 26, 0)
        save(img, name)

    top_sheet('button_top', [(BG_BTN, BORDER_SOFT), (BG_BTN_H, BORDER_H), (BG_BTN_P, ACCENT)])
    top_sheet('button_topgame', [(BG_BTN, BORDER_SOFT), (BG_BTN_H, BORDER_H), (BG_BTN_P, ACCENT)])
    top_sheet('button_top_blink', [(ACCENT_DIM, ACCENT), (ACCENT, ACCENT_H), (ACCENT_DIM, ACCENT_H)])


# ---------------------------------------------------------------- checkbox / radio
def checkboxes():
    # 4 estados de 15x15: desmarcado, desmarcado+hover, marcado, marcado+hover
    img = sheet(15, 60)
    for i, (checked, hover) in enumerate([(0, 0), (0, 1), (1, 0), (1, 1)]):
        c = Canvas(15, 15)
        if checked:
            c.rrect(0, 0, 15, 15, 3, ACCENT_H if hover else ACCENT)
            c.line([(3.8, 7.8), (6.3, 10.2), (11.2, 4.8)], 1.7, ON_ACCENT)
        else:
            c.frame(0, 0, 15, 15, 3, BG_FIELD, BORDER_H if hover else BORDER)
        paste(img, c.result(), 0, i * 15)
    save(img, 'checkbox')

    img = sheet(15, 60)
    for i, (checked, hover) in enumerate([(0, 0), (0, 1), (1, 0), (1, 1)]):
        c = Canvas(15, 15)
        if checked:
            c.circle(7.5, 7.5, 7.5, fill=ACCENT_H if hover else ACCENT)
            c.circle(7.5, 7.5, 2.8, fill=ON_ACCENT)
        else:
            c.circle(7.5, 7.5, 7.5, fill=BORDER_H if hover else BORDER)
            c.circle(7.5, 7.5, 6.5, fill=BG_FIELD)
        paste(img, c.result(), 0, i * 15)
    save(img, 'checkbox_round')

    # caixas de cor (tingidas via image-color): normal e selecionada
    img = sheet(32, 16)
    c = Canvas(16, 16)
    c.frame(0, 0, 16, 16, 3, WHITE, (0, 0, 0, 140))
    paste(img, c.result(), 0, 0)
    c = Canvas(16, 16)
    c.rrect(0, 0, 16, 16, 3, WHITE)
    c.rrect(2, 2, 14, 14, 2, (0, 0, 0, 200))
    c.rrect(3, 3, 13, 13, 1, WHITE)
    paste(img, c.result(), 16, 0)
    save(img, 'colorbox')


# ---------------------------------------------------------------- combobox
def comboboxes():
    for name, r in [('combobox', 3), ('combobox_rounded', 3), ('combobox_square', 1)]:
        img = sheet(91, 92)
        for i, (fill, border, arrow) in enumerate([
            (BG_FIELD, BORDER, MUTED),
            (BG_FIELD, BORDER_H, TEXT),
            (BG_FIELD, ACCENT, TEXT),
        ]):
            c = Canvas(91, 23)
            c.frame(0, 0, 91, 23, r, fill, border)
            c.rect(72, 5, 73, 18, BORDER_SOFT)
            chevron(c, 81.5, 11.5, 7, 'up' if i == 2 else 'down', 1.5, arrow)
            paste(img, c.result(), 0, i * 23)
        # fundo do popup
        c = Canvas(91, 23)
        c.frame(0, 0, 91, 23, r, BG_WIN, BORDER)
        paste(img, c.result(), 0, 69)
        save(img, name)


# ---------------------------------------------------------------- scrollbar
def scrollbars():
    img = sheet(52, 78)
    glyphs = ['up', 'down', None, 'left', 'right']
    for col, (bg, fg) in enumerate([
        (CLEAR, MUTED),
        ((255, 255, 255, 22), TEXT),
        (rgba(ACCENT, 90), WHITE),
    ]):
        for row, g in enumerate(glyphs):
            c = Canvas(13, 13)
            if g is None:
                # cursor (slider): pílula com 2px de folga nas bordas (image-border: 2)
                color = [SLIDER, SLIDER_H, ACCENT][col]
                c.rrect(2, 2, 11, 11, 2, color)
            else:
                if bg[3]:
                    c.rrect(1, 1, 12, 12, 2, bg)
                chevron(c, 6.5, 6.5, 6, g, 1.4, fg)
            paste(img, c.result(), col * 13, row * 13)

    # trilho vertical (39,0,13,65) e horizontal (0,65,52,13), image-border: 1
    c = Canvas(13, 65)
    c.rect(0, 0, 13, 65, rgba(BG_DEEP, 200))
    c.rect(0, 0, 1, 65, rgba(BORDER_SOFT, 255))
    paste(img, c.result(), 39, 0)
    c = Canvas(52, 13)
    c.rect(0, 0, 52, 13, rgba(BG_DEEP, 200))
    c.rect(0, 0, 52, 1, rgba(BORDER_SOFT, 255))
    paste(img, c.result(), 0, 65)
    save(img, 'scrollbar')


# ---------------------------------------------------------------- spinbox / setas
def arrows():
    # spinbox_up / spinbox_down: 3 estados de 10x10
    for name, d in [('spinbox_up', 'up'), ('spinbox_down', 'down')]:
        img = sheet(10, 30)
        for i, (bg, fg) in enumerate([(BG_BTN, MUTED), (BG_BTN_H, TEXT), (ACCENT, ON_ACCENT)]):
            c = Canvas(10, 10)
            c.rect(0, 0, 10, 10, bg)
            c.rect(0, 0, 1, 10, BORDER_SOFT)
            chevron(c, 5, 5.2, 5, d, 1.3, fg)
            paste(img, c.result(), 0, i * 10)
        save(img, name)

    img = sheet(20, 30)
    for i, (bg, fg) in enumerate([(BG_BTN, MUTED), (BG_BTN_H, TEXT), (ACCENT, ON_ACCENT)]):
        c = Canvas(20, 10)
        c.rect(0, 0, 20, 10, bg)
        chevron(c, 5, 5, 5, 'left', 1.3, fg)
        chevron(c, 15, 5, 5, 'right', 1.3, fg)
        paste(img, c.result(), 0, i * 10)
    save(img, 'spinbox')

    # arrow_horizontal: coluna 0 = esquerda, coluna 1 = direita; 3 estados de 12x21
    img = sheet(24, 63)
    for col, d in enumerate(['left', 'right']):
        for row, (bg, fg) in enumerate([(BG_BTN, MUTED), (BG_BTN_H, TEXT), (ACCENT, ON_ACCENT)]):
            c = Canvas(12, 21)
            c.rrect(0, 0, 12, 21, 3, bg)
            chevron(c, 6, 10.5, 8, d, 1.6, fg)
            paste(img, c.result(), col * 12, row * 21)
    save(img, 'arrow_horizontal')

    # arrow_vertical: coluna 0 = baixo, coluna 1 = cima; 3 linhas de 21x12
    img = sheet(42, 36)
    for col, d in enumerate(['down', 'up']):
        for row, fg in enumerate([MUTED, TEXT, ACCENT_H]):
            c = Canvas(21, 12)
            chevron(c, 10.5, 6, 9, d, 1.8, fg)
            paste(img, c.result(), col * 21, row * 12)
    save(img, 'arrow_vertical')


# ---------------------------------------------------------------- campos, painéis, slots
def fields():
    def flat(name, w, h, fill, border, r=1):
        c = Canvas(w, h)
        c.frame(0, 0, w, h, r, fill, border)
        img = c.result()
        # o client repete o miolo (image-border: 1): o degradê do antialiasing junto da borda
        # viraria uma listra a cada repetição, então o miolo fica com a cor sólida
        img.paste(Image.new('RGBA', (w - 2, h - 2), fill), (1, 1))
        save(img, name)

    flat('textedit', 32, 32, BG_FIELD, BORDER)
    flat('panel_flat', 32, 32, BG_PANEL, BORDER_SOFT)
    flat('panel_lightflat', 32, 32, BG_PANEL_L, BORDER)
    flat('panel_content', 59, 59, BG_PANEL, BORDER_SOFT)
    flat('panel_container', 61, 61, BG_PANEL, BORDER_SOFT)

    # painéis da interface do jogo (image-border: 4)
    flat('panel_side', 61, 61, BG_BAR, BG_DEEP, r=0)
    flat('panel_bottom', 61, 61, BG_BAR, BG_DEEP, r=0)
    c = Canvas(61, 61)
    c.rect(0, 0, 61, 61, BG_DEEP)
    c.rect(3, 3, 58, 58, BORDER_SOFT)
    c.rect(4, 4, 57, 57, (0, 0, 0, 255))
    save(c.result(), 'panel_map')

    c = Canvas(942, 60)
    c.rect(0, 0, 942, 60, BG_BAR)
    c.rect(0, 0, 942, 1, BORDER_SOFT)
    save(c.result(), 'panel_bottom2')

    c = Canvas(256, 36)
    c.rect(0, 0, 256, 36, BAR_TOP)
    if OPT.get('gloss'):
        c.rect(0, 0, 256, 18, (255, 255, 255, 18))
    c.rect(0, 35, 256, 36, BAR_TOP_LINE)
    save(c.result(), 'panel_top')

    c = Canvas(51, 25)
    c.rect(0, 0, 51, 25, BG_DEEP)
    save(c.result(), 'dark_background')

    c = Canvas(37, 19)
    c.rect(0, 0, 37, 19, BG_BAR)
    save(c.result().convert('RGB'), 'actionbar_background')

    # separadores
    c = Canvas(32, 2)
    c.rect(0, 0, 32, 1, BORDER_SOFT)
    c.rect(0, 1, 32, 2, (255, 255, 255, 8))
    save(c.result(), 'separator_horizontal')
    c = Canvas(2, 32)
    c.rect(0, 0, 1, 32, BORDER_SOFT)
    c.rect(1, 0, 2, 32, (255, 255, 255, 8))
    save(c.result(), 'separator_vertical')

    # slot de item
    c = Canvas(32, 32)
    c.frame(0, 0, 32, 32, 2, BG_FIELD, BORDER_SOFT)
    c.rect(2, 1, 30, 2, (255, 255, 255, 10))
    save(c.result(), 'item')
    c = Canvas(34, 34)
    c.frame(0, 0, 34, 34, 3, BG_FIELD, GOLD)
    c.rrect(1, 1, 33, 33, 2, rgba(GOLD, 60))
    c.rrect(2, 2, 32, 32, 1, BG_FIELD)
    save(c.result(), 'item-blessed')

    # menu popup (image-border: 3). As 2 primeiras linhas viram o separador (image-clip 0 0 32 2).
    c = Canvas(32, 32)
    c.frame(0, 0, 32, 32, 0, BG_WIN, BORDER)
    save(c.result(), 'menubox')

    # moldura sobreposta à barra de progresso (a cor vem do background-color)
    c = Canvas(80, 16)
    c.frame(0, 0, 80, 16, 0, CLEAR, (0, 0, 0, 170))
    c.rect(1, 1, 79, 2, (255, 255, 255, 40))
    c.rect(1, 14, 79, 15, (0, 0, 0, 50))
    save(c.result(), 'progressbar')


# ---------------------------------------------------------------- janelas
def windows():
    # window: image-border 6, image-border-top 27
    w, h = 92, 80
    c = Canvas(w, h)
    c.rrect(0, 0, w, h, 6, BORDER)
    c.rrect(1, 1, w - 1, h - 1, 5, BG_WIN)
    c.rrect(1, 1, w - 1, 27, 5, BG_HEAD)
    c.rect(1, 20, w - 1, 26, BG_HEAD)
    if OPT.get('gloss'):
        c.rect(1, 2, w - 1, 13, (255, 255, 255, 22))
    c.rect(1, 26, w - 1, 27, HEAD_LINE)
    c.rect(6, 1, w - 6, 2, (255, 255, 255, 14))
    if OPT.get('rivets'):
        for x, y in [(3.6, 3.6), (w - 3.6, 3.6), (3.6, h - 3.6), (w - 3.6, h - 3.6)]:
            c.circle(x, y, 1.3, fill=GOLD)
            c.circle(x - 0.35, y - 0.35, 0.5, fill=(255, 240, 200, 200))
    save(c.result(), 'window')

    c = Canvas(45, 30)
    c.frame(0, 0, 45, 30, 5, BG_WIN, BORDER)
    save(c.result(), 'window_headless')

    # miniwindow: image-border 4, image-border-top 23
    def mini(name):
        w, h = 50, 54
        c = Canvas(w, h)
        c.rrect(0, 0, w, h, 4, BORDER_SOFT)
        c.rrect(1, 1, w - 1, h - 1, 3, BG_PANEL)
        c.rrect(1, 1, w - 1, 22, 3, BG_HEAD)
        c.rect(1, 16, w - 1, 22, BG_HEAD)
        if OPT.get('gloss'):
            c.rect(1, 2, w - 1, 11, (255, 255, 255, 22))
        c.rect(1, 22, w - 1, 23, HEAD_LINE)
        if OPT.get('rivets'):
            for x in (3.2, w - 3.2):
                c.circle(x, 3.2, 1.0, fill=GOLD)
        save(c.result(), name)

    mini('miniwindow')
    mini('minipanel')

    # botões da miniwindow: 10 colunas de 14x14, 3 linhas (normal, hover, pressionado)
    img = sheet(140, 42)
    for row in range(3):
        for col in range(10):
            c = Canvas(14, 14)
            close = col == 2
            tile_bg = None
            if row == 1:
                tile_bg = CLOSE_H if close else (255, 255, 255, 30)
            elif row == 2:
                tile_bg = rgba(CLOSE_H, 170) if close else rgba(ACCENT, 140)
            if tile_bg:
                c.rrect(0, 0, 14, 14, 3, tile_bg)
            fg = WHITE if row else MW_FG
            sw = 1.4
            if col == 0:    # minimizar
                c.line([(4, 7), (10, 7)], sw, fg)
            elif col == 1:  # maximizar
                c.line([(4, 7), (10, 7)], sw, fg)
                c.line([(7, 4), (7, 10)], sw, fg)
            elif col == 2:  # fechar
                c.line([(4.5, 4.5), (9.5, 9.5)], sw, fg)
                c.line([(9.5, 4.5), (4.5, 9.5)], sw, fg)
            elif col == 3:
                chevron(c, 7, 7, 7, 'up', sw, fg)
            elif col == 4:
                chevron(c, 7, 7, 7, 'down', sw, fg)
            elif col == 5:
                c.circle(7, 7, 2.2, fill=fg)
            elif col in (7, 8):  # cadeado travado (destacado em azul quando parado) / destravado
                if col == 7 and row == 0:
                    fg = ACCENT_H
                # cadeado em traço (mesmo peso do − e do ×), num canvas à parte para o vazado
                # não recortar o fundo de hover/pressionado
                locked = col == 7
                g = Canvas(14, 14, ss=c.ss)
                # corpo compacto e preenchido; alça em traço.
                # travado: alça centrada e encaixada; solto: corpo à esquerda e alça girada para fora
                bw, bh, r = 7.2, 4.6, 1.55
                bx = 3.4 if locked else 2.2
                by = 7.2
                g.rrect(bx, by, bx + bw, by + bh, 1.3, fg)
                kx = bx + bw / 2
                if locked:
                    cx, cy = kx, 5.5
                    g.arc(cx, cy, r, 180, 360, sw, fg)
                    g.line([(cx - r, cy), (cx - r, by + 0.2)], sw, fg, caps=False)
                    g.line([(cx + r, cy), (cx + r, by + 0.2)], sw, fg, caps=False)
                else:
                    cx, cy = bx + bw - 1.5 + r, 4.9
                    g.arc(cx, cy, r, 180, 360, sw, fg)
                    g.line([(cx - r, cy), (cx - r, by + 0.2)], sw, fg, caps=False)
                    g.line([(cx + r, cy), (cx + r, cy + 1.4)], sw, fg)
                c.img.alpha_composite(g.img)
            paste(img, c.result(), col * 14, row * 14)
    save(img, 'miniwindow_buttons')


def icon_add():
    c = Canvas(300, 300, ss=2)
    c.circle(150, 150, 140, fill=WHITE)
    c.erase(lambda m: (m.line([(150, 85), (150, 215)], 26, WHITE),
                       m.line([(85, 150), (215, 150)], 26, WHITE)))
    save(c.result(), 'icon_add')


def rotate_arrows():
    # botões de girar do preview (22x22): coluna 0 = anti-horário, coluna 1 = horário;
    # linhas = normal, hover, pressionado
    s = 22
    img = sheet(s * 2, s * 3)
    for row, (fill, border, hi) in enumerate(button_states()):
        c = Canvas(s, s)
        c.frame(0, 0, s, s, 3, fill, border)
        if hi:
            c.rect(3, 1, s - 3, 2, hi)
        color = ACCENT_H if row == 2 else TEXT
        # seta circular no sentido horário, ponta embaixo à esquerda
        cx, cy, r, end = 11, 11.3, 5, 120
        c.arc(cx, cy, r, 210, 360 + end - 12, 1.6, color)
        a = math.radians(end)
        px, py = cx + (r + 0.8) * math.cos(a), cy + (r + 0.8) * math.sin(a)
        tx, ty = -math.sin(a), math.cos(a)  # tangente no sentido horário
        nx, ny = math.cos(a), math.sin(a)
        c.poly([(px + tx * 3.2, py + ty * 3.2),
                (px + nx * 2.8 - tx * 0.6, py + ny * 2.8 - ty * 0.6),
                (px - nx * 2.8 - tx * 0.6, py - ny * 2.8 - ty * 0.6)], color)
        tile = c.result()
        paste(img, tile.transpose(Image.FLIP_LEFT_RIGHT), 0, row * s)
        paste(img, tile, s, row * s)
    save(img, 'rotate_arrows')


def slider_knob():
    # botão do slider (16x16): normal, hover, pressionado
    s = 16
    img = sheet(s, s * 3)
    states = [
        ((236, 240, 246, 255), ACCENT, 6.0),
        ((255, 255, 255, 255), ACCENT_H, 6.5),
        (ACCENT_H, ACCENT_H, 6.5),
    ]
    for row, (fill, ring, r) in enumerate(states):
        c = Canvas(s, s)
        c.circle(8, 8.6, r, fill=(0, 0, 0, 90))  # sombra
        c.circle(8, 8, r, fill=ring)
        c.circle(8, 8, r - 1.6, fill=fill)
        paste(img, c.result(), 0, row * s)
    save(img, 'slider_knob')


def charlist_assets():
    # tela de seleção de personagem. As imagens são em tons de cinza e recebem a cor da vocação
    # pelo image-color, então uma imagem serve para todas as vocações.
    from PIL import ImageFilter

    # banner (300x150): degradê vertical, brilho atrás do personagem e listras diagonais suaves
    w, h = 300, 150
    base = Image.new('RGBA', (w, h))
    for y in range(h):
        v = int(120 - 80 * (y / (h - 1)))
        for x in range(w):
            base.putpixel((x, y), (v, v, v, 255))
    glow = Image.new('L', (w, h), 0)
    ImageDraw.Draw(glow).ellipse([w / 2 - 95, 18, w / 2 + 95, 150], fill=110)
    glow = glow.filter(ImageFilter.GaussianBlur(26))
    base = Image.composite(Image.new('RGBA', (w, h), (255, 255, 255, 255)), base,
                           glow.point(lambda a: a * 0.4))
    stripes = Image.new('L', (w, h), 0)
    sd = ImageDraw.Draw(stripes)
    for x in range(-h, w, 14):
        sd.line([(x, h), (x + h, 0)], fill=16, width=5)
    base = Image.composite(Image.new('RGBA', (w, h), (255, 255, 255, 255)), base, stripes)
    shade = Image.new('L', (w, h), 0)  # escurece a base, onde fica o personagem
    ImageDraw.Draw(shade).rectangle([0, h - 30, w, h], fill=70)
    shade = shade.filter(ImageFilter.GaussianBlur(12))
    base = Image.composite(Image.new('RGBA', (w, h), (0, 0, 0, 255)), base, shade)
    save(base, 'charlist_banner')

    # selo arredondado (image-border: 8)
    c = Canvas(24, 18)
    c.rrect(0, 0, 24, 18, 8.5, WHITE)
    save(c.result(), 'pill')


if __name__ == '__main__':
    charlist_assets()
    slider_knob()
    rotate_arrows()
    buttons()
    checkboxes()
    comboboxes()
    scrollbars()
    arrows()
    fields()
    windows()
    icon_add()
