"""The palette's `truss`, darker, in every part's file (D355).

`truss` stood at (0.352, 0.353, 0.35), near enough to `hull` and at one luminance with `accent` that a frame read as
the wall behind it. It goes to (0.24, 0.245, 0.25), the middle value between `hull` and `panel`.

Only the one colour changes: each file's JSON is written back with its other numbers as they were read, and its binary
chunk untouched (Glb.py). Blender is not needed.

usage: python3 Tools/StationModels/Edits/Palette.py [--write]
"""

import sys
from pathlib import Path

import Glb

MODELS = Path(__file__).resolve().parents[3] / 'GameData' / 'Models'
BEFORE = [0.352, 0.353, 0.35]
AFTER = [0.24, 0.245, 0.25]
TOLERANCE = 0.001  # as the loader's, between two files' colours for one material


def Main():
  write = '--write' in sys.argv[1:]
  changed = []
  for path in sorted(MODELS.glob('*.glb')):
    document, binary = Glb.ReadChunks(path)
    for material in document.get('materials', []):
      if material.get('name') != 'truss':
        continue
      factor = material['pbrMetallicRoughness']['baseColorFactor']
      if all(abs(have - want) <= TOLERANCE for have, want in zip(factor, AFTER)):
        continue
      if not all(abs(have - want) <= TOLERANCE for have, want in zip(factor, BEFORE)):
        sys.exit(f'{path.name}: its truss is {factor[:3]}, neither the colour this edit moves nor the one it moves to')
      material['pbrMetallicRoughness']['baseColorFactor'] = AFTER + factor[3:]
      changed.append(path.name)
      if write:
        Glb.WriteChunks(path, document, binary)
  if not changed:
    sys.exit('No file holds the truss this edit moves: it has been made.')
  print(f'{"Wrote" if write else "Would write"} {len(changed)} files: truss from {BEFORE} to {AFTER}.')


if __name__ == '__main__':
  Main()
