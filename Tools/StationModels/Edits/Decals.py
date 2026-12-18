#!/usr/bin/env python3
"""The sheet's patterned tiles laid back on the free site and the build frame, by the owner's word of 18 December 2026.

usage: python3 Tools/StationModels/Edits/Decals.py --write

A record of one edit and not a generator. Collar.py and BuildFrame.py rebuilt the two parts with every face on the
sheet's plain tile, which is one flat colour. The parts they replaced carried patterned tiles: the free site 24 clamps
and 6 access panels, 103 m2, and the build frame 8 access panels and 4 grilles on its platforms, 124 m2, beside the 16
clamps it kept. The owner, shown that, asked for patterned tiles on both again.

A tile stands here as it stands on the seed's parts: it is the top of a block raised from the wall, 0.25 m proud, with
the whole tile across the top and the block's four sides on the plain tile. A block has no bottom: that face would lie
inside the wall, where Enclosed.py takes faces out. Each tile reads the right way round, its u to the right and its v
down as the face is seen, which Lettering.py's own test holds after the write.

- Collar.glb, the free site: an access panel, 2.2 m square, in the middle of each of the spine's six lower faces that
  carry no arm; and a clamp, 1.4 m by 2.0 m, under the arm of each of the other six and on each of the twelve upper
  faces. 6 access panels in hull and 18 clamps in panel, as the part it replaced had them.
- BuildFrame.glb, the build frame: on the two side faces of each of the four lamp housings, an access panel and a
  thermal grille twice over up the face, each 1.8 m by 0.9 m. The frame is stretched along the spire to fit its
  section, so they are laid wide and low, as the seed's access panels were. 16 of each, in panel.

Nothing else of either part moves. It finds the faces in the files and refuses a file that does not hold them, or that
holds a patterned tile where this lays one. It needs numpy and no Blender.
"""

import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Lettering import Mirrored  # noqa: E402
from Raider import OnThePlainTile  # noqa: E402
from SeatShipBell import Append  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
MODELS = ROOT / 'GameData' / 'Models'

UP = np.array([0.0, 1.0, 0.0])
PROUD = 0.25
# The sheet is four tiles a side, and a tile is laid from 0.04 to 0.96 of itself, as the seed's are.
INSET = 0.04
THERMAL_GRILLE = (2, 0)
CLAMP = (3, 1)
ACCESS_PANEL = (3, 2)
# The free site: its spine's lower and upper faces, their width and heights, the height its arms stand at, and where
# a clamp stands under one.
SPINE_WIDTH = 3.106
SPINE_LOWER = 8.6
SPINE_UPPER = 2.8
ARM_MIDDLE = 7.0
UNDER_ARM = 3.7
# The build frame: a lamp housing's side face, and how far up it each tile stands.
HOUSING_WIDTH = 2.2
HOUSING_HEIGHT = 10.0
HOUSING_TILES = ((6.6, ACCESS_PANEL), (8.9, THERMAL_GRILLE), (11.2, ACCESS_PANEL), (13.5, THERMAL_GRILLE))


def Walls(_primitive):
  """The primitive's flat upright faces, a face being triangles of one plane joined by a corner: (normal, the middle
  of its box, its width across, its height)."""
  positions = _primitive.attributes['POSITION'].astype(np.float64)
  triangles = _primitive.Triangles()
  corners = positions[triangles]
  normals = np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0])
  area = np.linalg.norm(normals, axis=1)
  planes = defaultdict(list)
  for index in np.nonzero(area > 1e-9)[0]:
    normal = normals[index] / area[index]
    if abs(normal[1]) < 1e-3:
      planes[(tuple(np.round(normal, 3)), round(float(normal @ corners[index, 0]), 3))].append(index)
  walls = []
  for (normal, offset), members in planes.items():
    at = defaultdict(list)
    for member in members:
      for corner in corners[member]:
        at[tuple(np.round(corner, 3))].append(member)
    seen = set()
    for member in members:
      if member in seen:
        continue
      piece, stack = [], [member]
      seen.add(member)
      while stack:
        current = stack.pop()
        piece.append(current)
        for corner in corners[current]:
          for other in at[tuple(np.round(corner, 3))]:
            if other not in seen:
              seen.add(other)
              stack.append(other)
      points = corners[piece].reshape(-1, 3)
      normal = np.array(normal)
      right = np.cross(UP, normal)
      across, up = points @ right, points @ UP
      middle = normal * offset + right * 0.5 * (across.min() + across.max()) + UP * 0.5 * (up.min() + up.max())
      walls.append((normal, middle, float(np.ptp(across)), float(np.ptp(up))))
  return walls


def Sized(_walls, _width, _height):
  return [wall for wall in _walls if abs(wall[2] - _width) < 0.02 and abs(wall[3] - _height) < 0.02]


def Wound(_attributes, _indices):
  """The triangles of _indices, each turned to wind the way its first corner's normal looks."""
  triangles = np.array(_indices, dtype=np.uint32).reshape(-1, 3)
  corners = _attributes['POSITION'][triangles].astype(np.float64)
  facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), _attributes['NORMAL'][triangles[:, 0]].astype(np.float64))
  triangles[facing < 0.0] = triangles[facing < 0.0][:, ::-1]
  return triangles.reshape(-1)


