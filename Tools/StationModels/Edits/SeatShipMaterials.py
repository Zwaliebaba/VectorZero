"""Finish the fitted SeatShip.glb. Run once on the D402 part with --write (numpy, Pillow).

The hull and truss share one 1024-square colour sheet. The hull keeps its markings at their
old UVs above the pressure dome and bell. A spare tile holds the engine collar. Only the hull
needs the matching relief. The other materials continue to use the station sheets. All distances are metres.
"""

import io
import sys

import numpy as np
from PIL import Image

from Glb import Glb
from SeatShipBell import EXIT, EXIT_INNER, LIP, PART, WALL_FROM
from SeatShipFittings import DOME_FROM, SKIRT_FROM, SKIRT_TO, TANK_AXIS, TANK_END

TILE = 512
BORDER = 16
# A small overlap either side of the cylindrical seam. Its two edges have the same pattern.
SPAN = TILE - 2 * BORDER
DOME_RADIUS = DOME_FROM[1]
LIP_START = 392
LIP_END = 456


def Fade(_low, _high, _value):
  t = np.clip((_value - _low) / (_high - _low), 0, 1)
  return t * t * (3 - 2 * t)


def Noise(_x, _y, _columns, _rows, _seed):
  """Smooth, repeatable patches on a cylinder, periodic around the circumference."""
  grid = np.random.default_rng(_seed).uniform(-1, 1, (_rows, _columns))
  u, v = _x * _columns, _y * _rows
  x, y = np.floor(u).astype(int), np.floor(v).astype(int)
  across, down = Fade(0, 1, u - x), Fade(0, 1, v - y)

  def Row(_row):
    return grid[_row % _rows, x % _columns] * (1 - across) + grid[_row % _rows, (x + 1) % _columns] * across

  return Row(y) * (1 - down) + Row(y + 1) * down


def Dome(_u, _v):
  """Spun metal, a dark annular seal, radial seams and captive bolts around the inspection hatch."""
  x, y = (2 * _u - 1) * DOME_RADIUS, (2 * _v - 1) * DOME_RADIUS
  r = np.hypot(x, y)
  angle = np.arctan2(y, x)
  segment = (angle * 8 / np.pi + 0.5) % 1 - 0.5
  seam = (1 - Fade(0.003, 0.012, abs(segment) * r * np.pi / 8)) * Fade(0.56, 0.58, r)
  ring = (1 - Fade(0.042, 0.05, abs(r - 0.52))) + (1 - Fade(0.024, 0.032, abs(r - 1.22)))
  bolt = np.hypot(r - 0.52, (0.5 - abs(segment)) * 0.52 * np.pi / 8)
  heads = 1 - Fade(0.014, 0.019, bolt)
  groove = 1 - Fade(0.004, 0.014, abs(r - 0.837))
  # The side facing the hot assembly carries more heat staining. Each dome is mapped outwards from the hull.
  patina = 0.65 * Noise(_u, _v, 9, 10, 1) + 0.35 * Noise(_u, _v, 54, 43, 2)
  stain = Fade(0.54, 1.28, -x + 0.22 * patina)
  value = 234 + 13 * patina - 83 * stain - 32 * groove - 38 * seam - 114 * ring + 96 * heads
  color = value[..., None] - stain[..., None] * [0, 9, 17]
  height = 2 * heads - 1.2 * ring - 0.55 * seam - 0.85 * groove
  dy, dx = np.gradient(height)
  tilt = np.stack([-dx, -dy, np.ones_like(dx)], axis=-1)
  return color, 127.5 * (1 + tilt / np.linalg.norm(tilt, axis=-1, keepdims=True))


