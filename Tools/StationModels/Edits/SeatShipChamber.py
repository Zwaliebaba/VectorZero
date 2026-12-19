#!/usr/bin/env python3
"""A chamber behind the seat's ship's throat, by the owner's choice of 19 December 2026 (D366).

usage: python3 Tools/StationModels/Edits/SeatShipChamber.py --write

A record of one edit and not a generator. Of GameData/Models/SeatShip.glb it takes out the flat plate across the throat,
64 triangles of plain panel at z = 12.095, and lays in its place a barrel of the throat's own radius, 0.756 m, and 64
sides, CHAMBER_METERS deep, with a flat back plate across its far end, both in plain panel. The core's exit face then
stands at the back of the barrel: MakeExhaust.py measures the throat as the deepest ring of the wall's narrowest
radius, which is now the barrel's back, and stands Exhaust.glb 4 cm downstream of it. The models review asked for this
(its backlog's B1, item 2): a depth cue, the barrel's lip sliding across the face as the camera goes off the axis.

Not a vertex of the bell moves: the throat's radius, the knee, the exit and the wall's spread are as they were, so
Plume.glb and Arrival.h's exit do not change. What moves is the hot face, 0.6 m deeper, and the core's light with it,
which the barrel's wall now shadows from the bell's wall nearest the throat (ADR-073 has the figures).

Run on the file as SeatShipBellWall.py and the edits after it left it; it refuses another. It needs numpy and no
Blender.
"""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Glb import Glb, Primitive  # noqa: E402
from Raider import OnThePlainTile  # noqa: E402
from SeatShipBell import PART, SIDES, THROAT, Append, Band  # noqa: E402

CHAMBER_METERS = 0.6
OLD_PLATE = SIDES  # the plate across the throat: a fan of 64 triangles


def Main():
  if sys.argv[1:] != ['--write']:
    print(__doc__)
    return 2
  part = Glb(PART)
  names = [material['name'] for material in part.document['materials']]
  primitives = {names[primitive.material]: primitive for primitive in part.meshes[0]}
  panel = primitives['panel']
  positions = panel.attributes['POSITION'].astype(np.float64)
  corners = positions[panel.Triangles()]
  plate = (np.abs(corners[..., 2] - THROAT[0]) < 1e-3).all(axis=1) & (np.hypot(corners[..., 0], corners[..., 1]) < THROAT[1] + 1e-3).all(axis=1)
  if int(plate.sum()) != OLD_PLATE:
    print('SeatShip.glb does not hold the plate across the throat: the edit has been made already, or the bell is reshaped.')
    return 1
  before = sum(len(primitive.Triangles()) for primitive in primitives.values())
  panel.indices = panel.Triangles()[~plate].reshape(-1)
  panel.Compact()

  back = THROAT[0] - CHAMBER_METERS
  whole = list(range(SIDES + 1))
  # The barrel looks at the axis; the back plate looks downstream, out of the tail.
  barrel = Band((THROAT[0], THROAT[1]), (back, THROAT[1]), np.array([0.0, -1.0]), np.array([0.0, -1.0]), whole)
  plateBand = Band((back, THROAT[1]), (back, 0.0), np.array([1.0, 0.0]), np.array([1.0, 0.0]), whole)
  laid = Primitive(panel.material, {'POSITION': np.concatenate([barrel[0], plateBand[0]]), 'NORMAL': np.concatenate([barrel[1], plateBand[1]])},
                   np.concatenate([barrel[2], plateBand[2] + len(barrel[0])]))
  OnThePlainTile(laid)
  Append(panel, laid.attributes, laid.indices)

  for name, primitive in primitives.items():
    triangles = primitive.Triangles()
    corners = primitive.attributes['POSITION'][triangles]
    facing = np.einsum('ij,ij->i', np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), primitive.attributes['NORMAL'][triangles[:, 0]])
    assert (facing > 0.0).all(), f'{name}: every triangle winds the way its normal looks'
  after = sum(len(primitive.Triangles()) for primitive in primitives.values())
  part.Write(PART)
  print(f'SeatShip.glb: the throat\'s plate out, a chamber {CHAMBER_METERS} m deep with its back plate in; {before} triangles before, {after} after.')
  return 0


if __name__ == '__main__':
  sys.exit(Main())
