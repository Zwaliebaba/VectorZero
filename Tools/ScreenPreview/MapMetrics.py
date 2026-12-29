"""Measures the system map's art against Game/System-Map.md 2.19's checklist on Driver dumps (ADR-052).

The figures come from the draw list and from Render.py's own drawing of it, which mirrors the shaders:
they say what the shaders are written to draw, not what a GPU drew. AC-7, AC-8, AC-17's sweep, AC-19
and AC-20 are checked elsewhere (the hardware run, SystemSceneTests, SystemScreenTests); the owner judges
the side-by-side captures. A development tool under Tools/ (AGENTS.md R14).

usage: python3 MapMetrics.py [--keep DIR]            dump the nine map shots and measure them
       python3 MapMetrics.py dump.json [dump.json ...] measure dumps already made
Exits non-zero when a check fails.
"""

import argparse
import concurrent.futures
import json
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import Build  # noqa: E402
import Render  # noqa: E402
import Shoot  # noqa: E402

SHOTS = [f'{device}-map-{pose}' for device in 'dtp' for pose in ('first', 'mid', 'widest')]

# NeuronClient::DEFAULT_THEME and the overlay's figures in SystemView.cpp.
TEXT = np.array([0.863, 0.898, 0.929])
MUTED_TEXT = np.array([0.639, 0.706, 0.765])
BACKGROUND = np.array([0.047, 0.078, 0.118])
POINT_RING_ALPHA = 0.45
FINDABLE_MILLIMETERS = 0.6
CLOUD_LIGHT = 2 / 255
GAS_GIANT, RUST, ICE_SHELL = 4, 1, 0  # SurfacePalette


def Luma(_rgb):
  # Rec. 709 weights on the encoded values, as 2.19's figures were taken.
  return _rgb[..., 0] * 0.2126 + _rgb[..., 1] * 0.7152 + _rgb[..., 2] * 0.0722


def Relative(_rgb):
  # WCAG 2 relative luminance, for contrast.
  linear = np.where(_rgb <= 0.04045, _rgb / 12.92, ((_rgb + 0.055) / 1.055) ** 2.4)
  return Luma(linear)


def Lab(_rgb):
  linear = np.where(_rgb <= 0.04045, _rgb / 12.92, ((_rgb + 0.055) / 1.055) ** 2.4)
  xyz = linear @ np.array([[0.4124, 0.2126, 0.0193], [0.3576, 0.7152, 0.1192], [0.1805, 0.0722, 0.9505]])
  xyz = xyz / np.array([0.9505, 1.0, 1.089])
  f = np.where(xyz > 0.008856, np.cbrt(xyz), 7.787 * xyz + 16 / 116)
  return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], axis=-1)


def Seed(_name):
  # GameApp::SurfaceFor's seed: FNV-1a over the name's characters.
  value = 2166136261
  for character in _name:
    value = ((value ^ ord(character)) * 16777619) % 2**32
  return value % 4096


def Peaks(_values, _floor):
  height, width = _values.shape
  padded = np.pad(_values, 1)
  around = np.stack([padded[1 + a:1 + a + height, 1 + b:1 + b + width] for a in (-1, 0, 1) for b in (-1, 0, 1)])
  return (_values >= around.max(0)) & (_values > _floor)


