#!/usr/bin/env python3
"""The seat's ship's bell's inner wall made dark and ribbed, by the owner's word of 18 December 2026 on the two pictures.

usage: python3 Tools/StationModels/Edits/SeatShipBellWall.py --write

A record of one edit and not a generator. It follows SeatShipBell.py, which turned the bell at 64 sides and left its
inner wall in truss from the throat to the knee and in plain panel over its last length. Of GameData/Models/SeatShip.glb
it takes out those two bands and lays the same wall again in the panel material on the sheet's ribbed tile, in four
gores, so that 32 ribs run from the throat to the exit and the tile's two straps run round. The wall's normals are
smooth over the knee, and each vertex carries the tangent the sheet's relief is read by.

Not a vertex of the wall moves: the throat is 0.756 m in radius at z = 12.095, the knee 1.54965 m at z = 14.495 and the
exit 1.686 m at z = 15. So MakeExhaust.py measures what it measured, Exhaust.glb and Plume.glb come out as they were,
and MakeExhaust.py --check passes after it with nothing written. The plate across the throat, the lip, the hoops and
the rest of the ship are untouched.

What it costs is in ADR-073: panel gives back less of the core's light (C-46) than truss did, so the wall is far darker
under a hot core than the wall SeatShipBell.py left.

Run on the file as SeatShipBell.py and the edits after it left it; it refuses another. It needs numpy and no Blender.
"""

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402
from Raider import Normals  # noqa: E402
from SeatShipBell import EXIT, EXIT_INNER, KNEE, PART, SIDES, THROAT, Append, Band, Facing  # noqa: E402

GORES = 4
# The wall's two bands as SeatShipBell.py left them: 64 sides of two triangles each.
OLD_TRUSS = 2 * SIDES
OLD_PANEL = 2 * SIDES
# A vertex is the wall's if it stands this near the wall's line and its normal looks at the axis at least this much.
ON_THE_WALL = 1e-3
INWARD = -0.9
# The ribbed tile is the third of the sheet's fourth row, 512 texels of 2,048. Its eight ribs stand 55 texels apart
# from 27.5 texels in, so a gore that spans them end to end meets the next gore between two ribs.
SHEET = 2048.0
TILE = 512.0
RIBBED = (2, 3)
RIBS_FROM = 27.5
RIBS_ACROSS = 440.0
WALL_FROM_TEXEL = 22.0
WALL_ACROSS = 468.0


def OnTheWall(_primitive, _from, _to):
  """The triangles of _primitive that lie on the inner wall between two points of its outline, each (z, radius)."""
  positions = _primitive.attributes['POSITION'].astype(np.float64)
  normals = _primitive.attributes['NORMAL'].astype(np.float64)
  radius = np.hypot(positions[:, 0], positions[:, 1])
  z = positions[:, 2]
  wall = _from[1] + (_to[1] - _from[1]) * (z - _from[0]) / (_to[0] - _from[0])
  between = (z > min(_from[0], _to[0]) - ON_THE_WALL) & (z < max(_from[0], _to[0]) + ON_THE_WALL)
  toward = (normals[:, 0] * positions[:, 0] + normals[:, 1] * positions[:, 1]) / np.maximum(radius, 1e-9)
  vertex = between & (np.abs(radius - wall) < ON_THE_WALL) & (toward < INWARD)
  return vertex[_primitive.Triangles()].all(axis=1)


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

  exit = (EXIT, EXIT_INNER)
  taken = {'truss': OnTheWall(truss, THROAT, KNEE), 'panel': OnTheWall(panel, KNEE, exit)}
  if (int(taken['truss'].sum()), int(taken['panel'].sum())) != (OLD_TRUSS, OLD_PANEL):
    print('SeatShip.glb does not hold the wall SeatShipBell.py left: the edit has been made already, or the bell has been reshaped.')
    return 1
  for name, primitive in (('truss', truss), ('panel', panel)):
    primitive.indices = primitive.Triangles()[~taken[name]].reshape(-1)
    primitive.Compact()

  # The wall from the exit to the throat, gore by gore: smooth over the knee, and each gore across the tile's ribs from
  # end to end. Down the tile runs the wall's own length, the exit at the tile's far edge and the throat at its near one.
  wallLength = math.dist(exit, KNEE) + math.dist(KNEE, THROAT)
  kneeFacing = Facing(exit, KNEE) + Facing(KNEE, THROAT)
  kneeFacing /= np.linalg.norm(kneeFacing)
  along = 0.0
  for start, end in ((exit, KNEE), (KNEE, THROAT)):
    flat = Facing(start, end)
    normalFrom = kneeFacing if start == KNEE else flat
    normalTo = kneeFacing if end == KNEE else flat
    fromDown = 1.0 - along / wallLength
    along += math.dist(start, end)
    toDown = 1.0 - along / wallLength
    for gore in range(GORES):
      steps = list(range(gore * SIDES // GORES, (gore + 1) * SIDES // GORES + 1))
      position, normal, index = Band(start, end, normalFrom, normalTo, steps)
      across = RIBS_FROM + RIBS_ACROSS * (np.array(steps) - steps[0]) / (SIDES // GORES)
      uv = np.concatenate([np.stack([across, np.full(len(steps), WALL_FROM_TEXEL + WALL_ACROSS * down)], axis=1) for down in (fromDown, toDown)])
      uv = (np.array(RIBBED) * TILE + uv) / SHEET
      angle = 2.0 * math.pi * np.array(steps * 2) / SIDES
      tangent = np.stack([-np.sin(angle), np.cos(angle), np.zeros(len(angle)), -np.ones(len(angle))], axis=1)
      Append(panel, {'POSITION': position, 'NORMAL': normal, 'TEXCOORD_0': uv.astype(np.float32), 'TANGENT': tangent.astype(np.float32)}, index)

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
