# Gera os ícones do chat (modules/game_chat) em data/images/game/chat:
#   icon_*.png       ícones brancos de ICON px (cor no image-color): abas (setas), canais, ignorar, limpar, fechar aba,
#                    recolher/expandir a janela, seletor de emoji, chat ligado/desligado (WASD) e os modos de fala
#                    (sussurrar, falar, gritar), voltar ao padrão (icon_reset) e o canto de redimensionar
#                    (icon_grip, 12 px)
# Os emojis não são imagens: o client desenha da fonte colorida data/fonts/twemoji.ttf (src/framework/graphics/
# emojifont.cpp), e a lista com os códigos fica em modules/game_chat/emoji.lua.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_chat.py
import math
import os

from PIL import Image, ImageDraw

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'chat')
SS = 8

ICON = 14


def save_mask(name, size, draw):
    img = Image.new('L', (size * SS, size * SS), 0)
    draw(ImageDraw.Draw(img), size * SS)
    out = Image.new('RGBA', (size, size), (255, 255, 255, 0))
    out.putalpha(img.resize((size, size), Image.LANCZOS))
    out.save(os.path.join(OUT, name + '.png'))


def stroke(n):
    return max(1, int(0.12 * n))


def chevron(direction):
    def draw(d, n):
        w = stroke(n)
        if direction == 'left':
            pts = [(0.62 * n, 0.2 * n), (0.34 * n, 0.5 * n), (0.62 * n, 0.8 * n)]
        elif direction == 'right':
            pts = [(0.38 * n, 0.2 * n), (0.66 * n, 0.5 * n), (0.38 * n, 0.8 * n)]
        elif direction == 'up':
            pts = [(0.2 * n, 0.62 * n), (0.5 * n, 0.34 * n), (0.8 * n, 0.62 * n)]
        else:
            pts = [(0.2 * n, 0.38 * n), (0.5 * n, 0.66 * n), (0.8 * n, 0.38 * n)]
        d.line(pts, fill=255, width=w, joint='curve')
    return draw


def bubble(d, n, box=(0.08, 0.12, 0.92, 0.72), fill=False):
    x0, y0, x1, y1 = (v * n for v in box)
    w = stroke(n)
    if fill:
        d.rounded_rectangle((x0, y0, x1, y1), 0.2 * n, fill=255)
        d.polygon([(x0 + 0.18 * n, y1 - 2), (x0 + 0.18 * n, y1 + 0.2 * n), (x0 + 0.42 * n, y1 - 2)], fill=255)
    else:
        d.rounded_rectangle((x0, y0, x1, y1), 0.2 * n, outline=255, width=w)
        d.polygon([(x0 + 0.18 * n, y1 - w), (x0 + 0.18 * n, y1 + 0.2 * n), (x0 + 0.42 * n, y1 - w)], fill=255)


def channels(d, n):
    bubble(d, n)
    w = stroke(n)
    d.line([(0.5 * n, 0.27 * n), (0.5 * n, 0.57 * n)], fill=255, width=w)
    d.line([(0.35 * n, 0.42 * n), (0.65 * n, 0.42 * n)], fill=255, width=w)


def ignore(d, n):
    w = stroke(n)
    d.ellipse((0.1 * n, 0.1 * n, 0.9 * n, 0.9 * n), outline=255, width=w)
    d.line([(0.24 * n, 0.76 * n), (0.76 * n, 0.24 * n)], fill=255, width=w)


