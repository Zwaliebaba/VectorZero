#!/usr/bin/env python3
"""The seat's ship's hull narrowing forward, by the owner's choice of 19 December 2026 (D366).

usage: python3 Tools/StationModels/Edits/SeatShipHull.py --write

A record of one edit and not a generator. It builds into GameData/Models/SeatShip.glb the one design Agent 2 of the
models review of 18 December 2026 would sign (its block-out `SeatSigned`, Design/Reviews/2026-12-18-Models/Evidence/
Agent2/Scripts/blockout.py): a stack that narrows forward, its mass aft. The block-out was a drawing in Blender with
both windings; this is the same shape as an asset, each face wound once the way it looks, and mapped.

What it keeps of the file: every shell (a set of triangles joined by their corners, across materials) that starts aft
of z = 5 m, which is the bell, its chamber, the radiators and their clamps; the two side tanks; and the docking collar
under the belly. What it takes out: every other shell, the hull, the canopy, the side fairings and the two lamp pods.
The tanks move 3.5 m aft, as the block-out has them, and stay `hull`: the block-out painted them `accent`, and the owner
chose them pale (D366).

What it lays in, from the nose aft, along the ship's axis z with the roof toward +y: a sensor head and boom in `truss`;
a bow plate in `panel`; a crew drum 3.4 m across and 5 m long in `hull`, 24 sides, with a band of `panel` round it
that carries four windows in `glass` on its upper half; a neck 2.2 m across between two reveals; the body, 3.88 m
across as the hull was, 12 sides, from z = -5 to 8.75 m, and a reveal behind it; and an aft skirt in `hull` that
narrows from the reveal to the bell's block. On the roof a lamp trough 6 m long, a service trench, and a dorsal port in
its `accent` collar; under each tank two struts to the body.

Three things differ from the block-out, each the leader's reading. The block-out drew the windows in `lamp`; here they
are `glass`, which the game lights as windows, and two-sided, since their edges stand off the drum. The block-out had a
cone of `truss` aft of the body, a stand-in for the thrust frame, which left the body's end an open socket over the
bell; here the skirt closes it. The dorsal port's collar reaches down into the roof, where the block-out's stood clear
of the roof's sloping faces.

The four lights of the two lamp pods go with them. They stand along the roof's lamp trough, 0.1 m above it, by the
owner's choice of 19 December 2026. Their kind, colour and strength are as they were.

The hull it takes out had covered faces of the tanks, the collar and the radiators' roots, and Enclosed.py (the review's
H11) took those faces out as faces no eye could see. With the body narrower they are seen again, so this puts them back
as they stood before that edit, in the file of commit d24f8a4. Of the bell, whose inside has been rebuilt since, only
the front of its block goes back, which the hull had covered. Then it takes out once, by Enclosed.py's own rule, the
faces the new body covers.

Not a vertex of the bell moves, so MakeExhaust.py finds nothing to write. Run on the file as SeatShipChamber.py left
it; it refuses another. It needs numpy, git and no Blender.
"""

import math
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Enclosed import Corners, Enclosed  # noqa: E402
from Glb import Primitive, Glb  # noqa: E402
from Raider import OnThePlainTile  # noqa: E402
from SeatShipBell import BLOCK_FRONT, BLOCK_RADIUS, PART, Append  # noqa: E402

TANK_SHIFT = 3.5
DROPPED_TRIANGLES = 710  # every shell the edit takes out, as the file stood
BEFORE_H11 = 'd24f8a4'  # the commit before Enclosed.py took faces out of the ship
RESTORED_TRIANGLES = 507  # what Enclosed.py took from the kept shells, of the bell only its block's front
LIGHT_HEIGHT = 2.02
LIGHT_ALONG = (-3.6, -2.2, -0.8, 0.6)  # a quarter of the trough's lamp apart, from its front


def Shells(_positions, _triangles):
  """The root of each triangle's shell: triangles joined by a shared corner, to 0.1 mm, are one shell."""
  keys = np.round(_positions / 1e-4).astype(np.int64)
  _, joined = np.unique(keys, axis=0, return_inverse=True)
  joined = joined.reshape(-1)
  parent = np.arange(int(joined.max()) + 1)

  def Find(_at):
    while parent[_at] != _at:
      parent[_at] = parent[parent[_at]]
      _at = parent[_at]
    return _at

  corners = joined[_triangles]
  for a, b, c in corners:
    for other in (b, c):
      rootA, rootOther = Find(a), Find(other)
      if rootA != rootOther:
        parent[rootOther] = rootA
  return np.array([Find(a) for a in corners[:, 0]])


