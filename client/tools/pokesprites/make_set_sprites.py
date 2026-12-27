"""Gera as sprites animadas (32x32, quadros empilhados na vertical) de um set desenhado numa folha 3x3 de peças sobre fundo
transparente (ou cinza), para o import_items.py colocar no .dat/.spr.

Cada peça é recortada da sua célula, o fundo (transparente ou cinza pouco saturado, ligado à borda da célula, e os bolsões cinza claros
de dentro, como o furo do anel) vira transparente, a peça é reduzida para caber em 32x32 (com paleta reduzida e
contorno escuro, para não borrar) e ganha a animação:
estrelas piscando uma depois da outra (nas gemas mais claras e nos brilhos do metal).

Uso (na raiz do client):  python tools/pokesprites/make_set_sprites.py
"""
import os
from collections import deque

import numpy as np
from PIL import Image, ImageEnhance, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
OUT_DIR = os.path.join(HERE, 'items')
SIZE = 32
FRAMES = 12

NAMES = ['helmet', 'armor', 'legs', 'boots', 'shield', 'backpack', 'sword', 'ring', 'amulet']  # ordem das células da folha, linha por linha
SETS = [{
    'sheet': os.path.join(OUT_DIR, name + '_sheet.png'),
    'cuts': [0, 340, 690, 1024],  # linhas e colunas que separam as células da folha
    'prefix': name + '_',
    'names': NAMES,
} for name in ('charizard', 'blastoise', 'venusaur')]


def label(mask):
    h, w = mask.shape
    lab = np.zeros((h, w), int)
    sizes = [0]
    for y in range(h):
        for x in range(w):
            if not mask[y, x] or lab[y, x]:
                continue
            n = len(sizes)
            lab[y, x] = n
            q, size = deque([(y, x)]), 0
            while q:
                cy, cx = q.popleft()
                size += 1
                for ny, nx in ((cy + 1, cx), (cy - 1, cx), (cy, cx + 1), (cy, cx - 1)):
                    if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not lab[ny, nx]:
                        lab[ny, nx] = n
                        q.append((ny, nx))
            sizes.append(size)
    return lab, sizes


def cut_piece(cell):
    alpha, cell = cell[..., 3], cell[..., :3]
    mx, mn = cell.max(2), cell.min(2)
    if (alpha < 128).mean() > 0.3:  # folha com fundo transparente: vale só o alpha (peças cinza, como metal, ficam)
        background = alpha < 128
    else:
        background = (mx - mn < 30) & (mx > 78) & (mx < 215)
    lab, sizes = label(background)
    border = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    remove = np.isin(lab, list(border))
    for i in range(1, len(sizes)):
        if i not in border and sizes[i] > 150 and cell[lab == i].mean() > 95:
            remove |= lab == i
    lab, sizes = label(~remove)
    keep = np.zeros(remove.shape, bool)
    for i in range(1, len(sizes)):
        if sizes[i] > max(300, max(sizes) * 0.01):  # sobras soltas do fundo ficam de fora
            keep |= lab == i
    ys, xs = np.nonzero(keep)
    rgba = np.dstack([cell.astype(np.uint8), np.where(keep, 255, 0).astype(np.uint8)])
    return Image.fromarray(rgba).crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))


COLORS = 28  # cores por peça depois da redução (cores chapadas de pixel art)
OUTLINE = (24, 16, 20)  # contorno de 1 px em volta da silhueta


