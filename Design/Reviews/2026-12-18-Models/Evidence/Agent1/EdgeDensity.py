"""Review tooling (Agent 1), read-only: how busy each part's box is in a software-preview frame.
The share of the box's pixels whose luminance gradient (central difference, either axis) exceeds 24 of 255.
usage: python3 EdgeDensity.py <frame name> ..."""
import csv
import sys
from pathlib import Path
import numpy as np
from PIL import Image
HERE = Path(__file__).resolve().parent.parent
rows = list(csv.DictReader(open(HERE / 'Metrics' / 'ApparentSizes.csv')))
for frame in sys.argv[1:]:
  group = next(r['group'] for r in rows if r['frame'] == frame)
  image = np.asarray(Image.open(HERE / 'Preview' / group / f'{frame}.png').convert('L')).astype(np.float32)
  gx = np.abs(image[:, 2:] - image[:, :-2])[1:-1, :]
  gy = np.abs(image[2:, :] - image[:-2, :])[:, 1:-1]
  edge = (np.maximum(gx, gy) > 24)
  for r in rows:
    if r['frame'] != frame or r['onFrame'] != 'True':
      continue
    left, top = int(float(r['boxLeft'])), int(float(r['boxTop']))
    width, height = int(float(r['boxWidthPixels'])), int(float(r['boxHeightPixels']))
    box = edge[max(top, 0):top + height, max(left, 0):left + width]
    if box.size:
      print(f"{frame:10s} {r['part']:12s} box {width:4d} x {height:4d} px  edge pixels {100 * box.mean():5.1f} %  ({int(box.sum())} px)")
