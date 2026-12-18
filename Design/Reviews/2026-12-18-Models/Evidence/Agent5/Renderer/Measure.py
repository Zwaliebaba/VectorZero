# Measure.py: what each look prototype changes, counted on the pictures in this folder.
#
# Software preview, review prototype: terms the game does not have. Not the game, not a GPU capture.
#
#   python3 Measure.py            (from this folder; writes Measurements.csv and prints the README's table)
#
# The definitions are those of RC01 to RC10 (../RootCause): a station pixel is a pixel a solid of the station or a ship
# covers in the one-sample draw (the frame's -material.png: 0 none, 40 hull, 80 panel, 120 glass, 160 lamp, 200 truss,
# 240 accent); a pixel has changed when one of its channels differs from the filed baseline by 4 levels of 255 or more
# (and by 16 or more); a pixel clips when one of its channels is 250 or more.
import csv
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
PREVIEW = HERE.parent.parent / 'Preview'
MATERIALS = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent')
FRAMES = (('Gameplay/p-start', ('L1a', 'L1b', 'L2', 'L4', 'L5', 'L5x4')),
          ('Arrival/t-arrival-02-hollin-020', ('L1b', 'L4', 'L5')),
          ('Arrival/t-arrival-05-bell-072', ('L1b', 'L3a', 'L3b', 'L5')),
          ('Arrival/t-arrival-08-upbell-109', ('L5',)),
          ('Gameplay/p-full-shield', ('L1b', 'L5x4')),
          ('Gameplay/t-full-dock-close', ('L2', 'L4', 'L5')))
# Frames beyond the lead's list, each for one question of the README: seat 5's truss factors, and four samples alone.
EXTRA = (('Gameplay/p-start', ('L1c', 'L3a', 'L3b')), ('Arrival/t-arrival-02-hollin-020', ('L1c',)), ('Arrival/t-arrival-05-bell-072', ('L1c',)),
         ('Gameplay/t-full-dock-close', ('L1b', 'L1c')))
FOUR = {'p-start': 'RC01-p-start-msaa4.png', 'p-full-shield': 'RC10-p-full-shield-msaa4.png'}  # in ../RootCause


def Pixels(_path):
  return np.asarray(Image.open(_path).convert('RGB')).astype(np.int32)


def Light(_levels):
  # The picture's levels as light, and its luminance (Rec. 709).
  c = _levels / 255.0
  linear = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
  return linear @ np.array([0.2126, 0.7152, 0.0722])


def Main():
  rows = []
  for frame, terms in FRAMES + EXTRA:
    name = frame.split('/')[-1]
    before = Pixels(PREVIEW / f'{frame}.png')
    material = np.asarray(Image.open(HERE / f'{name}-material.png'))
    station = material > 0
    strip = np.ones(station.shape, dtype=bool)
    strip[:station.shape[0] - int(station.shape[0] * 0.02)] = False  # the notice's strip, whose words change
    count = int(station.sum())
    if (frame, terms) in FRAMES and name in FOUR:
      terms = terms + ('x4',)
    for term in terms:
      after = Pixels(HERE.parent / 'RootCause' / FOUR[name]) if term == 'x4' else Pixels(HERE / f'{name}-{term}.png')
      moved = np.abs(after - before).max(axis=-1)
      row = {'frame': name, 'term': term, 'stationPixels': count,
             'changed4': 100.0 * (moved[station] >= 4).mean(), 'changed16': 100.0 * (moved[station] >= 16).mean(),
             'clipBefore': 100.0 * (before[station].max(axis=-1) >= 250).mean(),
             'clipAfter': 100.0 * (after[station].max(axis=-1) >= 250).mean(),
             'outsideChanged4': int(((moved >= 4) & ~station & ~strip).sum())}
      for index, each in enumerate(MATERIALS):
        of = material == (index + 1) * 40
        row[f'{each}Pixels'] = int(of.sum())
        row[f'{each}Changed4'] = 100.0 * (moved[of] >= 4).mean() if of.any() else float('nan')
        row[f'{each}Changed16'] = 100.0 * (moved[of] >= 16).mean() if of.any() else float('nan')
        row[f'{each}LightBefore'] = float(Light(before[of]).mean()) if of.any() else float('nan')
        row[f'{each}LightAfter'] = float(Light(after[of]).mean()) if of.any() else float('nan')
        row[f'{each}ClipAfter'] = 100.0 * (after[of].max(axis=-1) >= 250).mean() if of.any() else float('nan')
      rows.append(row)
  with open(HERE / 'Measurements.csv', 'w', newline='') as out:
    writer = csv.DictWriter(out, fieldnames=list(rows[0].keys()), lineterminator='\n')
    writer.writeheader()
    for row in rows:
      writer.writerow({key: (f'{value:.4g}' if isinstance(value, float) else value) for key, value in row.items()})
  print('| Frame | Term | Station pixels | Changed by 4 or more | by 16 or more | Clipping before | after | Changed outside the station |')
  print('|---|---|---|---|---|---|---|---|')
  for row in rows:
    print(f"| `{row['frame']}` | {row['term']} | {row['stationPixels']:,} | {row['changed4']:.1f}% | {row['changed16']:.1f}% | "
          f"{row['clipBefore']:.2f}% | {row['clipAfter']:.2f}% | {row['outsideChanged4']:,} px |")
  print()
  print('| Frame | Term | ' + ' | '.join(MATERIALS) + ' |')
  print('|---|---|' + '---|' * len(MATERIALS))
  for row in rows:
    cells = [f"{row[f'{each}Changed4']:.0f}% / {row[f'{each}Changed16']:.0f}%" if row[f'{each}Pixels'] else 'none' for each in MATERIALS]
    print(f"| `{row['frame']}` | {row['term']} | " + ' | '.join(cells) + ' |')
  print()
  print('| Frame | Term | ' + ' | '.join(MATERIALS) + ' |')
  print('|---|---|' + '---|' * len(MATERIALS))
  for row in rows:
    cells = [f"{row[f'{each}LightBefore']:.3f} to {row[f'{each}LightAfter']:.3f}" if row[f'{each}Pixels'] else 'none' for each in MATERIALS]
    print(f"| `{row['frame']}` | {row['term']} | " + ' | '.join(cells) + ' |')
  Coils()
  Steps()


