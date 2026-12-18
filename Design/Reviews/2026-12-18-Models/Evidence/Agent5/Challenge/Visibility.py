"""Agent 5, challenge of A4-06: which triangles of a part can a camera outside it ever see?

usage (from the repository's root):  python3 Visibility.py SCRATCH [Part ...]
Reads GameData/Models read-only; writes Visibility.csv beside itself and SCRATCH/vis-<Part>.npz (per-triangle counts).

The method shares nothing with Evidence/Agent4/Hidden.py (signed crossings of one fixed ray, "inside a closed shell").
Here a triangle is asked what the lit pass asks (MeshPipeline.cpp: back faces culled, depth LESS): from 282 directions
over the sphere (256 on a Fibonacci spiral and the 26 axes and diagonals, since the hulls are boxes with wells), and
from 7 points on the triangle (the centre, three points 80% of the way to a corner, three 5% in from an edge's middle),
is the point the nearest FRONT-facing surface to an eye far away in that direction? Rays are cast with Blender's BVH
(mathutils.bvhtree, exact triangle tests), from the point lifted 0.2 mm off its face; a face the ray meets from behind
is culled in the game and lets the ray through.
  seen      at least one of the 7 points is seen from at least one direction
  hidden    none is (the candidate for removal)
  partly    1 to 6 points are seen: a triangle that needs a cut, not a delete
The shadow passes draw both sides (shadowRaster.CullMode NONE), so a hidden triangle can still be the first thing the
star meets, from its back. "backOnly" counts the hidden triangles for which some ray from outside meets them first on
either side: those shape the star's shadow map and are not safe to remove without a second look.
"""
import csv
import math
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
LIFT = 2.0e-4
STEP = 1.0e-4
FACING = 0.035  # a face turned less than 2 degrees to the eye is not counted as seen from there

WEIGHTS = np.array([[1 / 3, 1 / 3, 1 / 3], [0.8, 0.1, 0.1], [0.1, 0.8, 0.1], [0.1, 0.1, 0.8],
                    [0.475, 0.475, 0.05], [0.05, 0.475, 0.475], [0.475, 0.05, 0.475]])


def Directions():
  count = 256
  golden = math.pi * (3.0 - math.sqrt(5.0))
  rows = []
  for at in range(count):
    z = 1.0 - 2.0 * (at + 0.5) / count
    r = math.sqrt(max(0.0, 1.0 - z * z))
    rows.append((r * math.cos(golden * at), r * math.sin(golden * at), z))
  for x in (-1, 0, 1):
    for y in (-1, 0, 1):
      for z in (-1, 0, 1):
        if x or y or z:
          n = math.sqrt(x * x + y * y + z * z)
          rows.append((x / n, y / n, z / n))
  return np.array(rows)


def Load(_name):
  sys.path.insert(0, 'Tools/StationModels')
  from GltfModel import ReadGltf
  part = ReadGltf(Path('GameData/Models', _name + '.glb').read_bytes())
  positions = np.array([v[0] for v in part.vertices], dtype=float)
  materials = np.array([v[2] for v in part.vertices])
  triangles = np.array(part.indices, dtype=np.int64).reshape(-1, 3)
  return part, positions, materials, triangles


def FaceNormals(_positions, _triangles):
  a, b, c = (_positions[_triangles[:, k]] for k in range(3))
  cross = np.cross(b - a, c - a)
  length = np.linalg.norm(cross, axis=1)
  return cross / np.maximum(length, 1e-30)[:, None], 0.5 * length


def Seen(_tree, _normals, _origin, _direction):
  """Is the point seen by an eye far away along _direction, with back faces culled?"""
  origin = _origin
  for _ in range(256):
    location, _, index, _ = _tree.ray_cast(origin, _direction)
    if location is None:
      return True
    normal = _normals[index]
    if normal[0] * _direction[0] + normal[1] * _direction[1] + normal[2] * _direction[2] > 0.0:
      return False
    origin = (location[0] + _direction[0] * STEP, location[1] + _direction[1] * STEP, location[2] + _direction[2] * STEP)
  return False


def Measure(_job):
  name, scratch = _job
  import bpy  # noqa: F401  (makes mathutils importable)
  from mathutils.bvhtree import BVHTree
  part, positions, materials, triangles = Load(name)
  normals, areas = FaceNormals(positions, triangles)
  tree = BVHTree.FromPolygons(positions.tolist(), triangles.tolist(), all_triangles=True, epsilon=0.0)
  directions = Directions()
  tuples = [tuple(row) for row in directions.tolist()]
  normalRows = normals.tolist()
  count = len(triangles)
  seen = np.zeros(count, dtype=np.int8)
  firstMet = np.zeros(count, dtype=bool)
  a, b, c = (positions[triangles[:, k]] for k in range(3))
  for at in range(count):
    if areas[at] <= 0.0:
      continue
    normal = normals[at]
    facing = directions @ normal
    order = np.argsort(-facing)
    front = [int(k) for k in order if facing[k] > FACING]
    points = WEIGHTS[:, 0, None] * a[at] + WEIGHTS[:, 1, None] * b[at] + WEIGHTS[:, 2, None] * c[at]
    lifted = (points + normal * LIFT).tolist()
    total = 0
    for origin in lifted:
      origin = tuple(origin)
      for k in front:
        if Seen(tree, normalRows, origin, tuples[k]):
          total += 1
          break
    seen[at] = total
    if total == 0:
      # Hidden in the lit pass. Is it still the first surface some ray from outside meets, on either side?
      sunk = (points - normal * LIFT).tolist()
      met = False
      for origin, under in zip(lifted, sunk):
        for k in range(len(tuples)):
          if abs(facing[k]) <= FACING:
            continue
          start = tuple(origin) if facing[k] > 0.0 else tuple(under)
          if tree.ray_cast(start, tuples[k])[0] is None:
            met = True
            break
        if met:
          break
      firstMet[at] = met
  hidden = seen == 0
  partly = (seen > 0) & (seen < len(WEIGHTS))
  kept = np.unique(triangles[~hidden])
  freedVertices = len(positions) - len(kept)
  np.savez(Path(scratch, f'vis-{name}.npz'), seen=seen, firstMet=firstMet)
  material = materials[triangles[:, 0]]
  names = ['hull', 'panel', 'truss', 'accent', 'lamp', 'glass']
  byMaterial = ' '.join(f'{names[k] if k < 6 else k}:{int((hidden & (material == k)).sum())}' for k in sorted(set(material.tolist())) if (hidden & (material == k)).any())
  return {'part': name, 'triangles': count, 'vertices': len(positions), 'hidden': int(hidden.sum()), 'hiddenShare': round(float(hidden.mean()), 4),
          'hiddenAreaShare': round(float(areas[hidden].sum() / areas.sum()), 4), 'partly': int(partly.sum()),
          'backOnly': int((hidden & firstMet).sum()), 'safe': int((hidden & ~firstMet).sum()),
          'freedVertices': int(freedVertices), 'freedBytes': int(52 * freedVertices + 12 * hidden.sum()), 'hiddenByMaterial': byMaterial}


def Main():
  scratch = sys.argv[1]
  names = sys.argv[2:] or sorted(path.stem for path in Path('GameData/Models').glob('*.glb'))
  with Pool(4) as pool:
    rows = pool.map(Measure, [(name, scratch) for name in names], chunksize=1)
  target = HERE / ('Visibility.csv' if len(sys.argv) <= 2 else 'Visibility-some.csv')
  with open(target, 'w', newline='') as out:
    writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()), lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
  for row in rows:
    print(row)


if __name__ == '__main__':
  Main()
