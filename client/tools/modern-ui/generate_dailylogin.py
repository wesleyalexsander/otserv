# Gera as imagens do Login Diário (modules/game_dailylogin) em data/images/game/dailylogin:
#   banner.png       arte do topo (recorte horizontal de assets/dailylogin.png) com a esquerda e a direita escurecendo
#                    na cor do card para os textos e o progresso por cima
#   slot_today.png   dia que pode ser resgatado agora: contorno amarelo de 1px (image-border 8)
#   slot_special.png / slot_special_today.png  dias de destaque (semanas e o último dia) no tamanho exato do dia
#                    (SLOT): degradê dourado escuro; o _today tem o contorno amarelo forte
#   sweep_00..NN.png quadros do light sweep do dia de hoje, do tamanho do dia e já recortados no formato dele
#   icon_check.png / icon_lock.png / icon_clock.png  ícones brancos (cor no image-color)
#   coin.png / coin_medium.png / coin_small.png  moeda coins nas recompensas, no total do modal e nos textos
#   button_gold*.png / button_blue*.png / button_disabled*.png  botões no tamanho exato: Resgatar (CLAIM),
#                    Recuperar (RECOVER) e o Confirmar do modal (WIDE); degradê esticado com image-border mostra degrau
# e o botão do menu do topo (data/images/topbuttons/dailylogin.png): calendário com o topo dourado.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_dailylogin.py
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'dailylogin')
SS = 8

BANNER = (760, 170)  # banner no dailylogin.otui (janela 780 menos as margens de 10)
BANNER_ART = 'dailylogin.png'
BANNER_CENTER = 290  # y do centro do recorte na arte original (o Meowth)
CARD_BG = (22, 25, 35)  # miolo de images/game/gacha/card

SLOT = (86, 88)  # DlDaySlot no dailylogin.otui (3 itens de 32px sobrepostos ocupam 76px)
SLOT_RADIUS = 8
SWEEP_FRAMES = 18  # SWEEP_FRAMES no dailylogin.lua
SWEEP_WIDTH = 26
SWEEP_ANGLE = 18

ICON = 14
COIN = 32
COIN_MEDIUM = 20
COIN_SMALL = 16
TOP = 16

CLAIM = (220, 36)
RECOVER = (170, 36)
WIDE = (360, 36)
BUTTON_RADIUS = 7
# topo, meio e base de cada estado (as cores dos botões do Battle Pass)
GOLD_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
}
BLUE_STATES = {
    'button_blue': ((96, 170, 255), (58, 132, 240), (40, 104, 214)),
    'button_blue_hover': ((122, 188, 255), (76, 150, 250), (52, 120, 232)),
    'button_blue_down': ((70, 136, 220), (46, 108, 204), (32, 86, 180)),
}
DISABLED = ((101, 105, 115), (61, 65, 75), (55, 58, 67))

GOLD = (255, 203, 5, 255)


def banner():
    art = Image.open(os.path.join(ASSETS, BANNER_ART)).convert('RGB')
    w, h = BANNER
    crop_h = round(art.width * h / w)
    top = max(0, min(art.height - crop_h, BANNER_CENTER - crop_h // 2))
    art = art.crop((0, top, art.width, top + crop_h)).resize(BANNER, Image.LANCZOS)
    bg = Image.new('RGB', BANNER, CARD_BG)
    shade = Image.new('L', BANNER, 0)
    for x in range(w):
        t = x / (w - 1)
        left = max(0.0, 1 - t / 0.4) * 0.9
        right = max(0.0, (t - 0.7) / 0.3) * 0.85
        shade.paste(int(255 * max(left, right)), (x, 0, x + 1, h))
    Image.composite(bg, art, shade).save(os.path.join(OUT, 'banner.png'))


def save_mask(name, size, draw):
    img = Image.new('L', (size * SS, size * SS), 0)
    draw(ImageDraw.Draw(img), size * SS)
    out = Image.new('RGBA', (size, size), (255, 255, 255, 0))
    out.putalpha(img.resize((size, size), Image.LANCZOS))
    out.save(os.path.join(OUT, name + '.png'))


def lock(d, n):
    d.rounded_rectangle((0.18 * n, 0.44 * n, 0.82 * n, 0.94 * n), 0.1 * n, fill=255)
    d.arc((0.3 * n, 0.1 * n, 0.7 * n, 0.66 * n), 180, 360, fill=255, width=int(0.12 * n))
    d.line((0.36 * n, 0.38 * n, 0.36 * n, 0.46 * n), fill=255, width=int(0.12 * n))
    d.line((0.64 * n, 0.38 * n, 0.64 * n, 0.46 * n), fill=255, width=int(0.12 * n))


def check(d, n):
    d.line([(0.18 * n, 0.52 * n), (0.42 * n, 0.76 * n), (0.84 * n, 0.26 * n)], fill=255, width=int(0.16 * n),
           joint='curve')


def clock(d, n):
    w = int(0.11 * n)
    d.ellipse((0.06 * n, 0.06 * n, 0.94 * n, 0.94 * n), outline=255, width=w)
    d.line([(0.5 * n, 0.26 * n), (0.5 * n, 0.52 * n), (0.7 * n, 0.64 * n)], fill=255, width=w, joint='curve')


def slot_shape():
    w, h = SLOT
    shape = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(shape).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), SLOT_RADIUS * SS, fill=255)
    return shape.resize(SLOT, Image.LANCZOS)


