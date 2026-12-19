# Gera as imagens das Instâncias (modules/game_instances) em data/images/game/instances:
#   button_blue.png / _hover / _down / button_disabled.png  botão Entrar no tamanho exato (BUTTON)
#   button_red.png / _hover / _down                         botão Sair da instância (BUTTON)
#   hud_red.png / _hover / _down                            botão Sair do painel em cima do mapa (HUD_BUTTON)
# e o botão do menu do topo (data/images/topbuttons/instances.png): portal em arco, linha branca 16x16.
#
# Uso (na raiz do client):  python tools/modern-ui/generate_instances.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402
import generate_pokewheel as pw  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'instances')
TOP = 16

BUTTON = (340, 36)  # InButton no instances.otui (largura da janela menos as margens)
HUD_BUTTON = (52, 22)  # InHudButton no instances.otui
RED_STATES = {
    'red': ((255, 120, 120), (226, 72, 72), (196, 48, 48)),
    'red_hover': ((255, 142, 142), (240, 88, 88), (214, 60, 60)),
    'red_down': ((222, 96, 96), (198, 58, 58), (170, 38, 38)),
}


def topbutton():
    c = Canvas(TOP, TOP, ss=8)
    white = (255, 255, 255, 255)
    # arco do portal com as duas colunas e a base
    c.arc(8, 7, 5.2, 180, 360, 1.6, white)
    c.line([(2.8, 7), (2.8, 14.2)], 1.6, white)
    c.line([(13.2, 7), (13.2, 14.2)], 1.6, white)
    c.line([(1.4, 14.4), (14.6, 14.4)], 1.6, white)
    # brilho do portal no meio
    c.circle(8, 9.4, 2.2, (255, 255, 255, 200))
    c.result().save(os.path.join(ROOT, 'data', 'images', 'topbuttons', 'instances.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    pw.OUT = OUT
    for name, stops in pw.BLUE_STATES.items():
        pw.button(name, stops, BUTTON)
    pw.button('button_disabled', pw.DISABLED, BUTTON)
    for name, stops in RED_STATES.items():
        pw.button('button_' + name, stops, BUTTON)
        pw.button('hud_' + name, stops, HUD_BUTTON)
    topbutton()


if __name__ == '__main__':
    main()
