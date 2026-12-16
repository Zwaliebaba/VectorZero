"""Which parts make which module at which level, and where each stands: the table the game assembles from.

A placement is a part, the height of its origin above the module's foot in metres, its turn about the spire
in degrees, and a stretch along the spire (1 but for the build frame and the Shield). The turn is
right-handed about +Y: seen from above it is counter-clockwise, and it carries +X toward -Z.

README.md's table is printed from here: python3 Assembly.py
"""

from collections import namedtuple

from Array import ARRAY_MAST_HEIGHT, ARRAY_MAST_YAW_STEP, ARRAY_TIP_HEIGHT
from Command import COMMAND_CAP_HEIGHT, COMMAND_CORE_HEIGHT, COMMAND_DECK_HEIGHT
from Depot import DEPOT_TIER_HEIGHT
from Dock import DOCK_HUB_HEIGHT
from Frames import BUILD_FRAME_HEIGHT, COLLAR_HEIGHT
from Habitat import HABITAT_RING_HEIGHT
from Keel import KEEL_HEIGHT
from Lab import LAB_BOOM_HEIGHTS, LAB_BOOM_YAWS, LAB_CORE_HEIGHT
from Shield import SHIELD_FIELD_HIGH, SHIELD_FIELD_LOW, SHIELD_FIELD_RADIUS, SHIELD_STATION_HEIGHT
from Shipyard import SHIPYARD_BAY_HEIGHT, SHIPYARD_END_HEIGHT

Placement = namedtuple('Placement', 'part height yawDegrees stretch')

# The decks from the keel up. The Mine and the Ice works stand on the moon and have no part (D296).
STACK_ORDER = ('Depot', 'Shipyard', 'Habitat', 'Dock', 'Command', 'Lab', 'Array')
MAX_LEVELS = {'Depot': 6, 'Shipyard': 3, 'Habitat': 6, 'Dock': 5, 'Command': 5, 'Lab': 3, 'Array': 4, 'Shield': 5}
DOCK_ARM_YAW_STEP = 180.0
DEPOT_TIER_YAW_STEP = 60.0
FREE = 0
# How far the Shield's coils keep from the Dock's sections, above and below: its ships stand out 175 m along their
# arms and up to 24 m above and 12 m below them, past the coils' 125 m.
DOCK_CLEARANCE = 15.0


def Put(_part, _height=0.0, _yawDegrees=0.0, _stretch=1.0):
  return Placement(_part, _height, _yawDegrees, _stretch)


def Module(_kind, _level):
  """The placements of one module at a level, from its own foot, and its height. Level 0 is a free site."""
  if not 0 <= _level <= MAX_LEVELS[_kind]:
    raise ValueError(f'{_kind} has no level {_level}')
  if _level == FREE:
    return [Put('Collar')], COLLAR_HEIGHT
  if _kind == 'Depot':
    tiers = (_level + 1) // 2
    parts = [Put('DepotTier', DEPOT_TIER_HEIGHT * tier, DEPOT_TIER_YAW_STEP * tier) for tier in range(tiers)]
    for tank in range(_level):
      tier = tank // 2
      parts.append(Put('DepotTank', DEPOT_TIER_HEIGHT * tier, DEPOT_TIER_YAW_STEP * tier + 180.0 * (tank % 2)))
    return parts, DEPOT_TIER_HEIGHT * tiers
  if _kind == 'Shipyard':
    parts = [Put('ShipyardEnd')]
    parts += [Put('ShipyardBay', SHIPYARD_END_HEIGHT + SHIPYARD_BAY_HEIGHT * bay) for bay in range(_level)]
    top = SHIPYARD_END_HEIGHT + SHIPYARD_BAY_HEIGHT * _level
    return parts + [Put('ShipyardEnd', top)], top + SHIPYARD_END_HEIGHT
  if _kind == 'Habitat':
    return [Put('HabitatRing', HABITAT_RING_HEIGHT * ring) for ring in range(_level)], HABITAT_RING_HEIGHT * _level
  if _kind == 'Dock':
    # The first arm is the topmost, so that the Dock grows down the spire and its head stays under Command.
    parts = []
    for arm in range(_level):
      height = DOCK_HUB_HEIGHT * (_level - 1 - arm)
      parts += [Put('DockHub', height), Put('DockArm', height, DOCK_ARM_YAW_STEP * arm)]
    return parts, DOCK_HUB_HEIGHT * _level
  if _kind == 'Command':
    parts = [Put('CommandCore')]
    parts += [Put('CommandDeck', COMMAND_CORE_HEIGHT + COMMAND_DECK_HEIGHT * deck) for deck in range(_level - 1)]
    top = COMMAND_CORE_HEIGHT + COMMAND_DECK_HEIGHT * (_level - 1)
    return parts + [Put('CommandCap', top)], top + COMMAND_CAP_HEIGHT
  if _kind == 'Lab':
    booms = [Put('LabBoom', LAB_BOOM_HEIGHTS[boom], LAB_BOOM_YAWS[boom]) for boom in range(_level)]
    return [Put('LabCore')] + booms, LAB_CORE_HEIGHT
  if _kind == 'Array':
    parts = [Put('ArrayMast', ARRAY_MAST_HEIGHT * mast, ARRAY_MAST_YAW_STEP * mast) for mast in range(_level)]
    top = ARRAY_MAST_HEIGHT * _level
    return parts + [Put('ArrayTip', top)], top + ARRAY_TIP_HEIGHT
  raise ValueError(f'{_kind} is not a section of the station')


