# Layers.py: what the frames' layers say about the look prototypes, beyond what the pictures can be counted for.
#
# Software preview, review prototype: terms the game does not have. Not the game, not a GPU capture.
#
#   PYTHONPATH=Tools/ScreenPreview:<folder of the scratch copy> python3 Layers.py <folder of the layers>
#
# from the repository's root. The scratch copy is Tools/ScreenPreview/Render.py with Render-look.diff applied, saved as
# RenderLook.py; the layers are the .npz files a run of it with A5L_LAYERS writes, one a frame, named as the frame is.
# The layers are not filed: the tablet's are 70 to 300 MB a frame. This file's output is filed as Layers.txt.
import json
import math
import os
import sys
from pathlib import Path

import numpy as np

sys.dont_write_bytecode = True
import RenderLook as R

HERE = Path(__file__).resolve().parent
PREVIEW = HERE.parent.parent / 'Preview'
MATERIALS = ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent')
FRAMES = ('Gameplay/p-start', 'Arrival/t-arrival-02-hollin-020', 'Arrival/t-arrival-05-bell-072', 'Arrival/t-arrival-08-upbell-109',
          'Gameplay/p-full-shield', 'Gameplay/t-full-dock-close')
TERMS = ('A5L_SPEC', 'A5L_FILLOCC', 'A5L_POST', 'A5L_DETAIL')


def Shade(_pass, _layers, **_terms):
  for name in TERMS:
    os.environ.pop(name, None)
  for name, value in _terms.items():
    os.environ['A5L_' + name] = value
  try:
    return R.LookShade(_pass, _layers)
  finally:
    for name in TERMS:
      os.environ.pop(name, None)


def Lobes():
  # The star's lobe by the prototype's own formula, on a face that looks 45 degrees from the star and from the eye
  # when it mirrors one into the other: what it adds at the mirror angle (times the star's colour, white = 1), and how
  # far the face may turn from there (degrees) before it adds less than 0.05, which is some 8 levels of 255 on a dark face.
  print('The star lobe at the mirror angle, face 45 degrees from star and eye, and the turn that takes it below 0.05')
  print('| Set | Material | metal | roughness | F0 (mean) | adds at the mirror angle | turn to fall below 0.05 |')
  print('|---|---|---|---|---|---|---|')
  palette = {'hull': (0.69, 0.671, 0.623), 'panel': (0.077, 0.086, 0.099), 'glass': (0.028, 0.057, 0.091),
             'lamp': (0.88, 0.652, 0.363), 'truss': (0.352, 0.353, 0.35), 'accent': (0.25, 0.39, 0.51)}
  cosine = math.cos(math.radians(45.0))
  for key in ('a', 'b', 'c'):
    for index, name in enumerate(MATERIALS):
      metal, rough = R.LOOK_FACTORS[key][index]
      if key == 'c' and R.LOOK_FACTORS['c'][index] == R.LOOK_FACTORS['b'][index]:
        continue
      f0 = 0.04 * (1 - metal) + float(np.mean(palette[name])) * metal
      a2 = rough ** 4

      def Adds(_turn):
        # The face turned by _turn about the axis across the star and the eye: the half vector stays, the normal leaves it.
        nh = math.cos(_turn)
        nl = max(math.cos(math.radians(45.0) - _turn), 0.0)
        nv = max(math.cos(math.radians(45.0) + _turn), 1e-4)
        spread = a2 / (math.pi * (nh * nh * (a2 - 1) + 1) ** 2)
        hidden = 0.5 / (nl * math.sqrt(nv * nv * (1 - a2) + a2) + nv * math.sqrt(nl * nl * (1 - a2) + a2) + 1e-7)
        fresnel = f0 + (1 - f0) * (1 - cosine) ** 5
        return math.pi * spread * hidden * fresnel * nl

      peak = Adds(0.0)
      turn = 0.0
      if peak > 0.05:
        while Adds(turn) > 0.05 and turn < math.radians(44.0):
          turn += math.radians(0.05)
      print(f'| L1{key} | {name} | {metal:g} | {rough:g} | {f0:.3f} | {peak:.2f} | {math.degrees(turn):.1f} |' if peak > 0.05 else
            f'| L1{key} | {name} | {metal:g} | {rough:g} | {f0:.3f} | {peak:.3f} | never above it |')
  print()


