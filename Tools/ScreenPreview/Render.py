"""Draws a Driver dump (JSON) as a PNG with Pillow, in Inter. See README.md.

usage: python3 Render.py in.json out.png
"""

import json
import sys
from pathlib import Path

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

INTER = Path('/usr/share/fonts/opentype/inter')
REGULAR = INTER / 'Inter-Regular.otf'
BOLD = INTER / 'Inter-Bold.otf'
FALLBACK = Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')  # the glyphs Inter lacks: ⛨ ▸ ⌖
LINE_EMS = 1.33  # as Driver.cpp measures
BACKGROUND = (4, 6, 11, 255)
NOTICE = 'Software preview of the draw list (Inter for Segoe UI); not a GPU capture. Tools/ScreenPreview'

g_fonts = {}
g_inter = set(TTFont(REGULAR).getBestCmap()) | set(TTFont(BOLD).getBestCmap())


def Fonts(_em, _bold):
  key = (round(_em * 2) / 2, _bold)
  if key not in g_fonts:
    size = max(1, int(round(key[0])))
    g_fonts[key] = (ImageFont.truetype(str(BOLD if _bold else REGULAR), size), ImageFont.truetype(str(FALLBACK), size))
  return g_fonts[key]


def Color(_rgba, _premultiplied=True):
  red, green, blue, alpha = _rgba
  if _premultiplied and alpha > 0:
    red, green, blue = red / alpha, green / alpha, blue / alpha
  return tuple(int(max(0.0, min(1.0, channel)) * 255) for channel in (red, green, blue, alpha))


def Wrap(_text, _font, _maxWidth):
  """Greedy word wrap at spaces, the same as Driver.cpp's Measure."""
  lines = []
  for paragraph in _text.split('\n'):
    line = ''
    for word in paragraph.split(' '):
      candidate = word if not line else line + ' ' + word
      if _font.getlength(candidate) <= _maxWidth + 0.5 or not line:
        line = candidate
      else:
        lines.append(line)
        line = word
    lines.append(line)
  return lines


def DrawShape(_draw, _item):
  x0, y0, x1, y1, radius, thickness, kind, _ = _item['s']
  color = Color(_item['c'])
  if kind == 0:  # box
    box = [min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1)]
    if box[2] - box[0] < 0.5 or box[3] - box[1] < 0.5:
      return
    radius = max(0, min(radius, (box[2] - box[0]) / 2, (box[3] - box[1]) / 2))
    if thickness > 0:
      _draw.rounded_rectangle(box, radius=radius, outline=color, width=max(1, int(round(thickness))))
    else:
      _draw.rounded_rectangle(box, radius=radius, fill=color)
  elif kind == 1:  # segment with round caps
    _draw.line([x0, y0, x1, y1], fill=color, width=max(1, int(round(radius * 2))))
    for x, y in ((x0, y0), (x1, y1)):
      _draw.ellipse([x - radius, y - radius, x + radius, y + radius], fill=color)
  else:  # a disc, flat; the GPU shades it as a sphere
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    r = radius if radius > 0 else (x1 - x0) / 2
    _draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=color)


def DrawText(_draw, _item):
  left, top, right, _ = _item['b']
  em = _item['em']
  font, fallback = Fonts(em, bool(_item['bold']))
  color = Color(_item['c'], False)
  for index, line in enumerate(Wrap(_item['t'], font, max(1, right - left))):
    y = top + index * em * LINE_EMS + em * 0.1
    width = font.getlength(line)
    align = _item['al']
    x = left if align == 0 else (left + (right - left - width) / 2 if align == 1 else right - width)
    if all(ord(ch) in g_inter for ch in line):
      _draw.text((x, y), line, font=font, fill=color)
      continue
    for ch in line:
      face = font if ord(ch) in g_inter else fallback
      _draw.text((x, y), ch, font=face, fill=color)
      x += face.getlength(ch)


def Render(_in, _out):
  dump = json.loads(Path(_in).read_text(encoding='utf-8'), strict=False)
  width, height = int(dump['w']), int(dump['h'])
  image = Image.new('RGBA', (width, height), BACKGROUND)
  for item in dump['items']:
    layer = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(layer)
    if 's' in item:
      DrawShape(draw, item)
    else:
      DrawText(draw, item)
    image = Image.alpha_composite(image, layer)
  strip = ImageDraw.Draw(image)
  font = ImageFont.truetype(str(REGULAR), max(12, int(height * 0.012)))
  strip.rectangle([0, height - int(height * 0.02), width, height], fill=(40, 30, 70, 255))
  strip.text((8, height - int(height * 0.019)), NOTICE, font=font, fill=(230, 220, 255, 255))
  image.convert('RGB').save(_out)


if __name__ == '__main__':
  if len(sys.argv) != 3:
    print(__doc__, file=sys.stderr)
    sys.exit(2)
  Render(sys.argv[1], sys.argv[2])
