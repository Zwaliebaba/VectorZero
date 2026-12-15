"""The Dock: arms standing out from the spire, a ship at the end of each, nose out. A level is an arm.

Each level is a length of hub with one arm, and the arms stand to one side and the other in turn, all in
one plane, so that they can be counted from the station's resting view.
"""

from Kit import ACCENT, GLASS, HULL, JOINT_RADIUS, LAMP, Builder

DOCK_HUB_HEIGHT = 12.0
HUB_RADIUS = 10.0
ARM_HEIGHT = 6.0
# Where a ship's tail meets the arm, in the arm's own space; its nose points along +X.
ARM_BERTH = 55.0


def DockHub():
  """One length of the hub: the socket of one arm, and a row of windows."""
  b = Builder()
  b.Lathe(
    [
      (0.0, 0.0),
      (JOINT_RADIUS, 0.0),
      (JOINT_RADIUS, 1.0),
      (HUB_RADIUS, 2.5),
      (HUB_RADIUS, 8.0),
      (HUB_RADIUS, 9.0, GLASS),
      (HUB_RADIUS, 9.8),
      (JOINT_RADIUS, 11.0),
      (JOINT_RADIUS, DOCK_HUB_HEIGHT),
      (0.0, DOCK_HUB_HEIGHT),
    ],
    24,
    HULL,
  )
  return b


def DockArm():
  """One arm along +X: a girder, two stays to the hub, and the berth's head with a light above and below."""
  b = Builder()
  b.Box((0.5 * (HUB_RADIUS + 50.0) - 0.5, ARM_HEIGHT, 0.0), (50.0 - HUB_RADIUS + 1.0, 2.6, 2.6), HULL)
  b.Strut((HUB_RADIUS - 0.5, 10.2, 0.0), (34.0, ARM_HEIGHT + 1.0, 0.0), 0.8)
  b.Strut((HUB_RADIUS - 0.5, 1.8, 0.0), (34.0, ARM_HEIGHT - 1.0, 0.0), 0.8)
  b.Box((HUB_RADIUS + 0.6, ARM_HEIGHT, 0.0), (1.6, 4.4, 4.4), ACCENT)
  b.Box((50.5, ARM_HEIGHT, 0.0), (1.6, 9.0, 5.0), ACCENT)
  b.Cylinder((51.0, ARM_HEIGHT, 0.0), (ARM_BERTH, ARM_HEIGHT, 0.0), 2.4, 12, HULL)
  b.Box((50.5, ARM_HEIGHT + 5.2, 0.0), (2.2, 1.4, 2.2), LAMP, {'-y': ACCENT})
  b.Box((50.5, ARM_HEIGHT - 5.2, 0.0), (2.2, 1.4, 2.2), LAMP, {'+y': ACCENT})
  return b


PARTS = {'DockHub': DockHub, 'DockArm': DockArm}