def Station(_levels, _building=(), _shield=0):
  """A whole station from the keel up.

  _levels gives each module of STACK_ORDER its level, 0 for a free site; a module left out has no place yet.
  _building names the modules with a build frame round them. Returns the placements and the station's height.
  """
  parts = [Put('Keel')]
  height = KEEL_HEIGHT
  dock = None
  for kind in STACK_ORDER:
    if kind not in _levels:
      continue
    placed, tall = Module(kind, _levels[kind])
    if kind == 'Dock' and _levels[kind] != FREE:
      dock = (height - DOCK_CLEARANCE, height + tall + DOCK_CLEARANCE)
    parts += [Put(part.part, height + part.height, part.yawDegrees, part.stretch) for part in placed]
    if kind in _building:
      parts.append(Put('BuildFrame', height, 0.0, tall / BUILD_FRAME_HEIGHT))
    height += tall
  if _shield:
    # The field's glow, stretched to the station, and its coils, one a level (C-21).
    stretch = height / SHIELD_STATION_HEIGHT
    parts.append(Put('ShieldField', 0.0, 0.0, stretch))
    parts += [Put('ShieldCoil', at) for at in CoilHeights(height, _shield, dock)]
  return parts, height


def CoilHeights(_stationHeight, _level, _dock=None):
  """Where the Shield's _level coils stand: evenly along the capsule's straight length, as a long coil's turns are,
  each in the middle of an equal share of it, and none in the Dock's band (_dock, low and high), which the shares
  step over. The capsule is stretched with the station; a coil is not."""
  stretch = _stationHeight / SHIELD_STATION_HEIGHT
  low = (SHIELD_FIELD_LOW + SHIELD_FIELD_RADIUS) * stretch
  high = (SHIELD_FIELD_HIGH - SHIELD_FIELD_RADIUS) * stretch
  below = max(0.0, min(_dock[0], high) - low) if _dock else high - low
  above = max(0.0, high - max(_dock[1], low)) if _dock else 0.0
  heights = []
  for coil in range(_level):
    share = (coil + 0.5) / _level * (below + above)
    heights.append(low + share if share < below else max(_dock[1], low) + share - below)
  return heights


HOME_AT_COMMAND_1 = {'Depot': FREE, 'Shipyard': FREE, 'Habitat': FREE, 'Command': 1}
HOME_FULL = {'Depot': 6, 'Shipyard': 3, 'Habitat': 6, 'Dock': 5, 'Command': 5, 'Lab': 3, 'Array': 4}


def Table():
  """README.md's table of modules, as Markdown."""
  lines = ['| Module | Level | Parts | Height, m | Lamps |', '|---|---|---|---|---|']
  lamps = {'DepotTank': 2, 'ShipyardBay': 2, 'HabitatRing': 2, 'DockArm': 2, 'CommandCore': 2, 'CommandDeck': 2,
           'LabBoom': 2, 'ArrayMast': 2}
  for kind in reversed(STACK_ORDER):
    for level in range(1, MAX_LEVELS[kind] + 1):
      placed, tall = Module(kind, level)
      counts = {}
      for part in placed:
        counts[part.part] = counts.get(part.part, 0) + 1
      listed = ' + '.join(name if count == 1 else f'{count} {name}' for name, count in counts.items())
      lit = sum(lamps.get(name, 0) * count for name, count in counts.items())
      lines.append(f'| {kind} | {level} | {listed} | {tall:g} | {lit} |')
  return '\n'.join(lines)


if __name__ == '__main__':
  print(Table())
  for name, levels in (('at Command 1', HOME_AT_COMMAND_1), ('full', HOME_FULL)):
    print(f'\nThe home station {name}: {Station(levels)[1]:g} m')
