"""The palette's `accent`, the stronger blue, in every part's file, by the owner's choice of 19 December 2026 (D366).

`accent` stood at (0.25, 0.39, 0.51), one luminance with `truss` before D357 darkened it. The owner was shown the first
screen and the seat's ship from astern in today's blue and the review's two candidates, (0.10, 0.34, 0.64) and
(0.16, 0.42, 0.66), and chose the second.

Only the one colour changes: each file's JSON is written back with its other numbers as they were read, and its binary
chunk untouched (Glb.py). Blender is not needed.

usage: python3 Tools/StationModels/Edits/Accent.py [--write]
"""

import sys
from pathlib import Path

import Glb

MODELS = Path(__file__).resolve().parents[3] / 'GameData' / 'Models'
BEFORE = [0.25, 0.39, 0.51]
AFTER = [0.16, 0.42, 0.66]
TOLERANCE = 0.001  # as the loader's, between two files' colours for one material


def Main():
  write = '--write' in sys.argv[1:]
  changed = []
  for path in sorted(MODELS.glob('*.glb')):
    document, binary = Glb.ReadChunks(path)
    for material in document.get('materials', []):
      if material.get('name') != 'accent':
        continue
      factor = material['pbrMetallicRoughness']['baseColorFactor']
      if all(abs(have - want) <= TOLERANCE for have, want in zip(factor, AFTER)):
        continue
      if not all(abs(have - want) <= TOLERANCE for have, want in zip(factor, BEFORE)):
        sys.exit(f'{path.name}: its accent is {factor[:3]}, neither the colour this edit moves nor the one it moves to')
      material['pbrMetallicRoughness']['baseColorFactor'] = AFTER + factor[3:]
      changed.append(path.name)
      if write:
        Glb.WriteChunks(path, document, binary)
  if not changed:
    sys.exit('No file holds the accent this edit moves: it has been made.')
  print(f'{"Wrote" if write else "Would write"} {len(changed)} files: accent from {BEFORE} to {AFTER}.')


if __name__ == '__main__':
  Main()
