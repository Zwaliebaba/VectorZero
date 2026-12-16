"""A textured part made in Blender as README section 8 says, exported as the README says, and its round trip (ADR-079, D320).

usage: python3 Tools/StationModels/TexturedPart.py [--keep DIR]

It needs Blender as a Python module (requirements.txt). It builds a part of one hull material in an empty scene: a slab
with a base colour image of panels and seams multiplied by the hull's colour through a Mix node set to Multiply, an
emission image of windows, and a normal map of the seams' grooves through a Normal Map node; its coordinates are a box
projection. It exports the part with EXPORT_SETTINGS, reads the file as the game does (GltfModel.py), and checks that the
images, the factors, the coordinates and the tangents came through. Then it imports the file into an empty scene, exports
it again with the same settings and says what Blender changed between the two. Render.py's Textured picture draws the
same part, imported from the file this writes. It fails unless every check holds.
"""

import argparse
import math
import struct
import sys
import tempfile
import zlib
from pathlib import Path

import bpy
import bmesh  # after bpy, which makes it importable

sys.path.insert(0, str(Path(__file__).resolve().parent))

from GltfModel import POSITION_FORMAT, TANGENT_FORMAT, UV_FORMAT, Document, ReadGltf  # noqa: E402
from MakeTextureMeasure import Images  # noqa: E402

# README section 8: the export settings a textured part takes. Images: PNG is 'AUTO' for images that are PNG already.
EXPORT_SETTINGS = {
  'export_format': 'GLB',
  'export_yup': True,
  'export_apply': True,
  'export_normals': True,
  'export_texcoords': True,
  'export_tangents': True,
  'export_materials': 'EXPORT',
  'export_image_format': 'AUTO',
  'export_cameras': False,
  'export_lights': True,
}
HULL = (0.42, 0.45, 0.5)           # the slab's hull colour, which the base colour image multiplies
WINDOWS = (1.0, 0.85, 0.6)         # the emission's factor, which the emission image multiplies
NORMAL_STRENGTH = 0.8              # the Normal Map node's strength: the normal map's scale
SLAB = (24.0, 6.0, 10.0)           # its size along Blender's x, y and z, in metres
TILE_METERS = 8.0
IMAGE_PIXELS = 512
SEAM_PIXELS = 8              # 12.5 cm: wide enough to be seen in Render.py's picture


