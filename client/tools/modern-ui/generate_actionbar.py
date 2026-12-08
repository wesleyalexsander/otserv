# Gera os ícones dos botões da barra de ações (modules/game_actionbar) em data/images/game/actionbar:
#   icon_prev.png / icon_next.png    seta para a esquerda / direita (atalho anterior / próximo)
#   icon_first.png / icon_last.png   seta com barra (primeiro / último atalho)
#   (ícones próprios em vez de girar no otui: a rotação do client não gira em volta do centro e desalinhava)
#   icon_lock.png / icon_unlock.png   cadeado fechado / aberto (barra travada / destravada)
# Todos brancos, 14px. Os botões em si usam o action.png do Poke Inventário (generate_pokeinventory.py).
#
# Uso (na raiz do client):  python tools/modern-ui/generate_actionbar.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from PIL import Image  # noqa: E402
from common import Canvas, WHITE, chevron  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'actionbar')


def icon_prev():
    c = Canvas(14, 14, ss=8)
    chevron(c, 7, 7, 6, 'left', 2.2, WHITE)
    return c.result()


def icon_first():
    c = Canvas(14, 14, ss=8)
    c.rrect(2.2, 2.4, 4.4, 11.6, 0.8, WHITE)
    chevron(c, 9, 7, 6, 'left', 2.2, WHITE)
    return c.result()


def lock(open_):
    c = Canvas(14, 14, ss=8)
    # alça: no aberto ela sobe e fica solta do lado direito
    if open_:
        c.arc(9.6, 4.6, 2.6, 180, 360, 1.7, WHITE)
        c.line([(12.2, 4.6), (12.2, 6.4)], 1.7, WHITE)
    else:
        c.arc(7, 5.4, 2.8, 180, 360, 1.7, WHITE)
        c.line([(4.2, 5.4), (4.2, 7)], 1.7, WHITE)
        c.line([(9.8, 5.4), (9.8, 7)], 1.7, WHITE)
    c.rrect(2.6, 6.6, 11.4, 12.6, 1.4, WHITE)
    # buraco da chave
    c.erase(lambda m: m.circle(7, 9.4, 1.0, WHITE))
    return c.result()


def main():
    os.makedirs(OUT, exist_ok=True)
    images = {
        'icon_prev': icon_prev(),
        'icon_first': icon_first(),
        'icon_next': icon_prev().transpose(Image.FLIP_LEFT_RIGHT),
        'icon_last': icon_first().transpose(Image.FLIP_LEFT_RIGHT),
        'icon_lock': lock(False),
        'icon_unlock': lock(True),
    }
    for name, image in images.items():
        image.save(os.path.join(OUT, name + '.png'))
        print('gerado', name)


if __name__ == '__main__':
    main()
