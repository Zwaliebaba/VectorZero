#!/usr/bin/env python3
"""Writes the works on the ground (ADR-102): GameData/Models/MineHead.glb, MineBin.glb, IceStill.glb, IceTank.glb and
LifterFoot.glb, block models of plain walls that the station's plating covers.

usage: python3 Tools/StationModels/MakeWorks.py --write

The Mine is a head, with its headframe over the shaft, and a bin on a ring round it for each level; the Ice works is a
still with a tank for each level; the foot is the pad the lifter's cable comes down to, with its mast. Each stands on
y = 0, its middle on the axis, in metres. A model of the works is the owner's to edit like any other (README.md): run
this again only to begin one afresh, since it writes over the file. It needs no Blender.
"""

import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from GltfModel import ReadGltf  # noqa: E402

FOLDER = Path(__file__).resolve().parents[2] / 'GameData' / 'Models'
# The palette every file shares, as the station's files write it.
MATERIALS = {
  'hull': ([0.69, 0.671, 0.623, 1], 0.22, 0.36),
  'panel': ([0.077, 0.086, 0.099, 1], 0.55, 0.41),
  'lamp': ([0.88, 0.652, 0.363, 1], 0.05, 0.27),
  'truss': ([0.24, 0.245, 0.25, 1], 0.79, 0.325),
  'accent': ([0.16, 0.42, 0.66, 1], 0.34, 0.33),
}
LAMP_COLOR = [1.0, 0.669533, 0.257884]
LAMP_CANDELA = 9000.0
SIDES = 24


