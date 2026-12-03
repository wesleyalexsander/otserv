# Gera as imagens do Battle Pass (modules/game_battlepass) em data/images/game/battlepass:
#   season.png       arte da temporada no banner do topo (recorte horizontal de SEASON_ART), com a esquerda e a
#                    direita escurecendo na cor do card para os textos e o nível por cima
#   hex.png / hex_big.png / hex_small.png  hexágono (6 pontas) branco dos níveis da trilha, do selo do banner e do
#                    título das missões da temporada (cor no image-color); o hex.png fica HEX_BORDER px para dentro
#   hex_frame.png    hexágono cheio na cor do fundo (CARD_BG), atrás do hex.png: vira a borda e corta a linha
#   icon_lock.png / icon_check.png / icon_clock.png  ícones brancos (cor no image-color)
#   icon_clock_big.png  o relógio em SWORD px, para o título das missões diárias (ampliar o de 14px marca um quadrado)
#   icon_sword.png / icon_ball.png / icon_egg.png  ícones das missões (matar, capturar, abrir eggs)
#   icon_gift.png    presente (botão de dar o Passe Premium para outro personagem)
#   icon_search.png  lupa do campo de busca da aba Missões
#   panel_selected.png  painel em destaque com contorno amarelo de 1px (o do Egg Banner tem 2px e pesa)
#   card_gold.png / card_silver.png  fundo dourado (Premium) e prateado (Grátis) dos cards dos passes, no tamanho
#                    exato do card (CARD)
#   sweep_00..NN.png quadros do light sweep do card dourado: cada um do tamanho do card, com a faixa diagonal numa
#                    posição e já recortado no formato dele (o client só troca o quadro; nada sai do card)
#   scroll_track.png / scroll_slider.png  barra de rolagem vertical das missões: cor sólida e cantos redondos.
#                    O OTCv8 repete o miolo com image-border; a barra de progresso (degradê) repetida vira faixas
#   ball_free.png / ball_premium.png  pokébolas dos cards dos passes (Poké Ball e Premier Ball do Egg Banner)
#   ball_free_small.png / ball_premium_small.png  as mesmas em BALL_SMALL px (modal de comprar níveis)
#   bar_done.png     barra de progresso verde (#4ec9a0, a cor do "Completa") das missões completas: a
#                    images/game/gacha/bar_rare com o degradê trocado para verde, mesmo formato e image-border
#   coin.png / coin_medium.png / coin_small.png  moeda pkmd para recompensas, total do modal e chips
#   button_blue*.png / button_gold*.png / button_disabled.png  botões no tamanho exato (BUTTON): degradê
#                    esticado com image-border mostra um degrau; os *_wide.png são o Confirmar dos modais (BUTTON_WIDE)
#                    esticado com image-border mostra um degrau
# e o botão do menu do topo (data/images/topbuttons/battlepass.png).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_battlepass.py
import math
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
ASSETS = os.path.join(os.path.dirname(__file__), 'assets')
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'battlepass')
EGG = os.path.join(ROOT, 'data', 'images', 'game', 'eggbanner')
SS = 8

SEASON = (900, 150)  # banner no battlepass.otui
SEASON_ART = 'mew.png'  # troque pela arte da temporada (assets/); o recorte segue SEASON_CENTER
SEASON_CENTER = 260  # y do centro do recorte na arte original
CARD_BG = (22, 25, 35)  # miolo de images/game/gacha/card

HEX = 44
HEX_BORDER = 3
HEX_SMALL = 18
HEX_BIG = 46
ICON = 14
SWORD = 18
BALL = 64
BALL_SMALL = 18
COIN = 32
COIN_SMALL = 16
COIN_MEDIUM = 20
TOP = 16

