#!/usr/bin/env python3
"""Writes the parts the measure of textures draws (ADR-079, D320): every part of GameData/Models/ with three images.

usage: python3 Tools/StationModels/MakeTextureMeasure.py OUT_FOLDER [--size PIXELS]

Each part's file is copied into OUT_FOLDER with three images of its own, PNG inside the .glb, made here: a base colour of
panels and their seams, an emission of lit windows, and a normal map of the seams' grooves, each PIXELS a side (1024 by
default). Every surface material but the lamp and the glow takes all three; the base colour multiplies the material's
factor, the emission's factor is 1, and the normal map's scale is 1. Each face is given TEXCOORD_0 by a box projection
along its normal, an image every TILE_METERS, and no TANGENT, so that the game makes its tangents at load as it would for
a file without them. The images are noisy in their low bits, so that they compress about as a painted image does and their
decoding costs what a real one's would. A part of the glow material alone, the Shield, takes none: a glow takes no image.

The folder is never GameData: the game is launched with --measure-textures OUT_FOLDER (GameApp/LaunchOptions.h), and the
station's own parts stay as they are. It needs no Blender and no package: Python 3.11 or later.
"""

import argparse
import json
import random
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Check import MODELS, OrderedNames  # noqa: E402
from GltfModel import POSITION_FORMAT, Document, ReadGltf  # noqa: E402

TILE_METERS = 8.0  # an image's width on a face
TEXTURED = ('hull', 'panel', 'glass', 'truss', 'accent')
FLOAT = 5126


def Png(_size, _rows):
  """An 8-bit RGB PNG of _size by _size pixels from _rows, each a row's bytes, every row filtered by none."""
  def Chunk(_kind, _body):
    return struct.pack('>I', len(_body)) + _kind + _body + struct.pack('>I', zlib.crc32(_kind + _body) & 0xFFFFFFFF)
  data = b''.join(b'\0' + row for row in _rows)
  return (b'\x89PNG\r\n\x1a\n' + Chunk(b'IHDR', struct.pack('>IIBBBBB', _size, _size, 8, 2, 0, 0, 0)) +
          Chunk(b'IDAT', zlib.compress(data, 6)) + Chunk(b'IEND', b''))


def Noisy(_row, _random, _bits):
  """_row with its every byte's low _bits bits changed at random."""
  mask = int.from_bytes(bytes([(1 << _bits) - 1]) * len(_row), 'big')
  noise = int.from_bytes(_random.randbytes(len(_row)), 'big') & mask
  return (int.from_bytes(_row, 'big') ^ noise).to_bytes(len(_row), 'big')


