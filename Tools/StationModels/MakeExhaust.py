#!/usr/bin/env python3
"""Writes the seat's ship's exhaust (C-36): GameData/Models/Exhaust.glb, measured from GameData/Models/SeatShip.glb.

usage: python3 Tools/StationModels/MakeExhaust.py [--check]

The exhaust is the light of a burning engine, all of the glow material, so it is drawn by the glow's pass after the
solids, as light added, behind their depth and from both sides (MeshGlowPS.hlsl). It is not a shape the light has: it
is the surfaces the pixel shader is run on.
  - Two shells over the nozzle's bell, 4 cm off its walls, outside it and inside it, and a disc over its throat: the hot
    metal of a radiatively cooled bell, and the gas inside it, are drawn on them.
  - A cone from the bell's exit, about the plume: r = PROXY_SHARE (R_e + z tan ALPHA) out to z = PROXY_LENGTH R_e, R_e the
    exit's inner radius. The shader works out the light along each line of sight through it; the cone only has to hold
    every pixel where that light is seen.
The file is in the exhaust's own frame: its origin the middle of the bell's exit, its +Z downstream, out of the tail,
the ship's +Z. The game places it on the ship at the exit's height, SEAT_SHIP_NOZZLE_EXIT_METERS (GameApp/Arrival.h).

The nozzle is measured from SeatShip.glb, never by eye. It is what stands near the axis aft of the last face of the hull
material; its inner wall is its faces that look at the axis; the throat is the wall's narrowest point, the exit its
farthest aft, and the outer envelope the farthest any of its faces stands from the axis at each height between, the
stiffening bands and the lip among them. The figures are kept
to the millimetre, and MeshGlowPS.hlsl and Arrival.h repeat them: Check.py holds the three equal to what this script
measures, and the file equal to what it writes. Run it again after the owner reshapes the ship's engine.
It needs no Blender.
"""

import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from GltfModel import ReadGltf  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
SHIP = ROOT / 'GameData' / 'Models' / 'SeatShip.glb'
OUT = ROOT / 'GameData' / 'Models' / 'Exhaust.glb'

# The plume's spread (MeshGlowPS.hlsl): its density falls to 1/e at ALPHA from the axis, tan ALPHA = 1. Simons' model of
# a free expansion into vacuum gives that density's 1/e half-angle as 46 and 43 degrees for this bell's exit, Mach 2.77
# and 2.86 at an area ratio of 4.92, for gases of gamma 1.2 and 1.25.
TAN_ALPHA = 1.0
# The cone holds the plume to PROXY_SHARE times its width: there its light is exp(-2 x 2.5²), 4e-6 of the axis's.
PROXY_SHARE = 2.5
# And out to where the plume is PROXY_LENGTH + 1 exit radii wide: its light there is 1/8⁴ of the exit's.
PROXY_LENGTH = 7.0
# How far the shells stand off the bell's walls, and how many faces round they have.
SHELL_METERS = 0.04
SEGMENTS = 32
PROXY_SEGMENTS = 24
# The nozzle: the ship's faces near its axis aft of its hull.
NEAR_AXIS_METERS = 2.2
HULL = 0  # the hull material: the nozzle stands aft of its last face
INWARD = -0.9  # a face's normal turned toward the axis at least this much is the bell's inner wall


def Millimetres(_value):
  return round(_value * 1000.0) / 1000.0


def MeasureNozzle(_part):
  """The bell of _part, a ship with its engine on its axis toward +Z: (throat z, throat r, exit z, exit r, envelope)."""
  aft = max(position[2] for position, _, material in _part.vertices if material == HULL)
  inner = []
  near = []
  for position, normal, _ in _part.vertices:
    radius = math.hypot(position[0], position[1])
    if position[2] <= aft or radius >= NEAR_AXIS_METERS or radius < 1e-6:
      continue
    near.append((position[2], radius))
    if (normal[0] * position[0] + normal[1] * position[1]) / radius < INWARD:
      inner.append((position[2], radius))
  throat = min(inner, key=lambda _at: (_at[1], _at[0]))
  exit = max(inner)
  heights = sorted({round(z, 3) for z, _ in near if throat[0] + 1e-3 < z <= exit[0] + 1e-3})
  envelope = [(z, max(r for at, r in near if abs(at - z) <= 1e-3)) for z in heights]
  envelope.insert(0, (Millimetres(throat[0]), envelope[0][1]))
  # A height where only a recess's faces stand, between two that stand farther out, is inside the envelope.
  envelope = [point for at, point in enumerate(envelope)
              if at in (0, len(envelope) - 1) or point[1] >= min(envelope[at - 1][1], envelope[at + 1][1])]
  return Millimetres(throat[0]), Millimetres(throat[1]), Millimetres(exit[0]), Millimetres(exit[1]), envelope


