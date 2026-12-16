#!/usr/bin/env python3
"""Tests that Check.py and GltfModel.py read and refuse what they say they do, as the game's loader does (ADR-077).

  python3 Tools/StationModels/TestCheck.py

It needs no Blender. Each case is a small glTF binary file made in memory: the forms of an accessor, node transforms,
flat normals, shared corners, each fault, the glow rule, textures and their refusals (ADR-079), the palette across two files, a missing attach node, the budget
and the header. NeuronClientTests' GltfModelTests holds the C++ loader to the same cases. It fails unless each case is as
expected and the committed files read clean.
"""

import json
import math
import struct
import sys
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Check import MODELS, CheckAll, CheckHeader, CheckOnAxis, OrderedNames  # noqa: E402
from PartNames import REQUIRED_NODES  # noqa: E402
from GltfModel import BUDGET_VERTICES, F32, GltfFault, GltfPart, CheckAttaches, CheckBudget, Palette, ReadGltf  # noqa: E402

SQUARE = [(0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (1.0, 1.0, 0.0), (0.0, 1.0, 0.0)]
UP = [(0.0, 0.0, 1.0)] * 4
HULL = {'name': 'hull', 'pbrMetallicRoughness': {'baseColorFactor': [0.25, 0.5, 0.75, 1.0]}}

g_failures = []


def Glb(_document, _binary):
  text = json.dumps(_document).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  binary = bytes(_binary) + b'\0' * (-len(_binary) % 4)
  chunks = struct.pack('<II', len(text), 0x4E4F534A) + text
  if binary:
    chunks += struct.pack('<II', len(binary), 0x004E4942) + binary
  return struct.pack('<III', 0x46546C67, 2, 12 + len(chunks)) + chunks


def Square(_change=None, _indices=(0, 1, 2, 0, 2, 3), _code='<H', _component=5123):
  """The unit square as a document, with _change(document) applied to it before it is packed."""
  binary = b''.join(struct.pack('<3f', *point) for point in SQUARE) + b''.join(struct.pack('<3f', *normal) for normal in UP)
  indices = b''.join(struct.pack(_code, index) for index in _indices)
  document = {
    'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 0}]}],
    'materials': [dict(HULL)],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': 4, 'type': 'VEC3'},
                  {'bufferView': 1, 'componentType': 5126, 'count': 4, 'type': 'VEC3'},
                  {'bufferView': 2, 'componentType': _component, 'count': len(_indices), 'type': 'SCALAR'}],
    'bufferViews': [{'buffer': 0, 'byteOffset': 0, 'byteLength': 48}, {'buffer': 0, 'byteOffset': 48, 'byteLength': 48},
                    {'buffer': 0, 'byteOffset': 96, 'byteLength': len(indices)}],
    'buffers': [{'byteLength': 96 + len(indices)}],
  }
  if _change is not None:
    _change(document)
  extra = document.pop('binary', b'')
  return Glb(document, binary + indices + extra)


def Png(_width, _height):
  """An 8-bit grey PNG of _width by _height pixels, every row filtered by none: what Blender's Images: PNG writes, smaller."""
  def Chunk(_kind, _body):
    return struct.pack('>I', len(_body)) + _kind + _body + struct.pack('>I', zlib.crc32(_kind + _body) & 0xFFFFFFFF)
  rows = b''.join(b'\0' + bytes((x * 7 + y) & 0xFF for x in range(_width)) for y in range(_height))
  return (b'\x89PNG\r\n\x1a\n' + Chunk(b'IHDR', struct.pack('>IIBBBBB', _width, _height, 8, 0, 0, 0, 0)) +
          Chunk(b'IDAT', zlib.compress(rows)) + Chunk(b'IEND', b''))


