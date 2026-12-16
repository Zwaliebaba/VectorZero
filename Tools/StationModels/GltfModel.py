"""Reads the parts' glTF binary files under the loader's rules, in plain Python: NeuronClient/GltfModel.cpp's mirror.

The game reads GameData/Models/<Part>.glb at startup (ADR-077). This module applies the same rules to the same bytes,
in the same order, so that Check.py can say on Linux, without Blender and without building the game, whether every
file reads clean, and so that the two give the same table: the same vertices in the same order, the same indices, the
same bounds, the same colours and the same attach points, to the bit. It imports only the standard library.

  Container  GLB version 2: a JSON chunk, and one BIN chunk that buffer 0 is; a buffer with a uri is a fault.
  Scene      the default scene's node tree, each node by TRS or a matrix; every mesh node's triangles in the part's
             space, normals by the inverse transpose, made unit; a node that mirrors reverses its triangles' winding.
  Meshes     primitives of mode 4; POSITION float32 VEC3; NORMAL float32 VEC3, or the flat normal; indices u8, u16 or
             u32, or none; byteStride and byteOffset. Every primitive names a material.
  Materials  the name is one of the seven. A surface's colour is its baseColorFactor RGB, linear; the lamp's is
             emissiveFactor times KHR_materials_emissive_strength when that is not black, each channel at most 1. The
             glow's colour is never read: the game keeps the Shield's own (GameApp/ShieldGlow.h).
  Attach     a named node with no mesh, camera or light is an attach point: its position in the part's space, and its
             forward, its -Z, as a unit direction.
  Lights     KHR_lights_punctual's point and spot lights on the scene's nodes (ADR-078): type, colour (0 to 1 a channel),
             intensity in candela (no less than 0), range (above 0) where given, a spot's cone (0 <= inner < outer <=
             pi/2), the node's origin in the part's space and a spot's axis, its -Z, as a unit direction.
  Faults     sparse accessors; Draco; any extensionsRequired; a mode other than 4; a buffer with a uri; a colour that
             only a texture gives; a directional light, or a light outside those rules; and C-28's: a material outside
             the seven, a part with no faces, a part half glow.
  Ignored    textures, UVs, tangents, skins, animations and cameras.
  Corners    that share a position, a normal and a material are one vertex, in the order first used; a triangle whose
             cross product is no longer than 1e-9 m^2 is dropped and counted.
"""

import hashlib
import json
import math
import struct
import zlib

MATERIAL_NAMES = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent', 'glow')
SURFACE_COUNT = 6
LAMP = MATERIAL_NAMES.index('lamp')
GLOW = MATERIAL_NAMES.index('glow')
BUDGET_VERTICES = 100_000
BUDGET_BYTES = 6_500_000  # 100,000 vertices at 52 bytes and 3 indices a vertex, with 26 parts and the header: 6,401,264 (ADR-079)
UNIT_TOLERANCE = 1.0e-5
DEGENERATE_CROSS_SQUARED = 1.0e-18
# Two parts give a material one colour when every channel agrees within this.
PALETTE_TOLERANCE = 1.0e-3

HEADER_BYTES = 16
PART_BYTES = 48
VERTEX_BYTES = 52  # the vertex buffer's, with a texture's coordinates and tangent (ADR-079)
BAKED_VERTEX_BYTES = 28  # the old baked layout's, which the proof of C-29's seed lays out
SLOT_NAMES = ('base colour', 'emission', 'normal map')
IMAGE_MOST_PIXELS = 2048
INDEX_BYTES = 4

GLB_MAGIC = 0x46546C67
JSON_CHUNK = 0x4E4F534A
BIN_CHUNK = 0x004E4942
FLOAT = 5126
INDEX_TYPES = {5121: ('<B', 1), 5123: ('<H', 2), 5125: ('<I', 4)}
COMPONENTS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT2': 4, 'MAT3': 9, 'MAT4': 16}
COMPONENT_BYTES = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}
IDENTITY = (1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0)


class GltfFault(Exception):
  """A file the loader refuses: where in it, a JSON path or a part of the container ('' for the part as a whole), and why."""

  def __init__(self, _where, _message):
    super().__init__(f'{_where}: {_message}' if _where else _message)
    self.where = _where
    self.message = _message


class GltfPart:
  """One part as the loader reads it."""

  def __init__(self):
    self.vertices = []  # (position, normal, material)
    self.indices = []
    self.low = (0.0, 0.0, 0.0)
    self.high = (0.0, 0.0, 0.0)
    self.dropped = 0
    self.glow = False
    self.colors = {}  # material number: (r, g, b), the surfaces it uses
    self.attaches = {}  # name: (position, forward)
    self.lights = []  # GltfLight, in the order the node tree reaches them
    self.uvs = []  # each vertex's TEXCOORD_0, (0, 0) where it has none
    self.textures = {}  # (material number, slot number): (image index, (wrapS, wrapT)), as ModelMaterialLook's
    self.images = []  # (width, height) of each image read, in the order first read
    self.imageDigests = []  # each image's PNG bytes' SHA-256, by which the table holds an image the parts share once
    self.emission = {}  # material number: its emission's factor times its strength, where it has an emission image
    self.normalScale = {}  # material number: its normal map's scale, where it has one


QUARTER_TURN = math.pi / 2


