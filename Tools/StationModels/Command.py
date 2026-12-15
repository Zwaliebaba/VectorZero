"""Command: the core, six-sided as its mark is (D209), the widest inhabited section, with the lock.

A level is a deck: the core is level 1, and each level after it sets one deck on the core, under the cap.
"""

from Kit import ACCENT, GLASS, HULL, JOINT_RADIUS, LAMP, PANEL, TRUSS, Builder, Yaw

COMMAND_CORE_HEIGHT = 36.0
COMMAND_DECK_HEIGHT = 12.0
COMMAND_CAP_HEIGHT = 8.0
CORE_RADIUS = 30.0
DECK_RADIUS = 22.0
# The lock, where the seat's ship docks: on the face toward +Z, in the core's own space.
LOCK_HEIGHT = 15.0
LOCK_REACH = 36.0


def Radiators(_builder, _wall, _reach, _from, _to):
  """A radiator to either side, along X: a flat panel edge on to the spire, on a boom from the wall.

  The core has a pair and so has every deck, so the area grows with the heat a level adds (D193).
  """
  middle = 0.5 * (_from + _to)
  for side in (-1.0, 1.0):
    _builder.Strut((side * (_wall - 0.5), middle, 0.0), (side * _reach, middle, 0.0), 0.7, TRUSS)
    _builder.Plate([(side * (_wall + 2.0), _from, 0.0), (side * _reach, _from, 0.0), (side * _reach, _to, 0.0),
                    (side * (_wall + 2.0), _to, 0.0)], 0.4, PANEL)


def CommandCore():
  b = Builder()
  b.Lathe(
    [
      (0.0, 0.0),
      (JOINT_RADIUS, 0.0),
      (JOINT_RADIUS, 2.0),
      (20.0, 5.0),
      (CORE_RADIUS, 10.0),
      (CORE_RADIUS, 11.6, LAMP),
      (CORE_RADIUS, 12.1),
      (CORE_RADIUS, 18.0, GLASS),
      (CORE_RADIUS, 20.0),
      (CORE_RADIUS, 22.0, LAMP),
      (CORE_RADIUS, 22.5),
      (CORE_RADIUS, 25.0),
      (DECK_RADIUS + 1.0, 31.0),
      (DECK_RADIUS + 1.0, COMMAND_CORE_HEIGHT),
      (0.0, COMMAND_CORE_HEIGHT),
    ],
    6,
    HULL,
  )
  # The lock: a tunnel out of the face toward +Z, a collar at its mouth, two guide rails.
  face = CORE_RADIUS * 0.8660254
  b.Cylinder((0.0, LOCK_HEIGHT, face - 0.5), (0.0, LOCK_HEIGHT, LOCK_REACH), 3.4, 12, HULL)
  b.Cylinder((0.0, LOCK_HEIGHT, LOCK_REACH - 1.2), (0.0, LOCK_HEIGHT, LOCK_REACH + 0.4), 4.6, 12, ACCENT)
  for side in (-1.0, 1.0):
    b.Strut((side * 9.0, LOCK_HEIGHT - 3.0, face - 0.5), (side * 4.0, LOCK_HEIGHT, LOCK_REACH - 0.6), 0.7, TRUSS)
  Radiators(b, CORE_RADIUS, 44.0, 13.5, 23.5)
  return b


def CommandDeck():
  """One deck: a groove at its foot so that decks can be counted, a row of windows, two rows of lamps."""
  b = Builder()
  b.Lathe(
    [
      (0.0, 0.0),
      (DECK_RADIUS - 2.0, 0.0),
      (DECK_RADIUS - 2.0, 1.2),
      (DECK_RADIUS, 1.2),
      (DECK_RADIUS, 3.4, LAMP),
      (DECK_RADIUS, 3.85),
      (DECK_RADIUS, 6.0, GLASS),
      (DECK_RADIUS, 7.6),
      (DECK_RADIUS, 9.4, LAMP),
      (DECK_RADIUS, 9.85),
      (DECK_RADIUS, COMMAND_DECK_HEIGHT),
      (0.0, COMMAND_DECK_HEIGHT),
    ],
    6,
    HULL,
  )
  Radiators(b, DECK_RADIUS, 44.0, 2.4, 10.6)
  return b


def CommandCap():
  """The roof over the topmost deck, down to the spire's joint."""
  b = Builder()
  b.Lathe(
    [(0.0, 0.0), (DECK_RADIUS - 2.0, 0.0), (DECK_RADIUS - 2.0, 1.2), (DECK_RADIUS, 1.2), (DECK_RADIUS, 2.4),
     (11.0, 5.5), (0.0, 5.5)],
    6,
    HULL,
  )
  b.Lathe([(JOINT_RADIUS, 5.5), (JOINT_RADIUS, COMMAND_CAP_HEIGHT), (0.0, COMMAND_CAP_HEIGHT)], 12, HULL)
  # Three whips on the roof's slope, between the corners, each shorter than the Lab's lowest boom is high.
  for index, tall in enumerate((11.0, 8.0, 9.5)):
    with b.At(Yaw(30.0 + 120.0 * index)):
      b.Box((15.5, 4.2, 0.0), (1.4, 1.2, 1.4), ACCENT)
      b.Strut((15.5, 4.2, 0.0), (15.5, 4.2 + tall, 0.0), 0.25, TRUSS)
  return b


PARTS = {'CommandCore': CommandCore, 'CommandDeck': CommandDeck, 'CommandCap': CommandCap}
