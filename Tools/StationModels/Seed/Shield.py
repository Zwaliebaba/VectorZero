"""The Shield: a magnetic field round the whole station, seen by the faint glow of the thin plasma it holds (D305).

The field itself cannot be seen. ShieldField is the shell where its plasma glows: a rounded capsule that hugs the
spire, 280 m across, its every face of the one glow material, which the game draws as light added over the
station and never as a solid (C-21). ShieldCoil is one of the superconducting loops whose current makes the
field (D193): one a level, round the spire inside the capsule, thin and of the dark panel metal, so that it reads as
structure behind the glow and not as the Shield itself (D310), and no lamp.

Both parts are made for a station 600 m tall with its keel's foot at the origin, and the game stretches
them along the spire to the station it has.
"""

from Kit import GLOW, PANEL, Builder, Translate

SHIELD_STATION_HEIGHT = 600.0
# A coil: a loop 250 m across, inside the capsule and clear of every section and docked ship but the Dock's band,
# which Assembly.py keeps the coils out of; its winding and cryostat as one tube 1 m thick.
SHIELD_COIL_RADIUS = 125.0
SHIELD_COIL_TUBE_RADIUS = 0.5
SHIELD_COIL_SEGMENTS = 96
SHIELD_COIL_TUBE_SEGMENTS = 8

# The capsule takes the lattice's envelope, from 25 m below the keel's foot to 25 m above the mast's head on the
# 600 m station, and is 280 m across (D305): a cylinder between two half spheres of its own radius.
SHIELD_FIELD_RADIUS = 140.0
SHIELD_FIELD_LOW = -25.0
SHIELD_FIELD_HIGH = 625.0
SHIELD_FIELD_SEGMENTS = 64
SHIELD_FIELD_CAP_RINGS = 12


def ShieldField():
  """The glowing shell, its faces outward: the game draws both sides, as a thin shell is seen from either."""
  b = Builder()
  straight = SHIELD_FIELD_HIGH - SHIELD_FIELD_LOW - 2.0 * SHIELD_FIELD_RADIUS
  with b.At(Translate(0.0, 0.5 * (SHIELD_FIELD_LOW + SHIELD_FIELD_HIGH), 0.0)):
    b.Capsule(SHIELD_FIELD_RADIUS, straight, SHIELD_FIELD_SEGMENTS, GLOW, _rings=SHIELD_FIELD_CAP_RINGS)
  return b


def ShieldCoil():
  """One coil at the origin's height, round the spire's axis."""
  b = Builder()
  b.Torus(SHIELD_COIL_RADIUS, SHIELD_COIL_TUBE_RADIUS, SHIELD_COIL_SEGMENTS, SHIELD_COIL_TUBE_SEGMENTS, PANEL)
  return b


PARTS = {'ShieldField': ShieldField, 'ShieldCoil': ShieldCoil}
