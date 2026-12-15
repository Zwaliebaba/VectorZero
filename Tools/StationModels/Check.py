"""Checks the committed table as the game will read it, and that the header's enum names its parts.

usage: python3 Tools/StationModels/Check.py

It reads NeuronClient/Model/StationParts.bin and NeuronClient/StationParts.h and nothing else, and fails on a
table that is not sound: counts, bounds, unit normals, indices in range, winding, a part half glow, and the
budget. It does not build the parts, so it does not need Blender: only Python 3.11 or later. Whether the
committed table is what the scripts bake is Bake.py --check's question, and that one needs Blender.
"""

import math
import re
import struct
import sys
from pathlib import Path

from PartNames import PART_IDS

ROOT = Path(__file__).resolve().parents[2]
TABLE_FILE = ROOT / 'NeuronClient' / 'Model' / 'StationParts.bin'
HEADER_FILE = ROOT / 'NeuronClient' / 'StationParts.h'

MAGIC = b'VZM1'
HEADER = struct.Struct('<4sIII')
PART = struct.Struct('<IIIi3f3fII')
VERTEX = struct.Struct('<3f3fI')
INDEX = struct.Struct('<I')
MATERIAL_COUNT = 7
# The glow is light, never a solid (C-21): a part is all glow or has none, so the game draws it by its own pipeline.
GLOW = 6

BUDGET_VERTICES = 100_000
BUDGET_BYTES = 3_000_000
UNIT_TOLERANCE = 1.0e-5


def Check(_table):
  """Reads a table back as the game will and returns what is wrong with it: nothing, if it is sound."""
  wrong = []
  magic, partCount, vertexCount, indexCount = HEADER.unpack_from(_table, 0)
  if magic != MAGIC:
    return [f'the magic is {magic!r}']
  size = HEADER.size + partCount * PART.size + vertexCount * VERTEX.size + indexCount * INDEX.size
  if size != len(_table):
    return [f'the counts ask for {size} bytes and the file has {len(_table)}']
  if vertexCount > BUDGET_VERTICES:
    wrong.append(f'{vertexCount} vertices are over the budget of {BUDGET_VERTICES}')
  if len(_table) > BUDGET_BYTES:
    wrong.append(f'{len(_table)} bytes are over the budget of {BUDGET_BYTES}')
  if partCount != len(PART_IDS):
    wrong.append(f'{partCount} parts, and the enum has {len(PART_IDS)}')
  vertexBase = HEADER.size + partCount * PART.size
  indexBase = vertexBase + vertexCount * VERTEX.size
  vertices = [VERTEX.unpack_from(_table, vertexBase + VERTEX.size * at) for at in range(vertexCount)]
  indices = [INDEX.unpack_from(_table, indexBase + INDEX.size * at)[0] for at in range(indexCount)]
  for at, vertex in enumerate(vertices):
    if not all(math.isfinite(value) for value in vertex[:6]):
      wrong.append(f'vertex {at} is not finite')
    elif abs(math.sqrt(sum(value * value for value in vertex[3:6])) - 1.0) > UNIT_TOLERANCE:
      wrong.append(f'vertex {at} has a normal that is not unit length')
    if vertex[6] >= MATERIAL_COUNT:
      wrong.append(f'vertex {at} has material {vertex[6]}')
  names = {number: name for name, number in PART_IDS.items()}
  nextIndex = 0
  nextVertex = 0
  seen = set()
  for at in range(partCount):
    record = PART.unpack_from(_table, HEADER.size + PART.size * at)
    partId, firstIndex, count, baseVertex = record[:4]
    low, high, reserved = record[4:7], record[7:10], record[10:]
    name = names.get(partId, f'part {partId}')
    if partId not in names or partId in seen:
      wrong.append(f'{name}: an id that is unknown or used twice')
    seen.add(partId)
    if reserved != (0, 0):
      wrong.append(f'{name}: the reserved words are not zero')
    if count == 0 or count % 3:
      wrong.append(f'{name}: {count} indices are not a whole number of triangles')
      continue
    if firstIndex != nextIndex or baseVertex != nextVertex or firstIndex + count > indexCount:
      wrong.append(f'{name}: its indices or its vertices do not follow the part before it')
      continue
    own = indices[firstIndex:firstIndex + count]
    used = max(own) + 1
    if baseVertex + used > vertexCount:
      wrong.append(f'{name}: an index is out of range')
      continue
    if sorted(set(own)) != list(range(used)):
      wrong.append(f'{name}: a vertex no triangle uses')
    if len({vertices[baseVertex + index][6] == GLOW for index in range(used)}) > 1:
      wrong.append(f'{name}: some of its faces are glow and some are not')
    positions = [vertices[baseVertex + index][:3] for index in range(used)]
    for axis in range(3):
      if min(point[axis] for point in positions) != low[axis] or max(point[axis] for point in positions) != high[axis]:
        wrong.append(f'{name}: its bounds are not its vertices\' on axis {axis}')
    for triangle in range(0, count, 3):
      a, b, c = (vertices[baseVertex + index] for index in own[triangle:triangle + 3])
      u = [b[axis] - a[axis] for axis in range(3)]
      v = [c[axis] - a[axis] for axis in range(3)]
      cross = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
      if cross == (0.0, 0.0, 0.0):
        wrong.append(f'{name}: triangle {triangle // 3} has no area')
      elif sum(cross[axis] * (a[3 + axis] + b[3 + axis] + c[3 + axis]) for axis in range(3)) <= 0.0:
        wrong.append(f'{name}: triangle {triangle // 3} is wound against its normals')
    nextIndex = firstIndex + count
    nextVertex = baseVertex + used
  if nextIndex != indexCount or nextVertex != vertexCount:
    wrong.append('the parts do not use every index and every vertex')
  return wrong


def CheckHeader(_text):
  """What is wrong with StationParts.h: nothing, if its enum is PART_IDS, name for name and number for number."""
  body = re.search(r'enum class StationPart : std::uint32_t\s*\{(.*?)\};', _text, re.DOTALL)
  if body is None:
    return ['StationParts.h has no enum class StationPart : std::uint32_t']
  found = {name: int(number) for name, number in re.findall(r'^\s*(\w+) = (\d+),?', body.group(1), re.MULTILINE)}
  if found != PART_IDS:
    return [f'StationParts.h and PartNames.py disagree about: {sorted(set(found.items()) ^ set(PART_IDS.items()))}']
  return []


def Main():
  wrong = []
  for path in (TABLE_FILE, HEADER_FILE):
    if not path.is_file():
      wrong.append(f'{path.relative_to(ROOT).as_posix()} is missing')
  if not wrong:
    table = TABLE_FILE.read_bytes()
    wrong = Check(table) + CheckHeader(HEADER_FILE.read_text(encoding='utf-8'))
  for line in wrong[:40]:
    print(f'error: {line}', file=sys.stderr)
  if wrong:
    return 1
  _, partCount, vertexCount, indexCount = HEADER.unpack_from(table, 0)
  print(f'StationParts.bin is sound: {partCount} parts, {vertexCount} of {BUDGET_VERTICES} vertices, '
        f'{indexCount // 3} triangles, {len(table)} of {BUDGET_BYTES} bytes; StationParts.h names its parts.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
