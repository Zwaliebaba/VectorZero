"""Agent 4: UVs, texel density, tangents and what the normal map does, per model and material.

usage: python3 Uv.py        # writes Uv.csv, UvTiles.csv, ReliefByMip.csv here
Reads GameData/Models read-only. The base colour ('Cladding') and normal map ('Relief') are one 2,048 px atlas of 4 x 4
tiles of 512 px. For each triangle of a textured material:
  texels a metre   sqrt(UV area / world area) x 2048; and the two principal scales of the UV map (its stretch is their ratio);
  flat             under 8 texels a metre: the whole triangle samples a patch of a few texels, so it is one colour;
  decal            8 texels a metre or more: the face shows a tile's drawing;
  tangent fault    on a decal triangle, a corner whose stored TANGENT is over 20 degrees from the direction in which u grows
                   across the triangle (projected into the plane of the corner's normal), or whose handedness is wrong.
"""
import csv
import io
import sys
from collections import defaultdict
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import PARTS, Load  # noqa: E402

TILE_NAMES = {(0, 0): 'blank+lines', (1, 0): 'blank+plate', (2, 0): 'thermal grille', (3, 0): 'four dark panels',
              (0, 1): 'radiator fins', (1, 1): 'caution hatch', (2, 1): 'VZ sign', (3, 1): 'dark machine',
              (0, 2): 'pull-to-release', (1, 2): 'cargo frame', (2, 2): 'air lock', (3, 2): 'access panel',
              (0, 3): 'blank+trace', (1, 3): 'blue glass', (2, 3): 'ribbed', (3, 3): 'three dark panels'}