class GltfLight:
  """A light a part carries, in its own space, as the loader reads it (ModelLight)."""

  def __init__(self):
    self.kind = 'point'
    self.color = (1.0, 1.0, 1.0)
    self.intensity = 1.0  # candela
    self.range = None
    self.inner = 0.0
    self.outer = F32(QUARTER_TURN / 2)
    self.position = (0.0, 0.0, 0.0)
    self.direction = (0.0, 0.0, -1.0)
    self.name = None


def _Number(_value):
  return isinstance(_value, (int, float)) and not isinstance(_value, bool) and math.isfinite(_value)


def ReadLights(_json):
  """The lights the file defines (KHR_lights_punctual), before any node places one."""
  punctual = _json.get('extensions', {}).get('KHR_lights_punctual')
  if punctual is None:
    return []
  base = 'extensions.KHR_lights_punctual.lights'
  lights = punctual.get('lights') if isinstance(punctual, dict) else None
  if not isinstance(lights, list) or not all(isinstance(light, dict) for light in lights):
    raise GltfFault(base, 'not an array of objects')
  read = []
  for at, light in enumerate(lights):
    where = f'{base}[{at}]'
    one = GltfLight()
    kind = light.get('type')
    if not isinstance(kind, str):
      raise GltfFault(f'{where}.type', 'a light names no type')
    if kind == 'directional':
      raise GltfFault(f'{where}.type', "a directional light: a part's light is a point or a spot, and the star is the scene's own")
    if kind not in ('point', 'spot'):
      raise GltfFault(f'{where}.type', f'{kind!r} is no light this reader knows')
    one.kind = kind
    if 'color' in light:
      color = light['color']
      if not isinstance(color, list) or len(color) != 3 or not all(_Number(value) and 0.0 <= value <= 1.0 for value in color):
        raise GltfFault(f'{where}.color', 'not three numbers from 0 to 1')
      one.color = tuple(F32(value) for value in color)
    if 'intensity' in light:
      intensity = light['intensity']
      if not _Number(intensity) or intensity < 0.0:
        raise GltfFault(f'{where}.intensity', f"{intensity!r}: a light's intensity is a number of candela, no less than 0")
      one.intensity = F32(intensity)
    if 'range' in light:
      reach = light['range']
      if not _Number(reach) or reach <= 0.0:
        raise GltfFault(f'{where}.range', f"{reach!r}: a light's range is a number of metres above 0")
      one.range = F32(reach)
    if kind == 'spot':
      spot = light.get('spot')
      if not isinstance(spot, dict):
        raise GltfFault(f'{where}.spot', 'a spot light has no cone')
      inner, outer = 0.0, QUARTER_TURN / 2
      for key in ('innerConeAngle', 'outerConeAngle'):
        if key in spot and not _Number(spot[key]):
          raise GltfFault(f'{where}.spot.{key}', 'not a number')
      inner = spot.get('innerConeAngle', inner)
      outer = spot.get('outerConeAngle', outer)
      if inner < 0.0 or inner >= outer or outer > QUARTER_TURN:
        raise GltfFault(f'{where}.spot', f'a cone from {inner} to {outer} radians: 0 <= inner < outer <= pi/2')
      one.inner, one.outer = F32(inner), F32(outer)
    read.append(one)
  return read


def F32(_value):
  return struct.unpack('<f', struct.pack('<f', _value))[0]


# ── Matrices, column-major as glTF writes them: element (row r, column c) at 4c + r ────────────────────────────────────


def Multiply(_a, _b):
  return tuple(sum(_a[4 * k + r] * _b[4 * c + k] for k in range(4)) for c in range(4) for r in range(4))


def FromTrs(_node, _where):
  t = _node.get('translation', [0.0, 0.0, 0.0])
  q = _node.get('rotation', [0.0, 0.0, 0.0, 1.0])
  s = _node.get('scale', [1.0, 1.0, 1.0])
  if not (_Numbers(t, 3) and _Numbers(q, 4) and _Numbers(s, 3)):
    raise GltfFault(_where, 'translation, rotation and scale are three, four and three numbers')
  x, y, z, w = (float(value) for value in q)
  rotation = (1.0 - 2.0 * (y * y + z * z), 2.0 * (x * y + z * w), 2.0 * (x * z - y * w),
              2.0 * (x * y - z * w), 1.0 - 2.0 * (x * x + z * z), 2.0 * (y * z + x * w),
              2.0 * (x * z + y * w), 2.0 * (y * z - x * w), 1.0 - 2.0 * (x * x + y * y))
  m = [0.0] * 16
  for c in range(3):
    for r in range(3):
      m[4 * c + r] = rotation[3 * c + r] * float(s[c])
  m[12], m[13], m[14], m[15] = float(t[0]), float(t[1]), float(t[2]), 1.0
  return tuple(m)


def _Numbers(_value, _count):
  return (isinstance(_value, list) and len(_value) == _count and
          all(isinstance(item, (int, float)) and not isinstance(item, bool) for item in _value))


def LocalMatrix(_node, _where):
  if 'matrix' in _node:
    if not _Numbers(_node['matrix'], 16):
      raise GltfFault(f'{_where}.matrix', 'a matrix is sixteen numbers')
    return tuple(float(value) for value in _node['matrix'])
  if 'translation' in _node or 'rotation' in _node or 'scale' in _node:
    return FromTrs(_node, _where)
  return IDENTITY


