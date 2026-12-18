"""Agent 4: smoothing faults. A wide flat face whose corner normals lean away from the face's own normal shades as a
pillow (a gradient across a face that is flat). A round form is excused: its facets are meant to lean by 180/n degrees.

usage: python3 Smoothing.py     # writes Smoothing.csv here; prints the worst faces of each model
A 'wide flat face' is a planar face (triangles joined across edges under 1 degree) at least 1 m across its narrow side
that does not belong to a shell Shading.py found round. Lean is the largest angle between a corner's vertex normal and
the face's own normal.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, PARTS, Load  # noqa: E402
from Shading import Curved, Edges, PlanarFaces  # noqa: E402
from Shells import Mesh  # noqa: E402


def Main():
  rows = []
  for name in PARTS:
    mesh = Mesh(Load(name))
    edges, _ = Edges(mesh)
    faceOf = PlanarFaces(mesh, edges)
    roundShells = {row[0] for row in Curved(mesh, edges)}
    lean = np.degrees(np.arccos(np.clip(np.einsum('tcj,tj->tc', mesh.N[mesh.T], mesh.FN), -1, 1))).max(axis=1)
    trisOf = defaultdict(list)
    for t, f in enumerate(faceOf):
      trisOf[f].append(t)
    total = float(mesh.area.sum())
    wideArea = leanArea5 = leanArea15 = 0.0
    worst = []
    roundArea = float(mesh.area[[int(mesh.shellOf[t]) in roundShells for t in range(len(mesh.T))]].sum())
    for face, tris in trisOf.items():
      if int(mesh.shellOf[tris[0]]) in roundShells:
        continue
      points = np.unique(mesh.CT[tris])
      P = mesh.WP[points]
      normal = mesh.FN[tris[0]]
      centred = P - P.mean(axis=0)
      flat = centred - np.outer(centred @ normal, normal)
      _, _, vt = np.linalg.svd(flat, full_matrices=False)
      width = float(np.ptp(flat @ np.cross(normal, vt[0])))
      length = float(np.ptp(flat @ vt[0]))
      area = float(mesh.area[tris].sum())
      if width < 1.0:
        continue
      wideArea += area
      faceLean = float(lean[tris].max())
      if faceLean > 5.0:
        leanArea5 += area
      if faceLean > 15.0:
        leanArea15 += area
        worst.append((area, faceLean, MATERIALS[mesh.TM[tris[0]]], length, width, P.mean(axis=0)))
    worst.sort(key=lambda item: -item[0])
    rows.append({'part': name, 'surfaceSquareMeters': round(total, 1), 'roundShellShare': round(roundArea / total, 3),
                 'wideFlatShare': round(wideArea / total, 3),
                 'wideFlatLeaningOver5degShare': round(leanArea5 / max(wideArea, 1e-9), 3),
                 'wideFlatLeaningOver15degShare': round(leanArea15 / max(wideArea, 1e-9), 3),
                 'worst': '; '.join(f'{area:.1f} m2 {material} {length:.1f}x{width:.1f} m leaning {faceLean:.0f} deg at ({c[0]:.1f},{c[1]:.1f},{c[2]:.1f})'
                                    for area, faceLean, material, length, width, c in worst[:4])})
    print(rows[-1])
  with open(HERE / 'Smoothing.csv', 'w', newline='') as out:
    writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()))
    writer.writeheader()
    writer.writerows(rows)


if __name__ == '__main__':
  Main()
