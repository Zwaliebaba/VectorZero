"""The radiators pale: every face on the sheet's fin tile moved from `panel` to `hull`, by the owner's choice of 19
December 2026 (D366).

The models review (its backlog's H1) found the radiators, dark and cell-gridded, read as solar arrays, which D302 took
out of the design. D357 held them pale, provisionally, until a test picture of the keel and the seat's ship both ways.
The owner saw it and chose pale.

A face keeps its mapping, so it shows the fin tile as before, multiplied by `hull`'s colour where it was `panel`'s.
The Raider keeps its radiators dark: D358 holds it dark but for three pale faces. A triangle moves with its vertices
(Raider.Move); every other number of a file is written back as it was read (Glb.py). Blender is not needed. It refuses
a file that holds no fin-tile `panel` to move.

usage: python3 Tools/StationModels/Edits/Radiators.py [--write]
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402
from Lettering import Mapping  # noqa: E402
from Raider import Move  # noqa: E402

MODELS = Path(__file__).resolve().parents[3] / 'GameData' / 'Models'
FINS = 4  # the sheet's tile of fins: its first column, second row
KEPT_DARK = {'Raider'}


def Main():
  write = '--write' in sys.argv[1:]
  moved = []
  for path in sorted(MODELS.glob('*.glb')):
    if path.stem in KEPT_DARK:
      continue
    part = Glb(path)
    names = [material['name'] for material in part.document['materials']]
    primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
    if 'panel' not in primitives or 'TEXCOORD_0' not in primitives['panel'].attributes:
      continue
    mapped, _, _, _, tile, _ = Mapping(primitives['panel'])
    chosen = mapped & (tile == FINS)
    if not chosen.any():
      continue
    if 'hull' not in primitives:
      sys.exit(f'{path.name}: it has fins in panel and no hull to move them to: nothing is written.')
    corners = primitives['panel'].attributes['POSITION'][primitives['panel'].Triangles()[chosen]].astype(np.float64)
    area = 0.5 * np.linalg.norm(np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), axis=1).sum()
    Move(primitives['panel'], primitives['hull'], chosen)
    moved.append((part, path, f'{path.stem}: {int(chosen.sum())} triangles, {area:.1f} m2'))
  if not moved:
    sys.exit('No file holds fins in panel: it has been made.')
  for part, path, line in moved:
    if write:
      part.Write(path)
    print(line)
  print(f'{"Wrote" if write else "Would write"} {len(moved)} files.')


if __name__ == '__main__':
  Main()