def Cofactors(_m):
  """The upper 3x3's cofactor matrix, row-major, and its determinant: the inverse transpose is the cofactors / det."""
  a = [[_m[4 * c + r] for c in range(3)] for r in range(3)]
  cof = [[0.0] * 3 for _ in range(3)]
  for r in range(3):
    for c in range(3):
      r1, r2 = (r + 1) % 3, (r + 2) % 3
      c1, c2 = (c + 1) % 3, (c + 2) % 3
      cof[r][c] = a[r1][c1] * a[r2][c2] - a[r1][c2] * a[r2][c1]
  det = a[0][0] * cof[0][0] + a[0][1] * cof[0][1] + a[0][2] * cof[0][2]
  return cof, det


# ── The container and the accessors ───────────────────────────────────────────────────────────────────────────────


def ReadContainer(_bytes):
  """The GLB's JSON, parsed, and its BIN chunk."""
  if len(_bytes) < 12:
    raise GltfFault('the container', 'shorter than a GLB header')
  magic, version, length = struct.unpack_from('<III', _bytes, 0)
  if magic != GLB_MAGIC:
    raise GltfFault('the container', 'not a GLB file: no "glTF" magic')
  if version != 2:
    raise GltfFault('the container', f'GLB version {version}; only 2 is read')
  if length != len(_bytes):
    raise GltfFault('the container', f'the header says {length} bytes and the file has {len(_bytes)}')
  offset = 12
  document = None
  binary = None
  while offset < length:
    if offset + 8 > length:
      raise GltfFault('the container', 'a chunk header runs past the end')
    size, kind = struct.unpack_from('<II', _bytes, offset)
    start = offset + 8
    if start + size > length:
      raise GltfFault('the container', 'a chunk runs past the end')
    if document is None:
      if kind != JSON_CHUNK:
        raise GltfFault('the container', 'the first chunk is not JSON')
      try:
        document = json.loads(_bytes[start:start + size].decode('utf-8'))
      except (UnicodeDecodeError, ValueError) as error:
        raise GltfFault('the JSON chunk', f'not JSON: {error}') from None
    elif kind == BIN_CHUNK and binary is None:
      binary = _bytes[start:start + size]
    offset = start + size
  if document is None:
    raise GltfFault('the container', 'no JSON chunk')
  if not isinstance(document, dict):
    raise GltfFault('the JSON chunk', 'not an object')
  return document, binary


def _Array(_document, _key):
  value = _document.get(_key, [])
  if not isinstance(value, list) or not all(isinstance(item, dict) for item in value):
    raise GltfFault(_key, 'not an array of objects')
  return value


def _Index(_value, _count, _where):
  if not isinstance(_value, int) or isinstance(_value, bool) or _value < 0 or _value >= _count:
    raise GltfFault(_where, f'{_value!r} names none of the {_count} there are')
  return _value


class Document:
  def __init__(self, _bytes):
    self.json, binary = ReadContainer(_bytes)
    if self.json.get('extensionsRequired'):
      raise GltfFault('extensionsRequired', f'{self.json["extensionsRequired"]!r}: no extension is supported')
    self.buffers = _Array(self.json, 'buffers')
    self.views = _Array(self.json, 'bufferViews')
    self.accessors = _Array(self.json, 'accessors')
    self.meshes = _Array(self.json, 'meshes')
    self.materials = _Array(self.json, 'materials')
    self.nodes = _Array(self.json, 'nodes')
    self.scenes = _Array(self.json, 'scenes')
    self.textures = _Array(self.json, 'textures')
    self.images = _Array(self.json, 'images')
    self.samplers = _Array(self.json, 'samplers')
    for at, buffer in enumerate(self.buffers):
      if 'uri' in buffer:
        raise GltfFault(f'buffers[{at}].uri', 'an external buffer: a part is one .glb, its data in its BIN chunk')
      if at > 0:
        raise GltfFault(f'buffers[{at}]', 'a GLB has one BIN chunk, which is buffer 0')
      if binary is None or not isinstance(buffer.get('byteLength'), int) or buffer['byteLength'] > len(binary):
        raise GltfFault(f'buffers[{at}].byteLength', 'more than the BIN chunk holds')
    self.binary = binary or b''

  def Elements(self, _accessor, _where, _formats):
    """The accessor's elements as tuples, read by one of _formats {(componentType, type): (struct code, count)}."""
    if 'sparse' in _accessor:
      raise GltfFault(f'{_where}.sparse', 'a sparse accessor')
    key = (_accessor.get('componentType'), _accessor.get('type'))
    if key not in _formats:
      raise GltfFault(_where, f'componentType {key[0]} and type {key[1]} are not read here')
    code, size = _formats[key]
    count = _accessor.get('count')
    if not isinstance(count, int) or count < 1:
      raise GltfFault(f'{_where}.count', 'not a count')
    if 'bufferView' not in _accessor:
      raise GltfFault(_where, 'has no bufferView')
    view = self.views[_Index(_accessor['bufferView'], len(self.views), f'{_where}.bufferView')]
    viewWhere = f'bufferViews[{_accessor["bufferView"]}]'
    if view.get('buffer', 0) != 0 or not self.buffers:
      raise GltfFault(f'{viewWhere}.buffer', 'not buffer 0, the BIN chunk')
    viewOffset = view.get('byteOffset', 0)
    viewLength = view.get('byteLength', 0)
    stride = view.get('byteStride', size)
    offset = _accessor.get('byteOffset', 0)
    if not all(isinstance(value, int) and value >= 0 for value in (viewOffset, viewLength, stride, offset)) or stride < size:
      raise GltfFault(viewWhere, 'byteOffset, byteLength or byteStride is not a size')
    if viewOffset + viewLength > self.buffers[0]['byteLength'] or offset + stride * (count - 1) + size > viewLength:
      raise GltfFault(_where, 'runs past its bufferView or its buffer')
    unpack = struct.Struct(code)
    base = viewOffset + offset
    return [unpack.unpack_from(self.binary, base + stride * at) for at in range(count)]


