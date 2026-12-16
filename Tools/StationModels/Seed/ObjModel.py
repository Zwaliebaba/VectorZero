"""Reads the parts' OBJ files under the loader's rules, in plain Python: NeuronClient/ObjModel.cpp's mirror.

The game reads GameData/Models/<Part>.obj at startup (ADR-076). This module applies the same rules to the same text,
so that Check.py can say on Linux, without Blender and without building the game, whether every file reads clean.
It imports only the standard library. Each rule here is the C++ loader's, in the same order, so that the two give
the same table: the same vertices in the same order, the same indices and the same bounds, to the bit.

  Read      v, vn, f (v, v/vt, v//vn, v/vt/vn; negative indices; polygons of 3 or more corners), usemtl, comments.
  Ignored   vt, o, g, s, mtllib, l, and any other keyword.
  Polygons  triangulated by ear clipping in their best-fit plane (Newell's normal), concave ones included.
  Normals   a vn is made unit when it is off by more than 1e-5, and one of zero length is a fault; a face with no
            vn gets its flat normal.
  Corners   that share a position, a normal and a material are one vertex, in the order they are first used.
  Dropped   a triangle whose cross product is no longer than 1e-9 m^2, as Blender may export: counted, not refused.
  Faults    a material outside the seven, a face before any usemtl, an index out of range, a number that is not
            one, a part with no faces, a part with some faces of glow and some not, and the budget over all parts.
"""

import math
import re
import struct

MATERIAL_NAMES = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent', 'glow')
GLOW = MATERIAL_NAMES.index('glow')
BUDGET_VERTICES = 100_000
BUDGET_BYTES = 3_000_000
UNIT_TOLERANCE = 1.0e-5
# A triangle whose cross product is no longer than this, in square metres, has no area to draw.
DEGENERATE_CROSS_SQUARED = 1.0e-18

# The bytes the table takes as the old baked layout had it (ADR-072): what the budget counts.
HEADER_BYTES = 16
PART_BYTES = 48
VERTEX_BYTES = 28
INDEX_BYTES = 4

_NUMBER = re.compile(r'[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?|[+-]?(?:inf|infinity|nan)', re.IGNORECASE)
_INDEX = re.compile(r'-?\d+')


class ObjFault(Exception):
  """A file the loader refuses: its line, 0 for the file as a whole, and why."""

  def __init__(self, _line, _message):
    super().__init__(f'line {_line}: {_message}' if _line else _message)
    self.line = _line
    self.message = _message


class ObjPart:
  """One part as the loader reads it: its vertices (position, normal, material), its indices, its bounds."""

  def __init__(self):
    self.vertices = []
    self.indices = []
    self.low = (0.0, 0.0, 0.0)
    self.high = (0.0, 0.0, 0.0)
    self.dropped = 0
    self.glow = False


def F32(_value):
  """_value rounded to the nearest single, as the game holds it."""
  return struct.unpack('<f', struct.pack('<f', _value))[0]


def _Float(_token, _line):
  if _NUMBER.fullmatch(_token) is None:
    raise ObjFault(_line, f'"{_token}" is not a number')
  try:
    value = F32(float(_token))
  except OverflowError:
    raise ObjFault(_line, f'"{_token}" is not finite as a single') from None
  if not math.isfinite(value):
    raise ObjFault(_line, f'"{_token}" is not finite as a single')
  return value


def _Index(_token, _count, _what, _line):
  if _INDEX.fullmatch(_token) is None:
    raise ObjFault(_line, f'"{_token}" is not an index')
  index = int(_token)
  at = index - 1 if index > 0 else _count + index
  if index == 0 or at < 0 or at >= _count:
    raise ObjFault(_line, f'{_what} {index} names none of the {_count} defined before it')
  return at


def _Unit(_normal, _line):
  x, y, z = _normal
  length = math.sqrt(x * x + y * y + z * z)
  if not math.isfinite(length) or length == 0.0:
    raise ObjFault(_line, 'a normal of zero length')
  if abs(length - 1.0) <= UNIT_TOLERANCE:
    return _normal
  return (F32(x / length), F32(y / length), F32(z / length))


