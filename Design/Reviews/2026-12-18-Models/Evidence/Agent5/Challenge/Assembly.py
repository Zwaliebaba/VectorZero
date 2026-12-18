"""Agent 5, challenge of A4-06, second half: what mating hides, and whether removal is safe for the lamps.

usage (from the repository's root):  python3 Assembly.py SCRATCH lamps
                                     python3 Assembly.py SCRATCH mated <draw list .json> [...]
Needs SCRATCH/fine-<Part>.npz from Refine.py (the final hidden set). Reads GameData/Models and the review's draw lists read-only.

lamps   for each part alone and each of its lights: every point of a kept triangle (7 a triangle, as Visibility.py)
        that faces the light within 60 m (further than any lamp's reach) is asked twice whether the light reaches it:
        against the whole part, and against the part without its hidden triangles. A point dark before and lit after is
        a leak. The cube maps draw both sides and start 0.25 m from the lamp (MESH_SHADOW_NEAR_METERS), so do the rays.
mated   the draw list's solid parts placed by their own matrices (the glow parts, ShieldField and Exhaust, left out):
        each triangle seen on its part alone is asked again, by the same 282 directions and 7 points, against the whole
        assembly. Then the lamp question again in the assembly, each light against every part within 60 m of it.
"""
import json
import struct
import sys
from multiprocessing import Pool
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Visibility import Directions, FaceNormals, FACING, LIFT, Load, Seen, WEIGHTS  # noqa: E402

NAMES = ['Keel', 'DepotTier', 'DepotTank', 'ShipyardEnd', 'ShipyardBay', 'HabitatRing', 'DockHub', 'DockArm', 'CommandCore', 'CommandDeck',
         'CommandCap', 'LabCore', 'LabBoom', 'ArrayMast', 'ArrayTip', 'Collar', 'BuildFrame', 'ShieldField', 'ShieldCoil', 'SeatShip',
         'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider', 'Exhaust']
GLOW = {'ShieldField', 'Exhaust'}
REACH = 60.0
NEAR = 0.25


def Tree(_positions, _triangles):
  import bpy  # noqa: F401
  from mathutils.bvhtree import BVHTree
  return BVHTree.FromPolygons(_positions.tolist(), _triangles.tolist(), all_triangles=True, epsilon=0.0)


def Reached(_tree, _light, _point):
  """Does the light reach the point, with nothing between 0.25 m from the light and 0.5 mm short of the point?"""
  toward = _point - _light
  meters = float(np.linalg.norm(toward))
  if meters <= NEAR + 1.0e-3:
    return True
  unit = toward / meters
  start = _light + unit * NEAR
  return _tree.ray_cast(tuple(start), tuple(unit), meters - NEAR - 5.0e-4)[0] is None


def Between(_tree, _light, _point):
  """Every triangle the line from the light to the point crosses, from 0.25 m off the light."""
  toward = _point - _light
  meters = float(np.linalg.norm(toward))
  unit = toward / meters
  start = _light + unit * NEAR
  left = meters - NEAR - 5.0e-4
  met = []
  while left > 0.0 and len(met) < 64:
    location, _, index, distance = _tree.ray_cast(tuple(start), tuple(unit), left)
    if location is None:
      break
    met.append(index)
    start = np.array(location) + unit * 1.0e-4
    left -= distance + 1.0e-4
  return met


def Leaks(_full, _kept, _lights, _positions, _triangles, _normals, _keep, _blockers=None):
  points = (WEIGHTS[None, :, 0, None] * _positions[_triangles[:, 0]][:, None] + WEIGHTS[None, :, 1, None] * _positions[_triangles[:, 1]][:, None]
            + WEIGHTS[None, :, 2, None] * _positions[_triangles[:, 2]][:, None])
  asked = dark = leak = 0
  for light in _lights:
    toward = light[None, None, :] - points
    meters = np.linalg.norm(toward, axis=2)
    facing = (toward * _normals[:, None, :]).sum(2) > 1.0e-3 * meters
    rows, columns = np.nonzero(facing & (meters < REACH) & _keep[:, None])
    for row, column in zip(rows.tolist(), columns.tolist()):
      point = points[row, column] + _normals[row] * LIFT
      before = Reached(_full, light, point)
      asked += 1
      if not before:
        dark += 1
        if Reached(_kept, light, point):
          leak += 1
          if _blockers is not None:
            _blockers.update(Between(_full, light, point))
  return asked, dark, leak


def Lamps(_scratch):
  total = [0, 0, 0, 0, 0]
  print('part lights hiddenTriangles pointsAsked darkBefore leaksAfter hiddenTrianglesThatBlocked')
  for name in NAMES:
    part, positions, _, triangles = Load(name)
    if not part.lights or name in GLOW:
      continue
    normals, _ = FaceNormals(positions, triangles)
    keep = ~np.load(Path(_scratch, f'fine-{name}.npz'))['hidden']
    lights = [np.array(light.position, dtype=float) for light in part.lights]
    blockers = set()
    asked, dark, leak = Leaks(Tree(positions, triangles), Tree(positions, triangles[keep]), lights, positions, triangles, normals, keep, blockers)
    print(name, len(lights), int((~keep).sum()), asked, dark, leak, len(blockers))
    for at, value in enumerate((len(lights), asked, dark, leak, len(blockers))):
      total[at] += value
  print('ALL', *total)


