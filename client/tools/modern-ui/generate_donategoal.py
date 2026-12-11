# Gera as imagens do Donate Goal (modules/game_donategoal) em data/images/game/donategoal:
#   banner.png       arte do topo (recorte horizontal de assets/donategoal.png) com a esquerda e a direita escurecendo
#                    na cor do card para os textos e o progresso por cima
#   main_card.png    card do prêmio principal no tamanho exato (MAIN): fundo escuro com brilho dourado no centro e
#                    contorno amarelo de 1px
#   icon_clock.png / icon_check.png  ícones brancos (cor no image-color): relógio do prazo e itens do "Como funciona"
#   coin.png         moeda coins nas recompensas
#   button_gold*_claim.png / button_disabled_claim.png  botão Resgatar no tamanho exato (CLAIM): degradê esticado
#                    com image-border mostra degrau
# e o botão do menu do topo (data/images/topbuttons/donategoal.png): presente dourado com laço vermelho.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_donategoal.py
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'donategoal')
SS = 8

BANNER = (580, 130)  # banner no donategoal.otui (janela 600 menos as margens de 10)
BANNER_ART = 'donategoal.png'
BANNER_CENTER = 250  # y do centro do recorte na arte original (o presente e o rosto do treinador)
CARD_BG = (22, 25, 35)  # miolo de images/game/gacha/card

ICON = 14
COIN = 32
TOP = 16

CLAIM = (160, 34)
MAIN = (96, 96)  # mainCard no donategoal.otui
MAIN_RADIUS = 10
BUTTON_RADIUS = 7
# topo, meio e base de cada estado (as cores dos botões do Battle Pass)
GOLD_STATES = {
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
}
DISABLED = ((101, 105, 115), (61, 65, 75), (55, 58, 67))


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
        left = max(0.0, 1 - t / 0.42) * 0.9
        right = max(0.0, (t - 0.7) / 0.3) * 0.85
        shade.paste(int(255 * max(left, right)), (x, 0, x + 1, h))
    Image.composite(bg, art, shade).save(os.path.join(OUT, 'banner.png'))


def save_mask(name, size, draw):
    img = Image.new('L', (size * SS, size * SS), 0)
    draw(ImageDraw.Draw(img), size * SS)
    out = Image.new('RGBA', (size, size), (255, 255, 255, 0))
    out.putalpha(img.resize((size, size), Image.LANCZOS))
    out.save(os.path.join(OUT, name + '.png'))


def check(d, n):
    d.line([(0.18 * n, 0.52 * n), (0.42 * n, 0.76 * n), (0.84 * n, 0.26 * n)], fill=255, width=int(0.16 * n),
           joint='curve')


def clock(d, n):
    w = int(0.11 * n)
    d.ellipse((0.06 * n, 0.06 * n, 0.94 * n, 0.94 * n), outline=255, width=w)
    d.line([(0.5 * n, 0.26 * n), (0.5 * n, 0.52 * n), (0.7 * n, 0.64 * n)], fill=255, width=w, joint='curve')


def main_card():
    w, h = MAIN
    img = Image.new('RGBA', MAIN)
    px = img.load()
    cx, cy = w / 2, h / 2
    for y in range(h):
        for x in range(w):
            t = y / (h - 1)
            base = [round(40 + (26 - 40) * t), round(33 + (24 - 33) * t), round(22 + (30 - 22) * t)]
            d = min(1.0, ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 / (w * 0.55))
            glow = (1 - d) ** 2 * 0.55
            gold = (255, 190, 60)
            px[x, y] = tuple(round(base[i] + (gold[i] - base[i]) * glow) for i in range(3)) + (255,)
    edge = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(edge).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), MAIN_RADIUS * SS, outline=255, width=SS)
    img = Image.composite(Image.new('RGBA', MAIN, (255, 203, 5, 255)), img, edge.resize(MAIN, Image.LANCZOS))
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), MAIN_RADIUS * SS, fill=255)
    img.putalpha(mask.resize(MAIN, Image.LANCZOS))
    img.save(os.path.join(OUT, 'main_card.png'))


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
    gold = (245, 176, 40, 255)
    ribbon = (214, 52, 52, 255)
    c.rrect(1.0, 6.0, 15.0, 15.0, 1.6, edge)
    c.rrect(2.0, 7.0, 14.0, 14.0, 1.0, gold)
    c.rrect(0.6, 4.4, 15.4, 8.2, 1.2, edge)
    c.rrect(1.4, 5.2, 14.6, 7.4, 0.8, (255, 214, 92, 255))
    c.rect(7.0, 5.2, 9.0, 14.0, ribbon)
    c.circle(5.6, 3.4, 2.0, outline=ribbon, width=1.3)
    c.circle(10.4, 3.4, 2.0, outline=ribbon, width=1.3)
    c.result().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'donategoal.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    banner()
    main_card()
    save_mask('icon_clock', ICON, clock)
    save_mask('icon_check', ICON, check)
    resized(os.path.join(ASSETS, 'coin.png'), COIN).save(os.path.join(OUT, 'coin.png'))
    for name, stops in GOLD_STATES.items():
        button(name + '_claim', stops, CLAIM)
    button('button_disabled_claim', DISABLED, CLAIM)
    topbutton()


if __name__ == '__main__':
    main()
