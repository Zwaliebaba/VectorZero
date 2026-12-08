"""Renders D200's mockups of a 3D system view: a perspective camera over the plane of Valen, at true
distances, with lit sphere impostors, orbit rings, a glowing star, a procedural nebula and starfield,
and compact tags. Owner-review material, not the game. See README.md.

usage: python3 Mockup.py OUT_DIR
"""

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

AU = 1.495978707e11
LIGHT_MINUTES_PER_AU = 8.316746
R_SUN_KM = 696000.0
INTER = Path('/usr/share/fonts/opentype/inter')

# Valen at day 2 08:26, 48,360 s into the run, as CommonLogic::MakeValen places it (metres). The raiders'
# base is not in the client's system; it is placed by D193's rule, 0.5 AU from Hollin, 90 degrees ahead.
HOLLIN = np.array([1.286542e12, 4.911681e8])
BODIES = [
  # name, position (m), true radius (km), palette, parent
  ('Hollin', HOLLIN, 78600.0, 'giant', None),
  ('Cradle', np.array([1.284831e12, -5.444989e8]), 1700.0, 'iceshell', 'Hollin'),
  ('Veil', np.array([1.284344e12, -4.744571e8]), 2500.0, 'rust', 'Hollin'),
  ('Marrow', np.array([1.376300e12, 3.286664e8]), 1200.0, 'ash', 'Hollin'),
  ("Raiders' base", HOLLIN + np.array([0.0, 0.5 * AU]), 250.0, 'ash', 'Hollin'),
  ('Tessaly Reach', np.array([6.492548e12, 2.186425e8]), 1250.0, 'ice', None),
]
RINGS = [  # centre, radius (m), strength
  (np.zeros(2), np.linalg.norm(HOLLIN), 1.0),
  (np.zeros(2), 6.492548e12, 1.0),
  (HOLLIN, 8.975872e10, 0.8),  # Marrow round Hollin
  (HOLLIN, 0.5 * AU, 0.5),     # the raiders' base round Hollin
  (HOLLIN, 2.0e9, 0.8),        # Cradle
  (HOLLIN, 2.4e9, 0.8),        # Veil
]
HOME = 'Cradle'

# The size rule proposed for D200: radius in mm = SIZE_AT_REFERENCE * (R / R_sun)^SIZE_EXPONENT *
# (REFERENCE_SCALE / scale)^ZOOM_EXPONENT, where scale is metres per millimetre at the focus.
SIZE_AT_REFERENCE_MM = 5.0
SIZE_EXPONENT = 0.42
ZOOM_EXPONENT = 1.0 / 3.0
REFERENCE_SCALE = 100.0 * AU / 508.0  # the desktop's full-system view: 100 AU across 508 mm
FINDABLE_MM = 0.6                     # below this a body is a point marker, not a sphere


def DrawnRadiusMillimeters(_radiusKm, _metersPerMm):
  return SIZE_AT_REFERENCE_MM * (_radiusKm / R_SUN_KM) ** SIZE_EXPONENT * (REFERENCE_SCALE / _metersPerMm) ** ZOOM_EXPONENT


# ── noise ───────────────────────────────────────────────────────────────────────────────────────

def Frac(_v):
  return _v - np.floor(_v)


def Hash(_p):
  p = Frac(_p * 0.1031)
  p = p + np.sum(p * (p[..., [1, 2, 0]] + 33.33), axis=-1)[..., None]
  return Frac((p[..., 0] + p[..., 1]) * p[..., 2])


def Noise(_p):
  cell = np.floor(_p)
  f = Frac(_p)
  w = f * f * (3 - 2 * f)
  def corner(_dx, _dy, _dz):
    return Hash(cell + np.array([_dx, _dy, _dz], dtype=float))
  mix = lambda _a, _b, _t: _a + (_b - _a) * _t
  x00 = mix(corner(0, 0, 0), corner(1, 0, 0), w[..., 0])
  x10 = mix(corner(0, 1, 0), corner(1, 1, 0), w[..., 0])
  x01 = mix(corner(0, 0, 1), corner(1, 0, 1), w[..., 0])
  x11 = mix(corner(0, 1, 1), corner(1, 1, 1), w[..., 0])
  return mix(mix(x00, x10, w[..., 1]), mix(x01, x11, w[..., 1]), w[..., 2])


