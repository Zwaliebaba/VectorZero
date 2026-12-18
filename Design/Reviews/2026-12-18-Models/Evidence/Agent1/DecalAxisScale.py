"""Review tooling (Agent 1), read-only: how large the shared atlas's window and hatch tiles are in the world, along
each texture axis, on each part that shows them. A tile is a quarter of the 2,048 px base-colour image.
usage: python3 DecalAxisScale.py > DecalAxisScale.txt"""
import sys
from pathlib import Path
import numpy as np
ROOT = Path('/home/user/VectorZero')
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))
from GltfModel import ReadGltf, MATERIAL_NAMES
from PartNames import PART_IDS
NAMES = {3: 'windows (four panes across)', 15: 'windows (three panes and a blank)', 5: 'CAUTION / PRESSURE SEAL hatch',
         6: 'VZ // CRADLE / ORBITAL plate', 10: 'AIR LOCK door', 4: 'radiator fins'}


def Scan(_name):
  part = ReadGltf((ROOT / 'GameData' / 'Models' / f'{_name}.glb').read_bytes())
  if not part.uvs or part.glow:
    return
  P = np.array([v[0] for v in part.vertices]); M = np.array([v[2] for v in part.vertices])
  U = np.array(part.uvs); T = np.array(part.indices).reshape(-1, 3)
  found = {}
  for t in T:
    uv = U[t]; middle = uv.mean(0)
    tile = int(np.floor(middle[1] * 4)) * 4 + int(np.floor(middle[0] * 4))
    if tile not in NAMES:
      continue
    e1 = P[t[1]] - P[t[0]]; e2 = P[t[2]] - P[t[0]]
    d1 = uv[1] - uv[0]; d2 = uv[2] - uv[0]
    det = d1[0] * d2[1] - d1[1] * d2[0]
    if abs(det) < 1e-9:
      continue
    alongU = np.linalg.norm((e1 * d2[1] - e2 * d1[1]) / det) * 0.25
    alongV = np.linalg.norm((e2 * d1[0] - e1 * d2[0]) / det) * 0.25
    key = (tile, round(float(alongU), 2), round(float(alongV), 2), MATERIAL_NAMES[M[t[0]]])
    found[key] = found.get(key, 0) + 1
  for (tile, u, v, material), count in sorted(found.items()):
    print(f'{_name:12s} | {NAMES[tile]:34s} | {u:6.2f} m along U | {v:6.2f} m along V | {material:6s} | {count} triangles')


for name in sorted(PART_IDS, key=lambda n: PART_IDS[n]):
  Scan(name)
