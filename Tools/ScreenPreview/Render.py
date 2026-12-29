"""Draws a Driver dump (JSON) as a PNG with Pillow, in Inter. See README.md.

usage: python3 Render.py in.json out.png
"""

import functools
import json
import math
import os
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Terrain as Slant  # noqa: E402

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


def Decode(_display):
  # The sRGB transfer, as NeuronClient::LinearFromDisplay and the shaders' (C-25): light from a display value.
  display = np.clip(np.asarray(_display, dtype=float), 0, 1)
  return np.where(display <= 0.04045, display / 12.92, ((display + 0.055) / 1.055) ** 2.4)


def Encode(_linear):
  # What the back buffer's sRGB view writes for light (C-25): a display value from light.
  linear = np.clip(np.asarray(_linear, dtype=float), 0, 1)
  return np.where(linear <= 0.0031308, linear * 12.92, 1.055 * linear ** (1 / 2.4) - 0.055)


def CompositeLinear(_image, _left, _top, _rgb, _alpha):
  # A 3D pass's straight colour _rgb, in light, over _image at (_left, _top) by its coverage _alpha, blended in light as
  # the sRGB view blends, and written back encoded (C-25).
  height, width = _alpha.shape
  region = np.asarray(_image.crop((_left, _top, _left + width, _top + height))).astype(float) / 255.0
  under = Decode(region[..., :3])
  a = _alpha[..., None]
  region[..., :3] = Encode(_rgb * a + under * (1 - a))
  region[..., 3] = _alpha + region[..., 3] * (1 - _alpha)
  _image.paste(Image.fromarray(np.clip(region * 255 + 0.5, 0, 255).astype(np.uint8), 'RGBA'), (_left, _top))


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
    total = total + BackdropNoise(p) * weight
    p = p * 2.03 + [1.7, 9.2, 4.1]
    weight *= 0.5
  return total / 0.96875


def MixColor(_a, _b, _t):
  return np.asarray(_a) + (np.asarray(_b) - np.asarray(_a)) * np.asarray(_t)[..., None]


def Vortex(n, _eye, _size, _spin):
  eye = _eye / np.linalg.norm(_eye)
  east = np.cross([0, 1, 0], eye)
  east /= np.linalg.norm(east)
  north = np.cross(eye, east)
  p = np.stack([n @ east, n @ north], axis=-1) / _size
  radius = np.linalg.norm(p, axis=-1) + 4.0 * np.clip(-(n @ eye), 0, 1)
  angle = _spin * (1.0 - Smooth(0.0, 1.85, radius))
  turn = np.stack([-p[..., 1], p[..., 0]], axis=-1)
  drift = ((np.cos(angle) - 1)[..., None] * p + np.sin(angle)[..., None] * turn) * _size
  return east * drift[..., :1] + north * drift[..., 1:], radius


def CloudDecks(n, offset, scale):
  # PlanetPS.hlsl's tangent-plane storms and the cloud bands carried around them.
  drift, eye = Vortex(n, [-0.42, 0.34, 0.84], [0.205, 0.106], 5.5)
  flow = n + drift
  drift, north = Vortex(n, [0.46, 0.23, 0.86], [0.084, 0.046], -3.8)
  flow += drift
  drift, south = Vortex(n, [0.36, -0.45, 0.82], [0.096, 0.048], 4.2)
  flow += drift
  resolved = Smooth(28, 120, scale)
  fine = Smooth(110, 420, scale)
  roll = Fractal(flow * [5, 9, 5] + offset) - 0.5
  curl = flow * [13, 28, 13] + offset + roll[..., None] * 2.8
  eddies = Fractal(curl) - 0.5
  latitude = flow[..., 1] + 0.13 * roll + 0.043 * eddies * resolved
  jet = np.stack([flow[..., 0], latitude, flow[..., 2]], axis=-1)
  streak = Fractal(jet * [3, 51, 3] + offset * 1.3) - 0.5
  thread = BackdropNoise(jet * [24, 180, 24] + offset + streak[..., None] * 1.7) - 0.5
  filaments = streak * resolved + thread * 0.32 * fine
  belt = (0.57 * np.sin(latitude * 23 + offset[0]) + 0.39 * np.sin(latitude * 9 + offset[1])
          + 0.16 * np.sin(latitude * 63 + 3 * roll) * resolved + filaments)
  deck = MixColor([0.99, 0.94, 0.84], [0.84, 0.60, 0.39], Smooth(-0.52, 0.22, belt))
  deck = MixColor(deck, [0.51, 0.30, 0.20], Smooth(0.14, 0.79, belt))
  deck = MixColor(deck, [0.31, 0.35, 0.40], Smooth(0.59, 1.05, belt + roll))
  plume = 0.24 * eddies * resolved + 0.19 * filaments
  wall = 1 - Smooth(0.02, 0.31, np.abs(eye + plume - 0.94))
  pearls = 1 - Smooth(0.24, 1, np.minimum(north, south) + plume)
  deck = MixColor(deck, [1.0, 0.95, 0.85], np.maximum(0.76 * wall, 0.86 * pearls))
  copper = MixColor([0.63, 0.24, 0.13], [1, 0.68, 0.43], Smooth(-0.24, 0.32, 0.8 * eddies + filaments + flow[..., 1] - 0.34))
  deck = MixColor(deck, copper, 1 - Smooth(0.54, 0.98, eye + plume))
  return deck * (1 + 0.34 * filaments + 0.19 * eddies * resolved)[..., None]


def Impact(rock, sun, scale):
  cell = np.floor(rock)
  center = 0.5 + (np.stack([BackdropHash(cell), BackdropHash(cell + 3.1), BackdropHash(cell + 7.7)], axis=-1) - 0.5) * 0.32
  radial = (Frac(rock) - center) / (0.13 + 0.14 * BackdropHash(cell + 1.9))[..., None]
  basin = np.linalg.norm(radial, axis=-1)
  lip = 1 - Smooth(0, 0.25, np.abs(basin - 1))
  pit = 1 - Smooth(0.5, 1, basin)
  wall = 1 - Smooth(0, 0.34, np.abs(basin - 0.73))
  return (0.32 * lip - 0.36 * pit + np.sum(radial * sun, axis=-1) * (0.35 * lip - 0.76 * wall)) * Smooth(3, 15, scale)


def SurfacePattern(n, _packed, scale, light):
  # PlanetPS.hlsl's Surface: the ground under the normals n, in the body's frame, unlit. It returns the ground with its
  # haze laid over, the air, how strongly the limb glows in light, and the ground's Minnaert exponent.
  palette = _packed // 4096
  seed = _packed - palette * 4096
  offset = Frac(np.array([0.1731, 0.3713, 0.5119], dtype=np.float32) * np.float32(seed)) * 97.0
  resolved = Smooth(25.0, 110.0, scale)
  if palette >= 4:
    return CloudDecks(n, offset, scale), [0.85, 0.76, 0.60], 0.26 + 0.06 * resolved, 0.9
  sun = light - n * (n @ light)[..., None]
  q = n * 2.1 + offset
  warp = np.stack([Fractal(q), Fractal(q + [5.2, 1.3, 2.8]), Fractal(q + [1.7, 9.2, 3.1])], axis=-1)
  height = Fractal(q + warp * 1.6)
  detail = 0.5 + (BackdropNoise(n * 40.0 + offset) - 0.5) * resolved
  swirl = n * 2.6 + warp * 2.2 + offset * 1.7 + [3.3, 0.7, 5.9]
  haze = np.zeros_like(height)
  hazeColor = [0.0, 0.0, 0.0]
  air = [0.0, 0.0, 0.0]
  rimStrength = 0.0
  minnaert = 1.0
  if palette == 0:
    # Ice shell, as Cradle (D194): bright ice, reddish-brown lineae and chaos, no clouds, no air.
    nearDetail = Smooth(160, 660, scale)
    grain = (BackdropNoise(n * 282 + offset + 2 * detail[..., None]) - 0.5) * nearDetail
    shelf = n * 78 + offset + 2.7 * warp + grain[..., None] * 0.39
    a, b, c = BackdropNoise(shelf), BackdropNoise(shelf + 7.6), BackdropNoise(shelf + 19.3)
    gap = np.abs(np.maximum(a, b) - np.maximum(np.minimum(a, b), c))
    seam = 1 - Smooth(0, 0.045, gap)
    chaos = Smooth(0.44, 0.70, height + (detail - 0.5) * 0.25)
    rubble = (np.maximum(a, np.maximum(b, c)) - 0.60) * resolved + grain * 0.82
    surface = MixColor([0.87, 0.95, 1.0], [0.39, 0.58, 0.73], chaos)
    surface *= (0.98 + (detail - 0.5) * 0.22 + rubble * (0.32 + 0.35 * chaos))[..., None]
    surface = MixColor(surface, [0.24, 0.32, 0.39], seam * nearDetail * (0.32 + 0.46 * chaos))
    core = ridge = relief = 0.0
    for band in range(7):
      key = offset + np.array([band * 1.37, band * 2.71, band * 0.53], dtype=np.float32)
      axis = np.array([1.0, 0.045, 0.21]) if band == 0 else np.array([BackdropHash(key), BackdropHash(key + [5.1, 0, 0]), BackdropHash(key + [0, 9.3, 0])]) - 0.5
      axis /= np.linalg.norm(axis)
      distance = (n + (warp - 0.5) * 0.12) @ axis + (BackdropNoise(n * 4 + key) - 0.5) * 0.06
      distance += (detail - 0.5) * 0.009 + grain * 0.002
      breadth = 0.006 if band == 0 else 0.003 + 0.007 * BackdropHash(key + [0, 0, 3.7])
      width = breadth * (0.83 + 0.34 * detail)
      footprint = np.maximum(width, 1.2 / np.maximum(scale, 1))
      lip = 1 - Smooth(0, 0.54, np.abs(np.abs(distance) / width - 0.97))
      core = np.maximum(core, (1 - Smooth(0, footprint, np.abs(distance))) * width / footprint)
      ridge = np.maximum(ridge, lip)
      relief += lip * np.sign(distance) * (sun @ axis)
    brine = MixColor([0.37, 0.20, 0.13], [0.73, 0.51, 0.34], np.clip(detail + grain, 0, 1))
    surface = MixColor(surface, brine, core)
    surface = MixColor(surface, [0.97, 0.99, 1], ridge * nearDetail * 0.77)
    surface *= (1 + np.clip(relief, -1, 1) * 0.34 * nearDetail)[..., None]
  elif palette == 1:
    surface = MixColor([0.22, 0.09, 0.05], [0.70, 0.40, 0.20], Smooth(0.30, 0.72, height)) * (0.95 + detail[..., None] * 0.3)  # AC-9
    surface = MixColor(surface, [0.80, 0.72, 0.62], Smooth(0.88, 0.98, np.abs(n[..., 1])) * 0.7)
    surface *= (1 + Impact(n * 4.5 + offset, sun, scale / 4.5) + 0.64 * Impact(n * 16 + offset, sun, scale / 16))[..., None]
    haze = Smooth(0.62, 0.80, Fractal(swirl)) * 0.15
    hazeColor = [0.78, 0.62, 0.46]
    air = [0.62, 0.36, 0.20]
    rimStrength = 1.98
  elif palette == 2:
    crack = 1 - Smooth(0.0, 0.035, np.abs(Fractal(q * 1.7) - 0.5))
    surface = MixColor([0.62, 0.74, 0.84], [0.92, 0.95, 0.98], height)
    surface = MixColor(surface, [0.30, 0.44, 0.58], crack * 0.6 * resolved)
    surface *= (0.91 + detail * 0.18 + 0.52 * Impact(n * 9 + offset, sun, scale / 9))[..., None]
    air = [0.45, 0.65, 0.85]
    rimStrength = 0.40
  elif palette == 3:
    surface = MixColor([0.20, 0.20, 0.22], [0.58, 0.56, 0.54], Smooth(0.35, 0.70, height)) * (0.85 + detail[..., None] * 0.3)
    surface *= (1 + Impact(n * 5 + offset, sun, scale / 5) + 0.74 * Impact(n * 21 + offset, sun, scale / 21))[..., None]
  return MixColor(surface, hazeColor, haze), air, rimStrength, minnaert


def Minnaert(_incidence, _emission, _k):
  # PlanetPS.hlsl's Minnaert: the share of full sun a ground sends back; k = 1 is Lambert's law.
  return np.clip(_incidence, 0, 1) ** _k * np.maximum(_emission, 0.05) ** (_k - 1)


# PlanetPS.hlsl's ground of a solid body seen from close (D463): the same figures, and the same image of its heights.
RELIEF_SPAN = 8
GROUND_TEXELS = 2048
GROUND_HALF = 0.32
GROUND_HIGH = 0.010
RANGE_CELLS = 29.0
RANGE_HEIGHT = 0.0065
RANGE_STEP = 2.07
RANGE_FALL = 0.55
RANGE_BAKED = 4
RANGE_LIVE = 5
PLAIN_SHARE = 0.13
RANGE_CREST = 0.12
GROUND_STEEPEST = 0.7
GROUND_STEEPEN = 1.6
GROUND_SUN = 1.8
GROUND_FILL = np.array([0.020, 0.030, 0.045])
RANGE_TURN = np.array([[0.0, 0.8, 0.6], [-0.8, 0.36, -0.48], [-0.6, -0.48, 0.64]])
GROUND_LOWS = ((0.26, 0.36, 0.47), (0.30, 0.14, 0.08), (0.42, 0.53, 0.63), (0.24, 0.24, 0.26))
GROUND_HIGHS = ((0.79, 0.88, 0.96), (0.72, 0.43, 0.23), (0.90, 0.94, 0.98), (0.60, 0.58, 0.56))
GROUND_BARES = ((0.20, 0.25, 0.31), (0.24, 0.11, 0.07), (0.28, 0.37, 0.45), (0.18, 0.18, 0.19))


def NoiseAndSlope(_point):
  # PlanetPS.hlsl's NoiseAndSlope: BackdropNoise and its change along each axis.
  cell = np.floor(_point)
  f = Frac(_point)
  w = f * f * (3 - 2 * f)
  dw = 6 * f * (1 - f)
  low = [BackdropHash(cell + [corner & 1, corner >> 1, 0]) for corner in range(4)]
  high = [BackdropHash(cell + [corner & 1, corner >> 1, 1]) for corner in range(4)]
  mix = lambda _a, _b, _t: _a + (_b - _a) * _t
  plane = [mix(a, b, w[..., 2]) for a, b in zip(low, high)]
  rise = [b - a for a, b in zip(low, high)]
  near, far = mix(plane[0], plane[1], w[..., 0]), mix(plane[2], plane[3], w[..., 0])
  riseNear, riseFar = mix(rise[0], rise[1], w[..., 0]), mix(rise[2], rise[3], w[..., 0])
  slope = np.stack([mix(plane[1] - plane[0], plane[3] - plane[2], w[..., 1]) * dw[..., 0], (far - near) * dw[..., 1],
                    mix(riseNear, riseFar, w[..., 1]) * dw[..., 2]], axis=-1)
  return mix(near, far, w[..., 1]), slope


def SeedOffset(_seed):
  return Frac(np.array([_seed * 0.1731, _seed * 0.3713, _seed * 0.5119])) * 97.0


def RangeShare(_n, _offset, _warp):
  # The share of the ranges at each _n: none on the plains.
  return Smooth(0.42, 0.58, 0.65 * BackdropNoise(_n * 4.3 + _offset * 1.7 + _warp * 0.6) + 0.35 * BackdropNoise(_n * 9.7 + _offset * 0.7))


def Bowls(_n, _offset, _rough):
  # Great craters of three sizes, each in a cell of its own.
  height = np.zeros(len(_n))
  for size, (cells, share) in enumerate(((9.0, 0.42), (20.0, 0.38), (44.0, 0.40))):
    at = _n * cells + _offset + 13.7 * size
    cell = np.floor(at)
    there = np.flatnonzero(BackdropHash(cell + 11.3) < share)
    if not len(there):
      continue
    cell = cell[there]
    within = at[there] - cell
    center = 0.5 + (np.stack([BackdropHash(cell), BackdropHash(cell + 3.1), BackdropHash(cell + 7.7)], axis=-1) - 0.5) * 0.3
    reach = 0.13 + 0.15 * BackdropHash(cell + 1.9)
    radius = np.linalg.norm(within - center, axis=-1) / reach * (1 + np.clip(0.8 * _rough[there], -0.25, 0.35))
    rim = 0.6 * np.exp(-((radius - 1) / np.where(radius < 1, 0.16, 0.30)) ** 2) * np.clip((1.72 - radius) / 0.3, 0, 1)
    basin = np.where(radius < 1, -0.8 * np.clip((1 - radius * radius) / 0.55, 0, 1), 0)
    edge = np.clip(np.minimum(within, 1 - within).min(axis=-1) / 0.10, 0, 1)
    height[there] += reach / cells * 0.22 * edge * (basin + rim) * (0.5 + 0.5 * BackdropHash(cell + 17.0))
  return height


