"""Agent 4: origins, named points, lights and the joints between parts.

usage: python3 Pivots.py     # writes Origins.csv, Points.csv, Lights.csv, Joints.csv here
Reads GameData/Models read-only. Placement rules are those of GameApp/BaseStation.cpp (StationInstances, the berths) and
GameApp/Arrival.cpp (ArrivalShipPose at the lock), read on 18 December 2026 at revision 34d49ca7.
  inside      a point is inside the solid when the signed count of surface crossings of a ray from it is 1 or more;
  clearance   the distance from a point to the nearest triangle.
"""
import csv
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, PARTS, SHIPS, Load  # noqa: E402
from Shells import Mesh  # noqa: E402

RAY = np.array([0.5377, 0.6124, 0.5794])
RAY /= np.linalg.norm(RAY)


class Solid:
  def __init__(self, _name):
    self.name = _name
    self.model = Load(_name)
    self.mesh = Mesh(self.model)
    m = self.mesh
    self.A, self.B, self.C = m.P[m.T[:, 0]], m.P[m.T[:, 1]], m.P[m.T[:, 2]]
    self.E1, self.E2 = self.B - self.A, self.C - self.A
    self.PV = np.cross(RAY, self.E2)
    det = np.einsum('ij,ij->i', self.E1, self.PV)
    self.good = np.abs(det) > 1e-12
    self.inv = np.where(self.good, 1.0 / np.where(self.good, det, 1.0), 0.0)
    self.sign = np.sign(m.FN @ RAY)

  def Winding(self, _points):
    out = []
    for start in range(0, len(_points), 256):
      p = _points[start:start + 256]
      tv = p[:, None, :] - self.A[None]
      u = np.einsum('ptj,tj->pt', tv, self.PV) * self.inv
      qv = np.cross(tv, self.E1[None])
      v = np.einsum('ptj,j->pt', qv, RAY) * self.inv
      t = np.einsum('ptj,tj->pt', qv, self.E2) * self.inv
      hit = self.good[None] & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-6)
      out.append((hit * self.sign[None]).sum(axis=1))
    return np.concatenate(out) if out else np.zeros(0)

  def Distance(self, _points, _mask=None):
    """Distance from each point to the nearest triangle (of the masked triangles), and that triangle."""
    A, B, C = self.A, self.B, self.C
    index = np.arange(len(A))
    if _mask is not None:
      A, B, C, index = A[_mask], B[_mask], C[_mask], index[_mask]
    best = np.full(len(_points), np.inf)
    which = np.zeros(len(_points), dtype=int)
    for at, p in enumerate(_points):
      closest = ClosestOnTriangles(p, A, B, C)
      d = np.linalg.norm(closest - p, axis=1)
      k = int(np.argmin(d))
      best[at], which[at] = d[k], index[k]
    return best, which

  def AxisHits(self, _x=0.0, _z=0.0):
    """Heights at which the line x = _x, z = _z meets the surface."""
    origin = np.array([_x + 1.3e-4, -1e4, _z + 0.7e-4])
    direction = np.array([0.0, 1.0, 0.0])
    pv = np.cross(direction, self.E2)
    det = np.einsum('ij,ij->i', self.E1, pv)
    good = np.abs(det) > 1e-12
    inv = np.where(good, 1.0 / np.where(good, det, 1.0), 0.0)
    tv = origin[None] - self.A
    u = np.einsum('ij,ij->i', tv, pv) * inv
    qv = np.cross(tv, self.E1)
    v = qv @ direction * inv
    t = np.einsum('ij,ij->i', qv, self.E2) * inv
    hit = good & (u >= 0) & (v >= 0) & (u + v <= 1)
    return np.sort(t[hit] - 1e4)


def ClosestOnTriangles(_p, _a, _b, _c):
  """Ericson's closest point on a triangle, for one point against many triangles."""
  ab, ac, ap = _b - _a, _c - _a, _p - _a
  d1 = np.einsum('ij,ij->i', ab, ap)
  d2 = np.einsum('ij,ij->i', ac, ap)
  bp = _p - _b
  d3 = np.einsum('ij,ij->i', ab, bp)
  d4 = np.einsum('ij,ij->i', ac, bp)
  cp = _p - _c
  d5 = np.einsum('ij,ij->i', ab, cp)
  d6 = np.einsum('ij,ij->i', ac, cp)
  va = d3 * d6 - d5 * d4
  vb = d5 * d2 - d1 * d6
  vc = d1 * d4 - d3 * d2
  denom = np.where(np.abs(va + vb + vc) > 1e-30, va + vb + vc, 1.0)
  v = vb / denom
  w = vc / denom
  out = _a + ab * v[:, None] + ac * w[:, None]
  safe = lambda value: np.where(np.abs(value) > 1e-30, value, 1.0)  # noqa: E731
  mask = (va <= 0) & ((d4 - d3) >= 0) & ((d5 - d6) >= 0)
  wbc = (d4 - d3) / safe((d4 - d3) + (d5 - d6))
  out = np.where(mask[:, None], _b + (_c - _b) * wbc[:, None], out)
  mask = (vb <= 0) & (d2 >= 0) & (d6 <= 0)
  out = np.where(mask[:, None], _a + ac * (d2 / safe(d2 - d6))[:, None], out)
  mask = (vc <= 0) & (d1 >= 0) & (d3 <= 0)
  out = np.where(mask[:, None], _a + ab * (d1 / safe(d1 - d3))[:, None], out)
  out = np.where(((d6 >= 0) & (d5 <= d6))[:, None], _c, out)
  out = np.where(((d3 >= 0) & (d4 <= d3))[:, None], _b, out)
  out = np.where(((d1 <= 0) & (d2 <= 0))[:, None], _a, out)
  return out


