# Gera as imagens do módulo do Mew (modules/game_mew) em data/images/game/mew a partir de tools/modern-ui/assets:
#   banner.png  arte do altar (assets/mew.png) reduzida para o tamanho do banner na janela (BANNER)
#   coin.png    moeda do servidor (assets/pkmdcoin.png) no tamanho do chip do cabeçalho
#   coin_small.png  a mesma moeda no tamanho das linhas do ranking (o GPU reduzindo a de 20px borra)
#   hero.png    recorte da arte para o topo do modal de bônus: cantos de cima arredondados e a parte de baixo
#               sumindo na cor do modal (MODAL_BG), onde fica o título
#   icon_bolt.png / icon_star.png / icon_target.png  ícones brancos dos bônus (a cor vem do image-color)
#   icon_crown.png  coroa branca do 1º lugar do ranking (a cor vem do image-color)
#   panel_selected.png  painel escolhido/em foco: o do Egg Banner com contorno amarelo de 1px em vez de 2px
#   button_gold*.png  botão Doar no tamanho exato (BUTTON), com as cores dos botões dourados do gacha
#               (images/game/gacha/pull_gold*). Os de lá têm 54px de degradê; esticados com image-border
#               o meio não emenda com as bordas e aparece um degrau
# e o botão do menu do topo (data/images/topbuttons/mew.png).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_mew.py
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'mew')
BANNER = (720, 238)  # mewBanner no mew.otui (largura da janela menos as margens)
COIN = 20  # ícone do chip e dos cards de moeda
COIN_SMALL = 14  # ícone das linhas e do pódio do ranking
TOP = 16  # botões do menu do topo
HERO = (478, 104)  # MewModal info do mew.otui menos a borda de 1px
HERO_CROP = (300, 80, 1500, 341)  # região de assets/mew.png com o Mew e o altar (mesma proporção do HERO)
HERO_RADIUS = 11
MODAL_BG = (31, 34, 41)  # miolo de images/game/eggbanner/modal
ICON = 20
SS = 8
BUTTON = (130, 38)  # donateButton no mew.otui
BUTTON_RADIUS = 8
# cor no topo, no meio e embaixo de cada estado (tiradas de images/game/gacha/pull_*)
BUTTON_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
    'button_disabled': ((101, 105, 115), (61, 65, 75), (55, 58, 67)),
}


def panel_selected():
    # mesmas cores e raio do panel_selected de generate_eggbanner.py (image-border 8), só o contorno mais fino
    c = Canvas(32, 32, SS)
    c.frame(0, 0, 32, 32, 8, (29, 34, 50, 255), (255, 203, 5, 255), 1)
    c.result().save(os.path.join(OUT, 'panel_selected.png'))


def button(name, stops):
    w, h = BUTTON
    img = Image.new('RGBA', BUTTON)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), BUTTON_RADIUS * SS, fill=255)
    img.putalpha(mask.resize(BUTTON, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def hero():
    art = Image.open(os.path.join(ASSETS, 'mew.png')).convert('RGB').crop(HERO_CROP).resize(HERO, Image.LANCZOS)
    w, h = HERO
    # fade: da metade para baixo a arte some na cor do modal
    bg = Image.new('RGB', HERO, MODAL_BG)
    fade = Image.new('L', HERO, 0)
    for y in range(h):
        t = max(0.0, (y - h * 0.35) / (h * 0.65))
        fade.paste(int(255 * min(1.0, t) ** 1.3), (0, y, w, y + 1))
    art = Image.composite(bg, art, fade).convert('RGBA')
    # cantos de cima arredondados (os de baixo já estão na cor do modal)
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, (h + HERO_RADIUS) * SS), HERO_RADIUS * SS, fill=255)
    art.putalpha(mask.resize(HERO, Image.LANCZOS))
    art.save(os.path.join(OUT, 'hero.png'))


def icon(name, draw):
    img = Image.new('L', (ICON * SS, ICON * SS), 0)
    draw(ImageDraw.Draw(img), ICON * SS)
    out = Image.new('RGBA', (ICON, ICON), (255, 255, 255, 0))
    out.putalpha(img.resize((ICON, ICON), Image.LANCZOS))
    out.save(os.path.join(OUT, 'icon_%s.png' % name))


def bolt(d, n):
    pts = [(0.58, 0.04), (0.18, 0.56), (0.46, 0.56), (0.38, 0.96), (0.82, 0.40), (0.54, 0.40), (0.66, 0.04)]
    d.polygon([(x * n, y * n) for x, y in pts], fill=255)


def star(d, n):
    import math
    pts = []
    for i in range(10):
        r = 0.48 if i % 2 == 0 else 0.2
        a = -math.pi / 2 + i * math.pi / 5
        pts.append((n / 2 + math.cos(a) * r * n, n * 0.53 + math.sin(a) * r * n))
    d.polygon(pts, fill=255)


def crown(d, n):
    pts = [(0.08, 0.30), (0.30, 0.52), (0.50, 0.18), (0.70, 0.52), (0.92, 0.30), (0.84, 0.76), (0.16, 0.76)]
    d.polygon([(x * n, y * n) for x, y in pts], fill=255)
    d.rectangle((0.16 * n, 0.80 * n, 0.84 * n, 0.90 * n), fill=255)
    for x, y in ((0.08, 0.27), (0.50, 0.14), (0.92, 0.27)):
        d.ellipse(((x - 0.07) * n, (y - 0.07) * n, (x + 0.07) * n, (y + 0.07) * n), fill=255)


def target(d, n):
    c = n / 2
    for r, fill in ((0.46, 255), (0.34, 0), (0.24, 255), (0.12, 0)):
        d.ellipse((c - r * n, c - r * n, c + r * n, c + r * n), fill=fill)
    d.ellipse((c - 0.07 * n, c - 0.07 * n, c + 0.07 * n, c + 0.07 * n), fill=255)


def resized(path, size):
    return Image.open(path).convert('RGBA').resize(size, Image.LANCZOS)


def main():
    os.makedirs(OUT, exist_ok=True)
    resized(os.path.join(ASSETS, 'mew.png'), BANNER).convert('RGB').save(os.path.join(OUT, 'banner.png'), optimize=True)
    coin = os.path.join(ASSETS, 'pkmdcoin.png')
    resized(coin, (COIN, COIN)).save(os.path.join(OUT, 'coin.png'))
    resized(coin, (COIN_SMALL, COIN_SMALL)).save(os.path.join(OUT, 'coin_small.png'))
    resized(coin, (TOP, TOP)).save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'mew.png'))
    hero()
    icon('bolt', bolt)
    icon('star', star)
    icon('target', target)
    icon('crown', crown)
    panel_selected()
    for name, stops in BUTTON_STATES.items():
        button(name, stops)


if __name__ == '__main__':
    main()