def Textured(_png, _change=None, _mimeType='image/png', _uvs=True):
  """The unit square with a base colour image _png, a factor, a clamped sampler and TEXCOORD_0 unless not _uvs."""
  def Change(_document):
    uvs = b''.join(struct.pack('<2f', point[0], 1.0 - point[1]) for point in SQUARE)
    image = bytes(_png) + b'\0' * (-len(_png) % 4)
    _document['binary'] = uvs + image
    if _uvs:
      _document['meshes'][0]['primitives'][0]['attributes']['TEXCOORD_0'] = 3
    _document['accessors'].append({'bufferView': 3, 'componentType': 5126, 'count': 4, 'type': 'VEC2'})
    _document['bufferViews'] += [{'buffer': 0, 'byteOffset': 108, 'byteLength': 32}, {'buffer': 0, 'byteOffset': 140, 'byteLength': len(_png)}]
    _document['buffers'][0]['byteLength'] = 140 + len(image)
    _document['materials'][0] = {'name': 'hull', 'pbrMetallicRoughness': {'baseColorFactor': [0.5, 0.5, 0.5, 1.0], 'baseColorTexture': {'index': 0}}}
    _document['textures'] = [{'source': 0, 'sampler': 0}]
    _document['samplers'] = [{'wrapS': 33071, 'wrapT': 33648}]
    _document['images'] = [{'bufferView': 4, 'mimeType': _mimeType}]
    if _change is not None:
      _change(_document)
  return Square(Change)


def Expect(_name, _condition, _detail=''):
  if not _condition:
    g_failures.append(f'{_name}: {_detail}')


def ExpectFault(_name, _bytes, _where, _words):
  try:
    ReadGltf(_bytes)
  except GltfFault as fault:
    Expect(_name, fault.where == _where and _words in fault.message, f'got {fault.where!r}: {fault.message!r}')
    return
  Expect(_name, False, 'accepted')


def Near(_a, _b, _tolerance=1e-6):
  return all(abs(x - y) <= _tolerance for x, y in zip(_a, _b))


def Set(_path, _value):
  """A change that sets the member at _path, a list of keys and indices, to _value."""
  def Change(_document):
    target = _document
    for key in _path[:-1]:
      target = target[key]
    target[_path[-1]] = _value
  return Change


