#!/usr/bin/env python3
"""The faces no eye and no light can reach taken out of every part, of the models review of 18 December 2026 (its
backlog's H11).

usage: python3 Tools/StationModels/Edits/Enclosed.py [--write] [--models FOLDER] [Part ...]

A record of one edit and not a generator. Without --write it counts and changes nothing. The parts were built by
standing solids in one another: a box on a hull, a mast through a deck. What of each lies inside another is drawn and
lit and never seen, and the table pays for its vertices. This takes those triangles out of every part that has no glow
material, and the vertices only they named. Every other number of a file is written back as it was read.

The rule. A triangle is taken out when all of this holds, and kept otherwise:

  1. At seven points a tenth of a millimetre in front of it (LIFT), the winding number of the part's closed shells is 1
     or more: the points are inside a solid. A closed shell is a set of triangles joined by their edges in which every
     edge has two triangles, running opposite ways; corners within a tenth of a millimetre are one corner. Open shells
     and plates of one side count for nothing here, so a face behind them is kept.
  2. No triangle of a closed shell that shares no corner with it comes into the slab in front of it, from a hundredth
     of a millimetre (FLOOR) to the tenth. Faces nearer than the hundredth count as touching.
  3. No triangle of a closed shell that shares a corner with it rises over it from that corner: a neighbour folded
     over it, or a face that cuts across it from a shared corner.
  4. Unless it is of the lamp material itself, 1 holds again counting only the closed shells that have no lamp face in
     them. In a lamp's light's shadow pass a lamp's face casts nothing (MeshShadowVS.hlsl), so a solid with a lamp face
     in it, a lamp's own box above all, is no cover from a lamp's light.

Why that is enough. By 2 and 3 the slab in front of the triangle holds nothing a winding number changes across, so by 1
the whole of its front is inside a solid. A ray from an eye or a light outside every solid starts at winding 0, and to
reach that front it must cross a face of a closed shell from the face's front, where the winding is still 0. That
face is not one this takes out, because its front is not inside a solid, and it faces the ray, so the ray stops at it:
it is drawn in the pass that culls back faces and it casts in the star's shadow pass, which culls none. So what is
taken out was never the first face a ray met, and the frame and the star's shadow map are the same without it. For a
lamp's light the same argument runs on the shells of 4, whose every face casts. The proof needs every eye and every
light to stand outside the solids; the parts' own lights do, which this checks before it writes.

What it does not hold. A lamp's light's shadow views begin 0.25 m from the light, so where a light stands nearer than
that to a solid, its ray enters the solid unseen by the map, and the first caster it meets inside can be a face this
takes out. What lies beyond is still shadowed, by the solid's far wall, which casts; only the map's bias at that wall
is left to differ.

It opens the shells it takes faces from, so a second run finds little: it is run on the files as they were. It needs
numpy and no Blender. TestEnclosed.py holds the rule to cases whose answer is known.
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
MODELS = ROOT / 'GameData' / 'Models'

LIFT = 1.0e-4
FLOOR = 1.0e-5
TOUCH = 1.0e-9
# Corners nearer than this are one corner, and a face rising from a shared corner by less than SLOPE lies in the plane.
WELD_DECIMALS = 4
SAME = 1.0e-6
SLOPE = 1.0e-6
# Where the seven points stand on a triangle: its middle, then three toward its corners and three toward its edges.
WEIGHTS = np.array([[1 / 3, 1 / 3, 1 / 3], [0.8, 0.1, 0.1], [0.1, 0.8, 0.1], [0.1, 0.1, 0.8], [0.475, 0.475, 0.05], [0.05, 0.475, 0.475],
                    [0.475, 0.05, 0.475]])


def Winding(_points, _corners, _chunk=400):
  """The winding number of the triangles _corners (n, 3, 3) at each of _points (m, 3), by the solid angle each subtends:
  1 inside a closed shell whose faces wind counter-clockwise seen from outside."""
  out = np.zeros(len(_points))
  for start in range(0, len(_points), _chunk):
    p = _points[start:start + _chunk, None, :]
    a, b, c = _corners[None, :, 0] - p, _corners[None, :, 1] - p, _corners[None, :, 2] - p
    la, lb, lc = np.linalg.norm(a, axis=2), np.linalg.norm(b, axis=2), np.linalg.norm(c, axis=2)
    triple = np.einsum('ijk,ijk->ij', a, np.cross(b, c))
    below = la * lb * lc + np.einsum('ijk,ijk->ij', a, b) * lc + np.einsum('ijk,ijk->ij', b, c) * la + np.einsum('ijk,ijk->ij', c, a) * lb
    out[start:start + _chunk] = (2.0 * np.arctan2(triple, below)).sum(axis=1) / (4.0 * np.pi)
  return out


def NotZero(_values):
  return np.where(np.abs(_values) < 1e-30, 1e-30, _values)


def PointTriangle(_p, _t):
  """The distance from each point (k, 3) to its triangle (k, 3, 3), by the regions Ericson gives."""
  a, b, c = _t[:, 0], _t[:, 1], _t[:, 2]
  ab, ac, ap = b - a, c - a, _p - a
  d1, d2 = np.einsum('ij,ij->i', ab, ap), np.einsum('ij,ij->i', ac, ap)
  bp = _p - b
  d3, d4 = np.einsum('ij,ij->i', ab, bp), np.einsum('ij,ij->i', ac, bp)
  cp = _p - c
  d5, d6 = np.einsum('ij,ij->i', ab, cp), np.einsum('ij,ij->i', ac, cp)
  va, vb, vc = d3 * d6 - d5 * d4, d5 * d2 - d1 * d6, d1 * d4 - d3 * d2
  whole = NotZero(va + vb + vc)
  closest = a + ab * (vb / whole)[:, None] + ac * (vc / whole)[:, None]
  edgeAB = (vc <= 0) & (d1 >= 0) & (d3 <= 0)
  closest[edgeAB] = (a + ab * (d1 / NotZero(d1 - d3))[:, None])[edgeAB]
  edgeAC = (vb <= 0) & (d2 >= 0) & (d6 <= 0)
  closest[edgeAC] = (a + ac * (d2 / NotZero(d2 - d6))[:, None])[edgeAC]
  edgeBC = (va <= 0) & (d4 - d3 >= 0) & (d5 - d6 >= 0)
  closest[edgeBC] = (b + (c - b) * ((d4 - d3) / NotZero((d4 - d3) + (d5 - d6)))[:, None])[edgeBC]
  atA = (d1 <= 0) & (d2 <= 0)
  closest[atA] = a[atA]
  atB = (d3 >= 0) & (d4 <= d3)
  closest[atB] = b[atB]
  atC = (d6 >= 0) & (d5 <= d6)
  closest[atC] = c[atC]
  return np.linalg.norm(_p - closest, axis=1)


def SegmentSegment(_p1, _q1, _p2, _q2):
  """The distance between segments, row by row."""
  d1, d2, r = _q1 - _p1, _q2 - _p2, _p1 - _p2
  a, e, f = np.einsum('ij,ij->i', d1, d1), np.einsum('ij,ij->i', d2, d2), np.einsum('ij,ij->i', d2, r)
  c, b = np.einsum('ij,ij->i', d1, r), np.einsum('ij,ij->i', d1, d2)
  a, e = np.maximum(a, 1e-30), np.maximum(e, 1e-30)
  denominator = a * e - b * b
  s = np.where(denominator > 1e-20, np.clip((b * f - c * e) / np.maximum(denominator, 1e-30), 0.0, 1.0), 0.0)
  t = (b * s + f) / e
  s = np.where(t < 0.0, np.clip(-c / a, 0.0, 1.0), np.where(t > 1.0, np.clip((b - c) / a, 0.0, 1.0), s))
  t = np.clip(t, 0.0, 1.0)
  return np.linalg.norm((_p1 + d1 * s[:, None]) - (_p2 + d2 * t[:, None]), axis=1)


def SegmentCrosses(_p, _q, _t):
  """Whether each segment passes through its triangle."""
  a, b, c = _t[:, 0], _t[:, 1], _t[:, 2]
  normal = np.cross(b - a, c - a)
  dp, dq = np.einsum('ij,ij->i', normal, _p - a), np.einsum('ij,ij->i', normal, _q - a)
  at = _p + (_q - _p) * (dp / NotZero(dp - dq))[:, None]
  inside = np.ones(len(at), dtype=bool)
  for u, v in ((a, b), (b, c), (c, a)):
    inside &= np.einsum('ij,ij->i', np.cross(v - u, at - u), normal) >= 0.0
  return (dp * dq < 0.0) & inside


def Apart(_first, _second):
  """The distance between triangles (k, 3, 3), row by row: nothing where one passes through the other."""
  distance = np.full(len(_first), np.inf)
  for one, other in ((_first, _second), (_second, _first)):
    for corner in range(3):
      distance = np.minimum(distance, PointTriangle(one[:, corner], other))
      distance[SegmentCrosses(one[:, corner], one[:, (corner + 1) % 3], other)] = 0.0
  for i in range(3):
    for j in range(3):
      distance = np.minimum(distance, SegmentSegment(_first[:, i], _first[:, (i + 1) % 3], _second[:, j], _second[:, (j + 1) % 3]))
  return distance


def Weld(_corners):
  """Each corner's number, corners at one place sharing one."""
  keys = {}
  return np.array([[keys.setdefault(tuple(np.round(corner, WELD_DECIMALS)), len(keys)) for corner in triangle] for triangle in _corners])