BUTTON = (88, 26)
CARD = (128, 160)  # BpPassCard no battlepass.otui
CARD_RADIUS = 8
SWEEP_FRAMES = 18  # SWEEP_FRAMES no battlepass.lua
SWEEP_WIDTH = 34  # meia largura da faixa
SWEEP_ANGLE = 18  # graus de inclinação
BUTTON_WIDE = (360, 36)
# larguras extras do botão azul nos cards dos passes: Comprar ao lado do presente (76) e Coletar tudo (108,
# a largura do Comprar + presente)
BUTTON_CARD_WIDTHS = (76, 108)
BUTTON_RADIUS = 6
# topo, meio e base de cada estado (as cores dos botões do gacha)
BUTTON_STATES = {
    'button_blue': ((96, 170, 255), (58, 132, 240), (40, 104, 214)),
    'button_blue_hover': ((122, 188, 255), (76, 150, 250), (52, 120, 232)),
    'button_blue_down': ((70, 136, 220), (46, 108, 204), (32, 86, 180)),
    'button_gold': ((254, 208, 99), (237, 163, 43), (221, 131, 22)),
    'button_gold_hover': ((254, 227, 105), (250, 182, 48), (246, 146, 25)),
    'button_gold_down': ((222, 182, 91), (201, 138, 36), (188, 111, 19)),
    'button_disabled': ((101, 105, 115), (61, 65, 75), (55, 58, 67)),
}


def save_mask(name, size, draw):
    img = Image.new('L', (size * SS, size * SS), 0)
    draw(ImageDraw.Draw(img), size * SS)
    out = Image.new('RGBA', (size, size), (255, 255, 255, 0))
    out.putalpha(img.resize((size, size), Image.LANCZOS))
    out.save(os.path.join(OUT, name + '.png'))


