#!/usr/bin/env python3
"""Tests that CheckProjectFiles.py holds the one hard boundary (MvpPlan 3.5, S3.6; ADR-001).

  python Build/TestCheckProjectFiles.py

The client half (NeuronClient, GameApp) never reaches the server half (NeuronServer, GameLogic), where the truth of
the world lives. This copies the tree, plants each way the client half could reach GameLogic, one at a time, and runs
the checker on each copy. It fails unless the untouched copy is clean and every planted copy is refused, for the
reason planted. It also plants merge conflict markers in the plan, which the checker must refuse anywhere in the tree, and a model
left out of the executable's copies or copied by a wildcard, and a sound left out of them or
copied for one configuration only.
"""

import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
IGNORED = shutil.ignore_patterns('.git', '.vs', 'x64', 'ARM64', 'packages', 'TestResults', '__pycache__', 'CompiledShader')


def Edit(path, old, new):
  text = path.read_bytes().decode('utf-8')
  if old not in text:
    raise RuntimeError(f'{path.name} no longer holds the text this test plants next to: {old!r}')
  path.write_bytes(text.replace(old, new, 1).encode('utf-8'))


def PlantProjectReference(tree):
  Edit(tree / 'GameApp' / 'GameApp.vcxproj', '</Project>',
       '  <ItemGroup>\r\n    <ProjectReference Include="..\\GameLogic\\GameLogic.vcxproj" />\r\n  </ItemGroup>\r\n</Project>')


def PlantIncludeDirectory(tree):
  path = tree / 'GameApp' / 'GameApp.vcxproj'
  text = path.read_bytes().decode('utf-8')
  path.write_bytes(text.replace('$(SolutionDir)CommonLogic;', '$(SolutionDir)GameLogic;$(SolutionDir)CommonLogic;').encode('utf-8'))


def PlantSolutionDirectory(tree):
  path = tree / 'NeuronClient' / 'NeuronClient.vcxproj'
  text = path.read_bytes().decode('utf-8')
  path.write_bytes(text.replace('$(SolutionDir)NeuronCore;', '$(SolutionDir);$(SolutionDir)NeuronCore;').encode('utf-8'))


def PlantRelativeInclude(tree):
  Edit(tree / 'GameApp' / 'Framing.cpp', '#include "pch.h"\r\n', '#include "pch.h"\r\n\r\n#include "../GameLogic/World.h"\r\n')


def PlantAngleInclude(tree):
  Edit(tree / 'NeuronClient' / 'Camera.cpp', '#include "pch.h"\r\n', '#include "pch.h"\r\n\r\n#include <GameLogic/Universe.h>\r\n')


def PlantShaderHeaderByPath(tree):
  Edit(tree / 'NeuronClient' / 'Renderer.cpp', '#include "PlanetPS.h"', '#include "CompiledShader/PlanetPS.h"')


def PlantConflictMarkers(tree):
  # Built from parts, so that this file holds no marker of its own at the start of a line.
  ours, middle, theirs = '<' * 7, '=' * 7, '>' * 7
  Edit(tree / 'Design' / 'MvpPlan.md', '## 16. ', f'{ours} HEAD\nours\n{middle}\ntheirs\n{theirs} origin/main\n\n## 16. ')


def PlantMissingModel(tree):
  path = tree / 'VectorZero' / 'VectorZero.vcxproj'
  text = path.read_bytes().decode('utf-8')
  start = text.index('    <CopyFileToFolders Include="..\\GameData\\Models\\ArrayTip.glb">')
  end = text.index('</CopyFileToFolders>', start) + len('</CopyFileToFolders>\r\n')
  path.write_bytes((text[:start] + text[end:]).encode('utf-8'))


def PlantMissingSound(tree):
  path = tree / 'VectorZero' / 'VectorZero.vcxproj'
  text = path.read_bytes().decode('utf-8')
  start = text.index('    <CopyFileToFolders Include="..\\GameData\\Audio\\ShipEngine.wav">')
  end = text.index('</CopyFileToFolders>', start) + len('</CopyFileToFolders>\r\n')
  path.write_bytes((text[:start] + text[end:]).encode('utf-8'))


def PlantSoundForOneConfiguration(tree):
  Edit(tree / 'VectorZero' / 'VectorZero.vcxproj',
       '<CopyFileToFolders Include="..\\GameData\\Audio\\ShipEngine.wav">\r\n      <DestinationFolders>',
       '<CopyFileToFolders Include="..\\GameData\\Audio\\ShipEngine.wav">\r\n      <DestinationFolders Condition="\'$(Configuration)|$(Platform)\'==\'Debug|ARM64\'">')


def PlantModelWildcard(tree):
  Edit(tree / 'Tests' / 'NeuronClientTests' / 'NeuronClientTests.vcxproj', 'GameData\\Models\\ArrayTip.glb', 'GameData\\Models\\*.glb')


# Each plant, and what the checker must say about it.
CASES = [
  ('a project reference from GameApp to GameLogic', PlantProjectReference, 'references GameLogic'),
  ('GameLogic on GameApp\'s include path', PlantIncludeDirectory, 'includes from GameLogic'),
  ('the whole solution on NeuronClient\'s include path', PlantSolutionDirectory, 'puts the whole solution on the include path'),
  ('a GameApp source including a GameLogic header by a relative path', PlantRelativeInclude, '"../GameLogic/World.h" by a path'),
  ('a generated shader header included by a path', PlantShaderHeaderByPath, '"CompiledShader/PlanetPS.h" by a path'),
  ('a NeuronClient source including <GameLogic/Universe.h>', PlantAngleInclude, '<GameLogic/Universe.h>, a project\'s header by a path'),
  ('merge conflict markers left in the plan', PlantConflictMarkers, 'holds a merge conflict marker'),
  ('a model the executable does not copy', PlantMissingModel, 'does not copy GameData/Models/ArrayTip.glb'),
  ('the models copied by a wildcard', PlantModelWildcard, 'by a wildcard; name each model'),
  ('a sound the executable does not copy', PlantMissingSound, 'does not copy GameData/Audio/ShipEngine.wav'),
  ('a sound copied for one configuration only', PlantSoundForOneConfiguration, 'ShipEngine.wav to $(OutDir)GameData\\Audio for one configuration only'),
]


def RunChecker(tree):
  result = subprocess.run([sys.executable, str(tree / 'Build' / 'CheckProjectFiles.py')], capture_output=True, text=True)
  return result.returncode, result.stdout + result.stderr


def Main():
  failures = []
  with tempfile.TemporaryDirectory() as scratch:
    for index, (name, plant, expected) in enumerate([('nothing', None, None)] + CASES):
      tree = pathlib.Path(scratch) / f'tree{index}'
      shutil.copytree(ROOT, tree, ignore=IGNORED)
      if plant is not None:
        plant(tree)
      code, output = RunChecker(tree)
      if plant is None and code != 0:
        failures.append(f'the untouched tree is not clean:\n{output}')
      elif plant is not None and (code == 0 or expected not in output):
        failures.append(f'{name} was not refused for the reason planted ("{expected}"):\n{output}')
      else:
        print(f'TestCheckProjectFiles: {name}: {"clean" if plant is None else "refused"}')

  if failures:
    print(f'TestCheckProjectFiles: {len(failures)} failure(s):', file=sys.stderr)
    for failure in failures:
      print(f'  {failure}', file=sys.stderr)
    return 1
  print(f'TestCheckProjectFiles: the boundary holds against {len(CASES)} plants.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
