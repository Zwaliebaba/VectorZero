#!/usr/bin/env python3
"""Tests that Check.py and ObjModel.py read and refuse what they say they do, as the game's loader does (ADR-076).

  python3 Tools/StationModels/TestCheck.py

It needs no Blender. Each case is a small OBJ text in memory, read under the loader's rules: the forms of a face,
negative indices, a concave polygon, shared corners, flat normals, each fault with its line, the glow rule, the budget
and the header. NeuronClientTests' ObjModelTests holds the C++ loader to the same cases. It fails unless each case is
as expected and the committed files read clean.
"""

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Check import MODELS, CheckHeader, CheckMaterials, OrderedNames, ReadParts  # noqa: E402
from ObjModel import BUDGET_VERTICES, GLOW, ObjFault, ObjPart, CheckBudget, ReadObj  # noqa: E402

SQUARE = 'v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvn 0 0 1\nvt 0 0\n'
# An L of six corners in the plane z = 0, counter-clockwise from +Z: concave at (1, 1).
ELL = 'usemtl hull\nv 0 0 0\nv 2 0 0\nv 2 1 0\nv 1 1 0\nv 1 2 0\nv 0 2 0\nf 1 2 3 4 5 6\n'

g_failures = []


def Expect(_name, _condition, _detail=''):
  if not _condition:
    g_failures.append(f'{_name}: {_detail}')


def Fault(_text):
  try:
    ReadObj(_text)
  except ObjFault as fault:
    return fault
  return None


def ExpectFault(_name, _text, _line, _words):
  fault = Fault(_text)
  Expect(_name, fault is not None and fault.line == _line and _words in fault.message, f'got {fault}')


def Area(_part):
  total = 0.0
  for at in range(0, len(_part.indices), 3):
    a, b, c = (_part.vertices[index][0] for index in _part.indices[at:at + 3])
    u = [b[k] - a[k] for k in range(3)]
    v = [c[k] - a[k] for k in range(3)]
    total += 0.5 * (u[0] * v[1] - u[1] * v[0])
  return total


