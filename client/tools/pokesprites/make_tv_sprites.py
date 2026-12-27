"""Desenha os sprites do sistema de TV (32x32, quadros empilhados na vertical) usados pelo import_items.py:

  items/tv_camera.png  câmera de transmitir (2 quadros: luz REC piscando)
  items/tv_screen.png  televisão de assistir (4 quadros: barras de cor e chiado na tela)

Uso (na raiz do client):  python tools/pokesprites/make_tv_sprites.py
"""
import os
import random

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'items')
SIZE = 32
OUTLINE = (20, 22, 28, 255)


def outline(img):
    """Contorno escuro de 1 px em volta de tudo que é opaco (o estilo dos outros itens)."""
    px = img.load()
    out = img.copy()
    po = out.load()
    for y in range(SIZE):
        for x in range(SIZE):
            if px[x, y][3]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < SIZE and 0 <= ny < SIZE and px[nx, ny][3] and px[nx, ny] != OUTLINE:
                    po[x, y] = OUTLINE
                    break
    return out


def camera(led_on):
    img = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # visor e flash em cima do corpo
    d.rectangle((8, 8, 13, 11), fill=(58, 63, 76, 255))
    d.line((9, 8, 12, 8), fill=(96, 104, 122, 255))
    d.rectangle((18, 9, 24, 11), fill=(200, 208, 222, 255))
    d.line((19, 9, 23, 9), fill=(240, 244, 250, 255))
    # corpo
    d.rounded_rectangle((4, 11, 27, 26), radius=3, fill=(62, 68, 82, 255))
    d.line((6, 12, 25, 12), fill=(104, 112, 132, 255))
    d.line((5, 13, 5, 23), fill=(86, 94, 112, 255))
    d.line((6, 25, 25, 25), fill=(40, 44, 54, 255))
    # faixa de couro
    d.rectangle((5, 16, 26, 21), fill=(44, 48, 58, 255))
    # lente
    d.ellipse((7, 12, 21, 26), fill=(28, 31, 40, 255))
    d.ellipse((8, 13, 20, 25), fill=(112, 122, 142, 255))
    d.ellipse((10, 15, 18, 23), fill=(26, 40, 74, 255))
    d.ellipse((11, 16, 17, 22), fill=(40, 70, 130, 255))
    d.point((12, 17), fill=(220, 236, 255, 255))
    d.point((13, 17), fill=(160, 196, 245, 255))
    d.point((12, 18), fill=(160, 196, 245, 255))
    # luz REC
    led = (255, 60, 60, 255) if led_on else (110, 30, 34, 255)
    d.rectangle((23, 14, 24, 15), fill=led)
    if led_on:
        d.point((23, 14), fill=(255, 190, 190, 255))
    # botão
    d.rectangle((22, 18, 25, 20), fill=(30, 33, 42, 255))
    return outline(img)


def screen_bars(shift):
    colors = [(235, 235, 235), (240, 214, 60), (70, 210, 220), (80, 200, 90), (210, 70, 200), (225, 60, 60),
              (60, 80, 220)]
    cols = []
    for i in range(15):
        cols.append(colors[((i * len(colors)) // 15 + shift) % len(colors)])
    return cols


def tv(frame):
    img = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # antena
    d.line((15, 9, 10, 2), fill=(150, 156, 170, 255))
    d.line((16, 9, 22, 2), fill=(150, 156, 170, 255))
    d.point((10, 2), fill=(225, 60, 60, 255))
    d.point((22, 2), fill=(225, 60, 60, 255))
    d.rectangle((13, 8, 18, 9), fill=(70, 74, 86, 255))
    # pés
    d.rectangle((6, 27, 8, 29), fill=(56, 40, 30, 255))
    d.rectangle((23, 27, 25, 29), fill=(56, 40, 30, 255))
    # gabinete de madeira
    d.rounded_rectangle((2, 10, 29, 27), radius=3, fill=(128, 84, 54, 255))
    d.line((4, 11, 27, 11), fill=(176, 122, 82, 255))
    d.line((3, 12, 3, 24), fill=(150, 100, 66, 255))
    d.line((4, 26, 27, 26), fill=(92, 60, 40, 255))
    # moldura e tela
    d.rounded_rectangle((4, 12, 21, 25), radius=2, fill=(36, 38, 46, 255))
    rng = random.Random(frame * 97 + 13)
    sx0, sy0, sx1, sy1 = 6, 14, 19, 23
    if frame % 2 == 0:
        cols = screen_bars(frame // 2)
        for i, x in enumerate(range(sx0, sx1 + 1)):
            r, g, b = cols[i % len(cols)]
            d.line((x, sy0, x, sy1 - 2), fill=(r, g, b, 255))
        for x in range(sx0, sx1 + 1):
            v = 40 if (x // 2) % 2 else 200
            d.line((x, sy1 - 1, x, sy1), fill=(v, v, v + 10, 255))
    else:
        for y in range(sy0, sy1 + 1):
            for x in range(sx0, sx1 + 1):
                v = rng.randint(60, 235)
                d.point((x, y), fill=(v, v, min(255, v + 12), 255))
    # brilho do vidro
    d.point((sx0, sy0), fill=(255, 255, 255, 170))
    d.point((sx0 + 1, sy0), fill=(255, 255, 255, 120))
    d.point((sx0, sy0 + 1), fill=(255, 255, 255, 120))
    # painel com botões
    d.rectangle((23, 13, 27, 24), fill=(98, 64, 42, 255))
    d.ellipse((23, 14, 27, 18), fill=(44, 46, 54, 255))
    d.point((25, 15), fill=(170, 176, 190, 255))
    d.ellipse((23, 19, 27, 23), fill=(44, 46, 54, 255))
    d.point((24, 21), fill=(170, 176, 190, 255))
    d.point((25, 24), fill=(90, 230, 120, 255))
    return outline(img)


def stack(frames):
    sheet = Image.new('RGBA', (SIZE, SIZE * len(frames)), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        sheet.paste(f, (0, i * SIZE))
    return sheet


def main():
    os.makedirs(OUT, exist_ok=True)
    stack([camera(True), camera(False)]).save(os.path.join(OUT, 'tv_camera.png'))
    stack([tv(i) for i in range(4)]).save(os.path.join(OUT, 'tv_screen.png'))
    print('items/tv_camera.png e items/tv_screen.png gerados')


if __name__ == '__main__':
    main()
