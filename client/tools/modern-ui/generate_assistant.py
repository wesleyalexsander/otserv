"""Imagens do game_assistant (ficam dentro da pasta do módulo).

As peças da UI vêm dos originais em data/images e são recoloridas para a paleta
roxa escura do módulo: cada imagem tem uma cor de referência (a cor dela hoje) e a
cor que ela deve virar. O matiz vira o da cor alvo e saturação/brilho são escalados
pela razão entre as duas, então bordas e degradês mantêm a mesma relação entre si.
"""
import colorsys
import os
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(__file__), '..', '..')
DATA = os.path.join(ROOT, 'data', 'images')
OUT = os.path.join(ROOT, 'modules', 'game_assistant', 'images')

# paleta do módulo
WINDOW = (24, 20, 34)       # fundo da janela
PANEL = (34, 29, 49)        # colunas e painel de itens
BUTTON = (47, 40, 66)       # cards e botões de ícone
BUTTON_HOVER = (60, 51, 84)
FIELD = (20, 17, 29)        # campos de tecla/intervalo e quadrado de item
SWITCH_OFF = (58, 51, 78)
ACCENT = (132, 86, 240)     # roxo de destaque (switch ligado, foco, checkbox)


def hsv(color):
    return colorsys.rgb_to_hsv(*(c / 255 for c in color))


def remap(source, gray_ref, gray_target, accent_ref=None, accent_target=None):
    """gray_ref -> gray_target; pixels saturados (o azul de destaque) usam accent_ref -> accent_target."""
    im = Image.open(source).convert('RGBA')
    out = Image.new('RGBA', im.size)
    refs = [(hsv(gray_ref), hsv(gray_target))]
    if accent_ref:
        refs.append((hsv(accent_ref), hsv(accent_target)))
    for y in range(im.size[1]):
        for x in range(im.size[0]):
            r, g, b, a = im.getpixel((x, y))
            h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            (rh, rs, rv), (th, ts, tv) = refs[0]
            if accent_ref and s > 0.45:
                (rh, rs, rv), (th, ts, tv) = refs[1]
            ns = min(1.0, s * (ts / rs if rs else 1))
            nv = min(1.0, v * (tv / rv if rv else 1))
            nr, ng, nb = colorsys.hsv_to_rgb(th, ns, nv)
            out.putpixel((x, y), (round(nr * 255), round(ng * 255), round(nb * 255), a))
    return out


def save(image, name):
    image.save(os.path.join(OUT, name + '.png'))


def recolor():
    save(remap(os.path.join(DATA, 'game', 'gacha', 'card.png'), (22, 25, 35), WINDOW), 'card')
    save(remap(os.path.join(DATA, 'game', 'eggbanner', 'panel.png'), (22, 25, 35), PANEL), 'panel')
    save(remap(os.path.join(DATA, 'game', 'eggbanner', 'panel.png'), (22, 25, 35), FIELD), 'field')
    save(remap(os.path.join(DATA, 'game', 'eggbanner', 'iconbutton.png'), (38, 43, 54), BUTTON), 'iconbutton')
    save(remap(os.path.join(DATA, 'game', 'eggbanner', 'iconbutton_hover.png'), (47, 54, 68), BUTTON_HOVER),
         'iconbutton_hover')
    save(remap(os.path.join(DATA, 'ui', 'input_focus.png'), (22, 25, 35), FIELD, (67, 85, 118), ACCENT),
         'input_focus')
    save(remap(os.path.join(DATA, 'ui', 'item.png'), (19, 22, 27), FIELD), 'item_slot')
    save(remap(os.path.join(DATA, 'ui', 'slider_knob.png'), (58, 63, 75), SWITCH_OFF, (76, 127, 224), ACCENT),
         'slider_knob')


