"""Panel the station and darken its two docking sleeves. Run once with --write (NumPy, Pillow).

Use the hull's existing cladding islands on Command and the Dock. Unwrap the two cylindrical
lock sleeves and the long faces of the spire over the rest of the last row. The six parts
share the same two images by content. No ship, lamp, window, socket or triangle moves.
"""

import sys
from pathlib import Path

import numpy as np

from FinishSheet import Fade, Noise, Sheet, Store
from Glb import Glb

MODELS = Path(__file__).resolve().parents[3] / 'GameData' / 'Models'
PARTS = ('CommandCore', 'CommandCap', 'CommandDeck', 'DockArm', 'Keel', 'Collar')
# Axis along the sleeve or drum, centre in its cross section, limits along the axis, triangle count.
# A cross section's coordinates follow the axis in cyclic order.
BANDS = {'CommandCore': (2, (0, 15), 25.6, 34.942, 40), 'DockArm': (0, (6, 0), 51.09, 54.3261, 40),
         'Keel': (1, (0, 0), 15, 30, 48), 'Collar': (1, (0, 0), 1, 9.6, 24)}
TILE = 256
MARGIN = 0.04  # the existing corners are at 0.01 and 0.24 of the whole sheet


def Line(_x, _halfWidth):
  return 1 - Fade(_halfWidth, _halfWidth + 0.005, abs(_x))


def Finish(_u, _v, _tile):
  """Colour and height of an insulated facet, a docking sleeve or a spire jacket."""
  # The facets are wide, the spire narrow. Each cylindrical jacket covers a full turn.
  columns = (6, 10, 12)[_tile]
  rows = (2, 3, 4)[_tile]
  x, y = _u * columns, _v * rows
  a, b = (x + 0.5) % 1 - 0.5, (y + 0.5) % 1 - 0.5
  joint = np.maximum(Line(a / columns, 0.001), Line(b / rows, 0.002))
  border = np.minimum(_v, 1 - _v)
  band = 1 - Fade(0.052, 0.062, border)
  bolts = Line(np.hypot((a - 0.12) / columns, (b - 0.07) / rows), 0.004)
  patch = Noise(_u, _v, 16, 8, 10) + 0.35 * Noise(_u, _v, 67, 31, 11)
  # Adjacent replaceable panels differ slightly in value. Rub marks collect at their joins.
  panel = Noise((np.floor(x) + 0.5) / columns, np.floor(y) / rows, columns, rows, 12)
  wear = 1 - Fade(0.0, 0.09, border + 0.025 * patch)
  tone = 238 + 18 * panel + 7 * patch - 51 * joint - 61 * band - 36 * wear - 72 * bolts
  height = -1.0 * joint + 1.3 * band + 1.5 * bolts
  blue = np.zeros_like(tone)
  if _tile == 0:
    # Two dark inset service panels with louvres and a narrow blue-grey identification strip.
    panelX = abs(abs(_u - 0.5) - 0.333)
    vent = Line(panelX, 0.054) * Line(_v - 0.77, 0.101)
    slats = Line(((_v - 0.77 + 0.02) % 0.04) - 0.02, 0.005)
    frame = Line(panelX, 0.062) * Line(_v - 0.77, 0.118)
    tone -= 57 * frame + vent * (50 + 75 * slats)
    height += frame - vent * (2 + slats)
    blue = Line(_v - 0.155, 0.019) * Line(_u - 0.5, 0.456)
  elif _tile == 1:
    # A replaceable graphite cuff at the contact end, polished at the lip, scuffed behind it.
    dark = Fade(0.67, 0.84, _v + 0.075 * patch)
    guard = Line(_v - 0.84, 0.085)
    edge = Line(_v - 0.955, 0.015)
    tone = tone * (1 - 0.67 * dark) + 50 * edge + 20 * guard
    height += 1.7 * guard + edge
    blue = Line(_v - 0.22, 0.038)
  else:
    # Thermal breaks at the stacked joints. The lit windows interrupt the band in the keel.
    tone -= 29 * Line(border - 0.09, 0.016)
    blue = Line(_v - 0.825, 0.018)
  color = tone[..., None] * (1 - blue[..., None] * [0.55, 0.33, 0.20])
  dy, dx = np.gradient(height)
  normal = np.stack([-dx, -dy, np.ones_like(dx)], axis=-1)
  return color, 127.5 * (1 + normal / np.linalg.norm(normal, axis=-1, keepdims=True))