POSITION_FORMAT = {(FLOAT, 'VEC3'): ('<3f', 12)}
UV_FORMAT = {(FLOAT, 'VEC2'): ('<2f', 8)}
TANGENT_FORMAT = {(FLOAT, 'VEC4'): ('<4f', 16)}
INDEX_FORMAT = {(kind, 'SCALAR'): value for kind, value in INDEX_TYPES.items()}


def _Unit(_normal, _where):
  x, y, z = _normal
  length = math.sqrt(x * x + y * y + z * z)
  if not math.isfinite(length) or length == 0.0:
    raise GltfFault(_where, 'a normal of zero length')
  if abs(length - 1.0) <= UNIT_TOLERANCE:
    return _normal
  return (F32(x / length), F32(y / length), F32(z / length))


def _Degenerate(_a, _b, _c):
  ux, uy, uz = _b[0] - _a[0], _b[1] - _a[1], _b[2] - _a[2]
  vx, vy, vz = _c[0] - _a[0], _c[1] - _a[1], _c[2] - _a[2]
  cx = uy * vz - uz * vy
  cy = uz * vx - ux * vz
  cz = ux * vy - uy * vx
  return cx * cx + cy * cy + cz * cz <= DEGENERATE_CROSS_SQUARED


def _FlatNormal(_a, _b, _c):
  """The triangle's Newell normal, made unit; None when it has none."""
  points = (_a, _b, _c)
  nx = ny = nz = 0.0
  for at in range(3):
    cx, cy, cz = points[at]
    qx, qy, qz = points[(at + 1) % 3]
    nx += (cy - qy) * (cz + qz)
    ny += (cz - qz) * (cx + qx)
    nz += (cx - qx) * (cy + qy)
  length = math.sqrt(nx * nx + ny * ny + nz * nz)
  if length == 0.0 or not math.isfinite(length):
    return None
  return (F32(nx / length), F32(ny / length), F32(nz / length))


def MaterialColor(_document, _at):
  """The colour the material _at gives a surface: (material number, (r, g, b) or None for the glow)."""
  where = f'materials[{_at}]'
  material = _document.materials[_at]
  name = material.get('name')
  if name not in MATERIAL_NAMES:
    raise GltfFault(f'{where}.name', f'{name!r} is none of {" ".join(MATERIAL_NAMES)}')
  number = MATERIAL_NAMES.index(name)
  if number == GLOW:
    return number, None
  pbr = material.get('pbrMetallicRoughness', {})
  if number == LAMP:
    emissive = material.get('emissiveFactor', [0.0, 0.0, 0.0])
    if not _Numbers(emissive, 3):
      raise GltfFault(f'{where}.emissiveFactor', 'not three numbers')
    strength = material.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1.0)
    if not isinstance(strength, (int, float)) or isinstance(strength, bool):
      raise GltfFault(f'{where}.extensions.KHR_materials_emissive_strength', 'emissiveStrength is not a number')
    glow = tuple(min(1.0, F32(F32(float(value)) * F32(float(strength)))) for value in emissive)
    if any(value > 0.0 for value in glow):
      return number, glow
  if 'baseColorFactor' not in pbr:
    if 'baseColorTexture' in pbr:
      raise GltfFault(f'{where}.pbrMetallicRoughness', 'its colour is only a texture, with no baseColorFactor: multiply the image by '
                                                      'the colour with a Mix node, set to Multiply, so that the factor is written '
                                                      '(README section 8)')
  factor = pbr.get('baseColorFactor', [1.0, 1.0, 1.0, 1.0])
  if not _Numbers(factor, 4):
    raise GltfFault(f'{where}.pbrMetallicRoughness.baseColorFactor', 'not four numbers')
  return number, tuple(F32(float(value)) for value in factor[:3])


def _TextureInfo(_document, _info, _where):
  """A textureInfo's texture: on TEXCOORD_0, and not moved by KHR_texture_transform."""
  if not isinstance(_info, dict):
    raise GltfFault(_where, 'not a textureInfo')
  if _info.get('texCoord', 0) != 0:
    raise GltfFault(f'{_where}.texCoord', f'texture coordinates {_info["texCoord"]!r}: the game reads TEXCOORD_0 alone')
  if 'KHR_texture_transform' in _info.get('extensions', {}):
    raise GltfFault(f'{_where}.extensions', 'KHR_texture_transform: the game moves no texture; bake the move into the coordinates')
  return _Index(_info.get('index'), len(_document.textures), f'{_where}.index')


