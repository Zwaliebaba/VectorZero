"""Review tooling (Agent 1), read-only: the measurements behind Challenge/Agent-1-on-Agent-5.md.
It reads software-preview frames of the review (Agent 5's root-cause frames RC01 and RC09 among them) and the
apparent-size table, and writes nothing but its standard output.  usage: python3 ChallengeA5.py > ChallengeA5.txt"""
import colorsys
import csv
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parent
ROWS = list(csv.DictReader(open(EVIDENCE / 'Metrics' / 'ApparentSizes.csv')))

PALETTE = {
  'hull': (0.69, 0.671, 0.623),
  'panel': (0.077, 0.086, 0.099),
  'truss, now': (0.352, 0.353, 0.35),
  'truss, A5-06': (0.24, 0.245, 0.25),
  'accent, now': (0.25, 0.39, 0.51),
  'accent, A5-06': (0.10, 0.34, 0.64),
  'accent, Agent 1': (0.16, 0.42, 0.66),
}


def LinearLuminance(_color):
  return 0.2126 * _color[0] + 0.7152 * _color[1] + 0.0722 * _color[2]


def Level(_linear):
  return round(255 * (12.92 * _linear if _linear <= 0.0031308 else 1.055 * _linear ** (1 / 2.4) - 0.055))


def Boxes(_frame):
  boxes = []
  for row in ROWS:
    if row['frame'] == _frame and row['onFrame'] == 'True':
      left, top = int(float(row['boxLeft'])), int(float(row['boxTop']))
      boxes.append((row['part'], max(left, 0), max(top, 0), left + int(float(row['boxWidthPixels'])),
                    top + int(float(row['boxHeightPixels']))))
  return boxes


def Palette():
  print('## 1. The palette as a ladder of values (linear luminance of each entry, and its sRGB level under full light)')
  for name, color in PALETTE.items():
    levels = tuple(Level(c) for c in color)
    print(f'  {name:16s} {color}  luminance {LinearLuminance(color):.3f}  sRGB {levels}')
  y = {name: LinearLuminance(color) for name, color in PALETTE.items()}
  print(f"  geometric mean of hull and panel: {(y['hull'] * y['panel']) ** 0.5:.3f}")
  for truss, accent in (('truss, now', 'accent, now'), ('truss, A5-06', 'accent, A5-06'), ('truss, A5-06', 'accent, Agent 1')):
    print(f"  {truss} with {accent}: hull/truss {y['hull'] / y[truss]:.2f}  truss/panel {y[truss] / y['panel']:.2f}"
          f"  hull/accent {y['hull'] / y[accent]:.2f}  accent/truss {y[accent] / y[truss]:.2f}")


def SignalBlue(_image):
  """True where a pixel is a saturated blue: hue 195 to 230 degrees, saturation 0.40 or more, value 0.35 or more."""
  rgb = _image.astype(np.float32) / 255.0
  high, low = rgb.max(axis=2), rgb.min(axis=2)
  saturation = np.where(high > 0, (high - low) / np.maximum(high, 1e-6), 0)
  hue = np.zeros(high.shape, dtype=np.float32)
  mask = (saturation >= 0.40) & (high >= 0.35) & (rgb[:, :, 2] >= rgb[:, :, 0])
  for y, x in zip(*np.nonzero(mask)):
    hue[y, x] = 360 * colorsys.rgb_to_hsv(*rgb[y, x])[0]
  return mask & (hue >= 195) & (hue <= 230)


def BlueByPart():
  print('## 2. Where the saturated blue lands on the phone start station (Software preview)')
  print('   hue 195 to 230 degrees, saturation 0.40 or more, value 0.35 or more; each pixel counted in the smallest part box holding it')
  boxes = sorted(Boxes('p-start'), key=lambda b: (b[3] - b[1]) * (b[4] - b[2]))
  for label, path in (('baseline p-start', EVIDENCE / 'Preview' / 'Gameplay' / 'p-start.png'),
                      ('RC09 palette candidate', EVIDENCE / 'Agent5' / 'RootCause' / 'RC09-p-start-palette-candidate.png')):
    blue = SignalBlue(np.asarray(Image.open(path).convert('RGB')))
    counts = {}
    taken = np.zeros(blue.shape, dtype=bool)
    for part, left, top, right, bottom in boxes:
      region = blue[top:bottom, left:right] & ~taken[top:bottom, left:right]
      counts[part] = counts.get(part, 0) + int(region.sum())
      taken[top:bottom, left:right] = True
    total = sum(counts.values())
    shares = '  '.join(f'{part} {count} ({100 * count / max(total, 1):.0f}%)' for part, count in counts.items())
    print(f'  {label:24s} {total:5d} px in part boxes: {shares}')


