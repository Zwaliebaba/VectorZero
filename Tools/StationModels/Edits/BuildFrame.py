#!/usr/bin/env python3
"""The build frame as four corner gantries with work lamps, of the models review of 18 December 2026 (its backlog's B7).

usage: python3 Tools/StationModels/Edits/BuildFrame.py --write

A record of one edit and not a generator. Of GameData/Models/BuildFrame.glb it keeps the eight post sleeves and the
sixteen node blocks, vertex for vertex, and moves each 2.8 m out along its own diagonal. Everything else goes: the
ring's beams on the four faces that look along X and Z, the mid-height ring with its arms and pads, the accent bands
round the nodes, and the welded lattice, which cannot be cut without leaving holes. In the lattice's place it writes
plain members for the four faces that remain:
- a thin post through each pair of node blocks, where the old one stood;
- a beam between the node blocks at the foot and at the head;
- two braces that cross in two layers, node block to node block;
- on one post of each gantry a dark housing with a lamp strip on its outer and its inner face.

The four open faces are 30 m wide where they were 26 m. The gantries' inner faces stand 33.7 m from the axis, clear of
the Shipyard's corner blocks, which reach 32.94 m. Every lamp strip runs up its post, so a frame stretched to its
section's height has only longer strips.

Run on the file as it was before this edit; it refuses another. It needs numpy and no Blender.
"""

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Raider import Normals, OnThePlainTile  # noqa: E402

ROOT = Path(__file__).resolve().parents[3]
PART = ROOT / 'GameData' / 'Models' / 'BuildFrame.glb'

# The frame's own figures, in metres. A corner of the old octagon, and the other end of the face that stays.
CORNER = np.array([31.4, 13.0])
TOP = 20.0
SLEEVE_TRIANGLES = 44
# How far each gantry moves out along its diagonal.
OUT = 2.8
MEMBER = 0.7
BRACE_DEPTH = 0.5
POST = 1.0 / math.sqrt(2.0)
NODE_FOOT = 2.31
NODE_HEAD = 17.69
# The housing stands between the node blocks and wraps the post and its sleeve.
HOUSING_FOOT = 5.0
HOUSING_HEAD = 15.0
HOUSING_INWARD = 0.75
HOUSING_OUTWARD = 1.45
HOUSING_WIDTH = 1.9
STRIP_WIDTH = 1.0
STRIP_PROUD = 0.08
STRIP_INSET = 0.4
LAMP = {'name': 'lamp',
        'pbrMetallicRoughness': {'baseColorFactor': [0.88, 0.652, 0.363, 1], 'metallicFactor': 0.05, 'roughnessFactor': 0.27},
        'emissiveFactor': [0.88, 0.652, 0.363]}


def Box(_from, _to, _across, _width, _depth, _without=()):
  """A box from _from to _to, _width along _across and _depth along the third direction: flat faces, four corners each.

  _without names faces to leave out: 'from', 'to', '+across', '-across', '+third', '-third'.
  """
  start = np.asarray(_from, dtype=np.float64)
  end = np.asarray(_to, dtype=np.float64)
  axis = (end - start) / np.linalg.norm(end - start)
  across = np.asarray(_across, dtype=np.float64)
  across = across - axis * float(across @ axis)
  across /= np.linalg.norm(across)
  third = np.cross(axis, across)
  u = across * (_width / 2.0)
  v = third * (_depth / 2.0)
  faces = {'+across': (across, [start + u - v, start + u + v, end + u + v, end + u - v]),
           '-across': (-across, [start - u + v, start - u - v, end - u - v, end - u + v]),
           '+third': (third, [start + u + v, start - u + v, end - u + v, end + u + v]),
           '-third': (-third, [start - u - v, start + u - v, end + u - v, end - u - v]),
           'from': (-axis, [start - u - v, start - u + v, start + u + v, start + u - v]),
           'to': (axis, [end - u - v, end + u - v, end + u + v, end - u + v])}
  positions, normals, indices = [], [], []
  for name, (normal, corners) in faces.items():
    if name in _without:
      continue
    first = len(positions)
    # Counter-clockwise seen from outside, whichever way the four corners were listed.
    if np.cross(corners[1] - corners[0], corners[2] - corners[0]) @ normal < 0.0:
      corners = corners[::-1]
    positions += corners
    normals += [normal] * 4
    indices += [first, first + 1, first + 2, first, first + 2, first + 3]
  return np.array(positions, dtype=np.float32), np.array(normals, dtype=np.float32), np.array(indices, dtype=np.uint32)


