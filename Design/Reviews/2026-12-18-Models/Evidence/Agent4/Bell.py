"""Agent 4: the engine bells. The seat ship's bell ring by ring, the exhaust disc against its throat, and the spacing of
the bells of every ship that has more than one.

usage: python3 Bell.py      # writes BellProfile.csv and Bells.csv here. Reads GameData/Models read-only.
A bell is a shell of 316 triangles of 'truss' and 'panel' with 16-point rings about Z (Shading.py's CurvedForms.csv).
"""
import csv
import math
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import MATERIALS, SHIPS, Load, Soup  # noqa: E402
from Shells import Mesh, Rings  # noqa: E402

EXIT_METERS = 15.0  # GameApp/Arrival.h SEAT_SHIP_NOZZLE_EXIT_METERS
THROAT_IN_BELL_METERS = 2.905  # GameApp/Arrival.cpp:71
BELL_METERS = 30.0  # GameApp/Arrival.cpp:69
FOCAL_PIXELS = {'tablet 2560x1706': 853 / math.tan(math.radians(10)), 'desktop 3200x2000': 1000 / math.tan(math.radians(10)),
                }  # the bell shots' lens is 20 degrees up the height on these two; the phone's is wider (PixelsPerMeter.csv: 80.6 px/m)


def BellShells(_mesh):
  out = []
  for shell in range(_mesh.shellCount):
    triangles = _mesh.ShellTriangles(shell)
    if len(triangles) != 316:
      continue
    points = _mesh.WP[np.unique(_mesh.CT[triangles])]
    rings = [ring for ring in Rings(points, 2) if ring[3] == 16]
    if len(rings) >= 6:
      out.append((shell, triangles, points, rings))
  return out


def Main():
  profile = []
  bells = []
  for ship in SHIPS:
    if ship == 'Exhaust':
      continue
    mesh = Mesh(Load(ship))
    found = BellShells(mesh)
    centres = []
    for shell, triangles, points, rings in found:
      exitZ = float(points[:, 2].max())
      atExit = [ring for ring in rings if abs(ring[0] - exitZ) < 2e-3]
      outer = max(ring[2] for ring in rings)
      centre = np.mean([ring[1] for ring in rings], axis=0)
      centres.append((centre, outer))
      bells.append({'ship': ship, 'shell': shell, 'centreX': round(float(centre[0]), 3), 'centreY': round(float(centre[1]), 3), 'exitZ': round(exitZ, 3),
                    'largestRadiusMeters': round(outer, 4), 'exitRadii': ' '.join(f'{ring[2]:.4f}' for ring in sorted(atExit, key=lambda r: r[2])),
                    'lengthMeters': round(exitZ - float(points[:, 2].min()), 3), 'segments': 16, 'triangles': len(triangles),
                    'nearestOtherBellMeters': '', 'overlapMeters': ''})
      if ship == 'SeatShip':
        for z, c, radius, count, _ in sorted(rings, key=lambda r: (r[0], r[2])):
          # which way the surface through this ring faces: the mean of the face normals of the triangles touching it
          ringPoints = np.nonzero((np.abs(mesh.WP[:, 2] - z) < 2e-3) & (np.abs(np.linalg.norm(mesh.WP[:, :2] - c, axis=1) - radius) < 4e-3))[0]
          touching = triangles[np.isin(mesh.CT[triangles], ringPoints).any(axis=1)]
          radial = mesh.centroid[touching][:, :2] - c
          radial /= np.maximum(np.linalg.norm(radial, axis=1, keepdims=True), 1e-9)
          outward = float((mesh.FN[touching][:, :2] * radial).sum(axis=1).mean())
          along = float(mesh.FN[touching][:, 2].mean())
          profile.append({'z': round(z, 4), 'radiusMeters': round(radius, 4), 'points': count,
                          'materials': ' '.join(sorted({MATERIALS[k] for k in mesh.TM[touching]})),
                          'meanRadialNormal': round(outward, 2), 'meanAxialNormal': round(along, 2),
                          'sagittaMeters': round(radius * (1 - math.cos(math.pi / 16)), 4)})
    start = len(bells) - len(found)
    for i, (centre, outer) in enumerate(centres):
      others = [float(np.linalg.norm(centre - other)) for j, (other, _) in enumerate(centres) if j != i]
      if others:
        bells[start + i]['nearestOtherBellMeters'] = round(min(others), 3)
        bells[start + i]['overlapMeters'] = round(2 * outer - min(others), 3)
  for data, name in ((profile, 'BellProfile.csv'), (bells, 'Bells.csv')):
    with open(HERE / name, 'w', newline='') as file:
      writer = csv.DictWriter(file, fieldnames=list(data[0].keys()))
      writer.writeheader()
      writer.writerows(data)
  for row in profile:
    print(row)
  for row in bells:
    print(row)
  # the exhaust disc against the throat
  disc = Soup(Load('Exhaust'))[0]
  discRadius = float(np.linalg.norm(disc[:, :2], axis=1).max())
  discZ = EXIT_METERS + float(disc[:, 2].mean())
  inner = sorted((row for row in profile if row['meanRadialNormal'] < -0.3 or row['meanAxialNormal'] > 0.5), key=lambda r: r['z'])
  print('exhaust: radius', round(discRadius, 4), 'corners', len(disc) - 1, 'at ship z', round(discZ, 4), 'own z', round(float(disc[:, 2].mean()), 4))
  print('inner rings', [(r['z'], r['radiusMeters']) for r in inner])
  for name, focal in FOCAL_PIXELS.items():
    atExit = focal / BELL_METERS
    atThroat = focal / (BELL_METERS * math.cos(math.radians(12)) + THROAT_IN_BELL_METERS)
    print(name, 'px/m at exit', round(atExit, 1), 'at throat', round(atThroat, 1), 'rim facet error px', round(0.0373 * atExit, 2),
          'rim facet chord px', round(2 * 1.9435 * math.sin(math.pi / 16) * atExit, 1), 'disc across px', round(2 * discRadius * atThroat, 1))
  for n in (16, 24, 32, 48, 64):
    print('segments', n, 'sagitta m', round(1.9435 * (1 - math.cos(math.pi / n)), 4),
          'px tablet', round(1.9435 * (1 - math.cos(math.pi / n)) * FOCAL_PIXELS['tablet 2560x1706'] / BELL_METERS, 2),
          'px desktop', round(1.9435 * (1 - math.cos(math.pi / n)) * FOCAL_PIXELS['desktop 3200x2000'] / BELL_METERS, 2),
          'corner deg', round(360 / n, 2), 'triangles of this shell', 316 * n // 16)


if __name__ == '__main__':
  Main()