def GroundTexels(_n, _offset):
  # PlanetPS.hlsl's GroundHeights at each _n: the height, and where bright frost lies.
  p = _n * RANGE_CELLS + _offset
  warp = np.stack([BackdropNoise(p * 1.1 + shift) for shift in (3.1, 17.7, 41.3)], axis=-1) - 0.5
  p = p + 0.8 * warp
  ranges, plain, amplitude, weight = 0.0, 0.0, 0.5, 1.0
  for octave in range(RANGE_BAKED):
    fromCrest = 2 * BackdropNoise(p) - 1
    ridge = (1 - np.abs(fromCrest)) ** 2
    ranges = ranges + amplitude * ridge * weight
    plain = plain + amplitude * fromCrest * (0.3 if octave == 0 else 1.0)
    weight = np.clip(1.9 * ridge, 0, 1)
    amplitude *= RANGE_FALL
    p = p @ RANGE_TURN.T * RANGE_STEP + 5.3
  height = RANGE_HEIGHT * (ranges * RangeShare(_n, _offset, warp) + PLAIN_SHARE * (1.2 + plain)) + Bowls(_n, _offset, 1.3 * plain + warp[:, 0])
  veil = _n * 3.0 + _offset
  veil = veil + 1.6 * np.stack([BackdropNoise(veil * 1.3 + shift) for shift in (1.0, 9.0, 23.0)], axis=-1)
  return np.stack([height, 0.6 * BackdropNoise(veil * 2.1) + 0.4 * BackdropNoise(veil * 4.7)], axis=-1)


@functools.lru_cache(maxsize=2)
def GroundImage(_seed):
  # The image the renderer draws once a body, _seed's.
  side = ((np.arange(GROUND_TEXELS) + 0.5) / GROUND_TEXELS * 2 - 1) * GROUND_HALF
  rows = []
  for z in np.array_split(side, 64):
    x, z = np.meshgrid(side, z)
    across = x * x + z * z
    n = np.stack([2 * x, 1 - across, 2 * z], axis=-1) / (1 + across)[..., None]
    rows.append(GroundTexels(n.reshape(-1, 3), SeedOffset(_seed)).reshape(*x.shape, 2))
  return np.concatenate(rows)


def GroundSample(_image, _uv):
  # A sampler's read between texels, clamped at the image's edges.
  at = np.clip(_uv * GROUND_TEXELS - 0.5, 0, GROUND_TEXELS - 1.001)
  cell = at.astype(int)
  part = at - cell
  x, y = cell[:, 0], cell[:, 1]
  right, down = part[:, :1], part[:, 1:]
  upper = _image[y, x] * (1 - right) + _image[y, x + 1] * right
  return upper * (1 - down) + (_image[y + 1, x] * (1 - right) + _image[y + 1, x + 1] * right) * down


def GroundPlace(_n):
  return _n[:, [0, 2]] / ((1 + _n[:, 1:2]) * GROUND_HALF) * 0.5 + 0.5


def FineSlope(_n, _offset, _scale):
  # The slope of the octaves finer than the image.
  p = _n * RANGE_CELLS + _offset
  bends = [NoiseAndSlope(p * 1.1 + shift) for shift in (3.1, 17.7, 41.3)]
  warp = np.stack([bend[0] for bend in bends], axis=-1) - 0.5
  share = RangeShare(_n, _offset, warp)
  p = p + 0.8 * warp
  change = (np.eye(3)[None] + 0.88 * np.stack([bend[1] for bend in bends], axis=1)) * RANGE_CELLS
  cells, amplitude = RANGE_CELLS, 0.5
  for _ in range(1, RANGE_BAKED):
    p, change = p @ RANGE_TURN.T * RANGE_STEP + 5.3, RANGE_TURN @ change * RANGE_STEP
    cells, amplitude = cells * RANGE_STEP, amplitude * RANGE_FALL
  weight = np.clip(1.9 * (1 - np.abs(2 * BackdropNoise(p) - 1)) ** 2, 0, 1)
  slope = np.zeros_like(_n)
  for _ in range(RANGE_LIVE):
    p, change = p @ RANGE_TURN.T * RANGE_STEP + 5.3, RANGE_TURN @ change * RANGE_STEP
    cells, amplitude = cells * RANGE_STEP, amplitude * RANGE_FALL
    shown = np.clip((_scale / cells - 1.5) / 5.0, 0, 1)
    value, rise = NoiseAndSlope(p)
    fromCrest = 2 * value - 1
    crest = 1 - np.abs(fromCrest)
    steep = 2 * PLAIN_SHARE - 4 * crest * np.clip(fromCrest / RANGE_CREST, -1, 1) * weight * share
    slope += np.einsum('ij,ijk->ik', rise, change) * (steep * RANGE_HEIGHT * amplitude * shown)[:, None]
    weight = np.clip(1.9 * crest * crest, 0, 1)
  return slope


def CarvedSurface(_ray, _eye, _focal, _light, _palette, _seed):
  # PlanetPS.hlsl's CarvedSurface: the light each ray meets, and the share of its pixel the ground covers.
  image = GroundImage(_seed)
  shell = 1 + GROUND_HIGH
  b = _eye * _ray[:, 1]
  inside = b * b - _eye * _eye + shell * shell
  lit, coverage = np.zeros_like(_ray), np.zeros(len(_ray))
  met = np.flatnonzero((inside > 0) & (b < 0))
  ray = _ray[met]
  t = -b[met] - np.sqrt(inside[met])
  nearest, best = np.full(len(met), 9.0), t.copy()
  live = np.arange(len(met))

  def Place(_which, _t):
    place = ray[_which] * _t[:, None] + np.array([0.0, _eye, 0.0])
    radius = np.linalg.norm(place, axis=-1)
    return place / radius[:, None], radius

  for _ in range(64):
    n, radius = Place(live, t[live])
    gap = radius - 1 - GroundSample(image, GroundPlace(n))[:, 0]
    pixel = t[live] / _focal
    closer = gap / pixel < nearest[live]
    nearest[live[closer]], best[live[closer]] = (gap / pixel)[closer], t[live[closer]]
    sink = -np.sum(ray[live] * n, axis=-1)
    on = ~((nearest[live] < 0.5) | ((radius > shell + 1e-5) & (sink < 0)))
    ahead = np.maximum(gap / (np.maximum(sink, 0) + GROUND_STEEPEST * np.sqrt(np.clip(1 - sink * sink, 0, 1))), 0.5 * pixel)
    live, ahead = live[on], ahead[on]
    t[live] += ahead
    if not len(live):
      break
  covered = np.clip(1.5 - nearest, 0, 1)
  shown = np.flatnonzero(covered > 0)
  coverage[met[shown]] = covered[shown]
  ray, at = ray[shown], best[shown]
  if not len(shown):
    return lit, coverage

  n = ray * at[:, None] + np.array([0.0, _eye, 0.0])
  n = n / np.linalg.norm(n, axis=-1)[:, None]
  uv = GroundPlace(n)
  height, frost = GroundSample(image, uv).T
  texel = 1.0 / GROUND_TEXELS
  rise = [(GroundSample(image, uv + step)[:, 0] - GroundSample(image, uv - step)[:, 0]) / (2 * texel) for step in np.eye(2) * texel]
  down = 1 + n[:, 1]
  none = np.zeros(len(n))
  slope = rise[0][:, None] * np.stack([down, -n[:, 0], none], axis=-1) + rise[1][:, None] * np.stack([none, -n[:, 2], down], axis=-1)
  slope = slope / (down * down * 2 * GROUND_HALF)[:, None]
  slope += FineSlope(n, SeedOffset(_seed), _focal * np.maximum(-np.sum(ray * n, axis=-1), 0.02) ** 0.3 / at)
  slope -= n * np.sum(slope * n, axis=-1)[:, None]
  facing = n - slope * GROUND_STEEPEN
  facing = facing / np.linalg.norm(facing, axis=-1)[:, None]

  sun = np.clip(facing @ _light, 0, 1)
  open_ = np.ones(len(n))
  for tap in range(1, 13):
    reach = 0.00065 * tap ** 1.5
    toward = n * (1 + height + 1e-4)[:, None] + _light * reach
    radius = np.linalg.norm(toward, axis=-1)
    gap = radius - 1 - GroundSample(image, GroundPlace(toward / radius[:, None]))[:, 0]
    open_ = np.minimum(open_, np.clip(0.5 + 9 * gap / reach, 0, 1))
  sun = sun * open_

  low, high, bare = (np.array(table[_palette]) for table in (GROUND_LOWS, GROUND_HIGHS, GROUND_BARES))
  level = np.clip(height / (0.62 * RANGE_HEIGHT), 0, 1)
  flat = np.clip(np.sum(facing * n, axis=-1), 0, 1)
  ground = low + (high - low) * np.clip(0.10 + 1.1 * np.clip(frost - 0.34, 0, 1) + 0.45 * level, 0, 1)[:, None]
  ground = ground + (bare - ground) * (0.7 * np.clip((0.86 - flat) / 0.25, 0, 1))[:, None]
  ground = ground + (high - ground) * (0.7 * np.clip((level - 0.30) / 0.45, 0, 1) * np.clip((flat - 0.72) / 0.2, 0, 1))[:, None]
  lit[met[shown]] = np.clip(Decode(np.clip(ground * 1.04, 0, 1)) * (GROUND_SUN * sun[:, None] + GROUND_FILL * (0.4 + 0.6 * flat)[:, None]), 0, 1)
  return lit, coverage


def NearSurfaceImage(_width, _height, _left, _top, _viewport, _basis, _axis, _distance, _packed, _right, _up, _kind, _rgba):
  # PlanetPS.hlsl's near surface (C-19, ADR-041): each pixel's ray followed down to the sphere under the eye, the ground
  # there laid out and lit by Lambert's law from its own normal, a sharp terminator and a black night. Not a GPU capture.
  y, x = np.mgrid[_top:_top + _height, _left:_left + _width].astype(float) + 0.5
  basis = np.array(_basis, dtype=float).reshape(3, 3)
  across, up, toward = basis[0], basis[1], basis[2]
  px = x - (_viewport[0] * 0.5 + _axis[0])
  py = y - (_viewport[1] * 0.5 + _axis[1])
  ray = px[..., None] * across - py[..., None] * up - toward
  ray = ray / np.linalg.norm(ray, axis=-1)[..., None]
  focal = 1.0 / max(np.linalg.norm(across), 1e-9)
  lightToward = math.sqrt(max(0, 1 - _right * _right - _up * _up)) * (1 if _kind == 19 else -1)
  light = _right * across / np.linalg.norm(across) + _up * up / np.linalg.norm(up) + lightToward * toward
  light = light / np.linalg.norm(light)
  marked = _packed // 4096
  palette = marked % RELIEF_SPAN
  seed = _packed - marked * 4096
  # SCREEN_PREVIEW_RELIEF=0 is the game's --no-relief.
  if marked >= RELIEF_SPAN and palette < 4 and os.environ.get('SCREEN_PREVIEW_RELIEF') != '0':
    lit, coverage = CarvedSurface(ray.reshape(-1, 3), _distance, focal, light, palette, seed)
    lit = lit * Decode(np.array(Color(_rgba)[:3]) / 255)
    return lit.reshape(_height, _width, 3), (coverage * _rgba[3]).reshape(_height, _width)
  fromNadir = np.arccos(np.clip(-ray[..., 1], -1, 1))
  coverage = np.clip(0.5 + (math.asin(1.0 / _distance) - fromNadir) * focal, 0, 1)
  rgb = np.zeros((_height, _width, 3))
  alpha = np.zeros((_height, _width))
  hit = coverage > 0
  if not hit.any():
    return rgb, alpha
  r = ray[hit]
  b = _distance * r[:, 1]
  t = -b - np.sqrt(np.maximum(b * b - _distance * _distance + 1.0, 0))
  normal = r * t[:, None] + np.array([0.0, _distance, 0.0])
  normal = normal / np.linalg.norm(normal, axis=-1)[:, None]
  mu = np.clip(-np.sum(r * normal, axis=-1), 0, 1)
  scale = focal * mu / np.maximum(t, 0.001)
  surface, _, _, minnaert = SurfacePattern(normal, palette * 4096 + seed, scale, light)
  # In light: the ground's colour decoded, times the share of the sun it sends back (C-25, C-27).
  lit = Decode(surface) * Minnaert(normal @ light, mu, minnaert)[:, None]
  rgb[hit] = np.clip(lit, 0, 1) * Decode(np.array(Color(_rgba)[:3]) / 255)
  alpha[hit] = coverage[hit] * _rgba[3]
  return rgb, alpha


@functools.lru_cache(maxsize=64)
def SurfaceImage(_diameter, _kind, _right, _up, _packed, _rgba, _basis=(1, 0, 0, 0, 1, 0, 0, 0, 1), _window=None):
  # The same procedural surface as PlanetPS.hlsl (D181, ADR-041); not a GPU capture. With _window, (left, top, width,
  # height) in the disc's own square, only that part: a body's limb far larger than the screen (C-16).
  size = max(1, int(math.ceil(_diameter)))
  left, top, across, down = _window if _window is not None else (0, 0, size, size)
  y, x = np.mgrid[top:top + down, left:left + across].astype(float)
  radius = _diameter / 2
  x = (x + 0.5 - radius) / radius
  y = -(y + 0.5 - radius) / radius
  across = x * x + y * y
  z = np.sqrt(np.clip(1 - across, 0, 1))
  view = np.stack([x, y, z], axis=-1)
  # The surface is laid on the body's frame by the view basis (ADR-045); light and limb stay the view's.
  basis = np.array(_basis, dtype=float).reshape(3, 3)
  n = x[..., None] * basis[0] + y[..., None] * basis[1] + z[..., None] * basis[2]
  toward = math.sqrt(max(0, 1 - _right * _right - _up * _up)) * (1 if _kind == 13 else -1)
  light = np.array([_right, _up, toward])
  surface, air, rimStrength, minnaert = SurfacePattern(n, _packed, radius * z, light @ basis)
  # In light, as PlanetPS.hlsl (C-27): the decoded palette, its face in full sun as approved (FACE_GAIN), times the sun it
  # sends back; a faint night fill (NIGHT_FILL, ADR-047); and the air's glow at the limb in the star's light alone.
  albedo = Decode(surface * 1.055)
  facing = np.sum(view * light, axis=-1)
  night = Decode(np.array([0.62, 0.70, 0.85])) * (0.0135 * (1 - np.clip(facing, 0, 1)))[..., None]
  giant = _packed // 4096 >= 4
  # The light fades past the terminator by the palette's own reach (D463).
  reach, fall = (0.30, 1.9) if giant else (0.16, 1.5) if _packed // 4096 == 1 else (0.10, 1.15)
  soft = np.clip((facing + reach) / (1 + reach), 0, 1) ** fall
  lit = albedo * ((1.04 * soft * np.maximum(z, 0.05) ** (minnaert - 1))[..., None] + night)
  rim = (1 - z) ** (4 if giant else 2.6) * Smooth(-0.3, 0.6, facing)
  shaded = np.clip(lit + Decode(np.array(air)) * (1.5 * rim * rimStrength)[..., None], 0, 1)
  rgb = shaded * Decode(np.array(Color(_rgba)[:3]) / 255)
  coverage = np.clip(.5 - (np.sqrt(across) - 1) * radius, 0, 1) * _rgba[3]
  return rgb, coverage


def Hash3(_point):
  p = Frac(_point * [0.1031, 0.1030, 0.0973])
  p = p + np.sum(p * (p[..., [1, 0, 2]] + 33.33), axis=-1)[..., None]
  return Frac((p[..., [0, 0, 1]] + p[..., [1, 0, 0]]) * p[..., [2, 1, 0]])


def StarFractal(_point):
  # Three octaves, as StarPS.hlsl's Fractal.
  return (Noise(_point) * 0.5 + Noise(_point * 2.03 + [1.7, 9.2, 4.1]) * 0.25 + Noise(_point * 4.11 + [8.3, 2.8, 5.6]) * 0.125) / 0.875


STAR_PERIOD_SECONDS = 3600.0
GRANULE_TURNS = 300.0


def Granulation(_point, _phase):
  # StarPS.hlsl's boiling cells.
  cell = np.floor(_point)
  f = Frac(_point)
  nearest = np.full(_point.shape[:-1], 8.0)
  second = np.full(_point.shape[:-1], 8.0)
  life = np.zeros(_point.shape[:-1])
  for z in (-1.0, 0.0, 1.0):
    for y in (-1.0, 0.0, 1.0):
      for x in (-1.0, 0.0, 1.0):
        neighbor = np.array([x, y, z])
        h = Hash3(cell + neighbor)
        turns = GRANULE_TURNS + np.floor(h * 4.0)
        center = neighbor + 0.5 + 0.34 * np.sin(2 * math.pi * Frac(turns * _phase + h))
        distance = np.sum((center - f) ** 2, axis=-1)
        closer = distance < nearest
        between = ~closer & (distance < second)
        cycle = 0.5 + 0.5 * np.sin(2 * math.pi * Frac((GRANULE_TURNS + np.floor(h[..., 2] * 3.0)) * _phase + h[..., 0]))
        second = np.where(closer, nearest, np.where(between, distance, second))
        life = np.where(closer, cycle, life)
        nearest = np.where(closer, distance, nearest)
  lane = np.sqrt(second) - np.sqrt(nearest)
  return Smooth(-0.15, 0.65, lane) * (0.60 + 0.40 * life)


