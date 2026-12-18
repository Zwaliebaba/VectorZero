#!/usr/bin/env python3
"""Writes the preview's pictures that MeshParityTests compares the game's WARP pass with: the textured slab (ADR-079) and
the engine's glow, the core's exit face and its plume (C-46).

usage: python3 Tools/ScreenPreview/SlabGolden.py

It builds the driver, runs its textured-slab, textured-slab-bare and textured-slab-lit-rooms scenarios at
TexturedSlabScene.h's size and its engine-face and engine-plume scenarios at EngineGlowScene.h's, and draws each with
Render.py, without the notice strip, as Tests/NeuronClientTests/Fixtures/TexturedSlabPreview.png,
TexturedSlabBarePreview.png, TexturedSlabLitRoomsPreview.png, EngineFacePreview.png and EnginePlumePreview.png. Run it
again after changing the slab (Tools/StationModels/MakeTexturedSlab.py), the engine's parts
(Tools/StationModels/MakeExhaust.py), a scene, MeshPS.hlsl, MeshGlowPS.hlsl or the preview's rasterizer, and commit what
it writes.
"""

import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import Build  # noqa: E402
import Render  # noqa: E402

FIXTURES = HERE.parent.parent / 'Tests' / 'NeuronClientTests' / 'Fixtures'
SIZE = '480x300'  # TexturedSlab::WIDTH_PIXELS x HEIGHT_PIXELS, and EngineGlow's
SCENARIOS = (('textured-slab', 'TexturedSlabPreview.png'), ('textured-slab-bare', 'TexturedSlabBarePreview.png'),
             ('textured-slab-lit-rooms', 'TexturedSlabLitRoomsPreview.png'), ('engine-face', 'EngineFacePreview.png'),
             ('engine-plume', 'EnginePlumePreview.png'))


def Main():
  if subprocess.run([sys.executable, str(HERE / 'Build.py')]).returncode != 0:
    return 1
  with tempfile.TemporaryDirectory() as directory:
    for scenario, name in SCENARIOS:
      dump = Path(directory) / f'{scenario}.json'
      if subprocess.run([str(Build.DRIVER), scenario, 'tablet', f'resize:{SIZE}', f'dump:{dump}']).returncode != 0:
        return 1
      image = Render.Draw(Render.json.loads(dump.read_text(encoding='utf-8'), strict=False), _withText=False)
      image.convert('RGB').save(FIXTURES / name, optimize=True)
      print(FIXTURES / name)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
