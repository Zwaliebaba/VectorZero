"""The keel: the lifter's berth at the foot of the spire, with the reactor and its radiators. Always there."""

from Kit import ACCENT, HULL, JOINT_RADIUS, LAMP, PANEL, TRUSS, Band, Builder, Translate, Yaw

KEEL_HEIGHT = 44.0
BERTH_RADIUS = 14.0


def Keel():
  b = Builder()
  # The reactor drum, on the axis, and the neck up to the first deck.
  b.Lathe(
    [
      (0.0, 12.0),
      (6.0, 12.0),
      (11.0, 15.0),
      (11.0, 30.0),
      (JOINT_RADIUS, 34.0),
      (JOINT_RADIUS, KEEL_HEIGHT),
      (0.0, KEEL_HEIGHT),
    ],
    24,
    HULL,
  )
  Band(b, 11.0, 26.5, 27.1, 24, LAMP)
  # The berth: a ring the lifter rises into, a probe at its centre, four claws holding the ring.
  b.Torus(BERTH_RADIUS, 0.9, 24, 6, TRUSS, _height=1.0)
  b.Lathe([(0.0, 3.0), (1.6, 3.0), (3.2, 8.0), (3.2, 12.0)], 12, ACCENT)
  Band(b, 3.2, 9.0, 9.8, 12, LAMP)
  for quarter in range(4):
    with b.At(Yaw(45.0 + 90.0 * quarter)):
      b.Strut((BERTH_RADIUS, 1.0, 0.0), (10.0, 16.0, 0.0), 1.4)
      b.Strut((BERTH_RADIUS, 1.0, 0.0), (5.0, 12.5, 0.0), 0.8)
  # Two radiators, edge on to the star when the station is trimmed, each on a boom.
  for side in (0.0, 180.0):
    with b.At(Yaw(side)):
      b.Strut((10.0, 28.0, 0.0), (47.0, 28.0, 0.0), 1.2)
      b.Plate([(13.0, 17.0, 0.0), (46.0, 17.0, 0.0), (46.0, 39.0, 0.0), (13.0, 39.0, 0.0)], 0.5, PANEL)
      b.Strut((10.5, 20.0, 0.0), (13.0, 18.0, 0.0), 0.7)
      b.Strut((7.5, 38.0, 0.0), (13.0, 38.0, 0.0), 0.7)
  return b


PARTS = {'Keel': Keel}
