"""The Depot's tiers at no turn, so its tanks stand in two columns (D357, the review's H9).

A tier's `Top` turned whatever stood on it 60 degrees on, so a Depot of six had its tanks at six bearings, where they
hid one another. With no turn the tanks stand in two columns of one to three and the level is a count. The turn is the
file's to say (D318): the game stacks a tier on the `Top` of the one below, and a Depot's turn reaches nothing above
the Depot, since each module starts its own.

Only the one rotation changes: the file's JSON is written back with its other numbers as they were read, and its
binary chunk untouched (Glb.py). Blender is not needed.

usage: python3 Tools/StationModels/Edits/DepotTier.py [--write]
"""

import sys
from pathlib import Path

import Glb

PATH = Path(__file__).resolve().parents[3] / 'GameData' / 'Models' / 'DepotTier.glb'
BEFORE = [0.0, 0.5, 0.0, 0.8660254]  # 60 degrees about Y, as a quaternion
AFTER = [0.0, 0.0, 0.0, 1.0]
TOLERANCE = 1e-6


def Main():
  write = '--write' in sys.argv[1:]
  document, binary = Glb.ReadChunks(PATH)
  tops = [node for node in document['nodes'] if node.get('name') == 'Top']
  if len(tops) != 1:
    sys.exit(f'{PATH.name}: {len(tops)} nodes named Top, where one was looked for')
  turn = tops[0].get('rotation', AFTER)
  if all(abs(have - want) <= TOLERANCE for have, want in zip(turn, AFTER)):
    sys.exit('The Top has no turn: this edit has been made.')
  if not all(abs(have - want) <= TOLERANCE for have, want in zip(turn, BEFORE)):
    sys.exit(f'{PATH.name}: its Top turns by {turn}, neither the turn this edit takes out nor none')
  tops[0]['rotation'] = AFTER
  if write:
    Glb.WriteChunks(PATH, document, binary)
  print(f'{"Wrote" if write else "Would write"} {PATH.name}: Top from 60 degrees to no turn.')


if __name__ == '__main__':
  Main()