def Closed(_weld):
  """Which triangles belong to a closed shell, one whose every edge is shared by two of its triangles, running opposite
  ways; and each triangle's shell, by a number. Triangles are of one shell when they share an edge."""
  count = len(_weld)
  fine = (_weld[:, 0] != _weld[:, 1]) & (_weld[:, 1] != _weld[:, 2]) & (_weld[:, 2] != _weld[:, 0])
  users = {}
  for triangle in np.nonzero(fine)[0]:
    for side in range(3):
      a, b = int(_weld[triangle, side]), int(_weld[triangle, (side + 1) % 3])
      users.setdefault((min(a, b), max(a, b)), []).append((triangle, a < b))
  parent = np.arange(count)

  def Find(_at):
    while parent[_at] != _at:
      parent[_at] = parent[parent[_at]]
      _at = parent[_at]
    return _at

  for sharing in users.values():
    for triangle, _ in sharing[1:]:
      parent[Find(triangle)] = Find(sharing[0][0])
  opened = set()
  for sharing in users.values():
    if len(sharing) != 2 or sharing[0][1] == sharing[1][1]:
      opened.update(Find(triangle) for triangle, _ in sharing)
  shell = np.array([Find(triangle) for triangle in range(count)])
  return np.array([fine[triangle] and shell[triangle] not in opened for triangle in range(count)]), shell