class Model:
  """A part in the making: triangles by material, and its lamps' lights."""

  def __init__(self, _name):
    self.name, self.faces, self.lights = _name, {}, []

  def Face(self, _material, _corners, _normals=None):
    # A convex face, its corners counter-clockwise seen from outside.
    if _normals is None:
      a, b, c = _corners[:3]
      u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
      n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
      length = math.sqrt(sum(k * k for k in n))
      _normals = [tuple(k / length for k in n)] * len(_corners)
    points, normals, indices = self.faces.setdefault(_material, ([], [], []))
    first = len(points)
    points += _corners
    normals += _normals
    for corner in range(1, len(_corners) - 1):
      indices += [first, first + corner, first + corner + 1]

  def Box(self, _material, _middle, _foot, _size, _turn=0.0, _taper=1.0):
    # On _foot, _size wide, high and deep, about _middle (x, z), turned about the axis; its top _taper as wide.
    wide, high, deep = _size
    c, s = math.cos(_turn), math.sin(_turn)

    def At(_x, _z, _y, _share):
      x, z = _x * wide * 0.5 * _share, _z * deep * 0.5 * _share
      return (_middle[0] + c * x + s * z, _y, _middle[1] - s * x + c * z)

    ring = ((-1, 1), (1, 1), (1, -1), (-1, -1))
    low = [At(x, z, _foot, 1.0) for x, z in ring]
    top = [At(x, z, _foot + high, _taper) for x, z in ring]
    for side in range(4):
      after = (side + 1) % 4
      self.Face(_material, [low[side], low[after], top[after], top[side]])
    self.Face(_material, top)
    self.Face(_material, low[::-1])

  def Drum(self, _material, _middle, _foot, _rings, _sides=SIDES):
    # Turned about an upright axis: _rings of (height over _foot, radius), closed at both ends where the radius is not 0.
    def At(_height, _radius, _side):
      angle = 2 * math.pi * _side / _sides
      return (_middle[0] + _radius * math.sin(angle), _foot + _height, _middle[1] + _radius * math.cos(angle))

    for (lowHeight, lowRadius), (highHeight, highRadius) in zip(_rings, _rings[1:]):
      length = math.hypot(highHeight - lowHeight, highRadius - lowRadius)
      out, up = (highHeight - lowHeight) / length, (lowRadius - highRadius) / length
      for side in range(_sides):
        normals = []
        for corner in (side, side + 1):
          angle = 2 * math.pi * corner / _sides
          normals.append((out * math.sin(angle), up, out * math.cos(angle)))
        corners = [At(lowHeight, lowRadius, side), At(lowHeight, lowRadius, side + 1), At(highHeight, highRadius, side + 1),
                   At(highHeight, highRadius, side)]
        around = [normals[0], normals[1], normals[1], normals[0]]
        if highRadius == 0:
          corners, around = corners[:3], around[:3]
        elif lowRadius == 0:
          corners, around = [corners[0], corners[2], corners[3]], [around[0], around[2], around[3]]
        self.Face(_material, corners, around)
    if _rings[-1][1] > 0:
      self.Face(_material, [At(*_rings[-1], side) for side in range(_sides)])
    if _rings[0][1] > 0:
      self.Face(_material, [At(*_rings[0], side) for side in range(_sides)][::-1])

  def Beam(self, _material, _start, _end, _width):
    # A square bar between two points.
    way = [_end[i] - _start[i] for i in range(3)]
    length = math.sqrt(sum(k * k for k in way))
    way = [k / length for k in way]
    side = (way[2], 0.0, -way[0]) if abs(way[1]) < 0.99 else (1.0, 0.0, 0.0)
    size = math.sqrt(sum(k * k for k in side))
    side = [k / size for k in side]
    up = (way[1] * side[2] - way[2] * side[1], way[2] * side[0] - way[0] * side[2], way[0] * side[1] - way[1] * side[0])
    half = _width * 0.5
    ring = [[(a * side[i] + b * up[i]) * half for i in range(3)] for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    low, top = [tuple(_start[i] + r[i] for i in range(3)) for r in ring], [tuple(_end[i] + r[i] for i in range(3)) for r in ring]
    for corner in range(4):
      after = (corner + 1) % 4
      self.Face(_material, [low[corner], low[after], top[after], top[corner]])
    self.Face(_material, top)
    self.Face(_material, low[::-1])

  def Tower(self, _middle, _foot, _height, _wide, _narrow, _bays, _bar):
    # Four posts leaning in, tied at each bay and braced across it.
    def Post(_corner, _share):
      half = (_wide + (_narrow - _wide) * _share) * 0.5
      x, z = ((-1, -1), (1, -1), (1, 1), (-1, 1))[_corner % 4]
      return (_middle[0] + x * half, _foot + _height * _share, _middle[1] + z * half)

    for corner in range(4):
      self.Beam('truss', Post(corner, 0.0), Post(corner, 1.0), _bar * 1.5)
      for bay in range(_bays):
        low, high = bay / _bays, (bay + 1) / _bays
        self.Beam('truss', Post(corner, high), Post(corner + 1, high), _bar)
        self.Beam('truss', Post(corner + bay, low), Post(corner + bay + 1, high), _bar)

  def Light(self, _at, _share=1.0):
    self.lights.append((_at, LAMP_CANDELA * _share))

  def Glb(self):
    names = [name for name in MATERIALS if name in self.faces]
    views, accessors, primitives, binary = [], [], [], b''

    def Add(_bytes, _target):
      nonlocal binary
      binary += b'\0' * (-len(binary) % 4)
      views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(_bytes), 'target': _target})
      binary += _bytes
      return len(views) - 1

    for name in names:
      points, normals, indices = self.faces[name]
      single = [struct.unpack('<3f', struct.pack('<3f', *point)) for point in points]
      first = len(accessors)
      accessors += [{'bufferView': Add(b''.join(struct.pack('<3f', *p) for p in points), 34962), 'componentType': 5126,
                     'count': len(points), 'type': 'VEC3', 'min': [min(p[axis] for p in single) for axis in range(3)],
                     'max': [max(p[axis] for p in single) for axis in range(3)]},
                    {'bufferView': Add(b''.join(struct.pack('<3f', *n) for n in normals), 34962), 'componentType': 5126,
                     'count': len(normals), 'type': 'VEC3'},
                    {'bufferView': Add(struct.pack(f'<{len(indices)}H', *indices), 34963), 'componentType': 5123,
                     'count': len(indices), 'type': 'SCALAR'}]
      primitives.append({'attributes': {'POSITION': first, 'NORMAL': first + 1}, 'indices': first + 2, 'material': len(primitives)})
    binary += b'\0' * (-len(binary) % 4)
    materials = []
    for name in names:
      color, metal, rough = MATERIALS[name]
      material = {'name': name, 'pbrMetallicRoughness': {'baseColorFactor': color, 'metallicFactor': metal, 'roughnessFactor': rough}}
      if name == 'lamp':
        material['emissiveFactor'] = color[:3]
      materials.append(material)
    document = {
      'asset': {'version': '2.0', 'generator': 'Tools/StationModels/MakeWorks.py'},
      'scene': 0, 'scenes': [{'nodes': list(range(1 + len(self.lights)))}],
      'nodes': [{'mesh': 0, 'name': self.name}] +
               [{'name': f'Light{at + 1}', 'translation': list(place), 'extensions': {'KHR_lights_punctual': {'light': at}}}
                for at, (place, _) in enumerate(self.lights)],
      'meshes': [{'name': self.name, 'primitives': primitives}],
      'materials': materials, 'accessors': accessors, 'bufferViews': views, 'buffers': [{'byteLength': len(binary)}],
    }
    if self.lights:
      document['extensionsUsed'] = ['KHR_lights_punctual']
      document['extensions'] = {
        'KHR_lights_punctual': {'lights': [{'type': 'point', 'color': LAMP_COLOR, 'intensity': candela} for _, candela in self.lights]}}
    text = json.dumps(document, separators=(',', ':')).encode()
    text += b' ' * (-len(text) % 4)
    body = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + binary
    return struct.pack('<III', 0x46546C67, 2, 12 + len(body)) + body


