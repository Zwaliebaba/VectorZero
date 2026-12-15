"""The Dock: arms standing out from a hub, a ship at the end of each, nose out. A level is an arm."""

from Kit import ACCENT, GLASS, HULL, JOINT_RADIUS, LAMP, Band, Builder

DOCK_HUB_HEIGHT = 22.0
HUB_RADIUS = 12.0
ARM_HEIGHT = 11.0
# Where a ship's tail meets the arm, in the arm's own space; its nose points along +X.
ARM_BERTH = 55.0


def DockHub():
  b = Builder()
  b.Lathe(
    [
      (0.0, 0.0),
      (JOINT_RADIUS, 0.0),
      (JOINT_RADIUS, 2.0),
      (HUB_RADIUS, 5.0),
      (HUB_RADIUS, 14.5),
      (HUB_RADIUS, 16.0, GLASS),
      (HUB_RADIUS, 17.0),
      (JOINT_RADIUS, 20.0),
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
  b.Strut((HUB_RADIUS - 0.5, 17.5, 0.0), (36.0, ARM_HEIGHT + 1.0, 0.0), 0.8)
  b.Strut((HUB_RADIUS - 0.5, 4.5, 0.0), (36.0, ARM_HEIGHT - 1.0, 0.0), 0.8)
  b.Box((HUB_RADIUS + 0.6, ARM_HEIGHT, 0.0), (1.6, 4.4, 4.4), ACCENT)
  b.Box((50.5, ARM_HEIGHT, 0.0), (1.6, 13.0, 5.0), ACCENT)
  b.Cylinder((51.0, ARM_HEIGHT, 0.0), (ARM_BERTH, ARM_HEIGHT, 0.0), 2.4, 12, HULL)
  b.Box((50.5, ARM_HEIGHT + 7.2, 0.0), (2.2, 1.6, 2.2), LAMP, {'-y': ACCENT})
  b.Box((50.5, ARM_HEIGHT - 7.2, 0.0), (2.2, 1.6, 2.2), LAMP, {'+y': ACCENT})
  return b


PARTS = {'DockHub': DockHub, 'DockArm': DockArm}
