"""A part's file read whole and written again, for the edits Blender would not make exactly.

A round trip through Blender splits vertices (Tools/StationModels/README.md, section 2) and rounds a colour to 32 bits.
An edit that only changes a colour, drops a light or moves faces from one material to another is made here instead:
the file's numbers that the edit does not name are written back as they were read.

It reads what the parts' files hold and no more: one binary buffer, whole accessors of floats and unsigned indices,
triangles, the four attributes POSITION, NORMAL, TEXCOORD_0 and TANGENT, and PNG images in buffer views.
"""

import json
import struct

import numpy as np

MAGIC = 0x46546C67
JSON_CHUNK = 0x4E4F534A
BIN_CHUNK = 0x004E4942
FLOAT = 5126
INDEX_TYPES = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32}
WIDTHS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
ATTRIBUTES = ('POSITION', 'NORMAL', 'TEXCOORD_0', 'TANGENT')
ARRAY_BUFFER = 34962
ELEMENT_ARRAY_BUFFER = 34963


def ReadChunks(_path):
  """The file's JSON, as a dict, and its binary chunk."""
  data = open(_path, 'rb').read()
  magic, version, total = struct.unpack_from('<III', data, 0)
  assert magic == MAGIC and version == 2 and total == len(data), f'{_path}: not a GLB 2 file'
  length, kind = struct.unpack_from('<II', data, 12)
  assert kind == JSON_CHUNK, f'{_path}: its first chunk is not JSON'
  document = json.loads(data[20:20 + length])
  at = 20 + length
  binary = b''
  if at < len(data):
    binary_length, kind = struct.unpack_from('<II', data, at)
    assert kind == BIN_CHUNK, f'{_path}: its second chunk is not binary'
    binary = data[at + 8:at + 8 + binary_length]
  return document, binary


def WriteChunks(_path, _document, _binary):
  """Writes the JSON as the files' own writer does, compact and padded with spaces, and the binary chunk after it."""
  text = json.dumps(_document, separators=(',', ':')).encode()
  text += b' ' * (-len(text) % 4)
  binary = _binary + b'\0' * (-len(_binary) % 4)
  total = 12 + 8 + len(text) + (8 + len(binary) if binary else 0)
  with open(_path, 'wb') as out:
    out.write(struct.pack('<III', MAGIC, 2, total))
    out.write(struct.pack('<II', len(text), JSON_CHUNK))
    out.write(text)
    if binary:
      out.write(struct.pack('<II', len(binary), BIN_CHUNK))
      out.write(binary)


class Primitive:
  """One material's triangles of a mesh: its attributes, a row a vertex, and its indices, three a triangle."""

  def __init__(self, _material, _attributes, _indices):
    self.material = _material
    self.attributes = _attributes
    self.indices = _indices

  def Triangles(self):
    return self.indices.reshape(-1, 3)

  def Compact(self):
    """Drops the vertices no triangle names."""
    used = np.unique(self.indices)
    renumber = np.zeros(len(self.attributes['POSITION']), dtype=np.uint32)
    renumber[used] = np.arange(len(used), dtype=np.uint32)
    self.attributes = {name: rows[used] for name, rows in self.attributes.items()}
    self.indices = renumber[self.indices]


class Glb:
  """A part's file: its JSON, each mesh's primitives as arrays, and its images' bytes."""

  def __init__(self, _path):
    self.document, binary = ReadChunks(_path)
    document = self.document
    assert len(document.get('buffers', [])) == 1 and 'uri' not in document['buffers'][0], f'{_path}: one buffer, inside the file'

    def View(_index):
      view = document['bufferViews'][_index]
      assert 'byteStride' not in view, f'{_path}: a strided buffer view'
      start = view.get('byteOffset', 0)
      return binary[start:start + view['byteLength']]

    def Rows(_index, _types):
      accessor = document['accessors'][_index]
      assert 'sparse' not in accessor and accessor['componentType'] in _types, f'{_path}: accessor {_index}'
      width = WIDTHS[accessor['type']]
      kind = _types[accessor['componentType']]
      start = accessor.get('byteOffset', 0)
      rows = np.frombuffer(View(accessor['bufferView']), dtype=kind, count=accessor['count'] * width, offset=start)
      return rows.reshape(accessor['count'], width).copy() if width > 1 else rows.copy()

    self.meshes = []
    for mesh in document.get('meshes', []):
      primitives = []
      for primitive in mesh['primitives']:
        assert primitive.get('mode', 4) == 4 and set(primitive['attributes']) <= set(ATTRIBUTES), f'{_path}: a primitive it does not read'
        attributes = {name: Rows(primitive['attributes'][name], {FLOAT: np.float32}) for name in ATTRIBUTES if name in primitive['attributes']}
        primitives.append(Primitive(primitive['material'], attributes, Rows(primitive['indices'], INDEX_TYPES).astype(np.uint32)))
      self.meshes.append(primitives)
    self.images = [View(image['bufferView']) for image in document.get('images', [])]

  def Write(self, _path):
    document = dict(self.document)
    accessors = []
    views = []
    binary = bytearray()

    def AddView(_bytes, _target):
      binary.extend(b'\0' * (-len(binary) % 4))
      view = {'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(_bytes)}
      if _target is not None:
        view['target'] = _target
      binary.extend(_bytes)
      views.append(view)
      return len(views) - 1

    def AddAccessor(_rows, _component, _kind, _target, _bounds=False):
      accessor = {'bufferView': AddView(_rows.tobytes(), _target), 'componentType': _component, 'count': len(_rows), 'type': _kind}
      if _bounds:
        accessor['min'] = [float(value) for value in _rows.min(axis=0)]
        accessor['max'] = [float(value) for value in _rows.max(axis=0)]
      accessors.append(accessor)
      return len(accessors) - 1

    kinds = {'POSITION': 'VEC3', 'NORMAL': 'VEC3', 'TEXCOORD_0': 'VEC2', 'TANGENT': 'VEC4'}
    meshes = []
    for mesh, primitives in zip(self.document.get('meshes', []), self.meshes):
      written = []
      for primitive in primitives:
        attributes = {}
        for name in ATTRIBUTES:
          if name in primitive.attributes:
            rows = np.ascontiguousarray(primitive.attributes[name], dtype=np.float32)
            attributes[name] = AddAccessor(rows, FLOAT, kinds[name], ARRAY_BUFFER, name == 'POSITION')
        wide = len(primitive.attributes['POSITION']) > 65535
        indices = np.ascontiguousarray(primitive.indices, dtype=np.uint32 if wide else np.uint16)
        written.append({'attributes': attributes, 'indices': AddAccessor(indices, 5125 if wide else 5123, 'SCALAR', ELEMENT_ARRAY_BUFFER),
                        'material': primitive.material, 'mode': 4})
      meshes.append({**mesh, 'primitives': written})
    if meshes:
      document['meshes'] = meshes
    if self.images:
      document['images'] = [{**image, 'bufferView': AddView(data, None)} for image, data in zip(self.document['images'], self.images)]
    document['accessors'] = accessors
    document['bufferViews'] = views
    document['buffers'] = [{'byteLength': len(binary) + (-len(binary) % 4)}]
    WriteChunks(_path, document, bytes(binary))
