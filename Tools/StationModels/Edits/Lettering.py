#!/usr/bin/env python3
"""Every lettered tile that was mapped mirrored turned the right way round, of the models review of 18 December 2026
(its backlog's B3, step 3).

usage: python3 Tools/StationModels/Edits/Lettering.py [--write] [--models FOLDER]

A record of one edit and not a generator. Without --write it counts and changes nothing. The sheet's image is stored
upright and glTF puts v = 0 at its top, so a face shows a tile as drawn when u runs to a viewer's right as v runs
down: when the turn from dP/du to dP/dv is against the face's own. Where it is with it, the tile is seen in a mirror,
and its letters with it. "AIR LOCK" stood upside-down, mirrored top to bottom, on Command's lock door, on the Dock's
arm and on the Freighter's two doors, and other lettered tiles lay mirrored on faces that look up or down, where
nobody had seen them by eye.

This finds every triangle that lies whole on one lettered tile, at 8 texels a metre or more, and is mapped mirrored. It
takes them an island at a time, an island being triangles that share a vertex, and mirrors the island's coordinates
about the middle of its own span, so the island keeps its place on the sheet and shows the same piece of the tile, now
as drawn. On a wall it mirrors v where the letters stood upside-down and u otherwise; on a face that looks up or down
there is no upside-down, and it mirrors u. A vertex an island shares with a face that stays is doubled first. The
tangent follows as the files hold it, along dP/du with its sign giving dP/dv: its sign turns, and its direction with
u. No position, normal or index of a face moves, and nothing on a tile without letters.

A second run finds nothing to turn. It needs numpy and no Blender.
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
MODELS = ROOT / 'GameData' / 'Models'

# The sheet is four tiles by four, numbered along its rows from the top left. These carry letters.
TILES = 4
LETTERED = {1: 'access line', 2: 'thermal grille', 5: 'caution hatch', 6: 'VZ sign', 8: 'pull to release', 9: 'cargo', 10: 'air lock'}
SHEET_TEXELS = 2048
LEAST_TEXELS_A_METER = 8.0
LEVEL = 0.9


def Mapping(_primitive):
  """For each triangle: whether its mapping has an area, dP/du, dP/dv, its unit normal, its tile where it lies whole
  on one (-1 otherwise), and its texels a metre."""
  triangles = _primitive.Triangles()
  position = _primitive.attributes['POSITION'][triangles].astype(np.float64)
  at = _primitive.attributes['TEXCOORD_0'][triangles].astype(np.float64)
  edge1, edge2 = position[:, 1] - position[:, 0], position[:, 2] - position[:, 0]
  d1, d2 = at[:, 1] - at[:, 0], at[:, 2] - at[:, 0]
  det = d1[:, 0] * d2[:, 1] - d2[:, 0] * d1[:, 1]
  mapped = np.abs(det) > 1e-14
  over = np.where(mapped, det, 1.0)[:, None]
  alongU = (edge1 * d2[:, 1:2] - edge2 * d1[:, 1:2]) / over
  alongV = (edge2 * d1[:, 0:1] - edge1 * d2[:, 0:1]) / over
  normal = np.cross(edge1, edge2)
  area = np.maximum(np.linalg.norm(normal, axis=1), 1e-30)
  normal /= area[:, None]
  middle = at.mean(axis=1)
  cell = np.floor(middle * TILES).astype(int)
  whole = (np.floor((at + (middle[:, None, :] - at) * 1e-4) * TILES).astype(int) == cell[:, None, :]).all(axis=(1, 2))
  tile = np.where(whole, cell[:, 0] + TILES * cell[:, 1], -1)
  return mapped, alongU, alongV, normal, tile, np.sqrt(np.abs(det) / area) * SHEET_TEXELS


def Mirrored(_primitive, _sheet=''):
  """Which triangles lie whole on a lettered tile, closely enough to be read, and are mapped mirrored."""
  mapped, alongU, alongV, normal, tile, texels = Mapping(_primitive)
  # SeatShipMaterials keeps only the top two rows of the common sheet at half resolution.
  # The lower half holds the unlettered pressure dome and nozzle, spanning several old tiles.
  if _sheet in ('Aft finishes', 'Station jackets'):
    texels *= 0.5
  if _sheet == 'Aft finishes':
    mapped &= tile < 2 * TILES
  lettered = mapped & np.isin(tile, list(LETTERED)) & (texels >= LEAST_TEXELS_A_METER)
  return lettered & (np.einsum('ij,ij->i', np.cross(alongU, alongV), normal) > 0.0), lettered


def Islands(_triangles, _chosen):
  """The chosen triangles in groups that share a vertex."""
  parent = {}

  def Find(_at):
    while parent.setdefault(_at, _at) != _at:
      parent[_at] = parent[parent[_at]]
      _at = parent[_at]
    return _at

  for triangle in _chosen:
    first = Find(int(_triangles[triangle, 0]))
    for corner in (1, 2):
      parent[Find(int(_triangles[triangle, corner]))] = first
  groups = {}
  for triangle in _chosen:
    groups.setdefault(Find(int(_triangles[triangle, 0])), []).append(int(triangle))
  return list(groups.values())


def Turn(_primitive, _sheet=''):
  """Turns the primitive's mirrored lettered islands, and says of each: its tile, its triangles and which way."""
  if 'TEXCOORD_0' not in _primitive.attributes:
    return []
  mirrored, _ = Mirrored(_primitive, _sheet)
  if not mirrored.any():
    return []
  _, alongU, alongV, normal, tile, _ = Mapping(_primitive)
  triangles = _primitive.Triangles().copy()
  attributes = {name: rows.copy() for name, rows in _primitive.attributes.items()}
  said = []
  for island in Islands(triangles, np.nonzero(mirrored)[0]):
    # A vertex the island shares with a face that stays is doubled, so that only the island's coordinates move.
    own = np.zeros(len(triangles), dtype=bool)
    own[island] = True
    vertices = np.unique(triangles[island])
    shared = np.intersect1d(vertices, np.unique(triangles[~own]))
    if len(shared):
      first = len(attributes['POSITION'])
      attributes = {name: np.concatenate([rows, rows[shared]]) for name, rows in attributes.items()}
      renumber = np.arange(first, dtype=np.uint32)
      renumber[shared] = first + np.arange(len(shared), dtype=np.uint32)
      triangles[island] = renumber[triangles[island]]
      vertices = np.unique(triangles[island])

    assert len(set(tile[island].tolist())) == 1, 'an island lies on one tile'
    facing = normal[island].mean(axis=0)
    facing /= np.linalg.norm(facing)
    axis = 0
    if abs(facing[1]) < LEVEL:
      up = np.array([0.0, 1.0, 0.0]) - facing * facing[1]
      up /= np.linalg.norm(up)
      right = np.cross(-facing, up)
      imageRight = (alongU[island] / np.linalg.norm(alongU[island], axis=1)[:, None]).mean(axis=0) @ right
      imageUp = -(alongV[island] / np.linalg.norm(alongV[island], axis=1)[:, None]).mean(axis=0) @ up
      if imageUp < -0.5 and imageRight > 0.5:
        axis = 1
    at = attributes['TEXCOORD_0']
    span = at[vertices, axis].astype(np.float64)
    at[vertices, axis] = (span.min() + span.max() - span).astype(np.float32)
    if 'TANGENT' in attributes:
      attributes['TANGENT'][vertices, 3] *= -1.0
      if axis == 0:
        attributes['TANGENT'][vertices, :3] *= -1.0
    said.append((LETTERED[int(tile[island[0]])], len(island), 'top to bottom' if axis else 'left to right', tuple(float(value) for value in np.round(facing, 1) + 0.0)))
  _primitive.attributes = attributes
  _primitive.indices = triangles.reshape(-1).astype(np.uint32)
  return said


