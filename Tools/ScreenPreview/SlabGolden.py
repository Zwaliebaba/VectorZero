#!/usr/bin/env python3
"""Writes the preview's pictures that MeshParityTests compares the game's WARP passes with: the textured slab (ADR-079),
the engine's glow, the core's exit face and its plume (C-46), the ground on a slant (ADR-102), and the sky (D364).

usage: python3 Tools/ScreenPreview/SlabGolden.py

It builds the driver, runs its textured-slab, textured-slab-bare, textured-slab-lit-rooms and textured-slab-worn scenarios at
TexturedSlabScene.h's size and its engine-face and engine-plume scenarios at EngineGlowScene.h's, its terrain scenario at TerrainScene.h's, and draws each with
Render.py, without the notice strip, as Tests/NeuronClientTests/Fixtures/TexturedSlabPreview.png,
TexturedSlabBarePreview.png, TexturedSlabLitRoomsPreview.png, TexturedSlabWornPreview.png, EngineFacePreview.png,
EnginePlumePreview.png and TerrainPreview.png. The sky
needs no driver: it is Render.py's BackdropImage on MeshParityTests.cpp's camera, as BackdropPreview.png,
and on the same camera turned about, as BackdropBehindPreview.png. Run it again
after changing the slab (Tools/StationModels/MakeTexturedSlab.py), the engine's parts (Tools/StationModels/MakeExhaust.py),
a scene, MeshPS.hlsl, MeshGlowPS.hlsl, BackdropPS.hlsl, NebulaPS.hlsl,
TerrainBakePS.hlsl, TerrainPS.hlsl or the preview's rasterizer, and commit what it writes.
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
# MeshParityTests.cpp's sky: SkyBasis(), SkyBehindBasis(), SKY_FOCAL_PIXELS and SKY_CELL_PIXELS.
SKY_BASIS = (0.8, 0.0, 0.6, -0.36, 0.8, 0.48, -0.48, -0.6, 0.64)
SKY_BEHIND_BASIS = (-0.8, 0.0, -0.6, -0.36, 0.8, 0.48, 0.48, 0.6, -0.64)
SKY_AXIS = (24.0, -12.0)
SKY_FOCAL_PIXELS = 400.0
SKY_CELL_PIXELS = 18.9
SCENARIOS = (('textured-slab', 'TexturedSlabPreview.png'), ('textured-slab-bare', 'TexturedSlabBarePreview.png'),
             ('textured-slab-lit-rooms', 'TexturedSlabLitRoomsPreview.png'), ('textured-slab-worn', 'TexturedSlabWornPreview.png'),
             ('engine-face', 'EngineFacePreview.png'),
             ('engine-plume', 'EnginePlumePreview.png'), ('terrain', 'TerrainPreview.png'))


def Main():
  # The slab's scenes say for themselves whether they are drawn with the lit rooms and with the wear.
  Render.os.environ['SCREEN_PREVIEW_LIT_ROOMS'] = '0'
  Render.os.environ['SCREEN_PREVIEW_WEAR'] = '0'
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
  width, height = (int(side) for side in SIZE.split('x'))
  for basis, name in ((SKY_BASIS, 'BackdropPreview.png'), (SKY_BEHIND_BASIS, 'BackdropBehindPreview.png')):
    sky = Render.BackdropImage(width, height, 0, 0, (width, height), SKY_FOCAL_PIXELS, SKY_CELL_PIXELS, basis, (1.0, 1.0, 1.0, 1.0),
                               SKY_AXIS)
    Render.Image.fromarray(sky, 'RGBA').convert('RGB').save(FIXTURES / name, optimize=True)
    print(FIXTURES / name)
  return 0


if __name__ == '__main__':
  sys.exit(Main())