def MaterialTextures(_document, _at):
  """Which textures the material _at takes, by slot; its normal map's scale; and its emission's factor times strength."""
  where = f'materials[{_at}]'
  material = _document.materials[_at]
  pbr = material.get('pbrMetallicRoughness', {})
  infos = ((pbr.get('baseColorTexture'), f'{where}.pbrMetallicRoughness.baseColorTexture'),
           (material.get('emissiveTexture'), f'{where}.emissiveTexture'), (material.get('normalTexture'), f'{where}.normalTexture'))
  textures = {slot: _TextureInfo(_document, info, at) for slot, (info, at) in enumerate(infos) if info is not None}
  scale = (material.get('normalTexture') or {}).get('scale', 1.0)
  if not _Number(scale):
    raise GltfFault(f'{where}.normalTexture.scale', 'not a number')
  factor = material.get('emissiveFactor', [0.0, 0.0, 0.0])
  if not _Numbers(factor, 3):
    raise GltfFault(f'{where}.emissiveFactor', 'not three numbers')
  strength = material.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1.0)
  strength = strength if _Number(strength) else 1.0
  return textures, F32(scale), tuple(F32(value * strength) for value in factor)


def CheckPng(_bytes, _where):
  """The PNG's size, (width, height), as NeuronClient/Png.cpp would read it, or the GltfFault it would give."""
  if _bytes[:8] != b'\x89PNG\r\n\x1a\n':
    raise GltfFault(_where, 'not a PNG: no PNG signature')
  at = 8
  header = None
  data = b''
  while True:
    if len(_bytes) - at < 12:
      raise GltfFault(_where, 'the PNG ends before its IEND chunk')
    length, kind = struct.unpack_from('>I4s', _bytes, at)
    if length > len(_bytes) - at - 12:
      raise GltfFault(_where, 'a chunk runs past the end of the PNG')
    body = _bytes[at + 8:at + 8 + length]
    if zlib.crc32(kind + body) & 0xFFFFFFFF != struct.unpack_from('>I', _bytes, at + 8 + length)[0]:
      raise GltfFault(_where, "a chunk's CRC does not check")
    at += 12 + length
    if header is None and kind != b'IHDR':
      raise GltfFault(_where, 'the PNG does not begin with IHDR')
    if kind == b'IHDR':
      width, height, depth, color, _, _, interlace = struct.unpack('>IIBBBBB', body)
      if width == 0 or height == 0:
        raise GltfFault(_where, 'an image of no pixels')
      if width > IMAGE_MOST_PIXELS or height > IMAGE_MOST_PIXELS:
        raise GltfFault(_where, f'{width} x {height} pixels, over the {IMAGE_MOST_PIXELS} a side an image may be')
      if interlace:
        raise GltfFault(_where, 'an interlaced image: export it without interlacing')
      channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(color)
      if channels is None or (depth not in (1, 2, 4, 8) if color == 3 else depth not in (8, 16)):
        raise GltfFault(_where, f'{depth} bits of colour type {color}: the game reads 8 or 16 bits, or a palette of 1 to 8')
      header = (width, height, channels * depth)
    elif kind == b'IDAT':
      data += body
    elif kind == b'IEND':
      break
    elif not kind[0] & 0x20:
      raise GltfFault(_where, f"a critical chunk '{kind.decode('latin-1')}' this reader does not know")
  width, height, bits = header
  try:
    raw = zlib.decompress(data)
  except zlib.error as error:
    raise GltfFault(_where, f'the image data: {error}') from None
  if len(raw) != (width * bits + 7) // 8 * height + height:
    raise GltfFault(_where, f'the image data: the deflate stream holds {len(raw)} bytes and the image needs '
                            f'{(width * bits + 7) // 8 * height + height}')
  return width, height


WRAPS = {10497: 0, 33071: 1, 33648: 2}  # repeat, clamp, mirror, as ModelWrap


def ReadTextures(_document, _part, _materialSlots):
  """The part's textures, as NeuronClient's ReadTextures reads them: each material's slots, each image once, its sampler's
  wraps."""
  read = {}
  for material, slot in sorted((material, slot) for material, named in _materialSlots.items() for slot in range(3)
                               if named[slot] is not None):
    textureAt = _materialSlots[material][slot]
    where = f'textures[{textureAt}]'
    texture = _document.textures[textureAt]
    for name in texture.get('extensions', {}):
      if name in ('KHR_texture_basisu', 'EXT_texture_webp'):
        raise GltfFault(f'{where}.extensions', f'{name}: the game reads PNG alone, not KTX2 or WebP (Images: PNG)')
    imageAt = _Index(texture.get('source'), len(_document.images), f'{where}.source')
    if imageAt not in read:
      image = _document.images[imageAt]
      at = f'images[{imageAt}]'
      if 'uri' in image:
        raise GltfFault(f'{at}.uri', 'an image in a file of its own: a part\'s images are PNG inside its .glb (Images: PNG)')
      if image.get('mimeType') != 'image/png':
        raise GltfFault(f'{at}.mimeType', f'{image.get("mimeType", "none")}: the game reads PNG alone, not JPEG, WebP or KTX2 (Images: PNG)')
      viewAt = _Index(image.get('bufferView'), len(_document.views), f'{at}.bufferView')
      view = _document.views[viewAt]
      offset, length = view.get('byteOffset', 0), view.get('byteLength', 0)
      if offset + length > _document.buffers[0]['byteLength']:
        raise GltfFault(f'bufferViews[{viewAt}]', "an image's bytes run past the buffer")
      read[imageAt] = len(_part.images)
      _part.images.append(CheckPng(_document.binary[offset:offset + length], at))
      _part.imageDigests.append(hashlib.sha256(_document.binary[offset:offset + length]).hexdigest())
    wraps = (0, 0)
    if 'sampler' in texture:
      sampler = _document.samplers[_Index(texture['sampler'], len(_document.samplers), f'{where}.sampler')]
      wraps = (WRAPS.get(sampler.get('wrapS', 10497), 0), WRAPS.get(sampler.get('wrapT', 10497), 0))
    _part.textures[(material, slot)] = (read[imageAt], wraps)


