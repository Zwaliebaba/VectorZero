# Sheets.py: the pair sheets of the look prototypes, cut from the frames in this folder and the filed baselines.
#
# Software preview, review prototype: terms the game does not have. Not the game, not a GPU capture.
#
#   python3 Sheets.py            (from this folder; writes Sheet-*.png)
#
# A tile is a crop at native pixels unless its label says enlarged, and then each pixel is repeated, never smoothed.
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
PREVIEW = HERE.parent.parent / 'Preview'
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
HEAD = 'Software preview, review prototype: terms the game does not have. Not the game, not a GPU capture. Lamp lights and their shadows are not drawn.'
WORDS = {'base': 'BASELINE, the game as built, one sample',
         'L1a': "L1a specular, the files' factors",
         'L1b': "L1b specular, the lead's factors",
         'L1c': "L1c specular, seat 5's factors",
         'L2': 'L2 fill occlusion',
         'L3a': 'L3a curve and bloom, emission as built',
         'L3b': 'L3b curve and bloom, lamps and lit glass x 4',
         'L4': 'L4 hull plates and grooves',
         'L5': 'L5 = L1b + L2 + L3b + L4, one sample',
         'L5x4': 'L5 = L1b + L2 + L3b + L4, four samples',
         'x4': 'four samples, no new term (RC01, RC10)'}
FOLDERS = {'p-start': 'Gameplay', 'p-full-shield': 'Gameplay', 't-full-dock-close': 'Gameplay', 't-arrival-02-hollin-020': 'Arrival',
           't-arrival-05-bell-072': 'Arrival', 't-arrival-08-upbell-109': 'Arrival'}


FOUR = {'p-start': 'RC01-p-start-msaa4.png', 'p-full-shield': 'RC10-p-full-shield-msaa4.png'}


def Tile(_frame, _term, _box, _times=1):
  if _term == 'base':
    path = PREVIEW / FOLDERS[_frame] / f'{_frame}.png'
  elif _term == 'x4':
    path = HERE.parent / 'RootCause' / FOUR[_frame]  # the unmodified Render.py at four samples, filed with RC01 to RC10
  else:
    path = HERE / f'{_frame}-{_term}.png'
  crop = Image.open(path).convert('RGB').crop(_box)
  if _times > 1:
    crop = crop.resize((crop.width * _times, crop.height * _times), Image.NEAREST)
  size = 'native pixels' if _times == 1 else f'enlarged {_times} times'
  kind = 'Software preview' if _term in ('base', 'x4') else 'Software preview, review prototype'
  return crop, [f'{_frame}  {_box}', WORDS[_term], f'{kind}, {size}']


def Sheet(_name, _tiles, _columns, _points=15):
  font = ImageFont.truetype(FONT, _points)
  line = _points + 5
  gap = 8
  head = line + 2 * gap
  label = 3 * line + gap
  rows = [_tiles[first:first + _columns] for first in range(0, len(_tiles), _columns)]
  width = max(sum(tile.width for tile, _ in row) + gap * (len(row) + 1) for row in rows)
  width = max(width, int(ImageDraw.Draw(Image.new('RGB', (8, 8))).textlength(HEAD, font=font)) + 2 * gap)
  height = head + sum(max(tile.height for tile, _ in row) + label + gap for row in rows)
  sheet = Image.new('RGB', (width, height), (24, 28, 34))
  draw = ImageDraw.Draw(sheet)
  draw.text((gap, gap), HEAD, font=font, fill=(236, 214, 150))
  top = head
  for row in rows:
    left = gap
    for tile, lines in row:
      sheet.paste(tile, (left, top))
      for at, text in enumerate(lines):
        while draw.textlength(text, font=font) > tile.width and len(text) > 8:
          text = text[:-2]
        draw.text((left, top + tile.height + 3 + at * line), text, font=font, fill=(228, 235, 243))
      left += tile.width + gap
    top += max(tile.height for tile, _ in row) + label + gap
  sheet.save(HERE / _name, optimize=True)
  print(_name, sheet.size)


def Main():
  start, startBox, startNear = 'p-start', (245, 345, 535, 795), (300, 372, 520, 562)
  Sheet('Sheet-1-p-start.png', [Tile(start, term, startBox) for term in ('base', 'L1a', 'L1b', 'L1c', 'L2', 'L4', 'L5', 'x4', 'L5x4')], 9, 11)
  Sheet('Sheet-1-p-start-command-3x.png', [Tile(start, term, startNear, 3) for term in ('base', 'L1a', 'L1b', 'L2', 'L4', 'L5', 'x4', 'L5x4')], 4)
  Sheet('Sheet-1-p-start-lattice-4x.png', [Tile(start, term, (325, 505, 475, 655), 4) for term in ('base', 'L1a', 'L1b', 'L1c')], 4)
  Sheet('Sheet-1-p-start-lamps-4x.png', [Tile(start, term, (300, 440, 500, 545), 4) for term in ('base', 'L3a', 'L3b', 'L5')], 2)
  hero, heroBox = 't-arrival-02-hollin-020', (577, 471, 1487, 1486)
  Sheet('Sheet-2-arrival-02-hero.png', [Tile(hero, term, heroBox) for term in ('base', 'L1b', 'L1c', 'L4', 'L5')], 3)
  bell, bellBox = 't-arrival-05-bell-072', (940, 600, 1620, 1280)
  Sheet('Sheet-3-arrival-05-bell.png', [Tile(bell, term, bellBox) for term in ('base', 'L1b', 'L1c', 'L3a', 'L3b', 'L5')], 3)
  up = 't-arrival-08-upbell-109'
  Sheet('Sheet-4-arrival-08-lock-and-bell.png', [Tile(up, 'base', (880, 1150, 1680, 1670)), Tile(up, 'L5', (880, 1150, 1680, 1670)),
                                                  Tile(up, 'base', (950, 523, 1610, 1183)), Tile(up, 'L5', (950, 523, 1610, 1183))], 4)
  shield = 'p-full-shield'
  Sheet('Sheet-5-p-full-shield.png', [Tile(shield, term, SHIELD_BOX) for term in ('base', 'L1b', 'x4', 'L5x4')], 4, 12)
  Sheet('Sheet-5-p-full-shield-coils-3x.png', [Tile(shield, term, SHIELD_NEAR, 3) for term in ('base', 'L1b', 'x4', 'L5x4')], 4)
  dock, dockBox = 't-full-dock-close', (790, 640, 1700, 1220)
  Sheet('Sheet-6-full-dock-close.png', [Tile(dock, term, dockBox) for term in ('base', 'L2', 'L4', 'L5')], 2)
  Sheet('Sheet-6-full-dock-close-truss-3x.png', [Tile(dock, term, box, 3) for box in ((1090, 720, 1270, 820), (1130, 1190, 1310, 1420))
                                                 for term in ('base', 'L1b', 'L1c')], 3)


SHIELD_BOX = (250, 150, 600, 650)
SHIELD_NEAR = (290, 250, 500, 570)

if __name__ == '__main__':
  Main()
