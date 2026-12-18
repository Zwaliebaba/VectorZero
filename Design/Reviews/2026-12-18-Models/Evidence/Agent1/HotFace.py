"""Review tooling (Agent 1), read-only: how bright the engine's hot face is against the bell wall beside it, in the
tablet frames of the arrival's shot 5 (software preview). It samples the face at the throat's centre and a ring of
72 points on the wall, 22 px outside the disc, and prints the relative luminance of both. It writes nothing but
its standard output.  usage: python3 HotFace.py [frame.png ...] > HotFace.txt
With no argument it reads the four frames of ../Preview/Arrival/t-arrival-05-bell-*.png."""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
FRAMES = [HERE.parent / 'Preview' / 'Arrival' / f't-arrival-05-bell-{second}.png' for second in ('066', '069', '072', '075')]
# The Exhaust's box in ../Metrics/ApparentSizes.csv for these frames: 219.6 x 214.7 px, centred on the frame.
CENTER = (1280, 853)
DISC_RADIUS = 108
WALL_OFFSET = 22
WALL_SAMPLES = 72


def Luminance(_color):
  c = np.array(_color) / 255.0
  linear = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
  return float(0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2])


def Sample(_path):
  image = np.asarray(Image.open(_path).convert('RGB')).astype(int)
  x0, y0 = CENTER
  face = np.median(image[y0 - 10:y0 + 10, x0 - 10:x0 + 10].reshape(-1, 3), axis=0)
  wall = []
  for angle in np.linspace(0, 2 * np.pi, WALL_SAMPLES, endpoint=False):
    x = int(x0 + (DISC_RADIUS + WALL_OFFSET) * np.cos(angle))
    y = int(y0 + (DISC_RADIUS + WALL_OFFSET) * np.sin(angle))
    wall.append(Luminance(image[y, x]))
  return face, Luminance(face), float(np.median(wall)), min(wall), max(wall)


def Main():
  frames = [Path(a) for a in sys.argv[1:]] or FRAMES
  print('frame                          face sRGB        face Y  wall Y median   min    max   face/wall')
  for path in frames:
    face, faceY, wallY, low, high = Sample(path)
    color = '(%3d, %3d, %3d)' % tuple(int(v) for v in face)
    print(f'{path.stem:30s} {color}  {faceY:.3f}   {wallY:.3f}        {low:.3f}  {high:.3f}  {faceY / wallY:5.1f}')


if __name__ == '__main__':
  Main()
