"""The blind recognition sheets for the seven hulls: unlabeled, in random order, some mirrored, with a separate key.

usage: python3 BlindTest.py PARTS_DIR METRICS_CSV OUT_DIR KEY_DIR

Review tooling. It reads the Blender inspection frames BatchTurnarounds.py wrote and their scales (Shots-*.log), and the
measured on-screen scale of the docked ships in the software-preview frames (Metrics/ApparentSizes.csv), and writes:
  OUT_DIR/Cold-1-Side-Normalized.png          silhouettes, each fitted to one length          (shape alone)
  OUT_DIR/Cold-2-ThreeQuarter-Normalized.png  lit three-quarter views, each fitted            (shape and surface)
  OUT_DIR/Learned-1-Side-PhoneFull.png        silhouettes at the phone's full-station scale   (the smallest a ship is seen docked)
  OUT_DIR/Learned-2-ThreeQuarter-PhoneFull.png  lit, at the same scale
  OUT_DIR/Learned-3-ThreeQuarter-DockShot.png   lit, at the phone's Dock shot scale on a full station
  OUT_DIR/Learned-4-Top-PhoneFull.png         silhouettes from above at the phone's full-station scale
  KEY_DIR/Key.md                              which letter is which hull, and which are mirrored
Every sheet has its own order and its own mirroring, from one fixed seed, so a reader cannot carry an answer over.
The gameplay-size sheets show each hull twice: at native pixels, and the same pixels enlarged eight times without
smoothing, so that nothing is added. They are Blender frames resampled to the game's measured scale, not game frames:
the game draws one sample a pixel, and a resample is smoother than that.
"""

import csv
import random
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SHIPS = ('SeatShip', 'SurveyShip', 'GuardShip', 'Freighter', 'Settler', 'Trader', 'Raider')
LENGTHS = {'SeatShip': 30, 'SurveyShip': 45, 'GuardShip': 60, 'Freighter': 110, 'Settler': 120, 'Trader': 80, 'Raider': 50}
SEED = 20261218
INK = (215, 222, 230)
NOTE = (140, 150, 162)
ENLARGE = 8


def Font(_size, _bold=False):
  return ImageFont.truetype(BOLD if _bold else FONT, _size)


def Scales(_parts):
  scales = {}
  for log in _parts.glob('Shots-*.log'):
    for line in log.read_text().splitlines():
      found = re.search(r'SHOT (\S+)\.png .*m_per_px=([0-9.]+)', line)
      if found:
        scales[found.group(1)] = float(found.group(2))
  return scales


def MeasuredScale(_metrics, _frame):
  """Pixels a metre of the docked ships in one preview frame: the mean of axis pixels over the hull's length."""
  shares = []
  with open(_metrics, newline='') as file:
    for row in csv.DictReader(file):
      if row['frame'] == _frame and row['part'] in LENGTHS and row['axisPixels']:
        shares.append((float(row['axisPixels']) / LENGTHS[row['part']], row['part']))
  # A ship seen end-on reads short; the longest reading among the hulls is the scale across the view.
  return max(share for share, _ in shares)


def Subject(_path, _background):
  """The frame cropped to what is not background, with a small margin."""
  frame = Image.open(_path).convert('RGB')
  pixels = frame.load()
  left, top, right, bottom = frame.width, frame.height, 0, 0
  for y in range(frame.height):
    for x in range(frame.width):
      r, g, b = pixels[x, y]
      if abs(r - _background[0]) + abs(g - _background[1]) + abs(b - _background[2]) > 24:
        left, top, right, bottom = min(left, x), min(top, y), max(right, x), max(bottom, y)
  margin = 6
  return frame.crop((max(0, left - margin), max(0, top - margin), min(frame.width, right + margin + 1), min(frame.height, bottom + margin + 1)))


def Shuffled(_random):
  order = list(SHIPS)
  _random.shuffle(order)
  return [(ship, _random.random() < 0.5) for ship in order]