class Shot:
  def __init__(self, _path):
    self.name = Path(_path).stem
    self.dump = json.loads(Path(_path).read_text(encoding='utf-8'), strict=False)
    self.ppm = self.dump['pixelsPerMillimeter']
    shapes = [item for item in self.dump['items'] if 's' in item]
    self.texts = [item for item in self.dump['items'] if 't' in item]
    # A tag's words are the ones drawn on a halo: the same words, in the ground's colour, round their box.
    halos = [item for item in self.texts if np.allclose(item['c'][:3], BACKGROUND, atol=0.01)]
    near = lambda _a, _b: _a['t'] == _b['t'] and max(abs(p - q) for p, q in zip(_a['b'], _b['b'])) <= self.ppm * 0.5
    self.tags = [item for item in self.texts if not np.allclose(item['c'][:3], BACKGROUND, atol=0.01) and
                 any(near(item, halo) for halo in halos)]
    self.sky = next(item for item in shapes if item['s'][6] == 17)
    x0, y0, x1, y1 = self.sky['s'][:4]
    self.map = (int(math.floor(x0)), int(math.floor(y0)), int(math.ceil(x1)), int(math.ceil(y1)))
    self.surfaces = [item for item in shapes if item['s'][6] in (13, 14)]
    self.photosphere = next((item for item in shapes if item['s'][6] == 15), None)
    self.corona = next((item for item in shapes if item['s'][6] == 16), None)
    self.circles = [item for item in shapes if item['s'][6] == 0 and item['s'][5] == 0 and self.Inside(item) and
                    abs((item['s'][2] - item['s'][0]) * 0.5 - item['s'][4]) < 0.01 and item['s'][4] > 0]
    self.names = {}
    for item in self.texts:
      words = item['t'].split(' · ')[0].strip()
      if words.isupper():
        self.names[Seed(words.title())] = words.title()
    self.results = []

  def Inside(self, _item):
    x0, y0, x1, y1 = _item['s'][:4]
    return self.map[0] <= (x0 + x1) / 2 <= self.map[2] and self.map[1] <= (y0 + y1) / 2 <= self.map[3]

  def Check(self, _ac, _ok, _words):
    self.results.append((_ac, _ok, _words))

  def Surface(self, _palette):
    for item in self.surfaces:
      packed = int(round(item['s'][4]))
      if packed // 4096 == _palette and item['c'][3] > 0.99:
        return item
    return None

  def SurfacePixels(self, _item):
    # The disc alone, as the planets pipeline draws it, and its lit half.
    x0, y0, x1, y1, packed, right, kind, up = _item['s']
    diameter = round(x1 - x0, 3)
    rgb, alpha = Render.SurfaceImage(diameter, int(kind), round(right, 6), round(up, 6), int(round(packed)),
                                     tuple(_item['c']),
                                     tuple(round(v, 6) for v in _item.get('v', (1, 0, 0, 0, 1, 0, 0, 0, 1))))
    # The surface is lit in light and written through the sRGB view (C-25): its pixels as the screen shows them.
    rgba = np.dstack([Render.Encode(rgb), alpha])
    size = rgba.shape[0]
    y, x = np.mgrid[:size, :size].astype(float)
    x = (x + 0.5 - diameter / 2) / (diameter / 2)
    y = -(y + 0.5 - diameter / 2) / (diameter / 2)
    across = x * x + y * y
    z = np.sqrt(np.clip(1 - across, 0, 1))
    toward = math.sqrt(max(0, 1 - right * right - up * up)) * (1 if kind == 13 else -1)
    lit = (x * right + y * up + z * toward > 0.2) & (across < 0.97) & (rgba[..., 3] > 0.99)
    return rgba[..., :3], lit, np.sqrt(across)


def WholeSky():
  # The sky in every direction, evenly over the sphere (AC-4, D441): one band, both gases, and dark sky for the most part.
  count = 100_000
  index = np.arange(count) + 0.5
  up = 1 - 2 * index / count
  turn = index * math.pi * (3 - math.sqrt(5))
  ring = np.sqrt(1 - up * up)
  sky = Render.BackdropNebula(np.stack([ring * np.cos(turn), up, ring * np.sin(turn)], axis=-1))
  light = {part: float((Luma(sky[part]) > CLOUD_LIGHT).mean()) for part in ('starlight', 'rose', 'blue')}
  cover = float((Luma(sky['nebula'] - Render.BACKDROP_SKY) > CLOUD_LIGHT).mean())
  top = float(np.percentile(Luma(sky['nebula']), 98) * 255)
  passed = 0.15 <= cover <= 0.45 and light['starlight'] >= 0.10 and light['rose'] >= 0.005 and light['blue'] >= 0.01 and top <= 40
  print(f"{'pass' if passed else 'FAIL'}  the whole sky  AC-4    clouds on {cover:.0%} (15-45%), starlight on {light['starlight']:.0%}, "
        f"rose on {light['rose']:.1%}, blue on {light['blue']:.1%}, {top:.1f}/255 at the 98th percentile")
  return passed