def Halo(_folder, _frame, _post):
  # L3's bloom alone: the light it adds by distance (city blocks) from the nearest pixel above 1.0.
  name = _frame.split('/')[-1]
  layers = dict(np.load(_folder / f'{name}.npz'))
  drawn = json.load(open(PREVIEW / f'{_frame}.json'))
  mesh = [item['m'] for item in drawn['items'] if 'm' in item][0]
  from PIL import Image
  under = np.asarray(Image.open(PREVIEW / f'{_frame}.png').convert('RGB')).astype(float) / 255.0
  height, width = under.shape[:2]
  light = R.Decode(under).reshape(-1, 3)
  light[layers['index']] = np.clip(Shade(mesh, layers, POST=_post), 0, R.LOOK_BLOOM_CLAMP)
  light = np.clip(light.reshape(height, width, 3) + layers['glow'], 0, R.LOOK_BLOOM_CLAMP)
  source = np.clip(light - 1.0, 0.0, None)
  added = sum(strength * R.LookBlur(source, share * height) for share, strength in R.LOOK_BLOOM)
  reach = source.max(axis=-1) > 0
  if not reach.any():
    print(f'| `{name}` | L3{_post} | 0 | none | none | none | none | 0 | 0 |')
    return
  mean = source[reach].mean(axis=0)
  cells = [f'{int(reach.sum()):,}', f'{mean[0]:.2f}, {mean[1]:.2f}, {mean[2]:.2f}']
  for distance in range(1, 13):
    grown = reach.copy()
    grown[1:, :] |= reach[:-1, :]
    grown[:-1, :] |= reach[1:, :]
    grown[:, 1:] |= reach[:, :-1]
    grown[:, :-1] |= reach[:, 1:]
    ring = grown & ~reach
    reach = grown
    if distance in (1, 6, 12):
      cells.append(f'{added[ring].max(axis=-1).mean():.4f}' if ring.any() else 'none')
  most = added.max(axis=-1)
  print(f'| `{name}` | L3{_post} | ' + ' | '.join(cells) + f' | {int((most >= 0.002).sum()):,} | {int((most >= 0.01).sum()):,} |')


def Maps():
  # L2's maps: what a texel of a 1,024 map covers, the station's and a moving part's own.
  print("L2: what a texel of the fill's maps covers (the map straight down; the tilted four are within a few percent)")
  print('| Frame | the map over the parts that stand | a texel | a moving part\'s own map, a texel | the star map\'s texel (2,048) |')
  print('|---|---|---|---|---|')
  for frame in FRAMES:
    drawn = json.load(open(PREVIEW / f'{frame}.json'))
    mesh = [item['m'] for item in drawn['items'] if 'm' in item][0]
    parts, positions, normals, materials, indices, uvs, tangents, looks, textures = R.StationTable(mesh.get('table', ''))
    stands, moves = [], []
    for part in mesh['parts']:
      _, first, count, base = parts[part['p']]
      if count == 0 or materials[indices[first] + base] == R.GLOW:
        continue
      rows = np.array(part['w'], dtype=np.float32).reshape(3, 4)
      low, high = looks[part['p']]['low'], looks[part['p']]['high']
      box = np.array([[high[0] if c & 1 else low[0], high[1] if c & 2 else low[1], high[2] if c & 4 else low[2]] for c in range(8)],
                     dtype=np.float32) @ rows[:, :3].T + rows[:, 3]
      (moves if part.get('f', 0) & R.MESH_INSTANCE_MOVES else stands).append(box)
    across = lambda _view: 2.0 / float(np.linalg.norm(_view['clip'][0, :3]))
    down = R.StarView(np.array([0.0, -1.0, 0.0]), np.concatenate(stands))
    star = R.StarView(np.array(mesh['star'][:3]), np.concatenate(stands))
    own = ', '.join(f"{across(R.StarView(np.array([0.0, -1.0, 0.0]), box)) / R.LOOK_FILL_MAP_SIZE:.3f} m" for box in moves) or 'none moves'
    print(f"| `{frame.split('/')[-1]}` | {across(down):.0f} m across | {across(down) / R.LOOK_FILL_MAP_SIZE:.3f} m | {own} | "
          f"{across(star) / R.STAR_SHADOW_SIZE:.3f} m |")
  print()


