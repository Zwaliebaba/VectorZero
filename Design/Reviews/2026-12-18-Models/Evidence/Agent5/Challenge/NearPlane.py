"""Agent 5, challenge of A4-06: does the camera's near plane ever open a hull and show a hidden triangle?

usage (from the repository's root):  python3 NearPlane.py SCRATCH <draw list .json> [...]
For each solid part of the draw list, rays leave the near plane through every fourth pixel each way (a sixteenth of the
picture) and stop at the first front-facing triangle, as the lit pass does (back faces culled, depth LESS). Counts the
pixels whose triangle is in the final hidden set of Refine.py (fine-<Part>.npz), times 16, and at the end the distinct
hidden triangles any of the frames met, by part.
"""
import json
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from Assembly import GLOW, NAMES, Tree  # noqa: E402
from Visibility import FaceNormals, Load  # noqa: E402

STEP = 4


def Main():
  scratch = sys.argv[1]
  met = {}
  for path in sys.argv[2:]:
    document = json.loads(Path(path).read_text())
    mesh = [item['m'] for item in document['items'] if isinstance(item.get('m'), dict) and 'parts' in item['m']][0]
    width, height = document['w'], document['h']
    clip = np.array(mesh['clip'], dtype=float).reshape(4, 4)
    inverse = np.linalg.inv(clip)
    positions, triangles, hidden, owner = [], [], [], []
    base = 0
    for drawn in mesh['parts']:
      name = NAMES[drawn['p']]
      if name in GLOW:
        continue
      _, local, _, faces = Load(name)
      rows = np.array(drawn['w'], dtype=float).reshape(3, 4)
      positions.append(local @ rows[:, :3].T + rows[:, 3])
      triangles.append(faces + base)
      hidden.append(np.load(Path(scratch, f'fine-{name}.npz'))['hidden'])
      owner.extend((name, at) for at in range(len(faces)))
      base += len(local)
    positions, triangles, hidden = np.concatenate(positions), np.concatenate(triangles), np.concatenate(hidden)
    normals, _ = FaceNormals(positions, triangles)
    tree = Tree(positions, triangles)
    shown, total, byPart = 0, 0, {}
    for y in range(STEP // 2, height, STEP):
      for x in range(STEP // 2, width, STEP):
        across, upward = (x + 0.5) / width * 2.0 - 1.0, 1.0 - (y + 0.5) / height * 2.0
        near = inverse @ np.array([across, upward, 0.0, 1.0])
        far = inverse @ np.array([across, upward, 1.0, 1.0])
        near, far = near[:3] / near[3], far[:3] / far[3]
        unit = (far - near) / np.linalg.norm(far - near)
        origin = tuple(near)
        direction = tuple(unit)
        for _ in range(64):
          location, _, index, _ = tree.ray_cast(origin, direction)
          if location is None:
            break
          if normals[index] @ unit < 0.0:
            total += 1
            if hidden[index]:
              shown += 1
              byPart[owner[index][0]] = byPart.get(owner[index][0], 0) + 1
              met.setdefault(owner[index][0], set()).add(owner[index][1])
            break
          origin = tuple(np.array(location) + unit * 1.0e-4)
    print(Path(path).name, f'{width}x{height}: solid pixels about {total * STEP * STEP}, of them on hidden triangles about {shown * STEP * STEP}',
          {name: count * STEP * STEP for name, count in byPart.items()})
  print('distinct hidden triangles met by a camera:', {name: len(rows) for name, rows in met.items()}, 'in all', sum(len(rows) for rows in met.values()))
  Path(scratch, 'met.json').write_text(json.dumps({name: sorted(rows) for name, rows in met.items()}))


if __name__ == '__main__':
  Main()