def Main():
  arguments = sys.argv[1:]
  write = '--write' in arguments
  arguments = [argument for argument in arguments if argument != '--write']
  models = MODELS
  if arguments[:1] == ['--models'] and len(arguments) == 2:
    models = Path(arguments[1])
  elif arguments:
    print(__doc__)
    return 2

  turned = lettered = 0
  for path in sorted(models.glob('*.glb')):
    part = Glb(path)
    names = [material['name'] for material in part.document['materials']]
    if 'glow' in names:
      continue
    changed = False
    for primitive in part.meshes[0]:
      if 'TEXCOORD_0' not in primitive.attributes:
        continue
      color = part.document['materials'][primitive.material].get('pbrMetallicRoughness', {}).get('baseColorTexture')
      sheet = ''
      if color is not None:
        source = part.document['textures'][color['index']]['source']
        sheet = part.document['images'][source].get('name', '')
      lettered += int(Mirrored(primitive, sheet)[1].sum())
      islands = {}
      for tile, count, way, facing in Turn(primitive, sheet):
        changed = True
        turned += count
        found = islands.setdefault((tile, way, facing), [0, 0])
        found[0] += 1
        found[1] += count
      for (tile, way, facing), (count, triangles) in islands.items():
        print(f'{path.stem}, {names[primitive.material]}: {tile}, {count} island{'' if count == 1 else 's'} of {triangles} triangles facing {facing}, was mirrored {way}')
      assert not Mirrored(primitive, sheet)[0].any(), f'{path.stem}: a lettered tile is still mirrored'
    if write and changed:
      part.Write(path)
  print(f'{"Written" if write else "Counted, nothing written"}: {turned} of {lettered} triangles on lettered tiles turned.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