def Block(_primitive, _normal, _middle, _width, _height, _tile):
  """A block PROUD of the wall at _middle, _width across and _height up, the tile across its top, added to _primitive."""
  right = np.cross(UP, _normal)
  low = [_middle + right * x * 0.5 * _width + UP * y * 0.5 * _height for x, y in ((-1, 1), (1, 1), (1, -1), (-1, -1))]
  high = [corner + _normal * PROUD for corner in low]
  # The top, from its top left corner round by the right as the face is seen: u to the right and v down.
  u = [(_tile[0] + INSET) / 4.0, (_tile[0] + 1.0 - INSET) / 4.0]
  v = [(_tile[1] + INSET) / 4.0, (_tile[1] + 1.0 - INSET) / 4.0]
  top = {'POSITION': np.array(high, dtype=np.float32), 'NORMAL': np.tile(_normal, (4, 1)).astype(np.float32),
         'TEXCOORD_0': np.array([(u[0], v[0]), (u[1], v[0]), (u[1], v[1]), (u[0], v[1])], dtype=np.float32),
         'TANGENT': np.tile(np.append(right, -1.0), (4, 1)).astype(np.float32)}
  Append(_primitive, top, Wound(top, [0, 1, 2, 0, 2, 3]))
  # The four sides, each from the wall to the top, on the plain tile.
  positions, normals, indices = [], [], []
  for first, second in ((0, 1), (1, 2), (2, 3), (3, 0)):
    out = np.cross(_normal, high[second] - high[first])
    out /= np.linalg.norm(out)
    start = len(positions)
    positions += [low[first], low[second], high[second], high[first]]
    normals += [out] * 4
    indices += [start, start + 1, start + 2, start, start + 2, start + 3]
  sides = Primitive(_primitive.material, {'POSITION': np.array(positions, dtype=np.float32), 'NORMAL': np.array(normals, dtype=np.float32)},
                    np.array(indices, dtype=np.uint32))
  sides.indices = Wound(sides.attributes, indices)
  OnThePlainTile(sides)
  Append(_primitive, sides.attributes, sides.indices)


def Patterned(_primitive):
  """How many of the primitive's triangles lie off the plain tile."""
  middle = _primitive.attributes['TEXCOORD_0'][_primitive.Triangles()].mean(axis=1)
  return int(((np.floor(middle[:, 0] * 4) != 0) | (np.floor(middle[:, 1] * 4) != 0)).sum())


def Collar(_part, _primitives):
  hull, panel = _primitives['hull'], _primitives['panel']
  walls = Walls(hull)
  lower, upper = Sized(walls, SPINE_WIDTH, SPINE_LOWER), Sized(walls, SPINE_WIDTH, SPINE_UPPER)
  if (len(lower), len(upper)) != (12, 12) or Patterned(hull) or Patterned(panel):
    return None
  # An arm stands on a lower face where the part reaches out beyond it within the face's width, at the arms' height.
  reach = np.concatenate([primitive.attributes['POSITION'].astype(np.float64) for primitive in _primitives.values()])
  panels = clamps = 0
  for normal, middle, _, _ in lower:
    right = np.cross(UP, normal)
    beyond = (reach - middle) @ normal
    armed = ((beyond > 1.0) & (np.abs((reach - middle) @ right) < 0.5 * SPINE_WIDTH) & (np.abs(reach[:, 1] - ARM_MIDDLE) < 0.7)).any()
    if armed:
      Block(panel, normal, np.array([middle[0], UNDER_ARM, middle[2]]), 1.4, 2.0, CLAMP)
      clamps += 1
    else:
      Block(hull, normal, middle, 2.2, 2.2, ACCESS_PANEL)
      panels += 1
  for normal, middle, _, _ in upper:
    Block(panel, normal, middle, 1.4, 2.0, CLAMP)
    clamps += 1
  return f'{panels} access panels and {clamps} clamps' if (panels, clamps) == (6, 18) else None


def BuildFrame(_part, _primitives):
  panel = _primitives['panel']
  sides = Sized(Walls(panel), HOUSING_WIDTH, HOUSING_HEIGHT)
  if len(sides) != 8 or Patterned(panel) != 32:
    return None
  for normal, middle, _, _ in sides:
    for height, tile in HOUSING_TILES:
      Block(panel, normal, np.array([middle[0], height, middle[2]]), 1.8, 0.9, tile)
  return f'{len(sides) * 2} access panels and {len(sides) * 2} thermal grilles'


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  written = []
  for name, lay in (('Collar', Collar), ('BuildFrame', BuildFrame)):
    part = Glb(MODELS / f'{name}.glb')
    names = [material['name'] for material in part.document['materials']]
    primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
    before = sum(len(primitive.Triangles()) for primitive in primitives.values())
    laid = lay(part, primitives)
    if laid is None:
      print(f'{name}.glb does not hold the faces this lays tiles on, or holds tiles there already: nothing is written.')
      return 1
    for material, primitive in primitives.items():
      if 'TEXCOORD_0' not in primitive.attributes:
        continue
      corners = primitive.attributes['POSITION'][primitive.Triangles()]
      facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]),
                         primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
      assert (facing > 0.0).all(), f'{name}, {material}: every triangle winds the way its normal looks'
      assert not Mirrored(primitive)[0].any(), f'{name}, {material}: a lettered tile is mirrored'
    after = sum(len(primitive.Triangles()) for primitive in primitives.values())
    written.append((part, name, f'{name}.glb: {laid}; {before} triangles before, {after} after.'))
  for part, name, line in written:
    part.Write(MODELS / f'{name}.glb')
    print(line)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
