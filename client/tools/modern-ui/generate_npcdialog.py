# Gera os marcadores das opções da conversa com NPC (modules/game_npcdialog) em data/images/ui:
#   radio_off.png  16x16, anel branco de 1.5px: opção parada (cor no image-color)
#   radio_on.png   16x16, o mesmo anel com um ponto no meio: opção com o mouse em cima
# No estilo do ui/checkbox_round (anel vazio e anel com miolo), mas em supersampling: aquele tem 15px, só em azul,
# e serrilha.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_npcdialog.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas, WHITE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'ui')


def radio(dot):
    c = Canvas(16, 16, ss=8)
    c.ring(8, 8, 6.25, 1.5, WHITE)
    if dot:
        c.circle(8, 8, 3, fill=WHITE)
    return c.result()


def main():
    radio(False).save(os.path.join(OUT, 'radio_off.png'))
    radio(True).save(os.path.join(OUT, 'radio_on.png'))
    print('ok')


if __name__ == '__main__':
    main()
