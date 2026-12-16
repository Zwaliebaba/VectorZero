"""Writes the parts as OBJ files, one a part, and the materials' MTL, from a table in the old baked layout ("VZM1").

usage: python3 Tools/StationModels/Seed/WriteObj.py TABLE.bin    write GameData/Models/ from that table

Run once, on 16 December 2026, from NeuronClient/Model/StationParts.bin as the scripts here last baked it (ADR-076).
Running it again overwrites every hand edit in GameData/Models/. Bake.py calls it too, after building the parts.

Each file is written so that the game's loader, and ObjModel.py, read back exactly the table it came from: every
number is the shortest decimal that reads back as the same single, the positions and normals are each written once in
the order the table first uses them (and a position again for a face whose vertices another face uses, which Blender's
importer would otherwise drop), and the faces are the table's triangles in the table's order, each corner naming
its own normal.
"""

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))

from ObjModel import MATERIAL_NAMES  # noqa: E402
from PartNames import PART_IDS, PART_NOTES  # noqa: E402

ROOT = HERE.parents[2]
MODELS = ROOT / 'GameData' / 'Models'

HEADER = struct.Struct('<4sIII')
PART = struct.Struct('<IIIi3f3fII')
VERTEX = struct.Struct('<3f3fI')
INDEX = struct.Struct('<I')


def F32(_value):
  return struct.unpack('<f', struct.pack('<f', _value))[0]


def Number(_value):
  """The shortest decimal that reads back, through a double and then a single, as the single _value."""
  for digits in range(1, 10):
    text = f'{_value:.{digits}g}'
    if struct.pack('<f', F32(float(text))) == struct.pack('<f', _value):
      return text
  raise ValueError(f'{_value!r} has no decimal of 9 digits that reads back')


def Srgb(_display):
  """The light a channel stands for, from the channel as a display shows it: NeuronClient/Color.h's LinearFromDisplay."""
  return _display / 12.92 if _display <= 0.04045 else ((_display + 0.055) / 1.055) ** 2.4


# The colours the game draws each material in (GameApp/BaseStation.cpp, StationMaterials, from NeuronClient/Ui.h's
# DEFAULT_THEME), and the Shield's glow (GameApp/ShieldGlow.h): so that the parts look in Blender as they do in the game.
THEME_SHADES = {
  'hull': ((0.694, 0.753, 0.796), 0.62),    # standing
  'panel': ((0.639, 0.706, 0.765), 0.42),   # mutedText
  'glass': ((0.047, 0.078, 0.118), 1.0),    # background
  'lamp': ((0.835, 0.698, 0.451), 1.0),     # needs
  'truss': ((0.694, 0.753, 0.796), 0.80),   # standing
  'accent': ((0.557, 0.706, 0.800), 0.85),  # accent
}
GLOW_COLOR = (0.0, 1.0, 0.835)


def MtlText():
  lines = [
    '# The seven materials of the station and the ships, by the names the game reads (ADR-076). A part names them with',
    '# usemtl; the game reads the name alone, and the colour here is only for Blender, the one the game draws it in.',
    '# A part is all glow or has none: glow is the Shield\'s light, drawn added over the solids.',
  ]
  for name in MATERIAL_NAMES:
    if name == 'glow':
      color = GLOW_COLOR
    else:
      display, share = THEME_SHADES[name]
      color = tuple(Srgb(channel * share) for channel in display)
    lines += ['', f'newmtl {name}', f'Kd {color[0]:.4f} {color[1]:.4f} {color[2]:.4f}', 'Ka 0.0000 0.0000 0.0000',
              'Ks 0.0000 0.0000 0.0000', 'd 1.0', 'illum 1']
  return '\n'.join(lines) + '\n'


def ObjText(_name, _vertices, _indices):
  """One part: its vertices (position, normal, material), its indices into them, three a triangle."""
  positions = {}
  normals = {}
  for position, normal, _ in (_vertices[index] for index in _indices):
    positions.setdefault(struct.pack('<3f', *position), position)
    normals.setdefault(struct.pack('<3f', *normal), normal)
  positionAt = {key: at for at, key in enumerate(positions, start=1)}
  normalAt = {key: at for at, key in enumerate(normals, start=1)}
  points = list(positions.values())
  # Blender's importer keeps one face of those that use the same vertices, so the back of a card two faces thick would
  # be lost: a face whose vertices another face already uses gets copies of its own. The loader shares corners by value,
  # so the copies give the same table.
  faces = []
  used = set()
  for at in range(0, len(_indices), 3):
    corners = [_vertices[index] for index in _indices[at:at + 3]]
    numbers = [positionAt[struct.pack('<3f', *corner[0])] for corner in corners]
    if frozenset(numbers) in used:
      numbers = []
      for corner in corners:
        points.append(corner[0])
        numbers.append(len(points))
    used.add(frozenset(numbers))
    faces.append((corners, numbers))
  lines = [
    f'# {_name}: {PART_NOTES[_name]}.',
    '# Metres; +Y up the spire, a ship\'s nose toward -Z; front faces counter-clockwise (Tools/StationModels/README.md).',
    'mtllib Materials.mtl',
    f'o {_name}',
  ]
  lines += [f'v {Number(x)} {Number(y)} {Number(z)}' for x, y, z in points]
  lines += [f'vn {Number(x)} {Number(y)} {Number(z)}' for x, y, z in normals.values()]
  material = None
  for corners, numbers in faces:
    if corners[0][2] != material:
      material = corners[0][2]
      lines.append(f'usemtl {MATERIAL_NAMES[material]}')
    if any(corner[2] != material for corner in corners):
      raise ValueError(f'{_name}: a triangle of two materials')
    lines.append('f ' + ' '.join(f'{number}//{normalAt[struct.pack("<3f", *corner[1])]}' for corner, number in zip(corners, numbers)))
  return '\n'.join(lines) + '\n'


def ObjFiles(_table):
  """{part name: OBJ text} for every part of a table in the old baked layout."""
  _, partCount, vertexCount, indexCount = HEADER.unpack_from(_table, 0)
  vertexBase = HEADER.size + partCount * PART.size
  indexBase = vertexBase + vertexCount * VERTEX.size
  names = {number: name for name, number in PART_IDS.items()}
  files = {}
  for at in range(partCount):
    partId, firstIndex, count, baseVertex = PART.unpack_from(_table, HEADER.size + PART.size * at)[:4]
    indices = [INDEX.unpack_from(_table, indexBase + INDEX.size * (firstIndex + k))[0] for k in range(count)]
    used = max(indices) + 1
    vertices = []
    for k in range(used):
      record = VERTEX.unpack_from(_table, vertexBase + VERTEX.size * (baseVertex + k))
      vertices.append((record[0:3], record[3:6], record[6]))
    files[names[partId]] = ObjText(names[partId], vertices, indices)
  return files


def Write(_table):
  MODELS.mkdir(parents=True, exist_ok=True)
  for name, text in ObjFiles(_table).items():
    (MODELS / f'{name}.obj').write_bytes(text.encode('utf-8'))
  (MODELS / 'Materials.mtl').write_bytes(MtlText().encode('utf-8'))


def Main():
  if len(sys.argv) != 2:
    print(__doc__, file=sys.stderr)
    return 2
  Write(Path(sys.argv[1]).read_bytes())
  print(f'Wrote {len(PART_IDS)} parts and Materials.mtl to {MODELS.relative_to(ROOT).as_posix()}/.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
