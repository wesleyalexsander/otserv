# Gera as imagens do sistema de TV (modules/game_tv) em data/images/game/tv:
#   button_blue.png / _hover / _down / button_disabled.png  botão principal da janela da câmera (BUTTON)
#   button_red.png / _hover / _down                         Encerrar transmissão (BUTTON)
#   modal_blue.png / _hover / _down                         Assistir no pedido de senha (MODAL_BUTTON)
#   hud_red.png / _hover / _down, hud_blue.png / ...        Sair e Canais no painel em cima do mapa (HUD_BUTTON)
#   icon_eye.png (14x14), live_dot.png (10x10)              espectadores e o ponto vermelho de ao vivo
#
# Uso (na raiz do client):  python tools/modern-ui/generate_tv.py
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from common import Canvas  # noqa: E402
import generate_instances as gi  # noqa: E402
import generate_pokewheel as pw  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OUT = os.path.join(ROOT, 'data', 'images', 'game', 'tv')

BUTTON = (340, 36)  # TvButton no setup.otui (largura da janela menos as margens)
MODAL_BUTTON = (150, 34)  # TvModalButton no tv.otui
HUD_BUTTON = (58, 22)  # TvHudButton no hud.otui


def eye():
    c = Canvas(14, 14, ss=8)
    white = (255, 255, 255, 255)
    c.ellipse(7, 7, 6.2, 3.8, outline=white, width=1.4)
    c.circle(7, 7, 2.3, white)
    c.result().save(os.path.join(OUT, 'icon_eye.png'))


def live_dot():
    c = Canvas(10, 10, ss=8)
    c.circle(5, 5, 4.6, (255, 90, 90, 90))
    c.circle(5, 5, 3.4, (255, 72, 72, 255))
    c.result().save(os.path.join(OUT, 'live_dot.png'))


def main():
    os.makedirs(OUT, exist_ok=True)
    pw.OUT = OUT
    for name, stops in pw.BLUE_STATES.items():
        pw.button(name, stops, BUTTON)
        pw.button(name.replace('button_', 'modal_'), stops, MODAL_BUTTON)
        pw.button(name.replace('button_', 'hud_'), stops, HUD_BUTTON)
    pw.button('button_disabled', pw.DISABLED, BUTTON)
    for name, stops in gi.RED_STATES.items():
        pw.button('button_' + name, stops, BUTTON)
        pw.button('hud_' + name, stops, HUD_BUTTON)
    eye()
    live_dot()


if __name__ == '__main__':
    main()