def Mast(_model, _x, _z, _height, _share=1.0):
  """A floodlight on its post, its lamp turned to the middle."""
  far = math.hypot(_x, _z)
  inX, inZ = -_x / far, -_z / far
  _model.Beam('truss', (_x, 0.0, _z), (_x, _height, _z), 0.7)
  _model.Box('lamp', (_x + inX * 1.2, _z + inZ * 1.2), _height - 1.2, (2.6, 1.4, 1.4), math.atan2(inX, inZ))
  _model.Light((_x + inX * 4.0, _height - 1.5, _z + inZ * 4.0), _share)


def MineHead():
  model = Model('MineHead')
  model.Box('panel', (0, 0), 0, (62, 2.5, 50))
  model.Box('hull', (-4, 3), 2.5, (40, 13, 28))
  model.Box('hull', (-6, 3), 15.5, (26, 8, 18), 0, 0.9)
  model.Box('panel', (-6, 3), 23.5, (12, 3, 8))
  model.Box('hull', (22, 13), 2.5, (13, 8, 14))
  model.Box('accent', (22, 13), 10.5, (13.4, 1.2, 14.4))
  # The headframe over the shaft, its wheels at its head and its back stays.
  model.Box('hull', (15, -11), 2.5, (17, 9, 17))
  model.Tower((15, -11), 11.5, 43, 13, 7, 5, 0.9)
  model.Box('hull', (15, -11), 54.5, (10, 5, 10))
  for z in (-14, -8):
    model.Drum('truss', (15, z), 59.5, ((0, 2.6), (1.2, 2.6)), 12)
  model.Beam('truss', (12, 54, -13), (-10, 15.5, -7), 1.3)
  model.Beam('truss', (12, 54, -9), (-10, 15.5, 1), 1.3)
  model.Beam('hull', (15, 59.5, -11), (15, 76, -11), 0.6)
  model.Box('lamp', (15, -11), 76, (1.4, 1.4, 1.4))
  # The gallery that carries the ore off.
  model.Beam('hull', (7, 13, -11), (-16, 20, 1), 4)
  for x in (-18, -8, 2):
    model.Box('lamp', (x, 17.3), 8.5, (5, 1.6, 0.5))
  model.Box('lamp', (15, -2.3), 7.5, (6, 1.6, 0.5))
  Mast(model, -28, 24, 15)
  Mast(model, 29, -23, 15)
  Mast(model, 30, 24, 13, 0.8)
  return model


def MineBin():
  # Its middle on the axis; the head lies toward -Z.
  model = Model('MineBin')
  model.Box('panel', (0, 0), 0, (20, 1.5, 20))
  for x in (-5, 5):
    for z in (-5, 5):
      model.Beam('truss', (x, 1.5, z), (x, 9, z), 1.2)
  model.Drum('hull', (0, 0), 5, ((0, 2.0), (6, 7.5), (19, 7.5), (21.5, 3.5), (23, 3.5)))
  model.Drum('accent', (0, 0), 20.2, ((0, 7.75), (1.3, 7.75)))
  model.Beam('hull', (0, 24.5, 0), (0, 19, -24), 2.6)
  model.Beam('truss', (0, 0, -20), (0, 19.5, -20), 1.2)
  model.Box('hull', (0, 13), 0, (9, 6, 7))
  model.Box('lamp', (0, 16.7), 3.6, (4, 1.2, 0.4))
  model.Light((0, 7, 21), 0.7)
  return model