@functools.lru_cache(maxsize=16)
def PhotosphereImage(_diameter, _seconds, _rgba):
  # The same photosphere as StarPS.hlsl (D189, ADR-043); not a GPU capture.
  size = max(1, int(math.ceil(_diameter)))
  y, x = np.mgrid[:size, :size].astype(float)
  radius = _diameter / 2
  x = (x + 0.5 - radius) / radius
  y = (y + 0.5 - radius) / radius
  across = x * x + y * y
  mu = np.sqrt(np.clip(1 - across, 0, 1))
  phase = (_seconds / STAR_PERIOD_SECONDS) % 1.0
  angle = 2 * math.pi * phase
  normal = np.stack([x, -y, mu], axis=-1)
  turned = np.stack([normal[..., 0] * math.cos(angle) + normal[..., 2] * math.sin(angle), normal[..., 1],
                     normal[..., 2] * math.cos(angle) - normal[..., 0] * math.sin(angle)], axis=-1)
  rim = (1 - mu)[..., None]
  darkening = np.clip(1 - np.array([0.38, 0.47, 0.58]) * rim - np.array([0.20, 0.23, 0.27]) * rim * rim, 0, 1)
  hue = np.array([1.00, 0.97, 0.86]) + (np.array([1.00, 0.50, 0.14]) - np.array([1.00, 0.97, 0.86])) * rim ** 1.1
  granule = Granulation(turned * 12.0, phase)
  mottle = StarFractal(turned * 3.1 + [4.2, 1.9, 7.3])
  weight = 0.35 + 0.65 * mu
  brightness = (1 + ((0.86 + 0.24 * granule) - 1) * weight) * (0.94 + 0.12 * mottle)
  facula = Smooth(0.58, 0.78, StarFractal(turned * 5.3 + [2.6, 6.1, 0.4]))
  brightness = brightness + facula * rim[..., 0] * 0.22
  spots = [[0.55, 0.26, 0.80], [-0.70, -0.20, 0.68], [-0.30, 0.34, -0.89], [0.80, -0.30, -0.52]]
  sizes = [1.0, 0.7, 0.85, 0.6]
  for index, (spot, scale) in enumerate(zip(spots, sizes)):
    spot = np.array(spot) / np.linalg.norm(spot)
    apart = np.arccos(np.clip(np.sum(turned * spot, axis=-1), 0, 1)) / scale
    ragged = (Noise(turned * 40.0 + [index, index * 2.0, 5.0]) - 0.5) * 0.012
    brightness = brightness * (1 - 0.18 * (1 - Smooth(0.045, 0.085, apart + ragged)) - 0.24 * (1 - Smooth(0.018, 0.034, apart + ragged)))
  shaded = np.clip(hue * darkening * brightness[..., None], 0, 1)
  base = np.array(Color(_rgba)[:3]) / 255
  coverage = np.clip(.5 - (np.sqrt(across) - 1) * radius, 0, 1) * _rgba[3]
  pixels = np.dstack([np.clip(shaded * base * 255, 0, 255), coverage * 255]).astype(np.uint8)
  return Image.fromarray(pixels)


def CoronaLight(_width, _height, _center, _disc, _reach, _strength, _seconds, _rgba):
  # The same corona as StarPS.hlsl (D189, ADR-043), as light to add to what is under it, 0 to 1.
  y, x = np.mgrid[:_height, :_width].astype(float)
  offset = np.stack([(x + 0.5 - _center[0]) / _disc, (y + 0.5 - _center[1]) / _disc], axis=-1)
  r = np.sqrt(np.sum(offset * offset, axis=-1))
  phase = (_seconds / STAR_PERIOD_SECONDS) % 1.0
  inward = np.exp(-np.maximum(1 - r, 0) * 30.0)
  along = offset / np.maximum(r, 1e-3)[..., None]
  drift = 2 * math.pi * phase * 4.0
  height = np.log2(np.maximum(r, 1.0))
  where = np.concatenate([along * 2.3, (height * 0.45)[..., None]], axis=-1) + np.array([math.cos(drift), math.sin(drift), 0.0]) * 0.35
  streak = Smooth(0.30, 0.78, StarFractal(where + [3.7, 1.1, 8.4]))
  fine = Noise(np.concatenate([along * 13.0, (height * 1.5 + 0.6 * math.sin(drift))[..., None]], axis=-1))
  streamers = 0.45 + 1.10 * streak + 0.30 * (fine - 0.5)
  outside = np.maximum(r - 1.0, 0)
  steep = np.exp(-outside * 9.0)
  soft = np.maximum(r, 1.0) ** -2.4 * streamers
  fade = 1 - Smooth(0.45, 1.0, r / _reach)
  intensity = np.where(r < 1, inward * 0.55, steep * 0.85 + soft * 0.50) * fade * min(max(_strength, 0), 1)
  intensity = np.where(r >= _reach, 0, intensity)
  hue = np.array([1.00, 0.86, 0.58]) + (np.array([1.00, 0.55, 0.20]) - np.array([1.00, 0.86, 0.58])) * np.clip(outside * 0.6, 0, 1)[..., None]
  return hue * intensity[..., None] * np.array(_rgba[:3])


@functools.lru_cache(maxsize=128)
def SphereImage(_diameter, _kind, _right, _up, _rgba, _window=None):
  # The same bounded material family as ShapePS.hlsl; not a GPU capture. With _window, (left, top, width, height) of
  # the disc's square, only that part, as for a disc far larger than the frame (the arrival's limb, C-19).
  size = max(1, int(math.ceil(_diameter)))
  left, top, width, height = _window if _window is not None else (0, 0, size, size)
  y, x = np.mgrid[top:top + height, left:left + width].astype(float)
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


# NebulaPS.hlsl's and BackdropPS.hlsl's (D364, D441, D446): empty space, the band of starlight, its dust and its gas, and the stars' power law and knee.
NEBULA_SCALE = 5.4
BAND_STRETCH = 0.8
BACKDROP_SKY = np.array([0.007, 0.008, 0.012])
BAND_POLE = np.array([-0.8786, -0.2714, 0.3928])
BAND_WIDTH = 0.20
BAND_BEND = 0.35
STARLIGHT_COOL = np.array([0.064, 0.080, 0.114])
STARLIGHT_WARM = np.array([0.158, 0.135, 0.114])
DUST_START = 0.40
DUST_FULL = 0.85
DUST_DEPTH = 3.0
DUST_REDDENING = np.array([0.75, 1.0, 1.3])
STAR_DUST = 0.8
GAS_ROSE = np.array([0.27, 0.081, 0.126])
GAS_BLUE = np.array([0.045, 0.135, 0.198])
WISP_SHARE = 0.30
STAR_CHANCE_OFF_BAND = 0.35
STAR_CHANCE_IN_BAND = 1.0
STAR_FAINTEST = 0.017
STAR_SLOPE = 0.97
STAR_MOST = 0.20
FAINT_STAR_FINER = 2.6
FAINT_STAR_CHANCE = 0.6
FAINT_STAR_MOST = 0.07
FAINT_STAR_CORE = 0.4
BAND_LEAST = 0.02
STAR_CORE_SHARE = 1.6 / 9.45**2
STAR_ARM_SHARE = 0.35 / 9.45**2
CROSS_BRIGHTNESS = 40.0
STAR_WARM = np.array([1.0, 0.80, 0.62])
STAR_COOL = np.array([0.72, 0.84, 1.0])
OCTAVE_TURN = np.array([[0.00, 0.80, 0.60], [-0.80, 0.36, -0.48], [-0.60, -0.48, 0.64]])


def BackdropHash(_point):
  # BackdropPS.hlsl's Hash in float32, as the GPU computes it. Its last product reaches some 10^4, where float32's step
  # moved the nebula by half a level of 255 against float64 on CI's WARP (D364).
  p = np.asarray(_point, dtype=np.float32) * np.float32(0.1031)
  p = p - np.floor(p)
  p = (p + np.sum(p * (np.roll(p, -1, axis=-1) + np.float32(33.33)), axis=-1, dtype=np.float32)[..., None]).astype(np.float32)
  h = (p[..., 0] + p[..., 1]) * p[..., 2]
  return (h - np.floor(h)).astype(float)


def BackdropHash3(_point):
  # BackdropPS.hlsl's Hash3 in float32.
  p = np.asarray(_point, dtype=np.float32) * np.array([0.1031, 0.1030, 0.0973], dtype=np.float32)
  p = p - np.floor(p)
  p = (p + np.sum(p * (p[..., [1, 0, 2]] + np.float32(33.33)), axis=-1, dtype=np.float32)[..., None]).astype(np.float32)
  h = (p[..., [0, 0, 1]] + p[..., [1, 0, 0]]) * p[..., [2, 1, 0]]
  return (h - np.floor(h)).astype(float)


def BackdropNoise(_point):
  # NebulaPS.hlsl's Noise, on BackdropHash.
  cell = np.floor(_point)
  f = Frac(_point)
  w = f * f * (3 - 2 * f)
  mix = lambda _a, _b, _t: _a + (_b - _a) * _t
  a = mix(BackdropHash(cell), BackdropHash(cell + [1, 0, 0]), w[..., 0])
  b = mix(BackdropHash(cell + [0, 1, 0]), BackdropHash(cell + [1, 1, 0]), w[..., 0])
  c = mix(BackdropHash(cell + [0, 0, 1]), BackdropHash(cell + [1, 0, 1]), w[..., 0])
  d = mix(BackdropHash(cell + [0, 1, 1]), BackdropHash(cell + [1, 1, 1]), w[..., 0])
  return mix(mix(a, b, w[..., 1]), mix(c, d, w[..., 1]), w[..., 2])


def BackdropFractal(_point, _octaves):
  # NebulaPS.hlsl's Fractal: _octaves octaves, each turned from the last.
  total = np.zeros(_point.shape[:-1])
  weight, whole, p = 0.5, 0.0, _point
  for _ in range(_octaves):
    total = total + BackdropNoise(p) * weight
    whole += weight
    weight *= 0.5
    p = (p @ OCTAVE_TURN) * 2.03 + [1.7, 9.2, 4.1]
  return total / whole


def Band(_offset):
  # BackdropPS.hlsl's Band: how much of the band stands at _offset off its circle.
  return np.exp(-(_offset / BAND_WIDTH) ** 2)


def BackdropStars(_look, _across, _upward, _focal, _cellPixels, _basis, _starFocal=0.0):
  # BackdropPS.hlsl's stars: cells of _cellPixels on the screen, each point on the sphere it is seen along,
  # searched in the eight cells nearest the pixel; a power law under a soft knee, under half a point mark's ring.
  cellPixels = max(_cellPixels, 1.0)
  # The reference lens selects the stars. The actual lens projects them onto the screen.
  cells = max(_starFocal if _starFocal > 0 else _focal, 1.0) / cellPixels
  q = _look * cells
  base = np.floor(q - 0.5)
  arm = cellPixels * 0.5
  light = np.zeros(_look.shape)
  for corner in range(8):
    cell = base + [corner & 1, (corner >> 1) & 1, (corner >> 2) & 1]
    spot = cell + BackdropHash3(cell)
    reach = np.linalg.norm(spot, axis=-1)
    seen = spot / reach[..., None]
    chance = STAR_CHANCE_OFF_BAND + (STAR_CHANCE_IN_BAND - STAR_CHANCE_OFF_BAND) * Band(seen @ BAND_POLE)
    lit = (np.abs(reach - cells) < 0.5) & (BackdropHash(cell + [17.0, 3.0, 9.0]) < chance)
    depth = seen @ -_basis[2]
    lit = lit & (depth > 0)
    depth = np.where(depth > 0, depth, 1.0)
    x = (_across - (seen @ _basis[0]) / depth) * _focal
    y = (_upward - (seen @ _basis[1]) / depth) * _focal
    raw = STAR_FAINTEST * np.maximum(BackdropHash(cell + [5.0, 11.0, 2.0]), 0.001) ** (-1.0 / STAR_SLOPE)
    luminance = STAR_MOST * (1.0 - np.exp(-raw / STAR_MOST))
    bright = luminance / STAR_MOST
    glow = np.exp(-(x * x + y * y) / (STAR_CORE_SHARE * cellPixels * cellPixels * (0.5 + 0.7 * bright)))
    width = STAR_ARM_SHARE * cellPixels * cellPixels
    arms = 0.5 * (np.exp(-y * y / width) * np.clip(1.0 - np.abs(x) / arm, 0, 1) +
                  np.exp(-x * x / width) * np.clip(1.0 - np.abs(y) / arm, 0, 1))
    glow = np.where(raw > CROSS_BRIGHTNESS * STAR_MOST, np.maximum(glow, arms), glow)
    temperature = BackdropHash(cell + [2.0, 7.0, 13.0])[..., None]
    tint = np.where(temperature < 0.5, STAR_WARM + (1.0 - STAR_WARM) * temperature * 2.0,
                    1.0 + (STAR_COOL - 1.0) * (temperature * 2.0 - 1.0))
    light = np.maximum(light, tint * np.where(lit, luminance * glow, 0.0)[..., None])
  # The band's faint stars, in finer cells on the same sphere.
  inBand = Band(_look @ BAND_POLE) > BAND_LEAST
  if not inBand.any():
    return light
  look, across, upward = _look[inBand], _across[inBand], _upward[inBand]
  faintCells = cells * FAINT_STAR_FINER
  core = STAR_CORE_SHARE * FAINT_STAR_CORE * cellPixels * cellPixels
  base = np.floor(look * faintCells - 0.5)
  faint = np.zeros(look.shape[0])
  for corner in range(8):
    cell = base + [corner & 1, (corner >> 1) & 1, (corner >> 2) & 1]
    spot = cell + BackdropHash3(cell)
    reach = np.linalg.norm(spot, axis=-1)
    seen = spot / reach[..., None]
    depth = seen @ -_basis[2]
    chance = np.maximum(FAINT_STAR_CHANCE * Band(seen @ BAND_POLE), 1e-9)
    draw = BackdropHash(cell + [17.0, 3.0, 9.0])
    lit = (np.abs(reach - faintCells) < 0.5) & (draw < chance) & (depth > 0)
    depth = np.where(depth > 0, depth, 1.0)
    x = (across - (seen @ _basis[0]) / depth) * _focal
    y = (upward - (seen @ _basis[1]) / depth) * _focal
    rank = 1.0 - draw / chance
    luminance = FAINT_STAR_MOST * (0.25 + 0.75 * rank * rank)
    faint = np.maximum(faint, np.where(lit, luminance * np.exp(-(x * x + y * y) / core), 0.0))
  light[inBand] = np.maximum(light[inBand], faint[..., None] * [1.0, 0.95, 0.90])
  return light


def BackdropNebula(_look):
  # NebulaPS.hlsl's nebula in each direction of _look, worked out there where the game reads it from a cube (D446): its colour, and its parts apart, the starlight, the rose and the
  # blue light and the dust's depth.
  bend = BackdropFractal(_look * (NEBULA_SCALE * 0.45) + [3.1, 0, 0], 2) - 0.5
  p = (_look + BAND_POLE * ((_look @ BAND_POLE) * BAND_STRETCH)[..., None]) * NEBULA_SCALE
  drift = BackdropFractal(p + [7.7, 2.0, 0], 2) - 0.5
  offset = _look @ BAND_POLE + bend * BAND_BEND
  band = Band(offset)
  q = p * 1.6 + np.array([1.3, -0.9, 0.7]) * bend[..., None] + np.array([0.5, 0.8, -0.6]) * drift[..., None]
  gas = BackdropFractal(q, 5)
  lane = BackdropFractal(q * 1.9 + [11.0, 4.0, 0], 5) + 0.10 * (Band(offset / 0.45) - 0.5)
  dust = np.where(band > BAND_LEAST, DUST_DEPTH * Smooth(DUST_START, DUST_FULL, lane) * Smooth(0.05, 0.6, band), 0.0)
  through = np.exp(-dust[..., None] * DUST_REDDENING)
  starlight = ((STARLIGHT_COOL + (STARLIGHT_WARM - STARLIGHT_COOL) * Band(offset / 0.55)[..., None]) *
               (band * (0.35 + 1.1 * Smooth(0.25, 0.8, gas)))[..., None] * through)
  pocket = Smooth(0.08, 0.24, drift) * (0.15 + 0.85 * band) * Smooth(0.42, 0.8, gas)
  hue = Smooth(-0.12, 0.12, bend)
  wisp = WISP_SHARE * np.clip((gas - 0.5) / 0.3, 0, 1) ** 1.5
  rose = GAS_ROSE * (pocket * (1 - hue))[..., None] * through
  blue = GAS_BLUE * (pocket * hue)[..., None] * through + GAS_BLUE * wisp[..., None]
  nebula = BACKDROP_SKY + starlight + rose + blue
  return dict(nebula=nebula, starlight=starlight, rose=rose, blue=blue, dust=dust)