WORLD = {}


def MatedInstance(_at):
  tree, normals, directions, tuples = WORLD['tree'], WORLD['normalRows'], WORLD['directions'], WORLD['tuples']
  name, first, count, alone = WORLD['instances'][_at]
  positions, triangles = WORLD['positions'], WORLD['triangles']
  faces = WORLD['normals']
  seen = np.zeros(count, dtype=np.int8)
  for local in range(count):
    if alone[local] == 0:
      continue
    at = first + local
    normal = faces[at]
    facing = directions @ normal
    order = np.argsort(-facing)
    front = [int(k) for k in order if facing[k] > FACING]
    corners = positions[triangles[at]]
    points = (WEIGHTS @ corners + normal * LIFT).tolist()
    total = 0
    for origin in points:
      origin = tuple(origin)
      for k in front:
        if Seen(tree, normals, origin, tuples[k]):
          total += 1
          break
    seen[local] = total
  return _at, seen


def Mated(_scratch, _list):
  document = json.loads(Path(_list).read_text())
  mesh = [item['m'] for item in document['items'] if isinstance(item.get('m'), dict) and 'parts' in item['m']][0]
  cache = {}
  positions, triangles, instances, lights = [], [], [], []
  base = first = 0
  for drawn in mesh['parts']:
    name = NAMES[drawn['p']]
    if name in GLOW:
      continue
    if name not in cache:
      part, local, _, faces = Load(name)
      cache[name] = (part, local, faces, (~np.load(Path(_scratch, f'fine-{name}.npz'))['hidden']).astype(np.int8))
    part, local, faces, alone = cache[name]
    rows = np.array(drawn['w'], dtype=float).reshape(3, 4)
    assert np.linalg.det(rows[:, :3]) > 0.0, name
    positions.append(local @ rows[:, :3].T + rows[:, 3])
    triangles.append(faces + base)
    instances.append((name, first, len(faces), alone))
    lights.extend(np.array(light.position, dtype=float) @ rows[:, :3].T + rows[:, 3] for light in part.lights)
    base += len(local)
    first += len(faces)
  positions = np.concatenate(positions)
  triangles = np.concatenate(triangles)
  normals, _ = FaceNormals(positions, triangles)
  directions = Directions()
  WORLD.update(tree=Tree(positions, triangles), normalRows=normals.tolist(), normals=normals, directions=directions,
               tuples=[tuple(row) for row in directions.tolist()], instances=instances, positions=positions, triangles=triangles)
  with Pool(4) as pool:
    results = dict(pool.map(MatedInstance, range(len(instances)), chunksize=1))
  byPart = {}
  keep = np.zeros(len(triangles), dtype=bool)
  keepAlone = np.zeros(len(triangles), dtype=bool)
  for at, (name, start, count, alone) in enumerate(instances):
    mated = results[at]
    row = byPart.setdefault(name, [0, 0, 0, 0])
    row[0] += 1
    row[1] += count
    row[2] += int((alone == 0).sum())
    row[3] += int(((alone > 0) & (mated == 0)).sum())
    keepAlone[start:start + count] = alone > 0
    keep[start:start + count] = mated > 0
  print(Path(_list).name)
  print('  part instances drawnTriangles hiddenAlone moreHiddenWhenMated')
  total = [0, 0, 0, 0]
  for name, row in byPart.items():
    print('  ', name, *row)
    total = [a + b for a, b in zip(total, row)]
  print('  ALL', *total, f'hidden alone {100 * total[2] / total[1]:.1f}% of the solid triangles drawn, more when mated {100 * total[3] / total[1]:.1f}%')
  blockers = set()
  asked, dark, leak = Leaks(WORLD['tree'], Tree(positions, triangles[keepAlone]), lights, positions, triangles, normals, keep, blockers)
  distinct = {}
  for index in blockers:
    if keepAlone[index]:
      continue
    for name, start, count, _ in instances:
      if start <= index < start + count:
        distinct.setdefault(name, set()).add(index - start)
  print('  alone-hidden triangles that were the blockers, distinct by part:', {name: len(rows) for name, rows in distinct.items()},
        'in all', sum(len(rows) for rows in distinct.values()))
  print(f'  lamps in the assembly: {len(lights)} lights, {asked} points asked, {dark} dark before, {leak} lit after the alone-hidden triangles go (points seen in the assembly only)')


if __name__ == '__main__':
  if sys.argv[2] == 'lamps':
    Lamps(sys.argv[1])
  else:
    for path in sys.argv[3:]:
      Mated(sys.argv[1], path)