def ReadGltf(_bytes):
  """The part _bytes holds, read as the game reads it. Raises GltfFault on what the game refuses."""
  document = Document(_bytes)
  part = GltfPart()
  part.materialSlots = {}  # material number: the glTF textures of its three slots, None where it has none
  part.glowTextured = False
  seen = {}
  firstGlow = None
  sceneAt = document.json.get('scene', 0)
  if not document.scenes:
    raise GltfFault('scenes', 'no scene')
  scene = document.scenes[_Index(sceneAt, len(document.scenes), 'scene')]
  roots = scene.get('nodes', [])
  stack = [(_Index(root, len(document.nodes), f'scenes[{sceneAt}].nodes'), IDENTITY) for root in reversed(roots)]
  defined = ReadLights(document.json)
  visited = set()
  while stack:
    at, parent = stack.pop()
    where = f'nodes[{at}]'
    if at in visited:
      raise GltfFault(where, 'reached twice: the node tree has a cycle or a shared node')
    visited.add(at)
    node = document.nodes[at]
    world = Multiply(parent, LocalMatrix(node, where))
    children = node.get('children', [])
    for child in reversed(children):
      stack.append((_Index(child, len(document.nodes), f'{where}.children'), world))
    lighting = node.get('extensions', {}).get('KHR_lights_punctual')
    if lighting is not None:
      # A light in the part's space: at the node's origin, a spot along its -Z. A scale does not touch a light.
      lightAt = _Index(lighting.get('light') if isinstance(lighting, dict) else None, len(defined),
                       f'{where}.extensions.KHR_lights_punctual.light')
      light = GltfLight()
      light.__dict__.update(defined[lightAt].__dict__)
      light.position = (F32(world[12]), F32(world[13]), F32(world[14]))
      length = math.sqrt(world[8] * world[8] + world[9] * world[9] + world[10] * world[10])
      if length == 0.0 or not math.isfinite(length) or not all(math.isfinite(value) for value in light.position):
        raise GltfFault(where, 'a light with no direction')
      light.direction = (F32(-world[8] / length), F32(-world[9] / length), F32(-world[10] / length))
      light.name = node.get('name') if isinstance(node.get('name'), str) else None
      part.lights.append(light)
    if 'mesh' in node:
      firstGlow = _AddMesh(document, part, seen, firstGlow, _Index(node['mesh'], len(document.meshes), f'{where}.mesh'), world, where)
    elif 'camera' not in node and lighting is None and isinstance(node.get('name'), str):
      name = node['name']
      if name in part.attaches:
        raise GltfFault(f'{where}.name', f'two nodes are named {name!r}')
      position = (F32(world[12]), F32(world[13]), F32(world[14]))
      fx, fy, fz = -world[8], -world[9], -world[10]
      length = math.sqrt(fx * fx + fy * fy + fz * fz)
      if length == 0.0 or not math.isfinite(length) or not all(math.isfinite(value) for value in position):
        raise GltfFault(where, 'an attach point with no direction')
      part.attaches[name] = (position, (F32(fx / length), F32(fy / length), F32(fz / length)))
  if not part.indices:
    raise GltfFault('', 'the part has no faces')
  part.glow = firstGlow
  if part.glowTextured:
    raise GltfFault('', 'a glow part takes no image: the glow is drawn as light added and reads none (ADR-079)')
  ReadTextures(document, part, part.materialSlots)
  low = list(part.vertices[0][0])
  high = list(part.vertices[0][0])
  for position, _, _ in part.vertices:
    for axis in range(3):
      if position[axis] < low[axis]:
        low[axis] = position[axis]
      if position[axis] > high[axis]:
        high[axis] = position[axis]
  part.low = tuple(low)
  part.high = tuple(high)
  return part