def Main():
  folder = Path(sys.argv[1])
  Lobes()
  Maps()
  print('L3: the light the bloom adds (strengths 0.08, 0.04 and 0.015 at widths of 0.2%, 0.8% and 3% of the frame\'s height)')
  print('| Frame | Term | pixels above 1.0 | their mean light above 1.0 (r, g, b) | added 1 pixel away | 6 pixels away | 12 pixels away | pixels given 0.002 or more | 0.01 or more |')
  print('|---|---|---|---|---|---|---|---|---|')
  for frame, post in (('Gameplay/p-start', 'a'), ('Gameplay/p-start', 'b'), ('Arrival/t-arrival-02-hollin-020', 'b'),
                      ('Arrival/t-arrival-05-bell-072', 'a'), ('Gameplay/t-full-dock-close', 'b')):
    if (folder / f"{frame.split('/')[-1]}.npz").exists():
      Halo(folder, frame, post)
  print()
  curve = lambda _x: _x if _x <= 0.6 else 0.6 + 0.4 * (1 - math.exp(-(_x - 0.6) / 0.4))
  level = lambda _x: 255 * float(R.Encode(np.array([min(max(_x, 0.0), 1.0)]))[0])
  print('A lamp face by its part\'s lamp share (the red, green and blue levels of 255 on the screen; the unlit face taken as black)')
  print('| Lamp share | as built | L3a, the curve alone | L3b, emitting 4 times |')
  print('|---|---|---|---|')
  lamp = (0.88, 0.652, 0.363)
  for share in (0.1, 0.25, 0.5, 0.75, 1.0):
    built = ', '.join(f'{level(c * share):.0f}' for c in lamp)
    alone = ', '.join(f'{level(curve(c * share)):.0f}' for c in lamp)
    four = ', '.join(f'{level(curve(4 * c * share)):.0f}' for c in lamp)
    print(f'| {share:g} | {built} | {alone} | {four} |')
  print()
  rows = []
  for frame in FRAMES:
    name = frame.split('/')[-1]
    path = folder / f'{name}.npz'
    if not path.exists():
      continue
    layers = dict(np.load(path))
    drawn = json.load(open(PREVIEW / f'{frame}.json'))
    mesh = [item['m'] for item in drawn['items'] if 'm' in item][0]
    material = layers['material']
    plain = Shade(mesh, layers)
    row = {'frame': name, 'samples': len(material)}
    # L4: what a pixel covers of its part, and how much of the layer is left there.
    hull = material == 0
    if hull.any():
      face = np.abs(layers['localFace'][hull])
      axis = np.argmax(face, axis=1)
      covers = layers['localWidth'][hull]
      at = np.arange(len(axis))
      foot = np.maximum(covers[at, (axis + 1) % 3], covers[at, (axis + 2) % 3])
      row['foot'] = (float(np.percentile(foot, 10)), float(np.median(foot)), float(np.percentile(foot, 90)))
      row['grooves'] = 100.0 * float((1 - R.LookSmooth(*R.LOOK_GROOVE_FADE, foot) > 0.5).mean())
      row['plates'] = 100.0 * float((1 - R.LookSmooth(*R.LOOK_PLATE_FADE, foot) > 0.5).mean())
      row['hullShare'] = 100.0 * float(hull.mean())
    # L2: how much of the ice the samples see.
    seen = layers['fillSeen']
    row['fillSeen'] = float(seen.mean())
    row['fillHalf'] = 100.0 * float((seen < 0.5).mean())
    row['fillNone'] = 100.0 * float((seen < 0.05).mean())
    down = layers['face'][:, 1] < -0.2
    row['fillSeenDown'] = float(seen[down].mean()) if down.any() else float('nan')
    # L1: what the two specular sources add, apart from the diffuse term's loss to metal.
    for key in ('a', 'b', 'c'):
      factors = np.array(R.LOOK_FACTORS[key])[material]
      thinned = dict(layers)
      thinned['base'] = layers['base'] * (1 - factors[:, :1]).astype(np.float32)
      adds = (Shade(mesh, layers, SPEC=key) - Shade(mesh, thinned)).max(axis=1)
      total = Shade(mesh, layers, SPEC=key)
      for index, each in enumerate(MATERIALS):
        of = material == index
        if of.any():
          row[f'{key}-{each}'] = (100.0 * float((adds[of] > 0.05).mean()), 100.0 * float((adds[of] > 0.25).mean()),
                                  100.0 * float((total[of].max(axis=1) > 1.0).mean()), float(adds[of].max()))
    row['over'] = 100.0 * float((plain.max(axis=1) > 0.6).mean())
    rows.append(row)
  print('L4: what a hull pixel covers of its part (metres, 10th percentile, median, 90th), and the hull pixels where the grooves and the plate values keep more than half their strength')
  print('| Frame | hull share of station pixels | metres a pixel | grooves above half | plate values above half |')
  print('|---|---|---|---|---|')
  for row in rows:
    if 'foot' in row:
      print(f"| `{row['frame']}` | {row['hullShare']:.0f}% | {row['foot'][0]:.3f}, {row['foot'][1]:.3f}, {row['foot'][2]:.3f} | {row['grooves']:.0f}% | {row['plates']:.0f}% |")
  print()
  print('L2: the share of the ice a station pixel sees through the five maps')
  print('| Frame | mean | mean on faces that look down | pixels below half | pixels below 0.05 |')
  print('|---|---|---|---|---|')
  for row in rows:
    print(f"| `{row['frame']}` | {row['fillSeen']:.2f} | {row['fillSeenDown']:.2f} | {row['fillHalf']:.1f}% | {row['fillNone']:.1f}% |")
  print()
  print('L3: station pixels above 0.6 in light before any term, which the curve alone moves')
  print('| Frame | pixels above 0.6 |')
  print('|---|---|')
  for row in rows:
    print(f"| `{row['frame']}` | {row['over']:.1f}% |")
  print()
  print('L1: by material, the pixels where the star lobe and the ground together add more than 0.05 and more than 0.25 of light, the pixels the whole sum takes above 1.0, and the most they add')
  print('| Frame | Set | ' + ' | '.join(MATERIALS) + ' |')
  print('|---|---|' + '---|' * len(MATERIALS))
  for row in rows:
    for key in ('a', 'b', 'c'):
      cells = [(f"{row[f'{key}-{each}'][0]:.0f}% / {row[f'{key}-{each}'][1]:.1f}% / {row[f'{key}-{each}'][2]:.2f}% / {row[f'{key}-{each}'][3]:.2f}"
                if f'{key}-{each}' in row else 'none') for each in MATERIALS]
      print(f"| `{row['frame']}` | L1{key} | " + ' | '.join(cells) + ' |')


if __name__ == '__main__':
  Main()
