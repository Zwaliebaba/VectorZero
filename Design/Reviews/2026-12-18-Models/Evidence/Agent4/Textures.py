"""Agent 4: the three images of the set, extracted read-only and measured.

usage: python3 Textures.py
Writes Texture-Cladding.png, Texture-Relief.png, Texture-Interiors.png (512 px copies), native 256 px crops, and prints
their statistics. Reads GameData/Models/Keel.glb and ShipyardBay.glb only.
"""
import io
import sys
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import Load  # noqa: E402

keel = Load('Keel')
bay = Load('ShipyardBay')
images = {'Cladding': keel.images[0], 'Relief': keel.images[1], 'Interiors': bay.images[2]}
for name, data in images.items():
  image = Image.open(io.BytesIO(data))
  print(name, image.size, image.mode, len(data), 'bytes PNG')
  rgb = np.asarray(image.convert('RGB')).astype(np.float64) / 255.0
  image.convert('RGB').resize((512, 512), Image.LANCZOS).save(HERE / f'Texture-{name}.png')
  image.convert('RGB').crop((0, 0, 256, 256)).save(HERE / f'Texture-{name}-native-0-0-256.png')
  flat = rgb.reshape(-1, 3)
  print('  mean', flat.mean(axis=0).round(4), 'min', flat.min(axis=0).round(4), 'max', flat.max(axis=0).round(4), 'std', flat.std(axis=0).round(4))
  values, counts = np.unique((flat * 255).astype(np.uint8), axis=0, return_counts=True)
  order = np.argsort(-counts)
  print('  distinct colours', len(values), 'top', [(tuple(int(c) for c in values[i]), round(counts[i] / len(flat), 4)) for i in order[:6]])
  if name == 'Cladding':
    linear = np.where(flat <= 0.04045, flat / 12.92, ((flat + 0.055) / 1.055) ** 2.4)
    lum = linear @ np.array([0.2126, 0.7152, 0.0722])
    print('  linear luminance: mean %.4f p01 %.4f p05 %.4f p50 %.4f p95 %.4f p99 %.4f' % (lum.mean(), *np.percentile(lum, [1, 5, 50, 95, 99])))
    print('  share of texels darker than 0.8 x median: %.4f' % np.mean(lum < 0.8 * np.median(lum)))
  if name == 'Relief':
    n = flat * 2.0 - 1.0
    n[:, :2] *= 0.8  # the files' normalTexture.scale
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    tilt = np.degrees(np.arccos(np.clip(n[:, 2], -1, 1)))
    print('  tilt from the face normal at scale 0.8, degrees: mean %.3f p50 %.3f p90 %.3f p99 %.3f max %.3f' % (tilt.mean(), *np.percentile(tilt, [50, 90, 99]), tilt.max()))
    print('  share of texels tilted over 1 degree: %.4f, over 5 degrees: %.4f, over 15 degrees: %.4f' % (np.mean(tilt > 1), np.mean(tilt > 5), np.mean(tilt > 15)))
  if name == 'Interiors':
    lum = flat.max(axis=1)
    print('  share of texels brighter than 0.05: %.4f, than 0.5: %.4f' % (np.mean(lum > 0.05), np.mean(lum > 0.5)))