def shrink(piece):
    """Reduz para caber em 30x30 (sobra 1 px para o contorno): média por área, nitidez, mais contraste e saturação, paleta
    reduzida e contorno escuro, para a peça não ficar borrada em 32x32."""
    scale = (SIZE - 2) / max(piece.size)
    w, h = max(1, round(piece.width * scale)), max(1, round(piece.height * scale))
    small = np.array(piece.resize((w * 4, h * 4), Image.BOX).resize((w, h), Image.BOX)).astype(float)
    rgb = Image.fromarray(small[..., :3].clip(0, 255).astype(np.uint8))
    rgb = rgb.filter(ImageFilter.UnsharpMask(radius=1, percent=90, threshold=0))
    rgb = ImageEnhance.Color(ImageEnhance.Contrast(rgb).enhance(1.12)).enhance(1.15)
    rgb = rgb.quantize(colors=COLORS, method=Image.MEDIANCUT, dither=Image.NONE).convert('RGB')
    out = np.zeros((SIZE, SIZE, 4))
    x0, y0 = (SIZE - w) // 2, (SIZE - h + 1) // 2
    out[y0:y0 + h, x0:x0 + w, :3] = np.array(rgb)
    out[y0:y0 + h, x0:x0 + w, 3] = np.where(small[..., 3] >= 100, 255, 0)
    opaque = out[..., 3] > 0
    ring = np.zeros_like(opaque)
    ring[1:] |= opaque[:-1]; ring[:-1] |= opaque[1:]; ring[:, 1:] |= opaque[:, :-1]; ring[:, :-1] |= opaque[:, 1:]
    out[ring & ~opaque] = (*OUTLINE, 255)
    return out


def gem_mask(img):
    r, g, b, a = img[..., 0], img[..., 1], img[..., 2], img[..., 3]
    return (a > 0) & (g > 130) & (g > r + 45) & (g > b + 5)


def draw_star(img, y, x, arm, core=(255, 255, 255), tip=(255, 245, 200)):
    """Estrela de 4 pontas (miolo branco, pontas creme) e um x pequeno nas diagonais quando é grande."""
    def put(py, px, color, alpha=255):
        if 0 <= py < SIZE and 0 <= px < SIZE:
            a = alpha / 255
            if img[py, px, 3] == 0:
                img[py, px] = (*color, alpha)
            else:
                img[py, px, :3] = img[py, px, :3] * (1 - a) + np.array(color) * a
    for k in range(-arm, arm + 1):
        color = core if abs(k) <= arm // 2 else tip
        put(y + k, x, color)
        put(y, x + k, color)
    if arm >= 3:
        for dy, dx in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
            put(y + dy, x + dx, tip, 200)


def sparkle_points(base, count):
    """Pontos das estrelas: as gemas mais claras primeiro, depois os brilhos do metal, sempre afastados entre si."""
    opaque = base[..., 3] > 0
    lum = base[..., :3].mean(2)
    gems = gem_mask(base)
    score = np.where(gems, 1000 + base[..., 1], np.where(opaque, lum, -1))
    edge = np.zeros_like(opaque)
    edge[2:-2, 2:-2] = True  # longe da borda do quadro, para a estrela caber
    ys, xs = np.nonzero(opaque & edge)
    points = []
    for i in np.argsort(-score[ys, xs]):
        if all(abs(ys[i] - y) + abs(xs[i] - x) > 7 for y, x in points):
            points.append((ys[i], xs[i]))
        if len(points) == count:
            break
    return points


STARS = 4
STAR_ARMS = [1, 2, 3, 2, 1]  # tamanho da estrela em cada quadro em que ela aparece


def frames_of(base):
    points = sparkle_points(base, STARS)
    out = []
    for f in range(FRAMES):
        img = base.copy()
        # estrelas piscando uma depois da outra, espalhadas pelo ciclo
        for n, (sy, sx) in enumerate(points):
            step = (f - n * FRAMES // len(points)) % FRAMES
            if step < len(STAR_ARMS):
                draw_star(img, sy, sx, STAR_ARMS[step])
        out.append(np.clip(img, 0, 255).astype(np.uint8))
    return out


def main():
    for s in SETS:
        sheet = np.array(Image.open(s['sheet']).convert('RGBA')).astype(int)
        cuts = s['cuts']
        for index, name in enumerate(s['names']):
            r, c = divmod(index, 3)
            cell = sheet[cuts[r]:cuts[r + 1], cuts[c]:cuts[c + 1]]
            frames = frames_of(shrink(cut_piece(cell)))
            strip = Image.fromarray(np.concatenate(frames, 0), 'RGBA')
            path = os.path.join(OUT_DIR, s['prefix'] + name + '.png')
            strip.save(path)
            print(os.path.relpath(path, HERE), strip.size)


if __name__ == '__main__':
    main()
