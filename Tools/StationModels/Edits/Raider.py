#!/usr/bin/env python3
"""The Raider without a light or a livery of its own, of the models review of 18 December 2026 (its backlog's H7).

usage: python3 Tools/StationModels/Edits/Raider.py --write

A record of one edit and not a generator. It moves faces between the materials of GameData/Models/Raider.glb and
leaves every vertex where the owner put it:
- the eight lamp lights go: a raider lights nothing, as the wreck lights nothing;
- every face of the accent material becomes panel, laid on the sheet's plain tile: accent is the seat's own colour;
- the faces that carried the CAUTION stencil are laid on the plain tile;
- three faces that look ahead become hull, the pale material: the front of each nacelle and the front of the pod.

The lamp's and the glass's faces stay. The game draws a raider with its lamps off (BaseScreen::ShowSiege), which makes
a lamp's face a dark lens and leaves the glass unlit. Run on the file as it was before this edit; it refuses another.
It needs numpy and no Blender.
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
PART = ROOT / 'GameData' / 'Models' / 'Raider.glb'

# The sheet is four tiles a side. Its plain tile is the first, and the CAUTION stencil's the second of the second row.
PLAIN_TILE = np.array([0.125, 0.125], dtype=np.float32)
CAUTION_TILE = (1, 1)
UV_A_METRE = 1.0 / 1100.0
# A hull's nose is its own -Z. The fronts, in metres: each nacelle's at z = 6.47 and the pod's at z = -6.0.
AHEAD = -0.85
NACELLE_FROM_AXIS = 11.5
NACELLE_FRONT = 6.47
POD_HALF_WIDTH = 5.0
POD_FRONT = -6.0
PLANE_SLACK = 0.3


def Normals(_primitive):
  positions = _primitive.attributes['POSITION']
  triangles = _primitive.Triangles()
  a, b, c = (positions[triangles[:, corner]] for corner in range(3))
  normal = np.cross(b - a, c - a)
  length = np.linalg.norm(normal, axis=1, keepdims=True)
  return normal / np.maximum(length, 1e-12), (a + b + c) / 3.0, 0.5 * length[:, 0]


def Move(_from, _to, _chosen):
  """Moves the triangles _chosen of _from, with their vertices, into _to. Both carry the same attributes."""
  triangles = _from.Triangles()
  taken = triangles[_chosen]
  first = len(_to.attributes['POSITION'])
  used, renumbered = np.unique(taken, return_inverse=True)
  _to.attributes = {name: np.concatenate([rows, _from.attributes[name][used]]) for name, rows in _to.attributes.items()}
  _to.indices = np.concatenate([_to.indices, (renumbered.reshape(-1) + first).astype(np.uint32)])
  _from.indices = triangles[~_chosen].reshape(-1)
  _from.Compact()


def OnThePlainTile(_primitive):
  """Gives a primitive that has no texture coordinates the plain tile's, flat along each face, and a tangent to match."""
  normal = _primitive.attributes['NORMAL']
  position = _primitive.attributes['POSITION']
  # Across the normal: the world's up crossed with it, or the world's right where the face looks up or down.
  along = np.cross(np.array([0.0, 1.0, 0.0], dtype=np.float32), normal)
  level = np.linalg.norm(along, axis=1) < 1e-3
  along[level] = np.cross(np.array([1.0, 0.0, 0.0], dtype=np.float32), normal[level])
  along /= np.linalg.norm(along, axis=1, keepdims=True)
  across = np.cross(normal, along)
  uv = PLAIN_TILE + np.stack([np.sum(position * along, axis=1), np.sum(position * across, axis=1)], axis=1) * UV_A_METRE
  _primitive.attributes['TEXCOORD_0'] = uv.astype(np.float32)
  _primitive.attributes['TANGENT'] = np.concatenate([along, np.ones((len(along), 1))], axis=1).astype(np.float32)


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  document = part.document
  names = [material['name'] for material in document['materials']]
  if 'accent' not in names:
    print('Raider.glb has no accent material: the edit has been made already.')
    return 1
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  area = {name: float(Normals(primitive)[2].sum()) for name, primitive in primitives.items()}

  # The lights, and the extension that held them.
  lit = [at for at, node in enumerate(document['nodes']) if 'KHR_lights_punctual' in node.get('extensions', {})]
  assert all(at > max(set(range(len(document['nodes']))) - set(lit)) for at in lit), 'the lights are the last nodes'
  document['nodes'] = [node for at, node in enumerate(document['nodes']) if at not in lit]
  for scene in document['scenes']:
    scene['nodes'] = [at for at in scene['nodes'] if at not in lit]
  document['extensionsUsed'] = [name for name in document.get('extensionsUsed', []) if name != 'KHR_lights_punctual']
  if not document['extensionsUsed']:
    del document['extensionsUsed']
  document.get('extensions', {}).pop('KHR_lights_punctual', None)
  if not document.get('extensions'):
    document.pop('extensions', None)

  # Accent to panel.
  accent = primitives.pop('accent')
  OnThePlainTile(accent)
  panel = primitives['panel']
  Move(accent, panel, np.ones(len(accent.Triangles()), dtype=bool))

  # The stencil off the hull's faces: its tile's coordinates drawn in to the plain tile's middle.
  hull = primitives['hull']
  uv = hull.attributes['TEXCOORD_0']
  triangles = hull.Triangles()
  middle = uv[triangles].mean(axis=1)
  stencilled = (np.floor(middle[:, 0] * 4) == CAUTION_TILE[0]) & (np.floor(middle[:, 1] * 4) == CAUTION_TILE[1])
  corners = np.unique(triangles[stencilled])
  others = np.unique(triangles[~stencilled])
  assert not np.intersect1d(corners, others).size, 'a stencilled face shares a vertex with a plain one'
  tile_middle = (np.array(CAUTION_TILE, dtype=np.float32) + 0.5) / 4.0
  uv[corners] = PLAIN_TILE + (uv[corners] - tile_middle) * 0.05

  # The three pale faces.
  normal, middle, face_area = Normals(panel)
  ahead = normal[:, 2] < AHEAD
  nacelle = (np.abs(middle[:, 0]) > NACELLE_FROM_AXIS) & (np.abs(middle[:, 2] - NACELLE_FRONT) < PLANE_SLACK)
  pod = (np.abs(middle[:, 0]) < POD_HALF_WIDTH) & (np.abs(middle[:, 2] - POD_FRONT) < PLANE_SLACK)
  pale = ahead & (nacelle | pod)
  pale_area = float(face_area[pale].sum())
  Move(panel, hull, pale)

  # The accent's material goes with its faces, and the ones after it take its number.
  gone = names.index('accent')
  document['materials'] = [material for at, material in enumerate(document['materials']) if at != gone]
  part.meshes[0] = [primitive for primitive in part.meshes[0] if primitive is not accent]
  for primitive in part.meshes[0]:
    primitive.material -= 1 if primitive.material > gone else 0
  part.Write(PART)
  total = sum(area.values())
  print(f'Wrote {PART}: {len(lit)} lights gone, {area["accent"]:.1f} m2 of accent to panel, {int(stencilled.sum())} stencilled triangles laid plain, '
        f'{int(pale.sum())} triangles, {pale_area:.1f} m2, {100.0 * pale_area / total:.2f}% of its {total:.0f} m2, made pale.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