def _Newell(_points):
  nx = ny = nz = 0.0
  count = len(_points)
  for at in range(count):
    cx, cy, cz = _points[at]
    qx, qy, qz = _points[(at + 1) % count]
    nx += (cy - qy) * (cz + qz)
    ny += (cz - qz) * (cx + qx)
    nz += (cx - qx) * (cy + qy)
  return nx, ny, nz


def _EarClip(_points, _normal):
  """The polygon's triangles as triples of corner numbers, each wound as the polygon is."""
  count = len(_points)
  if count == 3:
    return [(0, 1, 2)]
  nx, ny, nz = _normal
  ax, ay, az = abs(nx), abs(ny), abs(nz)
  if ax > ay and ax > az:
    flat = [(p[1], p[2]) for p in _points]
    sign = 1.0 if nx > 0.0 else -1.0
  elif ay > az:
    flat = [(p[2], p[0]) for p in _points]
    sign = 1.0 if ny > 0.0 else -1.0
  else:
    flat = [(p[0], p[1]) for p in _points]
    sign = 1.0 if nz > 0.0 else -1.0

  def Cross(_a, _b, _c):
    a, b, c = flat[_a], flat[_b], flat[_c]
    return ((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) * sign

  def Inside(_p, _a, _b, _c):
    if flat[_p] in (flat[_a], flat[_b], flat[_c]):
      return False
    return Cross(_a, _b, _p) >= 0.0 and Cross(_b, _c, _p) >= 0.0 and Cross(_c, _a, _p) >= 0.0

  remaining = list(range(count))
  triangles = []
  while len(remaining) > 3:
    size = len(remaining)
    clipped = 1
    for step in range(size):
      at = (step + 1) % size
      a, b, c = remaining[(at + size - 1) % size], remaining[at], remaining[(at + 1) % size]
      if Cross(a, b, c) <= 0.0:
        continue
      if any(Inside(p, a, b, c) for p in remaining if p not in (a, b, c)):
        continue
      clipped = at
      break
    # No ear, as in a polygon that crosses itself: the corner after the first, so that the clipping still ends.
    triangles.append((remaining[(clipped + size - 1) % size], remaining[clipped], remaining[(clipped + 1) % size]))
    del remaining[clipped]
  triangles.append((remaining[0], remaining[1], remaining[2]))
  return triangles


def _Degenerate(_a, _b, _c):
  ux, uy, uz = _b[0] - _a[0], _b[1] - _a[1], _b[2] - _a[2]
  vx, vy, vz = _c[0] - _a[0], _c[1] - _a[1], _c[2] - _a[2]
  cx = uy * vz - uz * vy
  cy = uz * vx - ux * vz
  cz = ux * vy - uy * vx
  return cx * cx + cy * cy + cz * cz <= DEGENERATE_CROSS_SQUARED


def ReadObj(_text):
  """The part _text holds, read as the game reads it. Raises ObjFault, with its line, on what the game refuses."""
  positions = []
  normals = []
  material = None
  part = ObjPart()
  seen = {}
  firstGlow = None
  for number, raw in enumerate(_text.split('\n'), start=1):
    line = raw.split('#', 1)[0]
    words = line.split()
    if not words:
      continue
    keyword = words[0]
    if keyword == 'v':
      if len(words) < 4:
        raise ObjFault(number, 'a v needs three numbers')
      positions.append(tuple(_Float(word, number) for word in words[1:4]))
    elif keyword == 'vn':
      if len(words) != 4:
        raise ObjFault(number, 'a vn needs three numbers')
      normals.append(_Unit(tuple(_Float(word, number) for word in words[1:4]), number))
    elif keyword == 'usemtl':
      name = ' '.join(words[1:])
      if name not in MATERIAL_NAMES:
        raise ObjFault(number, f'material "{name}" is none of {" ".join(MATERIAL_NAMES)}')
      material = MATERIAL_NAMES.index(name)
    elif keyword == 'f':
      if material is None:
        raise ObjFault(number, 'a face before any usemtl')
      if len(words) < 4:
        raise ObjFault(number, 'a face needs three corners or more')
      corners = []
      for word in words[1:]:
        fields = word.split('/')
        if len(fields) > 3 or fields[0] == '':
          raise ObjFault(number, f'"{word}" is not a corner')
        position = positions[_Index(fields[0], len(positions), 'vertex', number)]
        normal = None
        if len(fields) == 3 and fields[2] != '':
          normal = normals[_Index(fields[2], len(normals), 'normal', number)]
        corners.append((position, normal))
      explicit = [normal is not None for _, normal in corners]
      if any(explicit) and not all(explicit):
        raise ObjFault(number, 'a face with a normal at some corners and none at others')
      points = [position for position, _ in corners]
      newell = _Newell(points)
      length = math.sqrt(newell[0] * newell[0] + newell[1] * newell[1] + newell[2] * newell[2])
      if length == 0.0 or not math.isfinite(length):
        part.dropped += len(points) - 2
        continue
      if not all(explicit):
        flat = (F32(newell[0] / length), F32(newell[1] / length), F32(newell[2] / length))
        corners = [(position, flat) for position, _ in corners]
      for a, b, c in _EarClip(points, newell):
        if _Degenerate(points[a], points[b], points[c]):
          part.dropped += 1
          continue
        glow = material == GLOW
        if firstGlow is None:
          firstGlow = glow
        elif glow != firstGlow:
          raise ObjFault(number, 'some faces of the part are glow and some are not')
        for corner in (a, b, c):
          key = (corners[corner][0], corners[corner][1], material)
          if key not in seen:
            seen[key] = len(part.vertices)
            part.vertices.append(key)
          part.indices.append(seen[key])
  if not part.indices:
    raise ObjFault(0, 'the part has no faces')
  part.glow = firstGlow
  low = list(part.vertices[0][0])
  high = list(part.vertices[0][0])
  for position, _, _ in part.vertices:
    for axis in range(3):
      if position[axis] < low[axis]:
        low[axis] = position[axis]
      if position[axis] > high[axis]:
        high[axis] = position[axis]
  part.low = tuple(low)
  part.high = tuple(high)
  return part


def TableBytes(_parts):
  """The parts, (partId, ObjPart) in order, laid out as the old baked table (ADR-072, "VZM1"): for the proof."""
  vertexCount = sum(len(part.vertices) for _, part in _parts)
  indexCount = sum(len(part.indices) for _, part in _parts)
  table = bytearray(struct.pack('<4sIII', b'VZM1', len(_parts), vertexCount, indexCount))
  firstIndex = 0
  baseVertex = 0
  for partId, part in _parts:
    table += struct.pack('<IIIi3f3fII', partId, firstIndex, len(part.indices), baseVertex, *part.low, *part.high, 0, 0)
    firstIndex += len(part.indices)
    baseVertex += len(part.vertices)
  for _, part in _parts:
    for position, normal, material in part.vertices:
      table += struct.pack('<3f3fI', *position, *normal, material)
  for _, part in _parts:
    for index in part.indices:
      table += struct.pack('<I', index)
  return bytes(table)


def TableSize(_partCount, _vertexCount, _indexCount):
  """What the budget counts: the bytes of the table, as the old baked layout had it."""
  return HEADER_BYTES + _partCount * PART_BYTES + _vertexCount * VERTEX_BYTES + _indexCount * INDEX_BYTES


def CheckBudget(_parts):
  """What is wrong with the parts, (name, ObjPart), against the budget over all of them: nothing, if within it."""
  vertexCount = 0
  indexCount = 0
  for count, (name, part) in enumerate(_parts, start=1):
    vertexCount += len(part.vertices)
    indexCount += len(part.indices)
    if vertexCount > BUDGET_VERTICES:
      return [f'{name}.obj: the parts so far have {vertexCount} vertices, over the budget of {BUDGET_VERTICES}']
    size = TableSize(count, vertexCount, indexCount)
    if size > BUDGET_BYTES:
      return [f'{name}.obj: the parts so far take {size} bytes, over the budget of {BUDGET_BYTES}']
  return []
