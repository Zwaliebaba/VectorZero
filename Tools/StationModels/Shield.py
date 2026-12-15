"""The Shield: a magnetic field round the whole station, seen by the faint glow of the thin plasma it holds (D305).

The field itself cannot be seen. ShieldField is the shell where its plasma glows: a rounded capsule that hugs the
spire, 280 m across, its every face of the one glow material, which the game draws as light added over the
station and never as a solid (C-21). ShieldHoop is one hoop of emitters, kept at its number; the station no
longer places it.

Both parts are made for a station 600 m tall with its keel's foot at the origin, and the game stretches
them along the spire to the station it has.
"""

import math

from Kit import ACCENT, GLOW, Builder, Translate, Yaw

SHIELD_STATION_HEIGHT = 600.0
SHIELD_RADIUS = 130.0
SHIELD_RIBS = 6
# Where hoop k of a Shield of a given level stood, as a height on that 600 m station.
SHIELD_HOOP_SPACING = 100.0

# The capsule takes the lattice's envelope, from 25 m below the keel's foot to 25 m above the mast's head on the
# 600 m station, and is 280 m across (D305): a cylinder between two half spheres of its own radius.
SHIELD_FIELD_RADIUS = 140.0
SHIELD_FIELD_LOW = -25.0
SHIELD_FIELD_HIGH = 625.0
SHIELD_FIELD_SEGMENTS = 64
SHIELD_FIELD_CAP_RINGS = 12


def Around(_radius, _height, _count):
  angles = [2.0 * math.pi * index / _count for index in range(_count)]
  return [(_radius * math.cos(angle), _height, _radius * math.sin(angle)) for angle in angles]


def ShieldField():
  """The glowing shell, its faces outward: the game draws both sides, as a thin shell is seen from either."""
  b = Builder()
  straight = SHIELD_FIELD_HIGH - SHIELD_FIELD_LOW - 2.0 * SHIELD_FIELD_RADIUS
  with b.At(Translate(0.0, 0.5 * (SHIELD_FIELD_LOW + SHIELD_FIELD_HIGH), 0.0)):
    b.Capsule(SHIELD_FIELD_RADIUS, straight, SHIELD_FIELD_SEGMENTS, GLOW, _rings=SHIELD_FIELD_CAP_RINGS)
  return b


def ShieldHoop():
  """One hoop at the origin's height, with an emitter where it crosses each rib."""
  b = Builder()
  b.Polyline(Around(SHIELD_RADIUS, 0.0, 48), 1.1, ACCENT, _sides=3, _closed=True)
  for rib in range(SHIELD_RIBS):
    with b.At(Yaw(30.0 + 360.0 * rib / SHIELD_RIBS) @ Translate(SHIELD_RADIUS, 0.0, 0.0)):
      b.Lathe([(0.0, -3.0), (2.2, 0.0), (0.0, 3.0)], 4, ACCENT)
  return b


PARTS = {'ShieldField': ShieldField, 'ShieldHoop': ShieldHoop}
