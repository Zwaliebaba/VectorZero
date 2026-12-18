"""Agent 4: buried faces, coincident faces and near-coincident faces of every model.

usage: python3 Hidden.py [Part ...]      # writes Hidden.csv and HiddenFaces.csv here
Reads GameData/Models read-only. For each triangle it takes four sample points (the centroid and three points two thirds
of the way to each corner) and asks, by brute force against every triangle of the model:
  buried        the point, moved 1 mm out along its face's normal, lies inside a closed shell: the signed count of crossings
                of a ray from it (crossings leaving a surface minus crossings entering one) is 1 or more;
  coincident    another face, not of the same planar face, lies in the same plane within 1 mm, facing the same way, and
                covers the point: two faces drawn at one depth, which a depth buffer cannot order (z-fighting);
  near          the same, 1 mm to 50 mm in front of or behind the point: a face laid just over another.
A triangle is counted when at least three of its four points say so.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, PARTS, Load  # noqa: E402
from Shading import Edges, PlanarFaces  # noqa: E402
from Shells import Mesh  # noqa: E402

RAY = np.array([0.5377, 0.6124, 0.5794])
RAY /= np.linalg.norm(RAY)


def Measure(_name):
  mesh = Mesh(Load(_name))
  edges, _ = Edges(mesh)
  faceOf = PlanarFaces(mesh, edges)
  A = mesh.P[mesh.T[:, 0]]
  B = mesh.P[mesh.T[:, 1]]
  C = mesh.P[mesh.T[:, 2]]
  E1, E2 = B - A, C - A
  FN = mesh.FN
  count = len(mesh.T)
  weights = np.array([[1 / 3, 1 / 3, 1 / 3], [2 / 3, 1 / 6, 1 / 6], [1 / 6, 2 / 3, 1 / 6], [1 / 6, 1 / 6, 2 / 3]])
  samples = (weights[None, :, 0, None] * A[:, None, :] + weights[None, :, 1, None] * B[:, None, :] + weights[None, :, 2, None] * C[:, None, :])
  samples = samples.reshape(-1, 3)
  owner = np.repeat(np.arange(count), 4)
  buried = np.zeros(len(samples), dtype=bool)
  coincident = np.zeros(len(samples), dtype=bool)
  near = np.zeros(len(samples), dtype=bool)
  nearGap = np.full(len(samples), np.inf)
  coincidentWith = np.full(len(samples), -1)
  # Möller-Trumbore, set up once for the fixed ray
  PV = np.cross(RAY, E2)
  det = np.einsum('ij,ij->i', E1, PV)
  good = np.abs(det) > 1e-12
  inv = np.where(good, 1.0 / np.where(good, det, 1.0), 0.0)
  sign = np.sign(FN @ RAY)
  # barycentric set-up for the plane test
  d00 = np.einsum('ij,ij->i', E1, E1)
  d01 = np.einsum('ij,ij->i', E1, E2)
  d11 = np.einsum('ij,ij->i', E2, E2)
  denom = d00 * d11 - d01 * d01
  denom = np.where(np.abs(denom) > 1e-18, denom, 1.0)
  chunk = max(16, int(4e6 // count))
  for start in range(0, len(samples), chunk):
    stop = min(start + chunk, len(samples))
    p = samples[start:stop]
    own = owner[start:stop]
    out = p + 1e-3 * FN[own]
    # ray crossings
    tv = out[:, None, :] - A[None, :, :]
    u = np.einsum('ptj,tj->pt', tv, PV) * inv
    qv = np.cross(tv, E1[None, :, :])
    v = np.einsum('ptj,j->pt', qv, RAY) * inv
    t = np.einsum('ptj,tj->pt', qv, E2) * inv
    hit = good[None, :] & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
    winding = (hit * sign[None, :]).sum(axis=1)
    buried[start:stop] = winding >= 0.5
    # planes
    tv = p[:, None, :] - A[None, :, :]
    distance = np.einsum('ptj,tj->pt', tv, FN)
    close = np.abs(distance) < 0.05
    if close.any():
      pi, ti = np.nonzero(close)
      w = tv[pi, ti] - distance[pi, ti][:, None] * FN[ti]
      wa = np.einsum('ij,ij->i', w, E1[ti])
      wb = np.einsum('ij,ij->i', w, E2[ti])
      bv = (d11[ti] * wa - d01[ti] * wb) / denom[ti]
      bw = (d00[ti] * wb - d01[ti] * wa) / denom[ti]
      inside = (bv > 0.02) & (bw > 0.02) & (bv + bw < 0.98)
      same = np.einsum('ij,ij->i', FN[own[pi]], FN[ti]) > 0.99
      other = faceOf[own[pi]] != faceOf[ti]
      keep = inside & same & other
      pi, ti, dist = pi[keep], ti[keep], distance[pi[keep], ti[keep]]
      flush = np.abs(dist) < 1e-3
      coincident[start + pi[flush]] = True
      coincidentWith[start + pi[flush]] = ti[flush]
      off = ~flush
      near[start + pi[off]] = True
      np.minimum.at(nearGap, start + pi[off], np.abs(dist[off]))
  buriedTri = buried.reshape(count, 4).sum(axis=1)
  coincidentTri = coincident.reshape(count, 4).sum(axis=1)
  nearTri = near.reshape(count, 4).sum(axis=1)
  gapTri = nearGap.reshape(count, 4).min(axis=1)
  withTri = coincidentWith.reshape(count, 4).max(axis=1)
  area = mesh.area
  total = float(area.sum())
  row = {
    'part': _name, 'triangles': count, 'surfaceSquareMeters': round(total, 1),
    'buriedTriangles': int((buriedTri >= 3).sum()), 'buriedShare': round(float((buriedTri >= 3).sum()) / count, 3),
    'buriedAreaShare': round(float(area[buriedTri >= 3].sum()) / total, 3),
    'partlyBuriedTriangles': int(((buriedTri >= 1) & (buriedTri < 3)).sum()),
    'coincidentTriangles': int((coincidentTri >= 3).sum()), 'coincidentSquareMeters': round(float(area[coincidentTri >= 3].sum()), 2),
    'coincidentNotBuriedTriangles': int(((coincidentTri >= 3) & (buriedTri < 3)).sum()),
    'coincidentNotBuriedSquareMeters': round(float(area[(coincidentTri >= 3) & (buriedTri < 3)].sum()), 2),
    'nearTriangles': int(((nearTri >= 3) & (buriedTri < 3)).sum()),
    'nearSquareMeters': round(float(area[(nearTri >= 3) & (buriedTri < 3)].sum()), 2),
    'nearSmallestGapMillimeters': round(float(gapTri[(nearTri >= 3) & (buriedTri < 3)].min()) * 1000, 1) if ((nearTri >= 3) & (buriedTri < 3)).any() else '',
  }
  faces = []
  pairs = defaultdict(float)
  for t in np.nonzero((coincidentTri >= 3) & (buriedTri < 3))[0]:
    other = int(withTri[t])
    key = (MATERIALS[mesh.TM[t]], MATERIALS[mesh.TM[other]] if other >= 0 else '?')
    pairs[key] += float(area[t])
    faces.append({'part': _name, 'kind': 'coincident', 'triangle': int(t), 'material': key[0], 'over': key[1], 'squareMeters': round(float(area[t]), 4),
                  'x': round(float(mesh.centroid[t][0]), 3), 'y': round(float(mesh.centroid[t][1]), 3), 'z': round(float(mesh.centroid[t][2]), 3),
                  'nx': round(float(FN[t][0]), 2), 'ny': round(float(FN[t][1]), 2), 'nz': round(float(FN[t][2]), 2), 'gapMillimeters': 0})
  for t in np.nonzero((nearTri >= 3) & (buriedTri < 3))[0]:
    faces.append({'part': _name, 'kind': 'near', 'triangle': int(t), 'material': MATERIALS[mesh.TM[t]], 'over': '', 'squareMeters': round(float(area[t]), 4),
                  'x': round(float(mesh.centroid[t][0]), 3), 'y': round(float(mesh.centroid[t][1]), 3), 'z': round(float(mesh.centroid[t][2]), 3),
                  'nx': round(float(FN[t][0]), 2), 'ny': round(float(FN[t][1]), 2), 'nz': round(float(FN[t][2]), 2),
                  'gapMillimeters': round(float(gapTri[t]) * 1000, 1)})
  row['coincidentPairs'] = '; '.join(f'{a} on {b} {value:.2f} m2' for (a, b), value in sorted(pairs.items(), key=lambda item: -item[1]))
  buriedByMaterial = defaultdict(int)
  for t in np.nonzero(buriedTri >= 3)[0]:
    buriedByMaterial[MATERIALS[mesh.TM[t]]] += 1
  row['buriedByMaterial'] = ' '.join(f'{name}:{value}' for name, value in sorted(buriedByMaterial.items()))
  return row, faces


def Main():
  names = sys.argv[1:] or PARTS
  rows, faces = [], []
  for name in names:
    row, found = Measure(name)
    rows.append(row)
    faces += found
    print(row, flush=True)
  if not sys.argv[1:]:
    for data, file in ((rows, 'Hidden.csv'), (faces, 'HiddenFaces.csv')):
      with open(HERE / file, 'w', newline='') as out:
        writer = csv.DictWriter(out, fieldnames=list(data[0].keys()))
        writer.writeheader()
        writer.writerows(data)


if __name__ == '__main__':
  Main()