def Main():
  part = ReadGltf(Square())
  Expect('the square', part.indices == [0, 1, 2, 0, 2, 3] and len(part.vertices) == 4, f'{part.indices}')
  Expect('its colour', part.colors == {0: (0.25, 0.5, 0.75)}, f'{part.colors}')
  for code, component in (('<B', 5121), ('<I', 5125)):
    Expect(f'indices {component}', ReadGltf(Square(_code=code, _component=component)).indices == [0, 1, 2, 0, 2, 3])

  def NoIndices(_document):
    del _document['meshes'][0]['primitives'][0]['indices']
    _document['accessors'][0]['count'] = 3
    _document['accessors'][1]['count'] = 3
  Expect('no indices', ReadGltf(Square(NoIndices)).indices == [0, 1, 2])

  # Positions and normals interleaved by a stride of 24, the normals 12 bytes into it.
  binary = b''.join(struct.pack('<3f3f', *point, *normal) for point, normal in zip(SQUARE, UP))
  binary += b''.join(struct.pack('<H', index) for index in (0, 1, 2, 0, 2, 3))
  document = {
    'asset': {'version': '2.0'}, 'scenes': [{'nodes': [0]}], 'nodes': [{'mesh': 0}],
    'meshes': [{'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 0}]}], 'materials': [HULL],
    'accessors': [{'bufferView': 0, 'componentType': 5126, 'count': 4, 'type': 'VEC3'},
                  {'bufferView': 0, 'byteOffset': 12, 'componentType': 5126, 'count': 4, 'type': 'VEC3'},
                  {'bufferView': 1, 'componentType': 5123, 'count': 6, 'type': 'SCALAR'}],
    'bufferViews': [{'buffer': 0, 'byteLength': 96, 'byteStride': 24}, {'buffer': 0, 'byteOffset': 96, 'byteLength': 12}],
    'buffers': [{'byteLength': len(binary)}]}
  interleaved = ReadGltf(Glb(document, binary))
  Expect('a stride', interleaved.vertices[2][0] == (1.0, 1.0, 0.0) and interleaved.vertices[2][1] == (0.0, 0.0, 1.0), f'{interleaved.vertices}')

  flat = ReadGltf(Square(Set(['meshes', 0, 'primitives', 0, 'attributes'], {'POSITION': 0})))
  Expect('a flat normal', all(vertex[1] == (0.0, 0.0, 1.0) for vertex in flat.vertices), f'{flat.vertices[:1]}')

  half = math.sqrt(0.5)
  turned = ReadGltf(Square(Set(['nodes'], [{'rotation': [0, half, 0, half], 'children': [1]}, {'mesh': 0, 'translation': [10, 0, 0]}])))
  Expect('a parent turns its child', Near(turned.vertices[0][0], (0.0, 0.0, -10.0), 1e-5) and Near(turned.vertices[0][1], (1.0, 0.0, 0.0)),
         f'{turned.vertices[0]}')
  # A face 45 degrees between +X and +Y, stretched twice along X, faces more toward +Y: the inverse transpose.
  def Slant(_document):
    _document['nodes'] = [{'mesh': 0, 'scale': [2, 1, 1]}]
    _document['accessors'][0]['count'] = 3
    _document['accessors'][1]['count'] = 3
    del _document['meshes'][0]['primitives'][0]['indices']
  binary = b''.join(struct.pack('<3f', *point) for point in ((1, 0, 0), (0, 1, 0), (0, 1, 1)))
  binary += b'\0' * 12 + b''.join(struct.pack('<3f', half, half, 0.0) for _ in range(3)) + b'\0' * 12 + b'\0' * 12
  slantDocument = json.loads(Square()[20:20 + struct.unpack_from('<I', Square(), 12)[0]].decode())
  Slant(slantDocument)
  stretched = ReadGltf(Glb(slantDocument, binary))
  length = math.sqrt(0.25 + 1.0)
  Expect('a scale that is not uniform', Near(stretched.vertices[0][1], (0.5 / length, 1.0 / length, 0.0)) and
         stretched.vertices[0][0] == (2.0, 0.0, 0.0), f'{stretched.vertices[0]}')
  slant = ReadGltf(Square(Set(['nodes'], [{'mesh': 0, 'matrix': [2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]}])))
  Expect('a matrix', slant.vertices[1][0] == (2.0, 0.0, 0.0), f'{slant.vertices[1]}')
  mirrored = ReadGltf(Square(Set(['nodes'], [{'mesh': 0, 'scale': [-1, 1, 1]}])))
  Expect('a mirror reverses the winding', mirrored.indices == [0, 1, 2, 0, 3, 1] and mirrored.vertices[2][0] == (-1.0, 0.0, 0.0),
         f'{mirrored.indices}')

  shared = ReadGltf(Square(_indices=(0, 1, 2, 0, 2, 3, 0, 1, 2, 0, 0, 1)))
  Expect('shared corners and a dropped triangle', len(shared.vertices) == 4 and len(shared.indices) == 9 and shared.dropped == 1,
         f'{len(shared.vertices)} {len(shared.indices)} {shared.dropped}')

  ExpectFault('sparse', Square(Set(['accessors', 0, 'sparse'], {'count': 1})), 'accessors[0].sparse', 'sparse')
  ExpectFault('Draco', Square(Set(['meshes', 0, 'primitives', 0, 'extensions'], {'KHR_draco_mesh_compression': {}})),
              'meshes[0].primitives[0].extensions', 'Draco')
  ExpectFault('extensionsRequired', Square(Set(['extensionsRequired'], ['KHR_texture_transform'])), 'extensionsRequired', 'no extension')
  ExpectFault('a mode', Square(Set(['meshes', 0, 'primitives', 0, 'mode'], 1)), 'meshes[0].primitives[0].mode', 'only triangles')
  ExpectFault('an external buffer', Square(Set(['buffers', 0, 'uri'], 'part.bin')), 'buffers[0].uri', 'external')
  ExpectFault('a texture-only colour', Square(Set(['materials', 0], {'name': 'hull', 'pbrMetallicRoughness': {'baseColorTexture': {'index': 0}}})),
              'materials[0].pbrMetallicRoughness', 'only a texture')
  ExpectFault('a copied material', Square(Set(['materials', 0], {'name': 'hull.001'})), 'materials[0].name', 'hull.001')

  def NoMaterial(_document):
    del _document['meshes'][0]['primitives'][0]['material']
  ExpectFault('no material', Square(NoMaterial), 'meshes[0].primitives[0]', 'no material')
  ExpectFault('past its view', Square(Set(['accessors', 0, 'count'], 5)), 'accessors[0]', 'runs past')
  ExpectFault('no faces', Square(Set(['nodes'], [{'name': 'Lock'}])), '', 'no faces')
  ExpectFault('no magic', b'X' + Square()[1:], 'the container', 'magic')

  glow = ReadGltf(Square(Set(['materials', 0], {'name': 'glow', 'pbrMetallicRoughness': {'baseColorFactor': [0, 1, 0, 1]}})))
  Expect('all glow, its colour unread', glow.glow and glow.colors == {}, f'{glow.colors}')

  def HalfGlow(_document):
    _document['materials'].append({'name': 'glow'})
    _document['meshes'].append({'primitives': [{'attributes': {'POSITION': 0, 'NORMAL': 1}, 'indices': 2, 'material': 1}]})
    _document['nodes'].append({'mesh': 1})
    _document['scenes'][0]['nodes'].append(1)
  ExpectFault('half glow', Square(HalfGlow), 'meshes[1].primitives[0]', 'glow and some are not')

  lamp = ReadGltf(Square(Set(['materials', 0], {'name': 'lamp', 'emissiveFactor': [0.5, 0.25, 0.125],
                                                'extensions': {'KHR_materials_emissive_strength': {'emissiveStrength': 4}},
                                                'pbrMetallicRoughness': {'baseColorFactor': [0.1, 0.1, 0.1, 1]}})))
  Expect('a lamp\'s emission, at most 1', lamp.colors == {3: (1.0, 1.0, 0.5)}, f'{lamp.colors}')

  other = ReadGltf(Square(Set(['materials', 0, 'pbrMetallicRoughness', 'baseColorFactor'], [0.9, 0.5, 0.75, 1])))
  close = ReadGltf(Square(Set(['materials', 0, 'pbrMetallicRoughness', 'baseColorFactor'], [0.2505, 0.5, 0.75, 1])))
  try:
    Palette([('First', part), ('Close', close)])
    Palette([('First', part), ('Second', other)])
    Expect('a palette mismatch across two files', False, 'accepted')
  except GltfFault as fault:
    Expect('a palette mismatch across two files', 'Second.glb' in fault.message and 'First.glb' in fault.message, fault.message)

  def Pointed(_document):
    _document['nodes'] = [{'mesh': 0}, {'name': 'Berth', 'translation': [55, 6, 0], 'rotation': [0, -half, 0, half]},
                          {'name': 'Light', 'extensions': {'KHR_lights_punctual': {'light': 0}}}, {'name': 'Camera', 'camera': 0}]
    _document['scenes'][0]['nodes'] = [0, 1, 2, 3]
    _document['extensions'] = {'KHR_lights_punctual': {'lights': [{'type': 'point'}]}}
  pointed = ReadGltf(Square(Pointed))
  berth = pointed.attaches.get('Berth')
  Expect('an attach point', list(pointed.attaches) == ['Berth'] and berth[0] == (55.0, 6.0, 0.0) and Near(berth[1], (1.0, 0.0, 0.0)),
         f'{pointed.attaches}')
  Expect('a missing attach node', CheckAttaches([('DockArm', part)], {'DockArm': ['Berth']}) ==
         ['DockArm.glb has no node named Berth, which the game places parts and ships by'])
  Expect('a present attach node', not CheckAttaches([('DockArm', pointed)], {'DockArm': ['Berth']}))

  # ADR-078: a part's point and spot lights, in its space; a scale moves a light and never stretches it.
  def Lit(_document):
    _document['extensions'] = {'KHR_lights_punctual': {'lights': [
      {'type': 'point', 'color': [1, 0.5, 0.25], 'intensity': 200, 'range': 40},
      {'type': 'spot', 'intensity': 1000, 'spot': {'innerConeAngle': 0.2, 'outerConeAngle': 0.6}}]}}
    _document['nodes'] += [{'scale': [3, 3, 3], 'children': [2]},
                           {'name': 'Lamp', 'translation': [1, 2, 3], 'extensions': {'KHR_lights_punctual': {'light': 0}}},
                           {'name': 'Flood', 'translation': [0, 10, 0], 'rotation': [-half, 0, 0, half],
                            'extensions': {'KHR_lights_punctual': {'light': 1}}}]
    _document['scenes'][0]['nodes'] = [0, 1, 3]
  lit = ReadGltf(Square(Lit))
  point, spot = lit.lights if len(lit.lights) == 2 else (None, None)
  Expect('a point light', point is not None and point.kind == 'point' and point.color == (1.0, 0.5, 0.25) and point.intensity == 200.0
         and point.range == 40.0 and Near(point.position, (3.0, 6.0, 9.0)) and not lit.attaches, f'{lit.lights} {lit.attaches}')
  Expect('a spot light', spot is not None and spot.kind == 'spot' and spot.range is None and spot.inner == F32(0.2)
         and spot.outer == F32(0.6) and Near(spot.direction, (0.0, -1.0, 0.0)) and spot.color == (1.0, 1.0, 1.0))

  def WithLight(_light, _node=None):
    def Change(_document):
      _document['extensions'] = {'KHR_lights_punctual': {'lights': [_light]}}
      _document['nodes'].append({'extensions': {'KHR_lights_punctual': _node or {'light': 0}}})
      _document['scenes'][0]['nodes'].append(1)
    return Square(Change)
  ExpectFault('a directional light', WithLight({'type': 'directional'}), 'extensions.KHR_lights_punctual.lights[0].type', 'directional')
  ExpectFault('a negative intensity', WithLight({'type': 'point', 'intensity': -5}), 'extensions.KHR_lights_punctual.lights[0].intensity',
              'no less than 0')
  ExpectFault('a range of 0', WithLight({'type': 'point', 'range': 0}), 'extensions.KHR_lights_punctual.lights[0].range', 'above 0')
  ExpectFault('a colour over 1', WithLight({'type': 'point', 'color': [2, 1, 1]}), 'extensions.KHR_lights_punctual.lights[0].color', '0 to 1')
  ExpectFault('a cone out of order', WithLight({'type': 'spot', 'spot': {'innerConeAngle': 0.7, 'outerConeAngle': 0.6}}),
              'extensions.KHR_lights_punctual.lights[0].spot', 'inner < outer')
  ExpectFault('a node naming no light', WithLight({'type': 'point'}, {'light': 1}), 'nodes[1].extensions.KHR_lights_punctual.light',
              'names none')

  big = GltfPart()
  big.vertices = [((0.0, 0.0, 0.0), (0.0, 0.0, 1.0), 0)] * (BUDGET_VERTICES // 2 + 1)
  over = CheckBudget([('A', big), ('B', big)])
  Expect('over the budget', len(over) == 1 and over[0].startswith('B.glb'), f'{over}')

  names = OrderedNames()
  header = ('enum class StationPart : std::uint32_t\n{\n' + ''.join(f'  {name} = {at},\n' for at, name in enumerate(names)) +
            f'}};\ninline constexpr std::uint32_t STATION_PART_COUNT = {len(names)};\n'
            'STATION_PART_NAMES = {' + ', '.join(f'"{name}"' for name in names) + '};\n'
            + ''.join(f'inline constexpr std::string_view STATION_{node.upper()}_NODE = "{node}";\n'
                      for node in sorted({node for nodes in REQUIRED_NODES.values() for node in nodes}))
            + 'STATION_REQUIRED_NODES = {{\n'
            + ''.join(f'  {{StationPart::{part}, STATION_{node.upper()}_NODE}},\n' for part, nodes in REQUIRED_NODES.items() for node in nodes)
            + '}};\n')
  Expect('the header', not CheckHeader(header), f'{CheckHeader(header)}')
  Expect('a header with a name out of order', CheckHeader(header.replace('"Keel", "DepotTier"', '"DepotTier", "Keel"')))
  Expect('a header with a number changed', CheckHeader(header.replace('Keel = 0', 'Keel = 30')))
  Expect('a header without a required node', CheckHeader(header.replace('  {StationPart::DockArm, STATION_BERTH_NODE},\n', '')))
  Expect('a header without a Top', CheckHeader(header.replace('  {StationPart::HabitatRing, STATION_TOP_NODE},\n', '')))

  # D318: a part without its Top, or a socket, is refused; and a Top or a socket stands on the spire's axis.
  top = ReadGltf(Square(lambda _document: (_document['nodes'].append({'name': 'Top', 'translation': [0, 13, 0]}),
                                           _document['scenes'][0]['nodes'].append(1))))
  Expect('a missing Top', CheckAttaches([('HabitatRing', part)], REQUIRED_NODES) == ['HabitatRing.glb has no node named Top, which the game '
                                                                                     'places parts and ships by'])
  Expect('a Top', not CheckAttaches([('HabitatRing', top)], REQUIRED_NODES))
  Expect('a missing socket', CheckAttaches([('LabCore', top)], REQUIRED_NODES) ==
         [f'LabCore.glb has no node named {node}, which the game places parts and ships by' for node in ('Boom1', 'Boom2', 'Boom3')])
  aside = ReadGltf(Square(lambda _document: (_document['nodes'].append({'name': 'Top', 'translation': [2, 13, 0]}),
                                             _document['scenes'][0]['nodes'].append(1))))
  Expect('a Top off the axis', len(CheckOnAxis([('HabitatRing', aside)])) == 1 and not CheckOnAxis([('HabitatRing', top)]))

  # ADR-079: a part's images, their wraps and the materials they serve; and each texture refusal, by where it is.
  textured = ReadGltf(Textured(Png(5, 3)))
  Expect('a textured part', textured.images == [(5, 3)] and textured.textures == {(0, 0): (0, (1, 2))} and
         textured.colors == {0: (0.5, 0.5, 0.5)} and len(textured.uvs) == 4 and Near(textured.uvs[2], (1.0, 0.0)),
         f'{textured.images} {textured.textures} {textured.colors} {textured.uvs}')
  # Each material of a part carries its own images: the hull one image and the panel another, in the same part.
  def TwoMaterials(_document):
    primitive = dict(_document['meshes'][0]['primitives'][0])
    primitive['material'] = 1
    _document['meshes'][0]['primitives'].append(primitive)
    _document['materials'].append({'name': 'panel', 'pbrMetallicRoughness': {'baseColorFactor': [0.3, 0.3, 0.3, 1.0],
                                                                            'baseColorTexture': {'index': 1}}})
    _document['textures'].append({'source': 1, 'sampler': 0})
    _document['images'].append({'bufferView': 4, 'mimeType': 'image/png'})
  two = ReadGltf(Textured(Png(5, 3), TwoMaterials))
  Expect('two materials, two images', two.images == [(5, 3), (5, 3)] and two.textures == {(0, 0): (0, (1, 2)), (1, 0): (1, (1, 2))},
         f'{two.images} {two.textures}')
  def TwoHulls(_document):
    TwoMaterials(_document)
    _document['materials'][1]['name'] = 'hull'
    _document['materials'][1]['pbrMetallicRoughness']['baseColorFactor'] = [0.5, 0.5, 0.5, 1.0]
  ExpectFault('one material, two images', Textured(Png(5, 3), TwoHulls), 'meshes[0].primitives[1].material',
              'hull takes two base colour images in this part')
  ExpectFault('a JPEG', Textured(Png(5, 3), _mimeType='image/jpeg'), 'images[0].mimeType', 'not JPEG')
  ExpectFault('no TEXCOORD_0', Textured(Png(5, 3), _uvs=False), 'meshes[0].primitives[0].attributes', 'no TEXCOORD_0')
  ExpectFault('an oversize image', Textured(Png(2049, 1)), 'images[0]', '2049 x 1 pixels, over the 2048')
  ExpectFault('a second coordinate set', Textured(Png(5, 3), Set(['materials', 0, 'pbrMetallicRoughness', 'baseColorTexture', 'texCoord'], 1)),
              'materials[0].pbrMetallicRoughness.baseColorTexture.texCoord', 'TEXCOORD_0 alone')
  ExpectFault('a moved texture', Textured(Png(5, 3), Set(['materials', 0, 'pbrMetallicRoughness', 'baseColorTexture', 'extensions'],
                                                         {'KHR_texture_transform': {}})), 'materials[0].pbrMetallicRoughness.baseColorTexture.extensions',
              'KHR_texture_transform')
  ExpectFault('a glowing image', Textured(Png(5, 3), Set(['materials', 0], {'name': 'glow', 'emissiveFactor': [0.2, 0.5, 1],
                                                                         'emissiveTexture': {'index': 0}})), '', 'a glow part takes no image')
  ExpectFault('a bad CRC', Textured(Png(5, 3)[:-5] + b'\0' + Png(5, 3)[-4:]), 'images[0]', 'CRC')

  slab = ReadGltf((Path(__file__).resolve().parents[2] / 'Tests' / 'NeuronClientTests' / 'Fixtures' / 'TexturedSlab.glb').read_bytes())
  Expect('the textured slab fixture', slab.images == [(128, 128)] * 3 and set(slab.textures) == {(0, 0), (0, 1), (0, 2)} and len(slab.uvs) == 24,
         f'{slab.images} {slab.textures}')

  wrong, parts = CheckAll(MODELS)
  Expect('the committed files', not wrong and len(parts) == len(names), f'{wrong}')

  for failure in g_failures:
    print(f'error: {failure}', file=sys.stderr)
  if g_failures:
    return 1
  print('TestCheck: every case as expected.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
