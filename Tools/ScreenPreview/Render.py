"""Draws a Driver dump (JSON) as a PNG with Pillow, in Inter. See README.md.

usage: python3 Render.py in.json out.png
"""

import functools
import json
import math
import sys
from pathlib import Path

import numpy as np

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

INTER = Path('/usr/share/fonts/opentype/inter')
REGULAR = INTER / 'Inter-Regular.otf'
BOLD = INTER / 'Inter-Bold.otf'
FALLBACK = Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')  # the glyphs Inter lacks: ⛨ ▸ ⌖
LINE_EMS = 1.33  # as Driver.cpp measures
BACKGROUND = (11, 17, 25, 255)  # Ui::DEFAULT_THEME.background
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


def Frac(_value):
  return _value - np.floor(_value)


def Hash(_point):
  p = Frac(_point * 0.1031)
  p += np.sum(p * (np.roll(p, -1, axis=-1) + 33.33), axis=-1)[..., None]
  return Frac((p[..., 0] + p[..., 1]) * p[..., 2])


def Noise(_point):
  cell = np.floor(_point)
  f = Frac(_point)
  w = f * f * (3 - 2 * f)
  mix = lambda _a, _b, _t: _a + (_b - _a) * _t
  a = mix(Hash(cell), Hash(cell + [1, 0, 0]), w[..., 0])
  b = mix(Hash(cell + [0, 1, 0]), Hash(cell + [1, 1, 0]), w[..., 0])
  c = mix(Hash(cell + [0, 0, 1]), Hash(cell + [1, 0, 1]), w[..., 0])
  d = mix(Hash(cell + [0, 1, 1]), Hash(cell + [1, 1, 1]), w[..., 0])
  return mix(mix(a, b, w[..., 1]), mix(c, d, w[..., 1]), w[..., 2])


def Terrain(_point):
  return Noise(_point) * 0.57 + Noise(_point * 2.03 + 4.7) * 0.29 + Noise(_point * 4.07 + 9.2) * 0.14


def Smooth(_low, _high, _value):
  t = np.clip((_value - _low) / (_high - _low), 0, 1)
  return t * t * (3 - 2 * t)


def Fractal(_point):
  # Five octaves, as PlanetPS.hlsl's Fractal.
  total = np.zeros(_point.shape[:-1])
  weight = 0.5
  p = _point
  for _ in range(5):
    total = total + Noise(p) * weight
    p = p * 2.03 + [1.7, 9.2, 4.1]
    weight *= 0.5
  return total / 0.96875


@functools.lru_cache(maxsize=64)
def SurfaceImage(_diameter, _kind, _right, _up, _packed, _rgba):
  # The same procedural surface as PlanetPS.hlsl (D181, ADR-041); not a GPU capture.
  size = max(1, int(math.ceil(_diameter)))
  y, x = np.mgrid[:size, :size].astype(float)
  radius = _diameter / 2
  x = (x + 0.5 - radius) / radius
  y = -(y + 0.5 - radius) / radius
  across = x * x + y * y
  z = np.sqrt(np.clip(1 - across, 0, 1))
  n = np.stack([x, y, z], axis=-1)
  toward = math.sqrt(max(0, 1 - _right * _right - _up * _up)) * (1 if _kind == 13 else -1)
  light = np.array([_right, _up, toward])
  palette = _packed // 4096
  seed = _packed - palette * 4096
  offset = (np.array([seed * 0.1731, seed * 0.3713, seed * 0.5119]) % 1.0) * 97.0
  mix = lambda _a, _b, _t: np.array(_a) + (np.array(_b) - np.array(_a)) * np.asarray(_t)[..., None]
  q = n * 2.1 + offset
  warp = np.stack([Fractal(q), Fractal(q + [5.2, 1.3, 2.8]), Fractal(q + [1.7, 9.2, 3.1])], axis=-1)
  height = Fractal(q + warp * 1.6)
  detail = Noise(n * 40.0 + offset)
  swirl = n * 2.6 + warp * 2.2 + offset * 1.7 + [3.3, 0.7, 5.9]
  cloud = np.zeros_like(height)
  air = [0.30, 0.52, 0.80]
  if palette == 0:
    land = Smooth(0.50, 0.53, height)
    ocean = mix([0.05, 0.16, 0.30], [0.20, 0.42, 0.56], Smooth(0.32, 0.50, height))
    ground = mix([0.56, 0.52, 0.42], [0.74, 0.69, 0.56], Smooth(0.53, 0.70, height))
    surface = mix(ocean, ground * (0.90 + detail[..., None] * 0.2), land)
    polar = Smooth(0.70, 0.92, np.abs(y) + (height - 0.5) * 0.3)
    surface = mix(surface, [0.86, 0.90, 0.93], polar)
    cloud = Smooth(0.48, 0.72, Fractal(swirl)) * 0.92
  elif palette == 1:
    surface = mix([0.22, 0.09, 0.05], [0.70, 0.40, 0.20], Smooth(0.30, 0.72, height)) * (0.85 + detail[..., None] * 0.3)
    surface = mix(surface, [0.80, 0.72, 0.62], Smooth(0.88, 0.98, np.abs(y)) * 0.7)
    cloud = Smooth(0.62, 0.80, Fractal(swirl)) * 0.25
    air = [0.62, 0.36, 0.20]
  elif palette == 2:
    crack = 1 - Smooth(0.0, 0.035, np.abs(Fractal(q * 1.7) - 0.5))
    surface = mix([0.62, 0.74, 0.84], [0.92, 0.95, 0.98], height)
    surface = mix(surface, [0.30, 0.44, 0.58], crack * 0.6)
    cloud = Smooth(0.60, 0.80, Fractal(swirl)) * 0.35
    air = [0.45, 0.65, 0.85]
  else:
    surface = mix([0.20, 0.20, 0.22], [0.58, 0.56, 0.54], Smooth(0.35, 0.70, height)) * (0.85 + detail[..., None] * 0.3)
    air = [0.35, 0.38, 0.42]
  surface = mix(surface, [0.93, 0.95, 0.97], cloud)
  facing = np.sum(n * light, axis=-1)
  daylight = Smooth(-0.18, 0.45, facing)
  lit = surface * (0.035 + daylight[..., None] * 1.02)
  rim = (1 - z) ** 2.6 * (0.15 + 0.85 * Smooth(-0.3, 0.6, facing))
  base = np.array(Color(_rgba)[:3]) / 255
  rgb = np.clip(lit + np.array(air) * rim[..., None] * 0.75, 0, 1) * base
  coverage = np.clip(.5 - (np.sqrt(across) - 1) * radius, 0, 1) * _rgba[3]
  pixels = np.dstack([np.clip(rgb * 255, 0, 255), coverage * 255]).astype(np.uint8)
  return Image.fromarray(pixels)


