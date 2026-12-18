"""Agent 4: edges, shading normals, bevels and curved forms of every model.

usage: python3 Shading.py            # writes Shading.csv, Bevels.csv, CurvedForms.csv here
Reads GameData/Models read-only through Glb.py. Definitions:
  edge            two triangles sharing two welded points (welded to 0.1 mm);
  dihedral        the angle between the two faces' own normals;
  hard / smooth   hard when either end of the edge is drawn with two different vertex normals (over 1 degree apart) by the
                  two triangles, smooth when both ends share theirs;
  planar face     triangles joined across edges under 1 degree;
  chamfer         a planar face at least 4 times longer than wide, narrower than 0.6 m, whose long sides both meet their
                  neighbours at 20 to 70 degrees: its width is the bevel's width;
  ring            the points of one shell at one coordinate along X, Y or Z that lie on one circle, evenly spaced;
  sagitta         r (1 - cos(pi / n)): how far the polygon's flat stands inside the true circle, in metres.
"""
import csv
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, PARTS, Load  # noqa: E402
from Shells import Mesh, Rings  # noqa: E402


def Edges(_mesh):
  """Per manifold edge: (triA, triB, dihedral degrees, hard, length, u, v)."""
  byEdge = defaultdict(list)
  for t, tri in enumerate(_mesh.CT):
    for i in range(3):
      u, v = tri[i], tri[(i + 1) % 3]
      byEdge[(min(u, v), max(u, v))].append((t, i))
  out = []
  counts = {'open': 0, 'many': 0}
  for (u, v), uses in byEdge.items():
    if len(uses) == 1:
      counts['open'] += 1
      continue
    if len(uses) > 2:
      counts['many'] += 1
      continue
    (ta, ia), (tb, ib) = uses
    dot = float(np.clip(np.dot(_mesh.FN[ta], _mesh.FN[tb]), -1, 1))
    angle = float(np.degrees(np.arccos(dot)))
    # the vertex normals each triangle uses at the two ends
    hard = False
    for point in (u, v):
      na = nb = None
      for corner in range(3):
        if _mesh.CT[ta][corner] == point:
          na = _mesh.N[_mesh.T[ta][corner]]
        if _mesh.CT[tb][corner] == point:
          nb = _mesh.N[_mesh.T[tb][corner]]
      if float(np.dot(na, nb)) < 0.99985:  # 1 degree
        hard = True
    length = float(np.linalg.norm(_mesh.WP[u] - _mesh.WP[v]))
    out.append((ta, tb, angle, hard, length, u, v))
  return out, counts


def PlanarFaces(_mesh, _edges):
  parent = np.arange(len(_mesh.T))

  def Find(_x):
    while parent[_x] != _x:
      parent[_x] = parent[parent[_x]]
      _x = parent[_x]
    return _x
  for ta, tb, angle, hard, length, u, v in _edges:
    if angle < 1.0:
      parent[Find(tb)] = Find(ta)
  roots = np.array([Find(t) for t in range(len(_mesh.T))])
  _, faceOf = np.unique(roots, return_inverse=True)
  return faceOf