def slot_today():
    c = Canvas(32, 32, SS)
    c.frame(0, 0, 32, 32, 8, (29, 34, 50, 255), GOLD, 1)
    c.result().save(os.path.join(OUT, 'slot_today.png'))


def slot_special(name, border):
    w, h = SLOT
    top, bottom = (78, 58, 18), (36, 31, 26)
    img = Image.new('RGBA', SLOT)
    for y in range(h):
        t = y / (h - 1)
        img.paste(tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,), (0, y, w, y + 1))
    edge = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(edge).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), SLOT_RADIUS * SS, outline=255, width=SS)
    edge = edge.resize(SLOT, Image.LANCZOS)
    img = Image.composite(Image.new('RGBA', SLOT, border), img, edge)
    img.putalpha(slot_shape())
    img.save(os.path.join(OUT, name + '.png'))


def sweep_frames():
    w, h = SLOT
    shape = slot_shape()
    slope = math.tan(math.radians(SWEEP_ANGLE))
    skew = h / 2 * slope
    start, end = -SWEEP_WIDTH - skew, w + SWEEP_WIDTH + skew
    for f in range(SWEEP_FRAMES):
        cx = start + (end - start) * f / (SWEEP_FRAMES - 1)
        band = Image.new('L', SLOT, 0)
        px = band.load()
        for y in range(h):
            for x in range(w):
                d = abs((x - cx) + (y - h / 2) * slope) / SWEEP_WIDTH
                if d < 1:
                    px[x, y] = int(110 * (1 - d) ** 1.6)
        out = Image.new('RGBA', SLOT, (255, 255, 255, 0))
        out.putalpha(Image.composite(band, Image.new('L', SLOT, 0), shape))
        out.save(os.path.join(OUT, 'sweep_%02d.png' % f))


def button(name, stops, size):
    w, h = size
    img = Image.new('RGBA', size)
    for y in range(h):
        t = y / (h - 1)
        a, b, u = (stops[0], stops[1], t * 2) if t < 0.5 else (stops[1], stops[2], t * 2 - 1)
        img.paste(tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3)) + (255,), (0, y, w, y + 1))
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), BUTTON_RADIUS * SS, fill=255)
    img.putalpha(mask.resize(size, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def resized(path, size):
    return Image.open(path).convert('RGBA').resize((size, size), Image.LANCZOS)


def topbutton():
    c = Canvas(TOP, TOP, ss=8)
    edge = (70, 40, 12, 255)
    c.rrect(1.0, 2.0, 15.0, 15.0, 2.0, edge)
    c.rrect(2.0, 3.0, 14.0, 14.0, 1.2, (244, 240, 230, 255))
    c.rrect(2.0, 3.0, 14.0, 6.6, 1.2, (245, 176, 40, 255))
    c.rect(2.0, 5.4, 14.0, 6.6, (245, 176, 40, 255))
    for x in (4.6, 10.4):
        c.rrect(x, 0.8, x + 1.4, 4.2, 0.6, edge)
    c.line([(4.8, 10.2), (7.2, 12.4), (11.4, 8.0)], 1.5, (40, 150, 90, 255))
    c.result().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'dailylogin.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    banner()
    slot_today()
    slot_special('slot_special', (176, 132, 40, 255))
    slot_special('slot_special_today', GOLD)
    sweep_frames()
    save_mask('icon_check', ICON, check)
    save_mask('icon_lock', ICON, lock)
    save_mask('icon_clock', ICON, clock)
    coin = os.path.join(ASSETS, 'coin.png')
    resized(coin, COIN).save(os.path.join(OUT, 'coin.png'))
    resized(coin, COIN_MEDIUM).save(os.path.join(OUT, 'coin_medium.png'))
    resized(coin, COIN_SMALL).save(os.path.join(OUT, 'coin_small.png'))
    for suffix, size in (('', CLAIM), ('_wide', WIDE)):
        for name, stops in GOLD_STATES.items():
            button(name + suffix, stops, size)
        button('button_disabled' + suffix, DISABLED, size)
    for name, stops in BLUE_STATES.items():
        button(name, stops, RECOVER)
    button('button_disabled_recover', DISABLED, RECOVER)
    topbutton()


if __name__ == '__main__':
    main()