def RisesOver(_mine, _theirs, _normal, _shared):
  """Whether each of _theirs (k, 3, 3) rises over its triangle of _mine from the corner the two share, _shared (k, 2)
  naming that corner in each: rule 3. Both are fans of directions from the corner, so it is a question of directions
  alone: is there one in theirs that looks up from mine's plane and, laid flat, lies strictly between mine's two edges?
  Each of the three askings is linear along theirs' fan, so each leaves a span of it, and the three spans meet or not."""
  rows = np.arange(len(_mine))
  corner = _mine[rows, _shared[:, 0]]
  theirCorner = _theirs[rows, _shared[:, 1]]

  def Unit(_vectors):
    return _vectors / NotZero(np.linalg.norm(_vectors, axis=1))[:, None]

  edges = [Unit(_mine[rows, (_shared[:, 0] + step) % 3] - corner) for step in (1, 2)]
  fan = [Unit(_theirs[rows, (_shared[:, 1] + step) % 3] - theirCorner) for step in (1, 2)]

  def Asked(_direction):
    return (np.einsum('ij,ij->i', _normal, _direction), np.einsum('ij,ij->i', np.cross(edges[0], _direction), _normal),
            np.einsum('ij,ij->i', np.cross(_direction, edges[1]), _normal))

  low, high = np.zeros(len(_mine)), np.ones(len(_mine))
  for first, second in zip(Asked(fan[0]), Asked(fan[1])):
    turn = (SLOPE - first) / NotZero(second - first)
    low = np.maximum(low, np.where(first > SLOPE, 0.0, np.where(second > SLOPE, turn, 1.0)))
    high = np.minimum(high, np.where(second > SLOPE, 1.0, np.where(first > SLOPE, turn, 0.0)))
  # Corners that are one corner by the weld and not at one place: taken as rising, which keeps the triangle.
  return (high - low > 1e-9) | (np.linalg.norm(corner - theirCorner, axis=1) > SAME)