def Bell(_u, _v):
  """Heat-darkened metal. The hot rim has a thin worn edge and leaves streaks between the ribs."""
  along = (_v * SPAN) / (LIP_START - BORDER)
  lip = (_v * SPAN + BORDER - LIP_START) / (LIP_END - LIP_START)
  streak = Noise(_u, _v, 81, 4, 3)
  patches = Noise(_u, _v, 21, 6, 4) + 0.45 * Noise(_u, _v, 78, 30, 5)
  grain = Noise(_u, _v, 210, 110, 6)
  exposure = along + 0.13 * patches + 0.10 * streak + 0.03 * grain
  hot = Fade(0.52, 1.05, exposure)
  oxide = Fade(0.12, 0.65, exposure) * (1 - hot)
  # Along the lip, measured from its outer edge inwards.
  edge = 1 - Fade(0.02, 0.13, abs(lip)) + Fade(0.88, 0.99, lip)
  tone = 207 - 124 * hot + 17 * patches + 12 * streak + 8 * grain + 77 * edge
  return tone[..., None] - oxide[..., None] * [0, 27, 46] - hot[..., None] * [5, 3, 0]


def Collar(_u, _v):
  """Heat shield under the insulation and the exposed ring where it meets the pale fuselage."""
  x, y = (2 * _u - 1) * 2.05, (2 * _v - 1) * 2.05
  angle = np.arctan2(y, x) / (2 * np.pi)
  # Distance to the nearest side of the twelve-sided ring, rather than distance to its corners.
  radius = np.hypot(x, y) * np.cos(((angle * 12 + 0.5) % 1 - 0.5) * np.pi / 6)
  soot = Noise(_u, _v, 15, 16, 7) + 0.55 * Noise(_u, _v, 44, 41, 8)
  grain = Noise(_u, _v, 87, 104, 9)
  heat = 1 - Fade(1.76, 1.91, radius - 0.097 * soot - 0.025 * grain)
  seam = 1 - Fade(0.025, 0.08, abs((angle * 48) % 1 - 0.5))
  tile = 0.5 + 0.5 * np.sin(np.floor(angle * 48) * (2 * np.pi * 17 / 48))
  tone = 219 - 187 * heat + 13 * soot + 12 * grain + 21 * tile - 32 * seam
  return tone[..., None] - (4 * heat * (1 - heat))[..., None] * [0, 19, 38]


def Sheet(_image):
  # The hull uses only the upper two rows of the common sheet. Leave their coordinates intact.
  with Image.open(io.BytesIO(_image)) as image:
    return np.array(image.resize((2 * TILE, 2 * TILE), Image.Resampling.LANCZOS))


def Store(_part, _name, _pixels):
  buffer = io.BytesIO()
  Image.fromarray(np.clip(np.rint(_pixels), 0, 255).astype(np.uint8)).save(buffer, format='PNG')
  document = _part.document
  document['textures'].append({'source': len(_part.images)})
  document['images'].append({'name': _name, 'mimeType': 'image/png'})
  _part.images.append(buffer.getvalue())
  return {'index': len(document['textures']) - 1}


def Domes(_hull):
  a = _hull.attributes
  x, y, z = a['POSITION'].T
  sign = np.sign(x)
  centre = np.stack([abs(x) - TANK_AXIS[0], y - TANK_AXIS[1]], axis=1)
  radius = np.linalg.norm(centre, axis=1)
  dome = (z >= DOME_FROM[0] - 0.001) & (z <= TANK_END + 0.001) & (radius <= DOME_RADIUS + 0.001)
  triangles = _hull.Triangles()
  chosen = dome[triangles].all(axis=1)
  assert chosen.sum() == 320
  # Split at the shoulder so the cylinder still takes its original plating.
  corners, index = np.unique(triangles[chosen], return_inverse=True)
  triangles[chosen] = len(x) + index.reshape(-1, 3)
  uv = BORDER + SPAN * (0.5 + centre[corners] / (2 * DOME_RADIUS))
  normal = a['NORMAL'][corners]
  tangent = np.stack([sign[corners], np.zeros(len(corners)), -sign[corners] * normal[:, 0] / normal[:, 2]], axis=1)
  tangent /= np.linalg.norm(tangent, axis=1, keepdims=True)
  for name, rows in a.items():
    extra = rows[corners]
    if name == 'TEXCOORD_0':
      extra = (uv + [0, TILE]) / (2 * TILE)
    elif name == 'TANGENT':
      extra = np.column_stack([tangent, sign[corners]])
    a[name] = np.concatenate([rows, extra.astype(np.float32)])
  _hull.Compact()


