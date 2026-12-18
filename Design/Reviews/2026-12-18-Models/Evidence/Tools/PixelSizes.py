"""How large each part is on the screen, from the game preview's own draw lists.

usage: python3 PixelSizes.py PREVIEW_DIR OUT_CSV

Review tooling. For every <name>.json the preview driver dumped, it takes each mesh pass, and for each placed part
projects the part's box (the loader's bounds) and, for a ship, its nose and tail, through the pass's own clip matrix
to pixels, as Tools/ScreenPreview/Render.py and MeshVS.hlsl do. The figures are the game's camera's, exactly; they do
not depend on the software rasterizer. A part behind the eye or off the frame is marked.
"""

import csv
import json
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))

from GltfModel import ReadGltf  # noqa: E402
from PartNames import PART_IDS  # noqa: E402

NAMES = {number: name for name, number in PART_IDS.items()}
SHIPS = {'SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider'}


def Main():
  preview = Path(sys.argv[1])
  bounds = {}
  for name in PART_IDS:
    part = ReadGltf((ROOT / 'GameData' / 'Models' / f'{name}.glb').read_bytes())
    bounds[name] = (np.array(part.low), np.array(part.high))
  rows = []
  for dump in sorted(preview.rglob('*.json')):
    try:
      frame = json.loads(dump.read_text())
    except (json.JSONDecodeError, UnicodeDecodeError):
      continue
    if 'items' not in frame:
      continue
    width, height = frame['w'], frame['h']
    perMillimeter = frame.get('pixelsPerMillimeter', 0.0)
    passAt = 0
    for item in frame['items']:
      if 'm' not in item:
        continue
      mesh = item['m']
      clip = np.array(mesh['clip'], dtype=float).reshape(4, 4)
      for at, placed in enumerate(mesh['parts']):
        name = NAMES.get(placed['p'], str(placed['p']))
        low, high = bounds[name]
        world = np.array(placed['w'], dtype=float).reshape(3, 4)

        def Pixel(_point):
          seen = clip @ np.append(world @ np.append(_point, 1.0), 1.0)
          if seen[3] <= 1e-6:
            return None
          return np.array([(seen[0] / seen[3] * 0.5 + 0.5) * width, (1.0 - (seen[1] / seen[3] * 0.5 + 0.5)) * height])

        corners = [Pixel(np.array([x, y, z])) for x in (low[0], high[0]) for y in (low[1], high[1]) for z in (low[2], high[2])]
        if any(corner is None for corner in corners):
          rows.append({'frame': dump.stem, 'group': dump.parent.name, 'pass': passAt, 'instance': at, 'part': name, 'lamp': placed['l'],
                       'flags': placed.get('f', 0), 'note': 'behind the eye'})
          continue
        corners = np.array(corners)
        left, top = corners.min(axis=0)
        right, bottom = corners.max(axis=0)
        onFrame = right > 0 and left < width and bottom > 0 and top < height
        axis = ''
        if name in SHIPS:
          nose = Pixel(np.array([0.0, 0.0, low[2]]))
          tail = Pixel(np.array([0.0, 0.0, high[2]]))
          axis = float(np.linalg.norm(nose - tail))
        else:
          foot = Pixel(np.array([0.0, low[1], 0.0]))
          head = Pixel(np.array([0.0, high[1], 0.0]))
          axis = float(np.linalg.norm(foot - head))
        rows.append({
          'frame': dump.stem, 'group': dump.parent.name, 'pass': passAt, 'instance': at, 'part': name, 'lamp': placed['l'],
          'flags': placed.get('f', 0), 'frameWidth': width, 'frameHeight': height, 'pixelsPerMillimeter': round(perMillimeter, 3),
          'axisPixels': round(axis, 1), 'axisMillimeters': round(axis / perMillimeter, 2) if perMillimeter else '',
          'boxWidthPixels': round(right - left, 1), 'boxHeightPixels': round(bottom - top, 1),
          'boxLeft': round(left, 1), 'boxTop': round(top, 1), 'onFrame': onFrame, 'note': '' if onFrame else 'off the frame',
        })
      passAt += 1
  fields = ['frame', 'group', 'pass', 'instance', 'part', 'lamp', 'flags', 'frameWidth', 'frameHeight', 'pixelsPerMillimeter',
            'axisPixels', 'axisMillimeters', 'boxWidthPixels', 'boxHeightPixels', 'boxLeft', 'boxTop', 'onFrame', 'note']
  with open(sys.argv[2], 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=fields)
    writer.writeheader()
    writer.writerows(rows)
  print(len(rows), 'placed parts over', len({row['frame'] for row in rows}), 'frames')


if __name__ == '__main__':
  Main()
