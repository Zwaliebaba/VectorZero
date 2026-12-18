"""Agent 4: the round forms Shading.py's ring finder does not catch (their rings are not on one plane of an axis, or are
not circles): the shield coil's tubes, the trader's spherical tanks, the array's dish. For each large shell it counts
the distinct angles of its points about each axis through the shell's own middle.

usage: python3 RoundByHand.py      # writes RoundByHand.csv here. Reads GameData/Models read-only.
"""
import csv
import math
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Shells import Mesh  # noqa: E402
from Glb import Load  # noqa: E402

WANTED = {'ShieldCoil': 600, 'Trader': 250, 'ArrayMast': 60, 'SurveyShip': 600}  # least triangles of a shell to look at


def Main():
  rows = []
  for part, least in WANTED.items():
    mesh = Mesh(Load(part))
    for shell in range(mesh.shellCount):
      triangles = mesh.ShellTriangles(shell)
      if len(triangles) < least:
        continue
      points = mesh.WP[np.unique(mesh.CT[triangles])]
      low, high = points.min(axis=0), points.max(axis=0)
      middle = 0.5 * (low + high)
      best = None
      for axis in range(3):
        others = [a for a in range(3) if a != axis]
        flat = points[:, others] - middle[others]
        radius = np.linalg.norm(flat, axis=1)
        keep = radius > 0.05 * radius.max()
        angles = np.round(np.degrees(np.arctan2(flat[keep, 1], flat[keep, 0])) / 0.05) * 0.05
        distinct = np.unique(angles)
        distinct = distinct[np.append(True, np.diff(distinct) > 0.2)]
        gaps = np.diff(np.append(distinct, distinct[0] + 360.0))
        even = float(gaps.max() / gaps.mean()) if len(gaps) else 99.0
        if even < 1.2 and (best is None or len(distinct) > best[1]):
          best = ('XYZ'[axis], len(distinct), float(radius.max()))
      if best is None:
        continue
      axis, segments, radius = best
      rows.append({'part': part, 'shell': shell, 'triangles': len(triangles), 'materials': ' '.join(mesh.ShellMaterials(shell)),
                   'sizeX': round(float(high[0] - low[0]), 2), 'sizeY': round(float(high[1] - low[1]), 2), 'sizeZ': round(float(high[2] - low[2]), 2),
                   'axis': axis, 'segmentsAround': segments, 'largestRadiusMeters': round(radius, 3),
                   'sagittaMeters': round(radius * (1 - math.cos(math.pi / segments)), 4), 'cornerDegrees': round(360.0 / segments, 2)})
  # the array's dish is tilted: take its axis from its points (the direction of least spread) and count angles about it
  mesh = Mesh(Load('ArrayMast'))
  for shell in range(mesh.shellCount):
    triangles = mesh.ShellTriangles(shell)
    points = mesh.WP[np.unique(mesh.CT[triangles])]
    size = points.max(axis=0) - points.min(axis=0)
    if len(triangles) < 100 or size.max() < 12.0 or size.max() > 20.0:
      continue
    middle = points.mean(axis=0)
    _, _, vt = np.linalg.svd(points - middle)
    normal = vt[2]
    u, v = vt[0], vt[1]
    flat = np.stack([(points - middle) @ u, (points - middle) @ v], axis=1)
    centre = 0.5 * (flat.max(axis=0) + flat.min(axis=0))
    flat -= centre
    radius = np.linalg.norm(flat, axis=1)
    rim = radius > 0.9 * radius.max()
    angles = np.sort(np.degrees(np.arctan2(flat[rim, 1], flat[rim, 0])))
    distinct = angles[np.append(True, np.diff(angles) > 1.0)]
    segments = len(distinct)
    rows.append({'part': 'ArrayMast', 'shell': shell, 'triangles': len(triangles), 'materials': ' '.join(mesh.ShellMaterials(shell)),
                 'sizeX': round(float(size[0]), 2), 'sizeY': round(float(size[1]), 2), 'sizeZ': round(float(size[2]), 2),
                 'axis': 'tilted (%.2f %.2f %.2f)' % tuple(normal), 'segmentsAround': segments, 'largestRadiusMeters': round(float(radius.max()), 3),
                 'sagittaMeters': round(float(radius.max()) * (1 - math.cos(math.pi / segments)), 4), 'cornerDegrees': round(360.0 / segments, 2)})
  with open(HERE / 'RoundByHand.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(rows[0].keys()))
    writer.writeheader()
    writer.writerows(rows)
  for row in rows:
    print(row)


if __name__ == '__main__':
  Main()