def Kept(_low, _high):
  """'aft', 'tank', 'collar' or None, as the block-out's SeatAft sorts a shell by its bounds."""
  if _low[2] >= 5.0:
    return 'aft'
  if min(abs(_low[0]), abs(_high[0])) >= 2.3 and _low[2] >= -2.2 and _low[0] * _high[0] > 0:
    return 'tank'
  if _high[1] <= -1.4 and abs(_low[2]) < 2.2 and abs(_high[2]) < 2.2:
    return 'collar'
  return None


class Laid:
  """What the edit lays in, a material's positions, normals and triangles at a time."""

  def __init__(self):
    self.parts = {}

  def Quad(self, _material, _corners, _normal):
    """A flat face of four corners in order round it, wound the way _normal looks."""
    positions, normals, indices = self.parts.setdefault(_material, ([], [], []))
    first = len(positions)
    corners = [np.asarray(corner, dtype=np.float64) for corner in _corners]
    for triangle in ((0, 1, 2), (0, 2, 3)):
      a, b, c = (corners[at] for at in triangle)
      if np.linalg.norm(np.cross(b - a, c - a)) < 1e-12:
        continue
      indices.append([first + at for at in (triangle if np.cross(b - a, c - a) @ _normal > 0.0 else triangle[::-1])])
    positions += corners
    normals += [np.asarray(_normal, dtype=np.float64)] * 4

  def Smooth(self, _material, _corners, _normals, _outward):
    """A face of four corners, each with its own normal, wound the way _outward looks."""
    positions, normals, indices = self.parts.setdefault(_material, ([], [], []))
    first = len(positions)
    corners = [np.asarray(corner, dtype=np.float64) for corner in _corners]
    for triangle in ((0, 1, 2), (0, 2, 3)):
      a, b, c = (corners[at] for at in triangle)
      if np.linalg.norm(np.cross(b - a, c - a)) < 1e-12:
        continue
      indices.append([first + at for at in (triangle if np.cross(b - a, c - a) @ _outward > 0.0 else triangle[::-1])])
    positions += corners
    normals += [np.asarray(normal, dtype=np.float64) for normal in _normals]

  def Disc(self, _material, _z, _radius, _sides, _phase, _toward):
    """A flat end of a lathe, a fan round its middle, looking along z by _toward (+1 or -1)."""
    positions, normals, indices = self.parts.setdefault(_material, ([], [], []))
    first = len(positions)
    normal = np.array([0.0, 0.0, float(_toward)])
    positions.append(np.array([0.0, 0.0, _z]))
    for step in range(_sides):
      angle = _phase + 2.0 * math.pi * step / _sides
      positions.append(np.array([_radius * math.cos(angle), _radius * math.sin(angle), _z]))
    normals += [normal] * (_sides + 1)
    for step in range(_sides):
      a, b = first + 1 + step, first + 1 + (step + 1) % _sides
      counter = np.cross(positions[a] - positions[first], positions[b] - positions[first]) @ normal > 0.0
      indices.append([first, a, b] if counter else [first, b, a])

  def Lathe(self, _material, _front, _back, _diameter, _sides, _caps=(True, True)):
    """A cylinder along z from _front to _back, _sides round with a flat toward +y; flat-shaded under 24 sides."""
    radius = _diameter / 2.0
    phase = math.pi / 2.0 - math.pi / _sides
    for step in range(_sides):
      angleA = phase + 2.0 * math.pi * step / _sides
      angleB = phase + 2.0 * math.pi * (step + 1) / _sides
      a = (radius * math.cos(angleA), radius * math.sin(angleA))
      b = (radius * math.cos(angleB), radius * math.sin(angleB))
      corners = [(a[0], a[1], _front), (b[0], b[1], _front), (b[0], b[1], _back), (a[0], a[1], _back)]
      middle = 0.5 * (angleA + angleB)
      outward = np.array([math.cos(middle), math.sin(middle), 0.0])
      if _sides >= 24:
        normalA = (math.cos(angleA), math.sin(angleA), 0.0)
        normalB = (math.cos(angleB), math.sin(angleB), 0.0)
        self.Smooth(_material, corners, [normalA, normalB, normalB, normalA], outward)
      else:
        self.Quad(_material, corners, outward)
    if _caps[0]:
      self.Disc(_material, _front, radius, _sides, phase, -1)
    if _caps[1]:
      self.Disc(_material, _back, radius, _sides, phase, 1)

  def Cone(self, _material, _front, _back, _sides):
    """A frustum along z, (z, diameter) at each end, flat-shaded, no ends."""
    phase = math.pi / 2.0 - math.pi / _sides
    for step in range(_sides):
      angleA = phase + 2.0 * math.pi * step / _sides
      angleB = phase + 2.0 * math.pi * (step + 1) / _sides
      ring = [(math.cos(angle), math.sin(angle)) for angle in (angleA, angleB)]
      corners = [(ring[0][0] * _front[1] / 2, ring[0][1] * _front[1] / 2, _front[0]), (ring[1][0] * _front[1] / 2, ring[1][1] * _front[1] / 2, _front[0]),
                 (ring[1][0] * _back[1] / 2, ring[1][1] * _back[1] / 2, _back[0]), (ring[0][0] * _back[1] / 2, ring[0][1] * _back[1] / 2, _back[0])]
      edge = np.subtract(corners[3], corners[0])
      across = np.subtract(corners[1], corners[0])
      normal = np.cross(across, edge)
      middle = 0.5 * (angleA + angleB)
      if normal @ np.array([math.cos(middle), math.sin(middle), 0.0]) < 0.0:
        normal = -normal
      self.Quad(_material, corners, normal / np.linalg.norm(normal))

  def Box(self, _material, _x, _y, _z, _without=()):
    """A box of the given spans; _without names faces to leave out, as '-y' for its underside."""
    (x0, x1), (y0, y1), (z0, z1) = _x, _y, _z
    faces = {
      '-x': ([(x0, y0, z0), (x0, y1, z0), (x0, y1, z1), (x0, y0, z1)], (-1.0, 0.0, 0.0)),
      '+x': ([(x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1)], (1.0, 0.0, 0.0)),
      '-y': ([(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], (0.0, -1.0, 0.0)),
      '+y': ([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], (0.0, 1.0, 0.0)),
      '-z': ([(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)], (0.0, 0.0, -1.0)),
      '+z': ([(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)], (0.0, 0.0, 1.0)),
    }
    for name, (corners, normal) in faces.items():
      if name not in _without:
        self.Quad(_material, corners, np.array(normal))

  def Window(self, _material, _diameter, _front, _back, _count):
    """The block-out's panes: _count flat windows over the upper 150 degrees of a drum, 0.9 m wide, 2 cm proud."""
    for at in range(_count):
      angle = math.radians(90.0 + (at - (_count - 1) / 2.0) * (150.0 / _count))
      out = np.array([math.cos(angle), math.sin(angle), 0.0])
      along = np.array([-math.sin(angle), math.cos(angle), 0.0])
      middle = out * (_diameter / 2.0 + 0.02)
      corners = [middle + along * -0.45 + [0, 0, _front], middle + along * 0.45 + [0, 0, _front], middle + along * 0.45 + [0, 0, _back],
                 middle + along * -0.45 + [0, 0, _back]]
      self.Quad(_material, corners, out)
      self.Quad(_material, corners, -out)  # its edges stand off the drum, so it is seen from behind


def Design():
  """SeatSigned as an asset."""
  laid = Laid()
  laid.Lathe('truss', -15.0, -14.5, 0.6, 8)  # sensor head
  laid.Lathe('truss', -14.5, -13.0, 0.3, 8, (False, False))  # and boom
  laid.Lathe('panel', -13.0, -12.7, 3.0, 12)  # bow plate
  laid.Lathe('hull', -12.7, -11.3, 3.4, 24, (True, False))  # crew drum, 3.4 x 5.0
  laid.Lathe('panel', -11.3, -9.5, 3.4, 24, (False, False))  # the one window band
  laid.Window('glass', 3.4, -10.7, -10.1, 4)
  laid.Lathe('hull', -9.5, -7.7, 3.4, 24, (False, True))
  laid.Lathe('panel', -7.7, -7.45, 2.0, 12, (False, False))  # reveal
  laid.Lathe('hull', -7.45, -5.25, 2.2, 12)  # neck
  laid.Lathe('panel', -5.25, -5.0, 2.0, 12, (False, False))  # reveal
  laid.Lathe('hull', -5.0, 8.75, 3.88, 12)  # body, the hull's 3.88 m
  laid.Lathe('panel', 8.75, 9.0, 3.5, 12, (False, False))  # reveal
  # The aft skirt, down to the bell's block: its flats meet the block's round. The block-out had a cone of truss here,
  # a stand-in for the thrust frame, which left the body's end an open socket over the bell (the leader's reading).
  laid.Cone('hull', (9.0, 3.5), (BLOCK_FRONT, 2.0 * BLOCK_RADIUS / math.cos(math.pi / 12.0)), 12)
  laid.Box('panel', (-0.6, 0.6), (1.8, 1.9), (-4.5, 1.5), ('-y',))  # lamp trough, 1.2 x 6
  laid.Box('lamp', (-0.4, 0.4), (1.9, 1.92), (-4.3, 1.3), ('-y',))
  laid.Box('panel', (-0.3, 0.3), (1.8, 1.9), (1.5, 2.6), ('-y', '-z'))  # service trench, aft
  laid.Box('panel', (-0.3, 0.3), (1.8, 1.9), (4.8, 8.75), ('-y', '+z'))
  laid.Box('accent', (-1.1, 1.1), (1.45, 1.9), (2.6, 4.8), ('-y',))  # the dorsal port's collar, down into the roof
  laid.Box('panel', (-0.8, 0.8), (1.85, 2.0), (2.9, 4.5), ('-y',))  # the dorsal port
  for side in (-1.0, 1.0):
    for z in (2.6, 7.4):  # under the tanks as they stand moved
      x0, x1 = sorted((side * 1.8, side * 2.5))
      laid.Box('truss', (x0, x1), (-0.6, -0.2), (z, z + 0.3), ('-x' if side > 0 else '+x',))  # tank struts
  return laid


def Key(_corners):
  """A triangle's three corners to a tenth of a millimetre, in no order."""
  return tuple(sorted(tuple(int(value) for value in np.round(corner / 1e-4)) for corner in _corners))


def TakenByEnclosed(_current):
  """The triangles of the shells this edit keeps that Enclosed.py took out, the bell's excepted: {material: (attributes,
  indices)}, each triangle's vertices its own, and which of them are a tank's."""
  bytes_ = subprocess.run(['git', 'show', f'{BEFORE_H11}:GameData/Models/SeatShip.glb'], cwd=Path(PART).parent, check=True, capture_output=True).stdout
  with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / 'SeatShip.glb'
    path.write_bytes(bytes_)
    old = Glb(path)
  names = [material['name'] for material in old.document['materials']]
  have = {Key(corners) for corners in _current}
  rows = [(names[primitive.material], primitive, triangle) for primitive in old.meshes[0] for triangle in primitive.Triangles()]
  positions = np.array([primitive.attributes['POSITION'][triangle].astype(np.float64) for _, primitive, triangle in rows])
  roots = Shells(positions.reshape(-1, 3), np.arange(3 * len(rows)).reshape(-1, 3))
  found = {}
  for root in np.unique(roots):
    chosen = np.flatnonzero(roots == root)
    corners = positions[chosen].reshape(-1, 3)
    kind = Kept(corners.min(axis=0), corners.max(axis=0))
    if kind is None:
      continue
    bell = corners[:, 2].max() > 14.9
    for at in chosen:
      if Key(positions[at]) in have:
        continue
      name, primitive, triangle = rows[at]
      if bell and not (name == 'truss' and np.abs(positions[at][:, 2] - corners[:, 2].min()).max() < 1e-3):
        continue
      attributes, indices, tank = found.setdefault(name, ({key: [] for key in primitive.attributes}, [], []))
      for key, values in primitive.attributes.items():
        attributes[key] += list(values[triangle])
      indices.append([len(indices) * 3 + corner for corner in range(3)])
      tank.append(kind == 'tank')
  return found


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}

  # Each triangle's shell, over every material at once.
  order = list(primitives)
  positions = np.concatenate([primitives[name].attributes['POSITION'].astype(np.float64) for name in order])
  offsets = np.cumsum([0] + [len(primitives[name].attributes['POSITION']) for name in order])
  triangles = np.concatenate([primitives[name].Triangles().astype(np.int64) + offsets[at] for at, name in enumerate(order)])
  owner = np.concatenate([np.full(len(primitives[name].Triangles()), at) for at, name in enumerate(order)])
  roots = Shells(positions, triangles)
  dropped = np.zeros(len(triangles), dtype=bool)
  tank = np.zeros(len(triangles), dtype=bool)
  for root in np.unique(roots):
    chosen = roots == root
    corners = positions[triangles[chosen].reshape(-1)]
    kind = Kept(corners.min(axis=0), corners.max(axis=0))
    dropped |= chosen & (kind is None)
    tank |= chosen & (kind == 'tank')
  if int(dropped.sum()) != DROPPED_TRIANGLES:
    print(f'SeatShip.glb does not hold the hull this edit replaces ({int(dropped.sum())} triangles to take out, not {DROPPED_TRIANGLES}): '
          'the edit has been made already, or the ship is reshaped.')
    return 1
  before = len(triangles)
  taken = TakenByEnclosed(positions[triangles])
  if sum(len(indices) for _, indices, _ in taken.values()) != RESTORED_TRIANGLES:
    print('SeatShip.glb\'s kept shells do not miss what Enclosed.py took from them: the ship is reshaped.')
    return 1

  for at, name in enumerate(order):
    primitive = primitives[name]
    mine = owner == at
    moving = np.unique(primitive.Triangles()[tank[mine]])
    primitive.attributes['POSITION'][moving, 2] += np.float32(TANK_SHIFT)
    primitive.indices = primitive.Triangles()[~dropped[mine]].reshape(-1)
    primitive.Compact()

  for name, (attributes, indices, tank) in taken.items():
    primitive = primitives[name]
    rows = {key: np.array(values, dtype=np.float32) for key, values in attributes.items()}
    assert set(rows) == set(primitive.attributes), f'{name}: the attributes the file carries'
    rows['POSITION'][np.repeat(np.array(tank), 3), 2] += np.float32(TANK_SHIFT)
    Append(primitive, rows, np.array(indices, dtype=np.uint32).reshape(-1))

  for name, (laidPositions, laidNormals, laidIndices) in Design().parts.items():
    primitive = primitives[name]
    new = Primitive(primitive.material, {'POSITION': np.array(laidPositions, dtype=np.float32), 'NORMAL': np.array(laidNormals, dtype=np.float32)},
                    np.array(laidIndices, dtype=np.uint32).reshape(-1))
    if 'TEXCOORD_0' in primitive.attributes:
      OnThePlainTile(new)
    assert set(new.attributes) == set(primitive.attributes), f'{name}: the attributes the file carries'
    Append(primitive, new.attributes, new.indices)

  for name, primitive in primitives.items():
    corners = primitive.attributes['POSITION'][primitive.Triangles()]
    facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]),
                       primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'

  corners, owner = Corners(part)
  lamp = np.isin(owner, [at for at, primitive in enumerate(part.meshes[0]) if names[primitive.material] == 'lamp'])
  covered = Enclosed(corners, lamp)[0]
  for at, primitive in enumerate(part.meshes[0]):
    primitive.indices = primitive.Triangles()[~covered[owner == at]].reshape(-1)
    primitive.Compact()

  lights = [node for node in part.document['nodes'] if 'KHR_lights_punctual' in node.get('extensions', {})]
  assert len(lights) == len(LIGHT_ALONG), 'the four lights of the lamp pods'
  for node, z in zip(sorted(lights, key=lambda _node: _node['name']), LIGHT_ALONG):
    node['translation'] = [0.0, LIGHT_HEIGHT, z]

  after = sum(len(primitive.Triangles()) for primitive in primitives.values())
  part.Write(PART)
  print(f'SeatShip.glb: {DROPPED_TRIANGLES} triangles of the hull out, the hull narrowing forward in, the tanks {TANK_SHIFT} m aft, '
        f'{RESTORED_TRIANGLES} put back and {int(covered.sum())} the new body covers taken out, the four lights on the roof\'s lamp trough; '
        f'{before} triangles before, {after} after.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
