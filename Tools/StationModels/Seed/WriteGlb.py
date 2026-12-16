"""Writes the parts as glTF binary files, one a part, from their triangles, the seed palette, the seed attach points and
the seed lights.

usage: python3 Tools/StationModels/Seed/WriteGlb.py OBJ_FOLDER    write GameData/Models/*.glb from C-28's OBJ files
       python3 Tools/StationModels/Seed/WriteGlb.py --relight   write them again from their own triangles, with the
                                                                seed lights (C-30), as Bake.py would

Run once, on 16 December 2026, from the OBJ files C-28 seeded (ADR-076), read by ObjModel.py, C-28's reader (ADR-077).
Running it again overwrites every hand edit in GameData/Models/. Bake.py calls Write too, after building the parts.

Each file is written so that the game's loader, and GltfModel.py, read back exactly the table it came from: every
number is a single as it is, the triangles are the table's in the table's order, one primitive a run of one material,
each primitive's vertices the corners it uses in the order it first uses them. The colours are the ones the game drew
the station in before the files gave them (GameApp/BaseStation.cpp's StationMaterials, since removed, of the default theme, to the
bit), and the attach points the ones GameApp's code held (BaseStation.cpp).

The seed lights (ADR-078, D319) are KHR_lights_punctual point lights, made from each part's lamp faces by one rule, so
that the cost the owner measures is real: the lamp faces that touch are a cluster; a cluster's faces are split by the
axis their normal is nearest, +X to -Z; each side with at least SIDE_SHARE of its cluster's area has one light, at its
centroid, LIGHT_OUT_METERS out along that axis, in the lamp's colour. A lit band is taken to shine as a lit sign does at
night, some 320 cd/m^2, which sends LAMP_LUMENS_PER_SQUARE_METER out of each square metre of it; its light goes into the
half of space its side faces, so its intensity is the side's flux over 2 pi steradians. The owner tunes them in Blender.
"""

import json
import math
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))

from GltfModel import MATERIAL_NAMES  # noqa: E402
from PartNames import PART_IDS, PART_NOTES  # noqa: E402

ROOT = HERE.parents[2]
MODELS = ROOT / 'GameData' / 'Models'


def Single(_bits):
  return struct.unpack('<f', struct.pack('<I', _bits))[0]


# StationMaterials(DEFAULT_THEME), as the game computed it, bit for bit (hull, panel, glass, lamp, truss, accent).
PALETTE = {
  'hull': (Single(0x3e1ecf2d), Single(0x3e3d120b), Single(0x3e551625)),
  'panel': (Single(0x3d6fcf1e), Single(0x3d927d1b), Single(0x3dac81ba)),
  'glass': (Single(0x3b709c42), Single(0x3be37378), Single(0x3c55c259)),
  'lamp': (Single(0x3f2a3443), Single(0x3ee3ea1f), Single(0x3e2f9270)),
  'truss': (Single(0x3e8997e6), Single(0x3ea488ad), Single(0x3eb9f586)),
  'accent': (Single(0x3e42d9f3), Single(0x3ea327de), Single(0x3ed70e9c)),
}
# The Shield's glow, for Blender's eye only: the game draws it in GameApp/ShieldGlow.h's SHIELD_GLOW_COLOR and reads no
# colour of the glow material.
GLOW_DISPLAY = (0.0, 1.0, 0.835)
# How rough and how metallic each material looks in Blender and Render.py's pictures; the game reads neither.
SURFACE = {'hull': (0.55, 0.35), 'panel': (0.35, 0.6), 'glass': (0.08, 0.0), 'lamp': (0.5, 0.0), 'truss': (0.6, 0.5),
           'accent': (0.5, 0.2), 'glow': (1.0, 0.0)}

HALF = math.sqrt(0.5)

# The seed lights (ADR-078): see the module's note.
SIDE_SHARE = 0.2
LIGHT_OUT_METERS = 0.5
LAMP_LUMENS_PER_SQUARE_METER = 1_000.0
AXES = ((1.0, 0.0, 0.0), (-1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, -1.0, 0.0), (0.0, 0.0, 1.0), (0.0, 0.0, -1.0))


