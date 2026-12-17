"""Checks the parts' files in GameData/Models/ as the game will read them, and that StationParts.h names the parts.

usage: python3 Tools/StationModels/Check.py

It reads GameData/Models/ and NeuronClient/StationParts.h, and fails unless:
  - every part of PartNames.py has its file, <Part>.glb, and the folder holds nothing else;
  - each file reads clean under the loader's rules (GltfModel.py, the mirror of NeuronClient/GltfModel.cpp), its lights
    (ADR-078) among them: a point or a spot, never a directional light, of an intensity no less than 0; and its images
    (ADR-079): PNG inside the .glb, never JPEG, WebP, KTX2 or a file beside it, at most 2048 pixels a side, every chunk's
    CRC checked, on TEXCOORD_0 alone and unmoved by KHR_texture_transform;
  - every part gives a material the same colour, and each part names the points the game needs (REQUIRED_NODES), every
    Top and socket on the spire's axis;
  - the parts together are within the budget, 100,000 vertices and 6.5 MB as a table of 52-byte vertices (images apart);
  - StationParts.h's enum, STATION_PART_NAMES and STATION_REQUIRED_NODES are PartNames.py's;
  - Exhaust.glb is what MakeExhaust.py writes from SeatShip.glb's bell, and GameApp/Arrival.h, MeshGlowPS.hlsl and the
    preview's Render.py give the bell where MakeExhaust.py measures it (C-36).
It needs no Blender and no package: Python 3.11 or later.
"""

import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from GltfModel import BUDGET_BYTES, BUDGET_VERTICES, MATERIAL_NAMES, CheckAttaches, CheckBudget, GltfFault, Palette, ReadGltf, TableSize  # noqa: E402
from PartNames import ON_AXIS_NODES, PART_IDS, REQUIRED_NODES  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'GameData' / 'Models'
HEADER_FILE = ROOT / 'NeuronClient' / 'StationParts.h'


def OrderedNames():
  return [name for name, _ in sorted(PART_IDS.items(), key=lambda item: item[1])]


def CheckHeader(_text):
  """What is wrong with StationParts.h: nothing, if its enum, its names and its required nodes are PartNames.py's."""
  wrong = []
  body = re.search(r'enum class StationPart : std::uint32_t\s*\{(.*?)\};', _text, re.DOTALL)
  if body is None:
    return ['StationParts.h has no enum class StationPart : std::uint32_t']
  found = {name: int(number) for name, number in re.findall(r'^\s*(\w+) = (\d+),?', body.group(1), re.MULTILINE)}
  if found != PART_IDS:
    wrong.append(f'StationParts.h and PartNames.py disagree about: {sorted(set(found.items()) ^ set(PART_IDS.items()))}')
  count = re.search(r'STATION_PART_COUNT = (\d+);', _text)
  if count is None or int(count.group(1)) != len(PART_IDS):
    wrong.append(f'StationParts.h\'s STATION_PART_COUNT is not {len(PART_IDS)}')
  names = re.search(r'STATION_PART_NAMES = \{(.*?)\};', _text, re.DOTALL)
  if names is None or re.findall(r'"(\w+)"', names.group(1)) != OrderedNames():
    wrong.append('StationParts.h\'s STATION_PART_NAMES are not PartNames.py\'s, in the order of their numbers')
  constants = dict(re.findall(r'inline constexpr std::string_view (STATION_\w+_NODE) = "(\w+)";', _text))
  nodes = re.search(r'STATION_REQUIRED_NODES = \{\{(.*?)\}\};', _text, re.DOTALL)
  required = {}
  if nodes is not None:
    for part, constant in re.findall(r'\{StationPart::(\w+), (STATION_\w+_NODE)\}', nodes.group(1)):
      required.setdefault(part, []).append(constants.get(constant, constant))
  if required != REQUIRED_NODES:
    wrong.append(f'StationParts.h\'s STATION_REQUIRED_NODES are {required}, and PartNames.py\'s REQUIRED_NODES {REQUIRED_NODES}')
  return wrong


def ReadParts(_folder):
  """Every part's file in _folder, read: ([(name, GltfPart)], what is wrong)."""
  wrong = []
  parts = []
  for name in OrderedNames():
    path = _folder / f'{name}.glb'
    if not path.is_file():
      wrong.append(f'{name}.glb is missing')
      continue
    try:
      parts.append((name, ReadGltf(path.read_bytes())))
    except GltfFault as fault:
      wrong.append(f'{name}.glb, {fault.where}: {fault.message}' if fault.where else f'{name}.glb: {fault.message}')
  for path in sorted(_folder.iterdir()):
    if path.is_file() and (path.suffix != '.glb' or path.stem not in PART_IDS):
      wrong.append(f'{path.name} is the file of no part in PartNames.py: the folder holds the parts\' .glb files alone')
  return parts, wrong


