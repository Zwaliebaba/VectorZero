"""Agent 4: pixels a metre of every placed part in every software-preview draw list.

usage: python3 PixelsPerMeter.py
Reads Evidence/Preview/**/<frame>.json (the game's own camera and placements) and GameData/Models (bounds only), and
writes PixelsPerMeter.csv here. For each placed part it samples a 5 x 5 x 5 grid of points in the part's box, keeps the
points that land on the frame in front of the eye, and reports the scale there: the largest singular value of the
Jacobian of (pixel x, pixel y) by world position, i.e. pixels a metre for a length held square to the line of sight.
Figures are the game camera's; they do not depend on the rasterizer. Nothing is written outside this folder.
"""
import csv
import json
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import PARTS, Load, Soup  # noqa: E402

PREVIEW = HERE.parent / 'Preview'


def Bounds():
  out = {}
  for name in PARTS:
    positions = Soup(Load(name))[0]
    out[name] = (positions.min(axis=0), positions.max(axis=0))
  return out


def Scale(_clip, _world, _point, _width, _height):
  """(pixel, pixels a metre) of a point in the part's space, or None behind the eye."""
  def Pixel(_p):
    seen = _clip @ np.append(_world @ np.append(_p, 1.0), 1.0)
    if seen[3] <= 1e-6:
      return None
    return np.array([(seen[0] / seen[3] * 0.5 + 0.5) * _width, (1.0 - (seen[1] / seen[3] * 0.5 + 0.5)) * _height])
  centre = Pixel(_point)
  if centre is None:
    return None
  step = 0.01
  jacobian = np.zeros((2, 3))
  for axis in range(3):
    moved = np.array(_point, dtype=float)
    moved[axis] += step
    other = Pixel(moved)
    if other is None:
      return None
    jacobian[:, axis] = (other - centre) / step
  return centre, float(np.linalg.svd(jacobian, compute_uv=False)[0])


def Main():
  bounds = Bounds()
  rows = []
  for dump in sorted(PREVIEW.rglob('*.json')):
    try:
      frame = json.loads(dump.read_text())
    except (json.JSONDecodeError, UnicodeDecodeError):
      continue
    if 'items' not in frame:
      continue
    width, height = frame['w'], frame['h']
    for item in frame['items']:
      if 'm' not in item:
        continue
      mesh = item['m']
      clip = np.array(mesh['clip'], dtype=float).reshape(4, 4)
      for at, placed in enumerate(mesh['parts']):
        name = PARTS[placed['p']]
        low, high = bounds[name]
        world = np.array(placed['w'], dtype=float).reshape(3, 4)
        seen = []
        for fx in np.linspace(0, 1, 5):
          for fy in np.linspace(0, 1, 5):
            for fz in np.linspace(0, 1, 5):
              point = low + (high - low) * np.array([fx, fy, fz])
              result = Scale(clip, world, point, width, height)
              if result is None:
                continue
              pixel, scale = result
              if 0 <= pixel[0] < width and 0 <= pixel[1] < height:
                seen.append(scale)
        centre = Scale(clip, world, (low + high) / 2, width, height)
        extra = {}
        if name == 'SeatShip':
          for label, point in (('bellExit', (0.0, 0.0, 15.0)), ('throat', (0.0, 0.0, 12.095))):
            result = Scale(clip, world, np.array(point), width, height)
            extra[label] = round(result[1], 2) if result else ''
        rows.append({'frame': dump.stem, 'group': dump.parent.name, 'instance': at, 'part': name, 'lamp': placed['l'],
                     'frameWidth': width, 'frameHeight': height, 'pixelsPerMillimeter': round(frame.get('pixelsPerMillimeter', 0), 3),
                     'onFramePoints': len(seen),
                     'pxPerMeterCentre': round(centre[1], 3) if centre else '',
                     'pxPerMeterMax': round(max(seen), 3) if seen else '',
                     'pxPerMeterMedian': round(float(np.median(seen)), 3) if seen else '',
                     'bellExitPxPerMeter': extra.get('bellExit', ''), 'throatPxPerMeter': extra.get('throat', '')})
  fields = list(rows[0].keys())
  with open(HERE / 'PixelsPerMeter.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=fields)
    writer.writeheader()
    writer.writerows(rows)
  print(len(rows), 'placed parts over', len({row['frame'] for row in rows}), 'frames')
  # The closest view of each part: in ordinary play (Gameplay and Motion) and in the arrival.
  best = {}
  for row in rows:
    if row['pxPerMeterMax'] == '':
      continue
    group = 'arrival' if 'arrival' in row['frame'] or row['frame'].startswith(('p-motion-bell', 'p-motion-lock', 'p-motion-turnover')) else 'play'
    for size in ('p', 't', 'd'):
      if row['frame'].startswith(size + '-'):
        key = (row['part'], group, size)
        if key not in best or row['pxPerMeterMax'] > best[key][0]:
          best[key] = (row['pxPerMeterMax'], row['frame'])
  with open(HERE / 'ClosestViews.csv', 'w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(['part', 'use', 'size', 'pxPerMeterMax', 'frame', 'millimetresPerMeter'])
    density = {'p': 780 / 70, 't': 2560 / 274, 'd': 2 * 96 / 25.4}
    for (part, group, size), (scale, name) in sorted(best.items(), key=lambda item: (PARTS.index(item[0][0]), item[0][1], item[0][2])):
      writer.writerow([part, group, size, scale, name, round(scale / density[size], 3)])
  print('closest views written')


if __name__ == '__main__':
  Main()
