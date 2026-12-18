"""Agent 4: which faces lie just over which. For every near-coincident face Hidden.py listed (HiddenFaces.csv, kind 'near'),
finds the same-facing face within 50 mm that covers its centroid and reports the two materials, which one is outside,
the gap, and the depth the arrival's station-ahead camera needs to tell them apart.

usage: python3 Overlays.py      # reads HiddenFaces.csv, writes Overlays.csv here. Reads GameData/Models read-only.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, Load  # noqa: E402
from Shells import Mesh  # noqa: E402

NEAR_METERS = 20.0  # GameApp/Arrival.cpp:736, the station-ahead shot
ULP = 2.0 ** -24  # a 32-bit float's step just under 1.0; the depth buffer is D32_FLOAT, 0 near and 1 far


def Main():
  faces = [row for row in csv.DictReader(open(HERE / 'HiddenFaces.csv')) if row['kind'] == 'near']
  byPart = defaultdict(list)
  for row in faces:
    byPart[row['part']].append(row)
  out = []
  for part, rows in byPart.items():
    mesh = Mesh(Load(part))
    A, B, C = mesh.P[mesh.T[:, 0]], mesh.P[mesh.T[:, 1]], mesh.P[mesh.T[:, 2]]
    E1, E2 = B - A, C - A
    d00 = np.einsum('ij,ij->i', E1, E1)
    d01 = np.einsum('ij,ij->i', E1, E2)
    d11 = np.einsum('ij,ij->i', E2, E2)
    denom = np.where(np.abs(d00 * d11 - d01 * d01) > 1e-18, d00 * d11 - d01 * d01, 1.0)
    groups = defaultdict(lambda: [0, 0.0])
    for row in rows:
      t = int(row['triangle'])
      p = mesh.centroid[t]
      tv = p[None, :] - A
      distance = np.einsum('tj,tj->t', tv, mesh.FN)  # + : p is in front of (outside) the other face
      w = tv - distance[:, None] * mesh.FN
      wa = np.einsum('ij,ij->i', w, E1)
      wb = np.einsum('ij,ij->i', w, E2)
      bv = (d11 * wa - d01 * wb) / denom
      bw = (d00 * wb - d01 * wa) / denom
      hit = (bv > 0.0) & (bw > 0.0) & (bv + bw < 1.0) & (np.abs(distance) < 0.05) & (np.abs(distance) > 1e-3) & (mesh.FN @ mesh.FN[t] > 0.99)
      for other in np.nonzero(hit)[0]:
        key = (row['material'], MATERIALS[mesh.TM[other]], 'outside' if distance[other] > 0 else 'inside', round(abs(float(distance[other])) * 1000, 1),
               mesh.shellOf[t] == mesh.shellOf[other])
        groups[key][0] += 1
        groups[key][1] += float(mesh.area[t])
    for (material, other, side, gap, sameShell), (count, area) in sorted(groups.items(), key=lambda item: -item[1][1]):
      fightBeyond = (gap / 1000 * NEAR_METERS / ULP) ** 0.5
      out.append({'part': part, 'faceMaterial': material, 'otherMaterial': other, 'faceIs': side, 'gapMillimeters': gap, 'sameShell': sameShell,
                  'triangles': count, 'squareMeters': round(area, 2), 'notSeparableBeyondMeters_near20': round(fightBeyond)})
  with open(HERE / 'Overlays.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(out[0].keys()))
    writer.writeheader()
    writer.writerows(out)
  for row in out:
    if row['squareMeters'] >= 1.0:
      print(row)


if __name__ == '__main__':
  Main()
