# Trials.py: Sheet-L1-truss-trials.png, five pairs of factors for the truss material on three crops.
#
# Software preview, review prototype: terms the game does not have. Not the game, not a GPU capture.
#
#   PYTHONPATH=Tools/ScreenPreview:<folder of the scratch copy> python3 Trials.py <folder of the layers>
#
# from the repository's root; the scratch copy and the layers are as Layers.py describes them. The trials are not drawn
# as whole frames: each is the frame's layers shaded by the scratch copy's own LookShade and laid over the filed
# baseline, which is what a whole draw gives wherever the interface does not cover the station. The first trial of each
# row is the lead's L1b, and it is compared here with the filed L1b frame as the check of that.
import json
import os
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.dont_write_bytecode = True
import RenderLook as R
import Sheets

HERE = Path(__file__).resolve().parent
PREVIEW = HERE.parent.parent / 'Preview'
TRIALS = (((1.0, 0.35), "the lead's L1b"), ((1.0, 0.5), 'rougher'), ((0.5, 0.4), 'half metal'), ((0.25, 0.45), "seat 5's L1c"),
          ((0.0, 0.45), 'paint'))
CROPS = (('Gameplay/p-start', (325, 505, 475, 655), 3), ('Arrival/t-arrival-05-bell-072', (1000, 650, 1560, 1210), 1),
         ('Arrival/t-arrival-02-hollin-020', (640, 750, 1120, 1250), 1))


def Main():
  folder = Path(sys.argv[1])
  for name in ('A5L_SPEC', 'A5L_FILLOCC', 'A5L_POST', 'A5L_DETAIL'):
    os.environ.pop(name, None)
  os.environ['A5L_SPEC'] = 'c'
  lead = R.LOOK_FACTORS['b']
  tiles = []
  for frame, box, times in CROPS:
    name = frame.split('/')[-1]
    layers = dict(np.load(folder / f'{name}.npz'))
    drawn = json.load(open(PREVIEW / f'{frame}.json'))
    mesh = [item['m'] for item in drawn['items'] if 'm' in item][0]
    under = np.asarray(Image.open(PREVIEW / f'{frame}.png').convert('RGB')).astype(float) / 255.0
    height, width = under.shape[:2]
    for truss, word in TRIALS:
      R.LOOK_FACTORS['c'] = lead[:4] + (truss,) + lead[5:]
      light = R.Decode(under).reshape(-1, 3)
      light[layers['index']] = np.clip(R.LookShade(mesh, layers), 0, 1)
      light = np.clip(light.reshape(height, width, 3) + layers['glow'], 0, 1)
      picture = np.clip(R.Encode(light) * 255 + 0.5, 0, 255).astype(np.uint8)
      if truss == TRIALS[0][0]:
        filed = np.asarray(Image.open(HERE / f'{name}-L1b.png').convert('RGB'))
        above = height - int(height * 0.02)
        print(f'{name}: pixels that differ from the filed L1b frame above the notice: {int((filed[:above] != picture[:above]).any(axis=-1).sum())}')
      tile = Image.fromarray(picture, 'RGB').crop(box)
      if times > 1:
        tile = tile.resize((tile.width * times, tile.height * times), Image.NEAREST)
      size = 'native pixels' if times == 1 else f'enlarged {times} times'
      tiles.append((tile, [f'{name}  {box}', f'L1b, truss metal {truss[0]:g}, roughness {truss[1]:g} ({word})',
                           f'Software preview, review prototype, {size}']))
  Sheets.Sheet('Sheet-L1-truss-trials.png', tiles, len(TRIALS))


if __name__ == '__main__':
  Main()
