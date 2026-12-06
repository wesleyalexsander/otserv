# Gera as imagens dos modais reutilizáveis (modules/client_dialogs) em data/images/ui/dialog:
#   icon_question.png "?" do modal normal, branco (cor no image-color)
#   icon_warning.png  triângulo de aviso do modal de ação perigosa, branco (o "!" é vazado)
#   panel.png         fundo do modal (32x32, image-border 10): cantos arredondados com o contorno de 1px contínuo
#                     (o eggbanner/modal some nas curvas e a borda parecia cortada)
# e o balão do tooltip de todo o client (data/styles/20-tooltip.otui) em data/images/ui:
#   tooltip.png       16x16, image-border 6: fundo escuro quase opaco, cantos arredondados e contorno de 1px
#   modern_button.png / modern_button_30.png  botões do ModernButton (data/styles/20-modernbutton.otui) em tons de cinza, 26 e 30px
#                     de altura: a cor vem do image-color; o image-border de cima/baixo é metade da altura, então
#                     o client só estica na horizontal (o degradê não repete) e serve para qualquer largura
#   bar/track_N.png, bar/fill_N.png (N = 6, 8, 10)  barras do ModernBar6/8/10
#                     (data/styles/20-modernbar.otui) na altura exata, pontas em meio círculo: com a imagem de 12px
#                     e image-border 5 numa barra de 6 ou 8px o client achatava as pontas. O fill é neutro e a cor
#                     vem do image-color
#   pill/chip_28.png, pill/chip_32.png  chips (fundo do painel + contorno) na altura exata dos EggChip/MewChip:
#                     o eggbanner/chip tem 26px e a ponta (raio 13) passava da borda de 12 quando esticado
#   pill/pill_20.png  pílula branca de 20px do selo de level da lista de personagens (cor no image-color)
#   input_focus.png   campo com foco do ModernInput (data/styles/20-moderninput.otui), 32x32 com image-border 8:
#                     o fundo do eggbanner/panel com contorno azul apagado (o amarelo chamava atenção demais)
#
# Uso (na raiz do client):  python tools/modern-ui/generate_dialogs.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402
from generate_party import gradient_button  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'ui', 'dialog')

ICON = 26


def question():
    c = Canvas(ICON, ICON, ss=8)
    c.arc(13, 9.4, 5.2, 180, 405, 3, WHITE)
    c.line([(16.6, 13.1), (13, 15.4), (13, 17.2)], 3, WHITE)
    c.circle(13, 21.6, 1.9, fill=WHITE)
    return c.result()


def warning():
    c = Canvas(ICON, ICON, ss=8)
    c.poly([(13, 2.5), (24.5, 23), (1.5, 23)], WHITE)
    c.erase(lambda m: m.rrect(11.6, 9, 14.4, 17.2, 1.4, WHITE))
    c.erase(lambda m: m.circle(13, 20, 1.6, fill=WHITE))
    return c.result()


PANEL = 32
PANEL_RADIUS = 10
PANEL_FILL = (31, 34, 41, 255)
PANEL_BORDER = (62, 69, 84, 255)


def panel():
    c = Canvas(PANEL, PANEL, ss=8)
    c.frame(0, 0, PANEL, PANEL, PANEL_RADIUS, PANEL_FILL, PANEL_BORDER, 1)
    return c.result()


TOOLTIP = 16
TOOLTIP_RADIUS = 6


def tooltip():
    c = Canvas(TOOLTIP, TOOLTIP, ss=8)
    c.frame(0, 0, TOOLTIP, TOOLTIP, TOOLTIP_RADIUS, (18, 21, 27, 245), (62, 69, 84, 255), 1)
    return c.result()


def input_focus():
    c = Canvas(32, 32, ss=8)
    c.frame(0, 0, 32, 32, 8, (22, 25, 35, 255), (70, 90, 124, 255), 1)
    return c.result()


def bar_piece(height, fill):
    """Pedaço de barra com height px de altura e pontas redondas (raio height/2), largura 2*height."""
    w = height * 2
    c = Canvas(w, height, ss=8)
    c.rrect(0, 0, w, height, height / 2, (255, 255, 255, 255))
    img = c.result()
    px = img.load()
    for y in range(height):
        t = y / max(1, height - 1)
        if fill:
            v = round(255 - (255 - 179) * t)  # topo na cor do image-color, base ~30% mais escura
            col = (v, v, v)
        else:
            col = (8, 10, 14) if 0 < y < height - 1 else (11, 13, 18)  # o miolo do gacha/bar_track
        for x in range(w):
            a = px[x, y][3]
            if a:
                px[x, y] = col + (a,)
    return img


def pill(height, fill, border=None):
    """Pílula com pontas em meio círculo na altura exata (largura height + 2: o miolo de 2px estica)."""
    w = height + 2
    c = Canvas(w, height, ss=8)
    if border:
        c.frame(0, 0, w, height, height / 2, fill, border, 1)
    else:
        c.rrect(0, 0, w, height, height / 2, fill)
    return c.result()


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    question().save(os.path.join(OUT, 'icon_question.png'))
    warning().save(os.path.join(OUT, 'icon_warning.png'))
    panel().save(os.path.join(OUT, 'panel.png'))
    tooltip().save(os.path.join(ROOT, 'data', 'images', 'ui', 'tooltip.png'))
    input_focus().save(os.path.join(ROOT, 'data', 'images', 'ui', 'input_focus.png'))
    os.makedirs(os.path.join(ROOT, 'data', 'images', 'ui', 'bar'), exist_ok=True)
    for h in (6, 8, 10):
        bar_piece(h, False).save(os.path.join(ROOT, 'data', 'images', 'ui', 'bar', 'track_%d.png' % h))
        bar_piece(h, True).save(os.path.join(ROOT, 'data', 'images', 'ui', 'bar', 'fill_%d.png' % h))
    os.makedirs(os.path.join(ROOT, 'data', 'images', 'ui', 'pill'), exist_ok=True)
    for h in (28, 32):  # o fundo e o contorno do eggbanner/chip
        pill(h, (22, 25, 35, 255), (42, 48, 64, 255)).save(
            os.path.join(ROOT, 'data', 'images', 'ui', 'pill', 'chip_%d.png' % h))
    pill(20, (255, 255, 255, 255)).save(os.path.join(ROOT, 'data', 'images', 'ui', 'pill', 'pill_20.png'))
    # nomes com "modern_": images/ui/button.png já é o botão padrão (estilo Button) do client inteiro
    gradient_button((32, 26)).save(os.path.join(ROOT, 'data', 'images', 'ui', 'modern_button.png'))
    gradient_button((32, 30)).save(os.path.join(ROOT, 'data', 'images', 'ui', 'modern_button_30.png'))
    print('imagens em images/ui/dialog geradas')
