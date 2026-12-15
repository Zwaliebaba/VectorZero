"""Writes the plain station parts of the spike (C-14, ADR-072): no Blender, only this script.

It writes NeuronClient/Model/StationParts.bin, the baked table the game draws, and NeuronClient/StationParts.h, the
enum of its parts, in the layout ADR-072 records. The Blender scripts of C-15 replace both files through the same layout.

The parts are plain on purpose: an eight-sided section, a tank, a truss arm, a collar and a dart-like hull. Conventions
are glTF's: metres, right-handed, +Y up the spire, a front face counter-clockwise. A part that stacks has its origin on
the axis at its lower face; the dart's origin is its centre and its nose points to -Z.

The same input gives the same bytes on every run and every machine: there is no clock, no random number and no call into
the C library's trigonometry, whose last bit differs between libraries. Every angle is a multiple of 22.5 degrees, built
from square roots, which IEEE 754 rounds one way only.

  python3 Tools/StationModels/PlainSpire.py            # write both files
  python3 Tools/StationModels/PlainSpire.py --check    # exit 1 if either file differs from what would be written
"""

import argparse
import math
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
TABLE = ROOT / 'NeuronClient' / 'Model' / 'StationParts.bin'
HEADER = ROOT / 'NeuronClient' / 'StationParts.h'

MAGIC = b'VZM1'
VERTEX_BUDGET = 100_000
BYTE_BUDGET = 3 * 1024 * 1024

HULL, PANEL, GLASS, LAMP, TRUSS, ACCENT = range(6)

# The parts, in the order of their ids. A name is the enumerator StationParts.h gives it.
PART_NAMES = ['Section', 'Tank', 'TrussArm', 'Collar', 'Dart']

# cos and sin of k x 22.5 degrees for k = 0..15, from square roots alone.
_C45 = math.sqrt(0.5)
_C22 = math.sqrt((1.0 + _C45) / 2.0)
_S22 = math.sqrt((1.0 - _C45) / 2.0)
_QUARTER = [(1.0, 0.0), (_C22, _S22), (_C45, _C45), (_S22, _C22)]
CIRCLE = []
for quadrant in range(4):
  for cosine, sine in _QUARTER:
    for _ in range(quadrant):
      cosine, sine = -sine, cosine
    CIRCLE.append((cosine, sine))


def Sub(_a, _b):
  return (_a[0] - _b[0], _a[1] - _b[1], _a[2] - _b[2])


def Add(_a, _b):
  return (_a[0] + _b[0], _a[1] + _b[1], _a[2] + _b[2])


def Scale(_a, _s):
  return (_a[0] * _s, _a[1] * _s, _a[2] * _s)


def Dot(_a, _b):
  return _a[0] * _b[0] + _a[1] * _b[1] + _a[2] * _b[2]


def Cross(_a, _b):
  return (_a[1] * _b[2] - _a[2] * _b[1], _a[2] * _b[0] - _a[0] * _b[2], _a[0] * _b[1] - _a[1] * _b[0])


def Unit(_a):
  length = math.sqrt(Dot(_a, _a))
  return (_a[0] / length, _a[1] / length, _a[2] / length)