def Skirt(_hull):
  a = _hull.attributes
  triangles = _hull.Triangles()
  xyz = a['POSITION']
  z = xyz[triangles, 2]
  # The aft bulkhead and the twelve faces under the blankets. Keep the raised grilles as drawn.
  end = np.all(abs(z - 8.75) < 0.001, axis=1)
  sides = (abs(z.min(axis=1) - SKIRT_FROM[0]) < 0.001) & (abs(z.max(axis=1) - SKIRT_TO[0]) < 0.001)
  chosen = end | sides
  assert end.sum() == 12 and sides.sum() == 24
  corners = np.unique(triangles[chosen])
  assert not np.intersect1d(corners, triangles[~chosen]).size
  a['TEXCOORD_0'][corners] = [0.875, 0.125] + xyz[corners, :2] / (4 * 4.1)


def Nozzle(_truss):
  a = _truss.attributes
  triangles = _truss.Triangles()
  x, y, z = a['POSITION'].T
  radius = np.hypot(x, y)
  outer = (z >= WALL_FROM[0] - 0.001) & (radius < 2)
  chosen = outer[triangles].all(axis=1)
  ends = triangles[chosen]
  lip = (z[ends] > EXIT - 0.001).all(axis=1)
  assert lip.sum() == 128
  u = np.arctan2(y[ends], x[ends]) / (2 * np.pi) % 1
  u += (np.ptp(u, axis=1)[:, None] > 0.5) & (u < 0.5)
  v = BORDER + (LIP_START - BORDER) * (z[ends] - WALL_FROM[0]) / (EXIT - WALL_FROM[0])
  v[lip] = LIP_START + (LIP_END - LIP_START) * (EXIT_INNER + LIP - radius[ends[lip]]) / LIP
  # Normalised coordinates on the lower right tile. Other metal samples the plain white tile.
  uv = (np.stack([BORDER + SPAN * u, v], axis=-1) + TILE) / (2 * TILE)
  a['TEXCOORD_0'] = np.full((len(x), 2), 0.125, dtype=np.float32)
  unique, index = np.unique(np.column_stack([ends.ravel(), uv.reshape(-1, 2)]), axis=0, return_inverse=True)
  triangles[chosen] = len(x) + index.reshape(-1, 3)
  for name, rows in a.items():
    extra = unique[:, 1:].astype(np.float32) if name == 'TEXCOORD_0' else rows[unique[:, 0].astype(int)]
    a[name] = np.concatenate([rows, extra])
  _truss.Compact()


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  materials = part.document['materials']
  primitives = {materials[p.material]['name']: p for p in part.meshes[0]}
  hull, truss = primitives['hull'], primitives['truss']
  if len(part.images) != 3 or 'TEXCOORD_0' in truss.attributes or hull.attributes['TEXCOORD_0'][:, 1].max() >= 0.5:
    raise ValueError('Expected the fitted ship with the shared sheets and bare truss')
  before = [(p.attributes['POSITION'][p.indices], p.attributes['NORMAL'][p.indices]) for p in (hull, truss)]
  Domes(hull)
  Skirt(hull)
  Nozzle(truss)
  v, u = (np.indices((TILE, TILE)) + 0.5 - BORDER) / SPAN
  color, normal = Sheet(part.images[0]), Sheet(part.images[1])
  along, across = (np.indices((256, 256)) + 0.5) / 256
  color[:256, 768:] = np.clip(Collar(across, along), 0, 255)
  normal[:256, 768:] = [128, 128, 255]
  cap, relief = Dome(u, v)
  color[TILE:, :TILE] = np.clip(cap, 0, 255)
  normal[TILE:, :TILE] = np.clip(relief, 0, 255)
  normal[TILE:, TILE:] = [128, 128, 255]
  color[TILE:, TILE:] = np.clip(Bell(u, v), 0, 255)
  sheet = Store(part, 'Aft finishes', color)
  for p in (hull, truss):
    materials[p.material]['pbrMetallicRoughness']['baseColorTexture'] = sheet
  materials[hull.material]['normalTexture']['index'] = Store(part, 'Dome relief', normal)['index']
  for p, (positions, normals) in zip((hull, truss), before):
    assert np.array_equal(p.attributes['POSITION'][p.indices], positions)
    assert np.array_equal(p.attributes['NORMAL'][p.indices], normals)
  part.Write(PART)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
