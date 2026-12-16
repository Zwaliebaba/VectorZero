#!/usr/bin/env python3
"""Writes the textured slab the game and the preview are compared on (ADR-079): Tests/NeuronClientTests/Fixtures/TexturedSlab.glb.

usage: python3 Tools/StationModels/MakeTexturedSlab.py

A box of the hull material, 24 m along x, 10 m up y and 6 m along z, with MakeTextureMeasure.py's three images at 128 x
128: panels and seams, lit windows and the seams' grooves. Each face's coordinates are a box projection, an image every
8 m, and the file gives no TANGENT, so the game makes the tangents at load. The hull's factor is its palette colour.
NeuronClientTests' MeshParityTests draws it on WARP, and Tools/ScreenPreview's textured-slab scenario draws it in the
preview; Tools/ScreenPreview/SlabGolden.py writes the preview's pictures beside it. It needs no Blender.
"""

import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from GltfModel import ReadGltf  # noqa: E402
from MakeTextureMeasure import Images  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Tests' / 'NeuronClientTests' / 'Fixtures' / 'TexturedSlab.glb'
HALF = (12.0, 5.0, 3.0)
TILE_METERS = 8.0
HULL = [0.42, 0.45, 0.5, 1.0]
PIXELS = 128


def Faces():
  """The box's six faces: four corners each, counter-clockwise seen from outside, with the face's normal."""
  faces = []
  for axis in range(3):
    for sign in (1.0, -1.0):
      u, v = [other for other in range(3) if other != axis]
      corners = []
      for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        point = [0.0, 0.0, 0.0]
        point[axis] = sign * HALF[axis]
        point[u] = a * HALF[u]
        point[v] = b * HALF[v]
        corners.append(point)
      normal = [0.0, 0.0, 0.0]
      normal[axis] = sign
      # (u, v, axis) is right-handed for axis 0 and 2 and left-handed for axis 1: wind each so that it faces outward.
      if (sign > 0) != (axis != 1):
        corners.reverse()
      faces.append((corners, normal, u, v))
  return faces


def Coordinates(_point, _u, _v):
  # Across the face along its first axis, and down the image along its second, as glTF's v runs.
  return (_point[_u] / TILE_METERS + 0.5, 0.5 - _point[_v] / TILE_METERS)


def Slab():
  positions, normals, uvs, indices = b'', b'', b'', []
  for corners, normal, u, v in Faces():
    base = len(indices) // 6 * 4
    for corner in corners:
      positions += struct.pack('<3f', *corner)
      normals += struct.pack('<3f', *normal)
      uvs += struct.pack('<2f', *Coordinates(corner, u, v))
    indices += [base, base + 1, base + 2, base, base + 2, base + 3]
  index = b''.join(struct.pack('<H', at) for at in indices)
  images = Images(PIXELS, 0)
  chunks = [positions, normals, uvs, index, *images]
  views, binary = [], b''
  for chunk in chunks:
    binary += b'\0' * (-len(binary) % 4)
    views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(chunk)})
    binary += chunk
  binary += b'\0' * (-len(binary) % 4)
  count = len(positions) // 12
  document = {
    'asset': {'version': '2.0', 'generator': 'Tools/StationModels/MakeTexturedSlab.py'},
    'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0, 'name': 'TexturedSlab'}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1, 'TEXCOORD_0': 2}, 'indices': 3, 'material': 0}]}],
    'materials': [{'name': 'hull', 'pbrMetallicRoughness': {'baseColorFactor': HULL, 'baseColorTexture': {'index': 0}},
                   'emissiveTexture': {'index': 1}, 'emissiveFactor': [1.0, 1.0, 1.0], 'normalTexture': {'index': 2, 'scale': 1.0}}],
    'textures': [{'source': at, 'sampler': 0} for at in range(3)],
    'samplers': [{'wrapS': 10497, 'wrapT': 10497}],
    'images': [{'bufferView': 4 + at, 'mimeType': 'image/png'} for at in range(3)],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': count, 'type': 'VEC3',
                   'min': [-value for value in HALF], 'max': list(HALF)},
                  {'bufferView': 1, 'componentType': 5126, 'count': count, 'type': 'VEC3'},
                  {'bufferView': 2, 'componentType': 5126, 'count': count, 'type': 'VEC2'},
                  {'bufferView': 3, 'componentType': 5123, 'count': len(indices), 'type': 'SCALAR'}],
    'bufferViews': views,
    'buffers': [{'byteLength': len(binary)}],
  }
  text = json.dumps(document, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  body = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + binary
  return struct.pack('<III', 0x46546C67, 2, 12 + len(body)) + body


def Main():
  data = Slab()
  part = ReadGltf(data)
  OUT.parent.mkdir(parents=True, exist_ok=True)
  OUT.write_bytes(data)
  print(f'Wrote {OUT.relative_to(ROOT).as_posix()}: {len(data)} bytes, {len(part.vertices)} vertices, {len(part.indices) // 3} '
        f'triangles, images {part.images}.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