def BackdropLayers(_width, _height, _left, _top, _viewport, _focal, _cellPixels, _basis, _axis=(0, 0), _starFocal=0.0):
  # The same sky as BackdropPS.hlsl (D200, ADR-045, D364, D441): a band of starlight with its dust and its gas, and a
  # starfield, on the look direction, about the view's axis, _axis pixels right of and below the viewport's middle (D307).
  # Its parts apart, as MapMetrics.py measures them: BackdropNebula's, and the stars as seen through the dust.
  y, x = np.mgrid[:_height, :_width].astype(float)
  basis = np.array(_basis, dtype=float).reshape(3, 3)
  across = (x + _left + 0.5 - _viewport[0] * 0.5 - _axis[0]) / _focal
  upward = (_viewport[1] * 0.5 + _axis[1] - (y + _top + 0.5)) / _focal
  look = -basis[2] + across[..., None] * basis[0] + upward[..., None] * basis[1]
  look = look / np.linalg.norm(look, axis=-1)[..., None]
  layers = BackdropNebula(look)
  layers['stars'] = (BackdropStars(look, across, upward, _focal, _cellPixels, basis, _starFocal) *
                     np.exp(-layers['dust'][..., None] * STAR_DUST * DUST_REDDENING))
  return layers


def BackdropImage(_width, _height, _left, _top, _viewport, _focal, _cellPixels, _basis, _rgba, _axis=(0, 0), _starFocal=0.0):
  layers = BackdropLayers(_width, _height, _left, _top, _viewport, _focal, _cellPixels, _basis, _axis, _starFocal)
  sky = np.clip(layers['nebula'] + layers['stars'], 0, 1) * (np.array(Color(_rgba)[:3]) / 255)
  # BackdropPS.hlsl's dither, under half a step of the 8-bit target, on the pixel's centre.
  y, x = np.mgrid[_top:_top + _height, _left:_left + _width].astype(float) + 0.5
  sky = np.clip(sky + ((BackdropHash(np.stack([x, y, np.full_like(x, 0.37)], axis=-1)) - 0.5) / 255)[..., None], 0, 1)
  # Rounded to the nearest level, as the GPU writes an 8-bit target.
  return np.dstack([sky * 255 + 0.5, np.full((_height, _width), 255.0)]).astype(np.uint8)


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
      # A plain box's far pixels are its neighbour's, as a pixel's coverage has them; Pillow would draw them twice.
      if radius <= 0 and box[2] - box[0] >= 1 and box[3] - box[1] >= 1:
        box = [box[0], box[1], box[2] - 1, box[3] - 1]
      _draw.rounded_rectangle(box, radius=radius, fill=color)
  elif kind == 1:  # segment with round caps
    _draw.line([x0, y0, x1, y1], fill=color, width=max(1, int(round(radius * 2))))
    for x, y in ((x0, y0), (x1, y1)):
      _draw.ellipse([x - radius, y - radius, x + radius, y + radius], fill=color)
  elif kind == 18:  # a polyline's chord, flat ends
    _draw.line([x0, y0, x1, y1], fill=color, width=max(1, int(round(radius * 2))))
  elif kind in (13, 14, 15):  # the 3D passes' bodies and star: drawn in light by Draw (C-25)
    raise ValueError('a 3D shape is drawn by Draw, in light')
  else:  # native Lambert shading and smooth ocean/rock/ice materials
    if radius <= 0:
      return
    # Only what falls on the layer, as for a surface.
    corner = (int(math.floor(x0)), int(math.floor(y0)))
    size = max(1, int(math.ceil(radius * 2)))
    left, top = max(0, -corner[0]), max(0, -corner[1])
    right, bottom = min(size, _layer.width - corner[0]), min(size, _layer.height - corner[1])
    if right <= left or bottom <= top:
      return
    window = None if (left, top, right, bottom) == (0, 0, size, size) else (left, top, right - left, bottom - top)
    sphere = SphereImage(round(radius * 2, 3), int(kind), round(thickness, 6), round(padding, 6), tuple(_item['c']), window)
    _layer.alpha_composite(sphere, (corner[0] + left, corner[1] + top))



@functools.lru_cache(maxsize=4)
def StationTable(_source=''):
  # The station's table as the driver's loader, the game's own, reads it from GameData/Models (ADR-077), or from
  # SCREEN_PREVIEW_MODELS where it is set: the parts, then the vertices' positions, normals and materials, then the
  # indices; and for the images (ADR-079), each vertex's UV and tangent, each part's slots, and every image's mipmaps as
  # MeshPipeline makes them, decoded by the game's own PNG reader (Driver.cpp, WriteTable). _source is the pass's table:
  # empty for the station's, 'slab' or 'slab-bare' for the textured slab of the textured-slab scenarios.
  import tempfile
  import Build
  with tempfile.TemporaryDirectory() as directory:
    path = Path(directory) / 'table.bin'
    subprocess.run([str(Build.DRIVER), '--table', str(path), *([_source] if _source else [])], check=True)
    data = path.read_bytes()
  magic, version, partCount, vertexCount, indexCount, textureCount = struct.unpack_from('<6I', data, 0)
  if magic != 0x54505A56 or version != 3:
    raise RuntimeError('the driver wrote no table')
  at = 24
  parts, looks = [], []
  for _ in range(partCount):
    partId, first, count, base = struct.unpack_from('<3Ii', data, at)
    low = struct.unpack_from('<3f', data, at + 16)
    high = struct.unpack_from('<3f', data, at + 28)
    plating = struct.unpack_from('<I', data, at + 40)[0]
    at += 44
    # Each of the six materials with a colour: its emission factor, its normal scale, and its three slots (ADR-079).
    materials = []
    for _ in range(6):
      emission = struct.unpack_from('<3f', data, at)
      scale = struct.unpack_from('<f', data, at + 12)[0]
      slots = [struct.unpack_from('<i2I', data, at + 16 + 12 * slot) for slot in range(3)]
      at += 16 + 36
      materials.append({'emission': np.array(emission, dtype=float), 'scale': scale, 'slots': slots})
    parts.append((partId, first, count, base))
    looks.append({'low': low, 'high': high, 'materials': materials, 'plating': plating})
  vertices = np.frombuffer(data, dtype=np.dtype([('position', '<f4', 3), ('normal', '<f4', 3), ('material', '<u4'), ('uv', '<f4', 2),
                                                 ('tangent', '<f4', 4)]), count=vertexCount, offset=at)
  at += 52 * vertexCount
  indices = np.frombuffer(data, dtype='<u4', count=indexCount, offset=at).astype(np.int64)
  at += 4 * indexCount
  textures = []
  for _ in range(textureCount):
    kind, levelCount = struct.unpack_from('<2I', data, at)
    at += 8
    levels = []
    for _ in range(levelCount):
      width, height = struct.unpack_from('<2I', data, at)
      at += 8
      texels = np.frombuffer(data, dtype=np.uint8, count=width * height * 4, offset=at).reshape(height, width, 4) / 255.0
      at += width * height * 4
      # A colour is read through an sRGB view, which gives light before it filters; a normal map is read as it is.
      # An alpha is read as it is by either, and by the plating alone.
      levels.append(texels[..., :3] if kind == 1 else np.concatenate([Decode(texels[..., :3]), texels[..., 3:]], axis=-1))
    textures.append(levels)
  # The plating (D457), whose colour keeps its alpha; the images of the parts have none that is read.
  platingColor, platingRelief = struct.unpack_from('<2i', data, at)
  plating = (textures[platingColor], textures[platingRelief]) if platingColor >= 0 else None
  textures = [levels if index == platingColor else [level[..., :3] for level in levels] for index, levels in enumerate(textures)]
  for look in looks:
    look['plates'] = plating if look['plating'] != 0 else None
  return (parts, vertices['position'].astype(float), vertices['normal'].astype(float), vertices['material'].astype(int), indices,
          vertices['uv'].astype(float), vertices['tangent'].astype(float), looks, textures)


ANISOTROPY = 8  # MeshPipeline.cpp's TEXTURE_ANISOTROPY


def Wrapped(_index, _size, _wrap):
  # A texel's index along a side of _size, by the sampler's wrap: repeat, clamp or mirror (ModelWrap).
  if _wrap == 1:
    return np.clip(_index, 0, _size - 1)
  if _wrap == 2:
    period = np.mod(_index, 2 * _size)
    return np.where(period < _size, period, 2 * _size - 1 - period)
  return np.mod(_index, _size)


def Sample(_levels, _uv, _lod, _wrap):
  # Trilinear filtering, as the game's sampler filters without its anisotropy: bilinear in the two mipmaps either side
  # of _lod, mixed by its fraction.
  lod = np.clip(_lod, 0, len(_levels) - 1)
  low = np.floor(lod).astype(int)
  share = lod - low
  channels = _levels[0].shape[-1]
  result = np.zeros((len(_uv), channels))
  for level in np.unique(low):
    chosen = low == level
    mixed = np.zeros((int(chosen.sum()), channels))
    for step, weight in ((0, 1 - share[chosen]), (1, share[chosen])):
      texels = _levels[min(level + step, len(_levels) - 1)]
      height, width = texels.shape[:2]
      x = _uv[chosen, 0] * width - 0.5
      y = _uv[chosen, 1] * height - 0.5
      x0, y0 = np.floor(x).astype(int), np.floor(y).astype(int)
      fx, fy = (x - x0)[:, None], (y - y0)[:, None]
      xa, xb = Wrapped(x0, width, _wrap[0]), Wrapped(x0 + 1, width, _wrap[0])
      ya, yb = Wrapped(y0, height, _wrap[1]), Wrapped(y0 + 1, height, _wrap[1])
      top = texels[ya, xa] * (1 - fx) + texels[ya, xb] * fx
      bottom = texels[yb, xa] * (1 - fx) + texels[yb, xb] * fx
      mixed += (top * (1 - fy) + bottom * fy) * weight[:, None]
    result[chosen] = mixed
  return result


def Footprint(_uv, _levels, _across):
  # How the pixel's footprint lies on the image, from its UVs' derivatives, as the GPU's derivatives give them: the
  # mipmap it reads, and for the game's eight times anisotropy (ADR-079), its longer axis in UV and how many taps along it.
  height, width = _levels[0].shape[:2]
  # A face a single pixel wide or tall has no neighbour to difference against: its edge is repeated, as a 2 x 2 quad's
  # helper lanes give a derivative of nothing along that axis.
  rows, columns = _uv.shape[:2]
  uv = np.pad(_uv, ((0, 1 if rows < 2 else 0), (0, 1 if columns < 2 else 0), (0, 0)), mode='edge')
  du = (np.stack(np.gradient(uv[..., 0]), axis=-1) * _across)[:rows, :columns]  # (d/dy, d/dx) of u
  dv = (np.stack(np.gradient(uv[..., 1]), axis=-1) * _across)[:rows, :columns]
  alongX = np.stack([du[..., 1], dv[..., 1]], axis=-1)
  alongY = np.stack([du[..., 0], dv[..., 0]], axis=-1)
  scale = np.array([width, height], dtype=float)
  lengthX = np.linalg.norm(alongX * scale, axis=-1)
  lengthY = np.linalg.norm(alongY * scale, axis=-1)
  major = np.maximum(lengthX, lengthY)
  minor = np.maximum(np.minimum(lengthX, lengthY), 1e-9)
  taps = np.clip(np.ceil(major / minor), 1, ANISOTROPY)
  lod = np.log2(np.maximum(major / taps, 1e-9))
  axis = np.where((lengthX >= lengthY)[..., None], alongX, alongY)
  return lod, axis, taps


GLASS_GLOW_SHARE = 0.55  # as MeshPS.hlsl
# The lit rooms, as MeshPS.hlsl: drawn at every launch (D453), so in every picture but where SCREEN_PREVIEW_LIT_ROOMS is 0,
# which is the game's --no-lit-rooms here; and always in a pass whose star's fourth value is above 0.
LIT_GLASS_LEVEL = 3.0
EMISSION_LEVEL = 3.0
LAMP_FACE_LEVEL = 3.0
SHOULDER = 0.6
GLOW = 6  # the glow material (C-21), drawn as MeshGlowPS.hlsl draws it, after the solids
# As MeshGlowPS.hlsl.
SHELL_THICKNESS_SHARE = 10.0 / 140.0
FILAMENTS = 56
FINE_FILAMENTS = 151
CHANGES_ALONG = 3.0
DRIFT_RADIANS_PER_SECOND = 2.0 * math.pi / 120.0
DRIFT_FASTEST_SHARE = 2.0
FILAMENT_LIFE_SECONDS = 20.0
POLE_SHARE = 0.35
HAZE = 0.25
FILAMENT_GAIN = 4.64
STRIKE_SECONDS = 1.0
STRIKE_PEAK = 1.2
STRIKE_SPOT_METERS = 8.0
STRIKE_ALONG_METERS_PER_SECOND = 200.0
STRIKE_ACROSS_METERS_PER_SECOND = 10.0
LEVELS = 255.0


def GlowHash(_x, _y, _seed):
  # MeshGlowPS.hlsl's Hash, in 32-bit unsigned arithmetic that wraps as the GPU's does.
  with np.errstate(over='ignore'):
    v = [np.asarray(c, dtype=np.uint32) * np.uint32(1664525) + np.uint32(1013904223) for c in (_x, _y, _seed)]
    x, y, z = [np.broadcast_to(c, np.broadcast_shapes(*[c.shape for c in v])).copy() for c in v]
    x += y * z
    y += z * x
    z += x * y
    x ^= x >> np.uint32(16)
    y ^= y >> np.uint32(16)
    z ^= z >> np.uint32(16)
    x += y * z
    y += z * x
    z += x * y
  return (x & np.uint32(0xFFFFFF)).astype(float) / 16777216.0


def GlowSmooth(_t):
  return _t * _t * (3.0 - 2.0 * _t)


def Filament(_turnShare, _along, _cells, _seed):
  u = (_turnShare - np.floor(_turnShare)) * _cells
  i = np.floor(u)
  f = GlowSmooth(u - i)
  left = i.astype(np.int64) % _cells
  right = (left + 1) % _cells
  j = np.floor(_along)
  g = GlowSmooth(_along - j)
  low = j.astype(np.int64)
  below = GlowHash(left, low, _seed) * (1 - f) + GlowHash(right, low, _seed) * f
  above = GlowHash(left, low + 1, _seed) * (1 - f) + GlowHash(right, low + 1, _seed) * f
  n = below * (1 - g) + above * g
  return n * n * n * n


def GlowLight(_pass, _world, _normal, _pixel):
  # MeshGlowPS.hlsl for an array of points on the shell: their light, to be added over the frame.
  eye = np.array(_pass['eye'][:3])
  color = np.array(_pass['glowColor'][:3])
  atRest = _pass['glowColor'][3]
  middle = np.array(_pass['glowField'][:3])
  drifted = _pass['glowField'][3]
  strike = _pass['glowStrike']
  normal = _normal / np.maximum(np.linalg.norm(_normal, axis=-1), 1e-9)[..., None]
  toEye = eye - _world
  toEye /= np.maximum(np.linalg.norm(toEye, axis=-1), 1e-9)[..., None]
  cosine = np.abs(np.sum(normal * toEye, axis=-1))
  inner = (1 - SHELL_THICKNESS_SHARE) ** 2 - (1 - cosine * cosine)
  path = (cosine - np.sqrt(np.maximum(inner, 0))) / SHELL_THICKNESS_SHARE

  d = _world - middle
  outward = np.hypot(d[..., 0], d[..., 2])
  away = np.maximum(np.linalg.norm(d, axis=-1), 1e-3)
  around = np.arctan2(d[..., 2], d[..., 0])
  latitude = np.arctan2(d[..., 1], outward)
  cosLatitude = outward / away
  reach = away / np.maximum(cosLatitude * cosLatitude, 1e-3) / max(_pass['eye'][3], 1.0)

  drift = DRIFT_RADIANS_PER_SECOND * np.clip(reach, 1.0, DRIFT_FASTEST_SHARE)
  along = (latitude / math.pi + 0.5) * CHANGES_ALONG
  filaments = np.zeros_like(around)
  for generation in range(2):
    age = drifted / FILAMENT_LIFE_SECONDS + 0.5 * generation
    born = math.floor(age)
    life = age - born
    weight = 1 - abs(2 * life - 1)
    turnShare = (around - drift * life * FILAMENT_LIFE_SECONDS) / (2 * math.pi)
    seed = born * 2 + generation
    coarse = Filament(turnShare, along, FILAMENTS, seed)
    fine = Filament(turnShare, along * 2.0, FINE_FILAMENTS, seed + 7919)
    filaments += weight * (0.7 * coarse + 0.3 * fine)
  emission = atRest * (POLE_SHARE + (1 - POLE_SHARE) * cosLatitude * cosLatitude) * (HAZE + FILAMENT_GAIN * filaments)

  since = strike[3]
  if 0 <= since < STRIKE_SECONDS:
    struck = np.array(strike[:3]) - middle
    struckOut = math.hypot(struck[0], struck[2])
    turned = around - math.atan2(struck[2], struck[0])
    apart = np.abs(np.arctan2(np.sin(turned), np.cos(turned)))
    acrossMeters = apart * 0.5 * (outward + struckOut)
    alongMeters = np.hypot(outward - struckOut, d[..., 1] - struck[1])
    alongSpread = STRIKE_SPOT_METERS + STRIKE_ALONG_METERS_PER_SECOND * since
    acrossSpread = STRIKE_SPOT_METERS + STRIKE_ACROSS_METERS_PER_SECOND * since
    fade = (1 - since / STRIKE_SECONDS) ** 2
    spot = np.exp(-0.5 * ((alongMeters / alongSpread) ** 2 + (acrossMeters / acrossSpread) ** 2))
    emission = emission + STRIKE_PEAK * fade * math.sqrt(STRIKE_SPOT_METERS / alongSpread) * spot

  light = color * (emission * path)[..., None] * LEVELS
  chance = _pixel[..., 0] * 0.06711056 + _pixel[..., 1] * 0.00583715
  chance = 52.9829189 * (chance - np.floor(chance))
  chance = chance - np.floor(chance)
  return np.floor(light + chance[..., None]) / LEVELS


