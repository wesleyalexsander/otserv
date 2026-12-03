# Gera as imagens do Egg Banner (modules/game_eggbanner) em data/images/game/eggbanner e o botão do menu.
#   ball_<tipo>.png  pokébolas 96x96 (bola de 64 no centro). Tipos: poke, great, ultra, master, premier
#                    Na revelação elas não abrem: some num brilho (glow.png) feito no Lua
#   egg.png / egg_crack.png                egg do quadro de chocar (rachado logo antes de abrir)
#   rays.png   raios brancos (cor pelo image-color), giram atrás do egg
#   glow.png   brilho redondo branco e suave (cor pelo image-color)
#   clock.png  relógio voltando no tempo do Celebi
#   fade.png   degradê horizontal branco -> transparente: com image-color faz a segunda cor da arte do banner
#   round.png  retângulo branco com cantos arredondados como os da janela (9-slice, cor pelo image-color):
#              fundo da tela de giro, escurecimento dos modais, flash e tinta do Celebi
#   corners.png  cantos brancos com o miolo arredondado vazado (9-slice, cor pelo image-color = cor do fundo):
#                arredonda a arte do banner, que é desenhada com background-color
#   frame_<raridade>_<L>x<A>.png  molduras de raridade do gacha (images/game/gacha/frame_*) já no tamanho de uso.
#                O OTCv8 repete (não estica) o miolo de imagens com image-border, e o degradê das molduras
#                virava faixas; por isso cada tamanho tem a sua imagem e o widget não usa image-border
#   sweep.png  faixa de luz inclinada que passa pela arte do banner (light sweep)
#   shade.png  degradê vertical transparente -> preto: deixa o texto legível em cima da arte
#   egg_icon.png / star_icon.png  ícones de 16px (eggs na mochila e pontos)
#   switch_on.png / switch_off.png  chave do giro rápido
#   ../../topbuttons/eggbanner.png  botão do menu do topo
#
# Uso (na raiz do client):  python tools/modern-ui/generate_eggbanner.py
import math
import os
import sys

from PIL import Image, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'eggbanner')
SS = 8
# imagens que o client estica: acima de 512px o atlas de texturas do OTCv8 não guarda a imagem. Dentro do
# atlas ela fica colada em outras sem margem e, esticada, o filtro puxa 1px da vizinha (linha na borda)
BIG = 520

INK = (26, 28, 34, 255)
# pokébolas: recortadas da folha da Bulbapedia (assets/pokeballs.png, origem:
# https://archives.bulbagarden.net/media/upload/3/3e/Pok%C3%A9_Balls.png), células de 160px: (coluna, linha)
SHEET = os.path.join(os.path.dirname(__file__), 'assets', 'pokeballs.png')
CELL = 160
BALLS = {'poke': (0, 0), 'great': (1, 0), 'ultra': (2, 0), 'master': (3, 0), 'premier': (3, 2)}
BALL = 64  # diâmetro da bola dentro da imagem de 96


def hexa(h, a=255):
    h = h.lstrip('#')
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


def ball_sprite(kind):
    """Bola recortada num quadrado em volta dela, em BALL * SS."""
    col, row = BALLS[kind]
    cell = Image.open(SHEET).convert('RGBA').crop((col * CELL, row * CELL, col * CELL + CELL, row * CELL + CELL))
    x0, y0, x1, y1 = cell.getbbox()
    side = max(x1 - x0, y1 - y0)
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    box = (round(cx - side / 2), round(cy - side / 2), round(cx + side / 2), round(cy + side / 2))
    return cell.crop(box).resize((BALL * SS, BALL * SS), Image.LANCZOS)


def ball(kind):
    sprite = ball_sprite(kind)
    canvas = Image.new('RGBA', (96 * SS, 96 * SS), (0, 0, 0, 0))
    canvas.alpha_composite(sprite, (16 * SS, 16 * SS))
    canvas.resize((96, 96), Image.LANCZOS).save(os.path.join(OUT, f'ball_{kind}.png'))


def egg(cracked):
    w, h = 120, 150
    c = Canvas(w, h, SS)
    # contorno de ovo: mais estreito em cima
    pts = []
    for i in range(200):
        t = i / 200 * 2 * math.pi
        x = math.sin(t)
        y = -math.cos(t)
        squeeze = 0.78 + 0.22 * (y + 1) / 2  # base mais larga
        pts.append((60 + x * 52 * squeeze, 80 + y * (68 if y < 0 else 62)))
    c.poly(pts, (217, 195, 143, 255))
    inner = [(60 + (x - 60) * 0.965, 80 + (y - 80) * 0.97) for x, y in pts]
    c.poly(inner, (246, 236, 210, 255))
    c.ellipse(80, 108, 11, 9, (255, 59, 120, 80))
    c.ellipse(36, 122, 8, 7, (255, 176, 32, 110))
    c.ellipse(76, 42, 7, 6, (255, 176, 32, 110))
    c.ellipse(40, 46, 8, 18, (255, 255, 255, 150))
    if cracked:
        c.line([(18, 76), (34, 88), (46, 72), (60, 90), (74, 74), (90, 86), (104, 80)], 3.2, (122, 90, 32, 255), caps=True)
        c.line([(46, 72), (44, 60)], 2.4, (122, 90, 32, 255))
        c.line([(74, 74), (80, 64)], 2.4, (122, 90, 32, 255))
    c.result().save(os.path.join(OUT, 'egg_crack.png' if cracked else 'egg.png'))