def Sheets(_part):
  color, relief = Sheet(_part.images[0]), Sheet(_part.images[1])
  v, u = ((np.indices((TILE, TILE)) + 0.5) / TILE - MARGIN) / (1 - 2 * MARGIN)
  for tile in range(3):
    # Clamp past the rails. Wrap the cylindrical tiles across their side margins.
    images = Finish(np.clip(u, 0, 1) if tile == 0 else u, np.clip(v, 0, 1), tile)
    for sheet, image in zip((color, relief), images):
      sheet[3 * TILE:, tile * TILE:(tile + 1) * TILE] = np.clip(image, 0, 255)
  return color, relief


def Wrap(_hull, _name):
  """Unroll one band. Split corners at the seam and put the tangent along increasing u."""
  axis, centre, low, high, count = BANDS[_name]
  a = _hull.attributes
  tri = _hull.Triangles()
  along = a['POSITION'][tri, axis]
  chosen = (abs(along.min(axis=1) - low) < 0.001) & (abs(along.max(axis=1) - high) < 0.001)
  assert chosen.sum() == count and (a['TEXCOORD_0'][tri[chosen]] < 0.25).all(), _name
  x, y = (axis + 1) % 3, (axis + 2) % 3
  points = a['POSITION'][tri[chosen]]
  u = np.arctan2(points[..., y] - centre[1], points[..., x] - centre[0]) / (2 * np.pi) % 1
  u += (np.ptp(u, axis=1)[:, None] > 0.5) & (u < 0.5)
  v = (along[chosen] - low) / (high - low)
  tile = 2 if axis == 1 else 1
  uv = (np.array([tile, 3]) + MARGIN + (1 - 2 * MARGIN) * np.stack([u, v], axis=-1)) / 4
  corners, index = np.unique(np.column_stack([tri[chosen].ravel(), uv.reshape(-1, 2)]), axis=0, return_inverse=True)
  old = corners[:, 0].astype(int)
  normal = a['NORMAL'][old]
  tangent = np.zeros_like(normal)
  tangent[:, x] = -normal[:, y]
  tangent[:, y] = normal[:, x]
  tangent /= np.linalg.norm(tangent, axis=1, keepdims=True)
  tri[chosen] = len(a['POSITION']) + index.reshape(-1, 3)
  for name, rows in a.items():
    extra = rows[old]
    if name == 'TEXCOORD_0':
      extra = corners[:, 1:]
    elif name == 'TANGENT':
      extra = np.column_stack([tangent, np.ones(len(old))])
    a[name] = np.concatenate([rows, extra.astype(np.float32)])
  _hull.Compact()


def Edit(_part, _name, _sheets):
  materials = _part.document['materials']
  hull = next(p for p in _part.meshes[0] if materials[p.material]['name'] == 'hull')
  look = materials[hull.material]
  paint = look['pbrMetallicRoughness']
  source = _part.document['textures'][paint['baseColorTexture']['index']]['source']
  if _part.document['images'][source]['name'] != 'Cladding':
    raise ValueError(f'{_name} needs the original common sheet')
  if _name in BANDS:
    original = [hull.attributes[key][hull.indices] for key in ('POSITION', 'NORMAL')]
    Wrap(hull, _name)
    for before, key in zip(original, ('POSITION', 'NORMAL')):
      assert np.array_equal(before, hull.attributes[key][hull.indices])
  paint['baseColorTexture'] = Store(_part, 'Station jackets', _sheets[0])
  look['normalTexture']['index'] = Store(_part, 'Station relief', _sheets[1])['index']


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  parts = {name: Glb(MODELS / f'{name}.glb') for name in PARTS}
  sheets = Sheets(parts['CommandCore'])
  for name, part in parts.items():
    Edit(part, name, sheets)
  for name, part in parts.items():
    part.Write(MODELS / f'{name}.glb')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
