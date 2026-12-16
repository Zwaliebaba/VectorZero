"""Builds every part in code and writes it over GameData/Models/<Part>.glb: retired on 16 December 2026 (ADR-076, ADR-077).

usage: python3 Tools/StationModels/Seed/Bake.py            build, write every OBJ file and the MTL, read them back
       python3 Tools/StationModels/Seed/Bake.py --check    build, and fail unless the committed files are what it writes

RUNNING IT WITHOUT --check OVERWRITES EVERY HAND EDIT IN GameData/Models/. The models are edited in Blender now;
this script and the part scripts beside it seeded the files once and are kept as the record of how the parts were
made. It builds the table in the old baked layout (ADR-072, "VZM1") in memory, writes it as glTF with WriteGlb.py, the
seed palette and the seed points included, and reads the files back with GltfModel.py, which must give the same table,
byte for byte.

It is a development tool under Tools/: it never ships. It needs Python 3.13 and bpy, as requirements.txt pins it.
"""

import argparse
import math
import struct
import sys
import time

import bpy

from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from Kit import BLENDER_VERSION  # noqa: E402
from GltfModel import BUDGET_BYTES, BUDGET_VERTICES, ReadGltf, TableBytes  # noqa: E402
from PartNames import PART_IDS  # noqa: E402
from Parts import Builders  # noqa: E402
from WriteGlb import MODELS, ROOT, GlbBytes, Write  # noqa: E402

HEADER = struct.Struct('<4sIII')
PART = struct.Struct('<IIIi3f3fII')
VERTEX = struct.Struct('<3f3fI')
INDEX = struct.Struct('<I')

MAGIC = b'VZM1'

# A normal is rounded to this step and made unit again, so that a last bit of Blender's does not reach the bytes.
NORMAL_STEP = 1.0e-4


def Triangles(_builder):
  """A built part as a list of triangles, each three (position, normal, material) corners."""
  mesh = bpy.data.meshes.new('part')
  bm = _builder.Finish()
  bm.to_mesh(mesh)
  bm.free()
  normals = mesh.corner_normals
  triangles = []
  for polygon in mesh.polygons:
    corners = []
    for loop in polygon.loop_indices:
      position = tuple(struct.unpack('<3f', struct.pack('<3f', *mesh.vertices[mesh.loops[loop].vertex_index].co)))
      rounded = [round(value / NORMAL_STEP) * NORMAL_STEP for value in normals[loop].vector]
      length = math.sqrt(sum(value * value for value in rounded))
      normal = tuple(struct.unpack('<3f', struct.pack('<3f', *[value / length for value in rounded])))
      corners.append((position, normal, polygon.material_index))
    triangles.append(corners)
  bpy.data.meshes.remove(mesh)
  return triangles


def BuildTable():
  """The table's bytes, a line of figures for each part, and each part's (name, vertices, indices)."""
  built = []
  parts = []
  vertices = []
  indices = []
  figures = []
  for name, number, build in Builders():
    seen = {}
    partVertices = []
    partIndices = []
    for triangle in Triangles(build()):
      for corner in triangle:
        if corner not in seen:
          seen[corner] = len(partVertices)
          partVertices.append(corner)
        partIndices.append(seen[corner])
    low = [min(vertex[0][axis] for vertex in partVertices) for axis in range(3)]
    high = [max(vertex[0][axis] for vertex in partVertices) for axis in range(3)]
    parts.append(PART.pack(number, len(indices), len(partIndices), len(vertices), *low, *high, 0, 0))
    figures.append((name, len(partVertices), len(partIndices) // 3, low, high))
    built.append((name, partVertices, partIndices))
    vertices += partVertices
    indices += partIndices
  table = bytearray(HEADER.pack(MAGIC, len(parts), len(vertices), len(indices)))
  for part in parts:
    table += part
  for position, normal, material in vertices:
    table += VERTEX.pack(*position, *normal, material)
  for index in indices:
    table += INDEX.pack(index)
  return bytes(table), figures, built


def Main():
  parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
  parser.add_argument('--check', action='store_true', help='write nothing; fail unless the committed files match')
  arguments = parser.parse_args()

  started = time.perf_counter()
  table, figures, partsBuilt = BuildTable()
  built = time.perf_counter() - started

  print(f'{"part":<12} {"vertices":>8} {"triangles":>9}  bounds, m')
  for name, vertexCount, triangleCount, low, high in figures:
    extent = ' x '.join(f'{high[axis] - low[axis]:.1f}' for axis in range(3))
    print(f'{name:<12} {vertexCount:>8} {triangleCount:>9}  {extent}')
  vertexTotal = sum(figure[1] for figure in figures)
  print(f'{len(figures)} parts, {vertexTotal} of {BUDGET_VERTICES} vertices, {sum(figure[2] for figure in figures)} '
        f'triangles, {len(table)} of {BUDGET_BYTES} bytes, built in {built:.1f} s with Blender {BLENDER_VERSION}')

  wrong = []
  if arguments.check:
    for name, vertices, indices in partsBuilt:
      path = MODELS / f'{name}.glb'
      if not path.is_file() or path.read_bytes() != GlbBytes(name, vertices, indices):
        wrong.append(f'{path.relative_to(ROOT).as_posix()} is not what the scripts write')
  else:
    Write(partsBuilt)
  # What is on the disk, read back as the game reads it, is the table the scripts built.
  if not wrong:
    parts = [(number, ReadGltf((MODELS / f'{name}.glb').read_bytes()))
             for name, number in sorted(PART_IDS.items(), key=lambda item: item[1])]
    if TableBytes(parts) != table:
      wrong.append('the files do not read back as the table the scripts built')
  for line in wrong[:40]:
    print(f'error: {line}', file=sys.stderr)
  if wrong:
    return 1
  print('The files read back as the table, byte for byte.' if not arguments.check
        else 'The committed files are what the scripts write, and read back as their table byte for byte.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
