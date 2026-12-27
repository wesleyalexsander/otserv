"""Cantos chanfrados (45 graus) de prédio, para os geradores de sprites (build_pokemart.py, ...).

A quina inteira (a diagonal e os pedaços de parede que encostam nela) é desenhada em 3D, em 4x, com z-buffer, na
projeção do jogo (a altura sobe para cima e para a esquerda), e cortada em peças por sqm: cada peça só tem os pixels
cujo ponto no mundo cai naquele sqm, então o desenho bate com as peças vizinhas e a ordem de desenho do client.
Coordenadas em px relativos ao canto do prédio: o sqm (tx, ty) ocupa [tx*32, tx*32+32). A linha de uma parede passa
no meio da espessura (8 px): a parede de cima fica em y = 28, a da esquerda em x = 28, como as peças normais.

A diagonal de cima/esquerda e a da frente/direita mostram a face (ficam de frente para quem olha); as outras duas
correm no sentido da projeção e aparecem só pelo topo, como no jogo.

Também gera os pisos divididos dos sqm que a diagonal corta: o salão de um lado e o chão de fora do outro.
"""
import math

from PIL import Image

K = 4
THICK = 8
HEIGHT = 32


def point_in_poly(x, y, poly):
    inside = False
    n = len(poly)
    for i in range(n):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % n]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1:
            inside = not inside
    return inside


def light_factor(nx, ny):
    """Mesma luz das faces das outras peças: sul 0.93, leste 0.80 (média ponderada nas diagonais)."""
    sx, sy = max(0.0, nx), max(0.0, ny)
    if sx + sy <= 0:
        return 0.7
    return (0.93 * sy + 0.80 * sx) / (sx + sy)