def Fbm(_p, _octaves=5):
  total = np.zeros(_p.shape[:-1])
  weight = 0.5
  p = _p
  for _ in range(_octaves):
    total = total + Noise(p) * weight
    p = p * 2.03 + np.array([1.7, 9.2, 4.1])
    weight *= 0.5
  return total / (1 - 0.5 ** _octaves)


def Smooth(_a, _b, _x):
  t = np.clip((_x - _a) / (_b - _a), 0, 1)
  return t * t * (3 - 2 * t)


# ── camera ──────────────────────────────────────────────────────────────────────────────────────

class Camera:
  """A perspective camera looking at _focus on the plane, tilted _tiltDegrees from the plane's
  normal and turned _azimuthDegrees about it, so that the view is _widthMeters across at the focus."""

  def __init__(self, _focus, _widthMeters, _size, _pxPerMm, _tiltDegrees=55.0, _azimuthDegrees=0.0, _vfovDegrees=30.0):
    self.width, self.height = _size
    self.pxPerMm = _pxPerMm
    tilt = math.radians(_tiltDegrees)
    azimuth = math.radians(_azimuthDegrees)
    vfov = math.radians(_vfovDegrees)
    hfov = 2 * math.atan(math.tan(vfov / 2) * self.width / self.height)
    self.focal = (self.width / 2) / math.tan(hfov / 2)
    self.distance = (_widthMeters / 2) / math.tan(hfov / 2)
    back = np.array([math.sin(tilt) * -math.sin(azimuth), math.sin(tilt) * -math.cos(azimuth), math.cos(tilt)])
    self.focus = np.array([_focus[0], _focus[1], 0.0])
    self.position = self.focus + back * self.distance
    self.forward = -back
    self.right = np.cross(self.forward, np.array([0.0, 0.0, 1.0]))
    self.right /= np.linalg.norm(self.right)
    self.up = np.cross(self.right, self.forward)
    self.metersPerMm = _widthMeters / (self.width / _pxPerMm)

  def Project(self, _points):
    """Screen x, y and depth of world points (..., 3)."""
    v = _points - self.position
    x = v @ self.right
    y = v @ self.up
    z = v @ self.forward
    return self.width / 2 + x / z * self.focal, self.height / 2 - y / z * self.focal, z

  def PixelsFor(self, _worldRadius, _depth):
    return _worldRadius * self.focal / _depth

  def WorldRadiusFor(self, _millimeters):
    # A drawn size, set at the focus's depth, so that perspective scales nearer and farther bodies.
    return _millimeters * self.pxPerMm * self.distance / self.focal

  def ToCamera(self, _vector):
    return np.array([_vector @ self.right, _vector @ self.up, -(_vector @ self.forward)])


# ── drawing ─────────────────────────────────────────────────────────────────────────────────────

def Backdrop(_width, _height, _seed):
  rng = np.random.default_rng(_seed)
  scale = 4
  h, w = _height // scale + 1, _width // scale + 1
  y, x = np.mgrid[:h, :w].astype(float)
  p = np.stack([x / 90.0, y / 90.0, np.full_like(x, _seed * 0.37)], axis=-1)
  warp = np.stack([Fbm(p + 3.1, 4), Fbm(p + 7.7, 4), np.zeros_like(x)], axis=-1)
  cloud = Fbm(p * 1.3 + warp * 1.8, 5)
  dust = Fbm(p * 3.1 + 11.0, 4)
  a = Smooth(0.45, 0.85, cloud)
  b = Smooth(0.55, 0.9, Fbm(p * 0.8 + warp + 21.0, 4))
  rgb = np.array([0.020, 0.028, 0.050]) + a[..., None] * np.array([0.10, 0.05, 0.16]) + b[..., None] * np.array([0.02, 0.09, 0.12])
  rgb = rgb * (0.75 + 0.5 * dust[..., None])
  image = Image.fromarray(np.uint8(np.clip(rgb, 0, 1) * 255)).resize((_width, _height), Image.BICUBIC)
  canvas = np.asarray(image).astype(float) / 255
  count = int(_width * _height / 900)
  xs = rng.uniform(0, _width, count)
  ys = rng.uniform(0, _height, count)
  bright = rng.pareto(2.2, count) * 0.12 + 0.05
  tint = rng.choice([[1.0, 0.95, 0.85], [0.85, 0.9, 1.0], [1.0, 1.0, 1.0]], count)
  for x, y, b, t in zip(xs, ys, np.minimum(bright, 1.0), tint):
    ix, iy = int(x), int(y)
    if 0 <= ix < _width and 0 <= iy < _height:
      canvas[iy, ix] = np.minimum(1, canvas[iy, ix] + np.array(t) * b)
      if b > 0.5:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
          jx, jy = ix + dx, iy + dy
          if 0 <= jx < _width and 0 <= jy < _height:
            canvas[jy, jx] = np.minimum(1, canvas[jy, jx] + np.array(t) * b * 0.35)
  return canvas