def SeedLights(_vertices, _indices):
  """The part's seed lights: (position, colour, intensity in candela), in the order of the clusters' first faces."""
  lamp = MATERIAL_NAMES.index('lamp')
  parent = {}

  def Find(_key):
    while parent.setdefault(_key, _key) != _key:
      parent[_key] = parent[parent[_key]]
      _key = parent[_key]
    return _key

  def Key(_index):
    return tuple(round(value, 4) for value in _vertices[_index][0])

  triangles = [_indices[at:at + 3] for at in range(0, len(_indices), 3) if _vertices[_indices[at]][2] == lamp]
  for triangle in triangles:
    first = Find(Key(triangle[0]))
    for index in triangle[1:]:
      parent[Find(Key(index))] = first
  clusters = {}
  for triangle in triangles:
    a, b, c = (_vertices[index][0] for index in triangle)
    u = [b[axis] - a[axis] for axis in range(3)]
    v = [c[axis] - a[axis] for axis in range(3)]
    cross = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    area = 0.5 * math.sqrt(sum(value * value for value in cross))
    if area == 0.0:
      continue
    side = max(range(len(AXES)), key=lambda _side: sum(cross[axis] * AXES[_side][axis] for axis in range(3)))
    sides = clusters.setdefault(Find(Key(triangle[0])), {})
    moments = sides.setdefault(side, [0.0, [0.0, 0.0, 0.0]])
    moments[0] += area
    for axis in range(3):
      moments[1][axis] += area * (a[axis] + b[axis] + c[axis]) / 3.0
  brightest = max(PALETTE['lamp'])
  color = [round(channel / brightest, 6) for channel in PALETTE['lamp']]
  lights = []
  for sides in clusters.values():
    total = sum(area for area, _ in sides.values())
    for side, (area, moment) in sorted(sides.items()):
      if area < SIDE_SHARE * total:
        continue
      position = [round(moment[axis] / area + LIGHT_OUT_METERS * AXES[side][axis], 4) for axis in range(3)]
      intensity = round(LAMP_LUMENS_PER_SQUARE_METER * area / (2.0 * math.pi), 1)
      lights.append((position, color, intensity))
  return lights


def Turn(_degrees):
  """The rotation (x, y, z, w) that turns _degrees about +Y, right-handed: the node's -Z is the direction it turns to."""
  half = math.radians(_degrees) * 0.5
  return (0.0, math.sin(half), 0.0, math.cos(half))


# Where things stand on each part, in the part's own space: a named empty node, its position and its rotation (x, y, z,
# w), whose -Z is the direction the game reads (README section 4). The seed values are the numbers GameApp's code held.
ATTACHES = {
  # How far up the spire each stacking part takes, its Top on the axis; a repeated part's Top also turns the next one.
  'Keel': [('Top', (0.0, 44.0, 0.0), Turn(0.0))],
  'Collar': [('Top', (0.0, 14.0, 0.0), Turn(0.0))],
  'BuildFrame': [('Top', (0.0, 20.0, 0.0), Turn(0.0))],
  'DepotTier': [('Top', (0.0, 20.0, 0.0), Turn(60.0)), ('Tank1', (0.0, 0.0, 0.0), Turn(0.0)), ('Tank2', (0.0, 0.0, 0.0), Turn(180.0))],
  'ShipyardEnd': [('Top', (0.0, 3.0, 0.0), Turn(0.0))],
  'ShipyardBay': [('Top', (0.0, 42.0, 0.0), Turn(0.0)), ('Frame', (0.0, 21.0, 0.0), (HALF, 0.0, 0.0, HALF))],
  'HabitatRing': [('Top', (0.0, 13.0, 0.0), Turn(0.0))],
  'DockHub': [('Top', (0.0, 12.0, 0.0), Turn(0.0)), ('Arm', (0.0, 0.0, 0.0), Turn(0.0))],
  # A Dock arm's berth: a ship's tail stands at the point, its nose along +X.
  'DockArm': [('Berth', (55.0, 6.0, 0.0), (0.0, -HALF, 0.0, HALF))],
  # Command's lock: the middle of its face, the face toward +Z.
  'CommandCore': [('Top', (0.0, 36.0, 0.0), Turn(0.0)), ('Lock', (0.0, 15.0, 36.0), (0.0, 1.0, 0.0, 0.0))],
  'CommandDeck': [('Top', (0.0, 12.0, 0.0), Turn(0.0))],
  'CommandCap': [('Top', (0.0, 8.0, 0.0), Turn(0.0))],
  'LabCore': [('Top', (0.0, 24.0, 0.0), Turn(0.0)), ('Boom1', (0.0, 6.5, 0.0), Turn(0.0)), ('Boom2', (0.0, 12.0, 0.0), Turn(180.0)),
              ('Boom3', (0.0, 17.5, 0.0), Turn(0.0))],
  'ArrayMast': [('Top', (0.0, 24.0, 0.0), Turn(90.0))],
  'ArrayTip': [('Top', (0.0, 40.0, 0.0), Turn(0.0))],
}