def clear(d, n):
    w = stroke(n)
    d.line([(0.14 * n, 0.24 * n), (0.86 * n, 0.24 * n)], fill=255, width=w)
    d.line([(0.38 * n, 0.12 * n), (0.62 * n, 0.12 * n)], fill=255, width=w)
    d.rounded_rectangle((0.24 * n, 0.32 * n, 0.76 * n, 0.9 * n), 0.08 * n, outline=255, width=w)
    d.line([(0.42 * n, 0.44 * n), (0.42 * n, 0.78 * n)], fill=255, width=max(1, w // 2 + 2))
    d.line([(0.58 * n, 0.44 * n), (0.58 * n, 0.78 * n)], fill=255, width=max(1, w // 2 + 2))


def close(d, n):
    w = stroke(n)
    d.line([(0.22 * n, 0.22 * n), (0.78 * n, 0.78 * n)], fill=255, width=w)
    d.line([(0.78 * n, 0.22 * n), (0.22 * n, 0.78 * n)], fill=255, width=w)


def emoji(d, n):
    w = stroke(n)
    d.ellipse((0.08 * n, 0.08 * n, 0.92 * n, 0.92 * n), outline=255, width=w)
    r = 0.07 * n
    for x in (0.36, 0.64):
        d.ellipse((x * n - r, 0.38 * n - r, x * n + r, 0.38 * n + r), fill=255)
    d.arc((0.28 * n, 0.36 * n, 0.72 * n, 0.74 * n), 20, 160, fill=255, width=w)


def chat_on(d, n):
    bubble(d, n, fill=True)


def chat_off(d, n):
    # teclado: o chat está desligado e as setas/WASD andam
    w = stroke(n)
    d.rounded_rectangle((0.06 * n, 0.24 * n, 0.94 * n, 0.8 * n), 0.12 * n, outline=255, width=w)
    k = 0.09 * n
    for row, y in enumerate((0.4, 0.56)):
        for col in range(4 if row == 0 else 3):
            x = 0.24 + col * 0.17 + (0.08 if row else 0)
            d.rectangle((x * n - k / 2, y * n - k / 2, x * n + k / 2, y * n + k / 2), fill=255)
    d.line([(0.3 * n, 0.7 * n), (0.7 * n, 0.7 * n)], fill=255, width=w)


def say_mode(level):
    def draw(d, n):
        bubble(d, n, box=(0.04, 0.14, 0.7, 0.66))
        w = stroke(n)
        for i in range(level):
            r = (0.22 + i * 0.14) * n
            cx, cy = 0.62 * n, 0.4 * n
            d.arc((cx - r, cy - r, cx + r, cy + r), -40, 40, fill=255, width=max(1, w - 2))
    return draw


def reset(d, n):
    # voltar ao padrao: a tela (moldura), a janela do chat encaixada no canto de baixo a esquerda e uma seta diagonal
    # levando ate ela
    w = stroke(n)
    d.rounded_rectangle((0.06 * n, 0.06 * n, 0.94 * n, 0.94 * n), 0.14 * n, outline=255, width=w)
    d.rounded_rectangle((0.2 * n, 0.52 * n, 0.52 * n, 0.8 * n), 0.06 * n, fill=255)
    d.line([(0.78 * n, 0.22 * n), (0.6 * n, 0.4 * n)], fill=255, width=w)
    d.polygon([(0.56 * n, 0.44 * n), (0.56 * n, 0.28 * n), (0.72 * n, 0.44 * n)], fill=255)


def grip(d, n):
    # canto de redimensionar: três pontos em diagonal
    r = 0.09 * n
    for x, y in ((0.78, 0.38), (0.78, 0.78), (0.38, 0.78)):
        d.ellipse((x * n - r, y * n - r, x * n + r, y * n + r), fill=255)


def main():
    os.makedirs(OUT, exist_ok=True)
    save_mask('icon_left', ICON, chevron('left'))
    save_mask('icon_right', ICON, chevron('right'))
    save_mask('icon_collapse', ICON, chevron('down'))
    save_mask('icon_expand', ICON, chevron('up'))
    save_mask('icon_channels', ICON, channels)
    save_mask('icon_ignore', ICON, ignore)
    save_mask('icon_clear', ICON, clear)
    save_mask('icon_close', ICON, close)
    save_mask('icon_emoji', ICON + 2, emoji)
    save_mask('icon_chat_on', ICON, chat_on)
    save_mask('icon_chat_off', ICON, chat_off)
    save_mask('icon_whisper', ICON, say_mode(0))
    save_mask('icon_say', ICON, say_mode(1))
    save_mask('icon_yell', ICON, say_mode(2))
    save_mask('icon_grip', 12, grip)
    save_mask('icon_reset', ICON, reset)


if __name__ == '__main__':
    main()