def Enclosed(_corners, _lamp=None):
  """Which triangles the rule takes out; then those rule 1 alone passes, which triangles are of a closed shell, and
  which of a closed shell with no lamp face. _lamp says which triangles are of the lamp material, none where it is
  left out."""
  count = len(_corners)
  normal = np.cross(_corners[:, 1] - _corners[:, 0], _corners[:, 2] - _corners[:, 0])
  area = np.linalg.norm(normal, axis=1)
  fine = area > 1e-12
  normal[fine] /= area[fine, None]
  weld = Weld(_corners)
  closed, shell = Closed(weld)
  lamp = np.zeros(count, dtype=bool) if _lamp is None else _lamp
  casting = closed & ~np.isin(shell, shell[lamp])
  if not closed.any():
    return np.zeros(count, dtype=bool), np.zeros(count, dtype=bool), closed, casting
  shells = _corners[closed]
  wound = fine & (np.rint(Winding(_corners.mean(axis=1) + normal * LIFT, shells)) >= 1.0)
  chosen = np.nonzero(wound)[0]
  if not len(chosen):
    return np.zeros(count, dtype=bool), wound, closed, casting
  points = np.einsum('pw,nwk->npk', WEIGHTS[1:], _corners[chosen]) + normal[chosen, None, :] * LIFT
  rest = np.rint(Winding(points.reshape(-1, 3), shells)).reshape(len(chosen), -1)
  wound[chosen[(rest < 1.0).any(axis=1)]] = False

  # Rule 4: for a triangle that casts in a lamp's light, the same seven points against the shells whose every face casts.
  covered = wound.copy()
  if lamp.any():
    chosen = np.nonzero(wound & ~lamp)[0]
    covered[chosen] = False
    if casting.any() and len(chosen):
      points = np.einsum('pw,nwk->npk', WEIGHTS, _corners[chosen]) + normal[chosen, None, :] * LIFT
      inside = np.rint(Winding(points.reshape(-1, 3), _corners[casting])).reshape(len(chosen), -1)
      covered[chosen] = (inside >= 1.0).all(axis=1)

  lifted = _corners + normal[:, None, :] * LIFT
  floor = _corners + normal[:, None, :] * FLOOR
  low = np.minimum(_corners.min(axis=1), lifted.min(axis=1)) - 1e-6
  high = np.maximum(_corners.max(axis=1), lifted.max(axis=1)) + 1e-6
  others = np.nonzero(closed)[0]
  chosen = np.nonzero(wound)[0]
  barred = np.zeros(count, dtype=bool)
  for start in range(0, len(chosen), 256):
    rows = chosen[start:start + 256]
    overlap = (low[rows, None, :] <= high[None, others, :]).all(axis=2) & (high[rows, None, :] >= low[None, others, :]).all(axis=2)
    first, second = np.nonzero(overlap)
    mine, theirs = rows[first], others[second]
    same = weld[mine][:, :, None] == weld[theirs][:, None, :]
    shares = same.any(axis=(1, 2))

    # Rule 3, for those that share a corner with it and are not the triangle itself.
    near = shares & (mine != theirs)
    which = same[near].reshape(-1, 9).argmax(axis=1)
    rising = RisesOver(_corners[mine[near]], _corners[theirs[near]], normal[mine[near]], np.stack([which // 3, which % 3], axis=1))
    barred[mine[near][rising]] = True

    # Rule 2, for the rest: against the lifted triangle, the slab's three walls, and for a corner inside the slab.
    mine, theirs = mine[~shares], _corners[theirs[~shares]]
    if not len(mine):
      continue
    inSlab = Apart(lifted[mine], theirs) < TOUCH
    for side in range(3):
      after = (side + 1) % 3
      for wall in (np.stack([floor[mine, side], floor[mine, after], lifted[mine, after]], axis=1),
                   np.stack([floor[mine, side], lifted[mine, after], lifted[mine, side]], axis=1)):
        inSlab |= Apart(wall, theirs) < TOUCH
    for corner in range(3):
      at = theirs[:, corner]
      height = np.einsum('ij,ij->i', at - _corners[mine, 0], normal[mine])
      inside = (height >= FLOOR) & (height <= LIFT)
      for side in range(3):
        edge = _corners[mine, (side + 1) % 3] - _corners[mine, side]
        inside &= np.einsum('ij,ij->i', np.cross(edge, at - _corners[mine, side]), normal[mine]) >= 0.0
      inSlab |= inside
    barred[mine[inSlab]] = True
  return covered & ~barred, wound, closed, casting


def Corners(_part):
  """The part's triangles' corners (n, 3, 3), and the primitive each is of."""
  assert len(_part.meshes) == 1, 'a part is one mesh'
  corners = [primitive.attributes['POSITION'][primitive.Triangles()].astype(np.float64) for primitive in _part.meshes[0]]
  owner = np.concatenate([np.full(len(rows), index) for index, rows in enumerate(corners)])
  return np.concatenate(corners), owner


def LightsInside(_part, _corners, _closed, _casting):
  """How many of the part's own lights stand inside its closed shells, or inside those with no lamp face: the proof
  wants none."""
  nodes = [node for node in _part.document.get('nodes', []) if 'KHR_lights_punctual' in node.get('extensions', {})]
  if not nodes or not _closed.any():
    return 0
  at = np.array([node.get('translation', [0.0, 0.0, 0.0]) for node in nodes], dtype=np.float64)
  inside = np.rint(Winding(at, _corners[_closed])) >= 1.0
  if _casting.any():
    inside |= np.rint(Winding(at, _corners[_casting])) >= 1.0
  return int(inside.sum())


def Main():
  arguments = sys.argv[1:]
  write = '--write' in arguments
  arguments = [argument for argument in arguments if argument != '--write']
  models = MODELS
  if '--models' in arguments:
    at = arguments.index('--models')
    models = Path(arguments[at + 1])
    del arguments[at:at + 2]
  if any(argument.startswith('-') for argument in arguments):
    print(__doc__)
    return 2
  names = arguments or sorted(path.stem for path in models.glob('*.glb'))

  triangles = taken = verticesBefore = verticesAfter = 0
  for name in names:
    path = models / f'{name}.glb'
    part = Glb(path)
    if any(material.get('name') == 'glow' for material in part.document.get('materials', [])):
      print(f'{name}: glow, left as it is')
      continue
    corners, owner = Corners(part)
    lamp = np.isin(owner, [index for index, primitive in enumerate(part.meshes[0])
                           if part.document['materials'][primitive.material].get('name') == 'lamp'])
    enclosed, wound, closed, casting = Enclosed(corners, lamp)
    inside = LightsInside(part, corners, closed, casting)
    if inside:
      print(f'{name}: {inside} of its lights stand inside a closed shell, so the rule does not hold for it: left as it is')
      return 1
    before = sum(len(primitive.attributes['POSITION']) for primitive in part.meshes[0])
    for index, primitive in enumerate(part.meshes[0]):
      keep = ~enclosed[owner == index]
      if not keep.any():
        print(f'{name}: every face of a material would go, which a file cannot hold: left as it is')
        return 1
      primitive.indices = primitive.Triangles()[keep].reshape(-1)
      primitive.Compact()
    after = sum(len(primitive.attributes['POSITION']) for primitive in part.meshes[0])
    if write and enclosed.any():
      part.Write(path)
    triangles += len(corners)
    taken += int(enclosed.sum())
    verticesBefore += before
    verticesAfter += after
    print(f'{name}: {len(corners)} triangles, {int(closed.sum())} of closed shells, {int(wound.sum())} with a solid before them, '
          f'{int(enclosed.sum())} taken out; {before} vertices, {after} after')
  print(f'{"Written" if write else "Counted, nothing written"}: {taken} of {triangles} triangles taken out ({taken / max(triangles, 1):.1%}), '
        f'{verticesBefore - verticesAfter} of {verticesBefore} vertices')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
