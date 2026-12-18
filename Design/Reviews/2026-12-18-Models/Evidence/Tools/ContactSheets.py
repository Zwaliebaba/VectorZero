"""Labeled contact sheets from the review's Blender turnarounds, and the ships' lineups.

usage: python3 ContactSheets.py PARTS_DIR OUT_DIR

Review tooling. It reads the frames BatchTurnarounds.py wrote (PARTS_DIR/<Part>/<Part>-<view>-<mode>.png) and the
Shots-*.log lines beside them (each frame's scale in metres a pixel), and writes to OUT_DIR:
  Sheets/<Part>-Turnaround.png    six views in the star's light (Blender, Render.py's materials)
  Sheets/<Part>-Diagnostics.png   lamps out, clay, wireframe, shading normals, materials, base colour, back faces
  Lineup/Ships-<view>-Normalized-<mode>.png    every hull fitted to the same display size
  Lineup/Ships-<view>-CommonScale-<mode>.png   every hull at one scale in metres a pixel
The frames themselves are never altered: a sheet is made of resized copies, and says so in its foot.
"""

import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[5]
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))
from PartNames import PART_IDS  # noqa: E402

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SHIPS = ('SeatShip', 'SurveyShip', 'Raider', 'GuardShip', 'Trader', 'Freighter', 'Settler')
LENGTHS = {'SeatShip': 30, 'SurveyShip': 45, 'GuardShip': 60, 'Freighter': 110, 'Settler': 120, 'Trader': 80, 'Raider': 50}
INK = (200, 210, 220)
FOOT = 'Blender (Cycles) inspection renders of GameData/Models, not the game. Resized copies of the source frames.'


def Scales(_parts):
  """Each frame's metres a pixel, from the SHOT lines."""
  scales = {}
  for log in _parts.glob('Shots-*.log'):
    for line in log.read_text().splitlines():
      found = re.search(r'SHOT (\S+)\.png .*m_per_px=([0-9.]+)', line)
      if found:
        scales[found.group(1)] = float(found.group(2))
  return scales


def Font(_size, _bold=False):
  return ImageFont.truetype(BOLD if _bold else FONT, _size)