def Main():
  rows, tileRows = [], []
  relief = None
  for name in PARTS:
    model = Load(name)
    if not model.images:
      rows.append({'part': name, 'material': '(none textured)'})
      continue
    base = np.asarray(Image.open(io.BytesIO(model.images[0])).convert('RGB')).astype(np.float64) / 255.0
    normal = np.asarray(Image.open(io.BytesIO(model.images[1])).convert('RGB')).astype(np.float64) / 255.0
    relief = normal
    for prim in model.prims:
      pbr = prim.materialJson.get('pbrMetallicRoughness', {})
      textured = 'baseColorTexture' in pbr or 'normalTexture' in prim.materialJson
      a, b, c = (prim.positions[prim.tris[:, i]] for i in range(3))
      area = 0.5 * np.linalg.norm(np.cross(b - a, c - a), axis=1)
      row = {'part': name, 'material': prim.material, 'triangles': len(prim.tris), 'squareMeters': round(float(area.sum()), 1),
             'baseImage': 'baseColorTexture' in pbr, 'normalImage': 'normalTexture' in prim.materialJson,
             'emissionImage': 'emissiveTexture' in prim.materialJson, 'hasUv': prim.uvs is not None, 'hasTangent': prim.tangents is not None}
      if not textured or prim.uvs is None:
        rows.append(row)
        continue
      ua, ub, uc = (prim.uvs[prim.tris[:, i]] for i in range(3))
      e1, e2 = b - a, c - a
      du1, du2 = ub - ua, uc - ua
      uvArea = 0.5 * np.abs(du1[:, 0] * du2[:, 1] - du2[:, 0] * du1[:, 1])
      density = np.sqrt(uvArea / np.maximum(area, 1e-12)) * 2048.0
      decal = density >= 8.0
      # principal scales: the singular values of the map from the triangle's plane to UV
      x = e1 / np.maximum(np.linalg.norm(e1, axis=1, keepdims=True), 1e-12)
      faceNormal = np.cross(e1, e2)
      faceNormal /= np.maximum(np.linalg.norm(faceNormal, axis=1, keepdims=True), 1e-12)
      y = np.cross(faceNormal, x)
      p1 = np.stack([np.einsum('ij,ij->i', e1, x), np.einsum('ij,ij->i', e1, y)], axis=1)
      p2 = np.stack([np.einsum('ij,ij->i', e2, x), np.einsum('ij,ij->i', e2, y)], axis=1)
      stretch = np.ones(len(area))
      scaleHigh = np.zeros(len(area))
      scaleLow = np.zeros(len(area))
      for t in np.nonzero(decal)[0]:
        world = np.array([p1[t], p2[t]]).T
        uv = np.array([du1[t], du2[t]]).T * 2048.0
        jac = uv @ np.linalg.inv(world)
        s = np.linalg.svd(jac, compute_uv=False)
        scaleHigh[t], scaleLow[t] = s[0], s[1]
        stretch[t] = s[0] / max(s[1], 1e-9)
      centroid = (ua + ub + uc) / 3.0
      pixel = np.clip((centroid * 2048).astype(int), 0, 2047)
      tint = base[pixel[:, 1], pixel[:, 0]]
      tilt = normal[pixel[:, 1], pixel[:, 0]] * 2 - 1
      tilt[:, :2] *= prim.materialJson.get('normalTexture', {}).get('scale', 1.0)
      tilt /= np.linalg.norm(tilt, axis=1, keepdims=True)
      tiltDegrees = np.degrees(np.arccos(np.clip(tilt[:, 2], -1, 1)))
      flat = ~decal
      # a flat triangle that samples anything but the blank texel
      blank = np.all(np.abs(tint - np.array([249, 248, 247]) / 255.0) < 0.02, axis=1)
      spans = (np.floor(np.minimum.reduce([ua, ub, uc]) * 4 + 1e-6) != np.floor(np.maximum.reduce([ua, ub, uc]) * 4 - 1e-6)).any(axis=1)
      row.update({
        'uvDegenerateTriangles': int((uvArea < 1e-12).sum()),
        'flatTriangles': int(flat.sum()), 'flatAreaShare': round(float(area[flat].sum() / area.sum()), 3),
        'flatNotBlankTriangles': int((flat & ~blank).sum()), 'flatNotBlankSquareMeters': round(float(area[flat & ~blank].sum()), 1),
        'flatTiltedOver1DegTriangles': int((flat & (tiltDegrees > 1)).sum()),
        'decalTriangles': int(decal.sum()), 'decalSquareMeters': round(float(area[decal].sum()), 1),
      })
      if decal.any():
        order = np.argsort(density[decal])
        weights = np.cumsum(area[decal][order]) / area[decal].sum()
        pick = lambda q: float(density[decal][order][min(np.searchsorted(weights, q), len(order) - 1)])  # noqa: E731
        row.update({'decalTexelsPerMeter_p10': round(pick(0.1), 1), 'decalTexelsPerMeter_p50': round(pick(0.5), 1),
                    'decalTexelsPerMeter_p90': round(pick(0.9), 1),
                    'decalStretch_p50': round(float(np.median(stretch[decal])), 2), 'decalStretch_max': round(float(stretch[decal].max()), 2),
                    'decalStretchedOver1_5SquareMeters': round(float(area[decal & (stretch > 1.5)].sum()), 1),
                    'decalSpanningTilesTriangles': int((decal & spans).sum())})
        byTile = defaultdict(lambda: [0, 0.0, [], []])
        tile = np.floor(centroid * 4).astype(int)
        for t in np.nonzero(decal)[0]:
          key = (int(tile[t][0]), int(tile[t][1]))
          byTile[key][0] += 1
          byTile[key][1] += float(area[t])
          byTile[key][2].append(float(density[t]))
          byTile[key][3].append(float(stretch[t]))
        for key, (count, squareMeters, densities, stretches) in sorted(byTile.items()):
          tileRows.append({'part': name, 'material': prim.material, 'tileU': key[0], 'tileV': key[1], 'tile': TILE_NAMES.get(key, '?'),
                           'triangles': count, 'squareMeters': round(squareMeters, 1), 'texelsPerMeter_p50': round(float(np.median(densities)), 1),
                           'tileSpansMeters': round(512.0 / float(np.median(densities)), 2),
                           'stretch_p50': round(float(np.median(stretches)), 2), 'stretch_max': round(float(max(stretches)), 2)})
      # tangents
      if prim.tangents is not None and prim.normals is not None:
        length = np.linalg.norm(prim.tangents[:, :3], axis=1)
        dot = np.abs(np.einsum('ij,ij->i', prim.tangents[:, :3] / np.maximum(length[:, None], 1e-12), prim.normals))
        row.update({'tangentNotUnit': int((np.abs(length - 1) > 1e-3).sum()), 'tangentNotSquareToNormal': int((dot > 0.02).sum()),
                    'tangentHandedness': ' '.join(f'{value:+.0f}x{count}' for value, count in zip(*np.unique(prim.tangents[:, 3], return_counts=True)))})
        fault = sign = 0
        checked = 0
        for t in np.nonzero(decal)[0]:
          det = du1[t][0] * du2[t][1] - du2[t][0] * du1[t][1]
          if abs(det) < 1e-14:
            continue
          dpdu = (e1[t] * du2[t][1] - e2[t] * du1[t][1]) / det
          dpdv = (e2[t] * du1[t][0] - e1[t] * du2[t][0]) / det
          for corner in prim.tris[t]:
            n = prim.normals[corner]
            want = dpdu - n * np.dot(dpdu, n)
            want /= max(np.linalg.norm(want), 1e-12)
            have = prim.tangents[corner, :3] / max(length[corner], 1e-12)
            checked += 1
            if np.dot(want, have) < np.cos(np.radians(20.0)):
              fault += 1
            # glTF: bitangent = cross(normal, tangent) * w, and v runs down the image, so it should lie along +dP/dv
            if np.dot(np.cross(n, have) * prim.tangents[corner, 3], dpdv) < 0:
              sign += 1
        row.update({'decalCornersChecked': checked, 'tangentOver20DegFromU': fault, 'tangentHandednessWrong': sign})
      rows.append(row)
    print(name, 'done')
  fields = []
  for row in rows:
    for key in row:
      if key not in fields:
        fields.append(key)
  for data, file, names in ((rows, 'Uv.csv', fields), (tileRows, 'UvTiles.csv', list(tileRows[0].keys()))):
    with open(HERE / file, 'w', newline='') as out:
      writer = csv.DictWriter(out, fieldnames=names)
      writer.writeheader()
      writer.writerows(data)
  # What is left of the relief at each mip: box-filter the unit normals, make them unit again (as TextureMips.h does), measure the tilt.
  n = relief * 2 - 1
  n[..., :2] *= 0.8
  n /= np.linalg.norm(n, axis=2, keepdims=True)
  mipRows = []
  level = 0
  while n.shape[0] >= 4:
    tilt = np.degrees(np.arccos(np.clip(n[..., 2], -1, 1)))
    mipRows.append({'mip': level, 'side': n.shape[0], 'tileSide': n.shape[0] // 4, 'tiltMeanDegrees': round(float(tilt.mean()), 3),
                    'tiltP90': round(float(np.percentile(tilt, 90)), 3), 'tiltP99': round(float(np.percentile(tilt, 99)), 3),
                    'shareOver5Degrees': round(float((tilt > 5).mean()), 4)})
    n = (n[0::2, 0::2] + n[1::2, 0::2] + n[0::2, 1::2] + n[1::2, 1::2]) / 4.0
    n /= np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-12)
    level += 1
  with open(HERE / 'ReliefByMip.csv', 'w', newline='') as out:
    writer = csv.DictWriter(out, fieldnames=list(mipRows[0].keys()))
    writer.writeheader()
    writer.writerows(mipRows)
  for row in mipRows:
    print(row)


if __name__ == '__main__':
  Main()