def Chamfers(_mesh, _edges, _faceOf):
  """Bevel widths: [(width, length, shell, material, angleA, angleB)]."""
  count = int(_faceOf.max()) + 1
  trisOf = defaultdict(list)
  for t, f in enumerate(_faceOf):
    trisOf[f].append(t)
  boundary = defaultdict(list)  # face: [(angle, length, u, v)]
  for ta, tb, angle, hard, length, u, v in _edges:
    fa, fb = _faceOf[ta], _faceOf[tb]
    if fa != fb:
      boundary[fa].append((angle, length, u, v))
      boundary[fb].append((angle, length, u, v))
  out = []
  for face in range(count):
    tris = trisOf[face]
    points = np.unique(_mesh.CT[tris])
    if len(points) < 3 or len(points) > 64:
      continue
    P = _mesh.WP[points]
    normal = _mesh.FN[tris[0]]
    centred = P - P.mean(axis=0)
    # in-plane principal axes
    _, _, vt = np.linalg.svd(centred - np.outer(centred @ normal, normal), full_matrices=False)
    longAxis, shortAxis = vt[0], np.cross(normal, vt[0])
    length = float(np.ptp(centred @ longAxis))
    width = float(np.ptp(centred @ shortAxis))
    if width <= 1e-6 or width > 0.6 or length < 4 * width:
      continue
    # the long sides: boundary edges lying along the long axis
    sides = [(angle, edgeLength) for angle, edgeLength, u, v in boundary[face]
             if abs(float(np.dot((_mesh.WP[u] - _mesh.WP[v]) / max(edgeLength, 1e-12), longAxis))) > 0.9]
    if len(sides) < 2:
      continue
    angles = sorted(angle for angle, _ in sides)
    if angles[0] < 20 or angles[-1] > 70:
      continue
    out.append((width, length, int(_mesh.shellOf[tris[0]]), MATERIALS[_mesh.TM[tris[0]]], angles[0], angles[-1]))
  return out


def Curved(_mesh, _edges):
  """Round forms by shell: [(shell, materials, axis, segments, largestRadius, sagitta, smoothShare, triangles)]."""
  edgesByShell = defaultdict(list)
  for ta, tb, angle, hard, length, u, v in _edges:
    edgesByShell[int(_mesh.shellOf[ta])].append((angle, hard, u, v))
  out = []
  for shell in range(_mesh.shellCount):
    tris = _mesh.ShellTriangles(shell)
    points = np.unique(_mesh.CT[tris])
    P = _mesh.WP[points]
    best = None
    for axis in range(3):
      rings = [ring for ring in Rings(P, axis, _least=8) if ring[4] < 1.6]
      if not rings:
        continue
      covered = sum(ring[3] for ring in rings)
      if best is None or covered > best[0]:
        best = (covered, axis, rings)
    if best is None or best[0] < 0.5 * len(points):
      continue
    _, axis, rings = best
    counts = defaultdict(int)
    for ring in rings:
      counts[ring[3]] += 1
    segments = max(counts, key=counts.get)
    radius = max(ring[2] for ring in rings if ring[3] == segments)
    # the edges that run along the axis between rings are the ones whose shading makes the form read round or faceted
    along = [(angle, hard) for angle, hard, u, v in edgesByShell[shell]
             if 3.0 < angle < 75.0 and abs((_mesh.WP[u] - _mesh.WP[v])[axis]) > 0.5 * np.linalg.norm(_mesh.WP[u] - _mesh.WP[v])
             or (3.0 < angle < 75.0 and np.linalg.norm(np.delete(_mesh.WP[u] - _mesh.WP[v], axis)) > 0
                 and abs(np.linalg.norm(np.delete(_mesh.WP[u], axis) - np.delete((_mesh.WP[u] + _mesh.WP[v]) / 2, axis)) ) > 0
                 and False)]
    radial = []
    for angle, hard, u, v in edgesByShell[shell]:
      d = _mesh.WP[u] - _mesh.WP[v]
      # an edge joining two rings at the same angle about the axis (a meridian) separates two facets of the round
      flat = np.delete(d, axis)
      pu, pv = np.delete(_mesh.WP[u], axis), np.delete(_mesh.WP[v], axis)
      if np.linalg.norm(pu) > 1e-6 and np.linalg.norm(pv) > 1e-6:
        cosine = float(np.dot(pu, pv) / (np.linalg.norm(pu) * np.linalg.norm(pv)))
        if cosine > 0.9995 and 2.0 < angle < 80.0:
          radial.append(hard)
    smoothShare = 1.0 - (sum(radial) / len(radial)) if radial else float('nan')
    out.append((shell, ' '.join(_mesh.ShellMaterials(shell)), 'XYZ'[axis], segments, radius, radius * (1 - np.cos(np.pi / segments)),
                smoothShare, len(tris)))
  return out


