"""Holds the preview's star shadow to the game's (D321): Render.py's StarView and StarVisibility against
NeuronClient/MeshStarShadow.cpp's MeshStarShadowView and MeshStarVisibility, the shader's rule, on the known case
`Driver --star-parity` writes.

usage: python3 Tools/ScreenPreview/StarParity.py

It builds the driver first. It fails when the view's rows differ by more than 1e-5, or a point's share of the star by more
than 0.002, or the mean over the points by more than 1e-4.
"""

import json
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Build  # noqa: E402
import Render  # noqa: E402

MOST_ROW_DIFFERENCE = 1e-5
MOST_SHARE_DIFFERENCE = 0.002
MOST_MEAN_DIFFERENCE = 1e-4


def Main():
  if Build.main() != 0:
    return 1
  with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / 'parity.json'
    subprocess.run([str(Build.DRIVER), '--star-parity', str(path)], check=True)
    case = json.loads(path.read_text())
    depths = np.fromfile(str(path) + '.map', dtype=np.uint16)
  size = Render.STAR_SHADOW_SIZE
  starMap = depths.reshape(size, size)
  view = Render.StarView(case['star'], np.array(case['corners'], dtype=np.float32))
  rows = np.abs(view['clip'].reshape(-1) - np.array(case['clip'], dtype=np.float32)).max()
  texel = np.abs(view['texel'] - np.array(case['texel'], dtype=np.float32)).max()
  depth = abs(float(view['depth']) - case['depth'])
  points = np.array(case['points'], dtype=np.float32)
  game = points[:, 6]
  preview = Render.StarVisibility(starMap, view, points[:, 0:3], points[:, 3:6])
  difference = np.abs(preview - game)
  shaded = int(((game > 0.001) & (game < 0.999)).sum())
  print(f'StarParity: view rows within {rows:.2e}, texels {texel:.2e} m, depth {depth:.2e} m; '
        f'{len(points)} points, {int((game <= 0.001).sum())} dark, {shaded} in a penumbra or at an edge; '
        f'share differs by {difference.max():.5f} at most, {difference.mean():.6f} on the mean')
  failed = rows > MOST_ROW_DIFFERENCE or difference.max() > MOST_SHARE_DIFFERENCE or difference.mean() > MOST_MEAN_DIFFERENCE
  return 1 if failed else 0


if __name__ == '__main__':
  sys.exit(Main())