@functools.lru_cache(maxsize=128)
def SphereImage(_diameter, _kind, _right, _up, _rgba):
  # The same bounded material family as ShapePS.hlsl; not a GPU capture.
  size = max(1, int(math.ceil(_diameter)))
  y, x = np.mgrid[:size, :size].astype(float)
  radius = _diameter / 2
  x = (x + 0.5 - radius) / radius
  y = -(y + 0.5 - radius) / radius
  across = x * x + y * y
  z = np.sqrt(np.clip(1 - across, 0, 1))
  normal = np.stack([x, y, z], axis=-1)
  toward = math.sqrt(max(0, 1 - _right * _right - _up * _up)) * (1 if _kind % 2 == 0 else -1)
  light = np.array([_right, _up, toward])
  daylight = np.clip(np.sum(normal * light, axis=-1), 0, 1)
  base = np.array(Color(_rgba)[:3]) / 255
  if _kind == 11:
    rgb = np.broadcast_to(base, (*across.shape, 3))
  elif _kind == 12:
    shade = .68 + z * .32 - Noise(np.stack([x * 31, -y * 31, np.full_like(x, 7)], axis=-1)) * .12
    rgb = base + (np.array([1., .96, .79]) - base) * shade[..., None]
  elif _kind < 4:
    rgb = base * (0.22 + daylight[..., None] * 0.78)
  else:
    height = Terrain(normal * 2.7 + [1.7, 5.2, 8.3])
    detail = Noise(normal * 32)
    family = (_kind - 4) // 2
    mix = lambda _a, _b, _t: np.array(_a) + (np.array(_b) - np.array(_a)) * np.asarray(_t)[..., None]
    if family == 0:
      land = Smooth(0.49, 0.515, height)
      ocean = mix([.018, .10, .23], [.04, .30, .43], Smooth(.35, .50, height))
      continent = mix([.19, .29, .17], [.52, .46, .30], Smooth(.55, .70, height))
      surface = mix(ocean, continent * (.92 + detail[..., None] * .16), land)
      polar = Smooth(.76, .94, np.abs(y) + height * .08)
      surface = mix(surface, [.78, .85, .87], polar)
      wind = normal + np.stack([np.sin(y * 11) * .12, np.zeros_like(y), np.cos(x * 8) * .07], axis=-1)
      clouds = Smooth(.53, .69, Terrain(wind * 8 + [9.1, .4, 3.2]))
      surface = mix(surface, [.89, .93, .95], clouds * .86)
      reflected = 2 * np.sum(normal * light, axis=-1)[..., None] * normal - light
      glint = np.clip(reflected[..., 2], 0, 1) ** 28
      surface += ((1 - land) * (1 - clouds) * glint * daylight * .26)[..., None]
      air = [.10, .34, .61]
    elif family == 1:
      surface = mix([.24, .095, .045], [.67, .36, .16], height) * (.88 + detail[..., None] * .24)
      surface = mix(surface, [.72, .66, .54], Smooth(.91, .99, np.abs(y)) * .6)
      air = [.29, .15, .08]
    else:
      bands = np.sin(y * 19 + height * 7) * .5 + .5
      surface = mix([.24, .43, .59], [.83, .90, .93], np.clip(height + bands * .36, 0, 1))
      surface *= .96 + detail[..., None] * .08
      air = [.15, .28, .40]
    rim = (1 - z) ** 3.5 * (.1 + daylight * .9)
    rgb = np.clip(surface * (.11 + daylight[..., None] * .99) + np.array(air) * rim[..., None] * .65, 0, 1) * base
  coverage = np.clip(.5 - (np.sqrt(across) - 1) * radius, 0, 1)
  alpha = (np.clip(1 - np.sqrt(across), 0, 1) ** 3 if _kind == 11 else coverage) * _rgba[3]
  pixels = np.dstack([np.clip(rgb * 255, 0, 255), alpha * 255]).astype(np.uint8)
  return Image.fromarray(pixels)


