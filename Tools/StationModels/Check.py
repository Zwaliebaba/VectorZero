"""Checks the parts' files in GameData/Models/ as the game will read them, and that StationParts.h names the parts.

usage: python3 Tools/StationModels/Check.py

It reads GameData/Models/ and NeuronClient/StationParts.h, and fails unless:
  - every part of PartNames.py has its file, <Part>.obj, and there is no .obj that no part names;
  - Materials.mtl defines the seven materials by the names the game reads;
  - each file reads clean under the loader's rules (ObjModel.py, the mirror of NeuronClient/ObjModel.cpp);
  - the parts together are within the budget, 100,000 vertices and 3 MB;
  - StationParts.h's enum and its STATION_PART_NAMES are PartNames.py's, name for name and number for number.
It needs no Blender and no package: Python 3.11 or later.
"""

import re
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from ObjModel import BUDGET_BYTES, BUDGET_VERTICES, MATERIAL_NAMES, CheckBudget, ObjFault, ReadObj, TableSize  # noqa: E402
from PartNames import PART_IDS  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
MODELS = ROOT / 'GameData' / 'Models'
MATERIALS_FILE = MODELS / 'Materials.mtl'
HEADER_FILE = ROOT / 'NeuronClient' / 'StationParts.h'


def OrderedNames():
  return [name for name, _ in sorted(PART_IDS.items(), key=lambda item: item[1])]


def CheckHeader(_text):
  """What is wrong with StationParts.h: nothing, if its enum and its names are PART_IDS'."""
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
  return wrong


def CheckMaterials(_text):
  """What is wrong with Materials.mtl: nothing, if it defines each of the seven materials once."""
  defined = re.findall(r'^\s*newmtl\s+(.+?)\s*$', _text, re.MULTILINE)
  if sorted(defined) != sorted(MATERIAL_NAMES):
    return [f'Materials.mtl defines {defined}, and the game reads {list(MATERIAL_NAMES)}']
  return []


def ReadParts(_folder):
  """Every part's file in _folder, read: ([(name, ObjPart)], what is wrong)."""
  wrong = []
  parts = []
  for name in OrderedNames():
    path = _folder / f'{name}.obj'
    if not path.is_file():
      wrong.append(f'{name}.obj is missing')
      continue
    try:
      parts.append((name, ReadObj(path.read_bytes().decode('utf-8'))))
    except UnicodeDecodeError:
      wrong.append(f'{name}.obj is not UTF-8 text')
    except ObjFault as fault:
      wrong.append(f'{name}.obj, line {fault.line}: {fault.message}' if fault.line else f'{name}.obj: {fault.message}')
  for path in sorted(_folder.glob('*.obj')):
    if path.stem not in PART_IDS:
      wrong.append(f'{path.name} is the file of no part in PartNames.py')
  return parts, wrong


def Main():
  started = time.perf_counter()
  wrong = []
  if not HEADER_FILE.is_file():
    wrong.append(f'{HEADER_FILE.relative_to(ROOT).as_posix()} is missing')
  else:
    wrong += CheckHeader(HEADER_FILE.read_text(encoding='utf-8'))
  if not MATERIALS_FILE.is_file():
    wrong.append('GameData/Models/Materials.mtl is missing')
  else:
    wrong += CheckMaterials(MATERIALS_FILE.read_text(encoding='utf-8'))
  parts, faults = ReadParts(MODELS)
  wrong += faults
  if not faults:
    wrong += CheckBudget(parts)
  for line in wrong[:40]:
    print(f'error: {line}', file=sys.stderr)
  if wrong:
    return 1
  vertexCount = sum(len(part.vertices) for _, part in parts)
  indexCount = sum(len(part.indices) for _, part in parts)
  dropped = sum(part.dropped for _, part in parts)
  size = sum(path.stat().st_size for path in MODELS.iterdir() if path.is_file())
  print(f'GameData/Models reads clean: {len(parts)} parts, {vertexCount} of {BUDGET_VERTICES} vertices, {indexCount // 3} '
        f'triangles, {TableSize(len(parts), vertexCount, indexCount)} of {BUDGET_BYTES} bytes as a table, {dropped} '
        f'triangles dropped, {size} bytes of files; StationParts.h names the parts. {time.perf_counter() - started:.2f} s.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