def Turned(_rows, _quarter):
  """Rows of (x, y, z) turned _quarter quarter turns about the frame's axis."""
  angle = math.pi / 2.0 * _quarter
  c, s = round(math.cos(angle)), round(math.sin(angle))
  out = np.array(_rows, dtype=np.float32)
  out[:, 0] = _rows[:, 0] * c - _rows[:, 2] * s
  out[:, 2] = _rows[:, 0] * s + _rows[:, 2] * c
  return out


def Gathered(_boxes):
  """Boxes turned to the four gantries and joined: positions, normals, indices."""
  positions, normals, indices = [], [], []
  count = 0
  for quarter in range(4):
    for position, normal, index in _boxes:
      positions.append(Turned(position, quarter))
      normals.append(Turned(normal, quarter))
      indices.append(index + count)
      count += len(position)
  return np.concatenate(positions), np.concatenate(normals), np.concatenate(indices)


def Islands(_primitive):
  """For each triangle, a number its connected island shares, by the vertices the triangles name."""
  triangles = _primitive.Triangles()
  parent = np.arange(len(_primitive.attributes['POSITION']))

  def Find(_vertex):
    while parent[_vertex] != _vertex:
      parent[_vertex] = parent[parent[_vertex]]
      _vertex = parent[_vertex]
    return _vertex

  for a, b, c in triangles:
    root = Find(a)
    parent[Find(b)] = root
    parent[Find(c)] = root
  return np.array([Find(triangle[0]) for triangle in triangles])


def Keep(_primitive, _chosen):
  _primitive.indices = _primitive.Triangles()[_chosen].reshape(-1)
  _primitive.Compact()