def Backdrop(_shot, _results):
  x0, y0, x1, y1 = _shot.map
  values = _shot.sky['s']
  layers = Render.BackdropLayers(x1 - x0, y1 - y0, x0, y0, (_shot.dump['w'], _shot.dump['h']), max(values[4], 1.0),
                                 values[5],
                                 np.array(_shot.sky['v'], dtype=float).reshape(3, 3))
  # As drawn: the map dims its sky by a tint, as BackdropPS.hlsl does.
  tint = np.array(_shot.sky['c'][:3], dtype=float)
  layers = {**layers, 'stars': layers['stars'] * tint, 'nebula': layers['nebula'] * tint}
  stars = Luma(layers['stars'])
  nebula = Luma(np.clip(layers['nebula'], 0, 1))
  hundred = stars.size / _shot.ppm**2 / 100
  bright = Peaks(stars, 0.12).sum() / hundred
  ring = Luma(TEXT) * POINT_RING_ALPHA + float(np.median(nebula)) * (1 - POINT_RING_ALPHA)
  _shot.Check('AC-1', bright >= 0.4 or _shot.name[0] != 'd',
              f'{bright:.2f} bright stars per 100 mm² (at least 0.4 on the desktop)')
  # As many as the approved mockup, whose desktop sky holds 2.6 per 100 mm² (D226).
  seen = Peaks(stars, 0.03).sum() / hundred
  _shot.Check('AC-1', seen >= 2.0 or _shot.name[0] != 'd',
              f'{seen:.2f} stars per 100 mm² (at least 2.0 on the desktop)')
  _shot.Check('AC-1', stars.max() <= ring / 2, f'brightest star {stars.max():.3f}, half a point ring {ring / 2:.3f}')
  arm = values[5] * 0.5  # BackdropPS.hlsl: half a cell
  crosses, longest = 0, 0.0
  for y, x in np.argwhere(Peaks(stars, 0.12)):
    reach = int(round(arm * 0.5))
    if x + reach < stars.shape[1] and stars[y, x + reach] > 0.2 * stars[y, x]:
      crosses += 1
      # The arm ends where it goes dark, or where the light rises again into a neighbour's.
      row = stars[y, x:x + int(arm * 2)]
      end = (row < 0.01 * stars[y, x]) | np.concatenate([[False], row[1:] > row[:-1] * 1.001])
      longest = max(longest, float(np.argmax(end) if end.any() else len(row)))
  enough = crosses >= 3 or not _shot.name.endswith('widest') or _shot.name[0] != 'd'
  _shot.Check('AC-3', enough and longest <= 1.5 * _shot.ppm,
              f'{crosses} crosses, the longest arm {longest / _shot.ppm:.2f} mm')
  # The map stays a quiet ground (D441): the nebula's light passes 2/255 over the dark on no more than this share of it.
  light = Luma(layers['nebula'] - Render.BACKDROP_SKY)
  cover = float((light > CLOUD_LIGHT).mean())
  _shot.Check('AC-4', cover <= 0.65, f'clouds on {cover:.0%} (at most 65%)')
  cells = Render.NEBULA_SCALE * 1.6 * (x1 - x0) / max(values[4], 1.0)
  _shot.Check('AC-5', cells >= 4 or _shot.name[0] != 'd', f'{cells:.1f} nebula cells across the map')
  mean = float(Luma(np.clip(layers['nebula'] + layers['stars'], 0, 1)).mean() * 255)
  _shot.Check('AC-6', mean <= 25, f'backdrop mean {mean:.1f}/255')
  # And its clouds no brighter nor more saturated than the mockup's: mockup 1's sky has its luminance's
  # 98th percentile at 24.7/255 and its chroma's 90th at 24.0/255 (D226).
  cloud = np.clip(layers['nebula'], 0, 1)
  top = float(np.percentile(Luma(cloud), 98) * 255)
  chroma = float(np.percentile(cloud.max(-1) - cloud.min(-1), 90) * 255)
  _shot.Check('AC-6', top <= 28 and chroma <= 27, f'clouds at {top:.1f}/255 (98th), chroma {chroma:.1f}/255 (90th)')
  # And the empty sky between them near black and smooth (D364): no mottle where no cloud lies.
  empty = nebula[light < CLOUD_LIGHT / 4] * 255
  dark = float(np.median(empty)) if empty.size else 0.0
  spread = float(empty.std()) if empty.size else 0.0
  _shot.Check('AC-6', empty.size > 0 and dark <= 4 and spread <= 0.5,
              f'empty sky on {empty.size / nebula.size:.0%}, at {dark:.1f}/255 (median), varying by {spread:.2f}/255')
  _results[_shot.name] = bright