def rays(size=BIG + 80, count=16):
    c = Canvas(size, size, 2)
    r = size / 2
    for i in range(count):
        a = i * 2 * math.pi / count
        w = math.pi / 42
        c.poly([(r, r), (r + math.cos(a - w) * r, r + math.sin(a - w) * r),
                (r + math.cos(a + w) * r, r + math.sin(a + w) * r)], (255, 255, 255, 255))
    img = c.result()
    # some nas pontas
    radial = Image.radial_gradient('L').resize((size, size))  # 0 no centro, 255 na borda
    fade = radial.point(lambda v: int(max(0, 255 - v * 1.3)))  # some antes da borda
    img.putalpha(Image.composite(img.getchannel('A'), Image.new('L', img.size, 0), fade))
    img.save(os.path.join(OUT, 'rays.png'))


def glow(size=BIG):
    radial = Image.radial_gradient('L').resize((size, size))
    alpha = radial.point(lambda v: int(max(0, 1 - v / 255 * 1.4) ** 2 * 255))
    img = Image.new('RGBA', (size, size), (255, 255, 255, 0))
    img.putalpha(alpha)
    img.save(os.path.join(OUT, 'glow.png'))


def clock(size=256):
    green = hexa('#7cf0a0')
    c = Canvas(size, size, 4)
    m = size / 2
    for r, w, a in ((118, 2, 70), (92, 3, 120), (64, 2, 180)):
        c.ring(m, m, r, w, (green[0], green[1], green[2], a))
    c.line([(m, m), (m, m - 48)], 6, WHITE)
    c.line([(m, m), (m + 34, m + 18)], 5, WHITE)
    c.circle(m, m, 7, WHITE)
    # seta anti-horária
    c.arc(m, m, 104, 300, 25 + 360, 7, green)
    tip = (m + 104 * math.cos(math.radians(300)), m + 104 * math.sin(math.radians(300)))
    c.line([(tip[0] - 16, tip[1] - 6), tip, (tip[0] - 2, tip[1] + 18)], 7, green)
    c.result().resize((BIG, BIG), Image.LANCZOS).save(os.path.join(OUT, 'clock.png'))


def gradients():
    fade = Image.new('RGBA', (BIG, 16), (255, 255, 255, 0))
    fade.putalpha(Image.linear_gradient('L').rotate(90, expand=True).resize((BIG, 16)))
    fade.save(os.path.join(OUT, 'fade.png'))
    shade = Image.new('RGBA', (16, BIG), (0, 0, 0, 0))
    shade.putalpha(Image.linear_gradient('L').resize((16, BIG)).point(lambda v: int(v * 0.75)))
    shade.save(os.path.join(OUT, 'shade.png'))


def egg_icon(size, path):
    c = Canvas(size, size, 16)
    s = size / 16
    c.ellipse(8 * s, 8.8 * s, 5.6 * s, 6.8 * s, (241, 230, 200, 255))
    c.ellipse(8 * s, 6.2 * s, 4.3 * s, 4.4 * s, (241, 230, 200, 255))
    c.line([(4.4 * s, 9.6 * s), (6.2 * s, 11.2 * s), (8 * s, 9.6 * s), (9.8 * s, 11.2 * s), (11.6 * s, 9.6 * s)],
           1.1 * s, (255, 176, 32, 255))
    c.result().save(path)


def star_icon(size=16):
    c = Canvas(size, size, 16)
    cx, cy, ro, ri = 8, 8.4, 7.4, 3.1
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        r = ro if i % 2 == 0 else ri
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    c.poly(pts, hexa('#ffcb05'))
    c.result().save(os.path.join(OUT, 'star_icon.png'))


GACHA = os.path.join(ROOT, 'data', 'images', 'game', 'gacha')
FRAME_SIZES = [(84, 96), (160, 168), (120, 140), (72, 72)]  # pool, loja, mítico, melhor tirada


