# Measure.py: the lead's counts on the lead's variants of seat 5's L3 (a curve, a level, bloom). Run from anywhere:
#   python3 Measure.py > Measurements.txt
# Every frame counted is a Software preview, review prototype: terms the game does not have. Lamp lights are not drawn.
# Changed means one channel differs from the filed baseline by 4 levels of 255 or more, or by 16 or more, as in
# Agent5/Renderer/Measure.py. The notice strip at the foot of each frame is left out of every count.
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

HERE = Path(__file__).resolve().parent
EVIDENCE = HERE.parents[1]
SEAT = EVIDENCE / 'Agent5' / 'Renderer'
NAMES = {40: 'hull', 80: 'panel', 120: 'glass', 160: 'lamp', 200: 'truss', 240: 'accent'}
LABELS = {'L3b': "seat 5's L3b: each channel, 4 times, bloom", 'R3-3x': 'hue kept, 3 times, no bloom', 'R3R4-3x': 'hue kept, 3 times, bloom',
          'R3R4-4x': 'hue kept, 4 times, bloom', 'R3R4-half-3x': 'half way to white, 3 times, bloom'}


def Decode(_levels):
  v = _levels / 255.0
  return np.where(v <= 0.04045, v / 12.92, ((v + 0.055) / 1.055) ** 2.4)


def Luminance(_image):
  return Decode(_image.astype(float)) @ np.array([0.2126, 0.7152, 0.0722])


def Load(_path, _height):
  return np.asarray(Image.open(_path).convert('RGB')).astype(int)[:_height]


def Grown(_mask, _pixels):
  return np.asarray(Image.fromarray((_mask * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(2 * _pixels + 1))) > 0


def Frame(_name, _variants):
  mask = HERE / f'{_name}-material.png'
  material = np.asarray(Image.open(mask if mask.exists() else SEAT / f'{_name}-material.png'))
  height = material.shape[0]
  inFrame = np.arange(height)[:, None] < height - int(height * 0.02) - 1
  station = material > 0
  sky = ~station & inFrame
  lamp = material == 160
  beside = Grown(lamp, 3) & ~lamp & inFrame
  wall = Grown(lamp, 6) & (material == 40)
  near = {reach: Grown(station, reach) for reach in (4, 8, 16, 32)}
  base = Load(EVIDENCE / 'Preview' / 'Gameplay' / f'{_name}.png', height)
  print(f'\n{_name}: {station.sum()} station pixels; ' + ', '.join(f'{NAMES[code]} {(material == code).sum()}' for code in NAMES))
  frames = {'as built': base}
  for variant in _variants:
    own, seat = HERE / f'{_name}-{variant}.png', SEAT / f'{_name}-{variant}.png'
    frames[variant] = Load(own if own.exists() else seat, height)
  for variant, image in frames.items():
    luminance = Luminance(image)
    print(f'  {LABELS.get(variant, variant)}')
    for code in (160, 120, 80, 40):
      here = material == code
      if here.any():
        light = Decode(image[here].astype(float))
        print(f'    {NAMES[code]:<6} mean level {image[here].mean(0).round(0).astype(int).tolist()}, luminance {luminance[here].mean():.3f}, red over blue in light {light[:, 0].mean() / light[:, 2].mean():.2f}')
    if lamp.any():
      print(f'    lamp against the hull within 6 px of it: {luminance[lamp].mean() / luminance[wall].mean():.2f} to 1. Within 3 px of a lamp pixel ({beside.sum()} pixels): luminance {luminance[beside].mean():.3f}')
    if variant == 'as built':
      continue
    moved = np.abs(image - base).max(-1)
    shares = ', '.join(f'{NAMES[code]} {100 * (moved[material == code] >= 4).mean():.1f}% / {100 * (moved[material == code] >= 16).mean():.1f}%' for code in NAMES if (material == code).any())
    print(f'    station pixels changed by 4: {100 * (moved[station] >= 4).mean():.2f}%, by 16: {100 * (moved[station] >= 16).mean():.2f}%. By material: {shares}')
    by4, by16 = sky & (moved >= 4), sky & (moved >= 16)
    if by4.any():
      reach = '; '.join(f'within {r} px of the station {100 * (by4 & near[r]).sum() / by4.sum():.0f}% and {100 * (by16 & near[r]).sum() / max(by16.sum(), 1):.0f}%' for r in near)
      print(f'    sky pixels changed by 4: {by4.sum()}, by 16: {by16.sum()}. Of those, {reach}')
    else:
      print('    sky pixels changed by 4: 0')
  return {variant: (Luminance(image)[lamp].mean(), Luminance(image)[beside].mean()) for variant, image in frames.items()}


def Curve(_light, _how):
  each = np.where(_light <= 0.6, _light, 0.6 + 0.4 * (1 - np.exp(-np.maximum(_light - 0.6, 0) / 0.4)))
  if _how == 'each':
    return each
  kept = _light * each.max() / _light.max()
  return kept if _how == 'kept' else 0.5 * (kept + each)


def Encode(_light):
  v = np.clip(_light, 0, 1)
  return np.round(255 * np.where(v <= 0.0031308, 12.92 * v, 1.055 * v ** (1 / 2.4) - 0.055)).astype(int).tolist()


print('The lead\'s variants of seat 5\'s L3. Software preview, review prototype: terms the game does not have.')
Frame('p-start', ('L3b', 'R3-3x', 'R3R4-3x', 'R3R4-4x', 'R3R4-half-3x'))
Frame('t-full-dock-close', ('L3b', 'R3-3x', 'R3R4-3x', 'R3R4-4x', 'R3R4-half-3x'))
lit = Frame('t-start', ('R3-3x', 'R3R4-3x', 'R3R4-4x'))
recovering = Frame('t-recovering', ('R3-3x', 'R3R4-3x', 'R3R4-4x'))
print('\nThe step between a recovering lamp (a quarter share, t-recovering) and a lit one (t-start), by the lamp faces\' mean luminance on the screen, and the halo:')
for variant in lit:
  print(f'  {LABELS.get(variant, variant):<32} recovering over lit {recovering[variant][0] / lit[variant][0]:.2f}; within 3 px of a lamp: lit {lit[variant][1]:.3f} ({lit[variant][1] / lit["as built"][1]:.2f} of as built), recovering {recovering[variant][1]:.3f} ({recovering[variant][1] / recovering["as built"][1]:.2f})')
print('\nComputed from the curve, not measured on a frame: a lamp face in shadow at a share of its light, the palette\'s lamp (0.88, 0.652, 0.363) times the share times the level.')
lampColor = np.array([0.88, 0.652, 0.363])
for how, label in (('clip', 'as built, the clip'), ('each', 'curve on each channel'), ('kept', 'hue kept'), ('half', 'half way to white')):
  for level in ((1.0,) if how == 'clip' else (1.5, 2.5, 3.0, 4.0)):
    cells = []
    for share in (0.1, 0.25, 0.5, 1.0):
      light = lampColor * share * level
      shown = np.clip(light, 0, 1) if how == 'clip' else Curve(light, how)
      cells.append(f'{share}: {Encode(shown)}')
    full = lampColor * level
    quarter = lampColor * 0.25 * level
    y = lambda v: float((np.clip(v, 0, 1) if how == 'clip' else Curve(v, how)) @ np.array([0.2126, 0.7152, 0.0722]))
    print(f'  {label:<22} {level:>3} times  ' + '  '.join(cells) + f'  quarter over full, luminance {y(quarter) / y(full):.2f}; red above 1.0 at a quarter {max(quarter[0] - 1, 0):.2f}, at full {max(full[0] - 1, 0):.2f}')
