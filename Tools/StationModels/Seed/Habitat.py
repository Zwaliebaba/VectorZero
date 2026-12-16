"""The Habitat: rings on the spine, each with its own pair of radiators. A level is a ring."""

from Kit import GLASS, HULL, LAMP, PANEL, TRUSS, Builder, Spine, Yaw

HABITAT_RING_HEIGHT = 13.0
RING_RADIUS = 22.0
RING_HALF_WIDTH = 4.2
RING_HALF_HEIGHT = 3.6
RADIATOR_REACH = 38.0


def HabitatRing():
  b = Builder()
  Spine(b, HABITAT_RING_HEIGHT)
  middle = 0.5 * HABITAT_RING_HEIGHT
  inner = RING_RADIUS - RING_HALF_WIDTH
  outer = RING_RADIUS + RING_HALF_WIDTH
  cut = 1.4
  low = middle - RING_HALF_HEIGHT
  high = middle + RING_HALF_HEIGHT
  # The ring's section, counter-clockwise: the outer wall carries two rows of lit ports, the roof a skylight.
  section = [
    (inner + cut, low),
    (outer - cut, low),
    (outer, low + cut),
    (outer, middle - 1.5, LAMP),
    (outer, middle - 1.1),
    (outer, middle + 1.1, LAMP),
    (outer, middle + 1.5),
    (outer, high - cut),
    (outer - cut, high),
    (RING_RADIUS + 1.0, high, GLASS),
    (RING_RADIUS - 1.0, high),
    (inner + cut, high),
    (inner, high - cut),
    (inner, low + cut),
  ]
  b.Lathe(section + [section[0]], 40, HULL)
  for index in range(4):
    with b.At(Yaw(45.0 + 90.0 * index)):
      b.Cylinder((4.0, middle, 0.0), (inner + 0.2, middle, 0.0), 1.3, 8, HULL, _caps=False)
  # A radiator to either side, along Z: a flat panel edge on to the spire, standing out from the ring's wall.
  for side in (-1.0, 1.0):
    b.Strut((0.0, middle, side * (outer - 0.3)), (0.0, middle, side * RADIATOR_REACH), 0.6, TRUSS)
    b.Plate([(0.0, low - 1.0, side * (outer + 1.5)), (0.0, low - 1.0, side * RADIATOR_REACH),
             (0.0, high + 1.0, side * RADIATOR_REACH), (0.0, high + 1.0, side * (outer + 1.5))], 0.4, PANEL)
  return b


PARTS = {'HabitatRing': HabitatRing}
