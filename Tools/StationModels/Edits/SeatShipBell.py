#!/usr/bin/env python3
"""The seat's ship's engine bell turned again, of the models review of 18 December 2026 (its backlog's B1).

usage: python3 Tools/StationModels/Edits/SeatShipBell.py --write

A record of one edit and not a generator. Of GameData/Models/SeatShip.glb it takes out the bell of 16 sides, the ring
round it and the ten strips that stood no more than 0.06 m proud of its wall, and turns a new bell of 64 sides on the
same profile: the throat 0.756 m in radius at z = 12.095, the exit 1.686 m at z = 15 and the wall's last length
spreading 0.27 m a metre, which is what MakeExhaust.py measures, the glow's shader draws the core's face and its plume
by, and the arrival film is cut to. So Exhaust.glb and Plume.glb come out of MakeExhaust.py as they were. What is new:
- a lip 0.08 m thick where it was 0.26 m, and three hoops 0.08 m proud of the outer wall;
- the plate across the throat in the panel material, where it was truss, so that a cold core is dark.

The inner wall keeps its materials: truss from the throat to the knee and panel over its last length. The review
asked for it in panel on the sheet's ribbed tile. Drawn so in the software preview, it gave back about an eighth of
the core's light (C-46) that the truss wall gives, so that wall is the owner's to choose from the two pictures. The
review's chamber behind the
throat is not made either: the core's light stands at the middle of the hot face, and ADR-073 holds it to a disc's
light along the bell's wall; a face set back in a barrel is hidden from the wall nearest the throat, so the chamber is
the owner's to choose with those figures.

Nothing else of the ship moves. Run on the file as it was before this edit; it refuses another. It needs numpy and no
Blender. MakeExhaust.py --check passes after it with nothing written.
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

SIDES = 64
# The bell stands on the ship's axis, its +Z. What is taken out is every panel and truss face this near the axis and
# this far aft: the bell, its ring and its strips, and nothing else of the ship.
NEAR_AXIS = 2.0
AFT_OF = 10.5
OLD_TRUSS = 500
OLD_PANEL = 64
# The profile, (z, radius) in metres. The block and the neck are the old bell's; the throat and the exit are the
# figures MakeExhaust.py measured from it, and the knee stands where the wall's last length spreads the 0.27 m a metre
# it measured.
BLOCK_FRONT = 10.52
BLOCK_RADIUS = 1.205
NECK = (11.43, 1.205)
WALL_FROM = (12.137, 1.3605)
EXIT = 15.0
EXIT_INNER = 1.686
LIP = 0.08
KNEE = (14.495, 1.54965)
THROAT = (12.095, 0.756)
HOOPS = (12.77, 13.6, 14.43)
HOOP_HALF_WIDTH = 0.08
HOOP_PROUD = 0.08


def OuterRadius(_z):
  share = (_z - WALL_FROM[0]) / (EXIT - WALL_FROM[0])
  return WALL_FROM[1] + (EXIT_INNER + LIP - WALL_FROM[1]) * share


def Profile():
  """The bell's outline from the axis at its front, round its outside, over the lip and down its inside to the axis at
  the throat: (z, radius, the material of the band that ends there), a row a point."""
  points = [(BLOCK_FRONT, 0.0, None), (BLOCK_FRONT, BLOCK_RADIUS, 'truss'), (NECK[0], NECK[1], 'truss'), (WALL_FROM[0], WALL_FROM[1], 'truss')]
  for hoop in HOOPS:
    low, high = hoop - HOOP_HALF_WIDTH, hoop + HOOP_HALF_WIDTH
    points += [(low, OuterRadius(low), 'truss'), (low, OuterRadius(low) + HOOP_PROUD, 'truss'), (high, OuterRadius(high) + HOOP_PROUD, 'truss'),
               (high, OuterRadius(high), 'truss')]
  points += [(EXIT, EXIT_INNER + LIP, 'truss'), (EXIT, EXIT_INNER, 'truss'), (KNEE[0], KNEE[1], 'panel'), (THROAT[0], THROAT[1], 'truss'),
             (THROAT[0], 0.0, 'panel')]
  return points


def Ring(_z, _radius, _steps):
  angle = 2.0 * math.pi * np.asarray(_steps, dtype=np.float64) / SIDES
  return np.stack([_radius * np.cos(angle), _radius * np.sin(angle), np.full(len(angle), _z)], axis=1)


def Around(_normal, _steps):
  """A normal given as (along z, along the radius), at each step round."""
  angle = 2.0 * math.pi * np.asarray(_steps, dtype=np.float64) / SIDES
  return np.stack([_normal[1] * np.cos(angle), _normal[1] * np.sin(angle), np.full(len(angle), _normal[0])], axis=1)


def Band(_from, _to, _normalFrom, _normalTo, _steps):
  """One band between two rings, each step of _steps a column: positions, normals, indices. Faces of no area, as at the
  axis, are left out, and every face is wound the way its normal looks."""
  count = len(_steps)
  positions = np.concatenate([Ring(_from[0], _from[1], _steps), Ring(_to[0], _to[1], _steps)])
  normals = np.concatenate([Around(_normalFrom, _steps), Around(_normalTo, _steps)])
  indices = []
  for column in range(count - 1):
    for corners in ((column, column + 1, count + column + 1), (column, count + column + 1, count + column)):
      a, b, c = (positions[corner] for corner in corners)
      facing = np.cross(b - a, c - a)
      if np.linalg.norm(facing) < 1e-9:
        continue
      indices += corners if facing @ normals[corners[0]] > 0.0 else corners[::-1]
  return positions.astype(np.float32), normals.astype(np.float32), np.array(indices, dtype=np.uint32)


def Facing(_from, _to):
  """The side of the outline the bell's outside is on, as (along z, along the radius): to the left of the way the
  outline runs."""
  dz, dr = _to[0] - _from[0], _to[1] - _from[1]
  length = math.hypot(dz, dr)
  return np.array([-dr / length, dz / length])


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
  truss, panel = primitives['truss'], primitives['panel']
  before = sum(len(primitive.Triangles()) for primitive in primitives.values())
  beforeVertices = sum(len(primitive.attributes['POSITION']) for primitive in primitives.values())

  taken = {}
  for name, primitive in (('truss', truss), ('panel', panel)):
    positions = primitive.attributes['POSITION']
    corners = positions[primitive.Triangles()]
    taken[name] = (np.hypot(corners[..., 0], corners[..., 1]) < NEAR_AXIS).all(axis=1) & (corners[..., 2] > AFT_OF).all(axis=1)
  if (int(taken['truss'].sum()), int(taken['panel'].sum())) != (OLD_TRUSS, OLD_PANEL):
    print('SeatShip.glb does not hold the bell of 16 sides: the edit has been made already, or the ship has been reshaped.')
    return 1
  for name, primitive in (('truss', truss), ('panel', panel)):
    primitive.indices = primitive.Triangles()[~taken[name]].reshape(-1)
    primitive.Compact()

  outline = Profile()
  whole = list(range(SIDES + 1))
  plain = []
  for (fromZ, fromR, _), (toZ, toR, material) in zip(outline, outline[1:]):
    start, end = (fromZ, fromR), (toZ, toR)
    flat = Facing(start, end)
    position, normal, index = Band(start, end, flat, flat, whole)
    if material == 'truss':
      Append(truss, {'POSITION': position, 'NORMAL': normal}, index)
    else:
      plain.append((position, normal, index))
  # The wall's last length and the plate across the throat are plain panel.
  count = 0
  positions, normals, indices = [], [], []
  for position, normal, index in plain:
    positions.append(position)
    normals.append(normal)
    indices.append(index + count)
    count += len(position)
  plate = Primitive(panel.material, {'POSITION': np.concatenate(positions), 'NORMAL': np.concatenate(normals)}, np.concatenate(indices))
  OnThePlainTile(plate)
  Append(panel, plate.attributes, plate.indices)

  for name, primitive in (('truss', truss), ('panel', panel)):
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