def Main():
  # Every form of a corner reads, and the comment, vt, o, g, s, mtllib and l are passed over.
  forms = ('# a comment\nmtllib Materials.mtl\no Square\ng side\ns 1\nl 1 2\nusemtl panel\n' + SQUARE +
           'f 1 2 3\nf 1/1 3/1 4/1\nf 1//1 2//1 3//1 # after\nf 1/1/1 3/1/1 4/1/1\nfoo bar\n')
  part = ReadObj(forms)
  Expect('every form', len(part.indices) == 12 and part.dropped == 0, f'{len(part.indices)} indices')
  Expect('every form: material', all(vertex[2] == 1 for vertex in part.vertices))
  # A flat normal from the plane and the vn given are the same here, so the corners are shared: 4 vertices.
  Expect('every form: shared corners', len(part.vertices) == 4, f'{len(part.vertices)} vertices')

  negative = ReadObj('usemtl hull\n' + SQUARE + 'f -4//-1 -3//-1 -2//-1\nf -4//1 -2//1 -1//1\n')
  positive = ReadObj('usemtl hull\n' + SQUARE + 'f 1//1 2//1 3//1\nf 1//1 3//1 4//1\n')
  Expect('negative indices', negative.vertices == positive.vertices and negative.indices == positive.indices)

  quad = ReadObj('usemtl hull\n' + SQUARE + 'f 1 2 3 4\n')
  Expect('a quad is a fan', quad.indices == [0, 1, 2, 0, 2, 3], f'{quad.indices}')

  ell = ReadObj(ELL)
  Expect('concave: four triangles', len(ell.indices) == 12, f'{len(ell.indices)}')
  Expect('concave: its area', math.isclose(Area(ell), 3.0), f'{Area(ell)}')
  Expect('concave: wound as the polygon', all(vertex[1] == (0.0, 0.0, 1.0) for vertex in ell.vertices))
  # The same L turned to face -X, in the plane x = 0: it is clipped in its own plane.
  turned = ReadObj('usemtl hull\nv 0 0 0\nv 0 0 2\nv 0 1 2\nv 0 1 1\nv 0 2 1\nv 0 2 0\nf 1 2 3 4 5 6\n')
  Expect('concave, turned', len(turned.indices) == 12 and all(vertex[1] == (-1.0, 0.0, 0.0) for vertex in turned.vertices))

  shared = ReadObj('usemtl hull\n' + SQUARE + 'vn 0 0 -1\nf 1//1 2//1 3//1\nf 1//1 3//1 4//1\nf 1//2 3//2 2//2\n'
                   'usemtl truss\nf 1//1 3//1 4//1\n')
  Expect('dedup: by position, normal and material', len(shared.vertices) == 4 + 3 + 3, f'{len(shared.vertices)}')
  Expect('dedup: in the order first used', shared.indices[:6] == [0, 1, 2, 0, 2, 3], f'{shared.indices[:6]}')

  flat = ReadObj('usemtl hull\nv 0 0 0\nv 0 0 -1\nv 0 1 0\nf 1 2 3\n')
  Expect('flat normal', all(vertex[1] == (1.0, 0.0, 0.0) for vertex in flat.vertices), f'{flat.vertices}')
  long = ReadObj('usemtl hull\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvn 0 0 2\nf 1//1 2//1 3//1\n')
  Expect('a long normal made unit', all(vertex[1] == (0.0, 0.0, 1.0) for vertex in long.vertices))

  dropped = ReadObj('usemtl hull\n' + SQUARE + 'v 2 0 0\nf 1 2 3\nf 1 2 5\nf 1 1 2\n')
  Expect('zero area dropped', len(dropped.indices) == 3 and dropped.dropped == 2, f'{dropped.dropped}')

  ExpectFault('an unknown material', 'usemtl hull.001\n' + SQUARE + 'f 1 2 3\n', 1, 'hull.001')
  ExpectFault('a face before usemtl', SQUARE + 'f 1 2 3\n', 7, 'before any usemtl')
  ExpectFault('an index past the end', 'usemtl hull\n' + SQUARE + 'f 1 2 5\n', 8, 'vertex 5')
  ExpectFault('index 0', 'usemtl hull\n' + SQUARE + 'f 0 1 2\n', 8, 'vertex 0')
  ExpectFault('a negative index past the start', 'usemtl hull\n' + SQUARE + 'f -5 1 2\n', 8, 'vertex -5')
  ExpectFault('a normal past the end', 'usemtl hull\n' + SQUARE + 'f 1//2 2//2 3//2\n', 8, 'normal 2')
  ExpectFault('a zero normal', 'usemtl hull\nvn 0 0 0\n', 2, 'zero length')
  ExpectFault('not a number', 'usemtl hull\nv 0 x 0\n', 2, '"x"')
  ExpectFault('not finite', 'usemtl hull\nv 0 1e39 0\n', 2, 'not finite')
  ExpectFault('nan', 'usemtl hull\nvn nan 0 1\n', 2, 'not finite')
  ExpectFault('two corners', 'usemtl hull\n' + SQUARE + 'f 1 2\n', 8, 'three corners')
  ExpectFault('normals at some corners', 'usemtl hull\n' + SQUARE + 'f 1//1 2 3\n', 8, 'some corners')
  ExpectFault('no faces', 'usemtl hull\n' + SQUARE, 0, 'no faces')
  ExpectFault('only faces of no area', 'usemtl hull\n' + SQUARE + 'f 1 1 2\n', 0, 'no faces')

  allGlow = ReadObj('usemtl glow\n' + SQUARE + 'f 1 2 3\n')
  Expect('a part all glow', allGlow.glow and all(vertex[2] == GLOW for vertex in allGlow.vertices))
  Expect('a part with no glow', not ReadObj('usemtl lamp\n' + SQUARE + 'f 1 2 3\n').glow)
  ExpectFault('a part half glow', 'usemtl glow\n' + SQUARE + 'f 1 2 3\nusemtl hull\nf 1 3 4\n', 10, 'glow and some are not')

  big = ObjPart()
  big.vertices = [((0.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0)] * (BUDGET_VERTICES // 2 + 1)
  Expect('within the budget', not CheckBudget([('A', big)]))
  over = CheckBudget([('A', big), ('B', big)])
  Expect('over the budget', len(over) == 1 and over[0].startswith('B.obj') and 'vertices' in over[0], f'{over}')
  heavy = ObjPart()
  heavy.indices = [0] * 750_000
  over = CheckBudget([('A', heavy)])
  Expect('over the bytes', len(over) == 1 and 'bytes' in over[0], f'{over}')

  names = OrderedNames()
  header = ('enum class StationPart : std::uint32_t\n{\n' + ''.join(f'  {name} = {at},\n' for at, name in enumerate(names)) +
            f'}};\ninline constexpr std::uint32_t STATION_PART_COUNT = {len(names)};\n'
            'STATION_PART_NAMES = {' + ', '.join(f'"{name}"' for name in names) + '};\n')
  Expect('the header', not CheckHeader(header), f'{CheckHeader(header)}')
  Expect('a header with a name out of order', CheckHeader(header.replace('"Keel", "DepotTier"', '"DepotTier", "Keel"')))
  Expect('a header with a number changed', CheckHeader(header.replace('Keel = 0', 'Keel = 30')))
  Expect('the materials', not CheckMaterials(''.join(f'newmtl {name}\n' for name in
                                                      ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent', 'glow'))))
  Expect('a material missing', CheckMaterials('newmtl hull\n'))

  parts, wrong = ReadParts(MODELS)
  Expect('the committed files', not wrong and len(parts) == len(names), f'{wrong}')

  for failure in g_failures:
    print(f'error: {failure}', file=sys.stderr)
  if g_failures:
    return 1
  print('TestCheck: every case as expected.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
