#!/usr/bin/env python3
"""The seat's ship's two side tanks turned again at 32 sides, of the models review of 18 December 2026 (its backlog's
B1, step 4).

usage: python3 Tools/StationModels/Edits/SeatShipTanks.py --write

A record of one edit and not a generator. The two tanks of GameData/Models/SeatShip.glb stand either side of the hull,
their axes along the ship's, and the arrival's close shot on the bell holds their after ends beside it. Each was turned
at 12 sides: 1.2855 m in radius, its corners 0.044 m off a circle. This takes out each tank's turned faces, in the hull
material and the two collars' in the panel material, and turns them again on the same profile at 32 sides, 0.006 m off
a circle. The faces are shaded as they were, round the tank and flat along each band, and lie on the sheet's plain
tile, as they did.

What stands on a tank is left as it was: the blocks on its wall, its strut and the plate through it. Nothing else of
the ship moves. Run on the file as it was before this edit; it refuses another. It needs numpy and no Blender.
"""

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Raider import Normals, OnThePlainTile  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
PART = ROOT / 'GameData' / 'Models' / 'SeatShip.glb'

SIDES = 32
# A tank's axis, to starboard; the other's is its mirror in x. Measured from the file, as its profile below is: each
# ring at the mean of its twelve corners, but the after collar at its outermost corner's, which is the ship's width, so
# that the part's box stays as it was.
AXIS = (3.668, -0.3897)
# The box a tank's turned hull faces stand in, to starboard, and how many triangles they were on each side.
BOX = ((2.3, -1.8, -2.2), (5.01, 1.0, 5.2))
OLD_HULL = 212
OLD_PANEL = 96
# The profile, from the axis at the tank's forward end round its outside to the axis at its after end: (z, radius, the
# material of the band that ends there), in metres.
PROFILE = ((-2.1, 0.0, None), (-2.1, 0.807, 'hull'), (-1.14, 1.2855, 'hull'), (-0.49, 1.2855, 'hull'), (-0.47, 1.3255, 'panel'),
           (-0.08, 1.3255, 'panel'), (-0.07, 1.2855, 'hull'), (3.05, 1.2855, 'hull'), (3.07, 1.332, 'panel'), (3.47, 1.332, 'panel'),
           (3.47, 1.2855, 'hull'), (4.15, 1.2855, 'hull'), (4.88, 0.837, 'hull'), (5.15, 0.4885, 'hull'), (5.15, 0.0, 'hull'))
# The collars' rings: a panel face is a collar's where its three corners stand on these, this near them.
COLLARS = ((-0.49, -0.47, -0.08), (3.05, 3.07, 3.47))
COLLAR_RADII = (1.27, 1.35)
NEAR = 0.003


def Band(_from, _to, _axis):
  """One band between two rings round _axis: positions, normals, indices. Its normal looks to the left of the way the
  outline runs, which is outward; faces of no area, as at the axis, are left out."""
  dz, dr = _to[0] - _from[0], _to[1] - _from[1]
  length = math.hypot(dz, dr)
  angle = 2.0 * math.pi * np.arange(SIDES + 1) / SIDES
  rings = [np.stack([_axis[0] + radius * np.cos(angle), _axis[1] + radius * np.sin(angle), np.full(SIDES + 1, z)], axis=1)
           for z, radius in (_from, _to)]
  around = np.stack([dz / length * np.cos(angle), dz / length * np.sin(angle), np.full(SIDES + 1, -dr / length)], axis=1)
  positions = np.concatenate(rings)
  normals = np.concatenate([around, around])
  indices = []
  for column in range(SIDES):
    for corners in ((column, column + 1, SIDES + 2 + column), (column, SIDES + 2 + column, SIDES + 1 + column)):
      a, b, c = (positions[corner] for corner in corners)
      facing = np.cross(b - a, c - a)
      if np.linalg.norm(facing) < 1e-9:
        continue
      indices += corners if facing @ normals[corners[0]] > 0.0 else corners[::-1]
  return positions.astype(np.float32), normals.astype(np.float32), np.array(indices, dtype=np.uint32)


def Append(_primitive, _attributes, _indices):
  first = len(_primitive.attributes['POSITION'])
  _primitive.attributes = {name: np.concatenate([rows, _attributes[name]]) for name, rows in _primitive.attributes.items()}
  _primitive.indices = np.concatenate([_primitive.indices, _indices + first])


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  hull, panel = primitives['hull'], primitives['panel']
  before = sum(len(primitive.Triangles()) for primitive in primitives.values())
  beforeVertices = sum(len(primitive.attributes['POSITION']) for primitive in primitives.values())

  taken = {'hull': np.zeros(len(hull.Triangles()), dtype=bool), 'panel': np.zeros(len(panel.Triangles()), dtype=bool)}
  for side in (1.0, -1.0):
    corners = hull.attributes['POSITION'][hull.Triangles()] * np.array([side, 1.0, 1.0])
    inBox = ((corners > np.array(BOX[0])) & (corners < np.array(BOX[1]))).all(axis=(1, 2))
    corners = panel.attributes['POSITION'][panel.Triangles()]
    radius = np.hypot(corners[..., 0] - side * AXIS[0], corners[..., 1] - AXIS[1])
    onACollar = np.zeros(len(corners), dtype=bool)
    for rings in COLLARS:
      onRings = (np.abs(corners[..., 2, None] - np.array(rings)) < NEAR).any(axis=2).all(axis=1)
      onACollar |= onRings & ((radius > COLLAR_RADII[0]) & (radius < COLLAR_RADII[1])).all(axis=1)
    if (int(inBox.sum()), int(onACollar.sum())) != (OLD_HULL, OLD_PANEL):
      print('SeatShip.glb does not hold the tanks of 12 sides: the edit has been made already, or the ship has been reshaped.')
      return 1
    taken['hull'] |= inBox
    taken['panel'] |= onACollar
  for name, primitive in (('hull', hull), ('panel', panel)):
    primitive.indices = primitive.Triangles()[~taken[name]].reshape(-1)
    primitive.Compact()

  for side in (1.0, -1.0):
    axis = (side * AXIS[0], AXIS[1])
    for (fromZ, fromR, _), (toZ, toR, material) in zip(PROFILE, PROFILE[1:]):
      position, normal, index = Band((fromZ, fromR), (toZ, toR), axis)
      band = Primitive(primitives[material].material, {'POSITION': position, 'NORMAL': normal}, index)
      OnThePlainTile(band)
      Append(primitives[material], band.attributes, band.indices)

  for name, primitive in (('hull', hull), ('panel', panel)):
    corners = primitive.attributes['POSITION'][primitive.Triangles()]
    facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]),
                       primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'
  part.Write(PART)

  after = sum(len(primitive.Triangles()) for primitive in primitives.values())
  afterVertices = sum(len(primitive.attributes['POSITION']) for primitive in primitives.values())
  print(f'SeatShip.glb: {before} triangles and {beforeVertices} vertices before, {after} and {afterVertices} after.')
  total = sum(float(Normals(primitive)[2].sum()) for primitive in primitives.values())
  for name, primitive in primitives.items():
    area = float(Normals(primitive)[2].sum())
    print(f'  {name}: {len(primitive.Triangles())} triangles, {area:.1f} m2, {area / total:.1%}')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
