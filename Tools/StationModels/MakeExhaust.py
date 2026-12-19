#!/usr/bin/env python3
"""Writes the glow of the seat's ship's engine (C-36, C-46): GameData/Models/Exhaust.glb and Plume.glb, measured from
SeatShip.glb.

usage: python3 Tools/StationModels/MakeExhaust.py [--check]

The seat's ship is driven by a nuclear thermal engine burning hydrogen (D327). In vacuum, what of it gives light of its
own is the core's exit face, seen through the throat at the core's 2,700 K: hydrogen's plume is dark, and the bell is
cooled by the hydrogen on its way to the core (ADR-073, amended for C-36). Exhaust.glb is that face: a disc of the glow
material across the throat, 4 cm downstream of the plate at the back of the chamber behind it (D366), so that the glow's pass draws it after the
solids, as light added and behind their depth (MeshGlowPS.hlsl, MESH_INSTANCE_HOT). The bell's walls hide it but from
within some 40 degrees of the engine's axis.

Plume.glb is the room the plume is drawn in (C-46, D355): by the owner's choice the burn is seen, as a thin dust of the
core's own fuel that glows as it cools (MeshGlowPS.hlsl, MESH_INSTANCE_PLUME). The dust leaves along the bell's wall, so
it fills the cone the wall's last length points along, from the exit out to PLUME_METERS. The file is that cone's
frustum with flat sides, standing outside the round cone everywhere: the shader finds the round cone itself along each
line of sight, and the frustum only says which pixels to ask.

Both files are in the exhaust's own frame: its origin the middle of the bell's exit, its +Z downstream, out of the tail,
the ship's +Z. The game places them on the ship at the exit, SEAT_SHIP_NOZZLE_EXIT_METERS (GameApp/Arrival.h).

The bell is measured from SeatShip.glb, never by eye. It is what stands near the axis aft of the last face of the hull
material; its inner wall is its faces that look at the axis; the throat is the deepest ring of the wall's narrowest
radius, which is the back of the chamber behind the throat where there is one (D366), and the exit its farthest aft. The figures are kept to the millimetre. Check.py holds the files equal to what this script writes,
Arrival.h's exit to what it measures, and MeshGlowPS.hlsl's figures of the bell to the same. Run it again after the owner
reshapes the ship's engine. It needs no Blender.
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
PLUME_OUT = ROOT / 'GameData' / 'Models' / 'Plume.glb'

# How far downstream of the ship's throat face the disc stands, and how many sides it has.
OFFSET_METERS = 0.04
SEGMENTS = 32
# The nozzle: the ship's faces near its axis aft of its hull.
NEAR_AXIS_METERS = 2.2
HULL = 0  # the hull material: the nozzle stands aft of its last face
INWARD = -0.9  # a face's normal turned toward the axis at least this much is the bell's inner wall
# The plume's room: from just clear of the bell's own end face out to where its dust has cooled to under a level of the
# frame (MeshGlowPS.hlsl, PLUME_METERS), and how many flat sides it has.
PLUME_FROM_METERS = 0.05
PLUME_METERS = 60.0
PLUME_SIDES = 24


def Millimetres(_value):
  return round(_value * 1000.0) / 1000.0


def MeasureNozzle(_part):
  """The bell of _part, a ship with its engine on its axis toward +Z: (throat z, throat r, exit z, exit r, spread), the
  spread how much wider the wall's last length grows for each metre along the axis."""
  aft = max(position[2] for position, _, material in _part.vertices if material == HULL)
  inner = []
  for position, normal, _ in _part.vertices:
    radius = math.hypot(position[0], position[1])
    if position[2] <= aft or radius >= NEAR_AXIS_METERS or radius < 1e-6:
      continue
    if (normal[0] * position[0] + normal[1] * position[1]) / radius < INWARD:
      inner.append((position[2], radius))
  # The narrowest radius, and of the rings at it the deepest: a chamber's back, where the face stands (D366).
  narrowest = min(Millimetres(radius) for _, radius in inner)
  throat = min((at for at in inner if Millimetres(at[1]) == narrowest), key=lambda _at: _at[0])
  exit = max(inner)
  before = max(at for at in inner if at[0] < exit[0] - 1e-3)  # the ring the wall's last length starts from
  spread = (exit[1] - before[1]) / (exit[0] - before[0])
  return Millimetres(throat[0]), Millimetres(throat[1]), Millimetres(exit[0]), Millimetres(exit[1]), Millimetres(spread)


