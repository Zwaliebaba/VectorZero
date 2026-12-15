#!/usr/bin/env python3
"""Tests that Check.py refuses what it says it refuses about materials, the glow's among them (C-21).

  python3 Tools/StationModels/TestCheck.py

It needs no Blender. It builds a table of two small parts in memory, as the baker lays one out, and spoils one thing at
a time: a material past the last, and a part with faces of glow and faces of another. It fails unless each spoiled
table is refused for the reason spoiled, the sound table and one with a part all of glow are accepted, and the
committed table is sound.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Check import GLOW, HEADER, INDEX, MAGIC, MATERIAL_COUNT, PART, TABLE_FILE, VERTEX, Check  # noqa: E402
from PartNames import PART_IDS  # noqa: E402


def Table(_materials):
  """Every part of PART_IDS as one triangle facing +Z, its vertices of the materials _materials gives its number."""
  parts = bytearray()
  vertices = bytearray()
  indices = bytearray()
  for number in range(len(PART_IDS)):
    corners = ((0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.0, 1.0, 0.0))
    materials = _materials.get(number, (0, 0, 0))
    parts += PART.pack(number, 3 * number, 3, 3 * number, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 0, 0)
    for corner, material in zip(corners, materials):
      vertices += VERTEX.pack(*corner, 0.0, 0.0, 1.0, material)
    for index in range(3):
      indices += INDEX.pack(index)
  return HEADER.pack(MAGIC, len(PART_IDS), 3 * len(PART_IDS), 3 * len(PART_IDS)) + bytes(parts + vertices + indices)


def Expect(_name, _wrong, _reason):
  found = any(_reason in line for line in _wrong) if _reason else not _wrong
  if not found:
    print(f'error: {_name}: expected {_reason or "no fault"!r}, got {_wrong}', file=sys.stderr)
  return found


def Main():
  field = PART_IDS['ShieldField']
  results = [
    Expect('a sound table', Check(Table({})), None),
    Expect('a part all of glow', Check(Table({field: (GLOW, GLOW, GLOW)})), None),
    Expect('a part half glow', Check(Table({field: (GLOW, GLOW, 0)})), 'some of its faces are glow and some are not'),
    Expect('a material past the last', Check(Table({0: (MATERIAL_COUNT, 0, 0)})), f'has material {MATERIAL_COUNT}'),
    Expect('the committed table', Check(TABLE_FILE.read_bytes()), None),
  ]
  if not all(results):
    return 1
  print(f'TestCheck: {len(results)} cases, each as expected.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