def Steps():
  # Whether the specular term makes facets show: of the pairs of neighbouring pixels of one material (side by side or one
  # above the other), the share a step of 8 levels or more apart, and of 24 or more, before and after.
  print()
  print('Steps between neighbouring pixels of one material')
  print('| Frame | Term | material | pairs 8 levels or more apart | 24 or more | mean step in levels |')
  print('|---|---|---|---|---|---|')
  for frame, terms in (('Gameplay/p-start', ('L1a', 'L1b', 'L1c')), ('Arrival/t-arrival-02-hollin-020', ('L1b', 'L1c')),
                       ('Arrival/t-arrival-05-bell-072', ('L1b', 'L1c')), ('Gameplay/p-full-shield', ('L1b',)),
                       ('Gameplay/t-full-dock-close', ('L1b', 'L1c'))):
    name = frame.split('/')[-1]
    material = np.asarray(Image.open(HERE / f'{name}-material.png')).astype(np.int32)
    for term in ('base',) + terms:
      picture = Pixels(PREVIEW / f'{frame}.png') if term == 'base' else Pixels(HERE / f'{name}-{term}.png')
      for index in (0, 4):
        of = (index + 1) * 40
        beside = (material[:, :-1] == of) & (material[:, 1:] == of)
        below = (material[:-1, :] == of) & (material[1:, :] == of)
        step = np.concatenate([np.abs(picture[:, :-1] - picture[:, 1:]).max(axis=-1)[beside],
                               np.abs(picture[:-1, :] - picture[1:, :]).max(axis=-1)[below]])
        if len(step):
          print(f'| `{name}` | {term} | {MATERIALS[index]} | {100.0 * (step >= 8).mean():.1f}% | {100.0 * (step >= 24).mean():.1f}% | {step.mean():.2f} |')


def Coils():
  # The Shield's coils in p-full-shield (-coils.png: the pixels a coil covers in the one-sample draw): their light and
  # the pixels that changed. The levels are of the brightest channel.
  name = 'p-full-shield'
  coils = np.asarray(Image.open(HERE / f'{name}-coils.png')) > 0
  before = Pixels(PREVIEW / 'Gameplay' / f'{name}.png')
  print()
  print(f'The Shield coils in {name}: {int(coils.sum()):,} pixels of the one-sample draw')
  print('| Term | mean light on those pixels | median level | 95th percentile level | changed by 4 or more | by 16 or more |')
  print('|---|---|---|---|---|---|')
  for term in ('base', 'L1b', 'x4', 'L5x4'):
    after = before if term == 'base' else Pixels(HERE.parent / 'RootCause' / FOUR[name]) if term == 'x4' else Pixels(HERE / f'{name}-{term}.png')
    moved = np.abs(after - before).max(axis=-1)[coils]
    top = after[coils].max(axis=-1)
    print(f'| {term} | {Light(after[coils]).mean():.4f} | {np.median(top):.0f} | {np.percentile(top, 95):.0f} | '
          f'{100.0 * (moved >= 4).mean():.1f}% | {100.0 * (moved >= 16).mean():.1f}% |')


if __name__ == '__main__':
  Main()
