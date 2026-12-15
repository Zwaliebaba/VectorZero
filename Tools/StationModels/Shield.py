"""The Shield: a faint lattice round the whole station. A level is a hoop of emitters on the lattice's ribs.

It carries no lamp: it is one material, the accent, and the game sets how bright the lattice is drawn.

Both parts are made for a station 600 m tall with its keel's foot at the origin, and the game stretches
them along the spire to the station it has.
"""

import math

from Kit import ACCENT, Builder, Translate, Yaw

SHIELD_STATION_HEIGHT = 600.0
SHIELD_RADIUS = 130.0
SHIELD_RIBS = 6
# A rib's line from below the keel to above the mast: (radius, height).
RIB_END = ((40.0, 105.0), (64.0, 96.0), (86.0, 82.0), (105.0, 62.0), (119.0, 38.0), (127.0, 14.0), (SHIELD_RADIUS, 0.0))
RIB_LINE = tuple((radius, 80.0 - rise) for radius, rise in RIB_END) + ((SHIELD_RADIUS, 300.0),) + tuple(
  (radius, 520.0 + rise) for radius, rise in reversed(RIB_END))
# Where hoop k of a Shield of a given level stands, as a height on that 600 m station.
SHIELD_HOOP_SPACING = 100.0


def Around(_radius, _height, _count):
  angles = [2.0 * math.pi * index / _count for index in range(_count)]
  return [(_radius * math.cos(angle), _height, _radius * math.sin(angle)) for angle in angles]


def ShieldFrame():
  b = Builder()
  for rib in range(SHIELD_RIBS):
    with b.At(Yaw(30.0 + 360.0 * rib / SHIELD_RIBS)):
      b.Polyline([(radius, height, 0.0) for radius, height in RIB_LINE], 0.9, ACCENT, _sides=3)
  b.Polyline(Around(RIB_LINE[0][0], RIB_LINE[0][1], 24), 0.9, ACCENT, _sides=3, _closed=True)
  b.Polyline(Around(RIB_LINE[-1][0], RIB_LINE[-1][1], 24), 0.9, ACCENT, _sides=3, _closed=True)
  return b


def ShieldHoop():
  """One hoop at the origin's height, with an emitter where it crosses each rib."""
  b = Builder()
  b.Polyline(Around(SHIELD_RADIUS, 0.0, 48), 1.1, ACCENT, _sides=3, _closed=True)
  for rib in range(SHIELD_RIBS):
    with b.At(Yaw(30.0 + 360.0 * rib / SHIELD_RIBS) @ Translate(SHIELD_RADIUS, 0.0, 0.0)):
      b.Lathe([(0.0, -3.0), (2.2, 0.0), (0.0, 3.0)], 4, ACCENT)
  return b


PARTS = {'ShieldFrame': ShieldFrame, 'ShieldHoop': ShieldHoop}