def AddRings(_canvas, _camera):
  layer = Image.new('L', (_camera.width * 2, _camera.height * 2), 0)
  draw = ImageDraw.Draw(layer)
  for center, radius, strength in RINGS:
    angles = np.linspace(0, 2 * math.pi, 1441)
    points = np.stack([center[0] + radius * np.cos(angles), center[1] + radius * np.sin(angles), np.zeros_like(angles)], axis=-1)
    sx, sy, depth = _camera.Project(points)
    extent = max(np.ptp(sx[depth > 0]) if np.any(depth > 0) else 0, 1)
    # Adaptive: a ring too small to read, or so large it is a straight line across the view, fades.
    fade = Smooth(12, 40, extent) * (1 - Smooth(_camera.width * 12, _camera.width * 40, extent))
    if fade <= 0.01:
      continue
    value = int(255 * 0.30 * strength * fade)
    coords = [(float(x) * 2, float(y) * 2) for x, y, z in zip(sx, sy, depth) if z > 0 and -4000 < x < 8000 and -4000 < y < 8000]
    if len(coords) > 1:
      draw.line(coords, fill=value, width=2)
  ring = np.asarray(layer.resize((_camera.width, _camera.height), Image.LANCZOS)).astype(float) / 255
  _canvas += ring[..., None] * np.array([0.55, 0.70, 0.90])


def AddStar(_canvas, _camera):
  sx, sy, depth = _camera.Project(np.zeros((1, 3)))
  sx, sy, depth = float(sx[0]), float(sy[0]), float(depth[0])
  radiusMm = DrawnRadiusMillimeters(R_SUN_KM, _camera.metersPerMm)
  radius = _camera.PixelsFor(_camera.WorldRadiusFor(radiusMm), depth)
  h, w = _canvas.shape[:2]
  y, x = np.mgrid[:h, :w].astype(float)
  onScreen = depth > 0 and -radius < sx < w + radius and -radius < sy < h + radius
  if onScreen:
    d = np.hypot(x + 0.5 - sx, y + 0.5 - sy) / max(radius, 1)
    glow = 1.2 / (1 + ((np.maximum(d, 1) - 1) * 2.2) ** 2) + 0.35 / (1 + (d / 3.0) ** 2)
    glow = np.where(d < 1, 0, glow)
    _canvas += glow[..., None] * np.array([1.0, 0.72, 0.38]) * 0.65
    mu = np.sqrt(np.clip(1 - d * d, 0, 1))
    rim = 1 - mu
    shade = np.clip(1 - np.array([0.38, 0.47, 0.58]) * rim[..., None] - np.array([0.2, 0.23, 0.27]) * (rim ** 2)[..., None], 0, 1)
    hue = np.array([1.0, 0.97, 0.86]) + (np.array([1.0, 0.5, 0.14]) - np.array([1.0, 0.97, 0.86])) * (rim ** 1.1)[..., None]
    grain = 0.92 + 0.12 * Noise(np.stack([x / max(radius, 1) * 9, y / max(radius, 1) * 9, np.full_like(x, 3.0)], axis=-1))
    disc = np.clip(hue * shade * grain[..., None], 0, 1)
    coverage = np.clip(0.5 - (d - 1) * radius, 0, 1)[..., None]
    _canvas[:] = _canvas * (1 - coverage) + disc * coverage
  else:
    # Off the view the star is still findable: its light rises from the edge it lies beyond.
    cx, cy = w / 2, h / 2
    dx, dy = sx - cx, sy - cy
    if depth < 0:  # behind the camera, the projection turns the direction round
      dx, dy = -dx, -dy
    factor = 1 / max(abs(dx) / (w / 2), abs(dy) / (h / 2))
    ex, ey = cx + dx * factor, cy + dy * factor
    d = np.hypot(x - ex, y - ey) / (min(w, h) * 0.35)
    _canvas += (0.22 / (1 + (d * 2.2) ** 2))[..., None] * np.array([1.0, 0.72, 0.38])
  return sx, sy, radius, onScreen, depth