def DecodePng(_bytes):
  """An 8-bit RGB or RGBA PNG's (width, height, rows of RGB bytes), for comparing images; not the game's reader."""
  at = 8
  data = b''
  while True:
    length, kind = struct.unpack_from('>I4s', _bytes, at)
    body = _bytes[at + 8:at + 8 + length]
    at += 12 + length
    if kind == b'IHDR':
      width, height, depth, color = struct.unpack('>IIBB', body[:10])
      if depth != 8 or color not in (2, 6):
        raise ValueError(f'{depth} bits of colour type {color}: only 8-bit RGB and RGBA are compared')
      step = 3 if color == 2 else 4
    elif kind == b'IDAT':
      data += body
    elif kind == b'IEND':
      break
  raw = zlib.decompress(data)
  stride = width * step
  rows = []
  previous = bytearray(stride)
  for y in range(height):
    kind = raw[y * (stride + 1)]
    line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
    for x in range(stride):
      a = line[x - step] if x >= step else 0
      b = previous[x]
      c = previous[x - step] if x >= step else 0
      if kind == 1:
        line[x] = (line[x] + a) & 0xFF
      elif kind == 2:
        line[x] = (line[x] + b) & 0xFF
      elif kind == 3:
        line[x] = (line[x] + (a + b) // 2) & 0xFF
      elif kind == 4:
        p = a + b - c
        pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
        line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 0xFF
    previous = line
    rows.append(bytes(line[i] for i in range(stride) if i % step < 3) if step == 4 else bytes(line))
  return width, height, rows


def Image(_name, _png, _directory, _linear):
  path = _directory / f'{_name}.png'
  path.write_bytes(_png)
  image = bpy.data.images.load(str(path))
  image.name = _name
  if _linear:
    image.colorspace_settings.name = 'Non-Color'
  image.pack()
  return image


def Material(_directory):
  """The hull material as README section 8 sets it up."""
  base, emission, normal = Images(IMAGE_PIXELS, 3, SEAM_PIXELS)
  material = bpy.data.materials.new('hull')
  material.use_nodes = True
  tree = material.node_tree
  shader = tree.nodes['Principled BSDF']
  shader.inputs['Metallic'].default_value = 0.0
  shader.inputs['Roughness'].default_value = 0.6

  def Multiplied(_image, _color):
    # Image Texture -> Mix (Color, Multiply, Factor 1) with the colour in B: Blender writes the colour as the factor.
    texture = tree.nodes.new('ShaderNodeTexImage')
    texture.image = _image
    mix = tree.nodes.new('ShaderNodeMix')
    mix.data_type = 'RGBA'
    mix.blend_type = 'MULTIPLY'
    mix.inputs['Factor'].default_value = 1.0
    tree.links.new(texture.outputs['Color'], mix.inputs[6])
    mix.inputs[7].default_value = (*_color, 1.0)
    return mix.outputs[2]

  tree.links.new(Multiplied(Image('panels', base, _directory, False), HULL), shader.inputs['Base Color'])
  tree.links.new(Multiplied(Image('windows', emission, _directory, False), WINDOWS), shader.inputs['Emission Color'])
  shader.inputs['Emission Strength'].default_value = 1.0
  grooves = tree.nodes.new('ShaderNodeTexImage')
  grooves.image = Image('grooves', normal, _directory, True)
  mapped = tree.nodes.new('ShaderNodeNormalMap')
  mapped.inputs['Strength'].default_value = NORMAL_STRENGTH
  tree.links.new(grooves.outputs['Color'], mapped.inputs['Color'])
  tree.links.new(mapped.outputs['Normal'], shader.inputs['Normal'])
  return material


def Build(_directory):
  """The textured slab, made in an empty scene and exported to _directory/Textured.glb: the path."""
  bpy.ops.wm.read_factory_settings(use_empty=True)
  mesh = bpy.data.meshes.new('Textured')
  shape = bmesh.new()
  bmesh.ops.create_cube(shape, size=1.0)
  for vertex in shape.verts:
    vertex.co.x *= SLAB[0]
    vertex.co.y *= SLAB[1]
    vertex.co.z *= SLAB[2]
  uvs = shape.loops.layers.uv.new('UVMap')
  # A box projection along each face's normal, an image every TILE_METERS, v down the image as glTF's runs.
  for face in shape.faces:
    nx, ny, nz = (abs(value) for value in face.normal)
    for loop in face.loops:
      x, y, z = loop.vert.co
      u, v = (y, z) if nx >= ny and nx >= nz else (x, z) if ny >= nz else (x, y)
      loop[uvs].uv = (u / TILE_METERS + 0.5, v / TILE_METERS + 0.5)
  shape.to_mesh(mesh)
  shape.free()
  mesh.materials.append(Material(_directory))
  part = bpy.data.objects.new('Textured', mesh)
  bpy.context.scene.collection.objects.link(part)
  path = _directory / 'Textured.glb'
  bpy.ops.export_scene.gltf(filepath=str(path), **EXPORT_SETTINGS)
  return path


def Reexport(_path):
  """_path imported into an empty scene and exported again with EXPORT_SETTINGS: the new file's path."""
  bpy.ops.wm.read_factory_settings(use_empty=True)
  bpy.ops.import_scene.gltf(filepath=str(_path))
  again = _path.with_name('Again.glb')
  bpy.ops.export_scene.gltf(filepath=str(again), **EXPORT_SETTINGS)
  return again


def Corners(_document):
  """Every corner of the file's one primitive: (position, normal, uv, tangent)."""
  attributes = _document.meshes[0]['primitives'][0]['attributes']
  positions = _document.Elements(_document.accessors[attributes['POSITION']], 'POSITION', POSITION_FORMAT)
  normals = _document.Elements(_document.accessors[attributes['NORMAL']], 'NORMAL', POSITION_FORMAT)
  uvs = _document.Elements(_document.accessors[attributes['TEXCOORD_0']], 'TEXCOORD_0', UV_FORMAT)
  tangents = _document.Elements(_document.accessors[attributes['TANGENT']], 'TANGENT', TANGENT_FORMAT)
  return sorted(zip(positions, normals, uvs, tangents))


def PngOf(_document, _at):
  view = _document.views[_document.images[_at]['bufferView']]
  return _document.binary[view.get('byteOffset', 0):view.get('byteOffset', 0) + view['byteLength']]


def Main():
  parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
  parser.add_argument('--keep', type=Path, help='a folder to keep the files in')
  arguments = parser.parse_args()
  directory = Path(arguments.keep or tempfile.mkdtemp(prefix='TexturedPart-'))
  directory.mkdir(parents=True, exist_ok=True)
  failures = []

  def Expect(_what, _held, _detail=''):
    print(f'{"ok" if _held else "FAILED"}: {_what}{": " + _detail if _detail else ""}')
    if not _held:
      failures.append(_what)

  path = Build(directory)
  data = path.read_bytes()
  part = ReadGltf(data)
  document = Document(data)
  material = document.materials[0]
  Expect('the game reads the file', True, f'{len(part.vertices)} vertices, {len(part.indices) // 3} triangles, images {part.images}')
  Expect('three images, PNG inside the .glb',
         len(document.images) == 3 and all(image.get('mimeType') == 'image/png' and 'bufferView' in image for image in document.images))
  factor = material['pbrMetallicRoughness'].get('baseColorFactor', [])
  Expect('the Mix node wrote the hull colour as the factor', all(abs(a - b) < 1e-6 for a, b in zip(factor, (*HULL, 1.0))), f'{factor}')
  emissive = material.get('emissiveFactor', [])
  Expect('the emission factor is the windows colour', all(abs(a - b) < 1e-6 for a, b in zip(emissive, WINDOWS)), f'{emissive}')
  scale = material.get('normalTexture', {}).get('scale', 1.0)
  Expect('the Normal Map node\'s strength is the scale', abs(scale - NORMAL_STRENGTH) < 1e-6, f'{scale}')
  Expect('the part reads its slots', set(part.textures) == {0, 1, 2} and all(texture[2] == 1 for texture in part.textures.values()),
         f'{part.textures}')
  sources = dict(zip(('panels', 'windows', 'grooves'), Images(IMAGE_PIXELS, 3, SEAM_PIXELS)))
  infos = (material['pbrMetallicRoughness']['baseColorTexture'], material['emissiveTexture'], material['normalTexture'])
  for name, info in zip(sources, infos):
    at = document.textures[info['index']]['source']
    Expect(f'the {name} image\'s pixels came through', DecodePng(PngOf(document, at))[2] == DecodePng(sources[name])[2])
    kept = 'kept the PNG as it was' if PngOf(document, at) == sources[name] else 're-encoded the PNG'
    print(f'  Blender {kept}: {len(sources[name])} bytes in, {len(PngOf(document, at))} written')
  corners = Corners(document)
  # glTF's v runs down the image: Blender's v up the image is 1 - v. The slab's top face, +Z in Blender, is +Y in glTF.
  top = [corner for corner in corners if corner[1][1] > 0.999]
  expected = [(position[0] / TILE_METERS + 0.5, 0.5 + position[2] / TILE_METERS) for position, _, _, _ in top]
  Expect('the top face\'s coordinates came through, v turned down the image',
         len(top) == 4 and all(abs(uv[0] - want[0]) < 1e-5 and abs(uv[1] - want[1]) < 1e-5 for (_, _, uv, _), want in zip(top, expected)),
         f'{[corner[2] for corner in top][:2]} against {expected[:2]}')
  # A tangent runs along +u: on the top face +u is +x, and the bitangent, up the image, -dp/dv, is -z in glTF.
  Expect('the top face\'s tangents run along +u, w = +1', all(abs(t[0] - 1.0) < 1e-4 and abs(t[3] - 1.0) < 1e-6 for _, _, _, t in top),
         f'{[corner[3] for corner in top][:2]}')
  Expect('every tangent is unit and at right angles to its face',
         all(abs(math.hypot(*t[:3]) - 1.0) < 1e-4 and abs(sum(a * b for a, b in zip(n, t[:3]))) < 1e-4 for _, n, _, t in corners))

  again = Reexport(path)
  second = Document(again.read_bytes())
  changes = []
  for key in ('baseColorFactor',):
    if second.materials[0]['pbrMetallicRoughness'].get(key) != material['pbrMetallicRoughness'].get(key):
      changes.append(f'{key} {material["pbrMetallicRoughness"].get(key)} became {second.materials[0]["pbrMetallicRoughness"].get(key)}')
  for key in ('emissiveFactor', 'normalTexture', 'emissiveTexture', 'doubleSided', 'extensions'):
    if second.materials[0].get(key) != material.get(key):
      changes.append(f'{key} {material.get(key)} became {second.materials[0].get(key)}')
  if second.samplers != document.samplers:
    changes.append(f'samplers {document.samplers} became {second.samplers}')
  pixelsSame = all(DecodePng(PngOf(second, at))[2] == DecodePng(PngOf(document, at))[2] for at in range(len(document.images)))
  if not pixelsSame:
    changes.append('an image\'s pixels')
  bytesSame = all(PngOf(second, at) == PngOf(document, at) for at in range(len(document.images)))
  if not bytesSame:
    changes.append('the images\' PNG bytes (the pixels are the same)' if pixelsSame else 'the images\' PNG bytes')
  secondCorners = Corners(second)
  if len(secondCorners) != len(corners):
    changes.append(f'{len(corners)} corners became {len(secondCorners)}')
  else:
    worst = max(max(abs(a - b) for a, b in zip(c[2] + c[3], d[2] + d[3])) for c, d in zip(corners, secondCorners))
    if worst > 0.0:
      changes.append(f'coordinates and tangents moved by at most {worst:.2e}')
  ReadGltf(again.read_bytes())
  Expect('the game reads the file Blender exported again', True)
  print('Blender changed, on importing and exporting again: ' + ('; '.join(changes) if changes else 'nothing'))
  print(f'files in {directory}')
  return 1 if failures else 0


if __name__ == '__main__':
  sys.exit(Main())
