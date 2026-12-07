"""Peças comuns dos geradores de mapa: caminhos, ids dos itens usados, a grade em memória e o pincel do RME de cada chão.

Os ids são do Tibia 8.6/10.98 do servidor, conferidos no items.xml, no walls.xml do RME e nos sprites do client.
"""
import os
import re

SERVER = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
MAP = os.path.join(SERVER, 'data', 'world', 'forgotten.otbm')
SPAWN = os.path.join(SERVER, 'data', 'world', 'forgotten-spawn.xml')
HOUSES = os.path.join(SERVER, 'data', 'world', 'forgotten-house.xml')

GRASS = 4526
GRASS_DECOR = [6216, 6217, 6218, 6219]  # tufos (itens, em cima da grama)
WATER = list(range(4608, 4614))
SAND = 231
DIRT = 103
STONE_TILE = 424
WOOD_FLOOR = 405
COUNTER = 1617
POTTED = [2104, 2106]
LAMP = 1479
TELEPORT = 1387
TREES = [2700, 2701, 2702, 2703, 2704, 2705, 2706, 2707, 2708]
BUSHES = [2767, 2768]
STONES = [3607, 3609, 3612, 3615, 3616, 3617, 3618, 3619, 3620, 3621, 3622]
BIG_ROCKS = [1285, 1293, 1295]
BLOCKING = set(TREES) | set(BUSHES) | set(STONES) | set(BIG_ROCKS) | {COUNTER, LAMP} | set(POTTED)


class Grid:
    """Mapa em memória: chão e itens de cada sqm, e as flags (zona de proteção)."""

    def __init__(self):
        self.ground = {}
        self.items = {}
        self.flags = {}

    def set(self, x, y, ground):
        self.ground[(x, y)] = ground
        self.items.pop((x, y), None)

    def add(self, x, y, item):
        self.items.setdefault((x, y), []).append(item)

    def blocked(self, x, y):
        g = self.ground.get((x, y))
        if g is None or g in WATER:
            return True
        return any(isinstance(it, int) and it in BLOCKING for it in self.items.get((x, y), []))


def brush_of(ground):
    """Pincel do RME de cada chão (para as bordas automáticas e a variação do chão, rme.py)."""
    if ground == GRASS:
        return 'grass'
    if ground in WATER:
        return 'sea'
    if ground == SAND:
        return 'sand'
    if ground == DIRT:
        return 'dirt'
    if ground == STONE_TILE:
        return 'gray stone tiles'
    if ground == WOOD_FLOOR:
        return 'wooden floor'
    return None


def strip_block(text, start, end):
    """Tira de um XML o bloco gerado entre os dois comentários marcadores."""
    return re.sub(re.escape(start) + r'.*?' + re.escape(end), '', text, flags=re.S)