class Builder:
  def __init__(self):
    self.positions = []
    self.normals = []
    self.indices = []

  def Vertex(self, _position, _normal):
    self.positions.append(_position)
    self.normals.append(_normal)
    return len(self.positions) - 1

  def Lathe(self, _profile, _segments, _outward, _stretch=1.0):
    """A surface of revolution through (z, r), facing out from the axis or toward it; each radius times _stretch."""
    for (z0, r0), (z1, r1) in zip(_profile, _profile[1:]):
      slope = math.atan2(r1 - r0, z1 - z0)
      for k in range(_segments):
        a = 2.0 * math.pi * k / _segments
        b = 2.0 * math.pi * (k + 1) / _segments
        corners = []
        for angle, z, r in ((a, z0, r0), (b, z0, r0), (b, z1, r1), (a, z1, r1)):
          side = 1.0 if _outward else -1.0
          normal = (side * math.cos(slope) * math.cos(angle), side * math.cos(slope) * math.sin(angle), -side * math.sin(slope))
          corners.append(self.Vertex((r * _stretch * math.cos(angle), r * _stretch * math.sin(angle), z), normal))
        order = (0, 1, 2, 0, 2, 3) if _outward else (0, 2, 1, 0, 3, 2)
        self.indices += [corners[at] for at in order]

  def Disc(self, _z, _radius, _segments, _downstream):
    """A disc across the axis at _z, facing downstream (+Z) or upstream."""
    normal = (0.0, 0.0, 1.0 if _downstream else -1.0)
    middle = self.Vertex((0.0, 0.0, _z), normal)
    for k in range(_segments):
      a = 2.0 * math.pi * k / _segments
      b = 2.0 * math.pi * (k + 1) / _segments
      first = self.Vertex((_radius * math.cos(a), _radius * math.sin(a), _z), normal)
      second = self.Vertex((_radius * math.cos(b), _radius * math.sin(b), _z), normal)
      self.indices += [middle, first, second] if _downstream else [middle, second, first]


def Exhaust(_nozzle):
  throatZ, throatR, exitZ, exitR, envelope = _nozzle
  builder = Builder()
  # The polygons' flats stand inside their corners by cos(pi / n): the shells clear the ship's own 16-sided bell by
  # their offset after both.
  flat = math.cos(math.pi / 16.0)
  inner = [(throatZ - exitZ, throatR * flat - SHELL_METERS), (0.0, exitR * flat - SHELL_METERS)]
  builder.Lathe(inner, SEGMENTS, False)
  builder.Disc(throatZ - exitZ + SHELL_METERS, throatR * flat - SHELL_METERS, SEGMENTS, True)
  outer = [(z - exitZ, r / math.cos(math.pi / SEGMENTS) + SHELL_METERS) for z, r in envelope]
  builder.Lathe(outer, SEGMENTS, True)
  # The plume's cone, its polygon round the cone it stands for.
  around = 1.0 / math.cos(math.pi / PROXY_SEGMENTS)
  length = PROXY_LENGTH * exitR
  base = PROXY_SHARE * exitR
  end = PROXY_SHARE * (exitR + length * TAN_ALPHA)
  start = 0.01  # just downstream of the lip's face, which lies in the exit's plane
  builder.Lathe([(start, base), (length, end)], PROXY_SEGMENTS, True, around)
  builder.Disc(start, base * around, PROXY_SEGMENTS, False)
  builder.Disc(length, end * around, PROXY_SEGMENTS, True)
  return builder


def Glb(_builder):
  positions = b''.join(struct.pack('<3f', *p) for p in _builder.positions)
  normals = b''.join(struct.pack('<3f', *n) for n in _builder.normals)
  index = b''.join(struct.pack('<H', at) for at in _builder.indices)
  views, binary = [], b''
  for chunk in (positions, normals, index):
    binary += b'\0' * (-len(binary) % 4)
    views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(chunk)})
    binary += chunk
  binary += b'\0' * (-len(binary) % 4)
  low = [min(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in _builder.positions) for axis in range(3)]
  high = [max(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in _builder.positions) for axis in range(3)]
  count = len(_builder.positions)
  document = {
    'asset': {'version': '2.0', 'generator': 'Tools/StationModels/MakeExhaust.py'},
    'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'Exhaust'}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 0}]}],
    'materials': [{'name': 'glow'}],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': count, 'type': 'VEC3', 'min': low, 'max': high},
                  {'bufferView': 1, 'componentType': 5126, 'count': count, 'type': 'VEC3'},
                  {'bufferView': 2, 'componentType': 5123, 'count': len(_builder.indices), 'type': 'SCALAR'}],
    'bufferViews': views,
    'buffers': [{'byteLength': len(binary)}],
  }
  text = json.dumps(document, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  body = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + binary
  return struct.pack('<III', 0x46546C67, 2, 12 + len(body)) + body


def Measured():
  """The nozzle as SeatShip.glb gives it, and the bytes of the exhaust made for it."""
  nozzle = MeasureNozzle(ReadGltf(SHIP.read_bytes()))
  return nozzle, Glb(Exhaust(nozzle))


def Main():
  nozzle, data = Measured()
  throatZ, throatR, exitZ, exitR, envelope = nozzle
  if '--check' in sys.argv[1:]:
    if not OUT.is_file() or OUT.read_bytes() != data:
      print(f'{OUT.relative_to(ROOT).as_posix()} is not what MakeExhaust.py writes from SeatShip.glb: run it again')
      return 1
    return 0
  part = ReadGltf(data)
  OUT.write_bytes(data)
  print(f'SeatShip.glb\'s bell: throat at z {throatZ} m, radius {throatR} m; exit at z {exitZ} m, inner radius {exitR} m, '
        f'area ratio {(exitR / throatR) ** 2:.2f}; outer envelope {[(z, round(r, 3)) for z, r in envelope]}')
  print(f'Wrote {OUT.relative_to(ROOT).as_posix()}: {len(data)} bytes, {len(part.vertices)} vertices, '
        f'{len(part.indices) // 3} triangles, glow {part.glow}, bounds {part.low} {part.high}.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
