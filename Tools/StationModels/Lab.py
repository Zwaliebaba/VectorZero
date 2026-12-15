"""The Lab: a small drum with instrument booms through it. A level is a boom."""

from Kit import ACCENT, GLASS, HULL, JOINT_RADIUS, LAMP, PANEL, TRUSS, Builder, Frame

LAB_CORE_HEIGHT = 24.0
LAB_RADIUS = 13.0
# A boom's height above the core's foot, and its turn about the axis, by level: all in one plane, the long
# end to one side and the other in turn, so that the booms can be counted from the station's resting view.
LAB_BOOM_HEIGHTS = (6.5, 12.0, 17.5)
LAB_BOOM_YAWS = (0.0, 180.0, 0.0)


def LabCore():
  b = Builder()
  b.Lathe(
    [
      (0.0, 0.0),
      (JOINT_RADIUS, 0.0),
      (JOINT_RADIUS, 1.5),
      (LAB_RADIUS, 4.0),
      (LAB_RADIUS, 9.5, ACCENT),
      (LAB_RADIUS, 10.5),
      (LAB_RADIUS, 13.5, GLASS),
      (LAB_RADIUS, 15.0),
      (LAB_RADIUS, 20.0),
      (JOINT_RADIUS, 22.5),
      (JOINT_RADIUS, LAB_CORE_HEIGHT),
      (0.0, LAB_CORE_HEIGHT),
    ],
    24,
    HULL,
  )
  return b


def LabBoom():
  """One boom through the drum along X, at the origin's height: a sensor head at +X, a small dish at -X."""
  b = Builder()
  b.Strut((-34.0, 0.0, 0.0), (48.0, 0.0, 0.0), 0.9, TRUSS)
  b.Box((LAB_RADIUS + 0.4, 0.0, 0.0), (1.2, 2.2, 2.2), ACCENT)
  b.Box((-LAB_RADIUS - 0.4, 0.0, 0.0), (1.2, 2.2, 2.2), ACCENT)
  # The head: an instrument box with a shade, and a lamp on its end.
  b.Box((49.5, 0.0, 0.0), (4.0, 3.0, 3.0), HULL, {'+x': LAMP})
  b.Plate([(44.0, 2.2, -3.5), (44.0, 2.2, 3.5), (53.0, 2.2, 3.5), (53.0, 2.2, -3.5)], 0.3, PANEL)
  # The dish, looking away from the station.
  with b.At(Frame((-34.0, 0.0, 0.0), (-1.0, 0.0, 0.0))):
    b.Dish(4.5, 1.6, 12, HULL)
    b.Lathe([(0.0, 3.2), (0.5, 3.2), (0.5, 4.0), (0.0, 4.0)], 4, LAMP)
    b.Strut((0.0, 0.2, 0.0), (0.0, 3.2, 0.0), 0.3, TRUSS)
  return b


PARTS = {'LabCore': LabCore, 'LabBoom': LabBoom}