class Part:
  """One part: flat-shaded faces, each with vertices of its own, so that an edge stays an edge under the light."""

  def __init__(self):
    self.vertices = []  # (position, normal, material)
    self.indices = []

  def Face(self, _points, _material, _inside):
    """A flat convex polygon, wound so that it faces away from _inside, a point on the inner side of its plane."""
    normal = Unit(Cross(Sub(_points[1], _points[0]), Sub(_points[2], _points[0])))
    if Dot(normal, Sub(_points[0], _inside)) < 0.0:
      _points = list(reversed(_points))
      normal = Scale(normal, -1.0)
    first = len(self.vertices)
    for point in _points:
      self.vertices.append((point, normal, _material))
    for corner in range(1, len(_points) - 1):
      self.indices += [first, first + corner, first + corner + 1]

  def Prism(self, _sides, _radius, _y0, _y1, _material, _capMaterial=None, _step=1):
    """A prism about the Y axis with _sides sides (8 or 16), its corners at _radius, closed at both ends."""
    step = (16 // _sides) * _step
    ring = [(CIRCLE[k][0] * _radius, CIRCLE[k][1] * _radius) for k in range(0, 16, step)]
    inside = (0.0, (_y0 + _y1) / 2.0, 0.0)
    count = len(ring)
    for side in range(count):
      (x0, z0), (x1, z1) = ring[side], ring[(side + 1) % count]
      self.Face([(x0, _y0, z0), (x1, _y0, z1), (x1, _y1, z1), (x0, _y1, z0)], _material, inside)
    cap = _material if _capMaterial is None else _capMaterial
    self.Face([(x, _y0, z) for x, z in ring], cap, inside)
    self.Face([(x, _y1, z) for x, z in ring], cap, inside)

  def Ring(self, _sides, _inner, _outer, _y0, _y1, _material, _outerMaterial=None):
    """A prism with a hole through it: the collar."""
    step = 16 // _sides
    circle = [CIRCLE[k] for k in range(0, 16, step)]
    count = len(circle)
    outer = _material if _outerMaterial is None else _outerMaterial
    middle = (_y0 + _y1) / 2.0
    between = (_inner + _outer) / 2.0
    for side in range(count):
      (c0, s0), (c1, s1) = circle[side], circle[(side + 1) % count]
      inside = ((c0 + c1) / 2.0 * between, middle, (s0 + s1) / 2.0 * between)
      a0, a1 = (c0 * _outer, s0 * _outer), (c1 * _outer, s1 * _outer)
      b0, b1 = (c0 * _inner, s0 * _inner), (c1 * _inner, s1 * _inner)
      self.Face([(a0[0], _y0, a0[1]), (a1[0], _y0, a1[1]), (a1[0], _y1, a1[1]), (a0[0], _y1, a0[1])], outer, inside)
      self.Face([(b0[0], _y0, b0[1]), (b1[0], _y0, b1[1]), (b1[0], _y1, b1[1]), (b0[0], _y1, b0[1])], _material, inside)
      self.Face([(a0[0], _y1, a0[1]), (a1[0], _y1, a1[1]), (b1[0], _y1, b1[1]), (b0[0], _y1, b0[1])], _material, inside)
      self.Face([(a0[0], _y0, a0[1]), (a1[0], _y0, a1[1]), (b1[0], _y0, b1[1]), (b0[0], _y0, b0[1])], _material, inside)

  def Plate(self, _side, _radius, _across0, _across1, _y0, _y1, _material, _proudMeters=0.15):
    """A flat plate on side _side of an eight-sided prism of _radius: from _across0 to _across1 of the side's width,
    each 0 to 1, and from _y0 to _y1, standing _proudMeters off the side so that it is not in the side's own plane."""
    (c0, s0), (c1, s1) = CIRCLE[_side * 2], CIRCLE[(_side * 2 + 2) % 16]
    corner0, corner1 = (c0 * _radius, s0 * _radius), (c1 * _radius, s1 * _radius)
    out = Unit((corner0[0] + corner1[0], 0.0, corner0[1] + corner1[1]))
    lift = Scale(out, _proudMeters)

    def At(_across, _y):
      x = corner0[0] + (corner1[0] - corner0[0]) * _across
      z = corner0[1] + (corner1[1] - corner0[1]) * _across
      return Add((x, _y, z), lift)

    self.Face([At(_across0, _y0), At(_across1, _y0), At(_across1, _y1), At(_across0, _y1)], _material, (0.0, _y0, 0.0))

  def Box(self, _low, _high, _material):
    (x0, y0, z0), (x1, y1, z1) = _low, _high
    self.Strut(((x0 + x1) / 2.0, y0, (z0 + z1) / 2.0), ((x0 + x1) / 2.0, y1, (z0 + z1) / 2.0), x1 - x0, _material, z1 - z0)

  def Strut(self, _from, _to, _width, _material, _depth=None):
    """A square bar from _from to _to, _width across (and _depth the other way, if it differs)."""
    along = Unit(Sub(_to, _from))
    # A side direction that is never parallel to the bar: the axis the bar leans on least.
    least = min(range(3), key=lambda axis: (abs(along[axis]), axis))
    seed = tuple(1.0 if axis == least else 0.0 for axis in range(3))
    side = Unit(Cross(along, seed))
    other = Cross(along, side)
    if along[1] == 1.0 or along[1] == -1.0:
      side, other = (1.0, 0.0, 0.0), (0.0, 0.0, 1.0)
    half = Scale(side, _width / 2.0)
    halfOther = Scale(other, (_width if _depth is None else _depth) / 2.0)
    corners = [Add(half, halfOther), Sub(half, halfOther), Sub(Scale(half, -1.0), halfOther), Sub(halfOther, half)]
    inside = Scale(Add(_from, _to), 0.5)
    for corner in range(4):
      a, b = corners[corner], corners[(corner + 1) % 4]
      self.Face([Add(_from, a), Add(_from, b), Add(_to, b), Add(_to, a)], _material, inside)
    self.Face([Add(_from, corner) for corner in corners], _material, inside)
    self.Face([Add(_to, corner) for corner in corners], _material, inside)


SECTION_RADIUS = 24.0
SECTION_HEIGHT = 40.0


def Section():
  """A deck of the spire: an eight-sided drum, 40 m tall, with a panel on every side, windows on four and lamps on four."""
  part = Part()
  part.Prism(8, SECTION_RADIUS, 0.0, SECTION_HEIGHT, HULL)
  # A band round the top, a little proud of the drum.
  part.Ring(8, SECTION_RADIUS - 0.5, SECTION_RADIUS + 0.6, 35.0, 37.0, ACCENT)
  for side in range(8):
    part.Plate(side, SECTION_RADIUS, 0.12, 0.88, 4.0, 31.0, PANEL)
    if side % 2 == 0:
      for row in range(3):
        for window in range(4):
          left = 0.2 + 0.16 * window
          part.Plate(side, SECTION_RADIUS, left, left + 0.1, 9.0 + 7.0 * row, 12.0 + 7.0 * row, GLASS, 0.3)
    else:
      part.Plate(side, SECTION_RADIUS, 0.3, 0.7, 26.0, 27.2, LAMP, 0.3)
      part.Plate(side, SECTION_RADIUS, 0.46, 0.54, 7.0, 20.0, LAMP, 0.3)
  return part


def Tank():
  """A store of the Depot: a sixteen-sided tank 30 m tall, with a neck at each end and a lamp at its waist."""
  part = Part()
  part.Prism(16, 7.0, 2.0, 28.0, PANEL, HULL)
  part.Prism(8, 4.0, 0.0, 2.0, HULL)
  part.Prism(8, 4.0, 28.0, 30.0, HULL)
  part.Ring(16, 6.8, 7.3, 14.0, 16.0, ACCENT)
  part.Box((-0.6, 20.0, 6.9), (0.6, 24.0, 7.25), LAMP)
  return part


def TrussArm():
  """An arm of the Dock: 80 m of lattice along +X from its root, 6 m square, with a berth plate and a lamp at its tip."""
  part = Part()
  length, half, bar, bays = 80.0, 3.0, 0.5, 10
  corners = [(half, half), (half, -half), (-half, -half), (-half, half)]
  for y, z in corners:
    part.Strut((0.0, y, z), (length, y, z), bar, TRUSS)
  bay = length / bays
  for index in range(bays + 1):
    x = bay * index
    for corner in range(4):
      (y0, z0), (y1, z1) = corners[corner], corners[(corner + 1) % 4]
      part.Strut((x, y0, z0), (x, y1, z1), bar * 0.8, TRUSS)
      if index < bays:
        # A diagonal a bay, leaning the other way on every second bay.
        near, far = (x, x + bay) if index % 2 == 0 else (x + bay, x)
        part.Strut((near, y0, z0), (far, y1, z1), bar * 0.6, TRUSS)
  part.Box((length - 0.4, -4.5, -4.5), (length + 0.6, 4.5, 4.5), ACCENT)
  part.Box((length + 0.6, -0.8, -0.8), (length + 1.0, 0.8, 0.8), LAMP)
  return part


def Collar():
  """A free site: an eight-sided ring that stands round the spire, 6 m tall, with a lamp on every second side."""
  part = Part()
  part.Ring(8, SECTION_RADIUS + 1.0, SECTION_RADIUS + 6.0, 0.0, 6.0, HULL, ACCENT)
  for side in range(0, 8, 2):
    part.Plate(side, SECTION_RADIUS + 6.0, 0.4, 0.6, 2.0, 4.0, LAMP, 0.2)
  return part


def Dart():
  """A small ship: a dart 40 m long, its nose toward -Z, with a canopy, two fins and a lamp at its tail."""
  part = Part()
  inside = (0.0, 0.3, 6.0)
  nose = (0.0, 0.0, -20.0)
  left, right = (-9.0, -0.5, 14.0), (9.0, -0.5, 14.0)
  top, keel = (0.0, 4.0, 8.0), (0.0, -2.5, 10.0)
  tail = (0.0, 0.8, 20.0)
  part.Face([nose, top, left], HULL, inside)
  part.Face([nose, right, top], HULL, inside)
  part.Face([nose, left, keel], PANEL, inside)
  part.Face([nose, keel, right], PANEL, inside)
  part.Face([top, tail, left], HULL, inside)
  part.Face([top, right, tail], HULL, inside)
  part.Face([keel, left, tail], PANEL, inside)
  part.Face([keel, tail, right], PANEL, inside)
  # The canopy, on the two upper faces of the nose, a little above them.
  for sign in (-1.0, 1.0):
    wing = left if sign < 0.0 else right
    normal = Unit(Cross(Sub(top, nose), Sub(wing, nose)))
    if normal[1] < 0.0:
      normal = Scale(normal, -1.0)
    lift = Scale(normal, 0.12)

    def On(_a, _b, _c, _lift=lift, _wing=wing):
      point = Add(Add(Scale(nose, _a), Scale(top, _b)), Scale(_wing, _c))
      return Add(point, _lift)

    part.Face([On(0.55, 0.40, 0.05), On(0.30, 0.65, 0.05), On(0.30, 0.50, 0.20), On(0.50, 0.32, 0.18)], GLASS, inside)
  # A fin a side, and the lamp at the tail.
  for sign in (-1.0, 1.0):
    part.Strut((sign * 6.0, 0.4, 12.0), (sign * 7.5, 4.5, 17.0), 0.5, ACCENT, 2.5)
  part.Box((-0.7, 0.3, 19.2), (0.7, 1.3, 20.4), LAMP)
  return part


BUILDERS = [Section, Tank, TrussArm, Collar, Dart]


def Number(_value):
  """A coordinate as it is written: to a tenth of a millimetre, and never a negative zero."""
  return round(_value, 4) + 0.0


def BuildTable():
  parts = [build() for build in BUILDERS]
  records, vertices, indices = [], [], []
  for part_id, part in enumerate(parts):
    positions = [tuple(Number(axis) for axis in position) for position, _, _ in part.vertices]
    low = tuple(min(position[axis] for position in positions) for axis in range(3))
    high = tuple(max(position[axis] for position in positions) for axis in range(3))
    assert len(part.indices) % 3 == 0 and max(part.indices) < len(part.vertices)
    records.append(struct.pack('<IIIi3f3f2I', part_id, len(indices), len(part.indices), len(vertices), *low, *high, 0, 0))
    for position, (_, normal, material) in zip(positions, part.vertices):
      # A normal is unit length as a float: it is normalized again after it is rounded.
      rounded = Unit(tuple(Number(axis) for axis in normal))
      vertices.append(struct.pack('<3f3fI', *position, *(axis + 0.0 for axis in rounded), material))
    indices += part.indices
  table = MAGIC + struct.pack('<III', len(records), len(vertices), len(indices))
  table += b''.join(records) + b''.join(vertices) + struct.pack(f'<{len(indices)}I', *indices)
  assert len(vertices) <= VERTEX_BUDGET and len(table) <= BYTE_BUDGET, 'over the budget of ADR-072'
  return table, len(vertices), len(indices)


def BuildHeader():
  lines = [
    '#pragma once',
    '',
    '// Written by Tools/StationModels/PlainSpire.py together with Model/StationParts.bin (ADR-072). Do not edit it: change',
    '// the tool and run it, so that the names here and the ids in the table cannot disagree.',
    '',
    '#include <cstdint>',
    '',
    'namespace NeuronClient',
    '{',
    '',
    "/// The parts of the baked table, by the partId each of its records carries.",
    'enum class StationPart : std::uint32_t',
    '{',
  ]
  lines += [f'  {name} = {index},' for index, name in enumerate(PART_NAMES)]
  lines += ['};', '', '} // namespace NeuronClient', '']
  # CRLF, as every C++ file of the tree has in the working copy (.gitattributes).
  return '\r\n'.join(lines).encode('ascii')


def main() -> int:
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('--check', action='store_true', help='write nothing; exit 1 if a file differs from what would be written')
  args = parser.parse_args()

  table, vertex_count, index_count = BuildTable()
  outputs = {TABLE: table, HEADER: BuildHeader()}
  if args.check:
    stale = [path for path, data in outputs.items() if not path.exists() or path.read_bytes() != data]
    for path in stale:
      print(f'{path.relative_to(ROOT)} is not what PlainSpire.py writes; run it.', file=sys.stderr)
    return 1 if stale else 0
  for path, data in outputs.items():
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
  print(f'{TABLE.relative_to(ROOT)}: {len(PART_NAMES)} parts, {vertex_count} vertices, {index_count} indices, {len(table)} bytes.')
  return 0


if __name__ == '__main__':
  sys.exit(main())
