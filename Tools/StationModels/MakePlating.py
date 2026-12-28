"""Draw the station's plating, GameData/Textures (ADR-079, D457): the panels, their seams and the lit windows that the
station's plain walls repeat every 38.4 m. Our own drawing, made from a fixed seed: the same two files every time.

  python3 Tools/StationModels/MakePlating.py            # the files in the repository are what this draws, or it fails
  python3 Tools/StationModels/MakePlating.py --write    # draw them again

PlatingColor.png  what multiplies the wall's own colour, sRGB; its alpha is where a window lets the light out
PlatingRelief.png the wall's normals: red along the image, green down it, blue out of the wall

It needs NumPy and Pillow (requirements.txt).
"""

import argparse
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
FOLDER = ROOT / 'GameData' / 'Textures'
SIZE = 1024          # pixels a side
CELLS = 32           # cells a side, each half a plate of MeshPS.hlsl long and one high: 1.2 m
CELL = SIZE // CELLS  # 32 pixels
SEED = 1977
SEAM_PIXELS = 2
RELIEF = 0.55        # how steep a step of one unit of height is, a pixel


def Split(_rng, _x, _y, _wide, _high, _panels):
  """Cuts a rectangle of cells in two, the longer way, until the panels are 2 to 8 cells long."""
  long = max(_wide, _high)
  if long <= 2 or (long <= 8 and _rng.random() < 0.5):
    _panels.append((_x, _y, _wide, _high))
    return
  cut = 2 * int(_rng.integers(1, long // 2)) if long > 2 else 1
  if _wide >= _high:
    Split(_rng, _x, _y, cut, _high, _panels)
    Split(_rng, _x + cut, _y, _wide - cut, _high, _panels)
  else:
    Split(_rng, _x, _y, _wide, cut, _panels)
    Split(_rng, _x, _y + cut, _wide, _high - cut, _panels)


def Louvres(_tone, _height, _box):
  left, top, right, bottom = _box
  rows = np.arange(top, bottom)
  slat = (rows - top) % 8
  _tone[top:bottom, left:right] *= np.where(slat < 3, 0.42, 0.86)[:, None]
  _height[top:bottom, left:right] -= np.where(slat < 3, 2.0, 0.4)[:, None]


def Windows(_rng, _tone, _height, _light, _box):
  """A strip of panes along the panel's middle: dark glass, two in three lit, set back in a frame."""
  left, top, right, bottom = _box
  middle = (top + bottom) // 2
  high = 12
  _tone[middle - high - 4:middle + high + 4, left:right] *= 0.55
  _height[middle - high - 4:middle + high + 4, left:right] -= 1.0
  for start in range(left + 4, right - 18, 25):
    pane = (slice(middle - high, middle + high), slice(start, start + 18))
    _tone[pane] = 0.10
    _height[pane] -= 1.5
    if _rng.random() < 0.7:
      _light[pane] = _rng.uniform(0.55, 1.0)


def Draw():
  rng = np.random.default_rng(SEED)
  tone = np.ones((SIZE, SIZE))
  height = np.zeros((SIZE, SIZE))
  light = np.zeros((SIZE, SIZE))
  panels = []
  Split(rng, 0, 0, CELLS, CELLS, panels)
  for x, y, wide, high in panels:
    left, top, right, bottom = x * CELL, y * CELL, (x + wide) * CELL, (y + high) * CELL
    panel = (slice(top, bottom), slice(left, right))
    kind = rng.random()
    tone[panel] = rng.uniform(0.56, 1.0)
    if kind < 0.16:
      tone[panel] = rng.uniform(0.16, 0.30)  # a darker service panel
    height[panel] += rng.choice([0.0, 0.0, 1.2, 2.4])
    inner = (left + 12, top + 12, right - 12, bottom - 12)
    if 0.16 <= kind < 0.27 and wide <= 4 and high <= 4:
      Louvres(tone, height, inner)
    elif 0.27 <= kind < 0.62 and wide >= 4:
      Windows(rng, tone, height, light, inner)
    elif kind > 0.80 and wide >= 3 and high >= 2:
      # A hatch: a plate on the plate.
      box = (slice(top + 14, bottom - 14), slice(left + 14, left + 14 + 26))
      tone[box] *= 0.80
      height[box] += 1.6
    # Bolts along the panel's long edges.
    for at in range(left + 8, right - 7, 16):
      for row in (top + 6, bottom - 8):
        tone[row:row + 2, at:at + 2] *= 0.72
        height[row:row + 2, at:at + 2] += 0.8
    # The seam: half of it this panel's, and a worn light edge inside it.
    for edge in ((slice(top, top + SEAM_PIXELS), slice(left, right)), (slice(bottom - SEAM_PIXELS, bottom), slice(left, right)),
                 (slice(top, bottom), slice(left, left + SEAM_PIXELS)), (slice(top, bottom), slice(right - SEAM_PIXELS, right))):
      tone[edge] = 0.36
      height[edge] -= 3.0
  # Slow patches of weather, and faint runs down the wall; both repeat with the image.
  across, down = np.meshgrid(np.arange(SIZE) / SIZE, np.arange(SIZE) / SIZE)
  weather = np.zeros_like(tone)
  for _ in range(24):
    u, v = rng.integers(1, 7, 2) * rng.choice([-1, 1], 2)
    weather += np.cos(2 * np.pi * (u * across + v * down) + rng.uniform(0, 2 * np.pi)) / 24
  runs = np.repeat(rng.uniform(-1, 1, SIZE // 4), 4)
  tone *= 1.0 + 0.45 * weather + 0.03 * runs[None, :]
  # The slopes, wrapped: the wall's height falls along the way its normal leans.
  slopeX = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * 0.5 * RELIEF
  slopeY = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * 0.5 * RELIEF
  normal = np.stack([-slopeX, -slopeY, np.ones_like(slopeX)], axis=-1)
  normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
  # The tone is light; a slight warmth in the paint and none in the dark, then sRGB's curve.
  share = np.clip(tone, 0.0, 1.0)[..., None] * np.array([1.0, 0.992, 0.975])
  display = np.where(share <= 0.0031308, share * 12.92, 1.055 * np.maximum(share, 1e-9) ** (1 / 2.4) - 0.055)
  color = np.rint(np.concatenate([display, light[..., None]], axis=-1) * 255).astype(np.uint8)
  relief = np.rint((normal * 0.5 + 0.5) * 255).astype(np.uint8)
  return {'PlatingColor.png': color, 'PlatingRelief.png': relief}


def main():
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('--write', action='store_true', help='draw the files again')
  arguments = parser.parse_args()
  failed = False
  for name, pixels in Draw().items():
    path = FOLDER / name
    if arguments.write:
      FOLDER.mkdir(parents=True, exist_ok=True)
      Image.fromarray(pixels).save(path, optimize=True)
      print(f'{path.relative_to(ROOT)}: {path.stat().st_size} bytes')
    elif not path.exists() or not np.array_equal(np.array(Image.open(path)), pixels):
      print(f'{path.relative_to(ROOT)} is not what this draws: run it with --write')
      failed = True
  if not failed and not arguments.write:
    print('The plating is what this draws.')
  return 1 if failed else 0


if __name__ == '__main__':
  sys.exit(main())