def MoveOut(_primitive):
  """Each vertex out along the diagonal of the quarter it stands in."""
  positions = _primitive.attributes['POSITION']
  step = OUT / math.sqrt(2.0)
  positions[:, 0] += np.sign(positions[:, 0]) * step
  positions[:, 2] += np.sign(positions[:, 2]) * step


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  document = part.document
  names = [material['name'] for material in document['materials']]
  if 'accent' not in names:
    print('BuildFrame.glb has no accent material: the edit has been made already.')
    return 1
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  before = sum(len(primitive.Triangles()) for primitive in primitives.values())

  # What stays of the file: the sleeves, which are the truss's only islands of 44 triangles, and the node blocks, which
  # are the panel's faces away from the middle height.
  truss = primitives['truss']
  islands = Islands(truss)
  sizes = dict(zip(*np.unique(islands, return_counts=True)))
  sleeves = np.array([sizes[island] == SLEEVE_TRIANGLES for island in islands])
  assert int(sleeves.sum()) == 8 * SLEEVE_TRIANGLES, 'eight post sleeves'
  Keep(truss, sleeves)
  panel = primitives['panel']
  height = Normals(panel)[1][:, 1]
  nodes = np.abs(height - TOP / 2.0) > 5.0
  assert int(nodes.sum()) == 16 * 44, 'sixteen node blocks'
  Keep(panel, nodes)
  MoveOut(truss)
  MoveOut(panel)

  # The gantry between the corner on X and the corner on Z, in the quarter where both are positive.
  step = OUT / math.sqrt(2.0)
  first = CORNER + step
  second = CORNER[::-1] + step
  outward = np.array([1.0, 0.0, 1.0]) / math.sqrt(2.0)
  up = np.array([0.0, 1.0, 0.0])

  def At(_corner, _height):
    return np.array([_corner[0], _height, _corner[1]])

  members = [Box(At(corner, 0.0), At(corner, TOP), outward, POST, POST) for corner in (first, second)]
  members += [Box(At(first, level), At(second, level), up, MEMBER, MEMBER) for level in (NODE_FOOT, NODE_HEAD)]
  # The braces cross in two layers, one outside the other, as a scaffold's do: no two faces share a plane.
  layer = outward * (BRACE_DEPTH / 2.0)
  members += [Box(At(first, NODE_FOOT) + layer, At(second, NODE_HEAD) + layer, outward, BRACE_DEPTH, MEMBER),
              Box(At(second, NODE_FOOT) - layer, At(first, NODE_HEAD) - layer, outward, BRACE_DEPTH, MEMBER)]
  position, normal, index = Gathered(members)
  count = len(truss.attributes['POSITION'])
  truss.attributes = {'POSITION': np.concatenate([truss.attributes['POSITION'], position]),
                      'NORMAL': np.concatenate([truss.attributes['NORMAL'], normal])}
  truss.indices = np.concatenate([truss.indices, index + count])

  # The lamp post is the corner on X. Its housing looks along the line from the axis through that corner.
  radial = np.array([first[0], 0.0, first[1]]) / np.linalg.norm(first)
  middle = (HOUSING_OUTWARD - HOUSING_INWARD) / 2.0
  depth = HOUSING_OUTWARD + HOUSING_INWARD
  housing = Box(At(first, HOUSING_FOOT) + radial * middle, At(first, HOUSING_HEAD) + radial * middle, radial, depth, HOUSING_WIDTH)
  position, normal, index = Gathered([housing])
  cover = Primitive(panel.material, {'POSITION': position, 'NORMAL': normal}, index)
  OnThePlainTile(cover)
  count = len(panel.attributes['POSITION'])
  panel.attributes = {name: np.concatenate([rows, cover.attributes[name]]) for name, rows in panel.attributes.items()}
  panel.indices = np.concatenate([panel.indices, cover.indices + count])

  strips = []
  for side, reach, hidden in ((1.0, HOUSING_OUTWARD, '-across'), (-1.0, HOUSING_INWARD, '+across')):
    face = radial * (side * (reach + STRIP_PROUD / 2.0))
    strips.append(Box(At(first, HOUSING_FOOT + STRIP_INSET) + face, At(first, HOUSING_HEAD - STRIP_INSET) + face, radial, STRIP_PROUD, STRIP_WIDTH,
                      _without=(hidden,)))
  position, normal, index = Gathered(strips)
  lamp = Primitive(0, {'POSITION': position, 'NORMAL': normal}, index)

  # The materials that are left, in the palette's order, and the lamp's own.
  document['materials'] = [material for material in document['materials'] if material['name'] in ('panel', 'truss')] + [LAMP]
  order = [material['name'] for material in document['materials']]
  written = {'panel': panel, 'truss': truss, 'lamp': lamp}
  for name, primitive in written.items():
    primitive.material = order.index(name)
    stored = np.cross(*(primitive.attributes['POSITION'][primitive.Triangles()[:, corner]] - primitive.attributes['POSITION'][primitive.Triangles()[:, 0]]
                        for corner in (1, 2)))
    facing = np.einsum('ij,ij->i', stored, primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'
  part.meshes[0] = [written[name] for name in order]
  part.Write(PART)

  after = sum(len(primitive.Triangles()) for primitive in written.values())
  vertices = sum(len(primitive.attributes['POSITION']) for primitive in written.values())
  print(f'BuildFrame.glb: {before} triangles before, {after} after, {vertices} vertices.')
  total = sum(float(Normals(primitive)[2].sum()) for primitive in written.values())
  for name, primitive in written.items():
    area = float(Normals(primitive)[2].sum())
    print(f'  {name}: {len(primitive.Triangles())} triangles, {area:.1f} m2, {area / total:.1%}')
  low = np.concatenate([primitive.attributes['POSITION'] for primitive in written.values()]).min(axis=0)
  high = np.concatenate([primitive.attributes['POSITION'] for primitive in written.values()]).max(axis=0)
  print(f'  box {low.round(2)} to {high.round(2)}')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