def Grid(_cells, _columns, _cell, _title, _out, _scales=None, _background=(9, 12, 18)):
  """_cells: [(label, path)]. A grid of resized frames, each with its label and, where known, a 10 m scale bar."""
  rows = (len(_cells) + _columns - 1) // _columns
  head = 54
  foot = 30
  sheet = Image.new('RGB', (_columns * _cell, head + rows * _cell + foot), _background)
  draw = ImageDraw.Draw(sheet)
  draw.text((14, 12), _title, font=Font(26, True), fill=INK)
  for at, (label, path) in enumerate(_cells):
    left = (at % _columns) * _cell
    top = head + (at // _columns) * _cell
    if path is None or not Path(path).exists():
      draw.text((left + 14, top + 14), f'{label}: no frame', font=Font(18), fill=(200, 80, 80))
      continue
    frame = Image.open(path).convert('RGB')
    share = _cell / frame.width
    sheet.paste(frame.resize((_cell, int(frame.height * share)), Image.LANCZOS), (left, top))
    draw.rectangle((left, top, left + _cell - 1, top + _cell - 1), outline=(40, 48, 60))
    draw.text((left + 10, top + 8), label, font=Font(18, True), fill=INK, stroke_width=2, stroke_fill=(0, 0, 0))
    scale = (_scales or {}).get(Path(path).stem)
    if scale:
      meters = 10.0 if scale * frame.width > 40 else (1.0 if scale * frame.width > 4 else 0.25)
      if scale * frame.width > 400:
        meters = 100.0
      bar = meters / scale * share
      y = top + _cell - 22
      draw.line((left + 12, y, left + 12 + bar, y), fill=(255, 200, 90), width=3)
      draw.text((left + 18 + bar, y - 10), f'{meters:g} m', font=Font(15), fill=(255, 200, 90), stroke_width=2, stroke_fill=(0, 0, 0))
  draw.text((14, head + rows * _cell + 6), FOOT, font=Font(15), fill=(130, 140, 150))
  _out.parent.mkdir(parents=True, exist_ok=True)
  sheet.save(_out, optimize=True)


def PartSheets(_parts, _out, _scales):
  for name in sorted(PART_IDS, key=PART_IDS.get):
    folder = _parts / name

    def Frame(_view, _mode, _dark=False):
      return folder / f'{name}-{_view}-{_mode}{"-dark" if _dark else ""}.png'

    turnaround = [('three-quarter front', Frame('three', 'star')), ('three-quarter rear', Frame('threerear', 'star')),
                  ('top', Frame('top', 'star')), ('front', Frame('front', 'star')), ('side', Frame('side', 'star')),
                  ('rear', Frame('rear', 'star'))]
    Grid(turnaround, 3, 640, f'{name}  ·  turnaround, lamps lit, the star over the camera\'s left shoulder', _out / 'Sheets' / f'{name}-Turnaround.png',
         _scales)
    diagnostics = [('lamps out', Frame('three', 'star', True)), ('clay: form and facets', Frame('three', 'clay')),
                   ('wireframe', Frame('three', 'wire')), ('shading normals', Frame('three', 'normals')),
                   ('materials (false colour)', Frame('three', 'materials')), ('base colour, unlit', Frame('three', 'albedo')),
                   ('back faces in magenta', Frame('three', 'backfaces')), ('back faces, from the rear', Frame('threerear', 'backfaces'))]
    Grid(diagnostics, 4, 560, f'{name}  ·  diagnostics, three-quarter view', _out / 'Sheets' / f'{name}-Diagnostics.png', _scales)


def Lineups(_parts, _out, _scales):
  for view in ('side', 'front', 'top', 'three', 'threerear', 'rear'):
    for mode in ('star', 'black', 'clay'):
      cells = [(f'{name}  {LENGTHS[name]} m', _parts / name / f'{name}-{view}-{mode}.png') for name in SHIPS]
      if not all(path.exists() for _, path in cells):
        continue
      Grid(cells, 4, 520, f'The seven hulls, {view} view, {mode}: NORMALIZED, each fitted to the same display size',
           _out / 'Lineup' / f'Ships-{view}-Normalized-{mode}.png', _scales)
      # Common scale: every frame resized to the coarsest scale among them, on one row, bottom-aligned on a midline.
      coarsest = max(_scales[path.stem] for _, path in cells)
      frames = []
      for label, path in cells:
        frame = Image.open(path).convert('RGB')
        share = _scales[path.stem] / coarsest
        size = max(8, int(round(frame.width * share)))
        frames.append((label, frame.resize((size, size), Image.LANCZOS)))
      gap = 12
      width = sum(frame.width for _, frame in frames) + gap * (len(frames) + 1)
      tall = max(frame.height for _, frame in frames)
      sheet = Image.new('RGB', (width, tall + 110), (9, 12, 18))
      draw = ImageDraw.Draw(sheet)
      draw.text((14, 10), f'The seven hulls, {view} view, {mode}: COMMON SCALE, {coarsest:.3f} m a pixel', font=Font(24, True), fill=INK)
      x = gap
      for label, frame in frames:
        sheet.paste(frame, (x, 50 + (tall - frame.height) // 2))
        draw.text((x + 4, 50 + tall + 4), label, font=Font(15, True), fill=INK)
        x += frame.width + gap
      bar = 50.0 / coarsest
      draw.line((14, tall + 96, 14 + bar, tall + 96), fill=(255, 200, 90), width=3)
      draw.text((22 + bar, tall + 86), '50 m   ·   ' + FOOT, font=Font(14), fill=(255, 200, 90))
      sheet.save(_out / 'Lineup' / f'Ships-{view}-CommonScale-{mode}.png', optimize=True)


def Main():
  parts = Path(sys.argv[1])
  out = Path(sys.argv[2])
  scales = Scales(parts)
  PartSheets(parts, out, scales)
  Lineups(parts, out, scales)
  print('sheets written to', out)


if __name__ == '__main__':
  Main()
