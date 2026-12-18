"""Review tooling (Agent 1), read-only: which of the 16 tiles of the shared base-colour image each part shows.

The 2,048 px base-colour image the parts share is a grid of four by four pictures (a blank, a seam, a grille, a row of
windows, a hatch and so on). For every part this lists, per tile, the share of the part's textured area that shows it
and how large one whole tile is in metres on those faces (the square root of world area over texture area), so how
large the picture reads in the world.

usage: python3 AtlasTileUse.py AtlasTileUse.csv
"""

import csv
import sys
from pathlib import Path

import numpy as np

ROOT = Path('/home/user/VectorZero')
sys.path.insert(0, str(ROOT / 'Tools' / 'StationModels'))

from GltfModel import MATERIAL_NAMES, ReadGltf  # noqa: E402
from PartNames import PART_IDS  # noqa: E402

TILES = ('blank', 'access-line', 'thermal-grille', 'windows4',
         'radiator-fins', 'caution-hatch', 'vz-cradle-label', 'clamp-plate',
         'pull-drawer', 'cargo-label', 'airlock', 'bolt-plate',
         'seam-line', 'blue-ribs', 'pipe-manifold', 'windows3')


def TileUse(_name):
  part = ReadGltf((ROOT / 'GameData' / 'Models' / f'{_name}.glb').read_bytes())
  if not part.uvs or part.glow:
    return []
  positions = np.array([vertex[0] for vertex in part.vertices], dtype=np.float64)
  materials = np.array([vertex[2] for vertex in part.vertices])
  uvs = np.array(part.uvs, dtype=np.float64)
  triangles = np.array(part.indices).reshape(-1, 3)
  textured = [material for (material, slot) in part.textures if slot == 0]
  a, b, c = (positions[triangles[:, at]] for at in range(3))
  area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
  ua, ub, uc = (uvs[triangles[:, at]] for at in range(3))
  uvArea = 0.5 * np.abs((ub[:, 0] - ua[:, 0]) * (uc[:, 1] - ua[:, 1]) - (ub[:, 1] - ua[:, 1]) * (uc[:, 0] - ua[:, 0]))
  middle = (ua + ub + uc) / 3
  material = materials[triangles[:, 0]]
  rows = []
  for tile, label in enumerate(TILES):
    column, row = tile % 4, tile // 4
    inside = (np.floor(middle[:, 0] * 4) == column) & (np.floor(middle[:, 1] * 4) == row) & np.isin(material, textured)
    mapped = inside & (uvArea > 1e-7) & (area > 1e-6)
    if not mapped.any():
      continue
    metersPerTile = np.sqrt(area[mapped] / uvArea[mapped]) * 0.25
    order = np.argsort(metersPerTile)
    cumulative = np.cumsum(area[mapped][order]) / area[mapped].sum()
    median = metersPerTile[order][np.searchsorted(cumulative, 0.5)]
    rows.append((_name, label, round(100 * area[inside].sum() / area.sum(), 1),
                 round(100 * area[mapped].sum() / area.sum(), 1), round(float(metersPerTile.min()), 2),
                 round(float(median), 2), round(float(metersPerTile.max()), 2),
                 '+'.join(sorted({MATERIAL_NAMES[at] for at in material[mapped]})), int(mapped.sum())))
  return rows


def Main():
  with open(sys.argv[1], 'w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(['part', 'tile', 'areaSharePercent', 'areaShareMappedPercent', 'metersPerTileLeast',
                     'metersPerTileMedian', 'metersPerTileMost', 'materials', 'triangles'])
    for name in sorted(PART_IDS, key=lambda part: PART_IDS[part]):
      writer.writerows(TileUse(name))


if __name__ == '__main__':
  Main()
