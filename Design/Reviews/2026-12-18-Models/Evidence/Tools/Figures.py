"""Annotated figures for the illustrated review: numbered marks on a copy of a source frame, and a legend under it.

usage: python3 Figures.py REVIEW_DIR

Review tooling. The source frames are never altered: each figure is a copy with marks drawn on it, and its legend names
the source, the crop box and the kind of evidence. Marks say where to look; the words beside them are the observation.
"""

import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
BOLD = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
MARK = (255, 200, 90)
INK = (220, 226, 232)

FIGURES = [
  ('F01-Start-Station-Tablet.png', 'Evidence/Lead/t-start-station-native.png',
   'Figure 1. The first station a player owns, tablet, native pixels. Software preview of t-start, crop (901, 379, 1673, 1406).',
   [(300, 300, 'Command\'s band: one dark zone holds every window and the lock. The station\'s best passage.'),
    (360, 500, 'Three empty-site Collars: a cage of 72 identical blocks, the busiest thing in the frame.'),
    (180, 775, 'The Keel\'s radiators: dark celled boards on a mid-spar. First read: solar arrays, which the science forbids.'),
    (455, 350, 'The lock the arrival ends against: a plain drum, with its lettering mapped upside-down.'),
    (400, 105, 'Whip aerials one pixel wide: drawn as broken lines at one sample a pixel.'),
    (560, 700, 'The star\'s shadow works: the cage\'s shadow falls across the board.')]),
  ('F02-Hero-Ship-Shot2.png', 'Evidence/Lead/t-arrival-02-hollin-020-ship.png',
   'Figure 2. The seat\'s ship in the arrival, shot 2 at 20 s, tablet, native pixels. Software preview of t-arrival-02-hollin-020, crop (577, 471, 1487, 1486).',
   [(560, 440, 'About 900 px of ship and a few dozen flat faces: 93% of the hull maps to one blank texel.'),
    (235, 665, 'The bell: 16 sides at every ring.'),
    (340, 430, 'Radiators read as solar wings.'),
    (520, 565, 'Tank caps of 12 sides on plain blocks: no thrust structure, no feed lines.'),
    (470, 400, 'The dorsal port: the only secondary detail on the roof.'),
    (650, 447, 'A lamp: a cream box on a cream hull.')]),
  ('F03-Bell-Shot5.png', 'Evidence/Agent4/Crop-t-arrival-05-bell-072-940-600-1620-1280.png',
   'Figure 3. Into the bell, shot 5 at 72 s, tablet, native pixels. Software preview of t-arrival-05-bell-072, crop (940, 600, 1620, 1280). The film holds views like this for about 24 s.',
   [(592, 250, 'The rim: 16 straight edges of about 120 px. Rim error 6.0 px (technical seat).'),
    (340, 250, 'The hot face: one flat colour over 218 x 215 px. It lights nothing.'),
    (200, 440, 'The inner wall: a straight cone to a flat plate. No throat, no chamber, no channels.'),
    (110, 60, 'The stern: blank chamfered blocks.')]),
  ('F04-Dock-Full-Station-Desktop.png', 'Evidence/Lead/d-full-dock-close-dock-native.png',
   'Figure 4. The Dock of a fully built station, desktop, native pixels. Software preview of d-full-dock-close, crop (960, 600, 2400, 1280). Lamp light is not drawn in this kind of picture.',
   [(757, 222, 'The seat\'s own ship at Command\'s lock: a cream sliver on a cream wall, 77 x 148 px.'),
    (885, 205, 'Two Survey ships and the Settler in one volume: hulls pass through each other. The fault is the berth spacing.'),
    (1045, 285, 'The Settler\'s shadow side: bells and tanks fall to black; only the window rows carry it.'),
    (368, 422, 'GuardShip: the one hull here whose role reads from its outline.'),
    (280, 550, 'Freighter: a cab, a row of boxes and twin ends. A second one lies above it.'),
    (1272, 110, 'Trader: three spheres, in the seat\'s blue although it is a visitor.'),
    (640, 592, 'Habitat rings: a level that can be counted.')]),
]


def Font(_size, _bold=False):
  return ImageFont.truetype(BOLD if _bold else FONT, _size)


def Wrap(_draw, _text, _font, _width):
  lines, line = [], ''
  for word in _text.split():
    trial = (line + ' ' + word).strip()
    if _draw.textlength(trial, font=_font) > _width and line:
      lines.append(line)
      line = word
    else:
      line = trial
  lines.append(line)
  return lines


def Main():
  review = Path(sys.argv[1])
  out = review / 'Illustrated'
  out.mkdir(exist_ok=True)
  for name, source, title, marks in FIGURES:
    frame = Image.open(review / source).convert('RGB')
    wide = max(frame.width, 900)
    probe = ImageDraw.Draw(frame)
    body = Font(17)
    legend = []
    for at, (_, _, text) in enumerate(marks, 1):
      legend += [(at, line) for line in Wrap(probe, text, body, wide - 70)]
    head = Wrap(probe, title, Font(17, True), wide - 28)
    tall = frame.height + 16 + 24 * len(head) + 10 + 24 * len(legend) + 16
    figure = Image.new('RGB', (wide, tall), (9, 12, 18))
    figure.paste(frame, ((wide - frame.width) // 2, 0))
    draw = ImageDraw.Draw(figure)
    offset = (wide - frame.width) // 2
    for at, (x, y, _) in enumerate(marks, 1):
      cx, cy = offset + x, y
      draw.ellipse((cx - 15, cy - 15, cx + 15, cy + 15), outline=(0, 0, 0), width=5)
      draw.ellipse((cx - 15, cy - 15, cx + 15, cy + 15), outline=MARK, width=3)
      draw.text((cx + 19, cy - 13), str(at), font=Font(22, True), fill=MARK, stroke_width=3, stroke_fill=(0, 0, 0))
    y = frame.height + 12
    for line in head:
      draw.text((14, y), line, font=Font(17, True), fill=INK)
      y += 24
    y += 10
    last = 0
    for at, line in legend:
      if at != last:
        draw.text((14, y), f'{at}', font=Font(17, True), fill=MARK)
        last = at
      draw.text((44, y), line, font=body, fill=INK)
      y += 24
    figure.save(out / name, optimize=True)
    print('wrote', out / name, figure.size)


if __name__ == '__main__':
  Main()
