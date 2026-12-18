#!/usr/bin/env python3
"""The Trader without the seat's colour or the seat's plate, of the models review of 18 December 2026 (its backlog's H2).

usage: python3 Tools/StationModels/Edits/Trader.py --write

A record of one edit and not a generator. It moves faces between the materials of GameData/Models/Trader.glb and
leaves every vertex where the owner put it:
- every face of the accent material becomes truss: accent is the seat's own colour (D357), and truss is the palette's
  middle value, which keeps the hold's band a third value between the pale hull and the dark panel;
- the panel faces that carried the plate "VZ // CRADLE / ORBITAL" are laid on the sheet's plain tile: a caller from
  elsewhere does not wear Cradle's plate.

Its lights, its lamps and its glass stay. Run on the file as it was before this edit; it refuses another. It needs
numpy and no Blender.
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402
from Raider import Move, Normals, PLAIN_TILE  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
PART = ROOT / 'GameData' / 'Models' / 'Trader.glb'

# The sheet is four tiles a side. The plate is the third tile of the second row.
PLATE_TILE = (2, 1)


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  document = part.document
  names = [material['name'] for material in document['materials']]
  if 'accent' not in names:
    print('Trader.glb has no accent material: the edit has been made already.')
    return 1
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  area = {name: float(Normals(primitive)[2].sum()) for name, primitive in primitives.items()}

  # Accent to truss. Neither carries texture coordinates, so the faces move as they are.
  accent = primitives.pop('accent')
  truss = primitives['truss']
  assert sorted(accent.attributes) == sorted(truss.attributes), 'accent and truss carry the same attributes'
  Move(accent, truss, np.ones(len(accent.Triangles()), dtype=bool))

  # The plate off the panel's faces: its tile's coordinates drawn in to the plain tile's middle.
  panel = primitives['panel']
  uv = panel.attributes['TEXCOORD_0']
  triangles = panel.Triangles()
  middle = uv[triangles].mean(axis=1)
  plated = (np.floor(middle[:, 0] * 4) == PLATE_TILE[0]) & (np.floor(middle[:, 1] * 4) == PLATE_TILE[1])
  plate_area = float(Normals(panel)[2][plated].sum())
  corners = np.unique(triangles[plated])
  others = np.unique(triangles[~plated])
  assert not np.intersect1d(corners, others).size, 'a face of the plate shares a vertex with another face'
  tile_middle = (np.array(PLATE_TILE, dtype=np.float32) + 0.5) / 4.0
  uv[corners] = PLAIN_TILE + (uv[corners] - tile_middle) * 0.05

  # The accent's material goes with its faces, and the ones after it take its number.
  gone = names.index('accent')
  document['materials'] = [material for at, material in enumerate(document['materials']) if at != gone]
  part.meshes[0] = [primitive for primitive in part.meshes[0] if primitive is not accent]
  for primitive in part.meshes[0]:
    primitive.material -= 1 if primitive.material > gone else 0
  part.Write(PART)
  total = sum(area.values())
  print(f'Wrote {PART}: {area["accent"]:.1f} m2 of accent, {100.0 * area["accent"] / total:.1f}% of its {total:.0f} m2, to truss; '
        f'{int(plated.sum())} triangles of the plate, {plate_area:.1f} m2, laid plain.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