def RotateY(_degrees):
  # Right-handed about +Y: seen from above counter-clockwise, carrying +X toward -Z (README section 4).
  a = np.radians(_degrees)
  return np.array([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]])


def Joint(_label, _fixed, _moved, _matrix, _offset, _rows):
  """How the moved part's surface meets the fixed part's: vertices inside, deepest, and the gap where nothing touches."""
  points = _moved.mesh.WP @ _matrix.T + _offset
  low, high = _fixed.mesh.WP.min(axis=0) - 1.0, _fixed.mesh.WP.max(axis=0) + 1.0
  near = np.all((points > low) & (points < high), axis=1)
  inside = np.zeros(len(points), dtype=bool)
  if near.any():
    inside[near] = _fixed.Winding(points[near]) >= 0.5
  depth = 0.0
  where = ''
  if inside.any():
    d, _ = _fixed.Distance(points[inside])
    depth = float(d.max())
    deepest = points[inside][int(np.argmax(d))]
    where = f'({deepest[0]:.2f},{deepest[1]:.2f},{deepest[2]:.2f})'
  gap = ''
  if not inside.any():
    sample = points[near] if near.any() else points
    if len(sample) > 1500:
      sample = sample[:: len(sample) // 1500]
    d, _ = _fixed.Distance(sample)
    gap = round(float(d.min()), 3)
  # and the fixed part's vertices inside the moved part
  inverse = np.linalg.inv(_matrix)
  back = (_fixed.mesh.WP - _offset) @ inverse.T
  low, high = _moved.mesh.WP.min(axis=0), _moved.mesh.WP.max(axis=0)
  nearBack = np.all((back > low) & (back < high), axis=1)
  insideBack = int((_moved.Winding(back[nearBack]) >= 0.5).sum()) if nearBack.any() else 0
  _rows.append({'joint': _label, 'fixed': _fixed.name, 'moved': _moved.name, 'movedVertices': len(points),
                'movedVerticesInsideFixed': int(inside.sum()), 'deepestMeters': round(depth, 3), 'deepestAtInFixedSpace': where,
                'fixedVerticesInsideMoved': insideBack, 'smallestGapMeters': gap})
  print(_rows[-1])


def Main():
  solids = {name: Solid(name) for name in PARTS}
  origins, points, lights, joints = [], [], [], []
  for name in PARTS:
    solid = solids[name]
    mesh = solid.mesh
    low, high = mesh.WP.min(axis=0), mesh.WP.max(axis=0)
    hits = solid.AxisHits()
    row = {'part': name, 'lowX': round(low[0], 3), 'highX': round(high[0], 3), 'lowY': round(low[1], 3), 'highY': round(high[1], 3),
           'lowZ': round(low[2], 3), 'highZ': round(high[2], 3),
           'boxCentreX': round((low[0] + high[0]) / 2, 3), 'boxCentreY': round((low[1] + high[1]) / 2, 3), 'boxCentreZ': round((low[2] + high[2]) / 2, 3),
           'axisLowestSurfaceY': round(float(hits[0]), 3) if len(hits) else '', 'axisHighestSurfaceY': round(float(hits[-1]), 3) if len(hits) else '',
           'meshNodes': ' '.join(str(node) for node, _ in solid.model.nodeNames),
           'nodeTransformIdentity': all(np.allclose(world, np.eye(4), atol=1e-6) for _, world in solid.model.nodeNames)}
    top = solid.model.empties.get('Top')
    if top is not None:
      row['topY'] = round(float(top[0][1]), 3)
      row['geometryAboveTopMeters'] = round(float(high[1] - top[0][1]), 3)
      row['geometryBelowOriginMeters'] = round(float(-low[1]), 3)
      row['topAboveAxisSurfaceMeters'] = round(float(top[0][1] - hits[-1]), 3) if len(hits) else ''
    origins.append(row)
    for label, (position, forward) in solid.model.empties.items():
      distance, which = solid.Distance(position[None])
      inside = solid.Winding(position[None])[0] >= 0.5
      points.append({'part': name, 'point': label, 'x': round(position[0], 4), 'y': round(position[1], 4), 'z': round(position[2], 4),
                     'minusZx': round(forward[0], 3), 'minusZy': round(forward[1], 3), 'minusZz': round(forward[2], 3),
                     'nearestSurfaceMeters': round(float(distance[0]), 3), 'nearestMaterial': MATERIALS[mesh.TM[which[0]]],
                     'insideSolid': bool(inside)})
    notLamp = mesh.TM != MATERIALS.index('lamp')
    for label, kind, position, candela, colour in solid.model.lights:
      distance, which = solid.Distance(position[None], notLamp)
      lampDistance = solid.Distance(position[None], ~notLamp)[0][0] if (~notLamp).any() else float('nan')
      inside = solid.Winding(position[None])[0]
      lights.append({'part': name, 'light': label, 'kind': kind, 'candela': round(candela, 1), 'x': round(position[0], 3), 'y': round(position[1], 3),
                     'z': round(position[2], 3), 'clearOfNonLampSurfaceMeters': round(float(distance[0]), 3),
                     'nearestNonLampMaterial': MATERIALS[mesh.TM[which[0]]], 'toNearestLampFaceMeters': round(float(lampDistance), 3),
                     'insideSolids': int(round(float(inside)))})
  # Joints, by the game's placement rules.
  identity = np.eye(3)
  empties = {name: solids[name].model.empties for name in PARTS}

  def Turn(_forward):
    # the turn about +Y that carries -Z to the empty's -Z
    return np.degrees(np.arctan2(-_forward[0], -_forward[2]))
  # DepotTank on a tier's Tank1 and Tank2
  for socket in ('Tank1', 'Tank2'):
    position, forward = empties['DepotTier'][socket]
    Joint(f'DepotTank on DepotTier.{socket}', solids['DepotTier'], solids['DepotTank'], RotateY(Turn(forward)), np.array([0, position[1], 0]), joints)
  position, forward = empties['DockHub']['Arm']
  Joint('DockArm on DockHub.Arm', solids['DockHub'], solids['DockArm'], RotateY(Turn(forward)), np.array([0, position[1], 0]), joints)
  for socket in ('Boom1', 'Boom2', 'Boom3'):
    position, forward = empties['LabCore'][socket]
    Joint(f'LabBoom on LabCore.{socket}', solids['LabCore'], solids['LabBoom'], RotateY(Turn(forward)), np.array([0, position[1], 0]), joints)
  # Stacking: the upper part's foot on the lower part's Top
  stack = [('Keel', 'Collar'), ('Keel', 'DepotTier'), ('Collar', 'Collar'), ('Collar', 'CommandCore'), ('DepotTier', 'DepotTier'),
           ('DepotTier', 'ShipyardEnd'), ('ShipyardEnd', 'ShipyardBay'), ('ShipyardBay', 'ShipyardBay'), ('ShipyardBay', 'ShipyardEnd'),
           ('ShipyardEnd', 'HabitatRing'), ('HabitatRing', 'HabitatRing'), ('HabitatRing', 'DockHub'), ('DockHub', 'DockHub'),
           ('DockHub', 'CommandCore'), ('CommandCore', 'CommandDeck'), ('CommandCore', 'CommandCap'), ('CommandDeck', 'CommandDeck'),
           ('CommandDeck', 'CommandCap'), ('CommandCap', 'LabCore'), ('CommandCap', 'Collar'), ('LabCore', 'ArrayMast'),
           ('ArrayMast', 'ArrayMast'), ('ArrayMast', 'ArrayTip')]
  for lower, upper in stack:
    position, forward = empties[lower]['Top']
    Joint(f'{upper} on {lower}.Top', solids[lower], solids[upper], identity, np.array([0, position[1], 0]), joints)
  # A ship at a Dock arm's berth: its centre half its length out from the berth along the berth's -Z, roof up.
  berth, nose = empties['DockArm']['Berth']
  for ship in SHIPS:
    if ship == 'SeatShip':
      continue
    solid = solids[ship]
    length = float(solid.mesh.WP[:, 2].max() - solid.mesh.WP[:, 2].min())
    yaw = np.degrees(np.arctan2(-nose[0], -nose[2]))
    Joint(f'{ship} at DockArm.Berth', solids['DockArm'], solid, RotateY(yaw), berth + nose * (0.5 * length), joints)
  # The seat's ship at Command's lock: a quarter turn about X (nose up the spire, belly to the lock), 2.4 m out from the lock.
  lock, _ = empties['CommandCore']['Lock']
  quarter = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], dtype=float)
  Joint('SeatShip at CommandCore.Lock', solids['CommandCore'], solids['SeatShip'], quarter, np.array([0.0, lock[1], lock[2] + 2.4]), joints)
  for data, file in ((origins, 'Origins.csv'), (points, 'Points.csv'), (lights, 'Lights.csv'), (joints, 'Joints.csv')):
    fields = []
    for row in data:
      for key in row:
        if key not in fields:
          fields.append(key)
    with open(HERE / file, 'w', newline='') as out:
      writer = csv.DictWriter(out, fieldnames=fields)
      writer.writeheader()
      writer.writerows(data)


if __name__ == '__main__':
  Main()