def Bodies(_shot):
  # The world is the first of AC-19's layers: everything drawn before the first ring or the first words.
  items = _shot.dump['items']
  inMap = lambda _item: _shot.map[0] <= _item['b'][0] < _shot.map[2] and _shot.map[1] <= _item['b'][1] < _shot.map[3]
  first = next((index for index, item in enumerate(items) if ('s' in item and item['s'][6] == 18) or
                ('t' in item and inMap(item))), len(items))
  alone = np.asarray(Render.Draw(_shot.dump, False, first)).astype(float)[..., :3] / 255
  world = np.asarray(Render.Draw(_shot.dump, False)).astype(float)[..., :3] / 255
  whole = np.asarray(Render.Draw(_shot.dump, True)).astype(float)[..., :3] / 255
  height, width = world.shape[:2]
  y, x = np.mgrid[:height, :width].astype(float)
  luma = Luma(alone)
  # AC-9: every drawn disc against its sky ring at 1.5 to 3 radii, the ring being sky: no other body
  # in it, and nothing outside the map.
  x0, y0, x1, y1 = _shot.map
  sky = (x >= x0) & (x < x1) & (y >= y0) & (y < y1)
  for item in _shot.surfaces:
    ox0, oy0, ox1, oy1 = item['s'][:4]
    sky &= np.hypot(x - (ox0 + ox1) / 2, y - (oy0 + oy1) / 2) > (ox1 - ox0) / 2 * 1.2
  for item in _shot.surfaces:
    x0, y0, x1, y1 = item['s'][:4]
    radius = (x1 - x0) / 2
    if radius < 3 or item['c'][3] < 0.99:
      continue
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    apart = np.hypot(x - cx, y - cy)
    disc = luma[apart < radius * 0.9]
    ring = luma[(apart > radius * 1.5) & (apart < radius * 3) & sky]
    if disc.size and ring.size:
      name = _shot.names.get(int(round(item['s'][4])) % 4096, f'palette {int(round(item["s"][4])) // 4096}')
      ratio = disc.mean() / max(ring.mean(), 1e-6)
      _shot.Check('AC-9', ratio >= 1.3, f'{name} {ratio:.2f}x its sky')
  # AC-10: at the widest, the star's photosphere is the brightest thing drawn.
  if _shot.name.endswith('widest') and _shot.photosphere is not None:
    x0, y0, x1, y1 = _shot.photosphere['s'][:4]
    apart = np.hypot(x - (x0 + x1) / 2, y - (y0 + y1) / 2)
    reach = (_shot.corona['s'][2] - _shot.corona['s'][0]) / 2 if _shot.corona else (x1 - x0) / 2
    inside = Luma(whole)[apart < max((x1 - x0) / 2, 1.0)]
    outside = Luma(whole)[(apart > reach) & (y < height * 0.98)]
    peak = inside.max() if inside.size else 0.0
    _shot.Check('AC-10', peak > outside.max(), f'Valen {peak:.3f}, everything else {outside.max():.3f}')
  # AC-11: tag words against the 95th percentile of the sky within 5 px of their box.
  worst = None
  for item in _shot.tags:
    color = np.array(item['c'][:3])
    if item['c'][3] < 0.99:
      continue
    bx0, by0, bx1, by1 = item['b']
    if not (_shot.map[0] <= bx0 and bx1 <= _shot.map[2] and _shot.map[1] <= by0 and by1 <= _shot.map[3]):
      continue
    band = world[max(0, int(by0) - 5):int(by1) + 5, max(0, int(bx0) - 5):int(bx1) + 5]
    ground = float(np.percentile(Relative(band), 95))
    ratio = (float(Relative(color)) + 0.05) / (ground + 0.05)
    if worst is None or ratio < worst[0]:
      worst = (ratio, item['t'])
  if worst is not None:
    _shot.Check('AC-11', worst[0] >= 4.5, f'the weakest tag "{worst[1]}" at {worst[0]:.1f}:1 without its halo')
  # AC-12: the star is in the view, or its words are.
  valen = _shot.photosphere is not None and _shot.Inside(_shot.photosphere)
  words = any(item['t'].startswith('VALEN') for item in _shot.texts)
  _shot.Check('AC-12', valen or words,
              'Valen in the view' if valen else 'Valen\'s words at the edge' if words else 'Valen lost')


