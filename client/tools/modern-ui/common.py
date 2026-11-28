# Paleta e primitivas de desenho compartilhadas pelos geradores do tema moderno.
# Tudo é desenhado em supersampling (SS vezes maior) e reduzido com LANCZOS,
# o que dá cantos arredondados e traços antialiasados sem perder o grid de pixel.
from PIL import Image, ImageDraw

# ---------------------------------------------------------------- paleta
BG_DEEP = (13, 15, 19, 255)       # moldura do mapa, fundos mais escuros
BG_BAR = (21, 24, 30, 255)        # barra superior, painéis laterais
BG_HEAD = (24, 27, 33, 255)       # cabeçalho de janelas
BG_WIN = (31, 34, 41, 255)        # corpo de janelas
BG_PANEL = (25, 28, 34, 255)      # painéis "flat"
BG_PANEL_L = (36, 40, 48, 255)    # painéis "light flat"
BG_FIELD = (19, 22, 27, 255)      # campos de texto, slots
BG_BTN = (44, 50, 61, 255)
BG_BTN_H = (55, 63, 78, 255)
BG_BTN_P = (34, 39, 48, 255)
BORDER = (55, 61, 74, 255)
BORDER_SOFT = (42, 47, 57, 255)
BORDER_H = (78, 88, 108, 255)
ACCENT = (76, 127, 224, 255)
ACCENT_H = (104, 150, 240, 255)
ACCENT_DIM = (45, 74, 130, 255)
TEXT = (230, 233, 239, 255)
MUTED = (150, 158, 173, 255)
DANGER = (222, 82, 74, 255)
GOLD = (214, 170, 72, 255)
WHITE = (255, 255, 255, 255)
CLEAR = (0, 0, 0, 0)


def rgba(c, a):
    return (c[0], c[1], c[2], a)


class Canvas:
    """Desenho em coordenadas de pixel final; internamente em escala SS."""

    def __init__(self, w, h, ss=4, bg=CLEAR):
        self.w, self.h, self.ss = w, h, ss
        self.img = Image.new('RGBA', (w * ss, h * ss), bg)
        self.d = ImageDraw.Draw(self.img)

    def _paint(self, color, fn):
        """Desenha com fn(draw). Cores translúcidas vão numa camada à parte e são compostas por cima;
        desenhar direto numa imagem RGBA substituiria o pixel em vez de misturar."""
        if color is None or len(color) < 4 or color[3] in (0, 255):
            if color is None or len(color) < 4 or color[3]:
                fn(self.d)
            return
        layer = Image.new('RGBA', self.img.size, CLEAR)
        fn(ImageDraw.Draw(layer))
        self.img.alpha_composite(layer)

    def _b(self, x0, y0, x1, y1):
        s = self.ss
        return [round(x0 * s), round(y0 * s), round(x1 * s) - 1, round(y1 * s) - 1]

    def rect(self, x0, y0, x1, y1, fill):
        """Retângulo cobrindo os pixels [x0, x1) x [y0, y1)."""
        self._paint(fill, lambda d: d.rectangle(self._b(x0, y0, x1, y1), fill=fill))

    def rrect(self, x0, y0, x1, y1, r, fill):
        if r <= 0:
            return self.rect(x0, y0, x1, y1, fill)
        self._paint(fill, lambda d: d.rounded_rectangle(self._b(x0, y0, x1, y1), radius=r * self.ss, fill=fill))

    def frame(self, x0, y0, x1, y1, r, fill, border, bw=1):
        """Retângulo arredondado com borda interna de bw pixels."""
        if border is not None:
            self.rrect(x0, y0, x1, y1, r, border)
            ir = max(0, r - bw)
            if fill[3] < 255:  # miolo translúcido: abre um buraco na borda antes de pintar
                self.erase(lambda m: m.rrect(x0 + bw, y0 + bw, x1 - bw, y1 - bw, ir, WHITE))
            if fill[3]:
                self.rrect(x0 + bw, y0 + bw, x1 - bw, y1 - bw, ir, fill)
        else:
            self.rrect(x0, y0, x1, y1, r, fill)

    def ellipse(self, cx, cy, rx, ry, fill=None, outline=None, width=1.0):
        s = self.ss
        box = [(cx - rx) * s, (cy - ry) * s, (cx + rx) * s, (cy + ry) * s]
        self._paint(fill or outline, lambda d: d.ellipse(box, fill=fill, outline=outline,
                                                        width=round(width * s) if outline else 0))

    def circle(self, cx, cy, r, fill=None, outline=None, width=1.0):
        self.ellipse(cx, cy, r, r, fill, outline, width)

    def ring(self, cx, cy, r, width, color):
        """Anel centrado no raio r (o traço fica metade para dentro, metade para fora)."""
        self.circle(cx, cy, r + width / 2, outline=color, width=width)

    def line(self, pts, width, color, caps=True):
        s = self.ss
        sp = [(x * s, y * s) for x, y in pts]
        r = width / 2 * s

        def draw(d):
            d.line(sp, fill=color, width=max(1, round(width * s)), joint='curve')
            if caps:
                for x, y in sp:
                    d.ellipse([x - r, y - r, x + r, y + r], fill=color)
        self._paint(color, draw)

    def arc(self, cx, cy, r, start, end, width, color):
        s = self.ss
        rr = r + width / 2
        box = [(cx - rr) * s, (cy - rr) * s, (cx + rr) * s, (cy + rr) * s]
        self._paint(color, lambda d: d.arc(box, start, end, fill=color, width=max(1, round(width * s))))

    def poly(self, pts, fill):
        s = self.ss
        self._paint(fill, lambda d: d.polygon([(x * s, y * s) for x, y in pts], fill=fill))

    def erase(self, fn):
        """Executa fn num canvas-máscara e recorta (torna transparente) o que for desenhado."""
        mask = Canvas(self.w, self.h, self.ss)
        fn(mask)
        a = mask.img.getchannel('A')
        r, g, b, al = self.img.split()
        from PIL import ImageChops
        al = ImageChops.subtract(al, a)
        self.img = Image.merge('RGBA', (r, g, b, al))
        self.d = ImageDraw.Draw(self.img)

    def result(self):
        if self.ss == 1:
            return self.img
        return self.img.resize((self.w, self.h), Image.LANCZOS)


def chevron(c, cx, cy, size, direction, width, color):
    """Chevron (seta em V) apontando para up/down/left/right."""
    h = size / 2
    q = size / 4
    if direction == 'down':
        pts = [(cx - h, cy - q), (cx, cy + q), (cx + h, cy - q)]
    elif direction == 'up':
        pts = [(cx - h, cy + q), (cx, cy - q), (cx + h, cy + q)]
    elif direction == 'left':
        pts = [(cx + q, cy - h), (cx - q, cy), (cx + q, cy + h)]
    else:
        pts = [(cx - q, cy - h), (cx + q, cy), (cx - q, cy + h)]
    c.line(pts, width, color)


def sheet(w, h):
    return Image.new('RGBA', (w, h), CLEAR)


def paste(dst, tile, x, y):
    dst.alpha_composite(tile, (x, y))
