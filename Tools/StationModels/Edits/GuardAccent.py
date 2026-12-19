"""The Guard's accent moved: its two flank walls from `accent` to `hull`, by the owner's word of 19 December 2026 (D368).

The models review (its backlog's H2) asked that accent, the seat's livery, stand on 2 to 5% of the seat's own parts
before its blue was strengthened. D366 strengthened it, and left the bands to move: the Guard was 16.5% accent, the
most of any part. Two-thirds of that is its two flank walls, the long boxes down each side that carry its pale blocks
and dark panels, 452.4 m2 each and wholly `accent`. This moves both walls to `hull`. The blue edge strips along the
wedge, the visor's frame, the gun housings and the drive rings keep their accent, so the Guard still wears the seat's
blue at its edges. Which faces go is the leader's reading.

Accent carries no texture coordinates; `hull` does. So a moved face is laid on the sheet's plain tile, flat along the
face (Raider.OnThePlainTile), and the shader's plating (D365) draws on it as on the rest of the hull. Its corners and
normals are as they were. Every other number of the file is written back as it was read (Glb.py). Blender is not
needed. It refuses a file whose flank walls are not wholly accent.

usage: python3 Tools/StationModels/Edits/GuardAccent.py [--write]
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Raider import OnThePlainTile  # noqa: E402
from SeatShipBell import Append  # noqa: E402
from SeatShipHull import Shells  # noqa: E402

PART = Path(__file__).resolve().parents[3] / 'GameData' / 'Models' / 'GuardShip.glb'
WALL_TRIANGLES = 44  # each flank wall, one closed box
WALL_INSIDE = 10.5  # m from the axis: the walls stand wholly outside it, nothing else of the accent does


def Main():
  write = '--write' in sys.argv[1:]
  part = Glb(PART)
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  accent, hull = primitives['accent'], primitives['hull']
  triangles = accent.Triangles()
  corners = accent.attributes['POSITION'][triangles].astype(np.float64)
  roots = Shells(corners.reshape(-1, 3), np.arange(3 * len(triangles)).reshape(-1, 3))
  chosen = np.zeros(len(triangles), dtype=bool)
  for root in np.unique(roots):
    shell = roots == root
    if (np.abs(corners[shell][..., 0]) > WALL_INSIDE).all():
      chosen |= shell
  if int(chosen.sum()) != 2 * WALL_TRIANGLES:
    sys.exit(f'GuardShip.glb: {int(chosen.sum())} accent triangles stand outside {WALL_INSIDE} m, not the two walls\' '
             f'{2 * WALL_TRIANGLES}: it has been made, or the ship is reshaped. Nothing is written.')

  def Area(_corners):
    return 0.5 * np.linalg.norm(np.cross(_corners[:, 1] - _corners[:, 0], _corners[:, 2] - _corners[:, 0]), axis=1).sum()

  total = sum(Area(primitive.attributes['POSITION'][primitive.Triangles()].astype(np.float64)) for primitive in primitives.values())
  before = Area(corners)
  moved = Area(corners[chosen])

  used, renumbered = np.unique(triangles[chosen], return_inverse=True)
  laid = Primitive(hull.material, {'POSITION': accent.attributes['POSITION'][used], 'NORMAL': accent.attributes['NORMAL'][used]},
                   renumbered.reshape(-1).astype(np.uint32))
  OnThePlainTile(laid)
  assert set(laid.attributes) == set(hull.attributes), 'the attributes hull carries'
  Append(hull, laid.attributes, laid.indices)
  accent.indices = triangles[~chosen].reshape(-1)
  accent.Compact()

  for name, primitive in primitives.items():
    corners = primitive.attributes['POSITION'][primitive.Triangles()]
    facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]),
                       primitive.attributes['NORMAL'][primitive.Triangles()[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'
  if write:
    part.Write(PART)
  print(f'GuardShip.glb: {int(chosen.sum())} triangles, {moved:.1f} m2, from accent to hull; accent {100 * before / total:.1f}% '
        f'of the ship before, {100 * (before - moved) / total:.1f}% after. {"Written" if write else "Nothing written"}.')


if __name__ == '__main__':
  Main()