def EdgeShare(_path, _frame):
  image = np.asarray(Image.open(_path).convert('L')).astype(np.float32)
  gx = np.abs(image[:, 2:] - image[:, :-2])[1:-1, :]
  gy = np.abs(image[2:, :] - image[:-2, :])[:, 1:-1]
  edge = np.maximum(gx, gy) > 24
  out = []
  for part, left, top, right, bottom in Boxes(_frame):
    if part in ('Collar', 'CommandCore', 'Keel'):
      out.append(f'{part} {100 * edge[top:bottom, left:right].mean():.1f}%')
  return '  '.join(out)


def Edges():
  print('## 3. Edge pixels (luminance gradient over 24 of 255) at one sample and at four (Software preview, phone)')
  print('  p-start, 1 sample   ', EdgeShare(EVIDENCE / 'Preview' / 'Gameplay' / 'p-start.png', 'p-start'))
  print('  RC01, 4 samples     ', EdgeShare(EVIDENCE / 'Agent5' / 'RootCause' / 'RC01-p-start-msaa4.png', 'p-start'))
  print('  RC09, palette       ', EdgeShare(EVIDENCE / 'Agent5' / 'RootCause' / 'RC09-p-start-palette-candidate.png', 'p-start'))


def Sky():
  print('## 4. The sky beside the station against the station\'s darkest pixels (Software preview, tablet)')
  print('   sky: pixels within 120 px of the union of the part boxes and outside every box; levels are the largest of R, G, B')
  for frame in ('t-start', 't-full', 't-full-dock-close', 't-full-dark'):
    group = next((r['group'] for r in ROWS if r['frame'] == frame), None)
    path = EVIDENCE / 'Preview' / (group or 'Gameplay') / f'{frame}.png'
    if not path.exists() or group is None:
      print(f'  {frame}: no frame or no boxes in the table')
      continue
    image = np.asarray(Image.open(path).convert('RGB')).max(axis=2)
    boxes = [b for b in Boxes(frame) if b[0] not in ('ShieldField', 'ShieldCoil')]
    inside = np.zeros(image.shape, dtype=bool)
    for _, left, top, right, bottom in boxes:
      inside[top:bottom, left:right] = True
    left = max(min(b[1] for b in boxes) - 120, 0)
    top = max(min(b[2] for b in boxes) - 120, 0)
    right = min(max(b[3] for b in boxes) + 120, image.shape[1])
    bottom = min(max(b[4] for b in boxes) + 120, image.shape[0])
    near = np.zeros(image.shape, dtype=bool)
    near[top:bottom, left:right] = True
    sky = image[near & ~inside]
    print(f'  {frame:18s} sky level: 10th {np.percentile(sky, 10):.0f}, median {np.percentile(sky, 50):.0f}, '
          f'90th {np.percentile(sky, 90):.0f}')
  print('  for comparison, A5-05 computes a shadowed hull face looking up at level 6 today and 22 at ambient 0.012')
  # A shadowed hull face looking up is lit by the ambient term alone: hull's luminance times the blank tile's 0.94.
  hull = LinearLuminance(PALETTE['hull']) * 0.94
  for ambient in (0.0027, 0.012):
    print(f'  my check of that: ambient {ambient} gives level {Level(hull * ambient)}')
  for level in (12, 13):
    linear = ((level / 255 + 0.055) / 1.055) ** 2.4
    print(f'  the ambient that puts that face at level {level}, the sky\'s median at the full station: {linear / hull:.4f}')


def Seams():
  print('## 5. A plating seam of 2 texels on screen (arithmetic from A5-02\'s densities and the scales in my report)')
  views = (('phone, full station', 0.7), ('tablet, full station', 1.5), ('phone, start', 3.0), ('tablet, Dock shot', 3.5),
           ('tablet, start', 6.0), ('tablet, arrival shot 7', 10.2), ('tablet, arrival shot 2 (ship)', 20.4),
           ('tablet, arrival shot 5 (bell)', 147.0))
  for label, density in (('module, 12 texels/m', 12), ('hull, 16 texels/m', 16), ('SeatShip stern, 64 texels/m', 64)):
    seam = 2 / density
    print(f'  {label}: seam {seam:.3f} m: ' + ', '.join(f'{name} {seam * scale:.2f} px' for name, scale in views))


if __name__ == '__main__':
  Palette()
  BlueByPart()
  Edges()
  Sky()
  Seams()