# A point the game reads only the height and the turn of stands on the spire's axis, within this, in metres.
AXIS_TOLERANCE = 1.0e-3


def CheckOnAxis(_parts):
  """What is wrong with the parts, (name, GltfPart): a Top or a socket off the spire's axis."""
  wrong = []
  for name, part in _parts:
    for node, (position, _) in part.attaches.items():
      if node in ON_AXIS_NODES and (abs(position[0]) > AXIS_TOLERANCE or abs(position[2]) > AXIS_TOLERANCE):
        wrong.append(f'{name}.glb: {node} stands off the spire\'s axis at {position}; the game reads only its height and turn')
  return wrong


def CheckAll(_folder):
  """What is wrong with the parts in _folder, and the parts read."""
  parts, wrong = ReadParts(_folder)
  if wrong:
    return wrong, parts
  wrong += CheckBudget(parts)
  wrong += CheckAttaches(parts, REQUIRED_NODES)
  wrong += CheckOnAxis(parts)
  try:
    Palette(parts)
  except GltfFault as fault:
    wrong.append(fault.message)
  return wrong, parts


def CheckExhaust():
  """What is wrong with the exhaust (C-36): its file against what MakeExhaust.py writes, and the bell's figures repeated."""
  from MakeExhaust import OUT, Measured  # noqa: E402: it reads SeatShip.glb, which ReadParts has already found readable

  nozzle, data = Measured()
  throatZ, throatR, exitZ, exitR, _ = nozzle
  wrong = []
  if not OUT.is_file() or OUT.read_bytes() != data:
    wrong.append('Exhaust.glb is not what MakeExhaust.py writes from SeatShip.glb: run it again')
  figures = {
    ROOT / 'GameApp' / 'Arrival.h': {'SEAT_SHIP_NOZZLE_EXIT_METERS': exitZ},
    ROOT / 'NeuronClient' / 'Shader' / 'MeshGlowPS.hlsl': {'EXIT_RADIUS': exitR, 'THROAT_Z': throatZ - exitZ, 'THROAT_RADIUS': throatR},
    ROOT / 'Tools' / 'ScreenPreview' / 'Render.py': {'EXIT_RADIUS': exitR, 'THROAT_Z': throatZ - exitZ, 'THROAT_RADIUS': throatR},
  }
  for path, named in figures.items():
    text = path.read_text(encoding='utf-8')
    for name, measured in named.items():
      found = re.search(rf'\b{name} = (-?[0-9.]+)f?;?$', text, re.MULTILINE)
      if found is None or abs(float(found.group(1)) - measured) > 5e-4:
        wrong.append(f'{path.relative_to(ROOT).as_posix()}\'s {name} is not {measured:.3f}, where MakeExhaust.py measures SeatShip.glb\'s bell')
  return wrong


def Main():
  started = time.perf_counter()
  wrong = []
  if not HEADER_FILE.is_file():
    wrong.append(f'{HEADER_FILE.relative_to(ROOT).as_posix()} is missing')
  else:
    wrong += CheckHeader(HEADER_FILE.read_text(encoding='utf-8'))
  faults, parts = CheckAll(MODELS)
  wrong += faults
  if not faults:
    wrong += CheckExhaust()
  for line in wrong[:40]:
    print(f'error: {line}', file=sys.stderr)
  if wrong:
    return 1
  vertexCount = sum(len(part.vertices) for _, part in parts)
  indexCount = sum(len(part.indices) for _, part in parts)
  dropped = sum(part.dropped for _, part in parts)
  lights = sum(len(part.lights) for _, part in parts)
  images = sum(len(part.images) for _, part in parts)
  distinct = len({digest for _, part in parts for digest in part.imageDigests})
  palette, _ = Palette(parts)
  size = sum(path.stat().st_size for path in MODELS.iterdir() if path.is_file())
  print(f'GameData/Models reads clean: {len(parts)} parts, {vertexCount} of {BUDGET_VERTICES} vertices, {indexCount // 3} '
        f'triangles, {TableSize(len(parts), vertexCount, indexCount)} of {BUDGET_BYTES} bytes as a table, {dropped} '
        f'triangles dropped, {lights} lights, {images} images ({distinct} distinct, held once), {size} bytes of files; one colour each for {", ".join(MATERIAL_NAMES[:len(palette)])}; '
        f'StationParts.h names the parts and their points; the exhaust is SeatShip.glb\'s bell\'s. {time.perf_counter() - started:.2f} s.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
