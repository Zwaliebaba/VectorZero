"""The Array: a lattice mast with dishes, under a tip of fine antennae. A level is a length of mast with a dish."""

import math

from Kit import ACCENT, HULL, LAMP, TRUSS, Band, Builder, Frame, Yaw

ARRAY_MAST_HEIGHT = 24.0
ARRAY_TIP_HEIGHT = 40.0
MAST_RADIUS = 2.4
MAST_BAYS = 4
# Each length of mast is turned this far from the one under it, so that the dishes stand clear of each other.
ARRAY_MAST_YAW_STEP = 90.0


def Longerons(_height, _radius=MAST_RADIUS):
  return [(_radius * math.cos(angle), _height, _radius * math.sin(angle))
          for angle in (math.radians(90.0), math.radians(210.0), math.radians(330.0))]


def Lattice(_builder, _from, _to, _bays, _radiusFrom=MAST_RADIUS, _radiusTo=MAST_RADIUS):
  step = (_to - _from) / _bays
  for bay in range(_bays):
    low = Longerons(_from + bay * step, _radiusFrom + (_radiusTo - _radiusFrom) * bay / _bays)
    high = Longerons(_from + (bay + 1) * step, _radiusFrom + (_radiusTo - _radiusFrom) * (bay + 1) / _bays)
    for index in range(3):
      _builder.Strut(low[index], high[index], 0.6)
      _builder.Strut(low[index], high[(index + 1) % 3], 0.35)
    _builder.Polyline(high, 0.35, _closed=True)


def ArrayMast():
  """A length of mast, a dish on an arm toward +X, a lamp at the dish's feed and a lit collar at the foot."""
  b = Builder()
  b.Lathe([(0.0, 0.0), (4.0, 0.0), (4.0, 1.0), (0.0, 1.0)], 12, HULL)
  Band(b, 4.0, 0.2, 0.8, 12, LAMP)
  Lattice(b, 1.0, ARRAY_MAST_HEIGHT, MAST_BAYS)
  b.Strut((0.0, 12.0, 0.0), (9.0, 13.0, 0.0), 0.9)
  b.Strut((0.0, 6.5, 0.0), (8.0, 12.5, 0.0), 0.45)
  b.Box((9.0, 13.0, 0.0), (1.8, 1.8, 1.8), ACCENT)
  with b.At(Frame((9.5, 13.5, 0.0), (0.75, 0.66, 0.0))):
    b.Dish(8.0, 2.6, 20, HULL)
    for index in range(3):
      with b.At(Yaw(120.0 * index)):
        b.Strut((7.6, 2.5, 0.0), (0.0, 6.4, 0.0), 0.25)
    b.Lathe([(0.0, 6.0), (0.7, 6.0), (0.7, 7.0), (0.0, 7.0)], 6, LAMP)
  return b


def ArrayTip():
  """The mast's head: the lattice drawn in to a pole, a yard across it, and whips of three lengths."""
  b = Builder()
  Lattice(b, 0.0, 12.0, 2, MAST_RADIUS, 0.8)
  b.Strut((0.0, 12.0, 0.0), (0.0, ARRAY_TIP_HEIGHT, 0.0), 0.5)
  b.Strut((-7.0, 16.0, 0.0), (7.0, 16.0, 0.0), 0.3)
  b.Strut((0.0, 21.0, -4.5), (0.0, 21.0, 4.5), 0.3)
  b.Strut((-7.0, 16.0, 0.0), (-7.0, 27.0, 0.0), 0.2)
  b.Strut((7.0, 16.0, 0.0), (7.0, 22.0, 0.0), 0.2)
  b.Strut((0.0, 21.0, 4.5), (0.0, 31.0, 4.5), 0.2)
  b.Box((0.0, 12.5, 0.0), (1.6, 1.6, 1.6), ACCENT)
  return b


PARTS = {'ArrayMast': ArrayMast, 'ArrayTip': ArrayTip}