def Sheet(_title, _question, _cells, _background, _out, _foot):
  """_cells: [(label, [image, ...])], images stacked in a cell."""
  cell_wide = max(max(image.width for image in images) for _, images in _cells) + 40
  cell_tall = max(sum(image.height + 16 for image in images) for _, images in _cells) + 50
  columns = 4 if len(_cells) > 4 else len(_cells)
  rows = (len(_cells) + columns - 1) // columns
  wide = max(columns * cell_wide, 1100)
  cell_wide = wide // columns
  head = 96
  sheet = Image.new('RGB', (wide, head + rows * cell_tall + 40), _background)
  draw = ImageDraw.Draw(sheet)
  draw.text((14, 10), _title, font=Font(24, True), fill=INK)
  draw.text((14, 46), _question, font=Font(17), fill=INK)
  for at, (label, images) in enumerate(_cells):
    left = (at % columns) * cell_wide
    top = head + (at // columns) * cell_tall
    draw.rectangle((left + 4, top + 4, left + cell_wide - 5, top + cell_tall - 5), outline=(70, 80, 92))
    draw.text((left + 14, top + 10), label, font=Font(26, True), fill=(255, 200, 90), stroke_width=2, stroke_fill=(0, 0, 0))
    y = top + 46
    for image in images:
      sheet.paste(image, (left + (cell_wide - image.width) // 2, y))
      y += image.height + 16
  draw.text((14, head + rows * cell_tall + 10), _foot, font=Font(14), fill=NOTE if sum(_background) < 200 else (30, 36, 44))
  sheet.save(_out, optimize=True)


def Main():
  parts, metrics, out, key_dir = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]), Path(sys.argv[4])
  out.mkdir(parents=True, exist_ok=True)
  key_dir.mkdir(parents=True, exist_ok=True)
  scales = Scales(parts)
  rng = random.Random(SEED)
  phone_full = MeasuredScale(metrics, 'p-full')
  phone_dock = MeasuredScale(metrics, 'p-full-dock-close')
  grey = (129, 149, 166)
  dark = (11, 14, 20)
  key = ['# Blind recognition test: the key', '',
         f'Seed {SEED}. Scales measured from the software-preview draw lists: phone, full station at rest {phone_full:.3f} px/m; '
         f'phone, Dock shot on a full station {phone_dock:.3f} px/m.', '',
         'In an unmirrored side view the nose points right; in an unmirrored three-quarter view the nose is toward the viewer and the right.',
         '']

  def Normalized(_view, _mode, _background, _length):
    cells = []
    for ship in SHIPS:
      subject = Subject(parts / ship / f'{ship}-{_view}-{_mode}.png', _background)
      share = _length / max(subject.width, subject.height)
      cells.append((ship, subject.resize((max(1, round(subject.width * share)), max(1, round(subject.height * share))), Image.LANCZOS)))
    return dict(cells)

  def AtScale(_view, _mode, _background, _pixels_a_metre):
    cells = {}
    for ship in SHIPS:
      name = f'{ship}-{_view}-{_mode}'
      frame = Image.open(parts / ship / f'{name}.png').convert('RGB')
      share = scales[name] * _pixels_a_metre
      small = frame.resize((max(4, round(frame.width * share)), max(4, round(frame.height * share))), Image.BOX)
      cells[ship] = CropSmall(small, _background)
    return cells

  def CropSmall(_image, _background):
    pixels = _image.load()
    left, top, right, bottom = _image.width, _image.height, 0, 0
    for y in range(_image.height):
      for x in range(_image.width):
        r, g, b = pixels[x, y]
        if abs(r - _background[0]) + abs(g - _background[1]) + abs(b - _background[2]) > 24:
          left, top, right, bottom = min(left, x), min(top, y), max(right, x), max(bottom, y)
    margin = 3
    return _image.crop((max(0, left - margin), max(0, top - margin), min(_image.width, right + margin + 1), min(_image.height, bottom + margin + 1)))

  def Write(_file, _title, _question, _images, _background, _labels, _foot, _both):
    order = Shuffled(rng)
    cells = []
    key.append(f'## {_file}')
    key.append('')
    key.append('| Label | Hull | Mirrored |')
    key.append('|---|---|---|')
    for label, (ship, mirrored) in zip(_labels, order):
      image = _images[ship]
      if mirrored:
        image = image.transpose(Image.FLIP_LEFT_RIGHT)
      stack = [image]
      if _both:
        stack = [image.resize((image.width * ENLARGE, image.height * ENLARGE), Image.NEAREST), image]
      cells.append((label, stack))
      key.append(f'| {label} | {ship} | {"yes" if mirrored else "no"} |')
    key.append('')
    Sheet(_title, _question, cells, _background, out / _file, _foot)

  question = 'For each letter: which hull is it, which way does its nose point (left or right), and how sure are you?'
  blender = 'Blender inspection frames of GameData/Models, resized; not the game. Order random, some mirrored. Key held separately.'
  native = (f'Blender frames resampled to the scale measured in the game\'s phone layout; top: the same pixels enlarged x{ENLARGE} without smoothing; '
            'bottom: native pixels. Not game frames.')
  Write('Cold-1-Side-Normalized.png', 'Blind test, cold 1: side silhouettes, each fitted to the same length', question,
        Normalized('side', 'black', grey, 420), grey, 'ABCDEFG', blender, False)
  Write('Cold-2-ThreeQuarter-Normalized.png', 'Blind test, cold 2: lit three-quarter views, each fitted to the same size', question,
        Normalized('three', 'star', dark, 420), dark, 'HJKLMNP', blender, False)
  Write('Learned-1-Side-PhoneFull.png', f'Blind test, learned 1: side silhouettes at the phone\'s full-station scale ({phone_full:.2f} px/m)', question,
        AtScale('side', 'black', grey, phone_full), grey, '1234567', native, True)
  Write('Learned-2-ThreeQuarter-PhoneFull.png', f'Blind test, learned 2: lit three-quarter views at the phone\'s full-station scale ({phone_full:.2f} px/m)',
        question, AtScale('three', 'star', dark, phone_full), dark, 'QRSTUVW', native, True)
  Write('Learned-3-ThreeQuarter-DockShot.png', f'Blind test, learned 3: lit three-quarter views at the phone\'s Dock shot scale ({phone_dock:.2f} px/m)',
        question, AtScale('three', 'star', dark, phone_dock), dark, 'abcdefg', native, True)
  Write('Learned-4-Top-PhoneFull.png', f'Blind test, learned 4: silhouettes from above at the phone\'s full-station scale ({phone_full:.2f} px/m)',
        question, AtScale('top', 'black', grey, phone_full), grey, 'tuvwxyz', native, True)
  (key_dir / 'Key.md').write_text('\n'.join(key) + '\n')
  print(f'blind sheets in {out}; key in {key_dir}; phone full {phone_full:.3f} px/m, phone dock {phone_dock:.3f} px/m')


if __name__ == '__main__':
  Main()
