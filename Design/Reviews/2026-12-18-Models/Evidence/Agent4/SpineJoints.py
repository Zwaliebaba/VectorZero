"""Agent 4: the cross-sections that meet at the stacking joints. For each stacking part, the rings of points about the
axis on its lowest and highest faces (within 0.3 m of the origin plane and of Top), so that the polygon one part ends
with can be compared with the polygon the next part starts with.

usage: python3 SpineJoints.py      # writes SpineJoints.csv here. Reads GameData/Models read-only.
"""
import csv
import math
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Glb import Load  # noqa: E402
from Shells import Mesh, Rings  # noqa: E402

STACK = ('Keel', 'Collar', 'DepotTier', 'ShipyardEnd', 'ShipyardBay', 'HabitatRing', 'DockHub', 'CommandCore', 'CommandDeck', 'CommandCap', 'LabCore',
         'ArrayMast', 'ArrayTip', 'BuildFrame')


def Main():
  rows = []
  for part in STACK:
    model = Load(part)
    mesh = Mesh(model)
    top = model.empties.get('Top')
    topY = float(top[0][1]) if top is not None else float(mesh.WP[:, 1].max())
    for end, y in (('foot', 0.0), ('top', topY)):
      near = mesh.WP[np.abs(mesh.WP[:, 1] - y) < 0.3]
      rings = [ring for ring in Rings(near, 1, _least=6) if np.linalg.norm(ring[1]) < 0.05 and ring[4] < 1.3]
      rings.sort(key=lambda ring: -ring[2])
      for coordinate, _, radius, count, _ in rings[:3]:
        rows.append({'part': part, 'end': end, 'y': round(coordinate, 3), 'radiusMeters': round(radius, 3), 'points': count,
                     'apothemMeters': round(radius * math.cos(math.pi / count), 3), 'sagittaMeters': round(radius * (1 - math.cos(math.pi / count)), 3)})
  with open(HERE / 'SpineJoints.csv', 'w', newline='') as file:
    writer = csv.DictWriter(file, fieldnames=list(rows[0].keys()))
    writer.writeheader()
    writer.writerows(rows)
  for row in rows:
    print(' | '.join(str(v) for v in row.values()))


if __name__ == '__main__':
  Main()
