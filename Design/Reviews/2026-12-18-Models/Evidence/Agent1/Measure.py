"""Review tooling (Agent 1), read-only: the measurements quoted in SpecialistReviews/Agent-1-ArtDirector.md.
It reads GameData/Models/*.glb through the game's loader in Python and two of this folder's crops. It writes nothing
but its standard output.  usage: python3 Measure.py > Measurements.txt"""
import csv
import sys
from collections import Counter
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = Path('/home/user/VectorZero')
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))
from GltfModel import MATERIAL_NAMES, ReadGltf  # noqa: E402
from PartNames import PART_IDS  # noqa: E402

PARTS = sorted(PART_IDS, key=lambda n: PART_IDS[n])


def Load(_name):
  part = ReadGltf((ROOT / 'GameData' / 'Models' / f'{_name}.glb').read_bytes())
  positions = np.array([v[0] for v in part.vertices], dtype=np.float64)
  materials = np.array([v[2] for v in part.vertices])
  triangles = np.array(part.indices).reshape(-1, 3)
  return part, positions, materials, triangles


def Bell():
  print('## 1. The seat ship\'s bell: sides of each ring (distinct angles of the vertices on it)')
  _, P, _, _ = Load('SeatShip')
  radius = np.hypot(P[:, 0], P[:, 1])
  for label, z, low, high in (('exit, inner wall', 15.0, 1.67, 1.69), ('exit, outer wall', 15.0, 1.93, 1.955),
                              ('throat', 12.095, 0.75, 0.765)):
    ring = (np.abs(P[:, 2] - z) < 1e-3) & (radius > low) & (radius < high)
    angles = sorted(set(np.round(np.degrees(np.arctan2(P[ring, 1], P[ring, 0])), 0)))
    print(f'  {label:18s} z {z:7.3f} m  radius {radius[ring].min():.3f} to {radius[ring].max():.3f} m  sides {len(angles)}')
  _, E, _, _ = Load('Exhaust')
  print(f'  Exhaust disc       radius {np.hypot(E[:, 0], E[:, 1]).max():.3f} m, {len(E) - 1} sides')
  print(f'  a 16-sided throat of circumradius 0.756 m has an inradius of {0.756 * np.cos(np.pi / 16):.3f} m')


def Shells(_name):
  _, P, M, T = Load(_name)
  keys = np.round(P / 1e-4).astype(np.int64)
  _, welded = np.unique(keys, axis=0, return_inverse=True)
  welded = welded.reshape(-1)
  parent = list(range(int(welded.max()) + 1))

  def Find(a):
    while parent[a] != a:
      parent[a] = parent[parent[a]]
      a = parent[a]
    return a
  for t in T:
    a, b, c = (Find(int(welded[i])) for i in t)
    parent[b] = a
    parent[Find(c)] = a
  root = np.array([Find(int(i)) for i in welded])
  found = Counter()
  for r in set(root):
    chosen = root == r
    Q = P[chosen] - P[chosen].mean(0)
    _, axes = np.linalg.eigh(np.cov(Q.T) + 1e-12 * np.eye(3))
    extents = tuple(np.round(np.sort([np.ptp(Q @ axes[:, i]) for i in range(3)]), 2))
    found[(extents, MATERIAL_NAMES[Counter(M[chosen]).most_common(1)[0][0]])] += 1
  print(f'  {_name}: {sum(found.values())} shells')
  for (extents, material), count in sorted(found.items(), key=lambda item: (item[0][0][2], item[0][0][0])):
    print(f'    {count:3d} x  {extents[0]:6.2f} x {extents[1]:6.2f} x {extents[2]:7.2f} m  {material}')


def Lights():
  print('## 3. Lights in the files: colour, candela, and the triangles of lamp material')
  colors = Counter()
  for name in PARTS:
    part, _, M, T = Load(name)
    kinds = Counter((tuple(round(x, 2) for x in light.color), round(light.intensity)) for light in part.lights)
    for light in part.lights:
      colors[tuple(round(x, 2) for x in light.color)] += 1
    print(f'  {name:12s} lights {len(part.lights)}  {dict(kinds)}  lamp triangles {int((M[T[:, 0]] == 3).sum())}')
  print(f'  distinct light colours in all files: {dict(colors)}')


def Sockets():
  print('## 4. Sides of each station part\'s foot and head (distinct angles at the largest radius there)')
  for name in ('Keel', 'Collar', 'DepotTier', 'ShipyardEnd', 'HabitatRing', 'DockHub', 'CommandCore', 'CommandDeck',
               'CommandCap', 'LabCore', 'ArrayMast', 'BuildFrame'):
    _, P, _, _ = Load(name)
    out = []
    for label, y in (('foot', P[:, 1].min()), ('head', P[:, 1].max())):
      level = np.abs(P[:, 1] - y) < 1e-3
      radius = np.hypot(P[level, 0], P[level, 2])
      outer = np.isclose(radius, radius.max(), atol=0.02)
      angles = set(np.round(np.degrees(np.arctan2(P[level, 2][outer], P[level, 0][outer])), 0))
      out.append(f'{label} y {y:5.1f} m, radius {radius.max():5.2f} m, {len(angles):2d} sides')
    print(f'  {name:12s} ' + ' | '.join(out))


def Shares():
  print('## 5. Share of surface area by material, per cent (from ../Metrics/Topology.csv)')
  print('  part           hull panel glass  lamp truss accent')
  for row in csv.DictReader(open(HERE.parent / 'Metrics' / 'Topology.csv')):
    area = float(row['surfaceSquareMeters'])
    if float(row['area_glow']) > 0:
      continue
    share = [100 * float(row['area_' + m]) / area for m in ('hull', 'panel', 'glass', 'lamp', 'truss', 'accent')]
    print(f"  {row['part']:12s} " + ' '.join(f'{s:5.1f}' for s in share))


def Luminance(_color):
  c = np.array(_color) / 255.0
  linear = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
  return float(0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2])


def LampSample():
  print('## 6. A lamp against the hull, in d-dock-close-crop-guard-trader-960-900-1860-1400.png (software preview)')
  image = np.asarray(Image.open(HERE / 'd-dock-close-crop-guard-trader-960-900-1860-1400.png').convert('RGB')).astype(int)
  for label, (x, y) in {'lamp block at the Dock arm': (396, 247), 'lamp block, second': (770, 326),
                        'sunlit hull, trader\'s sphere': (520, 170), 'sunlit hull, Command': (600, 20),
                        'lit window, Command': (520, 38), 'dark band beside it': (560, 38)}.items():
    color = np.median(image[y - 2:y + 3, x - 2:x + 3].reshape(-1, 3), axis=0)
    print(f'  {label:30s} at ({x}, {y})  sRGB {tuple(int(v) for v in color)}  relative luminance {Luminance(color):.3f}')


Bell()
print('## 2. Members: each connected shell\'s three extents along its own principal axes')
for part in ('Collar', 'CommandCap', 'ShieldCoil', 'Keel'):
  Shells(part)
Lights()
Sockets()
Shares()
LampSample()
