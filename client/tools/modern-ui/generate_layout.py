# Monta um layout completo em layouts/<tema>/: imagens da UI, ícones do jogo (slots, combate, batalha),
# estilos recoloridos e fundo do login.
#
# Uso (na raiz do projeto):  python tools/modern-ui/generate_layout.py pirate
#                            python tools/modern-ui/generate_layout.py trainer
import math
import os
import random
import re
import subprocess
import sys

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(__file__)
sys.path.insert(0, HERE)
from themes import THEMES  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))


def styles(name, theme):
    src = os.path.join(ROOT, 'data', 'styles')
    dst = os.path.join(ROOT, 'layouts', name, 'styles')
    os.makedirs(dst, exist_ok=True)
    pattern = re.compile('|'.join(re.escape(k) for k in theme['styles']), re.I)
    for f in sorted(os.listdir(src)):
        if not f.endswith('.otui'):
            continue
        with open(os.path.join(src, f), encoding='utf-8', newline='') as fh:
            text = fh.read()
        out = pattern.sub(lambda m: theme['styles'][m.group(0).lower()], text)
        if out != text:
            with open(os.path.join(dst, f), 'w', encoding='utf-8', newline='') as fh:
                fh.write(out)
            print('styles/' + f)


def lerp(a, b, t):
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def gradient(w, h, top, bottom):
    img = Image.new('RGB', (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        d.line([(0, y), (w, y)], fill=lerp(top, bottom, y / (h - 1)))
    return img


def bg_pirate(w=1600, h=900):
    """Mar à noite: céu estrelado, lua com halo e ondas."""
    rnd = random.Random(7)
    horizon = int(h * 0.58)
    img = gradient(w, h, (9, 14, 28), (38, 48, 74))
    d = ImageDraw.Draw(img, 'RGBA')
    for _ in range(260):
        x, y = rnd.uniform(0, w), rnd.uniform(0, horizon * 0.9)
        r = rnd.choice([0.6, 0.8, 1.0, 1.4])
        d.ellipse([x - r, y - r, x + r, y + r], fill=(255, 246, 220, rnd.randint(90, 230)))
    mx, my = w * 0.72, h * 0.26
    glow = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([mx - 150, my - 150, mx + 150, my + 150], fill=(255, 226, 160, 70))
    img.paste(glow.filter(ImageFilter.GaussianBlur(60)), (0, 0), glow.filter(ImageFilter.GaussianBlur(60)))
    d.ellipse([mx - 46, my - 46, mx + 46, my + 46], fill=(250, 236, 200, 255))
    d.ellipse([mx - 30, my - 18, mx - 12, my], fill=(232, 214, 176, 255))
    d.ellipse([mx + 8, my + 10, mx + 22, my + 24], fill=(232, 214, 176, 255))
    # mar
    sea = gradient(w, h - horizon, (22, 38, 62), (6, 12, 22))
    img.paste(sea, (0, horizon))
    for i in range(70):
        y = horizon + 6 + (i ** 1.6) * 0.9
        if y >= h:
            break
        amp = 1.5 + i * 0.08
        alpha = max(20, 110 - i)
        pts = [(x, y + math.sin(x / (18 + i * 0.6) + i) * amp) for x in range(0, w + 8, 8)]
        d.line(pts, fill=(120, 150, 190, alpha), width=1)
    # reflexo da lua
    for k in range(40):
        y = horizon + 4 + k * 7
        half = 70 - k * 1.2
        if half <= 4 or y >= h:
            break
        d.line([(mx - half + rnd.uniform(-10, 10), y), (mx + half + rnd.uniform(-10, 10), y)],
               fill=(255, 230, 170, max(20, 140 - k * 3)), width=2)
    # vinheta
    vig = Image.new('L', (w, h), 0)
    ImageDraw.Draw(vig).ellipse([-w * 0.2, -h * 0.25, w * 1.2, h * 1.25], fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(120))
    return Image.composite(img, Image.new('RGB', (w, h), (4, 6, 10)), vig)


def bg_trainer(w=1600, h=900):
    """Campo ensolarado: céu, nuvens e colinas em camadas."""
    rnd = random.Random(3)
    img = gradient(w, h, (78, 172, 245), (196, 233, 255))
    d = ImageDraw.Draw(img, 'RGBA')
    sx, sy = w * 0.16, h * 0.18
    sun = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(sun).ellipse([sx - 160, sy - 160, sx + 160, sy + 160], fill=(255, 245, 190, 120))
    sun = sun.filter(ImageFilter.GaussianBlur(50))
    img.paste(sun, (0, 0), sun)
    d.ellipse([sx - 56, sy - 56, sx + 56, sy + 56], fill=(255, 240, 160, 255))
    clouds = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    cd = ImageDraw.Draw(clouds)
    for _ in range(9):
        cx, cy = rnd.uniform(0, w), rnd.uniform(h * 0.08, h * 0.42)
        s = rnd.uniform(0.6, 1.4)
        for _ in range(7):
            ox, oy, r = rnd.uniform(-90, 90) * s, rnd.uniform(-18, 14) * s, rnd.uniform(28, 52) * s
            cd.ellipse([cx + ox - r * 1.4, cy + oy - r, cx + ox + r * 1.4, cy + oy + r], fill=(255, 255, 255, 235))
    img.paste(clouds.filter(ImageFilter.GaussianBlur(2)), (0, 0), clouds.filter(ImageFilter.GaussianBlur(2)))
    layers = [
        (0.52, 60, 0.0040, (126, 196, 120)),
        (0.62, 45, 0.0060, (92, 172, 84)),
        (0.74, 38, 0.0080, (66, 148, 64)),
        (0.86, 30, 0.0110, (46, 120, 50)),
    ]
    for base, amp, freq, color in layers:
        ph = rnd.uniform(0, 6)
        pts = [(x, h * base + math.sin(x * freq + ph) * amp + math.sin(x * freq * 2.7 + ph) * amp * 0.3)
               for x in range(0, w + 10, 10)]
        d.polygon(pts + [(w, h), (0, h)], fill=color + (255,))
    # flores
    for _ in range(140):
        x, y = rnd.uniform(0, w), rnd.uniform(h * 0.8, h)
        c = rnd.choice([(255, 236, 120), (255, 255, 255), (255, 150, 160)])
        d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=c + (230,))
    return img


BACKGROUNDS = {'pirate': bg_pirate, 'trainer': bg_trainer}


def main():
    name = sys.argv[1]
    theme = THEMES[name]
    subprocess.run([sys.executable, os.path.join(HERE, 'generate_ui.py'), name], check=True, stdout=subprocess.DEVNULL)
    print('images/ui/*.png')
    subprocess.run([sys.executable, os.path.join(HERE, 'generate_game.py'), name], check=True, stdout=subprocess.DEVNULL)
    print('images/game/{slots,combatmodes,battle}/*.png')
    styles(name, theme)
    if name in BACKGROUNDS:
        BACKGROUNDS[name]().save(os.path.join(ROOT, 'layouts', name, 'images', 'background.png'))
        print('images/background.png')


if __name__ == '__main__':
    main()