def _AddMesh(_document, _part, _seen, _firstGlow, _meshAt, _world, _nodeWhere):
  identity = _world == IDENTITY
  cof, det = Cofactors(_world)
  if not identity and (det == 0.0 or not math.isfinite(det)):
    raise GltfFault(_nodeWhere, 'its transform flattens its mesh')
  mirrored = det < 0.0
  mesh = _document.meshes[_meshAt]
  primitives = mesh.get('primitives', [])
  for primitiveAt, primitive in enumerate(primitives):
    where = f'meshes[{_meshAt}].primitives[{primitiveAt}]'
    if primitive.get('mode', 4) != 4:
      raise GltfFault(f'{where}.mode', f'{primitive.get("mode")}: only triangles, mode 4, are read')
    if 'KHR_draco_mesh_compression' in primitive.get('extensions', {}):
      raise GltfFault(f'{where}.extensions', 'Draco compression: export without it')
    if 'material' not in primitive:
      raise GltfFault(where, 'has no material')
    material, color = MaterialColor(_document, _Index(primitive['material'], len(_document.materials), f'{where}.material'))
    if color is not None:
      known = _part.colors.get(material)
      if known is None:
        _part.colors[material] = color
      elif any(abs(a - b) > PALETTE_TOLERANCE for a, b in zip(known, color)):
        raise GltfFault(f'{where}.material', f'{MATERIAL_NAMES[material]} is given two colours in this part')
    textures, scale, emission = MaterialTextures(_document, primitive['material'])
    # Each material of a part carries its own images, one a slot, with one emission factor and one normal scale.
    if textures and material == GLOW:
      _part.glowTextured = True
    elif textures:
      name = MATERIAL_NAMES[material]
      named = tuple(textures.get(slot) for slot in range(3))
      known = _part.materialSlots.get(material)
      if known is not None and known != named:
        slot = next(slot for slot in range(3) if known[slot] != named[slot])
        raise GltfFault(f'{where}.material', f'{name} takes two {SLOT_NAMES[slot]} images in this part')
      _part.materialSlots[material] = named
      if 1 in textures:
        known = _part.emission.get(material)
        if known is not None and any(abs(a - b) > PALETTE_TOLERANCE for a, b in zip(known, emission)):
          raise GltfFault(f'{where}.material', f'{name} gives its emission image two factors in this part')
        _part.emission[material] = emission
      if 2 in textures:
        known = _part.normalScale.get(material)
        if known is not None and abs(known - scale) > PALETTE_TOLERANCE:
          raise GltfFault(f'{where}.material', f'{name} gives its normal map two scales in this part')
        _part.normalScale[material] = scale
    normalMapped = 2 in textures
    attributes = primitive.get('attributes', {})
    if 'POSITION' not in attributes:
      raise GltfFault(f'{where}.attributes', 'has no POSITION')
    positionAt = _Index(attributes['POSITION'], len(_document.accessors), f'{where}.attributes.POSITION')
    positions = _document.Elements(_document.accessors[positionAt], f'accessors[{positionAt}]', POSITION_FORMAT)
    for value in positions:
      if not all(math.isfinite(component) for component in value):
        raise GltfFault(f'accessors[{positionAt}]', 'a position that is not finite')
    normals = None
    if 'NORMAL' in attributes:
      normalAt = _Index(attributes['NORMAL'], len(_document.accessors), f'{where}.attributes.NORMAL')
      normals = _document.Elements(_document.accessors[normalAt], f'accessors[{normalAt}]', POSITION_FORMAT)
      if len(normals) != len(positions):
        raise GltfFault(f'accessors[{normalAt}]', 'NORMAL and POSITION count differently')
    uvs = None
    if 'TEXCOORD_0' in attributes:
      uvAt = _Index(attributes['TEXCOORD_0'], len(_document.accessors), f'{where}.attributes.TEXCOORD_0')
      uvs = _document.Elements(_document.accessors[uvAt], f'accessors[{uvAt}]', UV_FORMAT)
      if len(uvs) != len(positions):
        raise GltfFault(f'accessors[{uvAt}]', 'TEXCOORD_0 and POSITION count differently')
    elif textures:
      raise GltfFault(f'{where}.attributes', 'its material takes an image and it has no TEXCOORD_0: export it with UVs')
    tangents = None
    if 'TANGENT' in attributes and normalMapped:
      tangentAt = _Index(attributes['TANGENT'], len(_document.accessors), f'{where}.attributes.TANGENT')
      tangents = _document.Elements(_document.accessors[tangentAt], f'accessors[{tangentAt}]', TANGENT_FORMAT)
      if len(tangents) != len(positions):
        raise GltfFault(f'accessors[{tangentAt}]', 'TANGENT and POSITION count differently')
    if 'indices' in primitive:
      indexAt = _Index(primitive['indices'], len(_document.accessors), f'{where}.indices')
      indices = [value[0] for value in _document.Elements(_document.accessors[indexAt], f'accessors[{indexAt}]', INDEX_FORMAT)]
      for value in indices:
        if value >= len(positions):
          raise GltfFault(f'accessors[{indexAt}]', f'index {value} names none of the {len(positions)} vertices')
    else:
      indices = list(range(len(positions)))
    if len(indices) % 3:
      raise GltfFault(where, f'{len(indices)} corners are not whole triangles')
    # Every vertex the primitive's triangles use, in the part's space.
    placed = {}

    def Corner(_index):
      if _index not in placed:
        x, y, z = positions[_index]
        if identity:
          position = (x, y, z)
        else:
          w = _world
          position = (F32(w[0] * x + w[4] * y + w[8] * z + w[12]), F32(w[1] * x + w[5] * y + w[9] * z + w[13]),
                      F32(w[2] * x + w[6] * y + w[10] * z + w[14]))
        normal = None
        if normals is not None:
          nx, ny, nz = normals[_index]
          if identity:
            normal = _Unit((nx, ny, nz), f'{where}.attributes.NORMAL')
          else:
            tx = (cof[0][0] * nx + cof[0][1] * ny + cof[0][2] * nz) / det
            ty = (cof[1][0] * nx + cof[1][1] * ny + cof[1][2] * nz) / det
            tz = (cof[2][0] * nx + cof[2][1] * ny + cof[2][2] * nz) / det
            length = math.sqrt(tx * tx + ty * ty + tz * tz)
            if length == 0.0 or not math.isfinite(length):
              raise GltfFault(f'{where}.attributes.NORMAL', 'a normal of zero length')
            normal = (F32(tx / length), F32(ty / length), F32(tz / length))
        # A tangent turns with the points and a mirror turns its sign; one a normal map lacks is made at load, its fourth
        # 0 until then, as NeuronClient's MakeTangents does after this (Check.py needs only its key).
        tangent = (0.0, 0.0, 0.0, 0.0 if normalMapped else 1.0)
        if tangents is not None:
          tx, ty, tz, tw = tangents[_index]
          if not identity:
            w = _world
            tx, ty, tz = w[0] * tx + w[4] * ty + w[8] * tz, w[1] * tx + w[5] * ty + w[9] * tz, w[2] * tx + w[6] * ty + w[10] * tz
          length = math.sqrt(tx * tx + ty * ty + tz * tz)
          if length == 0.0 or not math.isfinite(length):
            raise GltfFault(f'{where}.attributes.TANGENT', 'a tangent of zero length')
          sign = -1.0 if tw < 0.0 else 1.0
          tangent = (F32(tx / length), F32(ty / length), F32(tz / length), -sign if mirrored else sign)
        uv = tuple(uvs[_index]) if uvs is not None else (0.0, 0.0)
        placed[_index] = (position, normal, uv, tangent)
      return placed[_index]

    for at in range(0, len(indices), 3):
      a, b, c = indices[at], indices[at + 1], indices[at + 2]
      if mirrored:
        b, c = c, b
      corners = [Corner(a), Corner(b), Corner(c)]
      points = [corner[0] for corner in corners]
      extras = [(corner[2], corner[3]) for corner in corners]
      if _Degenerate(*points):
        _part.dropped += 1
        continue
      if normals is None:
        flat = _FlatNormal(*points)
        if flat is None:
          _part.dropped += 1
          continue
        corners = [(point, flat, *extra) for point, extra in zip(points, extras)]
      glow = material == GLOW
      if _firstGlow is None:
        _firstGlow = glow
      elif glow != _firstGlow:
        raise GltfFault(where, 'some faces of the part are glow and some are not')
      for position, normal, uv, tangent in corners:
        key = (position, normal, uv, tangent, material)
        if key not in _seen:
          _seen[key] = len(_part.vertices)
          _part.vertices.append((position, normal, material))
          _part.uvs.append(uv)
        _part.indices.append(_seen[key])
  return _firstGlow


