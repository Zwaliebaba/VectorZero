"""The Depot: tanks on a spine. A level is a tank; two tanks hang from each tier of the spine."""

from Kit import ACCENT, HULL, LAMP, PANEL, TRUSS, Band, Builder, Spine, Translate

DEPOT_TIER_HEIGHT = 20.0
TANK_OFFSET = 15.5
TANK_RADIUS = 7.5
TANK_STRAIGHT = 3.0


def DepotTier():
  """A length of spine with a cradle to either side. It stands whether its tanks are there or not."""
  b = Builder()
  Spine(b, DEPOT_TIER_HEIGHT)
  for side in (-1.0, 1.0):
    b.Box((side * 6.0, 10.0, 0.0), (4.0, 2.4, 2.4), ACCENT)
    b.Strut((side * 4.0, 3.0, 0.0), (side * 8.0, 9.0, 0.0), 0.7)
    b.Strut((side * 4.0, 17.0, 0.0), (side * 8.0, 11.0, 0.0), 0.7)
    # A hold on each of the spine's other two sides: dry stores, in the tanks' lee.
    b.Box((0.0, 10.0, side * 7.0), (7.0, 11.0, 5.0), PANEL if side > 0 else HULL)
  return b


def DepotTank():
  """One tank, at +X of a tier whose foot is the origin. Turn it half round for the tier's other side."""
  b = Builder()
  with b.At(Translate(TANK_OFFSET, 0.5 * DEPOT_TIER_HEIGHT, 0.0)):
    b.Capsule(TANK_RADIUS, TANK_STRAIGHT, 24, HULL, _rings=5)
    Band(b, TANK_RADIUS, 0.9, 1.4, 24, LAMP)
    Band(b, TANK_RADIUS, -1.4, -0.9, 24, LAMP)
    # The fill line, from the tank's crown back to the spine.
    b.Polyline([(0.0, 8.8, 0.0), (0.0, 9.6, 0.0), (-11.0, 9.6, 0.0)], 0.6, TRUSS)
  return b


PARTS = {'DepotTier': DepotTier, 'DepotTank': DepotTank}
