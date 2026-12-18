"""Agent 4: shells (connected sets of triangles over welded points) and rings of a model. Imported by the other scripts."""
import numpy as np

from Glb import MATERIALS, Soup, Weld


class Mesh:
  """A model as one welded soup with its shells."""

  def __init__(self, _model):
    self.P, self.N, self.UV, self.M, self.T, self.TM = Soup(_model)
    self.w = Weld(self.P)
    self.points = int(self.w.max()) + 1
    self.WP = np.zeros((self.points, 3))
    self.WP[self.w] = self.P
    self.CT = self.w[self.T]  # triangles over welded points
    parent = np.arange(self.points)

    def Find(_x):
      while parent[_x] != _x:
        parent[_x] = parent[parent[_x]]
        _x = parent[_x]
      return _x
    for tri in self.CT:
      a = Find(tri[0])
      parent[Find(tri[1])] = a
      parent[Find(tri[2])] = a
    roots = np.array([Find(tri[0]) for tri in self.CT])
    _, self.shellOf = np.unique(roots, return_inverse=True)
    self.shellCount = int(self.shellOf.max()) + 1
    a, b, c = self.P[self.T[:, 0]], self.P[self.T[:, 1]], self.P[self.T[:, 2]]
    cross = np.cross(b - a, c - a)
    self.area = 0.5 * np.linalg.norm(cross, axis=1)
    self.FN = cross / np.maximum(np.linalg.norm(cross, axis=1, keepdims=True), 1e-30)
    self.centroid = (a + b + c) / 3.0

  def ShellTriangles(self, _shell):
    return np.nonzero(self.shellOf == _shell)[0]

  def ShellMaterials(self, _shell):
    return sorted({MATERIALS[k] for k in self.TM[self.shellOf == _shell]})


def Rings(_points, _axis, _tolerance=2e-3, _least=6):
  """Rings of points in a point set: groups sharing one coordinate along _axis whose points lie on one circle about their
  mean. Returns [(coordinate, centre (2,), radius, count, evenness)], evenness = largest angular gap / mean gap."""
  others = [a for a in range(3) if a != _axis]
  keys = np.round(_points[:, _axis] / _tolerance).astype(np.int64)
  out = []
  for key in np.unique(keys):
    group = _points[keys == key]
    if len(group) < _least:
      continue
    flat = group[:, others]
    centre = (flat.max(axis=0) + flat.min(axis=0)) / 2.0
    radial = np.linalg.norm(flat - centre, axis=1)
    # several concentric rings can share one coordinate: split by radius.
    order = np.argsort(radial)
    start = 0
    for at in range(1, len(order) + 1):
      if at == len(order) or radial[order[at]] - radial[order[at - 1]] > max(2e-3, 0.004 * radial[order[at - 1]]):
        members = order[start:at]
        start = at
        if len(members) < _least:
          continue
        radius = float(radial[members].mean())
        if radius < 1e-3:
          continue
        angles = np.sort(np.arctan2(flat[members, 1] - centre[1], flat[members, 0] - centre[0]))
        gaps = np.diff(np.append(angles, angles[0] + 2 * np.pi))
        out.append((float(group[0, _axis]), centre, radius, len(members), float(gaps.max() / gaps.mean())))
  return out