def IceStill():
  model = Model('IceStill')
  model.Box('panel', (0, 0), 0, (48, 2.5, 42))
  model.Box('hull', (0, 4), 2.5, (34, 12, 22))
  model.Drum('hull', (-7, 4), 14.5, ((0, 7), (9, 7), (12.5, 4), (13.5, 1.5)))
  model.Drum('hull', (9, 4), 14.5, ((0, 4.6), (22, 4.6), (24, 2.5)))
  model.Drum('accent', (9, 4), 30, ((0, 4.9), (1.2, 4.9)))
  model.Tower((9, -12), 2.5, 40, 8, 5, 5, 0.8)
  model.Drum('hull', (9, -12), 2.5, ((0, 1.6), (44, 1.6)), 12)
  model.Beam('hull', (-7, 26, 4), (9, 30, -12), 1.8)
  model.Beam('hull', (9, 33, 4), (9, 33, -12), 1.8)
  model.Box('lamp', (9, -12), 46.5, (1.4, 1.4, 1.4))
  # The radiators that carry the still's heat off.
  for x in (-21, 21):
    model.Beam('truss', (x, 2.5, -6), (x, 12, -6), 1.2)
    for slat in range(5):
      model.Box('hull', (x, -17 + slat * 4.4), 6, (0.6, 14, 3.4))
  for x in (-11, 0, 11):
    model.Box('lamp', (x, 15.3), 8.5, (5, 1.6, 0.5))
  Mast(model, -24, 21, 14)
  Mast(model, 24, 21, 14)
  Mast(model, 0, -24, 14, 0.8)
  return model


def IceTank():
  # Its middle on the axis; the still lies toward -Z.
  model = Model('IceTank')
  model.Drum('panel', (0, 0), 0, ((0, 12), (1.5, 12)))
  model.Drum('hull', (0, 0), 1.5, ((0, 10), (14, 10), (17.6, 7.4), (19.4, 3.6), (19.9, 1.2)))
  model.Drum('accent', (0, 0), 12, ((0, 10.25), (1.2, 10.25)))
  model.Beam('hull', (0, 3, -9), (0, 3, -26), 1.8)
  model.Beam('truss', (0, 0, -17), (0, 3, -17), 1.2)
  model.Beam('truss', (7, 1.5, 8.6), (7, 18, 8.6), 0.7)
  model.Box('lamp', (0, 10.4), 5, (3, 1.4, 0.6))
  model.Light((0, 7, 15), 0.6)
  return model


def LifterFoot():
  model = Model('LifterFoot')
  model.Drum('panel', (0, 0), 0, ((0, 30), (3, 27)), 32)
  model.Drum('hull', (0, 0), 3, ((0, 17), (4, 15)), 32)
  model.Tower((0, 0), 7, 64, 14, 5, 7, 0.9)
  model.Box('hull', (0, 0), 70, (8, 5, 8))
  model.Box('accent', (0, 0), 75, (8.4, 1.2, 8.4))
  model.Box('lamp', (0, 0), 76.2, (2, 1.4, 2))
  for turn in range(3):
    angle = turn * 2 * math.pi / 3 + 0.5
    x, z = 22 * math.sin(angle), 22 * math.cos(angle)
    model.Box('hull', (x, z), 2.6, (12, 7, 8), angle)
    model.Box('lamp', (x * 1.205, z * 1.205), 5.2, (5, 1.4, 0.5), angle)
    model.Beam('truss', (x * 0.9, 9.6, z * 0.9), (x * 0.12, 40, z * 0.12), 0.9)
  Mast(model, -27, 14, 14)
  Mast(model, 26, 17, 14)
  Mast(model, 3, -31, 14, 0.8)
  return model


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__, file=sys.stderr)
    return 2
  for make in (MineHead, MineBin, IceStill, IceTank, LifterFoot):
    model = make()
    data = model.Glb()
    part = ReadGltf(data)
    (FOLDER / f'{model.name}.glb').write_bytes(data)
    print(f'{model.name}.glb: {len(data)} bytes, {len(part.vertices)} vertices, {len(part.indices) // 3} triangles, '
          f'bounds {[round(v, 1) for v in part.low]} {[round(v, 1) for v in part.high]}')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