# A hot face of a ship's engine (C-36), as MeshGlowPS.hlsl draws it on the instances MESH_INSTANCE_HOT marks: a grey body
# at its lamp share of the core's temperature, by Planck's law at three wavelengths against a white face under the star;
# hottest in its middle, cooler toward its rim and at the seams between the fuel's assemblies (C-46). And its plume, on
# the instances MESH_INSTANCE_PLUME marks (C-46, D355): the light of the core's own fuel shed as grains, summed along
# each line of sight through the cone they fill. Every figure here is MeshGlowPS.hlsl's, and Tools/StationModels/Check.py
# holds those of the bell to what MakeExhaust.py measures.
MESH_INSTANCE_HOT = 2
MESH_INSTANCE_PLUME = 4
MESH_INSTANCE_HIGHLIGHTS = 8
CORE_KELVIN = 2700.0
EMISSIVITY = 0.85
STAR_KELVIN = 5772.0
STAR_RATIO = 3496588.0
C2_OVER_WAVELENGTH = np.array([23586.5, 26159.6, 30941.4])
CORE_FACE_METERS = 0.756
CORE_RIM_COOLER = 0.15
CORE_ASSEMBLY_METERS = 0.216
CORE_SEAM_COOLER = 0.12
PLUME_EXIT_METERS = 1.686
PLUME_SPREAD = 0.27
PLUME_METERS = 60.0
PLUME_COOLS_METERS = 23.4
PLUME_DEPTH = 1.0e-5
PLUME_STEPS = 8


def GreyBody(_kelvin):
  # Over many temperatures at once: three channels for each. Under 500 K, none.
  kelvin = np.asarray(_kelvin, dtype=float)
  warm = np.maximum(kelvin, 500.0)[..., None]
  light = EMISSIVITY * STAR_RATIO * (np.exp(C2_OVER_WAVELENGTH / STAR_KELVIN) - 1.0) / (np.exp(C2_OVER_WAVELENGTH / warm) - 1.0)
  return np.where((kelvin < 500.0)[..., None], 0.0, light)


def FaceShare(_at):
  # MeshGlowPS.hlsl's FaceShare, over many points of the face at once, each in metres from its axis.
  lattice = np.array([1.0, 1.7320508])
  scaled = _at / CORE_ASSEMBLY_METERS
  first = scaled - lattice * np.floor(scaled / lattice + 0.5)
  moved = scaled - 0.5 * lattice
  second = moved - lattice * np.floor(moved / lattice + 0.5)
  nearer = (first * first).sum(axis=-1) < (second * second).sum(axis=-1)
  away = np.abs(np.where(nearer[..., None], first, second))
  edge = 2.0 * np.maximum(away[..., 0], 0.5 * away[..., 0] + 0.8660254 * away[..., 1])
  rim = (_at * _at).sum(axis=-1) / (CORE_FACE_METERS * CORE_FACE_METERS)
  return (1.0 - CORE_RIM_COOLER * rim) * (1.0 - CORE_SEAM_COOLER * edge ** 6)


def PlumeLight(_at):
  # MeshGlowPS.hlsl's PlumeLight, over many points at once, each in the plume's frame.
  radius = PLUME_EXIT_METERS + PLUME_SPREAD * _at[..., 2]
  across = (_at[..., :2] * _at[..., :2]).sum(axis=-1) / (radius * radius)
  outside = (_at[..., 2] < 0.0) | (_at[..., 2] > PLUME_METERS) | (across >= 1.0)
  thin = PLUME_EXIT_METERS / np.where(outside, 1.0, radius)
  grains = 0.75 * PLUME_DEPTH / PLUME_EXIT_METERS * thin * thin * (1.0 - across)
  kelvin = CORE_KELVIN * np.exp(np.log(1.0 + np.clip(_at[..., 2], 0.0, PLUME_METERS) / PLUME_COOLS_METERS) / -3.0)
  return np.where(outside[..., None], 0.0, grains[..., None] * GreyBody(kelvin))


def PlumeWay(_from, _toward):
  # MeshGlowPS.hlsl's PlumeWay, over many lines at once: where each enters the plume's cone and where it leaves, the
  # second under the first when it is never inside.
  enters = np.full(_from.shape[:-1], -1.0e6)
  leaves = np.full(_from.shape[:-1], 1.0e6)
  none = np.zeros(_from.shape[:-1], dtype=bool)
  level = np.abs(_toward[..., 2]) < 1.0e-6
  none |= level & ((_from[..., 2] < 0.0) | (_from[..., 2] > PLUME_METERS))
  along = np.where(level, 1.0, _toward[..., 2])
  atExit = -_from[..., 2] / along
  atEnd = (PLUME_METERS - _from[..., 2]) / along
  enters = np.where(level, enters, np.maximum(enters, np.minimum(atExit, atEnd)))
  leaves = np.where(level, leaves, np.minimum(leaves, np.maximum(atExit, atEnd)))
  radius = PLUME_EXIT_METERS + PLUME_SPREAD * _from[..., 2]
  a = (_toward[..., :2] * _toward[..., :2]).sum(axis=-1) - PLUME_SPREAD * PLUME_SPREAD * _toward[..., 2] * _toward[..., 2]
  b = 2.0 * ((_from[..., :2] * _toward[..., :2]).sum(axis=-1) - PLUME_SPREAD * radius * _toward[..., 2])
  c = (_from[..., :2] * _from[..., :2]).sum(axis=-1) - radius * radius
  straight = np.abs(a) < 1.0e-6
  flat = straight & (np.abs(b) < 1.0e-9)
  none |= flat & (c > 0.0)
  crossing = -c / np.where(np.abs(b) < 1.0e-9, 1.0, b)
  leaves = np.where(straight & ~flat & (b > 0.0), np.minimum(leaves, crossing), leaves)
  enters = np.where(straight & ~flat & (b <= 0.0), np.maximum(enters, crossing), enters)
  inside = b * b - 4.0 * a * c
  curved = ~straight & (inside > 0.0)
  root = np.sqrt(np.maximum(inside, 0.0))
  over = 2.0 * np.where(straight, 1.0, a)
  one = (-b - root) / over
  other = (-b + root) / over
  shallow = curved & (a > 0.0)
  enters = np.where(shallow, np.maximum(enters, one), enters)
  leaves = np.where(shallow, np.minimum(leaves, other), leaves)
  steep = curved & (a <= 0.0)
  enters = np.where(steep & (_toward[..., 2] > 0.0), np.maximum(enters, np.maximum(one, other)), enters)
  leaves = np.where(steep & (_toward[..., 2] <= 0.0), np.minimum(leaves, np.minimum(one, other)), leaves)
  none |= ~straight & (inside <= 0.0) & (a > 0.0)
  return np.where(none, 0.0, enters), np.where(none, -1.0, leaves)


def PlumeSeen(_local, _eye):
  # MeshGlowPS.hlsl's PlumeSeen: the plume's light along the line of sight through each of _local, points of its room's
  # faces in its own frame, from _eye in that frame. The face nearer the eye than the middle of the line's way through
  # the plume gives the near half of it, the other the far half; with the eye in the plume the far face gives it all.
  fromEye = _local - _eye
  eyeMeters = np.linalg.norm(fromEye, axis=-1)
  toward = fromEye / np.maximum(eyeMeters, 1.0e-4)[..., None]
  wayIn, wayOut = PlumeWay(_local, toward)
  enters = np.maximum(wayIn, -eyeMeters)
  none = wayOut <= enters
  middle = 0.5 * (enters + wayOut)
  nearHalf = middle > 0.0
  first = np.where(nearHalf | (wayIn <= -eyeMeters), enters, middle)
  last = np.where(nearHalf, middle, wayOut)
  stride = (last - first) / PLUME_STEPS
  total = np.zeros(_local.shape[:-1] + (3,))
  for at in range(PLUME_STEPS):
    total += PlumeLight(_local + toward * (first + (at + 0.5) * stride)[..., None])
  return np.where(none[..., None], 0.0, total * stride[..., None])


def InPartsFrame(_rows, _world):
  # The inverse of a part's place, a turn and a move with no stretch, on points of the world.
  return (_world - _rows[:, 3]) @ _rows[:, :3]


# The star's shadow (D321), as NeuronClient/MeshStarShadow.h and Shader/MeshPS.hlsl make and read it: one orthographic map
# from the star over every solid that stands still, its depth in 16 bits, and a PCSS penumbra by Valen's disc over the
# lamps' 3 x 3 floor. The preview makes the map on the processor, in the world, from the same table and places.
STAR_SHADOW_SIZE = 2048
STAR_PENUMBRA_PER_METER = 1.08210e-3
STAR_NORMAL_OFFSET_TEXELS = 1.5
STAR_BIAS_METERS = 0.05
STAR_KERNEL_MOST_STEPS = 3
STAR_FIT_MARGIN_METERS = 1.0
MESH_INSTANCE_MOVES = 1


def _Unit(_vector):
  length = np.linalg.norm(_vector)
  return _vector / length if length > 0 else np.array([0.0, 1.0, 0.0])


def StarView(_toward, _corners):
  # MeshStarShadowView: the map's axes from the star's direction, fitted to _corners, the boxes' corners of the solids
  # that stand still, with the margin; None when nothing casts.
  if len(_corners) == 0:
    return None
  toward = _Unit(np.asarray(_toward, dtype=np.float32)).astype(np.float32)
  helper = np.array([0.0, 1.0, 0.0] if abs(toward[1]) < 0.9 else [1.0, 0.0, 0.0], dtype=np.float32)
  right = _Unit(np.cross(helper, toward)).astype(np.float32)
  up = np.cross(toward, right).astype(np.float32)
  seen = np.asarray(_corners, dtype=np.float32) @ np.stack([right, up, toward]).T
  low = seen.min(axis=0) - STAR_FIT_MARGIN_METERS
  high = seen.max(axis=0) + STAR_FIT_MARGIN_METERS
  width, height, depth = high - low
  clip = np.array([[*(2.0 * right / width), -(high[0] + low[0]) / width],
                   [*(2.0 * up / height), -(high[1] + low[1]) / height],
                   [*(-toward / depth), high[2] / depth],
                   [0.0, 0.0, 0.0, 1.0]], dtype=np.float32)
  return {'clip': clip, 'texel': np.array([width, height], dtype=np.float32) / STAR_SHADOW_SIZE, 'depth': np.float32(depth)}


def StarMap(_view, _triangles):
  # The map the star's pass draws: every solid's triangles, both sides, depth clamped to the map's ends (DepthClipEnable
  # off), the nearest kept, stored as 16-bit depth.
  size = STAR_SHADOW_SIZE
  depth = np.ones((size, size), dtype=np.float32)
  clip = _view['clip']
  points = _triangles.reshape(-1, 3) @ clip[:3, :3].T + clip[:3, 3]
  points = points.reshape(-1, 3, 3)
  sx = (points[..., 0] + 1.0) * 0.5 * size
  sy = (1.0 - points[..., 1]) * 0.5 * size
  sz = np.clip(points[..., 2], 0.0, 1.0)
  for t in range(len(points)):
    x0, x1 = max(0, int(math.floor(sx[t].min()))), min(size, int(math.ceil(sx[t].max())) + 1)
    y0, y1 = max(0, int(math.floor(sy[t].min()))), min(size, int(math.ceil(sy[t].max())) + 1)
    if x1 <= x0 or y1 <= y0:
      continue
    ax, ay, bx, by, cx, cy = sx[t, 0], sy[t, 0], sx[t, 1], sy[t, 1], sx[t, 2], sy[t, 2]
    total = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
    if abs(total) < 1e-12:
      continue
    py, px = np.mgrid[y0:y1, x0:x1].astype(np.float32) + 0.5
    wa = ((bx - px) * (cy - py) - (cx - px) * (by - py)) / total
    wb = ((cx - px) * (ay - py) - (ax - px) * (cy - py)) / total
    wc = 1.0 - wa - wb
    inside = (wa >= 0) & (wb >= 0) & (wc >= 0)
    if not inside.any():
      continue
    z = wa * sz[t, 0] + wb * sz[t, 1] + wc * sz[t, 2]
    region = depth[y0:y1, x0:x1]
    region[inside] = np.minimum(region[inside], z[inside])
  return np.round(np.clip(depth, 0.0, 1.0) * 65535.0).astype(np.uint16)


def _StarDepthAt(_map, _x, _y):
  size = _map.shape[0]
  inside = (_x >= 0) & (_y >= 0) & (_x < size) & (_y < size)
  value = _map[np.clip(_y, 0, size - 1), np.clip(_x, 0, size - 1)].astype(np.float32) / np.float32(65535.0)
  return np.where(inside, value, np.float32(1.0))


def _StarCompare(_map, _u, _v, _reference):
  # SampleCmpLevelZero with the comparison sampler: four texels compared, filtered between them, outside the map lit.
  size = _map.shape[0]
  x = _u * size - 0.5
  y = _v * size - 0.5
  x0 = np.floor(x).astype(np.int64)
  y0 = np.floor(y).astype(np.int64)
  fx = x - x0
  fy = y - y0
  lit = [[(_reference <= _StarDepthAt(_map, x0 + dx, y0 + dy)).astype(np.float32) for dx in (0, 1)] for dy in (0, 1)]
  return (lit[0][0] * (1 - fx) + lit[0][1] * fx) * (1 - fy) + (lit[1][0] * (1 - fx) + lit[1][1] * fx) * fy


def StarVisibility(_map, _view, _points, _faces):
  # MeshStarVisibility and MeshPS.hlsl's StarShadow, over many points at once: the share of the star each sees.
  points = np.asarray(_points, dtype=np.float32)
  faces = np.asarray(_faces, dtype=np.float32)
  if _view is None or len(points) == 0:
    return np.ones(len(points), dtype=np.float32)
  size = np.float32(_map.shape[0])
  texelU, texelV = _view['texel']
  depthMeters = _view['depth']
  texel = max(texelU, texelV)
  at = points + faces * (texel * STAR_NORMAL_OFFSET_TEXELS)
  clip = at @ _view['clip'][:3, :3].T + _view['clip'][:3, 3]
  outside = (np.abs(clip[:, 0]) > 1.0) | (np.abs(clip[:, 1]) > 1.0)
  u = clip[:, 0] * 0.5 + 0.5
  v = 0.5 - clip[:, 1] * 0.5
  reference = clip[:, 2] - STAR_BIAS_METERS / depthMeters
  reach = 0.5 * np.maximum(reference, 0.0) * depthMeters * STAR_PENUMBRA_PER_METER
  stepU = np.maximum(1.0, reach / texelU)
  stepV = np.maximum(1.0, reach / texelV)
  nearer = np.zeros(len(points), dtype=np.float32)
  casters = np.zeros(len(points), dtype=np.int64)
  for dy in (-1, 0, 1):
    for dx in (-1, 0, 1):
      depth = _StarDepthAt(_map, np.floor(u * size + dx * stepU).astype(np.int64), np.floor(v * size + dy * stepV).astype(np.int64))
      found = depth < reference
      nearer += np.where(found, depth, 0.0).astype(np.float32)
      casters += found
  half = 0.5 * (reference - nearer / np.maximum(casters, 1)) * depthMeters * STAR_PENUMBRA_PER_METER
  spreadU = np.maximum(1.0, half / texelU)
  spreadV = np.maximum(1.0, half / texelV)
  steps = np.clip(np.ceil(np.maximum(spreadU, spreadV)), 1, STAR_KERNEL_MOST_STEPS).astype(np.int64)
  lit = np.zeros(len(points), dtype=np.float32)
  for dy in range(-STAR_KERNEL_MOST_STEPS, STAR_KERNEL_MOST_STEPS + 1):
    for dx in range(-STAR_KERNEL_MOST_STEPS, STAR_KERNEL_MOST_STEPS + 1):
      used = (abs(dx) <= steps) & (abs(dy) <= steps)
      if not used.any():
        continue
      offsetU = dx * spreadU / steps / size
      offsetV = dy * spreadV / steps / size
      lit += np.where(used, _StarCompare(_map, u + offsetU, v + offsetV, reference), 0.0).astype(np.float32)
  side = 2 * steps + 1
  visible = lit / (side * side)
  return np.where(outside | (casters == 0), np.float32(1.0), visible)


_STAR_MAPS = {}