def Palette(_name, _n, _seed):
  # Simplified versions of PlanetPS.hlsl's palettes (D194, D196), on the world normal.
  q = _n * 2.1 + _seed
  height = Fbm(q, 4)
  detail = Noise(_n * 30 + _seed)
  if _name == 'giant':
    lat = _n[..., 2] + (Fbm(np.stack([_n[..., 0] * 3, _n[..., 1] * 3, _n[..., 2] * 9], axis=-1) + _seed, 3) - 0.5) * 0.10
    bands = np.sin(lat * 23 + 1.3) * 0.6 + np.sin(lat * 9 + 0.4) * 0.4
    s = np.array([0.92, 0.86, 0.72]) + (np.array([0.76, 0.58, 0.40]) - np.array([0.92, 0.86, 0.72])) * Smooth(-0.35, 0.35, bands)[..., None]
    s = s + (np.array([0.50, 0.34, 0.22]) - s) * (Smooth(0.55, 0.95, bands) * 0.7)[..., None]
    return s * (0.9 + detail[..., None] * 0.2)
  if _name == 'iceshell':
    s = np.array([0.82, 0.82, 0.80]) + np.array([0.13, 0.13, 0.13]) * Smooth(0.35, 0.7, height)[..., None]
    crack = 1 - Smooth(0.003, 0.02, np.abs(Fbm(q * 1.3 + 4, 3) - 0.5))
    return s + (np.array([0.55, 0.32, 0.20]) - s) * (crack * 0.85)[..., None]
  if _name == 'rust':
    s = np.array([0.22, 0.09, 0.05]) + (np.array([0.70, 0.40, 0.20]) - np.array([0.22, 0.09, 0.05])) * Smooth(0.3, 0.72, height)[..., None]
    return s * (0.85 + detail[..., None] * 0.3)
  if _name == 'ice':
    s = np.array([0.62, 0.74, 0.84]) + (np.array([0.92, 0.95, 0.98]) - np.array([0.62, 0.74, 0.84])) * height[..., None]
    return s
  s = np.array([0.20, 0.20, 0.22]) + (np.array([0.58, 0.56, 0.54]) - np.array([0.20, 0.20, 0.22])) * Smooth(0.35, 0.7, height)[..., None]
  return s * (0.85 + detail[..., None] * 0.3)


def DrawSphere(_canvas, _camera, _sx, _sy, _radius, _palette, _worldPos, _seed):
  h, w = _canvas.shape[:2]
  r = max(_radius, 0.5)
  left, right = int(max(0, math.floor(_sx - r - 2))), int(min(w, math.ceil(_sx + r + 2)))
  top, bottom = int(max(0, math.floor(_sy - r - 2))), int(min(h, math.ceil(_sy + r + 2)))
  if right <= left or bottom <= top:
    return
  y, x = np.mgrid[top:bottom, left:right].astype(float)
  ox = (x + 0.5 - _sx) / r
  oy = -(y + 0.5 - _sy) / r
  across = ox * ox + oy * oy
  nz = np.sqrt(np.clip(1 - across, 0, 1))
  nWorld = ox[..., None] * _camera.right + oy[..., None] * _camera.up + nz[..., None] * (-_camera.forward)
  light = -_worldPos / np.linalg.norm(_worldPos)  # toward the star at the origin (D190's rule)
  facing = nWorld @ light
  daylight = Smooth(-0.12, 0.35, facing)
  surface = Palette(_palette, nWorld, _seed)
  rgb = np.clip(surface * (0.03 + daylight[..., None] * 1.0), 0, 1)
  coverage = np.clip(0.5 - (np.sqrt(across) - 1) * r, 0, 1)[..., None]
  region = _canvas[top:bottom, left:right]
  _canvas[top:bottom, left:right] = region * (1 - coverage) + rgb * coverage


def Distance(_meters):
  # Distance and light time, as the map's labels read them: AU and minutes or hours far, km and seconds near.
  au = _meters / AU
  if au < 0.05:
    return f'{_meters / 1e9:.1f} M km · {_meters / 2.998e8:.1f} s light'
  minutes = au * LIGHT_MINUTES_PER_AU
  light = f'{minutes:.0f} min' if minutes < 60 else f'{int(minutes // 60)} h {int(round(minutes % 60)):02d} min'
  return f'{au:.2f} AU · {light} light'