def walls(polylines, inside, ext_face, int_face, top):
    """polylines = [(pontos, tipos)] com o tipo de cada trecho ('ext' ou 'int', para o topo); inside(x, y) diz se o
    ponto está no salão; top(tipo, X, Y, borda) dá a cor do topo (borda = normal da borda ou None no meio). Nos
    trechos retos a face usa a mesma coordenada das peças normais (x ou y no sqm), então as juntas dos painéis
    continuam as das paredes vizinhas. Devolve {(tx, ty): imagem 64x64}."""
    buf = {}  # (sx, sy) em 4x -> (profundidade, cor, dono)

    def plot(X, Y, h, color, inward=(0.0, 0.0)):
        sx, sy = int(math.floor((X - h) * K)), int(math.floor((Y - h) * K))
        d = X + Y + h
        old = buf.get((sx, sy))
        if old is None or old[0] <= d:
            # dono do pixel: o sqm da parede. A face fica bem na divisa (ex.: a de cima em y = 32, entre a parede e o
            # salão); sem puxar um pouco para dentro da parede ela caía no sqm da frente, era desenhada depois e na
            # frente do que fica diante da parede (o piso parecia afundado perto das quinas)
            ox, oy = X - inward[0], Y - inward[1]
            buf[(sx, sy)] = (d, color, (int(ox // 32), int(oy // 32)))

    step = 1.0 / K
    for pts, kinds in polylines:
        for i in range(len(pts) - 1):
            ax, ay = pts[i]
            bx, by = pts[i + 1]
            L = math.hypot(bx - ax, by - ay)
            dx, dy = (bx - ax) / L, (by - ay) / L
            nx, ny = -dy, dx
            # nas juntas internas a emenda é em meia-esquadria: o trecho passa do vértice e é cortado na bissetriz
            # (cada lado da dobra termina onde o outro começa, sem sobra); nas pontas para na divisa do sqm
            s0 = -THICK if i > 0 else 0.0
            s1 = L + (THICK if i < len(pts) - 2 else 0.0)
            clips = []
            if i > 0:
                px_, py_ = pts[i - 1]
                pl = math.hypot(ax - px_, ay - py_)
                m = ((ax - px_) / pl + dx, (ay - py_) / pl + dy)
                clips.append((ax, ay, m[0], m[1], 1))  # fica do lado do trecho atual: (P - A)·m >= 0
            if i < len(pts) - 2:
                qx, qy = pts[i + 2]
                ql = math.hypot(qx - bx, qy - by)
                m = (dx + (qx - bx) / ql, dy + (qy - by) / ql)
                clips.append((bx, by, m[0], m[1], -1))  # (P - B)·m <= 0

            def keep(X, Y, clips=clips):
                for vx, vy, mx_, my_, sg in clips:
                    if ((X - vx) * mx_ + (Y - vy) * my_) * sg < -1e-9:
                        return False
                return True
            for side in (1, -1):
                fnx, fny = nx * side, ny * side
                if fnx + fny <= 0.01:
                    continue  # face virada para longe de quem olha
                mx, my = ax + dx * L / 2 + fnx * 6, ay + dy * L / 2 + fny * 6
                face = int_face if inside(mx, my) else ext_face
                k_face = light_factor(fnx, fny)
                s = s0 + step / 2  # amostras no meio do passo: nada cai exatamente na divisa do sqm
                while s < s1:
                    X = ax + dx * s + fnx * THICK / 2
                    Y = ay + dy * s + fny * THICK / 2
                    if not keep(X, Y):
                        s += step
                        continue
                    if abs(dy) < 1e-6:
                        u = int(X) % 32  # trecho horizontal: como a face sul das peças normais
                    elif abs(dx) < 1e-6:
                        u = int(Y) % 32  # trecho vertical: como a face leste
                    else:
                        # diagonal: um painel só de ponta a ponta (u de 1 a 30, a junta do meio em 16); contando pelo
                        # comprimento a junta escura caía na emenda com a parede reta e marcava uma linha na quina
                        u = 1 + int(min(max(s / L, 0.0), 0.999) * 30)
                    h = 0.0
                    while h < HEIGHT:
                        v = int(h)
                        c = face(u, v, 32, 32)
                        if c is not None:
                            f = k_face * (0.86 + 0.14 * min(1.0, v / (HEIGHT * 0.35)))
                            plot(X, Y, h, tuple(max(0, min(255, int(ch * f))) for ch in c[:3]),
                                 (fnx * 0.05, fny * 0.05))
                        h += step
                    s += step
            # topo
            kind = kinds[i]
            s = s0 + step / 2
            while s < s1:
                w = -THICK / 2 + step / 2
                while w < THICK / 2:
                    X, Y = ax + dx * s + nx * w, ay + dy * s + ny * w
                    if not keep(X, Y):
                        w += step
                        continue
                    edge = None
                    if abs(abs(w) - THICK / 2) < 0.6:
                        sg = 1 if w > 0 else -1
                        edge = (nx * sg, ny * sg)
                    plot(X, Y, HEIGHT, top(kind, X, Y, edge))
                    w += step
                s += step

    # reduz para 1x: em cada pixel, o dono que mais aparece na frente e a média das cores dele
    cells = {}
    for (sx, sy), sample in buf.items():
        cells.setdefault((sx // K, sy // K), []).append(sample)
    pieces = {}
    for (px, py), samples in cells.items():
        # basta 1/4 do pixel coberto: na divisa do sqm a última coluna da quina fica com menos da metade das amostras
        # e, descartada, deixava uma fresta de 1 px até a parede reta vizinha (uma linha marcando a quina)
        if len(samples) < K * K * 0.25:
            continue
        front = max(sm[0] for sm in samples)
        near = [sm for sm in samples if sm[0] > front - 1.5]
        count = {}
        for sm in near:
            count[sm[2]] = count.get(sm[2], 0) + 1
        owner = max(count, key=count.get)
        cols = [sm[1] for sm in near if sm[2] == owner]
        color = tuple(sum(c[i] for c in cols) // len(cols) for i in range(3))
        img = pieces.get(owner)
        if img is None:
            img = pieces[owner] = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
        lx, ly = px - (owner[0] * 32 - 32), py - (owner[1] * 32 - 32)
        if 0 <= lx < 64 and 0 <= ly < 64:
            img.putpixel((lx, ly), color + (255,))
    return pieces


def split_ground(tile, inside, floor_img, outside_img):
    """Piso de um sqm cortado pela diagonal: floor_img dentro do prédio, outside_img fora (imagens 32x32)."""
    tx, ty = tile
    out = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    for y in range(32):
        for x in range(32):
            src = floor_img if inside(tx * 32 + x + 0.5, ty * 32 + y + 0.5) else outside_img
            out.putpixel((x, y), src.getpixel((x, y)))
    return out


def classify_tile(tile, inside):
    """'in', 'out' ou 'split' conforme o sqm cai dentro do prédio chanfrado."""
    tx, ty = tile
    hits = sum(inside(tx * 32 + x + 0.5, ty * 32 + y + 0.5)
               for y in range(0, 32, 2) for x in range(0, 32, 2))
    return 'in' if hits == 256 else ('out' if hits == 0 else 'split')


# ---------------------------------------------------------------- prédio retangular com as 4 quinas chanfradas

TOP_CREAM = (238, 228, 214)  # o mesmo creme uniforme do topo das paredes retas (build_pokecenter.TOP_CREAM)


class Building:
    """Um prédio de W x H sqm (com as paredes) no padrão dos geradores: parede de cima em y = 28, da esquerda em
    x = 28, da direita e da frente na borda de baixo/direita do último sqm. As 4 quinas são cortadas em 45 graus
    (chamfer px na linha da parede; 32 = uma parede só por quina). origin = posição no mapa do sqm (0, 0), para o
    chão de fora seguir o padrão por posição."""

    def __init__(self, W, H, origin, chamfer=32, roof_inset=8):
        self.W, self.H, self.origin, self.c = W, H, origin, chamfer
        self.roof_inset = roof_inset  # o telhado para antes da parede de fora na direita e embaixo
        self.X1, self.Y1 = W - 1, H - 1
        self.LEFT, self.TOP = 28, 28
        self.RIGHT, self.FRONT = self.X1 * 32 + 28, self.Y1 * 32 + 28
        self.lines, self.replaced = self._lines()

    def _lines(self):
        """Linhas das paredes em cada quina (a diagonal e os pedaços retos até a divisa dos sqm, para encostar nas
        peças normais), o tipo de cada trecho (o reto segue a parede onde encosta; as de cima/esquerda são internas)
        e os sqm cujas peças retas saem."""
        c, L, T, R, F, X1, Y1 = self.c, self.LEFT, self.TOP, self.RIGHT, self.FRONT, self.X1, self.Y1
        up = lambda v: -(-v // 32) * 32
        down = lambda v: (v // 32) * 32
        raw = {
            'tl': ([(L, up(T + c)), (L, T + c), (L + c, T), (up(L + c), T)], 'int'),
            'tr': ([(down(R - c), T), (R - c, T), (R, T + c), (R, up(T + c))], 'ext'),
            'br': ([(R, down(F - c)), (R, F - c), (R - c, F), (down(R - c), F)], 'ext'),
            'bl': ([(L, down(F - c)), (L, F - c), (L + c, F), (up(L + c), F)], 'ext'),
        }
        lines = {}
        for name, (pts, diag) in raw.items():
            clean = [pts[0]] + [q for i, q in enumerate(pts[1:]) if q != pts[i]]
            kinds = []
            for (ax, ay), (bx, by) in zip(clean, clean[1:]):
                if (ay == by == T) or (ax == bx == L):
                    kinds.append('int')
                elif (ay == by == F) or (ax == bx == R):
                    kinds.append('ext')
                else:
                    kinds.append(diag)
            lines[name] = (clean, kinds)
        rep = set()
        for y in range(0, up(T + c) // 32):
            rep.add((0, y))
            rep.add((X1, y))
        for x in range(0, up(L + c) // 32):
            rep.add((x, 0))
        for x in range(down(R - c) // 32, X1 + 1):
            rep.add((x, 0))
            rep.add((x, Y1))
        for y in range(down(F - c) // 32, Y1 + 1):
            rep.add((X1, y))
            rep.add((0, y))
        for x in range(1, up(L + c) // 32):
            rep.add((x, Y1))
        return lines, sorted(rep)

    def inside(self, x, y):
        """Dentro do prédio chanfrado: o retângulo dos sqm (as paredes retas ficam como estão) menos os 4 cortes."""
        c, L, T, R, F = self.c, self.LEFT, self.TOP, self.RIGHT, self.FRONT
        return x + y > L + T + c and x - y < R - T - c and x + y < R + F - c and y - x < F - L - c

    def inside_walls(self, x, y):
        """Do lado de dentro das paredes (para escolher a face interna ou a fachada)."""
        return self.LEFT < x < self.RIGHT and self.TOP < y < self.FRONT and self.inside(x, y)

    def wall_top(self, kind, X, Y, edge):
        """Topo igual ao das peças retas: creme liso, sem filete branco nem quina clara/escura nas bordas."""
        return TOP_CREAM

    def outside_ground(self, tile):
        """Sprite do chão da praça (item 424, padrão 4x2 por posição) para o sqm relativo tile."""
        import things
        if not hasattr(Building, '_ground'):
            s2c = things.server_to_client()
            Building._ground = (things.load_items()[s2c[424]], things.Sprites())
        item, spr = Building._ground
        ax, ay = self.origin[0] + tile[0], self.origin[1] + tile[1]
        return things.render(item, spr, x=ax % item['px'], y=ay % item['py'])

    def _cut(self, tile, inner, rim=None, edges=None):
        """Imagem 32x32 com inner(x, y) dentro do prédio (transparente fora) e o rufo acompanhando a diagonal. edges diz
        quais bordas retas do sqm também têm rufo: perto da ponta da diagonal vale a menor distância (diagonal ou
        borda reta), para os dois rufos se emendarem em meia-esquadria sem a linha escura de um passar pelo outro."""
        c, L, T, R, F = self.c, self.LEFT, self.TOP, self.RIGHT, self.FRONT
        lines = [lambda x, y: x + y - (L + T + c), lambda x, y: (R - T - c) - (x - y),
                 lambda x, y: (R + F - c) - (x + y), lambda x, y: (F - L - c) - (y - x)]
        tx, ty = tile
        img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
        for y in range(32):
            for x in range(32):
                X, Y = tx * 32 + x + 0.5, ty * 32 + y + 0.5
                if not self.inside(X, Y):
                    continue
                # distância em passos de 1 px na horizontal/vertical (não na perpendicular): cada faixa do rufo da
                # diagonal vira uma escadinha de 1 px que continua exatamente a faixa da borda reta (medida na
                # perpendicular as faixas ficavam com 1,4 px e desencontravam do rufo reto nas pontas)
                fmin = min(f(X, Y) for f in lines)
                if rim is not None:
                    # telhado: nas diagonais ele para na face de dentro da parede (meia espessura, na perpendicular),
                    # como nas bordas retas; até a linha do meio ele cobria metade do topo e a borda ficava fina
                    fmin -= THICK / 2 * math.sqrt(2)
                    if fmin <= 0:
                        continue
                d = int(round(fmin)) - 1
                if edges:
                    # bordas retas do telhado: na direita e embaixo ele para antes da parede de fora (roof_inset)
                    ins = self.roof_inset
                    straight = [v for k, v in (('n', y), ('s', 31 - ins - y), ('w', x), ('e', 31 - ins - x))
                                if edges.get(k)]
                    if straight and min(straight) < 0:
                        continue
                    d = min([d] + straight)
                col = rim[d] if rim and d < len(rim) else inner(x, y)
                if col is None:
                    continue
                img.putpixel((x, y), col[:3] + (255,))
        return img

    def _roof_touches(self, tile):
        """O telhado recuado das diagonais (meia espessura de parede) passa por este sqm?"""
        c, L, T, R, F = self.c, self.LEFT, self.TOP, self.RIGHT, self.FRONT
        lines = [lambda x, y: x + y - (L + T + c), lambda x, y: (R - T - c) - (x - y),
                 lambda x, y: (R + F - c) - (x + y), lambda x, y: (F - L - c) - (y - x)]
        inset = THICK / 2 * math.sqrt(2)
        tx, ty = tile
        for y in range(32):
            for x in range(32):
                if min(f(tx * 32 + x + 0.5, ty * 32 + y + 0.5) for f in lines) - inset <= 0:
                    return True
        return False

    def pieces(self, ext_face, int_face, floor_img, roof_fn):
        """Peças das quinas por sqm, pisos divididos (térreo com o chão de fora, andar de cima transparente fora),
        telhado recortado e o layout para o mapgen."""
        walls_ = walls(list(self.lines.values()), self.inside_walls, ext_face, int_face, self.wall_top)
        grounds, uppers, roofs, outside = {}, {}, {}, []
        # rufo da diagonal com as mesmas faixas da borda reta do telhado (as claras e a linha escura que separa da
        # manta): só com as claras, as listras do telhado entravam direto na borda recortada
        rim = []
        for d in range(8):  # só as faixas da borda que diferem do miolo do telhado
            edge_c = roof_fn(16, d, {'n': True, 's': False, 'w': False, 'e': False})[:3]
            if edge_c == roof_fn(16, d, {'n': False, 's': False, 'w': False, 'e': False})[:3]:
                break
            rim.append(edge_c)
        for tx in range(1, self.W):
            for ty in range(1, self.H):
                kind = classify_tile((tx, ty), self.inside)
                if kind == 'split':
                    grounds[(tx, ty)] = split_ground((tx, ty), self.inside, floor_img, self.outside_ground((tx, ty)))
                    uppers[(tx, ty)] = self._cut((tx, ty), lambda x, y: floor_img.getpixel((x, y)))
                    edges = {'n': ty == 1, 's': ty == self.Y1, 'w': tx == 1, 'e': tx == self.X1}
                    roofs[(tx, ty)] = self._cut((tx, ty), lambda x, y, e=edges: roof_fn(x, y, e), rim=rim, edges=edges)
                elif kind == 'out':
                    outside.append((tx, ty))
                elif self._roof_touches((tx, ty)):
                    # sqm inteiro no piso, mas o telhado recuado da diagonal passa por ele: recorta só o telhado
                    edges = {'n': ty == 1, 's': ty == self.Y1, 'w': tx == 1, 'e': tx == self.X1}
                    roofs[(tx, ty)] = self._cut((tx, ty), lambda x, y, e=edges: roof_fn(x, y, e), rim=rim, edges=edges)
        # peça principal (parede, bloqueia) onde a quina passa de verdade; lasca (uns pixels num sqm do salão) usa um
        # modelo que não bloqueia a passagem
        main = set(self.replaced) | set(grounds) | set(outside)
        layout = {'corners': sorted(walls_), 'slivers': sorted(t for t in walls_ if t not in main),
                  'grounds': sorted(grounds), 'outside': sorted(outside), 'replaced': self.replaced,
                  'roofs': sorted(roofs)}
        return {'walls': walls_, 'grounds': grounds, 'uppers': uppers, 'roofs': roofs, 'layout': layout}