def StarShadowOf(_pass, _parts, _positions, _materials, _indices, _boundsOf):
  # The pass's star map, made once for its star and its parts' places, as the game's key (MeshStarShadowKey) keeps it.
  key = (tuple(_pass['star'][:3]), tuple((part['p'], part.get('f', 0), tuple(part['w'])) for part in _pass['parts']), _pass.get('table', ''))
  if key in _STAR_MAPS:
    return _STAR_MAPS[key]
  corners, triangles = [], []
  for part in _pass['parts']:
    _, first, count, base = _parts[part['p']]
    if count == 0:
      continue
    corner = _indices[first:first + count] + base
    if _materials[corner[0]] == GLOW:
      continue
    rows = np.array(part['w'], dtype=np.float32).reshape(3, 4)
    world = _positions[corner].astype(np.float32) @ rows[:, :3].T + rows[:, 3]
    triangles.append(world.reshape(-1, 3, 3))
    if not part.get('f', 0) & MESH_INSTANCE_MOVES:
      low, high = _boundsOf(part['p'])
      box = np.array([[high[0] if c & 1 else low[0], high[1] if c & 2 else low[1], high[2] if c & 4 else low[2]] for c in range(8)],
                     dtype=np.float32)
      corners.append(box @ rows[:, :3].T + rows[:, 3])
  view = StarView(_pass['star'][:3], np.concatenate(corners) if corners else [])
  shadow = (StarMap(view, np.concatenate(triangles)), view) if view is not None else (None, None)
  if len(_STAR_MAPS) > 8:
    _STAR_MAPS.clear()
  _STAR_MAPS[key] = shadow
  return shadow


# The lamps' lights (ADR-078), as NeuronClient/MeshLights.h and MeshPS.hlsl have them. They are drawn only with
# SCREEN_PREVIEW_LIGHTS=1: each light's map is made here as MeshPipeline makes it, a triangle at a time, which is slow.
MESH_LIGHT_SPOT = 1
MESH_LIGHT_MOVES = 2
MESH_SHADOW_SIZE = 256
MESH_SHADOW_NEAR_METERS = 0.25
SHADOW_GUARD_TEXELS = 3.0
SHADOW_FACE_TANGENT = 1.0 / (1.0 - 2.0 * SHADOW_GUARD_TEXELS / MESH_SHADOW_SIZE)
SHADOW_NORMAL_OFFSET_TEXELS = 1.5
SHADOW_BIAS_METERS = 0.03
LIGHT_NEAREST_METERS = 0.25
LAMP = 3  # the lamp material, whose faces cast no shadow from a lamp's light (MeshShadowVS.hlsl)
POINT_AXES = ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))
POINT_UPS = ((0, 1, 0), (0, 1, 0), (0, 0, -1), (0, 0, 1), (0, 1, 0), (0, 1, 0))


def LampOf(_numbers):
  # A light of the driver's dump: its place, its reach, its light at 1 m, its axis, its cone's two terms, its flags.
  return (np.array(_numbers[0:3], dtype=float), float(_numbers[3]), np.array(_numbers[4:7], dtype=float), np.array(_numbers[7:10], dtype=float),
          float(_numbers[10]), float(_numbers[11]), int(_numbers[12]))


def LampViews(_light):
  # MeshShadowView: a spot's one view along its axis, or the six faces of a cube about a point light, each as its
  # forward, right and above (MeshLookAt) and the tangent of half its field. The cube's faces lie along the world's axes
  # here; the game's lie along the station's, which a turned station carries with it.
  _, _, _, direction, coneScale, coneOffset, flags = _light
  if flags & MESH_LIGHT_SPOT:
    up = (1.0, 0.0, 0.0) if abs(direction[1]) > 0.9 else (0.0, 1.0, 0.0)
    outer = -coneOffset / coneScale if coneScale > 0 else 0.0
    cone = min(max(math.acos(min(max(outer, -1.0), 1.0)), 0.01), math.pi / 2 - 0.01)
    faces = [(direction, up, math.tan(cone))]
  else:
    faces = [(axis, up, SHADOW_FACE_TANGENT) for axis, up in zip(POINT_AXES, POINT_UPS)]
  views = []
  for axis, up, half in faces:
    forward = _Unit(np.array(axis, dtype=float))
    right = _Unit(np.cross(forward, np.array(up, dtype=float)))
    views.append((forward, right, np.cross(right, forward), half))
  return views


def LampMaps(_light, _triangles):
  # The maps MeshPipeline draws for a light (MeshShadowVS.hlsl, MeshShadowPS.hlsl): over each of its views the solids'
  # triangles, both sides, cut at the near plane, the nearest kept; a texel holds the distance from the light over its
  # reach, in 16 bits. _triangles are the casters' corners in the world.
  position, reach = _light[0], _light[1]
  size = MESH_SHADOW_SIZE
  away = _triangles - position
  maps = []
  for forward, right, above, half in LampViews(_light):
    depth = np.ones((size, size))
    ahead = away @ forward
    across = away @ right
    upward = away @ above
    edge = ahead * half
    # Left out before the loop: a triangle wholly behind the near plane, or wholly beyond one side of the view.
    kept = (ahead > MESH_SHADOW_NEAR_METERS).any(axis=1)
    kept &= ~((across > edge).all(axis=1) | (across < -edge).all(axis=1) | (upward > edge).all(axis=1) | (upward < -edge).all(axis=1))
    for t in np.nonzero(kept)[0]:
      cut = []
      for corner in range(3):
        a, b = away[t, corner], away[t, (corner + 1) % 3]
        aheadA, aheadB = ahead[t, corner], ahead[t, (corner + 1) % 3]
        if aheadA >= MESH_SHADOW_NEAR_METERS:
          cut.append(a)
        if (aheadA >= MESH_SHADOW_NEAR_METERS) != (aheadB >= MESH_SHADOW_NEAR_METERS):
          cut.append(a + (b - a) * ((MESH_SHADOW_NEAR_METERS - aheadA) / (aheadB - aheadA)))
      for fan in range(1, len(cut) - 1):
        corners = np.array([cut[0], cut[fan], cut[fan + 1]])
        w = corners @ forward
        sx = (corners @ right / (w * half) + 1.0) * 0.5 * size
        sy = (1.0 - corners @ above / (w * half)) * 0.5 * size
        x0, x1 = max(0, int(math.floor(sx.min()))), min(size, int(math.ceil(sx.max())) + 1)
        y0, y1 = max(0, int(math.floor(sy.min()))), min(size, int(math.ceil(sy.max())) + 1)
        if x1 <= x0 or y1 <= y0:
          continue
        total = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0])
        if abs(total) < 1e-12:
          continue
        py, px = np.mgrid[y0:y1, x0:x1].astype(float) + 0.5
        wa = ((sx[1] - px) * (sy[2] - py) - (sx[2] - px) * (sy[1] - py)) / total
        wb = ((sx[2] - px) * (sy[0] - py) - (sx[0] - px) * (sy[2] - py)) / total
        wc = 1.0 - wa - wb
        inside = (wa >= 0) & (wb >= 0) & (wc >= 0)
        if not inside.any():
          continue
        # The point in the world under each texel, carried across the face as the rasterizer carries it.
        pa, pb, pc = wa[inside] / w[0], wb[inside] / w[1], wc[inside] / w[2]
        at = (pa[:, None] * corners[0] + pb[:, None] * corners[1] + pc[:, None] * corners[2]) / (pa + pb + pc)[:, None]
        region = depth[y0:y1, x0:x1]
        region[inside] = np.minimum(region[inside], np.linalg.norm(at, axis=-1) / reach)
    maps.append(np.round(np.clip(depth, 0.0, 1.0) * 65535.0).astype(np.uint16))
  return maps


def LampShadow(_light, _maps, _world, _face):
  # MeshPS.hlsl's Shadow over many points: how much of the light reaches each, by 3 x 3 filtered comparisons.
  position, reach, _, _, _, _, flags = _light
  views = LampViews(_light)
  size = float(MESH_SHADOW_SIZE)
  meters = np.linalg.norm(_world - position, axis=-1)
  texel = 2.0 * meters * SHADOW_FACE_TANGENT / size
  away = _world + _face * (texel * SHADOW_NORMAL_OFFSET_TEXELS)[:, None] - position
  ahead = np.stack([away @ view[0] for view in views], axis=-1)
  # A point light's face is the one whose view puts the point farthest ahead, the first of them between two as far.
  chosen = ahead.argmax(axis=-1)
  reference = np.clip((np.linalg.norm(away, axis=-1) - SHADOW_BIAS_METERS) / reach, 0.0, 1.0).astype(np.float32)
  lit = np.zeros(len(_world))
  for index, (_, right, above, half) in enumerate(views):
    used = chosen == index
    if not used.any():
      continue
    w = ahead[used, index]
    inFront = w > 0
    span = np.where(inFront, w, 1.0) * half
    x = (away[used] @ right) / span
    y = (away[used] @ above) / span
    within = inFront & (np.abs(x) <= 1.0) & (np.abs(y) <= 1.0)
    u = x * 0.5 + 0.5
    v = 0.5 - y * 0.5
    total = np.zeros(len(w))
    for dy in (-1, 0, 1):
      for dx in (-1, 0, 1):
        total += _StarCompare(_maps[index], u + dx / size, v + dy / size, reference[used])
    lit[used] = np.where(within, total / 9.0, 0.0)
  return lit


def SurfaceFinish(_material, _base, _normal, _eye, _world):
  # MeshPS.hlsl's SurfaceFinish. Paint, lined panels, glass and exposed metal catch different highlights.
  view = _eye - _world
  view /= np.maximum(np.linalg.norm(view, axis=-1, keepdims=True), 1e-4)
  cosine = np.sum(_normal * view, axis=-1)
  reflection = 2 * cosine[..., None] * _normal - view
  focus, peak = {1: (2.0, 0.065), 2: (22.0, 0.38), 4: (12.0, 0.68)}.get(_material, (3.5, 0.135))
  peak = peak * (1 + 0.8 * (1 - np.clip(cosine, 0, 1)) ** 2)
  if _material == 4:
    peak *= np.clip(4 * _base[..., 1], 0, 1)
  return reflection, focus, peak


def Highlight(_finish, _toward):
  reflection, focus, peak = _finish
  return peak / (1 + focus * (1 - np.clip(np.sum(reflection * _toward, axis=-1), 0, 1))) ** 2


def LampLight(_lights, _shadowOf, _world, _normal, _face, _finish=None):
  # MeshPS.hlsl's LampLight over many points: each light by the inverse square, faded to nothing at its reach, by its
  # cone, by the angle it meets _normal at, and by its map, _shadowOf(light, points, faces).
  total = np.zeros((len(_world), 3))
  reflected = np.zeros_like(total)
  for light in _lights:
    position, reach, color, direction, coneScale, coneOffset, _ = light
    toward = position - _world
    squared = (toward * toward).sum(axis=-1)
    meters = np.sqrt(squared)
    unit = toward / np.maximum(meters, 1.0e-4)[:, None]
    facing = np.clip((_normal * unit).sum(axis=-1), 0.0, 1.0)
    share = meters / reach
    window = np.clip(1.0 - share * share * share * share, 0.0, 1.0)
    cone = np.clip(-(unit @ direction) * coneScale + coneOffset, 0.0, 1.0)
    strength = window * window * cone * cone * facing / np.maximum(squared, LIGHT_NEAREST_METERS * LIGHT_NEAREST_METERS)
    met = (meters < reach) & (facing > 0.0) & ((_face * unit).sum(axis=-1) > 0.0) & (strength > 0.0)
    if not met.any():
      continue
    seen = np.zeros(len(_world))
    seen[met] = _shadowOf(light, _world[met], _face[met])
    incident = color * (strength * seen)[:, None]
    total += incident
    if _finish is not None:
      reflected += incident * Highlight(_finish, unit)[:, None]
  return total, reflected


def LampShadows(_pass, _lights, _parts, _positions, _materials, _indices):
  # What gives each light's share at many points: its maps, made the first time a face it lights is drawn, of the solids
  # its reach meets, as MeshShadowKey holds them: never a glow, and a part that moves only for a light that moves.
  solids = []
  for part in _pass['parts']:
    _, first, count, base = _parts[part['p']]
    corner = _indices[first:first + count] + base
    if count == 0 or _materials[corner[0]] == GLOW:
      continue
    rows = np.array(part['w'], dtype=float).reshape(3, 4)
    world = (_positions[corner] @ rows[:, :3].T + rows[:, 3]).reshape(-1, 3, 3)
    solids.append((part.get('f', 0) & MESH_INSTANCE_MOVES, world[_materials[corner].reshape(-1, 3)[:, 0] != LAMP]))
  made = {}

  def ShadowOf(_light, _world, _face):
    key = id(_light)
    if key not in made:
      position, reach, flags = _light[0], _light[1], _light[6]
      casters = [world for moves, world in solids if (flags & MESH_LIGHT_MOVES) or not moves]
      triangles = np.concatenate(casters) if casters else np.zeros((0, 3, 3))
      # Those its reach can meet: by the ball round each triangle.
      middle = triangles.mean(axis=1)
      around = np.linalg.norm(triangles - middle[:, None, :], axis=-1).max(axis=1)
      made[key] = LampMaps(_light, triangles[np.linalg.norm(middle - position, axis=-1) - around <= reach])
    return LampShadow(_light, made[key], _world, _face)

  return ShadowOf


def Shouldered(_light):
  # MeshPS.hlsl's Shouldered: the largest channel bent under the screen's white above SHOULDER, the other two scaled with it.
  most = np.max(_light, axis=-1, keepdims=True)
  bent = SHOULDER + (1.0 - SHOULDER) * (1.0 - np.exp((SHOULDER - np.maximum(most, SHOULDER)) / (1.0 - SHOULDER)))
  return np.where(most <= SHOULDER, _light, _light * bent / np.maximum(most, 1e-9))


# MeshPS.hlsl's plating (D365): its plates, its groove, its tones and where each fades out.
PLATE_METERS = (2.4, 1.2)
GROOVE_METERS = 0.03
GROOVE_DARK = 0.47
PLATE_TONE = 0.09
PLATE_DARK = 0.12
PLATE_DARK_ONE_IN = 12.0
GROOVE_FADE = (0.10, 0.35)
PLATE_FADE = (0.35, 0.9)
PLAIN_TILE = 0.25


def Smoothstep(_low, _high, _value):
  share = np.clip((_value - _low) / (_high - _low), 0.0, 1.0)
  return share * share * (3.0 - 2.0 * share)


def Plating(_local, _localNormal, _cover):
  # MeshPS.hlsl's Plating over a face's pixels: what the plating multiplies the face's colour by.
  size = np.abs(_localNormal)
  x = (size[..., 0] >= size[..., 1]) & (size[..., 0] >= size[..., 2])
  y = ~x & (size[..., 1] >= size[..., 2])
  axis = np.where(x, 0, np.where(y, 1, 2))
  first, second = (axis + 1) % 3, (axis + 2) % 3
  take = lambda _of, _which: np.take_along_axis(_of, _which[..., None], axis=-1)[..., 0]
  u, v = take(_local, first), take(_local, second)
  coverU, coverV = np.maximum(take(_cover, first), 1e-6), np.maximum(take(_cover, second), 1e-6)
  side = axis + 3 * (take(_localNormal, axis) < 0)
  course = np.floor(v / PLATE_METERS[1])
  shifted = u + 0.5 * PLATE_METERS[0] * (course - 2.0 * np.floor(0.5 * course))
  column = np.floor(shifted / PLATE_METERS[0])

  def GrooveShare(_fromMiddle, _size, _width):
    half = 0.5 * GROOVE_METERS
    toEdge = 0.5 * _size - np.abs(_fromMiddle)
    low, high = toEdge - 0.5 * _width, toEdge + 0.5 * _width
    ours = np.clip(np.minimum(high, half) - np.maximum(low, 0.0), 0.0, None)
    theirs = np.clip(np.minimum(high, 0.0) - np.maximum(low, -half), 0.0, None)
    return (ours + theirs) / _width

  inAcross = GrooveShare(shifted - (column + 0.5) * PLATE_METERS[0], PLATE_METERS[0], coverU)
  inAlong = GrooveShare(v - (course + 0.5) * PLATE_METERS[1], PLATE_METERS[1], coverV)
  foot = np.maximum(coverU, coverV)
  grooves = 1.0 - Smoothstep(GROOVE_FADE[0], GROOVE_FADE[1], foot)
  plates = 1.0 - Smoothstep(PLATE_FADE[0], PLATE_FADE[1], foot)
  wrap = lambda _value: (_value.astype(np.int64) & 0xFFFFFFFF).astype(np.uint32)
  tone = PLATE_TONE * (2.0 * GlowHash(wrap(column), wrap(course), wrap(side)) - 1.0)
  tone = tone - PLATE_DARK * (GlowHash(wrap(column), wrap(course), wrap(side + 101)) < 1.0 / PLATE_DARK_ONE_IN)
  plated = (1.0 + tone * plates) * (1.0 - GROOVE_DARK * (1.0 - (1.0 - inAcross) * (1.0 - inAlong)) * grooves)
  toEdge = np.minimum(0.5 * PLATE_METERS[0] - np.abs(shifted - (column + 0.5) * PLATE_METERS[0]),
                      0.5 * PLATE_METERS[1] - np.abs(v - (course + 0.5) * PLATE_METERS[1]))
  gloss = 2.0 * GlowHash(wrap(column), wrap(course), wrap(side + 211)) - 1.0
  return plated, toEdge, gloss * plates


