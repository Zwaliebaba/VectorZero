"""The review's shared Blender capture set: every part from the standard views, in the diagnostic modes.

usage: python3 BatchTurnarounds.py OUT_DIR [--share I/N] [--only PART ...]

Writes OUT_DIR/<Part>/<Part>-<view>-<mode>.png and appends one line a shot to OUT_DIR/Shots-<I>.log (Shoot3D's SHOT
line: the camera, the scale in metres a pixel, the star's place). Blender (Cycles) pictures, not the game.
"""

import argparse
import contextlib
import io
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import Shoot3D  # noqa: E402

sys.path.insert(0, str(Shoot3D.ROOT / 'Tools' / 'StationModels'))
from PartNames import PART_IDS  # noqa: E402

SHOTS = (  # view, mode, extra arguments
  ('three', 'star', []), ('threerear', 'star', []), ('front', 'star', []), ('side', 'star', []), ('rear', 'star', []),
  ('top', 'star', []), ('three', 'star', ['--dark']),
  ('three', 'clay', []), ('side', 'clay', []), ('three', 'wire', []), ('three', 'normals', []), ('three', 'materials', []),
  ('three', 'albedo', []), ('three', 'backfaces', []), ('threerear', 'backfaces', []), ('side', 'black', []),
  ('front', 'black', []), ('top', 'black', []),
)


def Main():
  parser = argparse.ArgumentParser()
  parser.add_argument('out')
  parser.add_argument('--share', default='0/1')
  parser.add_argument('--only', nargs='*')
  parser.add_argument('--px', default='800')
  arguments = parser.parse_args()
  share, shares = (int(value) for value in arguments.share.split('/'))
  out = Path(arguments.out)
  out.mkdir(parents=True, exist_ok=True)
  names = [name for name, _ in sorted(PART_IDS.items(), key=lambda item: item[1])]
  if arguments.only:
    names = [name for name in names if name in arguments.only]
  log = open(out / f'Shots-{share}.log', 'a')
  for at, name in enumerate(names):
    if at % shares != share:
      continue
    for view, mode, extra in SHOTS:
      label = f'{name}-{view}-{mode}' + ('-dark' if '--dark' in extra else '')
      if (out / name / f'{label}.png').exists():
        continue
      shot = Shoot3D.Parser().parse_args(['--part', name, '--view', view, '--mode', mode, '--px', arguments.px,
                                          '--out', str(out / name), '--name', label, *extra])
      captured = io.StringIO()
      with contextlib.redirect_stdout(captured):
        Shoot3D.Shoot(shot)
      for line in captured.getvalue().splitlines():
        if line.startswith('SHOT'):
          log.write(f'{name} {line}\n')
          log.flush()
      print(label, flush=True)


if __name__ == '__main__':
  Main()