def Images(_size, _seed, _seam=3):
  """The part's base colour, emission and normal map, as PNG bytes, their pitch of panels made from _seed, the seams _seam
  pixels wide."""
  chance = random.Random(_seed)
  pitch = 64 + 8 * (_seed % 8)
  seam = _seam

  def Line(_x):
    return _x % pitch < seam

  panel = b''.join(bytes((120, 120, 124) if Line(x) else (204, 204, 208)) for x in range(_size))
  seamRow = bytes((120, 120, 124)) * _size
  base = [Noisy(seamRow if Line(y) else panel, chance, 4) for y in range(_size)]

  # A window a panel, lit or not by chance, in the middle third of the panel's height.
  def WindowRow(_lit):
    return b''.join(bytes((255, 200, 120)) if _lit[x // pitch] and pitch // 3 <= x % pitch < 2 * pitch // 3 else b'\0\0\0'
                    for x in range(_size))
  emission = []
  for y in range(_size):
    if y % pitch == 0:
      lit = [chance.random() < 0.6 for _ in range(_size // pitch + 1)]
      litRow = WindowRow(lit)
      dark = bytes(3 * _size)
    inside = pitch // 3 <= y % pitch < 2 * pitch // 3
    emission.append(Noisy(litRow if inside else dark, chance, 2))

  # A groove at each seam: the normal leans out of it on either side, +Y green up the image.
  def Lean(_offset):
    return 80 if 2 * _offset < seam - 1 else 176 if 2 * _offset > seam - 1 else 128
  flatRow = b''.join(bytes((Lean(x % pitch) if Line(x) else 128, 128, 255)) for x in range(_size))
  normal = []
  for y in range(_size):
    if Line(y):
      green = 176 if 2 * (y % pitch) < seam - 1 else 80 if 2 * (y % pitch) > seam - 1 else 128
      normal.append(Noisy(bytes((128, green, 255)) * _size, chance, 2))
    else:
      normal.append(Noisy(flatRow, chance, 2))
  return Png(_size, base), Png(_size, emission), Png(_size, normal)


def BoxUvs(_positions, _normals):
  """Each corner's place on the images: its position across the face's nearest axis, an image every TILE_METERS."""
  uvs = []
  for (x, y, z), normal in zip(_positions, _normals):
    ax, ay, az = (abs(value) for value in normal)
    if ax >= ay and ax >= az:
      u, v = z, y
    elif ay >= az:
      u, v = x, z
    else:
      u, v = x, y
    uvs.append((u / TILE_METERS, -v / TILE_METERS))
  return uvs


def Textured(_bytes, _size, _seed):
  """The part's .glb with its three images, its surfaces' textures and their coordinates."""
  document = Document(_bytes)
  part = ReadGltf(_bytes)
  if part.glow:
    return _bytes
  root = document.json
  binary = bytearray(document.binary)

  def Put(_data):
    binary.extend(b'\0' * (-len(binary) % 4))
    root.setdefault('bufferViews', []).append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(_data)})
    binary.extend(_data)
    return len(root['bufferViews']) - 1

  root['images'] = [{'bufferView': Put(image), 'mimeType': 'image/png'} for image in Images(_size, _seed)]
  root['samplers'] = [{'wrapS': 10497, 'wrapT': 10497}]
  root['textures'] = [{'source': at, 'sampler': 0} for at in range(3)]
  for material in root.get('materials', []):
    if material.get('name') in TEXTURED and 'baseColorFactor' in material.get('pbrMetallicRoughness', {}):
      material['pbrMetallicRoughness']['baseColorTexture'] = {'index': 0}
      material['emissiveTexture'] = {'index': 1}
      material['emissiveFactor'] = [1.0, 1.0, 1.0]
      material['normalTexture'] = {'index': 2, 'scale': 1.0}
  made = {}
  for mesh in root.get('meshes', []):
    for primitive in mesh.get('primitives', []):
      attributes = primitive['attributes']
      key = (attributes['POSITION'], attributes.get('NORMAL'))
      if key not in made:
        positions = document.Elements(document.accessors[key[0]], 'POSITION', POSITION_FORMAT)
        if key[1] is None:
          normals = [(0.0, 0.0, 1.0)] * len(positions)
        else:
          normals = document.Elements(document.accessors[key[1]], 'NORMAL', POSITION_FORMAT)
        uvs = BoxUvs(positions, normals)
        view = Put(b''.join(struct.pack('<2f', *uv) for uv in uvs))
        root['accessors'].append({'bufferView': view, 'componentType': FLOAT, 'count': len(uvs), 'type': 'VEC2'})
        made[key] = len(root['accessors']) - 1
      attributes['TEXCOORD_0'] = made[key]
      attributes.pop('TANGENT', None)
  binary.extend(b'\0' * (-len(binary) % 4))
  root['buffers'][0]['byteLength'] = len(binary)
  text = json.dumps(root, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  chunks = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + bytes(binary)
  return struct.pack('<III', 0x46546C67, 2, 12 + len(chunks)) + chunks


def Main():
  parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
  parser.add_argument('out', type=Path, help='the folder to write, never GameData')
  parser.add_argument('--size', type=int, default=1024, help='each image\'s side, in pixels, at most 2048')
  arguments = parser.parse_args()
  out = arguments.out.resolve()
  if not 1 <= arguments.size <= 2048 or arguments.size & (arguments.size - 1):
    print('error: --size is a power of 2 from 1 to 2048', file=sys.stderr)
    return 1
  if MODELS.resolve() in (out, *out.parents):
    print('error: the measure\'s parts are kept out of GameData', file=sys.stderr)
    return 1
  out.mkdir(parents=True, exist_ok=True)
  images = 0
  size = 0
  for seed, name in enumerate(OrderedNames()):
    written = Textured((MODELS / f'{name}.glb').read_bytes(), arguments.size, seed)
    part = ReadGltf(written)
    images += len(part.images)
    size += len(written)
    (out / f'{name}.glb').write_bytes(written)
  print(f'Wrote {len(OrderedNames())} parts with {images} images of {arguments.size} x {arguments.size} to {out}: {size} bytes. '
        f'Launch the game with --measure-textures "{out}".')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