def item_slot_states():
    # hover do quadrado de item: a mesma peça com a borda de 1px no roxo de destaque
    base = Image.open(os.path.join(OUT, 'item_slot.png')).convert('RGBA')
    hover = base.copy()
    w, h = base.size
    for y in range(h):
        for x in range(w):
            ring = min(x, y, w - 1 - x, h - 1 - y)
            r, g, b, a = base.getpixel((x, y))
            if ring == 0:
                hover.putpixel((x, y), ACCENT + (a,))
            elif ring == 1:
                hover.putpixel((x, y), tuple((c + t) // 2 for c, t in zip((r, g, b), ACCENT)) + (a,))
    hover.save(os.path.join(OUT, 'item_slot_hover.png'))


def plus():
    # "+" do quadrado vazio, no tamanho em que é desenhado (12px), linhas de 2px
    img = Image.new('RGBA', (12, 12), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw.rectangle((5, 1, 6, 10), fill=(255, 255, 255, 255))
    draw.rectangle((1, 5, 10, 6), fill=(255, 255, 255, 255))
    img.save(os.path.join(OUT, 'icon_plus.png'))


SWITCH_SIZE = (26, 14)       # pista ~1,3x a fonte de 11px das linhas
CHECKBOX_SIZE = 13           # ~1,2x a fonte
KNOB_OFF = (178, 168, 206)
BORDER = (66, 57, 92)
SS = 8                       # supersampling: desenha grande e reduz, sem esticar a peça pronta


def switch(on):
    w, h = SWITCH_SIZE
    big = Image.new('RGBA', (w * SS, h * SS), (0, 0, 0, 0))
    draw = ImageDraw.Draw(big)
    draw.rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), radius=h * SS // 2,
                           fill=(ACCENT if on else SWITCH_OFF) + (255,))
    knob = h - 4
    x = (w - 2 - knob) if on else 2
    draw.ellipse((x * SS, 2 * SS, (x + knob) * SS - 1, (2 + knob) * SS - 1),
                 fill=((255, 255, 255) if on else KNOB_OFF) + (255,))
    big.resize((w, h), Image.LANCZOS).save(os.path.join(OUT, 'switch_on.png' if on else 'switch_off.png'))


def checkbox():
    # 4 estados empilhados: normal, hover, marcado, marcado+hover (image-clip no .otui)
    size = CHECKBOX_SIZE
    sheet = Image.new('RGBA', (size, size * 4), (0, 0, 0, 0))
    states = [(FIELD, BORDER, False), (FIELD, ACCENT, False),
              (ACCENT, ACCENT, True), ((154, 116, 246), (154, 116, 246), True)]
    for index, (fill, border, checked) in enumerate(states):
        big = Image.new('RGBA', (size * SS, size * SS), (0, 0, 0, 0))
        draw = ImageDraw.Draw(big)
        draw.rounded_rectangle((0, 0, size * SS - 1, size * SS - 1), radius=3 * SS,
                               fill=fill + (255,), outline=border + (255,), width=SS)
        if checked:
            points = [(3 * SS, 6.5 * SS), (5.5 * SS, 9 * SS), (10 * SS, 4 * SS)]
            draw.line(points, fill=(255, 255, 255, 255), width=int(1.8 * SS), joint='curve')
        sheet.alpha_composite(big.resize((size, size), Image.LANCZOS), (0, index * size))
    sheet.save(os.path.join(OUT, 'checkbox.png'))


def dot():
    scale = 8
    big = Image.new('RGBA', (8 * scale, 8 * scale), (0, 0, 0, 0))
    ImageDraw.Draw(big).ellipse((0, 0, 8 * scale - 1, 8 * scale - 1), fill=(255, 255, 255, 255))
    big.resize((8, 8), Image.LANCZOS).save(os.path.join(OUT, 'dot.png'))


def minimize():
    # botões da janela: só o ícone (sem caixa), 19x19; o "-" é uma barra sólida de 2px
    img = Image.new('RGBA', (19, 19), (0, 0, 0, 0))
    ImageDraw.Draw(img).rectangle((5, 9, 13, 10), fill=(255, 255, 255, 255))
    img.save(os.path.join(OUT, 'icon_minimize.png'))


def cross(draw, size, inset, color, width):
    a, b = inset * SS, (size - inset) * SS
    draw.line((a, a, b, b), fill=color, width=width)
    draw.line((b, a, a, b), fill=color, width=width)


def close():
    # 3 estados lado a lado (image-clip no .otui): quadrado vermelho com "x" branco;
    # hover = vermelho mais claro, pressionado = vermelho mais escuro
    size = 19
    sheet = Image.new('RGBA', (size * 3, size), (0, 0, 0, 0))
    states = [((229, 72, 77), (255, 255, 255, 255)), ((240, 101, 106), (255, 255, 255, 255)),
              ((184, 57, 62), (253, 248, 248, 255))]
    for index, (box, color) in enumerate(states):
        big = Image.new('RGBA', (size * SS, size * SS), (0, 0, 0, 0))
        draw = ImageDraw.Draw(big)
        if box:
            draw.rounded_rectangle((1 * SS, 1 * SS, (size - 1) * SS - 1, (size - 1) * SS - 1),
                                   radius=4 * SS, fill=box + (255,))
        cross(draw, size, 6.2, color, int(1.9 * SS))
        sheet.alpha_composite(big.resize((size, size), Image.LANCZOS), (index * size, 0))
    sheet.save(os.path.join(OUT, 'close_button.png'))


def box_button():
    # fundo dos botões de configurar/minimizar, no mesmo formato do fechar: 4 estados lado a lado
    # (normal, hover, pressionado, ligado = configuração aberta); o ícone branco é um filho
    size = 19
    states = [(64, 55, 92), (82, 71, 116), (48, 41, 70), ACCENT]
    sheet = Image.new('RGBA', (size * len(states), size), (0, 0, 0, 0))
    for index, color in enumerate(states):
        big = Image.new('RGBA', (size * SS, size * SS), (0, 0, 0, 0))
        ImageDraw.Draw(big).rounded_rectangle((1 * SS, 1 * SS, (size - 1) * SS - 1, (size - 1) * SS - 1),
                                              radius=4 * SS, fill=color + (255,))
        sheet.alpha_composite(big.resize((size, size), Image.LANCZOS), (index * size, 0))
    sheet.save(os.path.join(OUT, 'box_button.png'))


def settings_icon():
    # engrenagem no tamanho em que é desenhada dentro do botão (11px), reduzida aqui e não pela GPU
    gear = Image.open(os.path.join(DATA, 'topbuttons', 'options.png')).convert('RGBA')
    gear.resize((11, 11), Image.LANCZOS).save(os.path.join(OUT, 'icon_settings.png'))


def card_highlight():
    # contorno de 1px com o mesmo raio do card (iconbutton), usado com image-border 8
    scale, size, radius = 8, 32, 6
    big = Image.new('RGBA', (size * scale, size * scale), (0, 0, 0, 0))
    ImageDraw.Draw(big).rounded_rectangle((0, 0, size * scale - 1, size * scale - 1),
                                          radius=radius * scale, outline=(255, 203, 5, 255), width=scale)
    big.resize((size, size), Image.LANCZOS).save(os.path.join(OUT, 'card_highlight.png'))


def copy_to_ttx():
    # o game_ttx usa as mesmas peças; cada módulo leva a própria cópia (assets dentro do módulo)
    import shutil
    target = os.path.join(ROOT, 'modules', 'game_ttx', 'images')
    os.makedirs(target, exist_ok=True)
    for name in os.listdir(OUT):
        if name.endswith('.png'):
            shutil.copyfile(os.path.join(OUT, name), os.path.join(target, name))


if __name__ == '__main__':
    recolor()
    switch(False)
    switch(True)
    checkbox()
    item_slot_states()
    plus()
    dot()
    minimize()
    close()
    box_button()
    settings_icon()
    card_highlight()
    copy_to_ttx()
