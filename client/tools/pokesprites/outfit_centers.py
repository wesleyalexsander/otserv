"""Gera modules/gamelib/outfitcenter.lua: quanto puxar cada outfit da base de origem na horizontal para ela ficar centralizada
pelo corpo num widget de criatura com creature-fit.

O client centraliza pelo retângulo dos pixels visíveis (DrawQueue::correctOutfit); numa arte com algo comprido de um
lado só (a lança do Iron Valiant, uma cauda) o corpo fica fora do centro. Aqui, no frame parado olhando para o sul,
compara o centro do retângulo com o centro do corpo (colunas pesadas pelo alpha ao quadrado, a mesma conta do
client no mapa, ThingType::getDrawBodyCenterX) e guarda a diferença dx, junto com
o tamanho do retângulo, para o Lua converter na escala do widget (OutfitCenter.apply).

Uso: python outfit_centers.py   (depois de import_outfits.py / clean_ghost_pixels.py)
"""
import os
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(__file__))
from import_outfits import Reader, skip_attrs_1098, skip_frames_1098  # noqa: E402
from clean_ghost_pixels import DAT, SPR, ROOT, FIRST_IMPORTED, Sprites, skip_attrs  # noqa: E402

OUT = os.path.join(ROOT, 'modules', 'gamelib', 'outfitcenter.lua')
MIN_DX = 3          # diferença mínima (px do frame) para valer a pena guardar
SOUTH = 2


def idle_south_frames(dat):
    r = Reader(dat)
    r.u32(); nitems, nout, neff, nmis = r.u16(), r.u16(), r.u16(), r.u16()
    for _ in range(100, nitems + 1):
        skip_attrs_1098(r); skip_frames_1098(r, False)
    for look in range(1, nout + 1):
        skip_attrs(r)
        first = None
        for _ in range(r.u8()):
            r.u8()
            w, h = r.u8(), r.u8()
            if w > 1 or h > 1:
                r.u8()
            layers, px, py, pz, phases = [r.u8() for _ in range(5)]
            if phases > 1:
                r.skip(6 + 8 * phases)
            n = w * h * layers * px * py * pz * phases
            sprites = struct.unpack_from('<%dI' % n, r.d, r.p); r.skip(4 * n)
            if first is None:
                d = min(SOUTH, px - 1)
                k = d * layers * w * h
                first = (w, h, sprites[k:k + w * h])
        if look >= FIRST_IMPORTED:
            yield look, first


def main():
    spr = Sprites(open(SPR, 'rb').read())
    rows = []
    for look, (w, h, sprites) in idle_south_frames(open(DAT, 'rb').read()):
        frame = np.zeros((h * 32, w * 32), np.float64)
        for yy in range(h):
            for xx in range(w):
                sid = sprites[yy * w + xx]
                if sid:
                    y0, x0 = (h - 1 - yy) * 32, (w - 1 - xx) * 32
                    frame[y0:y0 + 32, x0:x0 + 32] = spr.decode(sid)[:, :, 3]
        if not frame.any():
            continue
        ys, xs = np.nonzero(frame)
        left, right, top, bottom = xs.min(), xs.max() + 1, ys.min(), ys.max() + 1
        mass = frame.sum(axis=0) ** 2
        cx = (mass * (np.arange(frame.shape[1]) + 0.5)).sum() / mass.sum()
        dx = cx - (left + right) / 2.0
        if abs(dx) >= MIN_DX:
            rows.append((look, round(dx, 1), right - left, bottom - top))
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write('-- Gerado por tools/pokesprites/outfit_centers.py: outfits da base de origem cujo corpo fica fora do centro do desenho\n')
        f.write('-- (lança, cauda...). [looktype] = {dx, largura, altura} em px do frame; OutfitCenter.apply puxa o widget.\n')
        f.write('OutfitCenter = OutfitCenter or {}\n')
        f.write('OutfitCenter.data = {\n')
        for look, dx, bw, bh in rows:
            f.write('  [%d] = {%s, %d, %d},\n' % (look, dx, bw, bh))
        f.write('}\n\n')
        f.write('''-- puxa um UICreature com creature-fit (âncora centerIn/horizontalCenter) para o corpo da outfit ficar no centro;
-- o deslocamento vai no margin-left e fica limitado a 15% da largura para o desenho não sair do slot
function OutfitCenter.apply(widget, lookType)
  if not widget then return end
  local entry = OutfitCenter.data[lookType or 0]
  local shift = 0
  if entry then
    local size = widget:getSize()
    local scale = math.min(size.width / entry[2], size.height / entry[3])
    local limit = size.width * 0.15
    shift = math.max(-limit, math.min(limit, -entry[1] * scale))
  end
  widget:setMarginLeft(math.floor(shift + 0.5))
end
''')
    print('%d outfits com ajuste -> %s' % (len(rows), OUT))


if __name__ == '__main__':
    main()