def GlbOf(_name, _positions, _normals, _indices):
  """A file of one mesh of the glow material, named _name."""
  points = b''.join(struct.pack('<3f', *p) for p in _positions)
  normals = b''.join(struct.pack('<3f', *n) for n in _normals)
  index = b''.join(struct.pack('<H', at) for at in _indices)
  views, binary = [], b''
  for chunk in (points, normals, index):
    binary += b'\0' * (-len(binary) % 4)
    views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(chunk)})
    binary += chunk
  binary += b'\0' * (-len(binary) % 4)
  low = [min(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in _positions) for axis in range(3)]
  high = [max(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in _positions) for axis in range(3)]
  document = {
    'asset': {'version': '2.0', 'generator': 'Tools/StationModels/MakeExhaust.py'},
    'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': _name}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 0}]}],
    'materials': [{'name': 'glow'}],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': len(_positions), 'type': 'VEC3', 'min': low, 'max': high},
                  {'bufferView': 1, 'componentType': 5126, 'count': len(_positions), 'type': 'VEC3'},
                  {'bufferView': 2, 'componentType': 5123, 'count': len(_indices), 'type': 'SCALAR'}],
    'bufferViews': views,
    'buffers': [{'byteLength': len(binary)}],
  }
  text = json.dumps(document, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  body = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + binary
  return struct.pack('<III', 0x46546C67, 2, 12 + len(body)) + body


def Glb(_nozzle):
  throatZ, throatR, exitZ, _, _ = _nozzle
  # The disc's flats stand inside its corners by cos(pi / n). Its radius is the throat's by cos(pi / 16): the flats of
  # the 16-sided throat the ship had when C-46's light was summed for this disc. The throat has 64 sides since (D357),
  # and the disc stands 0.014 to 0.018 m inside it all round.
  z = throatZ - exitZ + OFFSET_METERS
  radius = throatR * math.cos(math.pi / 16.0)
  positions = [(0.0, 0.0, z)] + [(radius * math.cos(2.0 * math.pi * k / SEGMENTS), radius * math.sin(2.0 * math.pi * k / SEGMENTS), z)
                                 for k in range(SEGMENTS)]
  indices = []
  for k in range(SEGMENTS):
    indices += [0, 1 + k, 1 + (k + 1) % SEGMENTS]  # counter-clockwise seen from downstream, where it faces
  return GlbOf('Exhaust', positions, [(0.0, 0.0, 1.0)] * len(positions), indices)


def PlumeGlb(_nozzle):
  _, _, _, exitR, spread = _nozzle
  # Each ring's flats stand outside the round cone: its corners are out by 1 / cos(pi / n).
  out = 1.0 / math.cos(math.pi / PLUME_SIDES)
  positions, normals = [], []
  for z in (PLUME_FROM_METERS, PLUME_METERS):
    radius = (exitR + spread * z) * out
    for k in range(PLUME_SIDES):
      angle = 2.0 * math.pi * k / PLUME_SIDES
      positions.append((radius * math.cos(angle), radius * math.sin(angle), z))
      normals.append((math.cos(angle), math.sin(angle), 0.0))
  nearMiddle, farMiddle = len(positions), len(positions) + 1
  positions += [(0.0, 0.0, PLUME_FROM_METERS), (0.0, 0.0, PLUME_METERS)]
  normals += [(0.0, 0.0, -1.0), (0.0, 0.0, 1.0)]
  indices = []
  for k in range(PLUME_SIDES):
    after = (k + 1) % PLUME_SIDES
    # Counter-clockwise seen from outside: the side's two halves, the near end seen from upstream, the far from downstream.
    indices += [k, after, PLUME_SIDES + after, k, PLUME_SIDES + after, PLUME_SIDES + k]
    indices += [nearMiddle, after, k]
    indices += [farMiddle, PLUME_SIDES + k, PLUME_SIDES + after]
  return GlbOf('Plume', positions, normals, indices)


def Measured():
  """The bell as SeatShip.glb gives it, and the bytes of the hot face and of the plume's room made for it."""
  nozzle = MeasureNozzle(ReadGltf(SHIP.read_bytes()))
  return nozzle, Glb(nozzle), PlumeGlb(nozzle)


def Main():
  nozzle, data, plume = Measured()
  throatZ, throatR, exitZ, exitR, spread = nozzle
  if '--check' in sys.argv[1:]:
    wrong = 0
    for out, made in ((OUT, data), (PLUME_OUT, plume)):
      if not out.is_file() or out.read_bytes() != made:
        print(f'{out.relative_to(ROOT).as_posix()} is not what MakeExhaust.py writes from SeatShip.glb: run it again')
        wrong = 1
    return wrong
  print(f'SeatShip.glb\'s bell: throat at z {throatZ} m, radius {throatR} m; exit at z {exitZ} m, inner radius {exitR} m, '
        f'area ratio {(exitR / throatR) ** 2:.2f}; the wall\'s last length spreads {spread} m a metre')
  for out, made in ((OUT, data), (PLUME_OUT, plume)):
    part = ReadGltf(made)
    out.write_bytes(made)
    print(f'Wrote {out.relative_to(ROOT).as_posix()}: {len(made)} bytes, {len(part.vertices)} vertices, '
          f'{len(part.indices) // 3} triangles, glow {part.glow}, bounds {part.low} {part.high}.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