def season():
    art = Image.open(os.path.join(ASSETS, SEASON_ART)).convert('RGB')
    w, h = SEASON
    crop_h = round(art.width * h / w)
    top = max(0, min(art.height - crop_h, SEASON_CENTER - crop_h // 2))
    art = art.crop((0, top, art.width, top + crop_h)).resize(SEASON, Image.LANCZOS)
    bg = Image.new('RGB', SEASON, CARD_BG)
    shade = Image.new('L', SEASON, 0)
    for x in range(w):
        t = x / (w - 1)
        left = max(0.0, 1 - t / 0.45) * 0.88
        right = max(0.0, (t - 0.68) / 0.32) * 0.8
        shade.paste(int(255 * max(left, right)), (x, 0, x + 1, h))
    Image.composite(bg, art, shade).save(os.path.join(OUT, 'season.png'))


def hexagon(d, n, inset=0.0):
    # hexágono com ponta em cima e embaixo, cantos levemente arredondados pelo supersampling
    c, r = n / 2, n * 0.48 - inset
    pts = [(c + r * math.cos(math.radians(a)), c + r * math.sin(math.radians(a))) for a in range(-90, 270, 60)]
    d.polygon(pts, fill=255)


def lock(d, n):
    d.rounded_rectangle((0.18 * n, 0.44 * n, 0.82 * n, 0.94 * n), 0.1 * n, fill=255)
    d.arc((0.3 * n, 0.1 * n, 0.7 * n, 0.66 * n), 180, 360, fill=255, width=int(0.12 * n))
    d.line((0.3 * n + 0.06 * n, 0.38 * n, 0.3 * n + 0.06 * n, 0.46 * n), fill=255, width=int(0.12 * n))
    d.line((0.7 * n - 0.06 * n, 0.38 * n, 0.7 * n - 0.06 * n, 0.46 * n), fill=255, width=int(0.12 * n))


def check(d, n):
    d.line([(0.18 * n, 0.52 * n), (0.42 * n, 0.76 * n), (0.84 * n, 0.26 * n)], fill=255, width=int(0.16 * n),
           joint='curve')


def clock(d, n):
    w = int(0.11 * n)
    d.ellipse((0.06 * n, 0.06 * n, 0.94 * n, 0.94 * n), outline=255, width=w)
    d.line([(0.5 * n, 0.26 * n), (0.5 * n, 0.52 * n), (0.7 * n, 0.64 * n)], fill=255, width=w, joint='curve')


def sword(d, n):
    w = int(0.12 * n)
    d.line([(0.22 * n, 0.78 * n), (0.86 * n, 0.14 * n)], fill=255, width=w)
    d.line([(0.14 * n, 0.58 * n), (0.42 * n, 0.86 * n)], fill=255, width=w)
    d.line([(0.1 * n, 0.9 * n), (0.26 * n, 0.74 * n)], fill=255, width=w)


def ball(d, n):
    w = int(0.11 * n)
    d.ellipse((0.06 * n, 0.06 * n, 0.94 * n, 0.94 * n), outline=255, width=w)
    d.line([(0.06 * n, 0.5 * n), (0.94 * n, 0.5 * n)], fill=255, width=w)
    d.ellipse((0.36 * n, 0.36 * n, 0.64 * n, 0.64 * n), fill=255)
    d.ellipse((0.44 * n, 0.44 * n, 0.56 * n, 0.56 * n), fill=0)


def egg(d, n):
    d.ellipse((0.2 * n, 0.06 * n, 0.8 * n, 0.94 * n), fill=255)


def gift(d, n):
    d.rectangle((0.12 * n, 0.4 * n, 0.88 * n, 0.56 * n), fill=255)
    d.rectangle((0.18 * n, 0.6 * n, 0.82 * n, 0.92 * n), fill=255)
    d.rectangle((0.44 * n, 0.4 * n, 0.56 * n, 0.92 * n), fill=0)
    w = int(0.1 * n)
    d.ellipse((0.22 * n, 0.1 * n, 0.5 * n, 0.4 * n), outline=255, width=w)
    d.ellipse((0.5 * n, 0.1 * n, 0.78 * n, 0.4 * n), outline=255, width=w)


# (topo, base, brilho, borda) de cada card
CARD_COLORS = {
    'card_gold': ((255, 216, 96), (234, 156, 28), (255, 246, 210), (255, 240, 180)),
    'card_silver': ((236, 240, 246), (150, 160, 176), (255, 255, 255), (246, 248, 252)),
}


def card(name):
    w, h = CARD
    top, bottom, shine, edge = CARD_COLORS[name]
    img = Image.new('RGBA', CARD)
    for y in range(h):
        t = y / (h - 1)
        img.paste(tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,), (0, y, w, y + 1))
    # brilho suave no terço de cima
    glow = Image.new('L', CARD, 0)
    for y in range(h // 3):
        glow.paste(int(70 * (1 - y / (h / 3))), (0, y, w, y + 1))
    img = Image.composite(Image.new('RGBA', CARD, shine + (255,)), img, glow)
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), CARD_RADIUS * SS, fill=255)
    border = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(border).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), CARD_RADIUS * SS, outline=255, width=SS)
    border = border.resize(CARD, Image.LANCZOS)
    img = Image.composite(Image.new('RGBA', CARD, edge + (255,)), img, border)
    img.putalpha(mask.resize(CARD, Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def sweep_frames():
    w, h = CARD
    shape = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(shape).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), CARD_RADIUS * SS, fill=255)
    shape = shape.resize(CARD, Image.LANCZOS)
    slope = math.tan(math.radians(SWEEP_ANGLE))
    skew = h / 2 * slope
    start, end = -SWEEP_WIDTH - skew, w + SWEEP_WIDTH + skew
    for f in range(SWEEP_FRAMES):
        cx = start + (end - start) * f / (SWEEP_FRAMES - 1)
        band = Image.new('L', CARD, 0)
        px = band.load()
        for y in range(h):
            for x in range(w):
                d = abs((x - cx) + (y - h / 2) * slope) / SWEEP_WIDTH
                if d < 1:
                    px[x, y] = int(150 * (1 - d) ** 1.6)
        alpha = Image.composite(band, Image.new('L', CARD, 0), shape)
        out = Image.new('RGBA', CARD, (255, 255, 255, 0))
        out.putalpha(alpha)
        out.save(os.path.join(OUT, 'sweep_%02d.png' % f))