# The wear (D458), as MeshPS.hlsl: drawn at every launch, so on here unless SCREEN_PREVIEW_WEAR=0, which is the game's
# --no-wear; and always in a pass whose ambient's fourth value asks for it. Grime in patches, dirt gathered at the
# plates' seams, paint chipped to metal at their edges, and a gloss of each plate's own. All of it is in the part's own
# frame, and each scale fades out before a pixel covers it.
WEAR_PATCH_METERS = (7.0, 2.3, 0.7)
WEAR_GRIME = np.array([0.40, 0.35, 0.29])  # what grime at its thickest leaves of a colour
WEAR_BLEACH = 0.16
WEAR_SEAM_METERS = 0.30
WEAR_CHIP_METERS = 0.09
WEAR_WIDE_METERS = 16.0
WEAR_FAR = (0.10, 0.25)


def ValueNoise(_at, _seed):
  # Smooth noise over a lattice of 1, -1 to 1.
  cell = np.floor(_at)
  share = _at - cell
  share = share * share * (3.0 - 2.0 * share)
  corner = (cell.astype(np.int64) & 0xFFFFFFFF).astype(np.uint32)
  total = np.zeros(_at.shape[:-1])
  for index in range(8):
    x, y, z = index & 1, (index >> 1) & 1, index >> 2
    with np.errstate(over='ignore'):
      value = GlowHash(corner[..., 0] + np.uint32(x), corner[..., 1] + np.uint32(y), corner[..., 2] + np.uint32(z + _seed))
    weight = (share[..., 0] if x else 1 - share[..., 0]) * (share[..., 1] if y else 1 - share[..., 1]) * (share[..., 2] if z else 1 - share[..., 2])
    total += value * weight
  return 2.0 * total - 1.0


def Wear(_local, _cover, _toEdge, _gloss, _plain, _clean, _metal, _base):
  # What the wear leaves of _base, and what it multiplies the finish's focus and peak by.
  foot = _cover.max(axis=-1)
  broad, middle, fine = [ValueNoise(_local / size, 1000 * (1 + index) + 320) * (1.0 - Smoothstep(0.35 * size, 0.9 * size, foot))
                         for index, size in enumerate(WEAR_PATCH_METERS)]
  own = np.where(_plain, _gloss, 0.0)  # the plate's own age: some are new, some have hung there for years
  # From far, where the plates and the small patches are too fine to read, the wear is larger and deeper.
  far = Smoothstep(WEAR_FAR[0], WEAR_FAR[1], foot)
  wide = ValueNoise(_local / WEAR_WIDE_METERS, 6000) * far if (far > 0).any() else 0.0
  patch = broad + 0.6 * middle + 0.35 * fine + 0.55 * own + 0.9 * wide
  grime = (0.70 + 0.25 * far) * Smoothstep(-0.25, 0.85 - 0.40 * far, patch)
  seam = np.where(_plain, (1.0 - Smoothstep(0.0, WEAR_SEAM_METERS, _toEdge)) * (1.0 - Smoothstep(0.15, 0.5, foot)), 0.0)
  grime = np.clip(grime + 0.45 * seam * Smoothstep(-0.6, 0.3, broad + middle + fine), 0.0, 0.95) * np.where(_clean, 0.15, 1.0)
  bleach = WEAR_BLEACH * (1.0 + far) * Smoothstep(0.1, 0.8, -patch) * ~_clean
  color = _base * (1.0 + bleach)[..., None] * (1.0 - grime[..., None] * (1.0 - WEAR_GRIME))
  near = 1.0 - Smoothstep(0.04, 0.12, foot)
  chip = np.zeros(foot.shape)
  if (near > 0).any():
    speck = 0.8 * ValueNoise(_local / 0.22, 4000) + 0.5 * ValueNoise(_local / 0.07, 5000)
    edge = np.where(_plain, 1.0 - Smoothstep(0.0, WEAR_CHIP_METERS, _toEdge), 0.0)
    chip = Smoothstep(0.0, 0.25, speck + 0.75 * edge - 0.85 + 0.5 * middle) * near * ~_clean
  color = color + (_metal * 1.15 - color) * (0.85 * chip)[..., None]
  gloss = -0.6 * own - 0.8 * (broad + 0.5 * middle)
  peak = np.clip(1.0 + gloss, 0.2, 2.4) * (1.0 - 0.7 * grime) + 2.0 * chip
  focus = np.clip(1.0 + 1.6 * np.maximum(gloss, 0.0), 1.0, 3.0) + 2.0 * chip
  return color, focus, peak


PLATING_METERS = 38.4


def WallTile(_uv):
  # MeshPS.hlsl's WallTile over a face's pixels.
  column, row = np.floor(_uv[..., 0] * 4), np.floor(_uv[..., 1] * 4)
  return ((row == 3) & (column >= 0) & (column < 3)) | ((row == 0) & (column == 1))


def PlatingAxes(_localNormal):
  # MeshPS.hlsl's PlatingAxes over a face's pixels: the part's axes the plating's image runs along and down.
  size = np.abs(_localNormal)
  x = (size[..., 0] >= size[..., 1]) & (size[..., 0] >= size[..., 2])
  y = ~x & (size[..., 1] >= size[..., 2])
  along = np.where(x[..., None], np.array([0.0, 0.0, 1.0]), np.array([1.0, 0.0, 0.0]))
  down = np.where(y[..., None], np.array([0.0, 0.0, 1.0]), np.array([0.0, -1.0, 0.0]))
  return along, down


def TexturedColor(_look, _textures, _material, _face, _inside, _weights, _uv, _along, _side, _across, _pass, _base, _lampColor, _lamp,
                  _panelColor, _starSeen=1.0, _litRooms=False, _lampLight=None, _plated=None, _highlightWorld=None, _worldRows=None):
  # MeshPS.hlsl for a part with images (ADR-079), over a face's pixels: its base colour image multiplies the material's
  # colour; its normal map, in glTF's tangent space and scaled, turns the normal the star and the fill meet, though a star
  # behind the face gives nothing; its emission adds the image times the factor times the lamp share, and lights nothing.
  # _lampLight, where the lamps' lights are drawn, gives their light on the face by the normal the map has turned.
  pa, pb, pc, weights = _weights
  uv = (pa[..., None] * _uv[0] + pb[..., None] * _uv[1] + pc[..., None] * _uv[2]) / weights[..., None]

  def Texel(_slot):
    texture, wrapU, wrapV = _look['materials'][_material]['slots'][_slot]
    return None if texture < 0 else Read(_textures[texture], uv, wrapU, wrapV)

  def Read(levels, _at, wrapU, wrapV):
    lod, axis, taps = Footprint(_at, levels, _across)
    lod, axis, taps, at = lod[_inside], axis[_inside], taps[_inside], _at[_inside]
    # Anisotropic: taps trilinear samples spread along the footprint's longer axis, at the mipmap of its shorter.
    texel = np.zeros((*_face.shape[:-1], levels[0].shape[-1]))
    total = np.zeros((len(at), levels[0].shape[-1]))
    for tap in range(ANISOTROPY):
      used = tap < taps
      offset = ((tap + 0.5) / np.maximum(taps, 1) - 0.5)[:, None] * axis
      total[used] += Sample(levels, (at + offset)[used], lod[used], (wrapU, wrapV))
    texel[_inside] = total / taps[:, None]
    return texel

  base = _base * np.ones(_face.shape)
  if _material == 3:
    # A lamp that is off is a dark lens: the panel's colour, and its own by its lamps' share (MeshPS.hlsl).
    base = _panelColor + (base - _panelColor) * _lamp
  baseTexel = Texel(0)
  toEdge, ownGloss = np.zeros(_inside.shape), np.zeros(_inside.shape)
  wearFocus, wearPeak = np.ones(_inside.shape), np.ones(_inside.shape)
  plates, window = None, 0.0
  if baseTexel is not None:
    base = base * baseTexel
    if _material <= 1 and _plated is not None:
      # The plating, on hull and panel where the face lies on the sheet's plain tile (MeshPS.hlsl).
      plain = _inside & (uv[..., 0] >= 0) & (uv[..., 1] >= 0) & (uv[..., 0] < PLAIN_TILE) & (uv[..., 1] < PLAIN_TILE)
      plated = _look['plates'] is not None and _worldRows is not None
      walls = plain | (_inside & WallTile(uv)) if plated and _material == 0 else plain
      if walls.any():
        own, ownNormal, cover = _plated()
        plating, toEdge[plain], ownGloss[plain] = Plating(own[plain], ownNormal[plain], cover[plain])
        base[plain] = base[plain] * plating[..., None]
        if plated:
          # The station's plating over it (D457).
          along, down = PlatingAxes(ownNormal)
          at = np.stack([np.sum(own * along, axis=-1), np.sum(own * down, axis=-1)], axis=-1) / PLATING_METERS
          plate = Read(_look['plates'][0], at, 0, 0)
          base[walls] = base[walls] * plate[walls][..., :3]
          window = plate[..., 3] * plain if _look['plating'] == 2 else 0.0
          plates = (plain, along @ _worldRows.T, down @ _worldRows.T, Read(_look['plates'][1], at, 0, 0) * 2.0 - 1.0)
      if _pass['ambient'][3] > 0 or os.environ.get('SCREEN_PREVIEW_WEAR') != '0':
        # The radiators' slats, the sheet's tile below the plain one, are kept clean: dirt would stop them working.
        clean = (uv[..., 0] >= 0) & (uv[..., 0] < 0.25) & (uv[..., 1] >= 0.25) & (uv[..., 1] < 0.5)
        own, _, cover = _plated()
        worn, focus, peak = Wear(own[_inside], cover[_inside], toEdge[_inside], ownGloss[_inside], plain[_inside], clean[_inside], np.array(_pass['materials'][4][:3]), base[_inside])
        base[_inside] = worn
        wearFocus[_inside], wearPeak[_inside] = focus, peak
  normal = _face
  normalTexel = Texel(2)
  side = (pa * _side[0] + pb * _side[1] + pc * _side[2]) / weights
  if normalTexel is not None:
    tangent = pa[..., None] * _along[0] + pb[..., None] * _along[1] + pc[..., None] * _along[2]
    tilt = normalTexel * 2.0 - 1.0
    tilt[..., :2] *= _look['materials'][_material]['scale']
    across = tangent - _face * np.sum(_face * tangent, axis=-1, keepdims=True)
    across = across / np.maximum(np.linalg.norm(across, axis=-1), 1e-9)[..., None]
    up = np.cross(_face, across) * np.where(side < 0, -1.0, 1.0)[..., None]
    mapped = across * tilt[..., :1] + up * tilt[..., 1:2] + _face * tilt[..., 2:3]
    mapped = mapped / np.maximum(np.linalg.norm(mapped, axis=-1), 1e-9)[..., None]
    normal = np.where((side != 0)[..., None], mapped, _face)
  if plates is not None:
    plain, along, down, lean = plates

    def Laid(_axis):
      laid = _axis - _face * np.sum(_face * _axis, axis=-1, keepdims=True)
      return laid / np.maximum(np.linalg.norm(laid, axis=-1), 1e-9)[..., None]

    turned = normal * lean[..., 2:3] + Laid(along) * lean[..., :1] + Laid(down) * lean[..., 1:2]
    normal = np.where(plain[..., None], turned / np.maximum(np.linalg.norm(turned, axis=-1), 1e-9)[..., None], normal)
  star = np.array(_pass['star'][:3])
  fill = np.array(_pass['fill'][:3])
  down = normal @ fill
  fillLinear, fillSquare = _pass['fill'][3], _pass['fillColor'][3]
  fillShare = np.clip(1 - fillLinear - fillSquare + fillLinear * down + fillSquare * down * down, 0, 1)
  starShare = np.where(_face @ star > 0, np.clip(normal @ star, 0, 1), 0.0) * _starSeen
  light = (np.array(_pass['ambient'][:3]) + np.array(_pass['starColor'][:3]) * starShare[..., None] +
           np.array(_pass['fillColor'][:3]) * fillShare[..., None])
  finish = None
  reflected = 0
  if _highlightWorld is not None and _material != 3:
    finish = SurfaceFinish(_material, base, normal, np.array(_pass['eye'][:3]), _highlightWorld)
    finish = (finish[0], finish[1] * wearFocus, finish[2] * wearPeak)
    ground = Smooth(-0.3, 0.8, finish[0] @ fill)
    reflected = np.array(_pass['starColor'][:3]) * (starShare * Highlight(finish, star))[..., None]
    reflected += np.array(_pass['fillColor'][:3]) * (fillShare * ground * finish[2])[..., None]
  if _lampLight is not None:
    lamps, shine = _lampLight(normal, finish)
    light = light + lamps
    reflected = reflected + shine
  color = base * light + reflected
  if _material <= 2 and baseTexel is not None:
    axis = np.array(_pass['clip']).reshape(4, 4)[3, :3]
    edge = 1 - np.clip(normal @ -axis, 0, 1)
    sheen = 0.10 if _material == 2 else 0.055
    color += np.array(_pass['fillColor'][:3]) * (fillShare * sheen * (1 + 3 * edge * edge))[..., None]
  if _material == 3:
    color = color + (_lampColor * (1.0 + (LAMP_FACE_LEVEL - 1.0) * _lamp * _lamp if _litRooms else 1.0) - color) * _lamp
  elif _material == 2:
    color = color + (_lampColor * GLASS_GLOW_SHARE * (LIT_GLASS_LEVEL if _litRooms else 1.0) - color) * _lamp
  emissionTexel = Texel(1)
  if emissionTexel is not None:
    color = color + emissionTexel * _look['materials'][_material]['emission'] * (_lamp * (EMISSION_LEVEL if _litRooms else 1.0))
  if plates is not None:
    color = color + _lampColor * (window * _lamp * (EMISSION_LEVEL if _litRooms else 1.0) * np.ones(_face.shape[:-1]))[..., None]
  return Shouldered(color) if _litRooms else color


