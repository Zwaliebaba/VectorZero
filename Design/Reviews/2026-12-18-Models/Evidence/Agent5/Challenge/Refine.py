"""Agent 5, challenge of A4-06: the triangles Visibility.py called hidden, asked again harder.

usage (from the repository's root):  python3 Refine.py SCRATCH [Part ...]
Needs SCRATCH/vis-<Part>.npz; writes SCRATCH/fine-<Part>.npz and Visibility-refined.csv beside itself.

Seven points are too few for a large face that small overlays cover in part (CommandCore has 200 m2 triangles of that
kind: every one of the seven points fell under a tile, yet the face shows in the gaps between tiles). So each triangle
the first pass called hidden is asked again:
  dense     from a lattice of points about 0.22 m apart over the whole triangle (one point each 0.05 m2, at least 7 and
            at most 400), by the same 282 directions;
  wide      from the first seven points, by 768 further directions (a second Fibonacci spiral, turned off the first).
A triangle is "hidden" in the final count only if no point of either set is seen from any direction.
"""
import csv
import math
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Visibility import Directions, FaceNormals, FACING, LIFT, Load, Seen, WEIGHTS  # noqa: E402


def More():
  count = 768
  golden = math.pi * (3.0 - math.sqrt(5.0))
  rows = []
  for at in range(count):
    z = 1.0 - 2.0 * (at + 0.25) / count
    r = math.sqrt(max(0.0, 1.0 - z * z))
    rows.append((r * math.cos(golden * at + 1.0), r * math.sin(golden * at + 1.0), z))
  return np.array(rows)


def Lattice(_area):
  wanted = min(400, max(7, int(math.ceil(_area / 0.05))))
  side = int(math.ceil(math.sqrt(wanted)))
  rows = []
  for i in range(side):
    for j in range(side - i):
      rows.append(((i + 1 / 3) / side, (j + 1 / 3) / side))
      if j < side - i - 1:
        rows.append(((i + 2 / 3) / side, (j + 2 / 3) / side))
  uv = np.array(rows)
  return np.column_stack([1.0 - uv[:, 0] - uv[:, 1], uv[:, 0], uv[:, 1]])


def AnySeen(_tree, _normalRows, _points, _front, _tuples):
  for origin in _points:
    origin = tuple(origin)
    for k in _front:
      if Seen(_tree, _normalRows, origin, _tuples[k]):
        return True
  return False


def Measure(_job):
  name, scratch = _job
  import bpy  # noqa: F401
  from mathutils.bvhtree import BVHTree
  part, positions, materials, triangles = Load(name)
  normals, areas = FaceNormals(positions, triangles)
  tree = BVHTree.FromPolygons(positions.tolist(), triangles.tolist(), all_triangles=True, epsilon=0.0)
  first = Directions()
  more = More()
  firstTuples = [tuple(row) for row in first.tolist()]
  moreTuples = [tuple(row) for row in more.tolist()]
  normalRows = normals.tolist()
  seen = np.load(Path(scratch, f'vis-{name}.npz'))['seen']
  hidden = seen == 0
  byDense = np.zeros(len(triangles), dtype=bool)
  byWide = np.zeros(len(triangles), dtype=bool)
  for at in np.nonzero(hidden)[0].tolist():
    if areas[at] <= 0.0:
      continue
    normal = normals[at]
    corners = positions[triangles[at]]
    facing = first @ normal
    front = [int(k) for k in np.argsort(-facing) if facing[k] > FACING]
    if AnySeen(tree, normalRows, (Lattice(areas[at]) @ corners + normal * LIFT).tolist(), front, firstTuples):
      byDense[at] = True
      continue
    facing = more @ normal
    front = [int(k) for k in np.argsort(-facing) if facing[k] > FACING]
    if AnySeen(tree, normalRows, (WEIGHTS @ corners + normal * LIFT).tolist(), front, moreTuples):
      byWide[at] = True
  final = hidden & ~byDense & ~byWide
  kept = np.unique(triangles[~final])
  freedVertices = len(positions) - len(kept)
  np.savez(Path(scratch, f'fine-{name}.npz'), hidden=final, byDense=byDense, byWide=byWide)
  return {'part': name, 'triangles': len(triangles), 'vertices': len(positions), 'hiddenBySevenPoints': int(hidden.sum()),
          'seenByDensePoints': int(byDense.sum()), 'seenByDensePointsSquareMeters': round(float(areas[byDense].sum()), 1),
          'seenByMoreDirections': int(byWide.sum()), 'hidden': int(final.sum()), 'hiddenShare': round(float(final.mean()), 4),
          'hiddenSquareMeters': round(float(areas[final].sum()), 1), 'hiddenAreaShare': round(float(areas[final].sum() / areas.sum()), 4),
          'partly': int(len(triangles) - final.sum() - (seen == len(WEIGHTS)).sum()),
          'freedVertices': int(freedVertices), 'freedBytes': int(52 * freedVertices + 12 * final.sum())}


def Main():
  scratch = sys.argv[1]
  names = sys.argv[2:] or sorted(path.stem for path in Path('GameData/Models').glob('*.glb'))
  with Pool(4) as pool:
    rows = pool.map(Measure, [(name, scratch) for name in names], chunksize=1)
  if len(sys.argv) <= 2:
    with open(HERE / 'Visibility-refined.csv', 'w', newline='') as out:
      writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()), lineterminator='\n')
      writer.writeheader()
      writer.writerows(rows)
  for row in rows:
    print(row)


if __name__ == '__main__':
  Main()