def DrawShape(_draw, _item, _layer):
  x0, y0, x1, y1, radius, thickness, kind, padding = _item['s']
  color = Color(_item['c'])
  if kind == 10:  # one-instance vertical gradient, matching the native shader
    left, top = int(math.floor(x0)), int(math.floor(y0))
    width, height = max(1, int(math.ceil(x1 - x0))), max(1, int(math.ceil(y1 - y0)))
    rows = np.linspace(1, padding, height)[:, None] * np.array(color[:3])[None, :]
    rgb = Image.fromarray(np.uint8(np.clip(rows, 0, 255))[:, None, :]).resize((width, height))
    rgb = rgb.convert('RGBA')
    rgb.putalpha(color[3])
    mask = Image.new('L', (width, height), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, width - 1, height - 1], radius=max(0, radius), fill=255)
    _layer.paste(rgb, (left, top), mask)
  elif kind == 0:  # box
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
  elif kind in (13, 14):  # a procedural surface, drawn by the planets pipeline
    surface = SurfaceImage(round(x1 - x0, 3), int(kind), round(thickness, 6), round(padding, 6), int(round(radius)), tuple(_item['c']))
    _layer.alpha_composite(surface, (int(math.floor(x0)), int(math.floor(y0))))
  else:  # native Lambert shading and smooth ocean/rock/ice materials
    if radius <= 0:
      return
    sphere = SphereImage(round(radius * 2, 3), int(kind), round(thickness, 6), round(padding, 6), tuple(_item['c']))
    _layer.alpha_composite(sphere, (int(math.floor(x0)), int(math.floor(y0))))



def DrawText(_draw, _item):
  left, top, right, _ = _item['b']
  em = _item['em']
  font, fallback = Fonts(em, bool(_item['bold']))
  color = Color(_item['c'], False)
  for index, line in enumerate([_item['t']] if _item.get('nowrap') else Wrap(_item['t'], font, max(1, right - left))):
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
    if 's' in item:
      values = item['s']
      margin = values[4] + 2 if values[6] == 1 else 2
      left = max(0, int(math.floor(min(values[0], values[2]) - margin)))
      top = max(0, int(math.floor(min(values[1], values[3]) - margin)))
      right = min(width, int(math.ceil(max(values[0], values[2]) + margin)))
      bottom = min(height, int(math.ceil(max(values[1], values[3]) + margin)))
      if right <= left or bottom <= top:
        continue
      layer = Image.new('RGBA', (right - left, bottom - top), (0, 0, 0, 0))
      local = dict(item)
      local['s'] = list(values)
      local['s'][0] -= left
      local['s'][2] -= left
      local['s'][1] -= top
      local['s'][3] -= top
      DrawShape(ImageDraw.Draw(layer), local, layer)
      image.alpha_composite(layer, (left, top))
    else:
      layer = Image.new('RGBA', (width, height), (0, 0, 0, 0))
      DrawText(ImageDraw.Draw(layer), item)
      image = Image.alpha_composite(image, layer)
  strip = ImageDraw.Draw(image)
  font = ImageFont.truetype(str(REGULAR), max(12, int(height * 0.012)))
  strip.rectangle([0, height - int(height * 0.02), width, height], fill=(17, 27, 38, 255))
  strip.text((8, height - int(height * 0.019)), NOTICE, font=font, fill=(228, 235, 243, 255))
  image.convert('RGB').save(_out)


if __name__ == '__main__':
  if len(sys.argv) != 3:
    print(__doc__, file=sys.stderr)
    sys.exit(2)
  Render(sys.argv[1], sys.argv[2])
