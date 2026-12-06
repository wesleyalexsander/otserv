# Gera as imagens da Party (modules/game_party) em data/images/game/party:
#   dot.png        bolinha branca com contorno escuro (cor do membro no image-color): lista e cards
#   dot_small.png  a mesma em 8px para o minimapa (membros e o próprio jogador)
#   crown.png      coroa do líder, branca e chapada (a cor vem do image-color)
#   offline.png    bolinha vazada para membro offline
#   icon_users.png grupo de pessoas do cabeçalho do painel, branco
#   icon_plus.png  "+" (pedido para entrar), branco
#   icon_user_add.png  pessoa com "+" da linha de convidar, branco
#   icon_hud.png   painel lateral (mostrar/esconder o HUD), branco
#   icon_edit.png  lápis do botão de editar nome/descrição, branco
#   switch_on.png / switch_off.png  interruptor compacto (30x16) das configurações da party
# Os botões são os do estilo global ModernButton (data/styles/20-modernbutton.otui, imagens do generate_dialogs.py);
# gradient_button continua aqui porque o generate_dialogs.py importa dele.
# O ícone do menu do topo (topbuttons/party.png) vem do generate_icons.py.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_party.py
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'party')
OUTLINE = (10, 12, 16, 230)

DOT = 12


def dot(size=DOT, border=1.6):
    c = Canvas(size, size, ss=8)
    c.circle(size / 2, size / 2, size / 2 - 0.2, fill=OUTLINE)
    c.circle(size / 2, size / 2, size / 2 - border, fill=WHITE)
    return c.result()


def offline():
    c = Canvas(DOT, DOT, ss=8)
    c.circle(DOT / 2, DOT / 2, DOT / 2 - 0.2, fill=OUTLINE)
    c.ring(DOT / 2, DOT / 2, DOT / 2 - 2.4, 1.4, WHITE)
    return c.result()


def crown(size=14):
    """Coroa chapada: base, três pontas e uma bolinha em cada ponta, como os outros ícones de linha."""
    k = size / 14.0
    c = Canvas(size, size, ss=8)
    body = [(1.6, 10.6), (1.2, 4.4), (4.6, 7.2), (7, 3.0), (9.4, 7.2), (12.8, 4.4), (12.4, 10.6)]
    c.poly([(x * k, y * k) for x, y in body], WHITE)
    for x, y in ((1.2, 3.8), (7, 2.4), (12.8, 3.8)):
        c.circle(x * k, y * k, 1.25 * k, fill=WHITE)
    c.rrect(1.6 * k, 11.4 * k, 12.4 * k, 12.9 * k, 0.6 * k, WHITE)
    return c.result()


def users():
    c = Canvas(18, 18, ss=8)
    c.circle(6.4, 5.4, 3, fill=WHITE)
    c.ellipse(6.4, 15.4, 5.6, 4.6, fill=WHITE)
    c.circle(12.8, 4.8, 2.5, fill=WHITE)
    c.ellipse(13.6, 13.6, 4.6, 4, fill=WHITE)
    c.erase(lambda m: m.rect(0, 15.6, 18, 18, WHITE))
    return c.result()


def plus():
    c = Canvas(28, 28, ss=8)
    c.line([(14, 6), (14, 22)], 3, WHITE)
    c.line([(6, 14), (22, 14)], 3, WHITE)
    return c.result()


def hud():
    c = Canvas(16, 16, ss=8)
    c.rrect(1.5, 2.5, 14.5, 13.5, 2, WHITE)
    c.erase(lambda m: m.rrect(3, 4, 9, 12, 1, WHITE))
    c.erase(lambda m: m.rect(10.2, 4, 13, 12, WHITE))
    c.rect(10.8, 5, 12.6, 6.4, WHITE)
    c.rect(10.8, 7.4, 12.6, 8.8, WHITE)
    c.rect(10.8, 9.8, 12.6, 11.2, WHITE)
    return c.result()


def edit():
    c = Canvas(16, 16, ss=8)
    c.line([(4.2, 11.8), (11.6, 4.4)], 3.2, WHITE, caps=False)
    c.poly([(2.6, 13.4), (3.1, 10.3), (5.7, 12.9)], WHITE)
    c.rrect(10.6, 1.9, 14.4, 5.4, 1, WHITE)
    c.erase(lambda m: m.line([(9.6, 4.6), (11.4, 6.4)], 0.9, WHITE, caps=False))
    return c.result()


def switch(on):
    w, h = 30, 16
    c = Canvas(w, h, ss=8)
    track = (74, 142, 240, 255) if on else (58, 63, 75, 255)
    c.rrect(0, 0, w, h, h / 2, track)
    knob = (255, 255, 255, 255) if on else (170, 177, 194, 255)
    cx = w - h / 2 if on else h / 2
    c.circle(cx, h / 2, h / 2 - 2.2, fill=knob)
    return c.result()




# degradê neutro: branco no topo, escurecendo até a base (mesma proporção dos botões do Battle Pass)
NEUTRAL = ((255, 255, 255), (214, 214, 214), (180, 180, 180))


def gradient_button(size, stops=NEUTRAL, radius=6):
    w, h = size
    img = Image.new('RGBA', size)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    from PIL import ImageDraw
    mask = Image.new('L', (w * 8, h * 8), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * 8 - 1, h * 8 - 1), radius * 8, fill=255)
    img.putalpha(mask.resize(size, Image.LANCZOS))
    return img


def user_add():
    c = Canvas(18, 18, ss=8)
    c.circle(7, 5.4, 3.3, fill=WHITE)
    c.ellipse(7, 15.8, 6, 5, fill=WHITE)
    c.erase(lambda m: m.rect(0, 16.2, 18, 18, WHITE))
    # "+" com uma folga escura em volta para descolar do corpo
    c.erase(lambda m: m.circle(14, 12.6, 4.4, fill=WHITE))
    c.line([(14, 9.6), (14, 15.6)], 1.8, WHITE)
    c.line([(11, 12.6), (17, 12.6)], 1.8, WHITE)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    dot(8, 1.2).save(os.path.join(OUT, 'dot_small.png'))
    switch(True).save(os.path.join(OUT, 'switch_on.png'))
    switch(False).save(os.path.join(OUT, 'switch_off.png'))
    for name, fn in (('dot', dot), ('offline', offline), ('icon_users', users), ('icon_user_add', user_add), ('icon_plus', plus),
                     ('icon_hud', hud), ('icon_edit', edit)):
        fn().save(os.path.join(OUT, name + '.png'))
    crown().save(os.path.join(OUT, 'crown.png'))
    print('imagens em images/game/party geradas')