def Font(_px, _bold=False):
  return ImageFont.truetype(str(INTER / ('Inter-SemiBold.otf' if _bold else 'Inter-Regular.otf')), int(round(_px)))


def Render(_name, _camera, _title, _out, _hud=True):
  canvas = Backdrop(_camera.width, _camera.height, 7)
  AddRings(canvas, _camera)
  starX, starY, starRadius, starShown, starDepth = AddStar(canvas, _camera)

  # Bodies: sizes by the rule, then grouped when a smaller one would sit on a bigger one's disc.
  drawn = []
  for name, pos, km, palette, parent in BODIES:
    world = np.array([pos[0], pos[1], 0.0])
    sx, sy, depth = _camera.Project(world[None, :])
    sx, sy, depth = float(sx[0]), float(sy[0]), float(depth[0])
    mm = DrawnRadiusMillimeters(km, _camera.metersPerMm)
    radius = _camera.PixelsFor(_camera.WorldRadiusFor(mm), depth)
    drawn.append({'name': name, 'x': sx, 'y': sy, 'depth': depth, 'r': radius, 'mm': mm, 'palette': palette, 'parent': parent,
                  'world': world, 'km': km})
  byName = {item['name']: item for item in drawn}
  for item in drawn:
    parent = byName.get(item['parent'])
    item['hidden'] = False
    if parent is not None and math.hypot(item['x'] - parent['x'], item['y'] - parent['y']) < parent['r'] + item['r'] + 3:
      item['hidden'] = True
      parent['moonsHidden'] = parent.get('moonsHidden', 0) + 1
  for index, item in enumerate(sorted(drawn, key=lambda _i: -_i['depth'])):
    if item['hidden'] or not (-50 < item['x'] < _camera.width + 50 and -50 < item['y'] < _camera.height + 50):
      continue
    findable = FINDABLE_MM * _camera.pxPerMm
    if item['r'] >= findable:
      DrawSphere(canvas, _camera, item['x'], item['y'], item['r'], item['palette'], item['world'], 3.0 + index)
    else:
      item['point'] = True

  image = Image.fromarray(np.uint8(np.clip(canvas, 0, 1) * 255)).convert('RGBA')
  overlay = Image.new('RGBA', image.size, (0, 0, 0, 0))
  draw = ImageDraw.Draw(overlay)
  mm = _camera.pxPerMm
  for item in drawn:
    if item.get('point') and not item['hidden']:
      rr = FINDABLE_MM * mm
      color = (226, 120, 110, 230) if item['name'].startswith('Raiders') else (200, 215, 235, 230)
      draw.ellipse([item['x'] - rr, item['y'] - rr, item['x'] + rr, item['y'] + rr], fill=color)
      draw.ellipse([item['x'] - rr * 2.6, item['y'] - rr * 2.6, item['x'] + rr * 2.6, item['y'] + rr * 2.6], outline=color[:3] + (110,), width=1)

  # Compact tags: a name, and a second line with distance and light from home, placed greedily.
  nameFont = Font(2.9 * mm, True)
  lineFont = Font(2.3 * mm)
  home = byName[HOME]
  placed = [(0, 0, 60 * mm, 10 * mm)] if _hud else []  # the title
  candidates = []
  if starShown:
    candidates.append((0, 'VALEN', 'star', starX, starY, starRadius))
  for item in drawn:
    if item['hidden'] or not (0 < item['x'] < _camera.width and 0 < item['y'] < _camera.height):
      continue
    name = item['name'].upper()
    if item.get('moonsHidden'):
      name += f"  · {item['moonsHidden']} moons"
    if item['name'] == HOME:
      line = 'home base · live'
    elif item['name'] == byName[HOME]['parent']:
      line = 'home group · ' + Distance(np.linalg.norm(item['world'][:2])) + ' from Valen'
    else:
      line = Distance(np.linalg.norm(item['world'][:2] - home['world'][:2]))
    priority = 1 if item['parent'] is None else 2
    candidates.append((priority, name, line, item['x'], item['y'], max(item['r'], FINDABLE_MM * mm * 2.6)))
  if not starShown:
    w, h = _camera.width, _camera.height
    dx, dy = starX - w / 2, starY - h / 2
    if starDepth < 0:
      dx, dy = -dx, -dy
    factor = 1 / max(abs(dx) / (w / 2 - 6 * mm), abs(dy) / (h / 2 - 6 * mm))
    ex, ey = w / 2 + dx * factor, h / 2 + dy * factor
    au = np.linalg.norm(home['world'][:2]) / AU
    text = f'VALEN  {au:.1f} AU'
    tw = draw.textlength(text, font=lineFont)
    tx, ty = min(max(ex - tw / 2, 4), w - tw - 4), min(max(ey - 1.2 * mm, 4), h - 4 * mm)
    draw.text((tx, ty), text, font=lineFont, fill=(255, 214, 150, 255))
    placed.append((tx - mm, ty - mm, tx + tw + mm, ty + 3.5 * mm))

  for priority, name, line, x, y, r in sorted(candidates, key=lambda _c: _c[0]):
    nw = draw.textlength(name, font=nameFont)
    lw = draw.textlength(line, font=lineFont) if line != 'star' else 0
    width = max(nw, lw) + 1.6 * mm
    height = 2.9 * mm * 1.25 + (2.3 * mm * 1.25 if line != 'star' else 0)
    gap = 1.4 * mm
    options = [(x + r + gap, y - height / 2), (x - r - gap - width, y - height / 2), (x - width / 2, y - r - gap - height),
               (x - width / 2, y + r + gap)]
    for left, top in options:
      rect = (left, top, left + width, top + height)
      inside = rect[0] > 2 and rect[1] > 2 and rect[2] < _camera.width - 2 and rect[3] < _camera.height - 2
      clear = all(rect[2] < o[0] or rect[0] > o[2] or rect[3] < o[1] or rect[1] > o[3] for o in placed)
      if inside and clear:
        placed.append(rect)
        draw.rectangle([rect[0], rect[1], rect[0] + 0.35 * mm, rect[3]], fill=(214, 170, 92, 230))
        draw.text((rect[0] + 1.0 * mm, rect[1]), name, font=nameFont, fill=(236, 240, 246, 255))
        if line != 'star':
          draw.text((rect[0] + 1.0 * mm, rect[1] + 2.9 * mm * 1.2), line, font=lineFont, fill=(160, 176, 196, 255))
        break

  if _hud:
    draw.text((3 * mm, 2.5 * mm), _title, font=Font(3.2 * mm, True), fill=(236, 240, 246, 255))
    draw.text((3 * mm, 2.5 * mm + 4.4 * mm), 'Day 2 · 08:26', font=Font(2.5 * mm), fill=(160, 176, 196, 255))
    note = 'D200 mockup, from the real layout. Not a game capture.'
    draw.text((3 * mm, _camera.height - 4 * mm), note, font=Font(2.1 * mm), fill=(140, 150, 165, 255))
  Image.alpha_composite(image, overlay).convert('RGB').save(_out)
  return drawn, starRadius