def DrawMeshes(_image, _pass):
  # A pass of the mesh pipeline (ADR-072), drawn as MeshVS.hlsl and MeshPS.hlsl draw it: each part's triangles carried
  # by its rows, its normals by their inverse transpose, the back faces left out, the nearest face kept by a depth buffer
  # of the pass's own, and each pixel lit by the star, the fill from the body below, what reaches every face and the
  # part's lamps. The lamps' lights and their shadow maps (ADR-078) are left out unless SCREEN_PREVIEW_LIGHTS=1, which
  # draws them by LampLight above, each light's maps made here as the game makes them: slow, so it is asked for. Then the
  # parts of the glow material, as MeshGlowPS.hlsl draws them (C-21), the core's face and its plume among them (C-46):
  # both sides, behind the solids' depth and writing none, their light added. One sample a pixel, for speed; with
  # SCREEN_PREVIEW_MSAA=4, four, as the game draws the station (D453), as a 2 x 2 grid where the GPU takes its own
  # pattern, cleared to nothing and laid over the frame by their mean, as MeshResolvePS.hlsl does. Not a GPU capture.
  parts, positions, normals, materials, indices, uvs, tangents, looks, textures = StationTable(_pass.get('table', ''))
  width, height = _image.size
  frame = np.asarray(_image).astype(float) / 255.0
  # The pass lights in light and draws through the sRGB view (C-25): what is under it is decoded, and what it leaves
  # is encoded.
  frame[..., :3] = Decode(frame[..., :3])
  across = 2 if os.environ.get('SCREEN_PREVIEW_MSAA') == '4' else 1
  targetWidth, targetHeight = width * across, height * across
  pixels = frame.copy() if across == 1 else np.zeros((targetHeight, targetWidth, 4))
  depth = np.ones((targetHeight, targetWidth))
  clip = np.array(_pass['clip'], dtype=float).reshape(4, 4)
  star = np.array(_pass['star'][:3])
  fill = np.array(_pass['fill'][:3])
  starColor = np.array(_pass['starColor'][:3])
  fillColor = np.array(_pass['fillColor'][:3])
  # The ground's fill, as MeshPS.hlsl's: 1 - b - k + b c + k c^2 of a face looking straight down's (ADR-072).
  fillLinear = _pass['fill'][3]
  fillSquare = _pass['fillColor'][3]
  ambient = np.array(_pass['ambient'][:3])
  palette = np.array([m[:3] for m in _pass['materials']], dtype=float)
  lampColor = palette[3]
  litRooms = (len(_pass['star']) > 3 and _pass['star'][3] > 0) or os.environ.get('SCREEN_PREVIEW_LIT_ROOMS') != '0'
  glowing = 'glowColor' in _pass
  starMap, starView = StarShadowOf(_pass, parts, positions, materials, indices, lambda _part: (looks[_part]['low'], looks[_part]['high']))
  lamps = [LampOf(light) for light in _pass.get('lights', [])] if os.environ.get('SCREEN_PREVIEW_LIGHTS') == '1' else []
  lampShadowOf = LampShadows(_pass, lamps, parts, positions, materials, indices) if lamps else None
  for glowPass in (False, True):
    for part in _pass['parts']:
      _, first, count, base = parts[part['p']]
      if count == 0:
        continue
      corner = indices[first:first + count] + base
      if (materials[corner[0]] == GLOW) != glowPass:
        continue
      hot = part.get('f', 0) & MESH_INSTANCE_HOT
      plume = part.get('f', 0) & MESH_INSTANCE_PLUME
      if glowPass and not glowing and not hot and not plume:
        continue
      lamp = part['l']
      # The lights that light it (AssignMeshLights), those that give any light.
      partLamps = [lamps[index] for index in part.get('n', []) if lamps[index][2].any()] if lamps else []
      rows = np.array(part['w'], dtype=float).reshape(3, 4)
      # The part's images (ADR-079), each material its own; a part without any is drawn as before them.
      look = looks[part['p']]
      highlights = part.get('f', 0) & MESH_INSTANCE_HIGHLIGHTS
      textured = highlights or any(slot[0] >= 0 for material in look['materials'] for slot in material['slots'])
      world = positions[corner] @ rows[:, :3].T + rows[:, 3]
      seen = np.concatenate([world, np.ones((len(world), 1))], axis=1) @ clip.T
      carry = np.stack([np.cross(rows[1, :3], rows[2, :3]), np.cross(rows[2, :3], rows[0, :3]), np.cross(rows[0, :3], rows[1, :3])])
      normal = normals[corner] @ carry.T
      seen = seen.reshape(-1, 3, 4)
      normal = normal.reshape(-1, 3, 3)
      world = world.reshape(-1, 3, 3)
      local = positions[corner].reshape(-1, 3, 3)
      localNormal = normals[corner].reshape(-1, 3, 3)
      material = materials[corner].reshape(-1, 3)[:, 0]  # the first vertex's, as nointerpolation takes it
      if textured:
        uv = uvs[corner].reshape(-1, 3, 2)
        # MeshVS.hlsl: a tangent carried by the rows alone, and a mirror turning the bitangent's side.
        mirror = -1.0 if np.dot(rows[0, :3], np.cross(rows[1, :3], rows[2, :3])) < 0 else 1.0
        along = (tangents[corner, :3] @ rows[:, :3].T).reshape(-1, 3, 3)
        side = (tangents[corner, 3] * mirror).reshape(-1, 3)
      w = seen[..., 3]
      keep = np.all(w > 1e-6, axis=1)
      ndc = seen[..., :3] / np.where(w > 1e-6, w, 1.0)[..., None]
      area = (ndc[:, 1, 0] - ndc[:, 0, 0]) * (ndc[:, 2, 1] - ndc[:, 0, 1]) - (ndc[:, 2, 0] - ndc[:, 0, 0]) * (ndc[:, 1, 1] - ndc[:, 0, 1])
      if not glowPass:
        keep &= area > 0  # counter-clockwise is the front, and the back is not drawn
      sx = (ndc[..., 0] + 1) * 0.5 * targetWidth
      sy = (1 - ndc[..., 1]) * 0.5 * targetHeight
      for t in np.nonzero(keep)[0]:
        x0, x1 = max(0, int(math.floor(sx[t].min()))), min(targetWidth, int(math.ceil(sx[t].max())) + 1)
        y0, y1 = max(0, int(math.floor(sy[t].min()))), min(targetHeight, int(math.ceil(sy[t].max())) + 1)
        if x1 <= x0 or y1 <= y0:
          continue
        py, px = np.mgrid[y0:y1, x0:x1].astype(float) + 0.5
        ax, ay, bx, by, cx, cy = sx[t, 0], sy[t, 0], sx[t, 1], sy[t, 1], sx[t, 2], sy[t, 2]
        total = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if abs(total) < 1e-9:
          continue
        wa = ((bx - px) * (cy - py) - (cx - px) * (by - py)) / total
        wb = ((cx - px) * (ay - py) - (ax - px) * (cy - py)) / total
        wc = 1 - wa - wb
        inside = (wa >= 0) & (wb >= 0) & (wc >= 0)
        if not inside.any():
          continue
        z = wa * ndc[t, 0, 2] + wb * ndc[t, 1, 2] + wc * ndc[t, 2, 2]
        inside &= (z >= 0) & (z <= 1) & (z < depth[y0:y1, x0:x1])
        if not inside.any():
          continue
        # What is interpolated across the face as the rasterizer does: by its weights over w.
        pa, pb, pc = wa / w[t, 0], wb / w[t, 1], wc / w[t, 2]
        weights = pa + pb + pc
        n = (pa[..., None] * normal[t, 0] + pb[..., None] * normal[t, 1] + pc[..., None] * normal[t, 2])
        region = pixels[y0:y1, x0:x1]
        if hot or plume:
          # The point in the part's own frame, carried across the face as the rasterizer carries it.
          own = (pa[..., None] * local[t, 0] + pb[..., None] * local[t, 1] + pc[..., None] * local[t, 2]) / weights[..., None]
          if plume:
            light = PlumeSeen(own[inside], InPartsFrame(rows, np.array(_pass['eye'][:3], dtype=float))) * lamp
          else:
            light = GreyBody(CORE_KELVIN * lamp * FaceShare(own[inside][:, :2]))
          region[inside, :3] = np.clip(region[inside, :3] + starColor * light, 0, 1)
          continue
        if glowPass:
          at = pa[..., None] * world[t, 0] + pb[..., None] * world[t, 1] + pc[..., None] * world[t, 2]
          at = at / weights[..., None]
          light = GlowLight(_pass, at[inside], n[inside], np.stack([px[inside], py[inside]], axis=-1) / across)
          region[inside, :3] = np.clip(region[inside, :3] + Decode(light), 0, 1)
          continue
        n = n / np.maximum(np.linalg.norm(n, axis=-1), 1e-9)[..., None]
        m = int(min(material[t], 5))
        # The star's shadow (D321) on the face's pixels that look toward the star: their point in the world, their face's
        # own normal.
        starSeen = np.ones(n.shape[:2])
        facing = inside & (n @ star > 0)
        at = None
        if (starView is not None and facing.any()) or partLamps or highlights:
          at = (pa[..., None] * world[t, 0] + pb[..., None] * world[t, 1] + pc[..., None] * world[t, 2]) / weights[..., None]
        if starView is not None and facing.any():
          starSeen[facing] = StarVisibility(starMap, starView, at[facing], n[facing])

        def LampsOn(_normal, _finish, _at=at, _n=n, _inside=inside, _partLamps=partLamps):
          # The lamps' lights on the face's pixels, by a normal its map may have turned from the face's own.
          lit = np.zeros(_n.shape)
          shine = np.zeros_like(lit)
          finish = None if _finish is None else (_finish[0][_inside], np.broadcast_to(_finish[1], _finish[2].shape)[_inside], _finish[2][_inside])
          lit[_inside], shine[_inside] = LampLight(_partLamps, lampShadowOf, _at[_inside], _normal[_inside], _n[_inside], finish)
          return lit, shine

        def Plated(_t=t, _wa=wa, _wb=wb, _total=total, _corners=(ax, ay, bx, by, cx, cy), _pa=pa, _pb=pb, _pc=pc, _weights=weights):
          # The point and the normal in the part's own frame, and what a pixel covers of the part along each of its axes:
          # the point a pixel on and a pixel down, less the point here, as ddx and ddy take them (MeshPS.hlsl).
          def Own(_a, _b):
            qa, qb, qc = _a / w[_t, 0], _b / w[_t, 1], (1 - _a - _b) / w[_t, 2]
            return (qa[..., None] * local[_t, 0] + qb[..., None] * local[_t, 1] + qc[..., None] * local[_t, 2]) / (qa + qb + qc)[..., None]

          cornerAx, cornerAy, cornerBx, cornerBy, cornerCx, cornerCy = _corners
          own = Own(_wa, _wb)
          step = float(across)
          onward = Own(_wa + step * (cornerBy - cornerCy) / _total, _wb + step * (cornerCy - cornerAy) / _total)
          downward = Own(_wa + step * (cornerCx - cornerBx) / _total, _wb + step * (cornerAx - cornerCx) / _total)
          ownNormal = (_pa[..., None] * localNormal[_t, 0] + _pb[..., None] * localNormal[_t, 1] + _pc[..., None] * localNormal[_t, 2])
          return own, ownNormal / _weights[..., None], np.abs(onward - own) + np.abs(downward - own)

        if textured:
          color = TexturedColor(look, textures, m, n, inside, (pa, pb, pc, weights), uv[t], along[t], side[t], across, _pass, palette[m],
                                lampColor, lamp, palette[1], starSeen, litRooms, LampsOn if partLamps else None, Plated, at if highlights else None, rows[:, :3])
          region[inside, :3] = np.clip(color[inside], 0, 1)
          region[inside, 3] = 1.0
          depth[y0:y1, x0:x1] = np.where(inside, z, depth[y0:y1, x0:x1])
          continue
        down = n @ fill
        fillShare = np.clip(1 - fillLinear - fillSquare + fillLinear * down + fillSquare * down * down, 0, 1)
        light = ambient + starColor * (np.clip(n @ star, 0, 1) * starSeen)[..., None] + fillColor * fillShare[..., None]
        if partLamps:
          light = light + LampsOn(n, None)[0]
        color = palette[m] * light
        if m == 3:
          # A lamp that is off is a dark lens: the panel's colour, and its own by its lamps' share (MeshPS.hlsl).
          color = (palette[1] + (palette[m] - palette[1]) * lamp) * light
          color = color + (lampColor * (1.0 + (LAMP_FACE_LEVEL - 1.0) * lamp * lamp if litRooms else 1.0) - color) * lamp
        elif m == 2:
          color = color + (lampColor * GLASS_GLOW_SHARE * (LIT_GLASS_LEVEL if litRooms else 1.0) - color) * lamp
        if litRooms:
          color = Shouldered(color)
        region[inside, :3] = np.clip(color[inside], 0, 1)
        region[inside, 3] = 1.0
        depth[y0:y1, x0:x1] = np.where(inside, z, depth[y0:y1, x0:x1])
  if across > 1:
    # The resolve: the mean of each pixel's samples, laid over the frame by its own alpha, the glow's alpha nothing.
    mean = pixels.reshape(height, across, width, across, 4).mean(axis=(1, 3))
    frame[..., :3] = np.clip(mean[..., :3] + frame[..., :3] * (1 - mean[..., 3:4]), 0, 1)
    pixels = frame
  pixels = pixels.copy()
  pixels[..., :3] = Encode(pixels[..., :3])
  return Image.fromarray(np.clip(pixels * 255 + 0.5, 0, 255).astype(np.uint8), 'RGBA')


def DrawText(_draw, _item):
  left, top, right, _ = _item['b']
  em = _item['em']
  font, fallback = Fonts(em, bool(_item['bold']))
  color = Color(_item['c'], False)
  for index, line in enumerate([_item['t']] if _item.get('nowrap') else Wrap(_item['t'], font, max(1, right - left))):
    y = top + index * em * LINE_EMS + em * 0.1
    track = _item.get('track', 0) * em  # the room after each letter, as DirectWrite's character spacing
    width = font.getlength(line) + track * len(line)
    align = _item['al']
    x = left if align == 0 else (left + (right - left - width) / 2 if align == 1 else right - width)
    if track == 0 and all(ord(ch) in g_inter for ch in line):
      _draw.text((x, y), line, font=font, fill=color)
      continue
    for ch in line:
      face = font if ord(ch) in g_inter else fallback
      _draw.text((x, y), ch, font=face, fill=color)
      x += face.getlength(ch) + track


def Render(_in, _out):
  image = Draw(json.loads(Path(_in).read_text(encoding='utf-8'), strict=False))
  height = image.height
  strip = ImageDraw.Draw(image)
  font = ImageFont.truetype(str(REGULAR), max(12, int(height * 0.012)))
  strip.rectangle([0, height - int(height * 0.02), image.width, height], fill=(17, 27, 38, 255))
  strip.text((8, height - int(height * 0.019)), NOTICE, font=font, fill=(228, 235, 243, 255))
  image.convert('RGB').save(_out)


def Draw(dump, _withText=True, _until=None, _no3d=None):
  # The dump's draw list as an RGBA image; for MapMetrics.py, without its text when _withText is false,
  # and only its first _until items when that is given.
  width, height = int(dump['w']), int(dump['h'])
  # SCREEN_PREVIEW_NO_3D=1 leaves the 3D passes out, the bodies, the star and the station: the interface alone, to show
  # it unchanged by how they are lit (C-25).
  _no3d = os.environ.get('SCREEN_PREVIEW_NO_3D') == '1' if _no3d is None else _no3d
  image = Image.new('RGBA', (width, height), BACKGROUND)
  for item in dump['items'][:_until]:
    if 's' in item:
      values = item['s']
      margin = values[4] + 2 if values[6] == 1 else 2
      left = max(0, int(math.floor(min(values[0], values[2]) - margin)))
      top = max(0, int(math.floor(min(values[1], values[3]) - margin)))
      right = min(width, int(math.ceil(max(values[0], values[2]) + margin)))
      bottom = min(height, int(math.ceil(max(values[1], values[3]) + margin)))
      if right <= left or bottom <= top:
        continue
      if values[6] == 17:  # the backdrop: the whole rectangle, opaque, from the view basis
        basis = item.get('v', (1, 0, 0, 0, 1, 0, 0, 0, 1))
        sky = BackdropImage(right - left, bottom - top, left, top, (width, height), max(values[4], 1.0), values[5], basis, item['c'],
                            item.get('a', (0, 0)), values[7])
        image.paste(Image.fromarray(sky, 'RGBA'), (left, top))
        continue
      if _no3d and (values[6] in (13, 14, 15, 16, 19, 20)):
        continue  # the 3D layer off: the interface alone (C-25)
      if values[6] in (19, 20):  # a body seen from close above it, from its view basis (C-19), in light (C-25)
        rgb, alpha = NearSurfaceImage(right - left, bottom - top, left, top, (width, height), item['v'], item.get('a', (0, 0)), item['d'],
                                      int(round(values[4])), values[5], values[7], int(values[6]), item['c'])
        CompositeLinear(image, left, top, rgb, alpha)
        continue
      if values[6] in (13, 14, 15):  # a body's surface, or the star's photosphere, in light (C-25)
        x0, y0, x1, y1, radius, thickness, kind, padding = values
        corner = (int(math.floor(x0)), int(math.floor(y0)))
        size = max(1, int(math.ceil(x1 - x0)))
        # Only what falls on the frame: the disc's square from its corner, cut to it.
        inLeft, inTop = max(0, -corner[0]), max(0, -corner[1])
        inRight, inBottom = min(size, width - corner[0]), min(size, height - corner[1])
        if inRight <= inLeft or inBottom <= inTop:
          continue
        if kind == 15:
          star = np.asarray(PhotosphereImage(round(x1 - x0, 3), round(thickness, 4), tuple(item['c']))).astype(float) / 255.0
          star = star[inTop:inBottom, inLeft:inRight]
          rgb, alpha = Decode(star[..., :3]), star[..., 3]
        else:
          basis = tuple(round(v, 6) for v in item.get('v', (1, 0, 0, 0, 1, 0, 0, 0, 1)))
          window = None if (inLeft, inTop, inRight, inBottom) == (0, 0, size, size) else (inLeft, inTop, inRight - inLeft, inBottom - inTop)
          rgb, alpha = SurfaceImage(round(x1 - x0, 3), int(kind), round(thickness, 6), round(padding, 6), int(round(radius)), tuple(item['c']),
                                    basis, window)
        CompositeLinear(image, corner[0] + inLeft, corner[1] + inTop, rgb, alpha)
        continue
      if values[6] == 16:  # a corona, its light added to the light under it by the additive pipeline (C-25)
        x0, y0, x1, y1, disc = values[:5]
        light = CoronaLight(right - left, bottom - top, ((x0 + x1) / 2 - left, (y0 + y1) / 2 - top), max(disc, 1.0),
                            max((x1 - x0) / 2 / max(disc, 1.0), 1.01), values[7], values[5], item['c'])
        region = np.asarray(image.crop((left, top, right, bottom))).astype(float) / 255.0
        region[..., :3] = Encode(Decode(region[..., :3]) + Decode(light))
        image.paste(Image.fromarray(np.clip(region * 255 + 0.5, 0, 255).astype(np.uint8)), (left, top))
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
    elif 'g' in item:  # the ground on a slant (ADR-102), in light, by the ground's share of the pixel
      # SCREEN_PREVIEW_TERRAIN=0 is the game's --no-terrain.
      if not _no3d and os.environ.get('SCREEN_PREVIEW_TERRAIN', '1') != '0':
        ground = item['g']
        clip = (max(0, ground['clip'][0]), max(0, ground['clip'][1]), min(width, ground['clip'][2]), min(height, ground['clip'][3]))
        light, share = Slant.Terrain(ground).Ground()
        inLeft, inTop = clip[0] - ground['at'][0], clip[1] - ground['at'][1]
        seen = (slice(inTop, inTop + clip[3] - clip[1]), slice(inLeft, inLeft + clip[2] - clip[0]))
        CompositeLinear(image, clip[0], clip[1], light[seen], share[seen])
    elif 'm' in item:
      if not _no3d:
        image = DrawMeshes(image, item['m'])
    elif _withText:
      layer = Image.new('RGBA', (width, height), (0, 0, 0, 0))
      DrawText(ImageDraw.Draw(layer), item)
      image = Image.alpha_composite(image, layer)
  return image


if __name__ == '__main__':
  if len(sys.argv) != 3:
    print(__doc__, file=sys.stderr)
    sys.exit(2)
  Render(sys.argv[1], sys.argv[2])
