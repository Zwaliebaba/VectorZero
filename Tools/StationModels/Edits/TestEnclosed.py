#!/usr/bin/env python3
"""Enclosed.py's rule held to cases whose answer is known: python3 Tools/StationModels/Edits/TestEnclosed.py

Each case is two shapes, and the answer is how many triangles of each the rule takes out. A case the rule would get
wrong by taking too much is the kind that matters: a face taken out that an eye could reach. Where it takes less than
it might, it says so and that is the answer held."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))

from Enclosed import Enclosed  # noqa: E402

FACES = ((0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7), (0, 1, 5), (0, 5, 4), (2, 3, 7), (2, 7, 6), (1, 2, 6), (1, 6, 5), (0, 4, 7), (0, 7, 3))


def Box(_low, _high, _without=()):
  """A box's twelve triangles, wound to look outward, less the faces _without names (0 bottom, 1 top, 2 front, 3 back,
  4 right, 5 left)."""
  (x0, y0, z0), (x1, y1, z1) = _low, _high
  corners = np.array([[x0, y0, z0], [x1, y0, z0], [x1, y1, z0], [x0, y1, z0], [x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]], float)
  return corners[np.array([face for index, face in enumerate(FACES) if index // 2 not in _without])]


def Plate(_z):
  """A plate of one side, looking up."""
  return np.array([[[-5, -5, _z], [5, -5, _z], [5, 5, _z]], [[-5, -5, _z], [5, 5, _z], [-5, 5, _z]]], float)


def Prism():
  """A closed prism standing on the unit box's top. It shares the top's corner at (0, 0, 1), and one of its walls cuts
  across the top from that corner, so near the top's edge that all seven points of the top's first triangle stand
  inside the prism and a sliver of that triangle, between the wall and the edge, stands outside it."""
  corners = np.array([[0, 0, 1], [1.2, 0.06, 1], [1.2, 1.3, 1], [0, 0, 1.5], [1.2, 0.06, 1.5], [1.2, 1.3, 1.5]], float)
  return corners[np.array([(0, 2, 1), (3, 4, 5), (0, 1, 4), (0, 4, 3), (1, 2, 5), (1, 5, 4), (2, 0, 3), (2, 3, 5)])]


UNIT = Box((0, 0, 0), (1, 1, 1))
INNER = Box((0.3, 0.3, 0.3), (0.6, 0.6, 0.6))
CASES = (
  ('a box inside a box', (0, 12), UNIT, INNER),
  ('a box through a wall', (0, 2), UNIT, Box((0.8, 0.4, 0.4), (1.2, 0.6, 0.6))),
  ('a small box flush on top', (0, 2), UNIT, Box((0.4, 0.4, 1.0), (0.6, 0.6, 1.2))),
  # The two faces that meet are hidden, but the boxes share four edges there, so neither is a closed shell by the rule.
  ('a box of the same footprint stacked on top: it takes less than it might', (0, 0), UNIT, Box((0, 0, 1), (1, 1, 2))),
  ('a wider box stacked on top', (2, 0), UNIT, Box((-1, -1, 1), (2, 2, 2))),
  ('a box inside a box that is open on one face', (0, 0), Box((0, 0, 0), (1, 1, 1), _without=(1,)), INNER),
  ('an open box inside a closed one', (0, 10), UNIT, Box((0.3, 0.3, 0.3), (0.6, 0.6, 0.6), _without=(0,))),
  ('a box inside a box turned inside out', (0, 0), UNIT[:, ::-1], INNER),
  ('a box inside, one face 0.05 mm short of the wall', (0, 10), UNIT, Box((0.00005, 0.3, 0.3), (0.3, 0.6, 0.6))),
  ('two boxes apart', (0, 0), UNIT, Box((2, 2, 2), (3, 3, 3))),
  ('a box behind three plates of one side', (0, 0), np.concatenate([Plate(1.0), Plate(1.1), Plate(1.2)]), Box((-0.1, -0.1, 0.4), (0.1, 0.1, 0.6))),
  ('a prism on top, a wall of it across the top from a shared corner', (0, 0), UNIT, Prism()),
)


# Rule 4's cases, with which triangles are of the lamp material: all of the first shape, all of the second, or the
# small box that stands through the first shape's wall.
THROUGH = Box((0.8, 0.1, 0.1), (1.2, 0.2, 0.2))
LAMP_CASES = (
  ("a box inside a lamp's box, which is no cover from a lamp's light", (0, 0), UNIT, INNER, np.arange(24) < 12),
  ("a lamp's box inside a box: it casts nothing, so the box covers it", (0, 12), UNIT, INNER, np.arange(24) >= 12),
  ("a box inside a box with a lamp's box through its wall: the lamp's two ends inside go too", (2, 12), np.concatenate([UNIT, THROUGH]), INNER,
   (np.arange(36) >= 12) & (np.arange(36) < 24)),
)


def Main():
  wrong = 0
  for label, expected, first, second, *lamp in CASES + LAMP_CASES:
    enclosed = Enclosed(np.concatenate([first, second]), lamp[0] if lamp else None)[0]
    got = (int(enclosed[:len(first)].sum()), int(enclosed[len(first):].sum()))
    wrong += got != expected
    print(f'{"ok   " if got == expected else "WRONG"} {label}: {expected} expected, {got} taken out')
  # The last case is rule 3's alone: the seven points pass the top's first triangle, and the wall from its corner bars it.
  enclosed, wound, _, _ = Enclosed(np.concatenate([UNIT, Prism()]))
  alone = bool(wound[2]) and not enclosed[2]
  wrong += not alone
  print(f'{"ok   " if alone else "WRONG"} that triangle has a solid before all seven points, and is kept for the wall from its corner')
  print('Every case as expected.' if not wrong else f'{wrong} cases wrong.')
  return 1 if wrong else 0


if __name__ == '__main__':
  sys.exit(Main())