def main():
  out = Path(sys.argv[1] if len(sys.argv) > 1 else '.')
  out.mkdir(parents=True, exist_ok=True)
  desktop = ((1920, 1080), 1920 / 508.0)  # 96 dpi
  phone = ((780, 1688), 780 / 70.0)       # 70 mm wide, as ScreenPreview's phone
  views = [
    ('1-full-system-desktop', Camera(np.array([0.0, -4.0 * AU]), 118 * AU, *desktop), 'VALEN · full system'),
    ('2-mid-hollin-desktop', Camera(HOLLIN, 1.9 * AU, *desktop, _azimuthDegrees=-20), 'HOLLIN · with Marrow'),
    ('3-hollin-group-desktop', Camera(HOLLIN + np.array([-0.6e9, 0.0]), 7.0e9, *desktop, _azimuthDegrees=-20), 'HOLLIN · group'),
    ('4-hollin-group-phone', Camera(HOLLIN + np.array([-1.2e9, 0.0]), 3.0e9, *phone, _tiltDegrees=45, _azimuthDegrees=98),
     'HOLLIN · group'),
  ]
  for name, camera, title in views:
    drawn, starRadius = Render(name, camera, title, out / f'{name}.png')
    sizes = ', '.join(f"{item['name']} {item['mm']:.2f}" for item in drawn)
    print(f'{name}: {camera.metersPerMm:.3e} m/mm; star {DrawnRadiusMillimeters(R_SUN_KM, camera.metersPerMm):.2f} mm; {sizes}')


if __name__ == '__main__':
  main()
