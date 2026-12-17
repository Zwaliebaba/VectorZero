#!/usr/bin/env python3
"""Writes the hot face of the seat's ship's engine (C-36): GameData/Models/Exhaust.glb, measured from SeatShip.glb.

usage: python3 Tools/StationModels/MakeExhaust.py [--check]

The seat's ship is driven by a nuclear thermal engine burning hydrogen (D325). In vacuum, all of it that gives light of
its own is the core's exit face, seen through the throat at the core's 2,700 K: hydrogen's plume is dark, and the bell
is cooled by the hydrogen on its way to the core (ADR-073, amended for C-36). This part is that face: a disc of the glow
material across the throat, 4 cm downstream of the ship's own throat face, so that the glow's pass draws it after the
solids, as light added and behind their depth (MeshGlowPS.hlsl, MESH_INSTANCE_HOT). The bell's walls hide it but from
within some 40 degrees of the engine's axis.

The face lights what it looks at, so the part carries it as a spot light (ADR-078) 0.3 m downstream of the throat,
pointing down the axis: its cone full within the angle the whole face is seen through the exit, and none past the angle
at which none of it is; its intensity the face's luminance times the throat's area, Planck's law at CORE_KELVIN and
EMISSIVITY integrated against the CIE 1931 functions (Wyman, Sloan and Shirley's fits); and its colour that light's in
linear sRGB, scaled so that the colour's luminance times the intensity is the face's. The light goes as its lamp share,
and the face's temperature does not change in the arrival, so the share is 1.

The file is in the exhaust's own frame: its origin the middle of the bell's exit, its +Z downstream, out of the tail,
the ship's +Z. The game places it on the ship at the exit, SEAT_SHIP_NOZZLE_EXIT_METERS (GameApp/Arrival.h).

The bell is measured from SeatShip.glb, never by eye. It is what stands near the axis aft of the last face of the hull
material; its inner wall is its faces that look at the axis; the throat is the wall's narrowest point and the exit its
farthest aft. The figures are kept to the millimetre. Check.py holds the file equal to what this script writes, and
Arrival.h's exit to what it measures. Run it again after the owner reshapes the ship's engine. It needs no Blender.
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

# How far downstream of the ship's throat face the disc stands, and how many sides it has.
OFFSET_METERS = 0.04
SEGMENTS = 32
# The core of a nuclear thermal engine and the hydrogen leaving it (NASA NTRS 20190002787), as MeshGlowPS.hlsl draws it,
# and its faces' emissivity, carbide and graphite.
CORE_KELVIN = 2700.0
EMISSIVITY = 0.85
# Where the light stands: clear of the throat's own face by more than ADR-078's 0.25 m.
LIGHT_METERS = 0.3
# The nozzle: the ship's faces near its axis aft of its hull.
NEAR_AXIS_METERS = 2.2
HULL = 0  # the hull material: the nozzle stands aft of its last face
INWARD = -0.9  # a face's normal turned toward the axis at least this much is the bell's inner wall


def Millimetres(_value):
  return round(_value * 1000.0) / 1000.0


def MeasureNozzle(_part):
  """The bell of _part, a ship with its engine on its axis toward +Z: (throat z, throat r, exit z, exit r)."""
  aft = max(position[2] for position, _, material in _part.vertices if material == HULL)
  inner = []
  for position, normal, _ in _part.vertices:
    radius = math.hypot(position[0], position[1])
    if position[2] <= aft or radius >= NEAR_AXIS_METERS or radius < 1e-6:
      continue
    if (normal[0] * position[0] + normal[1] * position[1]) / radius < INWARD:
      inner.append((position[2], radius))
  throat = min(inner, key=lambda _at: (_at[1], _at[0]))
  exit = max(inner)
  return Millimetres(throat[0]), Millimetres(throat[1]), Millimetres(exit[0]), Millimetres(exit[1])


def CoreLight():
  """The core's face's luminance, cd/m², and its colour in linear sRGB, the largest channel 1."""
  planck, speed, boltzmann = 6.62607015e-34, 2.99792458e8, 1.380649e-23

  def Lobe(_x, _middle, _low, _high):
    spread = _low if _x < _middle else _high
    return math.exp(-0.5 * ((_x - _middle) / spread) ** 2)

  total = [0.0, 0.0, 0.0]
  for nanometres in range(360, 831):
    wavelength = nanometres * 1e-9
    radiance = EMISSIVITY * 2.0 * planck * speed * speed / wavelength ** 5 / (math.exp(planck * speed / (wavelength * boltzmann * CORE_KELVIN)) - 1.0)
    x = 1.056 * Lobe(nanometres, 599.8, 37.9, 31.0) + 0.362 * Lobe(nanometres, 442.0, 16.0, 26.7) - 0.065 * Lobe(nanometres, 501.1, 20.4, 26.2)
    y = 0.821 * Lobe(nanometres, 568.8, 46.9, 40.5) + 0.286 * Lobe(nanometres, 530.9, 16.3, 31.1)
    z = 1.217 * Lobe(nanometres, 437.0, 11.8, 36.0) + 0.681 * Lobe(nanometres, 459.0, 26.0, 13.8)
    for channel, weight in enumerate((x, y, z)):
      total[channel] += radiance * weight * 1e-9
  red = 3.2406 * total[0] - 1.5372 * total[1] - 0.4986 * total[2]
  green = -0.9689 * total[0] + 1.8758 * total[1] + 0.0415 * total[2]
  blue = 0.0557 * total[0] - 0.2040 * total[1] + 1.0570 * total[2]
  most = max(red, green, blue)
  return 683.0 * total[1], (red / most, green / most, blue / most)


def Glb(_nozzle):
  throatZ, throatR, exitZ, exitR = _nozzle
  # The disc's flats stand inside its corners by cos(pi / n), and the ship's 16-sided throat's by cos(pi / 16): it fits
  # inside the throat after both.
  z = throatZ - exitZ + OFFSET_METERS
  radius = throatR * math.cos(math.pi / 16.0)
  positions = [(0.0, 0.0, z)] + [(radius * math.cos(2.0 * math.pi * k / SEGMENTS), radius * math.sin(2.0 * math.pi * k / SEGMENTS), z)
                                 for k in range(SEGMENTS)]
  indices = []
  for k in range(SEGMENTS):
    indices += [0, 1 + k, 1 + (k + 1) % SEGMENTS]  # counter-clockwise seen from downstream, where it faces
  points = b''.join(struct.pack('<3f', *p) for p in positions)
  normals = b''.join(struct.pack('<3f', 0.0, 0.0, 1.0) for _ in positions)
  index = b''.join(struct.pack('<H', at) for at in indices)
  views, binary = [], b''
  for chunk in (points, normals, index):
    binary += b'\0' * (-len(binary) % 4)
    views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(chunk)})
    binary += chunk
  binary += b'\0' * (-len(binary) % 4)
  luminance, color = CoreLight()
  share = 0.2126 * color[0] + 0.7152 * color[1] + 0.0722 * color[2]
  depth = exitZ - throatZ
  spot = {'type': 'spot', 'color': list(color), 'intensity': luminance * math.pi * throatR * throatR / share,
          'spot': {'innerConeAngle': math.atan((exitR - throatR) / depth), 'outerConeAngle': math.atan((exitR + throatR) / depth)}}
  low = [min(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in positions) for axis in range(3)]
  high = [max(struct.unpack('<f', struct.pack('<f', p[axis]))[0] for p in positions) for axis in range(3)]
  document = {
    'asset': {'version': '2.0', 'generator': 'Tools/StationModels/MakeExhaust.py'},
    'extensionsUsed': ['KHR_lights_punctual'],
    'extensions': {'KHR_lights_punctual': {'lights': [spot]}},
    'scene': 0, 'scenes': [{'nodes': [0, 1]}],
    # The light's -Z is the way it shines: half a turn about Y turns it down the axis, +Z.
    'nodes': [{'mesh': 0, 'name': 'Exhaust'},
              {'name': 'Core', 'translation': [0.0, 0.0, throatZ - exitZ + LIGHT_METERS], 'rotation': [0.0, 1.0, 0.0, 0.0],
               'extensions': {'KHR_lights_punctual': {'light': 0}}}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 0}]}],
    'materials': [{'name': 'glow'}],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': len(positions), 'type': 'VEC3', 'min': low, 'max': high},
                  {'bufferView': 1, 'componentType': 5126, 'count': len(positions), 'type': 'VEC3'},
                  {'bufferView': 2, 'componentType': 5123, 'count': len(indices), 'type': 'SCALAR'}],
    'bufferViews': views,
    'buffers': [{'byteLength': len(binary)}],
  }
  text = json.dumps(document, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  body = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + binary
  return struct.pack('<III', 0x46546C67, 2, 12 + len(body)) + body


def Measured():
  """The bell as SeatShip.glb gives it, and the bytes of the hot face made for it."""
  nozzle = MeasureNozzle(ReadGltf(SHIP.read_bytes()))
  return nozzle, Glb(nozzle)


def Main():
  nozzle, data = Measured()
  throatZ, throatR, exitZ, exitR = nozzle
  if '--check' in sys.argv[1:]:
    if not OUT.is_file() or OUT.read_bytes() != data:
      print(f'{OUT.relative_to(ROOT).as_posix()} is not what MakeExhaust.py writes from SeatShip.glb: run it again')
      return 1
    return 0
  part = ReadGltf(data)
  OUT.write_bytes(data)
  print(f'SeatShip.glb\'s bell: throat at z {throatZ} m, radius {throatR} m; exit at z {exitZ} m, inner radius {exitR} m, '
        f'area ratio {(exitR / throatR) ** 2:.2f}')
  print(f'Wrote {OUT.relative_to(ROOT).as_posix()}: {len(data)} bytes, {len(part.vertices)} vertices, '
        f'{len(part.indices) // 3} triangles, glow {part.glow}, bounds {part.low} {part.high}.')
  for light in part.lights:
    print(f'Its light: a {light.kind} of {light.intensity:.4g} cd, colour {tuple(round(c, 4) for c in light.color)}, cone '
          f'{math.degrees(light.inner):.1f} to {math.degrees(light.outer):.1f} degrees, at {light.position} toward {light.direction}; '
          f'the face {CoreLight()[0]:.4g} cd/m².')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