# ── Over every part ───────────────────────────────────────────────────────────────────────────────────────────────


def TableSize(_partCount, _vertexCount, _indexCount):
  return HEADER_BYTES + _partCount * PART_BYTES + _vertexCount * VERTEX_BYTES + _indexCount * INDEX_BYTES


def CheckBudget(_parts):
  """What is wrong with the parts, (name, GltfPart), against the budget over all of them: nothing, if within it."""
  vertexCount = 0
  indexCount = 0
  for count, (name, part) in enumerate(_parts, start=1):
    vertexCount += len(part.vertices)
    indexCount += len(part.indices)
    if vertexCount > BUDGET_VERTICES:
      return [f'{name}.glb: the parts so far have {vertexCount} vertices, over the budget of {BUDGET_VERTICES}']
    size = TableSize(count, vertexCount, indexCount)
    if size > BUDGET_BYTES:
      return [f'{name}.glb: the parts so far take {size} bytes, over the budget of {BUDGET_BYTES}']
  return []


def Palette(_parts):
  """The one palette of the parts, (name, GltfPart): (six (r, g, b), the name that gave each or None), or GltfFault."""
  palette = [(0.0, 0.0, 0.0)] * SURFACE_COUNT
  givenBy = [None] * SURFACE_COUNT
  for name, part in _parts:
    for material, color in sorted(part.colors.items()):
      if givenBy[material] is None:
        palette[material] = color
        givenBy[material] = name
      elif any(abs(a - b) > PALETTE_TOLERANCE for a, b in zip(palette[material], color)):
        raise GltfFault('', f'{name}.glb gives {MATERIAL_NAMES[material]} the colour {color}, and {givenBy[material]}.glb gave it '
                            f'{palette[material]}: every part gives a material one colour')
  return palette, givenBy


def CheckAttaches(_parts, _required):
  """What is wrong with the parts, (name, GltfPart), against _required {part name: [node names]}."""
  wrong = []
  for name, part in _parts:
    for node in _required.get(name, ()):
      if node not in part.attaches:
        wrong.append(f'{name}.glb has no node named {node}, which the game places parts and ships by')
  return wrong


def TableBytes(_parts):
  """The parts, (partId, GltfPart) in order, laid out as the old baked table (ADR-072, "VZM1"): for the proof."""
  vertexCount = sum(len(part.vertices) for _, part in _parts)
  indexCount = sum(len(part.indices) for _, part in _parts)
  table = bytearray(struct.pack('<4sIII', b'VZM1', len(_parts), vertexCount, indexCount))
  firstIndex = 0
  baseVertex = 0
  for partId, part in _parts:
    table += struct.pack('<IIIi3f3fII', partId, firstIndex, len(part.indices), baseVertex, *part.low, *part.high, 0, 0)
    firstIndex += len(part.indices)
    baseVertex += len(part.vertices)
  for _, part in _parts:
    for position, normal, material in part.vertices:
      table += struct.pack('<3f3fI', *position, *normal, material)  # BAKED_VERTEX_BYTES each
  for _, part in _parts:
    for index in part.indices:
      table += struct.pack('<I', index)
  return bytes(table)