def scroll_piece(name, color, w=6, h=16):
    mask = Image.new('L', (w * SS, h * SS), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w * SS - 1, h * SS - 1), (w // 2) * SS, fill=255)
    img = Image.new('RGBA', (w, h), color + (255,))
    img.putalpha(mask.resize((w, h), Image.LANCZOS))
    img.save(os.path.join(OUT, name + '.png'))


def search(d, n):
    w = int(0.13 * n)
    d.ellipse((0.08 * n, 0.08 * n, 0.66 * n, 0.66 * n), outline=255, width=w)
    d.line([(0.58 * n, 0.58 * n), (0.9 * n, 0.9 * n)], fill=255, width=w)


def panel_selected():
    c = Canvas(32, 32, SS)
    c.frame(0, 0, 32, 32, 8, (29, 34, 50, 255), (255, 203, 5, 255), 1)
    c.result().save(os.path.join(OUT, 'panel_selected.png'))


def resized(path, size):
    return Image.open(path).convert('RGBA').resize((size, size), Image.LANCZOS)


def button(name, stops, size=BUTTON):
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


def bar_done():
    """bar_rare (azul) recolorida para o verde do texto "Completa", mantendo o degradê e o formato."""
    src = Image.open(os.path.join(ROOT, 'data', 'images', 'game', 'gacha', 'bar_rare.png')).convert('RGBA')
    mid = src.getpixel((src.width // 2, src.height // 2))
    green = (0x4e, 0xc9, 0xa0)
    out = Image.new('RGBA', src.size)
    for y in range(src.height):
        for x in range(src.width):
            r, g, b, a = src.getpixel((x, y))
            out.putpixel((x, y), tuple(min(255, round(v * green[i] / mid[i])) for i, v in enumerate((r, g, b))) + (a,))
    out.save(os.path.join(OUT, 'bar_done.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    season()
    save_mask('hex', HEX, lambda d, n: hexagon(d, n, HEX_BORDER * SS))
    save_mask('hex_frame', HEX, hexagon)
    frame = Image.open(os.path.join(OUT, 'hex_frame.png'))
    solid = Image.new('RGBA', frame.size, CARD_BG + (255,))
    solid.putalpha(frame.getchannel('A'))
    solid.save(os.path.join(OUT, 'hex_frame.png'))
    save_mask('hex_big', HEX_BIG, hexagon)
    save_mask('hex_small', HEX_SMALL, hexagon)
    save_mask('icon_lock', ICON, lock)
    save_mask('icon_check', ICON, check)
    save_mask('icon_clock', ICON, clock)
    save_mask('icon_clock_big', SWORD, clock)
    save_mask('icon_sword', SWORD, sword)
    save_mask('icon_ball', SWORD, ball)
    save_mask('icon_egg', SWORD, egg)
    save_mask('icon_gift', ICON + 2, gift)
    save_mask('icon_search', ICON, search)
    panel_selected()
    bar_done()
    scroll_piece('scroll_track', (35, 40, 56))
    scroll_piece('scroll_slider', (74, 163, 255))
    card('card_gold')
    card('card_silver')
    sweep_frames()
    resized(os.path.join(EGG, 'ball_poke.png'), BALL).save(os.path.join(OUT, 'ball_free.png'))
    resized(os.path.join(EGG, 'ball_premier.png'), BALL).save(os.path.join(OUT, 'ball_premium.png'))
    resized(os.path.join(EGG, 'ball_poke.png'), BALL_SMALL).save(os.path.join(OUT, 'ball_free_small.png'))
    resized(os.path.join(EGG, 'ball_premier.png'), BALL_SMALL).save(os.path.join(OUT, 'ball_premium_small.png'))
    coin = os.path.join(ASSETS, 'pkmdcoin.png')
    resized(coin, COIN).save(os.path.join(OUT, 'coin.png'))
    resized(coin, COIN_SMALL).save(os.path.join(OUT, 'coin_small.png'))
    resized(coin, COIN_MEDIUM).save(os.path.join(OUT, 'coin_medium.png'))
    for name, stops in BUTTON_STATES.items():
        button(name, stops)
        if name.startswith('button_gold') or name == 'button_disabled':
            button(name + '_wide', stops, BUTTON_WIDE)
        if name.startswith('button_blue') or name == 'button_disabled':
            for width in BUTTON_CARD_WIDTHS:
                button('%s_%d' % (name, width), stops, (width, BUTTON[1]))
    resized(os.path.join(EGG, 'ball_premier.png'), TOP).save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'battlepass.png'))


if __name__ == '__main__':
    main()
