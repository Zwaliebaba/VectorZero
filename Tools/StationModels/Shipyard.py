"""The Shipyard: an open frame on the axis that a hull sits inside. A level is a bay of the frame."""

from Kit import ACCENT, HULL, JOINT_RADIUS, LAMP, PANEL, TRUSS, Builder, Yaw

SHIPYARD_BAY_HEIGHT = 42.0
SHIPYARD_END_HEIGHT = 3.0
HALF_WIDTH = 20.0


def Corners(_height):
  return [(HALF_WIDTH, _height, HALF_WIDTH), (-HALF_WIDTH, _height, HALF_WIDTH), (-HALF_WIDTH, _height, -HALF_WIDTH),
          (HALF_WIDTH, _height, -HALF_WIDTH)]


def ShipyardEnd():
  """The spider that carries the spire's joint out to the frame's four longerons: one at each end."""
  b = Builder()
  b.Lathe([(0.0, 0.0), (JOINT_RADIUS, 0.0), (JOINT_RADIUS, SHIPYARD_END_HEIGHT), (0.0, SHIPYARD_END_HEIGHT)], 12, HULL)
  middle = 0.5 * SHIPYARD_END_HEIGHT
  for corner in Corners(middle):
    b.Strut((0.0, middle, 0.0), corner, 2.2)
  b.Polyline(Corners(middle), 1.6, _closed=True)
  return b


def ShipyardBay():
  """One bay: four longerons, a frame at each end, a brace on each side, a gantry and two floodlights."""
  b = Builder()
  top = SHIPYARD_BAY_HEIGHT
  lower = Corners(0.0)
  upper = Corners(top)
  for index in range(4):
    b.Strut(lower[index], upper[index], 1.8)
  b.Polyline(Corners(0.8), 1.2, _closed=True)
  b.Polyline(Corners(top - 0.8), 1.2, _closed=True)
  for index in range(4):
    following = (index + 1) % 4
    if index % 2 == 0:
      b.Strut(lower[index], upper[following], 0.8)
    else:
      b.Strut(upper[index], lower[following], 0.8)
  # The gantry: a walkway along one side at mid height, and an arm that reaches in to the hull.
  b.Box((0.0, 21.0, -HALF_WIDTH), (2.0 * HALF_WIDTH, 0.6, 3.0), PANEL)
  b.Box((HALF_WIDTH - 5.0, 21.0, -HALF_WIDTH + 6.0), (2.0, 1.2, 12.0), ACCENT)
  # Floodlights on two opposite longerons, turned inward.
  for turn in (0.0, 180.0):
    with b.At(Yaw(turn)):
      b.Box((HALF_WIDTH - 1.6, 30.0, HALF_WIDTH - 1.6), (2.4, 2.4, 2.4), HULL,
            {'-x': LAMP, '-z': LAMP, '+y': LAMP, '-y': LAMP})
  return b


PARTS = {'ShipyardEnd': ShipyardEnd, 'ShipyardBay': ShipyardBay}