def GlbBytes(_name, _vertices, _indices):
  """One part: its vertices (position, normal, material number), its indices into them, three a triangle."""
  # Runs of one material, in order: each is a primitive.
  runs = []
  for at in range(0, len(_indices), 3):
    corners = [_vertices[index] for index in _indices[at:at + 3]]
    material = corners[0][2]
    if any(corner[2] != material for corner in corners):
      raise ValueError(f'{_name}: a triangle of two materials')
    if not runs or runs[-1][0] != material:
      runs.append((material, []))
    runs[-1][1].append(corners)
  used = sorted({material for material, _ in runs})
  materialAt = {material: at for at, material in enumerate(used)}

  binary = bytearray()
  views = []
  accessors = []

  def View(_data, _target):
    while len(binary) % 4:
      binary.append(0)
    views.append({'buffer': 0, 'byteOffset': len(binary), 'byteLength': len(_data), 'target': _target})
    binary.extend(_data)
    return len(views) - 1

  primitives = []
  for material, triangles in runs:
    local = {}
    order = []
    indices = []
    for corners in triangles:
      for position, normal, _ in corners:
        key = (struct.pack('<3f', *position), struct.pack('<3f', *normal))
        if key not in local:
          local[key] = len(order)
          order.append((position, normal))
        indices.append(local[key])
    positions = b''.join(struct.pack('<3f', *position) for position, _ in order)
    normals = b''.join(struct.pack('<3f', *normal) for _, normal in order)
    wide = len(order) > 0xFFFF
    packed = b''.join(struct.pack('<I' if wide else '<H', index) for index in indices)
    low = [min(position[axis] for position, _ in order) for axis in range(3)]
    high = [max(position[axis] for position, _ in order) for axis in range(3)]
    accessors.append({'bufferView': View(positions, 34962), 'componentType': 5126, 'count': len(order), 'type': 'VEC3',
                      'min': low, 'max': high})
    accessors.append({'bufferView': View(normals, 34962), 'componentType': 5126, 'count': len(order), 'type': 'VEC3'})
    accessors.append({'bufferView': View(packed, 34963), 'componentType': 5125 if wide else 5123, 'count': len(indices),
                      'type': 'SCALAR'})
    primitives.append({'attributes': {'POSITION': len(accessors) - 3, 'NORMAL': len(accessors) - 2},
                       'indices': len(accessors) - 1, 'material': materialAt[material], 'mode': 4})
  while len(binary) % 4:
    binary.append(0)

  materials = []
  for material in used:
    name = MATERIAL_NAMES[material]
    roughness, metallic = SURFACE[name]
    color = GLOW_DISPLAY if name == 'glow' else PALETTE[name]
    entry = {'name': name, 'pbrMetallicRoughness': {'baseColorFactor': [*color, 1.0], 'metallicFactor': metallic,
                                                     'roughnessFactor': roughness}}
    if name == 'lamp':
      entry['emissiveFactor'] = list(PALETTE['lamp'])
    materials.append(entry)

  nodes = [{'name': _name, 'mesh': 0}]
  for node, translation, rotation in ATTACHES.get(_name, []):
    nodes.append({'name': node, 'translation': list(translation), 'rotation': list(rotation)})
  lights = SeedLights(_vertices, _indices)
  for at, (position, _, _) in enumerate(lights):
    nodes.append({'name': f'Light{at + 1}', 'translation': position, 'extensions': {'KHR_lights_punctual': {'light': at}}})
  document = {
    'asset': {'version': '2.0', 'generator': 'Vector:Zero seed (Tools/StationModels/Seed/WriteGlb.py)',
              'extras': {'part': _name, 'note': PART_NOTES[_name]}},
    'scene': 0,
    'scenes': [{'nodes': list(range(len(nodes)))}],
    'nodes': nodes,
    'meshes': [{'name': _name, 'primitives': primitives}],
    'materials': materials,
    'accessors': accessors,
    'bufferViews': views,
    'buffers': [{'byteLength': len(binary)}],
  }
  if lights:
    document['extensionsUsed'] = ['KHR_lights_punctual']
    document['extensions'] = {'KHR_lights_punctual': {'lights': [{'type': 'point', 'color': color, 'intensity': intensity}
                                                                 for _, color, intensity in lights]}}
  text = json.dumps(document, separators=(',', ':')).encode('utf-8')
  text += b' ' * (-len(text) % 4)
  chunks = struct.pack('<II', len(text), 0x4E4F534A) + text + struct.pack('<II', len(binary), 0x004E4942) + bytes(binary)
  return struct.pack('<III', 0x46546C67, 2, 12 + len(chunks)) + chunks


def Write(_parts):
  """_parts: (name, vertices, indices) for every part, in the order of their numbers."""
  MODELS.mkdir(parents=True, exist_ok=True)
  for name, vertices, indices in _parts:
    (MODELS / f'{name}.glb').write_bytes(GlbBytes(name, vertices, indices))


def Relight():
  """Every committed part written again from its own triangles, read as the game reads them, with the seed lights."""
  from GltfModel import ReadGltf
  parts = []
  for name, _ in sorted(PART_IDS.items(), key=lambda item: item[1]):
    part = ReadGltf((MODELS / f'{name}.glb').read_bytes())
    parts.append((name, part.vertices, part.indices))
  Write(parts)
  print(f'Wrote {len(parts)} parts to {MODELS.relative_to(ROOT).as_posix()}/ with their seed lights.')
  return 0


def Main():
  if len(sys.argv) != 2:
    print(__doc__, file=sys.stderr)
    return 2
  if sys.argv[1] == '--relight':
    return Relight()
  from ObjModel import ReadObj
  folder = Path(sys.argv[1])
  parts = []
  for name, _ in sorted(PART_IDS.items(), key=lambda item: item[1]):
    part = ReadObj((folder / f'{name}.obj').read_text(encoding='utf-8'))
    parts.append((name, part.vertices, part.indices))
  Write(parts)
  print(f'Wrote {len(parts)} parts to {MODELS.relative_to(ROOT).as_posix()}/.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