def Main():
  shadingRows, bevelRows, curvedRows = [], [], []
  for name in PARTS:
    mesh = Mesh(Load(name))
    edges, counts = Edges(mesh)
    angles = np.array([edge[2] for edge in edges]) if edges else np.zeros(0)
    hard = np.array([edge[3] for edge in edges], dtype=bool) if edges else np.zeros(0, dtype=bool)

    def Count(_low, _high, _hard):
      return int(np.sum((angles > _low) & (angles <= _high) & (hard == _hard)))
    faceOf = PlanarFaces(mesh, edges)
    chamfers = Chamfers(mesh, edges, faceOf)
    widths = np.array([chamfer[0] for chamfer in chamfers]) if chamfers else np.zeros(0)
    lengths = np.array([chamfer[1] for chamfer in chamfers]) if chamfers else np.zeros(0)
    # length of bare right-angle edges and of bevelled edges, in metres
    edgeLengths = np.array([edge[4] for edge in edges]) if edges else np.zeros(0)
    bare90 = float(edgeLengths[(angles > 80) & (angles < 100) & hard].sum()) if edges else 0.0
    shadingRows.append({
      'part': name, 'edges': len(edges), 'openEdges': counts['open'], 'nonManifoldEdges': counts['many'],
      'hard_1to20': Count(1, 20, True), 'hard_20to45': Count(20, 45, True), 'hard_45to70': Count(45, 70, True), 'hard_70to100': Count(70, 100, True),
      'hard_over100': Count(100, 180, True),
      'smooth_1to20': Count(1, 20, False), 'smooth_20to45': Count(20, 45, False), 'smooth_45to70': Count(45, 70, False),
      'smooth_70to100': Count(70, 100, False), 'smooth_over100': Count(100, 180, False),
      'planarFaces': int(faceOf.max()) + 1, 'chamferFaces': len(chamfers),
      'bevelWidth_min': round(float(widths.min()), 4) if len(widths) else '', 'bevelWidth_p50': round(float(np.median(widths)), 4) if len(widths) else '',
      'bevelWidth_max': round(float(widths.max()), 4) if len(widths) else '',
      'bevelledEdgeMeters': round(float(lengths.sum()), 1), 'bare90EdgeMeters': round(bare90, 1),
      'distinctBevelWidths': ' '.join(f'{value:.3f}x{count}' for value, count in sorted(
        {round(float(w), 3): int(np.sum(np.round(widths, 3) == round(float(w), 3))) for w in widths}.items())[:12]),
    })
    for width, length, shell, material, low, high in chamfers:
      bevelRows.append({'part': name, 'shell': shell, 'material': material, 'widthMeters': round(width, 4), 'lengthMeters': round(length, 3),
                        'angleLow': round(low, 1), 'angleHigh': round(high, 1)})
    for shell, materials, axis, segments, radius, sagitta, smoothShare, triangles in Curved(mesh, edges):
      curvedRows.append({'part': name, 'shell': shell, 'materials': materials, 'axis': axis, 'segments': segments,
                         'largestRadiusMeters': round(radius, 4), 'sagittaMeters': round(sagitta, 5),
                         'cornerDegrees': round(360.0 / segments, 2),
                         'smoothMeridianShare': '' if np.isnan(smoothShare) else round(smoothShare, 2), 'triangles': triangles})
    print(name, 'edges', len(edges), 'chamfers', len(chamfers), 'round shells', sum(1 for row in curvedRows if row['part'] == name))
  for rows, file in ((shadingRows, 'Shading.csv'), (bevelRows, 'Bevels.csv'), (curvedRows, 'CurvedForms.csv')):
    with open(HERE / file, 'w', newline='') as out:
      writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()))
      writer.writeheader()
      writer.writerows(rows)


if __name__ == '__main__':
  Main()
