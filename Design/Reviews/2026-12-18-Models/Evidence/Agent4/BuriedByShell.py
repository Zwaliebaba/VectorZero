"""Agent 4: buried triangles shell by shell, for one part (Hidden.py's test: a triangle is buried when at least three of
its four sample points, moved 1 mm out along its normal, lie inside a closed surface by signed ray crossings).

usage: python3 BuriedByShell.py SeatShip      # prints, and writes BuriedByShell-<Part>.csv here. Reads GameData/Models read-only.
"""
import csv
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import Load  # noqa: E402
from Hidden import RAY  # noqa: E402
from Shells import Mesh  # noqa: E402


def Main():
  part = sys.argv[1]
  mesh = Mesh(Load(part))
  A, B, C = mesh.P[mesh.T[:, 0]], mesh.P[mesh.T[:, 1]], mesh.P[mesh.T[:, 2]]
  E1, E2 = B - A, C - A
  weights = np.array([[1 / 3, 1 / 3, 1 / 3], [2 / 3, 1 / 6, 1 / 6], [1 / 6, 2 / 3, 1 / 6], [1 / 6, 1 / 6, 2 / 3]])
  PV = np.cross(RAY, E2)
  det = np.einsum('ij,ij->i', E1, PV)
  good = np.abs(det) > 1e-12
  inv = np.where(good, 1.0 / np.where(good, det, 1.0), 0.0)
  sign = np.sign(mesh.FN @ RAY)
  buried = np.zeros(len(A), dtype=int)
  for w in weights:
    out = w[0] * A + w[1] * B + w[2] * C + 1e-3 * mesh.FN
    for start in range(0, len(out), 256):
      p = out[start:start + 256]
      tv = p[:, None, :] - A[None, :, :]
      u = np.einsum('ptj,tj->pt', tv, PV) * inv
      qv = np.cross(tv, E1[None, :, :])
      v = np.einsum('ptj,j->pt', qv, RAY) * inv
      t = np.einsum('ptj,tj->pt', qv, E2) * inv
      hit = good[None, :] & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
      buried[start:start + 256] += ((hit * sign[None, :]).sum(axis=1) >= 0.5)
  rows = []
  for shell in range(mesh.shellCount):
    triangles = mesh.ShellTriangles(shell)
    points = mesh.WP[np.unique(mesh.CT[triangles])]
    rows.append({'part': part, 'shell': shell, 'materials': ' '.join(mesh.ShellMaterials(shell)), 'triangles': len(triangles),
                 'buriedTriangles': int((buried[triangles] >= 3).sum()), 'low': ' '.join(f'{v:.2f}' for v in points.min(axis=0)),
                 'high': ' '.join(f'{v:.2f}' for v in points.max(axis=0))})
  with open(HERE / f'BuriedByShell-{part}.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(rows[0].keys()))
    writer.writeheader()
    writer.writerows(rows)
  print(part, 'buried', int((buried >= 3).sum()), 'of', len(A))
  for row in rows:
    if row['buriedTriangles'] * 2 >= row['triangles'] and row['triangles'] >= 40:
      print(row)


if __name__ == '__main__':
  Main()
