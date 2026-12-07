"""Pincéis de chão e bordas automáticas do Remere's Map Editor (RME 3.7, data/1098), para os geradores de mapa.

Lê rme_1098/grounds.xml e rme_1098/borders.xml (copiados do RME) e faz o mesmo autoborder do editor:
- cada chão (brush) tem um z-order; o de z-order maior desenha a borda de fora (align="outer") dele em cima do vizinho
  de z-order menor (grama em cima da terra, mar em cima da areia...);
- as bordas de dentro (align="inner") são lidas mas não usadas: no forgotten.otbm a beira do mar usa sempre a
  borda de fora do mar;
- a peça de cada tile sai dos 8 vizinhos: reta (n/e/s/w), canto de fora (cnw...: só a diagonal) ou de dentro
  (dnw...: os dois lados).
"""
import os
import random
import re
import xml.etree.ElementTree as ET

DATA = os.path.join(os.path.dirname(__file__), 'rme_1098')


class Brush:
    def __init__(self, name, zorder):
        self.name = name
        self.zorder = zorder
        self.items = []  # (id, chance)
        self.outer = None  # peças da borda de fora {edge: id}
        self.inner = {}  # nome do vizinho -> peças

    def pick(self, rng):
        total = sum(c for _, c in self.items)
        if total <= 0:
            return self.items[0][0]
        r = rng.uniform(0, total)
        for item_id, chance in self.items:
            r -= chance
            if r <= 0:
                return item_id
        return self.items[-1][0]


def _xml(name):
    # o RME lê com um leitor tolerante: há comentários malformados ("<!-- ...--" sem fechar); tira todos antes
    text = open(os.path.join(DATA, name), encoding='utf-8', errors='replace').read()
    text = re.sub(r'<!--.*?-->', '', text, flags=re.S)
    text = re.sub(r'<!--[^\n]*', '', text)
    text = re.sub(r'<![^>]*>', '', text)
    return ET.fromstring(text)


def _pieces(node):
    return {b.get('edge'): int(b.get('item')) for b in node.findall('borderitem')}


def load():
    borders = {}
    for b in _xml('borders.xml').findall('border'):
        borders[b.get('id')] = _pieces(b)
    brushes = {}
    for b in _xml('grounds.xml').findall('brush'):
        if b.get('type') != 'ground':
            continue
        brush = Brush(b.get('name'), int(b.get('z-order', '0')))
        brush.items = [(int(i.get('id')), int(i.get('chance', '1'))) for i in b.findall('item')]
        for border in b.findall('border'):
            pieces = borders.get(border.get('id')) if border.get('id') else _pieces(border)
            if not pieces:
                continue
            if border.get('align') == 'outer' and not border.get('to'):
                brush.outer = pieces
            elif border.get('align') == 'inner' and border.get('to') and border.get('to') != 'none':
                brush.inner[border.get('to')] = pieces
        brushes[brush.name] = brush
    return brushes


NEIGHBORS = {'n': (0, -1), 'e': (1, 0), 's': (0, 1), 'w': (-1, 0),
             'nw': (-1, -1), 'ne': (1, -1), 'sw': (-1, 1), 'se': (1, 1)}


def edges(mask):
    """Peças de borda para os vizinhos marcados (mask: conjunto de direções onde está o outro chão)."""
    out = []
    used = set()
    for a, b in (('n', 'w'), ('n', 'e'), ('s', 'w'), ('s', 'e')):
        if a in mask and b in mask:
            out.append('d' + a + b)
            used |= {a, b}
    for c in ('n', 'e', 's', 'w'):
        if c in mask and c not in used:
            out.append(c)
            used.add(c)
    for diag in ('nw', 'ne', 'sw', 'se'):
        if diag in mask and diag[0] not in mask and diag[1] not in mask:
            out.append('c' + diag)
    return out


def borderize(brush_at, brushes):
    """brush_at: {(x, y): nome do pincel}. Devolve {(x, y): [ids das bordas, na ordem de desenho]}."""
    result = {}
    for (x, y), name in brush_at.items():
        mine = brushes.get(name)
        if not mine:
            continue
        others = {}
        for d, (dx, dy) in NEIGHBORS.items():
            other = brush_at.get((x + dx, y + dy))
            if other and other != name and other in brushes:
                others.setdefault(other, set()).add(d)
        layers = []
        for other_name, mask in others.items():
            other = brushes[other_name]
            # a borda de fora do chão de z-order maior (como no mapa feito no RME: o mar desenha a borda dele por
            # cima da areia/grama/terra; as bordas "inner" do RME não são usadas aqui)
            pieces = other.outer if other.zorder > mine.zorder else None
            if not pieces:
                continue
            ids = [pieces[e] for e in edges(mask) if e in pieces]
            if ids:
                layers.append((other.zorder, ids))
        if layers:
            result[(x, y)] = [i for _, ids in sorted(layers) for i in ids]
    return result


def rng_pick(brushes, name, rng=random):
    return brushes[name].pick(rng)