def Surfaces(_shot):
  hollin = _shot.Surface(GAS_GIANT)
  if hollin is not None and _shot.name == 'd-map-mid':
    rgb, lit, apart = _shot.SurfacePixels(hollin)
    size = rgb.shape[0]
    column = Luma(rgb[:, size // 2])[int(size * 0.1):int(size * 0.9)]
    smooth = np.convolve(column, np.ones(3) / 3, mode='same')[2:-2]
    turns = int((np.diff(np.sign(np.diff(smooth[np.abs(np.diff(smooth, prepend=smooth[0])) > 0.002]))) != 0).sum())
    millimeters = (hollin['s'][2] - hollin['s'][0]) / _shot.ppm
    _shot.Check('AC-13', millimeters >= 12 and turns >= 5,
                f'Hollin {millimeters:.1f} mm, {turns} band edges down its middle')
  cradle, veil = _shot.Surface(ICE_SHELL), _shot.Surface(RUST)
  if cradle is not None and veil is not None and _shot.name.endswith('first'):
    (crgb, clit, _), (vrgb, vlit, vapart) = _shot.SurfacePixels(cradle), _shot.SurfacePixels(veil)
    if clit.any() and vlit.any():
      delta = float(np.linalg.norm(Lab(crgb[clit]).mean(0) - Lab(vrgb[vlit]).mean(0)))
      across = (cradle['s'][2] - cradle['s'][0]) / _shot.ppm
      _shot.Check('AC-14', delta >= 40, f'Cradle and Veil ΔE {delta:.0f}; Cradle {across:.1f} mm')
      limb = vlit & (vapart >= 0.9)
      core = vlit & (vapart < 0.9)
      if limb.any() and core.any():
        rim, inner = float(Lab(vrgb[limb])[:, 2].mean()), float(Lab(vrgb[core])[:, 2].mean())
        _shot.Check('AC-15', rim >= inner, f'Veil\'s limb b* {rim:.1f}, its face {inner:.1f}')


def Overlays(_shot):
  # AC-16: the tag's words and the point mark, in millimetres.
  sizes = sorted({round(item['em'] / _shot.ppm, 2) for item in _shot.tags if item['bold']})
  lines = sorted({round(item['em'] / _shot.ppm, 2) for item in _shot.tags if not item['bold']})
  points = [round(item['s'][4] * 2 / _shot.ppm, 2) for item in _shot.circles
            if abs(item['s'][4] / _shot.ppm - FINDABLE_MILLIMETERS) < 0.05]
  ok = all(abs(size - 2.9) < 0.05 for size in sizes) and all(abs(size - 2.3) < 0.05 for size in lines)
  ok = ok and all(abs(size - FINDABLE_MILLIMETERS * 2) < 0.05 for size in points)
  _shot.Check('AC-16', ok, f'names {sizes} mm, lines {lines} mm, {len(points)} point marks {sorted(set(points))} mm')


def Measure(_path):
  shot = Shot(_path)
  bright = {}
  Backdrop(shot, bright)
  Bodies(shot)
  Surfaces(shot)
  Overlays(shot)
  return shot.name, shot.results, bright.get(shot.name)


def Dump(_name, _folder):
  scenario, size, actions = Shoot.SHOTS[_name]
  path = Path(_folder) / f'{_name}.json'
  subprocess.run([str(Build.DRIVER), scenario, size, *actions, f'dump:{path}'], check=True, capture_output=True)
  return path


def main() -> int:
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('dumps', nargs='*')
  parser.add_argument('--keep', help='write the dumps here rather than to a temporary folder')
  arguments = parser.parse_args()
  folder = arguments.keep or tempfile.mkdtemp(prefix='MapMetrics')
  paths = arguments.dumps
  if not paths:
    if subprocess.run([sys.executable, str(HERE / 'Build.py')]).returncode != 0:
      return 1
    Path(folder).mkdir(parents=True, exist_ok=True)
    paths = [Dump(name, folder) for name in SHOTS]
  failed = 0 if WholeSky() else 1
  bright = {}
  with concurrent.futures.ProcessPoolExecutor() as pool:
    for name, results, stars in pool.map(Measure, paths):
      bright[name] = stars
      for ac, ok, words in results:
        failed += 0 if ok else 1
        print(f'{"pass" if ok else "FAIL"}  {name:14s} {ac:6s} {words}')
  # AC-2: the phone and the tablet within 1.5x of the desktop, per 100 mm², pose by pose.
  for pose in ('first', 'mid', 'widest'):
    desktop = bright.get(f'd-map-{pose}')
    for device in 'tp':
      other = bright.get(f'{device}-map-{pose}')
      if desktop and other:
        ok = 1 / 1.5 <= other / desktop <= 1.5
        failed += 0 if ok else 1
        verdict = 'pass' if ok else 'FAIL'
        print(f'{verdict}  {device}-map-{pose:8s} AC-2   {other / desktop:.2f}x the desktop\'s bright stars')
  print(f'{failed} failed')
  return 1 if failed else 0


if __name__ == '__main__':
  sys.exit(main())