def nine_slice(src, w, h, b):
    """Estica uma imagem 9-slice: cantos fixos, bordas e miolo esticados."""
    W, H = src.size
    out = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    cols = [(0, b, 0, b), (b, W - b, b, w - b), (W - b, W, w - b, w)]
    rows = [(0, b, 0, b), (b, H - b, b, h - b), (H - b, H, h - b, h)]
    for sx0, sx1, dx0, dx1 in cols:
        for sy0, sy1, dy0, dy1 in rows:
            out.paste(src.crop((sx0, sy0, sx1, sy1)).resize((dx1 - dx0, dy1 - dy0), Image.BICUBIC), (dx0, dy0))
    return out


def frames():
    for rarity in ('common', 'rare', 'epic', 'legendary', 'mythic', 'empty'):
        src = Image.open(os.path.join(GACHA, f'frame_{rarity}.png')).convert('RGBA')
        for w, h in FRAME_SIZES:
            nine_slice(src, w, h, 12).save(os.path.join(OUT, f'frame_{rarity}_{w}x{h}.png'))


def round_fill(size=32, r=7):
    c = Canvas(size, size, SS)
    c.rrect(0, 0, size, size, r, WHITE)
    c.result().save(os.path.join(OUT, 'round.png'))


def corners(size=32, r=8):
    inside = Image.new('L', (size * SS, size * SS), 0)
    ImageDraw.Draw(inside).rounded_rectangle([0, 0, size * SS - 1, size * SS - 1], radius=r * SS, fill=255)
    inside = inside.resize((size, size), Image.LANCZOS)
    img = Image.new('RGBA', (size, size), (255, 255, 255, 255))
    img.putalpha(inside.point(lambda v: 255 - v))
    img.save(os.path.join(OUT, 'corners.png'))


def sweep(w=140, h=200, slant=50):
    """Faixa de luz inclinada (paralelogramo) mais forte no meio; passa por cima da arte do banner."""
    band = Image.new('L', (w, 1), 0)
    for x in range(w):
        t = abs(x - w / 2) / (w / 2)
        band.putpixel((x, 0), int(max(0, 1 - t) ** 1.6 * 110))
    img = Image.new('RGBA', (w + slant, h), (255, 255, 255, 0))
    alpha = Image.new('L', img.size, 0)
    for y in range(h):
        alpha.paste(band.resize((w, 1)), (round(slant * (1 - y / (h - 1))), y))
    img.putalpha(alpha)
    img.save(os.path.join(OUT, 'sweep.png'))


def switch(on):
    c = Canvas(38, 22, SS)
    c.rrect(0, 0, 38, 22, 11, hexa('#3466d6') if on else hexa('#373d4a'))
    c.circle(27 if on else 11, 11, 8, WHITE if on else hexa('#aab1c2'))
    c.result().save(os.path.join(OUT, 'switch_on.png' if on else 'switch_off.png'))


def panel(name, fill, border, bw=1, r=8, size=32):
    """Painel 9-slice (image-border = r)."""
    c = Canvas(size, size, SS)
    c.frame(0, 0, size, size, r, fill, border, bw)
    c.result().save(os.path.join(OUT, name + '.png'))


def icon_info(size=16):
    c = Canvas(size, size, 16)
    color = hexa('#aab1c2')
    c.ring(8, 8, 6.4, 1.5, color)
    c.line([(8, 7.3), (8, 11.2)], 1.6, color)
    c.circle(8, 4.9, 1.0, color)
    c.result().save(os.path.join(OUT, 'icon_info.png'))


def icon_close(size=16):
    c = Canvas(size, size, 16)
    color = hexa('#aab1c2')
    c.line([(4, 4), (12, 12)], 1.8, color)
    c.line([(12, 4), (4, 12)], 1.8, color)
    c.result().save(os.path.join(OUT, 'icon_close.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    # painéis (fundo dos cards), cards de banner, chips do cabeçalho e botões de ícone
    panel('panel', hexa('#161923'), hexa('#2c3242'))
    panel('panel_hover', hexa('#1a1e2a'), hexa('#4e586c'))
    panel('panel_selected', hexa('#1d2232'), hexa('#ffcb05'), bw=2)
    panel('chip', hexa('#161923'), hexa('#2c3242'), r=12, size=26)
    panel('tag', WHITE, None, r=8, size=18)  # cor pelo image-color
    panel('iconbutton', hexa('#262b36'), hexa('#373d4a'))
    panel('iconbutton_hover', hexa('#2f3644'), hexa('#4e586c'))
    panel('modal', hexa('#1f2229'), hexa('#373d4a'), r=12)
    icon_info()
    icon_close()
    for kind in BALLS:
        ball(kind)
    egg(False)
    egg(True)
    rays()
    glow()
    clock()
    gradients()
    egg_icon(16, os.path.join(OUT, 'egg_icon.png'))
    egg_icon(16, os.path.join(ROOT, 'data', 'images', 'topbuttons', 'eggbanner.png'))
    star_icon()
    switch(True)
    switch(False)
    sweep()
    corners()
    round_fill()
    frames()


if __name__ == '__main__':
    main()
